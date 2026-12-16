extends "res://tests/xr_controls.gd"
## Real menu, redirected preference file, fixed player viewpoint. Use capture.py aincrad-picture.
const Picture=preload("res://scripts/world/aincrad/picture.gd")
var hud
var folder:=OS.get_environment("SAO_SHOTS")

func _initialize() -> void:
	seed(12016)
	call_deferred("run")

func settle(n:=4) -> void:
	for i in n:await process_frame
	await RenderingServer.frame_post_draw

func click(id:String) -> void:
	for button in hud.buttons:
		if button.id==id:
			var center:Vector2=hud.inset+button.rect.get_center()*hud.fit
			check(hud.button_at(center)==id,"Hit target "+id)
			hud.click(center)
			await settle()
			return
	check(false,"Missing "+id)

func shot(label:String) -> void:
	hud.hover_at(Vector2(-1,-1))
	await settle(12)
	check(root.get_texture().get_image().save_png(folder.path_join(label+".png"))==OK,"Save "+label)

func spatial_menu() -> void:
	eyes.name=&"/user/eyes_ext"
	head.name=&"head"
	left.name=&"left_hand"
	right.name=&"right_hand"
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.add_tracker(tracker)
	game.player.add_child(rig)
	game.xr=rig
	var display:=OfflineInterface.new()
	XRServer.add_interface(display)
	XRServer.primary_interface=display
	check(rig.setup(game,display),"Spatial picture panel")
	root.use_xr=false
	root.vrs_mode=Viewport.VRS_DISABLED
	game.player.xr=rig
	game.player.first_hand.visible=false
	rig.head.fov=59.
	var at:=Transform3D(Basis.IDENTITY,Vector3(0,1.65,0))
	pose(head,at)
	pose(eyes,at)
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"aim")
	pose(left,Transform3D(Basis.IDENTITY,Vector3(-.24,1.1,-.45)),&"aim")
	await settle(10)
	game.begin()
	game.link.stop()
	game.menu()
	await settle(24)
	await select_ui(button_pixel("tab4"))
	await settle(6)
	await shot("system-xr")
	await select_ui(button_pixel("pic_edit"))
	await settle(6)
	check(hud.picture_panel.opened,"Tracked pointer opens panel")
	await shot("panel-xr")
	await select_ui(button_pixel("pic_master"))
	check(not game.picture.enabled,"Spatial master off")
	await select_ui(button_pixel("pic_mode_2"))
	check(game.picture.enabled and game.picture.on("cloud"),"Spatial preset")
	check(hud.glass.spatial.get_shader_parameter("switch_count")==9,"Spatial glass switches")
	await select_ui(button_pixel("pic_back"))
	check(not hud.picture_panel.opened,"Spatial panel back")
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.remove_tracker(tracker)
	XRServer.primary_interface=null
	XRServer.remove_interface(display)

func run() -> void:
	if folder.is_empty() or not "--review" in OS.get_cmdline_user_args():
		quit(1)
		return
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	await scene_changed
	game=current_scene
	hud=game.hud
	hud.lens_path=folder.path_join("lens.cfg")
	hud.load_lens()
	game.sound.muted=true
	var p=game.picture
	p.path=folder.path_join("picture.cfg")
	if OS.get_environment("SAO_SUBJECTS")=="xr":
		await spatial_menu()
		game.queue_free()
		await wait_frames(6)
		print("Picture controls complete ",failed," failures")
		quit(int(failed>0))
		return
	rig.free()
	await physics_frame
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	await settle(48)
	game.menu()
	await settle(12)
	await click("tab4")
	await shot("system")
	hud.visible=false
	await shot("on")
	hud.visible=true
	await settle()
	await click("pic_master")
	check(not p.enabled and not game.aincrad.beryl.get_shader_parameter("luminous"),"Master off")
	check(not Picture.new(p.path).enabled,"Master persisted")
	hud.visible=false
	await shot("off")
	hud.visible=true
	await settle()
	await click("pic_master")
	await click("pic_edit")
	await shot("panel")
	check(hud.glass.switches.size()==9,"Every switch has an optical surface")
	hud.glass.smoked=true
	await shot("smoked")
	hud.glass.smoked=false
	check(hud.picture_panel.opened and p.name_of_set()=="均衡","Panel opens without losing options")
	await click("pic_mode_0")
	check(not game.aincrad.town.get_node("Canvas gap").visible,"No local shadow lamp on fast")
	await click("pic_mode_2")
	check(p.name_of_set()=="精细","Quality preset")
	for key in p.FEATURES:
		await click("pic_fx_"+key)
		check(not p.on(key),"Toggle "+key)
		await click("pic_fx_"+key)
		check(p.on(key),"Restore "+key)
	await click("pic_fx_bounce")
	check(game.aincrad.stall_surfaces[0].get_shader_parameter("stall_fill")==Vector3.ZERO,"Occlusion only")
	await click("pic_save")
	await click("pic_slot_B")
	await click("pic_mode_1")
	await click("pic_save")
	await click("pic_slot_C")
	await click("pic_mode_0")
	await click("pic_save")
	await click("pic_slot_A")
	await click("pic_save")
	check(hud.picture_panel.confirming and not p.slots.A.bounce,"Overwrite is opt-in")
	await shot("overwrite")
	await click("pic_cancel")
	await click("pic_load")
	check(not p.on("bounce") and p.on("cloud"),"Restore A")
	await click("pic_fx_sky")
	check(game.aincrad.stall_surfaces[0].get_shader_parameter("stall_fill")==-Vector3.ONE,"Volume bypass")
	await click("pic_save")
	await click("pic_replace")
	var disk:=Picture.new(p.path)
	check(disk.slots.A==p.options and disk.slots.B.bounce and not disk.slots.B.cloud and not disk.slots.C.lamps,"Independent persisted slots")
	await click("pic_back")
	check(not hud.picture_panel.opened and hud.category==4,"Return to System")
	await click("pic_edit")
	var escape:=InputEventKey.new()
	escape.pressed=true
	escape.physical_keycode=KEY_ESCAPE
	game._unhandled_input(escape)
	await settle()
	check(not hud.picture_panel.opened and game.mode=="pause","Esc goes back one page")
	await click("begin")
	check(game.travel_to("arena") and game.travel_to("meadow"),"Round trip")
	check(p.options==disk.options and game.aincrad.stall_surfaces[0].get_shader_parameter("stall_fill")==-Vector3.ONE,"Options survive travel")
	game.next_style()
	p.preset(1)
	game.apply_picture()
	check(game.aincrad.stall_surfaces[0].get_shader_parameter("stall_fill").x>0.,"Fill resumes in another art style")
	game.next_style()
	game.next_style()
	check(game.paint_style==2 and game.sky_material.get_shader_parameter("morning_light"),"Return to cinematic sky")
	print("Picture controls complete ",failed," failures")
	quit(int(failed>0))
