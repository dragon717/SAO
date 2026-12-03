extends Node3D

const Art = preload("res://scripts/world/art.gd")
var leather:=Art.material(Color("#493b3a"))
var silver:=Art.material(Color("#c3d7d6"),.55)
var trim:=Art.material(Color("#bca06d"),.54)
var piping:=Art.material(Color("#73cfca"),.18,.12)
var skin:=Art.material(Color("#deae90"))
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

func build(first_root: Node3D) -> void:
	add_child(rig)
	rig.build()
	weapon=_make_weapon(rig.socket("RightHand"))
	weapon.position=Vector3(0,.06,.02)
	weapon.rotation.x=PI-.9
	first_weapon=_make_weapon(first_root)
	first_weapon.position=Vector3(.42,-.39,-.73)
	first_weapon.scale=Vector3.ONE*.83
	first_weapon.rotation=Vector3(-.31,.09,-.29)
	Art.rod(first_root,Vector3(.58,-.60,-.29),Vector3(.41,-.38,-.68),.086,.054,leather)
	Art.gem(first_root,Vector3(.42,-.38,-.70),Vector3(.065,.074,.075),skin)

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
