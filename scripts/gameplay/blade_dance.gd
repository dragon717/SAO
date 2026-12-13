extends Node3D
## Seven fantasy performances. The movement, marks, impact, sound and
## recovery use the same clock. Selecting another art interrupts future hits.
const Art=preload("res://scripts/world/art.gd")
const Arts=preload("res://scripts/gameplay/arts.gd")
const Brush=preload("res://scripts/gameplay/sky_brush.gd")
enum { WHEEL, RAY, DAWN, RIFT, RUBY, TIDE, RIME }
const BOOK:=[
	["流金回旋","三道相连的金弧，风从脚边向外推开。","#ffb136",2.25,.56],
	["穿星","一道光沿视线掠过，抵达落点时散成星屑。","#ffce5a",2.13,.89],
	["天幕坠光","跃上金色法阵，光柱落下，地表亮起一圈余光。","#ffbd36",2.82,1.32],
	["赤月震地","先见红色裂痕，再听地底回响，碎石随后落下。","#ff4520",3.04,1.09],
	["绯弧","红弧掠地，落在草上起火，落进水里化雾。","#ff2318",2.27,.926],
	["月潮","两道相交的水弧，泼湿前方，留下反向的回流。","#39ccff",2.22,.53],
	["霜华","水珠沿光刃结晶，冰花沿湿地向前生长。","#79ddff",2.83,1.416],
]
const REACH:=[1.34,6.91,3.31,1.95,7.41,2.09,2.61]
var direction:Dictionary
var selected:=-1
var live:=-1
var clock:=0.
var started_at:=Transform3D.IDENTITY
var target:=Vector3.ZERO
var points:Array[Vector3]=[]
var brush:=Brush.new()
var coats:Array[MeshInstance3D]=[]
var colours:=ShaderMaterial.new()
var camera_locked:=false
var shot:=Transform3D.IDENTITY
var default_fov:=72.
var short_stroke:=0.
var marked:=0
var sparks:=RandomNumberGenerator.new()
var first_arm:=Transform3D.IDENTITY

func _ready() -> void:
	add_child(brush)
	colours.shader=preload("res://shaders/sigil/imbue.gdshader")

func setup(avatar) -> void:
	for parent in avatar.blades:
		var lens:=Art.model(parent,Art.gem_mesh(7),Vector3(.0,.652,.0),colours)
		lens.scale=Vector3(.096,.619,.052)
		lens.visible=false
		lens.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		coats.append(lens)

func playing() -> bool: return live>=0

func ordinary(game) -> void:
	if playing() or not game.single_sword: return
	var base:=Transform3D(Basis.looking_at(game.player.facing()),game.player.position)
	brush.start(base,Color("#a6deeb"))
	brush.width_multiplier=1.
	brush.arc(Vector3.UP*1.23,.082,.29,1.58,.143,Vector3(-.25,.0,.27),1.42,-1.976,.52)
	short_stroke=.419

func cast_point(game,base:Transform3D,distance:float) -> Vector3:
	var src:Vector3=game.player.global_position+Vector3.UP*1.1
	var aim:=src-base.basis.z*distance
	var hit:Dictionary=game.player.trace(src,aim,11)
	if not hit.is_empty(): aim=hit.position
	var p:Vector3=game._ground_point(aim)
	if game.place=="meadow": p.y=maxf(game.land.WATER_Y,p.y)
	return p

func play(game) -> bool:
	if selected<0 or playing() or game.time_stopped or game.cleave_mode or game.held or game.rite.running(): return false
	if not game.gear.carried("sword") or game.mode!="play" or (game.site and game.site.controls_motion()): return false
	if game.trial.melee_cd>.0: return false
	live=selected
	marked=0
	clock=0.
	sparks.seed=2791+live
	var player=game.player
	var heading:Vector3=player.facing()
	if heading.is_zero_approx(): heading=Vector3.FORWARD
	started_at=Transform3D(Basis.looking_at(heading),player.global_position)
	target=cast_point(game,started_at,REACH[live])
	points.clear()
	for i in 7: points.append(cast_point(game,started_at,.86+i*.73))
	first_arm=player.avatar.first_weapon.transform
	game.trial.melee_cd=BOOK[live][3]
	var colour:=Color(BOOK[live][2])
	brush.start(started_at,colour)
	brush.width_multiplier=controls(live).width*.01
	colours.set_shader_parameter("energy",Vector3(colour.r,colour.g,colour.b))
	colours.set_shader_parameter("ice",float(live>=TIDE))
	for layer in coats: layer.show()
	_choreography(game)
	if player.third_person and not game.xr_active(): _hold_camera(game)
	game.status_time=0.
	game.sound.field.hit(&"rime" if live==RIME else &"ink",started_at.origin+Vector3.UP,-16.,1.06 if live in [WHEEL,TIDE] else .78)
	return true

func controls(index:int) -> Dictionary: return direction["sword%d"%(index+2)]

func preview_shot(game,index:int,base:Transform3D,aim:Vector3) -> Transform3D:
	# Find a clear line of sight to face and impact before locking the lens.
	# Layer 8 includes flying visitors. Count bodies close to a sight line
	# as well as bodies pierced by the central ray.
	var locations:=[Vector3(-3.41,2.39,-4.61),Vector3(-5.57,1.48,-4.1),Vector3(5.36,1.51,3.51),
		Vector3(-5.47,1.54,-5.26),Vector3(5.52,1.72,1.49),Vector3(-2.76,1.734,-4.24),Vector3(3.02,1.71,-4.61)]
	var start:=base*Vector3(0,1.25,-.16)
	var desired:Vector3=locations[index]
	var end:=base*desired
	var centre:=start.lerp(aim+Vector3.UP,[.07,.49,.36,.27,.46,.26,.19][index])
	if index==DAWN: centre.y+=.51
	var roll:float=[-.126,.083,.037,-.098,.134,-.139,.1][index]
	var least:=INF
	var settings:=controls(index)
	roll+=deg_to_rad(settings.roll*.1)
	for off:Vector3 in [desired,desired*Vector3(-1,1,1),desired+Vector3.UP*1.98,
			Vector3(-desired.x,3.62,2.),Vector3(3.7,3.6,.47),Vector3(-4.71,2.,-2.4)]:
		var candidate:=centre.lerp(base*off,float(settings.distance)*.01)
		var score:=.04*off.distance_to(desired)
		var face:=base*Vector3.UP*1.53
		var forward:=candidate.direction_to(centre)
		if not game.player.trace(face,candidate,11).is_empty(): score+=70.
		if not game.player.trace(base*Vector3.UP*.66,candidate,11).is_empty(): score+=35.
		if not game.player.trace(candidate,aim+Vector3.UP*.34,3).is_empty(): score+=21.
		for k in game.elements.actors.size():
			if not game.elements.actors[k].is_visible_in_tree(): continue
			var at:Vector3=game.elements.position_of(k)
			var nearest:=Geometry3D.get_closest_point_to_segment(at,candidate,face)
			if at.distance_to(nearest)<game.elements.radii[k]+.84: score+=52.
		if game.shrine_index>=0:
			var crystal:Vector3=game.ruins.pieces[game.shrine_index].position
			if crystal.distance_to(Geometry3D.get_closest_point_to_segment(crystal,candidate,face))<1.4: score+=31.
		var spread:=maxf(forward.angle_to(candidate.direction_to(start)),forward.angle_to(candidate.direction_to(aim+Vector3.UP)))
		score+=maxf(.0,spread-.61)*36.
		if score<least:
			end=candidate
			least=score
	return Transform3D(Basis.looking_at(end.direction_to(centre))*Basis(Vector3.BACK,roll),end)

func _hold_camera(game) -> void:
	shot=preview_shot(game,live,started_at,target)
	default_fov=game.player.camera.fov
	camera_locked=true

func _choreography(game) -> void:
	var focus:=brush.to_local(target)
	var center:=Vector3.UP*1.03
	match live:
		WHEEL:
			brush.glyph(Vector3.UP*.11,.0,1.976,2.21,7)
			for j in 3:
				brush.arc(center,.22+.317*j,.93,2.54+j*.56,.484+j*.11,Vector3(.06+.11*j,.27*j,(-.19+.21*j)),1.4,-5.91,1.23-.74*j)
		RAY:
			brush.arc(center,.23,.694,2.13,.32,Vector3(-.52,.0,.37),1.6,-2.2,-.37)
			brush.bolt(Vector3(.11,1.38,-.55),focus+Vector3.UP*1.11,.62,.743,.66,.81)
			brush.sunburst(focus+Vector3.UP*.817,.884,1.941,.614,13,1.41)
		DAWN:
			brush.glyph(focus+Vector3.UP*.13,.0,2.7,4.536,8)
			brush.glyph(focus+Vector3.UP*.18,.41,2.23,2.281,5)
			brush.arc(center,.244,.937,2.1,.417,Vector3(1.2,.24,-.44),-2.1,5.83,1.68)
			brush.bolt(focus+Vector3.UP*14.,focus,1.118,1.079,1.349,.18)
			brush.sunburst(focus,1.29,5.3,.953,21,1.37)
		RIFT:
			brush.glyph(Vector3.UP*.09,.18,1.21,1.35,3)
			brush.arc(center,.621,.771,1.67,.412,Vector3(.06,.1,1.57),1.49,-2.34,-.33)
			brush.rift(game,focus,1.04,5.8,1.97)
			brush.sunburst(focus,1.78,3.6,.72,16,.85)
		RUBY:
			brush.arc(center,.3,.693,1.46,.19,Vector3(-.47,.19,-.69),.97,2.12,.761)
			brush.bolt(center+Vector3.RIGHT*.36,focus+Vector3.UP*.24,.681,.612,.462,.28)
			brush.stroke(center,Vector3(.0,.0,-.316),Vector4(-1.38,1.38,2.33,.39),Vector4(-.14,4.128,.0,.61),3,.62,.625)
			brush.sunburst(focus,.913,2.76,.53,11,.92)
		TIDE:
			brush.arc(center,.196,.874,2.48,.53,Vector3(-.05,.0,.611),1.63,-3.69,.2)
			brush.arc(center,.657,.895,3.08,.61,Vector3(.06,.08,-.726),-1.49,3.306,-.433)
			brush.glyph(focus+Vector3.UP*.071,.97,1.18,2.46,6)
		RIME:
			brush.glyph(Vector3.UP*.076,.0,1.672,1.48,6)
			brush.arc(center,1.03,1.117,2.87,.552,Vector3(.517,.41,.32),1.84,-3.781,-.654)
			for i in 5:
				var p:=brush.to_local(points[i+1])
				brush.bolt(p,p+Vector3(.31,1.42,-.23),1.41+i*.077,.512,.19,.26)

func _accent(game,position_:Vector3,count:int,size:float,ice:=false) -> void:
	var fx=game.fx.sorcery.particles
	for j in count:
		var a:=TAU*sparks.randf()
		var r:=sparks.randf_range(.16,1.06)
		var outward:=Vector3(cos(a),sparks.randf_range(.17,1.53),sin(a))
		var drift:=outward*r*size
		var color:Color=brush.colour.lerp(Color.WHITE,sparks.randf_range(.07,.91))
		fx.grain(fx.STAR if j%6==0 else fx.SPARK,position_+outward*.12,drift,sparks.randf_range(.45,1.46),Vector2(.082,.033) if ice else Vector2(.058,.023),color,.761,-4.1,.12,a)
		if j%19==2:
			fx.grain(fx.GLOW,position_+outward*r*.3,drift*.49,.396,Vector2(.57,.78),Color(color,.31),2.)
	if game.xr_active() and game.xr.platform.controller_aim():
		game.xr.action_hand.trigger_haptic_pulse(&"haptic",0.,.28,.061,0.)

func _impact(game,beat:int) -> void:
	var audio=game.sound.field
	var particles=game.fx.sorcery.particles
	var center:=target+Vector3.UP*.51
	marked+=1
	match live:
		WHEEL,RAY:
			var scale_:=1. if live==RAY else .61
			var zone:=1.71 if live==RAY else 3.14
			_accent(game,center,56,scale_*9.1)
			audio.hit(&"edge",center,-7.7,1.+beat*.14,6.)
			game.elements.hit(game,Arts.WIND,center,zone,.34*scale_)
			game.ruins.blast(center,zone,4.62*scale_,(-started_at.basis.z+Vector3.UP*.36).normalized())
			game.trial.strike(center,zone,24.*scale_)
			if game.place=="meadow": game.land.river.disturb(game.land,target,1.68,.91)
		DAWN:
			_accent(game,center,174,9.4)
			game.ruins.blast(target,4.983,9.3,Vector3.UP)
			game.elements.hit(game,Arts.WIND,center,4.33,1.24)
			game.trial.strike(target,4.46,43.)
			audio.hit(&"collapse",target,-5.,1.27,8.)
			audio.hit(&"edge",center,-8.,.761,9.)
		RIFT:
			if beat==0:
				audio.hit(&"fault",target,-5.,.92,5.)
				_accent(game,target,32,4.31)
				game.ruins.blast(target,1.7,2.8,Vector3.UP)
				game.trial.strike(target,2.01,11.)
			else:
				audio.hit(&"collapse",target,-6.,.76,7.)
				_accent(game,center,95,8.4)
				game.ruins.blast(target,5.36,8.36,Vector3.UP)
				game.elements.hit(game,Arts.EXPLOSION,center,3.76,.72)
				game.trial.strike(center,4.64,36.)
				game.land.paint(target,2.11,game.Landscape.ASH,true)
				var water:bool=game.place=="meadow" and game.land.shore(target.x,target.z)<0.
				particles.fire_burst(center,.41,water)
				if water: game.land.river.disturb(game.land,target,-2.,1.21)
				else:
					for k in 24:
						var theta:=k*2.39996
						var ray:=Vector3(cos(theta),sparks.randf_range(.96,1.86),sin(theta))
						game.fx.shard(center+ray*.185,ray*sparks.randf_range(1.6,3.89),sparks.randf_range(.095,.261),sparks.randf_range(.59,1.12),k)
				for i in 19:
					var a:=i*2.399
					var direction:=Vector3(sin(a),sparks.randf_range(.54,1.48),cos(a))
					particles.grain(particles.MIST,center+direction*1.44,direction*2.1,.98,Vector2(1.04,1.86),Color(.39,.31,.24,.47),1.)
		RUBY:
			_accent(game,center,57,8.39)
			game._impact(Arts.FIRE,target,.521,-started_at.basis.z)
		TIDE:
			_accent(game,center,43,4.26,true)
			game.aqua.splash(game,target,.53+beat*.27,-started_at.basis.z)
			game.trial.strike(center,2.76,16.)
		RIME:
			var p:=points[beat+1]
			if beat==0: audio.hit(&"rime",p,-8.,.79,7.)
			_accent(game,p,24,4.21,true)
			game.land.paint(p,1.26,game.Landscape.FROST)
			game.fx.sorcery.sprout(p,Arts.FROST)
			game.elements.hit(game,Arts.FROST,p,1.28,.72)
			game.trial.strike(p,1.18,5.3,true)

func step(game,dt:float) -> void:
	if short_stroke>0. and not playing():
		short_stroke=maxf(0.,short_stroke-dt)
		brush.sample(.419-short_stroke,Vector3(.31,1.24,-.831),.46)
		game.player.avatar.glint(.419-short_stroke)
		if short_stroke<=0.:
			game.player.avatar.end_wind()
			brush.clear()
	if not playing(): return
	var old:=clock
	clock+=dt
	var impact:float=BOOK[live][4]
	var elapsed:=clock-impact
	var strength:=smoothstep(.0,impact*.83,clock)*(1.-smoothstep(impact+.24,BOOK[live][3],clock))
	var emphasis:=exp(-absf(elapsed)*5.78)
	colours.set_shader_parameter("fill",1.12*strength)
	colours.set_shader_parameter("time",clock)
	var focus:=brush.to_local(target)+Vector3.UP*.77
	brush.sample(clock,Vector3(.491,1.11,-.54).lerp(focus,smoothstep(-.21,.091,elapsed)),(.82*strength+2.6*emphasis)*controls(live).light*.01)
	var cues:Array=[.0]
	var swipes:Array=[impact-.253]
	match live:
		WHEEL:
			cues=[.0,.314,.628]
			swipes=[.18,.562,.884]
		RIFT:
			cues=[.0,.71]
		TIDE:
			cues=[.0,.431]
			swipes=[.193,.658]
		RIME: cues=[.0,.077,.154,.231,.308]
	for when:float in swipes:
		if old<when and clock>=when:
			game.sound.field.hit(&"sweep",started_at.origin+Vector3.UP,-6.6,1.36-.16*live+.126*when,3.)
	for i in cues.size():
		var t:float=cues[i]+impact
		if old<t and clock>=t: _impact(game,i)
	game.player.avatar.dance(live,clock,impact,BOOK[live][3],game.xr_active(),game)
	if camera_locked:
		game.player.camera.global_transform=shot
		game.player.camera.fov=controls(live).fov
		game.player.camera.h_offset=0.
		game.player.camera.v_offset=0.
	if clock>=float(BOOK[live][3]): finish(game)

func finish(game) -> void:
	if short_stroke>0.:
		short_stroke=0.
		game.player.avatar.end_wind()
		brush.clear()
	if not playing(): return
	brush.clear()
	live=-1
	for layer in coats: layer.hide()
	var player=game.player
	player.avatar.end_wind()
	if not game.xr_active(): player.avatar.first_weapon.transform=first_arm
	if camera_locked:
		player.camera.fov=default_fov
		camera_locked=false
	player.update_camera(.0)
