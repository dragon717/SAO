extends SceneTree
## Convert decoded arrays to native meshes, retaining every triangle and all four weights.
func _initialize():
	var staging:=OS.get_environment("HOWL_STAGING")
	assert(not staging.is_empty())
	for part:String in ["near","far","legs","wheel"]:
		var f:=FileAccess.open(staging.path_join(part+".bin"),FileAccess.READ)
		var v:=f.get_32()
		var n:=f.get_32()
		var a:=[]
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX]=f.get_buffer(v*12).to_vector3_array()
		a[Mesh.ARRAY_NORMAL]=f.get_buffer(v*12).to_vector3_array()
		if part=="wheel":a[Mesh.ARRAY_COLOR]=f.get_buffer(v*16).to_color_array()
		else:a[Mesh.ARRAY_TEX_UV]=f.get_buffer(v*8).to_vector2_array()
		a[Mesh.ARRAY_INDEX]=f.get_buffer(n*4).to_int32_array()
		if part!="wheel":
			a[Mesh.ARRAY_BONES]=f.get_buffer(v*16).to_int32_array()
			a[Mesh.ARRAY_WEIGHTS]=f.get_buffer(v*16).to_float32_array()
		assert(f.get_position()==f.get_length())
		var mesh:=ArrayMesh.new()
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,a)
		assert(mesh.surface_get_array_index_len(0)==n)
		var err:=ResourceSaver.save(mesh,"res://art/world/howl/"+part+".res",ResourceSaver.FLAG_COMPRESS)
		assert(err==OK)
	quit()
