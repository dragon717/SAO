extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
## Native scene compiler. Run with a graphical renderer to build reliable MultiMesh bounds.
const BASE := "res://art/world/aincrad/"
const MATS := preload("res://shaders/aincrad_surface.gdshader")
const LAYER_SIZE := 512
var job := "res://build/sky100/game/"
var stone:Texture2DArray
var relief:Texture2DArray
var materials:Dictionary = {}
var layer_names:Dictionary = {}
var unit:Node3D
var binary:FileAccess
var triangles:=0
var actors:=0
var placements:=0
var surfaces:=0
var detail_levels:=0
var failed:=false
var revision:=""

func _initialize() -> void:
	call_deferred("compile_scene")

func require(ok:bool,message:String) -> bool:
	if not ok:
		push_error(message)
		failed=true
	return ok

func pack_maps() -> void:
	var descriptions:Array=JSON.parse_string(FileAccess.get_file_as_string(job+"layers.json"))
	var file:=FileAccess.open(job+"maps.rgba",FileAccess.READ)
	if not require(file!=null,"No channel data"):return
	var d:Array[Image]=[]
	var n:Array[Image]=[]
	for i in descriptions.size():
		layer_names[descriptions[i].key]=i
		for stack:Array[Image] in [d,n]:
			var im:=Image.create_from_data(LAYER_SIZE,LAYER_SIZE,false,Image.FORMAT_RGBA8,file.get_buffer(LAYER_SIZE*LAYER_SIZE*4))
			im.generate_mipmaps()
			stack.append(im)
	if not require(file.get_position()==file.get_length(),"Unexpected array length"):return
	stone=Texture2DArray.new()
	relief=Texture2DArray.new()
	if not require(stone.create_from_images(d)==OK and relief.create_from_images(n)==OK,"Bad texture array"):return
	for entry in [["albedo",stone],["normals",relief]]:
		var path:String=BASE+entry[0]+".res"
		if not require(WriteAsset.compressed(entry[1],path)==OK,"Writing "+path):return
		entry[1].take_over_path(path)
	print("Mapped ",d.size()," PBR layers")

func material(kind:int) -> ShaderMaterial:
	if materials.has(kind):return materials[kind]
	var m:=ShaderMaterial.new()
	m.shader=MATS
	m.set_shader_parameter("stone",stone)
	m.set_shader_parameter("relief",relief)
	m.set_shader_parameter("kind",kind)
	if kind==8:
		m.set_shader_parameter("wicker_index",int(layer_names.get("wicker_basket_01 0",-1)))
		m.set_shader_parameter("orchard_index",int(layer_names.get("food_apple_01 0",-1)))
		m.set_shader_parameter("copper_index",int(layer_names.get("rusty_metal_02",-1)))
		m.set_shader_parameter("bulb_index",int(layer_names.get("yellow_onion 0",-1)))
	m.resource_name="Aincrad surface %d"%kind
	materials[kind]=m
	return m

func stream_mesh(p:Dictionary) -> ArrayMesh:
	var nv:int=p.vertices
	var nt:int=p.triangles
	var buf:=[]
	buf.resize(Mesh.ARRAY_MAX)
	binary.seek(int(p.offset))
	buf[Mesh.ARRAY_VERTEX]=binary.get_buffer(nv*12).to_vector3_array()
	buf[Mesh.ARRAY_NORMAL]=binary.get_buffer(nv*12).to_vector3_array()
	buf[Mesh.ARRAY_TEX_UV]=binary.get_buffer(nv*8).to_vector2_array()
	buf[Mesh.ARRAY_TEX_UV2]=binary.get_buffer(nv*8).to_vector2_array()
	var packed:=binary.get_buffer(nv*4)
	var color:=PackedColorArray()
	color.resize(nv)
	for i in nv:
		var k:=4*i
		color[i]=Color8(packed[k],packed[k+1],packed[k+2],packed[k+3])
	buf[Mesh.ARRAY_COLOR]=color
	buf[Mesh.ARRAY_INDEX]=binary.get_buffer(nt*12).to_int32_array()
	var out:=ArrayMesh.new()
	# Automatic index-only simplifications preserve vertex colours and UV seams.
	# Do not simplify an articulated windmill, small flags or isolated thin rails.
	if nt>1250 and p.tag in ["trees","traveller","undergrowth","outcrop","garden","market","abbey","district","highstreet","tolbana","outerwall","keel","buttress","floorband","plaza","produce","ruin","windmill","labyrinth"]:
		var imported:=ImporterMesh.new()
		imported.add_surface(Mesh.PRIMITIVE_TRIANGLES,buf)
		imported.generate_lods(55.,25.,[])
		detail_levels+=imported.get_surface_lod_count(0)
		out=imported.get_mesh()
	else:out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,buf)
	if not require(out.get_surface_count()==1,"Mesh read failed for "+p.name):return null
	out.resource_name=p.name
	triangles+=nt
	return out

static func v3(v:Array,i:int)->Vector3:
	return Vector3(v[i],v[i+1],v[i+2])

static func pose(v:Array)->Transform3D:
	return Transform3D(Basis(v3(v,0),v3(v,3),v3(v,6)),v3(v,9))

func install(p:Dictionary):
	var mesh:=stream_mesh(p)
	if mesh==null:return
	var tag:String=p.tag
	if tag.begins_with("wood_"):
		unit.set_meta(tag,mesh)
		return
	var kind:=0
	match tag:
		"trees","garden":kind=1 if mesh.resource_name.begins_with("tree_") or mesh.resource_name.begins_with("island_") or mesh.resource_name.begins_with("fir_") or mesh.resource_name.begins_with("shrub_") else 0
		"canopy","undergrowth":kind=1
		"rotor":kind=7
		"produce":kind=8
		"traveller":kind=2
		"crystal":kind=5
	if p.name.begins_with("Woad") or p.name.begins_with("Dark standard") or p.name.begins_with("Gate ·"):kind=3
	if p.name.begins_with("Hemp ·"):kind=4
	var radius:float={"plaza":198.,"trees":232.,"garden":152.,"market":75.,"produce":41.,"abbey":449.,"highstreet":169.,"outskirts":375.,"district":292.,"perimeter":610.,"traveller":90.,"crystal":218.}.get(tag,510.)
	if unit.name=="Tower":
		# The viewer never occupies the exterior model. Its small-scale details have
		# to remain visible from the two observation decks as a single silhouette.
		radius=0.
	elif unit.name=="Prairie":
		radius={"canopy":633.,"undergrowth":62.,"labyrinth":1280.,"trees":389.,"tolbana":631.,"outcrop":471.,"ruin":458.,"windmill":761.,"rotor":761.,"garden":260.}.get(tag,radius)
	var units:={}
	var per_cell:=38. if kind==2 or tag in ["garden","market"] else 86. if tag in ["trees","district"] else 155.
	for a:Array in p.instances:
		var cell:Vector2i=Vector2i(floori(a[9]/per_cell),floori(a[11]/per_cell))
		if not units.has(cell):units[cell]=[]
		units[cell].append(a)
	for group:Array in units.values():
		var node:GeometryInstance3D
		if group.size()==1 and kind!=1 and kind!=2:
			var single:=MeshInstance3D.new()
			single.mesh=mesh
			single.transform=pose(group[0])
			node=single
		else:
			var multi:=MultiMesh.new()
			multi.mesh=mesh
			multi.transform_format=MultiMesh.TRANSFORM_3D
			multi.use_custom_data=true
			multi.instance_count=group.size()
			var bounds:=AABB()
			for i in group.size():
				var t:=pose(group[i])
				multi.set_instance_transform(i,t)
				var a:Array=group[i]
				var extra:=Color(a[12],a[13],a[14],a[15] if a.size()>15 else 0.)
				multi.set_instance_custom_data(i,extra)
				var b:=t*mesh.get_aabb()
				bounds=b if not i else bounds.merge(b)
			multi.custom_aabb=bounds.grow(2.65 if kind==2 else .14)
			var inst:=MultiMeshInstance3D.new()
			inst.multimesh=multi
			if kind==2:actors+=group.size()
			node=inst
		node.material_override=material(kind)
		if tag in ["outskirts","district","market","highstreet","abbey"]:node.lod_bias=.747
		node.name=tag.capitalize().replace(" ","")+"_%04d"%surfaces
		node.visibility_range_end=radius
		node.visibility_range_end_margin=2.4 if radius<100. else 6.
		node.set_meta("role",tag)
		if kind==5:node.extra_cull_margin=.4
		if kind==7:node.extra_cull_margin=3.71
		if tag in ["canopy","undergrowth"]:node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		if unit.name=="Tower":node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		if tag=="outskirts":node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		unit.add_child(node)
		node.owner=unit
		placements+=group.size()*int(p.get("members",1))
		surfaces+=1

func physics(shapes:Array) -> void:
	var buckets:={}
	for record:Array in shapes:
		var at:=v3(record,1)
		var size:=v3(record,4)
		if not require(size.x>0 and size.y>0 and size.z>0,"Solid with zero extent"):return
		var key:=Vector2i(floori(at.x/43.),floori(at.z/43.))
		if not buckets.has(key):
			var body:=StaticBody3D.new()
			body.name="Block_%04d"%buckets.size()
			body.collision_layer=1
			body.collision_mask=0
			unit.add_child(body)
			body.owner=unit
			buckets[key]=body
		var body:StaticBody3D=buckets[key]
		var proxy:=CollisionShape3D.new()
		if record[0]=="cylinder":
			var post:=CylinderShape3D.new()
			post.radius=size.x*.5
			post.height=size.y
			proxy.shape=post
		else:
			var block:=BoxShape3D.new()
			block.size=size
			proxy.shape=block
		proxy.position=at
		proxy.rotation.y=record[7]
		body.add_child(proxy)
		proxy.owner=unit

func bake_occlusion(opaque:Array) -> void:
	if opaque.is_empty():return
	var points:=PackedVector3Array()
	var triangles_idx:=PackedInt32Array()
	for row:Array in opaque:
		var position:=v3(row,0)
		var extent:=v3(row,3)*.5
		var orientation:=Basis(Vector3.UP,row[6])
		var first:=points.size()
		for k in 8:
			var signs:=Vector3(1 if k&1 else -1,1 if k&2 else -1,1 if k&4 else -1)
			points.push_back(position+orientation*(signs*extent))
		for index in [0,1,3,0,3,2,4,7,5,4,6,7,0,4,5,0,5,1,2,3,7,2,7,6,0,2,6,0,6,4,1,5,7,1,7,3]:
			triangles_idx.push_back(first+index)
	var shell:=ArrayOccluder3D.new()
	shell.set_arrays(points,triangles_idx)
	var cutter:=OccluderInstance3D.new()
	cutter.name="Fixed masonry"
	cutter.occluder=shell
	unit.add_child(cutter)
	cutter.owner=unit
	unit.set_meta("occlusion_prisms",opaque.size())
	print("Inner envelopes ",opaque.size()," objects · ",points.size()," vertices")

func compile_scene() -> void:
	if OS.get_environment("AINCRAD_BAKE")!="":job=OS.get_environment("AINCRAD_BAKE").trim_suffix("/")+"/"
	if not require(DisplayServer.get_name()!="headless","Use a graphical renderer to bake"):quit(1);return
	var chapter:="forum"
	var arguments:=OS.get_cmdline_user_args()
	arguments.append_array(OS.get_environment("SAO_SUBJECTS").split(",",false))
	for s in arguments:
		if s in ["forum","prairie","tower"]:chapter=s
	if not require(FileAccess.file_exists(job+chapter+".json"),"Absent geometry plan "+chapter):quit(1);return
	var listing:Dictionary=JSON.parse_string(FileAccess.get_file_as_string(job+chapter+".json"))
	if "--same-maps" in arguments:
		stone=load(BASE+"albedo.res")
		relief=load(BASE+"normals.res")
		var descriptions:Array=JSON.parse_string(FileAccess.get_file_as_string(job+"layers.json"))
		for i in descriptions.size():layer_names[descriptions[i].key]=i
		require(stone!=null and relief!=null and stone.get_layers()==descriptions.size(),"Rebuild texture arrays")
	else:pack_maps()
	if failed:quit(1);return
	unit=Node3D.new()
	unit.name=chapter.capitalize()
	root.add_child(unit)
	binary=FileAccess.open(job+chapter+".meshbin",FileAccess.READ)
	if not require(binary!=null,"No geometry buffers"):quit(1);return
	for p:Dictionary in listing.pieces:
		install(p)
		if failed:break
	physics(listing.shapes)
	bake_occlusion(listing.get("occlusion",[]))
	unit.set_meta("placements",placements)
	unit.set_meta("triangles",triangles)
	unit.set_meta("lod_levels",detail_levels)
	unit.set_meta("travellers",actors)
	unit.set_meta("shapes",listing.shapes.size())
	unit.set_meta("layers",layer_names)
	await process_frame
	var packed:=PackedScene.new()
	var save_folder:=OS.get_environment("AINCRAD_STAGE")
	var dest:=BASE+chapter+".scn" if save_folder.is_empty() else save_folder.path_join(chapter+".scn")
	if not failed and require(packed.pack(unit)==OK,"Packing "+chapter):
		require(WriteAsset.compressed(packed,dest)==OK,"Saving "+dest)
	print("INDEX LOD ",detail_levels)
	print("Aincrad bake ",chapter," / ",surfaces," surfaces / ",placements," placements / ",actors," passers-by / ",listing.shapes.size()," colliders / ",triangles," unique triangles")
	unit.free()
	quit(1 if failed else 0)

