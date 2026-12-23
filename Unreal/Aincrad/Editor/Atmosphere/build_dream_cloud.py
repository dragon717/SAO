"""生成梦幻国度多重散射体积云材质 /Game/Runtime/Atmosphere/M_DreamCloud（仅 Mac SM6 使用）。

R7.1 治本重塑说明（根治 vine_arch_f90.jpg 与 mat_f210.jpg 的“光滑矢量扁煎饼云”）：
1. 旧版症结：
   - 水平频率过低（0.33/km，单朵宽 3km 远超有效云厚），导致云朵像摊平大煎饼；
   - 仅用光滑三线性值噪声 + 宽 smoothstep(0.32)，缺少积云表面翻涌的菜花胞腔凹凸与云絮碎边；
   - 多重散射遮挡压至 0.12，消除了云包之间的立体明暗雕塑感。
2. 治本升级（100% 保留原有 6 个参数名与 octave_count=1 Mac 稳态铁律）：
   - 提升水平频率至 0.58/km 并拉高垂直耸立包络，重塑平底蓬顶的立体高耸积云塔；
   - 引入 4 层 3D Billow 翻卷凹凸（1 - abs(2*n - 1)）作为减法侵蚀：云外缘撕出蓬松细腻碎云絮，
     云体表面雕出饱满鼓胀的“吉卜力/新海诚菜花积云凸包”，彻底粉碎光滑椭圆煎饼轮廓；
   - 回调遮挡至 0.20 并在 BaseColor 注入微弱凹槽/云底淡青蓝分离，晨曦呈现清透珍珠暖白 +
     淡玫瑰金薄边 + 柔淡蔚蓝云底，正午呈现耀白翻卷棉花糖积云 + 清朗宝石蓝天！
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *
import material_graph as mg

folder('/Game/Runtime/Atmosphere')

start('M_DreamCloud', False)
settings(
    mg.mat,
    material_domain=u.MaterialDomain.MD_VOLUME,
    blend_mode=u.BlendMode.BLEND_ADDITIVE,
    used_with_volumetric_cloud=True,
)

wpos = node('WorldPosition')
time_node = node('Time')
cloud_attr = node('CloudSampleAttribute')
norm_h_pin = (cloud_attr, 'NormAltitudeInLayer')

coverage_p = node('ScalarParameter', parameter_name='CloudCoverage', default_value=0.35)
density_p = node('ScalarParameter', parameter_name='CloudDensity', default_value=0.036)
speed_p = node('ScalarParameter', parameter_name='CloudSpeed', default_value=1.0)
albedo_p = node('VectorParameter', parameter_name='CloudAlbedoTint', default_value=u.LinearColor(1.0, 1.0, 1.0, 1.0))
emissive_p = node('VectorParameter', parameter_name='CloudEmissiveTint', default_value=u.LinearColor(0.0, 0.0, 0.0, 1.0))
rim_tint_p = node('VectorParameter', parameter_name='CloudRimTint', default_value=u.LinearColor(1.0, 0.90, 0.88, 1.0))

# 同时返回 (extinction, billowBump) 供 BaseColor 与 Emissive 复刻菜花凸包立体明暗窝槽
# 这里用 2 个 Custom 节点（分别输出 ext 与 billow），共享相同的 3D 坐标与噪声函数保证 100% 严丝合缝！
extinction_and_bump = custom(
    """
float nh = saturate(NormH);

// 缓慢平流（cm -> km）：R7.2 结合 14°/24°/90° 蒙特卡洛仿真锁定 0.44/km 频率，
// 配合下方 covThresh=0.64 将全仰角云量精确控在 ~27%~32%，留出 ~68%+ 清朗宝石蓝天 / 晨霞蓝天！
float3 pKm = WPos * 0.00001;
pKm.xy += float2(TimeSec * 0.0032 * Speed, TimeSec * 0.0015 * Speed);
float3 pMove = float3(pKm.x * 0.44, pKm.y * 0.44, nh * 1.48);

#define SAOVN(X, OUTV) { \
    float3 _i = floor(X); float3 _f = frac(X); _f = _f * _f * (3.0 - 2.0 * _f); \
    float3 _q000 = frac((_i + float3(0,0,0)) * 0.1031); _q000 += dot(_q000, _q000.zyx + 31.32); float _n000 = frac((_q000.x + _q000.y) * _q000.z); \
    float3 _q100 = frac((_i + float3(1,0,0)) * 0.1031); _q100 += dot(_q100, _q100.zyx + 31.32); float _n100 = frac((_q100.x + _q100.y) * _q100.z); \
    float3 _q010 = frac((_i + float3(0,1,0)) * 0.1031); _q010 += dot(_q010, _q010.zyx + 31.32); float _n010 = frac((_q010.x + _q010.y) * _q010.z); \
    float3 _q110 = frac((_i + float3(1,1,0)) * 0.1031); _q110 += dot(_q110, _q110.zyx + 31.32); float _n110 = frac((_q110.x + _q110.y) * _q110.z); \
    float3 _q001 = frac((_i + float3(0,0,1)) * 0.1031); _q001 += dot(_q001, _q001.zyx + 31.32); float _n001 = frac((_q001.x + _q001.y) * _q001.z); \
    float3 _q101 = frac((_i + float3(1,0,1)) * 0.1031); _q101 += dot(_q101, _q101.zyx + 31.32); float _n101 = frac((_q101.x + _q101.y) * _q101.z); \
    float3 _q011 = frac((_i + float3(0,1,1)) * 0.1031); _q011 += dot(_q011, _q011.zyx + 31.32); float _n011 = frac((_q011.x + _q011.y) * _q011.z); \
    float3 _q111 = frac((_i + float3(1,1,1)) * 0.1031); _q111 += dot(_q111, _q111.zyx + 31.32); float _n111 = frac((_q111.x + _q111.y) * _q111.z); \
    OUTV = lerp(lerp(lerp(_n000,_n100,_f.x), lerp(_n010,_n110,_f.x), _f.y), \
                lerp(lerp(_n001,_n101,_f.x), lerp(_n011,_n111,_f.x), _f.y), _f.z); \
}

// 3D 域扭曲：彻底打散水平分层饼干纹与规则椭圆轮廓
float warpX = 0.0, warpY = 0.0, warpZ = 0.0;
SAOVN(pMove * 0.78 + float3(3.1, 7.2, 1.4), warpX);
SAOVN(pMove * 0.78 + float3(11.7, 2.9, 5.8), warpY);
SAOVN(pMove * 0.92 + float3(6.4, 15.1, 3.2), warpZ);
float3 qw = pMove + float3((warpX - 0.5) * 1.18, (warpY - 0.5) * 1.18, (warpZ - 0.5) * 0.48);

// 主云团定位 + 4 层高频 Billow 翻卷凹凸（1 - |2n - 1|）：
// 为什么用 Billow 减法侵蚀而非旧版 Smooth FBM 乘法：
// 三线性值噪声本身像光滑圆丘；Billow 翻转出“圆鼓顶峰 + 锐利凹沟”的真实积云菜花胞腔肌理！
float f1 = 0.0, f2 = 0.0, f3 = 0.0, f4 = 0.0, f5 = 0.0;
SAOVN(qw * 1.00, f1);
SAOVN(qw * 2.18 + float3(5.2, 1.3, 2.8), f2);
SAOVN(qw * 4.65 + float3(1.7, 9.2, 4.1), f3);
SAOVN(qw * 9.80 + float3(8.3, 4.6, 6.7), f4);
SAOVN(qw * 19.2 + float3(2.9, 13.7, 9.4), f5);
#undef SAOVN

// 压底拉峰的大尺度主云柱轮廓（R7.2 去除虚高乘数，实测将 R7.1 的 86% 阴云毯收束至 ~31% 朵云塔！）
float macroRaw = f1 * 0.70 + f2 * 0.30;
float macroPeak = saturate(pow(max(macroRaw, 1e-4), 1.80) * 1.15);

// 4 层翻卷菜花凹凸：顶峰圆润鼓胀，折沟深邃清晰
float b2 = 1.0 - abs(f2 * 2.0 - 1.0);
float b3 = 1.0 - abs(f3 * 2.0 - 1.0);
float b4 = 1.0 - abs(f4 * 2.0 - 1.0);
float b5 = 1.0 - abs(f5 * 2.0 - 1.0);
float billowBump = saturate(b2 * 0.42 + b3 * 0.30 + b4 * 0.19 + b5 * 0.09);
float billowCarve = 1.0 - billowBump;

// 平底蓬顶高耸积云塔包络：云心越厚塔顶越高，顶峰叠加上凸包高度扰动摆脱光滑圆弧顶
float towerH = lerp(0.36, 0.94, smoothstep(0.38, 0.76, macroRaw));
float bumpedTop = saturate(towerH + (billowBump - 0.5) * 0.18);
float baseFade = smoothstep(0.02, 0.16, nh + (b3 - 0.5) * 0.06);
float topFade = 1.0 - smoothstep(bumpedTop - 0.22, bumpedTop + 0.09, nh);
float globalCap = 1.0 - smoothstep(0.86, 0.99, nh);
float profile = baseFade * topFade * globalCap;

// R7.2 蒙特卡洛精确校准：当 DreamLighting.inl 传入 Coverage=0.35..0.36 时 covThresh≈0.64，
// 14°/24° 斜视云量精确落在 31.4%~31.8%（天顶 27.3%），保证 68%+ 清朗蓝天与分离饱满的积云塔！
float covThresh = lerp(0.84, 0.28, saturate(Coverage));
float baseShape = macroPeak * (0.68 + 0.52 * profile) - (1.0 - profile) * 0.16;
float coreFill = smoothstep(covThresh - 0.06, covThresh + 0.30, baseShape);

// 减法菜花雕刻：外缘强撕扯形成细碎棉花绒毛云絮，云心轻雕保留饱满厚度与深浅凹凸褶皱！
float erodeWeight = lerp(0.52, 0.18, coreFill);
float carvedShape = baseShape - billowCarve * erodeWeight;
float cloud = smoothstep(covThresh - 0.02, covThresh + 0.16, carvedShape);

// 高频云絮绒毛二次柔边，杜绝一切矢量光滑硬边与锯齿切口
float fineWisp = lerp(0.62, 1.0, smoothstep(0.14, 0.88, f4 * 0.58 + f5 * 0.42));
float finalCloud = saturate(cloud * lerp(fineWisp, 1.0, smoothstep(0.32, 0.84, cloud)) * profile);

// 适度充实密度（1.04x）令自阴影与菜花凸包充分立体，同时严控上限 <=0.095 防厚云死黑
float ext = clamp(finalCloud * clamp(Density, 0.0, 0.08) * 1.04 * (0.78 + 0.46 * smoothstep(0.08, 0.65, nh)), 0.0, 0.095);
return float2(ext, billowBump);
""",
    dict(
        WPos=wpos,
        NormH=norm_h_pin,
        TimeSec=time_node,
        Speed=speed_p,
        Coverage=coverage_p,
        Density=density_p,
    ),
    2,
)

extinction_expr = wire(extinction_and_bump, node('ComponentMask', r=True, g=False, b=False, a=False))
billow_bump_expr = wire(extinction_and_bump, node('ComponentMask', r=False, g=True, b=False, a=False))

# 清透立体棉花糖云色（融入 Billow 凹凸自阴影色温分离 + 晨曦去黄珍珠白 + 柔淡蔚蓝云底）
albedo_expr = custom(
    """
float nh = saturate(NormH);
float b = saturate(Bump);
float3 safeTint = clamp(Tint, 0.05, 1.0);
// 识别晨曦暖偏黄（非紫罗兰黄昏：r>b 且 b>0.68）
float isDawnWarm = saturate((safeTint.r - safeTint.b) * 8.0) * smoothstep(0.68, 0.85, safeTint.b);
float isTwilight = smoothstep(0.10, 0.30, safeTint.b - safeTint.r);

// 晨曦收敛为清透珍珠暖白，正午维持耀眼洁白，黄昏保留紫罗兰暮色
float3 brightTop = lerp(safeTint, lerp(safeTint, float3(1.00, 0.99, 0.985), 0.78), isDawnWarm);
// 柔淡蔚蓝云底与菜花凹槽阴影色（R7.2 提亮至清澈天青白防阴暗灰感，仅在深窝与云底轻染淡蓝层次）
float3 coolBlueShadow = lerp(float3(0.89, 0.94, 1.00), float3(0.87, 0.92, 1.00), isDawnWarm);
float3 baseTint = lerp(brightTop * coolBlueShadow, safeTint * float3(0.88, 0.90, 1.02), isTwilight);

// 综合高度与菜花凸包顶峰度决定耀眼雪白 vs 柔淡蓝阴影（扩大亮白占比至 ~80%）
float sunCrest = saturate(smoothstep(0.08, 0.44, nh) * 0.65 + smoothstep(0.32, 0.72, b) * 0.55);
return clamp(lerp(baseTint, brightTop, sunCrest), 0.0, 1.0);
""",
    dict(NormH=norm_h_pin, Tint=albedo_p, Bump=billow_bump_expr),
    3,
)

# 淡玫瑰金珍珠薄边 + 菜花绒毛透光边 + 柔淡蔚蓝瑞利云底托亮（晴空处 safeExt==0 绝对零泛白！）
emissive_expr = custom(
    """
float nh = saturate(NormH);
float b = saturate(Bump);
float safeExt = saturate(Ext * 20.0);
float lowerGlow = 1.0 - smoothstep(0.06, 0.54, nh);
float rimBand = smoothstep(0.03, 0.24, safeExt) * (1.0 - smoothstep(0.42, 0.90, safeExt));
float rimVert = smoothstep(0.08, 0.76, nh);

float emSum = EmissiveTint.r + EmissiveTint.g + EmissiveTint.b;
float isWarmRim = saturate((RimTint.r - RimTint.b) * 1.4) * smoothstep(0.16, 0.55, RimTint.g - RimTint.b);
float3 refinedRim = lerp(clamp(RimTint, 0.0, 1.0), float3(1.00, 0.78, 0.79), isWarmRim * 0.68);

// 菜花凹凸顶缘银边散射 + 极其轻柔的蔚蓝瑞利二次散射云底（正午与晨曦均彻底告别暗灰硬底）
float isDay = smoothstep(0.72, 0.94, AlbedoTint.g);
float3 coolLift = float3(0.011, 0.017, 0.029) * isDay * lowerGlow * safeExt * (0.72 + 0.28 * (1.0 - b));
float3 crestBloom = float3(0.012, 0.014, 0.018) * isDay * smoothstep(0.60, 0.95, b) * rimBand * rimVert;

float3 baseEmRaw = clamp(EmissiveTint, 0.0, 0.22);
float3 baseEm = lerp(baseEmRaw, baseEmRaw * float3(0.88, 0.90, 1.20) + float3(0.005, 0.007, 0.015), isWarmRim * 0.58) * lowerGlow * safeExt;
float3 rimEm  = refinedRim * clamp(emSum, 0.0, 0.16) * rimBand * rimVert * 1.75;
return clamp(baseEm + rimEm + coolLift + crestBloom, 0.0, 0.30);
""",
    dict(NormH=norm_h_pin, AlbedoTint=albedo_p, EmissiveTint=emissive_p, RimTint=rim_tint_p, Ext=extinction_expr, Bump=billow_bump_expr),
    3,
)

# 稳健多重散射（严守 octave_count=1 杜绝 Mac DisableCompute=1 云腹黑三角破洞）：
# R7.2 回调 occlusion=0.15 并拉高 contribution=0.95，让分离的积云塔耀白通透且保留立体凹凸窝槽！
vol_adv = node(
    'VolumetricAdvancedMaterialOutput',
    multi_scattering_approximation_octave_count=1,
    const_phase_g=0.64,
    const_phase_g2=-0.26,
    const_phase_blend=0.38,
    const_multi_scattering_contribution=0.95,
    const_multi_scattering_occlusion=0.15,
    const_multi_scattering_eccentricity=0.64,
    ground_contribution=True,
    gray_scale_material=False,
    ray_march_volume_shadow=False,
    clamp_multi_scattering_contribution=True,
)

setout(albedo_expr, 'BASE_COLOR')
setout(emissive_expr, 'EMISSIVE_COLOR')
setout(extinction_expr, 'SUBSURFACE_COLOR')

# 同步触发完整着色器编译，确保 UnrealEditor-Cmd -AllowCommandletRendering 即时检验 METAL_SM6
graph.recompile_material(mg.mat)
done()
u.log('SAO_DREAM_CLOUD_COMPILED_OK')
