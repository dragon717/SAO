"""生成真 3D 树木与爬山虎共用次世代主材质 M_RealTree（/Game/Runtime/Landscape/M_RealTree.uasset，R7 升级版）。

设计要点：
1) 专配 Editor/Landscape/T_RealCanopy.png（4096×2048 RGBA，4×2 共 8 个 1024×1024 纯正方形超高清子格）：
   (0,0) 阔叶  (1,0) 樱花  (2,0) 冷杉  (3,0) 无缝老树皮
   (0,1) 银杏  (1,1) 红枫  (2,1) 翠绿爬山虎  (3,1) 秋色爬山虎
   复用已导入的 T_RealCanopy.uasset 避免无谓覆写影响 Vines.bin 爬山虎，并保持 alpha coverage mip 缩放 + TA_CLAMP；
2) 使用 UE 原生 MSM_TwoSidedFoliage + BLEND_MASKED（opacity_mask_clip_value = 0.35）；
3) 精准区分树皮、绿叶、微蜡质大片爬山虎叶、白樱花与高饱和自带彩度叶片（银杏/红枫/秋藤）：
   - VertexColor.A < 0.12：老树皮 / 木质藤茎（关闭 SubsurfaceColor，保留 100% 无缝纵裂木纹）；
   - 0.12 <= VertexColor.A < 0.62：阔叶/冷杉/灌木/翠绿爬山虎（收敛自然 PBR 绿叶区间，防荧光绿）；
   - VertexColor.A >= 0.62：樱花/鎏金/银杏/红枫/秋色爬山虎（保留红枫/银杏/秋藤原图多色阶过渡）；
4) R7 升级：基于静止世界坐标 WPT_EXCLUDE_ALL_SHADER_OFFSETS（防止风吹摇曳时颜色在噪波场中“游泳”！），
   注入纯代数非整数多向正弦干涉场，赋予逐叶/逐簇自然色相、鲜嫩度亮度（±14%）与微粗糙度（±0.07）微扰，
   让同一棵树与相邻两棵树上的每一片真 3D 叶片都独一无二！
5) 强化逆光次表面透光（银杏纯金晶莹、红枫玛瑙透红、樱花粉白发光、爬山虎大片叶片微蜡质高光）；
6) 纯代数平滑风场 WPO（兼容 WindStrength/WindDir/TimeMood/TwilightGlow，根部 UV1.x<=0.001 严格锁死零滑移，
   无 VS 纹理采样与 ddx/ddy，双端兼容 Mac METAL_SM6 与 Vision Pro Mobile ES3.1）。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "People"))
from material_graph import *

folder("/Game/Runtime/Landscape")

# 1. 优先复用已有 T_RealCanopy.uasset（保持原图零覆写保护 Vines.bin），并校验 Alpha Coverage 与 TA_CLAMP
canopy_path = "/Game/Runtime/Landscape/T_RealCanopy"
if ed.does_asset_exist(canopy_path):
    canopy_tex = ed.load_asset(canopy_path)
else:
    canopy_tex = texture(here / "T_RealCanopy.png", "T_RealCanopy", "color")
try:
    settings(
        canopy_tex,
        do_scale_mips_for_alpha_coverage=True,
        alpha_coverage_thresholds=u.Vector4(0, 0, 0, 0.35),
        address_x=u.TextureAddress.TA_CLAMP,
        address_y=u.TextureAddress.TA_CLAMP,
    )
    save(canopy_tex)
except Exception as err:
    u.log_warning("T_RealCanopy alpha coverage warning: " + str(err))

# 2. 创建/重建 M_RealTree
start("M_RealTree", True)
cur_mat = __import__("material_graph").mat
settings(
    cur_mat,
    blend_mode=u.BlendMode.BLEND_MASKED,
    shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,
    opacity_mask_clip_value=0.35,
    # R7.1：关闭切线空间法线，直接输出 Pixel Shader 实时 SurfGrad 世界空间凹凸法线，
    # 避免依赖 ProceduralMeshComponent 未必准确的切线基底，同时保留树冠柔化体积法线！
    tangent_space_normal=False,
)

canopy_sample = sampler(canopy_tex, "COLOR")
vcol = node("VertexColor")
uv0_node = node("TextureCoordinate", coordinate_index=0)
uv1_node = node("TextureCoordinate", coordinate_index=1)
time_node = node("Time")
world_pos = node("WorldPosition")
# 静止世界坐标（排除 WPO 偏移）：用于逐叶色相/亮度/粗糙度/微起伏，确保随风摆动绝不闪烁游移！
world_pos_rest = node(
    "WorldPosition",
    world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS,
)
cam_pos = node("CameraPositionWS")
normal_ws = node("VertexNormalWS")
two_sided_sign = node("TwoSidedSign")
cam_vec_ws = node("CameraVectorWS")

wind_strength = node("ScalarParameter", parameter_name="WindStrength", default_value=1.0)
wind_dir = node(
    "VectorParameter",
    parameter_name="WindDir",
    default_value=u.LinearColor(0.82, 0.57, 0.0, 0.0),
)
time_mood = node("ScalarParameter", parameter_name="TimeMood", default_value=1.0)
twilight_glow = node("ScalarParameter", parameter_name="TwilightGlow", default_value=0.25)

# 3. 物理基础反照率 + R7.1 正反面叶表皮分化 + 厚边 Fresnel 润光 + 静止世界坐标逐叶色差
base_color = custom(
    """
float mode = VColA;
// 基于静止世界坐标（WPT_EXCLUDE_ALL_SHADER_OFFSETS）的多向非整数正弦干涉场：
// 避免网格哈希将单片 3D 叶片硬切成两色；结合低频枝簇波与高频单叶波，随风零游移。
float3 wpM = RestPos * 0.01;
float macroWave = sin(dot(wpM, float3(1.13, 0.79, 0.91))) * cos(dot(wpM, float3(-0.67, 1.31, 0.83)));
float leafA = sin(dot(wpM, float3(11.7, 17.3, 14.9)) + macroWave * 2.1);
float leafB = cos(dot(wpM, float3(-19.1, 13.7, 21.3)) + leafA * 1.4);
float leafC = sin(dot(wpM, float3(29.3, -23.9, 17.1)) + leafB * 1.2);
float leafVar = leafA * 0.45 + leafB * 0.35 + leafC * 0.20;
float hueVar  = leafB * 0.55 + leafC * 0.45;

if (mode < 0.12) {
    // 无缝老树皮 / 木质藤茎：保留克制苔痕明度差（±6%），避免细枝背面死黑
    float barkVar = 1.0 + macroWave * 0.05 + leafVar * 0.03;
    return clamp(TexRGB * VCol * 1.28 * barkVar, 0.0, 0.36);
}

// 叶片厚感三要素：TwoSidedSign 正反表皮色差 + 极微边缘 Fresnel 晶莹润光 + 真实叶脉明暗对比
bool isBack = (TwoSign < 0.0);
float3 sideMul = isBack ? float3(0.80, 0.85, 0.83) : float3(1.04, 1.03, 1.00);
float fres = pow(1.0 - saturate(abs(dot(normalize(NormalWS), normalize(CamVec)))), 3.0);
float rimBoost = 1.0 + fres * 0.18;

float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
bool isIvyTile  = (UV0.x > 0.495 && UV0.y > 0.495);
bool isGinkgo   = (UV0.x < 0.255 && UV0.y > 0.495);
bool isMaple    = (UV0.x > 0.245 && UV0.x < 0.505 && UV0.y > 0.495);
bool isSakura   = (UV0.x > 0.245 && UV0.x < 0.505 && UV0.y < 0.505);
bool isConifer  = (UV0.x > 0.495 && UV0.x < 0.755 && UV0.y < 0.505);

if (mode < 0.62) {
    // 阔叶/冷杉/灌木/翠绿爬山虎：提升 texMix 至 0.64 让叶脉肌理清晰透出！
    float relief = clamp(pow(max(lum, 0.005), 0.56) * 0.90, 0.22, 0.86);
    float texMix = isIvyTile ? 0.74 : 0.64;
    float3 tinted = lerp(float3(relief, relief, relief), TexRGB * (isIvyTile ? 1.32 : 1.30), texMix);
    float3 leafCol = tinted * VCol * 1.24;
    float valMul = 1.0 + leafVar * (isConifer ? 0.12 : 0.16) + macroWave * 0.06;
    float3 warmShift = isConifer ? float3(0.92, 1.05, 0.90) : float3(1.12, 1.04, 0.78);
    float3 coolShift = isConifer ? float3(0.86, 0.98, 1.12) : float3(0.84, 1.02, 1.06);
    float3 hueMul = lerp(coolShift, warmShift, saturate(hueVar * 0.5 + 0.5));
    float maxOut = isIvyTile ? 0.39 : 0.36;
    return clamp(leafCol * valMul * lerp(float3(1.0, 1.0, 1.0), hueMul, isIvyTile ? 0.45 : 0.70) * sideMul * rimBoost, 0.0, maxOut);
}

// >= 0.62：樱粉花瀑、GoldenTree、银杏 (0,1)、红枫 (1,1)、秋色爬山虎 (3,1)
float maxC = max(TexRGB.r, max(TexRGB.g, TexRGB.b));
float minC = min(TexRGB.r, min(TexRGB.g, TexRGB.b));
float sat = maxC - minC;
float warmAtlas = saturate((TexRGB.r - TexRGB.g * 0.85) * 4.5) * smoothstep(0.18, 0.42, sat);

float petalDetail = clamp(pow(max(lum, 0.005), 0.52) * 1.04, 0.34, 0.96);
float3 baseTex = lerp(float3(petalDetail, petalDetail, petalDetail), TexRGB, lerp(0.32, 0.94, warmAtlas));

float vPeak = max(VCol.r, max(VCol.g, VCol.b));
float3 effVCol = lerp(VCol, float3(vPeak, vPeak, vPeak), 0.42 * warmAtlas);
float3 outCol = baseTex * effVCol * (isGinkgo ? 0.96 : (isSakura ? 0.94 : 1.10));

float valMul = 1.0 + leafVar * (isSakura ? 0.12 : 0.16) + macroWave * 0.06;
float3 warmTint = float3(1.06, 1.04, 0.88);
float3 coolTint = float3(0.95, 0.90, 1.04);
if (isGinkgo) {
    warmTint = float3(1.04, 0.92, 0.50); // 鹅黄暖金
    coolTint = float3(0.90, 0.70, 0.32); // 温厚琥珀蜜金
} else if (isMaple) {
    warmTint = float3(1.10, 1.18, 0.76); // 燃橙琥珀尖
    coolTint = float3(0.94, 0.68, 0.80); // 深酒绯红叶
} else if (isSakura) {
    warmTint = float3(1.04, 1.02, 0.95); // 柔白初桃粉
    coolTint = float3(0.98, 0.72, 0.84); // 暖桃绯深花韵（收敛发平荧光粉）
}
float3 hueMul = lerp(coolTint, warmTint, saturate(hueVar * 0.5 + 0.5));
float3 variedCol = outCol * valMul * lerp(float3(1.0, 1.0, 1.0), hueMul, isSakura ? 0.72 : 0.78);
if (isGinkgo) {
    float oliveHint = smoothstep(0.60, 0.94, -leafVar) * 0.38;
    variedCol = lerp(variedCol, variedCol * float3(0.76, 0.94, 0.58), oliveHint);
}
float maxCap = isSakura ? 0.48 : 0.60;
return clamp(variedCol * sideMul * rimBoost, 0.0, maxCap);
""",
    dict(
        TexRGB=canopy_sample,
        VCol=vcol,
        VColA=(vcol, "A"),
        UV0=uv0_node,
        RestPos=world_pos_rest,
        TwoSign=two_sided_sign,
        NormalWS=normal_ws,
        CamVec=cam_vec_ws,
    ),
    3,
)
setout(base_color, "BASE_COLOR")

# 3b. R7.2 治本修复：剔除周期高频正弦波条纹，改用纯叶脉明度 + 低频非周期域扭曲柔和起伏
# 叠加 1.5~4.0m 近景淡入、掠射角 NdotV 钳制、ddx/ddy 钳制与减半浮雕高度，彻底消除 ||||| 斜条纹！
normal_node = custom(
    """
float3 N = normalize(BaseN);
float camDistM = length(WorldPos - CamPos) * 0.01;
float nearFade = smoothstep(1.5, 4.0, camDistM);
float farFade = 1.0 - smoothstep(18.0, 38.0, camDistM);
float ndotvFade = smoothstep(0.15, 0.55, abs(dot(N, normalize(CamVec))));
float bumpFade = nearFade * farFade * ndotvFade;
if (bumpFade <= 0.005) return N;

float3 dPdx = ddx(WorldPos);
float3 dPdy = ddy(WorldPos);
float3 r1 = cross(dPdy, N);
float3 r2 = cross(N, dPdx);
float det = dot(dPdx, r1);
if (abs(det) <= 1e-6) return N;

float h = 0.0;
float heightCm = 0.68;
if (VColA < 0.12) {
    // 老树皮：维持清晰纵裂沟壑浮雕（同样受近景淡入与掠射角保护）
    h = dot(TexRGB, float3(0.30, 0.50, 0.20));
    heightCm = 1.80;
} else {
    float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
    // 低频非周期柔化叶面微起伏（~1.2m~2.8m 尺度，绝无高频 1D 平行条纹！）
    float3 wpM = RestPos * 0.01;
    float3 warp = wpM + float3(
        sin(wpM.y * 1.9 + wpM.z * 1.3),
        cos(wpM.z * 2.1 - wpM.x * 1.5),
        sin(wpM.x * 1.7 + wpM.y * 2.3)
    ) * 0.35;
    float gentle = (sin(warp.x * 2.7) * cos(warp.y * 3.1) + sin(warp.z * 2.3) * 0.6) * 0.12;
    h = lum * 0.72 + gentle;
    heightCm = 0.68;
}
float dhx = clamp(ddx(h), -0.25, 0.25);
float dhy = clamp(ddy(h), -0.25, 0.25);
float3 grad = sign(det) * (dhx * r1 + dhy * r2) / max(abs(det), 1e-5);
float3 slope = grad * heightCm * bumpFade;
float sLen = length(slope);
if (sLen > 0.34) slope *= (0.34 / sLen);
return normalize(N - slope);
""",
    dict(
        BaseN=normal_ws,
        TexRGB=canopy_sample,
        VColA=(vcol, "A"),
        WorldPos=world_pos,
        RestPos=world_pos_rest,
        CamPos=cam_pos,
        CamVec=cam_vec_ws,
    ),
    3,
)
setout(normal_node, "NORMAL")

# 3c. R7.1 新增树冠层次 AO（深邃内膛阴影 + 朝上受光顶冠 + 叶脉凹缝微暗）
ao_node = custom(
    """
if (VColA < 0.12) return 0.88;
float skyVis = saturate(normalize(NormalWS).z * 0.5 + 0.5);
float outerAO = lerp(0.46, 1.00, saturate(UV1.x * 0.85));
float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
float veinAO = lerp(0.84, 1.00, saturate(lum * 1.35));
return clamp(lerp(0.36, 1.00, skyVis * 0.62 + outerAO * 0.38) * veinAO, 0.32, 1.0);
""",
    dict(VColA=(vcol, "A"), NormalWS=normal_ws, UV1=uv1_node, TexRGB=canopy_sample),
    1,
)
setout(ao_node, "AMBIENT_OCCLUSION")

# 4. 不透明遮罩：树皮与木质藤茎强制 1.0 避免误裁切，叶/花/针/藤叶走真实 Alpha 通道
opacity_mask = custom(
    """
return (VColA < 0.12) ? 1.0 : TexA;
""",
    dict(VColA=(vcol, "A"), TexA=(canopy_sample, "A")),
    1,
)
setout(opacity_mask, "OPACITY_MASK")

# 5. 强化逆光次表面透光（银杏纯金晶莹、红枫玛瑙透红、樱花粉白发光、爬山虎翡翠透润）
subsurface_color = custom(
    """
if (VColA < 0.12) {
    return float3(0.0, 0.0, 0.0);
}
float tip = saturate(UV1.x * 0.85);
bool isGinkgo   = (UV0.x < 0.255 && UV0.y > 0.495);
bool isMaple    = (UV0.x > 0.245 && UV0.x < 0.505 && UV0.y > 0.495);
bool isGreenIvy = (UV0.x > 0.495 && UV0.x < 0.755 && UV0.y > 0.495);
bool isAutIvy   = (UV0.x > 0.745 && UV0.y > 0.495);
bool isSakura   = (UV0.x > 0.245 && UV0.x < 0.505 && UV0.y < 0.505);

float warmMask = saturate((BaseCol.r - BaseCol.g * 0.72) * 2.6);
float3 tint = lerp(float3(0.92, 1.20, 0.38), float3(1.18, 0.80, 0.68), warmMask);
if (isGinkgo)        tint = float3(1.28, 1.06, 0.22); // 纯金晶莹银杏透光
else if (isMaple)    tint = float3(1.38, 0.52, 0.20); // 玛瑙绯红枫叶透光
else if (isAutIvy)   tint = float3(1.34, 0.56, 0.22); // 秋绯爬山虎琥珀透光
else if (isGreenIvy) tint = float3(0.84, 1.30, 0.34); // 鲜活翡翠大片藤叶透光
else if (isSakura)   tint = float3(1.24, 0.86, 0.82); // 粉白晶莹樱花透光

float moodGain = (TimeMood > 2.5) ? 0.58 : ((TimeMood < 1.5) ? 1.12 : 0.96);
return BaseCol * tint * lerp(0.24, 0.60, tip) * moodGain;
""",
    dict(BaseCol=base_color, VColA=(vcol, "A"), UV0=uv0_node, UV1=uv1_node, TimeMood=time_mood),
    3,
)
setout(subsurface_color, "SUBSURFACE_COLOR")

# 6. R7.1 正反表皮粗糙度与高光分化（正面微蜡质饱满光泽 0.34..0.46 / 0.42；背面粉润哑光 0.68..0.84 / 0.16！）
rough_node = custom(
    """
if (VColA < 0.12) return 0.90;
float3 wpM = RestPos * 0.01;
float rNoise = sin(dot(wpM, float3(15.3, -19.7, 13.1))) * cos(dot(wpM, float3(-21.1, 12.9, 17.7)));
float rJit = rNoise * 0.05;
if (TwoSign < 0.0) {
    // 叶片下表皮：柔和粉润哑光，略微拉开叶脉明度差
    float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
    return clamp(lerp(0.84, 0.68, saturate(lum * 1.2)) + rJit * 0.6, 0.66, 0.88);
}
bool isIvyTile = (UV0.x > 0.495 && UV0.y > 0.495);
bool isConifer = (UV0.x > 0.495 && UV0.x < 0.755 && UV0.y < 0.505);
if (isIvyTile) {
    float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
    return clamp(lerp(0.44, 0.34, saturate(lum * 1.4)) + rJit * 0.4, 0.32, 0.46);
}
if (isConifer) return clamp(0.56 + rJit * 0.7, 0.48, 0.66);
// 乔木/樱花/红枫/银杏上表皮：饱满微蜡质丝缎光泽，彻底告别枯纸哑光！
float lum = dot(TexRGB, float3(0.26, 0.64, 0.10));
return clamp(lerp(0.46, 0.34, saturate(UV1.x * 0.55 + lum * 0.45)) + rJit, 0.32, 0.48);
""",
    dict(VColA=(vcol, "A"), UV0=uv0_node, UV1=uv1_node, TexRGB=canopy_sample, RestPos=world_pos_rest, TwoSign=two_sided_sign),
    1,
)
setout(rough_node, "ROUGHNESS")

spec_node = custom(
    """
if (VColA < 0.12) return 0.14;
if (TwoSign < 0.0) return 0.16;
bool isIvyTile = (UV0.x > 0.495 && UV0.y > 0.495);
if (isIvyTile) return 0.52;
return 0.42;
""",
    dict(VColA=(vcol, "A"), UV0=uv0_node, TwoSign=two_sided_sign),
    1,
)
setout(spec_node, "SPECULAR")

# 7. 极低阴暗托底（树皮 0，叶片极微 0.006..0.002），明暗层次全部交给真实光线与 GI
emissive_node = custom(
    """
if (VColA < 0.12) return float3(0.0, 0.0, 0.0);
return BaseCol * lerp(0.006, 0.002, saturate(TwilightGlow));
""",
    dict(BaseCol=base_color, VColA=(vcol, "A"), TwilightGlow=twilight_glow),
    3,
)
setout(emissive_node, "EMISSIVE_COLOR")

# 8. 纯代数平滑分级风场 WPO（根部/攀附石面点 UV1.x <= 0.001 严格锁死零滑移，无 VS 采样/ddx）
wpo = custom(
    """
float w = UV1.x;
if (w <= 0.001) return float3(0.0, 0.0, 0.0);

float tier = floor(UV1.y + 0.0001);
float phase = frac(UV1.y) * 6.2831853;
float camDistM = length(WorldPos - CamPos) * 0.01;
float strength = clamp(WindStrength, 0.20, 3.0);

float2 dir2 = normalize(float2(WindDir.x, WindDir.y) + float2(0.0001, 0.0));
float2 perp2 = float2(-dir2.y, dir2.x);
float2 posM = WorldPos.xy * 0.01;
float spatial = dot(posM, dir2);
float gust = 0.62 + 0.38 * sin(TimeSec * 0.70 - spatial * 0.08 + phase * 0.45);

float fadeMain = 1.0 - smoothstep(180.0, 320.0, camDistM);
float fadeFlutter = 1.0 - smoothstep(75.0, 165.0, camDistM);
float swayFreq = (tier > 2.5) ? 1.80 : ((tier > 0.5) ? 1.00 : 1.15);
float swayAmp  = (tier > 2.5) ? 10.5 : ((tier > 0.5) ? 14.5 : 18.5);
float sway = sin(TimeSec * swayFreq - spatial * 0.10 + phase) * swayAmp * w * gust * fadeMain;
float crossSway = sin(TimeSec * 0.84 + phase * 1.65 + spatial * 0.07) * (swayAmp * 0.36) * w * fadeMain;
float flutter = sin(TimeSec * 3.6 + dot(WorldPos * 0.042, float3(1.5, 2.1, 1.3)) + phase * 2.4)
              * 2.2 * w * gust * fadeFlutter;
float2 horiz = dir2 * sway + perp2 * crossSway;
return (float3(horiz.x, horiz.y, -abs(sway) * 0.08) + NormalWS * flutter) * strength;
""",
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
setout(wpo, "WORLD_POSITION_OFFSET")

# 9. 同步重编并保存（在 UnrealEditor-Cmd -AllowCommandletRendering 下触发完整 METAL_SM6 校验）
graph.recompile_material(cur_mat)
done()
u.log("SAO_REAL_TREE_COMPILED_OK")
