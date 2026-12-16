extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
const Census=preload("res://scripts/world/aincrad/census.gd")
func _initialize():
	var path:=OS.get_environment("AINCRAD_BAKE")
	if path.is_empty():path="res://build/sky100/game"
	var file:=FileAccess.open(path.path_join("woodlots.f32"),FileAccess.READ)
	assert(file and file.get_length()%32==0)
	var data:=Census.new()
	data.roots=file.get_buffer(file.get_length()).to_float32_array()
	data.count=data.roots.size()/8
	var last:=Vector2i(-91,81)
	var start:=0
	for i in data.count:
		var j:=i*8
		var cell:=Vector2i(floori(data.roots[j]/data.cell_width),floori(data.roots[j+2]/data.cell_width))
		if cell!=last:
			if i>0:
				assert(not data.cells.has(last))
				data.cells[last]=Vector2i(start,i-start)
			last=cell
			start=i
	data.cells[last]=Vector2i(start,data.count-start)
	var total:=0
	for row:Vector2i in data.cells.values():total+=row.y
	assert(data.count==total and total>4000)
	var save_folder:=OS.get_environment("AINCRAD_STAGE")
	var dest:="res://art/world/aincrad/woodlots.res" if save_folder.is_empty() else save_folder.path_join("woodlots.res")
	var err:=WriteAsset.compressed(data,dest)
	print("WOODLAND ",total," residents, ",data.cells.size()," cells. Status ",err)
	quit(int(err!=OK))

