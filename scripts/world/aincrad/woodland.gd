extends Node3D
## A regional point census, shared with Blender. Choose tree geometry by range.
## No per-tree Node3D is created. Only nearby stems take part in collision.
const DATA=preload("res://art/world/aincrad/woodlots.res")
const NAMES:=["island_tree_01","tree_small_02","fir_sapling_medium"]
const STEP:=9.
const NEAR_RADIUS:=24.
var groups:Array[MultiMesh]=[]
var cylinders:Array[CollisionShape3D]=[]
var trunks:=StaticBody3D.new()
var eye_cell:=Vector2i(123456,123456)
var active_count:=0
var solid_count:=0
var low:=false
var ready_to_stream:=false
var last_build_usec:=0
var heights:=[]
var near_distance:=47.
var middle_distance:=142.
var distance_limit:=564.

func create(country:Node3D,lightweight:bool) -> void:
	name="Woodland"
	low=lightweight
	if low:
		near_distance=29.
		middle_distance=89.
		distance_limit=391.
	var samples:={}
	var mat:ShaderMaterial
	for node:Node in country.get_children():
		if node.get_meta("role","")!="trees":continue
		var model:Mesh=node.multimesh.mesh if node is MultiMeshInstance3D else node.mesh
		for i in 3:
			if model.resource_name.begins_with(NAMES[i]+" "):
				samples[i]=model
				mat=node.material_override
	assert(samples.size()==3 and mat!=null,"Missing native tree profiles")
	for kind in 3:
		var full:Mesh=samples[kind]
		heights.append(full.get_aabb().size.y)
		for detail in 3:
			var asset:Mesh=full if detail==0 else country.get_meta("wood_%d_%d"%[kind,detail-1])
			var instances:=MultiMesh.new()
			instances.transform_format=MultiMesh.TRANSFORM_3D
			instances.use_custom_data=true
			instances.mesh=asset
			var draws:=MultiMeshInstance3D.new()
			draws.name="Grove%d_%d"%[kind,detail]
			draws.multimesh=instances
			draws.material_override=mat
			draws.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_ON if detail==0 else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			draws.layers|=1<<19
			draws.set_meta("role","forest")
			groups.append(instances)
			add_child(draws)
	add_child(trunks)
	trunks.name="TrunkCollisions"
	trunks.collision_layer=1
	trunks.collision_mask=0
	ready_to_stream=true

func allocate(index:int,location:Vector3,height:float,girth:float):
	var shape:CollisionShape3D
	if index==cylinders.size():
		shape=CollisionShape3D.new()
		shape.shape=CylinderShape3D.new()
		trunks.add_child(shape)
		cylinders.append(shape)
	else:shape=cylinders[index]
	var cylinder:=shape.shape as CylinderShape3D
	cylinder.radius=clampf(.0273*girth,.107,.493)
	cylinder.height=height*.672
	shape.global_position=location+Vector3.UP*height*.321
	shape.disabled=false

func refresh(position_m:Vector3,draw:bool) -> void:
	if not ready_to_stream:return
	if not draw:
		visible=false
		trunks.collision_layer=0
		return
	trunks.collision_layer=1
	visible=true
	var eye:=Vector2(position_m.x,position_m.z)
	var q:=Vector2i((eye/STEP).floor())
	if q==eye_cell:return
	var time:=Time.get_ticks_usec()
	eye_cell=q
	var box:=Vector2i((eye/DATA.cell_width).floor())
	var reach:=ceili(distance_limit/DATA.cell_width)
	var outer_sq:=distance_limit*distance_limit
	var mid_sq:=middle_distance*middle_distance
	var near_sq:=near_distance*near_distance
	var sets:Array[PackedInt32Array]=[]
	for i in 9:sets.append(PackedInt32Array())
	var census:PackedFloat32Array=DATA.roots
	var count:=0
	active_count=0
	for dx in range(-reach,reach+1):
		for dz in range(-reach,reach+1):
			var cell:=box+Vector2i(dx,dz)
			if not DATA.cells.has(cell):continue
			var interval:Vector2i=DATA.cells[cell]
			var base:=interval.x*8
			for j in range(base,base+interval.y*8,8):
				var x:=census[j]-eye.x
				var z:=census[j+2]-eye.y
				var d:=x*x+z*z
				if d>outer_sq:continue
				var kind:=int(census[j+5])
				var detail:=0 if d<near_sq else 1 if d<mid_sq else 2
				sets[3*kind+detail].append(j)
				active_count+=1
				if d<NEAR_RADIUS*NEAR_RADIUS:
					allocate(count,Vector3(census[j],census[j+1],census[j+2]),census[j+3],census[j+3]*census[j+6])
					count+=1
	for i in range(count,solid_count):cylinders[i].disabled=true
	solid_count=count
	for slot in 9:
		var bucket:=groups[slot]
		var refs:=sets[slot]
		if refs.is_empty():
			bucket.visible_instance_count=0
			continue
		if bucket.instance_count<refs.size():
			bucket.instance_count=maxi(12,ceili(refs.size()*1.27))
		var scale_factor:float=1./float(heights[slot/3]) if slot%3==0 else 1.
		for i in refs.size():
			var k:=refs[i]
			var h:=census[k+3]*scale_factor
			var w:=h*census[k+6]
			var tone:=census[k+7]
			var point:=Vector3(census[k],census[k+1],census[k+2])
			var orientation:=Basis(Vector3.UP,census[k+4])*Basis.from_scale(Vector3(w,h,w))
			bucket.set_instance_transform(i,Transform3D(orientation,point))
			bucket.set_instance_custom_data(i,Color(tone,tone+.067,tone*.837,1.))
		var radius:=near_distance if slot%3==0 else middle_distance if slot%3==1 else distance_limit
		radius+=19.
		bucket.custom_aabb=AABB(Vector3(eye.x-radius,-3.,eye.y-radius),Vector3(2.*radius,94.,2.*radius))
		bucket.visible_instance_count=refs.size()
	last_build_usec=Time.get_ticks_usec()-time

