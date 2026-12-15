extends SceneTree
## Import the edited Blender room groups and the matching local collision layout.
func _initialize():
	var path:=OS.get_environment("HOME_STAGE")
	assert(not path.is_empty())
	var data:Dictionary=JSON.parse_string(FileAccess.get_file_as_string(path.path_join("home.json")))
	var file:=FileAccess.open(path.path_join("home.bin"),FileAccess.READ)
	var baked:=FileAccess.open(path.path_join("home.uv"),FileAccess.READ)
	var root_node:=Node3D.new()
	root_node.name="Cabin"
	root_node.set_meta("sockets",data.sockets)
	root_node.set_meta("casements",data.get("casements",[]))
	root_node.set_meta("rails",data.get("rails",[]))
	root_node.set_meta("books",data.get("books",[]))
	root_node.set_meta("lookout",data.get("lookout",[]))
	root_node.set_meta("drinks",data.get("drinks",[]))
	root_node.set_meta("resting_linen",data.get("resting_linen",{}))
	pack_finish(root_node,path,not data.has("casements"))
	var carriage:=Node3D.new()
	carriage.name="Basket"
	var common:Array[Image]=[]
	common.assign(root_node.get_meta("surfaces").slice(0,9))
	carriage.set_meta("surfaces",common)
	if baked:
		var texels:=FileAccess.get_file_as_bytes(path.path_join("incoming.rgba"))
		assert(texels.size()==3072*3072*4)
		var atlas:=Image.create_from_data(3072,3072,false,Image.FORMAT_RGBA8,texels)
		root_node.set_meta("incoming",ImageTexture.create_from_image(atlas))
	for part in data.parts:
		var model:=MeshInstance3D.new()
		model.name=part[0]
		model.position=point(part[1],0)
		var v:=int(part[2])
		var arr:=[]
		arr.resize(Mesh.ARRAY_MAX)
		arr[Mesh.ARRAY_VERTEX]=file.get_buffer(v*12).to_vector3_array()
		arr[Mesh.ARRAY_NORMAL]=file.get_buffer(v*12).to_vector3_array()
		arr[Mesh.ARRAY_TEX_UV]=file.get_buffer(v*8).to_vector2_array()
		var colors:=file.get_buffer(v*16).to_color_array()
		var tags:=file.get_buffer(v*8).to_vector2_array()
		for i in v:colors[i].a=(tags[i].x+.5)/96.
		arr[Mesh.ARRAY_COLOR]=colors
		if baked:
			arr[Mesh.ARRAY_TEX_UV2]=baked.get_buffer(v*8).to_vector2_array()
			arr[Mesh.ARRAY_CUSTOM0]=baked.get_buffer(v*4)
		else:
			var coords:=PackedVector2Array()
			coords.resize(v)
			coords.fill(Vector2(-1.,-1.))
			var light:=PackedByteArray()
			light.resize(v*4)
			for i in v:
				light[4*i]=int(255*tags[i].y)
				light[4*i+1]=110
				light[4*i+2]=48
			arr[Mesh.ARRAY_TEX_UV2]=coords
			arr[Mesh.ARRAY_CUSTOM0]=light
		arr[Mesh.ARRAY_INDEX]=file.get_buffer(int(part[3])*4).to_int32_array()
		model.mesh=ArrayMesh.new()
		model.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arr)
		model.layers=32
		var car_part:=model.name.begins_with("Car")
		var parent:=carriage if car_part else root_node
		if car_part:model.position.x-=10.
		parent.add_child(model)
		model.owner=parent
	save_basket(carriage,path)
	assert(file.get_position()==file.get_length())
	if baked:assert(baked.get_position()==baked.get_length())
	var body:=StaticBody3D.new()
	body.name="Walkable"
	body.collision_layer=32
	body.collision_mask=0
	root_node.add_child(body)
	body.owner=root_node
	for s in data.shapes:
		var col:=CollisionShape3D.new()
		col.shape=BoxShape3D.new()
		col.shape.size=point(s,12)
		col.transform=Transform3D(Basis(point(s,3),point(s,6),point(s,9)),point(s,0))
		body.add_child(col)
		col.owner=root_node
	for rows:Array in data.get("walk_prisms",[]):
		var col:=CollisionShape3D.new()
		var shape:=ConvexPolygonShape3D.new()
		var poly:=PackedVector3Array()
		for sample:Array in rows:poly.append(point(sample,0))
		shape.points=poly
		shape.margin=.001
		col.shape=shape
		col.name="LookoutFloor"
		body.add_child(col)
		col.owner=root_node
	var scene:=PackedScene.new()
	var packed:=scene.pack(root_node)
	assert(packed==OK)
	var result:=ResourceSaver.save(scene,path.path_join("cabin.scn"),ResourceSaver.FLAG_COMPRESS)
	assert(result==OK)
	print("Cabin ",root_node.get_child_count()-1," draw groups and ",body.get_child_count()," colliders")
	root_node.free()
	quit()

func point(a:Array,j:int) -> Vector3:return Vector3(a[j],a[j+1],a[j+2])

func pack_finish(deck:Node3D,path:String,legacy_preview:bool):
	# Store CPU-side data. The exporter also runs with the dummy renderer.
	var maps:Array[Image]=[]
	var names:=["oak","stone","plaster","ash","char","cracks","end","metal","wood"]
	for i in 19:names.append("ornament_"+str(i))
	for name in names:
		var image:=Image.load_from_file(path.path_join(name+".png"))
		image.convert(Image.FORMAT_RGBA8)
		if image.get_width()!=512:image.resize(512,512,Image.INTERPOLATE_CUBIC)
		image.generate_mipmaps()
		maps.append(image)
	deck.set_meta("surfaces",maps)
	if not legacy_preview:return
	for name in ["densityMap","turbulenceMap"]:
		deck.set_meta(name,FileAccess.get_file_as_bytes(path.path_join(name+".bin")))
	var fire_shapes:Array=JSON.parse_string(FileAccess.get_file_as_string(path.path_join("spirit.json")))
	var meshes:Array[ArrayMesh]=[]
	for info in fire_shapes:
		var verts:=PackedVector3Array()
		for i in range(0,info.pos.size(),3):verts.append(point(info.pos,i))
		var index:=PackedInt32Array()
		for i in range(0,info.indices.size(),3):index.append_array(PackedInt32Array([info.indices[i],info.indices[i+2],info.indices[i+1]]))
		var batch:=[]
		batch.resize(Mesh.ARRAY_MAX)
		batch[Mesh.ARRAY_VERTEX]=verts
		batch[Mesh.ARRAY_INDEX]=index
		var mesh:=ArrayMesh.new()
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,batch)
		meshes.append(mesh)
	deck.set_meta("spirit",meshes)

func save_basket(car:Node3D,path:String):
	var basket:=PackedScene.new()
	var err:=basket.pack(car)
	assert(err==OK)
	err=ResourceSaver.save(basket,path.path_join("basket.scn"),ResourceSaver.FLAG_COMPRESS)
	assert(err==OK)
	print("Basket: ",car.get_child_count()," moving groups")
	car.free()
