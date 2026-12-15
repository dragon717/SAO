extends RefCounted
## Three passes through the rosette, a lock stitch and an actual cut.
## The needle goes back to the cushion with the freed end hanging loose.
const Strands=preload("res://scripts/world/howl/strands.gd")
const Cord=preload("res://scripts/world/howl/filament.gd")
const Art=preload("res://scripts/world/art.gd")
const UP:=Vector3.UP
const PIN:=Vector3(-5.328,4.321,3.786)
const SCISSOR_AXIS:=Vector3.LEFT
const CUT:=1.517
var fiber:=Cord.new()
var silk:=Strands.new()
var steel:=Strands.new()
var deck:Node3D
var flower:Node3D
var blades:Array[Node3D]=[]
var closed:Array[Transform3D]=[]
var reserve:Vector3
var ribbon:Vector3
var cushion:Vector3
var cut_at:Vector3
var knot:Vector3
var tip:Vector3
var eye:Vector3
var cursor:=-1.
var progress:=0.
var attached:=false
var binding:=false
var bridge:=false
var requested:=false
var passes:=0
var cuts:=0
var rest:=0.
var settled:=false
var elapsed:=0.

func setup(room):
	flower=room.flower
	deck=room.deck
	reserve=room.pins.spare_flower
	ribbon=room.pins.ribbon
	cushion=room.pins.needle
	knot=ribbon+Vector3(.014,-.004,.007)
	cut_at=knot+Vector3(.072,.043,.065)
	for label in ["MoveScissors","MoveScissorsB"]:
		var piece:Node3D=deck.get_node(label)
		blades.append(piece)
		closed.append(piece.transform)
	silk.install(deck,"SilkThread",60,Art.material(Color("#ffedc6"),.091,.169))
	steel.install(deck,"SewingNeedle",8,Art.material(Color("#dee8ef"),.81,.11))
	reset()

func reset():
	cuts=0
	attached=false
	passes=0
	requested=false
	binding=false
	cursor=-1.
	progress=0.
	bridge=false
	rest=0.
	elapsed=0.
	settled=false
	pose_flower(0.)
	tip=cushion-UP*.063
	eye=cushion+Vector3(.034,.087,-.019)
	fiber.lay(9,eye,eye+Vector3(.053,-.038,.012),.025)
	fiber.cut(8)
	for j in 2:blades[j].transform=closed[j]
	draw()

func pose_flower(u:float):
	var lift:=sin(PI*u)
	flower.position=reserve.lerp(ribbon,u)+Vector3(.134,.206,.067)*lift
	flower.rotation=Vector3(.092*lift,.216*lift,1.392*(1.-u)-.231*lift)
	if u==1.:flower.position=ribbon

func begin(game):
	if cursor>=0.:return
	cursor=0.
	binding=not attached
	requested=binding
	settled=false
	rest=0.
	if binding:
		passes=0
		bridge=true
		fiber.lay(18,eye,flower.position,.033)
	game.sound.field.hit(&"ink",flower.global_position,-21.,1.32,1.5)

func snip(game):
	if not bridge:return
	bridge=false
	attached=true
	cuts+=1
	# Preserve the positions and velocities of the actual free silk.
	fiber.cut(9)
	game.sound.field.hit(&"joint",deck.to_global(cut_at),-18.,2.25,1.4)
	game.sound.field.hit(&"glass",deck.to_global(cut_at),-28.,2.12,.9)

func scissors(u:float,clip:float):
	var towards:=Vector3(-.24,-.226,-.95).normalized()
	var dest:=cut_at-towards*.094
	var orientation:=Basis(Quaternion.IDENTITY.slerp(Quaternion(SCISSOR_AXIS,towards),u))
	var at:=PIN.lerp(dest,u)+Vector3(.154,.16,.021)*sin(u*PI)
	for j in 2:
		var side:=1. if j==0 else -1.
		var blade:=orientation*Basis(UP,(.11*u-.352*clip)*side)
		blades[j].transform=Transform3D(blade,at-blade*PIN)*closed[j]

func update(game,room,dt:float):
	if settled:return
	elapsed+=dt
	if cursor>=0.:
		var previous:=cursor
		cursor+=dt
		var t:=cursor
		if binding:
			progress=smoothstep(.021,.594,t)
			pose_flower(progress)
			var t0:=smoothstep(.011,.479,t)
			var stitch:=clampf((t-.518)/.248,0.,3.)
			var a:=TAU*stitch
			var target:=flower.position+Vector3(.012+.047*cos(a),.007*sin(2.*a),.011*sin(a))
			var draw_back:=smoothstep(1.212,1.385,t)
			var return0:=smoothstep(CUT+.074,2.132,t)
			var pin:=cushion-UP*.063
			tip=pin.lerp(target,t0)+Vector3(.133,.154,0.)*sin(PI*t0)
			tip=tip.lerp(knot+Vector3(.06,.028,.061),draw_back)
			var axis:=Vector3(.051,.079,.047).lerp(Vector3(.081,.063,.063),draw_back)
			tip=tip.lerp(pin,return0)+Vector3(.108,.149,.0)*sin(return0*PI)
			eye=tip+Vector3(.034,.15,-.019).lerp(axis,t0*(1.-return0))
			for i in 3:
				var pass_at:=.634+.248*i
				if previous<pass_at and t>=pass_at:
					passes+=1
					game.sound.field.hit(&"ink",flower.global_position,-26.,1.31+.12*i,.88)
			var arrival:=smoothstep(1.043,1.447,t)*(1.-smoothstep(CUT+.053,2.184,t))
			var clip:=smoothstep(CUT-.067,CUT,t)*(1.-smoothstep(CUT+.018,CUT+.163,t))
			scissors(arrival,clip)
			if t>=CUT:snip(game)
			if t>2.19:cursor=-1.
		else:
			var reach:=smoothstep(.0,.344,t)*(1.-smoothstep(.517,.959,t))
			scissors(reach,smoothstep(.318,.381,t)*(1.-smoothstep(.441,.583,t)))
			if previous<.394 and t>=.394:
				attached=false
				passes=0
				game.sound.field.hit(&"joint",flower.global_position,-19.,2.15,1.3)
			progress=1.-smoothstep(.44,1.044,t)
			pose_flower(progress)
			if t>1.13:cursor=-1.
	if cursor<0.:
		rest+=dt
		if rest>1.3:settled=true
	var tap:=flower.position+Vector3(.016,.007,.01)
	var length0:=.123 if not bridge else eye.distance_to(tap)+lerpf(.058,.004,smoothstep(1.11,1.423,cursor))
	fiber.solve(eye,tap,length0,dt,room.forces.at(eye)+.36*room.doors.flow)
	draw()

func draw():
	steel.start()
	steel.line(tip,eye,.00216)
	var along:=(eye-tip).normalized()
	var across:=along.cross(Vector3.RIGHT).normalized()*.0034
	steel.line(eye-across,eye+along*.011,.0014)
	steel.line(eye+across,eye+along*.011,.0014)
	steel.line(eye-across,eye+across,.0014)
	steel.finish()
	silk.start()
	fiber.draw(silk,.00166)
	for i in passes:
		var a:=TAU*i/3.
		var delta:=Vector3(.0,.012*cos(a),.012*sin(a))
		silk.line(knot-.4*delta,knot+delta,.00189)
	if attached:
		silk.line(knot,knot+Vector3(.006,-.012,.008),.0022)
		silk.line(knot+Vector3(.006,-.012,.008),knot+Vector3(.003,-.018,.012),.0017)
	silk.finish()

