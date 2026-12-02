extends RefCounted

const Art=preload("res://scripts/world/art.gd")
const LABELS := {"sword":"单手剑","staff":"元素杖","potion":"血瓶","map":"回廊记忆球"}
var drops := {}

func carried(kind:String) -> bool:
	return LABELS.has(kind) and not drops.has(kind)

func visual(game,kind:String) -> Node3D:
	if kind in ["potion","map"]:
		var object:=Node3D.new()
		var glass:=Art.material(Color("#c5e6ed"),.1)
		glass.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
		glass.albedo_color.a=.19
		glass.roughness=.14
		var gold:=Art.material(Color("#cda96a"),.72)
		var bulb:=SphereMesh.new()
		bulb.radius=.068 if kind=="potion" else .106
		bulb.height=bulb.radius*2.
		bulb.radial_segments=24
		bulb.rings=12
		Art.model(object,bulb,Vector3.ZERO,glass).cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		if kind=="potion":
			if game.trial.potion_full:
				Art.gem(object,Vector3.DOWN*.017,Vector3(.059,.047,.059),Art.material(Color("#be183c"),.14,.12),16)
			Art.spindle(object,Vector3.UP*.065,.023,.031,.046,glass,12)
			Art.spindle(object,Vector3.UP*.091,.026,.024,.022,gold,12)
			Art.spindle(object,Vector3.UP*.11,.024,.021,.022,Art.material(Color("#614434")),10)
			Art.spindle(object,Vector3.DOWN*.057,.040,.032,.012,gold,12)
		else:
			var relief:=Node3D.new()
			relief.name="Relief"
			object.add_child(relief)
			var stone:=Art.material(Color("#c7c7b6"),.2)
			Art.spindle(relief,Vector3.DOWN*.024,.076,.052,.019,stone,24)
			Art.spindle(relief,Vector3.DOWN*.045,.052,.016,.025,Art.material(Color("#657989")),12)
			for i in 6:
				var a:=TAU*i/6.
				var mid:=Vector3(sin(a)*.062,-.014,cos(a)*.062)
				var side:=Vector3(cos(a),0,-sin(a))*.013
				for sign_ in [-1,1]:
					Art.rod(relief,mid+side*sign_,mid+side*sign_+Vector3.UP*.032,.0035,.003,stone,6)
					Art.rod(relief,mid+side*sign_+Vector3.UP*.032,mid+Vector3.UP*.044,.0032,.003,stone,6)
			Art.gem(relief,Vector3.UP*.008,Vector3(.01,.024,.01),Art.material(Color("#67c9c4"),.2,.7))
			relief.set_meta("orb_relief",true)
		return object
	var model:Node3D=game.player.avatar.weapon.duplicate(0)
	model.transform=Transform3D.IDENTITY
	model.get_child(0).visible=kind=="staff"
	model.get_child(1).visible=kind=="sword"
	return model

func place(game,kind:String,point:Vector3) -> bool:
	if not carried(kind): return false
	var hit:Dictionary=game.player.trace(point+Vector3.UP*.12,point+Vector3.DOWN*3.2,3)
	if hit.is_empty() or hit.normal.y<.64:
		game.note("请把物品放在平坦地面上")
		return false
	var body:=RigidBody3D.new()
	body.name="Dropped_"+kind
	body.mass=1.2
	body.collision_layer=16
	body.collision_mask=3
	body.continuous_cd=true
	var shape:=BoxShape3D.new()
	shape.size=Vector3(.16,1.34,.12) if kind in ["sword","staff"] else Vector3.ONE*(.21 if kind=="map" else .14)
	var col:=CollisionShape3D.new()
	col.shape=shape
	body.add_child(col)
	var model:=visual(game,kind)
	model.name="ItemVisual"
	body.lock_rotation=kind=="map"
	model.position.y=-.43 if kind=="sword" else 0.
	body.add_child(model)
	game.scene_root.add_child(body)
	body.rotation.z=PI*.50 if kind in ["sword","staff"] else 0.
	body.global_position=hit.position+Vector3.UP*.18
	drops[kind]=body
	if kind=="sword" and game.single_sword and carried("staff"): game.select_slot(game.slot)
	elif kind=="staff" and not game.single_sword and carried("sword"): game.equip_sword()
	game.player.avatar.visible=game.player.third_person
	game.begin()
	game.note("已放下"+str(LABELS[kind]))
	return true

func retrieve(game,kind:String) -> bool:
	if not drops.has(kind): return false
	var body:RigidBody3D=drops[kind]
	if not body.is_inside_tree() or body.get_parent()!=game.scene_root: return false
	drops.erase(kind)
	body.queue_free()
	if kind=="sword" and not carried("staff"): game.equip_sword()
	elif kind=="staff" and not carried("sword"): game.select_slot(game.slot)
	game.note("已收回"+str(LABELS[kind]))
	return true

func nearest(game,point:Vector3,reach:float,ray:=Transform3D.IDENTITY) -> String:
	if drops.is_empty(): return ""
	var best:=""
	var nearest_distance:=reach
	var ray_hit:Dictionary={}
	if ray!=Transform3D.IDENTITY:
		ray_hit=game.player.trace(ray.origin,ray.origin-ray.basis.z*2.4,19)
	for kind:String in drops:
		var body:RigidBody3D=drops[kind]
		if not body.is_inside_tree() or body.get_parent()!=game.scene_root: continue
		if ray_hit.get("collider")==body: return kind
		var distance:=point.distance_to(body.global_position)
		if distance<nearest_distance:
			best=kind
			nearest_distance=distance
	return best

func recover(game,reset:bool) -> void:
	for kind:String in drops.keys():
		var body:RigidBody3D=drops[kind]
		if kind=="map" and body.get_parent()==game.scene_root:
			var relief:=body.get_node("ItemVisual/Relief") as Node3D
			relief.rotation.y=fmod(Time.get_ticks_msec()*.00042,TAU)
		if body.get_parent()==game.scene_root and (reset or body.position.y < -3.):
			drops.erase(kind)
			body.queue_free()
