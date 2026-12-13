extends SceneTree
## Snapshot generated scenery in the real renderer. This bridge handles
## authored solids separately from GPU instances and live simulation state.
const Land=preload("res://scripts/world/landscape.gd")
const Coast=preload("res://scripts/world/coast/coast.gd")
const Arena=preload("res://scripts/world/sky_arena.gd")
const Structure=preload("res://scripts/world/structures.gd")
const Visitors=preload("res://scripts/world/visitors.gd")
var out:=OS.get_environment("SAO_SHOTS")
var dst:FileAccess
var shapes:=[]
var geometry:={}
var invalid:=0

func _initialize() -> void: call_deferred("run")
func xyz(p:Vector3) -> Array:return [p.x,p.y,p.z]
func pose(f:Transform3D) -> Array:return xyz(f.origin)+xyz(f.basis.x)+xyz(f.basis.y)+xyz(f.basis.z)

func write_buffer(bytes:PackedByteArray) -> Array:
	var begin:=dst.get_position()
	dst.store_buffer(bytes)
	return [begin,bytes.size()]

func surface(mesh:Mesh,idx:int) -> int:
	var key:=[mesh,idx]
	if geometry.has(key):return geometry[key]
	var data:=mesh.surface_get_arrays(idx)
	var points:PackedVector3Array=data[Mesh.ARRAY_VERTEX]
	var faces:PackedInt32Array
	if data[Mesh.ARRAY_INDEX]!=null:faces=data[Mesh.ARRAY_INDEX]
	else:
		faces.resize(points.size())
		for i in points.size():faces[i]=i
	var uv:PackedVector2Array
	var pigment:=PackedColorArray()
	if data[Mesh.ARRAY_TEX_UV]!=null:uv=data[Mesh.ARRAY_TEX_UV]
	if data[Mesh.ARRAY_COLOR]!=null:pigment=data[Mesh.ARRAY_COLOR]
	var gid:=shapes.size()
	shapes.append({"xyz":write_buffer(points.to_byte_array()),"faces":write_buffer(faces.to_byte_array()),
		"uv":write_buffer(uv.to_byte_array()),"tint":write_buffer(pigment.to_byte_array())})
	geometry[key]=gid
	return gid

func copy_placements(node:MultiMeshInstance3D,frame:Transform3D) -> Array:
	var source:=node.multimesh
	var count:=source.instance_count
	var values:=PackedFloat32Array()
	values.resize(count*16)
	var live:=false
	for i in count:
		var m:=frame*source.get_instance_transform(i)
		var c:=source.get_instance_color(i) if source.use_colors else Color.WHITE
		if not m.origin.is_zero_approx():live=true
		var j:=16*i
		for col in 4:
			var axis:=m.origin if col==0 else m.basis[col-1]
			values[j+3*col]=axis.x
			values[j+3*col+1]=axis.y
			values[j+3*col+2]=axis.z
		values[j+12]=c.r
		values[j+13]=c.g
		values[j+14]=c.b
		values[j+15]=c.a
	if count>100 and not live:
		printerr("empty instance buffer for ",node.name)
		invalid+=1
	return write_buffer(values.to_byte_array())

func scenery(land:Node3D,place:String) -> Array:
	var layers:=[]
	var frame:=land.global_transform.affine_inverse()
	for node:GeometryInstance3D in land.find_children("*","GeometryInstance3D",true,false):
		if not node.is_visible_in_tree() or node is Label3D:continue
		var mesh:Mesh
		var rig:Node=node.get_parent()
		var skip:=false
		while rig!=land:
			if rig is Skeleton3D:skip=true
			rig=rig.get_parent()
		if skip:continue
		var row:=[]
		var f:=frame*node.global_transform
		if node is MultiMeshInstance3D:
			if not node.multimesh or node.multimesh.instance_count==0:continue
			mesh=node.multimesh.mesh
			row=copy_placements(node,f)
		elif node is MeshInstance3D:mesh=node.mesh
		else:continue
		if not mesh:continue
		for i in mesh.get_surface_count():
			var mat:=node.material_override
			if not mat: mat=mesh.surface_get_material(i)
			var c:=Color.WHITE
			var shader:="plain"
			if mat is StandardMaterial3D:c=mat.albedo_color
			if mat is ShaderMaterial and mat.shader:
				shader=mat.shader.resource_path.get_file().get_basename()
				if shader=="canopy":shader="spruce" if mat.get_shader_parameter("fir") else "elm"
				if shader=="grass" and mat.get_shader_parameter("petals"):shader="blossom"
			if shader in ["kelp","shoal"]:continue
			var group:="train" if place=="coast" and land.get("train").is_ancestor_of(node) else place
			layers.append({"mesh":surface(mesh,i),"transform":pose(f),"shade":shader,"ink":c.to_html(false),
				"data":row,"group":group,"name":land.get_path_to(node).get_concatenated_names()})
	return layers

func run() -> void:
	if DisplayServer.get_name()=="headless" or out.is_empty():
		printerr("Survey requires a graphics driver and a destination")
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(out)
	dst=FileAccess.open(out.path_join("geometry.bin"),FileAccess.WRITE)
	var plan:={"parts":{},"surroundings":{},"actor":[],"layout":JSON.parse_string(FileAccess.get_file_as_string("res://art/world/meadow-layout.json"))}
	for place:String in ["meadow","arena","room","coast"]:
		var buildings:=Structure.new()
		root.add_child(buildings)
		buildings.build(place)
		var library:=buildings.stone+[buildings.wood,buildings.trim,buildings.plaster,buildings.tile,buildings.glass,buildings.gold,buildings.blue]
		var palette:=[]
		for mat in library:
			var tint:Color=mat.get_shader_parameter("base") if mat is ShaderMaterial else mat.albedo_color
			palette.append(tint.to_html(false))
		var pieces:=[]
		for i in buildings.pieces.size():
			var index:=library.find(buildings.materials[i])
			var model:=buildings.pieces[i].get_child(1) as MeshInstance3D
			pieces.append([buildings.groups[i],index]+pose(buildings.homes[i])+xyz(buildings.dimensions[i])+xyz(model.scale))
		plan.parts[place]={"blocks":pieces,"palette":palette}
		if place!="room":
			var land=Land.new() if place=="meadow" else (Arena.new() if place=="arena" else Coast.new())
			root.add_child(land)
			land.generate()
			# One real frame is required to populate Metal's MultiMesh buffer.
			await RenderingServer.frame_post_draw
			plan.surroundings[place]=scenery(land,place)
			if place=="arena":
				plan.actor.append([place,"hero"]+pose(land.keeper.transform))
			land.free()
		buildings.free()
		print(place," blocks ",pieces.size()," scenery records ",plan.surroundings.get(place,[]).size())
	var visitors:=Visitors.new()
	root.add_child(visitors)
	for i in visitors.actors.size():
		var key:String=["forest","mask","turnip","broom"][i]
		plan.actor.append(["meadow",key]+pose(visitors.actors[i].transform))
	visitors.free()
	plan.actor.append(["meadow","hero"]+pose(Transform3D(Basis(Vector3.UP,-PI*.5),Vector3(11.68828,.00706,10.22))))
	plan["shapes"]=shapes
	dst.close()
	var writer:=FileAccess.open(out.path_join("scene.json"),FileAccess.WRITE)
	writer.store_string(JSON.stringify(plan,"",true,true))
	writer.close()
	print("Set survey finished, ",invalid," errors")
	quit(int(invalid>0))
