extends Node3D

const Art = preload("res://scripts/world/art.gd")
var coat:=Art.material(Color("#20313f"),.08)
var leather:=Art.material(Color("#493b3a"))
var under:=Art.material(Color("#344758"))
var silver:=Art.material(Color("#c3d7d6"),.55)
var trim:=Art.material(Color("#bca06d"),.54)
var piping:=Art.material(Color("#73cfca"),.18,.12)
var skin:=Art.material(Color("#deae90"))
var hair:=Art.material(Color("#232a34"))
var limbs: Array[Node3D]=[]
var weapon: Node3D
var first_weapon: Node3D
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
	Art.spindle(self,Vector3(0,1.19,0),.254,.21,.58,coat,8).scale.z=.74
	Art.spindle(self,Vector3(0,.86,0),.21,.28,.32,coat,8).scale.z=.74
	Art.spindle(self,Vector3(0,1.03,0),.23,.23,.071,leather,8).scale.z=.79
	Art.box(self,Vector3(0,1.04,-.178),Vector3(.11,.071,.033),trim)
	Art.spindle(self,Vector3(0,1.49,0),.15,.25,.14,under,8).scale.z=.75
	Art.gem(self,Vector3(0,1.71,0),Vector3(.174,.223,.16),skin,10)
	Art.spindle(self,Vector3(0,1.816,.005),.11,.183,.167,hair,9)
	for i in 12:
		var a:=i*TAU/12
		var strand:=Art.gem(self,Vector3(sin(a)*.135,1.735+.038*cos(i*1.71),cos(a)*.13),Vector3(.09,.141,.069),hair,4)
		strand.rotation.z=.26*sin(a)
	for side in [-1,1]:
		Art.rod(self,Vector3(side*.20,1.43,-.09),Vector3(side*.105,1.07,-.14),.023,.016,piping)
		var tail:=Art.spindle(self,Vector3(side*.14,.71,.09),.124,.163,.56,coat,5)
		tail.rotation.z=side*.14
		tail.rotation.x=-.17
	for side in [-1,1]:
		var leg:=_pivot(self,Vector3(side*.125,.87,0))
		limbs.append(leg)
		Art.spindle(leg,Vector3(0,-.21,0),.108,.081,.43,under)
		Art.spindle(leg,Vector3(0,-.59,0),.092,.077,.37,leather)
		Art.box(leg,Vector3(0,-.78,-.045),Vector3(.17,.14,.28),coat)
		Art.spindle(leg,Vector3(0,-.45,0),.10,.094,.055,silver)
	for side in [-1,1]:
		var arm:=_pivot(self,Vector3(side*.26,1.424,0))
		limbs.append(arm)
		Art.gem(arm,Vector3(0,-.025,0),Vector3(.133,.147,.139),under,7)
		Art.rod(arm,Vector3.ZERO,Vector3(side*.04,-.255,.028),.083,.074,coat)
		Art.rod(arm,Vector3(side*.04,-.255,.028),Vector3(side*.05,-.46,-.115),.078,.061,leather)
		Art.gem(arm,Vector3(side*.05,-.48,-.13),Vector3(.076,.09,.065),skin)
		if side==1:
			weapon=_make_weapon(arm)
			weapon.position=Vector3(.06,-.47,-.13)
			weapon.rotation.x=-.54
	first_weapon=_make_weapon(first_root)
	first_weapon.position=Vector3(.42,-.39,-.73)
	first_weapon.scale=Vector3.ONE*.83
	first_weapon.rotation=Vector3(-.31,.09,-.29)
	Art.rod(first_root,Vector3(.58,-.60,-.29),Vector3(.41,-.38,-.68),.086,.054,leather)
	Art.gem(first_root,Vector3(.42,-.38,-.70),Vector3(.065,.074,.075),skin)

func _make_weapon(parent: Node3D) -> Node3D:
	var root:=_pivot(parent,Vector3.ZERO)
	var staff:=_pivot(root,Vector3.ZERO)
	Art.rod(staff,Vector3(0,-.62,0),Vector3(0,.25,0),.035,.043,leather)
	for h in [-.17,-.12,-.07,.18]:
		Art.spindle(staff,Vector3.UP*h,.044,.047,.025,trim)
	for side in [-1,1]:
		var points: Array[Vector3]=[Vector3(0,.22,0),Vector3(side*.102,.38,0),Vector3(side*.115,.52,0),Vector3(side*.06,.61,0)]
		for i in 3:
			Art.rod(staff,points[i],points[i+1],.036-i*.009,.027-i*.011,trim)
	crystals.append(Art.gem(staff,Vector3(0,.452,0),Vector3(.072,.13,.068),piping))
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
	var m:=Art.material(color,.2,.36)
	for c in crystals:
		c.material_override=m
		c.get_parent().visible=not sword
	for b in blades:
		b.visible=sword

func swing_sword() -> void:
	strike=1.
	melee_pose=true
	for c in crystals: c.get_parent().visible=false
	for b in blades: b.visible=true

func animate(dt: float, speed: float, charge: float) -> void:
	clock+=dt*(3.+speed*1.7)
	var swing:=sin(clock)*minf(speed/5.,1.)
	strike=move_toward(strike,0,dt*3.2)
	if melee_pose and strike<=0:
		melee_pose=false
		for c in crystals: c.get_parent().visible=not sword_equipped
		for b in blades: b.visible=sword_equipped
	limbs[0].rotation.x=.53*swing
	limbs[1].rotation.x=-.53*swing
	limbs[2].rotation.x=-.39*swing-.26*charge
	limbs[3].rotation.x=.32*swing-.57*charge-1.17*sin(strike*PI)
	first_weapon.rotation.x=-.31+sin(clock)*.022*speed/5.-.22*charge-.69*sin(strike*PI)
	for c in crystals:
		c.rotate_y(dt*1.9)
