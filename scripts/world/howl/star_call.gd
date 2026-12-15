extends RefCounted
## The boiler can sing a star into the meadow. It is resolved as the same
## wind spell as the player's magic. The entire trail lives in world space.
const Art=preload("res://scripts/world/art.gd")
const CYAN=Color("#73e9ff")
const LIGHT=Color("#fff4a6")
const COUNT=29
var greeting:=0.
var cast:=-1.
var side:=false
var points:=PackedVector3Array()
var mote:MultiMeshInstance3D
var glow:OmniLight3D
var path:=preload("res://scripts/world/howl/strands.gd").new()
var rays:MeshInstance3D
var flare:=ShaderMaterial.new()
var halo:MeshInstance3D
var hits:=0
var origin:=Vector3.ZERO
var at:=Vector3.ZERO
var end:=Vector3.ZERO
var duration:=1.
var root:Node3D
var cooldown:=0.
var last_hit:=Vector3.ZERO

func setup(w):
	root=Node3D.new()
	root.name="WishingStar"
	w.add_child(root)
	root.hide()
	var track:=Art.material(Color("#67e3fb"),0.,2.36)
	path.install(root,"MagicalWake",104,track)
	path.model.layers=1
	var quad:=QuadMesh.new()
	quad.size=Vector2.ONE*3.62
	flare.shader=preload("res://shaders/howl_starlight.gdshader")
	rays=Art.model(root,quad,Vector3.ZERO,flare)
	rays.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var light:=Art.material(LIGHT,0.,4.)
	var star:=Art.gem(root,Vector3.ZERO,Vector3(.266,.343,.266),light,10)
	star.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	halo=star
	glow=OmniLight3D.new()
	glow.light_color=CYAN
	glow.omni_range=4.17
	glow.light_energy=3.68
	root.add_child(glow)
	var mesh:=Art.gem_mesh(5)
	var mat:=StandardMaterial3D.new()
	mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.vertex_color_use_as_albedo=true
	mesh.surface_set_material(0,mat)
	var m:=MultiMesh.new()
	m.mesh=mesh
	m.transform_format=MultiMesh.TRANSFORM_3D
	m.use_colors=true
	m.instance_count=COUNT
	for i in COUNT:m.set_instance_color(i,Color(.18,1.74,3.,1.).lerp(Color(4.,1.6,.42,1.),float(i%5)*.25))
	mote=MultiMeshInstance3D.new()
	mote.multimesh=m
	mote.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	root.add_child(mote)

func salute(game):
	greeting=2.13
	game.sound.field.hit(&"glass",game.keep.hull.global_position,-9.,.71,16.)

func request(game):
	var w=game.keep
	if not w.pilot or cast>=0. or cooldown>.0 or game.time_stopped or w.cabin.active() or game.mode!="play":return
	side=not side
	cast=0.
	cooldown=1.73
	game.sound.field.hit(&"lift",w.hull.global_position,-8.,1.41,16.)
	points.clear()

func charge() -> float:
	if cast<0.:return 0.
	return smoothstep(0.,.362,cast)*(1.-smoothstep(.419,.745,cast))

func kick() -> float:
	return smoothstep(.354,.437,cast)*(1.-smoothstep(.437,.86,cast))

func cancel():
	cast=-1.
	cooldown=0.
	greeting=0.
	points.clear()
	if root:root.hide()

func render():
	root.visible=cast>=.01
	if not root.visible:return
	root.global_position=at
	var r:=clampf(cast/.398,.018,1.)
	flare.set_shader_parameter("time",cast)
	rays.scale=Vector3.ONE*(.183+.817*r)
	path.start()
	for i in range(1,points.size()):
		var taper:=i/float(points.size())
		var head:=points[i]-at
		var end0:=points[i-1]-at
		path.line(end0,head,.079*taper)
		for j:float in [0.,PI]:
			var a:=j+.336*i-cast*7.172
			var b:=a-.336
			var radius:=(.056+.164*taper)
			path.line(end0+Vector3(sin(b),cos(b),sin(b))*(radius-.009),head+Vector3(sin(a),cos(a),sin(a))*radius,.016*taper)
	path.finish()
	glow.light_energy=3.4*r
	halo.scale=Vector3(.279,.346,.279)*r
	halo.rotation=Vector3(1.,cast*9.,cast*4.5)
	for i in COUNT:
		var s:float=(i+.3)/COUNT
		var t:=cast*5.8+i*2.399
		var q:Vector3=points[maxi(0,points.size()-1-i)]-at if not points.is_empty() else Vector3.ZERO
		var radius:=(.083+.288*s)*r
		q+=Vector3(sin(t*1.5)*.134,sin(t)*radius,cos(t)*radius)
		var scale0:=.191*(1.-s)*r+.013
		mote.multimesh.set_instance_transform(i,Transform3D(Basis(Vector3.RIGHT,t).scaled_local(Vector3(scale0*.57,scale0*.76,scale0*1.9)),q))

func step(game,dt:float):
	cooldown=maxf(0.,cooldown-dt)
	greeting=maxf(0.,greeting-dt)
	if cast<0.:return
	var w=game.keep
	var prior:=cast
	cast+=dt
	if prior<.4:
		at=w.hull.works.socket
		if cast>=.4:
			origin=at
			end=w.origin+Basis(Vector3.UP,w.yaw).x*18.5
			end.y=maxf(game.land.WATER_Y,game.land.height_at(end.x,end.z))+.028
			duration=1.17+.019*w.flight.height
			game.sound.field.hit(&"sweep",at,-4.,1.27,23.)
	if cast>=.4:
		var f:=clampf((cast-.4)/duration,.0,1.)
		var next:=origin.lerp(end,f)+Vector3.UP*(4.*f*(1.-f)*2.21)
		var hit:Dictionary=game.player.trace(at,next,11) if at.distance_squared_to(next)>.0000001 else {}
		at=hit.get("position",next)
		if not hit.is_empty() or f>=1.:
			last_hit=at
			hits+=1
			game._impact(game.Arts.WIND,at,.53,origin.direction_to(at))
			game.fx.pulse(at,CYAN,3.14,.42)
			game.fx.burst(at+Vector3.UP*.12,LIGHT,1.11)
			cast=-1.
			greeting=2.13
	points.append(at)
	if points.size()>COUNT:points.remove_at(0)
	render()

func capture() -> Array:
	return [cast,greeting,cooldown,side,origin,at,end,duration,points.duplicate(),hits,last_hit]
func restore(data:Array):
	if data.is_empty():
		cancel()
		return
	cast=data[0]
	greeting=data[1]
	cooldown=data[2]
	side=data[3]
	origin=data[4]
	at=data[5]
	end=data[6]
	duration=data[7]
	points=data[8].duplicate()
	hits=data[9]
	last_hit=data[10]
	render()
