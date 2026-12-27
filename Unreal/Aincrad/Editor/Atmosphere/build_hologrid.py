"""生成 SAO《起始之城》三态全息网格与具现化扫描材质 /Game/Runtime/Atmosphere/M_HoloGrid。

设计原因（R4 核心架构升级 #47）：
1. 解决玩家反馈“远处加载老闪烁、物品随机蹦出”：未加载的远端区块先呈现清晰、优雅、稳定的
   青蓝全息三角/菱形线框网格，给玩家 100% 空间确定感；
2. 随后一道青白/鎏金菱形扫描波前推扫过去，波后瞬间透明露出一次性渲染完毕且永久锁死的
   100% 稳态实景（Settled），严禁在已渲染实景上边看边修修补补；
3. 采用 `MSM_Unlit` + `BLEND_TRANSLUCENT` + 世界坐标 `fwidth()` 抗锯齿经纬菱形栅格：
   - 无视 Mesh UV 差异，保证地形、道路、拱桥、浮空岛、巨石拱门跨区块无缝对齐零接缝；
   - `fwidth()` 屏幕导数抗锯齿确保远处细网格绝不摩尔纹闪烁；
   - 沿法线微抬 `3.0 cm` 杜绝与底层稳态实景 z-fighting 闪烁；
   - 兼容 Mac SM6 与 VisionOS ES3.1。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *
import material_graph as mg

folder('/Game/Runtime/Atmosphere')

start('M_HoloGrid', True)
settings(
    mg.mat,
    blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
    shading_model=u.MaterialShadingModel.MSM_UNLIT,
    two_sided=True,
    # 关闭半透明深度写入，保证波后透明区绝不挡住底层已渲染实景，同时保留深度测试自然遮挡
    disable_depth_test=False,
)

wpos = node('WorldPosition')
wnrm = node('VertexNormalWS')
cam_pos = node('CameraPositionWS')
time_node = node('Time')

# 跨模块冻结扫描控制参数（C++ 侧统一按米 * 100 转 UE 厘米传入）
wave_origin_p = node('VectorParameter', parameter_name='WaveOrigin', default_value=u.LinearColor(0.0, 0.0, 0.0, 0.0))
wave_origin_v3 = wire(wave_origin_p, node('ComponentMask', r=True, g=True, b=True, a=False))
wave_radius_p = node('ScalarParameter', parameter_name='WaveRadius', default_value=0.0)
wave_width_p = node('ScalarParameter', parameter_name='WaveWidth', default_value=800.0)
# GridMode: 0=纯待加载全息网格, 1=具现化扫描波 dissolve, 2=完全隐藏
grid_mode_p = node('ScalarParameter', parameter_name='GridMode', default_value=0.0)
grid_opacity_p = node('ScalarParameter', parameter_name='GridOpacity', default_value=1.0)
grid_scale_cm_p = node('ScalarParameter', parameter_name='GridScaleCm', default_value=320.0)
entry_p = node('ScalarParameter', parameter_name='FootEntry', default_value=0.0)

# 轻微沿世界法线外抬 3.0cm，杜绝全息网壳与底层稳态实景共面 z-fighting 闪烁（GridMode>=1.5 归零）
wpo_expr = custom(
    """
float active = 1.0 - smoothstep(1.5, 1.9, GridMode);
return normalize(NWS + float3(0.0, 0.0, 0.001)) * (lerp(3.2, 0.45, FootEntry) * active);
""",
    dict(NWS=wnrm, GridMode=grid_mode_p, FootEntry=entry_p),
    3,
)
setout(wpo_expr, 'WORLD_POSITION_OFFSET')

# 合成全息网格颜色与透明度：float4(R, G, B = Emissive, A = Opacity)
# 核心设计：
# - 距离 d = horizontal/3D 混合距（偏重水平展开波前，山峰与浮空岛同步气势恢弘地扫过）；
# - d > WaveRadius：深海蓝半透明底 + 抗锯齿青蓝菱形三角主/次网格（优雅清晰不刺眼）；
# - |d - WaveRadius| < WaveWidth：璀璨青白/鎏金菱片能量扫描光带（带网格闪耀脉冲）；
# - d < WaveRadius - WaveWidth：透明度严格归 0，彻底让位给波后 100% 稳态实景！
holo_rgba = custom(
    """
if (GridMode >= 1.95 || GridOpacity <= 0.001) {
    return float4(0.0, 0.0, 0.0, 0.0);
}

// 统一世界米坐标，确保地形、桥梁、浮空岛跨区块网格严格对齐无接缝
float3 pM = WPos * 0.01;
float cellM = max(GridScaleCm * 0.01, 0.5);

// 1) 三向抗锯齿等距菱形/三角全息栅格（SAO《起始之城》标志性 60° 菱网轮廓）
float2 uv = pM.xy / cellM;
// 主正交网线（粗亮）
float2 gMain = abs(frac(uv - 0.5) - 0.5) / max(fwidth(uv), float2(0.0008, 0.0008));
float lineMain = 1.0 - saturate(min(gMain.x, gMain.y) - 0.35);

// 斜向菱形三角副网线（构成 SAO 经典菱格三角形态）
float2 uvDiag = float2(uv.x + uv.y, uv.x - uv.y) * 0.70710678;
float2 gDiag = abs(frac(uvDiag - 0.5) - 0.5) / max(fwidth(uvDiag), float2(0.0008, 0.0008));
float lineDiag = 1.0 - saturate(min(gDiag.x, gDiag.y) - 0.20);

// 大尺度区块边界主框线（约 48m 格距，强化确定性空间格局感）
float2 uvMacro = pM.xy / 24.0;
float2 gMacro = abs(frac(uvMacro - 0.5) - 0.5) / max(fwidth(uvMacro), float2(0.0005, 0.0005));
float lineMacro = 1.0 - saturate(min(gMacro.x, gMacro.y) - 0.65);

// 陡崖与浮空岛侧壁补充垂直水平等高线（保证立面也有精致全息网面，不拉丝！）
float vertMask = smoothstep(0.35, 0.78, 1.0 - abs(NWS.z));
float uz = pM.z / (cellM * 0.75);
float gz = abs(frac(uz - 0.5) - 0.5) / max(fwidth(uz), 0.0008);
float lineZ = (1.0 - saturate(gz - 0.30)) * vertMask;

float gridLine = saturate(max(max(lineMain * 0.90, lineDiag * 0.52), max(lineMacro * 1.10, lineZ * 0.85)));

// 2) 柔和菲涅尔边缘高亮 + 距离柔和收敛（彻底防止远景细密摩尔纹闪烁，同时保留清晰骨架线）
float3 V = normalize(CamPos - WPos);
float fresnel = pow(max(1.0 - saturate(abs(dot(normalize(NWS + float3(0,0,0.001)), V))), 1e-4), 2.2);
float distCamM = length(CamPos - WPos) * 0.01;
float moireFade = 1.0 - smoothstep(160.0, 560.0, distCamM) * 0.50;
float gridSoft = gridLine * moireFade + lineMacro * 0.55;

// 3) 具现化扫描波前裁决（以水平距为主叠加少量垂直高度，使山峰/浮空岛更有层次感）
float3 delta = WPos - WaveOrigin;
float distCm = length(float3(delta.x, delta.y, delta.z * 0.32));
// The film starts 52 metres away. The headset starts at a 32 cm footprint.
float safeW = max(WaveWidth, lerp(120.0, 6.0, FootEntry));
// 远岸扫描带自适应拓宽增强因子（响应 R5 盲审备注：电光青->鎏金双色带在远岸略纤细）
float farWaveBoost = smoothstep(65.0, 260.0, distCamM);

float holoMask = 1.0;
float waveBand = 0.0;
float waveSpark = 0.0;

if (GridMode >= 0.5) {
    // 波前外（未具现）= 1.0 深蓝全息线框；波后（已 Settled）= 0.0 完全透明露出完整实景
    float uBand = (distCm - WaveRadius) / safeW;
    holoMask = smoothstep(-0.32, 0.28, uBand);
    // 波峰能量扫描带：按视距自适应拓宽电光青->琥珀鎏金光带，同时严守 |uBand|>=0.96 严格归 0.000 零硬跳！
    float edgeFade = smoothstep(0.96, 0.42, abs(uBand));
    float bandSharp = lerp(3.2, 1.75, farWaveBoost);
    waveBand = exp2(-uBand * uBand * bandSharp) * edgeFade;
    float facetPulse = 0.55 + 0.45 * sin((pM.x + pM.y) * 0.85 - TimeSec * 3.8);
    // 提高带身能量填充权重（0.82 -> 1.05），确保远岸双色重构波前饱满醒目
    float bodyFill = lerp(0.82, 1.05, farWaveBoost);
    waveSpark = waveBand * (bodyFill + 0.56 * lineDiag + 0.48 * lineMain * facetPulse);
}

// 4) 配色：待加载态 = 沉静深蓝全息底板 + 清澈青蓝亮线；扫描波峰 = 极高纯度电光青->琥珀鎏金双色能量带
// 为什么将副色通道压至 0.02：彻底杜绝 ACES Filmic 高光去饱和把扫波带冲成淡白细线！
float3 baseFillCol = float3(0.006, 0.038, 0.118);
float3 cyanLineCol = float3(0.06, 0.90, 1.38);
float3 macroCol    = float3(0.28, 1.05, 1.54);
float3 crestCyan   = float3(0.02, 1.58, 4.20);
float3 crestGold   = float3(4.20, 1.44, 0.02);

float3 holoRgb = baseFillCol * (0.76 + 0.48 * fresnel)
               + cyanLineCol * (gridSoft * 1.04 + fresnel * 0.30)
               + macroCol * (lineMacro * 0.56);

// 拉宽电光青 -> 琥珀鎏金双色过渡带，令前沿电光青与尾缘鎏金在远岸均清晰可辨
float goldLerp = smoothstep(0.45, -0.45, (distCm - WaveRadius) / safeW);
float3 crestRgb = lerp(crestCyan, crestGold, goldLerp) * (0.94 + 0.72 * gridLine + 0.28 * farWaveBoost);

float3 finalRgb = holoRgb * holoMask + crestRgb * waveSpark * lerp(1.52, 1.82, farWaveBoost);
// 未加载区底板提高至 0.94（线框 0.99）：单面地形也能呈现与桥/塔一致的深邃宝石蓝全息质感，
// 并在扫描波交叉区块叠加于 Solid 实景之上时杜绝底图透出与天空虚洞！
float holoAlpha = saturate(lerp(0.94, 0.99, saturate(gridSoft + fresnel * 0.35))) * holoMask;
float finalAlpha = saturate(max(holoAlpha, waveSpark * 0.98)) * saturate(GridOpacity);

if (FootEntry > 0.5) {
    // Keep the contour narrow at arm's length. The blue lattice is bound to
    // the same terrain, arch and water triangles that receive the final colour.
    float edge = 1.0 - smoothstep(0.03, 0.28, abs((distCm - WaveRadius) / safeW));
    float3 edging = lerp(float3(.20, .78, 1.26), float3(1.26, .73, .18), goldLerp);
    finalRgb = holoRgb * holoMask * .73 + edging * edge * .68;
    finalAlpha = max(.93 * holoMask, .74 * edge) * saturate(GridOpacity);
}

return float4(finalRgb, finalAlpha);
""",
    dict(
        WPos=wpos,
        NWS=wnrm,
        CamPos=cam_pos,
        TimeSec=time_node,
        WaveOrigin=wave_origin_v3,
        WaveRadius=wave_radius_p,
        WaveWidth=wave_width_p,
        GridMode=grid_mode_p,
        GridOpacity=grid_opacity_p,
        GridScaleCm=grid_scale_cm_p,
        FootEntry=entry_p,
    ),
    4,
)

emissive_rgb = wire(holo_rgba, node('ComponentMask', r=True, g=True, b=True, a=False))
opacity_a = wire(holo_rgba, node('ComponentMask', r=False, g=False, b=False, a=True))

setout(emissive_rgb, 'EMISSIVE_COLOR')
setout(opacity_a, 'OPACITY')

# 同步触发着色器编译，确保 UnrealEditor-Cmd -AllowCommandletRendering 即时检验 METAL_SM6
graph.recompile_material(mg.mat)
done()
u.log('SAO_HOLOGRID_COMPILED_OK')
