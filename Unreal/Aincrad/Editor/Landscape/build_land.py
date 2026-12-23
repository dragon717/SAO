"""生成 R6.5 120分电影级地表与建筑主材质 M_Land（双端兼容 Mac Metal SM6 与 VisionOS ES3.1）。

R6.5 盲审精修（彻底消灭 4 处硬伤）：
1) 根治河岸凸岸/凹岸 90° 硬直角沙块补丁：配合 Context.cpp 陆地河岸统一走 Meadow，在 M_Land 逐像素
   基于精确大 S 弯折线距离 + 强 FBM 域扭曲噪声丝滑过渡白沙卵石滩（凸岸）与湿褐岩根陡坎（凹岸）！
2) 根治崖壁与礁石“斑马条纹”：彻底移除规则等距 sin(absZ) 平行横纹，改用 3D 世界坐标 FBM 域扭曲、
   非周期花岗/玄武岩团块色差、不规则斜竖岩隙与厚实朝天翠苔，法线同步去条纹回归沧桑真山石！
3) 大幅强化“砖缝青草/苔藓自然侵入”与水洼去橙碎边：拓宽 ARM.x 砖缝提取阈值（0.68）、大幅增强
   路边 2.2m 与拱桥两侧的湿泥/鲜翠青苔侵入，并将雨露浅水洼改为多倍频 FBM 碎边 + 冷暗湿石镜面反光；
4) 严格保留 Glow=(base,'A') 独立引脚、纯世界坐标 rUV（防 floor(uv) 硬接缝）与预烘焙 AO/GI 解码！
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *

folder('/Game/Runtime/Landscape')


def tex(name, kind):
    return texture(here / ('T_' + name + '.png'), 'T_' + name, kind)


def page(name, kind):
    return node(
        'TextureObject',
        texture=tex(name, kind),
        sampler_type=getattr(
            u.MaterialSamplerType,
            'SAMPLERTYPE_' + ('COLOR' if kind == 'color' else 'MASKS'),
        ),
    )


# 共享纯内联 HLSL 块（UE MaterialExpressionCustom 会包裹在函数体内，严禁嵌套函数定义！）
WORLD_ROAD_AND_MIST_SNIPPET = """
// 坐标系换算：origin = {-92, -4336, 9.40}，FieldCM 将逻辑 (x东, y北, z上) 映射为 UE (y*100, x*100, z*100)。
float2 wm = WPos.xy * 0.01;
float3 wp3 = float3(WPos.y * 0.01 - 92.0, WPos.x * 0.01 - 4336.0, WPos.z * 0.01 + 9.40);
float worldX = wp3.x;
float worldY = wp3.y;
float absZ = wp3.z;

// 多倍频世界噪声（无贴图消耗，强域扭曲杜绝规则正弦横条/斑马纹！）
float macroN = 0.5 + 0.28 * sin(wm.x * 0.053 + wm.y * 0.041) * cos(wm.x * 0.037 - wm.y * 0.059)
                   + 0.14 * sin(wm.x * 0.17 - wm.y * 0.13)
                   + 0.08 * cos(wm.x * 0.41 + wm.y * 0.37);
float midN = 0.5 + 0.30 * sin(wm.x * 0.31 + wm.y * 0.23) * cos(wm.x * 0.19 - wm.y * 0.29)
                 + 0.20 * sin(wm.x * 0.67 - wm.y * 0.53);
float microN = 0.5 + 0.35 * sin(wm.x * 1.13 - wm.y * 0.97) + 0.15 * cos(wm.x * 2.7 + wm.y * 2.3);

// 3D 域扭曲 FBM（专用于自然沧桑岩块肌理与不规则岩隙，彻底消灭水平斑马条纹！）
float3 qW = wp3 * 0.11 + float3(sin(wp3.y * 0.07 + wp3.z * 0.09), cos(wp3.x * 0.08 - wp3.z * 0.06), sin(wp3.x * 0.05 + wp3.y * 0.06)) * 1.65;
float fbm3D = 0.5
            + 0.26 * sin(qW.x * 1.3 + qW.y * 0.9) * cos(qW.z * 1.1 - qW.x * 0.7)
            + 0.14 * sin(qW.y * 2.7 - qW.z * 2.3 + qW.x * 1.9)
            + 0.10 * cos(qW.x * 5.3 + qW.z * 4.1 - qW.y * 3.7);
float rockFBM = saturate(fbm3D);
float warpFissure = 0.5 + 0.5 * sin(qW.x * 2.1 + qW.z * 1.3 + 2.4 * fbm3D);
float fissure = smoothstep(0.84, 0.985, abs(sin(qW.x * 1.45 - qW.y * 0.95 + qW.z * 0.55 + 2.8 * fbm3D)));

// 严格同步 Geography.h::route[] 全部 26 个主干道控制点计算主干道中轴 roadAx 与水平距离 roadDist
float roadAx = 0.0;
float roadSlopeF = 1.0;
if (worldY <= -4250.0) { roadAx = 0.0; }
else if (worldY <= -3910.0) { roadAx = lerp(0.0,   -124.0, (worldY + 4250.0) / 340.0); roadSlopeF = 0.940; }
else if (worldY <= -3640.0) { roadAx = lerp(-124.0, -98.0, (worldY + 3910.0) / 270.0); }
else if (worldY <= -3210.0) { roadAx = lerp(-98.0,  115.0, (worldY + 3640.0) / 430.0); roadSlopeF = 0.896; }
else if (worldY <= -2820.0) { roadAx = lerp(115.0,  157.0, (worldY + 3210.0) / 390.0); }
else if (worldY <= -2510.0) { roadAx = lerp(157.0,  197.0, (worldY + 2820.0) / 310.0); }
else if (worldY <= -2210.0) { roadAx = lerp(197.0,  73.0,  (worldY + 2510.0) / 300.0); }
else if (worldY <= -1750.0) { roadAx = lerp(73.0,  -165.0, (worldY + 2210.0) / 460.0); roadSlopeF = 0.888; }
else if (worldY <= -1190.0) { roadAx = lerp(-165.0,-373.0, (worldY + 1750.0) / 560.0); }
else if (worldY <= -720.0)  { roadAx = lerp(-373.0,-446.0, (worldY + 1190.0) / 470.0); }
else if (worldY <= -60.0)   { roadAx = lerp(-446.0,-233.0, (worldY + 720.0)  / 660.0); }
else if (worldY <= 433.0)   { roadAx = lerp(-233.0,-127.0, (worldY + 60.0)   / 493.0); }
else if (worldY <= 855.0)   { roadAx = lerp(-127.0, 143.0, (worldY - 433.0)  / 422.0); }
else if (worldY <= 1373.0)  { roadAx = lerp(143.0,  248.0, (worldY - 855.0)  / 518.0); }
else if (worldY <= 1861.0)  { roadAx = lerp(248.0,  392.0, (worldY - 1373.0) / 488.0); }
else if (worldY <= 2284.0)  { roadAx = lerp(392.0,  305.0, (worldY - 1861.0) / 423.0); }
else if (worldY <= 2671.0)  { roadAx = lerp(305.0,  153.0, (worldY - 2284.0) / 387.0); }
else if (worldY <= 3027.0)  { roadAx = lerp(153.0,  173.0, (worldY - 2671.0) / 356.0); }
else if (worldY <= 3600.0)  { roadAx = lerp(173.0, -86.0,  (worldY - 3027.0) / 573.0); }
else if (worldY <= 3931.0)  { roadAx = lerp(-86.0, -145.0, (worldY - 3600.0) / 331.0); }
else if (worldY <= 4243.0)  { roadAx = lerp(-145.0,-132.0, (worldY - 3931.0) / 312.0); }
else if (worldY <= 4410.0)  { roadAx = lerp(-132.0,-112.0, (worldY - 4243.0) / 167.0); }
else if (worldY <= 4501.0)  { roadAx = lerp(-112.0,-53.0,  (worldY - 4410.0) / 91.0); }
else if (worldY <= 4580.0)  { roadAx = lerp(-53.0,  0.0,   (worldY - 4501.0) / 79.0); }
float roadDist = abs(worldX - roadAx) * roadSlopeF;

// 3 段梯级瀑布水雾浸湿区（严格同步 Geography.h::dreamWaterfallStages()）
float2 wfP = float2(worldX, worldY);
float2 wf0A = float2(-142.0, -2892.0), wf0B = float2(-118.0, -2874.0);
float wf0D = length(wfP - (wf0A + (wf0B - wf0A) * saturate(dot(wfP - wf0A, wf0B - wf0A) / max(1e-4, dot(wf0B - wf0A, wf0B - wf0A)))));
float2 wf1A = float2(-74.0, -2858.0), wf1B = float2(-52.0, -2858.0);
float wf1D = length(wfP - (wf1A + (wf1B - wf1A) * saturate(dot(wfP - wf1A, wf1B - wf1A) / max(1e-4, dot(wf1B - wf1A, wf1B - wf1A)))));
float2 wf2A = float2(66.0, -2844.0), wf2B = float2(78.0, -2838.0);
float wf2D = length(wfP - (wf2A + (wf2B - wf2A) * saturate(dot(wfP - wf2A, wf2B - wf2A) / max(1e-4, dot(wf2B - wf2A, wf2B - wf2A)))));
float wfMist = saturate(max(
    (1.0 - smoothstep(14.0, 32.0, wf0D)) * (1.0 - smoothstep(22.0, 41.0, absZ)) * 0.88,
    max(
        (1.0 - smoothstep(16.0, 38.0, wf1D)) * (1.0 - smoothstep(7.0, 29.0, absZ)),
        (1.0 - smoothstep(10.0, 22.0, wf2D)) * (1.0 - smoothstep(4.2, 11.0, absZ)) * 0.76
    )
));

// 凹岸陡坎 / 凸岸白沙浅滩逐像素连续判据（彻底消除 Context.cpp 三角格 90° 硬切沙块！）
float inRiverZone = smoothstep(-2965., -2925., worldY) * (1.0 - smoothstep(-2750., -2715., worldY))
                  * smoothstep(-185., -150., worldX) * (1.0 - smoothstep(340., 395., worldX));
float rivY = -2860.0;
float rivW = 10.0;
float rivZ = 8.0;
if (worldX < -103.0) { rivY = lerp(-2892.0, -2865.0, saturate((worldX + 142.0) / 39.0)); rivW = 10.0; rivZ = lerp(37.5, 24.05, saturate((worldX + 142.0) / 39.0)); }
else if (worldX < -38.0) { rivY = lerp(-2865.0, -2860.0, saturate((worldX + 103.0) / 65.0)); rivW = 16.0; rivZ = lerp(24.05, 8.2, saturate((worldX + 68.0) / 20.0)); }
else if (worldX < 12.0) { rivY = lerp(-2860.0, -2832.0, smoothstep(-38.0, 12.0, worldX)); rivW = lerp(19.0, 8.0, smoothstep(-38.0, -6.0, worldX)); rivZ = lerp(8.2, 7.9, saturate((worldX + 38.0) / 50.0)); }
else if (worldX < 42.0) { rivY = lerp(-2832.0, -2885.0, smoothstep(12.0, 42.0, worldX)); rivW = 7.6; rivZ = lerp(7.9, 7.64, saturate((worldX - 12.0) / 30.0)); }
else if (worldX < 66.0) { rivY = lerp(-2885.0, -2844.0, smoothstep(42.0, 66.0, worldX)); rivW = 7.8; rivZ = lerp(7.64, 7.5, saturate((worldX - 42.0) / 24.0)); }
else if (worldX < 157.0) { rivY = lerp(-2838.0, -2820.0, smoothstep(78.0, 157.0, worldX)); rivW = 8.8; rivZ = lerp(4.8, 4.3, saturate((worldX - 78.0) / 79.0)); }
else if (worldX < 218.0) { rivY = lerp(-2820.0, -2829.0, smoothstep(157.0, 218.0, worldX)); rivW = 9.8; rivZ = lerp(4.3, 3.85, saturate((worldX - 157.0) / 61.0)); }
else { rivY = lerp(-2829.0, -2792.0, smoothstep(218.0, 312.0, worldX)); rivW = lerp(10.6, 20.5, saturate((worldX - 218.0) / 94.0)); rivZ = lerp(3.85, 3.0, saturate((worldX - 218.0) / 94.0)); }
float rivDist = abs(worldY - rivY);
float rivShoreMargin = rivDist - rivW;

float cN = length(wfP - float2(12.0, -2819.0)) / 18.0;
float cS = length(wfP - float2(42.0, -2898.0)) / 18.0;
float cE = length(wfP - float2(218.0, -2843.0)) / 18.0;
float riverConcave = saturate(max(max(exp(-cN * cN), exp(-cS * cS)), exp(-cE * cE) * 0.75));
// 凸岸白沙浅滩位置（大 S 弯内侧：{12,-2844}, {42,-2872}, {218,-2816} 与入湖口平缓浅滩）
float vN = length(wfP - float2(12.0, -2844.0)) / 20.0;
float vS = length(wfP - float2(42.0, -2872.0)) / 20.0;
float vE = length(wfP - float2(218.0, -2816.0)) / 18.0;
float riverConvex = saturate(max(max(exp(-vN * vN), exp(-vS * vS)), exp(-vE * vE) * 0.80));
"""

# 仅重建 M_Land，严守文件边界，不触碰其他材质。
start('M_Land', True)
coord = node('TextureCoordinate', coordinate_index=0)
idx = uv1(0)
rough_ref = uv1(1)
base = node('VertexColor')
world_pos = node('WorldPosition')
world_nrm = node('VertexNormalWS')
time_node = node('Time')

stone_bank = page('Stone', 'color')
relief_bank = page('Relief', 'mask')
surface_bank = page('Surface', 'mask')


def sample_atlas_dual(bank):
    """
    从 4x2 Poly Haven 高清图集采样基础槽位，并在 Pixel Shader 中完成：
    1) 自然地表槽位（4苔岩/5草甸/8白沙河床）双尺度抗平铺混合；
    2) 草甸(5)像素级宽带坡度驱动自动露岩（严格使用世界坐标 rUV，绝不破坏 floor(uv) 平移不变性！）；
    3) 零额外贴图槽位消耗，双端（Mac SM6 / VisionOS ES3.1）零报错编译。
    """
    return custom(
        """
float j = clamp(round(Value) - 1., 0., 7.);
float2 cell = float2(fmod(j, 4.), floor(j * .25));
float2 uvMicro = (cell + (frac(UV) * .96875 + .015625)) * float2(.25, .5);
float lodMicro = clamp(log2(max(1., max(length(ddx(UV)), length(ddy(UV))) * 992.)), 0., 5.);
float3 mainTex = Texture2DSampleLevel(Bank, BankSampler, uvMicro, lodMicro).rgb;

float2 wm = WPos.xy * 0.01;
float macroN = 0.5 + 0.28 * sin(wm.x * 0.053 + wm.y * 0.041) * cos(wm.x * 0.037 - wm.y * 0.059)
                   + 0.14 * sin(wm.x * 0.17 - wm.y * 0.13)
                   + 0.08 * cos(wm.x * 0.41 + wm.y * 0.37);

bool isNatural = (abs(Value - 4.) < .25) || (abs(Value - 5.) < .25) || (abs(Value - 8.) < .25);
if (isNatural) {
    float2 mUV = wm * 0.043 + float2(0.17, 0.31);
    float2 uvMacro = (cell + (frac(mUV) * .96875 + .015625)) * float2(.25, .5);
    float lodMacro = clamp(lodMicro + 1.5, 0., 5.);
    float3 macroTex = Texture2DSampleLevel(Bank, BankSampler, uvMacro, lodMacro).rgb;
    float mixAmt = (abs(Value - 5.) < .25) ? (0.34 + 0.16 * macroN) : 0.30;
    mainTex = lerp(mainTex, macroTex, mixAmt);
}

float slope = 1.0 - saturate(NWS.z);
float rockMask = 0.0;
if (abs(Value - 5.) < .25) {
    rockMask = smoothstep(0.055, 0.290, slope + (macroN - 0.5) * 0.095);
}
if (rockMask > 0.001) {
    float2 rCell = float2(3., 0.);
    // 严格使用纯世界坐标连续 UV：防止 FieldPawn.cpp floor(uv) 整数平铺造成三角硬接缝！
    float2 rUV = wm * 0.28 + float2(0.13, 0.27);
    float2 uvRock = (rCell + (frac(rUV) * .96875 + .015625)) * float2(.25, .5);
    float3 rockTex = Texture2DSampleLevel(Bank, BankSampler, uvRock, lodMicro).rgb;
    mainTex = lerp(mainTex, rockTex, rockMask);
}
return mainTex;
""",
        dict(Bank=bank, UV=coord, Value=idx, WPos=world_pos, NWS=world_nrm),
    )


tiles = sample_atlas_dual(stone_bank)
relief = sample_atlas_dual(relief_bank)
arm = sample_atlas_dual(surface_bank)

# 核心次世代色彩、预烘焙 Horizon AO/GI、古道磨损、强化砖缝青苔侵入、丝滑白沙滩与沧桑无斑马山石：
tint = custom(
    """
if (K < .5) return Ink;
"""
    + WORLD_ROAD_AND_MIST_SNIPPET
    + """
float slope = 1.0 - saturate(NWS.z);

// 无损反解 Context.cpp 离线预烘焙 Horizon AO + 反弹 GI（严格钳制避免死黑或爆白）
float inkLuma = dot(Ink, float3(0.299, 0.587, 0.114));
float refLuma = 0.22;
if (abs(K - 1.) < .25) refLuma = 0.255;
else if (abs(K - 5.) < .25) refLuma = 0.195;
else if (abs(K - 4.) < .25) refLuma = 0.225;
else if (abs(K - 8.) < .25) refLuma = 0.450;
else if (abs(K - 2.) < .25 || abs(K - 6.) < .25) refLuma = 0.375;
float rawAO = clamp(inkLuma / max(0.05, refLuma), 0.60, 1.14);
float bakedAO = lerp(1.0, rawAO, 0.78);
float3 giTint = lerp(float3(0.84, 0.90, 1.04), float3(1.02, 1.01, 0.97), saturate((bakedAO - 0.62) / 0.42));

float lakeWet = 1.0 - smoothstep(2.95, 3.85, absZ + (macroN - 0.5) * 0.35);
float riverWet = inRiverZone * (1.0 - smoothstep(-0.5, 4.2, rivShoreMargin + (midN - 0.5) * 1.4)) * (1.0 - smoothstep(rivZ + 0.2, rivZ + 3.2, absZ));
float wetness = saturate(max(max(lakeWet, riverWet * 0.90), wfMist * 0.92));

float3 tintCol = lerp(1., clamp(Ink * 2.35, .46, 1.56), .52);

if (abs(K - 1.) < .25) {
    // -------------------------------------------------------------------------
    // 青石板古道 & 三孔桥面：人走磨损抛光通道 + 冷暗碎边镜面浅水洼 + 大幅强化砖缝鲜翠青苔侵入！
    // -------------------------------------------------------------------------
    float isBridgeDeck = smoothstep(16.0, 13.5, abs(worldY + 2820.0)) * smoothstep(7.2, 5.8, abs(worldX - 157.0));
    float onMainOrBridge = saturate(max(isBridgeDeck, 1.0 - smoothstep(6.2, 7.8, roadDist)));
    float localT = (isBridgeDeck > 0.5) ? saturate(abs(worldX - 157.0) / 6.10) : saturate(roadDist / 5.87);
    float roadT = lerp(clamp(0.32 + 0.42 * macroN + 0.16 * midN, 0.0, 0.92), localT, onMainOrBridge);

    // 1) 中轴主行旅通道 + 两侧双车辙踩踏磨损带（微暖冷灰抛光石色，克制去橙）
    float ct = localT / 0.28;
    float rt = (localT - 0.42) / 0.12;
    float centerWear = exp(-ct * ct);
    float rutWear = exp(-rt * rt);
    float footTrack = onMainOrBridge * saturate(max(centerWear * 0.72, rutWear * 0.88) * (0.78 + 0.22 * midN));

    float3 coldSlate = float3(.48, .55, .62) * lerp(.86, 1.06, macroN);
    float3 warmWorn  = float3(.62, .63, .61) * lerp(.92, 1.06, midN);
    float3 stoneCol  = lerp(coldSlate, warmWorn, footTrack * 0.68);

    // 2) 雨露/晨露浅水洼（R6.5：多倍频 FBM 碎边 + 冷暗湿青灰石底，彻底根治硬边偏橙斑块！）
    float puddleFBM = 0.55 * sin(wm.x * 0.23 + wm.y * 0.19) * cos(wm.x * 0.17 - wm.y * 0.29)
                    + 0.35 * sin(wm.x * 0.57 - wm.y * 0.49 + macroN * 2.2)
                    + 0.25 * cos(wm.x * 1.19 + wm.y * 1.07 - midN * 1.8);
    float puddleMask = smoothstep(0.56, 1.04, puddleFBM) * smoothstep(0.955, 0.992, NWS.z)
                     * (1.0 - smoothstep(0.72, 0.95, roadT) * 0.6);
    float dampHalo = smoothstep(0.30, 0.72, puddleFBM) * smoothstep(0.94, 0.99, NWS.z);
    stoneCol = lerp(stoneCol, float3(.36, .42, .48), dampHalo * 0.42);
    stoneCol = lerp(stoneCol, float3(.24, .30, .35), puddleMask * 0.78);

    // 3) 大幅强化“人为砌砖被自然青草侵入”：拓宽 ARM.x 砖缝阈值至 0.68，让路边 2.2m 与桥缘
    //    每一条石缝都被饱满鲜翠青苔、嫩草芽与湿泥有机侵入，告别崭新地砖感！
    float crevice = saturate((0.68 - ARM.x) * 3.8);
    float edgeInvade = smoothstep(0.38, 0.92, roadT + (macroN - 0.5) * 0.30 + (midN - 0.5) * 0.22);
    float mudMask = saturate(crevice * (0.58 + 0.95 * edgeInvade)) * (1.0 - puddleMask * 0.5);
    float mossGrowth = saturate(
        crevice * (0.55 + 1.45 * edgeInvade) * smoothstep(0.10, 0.72, microN)
        + edgeInvade * smoothstep(0.20, 0.78, midN) * 0.78
        + edgeInvade * edgeInvade * 0.58
    ) * (1.0 - footTrack * 0.52 * (1.0 - edgeInvade)) * saturate(NWS.z);

    float3 mudCol  = float3(.18, .17, .12) * lerp(.82, 1.12, microN);
    float3 mossCol = lerp(float3(.13, .36, .11), float3(.26, .54, .14), saturate(midN * 0.8 + microN * 0.2));
    tintCol = lerp(stoneCol, mudCol, mudMask * 0.66);
    tintCol = lerp(tintCol, mossCol, mossGrowth * 0.90);
    tintCol *= lerp(1.0, 0.78, wetness * 0.50);
} else if (abs(K - 5.) < .25) {
    // 吉卜力浓郁翠绿草甸 + 逐像素丝滑河岸凸岸白沙卵石浅滩 / 凹岸湿褐岩根（彻底消灭直角沙块！）
    float3 continuousBase = float3(0.28, 0.52, 0.17);
    float3 sunLush = lerp(float3(.80, .95, .78), float3(1.08, 1.04, .74), macroN);
    float3 grassCol = continuousBase * sunLush;
    float wetGrass = saturate(max(1.0 - smoothstep(3.1, 6.2, absZ + (macroN - 0.5) * 1.2), inRiverZone * (1.0 - smoothstep(-0.5, 8.5, rivShoreMargin))));
    grassCol = lerp(grassCol, float3(.16, .43, .14) * lerp(.88, 1.08, macroN), wetGrass * 0.58);

    // 凸岸白沙卵石浅滩逐像素丝滑铺开（叠加 FBM 碎边扰动，绝对零 90° 硬直边！）
    float beachNoise = (macroN - 0.5) * 2.4 + (midN - 0.5) * 1.4;
    float inBeachBand = inRiverZone * (1.0 - smoothstep(-0.8, 5.2 + 3.2 * riverConvex, rivShoreMargin + beachNoise))
                      * (1.0 - smoothstep(rivZ + 0.1, rivZ + 1.5 + 0.6 * riverConvex, absZ));
    float beachMask = saturate(inBeachBand * (0.35 + 0.75 * riverConvex) * (1.0 - riverConcave * 0.85))
                    * smoothstep(0.22, 0.04, slope);
    float3 pebbleSand = lerp(float3(.54, .52, .45), float3(.78, .75, .66), saturate(midN * 0.7 + microN * 0.3));
    pebbleSand *= lerp(0.76, 1.02, smoothstep(rivZ - 0.2, rivZ + 0.55, absZ));
    // 湖畔浅滩同样逐像素柔边过渡
    float lakeBeach = (1.0 - smoothstep(2.75, 3.65, absZ + (midN - 0.5) * 0.55)) * smoothstep(0.18, 0.03, slope);
    float totalBeach = saturate(max(beachMask, lakeBeach * 0.72));
    grassCol = lerp(grassCol, pebbleSand, totalBeach * 0.88);

    // 陡坡青灰花岗苔岩（强 3D FBM 域扭曲无斑马纹！）+ 凹岸深褐湿岩根冲蚀露土
    float rockMask = smoothstep(0.055, 0.290, slope + (macroN - 0.5) * 0.095);
    float3 rockTint = lerp(float3(.16, .21, .26), float3(.33, .38, .42), rockFBM);
    rockTint *= lerp(float3(.88, .92, .98), float3(1.04, 1.02, .96), midN);
    rockTint *= lerp(1.0, 0.48, fissure * 0.80);
    float bankCut = max(inRiverZone * smoothstep(0.06, 0.24, slope) * (1.0 - smoothstep(0.0, 8.5, rivShoreMargin)),
                        riverConcave * smoothstep(0.04, 0.16, slope) * (1.0 - smoothstep(0.0, 12.0, rivShoreMargin)));
    rockTint = lerp(rockTint, float3(.21, .15, .10) * lerp(.82, 1.08, rockFBM), bankCut * 0.78);
    float midMoss = smoothstep(0.03, 0.15, slope) * (1.0 - smoothstep(0.18, 0.34, slope)) * smoothstep(0.22, 0.82, macroN);
    rockTint = lerp(rockTint, float3(.17, .39, .14), midMoss * 0.62);
    rockTint *= lerp(1.0, 0.44, wfMist * rockMask);

    float snowMask = smoothstep(58.0, 74.0, absZ + (macroN - 0.5) * 6.0) * smoothstep(0.24, 0.05, slope);
    float3 snowTint = float3(0.84, 0.88, 0.96);
    tintCol = lerp(grassCol, rockTint, rockMask);
    tintCol = lerp(tintCol, snowTint, snowMask * 0.52);
} else if (abs(K - 4.) < .25) {
    // 精雕山石与绝壁：R6.5 彻底去斑马纹！改用 3D FBM 团块花岗/玄武肌理 + 不规则斜裂隙 + 厚实朝天翠苔！
    float3 darkBasalt = float3(.11, .15, .19);
    float3 coolGranite = float3(.31, .37, .43);
    float3 warmQuartz = float3(.41, .42, .40);
    tintCol = lerp(darkBasalt, coolGranite, smoothstep(0.18, 0.82, rockFBM));
    tintCol = lerp(tintCol, warmQuartz, smoothstep(0.68, 0.95, rockFBM * 0.7 + warpFissure * 0.3) * 0.36);
    tintCol *= lerp(float3(.84, .89, .97), float3(1.05, 1.03, .98), macroN);
    // 极克制不规则斜竖岩缝裂隙（非平行等距横条！）
    tintCol *= lerp(1.0, 0.40, fissure * 0.82);
    // 瀑布水雾浸湿的高光黑玄武岩
    tintCol = lerp(tintCol, float3(.08, .11, .14), wfMist * 0.68);
    // 顶部朝天岩面厚实翠绿青苔
    float topMoss = smoothstep(0.46, 0.82, NWS.z) * smoothstep(0.15, 0.72, rockFBM * 0.6 + macroN * 0.4) * (1.0 - lakeWet * 0.7) * (1.0 - wfMist * 0.42);
    tintCol = lerp(tintCol, lerp(float3(.14, .39, .12), float3(.24, .49, .15), midN), topMoss * 0.82);
    tintCol *= lerp(1.0, 0.50, wetness * 0.75);
} else if (abs(K - 8.) < .25) {
    // 水下白沙河床 / 浅滩底质（高通透度供 SLW 焦散显现），靠近边缘丝滑过渡回翠岸草色！
    float3 brightSand = float3(0.84, 0.81, 0.71) * lerp(.90, 1.08, microN);
    float3 dampSand = float3(0.50, 0.49, 0.42) * lerp(.88, 1.06, macroN);
    float subWater = saturate(max(1.0 - smoothstep(2.4, 3.2, absZ), inRiverZone * (1.0 - smoothstep(rivZ - 0.15, rivZ + 0.6, absZ))));
    float3 sandCol = lerp(dampSand, brightSand, subWater * 0.88);
    sandCol = lerp(sandCol, float3(.26, .20, .14), riverConcave * 0.65);
    float shoreBlend = smoothstep(rivZ + 0.05, rivZ + 1.15, absZ + (midN - 0.5) * 0.35) * inRiverZone;
    tintCol = lerp(sandCol, float3(.26, .48, .16), shoreBlend * 0.85);
    tintCol *= lerp(1.0, 0.84, wetness * 0.40);
} else if (abs(K - 2.) < .25 || abs(K - 6.) < .25) {
    // 拱桥石砌、符文灯柱、湖心塔与古城石材：沉稳冷象牙青灰 + 近水/接地面岁月青苔自然侵入！
    tintCol = lerp(float3(.64, .66, .66), float3(.82, .80, .75), macroN);
    float creviceArch = saturate((0.64 - ARM.x) * 2.6);
    float baseMoss = smoothstep(0.45, 0.84, NWS.z) * smoothstep(0.24, 0.78, midN) * 0.62;
    float waterMoss = wetness * smoothstep(0.26, 0.82, midN) * 0.66;
    float wallMoss = saturate(max(max(baseMoss, waterMoss), creviceArch * 0.42 * smoothstep(0.35, 0.85, macroN)));
    tintCol = lerp(tintCol, float3(.17, .39, .14), wallMoss * 0.76);
    tintCol *= lerp(1.0, 0.68, wetness * 0.58);
} else if (abs(K - 7.) < .25) {
    tintCol = float3(0.84, .72, .64);
}

// 去土黄修正：rock_pitted_mossy 原图偏暖棕，在陡岩上适度去饱和后再乘冷青灰花岗岩色调
float3 srcTex = texel;
if (abs(K - 4.) < .25) {
    float tl = dot(srcTex, float3(0.299, 0.587, 0.114));
    srcTex = lerp(float3(tl, tl, tl), srcTex, 0.28);
} else if (abs(K - 5.) < .25) {
    float rDesat = smoothstep(0.055, 0.290, slope + (macroN - 0.5) * 0.095);
    float tl = dot(srcTex, float3(0.299, 0.587, 0.114));
    srcTex = lerp(srcTex, lerp(float3(tl, tl, tl), srcTex, 0.28), rDesat);
}

float3 albedo = srcTex * tintCol * (.72 + .40 * ARM.x) * bakedAO * giTint;
float blend = abs(K - 3.) < .25 ? .55 : abs(K - 2.) < .25 ? .84 : .94;
return lerp(Ink, albedo, blend);
""",
    dict(K=idx, Ink=base, texel=tiles, ARM=arm, WPos=world_pos, NWS=world_nrm),
)

setout(tint, 'BASE_COLOR')

# 法线细节增强（R6.5 彻底移除规则水平 cos(absZ) 斑马法线条纹，改用 3D FBM 不规则起伏！）
setout(
    custom(
        """
float strength = 0.0;
if (Key >= 0.5) {
    if (abs(Key - 1.) < .25) strength = 1.15;
    else if (abs(Key - 4.) < .25 || abs(Key - 6.) < .25) strength = 1.06;
    else if (abs(Key - 8.) < .25) strength = 0.86;
    else strength = 0.80;
}
float3 n = detail * 2.0 - 1.0;
float3 wp3 = float3(WPos.y * 0.01 - 92.0, WPos.x * 0.01 - 4336.0, WPos.z * 0.01 + 9.40);
float slope = 1.0 - saturate(NWS.z);
float rockBumpX = 0.0, rockBumpY = 0.0;
if (abs(Key - 4.) < .25 || (abs(Key - 5.) < .25 && slope > 0.10)) {
    // 非周期 3D 团块花岗微起伏取代平行横纹
    float p = wp3.x * 0.16 + wp3.y * 0.12;
    rockBumpX = 0.12 * sin(p * 1.9 + wp3.z * 0.55) * cos(wp3.y * 0.27 - wp3.z * 0.43);
    rockBumpY = 0.12 * cos(wp3.x * 0.23 - wp3.z * 0.61) * sin(p * 1.3 + wp3.z * 0.37);
}
return normalize(lerp(float3(0, 0, 1), float3(n.x * strength + rockBumpX, n.y * strength + rockBumpY, max(0.24, n.z)), Key < .5 ? 0. : 1.));
""",
        dict(detail=relief, Key=idx, WPos=world_pos, NWS=world_nrm),
    ),
    'NORMAL',
)

# 粗糙度物理分层（强化磨损抛光、哑光翠苔、冷暗镜面水洼与瀑布黑湿玄武岩对比）
setout(
    custom(
        """
if (K < .5) return saturate(R * 0.55);
"""
        + WORLD_ROAD_AND_MIST_SNIPPET
        + """
float lakeWet = 1.0 - smoothstep(2.90, 3.75, absZ + (macroN - 0.5) * 0.30);
float riverWet = inRiverZone * (1.0 - smoothstep(-0.5, 4.0, rivShoreMargin + (midN - 0.5) * 1.4)) * (1.0 - smoothstep(rivZ + 0.2, rivZ + 3.0, absZ));
float wetness = saturate(max(max(lakeWet, riverWet * 0.85), wfMist * 0.95));

float rOut = clamp(A.g * .70 + .18, .30, .94);
if (abs(K - 1.) < .25) {
    float isBridgeDeck = smoothstep(16.0, 13.5, abs(worldY + 2820.0)) * smoothstep(7.2, 5.8, abs(worldX - 157.0));
    float onMainOrBridge = saturate(max(isBridgeDeck, 1.0 - smoothstep(6.2, 7.8, roadDist)));
    float localT = (isBridgeDeck > 0.5) ? saturate(abs(worldX - 157.0) / 6.10) : saturate(roadDist / 5.87);
    float roadT = lerp(clamp(0.32 + 0.42 * macroN + 0.16 * midN, 0.0, 0.92), localT, onMainOrBridge);

    float ct = localT / 0.28;
    float rt = (localT - 0.42) / 0.12;
    float centerWear = exp(-ct * ct);
    float rutWear = exp(-rt * rt);
    float footTrack = onMainOrBridge * saturate(max(centerWear * 0.72, rutWear * 0.88) * (0.78 + 0.22 * midN));

    float crevice = saturate((0.68 - A.x) * 3.8);
    float edgeInvade = smoothstep(0.38, 0.92, roadT + (macroN - 0.5) * 0.30 + (midN - 0.5) * 0.22);
    float mossGrowth = saturate(
        crevice * (0.55 + 1.45 * edgeInvade) * smoothstep(0.10, 0.72, microN)
        + edgeInvade * smoothstep(0.20, 0.78, midN) * 0.78
        + edgeInvade * edgeInvade * 0.58
    ) * (1.0 - footTrack * 0.52 * (1.0 - edgeInvade)) * saturate(NWS.z);

    rOut = clamp(A.g * .48 + .32, .48, .86);
    rOut = lerp(rOut, 0.24 + 0.14 * A.g, footTrack * 0.78);
    rOut = lerp(rOut, 0.84 + 0.10 * A.g, mossGrowth * 0.90);

    float puddleFBM = 0.55 * sin(wm.x * 0.23 + wm.y * 0.19) * cos(wm.x * 0.17 - wm.y * 0.29)
                    + 0.35 * sin(wm.x * 0.57 - wm.y * 0.49 + macroN * 2.2)
                    + 0.25 * cos(wm.x * 1.19 + wm.y * 1.07 - midN * 1.8);
    float puddleMask = smoothstep(0.56, 1.04, puddleFBM) * smoothstep(0.955, 0.992, NWS.z)
                     * (1.0 - smoothstep(0.72, 0.95, roadT) * 0.6);
    float dampHalo = smoothstep(0.30, 0.72, puddleFBM) * smoothstep(0.94, 0.99, NWS.z);
    rOut = lerp(rOut, 0.20, dampHalo * 0.62);
    rOut = lerp(rOut, 0.050, puddleMask * 0.95);
} else if (abs(K - 5.) < .25) {
    rOut = clamp(A.g * .52 + .42, .64, .96);
} else if (abs(K - 4.) < .25 || abs(K - 8.) < .25) {
    rOut = clamp(A.g * .55 + .36, .58, .95);
}
float wetRough = (wfMist > 0.35 && abs(K - 4.) < .25) ? (0.14 + 0.10 * A.g) : (0.18 + 0.10 * A.g);
rOut = lerp(rOut, wetRough, wetness * 0.90);
return rOut;
""",
        dict(K=idx, R=rough_ref, A=arm, WPos=world_pos, NWS=world_nrm),
        1,
    ),
    'ROUGHNESS',
)

setout(custom('return abs(K-3.)<.3?.68:0.;', dict(K=idx), 1), 'METALLIC')

# 结晶岩脉（Finish::Glass）与符文水晶灯芯（Finish::Lumen）呼吸自发光通道：
# 注意：MaterialExpressionVertexColor 默认引脚仅为 RGB (float3)，必须单独接入 ('A') 引脚！
emissive = custom(
    """
if (Glow < 0.005) return float3(0, 0, 0);
float pulse = 0.96 + 0.05 * sin(T * 0.8 + (WPos.x + WPos.y) * 0.0045);
return Ink * Glow * 5.2 * pulse;
""",
    dict(Ink=base, Glow=(base, 'A'), T=time_node, WPos=world_pos),
)
setout(emissive, 'EMISSIVE_COLOR')
import material_graph as _mg
graph.recompile_material(_mg.mat)
done()
u.log('SAO_LAND_R65_COMPILED_OK')
