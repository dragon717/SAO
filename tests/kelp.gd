extends SceneTree
var game
var sea
var reef
var failed:=0
var checks:=0
var folder:=OS.get_environment("SAO_SHOTS")
var film:=OS.get_environment("SAO_SUBJECTS")=="film"
const DT:=1./30.
func _initialize() -> void: call_deferred("run")
func check(ok:bool,title:String) -> void:
	checks+=1
	if not ok:
		failed+=1
		print("FAIL  ",title)
func step(frames:=1) -> void:
	for i in frames: game._physics_process(DT)

func dive() -> void:
	var key:=InputEventKey.new()
	key.pressed=true
	key.keycode=KEY_K
	game._unhandled_input(key)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=not film
	game.set_physics_process(false)
	game.begin()
	game.travel_to("coast")
	game.hud.hide()
	sea=game.land
	check(not sea.reef,"water garden allocated on demand")
	var old:Transform3D=game.player.transform
	dive()
	reef=sea.reef
	var garden=reef.kelp
	check(reef.swimming and not sea.sea_mesh.visible and not game.player.first_hand.visible,"enter water")
	var beats:=462 if film else 155
	for i in beats:
		var u:=float(i)/beats
		game.player.pitch=.44+.58*sin(TAU*u+1.21)
		game.player.rotation.y=-.76*sin(TAU*u)
		game.player.global_position=reef.CENTRE+Vector3(2.24*sin(u*TAU),-9.6+.87*sin(u*PI),3.6-11.*u)
		if i==beats/2: sea.splash(game.player.eye.global_position,.81)
		step()
		if not folder.is_empty() and (film or i%16==0):
			await RenderingServer.frame_post_draw
			if (i%16==0 if not film else i%45==0):
				if root.get_texture().get_image().save_png(folder.path_join("dive-%03d.png"%i))!=OK: failed+=1
	check(garden.shown.multimesh.instance_count+garden.background.multimesh.instance_count>160,"forest population")
	check(garden.rest.size()==garden.segments.size(),"rod topology")
	var max_error:=0.
	for row in garden.GROUPS:
		var idx:int=row*(garden.LINKS+1)
		for k in garden.LINKS:
			var dist:float=garden.segments[idx+k].distance_to(garden.segments[idx+k+1])
			max_error=maxf(max_error,absf(dist-1./garden.LINKS))
	check(max_error<.0001,"limb length invariant")
	check(garden.segments!=garden.rest,"current moves leaves")
	var first:Vector3=garden.roots[0]
	garden.step(.1,garden.to_global(first)+Vector3(.36,9.,0))
	check(garden.folds[0].x<-.031 and first==garden.roots[0],"part for swimmer while root stays fixed")
	var snap:Dictionary=game._snapshot()
	var v:Vector3=garden.folds[0]
	game.time_stopped=true
	step(12)
	check(garden.folds[0]==v,"pause movement")
	game.time_stopped=false
	game.player.position=reef.CENTRE+Vector3(-5.,-11.13,.19)
	step(63)
	check(garden.folds[0].length()<.021,"damped return")
	game._restore(snap)
	check(garden.folds[0]==v,"temporal restore")
	dive()
	check(not reef.swimming and game.player.transform.is_equal_approx(old) and sea.sea_mesh.visible,"resurface at station")
	game.player.position=sea.player_start()
	sea.action(game)
	dive()
	check(reef.swimming and not sea.train.riding,"travel directly from train")
	game.travel_to("meadow")
	check(not reef.swimming and game.player.first_hand.visible and game.player.max_extent==52.,"leaving water restores the meadow")
	print(checks," kelp checks, ",failed," failed")
	game.sound.muted=true
	for k in 7: await process_frame
	game.queue_free()
	for k in 3: await process_frame
	quit(int(failed>0))
