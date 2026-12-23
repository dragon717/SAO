"""生成梦幻国度次世代物理光学水体材质 /Game/Runtime/Water/M_DreamWater（仅 Mac SM6 使用）。

为什么单独新建而不覆盖 M_ShallowWater：
- VisionOS 移动前向渲染路径（ES3.1）不支持 MSM_SingleLayerWater，因此保留原 /Game/Runtime/M_ShallowWater 给 VisionOS；
- Mac SM6 路径优先加载本材质，使用 UE 原生 MSM_SingleLayerWater + BLEND_OPAQUE 真正进入单层水体光学管线。

R6 升级重点：
- 严格对齐 Geography.h 新版 3 段梯级瀑布与蜿蜒大 S 弯急流河道，在着色器内实时计算沿弯道切向的局部流向与急流度；
- 急流处拉出顺流细腻白色浪花丝，静潭呈现碧玉翡翠通透感与双层明亮水底焦散，逆光波峰具宝石级次表面透光（PhaseG=0.64）；
- 绕石与浅岸 DepthFade 蕾丝白沫 + 3 处瀑布底潭沸腾水花（含中瀑分水礁双股分流白浪）；
- 严格控制 4 层世界法线波长与振幅，杜绝 R2 锡箔纸高频碎噪波与 30fps 频闪。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *
import material_graph as mg

folder('/Game/Runtime/Water')


def load_or_import_noise():
    """优先复用已有 /Game/Runtime/T_WaterNoise，缺失时从本目录导入，避免重复拷贝资产。"""
    existing = '/Game/Runtime/T_WaterNoise'
    if ed.does_asset_exist(existing):
        tex = ed.load_asset(existing)
        if tex:
            return tex
    return texture(here / 'T_WaterNoise.png', 'T_WaterNoise', 'mask')


noise_tex = load_or_import_noise()

# 严格遵循 UE 5.9 SingleLayerWater 编译铁律：
# BlendMode 必须为 BLEND_OPAQUE（而非 Translucent），ShadingModel 必须为 MSM_SingleLayerWater。
# 开启 two_sided 防止局部溪流网格法线朝向差异导致背面消失。
start('M_DreamWater', True)
settings(
    mg.mat,
    blend_mode=u.BlendMode.BLEND_OPAQUE,
    shading_model=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER,
    two_sided=True,
    tangent_space_normal=False,  # 直接输出世界空间法线，消除流送三角网格切线接缝
)

# 公共输入节点
wpos = node('WorldPosition')
time_node = node('Time')
pixel_depth = node('PixelDepth')
scene_depth_no_water = node('SceneDepthWithoutWater', fallback_depth=12000.0)
water_depth_cm = custom(
    """
// 计算水体表面到真实水底几何的深度（厘米），严格钳制非负，避免掠射角穿帮。
return max(SceneD - PixD, 0.0);
""",
    dict(SceneD=scene_depth_no_water, PixD=pixel_depth),
    1,
)

noise_obj = node(
    'TextureObject',
    texture=noise_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS,
)

# 动态参数：兼容 Dressing.inl 的 Ripple/Weather 与 DreamLighting.inl 的 TimeMood
ripple_p = node('VectorParameter', parameter_name='Ripple', default_value=u.LinearColor(0.0, 0.0, 0.0, 0.0))
ripple_v4 = op('AppendVector', ripple_p, (ripple_p, 'A'))
weather_p = node('VectorParameter', parameter_name='Weather', default_value=u.LinearColor(0.0, 0.0, 0.0, 0.0))
weather_v4 = op('AppendVector', weather_p, (weather_p, 'A'))
time_mood = node('ScalarParameter', parameter_name='TimeMood', default_value=2.0)

# 复用 HLSL 片段：根据 worldXY 实时还原星落溪流 S 弯的局部下游切向（转回 UE.xy）与急流权重。
# 为什么在着色器内解析而非写死常量东向流：R6 新增蜿蜒大 S 弯急流（y≈-2832 -> -2886 -> -2838），
# 唯有沿着真实河道切向推动波纹与浪花丝，急流白沫才不会横穿河岸穿帮。
RIVER_FLOW_HLSL = """
// 注意 FieldCM 将逻辑 (X东, Y北) 映射到 (UE.y, UE.x)，原点 origin = {-92, -4336, 9.40}。
float2 pM = WPos.xy * 0.01;
float2 wXY = float2(pM.y - 92.0, pM.x - 4336.0);
float inRiver = smoothstep(-180.0, -145.0, wXY.x) * (1.0 - smoothstep(300.0, 355.0, wXY.x))
              * smoothstep(-2948.0, -2916.0, wXY.y) * (1.0 - smoothstep(-2740.0, -2775.0, wXY.y));

// 精简 11 段 S 弯主脊线（覆盖源头→悬潭→碧潭→大S弯→下瀑→石拱桥→入湖口）
// 为什么不用 #define 宏：UE5 CustomExpression 内部宏在部分 Metal SM6 预处理/哈希路径下易产生翻译异常，
// 改用标准局部数组循环在 DXC/MSL 下 100% 确定且指令极精简。
float2 bestDir = float2(1.0, 0.0);
float bestD = 999.0;
float bestRap = 0.0;
{
    float4 segXY[16];
    float2 segR[16];
    segXY[0]  = float4(-168.0, -2908.0, -142.0, -2892.0); segR[0]  = float2(0.45, 0.90);
    segXY[1]  = float4(-118.0, -2874.0,  -74.0, -2858.0); segR[1]  = float2(0.72, 0.40);
    segXY[2]  = float4( -52.0, -2858.0,  -38.0, -2860.0); segR[2]  = float2(0.92, 0.14);
    segXY[3]  = float4( -38.0, -2860.0,  -18.0, -2854.0); segR[3]  = float2(0.14, 0.30);
    segXY[4]  = float4( -18.0, -2854.0,   -6.0, -2841.0); segR[4]  = float2(0.30, 0.50);
    segXY[5]  = float4(  -6.0, -2841.0,   12.0, -2832.0); segR[5]  = float2(0.50, 0.72);
    segXY[6]  = float4(  12.0, -2832.0,   20.0, -2840.0); segR[6]  = float2(0.72, 0.76);
    segXY[7]  = float4(  20.0, -2840.0,   35.0, -2874.0); segR[7]  = float2(0.76, 0.84);
    segXY[8]  = float4(  35.0, -2874.0,   50.0, -2884.0); segR[8]  = float2(0.84, 0.85);
    segXY[9]  = float4(  50.0, -2884.0,   62.0, -2857.0); segR[9]  = float2(0.85, 0.92);
    segXY[10] = float4(  62.0, -2857.0,   66.0, -2844.0); segR[10] = float2(0.92, 1.00);
    segXY[11] = float4(  78.0, -2838.0,  116.0, -2830.0); segR[11] = float2(0.86, 0.38);
    segXY[12] = float4( 116.0, -2830.0,  157.0, -2820.0); segR[12] = float2(0.38, 0.22);
    segXY[13] = float4( 157.0, -2820.0,  218.0, -2829.0); segR[13] = float2(0.22, 0.35);
    segXY[14] = float4( 218.0, -2829.0,  258.0, -2813.0); segR[14] = float2(0.35, 0.18);
    segXY[15] = float4( 258.0, -2813.0,  312.0, -2792.0); segR[15] = float2(0.18, 0.06);
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float2 a = segXY[i].xy;
        float2 b = segXY[i].zw;
        float2 ab = b - a;
        float l2 = max(dot(ab, ab), 1e-4);
        float tSeg = clamp(dot(wXY - a, ab) / l2, 0.0, 1.0);
        float2 pa = a + ab * tSeg;
        float dist = length(wXY - pa);
        if (dist < bestD) {
            bestD = dist;
            bestDir = ab / sqrt(l2);
            bestRap = lerp(segR[i].x, segR[i].y, tSeg);
        }
    }
}
// 逻辑下游切向 (fx, fy) 映射回 UE 空间 (UE.x=Y, UE.y=X) => (fy, fx)
float2 lakeDrift = normalize(float2(-0.62, 0.78));
float2 flowUE = normalize(lerp(lakeDrift, float2(bestDir.y, bestDir.x), inRiver));
float rapidsFactor = inRiver * bestRap * (1.0 - smoothstep(10.0, 26.0, bestD));
"""

# ----------------------------------------------------------------------------
# 1. 克制的垂直 Gerstner 波浪顶点位移（WPO）：
#    仅做垂直柔和起伏，绝不水平拉裂岸缘；浅溪振幅控制在 ±2.0cm 以内防止浅滩穿露河床。
# ----------------------------------------------------------------------------
wpo_expr = custom(
    """
float2 pM = WPos.xy * 0.01;
float2 wXY = float2(pM.y - 92.0, pM.x - 4336.0);
float inRiver = smoothstep(-180.0, -145.0, wXY.x) * (1.0 - smoothstep(300.0, 355.0, wXY.x))
              * smoothstep(-2948.0, -2916.0, wXY.y) * (1.0 - smoothstep(-2740.0, -2775.0, wXY.y));
float storm = clamp(Weather.x, 0.0, 1.0);
float t = TimeSec;
// 三向非共线长波列，赋予水面舒缓呼吸感与自然镜面流动
float w1 = sin(dot(pM, float2(0.38, 0.78)) - t * 1.95);
float w2 = sin(dot(pM, float2(-0.62, 0.52)) - t * 1.54 + 1.3);
float w3 = sin(dot(pM, float2(0.88, -0.32)) - t * 2.55 + 2.7);
float sharp1 = (w1 * 0.5 + 0.5);
sharp1 = sharp1 * sharp1 * 2.0 - 1.0;
float wave = sharp1 * 0.52 + w2 * 0.32 + w3 * 0.16;
float ampCm = lerp(4.8, 2.0, inRiver) * (1.0 + 0.75 * storm);
return float3(0.0, 0.0, wave * ampCm);
""",
    dict(WPos=wpos, TimeSec=time_node, Weather=weather_v4),
    3,
)
setout(wpo_expr, 'WORLD_POSITION_OFFSET')

# ----------------------------------------------------------------------------
# 2. 四层低/中频世界空间法线 + 沿 S 弯流向平滑推动 + 交互溅水涟漪：
#    严守 R3 教训：拉长波长、压低高频坡度，彻底避免 R2 锡箔纸碎噪波与 30fps 频闪。
# ----------------------------------------------------------------------------
normal_ws = custom(
    RIVER_FLOW_HLSL + """
float t = TimeSec;
float storm = clamp(Weather.x, 0.0, 1.0);

// 3 处瀑布底潭冲击扰动（上瀑 {-118,-2874}、中瀑 {-52,-2858}、下瀑 {78,-2838}）
float pHit1 = 1.0 - smoothstep(3.0, 12.0, length(wXY - float2(-118.0, -2874.0)));
float pHit2 = 1.0 - smoothstep(4.0, 18.0, length(wXY - float2(-52.0, -2858.0)));
float pHit3 = 1.0 - smoothstep(2.5, 10.0, length(wXY - float2(78.0, -2838.0)));
float poolSplash = saturate(max(pHit1 * 0.75, max(pHit2, pHit3 * 0.65)));

// 纹理 UV 沿 flowUE 反方向滚动，即可让波峰视觉上严格顺下游方向前行
float spd = lerp(0.025, 0.14 + 0.24 * rapidsFactor, inRiver);
float2 crossUE = float2(-flowUE.y, flowUE.x);

float2 n1 = Texture2DSample(Bank, BankSampler, pM * float2(0.028, 0.025) - flowUE * (t * spd * 0.85)).rg * 2.0 - 1.0;
float2 n2 = Texture2DSample(Bank, BankSampler, pM * float2(0.068, 0.074) - (flowUE * 1.15 + crossUE * 0.18) * (t * spd) + n1 * 0.028).gb * 2.0 - 1.0;
float2 n3 = Texture2DSample(Bank, BankSampler, pM.yx * float2(0.165, 0.148) - (flowUE * 1.35 - crossUE * 0.22) * (t * spd * 1.25) + n2 * 0.018).rb * 2.0 - 1.0;
float2 n4 = Texture2DSample(Bank, BankSampler, pM * float2(0.32, 0.29) - flowUE * (t * spd * 1.55)).rg * 2.0 - 1.0;

// 温润丝滑坡度权重（高频 n4 严格压至 0.006），确保云山倒影与水底白沙鹅卵石通透稳定
float2 slope = n1 * 0.048 + n2 * 0.032 + n3 * 0.016 + n4 * 0.006;
slope *= (1.0 + 0.18 * inRiver + 0.34 * rapidsFactor + 0.26 * poolSplash + 0.65 * storm);

// 兼容玩家与石块溅水动态涟漪（Ripple: xy=cm, z=age, w=strength）
float2 d = (WPos.xy - Ripple.xy) * 0.01;
float r = length(d);
float trail = r - Ripple.z * 1.65;
float pulse = sin(24.0 * trail) * exp2(-10.0 * trail * trail - 1.5 * Ripple.z) * Ripple.w;
slope += (d / max(r, 0.04)) * pulse * 0.20;

// 远距平滑衰减高频法线起伏，锁定 TSR 稳定性
float distM = PixD * 0.01;
float distFade = 1.0 - smoothstep(110.0, 440.0, distM) * 0.58;
return normalize(float3(slope * distFade, 1.0));
""",
    dict(WPos=wpos, TimeSec=time_node, Bank=noise_obj, Ripple=ripple_v4, Weather=weather_v4, PixD=pixel_depth),
    3,
)
setout(normal_ws, 'NORMAL')

# ----------------------------------------------------------------------------
# 3. 沿流向拉丝急流白沫 + 绕石/岸边 DepthFade 蕾丝沫 + 3 处瀑布撞击沸腾白浪
# ----------------------------------------------------------------------------
foam_mask = custom(
    RIVER_FLOW_HLSL + """
float t = TimeSec;
float2 crossUE = float2(-flowUE.y, flowUE.x);

// 沿流向拉伸 3:1 的细腻白色浪花丝采样坐标（让急流白沫自然顺着 S 弯流动）
float along = dot(pM, flowUE);
float across = dot(pM, crossUE);
float spdF = lerp(0.03, 0.38 + 0.55 * rapidsFactor, inRiver);
float2 streakUV1 = float2(across * 0.72, along * 0.24 - t * spdF);
float2 streakUV2 = float2(across * 1.38 + 0.31, along * 0.44 - t * spdF * 1.38);
float fn1 = Texture2DSample(Bank, BankSampler, streakUV1).r;
float fn2 = Texture2DSample(Bank, BankSampler, streakUV2 + fn1 * 0.14).g;
float foamNoise = fn1 * 0.56 + fn2 * 0.44;

// 1) 岸边与绕石/分水礁细腻蕾丝泡沫（静潭收紧至 18cm、急流放宽至 32cm，杜绝浅滩整片泛白）
float shoreMaxCm = lerp(18.0, 32.0, rapidsFactor);
float shoreBand = 1.0 - smoothstep(2.0, shoreMaxCm, DepthCm);
float shoreWave = 0.5 + 0.5 * sin(DepthCm * 0.20 - t * 2.2 + fn1 * 3.4);
float shoreFoam = smoothstep(0.45, 0.80, shoreBand * (0.56 + 0.52 * foamNoise) + shoreBand * shoreWave * 0.18);

// 2) 急流拉出的顺流白色浪花丝（仅在 S 弯与跌水前导段 rapidsFactor > 0.35 明显浮现）
float rapidsStreak = smoothstep(0.32, 0.90, rapidsFactor)
                   * smoothstep(0.56, 0.84, fn1 * 0.62 + fn2 * 0.48) * 0.72;

// 3) 上瀑底潭不规则翻滚白沫团（{-118, -2874}）
// 为什么弃用 sin(dist * freq) 周期圆环：R6 实拍 dream_river_falls_f055 暴露出周期正弦环
// 会把潭底水花画成极假的“双同心靶心/甜甜圈”，改用 3 倍频 FBM 强域扭曲径向距离 + 顺流拖尾，
// 形成蓬松翻滚、边际参差破碎的真实撞击浪沫团。
float warp1 = Texture2DSample(Bank, BankSampler, pM * 0.16 + float2(t * 0.11, -t * 0.17)).r;
float warp2 = Texture2DSample(Bank, BankSampler, pM.yx * 0.34 - flowUE * (t * 0.32) + warp1 * 0.25).g;
float warp3 = Texture2DSample(Bank, BankSampler, pM * 0.62 - flowUE * (t * 0.56) - warp2 * 0.20).b;
float billowWarp = (warp1 - 0.5) * 7.2 + (warp2 - 0.5) * 4.4 + (warp3 - 0.5) * 2.1;
float billowCore = saturate(warp1 * 0.45 + warp2 * 0.35 + warp3 * 0.30);

float2 vSp1 = wXY - float2(-118.0, -2874.0);
// 顺流方向略微拉长形成向前推进的水花尾迹（而非正圆圈）
float dSp1 = length(float2(vSp1.x * (vSp1.x > 0.0 ? 0.68 : 1.35), vSp1.y * 0.92)) + billowWarp * 0.78;
float rSp1 = 1.0 - smoothstep(1.2, 10.5, dSp1);
float wfFoam1 = smoothstep(0.28, 0.76, rSp1 * (0.48 + 0.78 * billowCore + 0.22 * foamNoise));

// 4) 中瀑双叠宽幕不规则撞击沸腾浪沫（北股 {-50,-2851.5} / 南股 {-50,-2864.5}，绕开分水礁 {-63,-2858}）
float2 vSp2N = wXY - float2(-49.5, -2851.5);
float2 vSp2S = wXY - float2(-49.5, -2864.5);
float dSp2N = length(float2(vSp2N.x * (vSp2N.x > 0.0 ? 0.60 : 1.40), vSp2N.y * 1.08)) + billowWarp * 0.92;
float dSp2S = length(float2(vSp2S.x * (vSp2S.x > 0.0 ? 0.60 : 1.40), vSp2S.y * 1.08)) + billowWarp * 0.92;
float dSp2 = min(dSp2N, dSp2S);
// 强噪声羽化核心与外沿蕾丝泡沫，彻底消灭靶心白环，并向东侧碧潭自然拖出轻柔白浪丝
float rSp2Core = 1.0 - smoothstep(0.5, 6.8, dSp2);
float rSp2Trail = 1.0 - smoothstep(4.0, 14.5, dSp2);
float wfFoam2 = smoothstep(0.22, 0.72, rSp2Core * (0.62 + 0.65 * billowCore))
              + smoothstep(0.46, 0.84, rSp2Trail * (0.38 + 0.78 * foamNoise)) * 0.62;
wfFoam2 = saturate(wfFoam2);

// 5) 下瀑跌水翻滚白沫（{78, -2838}）：沿东北下泄方向拉伸拖尾并打破规则椭圆边界
float2 vSp3 = wXY - float2(78.0, -2838.0);
float dSp3 = length(float2(vSp3.x * (vSp3.x > 0.0 ? 0.62 : 1.38), vSp3.y * 1.06)) + billowWarp * 0.72;
float rSp3 = 1.0 - smoothstep(1.2, 9.2, dSp3);
float wfFoam3 = smoothstep(0.28, 0.78, rSp3 * (0.50 + 0.76 * billowCore + 0.24 * foamNoise));

float wfMax = max(wfFoam1 * 0.86, max(wfFoam2 * 0.94, wfFoam3 * 0.80));
return saturate(max(max(shoreFoam * 0.58, rapidsStreak), wfMax));
""",
    dict(WPos=wpos, TimeSec=time_node, Bank=noise_obj, DepthCm=water_depth_cm),
    1,
)

# ----------------------------------------------------------------------------
# 4. PBR 表面属性：低 BaseColor 释放 SLW 光学体积，IOR≈1.333 物理镜面反射天穹与林冠
# ----------------------------------------------------------------------------
base_col = custom(
    """
float3 waterSurf = float3(0.007, 0.020, 0.024);
// 正午洁白晶莹，晨曦略暖，黄昏带星辉冷紫调
float3 foamNoon = float3(0.93, 0.97, 0.99);
float3 foamDawn = float3(0.98, 0.94, 0.88);
float3 foamTwi  = float3(0.84, 0.85, 0.97);
float3 foamCol = foamNoon;
if (Mood < 1.5) foamCol = lerp(foamNoon, foamDawn, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) foamCol = lerp(foamNoon, foamTwi, smoothstep(2.2, 3.0, Mood));
return lerp(waterSurf, foamCol, Foam * 0.92);
""",
    dict(Foam=foam_mask, Mood=time_mood),
    3,
)
setout(base_col, 'BASE_COLOR')
setout(0.0, 'METALLIC')
setout(
    custom(
        """
// 物理水体 IOR≈1.333 对应 Specular≈0.28，白沫区降到 0.14 防止高光刺眼
return lerp(0.28, 0.14, Foam);
""",
        dict(Foam=foam_mask),
        1,
    ),
    'SPECULAR',
)
setout(
    custom(
        """
// 清澈平滑镜面 0.048，倒映蓬松云海、金色丁达尔光与秋红枫/银杏树冠
float storm = clamp(Weather.x, 0.0, 1.0);
float clearRough = 0.048 + 0.068 * storm;
return lerp(clearRough, 0.60, Foam);
""",
        dict(Foam=foam_mask, Weather=weather_v4),
        1,
    ),
    'ROUGHNESS',
)

# ----------------------------------------------------------------------------
# 5. SingleLayerWaterMaterialOutput 物理光学吸收/散射/PhaseG/双层明亮焦散
# ----------------------------------------------------------------------------
slw_out = node('SingleLayerWaterMaterialOutput')

scattering_expr = custom(
    RIVER_FLOW_HLSL + """
// 单位 1/cm：克制浑浊度，让白沙鹅卵石河床清晰可见，深潭呈清透碧玉翡翠色
float3 noonS = float3(0.00009, 0.00138, 0.00128);
float3 dawnS = float3(0.00016, 0.00124, 0.00116);
float3 twiS  = float3(0.00010, 0.00078, 0.00168);
float3 col = noonS;
if (Mood < 1.5) col = lerp(noonS, dawnS, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) col = lerp(noonS, twiS, smoothstep(2.2, 3.0, Mood));
// 浅滩与急流略增加微气泡散射，呈现玉石流光质感
float shallowBoost = 1.0 + 0.28 * (1.0 - smoothstep(25.0, 260.0, DepthCm)) + 0.42 * rapidsFactor;
return col * shallowBoost;
""",
    dict(WPos=wpos, Mood=time_mood, DepthCm=water_depth_cm),
    3,
)

absorption_expr = custom(
    """
// 单位 1/cm：红光较快吸收、绿通道最透 -> 浅水蒂芙尼碧玉翡翠，深潭宝石青蓝
float3 noonA = float3(0.0078, 0.00145, 0.00106);
float3 dawnA = float3(0.0066, 0.00138, 0.00112);
float3 twiA  = float3(0.0086, 0.00188, 0.00084);
float3 absC = noonA;
if (Mood < 1.5) absC = lerp(noonA, dawnA, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) absC = lerp(noonA, twiA, smoothstep(2.2, 3.0, Mood));
return absC;
""",
    dict(Mood=time_mood),
    3,
)

caustics_scale = custom(
    RIVER_FLOW_HLSL + """
// 双层沿流向错速交织焦散网格，点亮白沙鹅卵石浅滩与凸岸边滩水底
float t = TimeSec;
float2 cFlow = flowUE * lerp(0.06, 0.34 + 0.25 * rapidsFactor, inRiver);
float2 uvA = pM * 0.44 - t * cFlow;
float2 uvB = pM.yx * 0.58 + t * (cFlow * 0.68 + float2(0.04, -0.05));
float sA = Texture2DSample(Bank, BankSampler, uvA).r;
float sB = Texture2DSample(Bank, BankSampler, uvB + sA * 0.08).g;
// 严格钳制 pow 底数 >= 1e-4 防止 Metal SM6 fast-math NaN
float ridge1 = pow(max(saturate(1.0 - abs(sA * 2.0 - 1.0)), 1e-4), 4.2);
float ridge2 = pow(max(saturate(1.0 - abs(sB * 2.0 - 1.0)), 1e-4), 4.2);
float causticNet = saturate((ridge1 + ridge2) * 0.88 + ridge1 * ridge2 * 1.55);

// 焦散在 8cm..320cm 清晰璀璨，更深处与远景自然衰减
float shallow = smoothstep(5.0, 26.0, DepthCm) * (1.0 - smoothstep(180.0, 390.0, DepthCm));
float distFade = 1.0 - smoothstep(95.0, 280.0, PixD * 0.01);
float3 cNoon = float3(1.18, 1.38, 1.08);
float3 cDawn = float3(1.36, 1.18, 0.84);
float3 cTwi  = float3(0.78, 1.12, 1.48);
float3 cTint = cNoon;
if (Mood < 1.5) cTint = lerp(cNoon, cDawn, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) cTint = lerp(cNoon, cTwi, smoothstep(2.2, 3.0, Mood));

float3 behind = float3(1.0, 1.0, 1.0) + cTint * causticNet * shallow * distFade * (1.0 - Foam * 0.82) * 1.28;
return behind * (1.0 - Foam * 0.44);
""",
    dict(WPos=wpos, TimeSec=time_node, Bank=noise_obj, DepthCm=water_depth_cm, PixD=pixel_depth, Foam=foam_mask, Mood=time_mood),
    3,
)

wire(scattering_expr, slw_out, 'ScatteringCoefficients')
wire(absorption_expr, slw_out, 'AbsorptionCoefficients')
# 提升前向各向异性 PhaseG 至 0.64，令逆光波峰透出宝石般翡翠次表面亮边
wire(0.64, slw_out, 'PhaseG')
wire(caustics_scale, slw_out, 'ColorScaleBehindWater')

# 白沫处极克制环境微透光，保证背光阴影下浪花丝依然晶莹洁白不死灰
emissive_foam = custom(
    """
float3 tint = lerp(float3(0.06, 0.09, 0.10), float3(0.07, 0.10, 0.18), smoothstep(2.2, 3.0, Mood));
return tint * Foam;
""",
    dict(Foam=foam_mask, Mood=time_mood),
    3,
)
setout(emissive_foam, 'EMISSIVE_COLOR')

done()
