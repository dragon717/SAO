# Run by the isolated Unreal editor. Read the shipped character presets only.
import unreal as ue
import json
import os
from pathlib import Path
root = Path(__file__).parent
r = ue.AssetRegistryHelpers.get_asset_registry()
r.wait_for_completion()
r.scan_paths_synchronous(['/Game', '/MetaHumanCharacter/Optional/Presets'], force_rescan=True)
copy_mesh = next(getattr(ue,k).copy_mesh_from_skeletal_mesh for k in dir(ue)
                 if k.startswith('GeometryScript_') and hasattr(getattr(ue,k),'copy_mesh_from_skeletal_mesh'))
def xyz(p):
    return [p.x,p.y,p.z]
def transform(t):
    return [*xyz(t.rotation),t.rotation.w,*xyz(t.translation),*xyz(t.scale3d)]
def export_mesh(path, asset):
    if path.exists():
        return
    mesh=ue.DynamicMesh()
    opt=ue.GeometryScriptMeshReadLOD()
    opt.lod_index=0
    assert copy_mesh(asset,mesh,ue.GeometryScriptCopyMeshFromAssetOptions(),opt)[1]==ue.GeometryScriptOutcomePins.SUCCESS
    bones=[[str(b.name),b.parent_index,transform(b.world_transform)] for b in mesh.get_all_bones_info()[1]]
    name=path.stem
    vertices=[]
    for i in range(mesh.get_vertex_count()):
        v=mesh.get_vertex_position(i)[0]
        weights=[[x.bone_index,x.weight] for x in mesh.get_vertex_bone_weights(i)[1]]
        vertices.append([i,*xyz(v),weights])
    triangles=[]
    for i in range(mesh.get_triangle_count()):
        t=mesh.get_triangle_indices(i)[0]
        triangles.append([mesh.get_triangle_material_id(i)[0],t.x,t.y,t.z])
    temp=path.with_suffix('.part')
    temp.write_text(json.dumps(dict(bones=bones,vertices=vertices,triangles=triangles,
        materials=[str(x.material_slot_name) for x in asset.materials]),separators=(',',':')))
    temp.replace(path)
    ue.log('NEUTRAL %s %s positions %s triangles %s bones'%(name,len(vertices),len(triangles),len(bones)))
subsystem=ue.get_editor_subsystem(ue.MetaHumanCharacterEditorSubsystem)
for name in os.environ.get('SAO_NEUTRAL_SOURCES','Aera Aoi Bo Bruce Kelvin Vivian Ada Tuya').split():
    if all((root/(name+k+'.json')).exists() for k in ('Head','Body')):
        continue
    c=ue.load_asset('/MetaHumanCharacter/Optional/Presets/'+name)
    assert c and subsystem.try_add_object_to_edit(c),name
    try:
        models={m.get_name().split('_')[0]:m for m in ue.ObjectIterator(ue.SkeletalMesh)
            if m.get_path_name().startswith('/Engine/Transient') and m.get_name().split('_')[0] in ('FaceMesh','BodyMesh')}
        assert 'FaceMesh' in models and 'BodyMesh' in models,name
        export_mesh(root/(name+'Head.json'),models['FaceMesh'])
        export_mesh(root/(name+'Body.json'),models['BodyMesh'])
    finally:
        subsystem.remove_object_to_edit(c)
    ue.SystemLibrary.collect_garbage()
