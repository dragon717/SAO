extends SceneTree
## One orthographic studio, two ways of constructing the same player.
## The moving cloth, face, skin and stance are from the runtime humanoid.
const Avatar=preload("res://scripts/gameplay/avatar.gd")
const Humanoid=preload("res://scripts/gameplay/humanoid.gd")
const FRAME:=1./60.
const SECONDARY:="res://制作/角色/原野剑士·曲面.glb"
var out:=OS.get_environment("SAO_SHOTS")
var subject:=OS.get_environment("SAO_SUBJECTS")
var count:=maxi(8,OS.get_environment("SAO_FRAMES").to_int())
var studio:=Node3D.new()
var camera:=Camera3D.new()
var key_light:=DirectionalLight3D.new()
var hero
var failed:=0
var checks:=0
var written:=0
var probe:FileAccess
var headless:=false
var neutral:=PackedVector3Array()
var surface_test:=preload("res://tests/tailoring_probe.gd").new()

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool,what:String) -> void:
	checks+=1
	if not ok:
		failed+=1
		printerr("FAIL  ",what)
	else:print("PASS  ",what)

func load_cut() -> PackedScene:
	var doc:=GLTFDocument.new()
	var state:=GLTFState.new()
	var bytes:=FileAccess.get_file_as_bytes(SECONDARY)
	if bytes.is_empty() or doc.append_from_buffer(bytes,"",state)!=OK:return null
	var dynamic:=doc.generate_scene(state)
	var packed:=PackedScene.new()
	var result:=packed.pack(dynamic)
	dynamic.free()
	if result!=OK:return null
	return packed

func booth() -> void:
	root.add_child(studio)
	studio.add_child(camera)
	camera.current=true
	camera.projection=Camera3D.PROJECTION_ORTHOGONAL
	camera.near=.016
	camera.far=40.
	var env:=Environment.new()
	env.background_mode=Environment.BG_COLOR
	env.background_color=Color("#cbd5d9")
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("#edf3ff")
	env.ambient_light_energy=.22
	env.tonemap_mode=Environment.TONE_MAPPER_LINEAR
	camera.environment=env
	var floor_mesh:=PlaneMesh.new()
	floor_mesh.size=Vector2(80.,80.)
	var deck:=MeshInstance3D.new()
	deck.mesh=floor_mesh
	var ground:=ShaderMaterial.new()
	ground.shader=Shader.new()
	ground.shader.code="""shader_type spatial;
	render_mode shadow_to_opacity,blend_mix;
	void fragment(){ ALBEDO=vec3(.051,.071,.104); ALPHA=.46; }"""
	deck.material_override=ground
	studio.add_child(deck)
	var key:=key_light
	key.light_energy=.314
	key.light_color=Color("#fff4e1")
	key.shadow_enabled=true
	key.shadow_opacity=.72
	key.shadow_blur=2.
	key.directional_shadow_max_distance=7.
	key.directional_shadow_mode=DirectionalLight3D.SHADOW_ORTHOGONAL
	studio.add_child(key)
	key.position=Vector3(2.5,4.431,-2.66)
	key.look_at(Vector3.ZERO)
	var rim:=DirectionalLight3D.new()
	rim.light_energy=.21
	rim.light_color=Color("#e7ecff")
	studio.add_child(rim)
	rim.position=Vector3(-1.45,1.18,2.93)
	rim.look_at(Vector3.ZERO)
	var sleeve:=Node3D.new()
	sleeve.visible=false
	studio.add_child(sleeve)
	hero=Avatar.new()
	studio.add_child(hero)
	var model:PackedScene=load_cut() if "direct" in subject else Humanoid.Model
	check(model!=null,"load requested construction")
	if not model:return
	hero.build(sleeve,model)
	hero.weapon.hide()
	hero.rig.carrying=false
	hero.rig.clear_grip()
	var mesh_count:=0
	for mesh:MeshInstance3D in hero.rig.skeleton.find_children("*","MeshInstance3D",false,false):
		for i in mesh.mesh.get_surface_count():
			var vertices:int=(mesh.mesh as ArrayMesh).surface_get_array_len(i)
			var index_count:int=(mesh.mesh as ArrayMesh).surface_get_array_index_len(i)
			mesh_count+=(index_count if index_count>0 else vertices)/3
	print("triangles ",mesh_count)
	check(hero.rig.skeleton.get_bone_count()==53 and hero.rig.face.mesh.get_blend_shape_count()==52,"skeleton and facial channels")
	check(hero.rig.drape.points.size()==144 and hero.rig.drape.mobile.count(0.)==18,"two cut panels and their pinned waistlines")
	var actions=hero.rig.tree.get_parent().get_node("AnimationPlayer")
	for clip in ["Idle","Walk","Sword","Invoke"]:check(actions.has_animation(clip),"animation "+clip)

func view(eye:Vector3,span:float,yaw:float,lift:float) -> void:
	camera.size=span
	camera.position=eye+Vector3(-3.3*sin(yaw),lift,-3.3*cos(yaw))
	camera.look_at(eye)

func snap(label:String,n:int) -> void:
	await RenderingServer.frame_post_draw
	var img:=root.get_texture().get_image()
	var path:=out.path_join("%s-%04d"%[label,n])
	var err:=img.save_png(path+".png") if count<=12 else img.save_jpg(path+".jpg",.97)
	if err:failed+=1
	written+=1

func frame(dt:float,wind:Vector3,speed:=0.,arm:=0.) -> void:
	hero.rig.animate(dt,speed,arm)
	hero.rig.gait.advance(hero.rig,dt,Vector3.ZERO)
	hero.rig.finish_pose(dt,wind,0.)

func pose(t:float) -> Vector3:
	# A repeatable set of actions, no authored trajectory for the cloth.
	var stride:=smoothstep(.63,1.11,t)*(1.-smoothstep(2.1,2.47,t))
	var turn:=smoothstep(2.09,2.88,t)
	var half:=smoothstep(4.34,5.15,t)
	var lift:=smoothstep(2.8,3.38,t)*(1.-smoothstep(4.19,4.51,t))
	var g:=smoothstep(4.76,5.28,t)*(1.-smoothstep(5.75,5.87,t))
	hero.rotation.y=turn*2.57-half*2.92
	var last:Vector3=hero.position
	hero.position=Vector3(.077*stride,0.,-1.49*smoothstep(.604,2.218,t))
	var velocity:Vector3=(hero.position-last)/FRAME
	hero.rig.animate(FRAME,velocity.length(),.69*lift)
	hero.rig.gait.advance(hero.rig,FRAME,velocity)
	hero.rig.orient("LeftUpperArm","LeftLowerArm",Vector3(-.44,.48,-.6),lift*.895)
	hero.rig.orient("LeftLowerArm","LeftHand",Vector3(-.061,.996,.016),lift)
	hero.rig.set_expression({"browDownLeft":.31*lift,"browDownRight":.25*lift,"jawOpen":.15*lift})
	var wind:=Vector3(5.36,.41,-3.6)*g
	hero.rig.finish_pose(FRAME,wind,0.)
	return wind

func measure(n:int,wind:Vector3) -> Dictionary:
	var fabric=hero.rig.drape
	var pinned:=.0
	var intrude:=.0
	var travel:=.0
	var kinetic:=.0
	var drift:=.0
	var valid:=true
	for i in fabric.COUNT:
		var p:Vector3=fabric.points[i]
		valid=valid and p.is_finite()
		if fabric.mobile[i]==.0:
			pinned=maxf(pinned,p.distance_to(fabric.rest[i]))
			continue
		kinetic=maxf(kinetic,p.distance_to(fabric.prev[i]))
		travel=maxf(travel,p.distance_to(neutral[i]))
		if i%fabric.PANEL>=fabric.PANEL-fabric.COLS:
			drift=maxf(drift,p.distance_to(neutral[i]))
		for k in [0,1,3,4]:
			var a:Vector3=fabric.capsules[k]
			var b:Vector3=fabric.capsules[k+1]
			var q:=Geometry3D.get_closest_point_to_segment(p,a,b)
			var radius:float=fabric._radius(k,q.distance_to(a)/a.distance_to(b))
			intrude=maxf(intrude,radius-q.distance_to(p))
	if n==0 or n==152 or n==341:
		var row:Array[float]=[]
		row.resize(fabric.COUNT)
		for j in fabric.COUNT:
			if fabric.mobile[j]==.0:continue
			row[j]=fabric.points[j].distance_to(fabric.points[j-9])/fabric.rest[j].distance_to(fabric.rest[j-9])-1.
		for index in [row.find(row.max()),row.find(row.min())]:
			print("strain ",n," #",index," ",row[index]," at ",fabric.points[index]," from ",fabric.rest[index])
	if not valid: failed+=1
	if probe:
		probe.store_csv_line([str(n),"%.6f"%(n*FRAME),"%.3f"%wind.length(),"%.5f"%pinned,"%.5f"%intrude,
			"%.5f"%fabric.peak_stretch,"%.5f"%drift,"%.5f"%fabric.lift,"%.5f"%kinetic,str(fabric.step_us),
			str(fabric.last_work),str(fabric.contact_corrections)])
	return {"pin":pinned,"clip":intrude,"drift":drift,"speed":kinetic,"travel":travel,"warp":fabric.peak_stretch}

func motion() -> void:
	hero.rig.reset_fabric()
	for j in 120:frame(FRAME,Vector3.ZERO)
	neutral=hero.rig.drape.points.duplicate()
	surface_test.build(hero.rig.drape)
	var measured={"pin":.0,"clip":.0,"drift":.0,"warp":.0}
	var residual:=.0
	var stop:=.0
	var times:Array[float]=[]
	var pulses:=.0
	var gust:=.0
	var release:=.0
	var gauge:=0.
	if not out.is_empty():
		probe=FileAccess.open(out.path_join("panels.csv"),FileAccess.WRITE)
		probe.store_csv_line(["frame","t","wind","pin_m","vertex_penetration_m","max_vertical_strain","hem_m","lift_m","last_step_m","step_us","accepted_correction_m","contacts"])
	for n in 480:
		var t:float=n*FRAME
		var w:=pose(t)
		var read:=measure(n,w)
		for k in measured:measured[k]=maxf(measured[k],read[k])
		var fabric=hero.rig.drape
		times.append(fabric.step_us*.001)
		if headless or n%6==0:surface_test.sample(fabric,n)
		pulses+=fabric.last_work
		if n==175: stop=read.drift
		if t>=5.1 and t<5.88:gust=maxf(gust,read.drift)
		if t>=5.9 and t<6.17:release=maxf(release,read.drift)
		if t>=7.6: residual=maxf(residual,read.drift)
		if t<.32: gauge=maxf(gauge,read.drift)
		if not headless and ("motion" in subject or "show" in subject):
			view(Vector3(0.,1.044,-.783),2.268,-.356,.171)
			if count<=12:
				if n in [0,69,116,141,161,179,206,271,336,363,400,479]:await snap("action",n)
			else:
				await snap("action",n)
	times.sort()
	var gait=hero.rig.gait
	print("foot contacts ",gait.contacts," maximum ankle error ",gait.max_error," slide ",gait.max_drift)
	check(gait.contacts>=3 and gait.max_error<.005 and gait.max_drift<.002,"planted ankles hold their world contacts")
	surface_test.report()
	check(surface_test.samples>150000 and surface_test.high<=.001,"dense cut against both moving leg proxies")
	print("motion ",measured," turn ",stop," wind ",gust," release ",release," residual ",residual,
		" baseline ",gauge," corrections ",pulses,"; ms p50 ",times[240]," p95 ",times[456])
	check(measured.pin<.0001,"waist anchors")
	check(measured.clip<.004,"leg surface contact at moving nodes")
	check(measured.warp<.09,"bounded longitudinal strain")
	check(stop>.019 and gust>.034 and release>.023,"turn, gust and arrest move the free edge")
	check(residual<.023 and residual<release*.25,"settles after the gust")
	check(pulses>.005 and hero.rig.drape.optimizer.applied>1,"bounded learned correction is used")
	check(hero.rig.drape.steps==600,"exact fixed step count")
	if probe:
		probe.close()
		probe=null
	hero.rig.reset_fabric()
	check(hero.rig.drape.last_work==.0 and hero.rig.drape.prev==hero.rig.drape.points,"reset drops stale momenta")
	hero.position=Vector3.ZERO
	hero.rotation=Vector3.ZERO
	hero.rig.set_expression({})

func belt_views() -> void:
	# Same six lenses, followed by six samples on a moving waist. Rotate
	# with the pelvis so the welts stay readable while the tails swing.
	for i in 150:frame(FRAME,Vector3.ZERO)
	var angles:=[.0,.618,1.35,PI+.59,PI,-.531]
	for i in angles.size():
		view(Vector3(0.,1.153,.0),.74,angles[i],.184)
		if i==0:
			for j in 4: await RenderingServer.frame_post_draw
		await snap("seam",i)
		view(Vector3(0.,.899,.0),1.994,angles[i],.088)
		await snap("body",i)
	hero.rig.reset_fabric()
	for i in 120:frame(FRAME,Vector3.ZERO)
	var marks:=[102,139,163,220,271,333]
	for i in 334:
		pose(i*FRAME)
		if i in marks:
			view(hero.position+Vector3.UP*1.084,.684,hero.rotation.y-.269,.1)
			await snap("turn",marks.find(i))
	check(written==18,"stationary and moving waist views")

func fitting() -> void:
	for i in 60:frame(FRAME,Vector3.ZERO)
	for j in 6:
		var t:=float(j)/5.
		var v:=Vector3(-sin(t*2.59),-cos(t*2.59),-.26*sin(t*PI)).normalized()
		frame(FRAME,Vector3.ZERO)
		hero.rig.orient("LeftUpperArm","LeftLowerArm",v,1.)
		hero.rig.orient("LeftLowerArm","LeftHand",v.rotated(Vector3.RIGHT,.33),1.)
		hero.rig.finish_pose(FRAME,Vector3.ZERO,0.)
		view(Vector3(-.145,1.383,.0),.597,.62,.32)
		if j==0:
			for i in 4: await RenderingServer.frame_post_draw
		await snap("lift",j)
		view(Vector3(-.145,1.383,.0),.597,PI-.62,.32)
		await snap("liftback",j)

func illumination() -> void:
	# Identical subject, chart, camera and light motion. Only the material
	# response changes. Keeping the pose fixed makes instability apparent.
	for i in 110:frame(FRAME,Vector3.ZERO)
	view(Vector3(0.,1.624,.0),.434,-.32,.088)
	var sk:Skeleton3D=hero.rig.skeleton
	var fixed:=sk.get_bone_global_pose(sk.find_bone("Head"))
	var lens:=camera.global_transform
	for enabled in [false,true]:
		for mat in hero.rig.look_materials:mat.set_shader_parameter("use_thaw_network",enabled)
		for i in count:
			var a:=TAU*i/count
			var u:float=1.46*sin(a-.63)
			var h:float=.141+.68*(.5+.5*cos(2.0*a))
			key_light.position=Vector3(sin(u),h,-cos(u))*2.67
			key_light.look_at(Vector3.ZERO)
			key_light.light_color=Color("#ffe9d2").lerp(Color("#cff0ff"),.5+.5*sin(a))
			key_light.light_energy=.432
			if i==0:
				for k in 7:await RenderingServer.frame_post_draw
			await snap("network" if enabled else "analytic",i)
	check(lens.is_equal_approx(camera.global_transform) and fixed.is_equal_approx(sk.get_bone_global_pose(sk.find_bone("Head"))),"both light sweeps have the identical fixed pose and lens")

func measure_actor() -> void:
	if "full" in subject:root.mesh_lod_threshold=.0
	var cost:=preload("res://tests/render_cost.gd").new()
	cost.start(root)
	var rig=hero.rig
	view(Vector3(.0,.912,.0),2.037,.36,.145)
	# No screenshot readback in the measured intervals.
	var times:Array[float]=[]
	var ticks:Array[float]=[]
	var draws:=0
	var detail:=0
	for i in 420:
		var t:=Time.get_ticks_usec()
		var phase:=float(i)/420.
		hero.rotation.y=TAU*phase
		frame(FRAME,Vector3(1.413,.0,-.562))
		await RenderingServer.frame_post_draw
		if i<60:continue
		times.append((Time.get_ticks_usec()-t)/1000.)
		cost.sample()
		ticks.append(rig.drape.step_us*.001)
		draws=maxi(draws,int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)))
		detail=maxi(detail,int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)))
	times.sort()
	ticks.sort()
	var result:={"model":subject,"renderer":RenderingServer.get_current_rendering_method(),
		"resolution":str(root.get_texture().get_size()),"samples":times.size(),"p50_ms":times[180],"p95_ms":times[342],
		"fabric_p50_ms":ticks[180],"fabric_p95_ms":ticks[342],"peak_draws":draws,"peak_primitives":detail}
	result.merge(cost.summary())
	var file:=FileAccess.open(out.path_join("actor.json"),FileAccess.WRITE)
	file.store_string(JSON.stringify(result,"  ")+"\n")
	file.close()
	print("ACTOR ",JSON.stringify(result))

func turntable() -> void:
	for i in 110:frame(FRAME,Vector3.ZERO)
	for part in ["body","portrait"]:
		for i in count:
			var angle:=TAU*i/count
			if part=="body":view(Vector3(0.,.899,0.),2.034,angle,.028)
			else:view(Vector3(0.,1.614,.003),.482,angle,.048)
			if i==0:
				for j in 6:await RenderingServer.frame_post_draw
			await snap(part,i)
	for i in 6:
		var blends:Array=[{},{"eyeBlinkLeft":1.,"eyeBlinkRight":1.},
			{"browDownLeft":.8,"browDownRight":.8,"eyeSquintRight":.36,"jawOpen":.32},
			{"eyeWideLeft":1.,"eyeWideRight":1.,"browInnerUp":.8,"jawOpen":.71},
			{"mouthSmileLeft":.77,"mouthSmileRight":.67,"eyeSquintLeft":.42,"eyeSquintRight":.43},
			{"eyeLookOutLeft":1.,"eyeLookInRight":1.,"browOuterUpLeft":.62}]
		hero.rig.set_expression(blends[i])
		view(Vector3(0.,1.618,0.),.404,.05 if i<4 else -.63,.011)
		await snap("expression",i)

func run() -> void:
	headless=DisplayServer.get_name()=="headless"
	if not out.is_empty(): DirAccess.make_dir_recursive_absolute(out)
	booth()
	if not failed:
		if headless or "motion" in subject or "show" in subject:await motion()
		if not headless and "light" in subject:await illumination()
		elif not headless and "perf" in subject:await measure_actor()
		elif not headless and "sleeve" in subject:await fitting()
		elif not headless and "belt" in subject:await belt_views()
		elif not headless and (not "motion" in subject or "show" in subject):await turntable()
	print("frames ",written,"  ",checks," portrait checks, ",failed," failed")
	studio.queue_free()
	for i in 3:await process_frame
	quit(1 if failed else 0)
