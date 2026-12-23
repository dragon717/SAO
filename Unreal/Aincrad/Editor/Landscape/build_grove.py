"""生成梦幻国度次世代植被主材质 M_Grove（双端兼容 Mac Metal SM6 与 VisionOS ES3.1）。

R2 精修原因：
1) 根治 R1 树干/草海/针叶“荧光过曝发白”症结：上一轮对 T_Grove.png 叠加了 1.48x/2.35x 线性提亮
   与 1.18x 强次表面倍率，冲破 PBR 物理反照率上限导致松柏变薄荷糖、草海变荧光黄绿、樱花洗白；
   本轮严格回归真实物理 PBR 反照率区间（绿叶线性 0.04~0.20、樱粉 0.25~0.58、鎏金 0.25~0.58），
   使树冠饱满浓郁、阴暗面丝绒深邃、逆光边缘晶莹通透。
2) 保留 UE 原生 MSM_TwoSidedFoliage + SubsurfaceColor，但将透光倍率收敛到物理合理的 0.20..0.48，
   并大幅压低常规叶片阴影托底自发光（0.036 -> 0.008），彻底告别粉白塑料感，把立体明暗交给 Lumen GI。
3) 收敛 GlowFlora 荧光蕈白天亮度（0.55 -> 0.14），仅在黄昏（TwilightGlow=1）绽放迷人呼吸微光。
4) 保持根部 UV1.x <= 0.001 严格锁地的 5 级风场 WPO（纯代数，Mac SM6 与 VisionOS 零报错）。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *

folder('/Game/Runtime/Landscape')


def tex(name, kind):
    return texture(here / ('T_' + name + '.png'), 'T_' + name, kind)


start('M_Grove', True)
# 启用真实双面植被次表面散射着色模型（MSM_TwoSidedFoliage）与 Alpha Coverage Mip 缩放
settings(
    __import__('material_graph').mat,
    blend_mode=u.BlendMode.BLEND_MASKED,
    shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,
    opacity_mask_clip_value=0.35,
)

leaves = tex('Grove', 'color')
try:
    settings(
        leaves,
        do_scale_mips_for_alpha_coverage=True,
        alpha_coverage_thresholds=u.Vector4(0, 0, 0, 0.35),
    )
    save(leaves)
except Exception as err:
    u.log_warning('Grove alpha coverage ' + str(err))

leaf = sampler(leaves)
vcol = node('VertexColor')
uv0_node = node('TextureCoordinate', coordinate_index=0)
uv1_node = node('TextureCoordinate', coordinate_index=1)
time_node = node('Time')
world_pos = node('WorldPosition')
cam_pos = node('CameraPositionWS')
normal_ws = node('VertexNormalWS')

wind_strength = node('ScalarParameter', parameter_name='WindStrength', default_value=1.0)
wind_dir = node(
    'VectorParameter',
    parameter_name='WindDir',
    default_value=u.LinearColor(0.82, 0.57, 0.0, 0.0),
)
twilight_glow = node('ScalarParameter', parameter_name='TwilightGlow', default_value=0.25)
time_mood = node('ScalarParameter', parameter_name='TimeMood', default_value=1.0)

# 1. 基础反照率（严格物理 PBR 区间，彻底根治荧光过亮与洗白）：
#    - Mode 0 (A < 0.12): 树皮，忠实呈现沉稳暖褐木纹肌理；
#    - Mode 1 (0.12..0.38): 苍翠古树/松柏/灌丛/芦苇，回归浓郁翡翠与深青松绿；
#    - Mode 2 (0.38..0.62): 樱粉花瀑/鎏金圣树，仅取图集叶片明暗骨架并做饱满梦幻重染；
#    - Mode 3 (0.62..0.88): 纯几何丝绒草海/四色花海/小花簇垂樱/浮水莲叶（UV0.x < -0.5）；
#    - Mode 4 (A >= 0.88): 荧光蕈与发光水晶草基底色。
base_color = custom(
    """
float mode = VColA;
if (UV0.x < -0.5) {
    // 纯几何草叶、花瓣与垂樱小花簇：细腻中央叶脉渐变，严格限幅防高光冲白
    float across = frac(UV0.x);
    float vein = 0.88 + 0.18 * (1.0 - abs(across * 2.0 - 1.0));
    return clamp(VCol * vein, 0.0, 0.68);
}
if (mode < 0.12) {
    // 树皮：忠实保留 T_Grove 纵向木纹，沉稳自然不发黑也不惨白
    return clamp(LeafRGB * VCol * 1.15, 0.0, 0.28);
}
float leafLum = dot(LeafRGB, float3(0.26, 0.64, 0.10));
if (mode < 0.38) {
    // 苍翠古树 / 高山松柏 / 芦苇：收敛亮度倍率，消除 R1 薄荷糖/荧光黄绿失真
    float detail = clamp(pow(max(leafLum, 0.005), 0.56) * 0.78, 0.20, 0.58);
    float3 lifted = lerp(float3(detail, detail, detail), LeafRGB * 1.32, 0.44);
    return clamp(lifted * VCol * 1.32, 0.0, 0.36);
}
// 樱粉花瀑古树 / 鎏金圣树：饱满柔润的花瓣明暗起伏，绝不洗白成纸片
float fantasyDetail = clamp(pow(max(leafLum, 0.005), 0.50) * 1.08, 0.38, 0.88);
return clamp(VCol * fantasyDetail * 1.12, 0.0, 0.62);
""",
    dict(LeafRGB=leaf, VCol=vcol, VColA=(vcol, 'A'), UV0=uv0_node),
    3,
)
setout(base_color, 'BASE_COLOR')

# 2. 不透明遮罩（OPACITY_MASK）：纯几何草叶/花瓣/垂樱花簇/浮莲绕过图集裁剪
opacity_mask = custom(
    """
return (UV0.x < -0.5) ? 1.0 : LeafA;
""",
    dict(UV0=uv0_node, LeafA=(leaf, 'A')),
    1,
)
setout(opacity_mask, 'OPACITY_MASK')

# 3. 物理收敛的双面植被次表面散射（SUBSURFACE_COLOR）：
#    仅在逆光叶片与花瓣边缘透出晶莹暖绿/蜜桃樱粉/琉璃金光泽，不再让整片树冠自我泛白发光。
subsurface_color = custom(
    """
float mode = VColA;
if (mode < 0.12 && UV0.x >= -0.5) {
    return float3(0.0, 0.0, 0.0);
}
float tip = (UV0.x < -0.5) ? saturate(UV0.y) : saturate(UV1.x * 0.85);
if (mode >= 0.88) {
    return BaseCol * 0.65;
}
float warmRatio = saturate((BaseCol.r - BaseCol.g * 0.72) * 2.8);
float3 emeraldSSS = float3(0.95, 1.24, 0.42);
float3 blossomSSS = float3(1.18, 0.82, 0.76);
float3 sssTint = lerp(emeraldSSS, blossomSSS, warmRatio);
float moodGain = (TimeMood > 2.5) ? 0.58 : ((TimeMood < 1.5) ? 1.10 : 0.90);
return BaseCol * sssTint * lerp(0.18, 0.46, tip) * moodGain;
""",
    dict(BaseCol=base_color, VColA=(vcol, 'A'), UV0=uv0_node, UV1=uv1_node, TimeMood=time_mood),
    3,
)
setout(subsurface_color, 'SUBSURFACE_COLOR')

# 4. 丝绒粗糙度与细腻高光：树皮干涩哑光，叶片带微弱蜡质反光，浮莲带清润水泽感
rough_node = custom(
    """
float mode = VColA;
if (mode < 0.12 && UV0.x >= -0.5) return 0.90;
float tier = floor(UV1.y + 0.0001);
if (tier >= 4.5 && mode < 0.88) return 0.40;
if (mode >= 0.88) return 0.38;
float tip = (UV0.x < -0.5) ? saturate(UV0.y) : saturate(UV1.x * 0.80);
return clamp(lerp(0.84, 0.58, tip), 0.52, 0.88);
""",
    dict(VColA=(vcol, 'A'), UV0=uv0_node, UV1=uv1_node),
    1,
)
setout(rough_node, 'ROUGHNESS')

spec_node = custom(
    """
float mode = VColA;
if (mode < 0.12 && UV0.x >= -0.5) return 0.12;
float tier = floor(UV1.y + 0.0001);
if (tier >= 4.5 && mode < 0.88) return 0.46;
return 0.22;
""",
    dict(VColA=(vcol, 'A'), UV0=uv0_node, UV1=uv1_node),
    1,
)
setout(spec_node, 'SPECULAR')

# 5. 自发光通道：
#    - 常规草木极低托底（0.008），彻底消除粉白灰雾发平观感，还给林冠浓郁的立体明暗层次；
#    - 荧光蕈与发光水晶草白天克制（0.14），黄昏秘境绽放迷人幽蓝/翡翠/暖金微光（1.55）。
emissive_node = custom(
    """
float mode = VColA;
if (mode >= 0.88) {
    float phase = frac(UV1.y) * 6.2831853;
    float breath = 0.86 + 0.14 * sin(TimeSec * 0.82 + phase + dot(WorldPos.xy * 0.004, float2(1.3, 1.7)));
    float glowGain = lerp(0.14, 1.55, saturate(TwilightGlow));
    return VCol * glowGain * breath;
}
if (mode < 0.12 && UV0.x >= -0.5) {
    return float3(0.0, 0.0, 0.0);
}
float shadowLift = lerp(0.008, 0.002, saturate(TwilightGlow));
return BaseCol * shadowLift;
""",
    dict(
        BaseCol=base_color,
        VCol=vcol,
        VColA=(vcol, 'A'),
        UV0=uv0_node,
        UV1=uv1_node,
        TimeSec=time_node,
        WorldPos=world_pos,
        TwilightGlow=twilight_glow,
    ),
    3,
)
setout(emissive_node, 'EMISSIVE_COLOR')

# 6. 分级动态风场 WPO（单位：UE 厘米；根部 UV1.x <= 0.001 严格锁死零滑移）
wpo_code = """
float w = UV1.x;
if (w <= 0.001) return float3(0.0, 0.0, 0.0);

float tier = floor(UV1.y + 0.0001);
float phase = frac(UV1.y) * 6.2831853;
float camDistM = length(WorldPos - CamPos) * 0.01;
float strength = clamp(WindStrength, 0.25, 3.0);

float2 dir2 = normalize(float2(WindDir.x, WindDir.y) + float2(0.0001, 0.0));
float2 perp2 = float2(-dir2.y, dir2.x);
float2 posM = WorldPos.xy * 0.01;
float spatial = dot(posM, dir2);

float gust = 0.60 + 0.40 * sin(TimeSec * 0.72 - spatial * 0.082 + phase * 0.42);
float3 disp = float3(0.0, 0.0, 0.0);

if (tier < 1.5) {
    float fadeMain = 1.0 - smoothstep(180.0, 320.0, camDistM);
    float fadeFlutter = 1.0 - smoothstep(85.0, 175.0, camDistM);
    float swayFreq = tier < 0.5 ? 1.18 : 1.02;
    float swayAmp = tier < 0.5 ? 20.0 : 15.5;
    float sway = sin(TimeSec * swayFreq - spatial * 0.10 + phase) * swayAmp * w * gust * fadeMain;
    float crossSway = sin(TimeSec * 0.85 + phase * 1.7 + spatial * 0.08) * 7.2 * w * fadeMain;
    float flutter = sin(TimeSec * 3.8 + dot(WorldPos * 0.045, float3(1.6, 2.2, 1.3)) + phase * 2.5)
                  * 2.4 * w * gust * fadeFlutter;
    float2 horiz = dir2 * sway + perp2 * crossSway;
    disp = float3(horiz.x, horiz.y, -abs(sway) * 0.08) + NormalWS * flutter;
} else if (tier < 2.5) {
    float fadeGrass = 1.0 - smoothstep(46.0, 96.0, camDistM);
    float wave1 = sin(TimeSec * 2.65 - spatial * 0.38 + phase * 0.32);
    float wave2 = sin(TimeSec * 4.45 - spatial * 0.86 + phase * 1.18);
    float bend = (7.2 * gust + (8.2 * wave1 + 3.2 * wave2)) * w * fadeGrass;
    float side = sin(TimeSec * 3.05 + phase * 1.85) * 2.4 * w * fadeGrass;
    float2 horiz = dir2 * bend + perp2 * side;
    disp = float3(horiz.x, horiz.y, -abs(bend) * 0.24);
} else if (tier < 3.5) {
    float fadeShrub = 1.0 - smoothstep(75.0, 155.0, camDistM);
    float sway = sin(TimeSec * 1.85 - spatial * 0.21 + phase) * 11.0 * w * gust * fadeShrub;
    float flutter = sin(TimeSec * 3.2 + phase * 2.3 + spatial * 0.45) * 1.4 * w * fadeShrub;
    float2 horiz = dir2 * sway + perp2 * (sway * 0.26);
    disp = float3(horiz.x, horiz.y, -abs(sway) * 0.12) + NormalWS * flutter;
} else if (tier < 4.5) {
    float fadeReed = 1.0 - smoothstep(90.0, 190.0, camDistM);
    float wave = 0.72 * sin(TimeSec * 2.25 - spatial * 0.28 + phase * 0.58)
               + 0.28 * sin(TimeSec * 3.95 + phase * 1.35);
    float bend = (14.0 * gust + 17.0 * wave) * w * fadeReed;
    float side = sin(TimeSec * 1.75 + phase * 2.1) * 4.2 * w * fadeReed;
    float2 horiz = dir2 * bend + perp2 * side;
    disp = float3(horiz.x, horiz.y, -abs(bend) * 0.22);
} else {
    float fadeSoft = 1.0 - smoothstep(55.0, 125.0, camDistM);
    float bob = sin(TimeSec * 1.65 + phase + spatial * 0.25) * 2.0 * w * fadeSoft;
    float sway = cos(TimeSec * 1.25 + phase * 1.6) * 1.8 * w * fadeSoft;
    disp = float3(dir2.x * sway, dir2.y * sway, bob);
}
return disp * strength;
"""

wpo = custom(
    wpo_code,
    dict(
        WorldPos=world_pos,
        CamPos=cam_pos,
        TimeSec=time_node,
        UV1=uv1_node,
        NormalWS=normal_ws,
        WindStrength=wind_strength,
        WindDir=wind_dir,
    ),
    3,
)
setout(wpo, 'WORLD_POSITION_OFFSET')

try:
    graph.recompile_material(__import__('material_graph').mat)
except RuntimeError as err:
    u.log_warning('M_Grove skipped offline recompile: ' + str(err))
done()
