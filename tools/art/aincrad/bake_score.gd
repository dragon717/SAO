extends SceneTree
## Music is stored as native AudioStreamMP3 assets so the runtime never reads the film folder.
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
const BASE:="res://art/music/aincrad/"
const RAW:="res://build/sky100/sound/ascent/game/"
func _initialize() -> void:
	var length_s:=0.
	assert(DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(BASE))==OK)
	for part in ["hymn","stride","summit"]:
		var track:=AudioStreamMP3.new()
		track.data=FileAccess.get_file_as_bytes(RAW+part+".mp3")
		track.loop=true
		track.loop_offset=0.
		track.resource_name=part
		print("Stave ",part," ",track.get_length()," s, ",track.data.size()," bytes")
		if length_s==0.:length_s=track.get_length()
		if absf(length_s-90.)>.1 or absf(length_s-track.get_length())>.0001:
			push_error("The loop endpoints differ")
			quit(1)
			return
		if WriteAsset.compressed(track,BASE+part+".res")!=OK:
			quit(2)
			return
	print("Three synchronized orchestral buses saved")
	quit()

