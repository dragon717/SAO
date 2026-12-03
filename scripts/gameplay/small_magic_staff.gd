extends Node3D
## Pose the meshes baked directly from createHeld in Patch's staff.js.
const Model = preload("res://art/effects/small_magic/staff.glb")
const Forms = preload("res://scripts/gameplay/small_magic_forms.gd")
var heart:MeshInstance3D
var chips:Array[MeshInstance3D]=[]
var motes:Array[MeshInstance3D]=[]
var meshes:Array[MeshInstance3D]=[]
var halo:MeshInstance3D
var charm:Node3D

func build() -> void:
	var scene:=Model.instantiate()
	add_child(scene)
	var staff:=scene.get_node("Staff") as Node3D
	staff.scale=Vector3.ONE*.78
	staff.position=-Vector3(.008,-.56,0)*.78
	heart=staff.get_node("Heart")
	charm=staff.get_node("Charm")
	halo=staff.get_node("Halo")
	for i in 3: chips.append(staff.get_node("Chip%d"%i))
	for i in 7: motes.append(staff.get_node("Mote%d"%i))
	for mesh:MeshInstance3D in staff.find_children("*","MeshInstance3D"):
		var shader:Shader
		if mesh==halo or mesh in motes: shader=preload("res://shaders/small_magic/staff_glow.gdshader")
		elif mesh==heart or mesh in chips or mesh.name=="Pendant": shader=preload("res://shaders/small_magic/staff_gem.gdshader")
		elif mesh.name=="Runes": shader=preload("res://shaders/small_magic/staff_runes.gdshader")
		else: shader=preload("res://shaders/small_magic/staff_wood.gdshader")
		mesh.material_override=Forms.material(shader)
		if mesh in chips or mesh.name=="Pendant": mesh.set_instance_shader_parameter("small_chip",true)
		meshes.append(mesh)
	for i in 7: motes[i].set_instance_shader_parameter("radius",.006+.004*(i%3))
	pose(0,0)

func recolor(color:Color) -> void:
	for mesh in meshes: mesh.set_instance_shader_parameter("tint",color)

func pose(t:float,charge:float) -> void:
	heart.rotation.y=t*.7
	heart.position.y=.198+sin(t*1.4)*.006
	halo.position=heart.position
	halo.set_instance_shader_parameter("radius",.13*(1.05+.425*charge))
	for i in chips.size():
		var a:=t*(.5+.17*i)+i*2.1
		var r:=.034+.006*i
		chips[i].position=Vector3(.002+cos(a)*r,heart.position.y+(i-1)*.03+sin(a*1.7)*.008,sin(a)*r)
		chips[i].rotation=Vector3(a*1.3,a*.9,.4)
	for i in motes.size():
		var a:=t*(.9+.5*((i*3)%4))+i*1.7
		var r:=.035+.025*((i*7)%5)/4.
		motes[i].position=Vector3(.002+cos(a)*r,.198+sin(a*1.3+i*1.7)*.035+sin((i-3)*.35)*.02,sin(a)*r)
	if is_inside_tree(): charm.quaternion=charm.get_parent_node_3d().global_basis.get_rotation_quaternion().inverse()
	for mesh in meshes:
		mesh.set_instance_shader_parameter("uNow",t)
		mesh.set_instance_shader_parameter("uPower",1.+1.7*charge)
