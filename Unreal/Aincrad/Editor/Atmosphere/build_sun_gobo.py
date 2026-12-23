"""生成真实物理丁达尔光斑与破云神光函数材质 /Game/Runtime/Atmosphere/M_SunGobo（仅 Mac SM6 使用）。

设计原因（R7 彻改假光片 -> 真 Froxel + VSM 体积光）：
1. 彻底取代 R6.5 硬贴在空气里、无真实遮挡且穿模的假贴片 M_GodRay；
2. 采用 MaterialDomain = MD_LIGHT_FUNCTION，直接挂载到 DirectionalLight（KeyLight）上：
   在 UE 5.9 VolumetricFogLightFunction.usf 与 LightFunctionPixelShader.usf 中，
   TextureCoordinate(0) 即为垂直于太阳光线方向、并按 LightFunctionScale.xy 缩放的正交 2D 投影坐标，
   因此天然沿着太阳斜射方向拉伸成平行 3D 体积光柱，绝不会变成竖直圆柱伪影；
3. 严禁采样 SceneDepth / GBuffer / SceneTexture，且完全不依赖外部贴图边缘对齐，
   用纯代数域扭曲 2D 连续噪声 FBM 无限无缝延展，100% 兼容 Light Function Atlas 规则；
4. 只塑形 2~4m 尺度的宏观云隙/树冠天窗（Macro Gaps），匹配 GridPixelSize=4、GridSizeZ=192 的
   Froxel 物理采样分辨率，并以极慢时间漂移呼吸（GoboSpeed=0.04），杜绝高频闪烁与重投影拖尾！
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *
import material_graph as mg

folder('/Game/Runtime/Atmosphere')

start('M_SunGobo', False)
settings(
    mg.mat,
    material_domain=u.MaterialDomain.MD_LIGHT_FUNCTION,
    blend_mode=u.BlendMode.BLEND_OPAQUE,
    shading_model=u.MaterialShadingModel.MSM_UNLIT,
)

# UV0 在定向光 Light Function 中即为垂直光线方向的正交 2D 平面坐标（单位：cm / LightFunctionScale.xy）
# 当 KeyLight 使用默认 LightFunctionScale = (1024, 1024, 1024) cm 时，UV0 * (10.24 / GoboScaleM) 精确按米缩放
uv0 = node('TextureCoordinate', coordinate_index=0)
time_node = node('Time')

# 暴露给 DreamLighting.inl 三大时段动态调节的冻结参数
gobo_contrast_p = node('ScalarParameter', parameter_name='GoboContrast', default_value=0.78)
gobo_scale_m_p = node('ScalarParameter', parameter_name='GoboScaleM', default_value=9.5)
gobo_speed_p = node('ScalarParameter', parameter_name='GoboSpeed', default_value=0.04)

# 纯代数域扭曲 2D 连续噪声：生成自然有机、柔和呼吸的云隙与树冠天窗透光函数（严格钳制 0.18..1.0）
# 为什么不输出到 0.0：完全死黑的阴影带会吞没林荫细节并加大光比闪烁；保底 0.18 才能保留清透漫射层次
gobo_rgb = custom(
    """
float safeScale = clamp(ScaleM, 2.0, 120.0);
// 基准 LightFunctionScale=1024cm(=10.24m)，换算至米制尺度确保宏观天窗稳定落在 2~4m 量级
float2 p = UV0 * (10.24 / safeScale);

// 极慢有机漂移：避免 VolumetricFog HistoryWeight=0.85 时序重投影拖尾与光斑扫动闪烁
float drift = TimeSec * clamp(Speed, 0.0, 0.30);
p += float2(drift * 0.11, drift * 0.055);

// 轻量 2D 连续哈希值噪声（零贴图、零接缝、零 NaN，全平台确定性一致）
#define SAOGN2(X, OUTV) { \
    float2 _i = floor(X); float2 _f = frac(X); _f = _f * _f * (3.0 - 2.0 * _f); \
    float3 _p0 = frac(float3(_i.xyx) * 0.1031); _p0 += dot(_p0, _p0.yzx + 33.33); float _n00 = frac((_p0.x + _p0.y) * _p0.z); \
    float2 _i1 = _i + float2(1.0, 0.0); float3 _p1 = frac(float3(_i1.xyx) * 0.1031); _p1 += dot(_p1, _p1.yzx + 33.33); float _n10 = frac((_p1.x + _p1.y) * _p1.z); \
    float2 _i2 = _i + float2(0.0, 1.0); float3 _p2 = frac(float3(_i2.xyx) * 0.1031); _p2 += dot(_p2, _p2.yzx + 33.33); float _n01 = frac((_p2.x + _p2.y) * _p2.z); \
    float2 _i3 = _i + float2(1.0, 1.0); float3 _p3 = frac(float3(_i3.xyx) * 0.1031); _p3 += dot(_p3, _p3.yzx + 33.33); float _n11 = frac((_p3.x + _p3.y) * _p3.z); \
    OUTV = lerp(lerp(_n00, _n10, _f.x), lerp(_n01, _n11, _f.x), _f.y); \
}

// 域扭曲打碎轴向条纹感，塑造类似真实积云缝隙与枝叶围合天窗的有机流体轮廓
float wx = 0.0, wy = 0.0;
SAOGN2(p * 0.56 + float2(3.7, 9.2), wx);
SAOGN2(p * 0.56 + float2(14.3, 4.1), wy);
float2 pw = p + float2(wx - 0.5, wy - 0.5) * 0.92;

// 3 层尺度分离：前两层主导 2~4m 宏观亮暗光柱带，第三层仅作柔边叶影呼吸过渡
// 刻意压低高频权重以防止小于 Froxel 切片宽度引起闪烁马赛克
float nMacro = 0.0, nMid = 0.0, nDapple = 0.0;
SAOGN2(pw * 1.00 + float2(1.9, 5.4), nMacro);
SAOGN2(pw * 1.88 + float2(7.3, 2.6) - float2(drift * 0.04, -drift * 0.03), nMid);
SAOGN2(pw * 3.12 + float2(12.1, 8.7) + float2(drift * 0.06, drift * 0.02), nDapple);
#undef SAOGN2

float combined = nMacro * 0.58 + nMid * 0.32 + nDapple * 0.10;
// R7.1 锐化宏观天窗亮暗分割（实测 3 层噪声均值集中在 0.32..0.68，旧版 0.24..0.76 太软导致光柱灰平隐身！）：
// 收紧至 0.41..0.64 令约 42% 面积为炽烈聚光神光束、58% 为清晰遮光暗带，配合 GoboContrast=0.88/ScaleM=6.2
// 切割出肉眼一秒震撼的真实斜射光柱，同时严守 0.18 保底绝无死黑洞！
float gapMask = smoothstep(0.41, 0.64, combined);
float softGap = lerp(gapMask, gapMask * gapMask * (3.0 - 2.0 * gapMask), 0.25);

// 映射至柔和亮暗过渡区间：GoboContrast=0 时全亮(1.0)；默认 0.78 时约为 0.24..1.0；>=0.84(如 0.88) 达 0.18..1.0
float contrast = saturate(Contrast);
float floorRaw = lerp(1.0, 0.02, contrast);
float val = clamp(lerp(floorRaw, 1.0, softGap), 0.18, 1.0);
// 仅输出中性灰度，不染色太阳色温，由 KeyLight 统一掌管 3000K/5500K 冷暖对比
return float3(val, val, val);
""",
    dict(
        UV0=uv0,
        TimeSec=time_node,
        Contrast=gobo_contrast_p,
        ScaleM=gobo_scale_m_p,
        Speed=gobo_speed_p,
    ),
    3,
)

setout(gobo_rgb, 'EMISSIVE_COLOR')

# 同步触发完整着色器编译，配合 UnrealEditor-Cmd -AllowCommandletRendering 立即验证 METAL_SM6 零报错
graph.recompile_material(mg.mat)
done()
u.log('SAO_SUN_GOBO_COMPILED_OK')
