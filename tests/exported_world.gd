extends SceneTree
## Run as an absolute script against an exported PCK from an empty directory.
## Use --max-fps 60 for this test so the audio mixer has real time to drain.
func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	for rel in ["tools/art/cut_actor.py","制作/角色/原野剑士·曲面.glb",
			"tests/portrait.gd","tests/portrait.gdc","docs/原野对照/index.html"]:
		if FileAccess.file_exists("res://"+rel):
			printerr("Unexpected authoring file or source tree visible: ",rel)
			quit(1)
			return
	if change_scene_to_file("res://scenes/Meadow.tscn")!=OK:
		printerr("Missing the exported game scene")
		quit(1)
		return
	await scene_changed
	var game=current_scene
	game.begin()
	for i in 6: await physics_frame
	var rig=game.player.avatar.rig
	var solids:int=game.ruins.pieces.size()
	var bones:int=rig.skeleton.get_bone_count()
	var shapes:int=rig.face.mesh.get_blend_shape_count()
	var verts:int=rig.drape.coat.mesh.surface_get_array_len(0)
	var visibility:=FileAccess.get_sha256("res://art/characters/forelock.res")
	print("World from pack: ",solids," pieces / ",game.Arts.LIST.size()," spells / ",bones," bones / ",shapes," facial keys")
	print("Mantle: ",verts," vertices; ",rig.drape.points.size()," lattice nodes")
	print("Visibility data: ",visibility)
	var ok:bool=solids==537 and game.Arts.LIST.size()==10 and bones==53 and shapes==52
	ok=ok and verts==2146 and rig.drape.points.size()==144 and not visibility.is_empty()
	if ok: print("Verified current packaged assets without source tree.")
	else: printerr("The packed scene and the expected costume differ")
	game.queue_free()
	for i in 8: await process_frame
	quit(0 if ok else 1)
