extends RefCounted
## Parts are authored at the cast hull's origin. The sleeve is level with
## the hanging cage while the surrounding ship remains free to pitch.
const ASSEMBLY=preload("res://art/world/howl/works.scn")
const SHADER=preload("res://shaders/howl_fittings.gdshader")
const FACE=Vector3(4.11,-2.399,.47)
const BROW=Vector3(5.19,-.98,.47)
const JAW=Vector3(4.79,-4.13,.47)
const ROLLS:=10
const PITCH:=.159
const RUN:=1.403
const ELBOW:=.238
const BOTTOM:=-4.355
const GUIDE:=1.52
const PAYOUT:=1.849
var fittings:Node3D
var frame:=Node3D.new()
var brass:=ShaderMaterial.new()
var scales:Array[MeshInstance3D]=[]
var planks:Array[MeshInstance3D]=[]
var spools:Array[Node3D]=[]
var trim:Array[Node3D]=[]
var mounts:Array[Transform3D]=[]
var opening:=0.
var smile:=0.
var nod:=0.
var blink:=0.
var look:=0.
var recoil:=0.
var socket:=Vector3.ZERO
var glance:=0.
var inside:=false
var collar:MeshInstance3D
var cuff:MeshInstance3D
var bellows:MeshInstance3D

func install(hull):
	fittings=ASSEMBLY.instantiate()
	hull.add_child(fittings)
	frame.name="LiftGimbal"
	hull.add_child(frame)
	brass.shader=SHADER
	for p in fittings.get_children():
		p.material_override=brass
		p.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED
	for label in ["CarapaceA","CarapaceB"]:
		var plate:MeshInstance3D=fittings.get_node(label)
		plate.material_override=hull.enamel
		scales.append(plate)
	var lining:=brass.duplicate() as ShaderMaterial
	lining.set_shader_parameter("well",true)
	for label in ["LiftLanding","LiftMouth","LiftCollar","LiftCuff"]:
		var liner:MeshInstance3D=fittings.get_node(label)
		liner.material_override=lining
		liner.reparent(frame,false)
	collar=frame.get_node("LiftCollar")
	cuff=frame.get_node("LiftCuff")
	bellows=fittings.get_node("LiftBell")
	bellows.reparent(frame,false)
	bellows.extra_cull_margin=1.512
	for label in ["Throat","Track","Crown"]:
		fittings.get_node(label).reparent(frame,false)
	var link=fittings.get_node("Shutter")
	var drum=fittings.get_node("Drum")
	link.reparent(frame,false)
	drum.reparent(frame,false)
	for i in 2*ROLLS:
		var leaf:MeshInstance3D=link if i==0 else link.duplicate()
		if i>0:frame.add_child(leaf)
		leaf.name="Hatch%02d"%i
		planks.append(leaf)
	for i in 4:
		var roll:Node3D=drum if i==0 else drum.duplicate()
		if i>0:frame.add_child(roll)
		roll.position=Vector3(-1.824 if i<2 else 1.824,-4.01,(-1. if i%2 else 1.)*1.38)
		spools.append(roll)
	for key in ["Iris0","Iris1","Jawplate","Dimple0","Dimple1","StarPort0","StarPort1"]:
		var obj:Node3D=fittings.get_node(key)
		trim.append(obj)
		mounts.append(obj.transform)
	shutter(0.)

func shutter(amount:float):
	# The two exterior leaves are split directly from the original skin.
	# Cam followers guide the seam upward first, then into lateral pockets.
	var up:=.183*smoothstep(.01,.359,amount)+.817*smoothstep(.739,1.258,amount)
	var travel:=smoothstep(.083,.764,amount)
	# At .77 s the shells have passed the outer rails. Unnest the next
	# sleeve only behind the first. On ascent this sequence is reversed.
	collar.position.y=-.937*smoothstep(.771,1.32,amount)
	cuff.position.y=collar.position.y-.362*smoothstep(.929,1.494,amount)
	bellows.position.y=1.299+cuff.position.y
	bellows.set_instance_shader_parameter("compact_lip",1.-smoothstep(.911,1.297,-cuff.position.y))
	for j in 2:
		var side:=2.*j-1.
		var cam:=Basis(Vector3.BACK,-side*.084*up*(1.-.75*travel))
		var center:=Vector3(0.,-7.07,0.)
		var slide:=Vector3(side*(.106*up+1.689*travel),1.595*up,0.)
		scales[j].transform=Transform3D(cam,center-cam*center+slide)
	opening=smoothstep(.038,.658,amount)
	for j in planks.size():
		var side:=1. if j<ROLLS else -1.
		var arc_length:=(.5+j%ROLLS)*PITCH+PAYOUT*opening
		var extra:=maxf(0.,arc_length-RUN)
		var theta:=minf(PI*.5,extra/ELBOW)
		var distance_z:=minf(RUN,arc_length)+ELBOW*sin(theta)
		var height:=BOTTOM+ELBOW*(1.-cos(theta))+maxf(0.,extra-PI*.5*ELBOW)
		planks[j].transform=Transform3D(Basis(Vector3.RIGHT,-side*theta),Vector3(0.,height,distance_z*side))
	for j in 4:spools[j].rotation.x=signf(spools[j].position.z)*opening*PAYOUT/.185
	brass.set_shader_parameter("door_light",sin(opening*PI))

func align(hull,center:Vector3,axes:Basis):
	frame.global_transform=Transform3D(axes,center)

func occupied(value:bool):
	inside=value
	# The interior landing occupies the same volume as the upper lining.
	# The actual threshold is permanently open on the front of both.
	frame.get_node("Crown").visible=not value

func expression(k):
	var rig=k.hull
	var s:Skeleton3D=rig.wings
	var t:float=k.clock
	var motion:float=absf(k.speed)
	var flight:float=k.flight.spread
	var shift:float=k.phase*TAU
	var greet:float=k.spell.greeting
	var wave:=clampf(1.-greet/2.13,0.,1.)
	var pulse:=smoothstep(0.,.184,wave)*(1.-smoothstep(.526,.97,wave))
	var life:=.5+.5*sin(.762*t+.37*sin(t*1.9))
	smile=clampf(.106+.162*life+.91*pulse,0.,1.)
	nod=-.193*pulse+.062*sin(wave*PI*4.)*pulse-.017*sin(t*1.37)-.012*motion*sin(shift*2.)
	recoil=k.spell.kick()
	blink=1.-smoothstep(.025,.148,absf(fposmod(t+1.2,5.35)-1.43))
	glance=clampf(-.147*k.turn+.042*sin(1.23*t)+.066*sin(.677*t-1.),-.179,.179)
	look=.062*sin(.76*t+.27*sin(.52*t))-.081*k.turn
	var head_basis:=Basis(Vector3.UP,look)*Basis(Vector3.BACK,nod+.061*recoil)
	var cap_basis:=Basis(Vector3.UP,glance)*Basis(Vector3.BACK,.021*sin(1.442*t)+.027*flight*cos(k.flight.beat))
	var lip_basis:=Basis(Vector3.BACK,-.022-.057*smile-.061*recoil-.024*motion*cos(shift))
	var head=Transform3D(head_basis,FACE+Vector3(-.139*recoil,.052*life,.044*sin(t*1.23)))
	var cap=Transform3D(cap_basis,BROW-FACE+Vector3(0.,.037*life,.0))
	var lip=Transform3D(lip_basis,JAW-FACE)
	for i in 3:
		var mount:Transform3D=[head,cap,lip][i]
		s.set_bone_pose_position(5+i,mount.origin)
		s.set_bone_pose_rotation(5+i,mount.basis.get_rotation_quaternion())
	var neck:Transform3D=head*Transform3D(Basis.IDENTITY,-FACE)
	var brow:Transform3D=head*cap*Transform3D(Basis.IDENTITY,-BROW)
	for i in 2:
		var side:=2.*i-1.
		var at:=Vector3(6.764,-4.547,.46+side*1.508)
		var cheek:=Transform3D(Basis(Vector3.RIGHT,-side*.161*smile),at-FACE+Vector3(-.148,.312,.195*side)*smile)
		s.set_bone_pose_position(8+i,cheek.origin)
		s.set_bone_pose_rotation(8+i,cheek.basis.get_rotation_quaternion())
		trim[3+i].transform=head*cheek
		trim[i].transform=neck*mounts[i]
		trim[i].scale=Vector3(1.,1.-.49*blink,1.)
		trim[5+i].transform=brow*mounts[5+i]
	trim[2].transform=head*lip*Transform3D(Basis.IDENTITY,-JAW)
	var upper:MeshInstance3D=trim[6 if k.spell.side else 5]
	socket=upper.to_global(Vector3(.158,.016,.025 if k.spell.side else -.022))
