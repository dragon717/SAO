import unreal as u
from pathlib import Path
root=Path(__file__).parent
r=u.AssetRegistryHelpers.get_asset_registry();r.wait_for_completion();r.scan_paths_synchronous(['/Game','/MetaHumanCharacter/Optional/Presets'],force_rescan=True)
s=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
def save(t,name):
 task=u.AssetExportTask();task.object=t;task.filename=str(root/(name+'.tga'));task.automated=True;task.prompt=False;task.replace_identical=True
 u.log('EXPORT '+str((name,t,u.Exporter.run_asset_export_task(task))))
for name,path in [('Ren','/Game/ForgeSource/Ren'),('Ada','/MetaHumanCharacter/Optional/Presets/Ada')]:
 c=u.load_asset(path)
 old={x.get_path_name() for x in u.ObjectIterator(u.Texture2D)}
 oldMeshes={m.get_path_name() for m in u.ObjectIterator(u.SkeletalMesh)}
 assert s.try_add_object_to_edit(c)
 for t in u.ObjectIterator(u.Texture2D):
  if t.get_path_name() in old:continue
  for suffix in ['Basecolor','Normal','Cavity']:
   if t.get_name().startswith('T_Face_Editable_'+suffix+'_') and 'Animated' not in t.get_name():u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'Forge.DumpFace '+t.get_name()+' '+name+'_'+suffix)
 for m in u.ObjectIterator(u.SkeletalMesh):
  if m.get_path_name() in oldMeshes or not m.get_path_name().startswith('/Engine/Transient'):continue
  for slot in m.materials:
   mat=slot.material_interface
   if not isinstance(mat,u.MaterialInstanceDynamic):continue
   for p in u.MaterialEditingLibrary.get_texture_parameter_names(mat.get_base_material()):
    t=mat.get_texture_parameter_value(p)
    if t and str(slot.material_slot_name).startswith('eyeLeft') and str(p) in ('Iris','Sclera Basecolor'):save(t,name+'_'+str(p))
    if t and str(slot.material_slot_name).startswith('body_shader') and str(p) in ('Basecolor','Normal'):save(t,name+'_Temp_'+str(p))
    if t:u.log('PARAM '+str((name,slot.material_slot_name,p,t.get_path_name())))
 s.remove_object_to_edit(c)
