"""将 R8 力学攀附藤蔓标杆（SM_R8_Vine_L1Lamp_{Stem,Leaves}、SM_R8_Vine_L5Arch_{Stem,Leaves}
以及零偏差对齐石材代理 SM_R8_StoneProxy_{L1Lamp,L5Arch}）通过 glTF 2.0 Interchange 无损导入 UE 5.9。

之所以改用 glTF 2.0（与 r8-hero-trees 严格对齐），是为了 100% 无损保留：
1) POSITION（Z-up 米 -> glTF Y-up -> UE Z-up 厘米，与英雄树及 StoneProxy 零偏差）；
2) NORMAL + TANGENT（强制 Import Normals + Explicit Tangents，禁止重算破坏叶片软法线）；
3) TEXCOORD_0（归一化叶面局部 UV0 ∈ [0,1]）；
4) COLOR_0 RGBA_U8（R=成簇秋绯 ID, G=叠压 AO, B=动态风权, A 恒为 255 防 Nanite Voxels 覆写！）。
"""
import json
import pathlib
import unreal as u

SRC_DIR = pathlib.Path("/Users/muniao/Code/SAO/Unreal/Aincrad/Art/People/Vines_R8")
DEST_PATH = "/Game/Runtime/FoliageR8"

ASSETS = [
    ("SM_R8_Vine_L1Lamp_Stem",     "SM_R8_Vine_L1Lamp_Stem.gltf",     f"{DEST_PATH}/MI_R8_VineStem",      False),
    ("SM_R8_Vine_L1Lamp_Leaves",   "SM_R8_Vine_L1Lamp_Leaves.gltf",   f"{DEST_PATH}/MI_R8_IvyLeaf",       True),
    ("SM_R8_Vine_L5Arch_Stem",     "SM_R8_Vine_L5Arch_Stem.gltf",     f"{DEST_PATH}/MI_R8_VineStem",      False),
    ("SM_R8_Vine_L5Arch_Leaves",   "SM_R8_Vine_L5Arch_Leaves.gltf",   f"{DEST_PATH}/MI_R8_IvyLeaf",       True),
    ("SM_R8_Vine_L2Bridge_Stem",   "SM_R8_Vine_L2Bridge_Stem.gltf",   f"{DEST_PATH}/MI_R8_VineStem",      False),
    ("SM_R8_Vine_L2Bridge_Leaves", "SM_R8_Vine_L2Bridge_Leaves.gltf", f"{DEST_PATH}/MI_R8_IvyLeaf",       True),
    ("SM_R8_Vine_L3Falls_Stem",    "SM_R8_Vine_L3Falls_Stem.gltf",    f"{DEST_PATH}/MI_R8_VineStem",      False),
    ("SM_R8_Vine_L3Falls_Leaves",  "SM_R8_Vine_L3Falls_Leaves.gltf",  f"{DEST_PATH}/MI_R8_IvyLeaf",       True),
    ("SM_R8_Vine_L6Island_Stem",   "SM_R8_Vine_L6Island_Stem.gltf",   f"{DEST_PATH}/MI_R8_VineStem",      False),
    ("SM_R8_Vine_L6Island_Leaves", "SM_R8_Vine_L6Island_Leaves.gltf", f"{DEST_PATH}/MI_R8_IvyLeaf",       True),
    ("SM_R8_StoneProxy_L1Lamp",    "StoneProxy_L1Lamp.gltf",          f"{DEST_PATH}/M_R8_StoneMossTest",  False),
    ("SM_R8_StoneProxy_L5Arch",    "StoneProxy_L5Arch.gltf",          f"{DEST_PATH}/M_R8_StoneMossTest",  False),
]


def safe_set(obj, prop_name, value):
    try:
        obj.set_editor_property(prop_name, value)
        return True
    except Exception as e:
        u.log_warning(f"SAO_R8_VINE_IMPORT skip prop {prop_name}: {e}")
        return False


def configure_static_mesh(mesh, is_leaf):
    # 强制保留导入法线与显式切线，禁用自动重算
    try:
        sm_sub = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        opts = sm_sub.get_lod_build_settings(mesh, 0)
        safe_set(opts, "recompute_normals", False)
        safe_set(opts, "recompute_tangents", False)
        safe_set(opts, "use_mikk_t_space", False)
        safe_set(opts, "use_full_precision_u_vs", True)
        safe_set(opts, "generate_lightmap_u_vs", False)
        for extra in ("explicit_tangents", "use_high_precision_tangent_basis"):
            if hasattr(opts, extra):
                safe_set(opts, extra, True)
        sm_sub.set_lod_build_settings(mesh, 0, opts)
    except Exception as e:
        u.log_warning(f"SAO_R8_VINE_IMPORT build_settings note on {mesh.get_name()}: {e}")

    # 强制关闭 UE 5.9 默认 Nanite 破坏性抽稀（Mac HISM 实机下 Nanite fallback 会将 48,448 tris
    # 压成 1,264 tris 的尖纸片！），确保 100% 无损保留全部 3D 实体心形三裂叶与叶柄三角面！
    try:
        ns = mesh.get_editor_property("nanite_settings")
        if ns is not None:
            safe_set(ns, "enabled", False)
            safe_set(ns, "fallback_percent_triangles", 1.0)
            for nm in ("explicit_tangents", "preserve_area"):
                if hasattr(ns, nm):
                    safe_set(ns, nm, True if (nm == "explicit_tangents" or is_leaf) else False)
            safe_set(mesh, "nanite_settings", ns)
    except Exception as e:
        u.log_warning(f"SAO_R8_VINE_IMPORT nanite_settings note: {e}")

    # 显式重建 LOD0 以使 nanite_settings.enabled=False 立即生效并反映到 get_num_triangles(0)
    try:
        sm_sub = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        opts = sm_sub.get_lod_build_settings(mesh, 0)
        safe_set(opts, "recompute_normals", False)
        safe_set(opts, "recompute_tangents", False)
        sm_sub.set_lod_build_settings(mesh, 0, opts)
    except Exception:
        pass

    try:
        mesh.modify()
    except Exception:
        pass


def import_one(asset_name, file_name, mat_path, is_leaf):
    src_file = SRC_DIR / file_name
    if not src_file.exists():
        u.log_error(f"SAO_R8_VINE_IMPORT missing source: {src_file}")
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
        u.log_warning(f"SAO_R8_VINE_IMPORT Interchange options note: {e}")

    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    obj_path = f"{DEST_PATH}/{asset_name}"
    sub_obj_path = f"{DEST_PATH}/{asset_name}/StaticMeshes/{asset_name}"
    mesh = u.EditorAssetLibrary.load_asset(obj_path)
    if mesh is None and u.EditorAssetLibrary.does_asset_exist(sub_obj_path):
        if u.EditorAssetLibrary.does_asset_exist(obj_path):
            u.EditorAssetLibrary.delete_asset(obj_path)
        u.EditorAssetLibrary.rename_asset(sub_obj_path, obj_path)
        mesh = u.EditorAssetLibrary.load_asset(obj_path)
        u.log(f"SAO_R8_VINE_IMPORT flattened {sub_obj_path} -> {obj_path}")
    if mesh is None and len(task.imported_object_paths) > 0:
        for p in task.imported_object_paths:
            cand = u.EditorAssetLibrary.load_asset(p)
            if isinstance(cand, u.StaticMesh):
                mesh = cand
                u.log_warning(f"SAO_R8_VINE_IMPORT relocated {p} -> {cand.get_path_name()}")
                break

    if not isinstance(mesh, u.StaticMesh):
        u.log_error(f"SAO_R8_VINE_IMPORT failed for {asset_name} (imported={task.imported_object_paths})")
        return None

    configure_static_mesh(mesh, is_leaf)

    if u.EditorAssetLibrary.does_asset_exist(mat_path):
        mat = u.EditorAssetLibrary.load_asset(mat_path)
        if mat is not None:
            mesh.set_material(0, mat)
            u.log(f"SAO_R8_VINE_IMPORT bound {mat_path} -> {mesh.get_name()}")
    else:
        u.log_warning(f"SAO_R8_VINE_IMPORT material missing: {mat_path}")

    u.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)

    n_verts = mesh.get_num_vertices(0)
    n_tris = mesh.get_num_triangles(0)
    bounds = mesh.get_bounds()
    ext = bounds.box_extent
    orig = bounds.origin
    recomp_n, recomp_t, exp_t, ns_enabled = None, None, None, None
    try:
        sm_sub = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        opts = sm_sub.get_lod_build_settings(mesh, 0)
        recomp_n = opts.get_editor_property("recompute_normals")
        recomp_t = opts.get_editor_property("recompute_tangents")
        ns = mesh.get_editor_property("nanite_settings")
        if hasattr(ns, "enabled"):
            ns_enabled = ns.get_editor_property("enabled")
        if hasattr(ns, "explicit_tangents"):
            exp_t = ns.get_editor_property("explicit_tangents")
    except Exception:
        pass

    u.log(
        f"SAO_R8_VINE_IMPORT_OK name={mesh.get_name()} path={mesh.get_path_name()} "
        f"verts={n_verts} tris={n_tris} naniteEnabled={ns_enabled} "
        f"minZ_cm={orig.z - ext.z:.1f} maxZ_cm={orig.z + ext.z:.1f} "
        f"sizeXY_cm=({ext.x*2:.1f},{ext.y*2:.1f}) "
        f"recomputeNormals={recomp_n} recomputeTangents={recomp_t} naniteExplicitTangents={exp_t}"
    )
    return {
        "name": mesh.get_name(),
        "path": mesh.get_path_name(),
        "verts": int(n_verts),
        "tris": int(n_tris),
        "naniteEnabled": ns_enabled,
        "minZ_cm": round(float(orig.z - ext.z), 2),
        "maxZ_cm": round(float(orig.z + ext.z), 2),
        "sizeX_cm": round(float(ext.x * 2.0), 2),
        "sizeY_cm": round(float(ext.y * 2.0), 2),
        "recomputeNormals": recomp_n,
        "recomputeTangents": recomp_t,
        "naniteExplicitTangents": exp_t,
        "materialBound": u.EditorAssetLibrary.does_asset_exist(mat_path),
    }


def main():
    if not u.EditorAssetLibrary.does_directory_exist(DEST_PATH):
        u.EditorAssetLibrary.make_directory(DEST_PATH)
    results = {}
    for name, fname, mat_path, is_leaf in ASSETS:
        r = import_one(name, fname, mat_path, is_leaf)
        if r is not None:
            results[name] = r
    report_path = SRC_DIR / "ue_import_report.json"
    report_path.write_text(json.dumps(results, indent=2, ensure_ascii=False), encoding="utf-8")
    u.log(f"SAO_R8_VINE_IMPORT_DONE count={len(results)}/{len(ASSETS)} report={report_path}")


if __name__ == "__main__":
    main()
