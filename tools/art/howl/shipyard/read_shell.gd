extends SceneTree
## Run against the three existing native meshes, offline. Keep the unmodified
## sources for weights, topology comparisons and binding the individual toes.
func _initialize():
	var out:=OS.get_environment("HOME_STAGE")
	assert(not out.is_empty())
	for part in ["near","far","legs"]:
		var mesh=load("res://art/world/howl/"+part+".res")
		var arr=mesh.surface_get_arrays(0)
		var f=FileAccess.open(out.path_join(part+".raw"),FileAccess.WRITE)
		f.store_32(arr[Mesh.ARRAY_VERTEX].size())
		f.store_32(arr[Mesh.ARRAY_INDEX].size())
		for i in [Mesh.ARRAY_VERTEX,Mesh.ARRAY_NORMAL,Mesh.ARRAY_TEX_UV,Mesh.ARRAY_INDEX,Mesh.ARRAY_BONES,Mesh.ARRAY_WEIGHTS]:
			f.store_buffer(arr[i].to_byte_array())
		f.close()
	quit()
