extends RefCounted
## A reader may launch the game during a long texture write. Publish each finished
## resource by a same-directory rename so it never observes a partially written header.
static func compressed(asset:Resource,path:String) -> Error:
	var scratch:=path.get_base_dir().path_join(".%s.%d.%s"%[path.get_file().get_basename(),OS.get_process_id(),path.get_extension()])
	var err:=ResourceSaver.save(asset,scratch,ResourceSaver.FLAG_COMPRESS)
	if err!=OK:return err
	return DirAccess.rename_absolute(ProjectSettings.globalize_path(scratch),ProjectSettings.globalize_path(path))

