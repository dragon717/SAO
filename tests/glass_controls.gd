extends "res://tests/xr_controls.gd"
## Use the same XR tracker, glass projection and input state as live play.
var out:=OS.get_environment("SAO_SHOTS")
var render:=DisplayServer.get_name()!="headless" and out!=""
var mobile:bool=false
var hand:=XRHandTracker.new()

func check_panel(label:String) -> void:
	var ui=game.hud
	var mat=ui.glass
	var backed:=true
	for rect:Vector4 in mat.letters:
		var found:=false
		for panel:Vector4 in mat.panes:
			if absf(rect.x-panel.x)+rect.z-2.<=panel.z+1.01 and absf(rect.y-panel.y)+rect.w-1.<=panel.w+2.01:
				found=true
				break
		if not found:
			print("Uncovered caption ",label," ",rect)
			backed=false
	check(backed and mat.panes.size()>0 and mat.panes.size()<mat.LIMIT,label+" plate coverage")
	if label not in ["settings","smoked","below"]:check(not ui.buttons.any(func(b):return b.id=="glass_lab"),label+" no preview shortcut")

func record(tag:String) -> void:
	await wait_frames(8)
	check_panel(tag)
	if not render:return
	await RenderingServer.frame_post_draw
	check(root.get_texture().get_image().save_png(out.path_join(tag+".png"))==OK,"capture "+tag)

func stroke(delta:Vector3,seconds:float,steps:int,deliberate:=false,still:=false) -> void:
	rig.gesture_age=1.
	var from:=Vector3(-.15,.03,-.4)
	for j in range(steps+1):
		var p:=from+delta*float(j)/steps
		rig.track_gesture(p,seconds/steps,&"sample",from if still else p,false,deliberate)
		if rig.gesture_cooldown>0.:break

func focus_target(id:String) -> void:
	var pixel:=button_pixel(id)
	if mobile:
		var ray:=rig.global_transform.affine_inverse()*rig.head.global_transform
		pose(eyes,ray.looking_at(rig.to_local(rig.surface.world_at_pixel(pixel))),&"eye_gaze")
	else:
		game.hud.hover_at(pixel)

func moving_lens(id:String):
	for lens in game.hud.glass.lenses:
		if lens.key==id:return lens
	return null

func exposure() -> void:
	if not render:return
	# Render over a known luminance, through the actual eye and menu.
	var plane:=MeshInstance3D.new()
	plane.mesh=QuadMesh.new()
	plane.mesh.size=Vector2(10.,10.)
	plane.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var shader:=Shader.new()
	shader.code="shader_type spatial; render_mode unshaded,fog_disabled; uniform float energy; void fragment(){ ALBEDO=vec3(energy); }"
	var mat:=ShaderMaterial.new()
	mat.shader=shader
	plane.material_override=mat
	root.get_camera_3d().add_child(plane)
	plane.position.z=-.24
	for shade in [false,true]:
		game.hud.glass.smoked=shade
		for energy in [.0,8.]:
			mat.set_shader_parameter("energy",energy)
			var key:=("dark-" if shade else "clear-")+("sun" if energy>0. else "night")
			await wait_frames(4)
			await RenderingServer.frame_post_draw
			check(root.get_texture().get_image().save_png(out.path_join(key+".png"))==OK,"Backdrop "+key)
	game.hud.glass.smoked=false
	plane.queue_free()

func settings_probe() -> void:
	var ui=game.hud
	check(not ui.glass.smoked and not ui.handles_below and ui.glass.grips.size()==3,"Three clear panes each have a top grip")
	var top:=button_pixel("move_appearance")
	var rail:=button_pixel("tab4")
	var start:=button_pixel("strength")
	var bottom_key:="move_appearance"
	ui.activate("glass_tint")
	await wait_frames(14)
	ui.set_focus("")
	await wait_frames(14)
	await record("smoked")
	ui.activate("grip_edge")
	ui.set_focus("")
	await wait_frames(4)
	var bottom:=button_pixel(bottom_key)
	check(bottom.y>top.y+400. and ui.button_at(top)!=bottom_key,"Bottom grip replaces the old hit region")
	var delta:=Vector2(-61.,47.)
	var slider:Vector2=ui.slider_rect.position
	if mobile:
		var tip:=rig.surface.world_at_pixel(bottom)
		hand.has_tracking_data=true
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,tip+rig.surface.global_basis.z*.076)
		joint(hand,XRHandTracker.HAND_JOINT_THUMB_TIP,tip+Vector3.LEFT*.1)
		await wait_frames(3)
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,tip)
		await wait_frames(3)
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,rig.surface.world_at_pixel(bottom+delta))
		await wait_frames(5)
		hand.has_tracking_data=false
		await wait_frames(3)
	else:
		check(ui.begin_control(bottom),"Bottom bar receives desktop press")
		ui.move_control(bottom+delta)
		ui.end_control()
		await wait_frames(4)
	check(ui.ui_capture=="" and button_pixel("strength").distance_to(start+delta)<.2,"Drag moves the panel and ends cleanly")
	check(button_pixel("tab4")==rail and ui.slider_rect.position.distance_to(slider+delta)<.2,"Rail stays fixed and slider follows the window")
	ui.window_offsets.clear()
	ui.glass.smoked=false
	ui.handles_below=false
	ui.load_lens()
	check(ui.handles_below and ui.glass.smoked,"Both choices survive reloading isolated preferences")
	await wait_frames(18)
	await record("below")
	ui.activate("glass_tint")
	ui.activate("grip_edge")
	ui.set_focus("")
	await wait_frames(16)
	check(not ui.handles_below and not ui.glass.smoked and button_pixel(bottom_key)==top,"Return to clear and top")
	await exposure()

func lens_probe() -> void:
	var ui=game.hud
	var hit:=button_pixel("skill2")
	var chosen:int=ui.book_index
	var was:int=game.slot
	if mobile:rig.platform.spatial_events=false
	focus_target("skill2")
	await wait_frames(18)
	var old=moving_lens("skill2")
	check(old!=null and old.lift>.97 and old.rect.size.x>257. and ui.button_at(hit)=="skill2","Raised spell lens extends past its stationary target")
	check(ui.button_at(hit+Vector2(130,0))!="skill2","Lens overhang cannot select the spell")
	if mobile and old!=null:
		var depth:float=rig.surface.to_local(old.dome.global_position).z
		check(depth>.01 and depth<.03,"XR focus lens has real depth above the ink sheet")
		print("XR raised lens depth ",depth," m")
	await record("focus")
	focus_target("skill4")
	await wait_frames(6)
	old=moving_lens("skill2")
	var fresh=moving_lens("skill4")
	check(old!=null and fresh!=null and old.lift<1. and old.lift>0. and fresh.lift>0.,"Old lens sinks while the next one rises")
	await wait_frames(16)
	check(moving_lens("skill2")==null and moving_lens("skill4")!=null and ui.book_index==chosen and game.slot==was,"Hover changes neither selected nor equipped magic")
	if mobile:
		eyes.invalidate_pose(&"eye_gaze")
		rig.platform.spatial_events=true
	else:ui.hover_at(Vector2.ZERO)
	await wait_frames(18)
	check(moving_lens("skill4")==null,"Loss of focus clears raised lenses")


func record_route() -> void:
	var ui=game.hud
	var thickness:float=ui.glass.thickness
	game.sound.muted=false
	print("First menu frame ",Engine.get_frames_drawn())
	for n in 600:
		match n:
			12:check_panel("title")
			52:ui.focus_button("quick")
			87:ui.activate("quick")
			135:game.menu()
			166:check_panel("self")
			187:ui.focus_button("tab4")
			218:ui.activate("tab4")
			268:
				check_panel("settings")
				ui.focus_button("glass_lab")
			318:ui.activate("glass_lab")
			340:check(game.mode=="glass_lab","Lens open in recording")
			475:ui.focus_button("glass_back")
			505:ui.activate("glass_back")
			556:check(game.mode=="pause" and ui.category==4,"Recording returns to System")
		# Only animate the in-memory lens. Leave the player's saved setting alone.
		if n>=336 and n<=468:
			ui.glass.thickness=lerpf(thickness,.12,sin(PI*(n-336)/132.))
			ui.queue_redraw()
		await RenderingServer.frame_post_draw
		if n in [40,168,272,395,556]:
			check(root.get_texture().get_image().save_png(out.path_join("menu-%03d.png"%n))==OK,"Menu still "+str(n))
	print(checks," interface checks, ",failed," failed")
	rig.free()
	game.queue_free()
	await wait_frames(6)
	quit(int(failed>0))

func run() -> void:
	if render:DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=true
	game.hud.lens_path="user://sao-glass-test-%d.cfg"%OS.get_process_id()
	game.hud.load_lens()
	var subject:=OS.get_environment("SAO_SUBJECTS")
	if render and subject=="route":
		await record_route()
		return
	mobile=subject!="flat"
	if mobile:
		eyes.name=&"/user/eyes_ext"
		head.name=&"head"
		left.name=&"left_hand"
		right.name=&"right_hand"
		hand.name=&"/user/hand_tracker/right"
		for tr:XRPositionalTracker in [eyes,head,left,right,hand]:XRServer.add_tracker(tr)
		var display:=OfflineInterface.new()
		XRServer.add_interface(display)
		XRServer.primary_interface=display
		game.player.add_child(rig)
		game.xr=rig
		check(rig.setup(game,display),"Test display")
		root.use_xr=false
		root.vrs_mode=Viewport.VRS_DISABLED
		game.player.xr=rig
		game.player.first_hand.visible=false
		rig.head.fov=59.
		pose(head,Transform3D(Basis(Vector3.RIGHT,-.52),Vector3(.12,1.63,.0)))
		pose(eyes,Transform3D(Basis.IDENTITY,Vector3(.12,1.63,.0)))
	await wait_frames(67)
	await record("title")
	game.hud.activate("glass_lab")
	check(game.mode=="title","A stale preview action cannot open the lens from the title")
	game.hud.activate("quick")
	if mobile:pose(head,Transform3D(Basis.IDENTITY,Vector3(.12,1.63,.0)))
	await wait_frames(21)
	var hud=game.hud
	check(game.mode=="play" and not game.link.active,"No forced transition on quick start")
	if mobile:
		rig.gesture_cooldown=0.
		stroke(Vector3(.01,-.14,0),.29,14,false,true)
		check(game.mode=="play","A nod without hand motion is ignored")
		stroke(Vector3(.0,-.091,.0),.24,10)
		check(game.mode=="play","Nine centimetres with neutral hand does not activate")
		stroke(Vector3(.01,-.144,.16),.28,10)
		check(game.mode=="play","Depth reach is not a swipe")
		stroke(Vector3(.01,-.13,.01),.9,48)
		check(game.mode=="play","Very slow lowering is not a swipe")
		stroke(Vector3(.0,-.17,.0),.015,1)
		check(game.mode=="play","Single teleport sample ignored")
		rig.blocked=true
		stroke(Vector3(.0,-.21,.0),.32,12)
		rig.blocked=false
		check(game.mode=="play","Blocking hand reserved")
		hand.has_tracking_data=true
		for i in 12:
			var p:=rig.head.to_global(Vector3(.16,.04-.012*i,-.43))
			joint(hand,XRHandTracker.HAND_JOINT_WRIST,p)
			joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,p+Vector3.UP*.135)
			joint(hand,XRHandTracker.HAND_JOINT_THUMB_TIP,p+Vector3.UP*.139)
			await wait_frames(1)
		check(game.mode=="play","Pinching while lowering hand does not switch modes")
		rig.trails.clear()
		for i in 12:
			var p:=rig.head.to_global(Vector3(.125+.002*i,.04-.0087*i,-.47))
			joint(hand,XRHandTracker.HAND_JOINT_WRIST,p)
			joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,p+Vector3.UP*.159)
			joint(hand,XRHandTracker.HAND_JOINT_MIDDLE_FINGER_TIP,p+Vector3(.024,.158,.0))
			joint(hand,XRHandTracker.HAND_JOINT_THUMB_TIP,p+Vector3.LEFT*.064)
			await wait_frames(2)
		check(game.mode=="pause" and hud.rail_only,"Two extended fingers open on a short angled stroke")
		stroke(Vector3(-.20,0,0),.28,14)
		check(game.mode=="pause","Cooldown rejects immediate return motion")
		hand.has_tracking_data=false
		await wait_frames(28)
		await record("rail")
		var tab:=button_pixel("tab0")
		var edge:=tab+Vector2.RIGHT*33.
		check(hud.button_at(edge)=="" and hud.button_at(edge,6.)=="tab0","A near miss can select exactly one tab")
		rig.gesture_cooldown=0.
		stroke(Vector3(-.167,-.053,.01),.34,14)
		check(game.mode=="play","Left swipe with diagonal tolerance closes the rail")
		rig.gesture_cooldown=0.
		stroke(Vector3(.052,.119,.009),.34,14)
		check(game.mode=="palette","Angled upward stroke selects the palette")
		await record("palette")
		game.begin()
		await wait_frames(3)
		check(not rig.surface.hand_reach and rig.surface.world_size.is_equal_approx(rig.surface.BASE_SIZE),"Returning to play restores normal panel scale")
	else:
		game.status_time=0.
		await record("explore")
	game.menu()
	hud.select_category(0)
	await record("self")
	hud.activate("glass_lab")
	check(game.mode=="pause" and hud.category==0,"The lens action is ignored outside System")
	hud.activate("items")
	await wait_frames(33)
	await record("items")
	hud.activate("choose_sword")
	await record("equip")
	var yes:=button_pixel("item_yes")
	check(hud.button_at(yes+Vector2(30,0),7.)=="","No expansion of confirmation targets")
	if mobile:
		var tip:=rig.surface.world_at_pixel(yes)
		hand.has_tracking_data=true
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,tip)
		await wait_frames(4)
		check(hud.pending_item=="sword","Tracking appears inside confirmation without arming it")
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,tip+rig.surface.global_basis.z*.067)
		await wait_frames(3)
		joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,tip)
		await wait_frames(3)
		check(game.single_sword,"Deliberate approach and press confirms")
		hand.has_tracking_data=false
		game.menu()
	else:hud.activate("item_no")
	hud.select_category(3)
	await wait_frames(3)
	hud.activate("places")
	await wait_frames(33)
	await record("destinations")
	hud.activate("world")
	await record("transfer")
	hud.activate("transfer_no")
	hud.select_category(4)
	await record("settings")
	await settings_probe()
	check(hud.buttons.filter(func(b):return b.id=="glass_lab").size()==1,"System contains one preview")
	# The previous draw's button list can still be in use by a second
	# tracker in the frame in which the first tracker switches tabs.
	hud.select_category(0)
	hud.activate("glass_lab")
	check(game.mode=="pause" and hud.category==0,"Switching tabs disarms a stale System button before redraw")
	hud.select_category(4)
	await wait_frames(3)
	hud.activate("glass_lab")
	check(game.mode=="glass_lab","System opens the lens")
	await record("lens")
	hud.activate("glass_back")
	check(game.mode=="pause" and hud.category==4,"Lens goes back to System")
	game.book()
	await record("book")
	await lens_probe()
	game.open_techniques()
	await record("techniques")
	game.begin()
	game.open_tutorial()
	await record("guide")
	game.close_tutorial()
	game.begin()
	game.ask_reset()
	await record("reset")
	game.dismiss_reset()
	var words=game.link.words
	words.say("风见原野",game.link.view(game))
	words.step(game,.68)
	var first:Vector3=words.letters[0].global_position
	words._sweep(&"probe",first+Vector3.LEFT*.12)
	words._sweep(&"probe",first+Vector3.RIGHT*.08)
	check(is_finite(words.touched[0]) and not is_finite(words.touched[3]),"World glyphs react only along the swept path")
	if mobile:
		var pos:Vector3=words.global_position
		pose(head,Transform3D(Basis(Vector3.UP,.23),Vector3(.039,1.63,.0)))
		await wait_frames(4)
		check(words.global_position==pos,"Turning the head leaves the location in the world")
		for tracker:XRPositionalTracker in [eyes,head,left,right,hand]:XRServer.remove_tracker(tracker)
		var display=XRServer.primary_interface
		XRServer.primary_interface=null
		XRServer.remove_interface(display)
	else:rig.free()
	print(checks," interface checks, ",failed," failed")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(game.hud.lens_path))
	game.queue_free()
	await wait_frames(5)
	quit(int(failed>0))
