extends SceneTree
## Verify sky, surface, close focus and region boundaries. A graphical run
## also checks real output after toggling individual light contributions.
const STEP=1./60.
const ZERO=Vector3.ZERO
var game
var k
var cabin
var daylight
var p
var checks:=0
var failed:=0
var graphics:=false
var shots:=OS.get_environment("SAO_SHOTS")
var mobile:=false

func _initialize():call_deferred("run")
func check(result:bool,label:String):
	checks+=1
	print("PASS " if result else "FAIL ",label)
	if not result:failed+=1

func step(count:int):
	for j in count:
		if game.mode=="pause":game.begin()
		game._physics_process(STEP)

func picture(title:String):
	for n in 4:await RenderingServer.frame_post_draw
	var frame:=root.get_texture().get_image()
	if not shots.is_empty() and not title.is_empty():frame.save_png(shots.path_join(title+".png"))
	return frame

func different(a:Image,b:Image,rect:Rect2,limit:float=.023) -> float:
	var size:=a.get_size()
	var hits:=0
	var total:=0
	for y in range(roundi(rect.position.y*size.y),roundi(rect.end.y*size.y),2):
		for x in range(roundi(rect.position.x*size.x),roundi(rect.end.x*size.x),2):
			var diff:=a.get_pixel(x,y)-b.get_pixel(x,y)
			hits+=int(maxf(absf(diff.r),maxf(absf(diff.g),absf(diff.b)))>limit)
			total+=1
	return hits/float(maxi(total,1))

func stand(at:Vector3,aim:Vector3,fov:float):
	# Isolated appearance tests are local probes. The separate route test
	# drives actual ground and interior input without placing the player.
	p.position=cabin.deck_frame*at
	p.velocity=ZERO
	var dir:Vector3=(cabin.deck_frame*aim-p.eye.global_position).normalized()
	p.rotation.y=atan2(-dir.x,-dir.z)
	p.pitch=asin(dir.y)
	p.camera.fov=fov
	p.update_camera(0.)

func table_change(a:Image,b:Image) -> float:
	# Reproject the inset tabletop footprint for this lens and viewport.
	# Include food and crockery inside it. Never count floor, rug or sky.
	var mask:=PackedVector2Array()
	var viewport:Vector2=root.get_visible_rect().size
	var table:Transform3D=cabin.deck_frame*Transform3D(Basis(Vector3.UP,-.019),Vector3(-1.886,.89,-2.511))
	for v:Vector2 in [Vector2(-1,-1),Vector2(1,-1),Vector2(1,1),Vector2(-1,1)]:
		var corner:=table*Vector3(v.x*1.143,0.,v.y*.689)
		var px:Vector2=p.camera.unproject_position(corner)
		mask.append(px/viewport*Vector2(a.get_size()))
	var hits:=0
	var area:=0
	var rect:=Rect2(mask[0],Vector2.ZERO)
	for pt in mask:rect=rect.expand(pt)
	rect=rect.intersection(Rect2(Vector2.ZERO,Vector2(a.get_size())))
	for y in range(int(rect.position.y),int(rect.end.y)):
		for x in range(int(rect.position.x),int(rect.end.x)):
			if not Geometry2D.is_point_in_polygon(Vector2(x+.5,y+.5),mask):continue
			var d:=a.get_pixel(x,y)-b.get_pixel(x,y)
			hits+=int(maxf(absf(d.r),maxf(absf(d.g),absf(d.b)))>.023)
			area+=1
	print("Plate mask ",hits," / ",area)
	return hits/float(maxi(area,1))

func compare_salon():
	var air=cabin.space.atmosphere
	var env=game.environment
	var original:Image=await picture("salon")
	var stable:Image=await picture("")
	var plate:=Rect2(.021,.516,.485,.393)
	check(different(original,stable,plate)<.012,"Frozen daylight has no visible drift")
	game.sun.shadow_enabled=false
	var open:Image=await picture("no_shadow")
	check(table_change(original,open)>.172,"Shadowed room receives actual directional shadows")
	game.sun.shadow_enabled=true
	if not mobile:
		var density:float=air.scattering.density
		air.scattering.density=0.
		var empty:Image=await picture("no_scatter")
		check(different(original,empty,Rect2(.017,.264,.413,.481),.012)>.085,"Air scatters in the window bay")
		air.scattering.density=density
	var prior:float=game.sun.light_energy
	game.sun.light_energy=0.
	var dark:Image=await picture("no_sun")
	check(table_change(original,dark)>.1,"Tabletop reacts when the sun is cut")
	game.sun.light_energy=prior

func run():
	graphics=DisplayServer.get_name()!="headless"
	mobile=RenderingServer.get_current_rendering_method()!="forward_plus"
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.set_process_unhandled_input(false)
	game.begin()
	game.sound.muted=true
	game.flight.opening=1.
	game.hud.hide()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	k=game.keep
	cabin=k.cabin
	p=game.player
	daylight=cabin.sunlit
	step(3)
	var env:Environment=game.environment
	var start_tone:=env.tonemap_mode
	var start_shadow:float=game.sun.directional_shadow_max_distance
	var start_lens=p.camera.attributes
	var current_gift:bool=game.flight.gifted
	cabin.call_lift(game)
	step(386)
	check(daylight.initialized and env.tonemap_mode==Environment.TONE_MAPPER_AGX,"Default game summons the illuminated lift")
	check(game.sky_material.get_shader_parameter("day_rail").is_equal_approx(game.sun.global_basis.z),"Sky and sun share a world direction")
	check(k.hull.enamel.get_shader_parameter("light_bearing").is_equal_approx(daylight.last_light),"Enamel uses the physical sun")
	p.position=k.grasp.lift.car.to_global(Vector3(1.845,.052,.0))
	cabin.board(game)
	step(373)
	check(cabin.inside() and cabin.passage,"Room ready")
	stand(Vector3(-.299,-.009,.926),Vector3(-.52,.938,-5.623),70.9)
	step(5)
	check(env.volumetric_fog_enabled==daylight.desktop,"Only desktop enables the volumetric path")
	if graphics:await compare_salon()
	stand(Vector3(-1.16,-.009,-1.16),Vector3(-1.891,.977,-2.498),72.)
	step(44)
	if daylight.desktop:
		check(p.camera.attributes.dof_blur_amount>.02,"A deliberate gaze engages close focus")
	stand(Vector3(-3.48,-.009,-2.607),Vector3(-5.145,1.267,-2.814),72.)
	step(51)
	if daylight.desktop:check(p.camera.attributes.dof_blur_amount<.001,"Look through the window without a focus lock")
	if graphics:await picture("window")
	cabin.toggle_flight(game)
	step(486)
	var stable:Vector3=cabin.local_player(game)
	var key:Vector3=daylight.last_light
	var v:float=daylight.voyage
	game.menu()
	for i in 66:game._physics_process(STEP)
	check(daylight.voyage==v and daylight.last_light.is_equal_approx(key),"Pause also pauses the voyage sky")
	game.begin()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	step(3200)
	check(daylight.dusk>.96 and daylight.last_light.distance_to(key)>.5,"Flight drives the colour change")
	check(current_gift==game.flight.gifted,"No change to quest state")
	check(stable.distance_to(cabin.local_player(game))<.009,"No relative deck drift while the sun moves")
	if graphics:await picture("evening")
	var prior_dusk:float=daylight.dusk
	var elapsed:float=daylight.voyage
	var direction:Vector3=daylight.last_light
	for i in game.STYLES.size():game.next_style()
	check(is_equal_approx(prior_dusk,daylight.dusk) and is_equal_approx(elapsed,daylight.voyage) and direction.is_equal_approx(daylight.last_light),"Changing paint during flight preserves the sunset")
	game.travel_to("coast")
	check(not daylight.initialized and not env.volumetric_fog_enabled and p.camera.attributes==start_lens,"Leaving restores camera and fog")
	check(env.tonemap_mode==start_tone and is_equal_approx(game.sun.directional_shadow_max_distance,start_shadow),"No shadow or grade leak across regions")
	game.travel_to("meadow")
	game.reset_meadow()
	step(7)
	check(daylight.voyage==0. and not daylight.active,"Restore starts a fresh day")
	game.next_style()
	check(daylight.active,"The sunny meadow style works outside the cabin")
	game.next_style()
	check(not daylight.active and game.sky_material.get_shader_parameter("voyage")==0.,"Other palettes keep their own atmosphere")
	game.queue_free()
	for i in 7:await process_frame
	print(checks," sunlight checks, ",failed," failed")
	quit(0 if failed==0 else 1)
