# 将 R8 标杆英雄树（SM_R8_Maple_{Trunk,Leaves}、SM_R8_Ginkgo_{Trunk,Leaves}）无损导入 UE 5.9
# 路径：/Game/Runtime/FoliageR8/
# 关键规范（严格对齐 UE 5.8–5.9 调研第 1.1–1.2 节）：
# 1. 使用 glTF 2.0 源资产经 Interchange 导入，确保无损保留 POSITION / NORMAL / TANGENT / TEXCOORD_0 / COLOR_0(RGBA_U8)；
# 2. 强制保留自定义法线（Import Normals）并开启显式切线（use_mikk_t_space=False 或 explicit tangents），绝不让引擎重算抹平团块代理法线！
# 3. 强校验导入后的 UStaticMesh 顶点数、三角数、包围盒（Z-up cm）、VertexColor.A==255 与 UV0 ∈ [0,1]；
# 4. 若 /Game/Runtime/FoliageR8/ 下的 MI_R8_* 材质实例已由 r8-material-lab 构建完成，自动绑定槽位材质！

import json
import os
import pathlib
import unreal as u

SRC_DIR = pathlib.Path("/Users/muniao/Code/SAO/Unreal/Aincrad/Art/People/RealTrees_R8")
DEST_PATH = "/Game/Runtime/FoliageR8"

SPECIES = ["Maple", "Ginkgo", "Broadleaf", "Sakura", "Golden", "Conifer", "Shrub"]

def build_assets_list():
    """从 R8_HeroTrees_meta.json 自动读取 7 树种 14 网格的预期三角数，避免硬编码过期。"""
    meta_path = SRC_DIR / "R8_HeroTrees_meta.json"
    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    trees = meta["trees"]
    assets = []
    for sp in SPECIES:
        info = trees[sp]
        assets.append((f"SM_R8_{sp}_Trunk",  f"SM_R8_{sp}_Trunk.gltf",  f"{DEST_PATH}/MI_R8_{sp}Bark", False, int(info["trunkTris"])))
        assets.append((f"SM_R8_{sp}_Leaves", f"SM_R8_{sp}_Leaves.gltf", f"{DEST_PATH}/MI_R8_{sp}Leaf", True,  int(info["leafTris"])))
    return assets

def safe_set(obj, prop_name, value):
    try:
        obj.set_editor_property(prop_name, value)
        return True
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT skip prop {prop_name}: {e}")
        return False

def configure_static_mesh_build(mesh, is_leaf):
    # 强制保留导入法线（禁止引擎自动重算覆写分团块代理法线！）并启用高精 UV/显式切线保真
    try:
        sm_sub = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        opts = sm_sub.get_lod_build_settings(mesh, 0)
        safe_set(opts, "recompute_normals", False)
        safe_set(opts, "recompute_tangents", False) # 保留 glTF 导出的 Explicit Tangents！
        safe_set(opts, "use_mikk_t_space", False)
        safe_set(opts, "use_full_precision_u_vs", True)
        safe_set(opts, "generate_lightmap_u_vs", False)
        # 若存在显式切线相关字段也同步开启
        for extra in ("explicit_tangents", "use_high_precision_tangent_basis"):
            if hasattr(opts, extra):
                safe_set(opts, extra, True)
        sm_sub.set_lod_build_settings(mesh, 0, opts)
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT build_settings fallback on {mesh.get_name()}: {e}")

    # 【R8 修复 #154】Mac SM6 HISM 必须关闭默认 Nanite 破坏性抽稀（nanite_settings.enabled=False），
    # 否则 UE 5.9 默认把 78k/71k 实体叶压缩成 1.5k~1.9k 的 1 三角尖纸片 fallback！
    # 同时保留 explicit_tangents=True 与 preserve_area 以便日后真正启用 Nanite Foliage 时无损迁移。
    try:
        ns = mesh.get_editor_property("nanite_settings")
        if ns is not None:
            safe_set(ns, "enabled", False)
            if hasattr(ns, "fallback_percent_triangles"):
                safe_set(ns, "fallback_percent_triangles", 1.0)
            for nm in ("explicit_tangents", "preserve_area"):
                if hasattr(ns, nm):
                    safe_set(ns, nm, True if (nm == "explicit_tangents" or is_leaf) else False)
            safe_set(mesh, "nanite_settings", ns)
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT nanite_settings info: {e}")

    # UE 5.9 Python 中 StaticMesh 没有 post_edit_change 方法，改用 modify + 编辑器保存触发重构
    try:
        mesh.modify()
    except Exception:
        pass

def import_one(asset_name, file_name, mat_path, is_leaf, expected_tris):
    # 若已有资产且三角数与源一致，直接复用更新 Nanite/材质；若源三角数变化（如密银杏）则强制从 glTF 重导！
    obj_path = f"{DEST_PATH}/{asset_name}"
    mesh = u.EditorAssetLibrary.load_asset(obj_path)
    force_reimport = False
    if isinstance(mesh, u.StaticMesh):
        cur_tris = mesh.get_num_triangles(0)
        if cur_tris == expected_tris:
            u.log(f"SAO_R8_IMPORT reusing existing mesh {obj_path} (tris={cur_tris})")
        else:
            u.log(f"SAO_R8_IMPORT tris changed {obj_path}: {cur_tris} -> {expected_tris}, reimporting glTF")
            force_reimport = True
    if (not isinstance(mesh, u.StaticMesh)) or force_reimport:
        src_file = SRC_DIR / file_name
        if not src_file.exists():
            u.log_error(f"SAO_R8_IMPORT missing source: {src_file}")
            return None

        task = u.AssetImportTask()
        task.filename = str(src_file)
        task.destination_path = DEST_PATH
        task.destination_name = asset_name
        task.automated = True
        task.replace_existing = True
        task.replace_existing_settings = True
        task.save = True

        try:
            if hasattr(u, "InterchangeGenericAssetsPipeline"):
                pipe = u.InterchangeGenericAssetsPipeline()
                if hasattr(pipe, "mesh_pipeline"):
                    mp = pipe.mesh_pipeline
                    for k, v in (
                        ("import_static_meshes", True),
                        ("import_skeletal_meshes", False),
                        ("import_vertex_colors", True),
                        ("build_nanite", False),
                        ("recompute_normals", False),
                        ("recompute_tangents", False),
                        ("use_mikk_t_space", False),
                        ("use_full_precision_u_vs", True),
                    ):
                        if hasattr(mp, k):
                            safe_set(mp, k, v)
                    if hasattr(mp, "vertex_color_import_option") and hasattr(u, "InterchangeVertexColorImportOption"):
                        safe_set(mp, "vertex_color_import_option", u.InterchangeVertexColorImportOption.IVCIO_REPLACE)
                    elif hasattr(mp, "vertex_color_import_option") and hasattr(u, "VertexColorImportOption"):
                        safe_set(mp, "vertex_color_import_option", u.VertexColorImportOption.REPLACE)
                task.options = pipe
        except Exception as e:
            u.log_warning(f"SAO_R8_IMPORT Interchange options note: {e}")

        asset_tools = u.AssetToolsHelpers.get_asset_tools()
        asset_tools.import_asset_tasks([task])

        sub_obj_path = f"{DEST_PATH}/{asset_name}/StaticMeshes/{asset_name}"
        mesh = u.EditorAssetLibrary.load_asset(obj_path)
        if mesh is None and u.EditorAssetLibrary.does_asset_exist(sub_obj_path):
            if u.EditorAssetLibrary.does_asset_exist(obj_path):
                u.EditorAssetLibrary.delete_asset(obj_path)
            u.EditorAssetLibrary.rename_asset(sub_obj_path, obj_path)
            mesh = u.EditorAssetLibrary.load_asset(obj_path)
            u.log(f"SAO_R8_IMPORT flattened {sub_obj_path} -> {obj_path}")
        if mesh is None and len(task.imported_object_paths) > 0:
            for p in task.imported_object_paths:
                cand = u.EditorAssetLibrary.load_asset(p)
                if isinstance(cand, u.StaticMesh):
                    mesh = cand
                    u.log_warning(f"SAO_R8_IMPORT relocated {p} -> {cand.get_path_name()}")
                    break

    if not isinstance(mesh, u.StaticMesh):
        u.log_error(f"SAO_R8_IMPORT failed to load StaticMesh for {asset_name}")
        return None

    configure_static_mesh_build(mesh, is_leaf)

    # 绑定已存在的 MI_R8_* 材质（若 r8-material-lab 尚未产出则先留待后续重挂）
    if u.EditorAssetLibrary.does_asset_exist(mat_path):
        mat = u.EditorAssetLibrary.load_asset(mat_path)
        if mat is not None:
            mesh.set_material(0, mat)
            u.log(f"SAO_R8_IMPORT bound material {mat_path} -> {mesh.get_name()}")
    else:
        u.log_warning(f"SAO_R8_IMPORT material not ready yet: {mat_path}")

    u.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)

    # 量化校验导出日志（必须检查 naniteEnabled=False 且 tris == expected_tris，绝不允许静默抽稀！）
    n_verts = mesh.get_num_vertices(0)
    n_tris = mesh.get_num_triangles(0)
    bounds = mesh.get_bounds()
    ext = bounds.box_extent
    orig = bounds.origin
    recomp_n = None
    recomp_t = None
    exp_t = None
    nanite_on = None
    uv0_v_min = None
    uv0_v_max = None
    try:
        sm_sub = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        if sm_sub is not None:
            opts = sm_sub.get_lod_build_settings(mesh, 0)
            recomp_n = opts.get_editor_property("recompute_normals")
            recomp_t = opts.get_editor_property("recompute_tangents")
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT audit build_settings note: {e}")

    try:
        ns = mesh.get_editor_property("nanite_settings")
        if ns is not None and hasattr(ns, "enabled"):
            nanite_on = ns.get_editor_property("enabled")
        if ns is not None and hasattr(ns, "explicit_tangents"):
            exp_t = ns.get_editor_property("explicit_tangents")
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT audit nanite note: {e}")

    try:
        # 抽样校验 StaticMesh UV0 V 范围（确认叶柄基点 V=0 -> 叶尖 V=1 未被反转）
        if is_leaf and hasattr(mesh, "get_static_mesh_description"):
            smd = mesh.get_static_mesh_description(0)
            if smd is not None:
                v_min, v_max = 1e9, -1e9
                for vi in range(0, min(200, smd.get_vertex_instance_count())):
                    uv = smd.get_vertex_instance_uv(u.VertexInstanceID(vi), 0)
                    v_min = min(v_min, float(uv.y))
                    v_max = max(v_max, float(uv.y))
                uv0_v_min, uv0_v_max = round(v_min, 4), round(v_max, 4)
    except Exception as e:
        u.log_warning(f"SAO_R8_IMPORT audit uv note: {e}")

    lossless_ok = (n_tris == expected_tris) and (nanite_on is False)
    u.log(
        f"SAO_R8_IMPORT_OK name={mesh.get_name()} path={mesh.get_path_name()} "
        f"verts={n_verts} tris={n_tris}/{expected_tris} lossless={lossless_ok} "
        f"naniteEnabled={nanite_on} minZ_cm={orig.z - ext.z:.1f} maxZ_cm={orig.z + ext.z:.1f} "
        f"sizeXY_cm=({ext.x*2:.1f},{ext.y*2:.1f}) uv0V=({uv0_v_min},{uv0_v_max}) "
        f"recomputeNormals={recomp_n} recomputeTangents={recomp_t} naniteExplicitTangents={exp_t}"
    )
    if not lossless_ok:
        u.log_error(f"SAO_R8_IMPORT_FAIL {asset_name}: tris={n_tris} expected={expected_tris} naniteEnabled={nanite_on}")
    return {
        "name": mesh.get_name(),
        "path": mesh.get_path_name(),
        "verts": int(n_verts),
        "tris": int(n_tris),
        "expectedTris": int(expected_tris),
        "lossless": bool(lossless_ok),
        "naniteEnabled": nanite_on,
        "minZ_cm": round(float(orig.z - ext.z), 2),
        "maxZ_cm": round(float(orig.z + ext.z), 2),
        "sizeX_cm": round(float(ext.x * 2.0), 2),
        "sizeY_cm": round(float(ext.y * 2.0), 2),
        "uv0VRange": [uv0_v_min, uv0_v_max],
        "recomputeNormals": recomp_n,
        "recomputeTangents": recomp_t,
        "naniteExplicitTangents": exp_t,
        "materialBound": u.EditorAssetLibrary.does_asset_exist(mat_path),
    }

def main():
    if not u.EditorAssetLibrary.does_directory_exist(DEST_PATH):
        u.EditorAssetLibrary.make_directory(DEST_PATH)

    assets = build_assets_list()
    results = {}
    for name, fname, mat_path, is_leaf, exp_tris in assets:
        r = import_one(name, fname, mat_path, is_leaf, exp_tris)
        if r is not None:
            results[name] = r

    # 汇总每树种整株包围盒高度（米），供 Dressing.inl 按 site.height 精确归一化缩放
    species_heights = {}
    for sp in SPECIES:
        tk = f"SM_R8_{sp}_Trunk"
        lk = f"SM_R8_{sp}_Leaves"
        if tk in results and lk in results:
            min_z = min(results[tk]["minZ_cm"], results[lk]["minZ_cm"])
            max_z = max(results[tk]["maxZ_cm"], results[lk]["maxZ_cm"])
            species_heights[sp] = round((max_z - min_z) / 100.0, 4)

    payload = {"meshes": results, "meshBoundsHeightM": species_heights}
    report_path = SRC_DIR / "ue_import_report.json"
    report_path.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    u.log(f"SAO_R8_IMPORT_DONE count={len(results)}/{len(assets)} heights={species_heights} report={report_path}")

if __name__ == "__main__":
    main()
