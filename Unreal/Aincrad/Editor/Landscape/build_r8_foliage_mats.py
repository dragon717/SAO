"""构建 R8 实体光学材质库（/Game/Runtime/FoliageR8/，全 BLEND_OPAQUE、零 Alpha-Mask、零 PDO、严禁读 VertexColor.A）。

资产产出：
1) 贴图资产：
   - T_R8_LeafThickness (1024x1024 RGBA 线性, R=Maple, G=Ginkgo, B=Ivy, TA_CLAMP)
   - T_R8_LeafNormal    (2048x2048 RGB TC_NORMALMAP 四宫格, TA_CLAMP)
   - T_R8_BarkStem      (1024x1024 RGBA 线性无缝平铺, R=Maple, G=Ginkgo, B=VineStem, A=Grain)
   - T_R8_BarkNormal    (2048x2048 RGB TC_NORMALMAP 四宫格无缝平铺)
2) 主材质与材质实例：
   - M_R8_FoliageOpaque + MI_R8_MapleLeaf / MI_R8_GinkgoLeaf / MI_R8_IvyLeaf
   - M_R8_BarkStem      + MI_R8_MapleBark / MI_R8_GinkgoBark / MI_R8_VineStem
   - M_R8_StoneMossTest (兼容 DistanceToNearestSurface 与 MDF 关闭时的优雅降级)

与 @r8-hero-trees、@r8-bio-vines 冻结的数据契约：
- UV0 ∈ [0, 1]：单叶归一化局部坐标，柄基 (0.5, 0.0)，叶尖 (0.5, 1.0)，两侧 u ∈ [0, 1]
- VertexColor.RGB（绝不读取 VertexColor.A，防止 Nanite Voxels 静默覆写！）：
  - R: 单叶老化 / 色偏 ID (0..1)
  - G: 团块 / 叠压内膛深度 AO (0..1，暗膛压暗且抑制内部强高光)
  - B: 风场柔性权重 + 嫩梢进度 (0..1，贴壁老藤与枝根严格 0)
"""
from pathlib import Path
import sys
import unreal as u

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "People"))
import material_graph as mg

DEST = "/Game/Runtime/FoliageR8"
mg.folder(DEST)
ed = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
graph = u.MaterialEditingLibrary


def import_tex(filename: str, asset_name: str, srgb: bool, compression, wrap: bool):
    """导入并严格锁定采样与压缩设置，避免引擎默认把线性厚度图当 sRGB。"""
    src = here / filename
    if not src.is_file():
        raise FileNotFoundError(f"Missing texture source: {src}. Run gen_r8_textures.py first.")
    task = mg.settings(
        u.AssetImportTask(),
        filename=str(src),
        destination_path=DEST,
        destination_name=asset_name,
        automated=True,
        replace_existing=True,
        replace_existing_settings=True,
        save=False,
    )
    tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    if not paths:
        raise RuntimeError(f"Failed to import {src}")
    tex = ed.load_asset(paths[0])
    addr = u.TextureAddress.TA_WRAP if wrap else u.TextureAddress.TA_CLAMP
    mg.settings(
        tex,
        srgb=srgb,
        compression_settings=compression,
        address_x=addr,
        address_y=addr,
        never_stream=False,
    )
    mg.save(tex)
    return tex


def make_mic(parent_mat, name: str, scalars: dict, vectors: dict | None = None):
    """创建或更新材质实例常量（MIC），确保每次重跑脚本幂等。"""
    path = f"{DEST}/{name}"
    if ed.does_asset_exist(path):
        mic = ed.load_asset(path)
        if not isinstance(mic, u.MaterialInstanceConstant):
            raise TypeError(f"Asset exists and is not MIC: {path}")
    else:
        mic = tools.create_asset(name, DEST, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    graph.set_material_instance_parent(mic, parent_mat)
    for k, v in scalars.items():
        graph.set_material_instance_scalar_parameter_value(mic, k, float(v))
    if vectors:
        for k, col in vectors.items():
            graph.set_material_instance_vector_parameter_value(mic, k, col)
    graph.update_material_instance(mic)
    mg.save(mic)
    u.log(f"SAO_R8_MIC_OK {path}")
    return mic


def tile_uv_expr(uv_expr, mode_expr):
    """将单格 UV ∈ [0,1] 映射到 2x2 四宫格并内缩 4px 防止 mip 串色。
    (0,0) mode=0, (1,0) mode=1, (0,1) mode=2；新 5 树种 (3..7) 安全复用现有三格树皮法线。
    """
    return mg.custom(
        """
float2 clamped = lerp(float2(0.004, 0.004), float2(0.996, 0.996), frac(UV));
if (Mode < 0.5 || (Mode >= 2.5 && Mode < 3.5) || (Mode >= 5.5 && Mode < 6.5)) {
    return clamped * 0.5;
} else if (Mode < 1.5 || (Mode >= 4.5 && Mode < 5.5)) {
    return clamped * 0.5 + float2(0.5, 0.0);
}
return clamped * 0.5 + float2(0.0, 0.5);
""",
        dict(UV=uv_expr, Mode=mode_expr),
        2,
    )


def clamp_tile_uv_expr(uv_expr, mode_expr):
    """叶片非平铺 UV 映射至 2x2 四宫格（使用 saturate 而非 frac 防止边界回绕；新 5 树种复用最近叶脉）。"""
    return mg.custom(
        """
float2 clamped = lerp(float2(0.004, 0.004), float2(0.996, 0.996), saturate(UV));
if (Mode < 0.5 || (Mode >= 2.5 && Mode < 3.5) || (Mode >= 5.5 && Mode < 6.5)) {
    return clamped * 0.5;
} else if (Mode < 1.5 || (Mode >= 3.5 && Mode < 5.5)) {
    return clamped * 0.5 + float2(0.5, 0.0);
}
return clamped * 0.5 + float2(0.0, 0.5);
""",
        dict(UV=uv_expr, Mode=mode_expr),
        2,
    )


# 1. 导入程序化高精贴图
leaf_thick_tex = import_tex(
    "T_R8_LeafThickness.png",
    "T_R8_LeafThickness",
    srgb=False,
    compression=u.TextureCompressionSettings.TC_DEFAULT,
    wrap=False,
)
leaf_norm_tex = import_tex(
    "T_R8_LeafNormal.png",
    "T_R8_LeafNormal",
    srgb=False,
    compression=u.TextureCompressionSettings.TC_NORMALMAP,
    wrap=False,
)
bark_data_tex = import_tex(
    "T_R8_BarkStem.png",
    "T_R8_BarkStem",
    srgb=False,
    compression=u.TextureCompressionSettings.TC_DEFAULT,
    wrap=True,
)
bark_norm_tex = import_tex(
    "T_R8_BarkNormal.png",
    "T_R8_BarkNormal",
    srgb=False,
    compression=u.TextureCompressionSettings.TC_NORMALMAP,
    wrap=True,
)


# ============================================================================
# 2. M_R8_FoliageOpaque（全几何实体叶片：BLEND_OPAQUE + MSM_TwoSidedFoliage）
# ============================================================================
mg.start("M_R8_FoliageOpaque", twosided=True)
mat_leaf = mg.mat
mg.settings(
    mat_leaf,
    # 严禁 BLEND_MASKED 与 PDO，彻底消除 Nanite 可编程光栅化过绘开销
    blend_mode=u.BlendMode.BLEND_OPAQUE,
    shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,
    tangent_space_normal=True,
    two_sided=True,
    # 显式声明 Nanite 与 ISM/HISM 使用标记，防止运行时缺标记回退至灰棋盘 DefaultMaterial
    used_with_nanite=True,
    used_with_instanced_static_meshes=True,
)

uv0 = mg.node("TextureCoordinate", coordinate_index=0)
vcol = mg.node("VertexColor")
# 严格仅读取 RGB 分量，绝不触碰 Alpha 通道
vcol_r = (vcol, "R")
vcol_g = (vcol, "G")
vcol_b = (vcol, "B")

two_sign = mg.node("TwoSidedSign")
world_pos = mg.node("WorldPosition")
world_pos_rest = mg.node(
    "WorldPosition",
    world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS,
)
cam_pos = mg.node("CameraPositionWS")
cam_vec = mg.node("CameraVectorWS")
normal_ws = mg.node("VertexNormalWS")
time_node = mg.node("Time")

# 第三级变异：每株实例随机值（非实例化时引擎安全回落 0）
pir = mg.node("PerInstanceRandom")
# 第四级变异：生态自定义浮点，提供安全默认值 0.5 防止未打包自定义数据时变黑
picd0 = mg.node("PerInstanceCustomData", data_index=0, const_default_value=0.5)

species_mode = mg.node("ScalarParameter", parameter_name="SpeciesMode", default_value=0.0)
backlit_strength = mg.node("ScalarParameter", parameter_name="BacklitStrength", default_value=1.15)
wind_strength = mg.node("ScalarParameter", parameter_name="WindStrength", default_value=1.0)
wind_dir = mg.node(
    "VectorParameter",
    parameter_name="WindDir",
    default_value=u.LinearColor(0.82, 0.57, 0.0, 0.0),
)
fuzz_strength = mg.node("ScalarParameter", parameter_name="FuzzStrength", default_value=0.22)
eco_tint = mg.node(
    "VectorParameter",
    parameter_name="EcoTint",
    default_value=u.LinearColor(1.0, 1.0, 1.0, 1.0),
)

# 采样厚度图（UV0 直接匹配冻结契约：柄基 (0.5,0) -> 叶尖 (0.5,1)）
thick_sample = mg.node(
    "TextureSample",
    texture=leaf_thick_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR,
)
mg.wire(uv0, thick_sample, "UVs")

# 采样 2x2 叶脉法线图
leaf_norm_uv = clamp_tile_uv_expr(uv0, species_mode)
leaf_norm_sample = mg.node(
    "TextureSample",
    texture=leaf_norm_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
)
mg.wire(leaf_norm_uv, leaf_norm_sample, "UVs")

# 根据 SpeciesMode 选出单通道归一化叶脉厚度（0.10 嫩缘 .. 1.00 厚主脉基部）
thickness_node = mg.custom(
    """
if (Mode < 0.5 || (Mode >= 2.5 && Mode < 3.5) || (Mode >= 5.5 && Mode < 6.5)) return ThickRGB.r;
if (Mode < 1.5 || (Mode >= 3.5 && Mode < 5.5)) return ThickRGB.g;
return ThickRGB.b;
""",
    dict(Mode=species_mode, ThickRGB=thick_sample),
    1,
)

# 2a. BaseColor：物理 PBR 反照率 + 四级变异 + 谨慎 TwoSidedSign（不拉开剧烈正反明度差以兼容未来 Nanite Voxels）
leaf_base_color = mg.custom(
    """
float id = saturate(LeafID);
float ao = lerp(0.30, 1.00, saturate(CavityAO));
float shoot = saturate(TipWeight);
float inst = saturate(InstRand);
float eco = saturate(EcoData);
float t = clamp(Thick, 0.10, 1.00);

// 低频空间微起伏（仅做极柔和的色彩生态呼吸，无高频正弦条纹）
float3 wpM = RestPos * 0.008;
float ecoWave = 0.5 + 0.5 * sin(wpM.x * 0.73 + wpM.y * 0.59 + wpM.z * 0.41);

float3 colA;
float3 colB;
float3 veinTint;

if (Mode < 0.5) {
    // 红枫 Maple：深酒绯红 → 灼橙琥珀，主脉偏暗棕红
    colA = float3(0.20, 0.028, 0.018);
    colB = float3(0.46, 0.115, 0.022);
    veinTint = float3(0.14, 0.032, 0.016);
} else if (Mode < 1.5) {
    // 银杏 Ginkgo：青黄初秋 → 温润鹅黄金，主脉略偏琥珀
    colA = float3(0.30, 0.245, 0.042);
    colB = float3(0.56, 0.395, 0.048);
    veinTint = float3(0.24, 0.165, 0.030);
} else if (Mode < 2.5) {
    // 爬山虎/常春藤 Ivy：墨绿老叶 → 翠亮嫩梢（生态浮点较高时略染秋意）
    float3 deepGreen = float3(0.036, 0.105, 0.032);
    float3 youngGreen = float3(0.115, 0.235, 0.052);
    float3 autumnTouch = float3(0.28, 0.078, 0.025);
    colA = lerp(deepGreen, autumnTouch * 0.80, smoothstep(0.68, 0.96, eco + inst * 0.22 - 0.12));
    colB = lerp(youngGreen, autumnTouch * 1.15, smoothstep(0.72, 0.98, eco + id * 0.24 - 0.10));
    veinTint = lerp(float3(0.085, 0.165, 0.048), float3(0.20, 0.09, 0.035), smoothstep(0.72, 0.98, eco));
} else if (Mode < 3.5) {
    // 阔叶乔木 Broadleaf：盛夏深翠绿 → 暖阳鲜绿
    colA = float3(0.055, 0.145, 0.038);
    colB = float3(0.165, 0.295, 0.058);
    veinTint = float3(0.095, 0.195, 0.046);
} else if (Mode < 4.5) {
    // 山樱花 Sakura：绯粉花心 → 柔粉雪白花缘
    colA = float3(0.46, 0.20, 0.25);
    colB = float3(0.60, 0.43, 0.47);
    veinTint = float3(0.38, 0.14, 0.19);
} else if (Mode < 5.5) {
    // 金叶乔木 Golden：暖杏金 → 明琥珀金
    colA = float3(0.36, 0.23, 0.036);
    colB = float3(0.58, 0.38, 0.052);
    veinTint = float3(0.28, 0.17, 0.030);
} else if (Mode < 6.5) {
    // 针叶松杉 Conifer：苍翠松针深青绿 → 新梢嫩松绿
    colA = float3(0.028, 0.088, 0.042);
    colB = float3(0.072, 0.178, 0.068);
    veinTint = float3(0.038, 0.078, 0.035);
} else {
    // 灌木 Shrub：沉稳橄榄绿 → 清新嫩草绿
    colA = float3(0.048, 0.125, 0.034);
    colB = float3(0.145, 0.265, 0.055);
    veinTint = float3(0.078, 0.155, 0.042);
}

// 四级融合：单叶 aging(R) + 嫩梢进度(B) + 单株差异(PIR) + 生态场(PICD0)
float ageMix = saturate(id * 0.58 + inst * 0.24 + (eco - 0.5) * 0.25 + (ecoWave - 0.5) * 0.10);
float3 leafCol = lerp(colA, colB, ageMix);
// 嫩梢尖端略偏鲜亮年轻色调
leafCol = lerp(leafCol, colB * 1.10, shoot * 0.24);
// 脉络微色差：厚脉稍暗沉，薄叶肉通透饱满
float veinMask = smoothstep(0.26, 0.72, t);
leafCol = lerp(leafCol, veinTint, veinMask * 0.52);

// TwoSidedSign 避坑纪律：正背面反照率明度差极克制（仅 ±3%），把区分重心放在粗糙度与微绒毛
bool isBack = (TwoSign < 0.0);
float3 sideTint = isBack ? float3(0.96, 0.99, 0.97) : float3(1.02, 1.01, 0.99);
// 背面掠射角微绒毛雾感（Fuzz）
float ndotv = abs(dot(normalize(NormalWS), normalize(CamVec)));
float fuzz = isBack ? (pow(1.0 - saturate(ndotv), 3.2) * clamp(FuzzStr, 0.0, 0.5) * 0.14) : 0.0;

float3 finalCol = (leafCol * sideTint + float3(fuzz, fuzz * 1.04, fuzz * 0.98)) * EcoTint.rgb * ao;
return clamp(finalCol, 0.008, 0.62);
""",
    dict(
        Mode=species_mode,
        Thick=thickness_node,
        LeafID=vcol_r,
        CavityAO=vcol_g,
        TipWeight=vcol_b,
        InstRand=pir,
        EcoData=picd0,
        RestPos=world_pos_rest,
        TwoSign=two_sign,
        NormalWS=normal_ws,
        CamVec=cam_vec,
        FuzzStr=fuzz_strength,
        EcoTint=eco_tint,
    ),
    3,
)
mg.setout(leaf_base_color, "BASE_COLOR")

# 2b. Beer-Lambert 物理透光 T = exp(-d / MFP)：主脉 ~8%、侧脉 ~25%、叶肉 ~55%、嫩缘 ~78%
leaf_subsurface = mg.custom(
    """
float d_mm = clamp(Thick, 0.10, 1.00) * 1.20;
const float mfp_mm = 0.43; // exp(-1.20/0.43)=0.06, exp(-0.50/0.43)=0.31, exp(-0.25/0.43)=0.56, exp(-0.12/0.43)=0.76
float T = exp(-d_mm / mfp_mm);
float ao = lerp(0.18, 1.00, saturate(CavityAO));

float3 transTint;
if (Mode < 0.5) {
    // 红枫玛瑙绯红金透光
    transTint = float3(1.38, 0.46, 0.14);
} else if (Mode < 1.5) {
    // 银杏琥珀纯金透光
    transTint = float3(1.32, 1.06, 0.18);
} else if (Mode < 2.5) {
    // 爬山虎暖黄绿透光（秋意生态略偏琥珀）
    float3 greenTrans = float3(0.84, 1.28, 0.24);
    float3 autumnTrans = float3(1.32, 0.54, 0.18);
    transTint = lerp(greenTrans, autumnTrans, smoothstep(0.70, 0.96, saturate(EcoData)));
} else if (Mode < 3.5) {
    transTint = float3(0.92, 1.32, 0.28);
} else if (Mode < 4.5) {
    transTint = float3(1.38, 0.82, 0.94);
} else if (Mode < 5.5) {
    transTint = float3(1.36, 1.02, 0.22);
} else if (Mode < 6.5) {
    transTint = float3(0.48, 0.96, 0.36);
} else {
    transTint = float3(0.88, 1.24, 0.28);
}

// 嫩缘轻微增强前向通透感
float marginGlow = 1.0 + (1.0 - smoothstep(0.10, 0.22, clamp(Thick, 0.10, 1.00))) * 0.22;
float strength = clamp(Backlit, 0.0, 2.5);
// 乘以内膛 AO，防止树冠深处整团异常发光
return clamp(transTint * T * strength * ao * marginGlow * 0.62, 0.0, 0.95);
""",
    dict(
        Mode=species_mode,
        Thick=thickness_node,
        CavityAO=vcol_g,
        EcoData=picd0,
        Backlit=backlit_strength,
    ),
    3,
)
mg.setout(leaf_subsurface, "SUBSURFACE_COLOR")

# 2c. 正反面角质层粗糙度与高光分化（正面蜡质 0.30..0.42 / Specular=0.45；背面微绒毛 0.68..0.82 / Specular=0.18）
leaf_roughness = mg.custom(
    """
float id = saturate(LeafID);
float t = clamp(Thick, 0.10, 1.00);
float vein = smoothstep(0.28, 0.72, t);
float rJit = (id - 0.5) * 0.06;
if (TwoSign < 0.0) {
    // 背面柔和微绒毛高粗糙度，叶脉微哑更清晰
    return clamp(lerp(0.72, 0.80, vein) + rJit * 0.6, 0.68, 0.82);
}
// 正面角质层微蜡质低粗糙度（脉脊略哑于平滑叶肉）
return clamp(lerp(0.32, 0.41, vein) + rJit * 0.5, 0.30, 0.42);
""",
    dict(LeafID=vcol_r, Thick=thickness_node, TwoSign=two_sign),
    1,
)
mg.setout(leaf_roughness, "ROUGHNESS")

leaf_specular = mg.custom(
    """
float ao = lerp(0.30, 1.00, saturate(CavityAO));
float baseSpec = (TwoSign < 0.0) ? 0.18 : 0.45;
// 内膛暗部抑制不合理的强镜面高光
return clamp(baseSpec * ao, 0.06, 0.48);
""",
    dict(CavityAO=vcol_g, TwoSign=two_sign),
    1,
)
mg.setout(leaf_specular, "SPECULAR")

# 2d. 切线空间叶脉法线（背面脉凸略强，远景 18..42m 平滑收平防闪烁）
leaf_normal = mg.custom(
    """
float camDistM = length(WorldPos - CamPos) * 0.01;
float distFade = 1.0 - smoothstep(18.0, 42.0, camDistM);
float amp = ((TwoSign < 0.0) ? 1.10 : 0.82) * distFade;
float3 n = float3(NormSample.x * amp, NormSample.y * amp, max(NormSample.z, 0.25));
return normalize(n);
""",
    dict(NormSample=leaf_norm_sample, TwoSign=two_sign, WorldPos=world_pos, CamPos=cam_pos),
    3,
)
mg.setout(leaf_normal, "NORMAL")

# 2e. 烘焙内膛深度 AO + 叶脉凹缝微遮蔽
leaf_ao = mg.custom(
    """
float ao = lerp(0.28, 1.00, saturate(CavityAO));
float veinCrease = lerp(0.92, 1.00, 1.0 - smoothstep(0.25, 0.80, clamp(Thick, 0.10, 1.00)) * 0.45);
return clamp(ao * veinCrease, 0.25, 1.0);
""",
    dict(CavityAO=vcol_g, Thick=thickness_node),
    1,
)
mg.setout(leaf_ao, "AMBIENT_OCCLUSION")

# 2f. 根锁极轻柔风场 WPO（严格乘 VCol.B，叶柄基与贴壁藤茎 0 纹丝不动；>= 80m 彻底归零防 VSM 失效风暴）
leaf_wpo = mg.custom(
    """
float w = saturate(WindWeight);
if (w <= 0.001) return float3(0.0, 0.0, 0.0);

float camDistM = length(WorldPos - CamPos) * 0.01;
float distFade = 1.0 - smoothstep(42.0, 80.0, camDistM);
if (distFade <= 0.001) return float3(0.0, 0.0, 0.0);

float strength = clamp(WindStr, 0.0, 2.5);
float2 dir2 = normalize(float2(WindDir.x, WindDir.y) + float2(0.0001, 0.0));
float2 perp2 = float2(-dir2.y, dir2.x);
float phase = frac(LeafID * 3.71 + InstRand * 5.13) * 6.2831853;
float2 posM = WorldPos.xy * 0.01;
float spatial = dot(posM, dir2);

float gust = 0.65 + 0.35 * sin(TimeSec * 0.85 - spatial * 0.14 + phase * 0.4);
// 轻量级柔和微摇 + 叶缘细颤（幅度克制以免撕裂叶柄连接处）
float sway = sin(TimeSec * 1.55 - spatial * 0.22 + phase) * 2.6 * w * gust;
float crossSway = sin(TimeSec * 1.18 + phase * 1.7 + spatial * 0.16) * 1.1 * w;
float flutter = sin(TimeSec * 3.9 + dot(WorldPos * 0.08, float3(1.3, 1.9, 1.1)) + phase * 2.1) * 0.55 * w * gust;
float2 horiz = dir2 * sway + perp2 * crossSway;
return (float3(horiz.x, horiz.y, -abs(sway) * 0.10) + NormalWS * flutter) * strength * distFade;
""",
    dict(
        WindWeight=vcol_b,
        LeafID=vcol_r,
        InstRand=pir,
        WorldPos=world_pos,
        CamPos=cam_pos,
        TimeSec=time_node,
        NormalWS=normal_ws,
        WindStr=wind_strength,
        WindDir=wind_dir,
    ),
    3,
)
mg.setout(leaf_wpo, "WORLD_POSITION_OFFSET")

graph.recompile_material(mat_leaf)
mg.done()

# 创建全部 ready-to-use 叶片材质实例（保持既有 Maple/Ginkgo/Ivy 零破坏）
make_mic(mat_leaf, "MI_R8_MapleLeaf", {"SpeciesMode": 0.0, "BacklitStrength": 1.25, "FuzzStrength": 0.20})
make_mic(mat_leaf, "MI_R8_GinkgoLeaf", {"SpeciesMode": 1.0, "BacklitStrength": 1.20, "FuzzStrength": 0.18})
make_mic(mat_leaf, "MI_R8_IvyLeaf", {"SpeciesMode": 2.0, "BacklitStrength": 1.05, "FuzzStrength": 0.26})
make_mic(mat_leaf, "MI_R8_BroadleafLeaf", {"SpeciesMode": 3.0, "BacklitStrength": 1.05, "FuzzStrength": 0.22})
make_mic(mat_leaf, "MI_R8_SakuraLeaf", {"SpeciesMode": 4.0, "BacklitStrength": 1.32, "FuzzStrength": 0.28})
make_mic(mat_leaf, "MI_R8_GoldenLeaf", {"SpeciesMode": 5.0, "BacklitStrength": 1.25, "FuzzStrength": 0.20})
make_mic(mat_leaf, "MI_R8_ConiferLeaf", {"SpeciesMode": 6.0, "BacklitStrength": 0.65, "FuzzStrength": 0.16})
make_mic(mat_leaf, "MI_R8_ShrubLeaf", {"SpeciesMode": 7.0, "BacklitStrength": 0.95, "FuzzStrength": 0.24})


# ============================================================================
# 3. M_R8_BarkStem（无缝纵裂树皮 / 老木质藤茎，BLEND_OPAQUE + MSM_DefaultLit，无 PDO）
# ============================================================================
mg.start("M_R8_BarkStem", twosided=False)
mat_bark = mg.mat
mg.settings(
    mat_bark,
    blend_mode=u.BlendMode.BLEND_OPAQUE,
    shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,
    tangent_space_normal=True,
    two_sided=False,
    # 显式声明 Nanite 与 ISM/HISM 使用标记，避免树干/藤茎/石材回退至灰棋盘 DefaultMaterial
    used_with_nanite=True,
    used_with_instanced_static_meshes=True,
)

b_uv0 = mg.node("TextureCoordinate", coordinate_index=0)
b_vcol = mg.node("VertexColor")
b_vcol_r = (b_vcol, "R")
b_vcol_g = (b_vcol, "G")
b_mode = mg.node("ScalarParameter", parameter_name="BarkMode", default_value=0.0)
b_moss_hint = mg.node("ScalarParameter", parameter_name="MossHint", default_value=0.18)
b_tiling = mg.node("ScalarParameter", parameter_name="UVTiling", default_value=1.0)
b_normal_ws = mg.node("VertexNormalWS")

b_scaled_uv = mg.custom(
    "return UV * max(Tiling, 0.1);",
    dict(UV=b_uv0, Tiling=b_tiling),
    2,
)
b_data_sample = mg.node(
    "TextureSample",
    texture=bark_data_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR,
)
mg.wire(b_scaled_uv, b_data_sample, "UVs")

b_norm_uv = tile_uv_expr(b_scaled_uv, b_mode)
b_norm_sample = mg.node(
    "TextureSample",
    texture=bark_norm_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
)
mg.wire(b_norm_uv, b_norm_sample, "UVs")

b_height = mg.custom(
    """
if (Mode < 0.5 || (Mode >= 2.5 && Mode < 3.5) || (Mode >= 5.5 && Mode < 6.5)) return Data.r;
if (Mode < 1.5 || (Mode >= 4.5 && Mode < 5.5)) return Data.g;
return Data.b;
""",
    dict(Mode=b_mode, Data=b_data_sample),
    1,
)

bark_base = mg.custom(
    """
float h = saturate(H);
float g = saturate(Grain);
float ao = lerp(0.32, 1.00, saturate(CavityAO));
float age = saturate(AgeID);

float3 darkCol;
float3 ridgeCol;
if (Mode < 0.5) {
    // 红枫树皮：温润深灰褐纵裂皮
    darkCol = float3(0.052, 0.042, 0.036);
    ridgeCol = float3(0.145, 0.122, 0.104);
} else if (Mode < 1.5) {
    // 银杏树皮：沉稳浅灰黄深棱软木皮
    darkCol = float3(0.068, 0.060, 0.050);
    ridgeCol = float3(0.185, 0.162, 0.132);
} else if (Mode < 2.5) {
    // 老木质藤茎：深棕橄榄纤维韧皮，紧咬石壁不发黑死板
    darkCol = float3(0.045, 0.036, 0.025);
    ridgeCol = float3(0.128, 0.098, 0.066);
} else if (Mode < 3.5) {
    // 阔叶乔木树皮：深灰褐粗糙纵裂橡/榉皮
    darkCol = float3(0.048, 0.042, 0.036);
    ridgeCol = float3(0.138, 0.122, 0.104);
} else if (Mode < 4.5) {
    // 山樱花树皮：深紫褐微光樱皮
    darkCol = float3(0.056, 0.036, 0.038);
    ridgeCol = float3(0.145, 0.096, 0.092);
} else if (Mode < 5.5) {
    // 金叶乔木树皮：浅灰白暖桦皮
    darkCol = float3(0.125, 0.118, 0.105);
    ridgeCol = float3(0.285, 0.270, 0.245);
} else if (Mode < 6.5) {
    // 针叶松杉树皮：红褐鳞片松皮
    darkCol = float3(0.058, 0.034, 0.024);
    ridgeCol = float3(0.158, 0.095, 0.062);
} else {
    // 灌木茎皮：灰绿棕木质幼茎
    darkCol = float3(0.048, 0.046, 0.030);
    ridgeCol = float3(0.122, 0.112, 0.075);
}

float3 col = lerp(darkCol, ridgeCol, smoothstep(0.18, 0.85, h) * (0.86 + g * 0.24));
// 朝上面沟壑轻微积苔，增加贴壁与古木生命感
float upMask = saturate(normalize(NormalWS).z * 0.65 + 0.35);
float mossMask = smoothstep(0.55, 0.15, h) * upMask * clamp(MossHint, 0.0, 0.6) * (0.7 + age * 0.5);
col = lerp(col, float3(0.058, 0.098, 0.038), mossMask);
return clamp(col * ao, 0.01, 0.34);
""",
    dict(
        Mode=b_mode,
        H=b_height,
        Grain=(b_data_sample, "A"),
        CavityAO=b_vcol_g,
        AgeID=b_vcol_r,
        NormalWS=b_normal_ws,
        MossHint=b_moss_hint,
    ),
    3,
)
mg.setout(bark_base, "BASE_COLOR")

bark_rough = mg.custom(
    """
float h = saturate(H);
return clamp(lerp(0.92, 0.72, h), 0.68, 0.94);
""",
    dict(H=b_height),
    1,
)
mg.setout(bark_rough, "ROUGHNESS")
mg.setout(0.18, "SPECULAR")
mg.setout(b_norm_sample, "NORMAL")
bark_ao = mg.custom(
    "return clamp(lerp(0.32, 1.00, saturate(CavityAO)) * lerp(0.68, 1.00, saturate(H)), 0.24, 1.0);",
    dict(CavityAO=b_vcol_g, H=b_height),
    1,
)
mg.setout(bark_ao, "AMBIENT_OCCLUSION")

graph.recompile_material(mat_bark)
mg.done()

make_mic(mat_bark, "MI_R8_MapleBark", {"BarkMode": 0.0, "MossHint": 0.16, "UVTiling": 2.0})
make_mic(mat_bark, "MI_R8_GinkgoBark", {"BarkMode": 1.0, "MossHint": 0.14, "UVTiling": 2.0})
make_mic(mat_bark, "MI_R8_VineStem", {"BarkMode": 2.0, "MossHint": 0.28, "UVTiling": 3.0})
make_mic(mat_bark, "MI_R8_BroadleafBark", {"BarkMode": 3.0, "MossHint": 0.18, "UVTiling": 2.0})
make_mic(mat_bark, "MI_R8_SakuraBark", {"BarkMode": 4.0, "MossHint": 0.16, "UVTiling": 2.0})
make_mic(mat_bark, "MI_R8_GoldenBark", {"BarkMode": 5.0, "MossHint": 0.10, "UVTiling": 2.0})
make_mic(mat_bark, "MI_R8_ConiferBark", {"BarkMode": 6.0, "MossHint": 0.18, "UVTiling": 2.2})
make_mic(mat_bark, "MI_R8_ShrubBark", {"BarkMode": 7.0, "MossHint": 0.22, "UVTiling": 2.5})


# ============================================================================
# 4. M_R8_StoneMossTest（石灯柱/石拱门验证藤蔓贴壁潮湿青苔生物浸染）
# ============================================================================
mg.start("M_R8_StoneMossTest", twosided=False)
mat_stone = mg.mat
mg.settings(
    mat_stone,
    blend_mode=u.BlendMode.BLEND_OPAQUE,
    shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,
    tangent_space_normal=True,
    two_sided=False,
    # 显式声明 Nanite 与 ISM/HISM 使用标记，避免树干/藤茎/石材回退至灰棋盘 DefaultMaterial
    used_with_nanite=True,
    used_with_instanced_static_meshes=True,
)

s_wp = mg.node("WorldPosition")
s_normal_ws = mg.node("VertexNormalWS")
s_vcol = mg.node("VertexColor")
s_vcol_g = (s_vcol, "G")
s_uv0 = mg.node("TextureCoordinate", coordinate_index=0)

# 距离场接触检测（当 DefaultEngine.ini 或命令行开启 r.GenerateMeshDistanceFields=1 时生效）
# UE 5.9 中 Position 为可选输入，留空时默认自动采样当前像素世界坐标
dtns = mg.node("DistanceToNearestSurface")

s_use_df = mg.node("ScalarParameter", parameter_name="UseDistanceField", default_value=0.0)
s_contact_cm = mg.node("ScalarParameter", parameter_name="ContactDistCm", default_value=22.0)
s_moss_str = mg.node("ScalarParameter", parameter_name="MossStrength", default_value=0.85)
s_anchor_ws = mg.node(
    "VectorParameter",
    parameter_name="MossAnchorWS",
    default_value=u.LinearColor(0.0, 0.0, 0.0, 0.0),
)
s_anchor_rad = mg.node("ScalarParameter", parameter_name="MossAnchorRadiusCm", default_value=140.0)

# 复用无缝肌理高度场为石材做细微颗粒起伏与青苔边缘撕裂
s_noise_sample = mg.node(
    "TextureSample",
    texture=bark_data_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR,
)
s_noise_uv = mg.custom("return WorldPos.xy * 0.0045 + float2(WorldPos.z * 0.0021, 0.0);", dict(WorldPos=s_wp), 2)
mg.wire(s_noise_uv, s_noise_sample, "UVs")

# 统一计算潮湿浸染权重 wetMask 与青苔覆盖权重 mossMask
moss_factor = mg.custom(
    """
float n = saturate(NoiseA * 0.7 + NoiseTex.r * 0.3);
float upFace = smoothstep(0.15, 0.75, normalize(NormalWS).z);
float contactAO = 1.0 - saturate(CavityAO);

// 路径 A：真实网格距离场接触（0..22cm 自动渗水压暗 + 长苔）
float dfDist = max(DFDist, 0.0);
float dfContact = 1.0 - smoothstep(0.0, max(ContactCm, 2.0), dfDist);

// 路径 B：MDF 默认关闭时的优雅降级（顶点接触 AO + 锚点球范围 + 朝上积水苔）
float anchorDist = length(WorldPos - AnchorWS.rgb);
float anchorMask = (AnchorRad > 1.0) ? (1.0 - smoothstep(AnchorRad * 0.25, AnchorRad, anchorDist)) : 0.0;
float fallback = saturate(max(contactAO * 1.15, anchorMask * 0.72) + upFace * 0.28);

float rawContact = (UseDF > 0.5) ? max(dfContact, contactAO * 0.35) : fallback;
float edgeNoise = smoothstep(0.28, 0.78, rawContact + (n - 0.5) * 0.42);
return clamp(edgeNoise * clamp(MossStr, 0.0, 1.0), 0.0, 1.0);
""",
    dict(
        NoiseTex=s_noise_sample,
        NoiseA=(s_noise_sample, "A"),
        NormalWS=s_normal_ws,
        CavityAO=s_vcol_g,
        DFDist=dtns,
        ContactCm=s_contact_cm,
        UseDF=s_use_df,
        WorldPos=s_wp,
        AnchorWS=s_anchor_ws,
        AnchorRad=s_anchor_rad,
        MossStr=s_moss_str,
    ),
    1,
)

stone_base = mg.custom(
    """
float n = saturate(NoiseA * 0.65 + NoiseTex.g * 0.35);
float3 dryStone = lerp(float3(0.22, 0.215, 0.20), float3(0.32, 0.305, 0.28), n);
// 渗水边缘压暗（浸润石材比干石暗 38% 左右）
float wetHalo = smoothstep(0.06, 0.42, Moss);
float3 wetStone = dryStone * lerp(1.0, 0.56, wetHalo);
// 湿润天鹅绒青苔
float3 mossCol = lerp(float3(0.048, 0.095, 0.028), float3(0.092, 0.148, 0.042), n);
float mossCover = smoothstep(0.28, 0.78, Moss);
return clamp(lerp(wetStone, mossCol, mossCover), 0.015, 0.42);
""",
    dict(NoiseTex=s_noise_sample, NoiseA=(s_noise_sample, "A"), Moss=moss_factor),
    3,
)
mg.setout(stone_base, "BASE_COLOR")

stone_rough = mg.custom(
    """
float wetHalo = smoothstep(0.05, 0.36, Moss);
float mossCover = smoothstep(0.32, 0.80, Moss);
// 干石 0.82 -> 渗水湿石边缘 0.28 -> 厚青苔哑光绒面 0.76
float r = lerp(0.82, 0.28, wetHalo);
return clamp(lerp(r, 0.76, mossCover), 0.24, 0.88);
""",
    dict(Moss=moss_factor),
    1,
)
mg.setout(stone_rough, "ROUGHNESS")

stone_spec = mg.custom(
    """
float wetHalo = smoothstep(0.05, 0.36, Moss);
float mossCover = smoothstep(0.32, 0.80, Moss);
return clamp(lerp(lerp(0.32, 0.62, wetHalo), 0.22, mossCover), 0.18, 0.68);
""",
    dict(Moss=moss_factor),
    1,
)
mg.setout(stone_spec, "SPECULAR")

graph.recompile_material(mat_stone)
mg.done()

u.log("SAO_R8_MATERIAL_LAB_ALL_OK")
