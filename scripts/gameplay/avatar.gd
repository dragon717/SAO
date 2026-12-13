extends Node3D

const Art = preload("res://scripts/world/art.gd")
var leather:=Art.material(Color("#493b3a"))
var silver:=Art.material(Color("#c3d7d6"),.55)
var trim:=Art.material(Color("#bca06d"),.54)
var piping:=Art.material(Color("#73cfca"),.18,.12)
var skin:=Art.material(Color("#e9b496"))
var glove:=Art.material(Color("#343343"))
var rig:=preload("res://scripts/gameplay/humanoid.gd").new()
var weapon: Node3D
var first_weapon: Node3D
const SmallMagicStaff=preload("res://scripts/gameplay/small_magic_staff.gd")
var staves:Array[SmallMagicStaff]=[]
var staff_time:=0.
var crystals: Array[MeshInstance3D]=[]
var blades: Array[Node3D]=[]
var clock:=0.0
var strike:=0.0
var sword_equipped:=false
var melee_pose:=false

func _pivot(parent: Node3D,p: Vector3) -> Node3D:
	var n:=Node3D.new()
	parent.add_child(n)
	n.position=p
	return n

func build(first_root: Node3D, source:PackedScene=rig.Model) -> void:
	add_child(rig)
	rig.build(false,source)
	weapon=_make_weapon(rig.socket("RightHand"))
	_settle()
	first_weapon=_make_weapon(first_root)
	first_weapon.position=Vector3(.42,-.39,-.73)
	first_weapon.scale=Vector3.ONE*.83
	first_weapon.rotation=Vector3(-.31,.09,-.29)
	# The glove is part of the desktop view only. The headset keeps tracked hands.
	var sleeve:=Vector3(.58,-.60,-.29)
	var wrist:=Vector3(.429,-.41,-.662)
	Art.rod(first_root,sleeve,wrist,.094,.053,glove,16)
	for k in [0.,.12]:
		var band:=wrist.lerp(sleeve,k)
		Art.rod(first_root,band,band.lerp(sleeve,.039),.061+k*.038,.062+k*.038,silver,16)
	var palm:=_pivot(first_root,Vector3(.42,-.389,-.699))
	var sphere:=SphereMesh.new()
	sphere.radius=1.
	sphere.height=2.
	sphere.radial_segments=14
	sphere.rings=7
	Art.model(palm,sphere,Vector3(.023,-.002,.008),glove).scale=Vector3(.05,.063,.056)
	for j in 4:
		var finger:=Art.model(palm,sphere,Vector3(-.008,-.038+.023*j,.011-j*.006),glove)
		finger.scale=Vector3(.045-j*.001,.014,.024)
		finger.rotation.z=.14
	var thumb:=Art.model(palm,sphere,Vector3(.012,.037,.029),skin)
	thumb.scale=Vector3(.044,.017,.019)
	thumb.rotation.z=.38

func _make_weapon(parent: Node3D) -> Node3D:
	var root:=_pivot(parent,Vector3.ZERO)
	var staff:=SmallMagicStaff.new()
	root.add_child(staff)
	staff.build()
	staves.append(staff)
	crystals.append(staff.heart)
	var blade:=_pivot(root,Vector3.ZERO)
	Art.spindle(blade,Vector3(0,-.015,0),.038,.039,.29,leather)
	Art.gem(blade,Vector3(0,-.18,0),Vector3(.052,.063,.043),trim)
	Art.box(blade,Vector3(0,.125,0),Vector3(.32,.043,.07),silver)
	Art.gem(blade,Vector3(0,.65,0),Vector3(.086,.57,.029),silver,4)
	Art.gem(blade,Vector3(0,.49,.018),Vector3(.024,.39,.014),piping,4)
	blades.append(blade)
	blade.visible=false
	return root

func select(color: Color, sword: bool) -> void:
	sword_equipped=sword
	melee_pose=false
	for staff in staves:
		staff.recolor(color)
		staff.visible=not sword
	for b in blades:
		b.visible=sword

func swing_sword() -> void:
	rig.swing()
	strike=1.
	melee_pose=true
	for staff in staves: staff.visible=false
	for b in blades: b.visible=true

func _settle() -> void:
	rig.hold_at_rest()
	weapon.transform=Transform3D(Basis(Quaternion(Vector3.UP,Vector3.LEFT)),Vector3(0.,.085,-.034))

func animate(dt: float, speed: float, charge: float) -> void:
	clock+=dt*(3.+speed*1.7)
	rig.animate(dt,speed,charge)
	strike=move_toward(strike,0,dt*3.2)
	if melee_pose and strike<=0:
		melee_pose=false
		for staff in staves: staff.visible=not sword_equipped
		for b in blades: b.visible=sword_equipped
	first_weapon.rotation.x=-.31+sin(clock)*.022*speed/5.-.22*charge-.69*sin(strike*PI)
	staff_time+=dt
	for staff in staves:
		if staff.is_visible_in_tree(): staff.pose(staff_time,charge)

func ride_wind(height:float,wind:float,stroke:float,t:float) -> void:
	var u:=height
	var drift:=sin(clock*1.31)*.079
	var flick:float=sin(stroke*PI)
	rig.orient("LeftUpperLeg","LeftLowerLeg",Vector3(-.12,-.72,-.46+drift),u)
	rig.orient("LeftLowerLeg","LeftFoot",Vector3(.07,-.81,.73),u)
	rig.orient("RightUpperLeg","RightLowerLeg",Vector3(.24,-.95,.22+drift),u)
	rig.orient("RightLowerLeg","RightFoot",Vector3(.16,-.82,.47),u)
	rig.orient("LeftUpperArm","LeftLowerArm",Vector3(-.76,-.2+wind*.35,.35),u)
	rig.orient("LeftLowerArm","LeftHand",Vector3(-.84,-.25+drift,.18),u)
	rig.orient("RightUpperArm","RightLowerArm",Vector3(.41,.28+wind*.38,-.75),u)
	rig.orient("RightLowerArm","RightHand",Vector3(.07+flick,.74-stroke*1.4,-.62),u)
	# A bright nib at the end of the staff draws the circle in avatar space.
	var direction:=Vector3(.27+flick,.83-stroke*.98,-.44+.08*sin(t*4.)).normalized()
	weapon.global_basis=global_basis*Basis(Quaternion(Vector3.UP,direction))
	rig.set_expression({"browDownLeft":.35*u,"browDownRight":.35*u,"jawOpen":.24*flick})

func end_wind() -> void:
	rig.transform=Transform3D.IDENTITY
	rig.clear_grip()
	rig.clear_feet()
	weapon.top_level=false
	_settle()
	rig.set_expression({})

# In this shot the camera stays locked. The performer moves from a
# foreshortened three-quarter close-up into the wide view on the same ray.
func draw_sky(cam:Camera3D,destination:Vector3,t:float,intensity:float) -> void:
	var write:=smoothstep(.0,.54,t)
	var curve:=sin(write*PI)
	var away:=smoothstep(.39,1.29,t)
	var snap:=sin(PI*smoothstep(1.48,2.26,t))*(.31+.69*intensity)
	var rise:=smoothstep(2.46,4.32,t)
	var rhythm:=.021*sin(clock*1.19)
	var up:=Vector3(.698-.494*away+.22*snap,.367+.18*away-.41*snap,.673+.04*away+.245*snap).normalized()
	var forward:=Vector3(-.19+.78*away,-.351-.42*away+.29*rise,.806-.512*away).slide(up).normalized()
	var axes:=Basis.looking_at(forward,up)
	var view:=cam.global_transform
	var pivot:=Vector3(.0,1.223,.0)
	var close:=view*Vector3(-.104,-.063+rhythm,-1.425+.091*curve)
	var aim:=close.lerp(destination,away)+view.basis*Vector3(.048*curve,.067*snap,.0)
	var facing:=view.basis*axes
	rig.global_transform=Transform3D(facing,aim-facing*pivot)
	var to_arm:=axes.inverse()
	var front:=Vector3(-.039+.365*curve,-.375+.146*curve,.981)
	var fore:=Vector3(-.166+.548*curve,-.419+.241*curve,.991)
	rig.orient("RightUpperArm","RightLowerArm",to_arm*front.lerp(Vector3(.11,-.62,.91),away),1.)
	rig.orient("RightLowerArm","RightHand",to_arm*fore.lerp(Vector3(.56,-.82,.31),away),1.)
	rig.orient("LeftUpperArm","LeftLowerArm",to_arm*Vector3(.65,-.31-.57*away,-.48),1.)
	rig.orient("LeftLowerArm","LeftHand",to_arm*Vector3(.43,-.76,.21-.47*away),1.)
	rig.orient("LeftUpperLeg","LeftLowerLeg",rig.high_step(to_arm*Vector3(.51+.34*away,-.534+.37*away,.861)),1.)
	rig.orient("LeftLowerLeg","LeftFoot",to_arm*Vector3(-.52,-.71,-.72),1.)
	rig.orient("RightUpperLeg","RightLowerLeg",rig.high_step(to_arm*Vector3(-.41,-.53+.24*away,.18-.57*away)),1.)
	rig.orient("RightLowerLeg","RightFoot",to_arm*Vector3(-.42,.13-.47*rise,-.838),1.)
	var line:=Vector3(.84-.17*away,-.25-.51*away-.39*curve,.075+.217*curve).normalized()
	var knuckles:=Vector3(.0,-.61,.78).slide(line).normalized()
	rig.grip(view.basis*Basis(-line,knuckles,(-line).cross(knuckles).normalized()))
	var palm:=rig.skeleton.get_bone_global_pose(rig.skeleton.find_bone("RightHand"))
	weapon.top_level=true
	var grip:Vector3=rig.skeleton.global_transform*(palm*Vector3(.0,.084,-.041))
	var carved:=view.basis*Basis(Quaternion(Vector3.UP,line)).scaled_local(Vector3.ONE*(.384+.318*away))
	weapon.global_transform=Transform3D(carved,grip)
	rig.set_expression({"browDownLeft":.77,"browDownRight":.81,"eyeSquintRight":.16,"jawOpen":.12+.25*snap})

# A separate pose track for each of the seven performances. All curves
# return to the imported skeleton, and VR retains the live tracked hand.
func dance(kind:int,t:float,hit:float,total:float,xr:bool,game) -> void:
	var blend:=smoothstep(0.,.214,t)*(1.-smoothstep(total-.534,total,t))
	var phase:=smoothstep(hit-.356,hit+.111,t)
	var bend:=sin(PI*phase)
	var follow:=smoothstep(hit+.112,total,t)
	var azimuth:=1.16-2.48*phase
	var pitch:=.34-.64*phase
	var yaw:float=.463-.92*phase
	var crouch:=.128+.084*bend
	var raise:=.0
	var lean:=.0
	var slip:=.0
	match kind:
		0:
			var spin:=smoothstep(.134,1.384,t)
			azimuth=1.76-2.91*phase
			pitch=.319*cos(13.1*t)
			yaw=TAU*2.*spin
			raise=.31*sin(PI*spin)
			crouch=.116+.18*follow
			lean=-.19*sin(PI*spin)
		1:
			azimuth=1.14*(1.-phase)+.14
			pitch=.62-.56*phase
			yaw=.73-1.11*phase
			lean=-.165+.441*phase
			slip=-.608*phase*(1.-follow)
		2:
			var u:=clampf((t-.19)/1.244,.0,1.)
			raise=1.73*4.*u*(1.-u)
			azimuth=.62-.41*phase
			pitch=1.31-2.514*phase
			lean=-.24+.61*phase
			yaw=.54-1.38*phase
			crouch=.09+.26*phase
		3:
			azimuth=.01+.06*bend
			pitch=1.452-2.861*smoothstep(hit-.237,hit+.044,t)
			lean=-.17+.81*phase
			crouch=.065+.319*phase
			yaw=.077-.19*phase
		4:
			azimuth=-1.471+2.78*phase
			yaw=-.63+1.241*phase
			pitch=1.04-1.694*phase
			crouch=.076+.19*phase
		5:
			var second:=smoothstep(.704,1.035,t)
			azimuth=1.306-2.88*phase+2.98*second
			pitch=.61-.94*phase+.99*second
			yaw=.36-.89*phase+1.472*second
			lean=.186*sin(t*4.11)
			slip=-.57*sin(min(1.,t/1.541)*PI)
		6:
			azimuth=.493-1.91*phase
			pitch=1.12-1.697*phase
			crouch=.11+.14*phase
			lean=-.161+.418*phase
	if kind==0: yaw=wrapf(yaw,-PI,PI)
	var axes:=Basis(Vector3.UP,yaw*blend)*Basis(Vector3.RIGHT,-lean*blend*.32)
	var pivot:=Vector3.UP*.874
	var shifted:=pivot-axes*pivot+Vector3(.0,raise-crouch,slip)*blend
	rig.transform=Transform3D(axes,shifted)
	rig.forward_bend(-lean*blend*.68)
	var hand:=Vector3(sin(azimuth)*cos(pitch),sin(pitch),-cos(azimuth)*cos(pitch))
	var upper:=Vector3(.421+.484*hand.x,.831*hand.y-.127,-.591)
	var lower:=Vector3(.221+.55*hand.x,.816*hand.y,-.84)
	if kind==3: upper.x=.19; lower.x=-.516
	rig.orient("RightUpperArm","RightLowerArm",upper,blend)
	rig.orient("RightLowerArm","RightHand",lower,blend)
	rig.orient("LeftUpperArm","LeftLowerArm",Vector3(-.881,-.19,.36) if kind!=3 else Vector3(-.118,upper.y,-.42),blend)
	rig.orient("LeftLowerArm","LeftHand",Vector3(-.661,.222-bend*.58,.51) if kind!=3 else Vector3(.58,lower.y,-.82),blend)
	var split:=.32+crouch
	rig.orient("LeftUpperLeg","LeftLowerLeg",Vector3(-.45,-.84,-.42-split),blend)
	rig.orient("LeftLowerLeg","LeftFoot",Vector3(-.064,-.931,.18+split+raise*.47),blend)
	rig.orient("RightUpperLeg","RightLowerLeg",Vector3(.28+split,-.84,-.59*raise-.04),blend)
	rig.orient("RightLowerLeg","RightFoot",Vector3(.071,-1.,.481+raise*.36),blend)
	var planted:=blend*(1.-smoothstep(.003,.18,raise))
	if kind==2:
		# Transfer weight off the lead foot before the aerial takeoff and
		# restore contact only once the landable pose has returned.
		planted=blend*(1.-smoothstep(.04,.204,t)+smoothstep(1.37,1.583,t))
	for side:float in [-1.,1.]:
		var stance:=Vector3((.179+.25*crouch)*side,.11,side*(.149+.37*crouch)+slip*.645)
		var goal:=to_global(stance)
		if not game.xr_active() and game.place!="room":
			var hit_floor:Dictionary=game.player.trace(goal+Vector3.UP*.42,goal-Vector3.UP*.48,3)
			if not hit_floor.is_empty(): stance.y+=hit_floor.position.y-goal.y+.107
		rig.plant("Left" if side<0 else "Right",rig.transform.affine_inverse()*stance,
			axes.inverse()*Vector3(side*.58,.0,-1.),planted)
	var grip_dir:=hand.normalized()
	var fingers:=Vector3(-.173,-.73,-.521).slide(grip_dir).normalized()
	rig.grip(axes*Basis(-grip_dir,fingers,(-grip_dir).cross(fingers)))
	var palm:=rig.skeleton.get_bone_global_pose(rig.skeleton.find_bone("RightHand"))
	weapon.top_level=true
	var at:=rig.skeleton.global_transform*(palm*Vector3(.0,.084,-.041))
	weapon.global_transform=Transform3D(rig.global_basis*Basis(Quaternion(Vector3.UP,hand)),at)
	if not xr:
		first_weapon.rotation=Vector3(-.324-pitch*.39-.64*bend,.078,.543*sin(azimuth)-.234)
		first_weapon.position=Vector3(.387+.148*sin(azimuth),-.387+.19*bend,-.731-.18*bend)
	rig.set_expression({"browDownLeft":.741*blend,"browDownRight":.791*blend,"eyeSquintRight":.19*bend,"jawOpen":.269*bend})

func glint(t:float) -> void:
	var mix_:=smoothstep(.0,.093,t)*(1.-smoothstep(.276,.418,t))
	var phase:=smoothstep(.068,.299,t)
	var a:=1.401-2.726*phase
	var direction:=Vector3(sin(a),.69-.798*phase,-cos(a)).normalized()
	var turn:=Basis(Vector3.UP,(-.67+.962*phase)*mix_)
	rig.transform=Transform3D(turn,Vector3.DOWN*.028*mix_)
	rig.orient("RightUpperArm","RightLowerArm",Vector3(.28+.33*direction.x,-.24,-.91),mix_)
	rig.orient("RightLowerArm","RightHand",Vector3(.07+.54*direction.x,.4-.6*phase,-.84),mix_)
	rig.orient("LeftUpperArm","LeftLowerArm",Vector3(-.61,-.59,.41),mix_)
	var fingers:=Vector3(-.121,-.83,-.41).slide(direction).normalized()
	rig.grip(turn*Basis(-direction,fingers,(-direction).cross(fingers)))
	var palm:=rig.skeleton.get_bone_global_pose(rig.skeleton.find_bone("RightHand"))
	weapon.top_level=true
	var at:=rig.skeleton.global_transform*(palm*Vector3(.0,.082,-.039))
	weapon.global_transform=Transform3D(rig.global_basis*Basis(Quaternion(Vector3.UP,direction)),at)


func fabric(dt:float,game) -> void:
	if not is_visible_in_tree():
		if not rig.drape.first: rig.reset_fabric()
		return
	var p:=global_position
	var wind:=Vector3.ZERO
	var gain:=1.
	var floor_y:float=p.y if not game.rite.running() else -INF
	if game.place=="meadow":
		var time:float=game.land.weather_time
		var phase:=.56*p.x+.34*p.z-1.94*time
		var gust:=.41+.32*sin(phase+.42*cos(p.z*.76+time))+.16*sin(2.21*phase+.65*p.z)+.08*cos(phase*3.7)
		wind=Vector3(.56,.0,.34)*gust*2.38
		if game.slot==game.Arts.TORNADO and is_instance_valid(game.field):
			var delta:Vector3=p-game.field.position
			var approach:=1.-smoothstep(.55,12.,delta.length())
			wind+=(-delta+Vector3.UP.cross(delta)).normalized()*approach*8.3*minf(1.,game.charge)
		if game.rite.running():
			wind+=Vector3.UP*game.rite.wind*6.5
			if game.rite.fixed:
				gain=game.rite.projection.cloth*.01
				wind-=game.player.camera.global_basis.z*game.rite.wind*5.
	elif game.place=="coast":
		wind=Vector3(2.6,.14,-.89)
		if game.site and game.site.controls_motion(): wind*=.11
	rig.finish_pose(dt,wind,floor_y,gain)
