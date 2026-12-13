extends Node
## Present only in an editor build launched by the desktop script. A local
## one-shot request saves this viewport. No desktop, microphone or other apps.
var folder:String
var delay:=0.
var reading:=false

func _init(port:int) -> void:
	folder=ProjectSettings.globalize_path("res://build/captures/%d/"%port)

func _process(dt:float) -> void:
	delay-=dt
	if reading or delay>0.: return
	delay=.25
	var request:=folder+"request"
	if not FileAccess.file_exists(request): return
	var id:=FileAccess.get_file_as_string(request)
	if id.length()!=32 or not id.is_valid_hex_number(false): return
	reading=true
	await RenderingServer.frame_post_draw
	var img:=get_viewport().get_texture().get_image()
	if img and img.save_png(folder+id+".png")==OK and FileAccess.file_exists(request) and FileAccess.get_file_as_string(request)==id:
		DirAccess.remove_absolute(request)
	reading=false
