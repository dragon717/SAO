extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
## One triangle list per tile drives both rendering and collision. The valley fills the centre cutout.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const PATH:="res://art/world/aincrad/"
const TILE:=32
var root_floor:=Node3D.new()
var ground:=ShaderMaterial.new()
var triangle_count:=0
var tiles:=0

func _initialize() -> void:
	call_deferred("bake")

func vertex(i:int,j:int) -> Vector3:
	var p:=Geo.MIN_CORNER+Vector2(i,j)*Geo.STEP
	return Vector3(p.x,Geo.RASTER.get_pixel(i,j).r,p.y)

func tile(i:int,j:int) -> void:
	var c:=Geo.MIN_CORNER+Geo.STEP*(Vector2(i,j)+Vector2.ONE*(TILE*.5))
	if c.distance_to(Geo.CENTRE)>Geo.RADIUS+TILE*Geo.STEP*.75:return
	var points:=PackedVector3Array()
	var normals:=PackedVector3Array()
	var idx:=PackedInt32Array()
	for r in TILE+1:
		for k in TILE+1:
			var pc:=vertex(i+k,j+r)
			points.append(pc)
			var dx:=vertex(mini(Geo.LIMIT,i+k+1),j+r).y-vertex(maxi(0,i+k-1),j+r).y
			var dz:=vertex(i+k,mini(Geo.LIMIT,j+r+1)).y-vertex(i+k,maxi(0,j+r-1)).y
			normals.append(Vector3(-dx,Geo.STEP*2.,-dz).normalized())
			if r==0 or k==0:continue
			var p:=Vector2(pc.x,pc.z)-Vector2.ONE*(Geo.STEP*.5)
			if Geo.FIELD.has_point(p):continue
			if p.distance_to(Geo.CENTRE)>Geo.RADIUS and not (absf(p.x)<528 and p.y<552. and p.y>450.):continue
			var a:=r*(TILE+1)+k
			var b:=a-TILE-2
			idx.append_array(PackedInt32Array([b,b+1,a-1,b+1,a,a-1]))
	if idx.is_empty():return
	var arr:=[]
	arr.resize(Mesh.ARRAY_MAX)
	arr[Mesh.ARRAY_VERTEX]=points
	arr[Mesh.ARRAY_NORMAL]=normals
	arr[Mesh.ARRAY_INDEX]=idx
	var mesh:=ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arr)
	var layer:=MeshInstance3D.new()
	layer.name="Grade_%03d_%03d"%[i,j]
	layer.mesh=mesh
	layer.material_override=ground
	layer.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	layer.visibility_range_end=2000.
	layer.visibility_range_end_margin=90.
	root_floor.add_child(layer)
	layer.owner=root_floor
	var body:=StaticBody3D.new()
	body.collision_mask=0
	layer.add_child(body)
	body.owner=root_floor
	var physical:=CollisionShape3D.new()
	physical.shape=mesh.create_trimesh_shape()
	body.add_child(physical)
	physical.owner=root_floor
	tiles+=1
	triangle_count+=idx.size()/3

func water_mesh() -> void:
	# Triangles match the bed, including the diagonal in every cell. The opaque
	# terrain itself cuts the shoreline and islets into this thin reflective layer.
	var basin:=Geo.WET_AREA
	var cols:=roundi(basin.size.x/Geo.STEP)+1
	var rows:=roundi(basin.size.y/Geo.STEP)+1
	var xyz:=PackedVector3Array()
	var uv:=PackedVector2Array()
	var normals:=PackedVector3Array()
	var indices:=PackedInt32Array()
	for y in rows:
		for x in cols:
			var p:=basin.position+Vector2(x,y)*Geo.STEP
			xyz.append(Vector3(p.x,Geo.WATER,p.y))
			uv.append(Vector2(Geo.WATER-Geo.at(p.x,p.y),0.))
			normals.append(Vector3.UP)
			if not x or not y:continue
			var d:=y*cols+x
			var a:=d-cols-1
			var b:=a+1
			var c:=d-1
			if maxf(uv[a].x,maxf(uv[b].x,uv[c].x))>.0:indices.append_array(PackedInt32Array([a,b,c]))
			if maxf(uv[d].x,maxf(uv[b].x,uv[c].x))>.0:indices.append_array(PackedInt32Array([b,d,c]))
	var data:=[]
	data.resize(Mesh.ARRAY_MAX)
	data[Mesh.ARRAY_VERTEX]=xyz
	data[Mesh.ARRAY_NORMAL]=normals
	data[Mesh.ARRAY_TEX_UV]=uv
	data[Mesh.ARRAY_INDEX]=indices
	var plane:=ArrayMesh.new()
	plane.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,data)
	var shader:=ShaderMaterial.new()
	shader.shader=preload("res://shaders/aincrad_water.gdshader")
	var lake:=MeshInstance3D.new()
	lake.name="Lake"
	lake.mesh=plane
	lake.material_override=shader
	lake.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	root_floor.add_child(lake)
	lake.owner=root_floor
	root_floor.set_meta("water_triangles",indices.size()/3)

func bake() -> void:
	root.add_child(root_floor)
	root_floor.name="SouthernDisc"
	water_mesh()
	ground.shader=preload("res://shaders/aincrad_floor.gdshader")
	ground.set_shader_parameter("stone",load(PATH+"albedo.res"))
	ground.set_shader_parameter("relief",load(PATH+"normals.res"))
	var catalog:Array=JSON.parse_string(FileAccess.get_file_as_string("res://build/sky100/game/layers.json"))
	var names:={"cobblestone_floor_08":"cobble","grass_ground":"grass","stony_dirt_path":"track","mossy_rock":"rock","aerial_grass_rock":"aerial"}
	for k in catalog.size():
		var key:String=catalog[k].key
		if names.has(key):ground.set_shader_parameter(names[key],k)
	for z in range(0,Geo.LIMIT,TILE):
		for x in range(0,Geo.LIMIT,TILE):
			tile(x,z)
	root_floor.set_meta("triangles",triangle_count)
	root_floor.set_meta("tiles",tiles)
	var pack:=PackedScene.new()
	var error:=pack.pack(root_floor)
	if error==OK:error=WriteAsset.compressed(pack,PATH+"disc.scn")
	print("Floor bake ",error," / ",tiles," tiles / ",triangle_count," triangles")
	root_floor.free()
	quit(int(error!=OK))

