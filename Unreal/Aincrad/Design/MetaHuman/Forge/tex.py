import unreal as u
from pathlib import Path
root=Path(__file__).parent
r=u.AssetRegistryHelpers.get_asset_registry();r.wait_for_completion();r.scan_paths_synchronous(['/Game','/MetaHumanCharacter/Optional/Presets'],force_rescan=True)
s=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
c=u.load_asset('/MetaHumanCharacter/Optional/Presets/Ada')
assert s.try_add_object_to_edit(c)
for t in u.ObjectIterator(u.Texture2D):
 if '/Engine/Transient' in t.get_path_name() or 'ForgeSource' in t.get_path_name():
  u.log('TEX '+str((t.get_path_name(),t.blueprint_get_size_x(),t.blueprint_get_size_y())))
for m in u.ObjectIterator(u.SkeletalMesh):
 if m.get_path_name().startswith('/Engine/Transient'):u.log('MATS '+str([(str(x.material_slot_name),str(x.material_interface)) for x in m.materials]))
s.remove_object_to_edit(c)
