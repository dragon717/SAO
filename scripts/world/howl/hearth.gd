extends Node3D
## A dock for the single hand-following companion. Only the shell, hearth
## light and airborne cinders belong to the hearth itself.
const SCALE:=.398
const LAYER:=32
const SPARKS:=13
var companion
var hand_held:=false
var contact:=0.
var hand_blend:=0.
var hand_at:=Vector3.ZERO
var hand_velocity:=Vector3.ZERO
var head_tilt:=0.
var palm_tilt:=0.
var palm_yaw:=0.
var origin:=Vector3.ZERO
var launch:=Vector3.ZERO
var release:=Vector3.ZERO
const FALL:=Vector3(0,-9.81,0)
const HANG:=.538
var pivot:=Node3D.new()
var body:=Node3D.new()
var shell:MeshInstance3D
var eggshell:=ShaderMaterial.new()
var firelight:OmniLight3D
var sparks:=MultiMesh.new()
var elapsed:=-1.
var clock:=0.
var weight:=1.
var gaze:=0.
var halo:MeshInstance3D
var shot:=Transform3D.IDENTITY

func _model(parent:Node3D,mesh:Mesh,material:Material) -> MeshInstance3D:
	var m:=MeshInstance3D.new()
	m.mesh=mesh
	m.material_override=material
	m.layers=LAYER
	m.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(m)
	return m

func init(deck:Node3D,pins:Dictionary,bulb:OmniLight3D):
	name="HearthSocket"
	deck.add_child(self)
	position=pins.fire_root
	origin=position
	scale=Vector3.ONE*SCALE
	add_child(pivot)
	pivot.add_child(body)
	pivot.scale=Vector3.ONE*1.10
	body.rotation_order=EULER_ORDER_XYZ
	shell=deck.get_node("MoveShell")
	eggshell.shader=preload("res://shaders/howl_shell.gdshader")
	eggshell.render_priority=6
	shell.material_override=eggshell
	shell.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	firelight=bulb
	var corona:=QuadMesh.new()
	corona.size=Vector2(3.65,3.55)
	var glow:=ShaderMaterial.new()
	glow.shader=preload("res://shaders/howl_firelight.gdshader")
	glow.render_priority=1
	halo=_model(body,corona,glow)
	halo.position=Vector3(0.,.77,.29)
	var grain:=SphereMesh.new()
	grain.radius=1.
	grain.height=2.
	grain.radial_segments=6
	grain.rings=3
	var material:=StandardMaterial3D.new()
	material.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	material.vertex_color_use_as_albedo=true
	grain.material=material
	sparks.transform_format=MultiMesh.TRANSFORM_3D
	sparks.use_colors=true
	sparks.mesh=grain
	sparks.instance_count=SPARKS
	for i in SPARKS:sparks.set_instance_color(i,[Color("#fa722b"),Color("#ffba57"),Color("#f97438")][i%3])
	var cloud:=MultiMeshInstance3D.new()
	cloud.multimesh=sparks
	cloud.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	cloud.layers=LAYER
	pivot.add_child(cloud)
	reset()

func enter(flight):
	companion=flight
	flight.visit_hearth(body)
	hand_at=origin
	hand_velocity=Vector3.ZERO
	update(0.,Vector3.ZERO)

func leave():
	if companion:companion.leave_hearth()
	companion=null
	hand_held=false
	contact=0.
	hand_blend=0.
	position=origin
	reset()

func follow(game,dt:float,pos:Vector3):
	# The open palm must dwell near the fire. Lost tracking returns the
	# spirit to the hearth instead of launching an outdoor quest action.
	var target=origin
	var held:=false
	var viewer:Transform3D=game.flight.view(game)
	if elapsed<0. and pos.distance_to(origin)<2.48 and game.keep.cabin.inside():
		if game.xr_active():
			for controller in [game.xr.support_hand,game.xr.action_hand]:
				var palm:Variant=game.xr.hands.sample(controller,XRHandTracker.HAND_JOINT_PALM)
				if palm==null and game.xr.platform.controller_aim() and hand_held:palm=game.xr.hands.hand_point(controller)
				if palm==null:continue
				var q:Vector3=get_parent().to_local(palm)
				var test:=q-(hand_at+Vector3.UP*.133)
				if (test.length()<.501 or hand_blend>.071 or hand_held) and viewer.origin.distance_to(palm)>.22:
					target=q+Vector3.UP*.031
					held=true
					break
		elif hand_held:
			var grip=game.keep.cabin.space.touch
			var palm:Vector3=grip.palm_stamp if grip.palm_on else viewer*Vector3(-.135,-.139,-.503)
			target=get_parent().to_local(palm)+Vector3.UP*.02
			held=true
	contact=clampf(contact+dt*(1. if held else -3.),0.,.42)
	var lift:=held and contact>.097
	hand_blend=move_toward(hand_blend,float(lift),dt*1.64)
	var goal:Vector3=target if lift else origin
	var a:Vector3=(goal-hand_at)*89.-hand_velocity*18.3
	hand_velocity+=a*dt
	hand_at+=hand_velocity*dt
	position=hand_at+Vector3.UP*.205*sin(hand_blend*PI)
	var toward:Vector3=get_parent().to_local(viewer.origin)-position-Vector3.UP*.056
	palm_tilt=-atan2(toward.y,maxf(.041,Vector2(toward.x,toward.z).length()))
	palm_yaw=atan2(toward.x,toward.z)
	if not lift and hand_blend==0. and hand_at.distance_squared_to(origin)<.0000003:
		hand_at=origin
		position=origin
		hand_velocity=Vector3.ZERO

func reset():
	clock=0.
	elapsed=-1.
	gaze=0.
	update(0.,Vector3.ZERO)

func feed():
	if elapsed>=0.:return
	hand_held=false
	elapsed=0.
	launch=origin+Vector3(-.605,.527,.487)
	var eat:=origin+Vector3(0.,.153,.231)
	release=(eat-launch-.5*FALL*HANG*HANG)/HANG

func pulse(t:float,start:float,peak:float,end:float) -> float:
	return smoothstep(start,peak,t)*(1.-smoothstep(peak,end,t))

func update(dt:float,look_at_player:Vector3):
	clock+=dt
	var t:=clock+22.
	if elapsed>=0.:
		elapsed+=dt
		if elapsed>=3.98:elapsed=-1.
	# Original video at 34.3–38.3. The sight line leads the throw, follows
	# the eggshell to the mouth, then returns to the visitor.
	var airborne:=clampf(elapsed-.472,0.,HANG)
	var throw_time:=airborne/HANG
	var bite:=smoothstep(1.083,2.069,elapsed)
	var swallow:=pulse(elapsed,1.85,2.16,2.63)
	var flare:=smoothstep(2.381,2.635,elapsed)*(1.-smoothstep(2.967,3.628,elapsed))
	var tense:=pulse(elapsed,1.324,1.77,2.067)
	var opening:=smoothstep(.659,.859,elapsed)*(1.-smoothstep(1.049,1.439,elapsed))
	var direction:=look_at_player-position
	gaze=lerpf(gaze,clampf(atan2(direction.x,direction.z),-.78,.78),1.-exp(-dt*3.4))
	var attention:=smoothstep(-.028,.19,elapsed)*(1.-smoothstep(2.43,2.83,elapsed))
	var follow:=sin(.44+throw_time*2.6)*attention
	var h:=sin(PI*throw_time)
	shell.visible=elapsed>.472 and bite<.998
	if shell.visible:
		shell.position=launch+release*airborne+.5*FALL*airborne*airborne
		eggshell.set_shader_parameter("bite",bite)
		shell.scale=Vector3.ONE*maxf(.001,(1.-bite)*.716)
		shell.rotation=Vector3(-.26+.6*throw_time,.6*throw_time,-1.757+2.013*throw_time)
	pivot.rotation.y=lerp_angle(gaze*(1.-.98*attention)*.58,palm_yaw,hand_blend)
	body.position=Vector3(-.078*follow,.023*opening-.014*tense+.021*flare,.04*opening)
	body.rotation=Vector3(-.069*h+.029*tense,0.,.105*follow-.079*tense+.027*sin(t*2.85))
	body.scale=Vector3(1.116+.021*tense+.072*swallow+.013*sin(t*5.),.812+.088*opening-.084*swallow+.13*flare+.021*sin(t*3.44),1.)
	var factor:=lerpf(1.,.209,smoothstep(0.,1.,hand_blend))
	body.scale*=factor
	if companion:
		var ember:Node3D=companion.ember
		var actor:=10.61
		ember.scale=Vector3.ONE*actor
		ember.position=Vector3(0.,.698,.014)
		var toward:float=atan2(1.02,maxf(.661,Vector2(direction.x,direction.z).length()))
		head_tilt=lerpf(head_tilt,lerpf(-.61*toward*(1.-attention),palm_tilt,hand_blend),1.-exp(-dt*8.))
		ember.rotation=Vector3(head_tilt,-.19*follow,.019*sin(t*4.2))
		var close:=maxf(1.-smoothstep(.025,.104,absf(fposmod(clock,3.24)-.94)),.983*pulse(elapsed,2.093,2.162,2.26))
		for lid in companion.eyes:lid.set_blend_shape_value(0,close)
		companion.mouth.set_blend_shape_value(0,clampf(.84-opening-.4*tense-.261*swallow-.09*sin(t*4.),.0,1.))
		if shell.visible and throw_time>=1.:
			shell.position=shell.position.lerp(get_parent().to_local(companion.mouth.global_position)+Vector3.BACK*(.047-.051*bite),smoothstep(1.01,1.134,elapsed))
		companion.flame.set_shader_parameter("tick",companion.t)
		companion.motes.set_shader_parameter("tick",companion.t)
		companion.flame.set_shader_parameter("stove",(1.+flare*1.11)*(1.-hand_blend))
	halo.visible=hand_blend<.977
	weight=.86+.063*sin(t*7.2)+.043*sin(t*12.9)+.796*flare+.087*opening
	firelight.position=position+SCALE*(pivot.transform*(body.transform*Vector3(0,.665,.62)))
	firelight.light_energy=1.884*weight*factor*factor
	for k in SPARKS:
		var phase:=fposmod(t*(.214+(k%4)*.034)+k*.3991,1.)
		var span:=.28+.45*phase
		var q:=Vector3(sin(k*23.56+phase*4.4)*span+sin(phase*6.2+k)*.11,1.09+phase*(1.28+(k%3)*.22),sin(phase*4.2+2*k)*.21-.17)
		var r:=factor*(.011+(k%3)*.003)*pow(maxf(.0,sin(phase*PI)),.88)*(1.+flare) if phase>.045 and phase<.93 else .00001
		var basis0:=Basis(Vector3.BACK,.32*sin(t*2.1+k))
		sparks.set_instance_transform(k,Transform3D(basis0.scaled_local(Vector3(r,r*(1.68+.41*sin(t*3+k)),r*.69)),q))

func lens(t:float) -> float:
	var u:=smoothstep(-.21,1.051,t)
	var src:=Vector3(-.209,2.786,7.74).lerp(Vector3(-.021,2.043,4.832),u)
	var aim:=Vector3(.0,1.156,.072).lerp(Vector3(0.,1.125,.037),u)
	shot=Transform3D((global_basis.orthonormalized()*Basis.looking_at(aim-src,Vector3.UP)).orthonormalized(),to_global(src))
	return lerpf(47.,43.4,u)
