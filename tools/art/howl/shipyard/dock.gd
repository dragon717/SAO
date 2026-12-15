extends SceneTree
## Pack the occupied shell's wings, lower boiler, deck supports and roof.
## The walkable walls fill the central band between them. Local apertures
## stay clear at eye height without removing the entire vessel.
func _initialize():
	var src:=OS.get_environment("HOME_STAGE")
	assert(not src.is_empty())
	var reader:=FileAccess.open(src.path_join("outer.bin"),FileAccess.READ)
	var list:Array=JSON.parse_string(FileAccess.get_file_as_string(src.path_join("outer.json")))
	var works:=Node3D.new()
	works.name="Shipyard"
	for part in list:
		var title:String=part[0]
		var v:=int(part[2])
		var a:=[]
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX]=reader.get_buffer(v*12).to_vector3_array()
		a[Mesh.ARRAY_NORMAL]=reader.get_buffer(v*12).to_vector3_array()
		if part[4]:a[Mesh.ARRAY_TEX_UV]=reader.get_buffer(v*8).to_vector2_array()
		if part[4]==1:
			a[Mesh.ARRAY_BONES]=reader.get_buffer(v*16).to_int32_array()
			a[Mesh.ARRAY_WEIGHTS]=reader.get_buffer(v*16).to_float32_array()
		elif part[4]==0:a[Mesh.ARRAY_COLOR]=reader.get_buffer(v*16).to_color_array()
		a[Mesh.ARRAY_INDEX]=reader.get_buffer(int(part[3])*4).to_int32_array()
		assert(v>0)
		var mesh:=ArrayMesh.new()
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,a)
		if part[4]==1:
			save(mesh,src.path_join(title.to_lower()+".res"))
			if title=="Cowling":
				var skin:PackedInt32Array=a[Mesh.ARRAY_BONES]
				var strength:PackedFloat32Array=a[Mesh.ARRAY_WEIGHTS]
				var indices:PackedInt32Array=a[Mesh.ARRAY_INDEX]
				var pos:PackedVector3Array=a[Mesh.ARRAY_VERTEX]
				var wings:=PackedInt32Array()
				var tags:=PackedByteArray()
				tags.resize(v)
				for i in v:
					for j in 4:
						var n:=i*4+j
						if skin[n] in [1,2,3,4] and strength[n]>.008:tags[i]=1
				for i in range(0,indices.size(),3):
					var center:Vector3=(pos[indices[i]]+pos[indices[i+1]]+pos[indices[i+2]])/3.
					var structure:=center.y< -3.231 or center.y>3.778
					var brace:=center.x< -2.839 and (center.y< -2.74 or (absf(center.z)>2.781 and center.y<.278))
					if structure or brace or tags[indices[i]] or tags[indices[i+1]] or tags[indices[i+2]]:
						wings.append(indices[i])
						wings.append(indices[i+1])
						wings.append(indices[i+2])
				var compact:=ArrayMesh.new()
				a[Mesh.ARRAY_INDEX]=wings
				var builder:=SurfaceTool.new()
				builder.create_from_arrays(a)
				builder.deindex()
				builder.index()
				builder.commit(compact)
				print("Occupied shell triangles ",wings.size()/3)
				save(compact,src.path_join("wing.res"))
		else:
			var obj:=MeshInstance3D.new()
			obj.name=title
			obj.mesh=mesh
			obj.position=Vector3(part[1][0],part[1][1],part[1][2])
			works.add_child(obj)
			obj.owner=works
	assert(reader.get_position()==reader.get_length())
	var result:=PackedScene.new()
	var error:=result.pack(works)
	assert(error==OK)
	save(result,src.path_join("works.scn"))
	print(works.get_child_count()," groups")
	works.free()
	quit()
func save(res:Resource,path:String):
	var code:=ResourceSaver.save(res,path,ResourceSaver.FLAG_COMPRESS)
	assert(code==OK)
