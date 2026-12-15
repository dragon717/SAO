extends SceneTree
## Offline extraction from the editable cabin. Four real landings/insets
## on the scanned casting bear the brackets. Only exterior parts are saved.
const Link=preload("res://scripts/world/howl/room_link.gd")
const Art=preload("res://scripts/world/art.gd")
const parts:=[
	"MoveSun","Awning","TerraceGeraniums0","TerraceGeraniums1","TerraceGeraniums2","AwningCord",
	"MoveWash1","Terrace","TerraceFront","MoveWash0","Fasteners","TerraceTea","MoveCard","MovePot","MoveTeaLevel",
	"MoveCake0","MoveCake0B","MoveCake1","MoveCake1B","MoveCup","MoveRoseTea","MoveRoseTeaFill",
	"OuterRails","MoveBalustrade","MoveCrank","MoveBoarding","MoveSunRail","MoveExtensionShade","SharedDessert",
	"MoveSash6L","MoveSash6R","MoveSash7L","MoveSash7R"]
var cast:TriangleMesh
var joins:=[]
var material:=Art.material(Color("#564032"),.32)
var inlay:=Art.material(Color("#bc8748"),.47)
var iron:=Art.material(Color("#394243"),.3)
var stage:=Node3D.new()
var mounts:=Node3D.new()

func brace(at:Vector3,inward:Vector3,height:float):
	var from:=at-Vector3.UP*height
	var hit:=cast.intersect_segment(from,from+inward*2.9)
	assert(not hit.is_empty(),"No support on the original shell at "+str(from))
	var end:Vector3=hit.position+inward*.042
	var top:Vector3=end+Vector3.UP*height
	Art.rod(mounts,at,top,.053,.061,material,10)
	Art.rod(mounts,top,end,.05,.051,iron,10)
	Art.rod(mounts,at,end,.038,.056,iron,9)
	Art.rod(mounts,end-inward*.071,end,.095,.106,inlay,15)
	Art.rod(mounts,at,at+inward*.144,.061,.061,inlay,11)
	var knee:=at.lerp(end,.47)
	Art.rod(mounts,knee,knee+Vector3.UP*height*.48,.022,.022,inlay,9)
	joins.append([at,hit.position,top])
	print("Bracket ",at," foot ",hit.position)

func shell_part(src:MeshInstance3D,cap:Node3D):
	var node:=MeshInstance3D.new()
	node.name=src.name
	node.transform=src.transform
	var a:=src.mesh.surface_get_arrays(0)
	if src.name=="NorthLanding":
		# Just the sculpted arch moulding and the two jambs. No wall
		# or white plaster from the interior ever appears on the hull.
		var triangles:PackedInt32Array=a[Mesh.ARRAY_INDEX]
		var out:=PackedInt32Array()
		for j in range(0,triangles.size(),3):
			var center:Vector3=(a[0][triangles[j]]+a[0][triangles[j+1]]+a[0][triangles[j+2]])/3.
			var tag:=floori(a[Mesh.ARRAY_COLOR][triangles[j]].a*96.)
			if tag not in [1,3] or center.z> -5.184 or absf(center.x-4.125)>.851 or center.y>6.334:continue
			for n in 3:out.append(triangles[j+n])
		a[Mesh.ARRAY_INDEX]=out
	if src.name=="TerraceGeraniums1":node.position.z+=1.356
	if src.name=="MoveExtensionShade" or src.name=="MoveTeaLevel":node.hide()
	a[Mesh.ARRAY_TEX_UV2]=null
	a[Mesh.ARRAY_CUSTOM0]=null
	node.mesh=ArrayMesh.new()
	node.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,a)
	cap.add_child(node)
	node.owner=stage

func _initialize():
	var dest:=OS.get_environment("HOME_STAGE")
	assert(not dest.is_empty())
	stage.name="AnchoredGalleries"
	var cabin:Node3D=load("res://art/world/howl/cabin.scn").instantiate()
	var marks:Array=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/howl/anchors.json")).windows
	var links:=Link.architectural(cabin.get_meta("casements"),marks)
	var entries:=[]
	for l in links:
		var axis:Vector3=l.b.origin
		entries.append({"name":l.key,"center":[axis.x,axis.y,axis.z],"yaw":l.b.basis.get_euler().y,"size":[l.mouth.x*l.metric,l.mouth.y*l.metric],"arch":l.arch*l.metric,"depth":l.depth})
		if l.id>=6:continue
		var fixed:=Node3D.new()
		fixed.name=l.key
		fixed.transform=l.proxy
		stage.add_child(fixed)
		fixed.owner=stage
		for side in ["L","R"]:shell_part(cabin.get_node("MoveSash%d%s"%[l.id,side]),fixed)
	var file:=FileAccess.open(dest.path_join("apertures.json"),FileAccess.WRITE)
	file.store_string(JSON.stringify(entries,"  ",true,true))
	file.close()
	cast=load("res://art/world/howl/cowling.res").generate_triangle_mesh()
	stage.add_child(mounts)
	mounts.name="Brackets"
	mounts.owner=stage
	for zone in [Link.NORTH,Link.TERRACE]:
		var region:=Node3D.new()
		var nord:bool=zone==Link.NORTH
		region.name="North" if nord else "Aft"
		stage.add_child(region)
		region.owner=stage
		region.transform=Link.porch_map(zone,marks)
		for key in (["NorthLanding","MoveLookout","NorthLookout"] if nord else parts):
			shell_part(cabin.get_node(key),region)
		if nord:
			for s in [-.905,.905]:
				brace(region.transform*Vector3(4.125+s,3.339,-6.756),Vector3.FORWARD,.524)
		else:
			for z in [-3.963,-2.53,.452,2.331,3.491]:
				brace(region.transform*Vector3(-8.265,3.333,z),Vector3.RIGHT,.277)
	for unit in mounts.get_children():unit.owner=stage
	stage.set_meta("joins",joins)
	stage.set_meta("casements",cabin.get_meta("casements"))
	var packed:=PackedScene.new()
	assert(packed.pack(stage)==OK)
	assert(ResourceSaver.save(packed,dest.path_join("porches.scn"),ResourceSaver.FLAG_COMPRESS)==OK)
	cabin.free()
	stage.free()
	quit()
