extends SceneTree

func _initialize() -> void:
	call_deferred("export_preview")

func export_preview() -> void:
	var args := OS.get_cmdline_user_args()
	var key := args[0]
	var output := args[1]
	if key.begins_with("spell-audio/"):
		var bank := preload("res://scripts/gameplay/audio.gd").new()
		bank.build()
		var slot := int(key.get_slice("/", 1))
		var result := ERR_INVALID_PARAMETER
		if slot >= 0 and slot < bank.clips.size():
			result = bank.clips[slot].save_to_wav(output)
		bank.free()
		quit(0 if result == OK else 1)
		return

	var kind := key.get_slice("/", 1)
	var model: Node3D
	if kind in ["sword", "staff"]:
		var avatar := preload("res://scripts/gameplay/avatar.gd").new()
		var weapon := avatar._make_weapon(avatar)
		model = weapon.get_child(1 if kind == "sword" else 0)
		weapon.remove_child(model)
		model.visible = true
		avatar.rig.free()
		avatar.free()
	elif kind in ["potion", "map"]:
		model = preload("res://scripts/gameplay/field_gear.gd").new().visual({"trial": {"potion_full": true}}, kind)
	else:
		quit(1)
		return
	root.add_child(model)
	var doc := GLTFDocument.new()
	var state := GLTFState.new()
	var error := doc.append_from_scene(model, state)
	if error == OK:
		error = doc.write_to_filesystem(state, output)
	model.free()
	quit(0 if error == OK else 1)
