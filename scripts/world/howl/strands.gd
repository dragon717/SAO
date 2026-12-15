extends RefCounted
## One shared draw per collection of links or droplets. Endpoints are
## authored in metres in the deck frame; both eyes use the same positions.
var field:=MultiMesh.new()
var model:MultiMeshInstance3D
var count:=0

func install(deck:Node3D,label:String,n:int,mat:Material,dots:=false):
	model=MultiMeshInstance3D.new()
	var primitive:PrimitiveMesh
	if dots:
		var sphere:=SphereMesh.new()
		sphere.radius=1.
		sphere.height=2.
		sphere.radial_segments=8
		sphere.rings=4
		primitive=sphere
	else:
		var segment:=CylinderMesh.new()
		segment.top_radius=1.
		segment.bottom_radius=1.
		segment.height=1.
		segment.radial_segments=8
		segment.rings=0
		segment.cap_top=false
		segment.cap_bottom=false
		primitive=segment
	field.transform_format=MultiMesh.TRANSFORM_3D
	field.mesh=primitive
	field.instance_count=n
	field.visible_instance_count=0
	model.name=label
	model.multimesh=field
	model.material_override=mat
	model.layers=32
	model.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	deck.add_child(model)

func start():
	count=0

func line(a:Vector3,b:Vector3,r:float):
	var axis:=b-a
	var l:=axis.length()
	if l<.00003 or r<=.00001 or count>=field.instance_count:return
	var orientation:=Basis(Quaternion(Vector3.UP,axis/l))
	field.set_instance_transform(count,Transform3D(orientation.scaled_local(Vector3(r,l+r*.11,r)),.5*(a+b)))
	count+=1

func dot(at:Vector3,r:float,stretch:=Vector3.ZERO):
	if r<=.00001 or count>=field.instance_count:return
	var ax:=Basis(Quaternion(Vector3.UP,stretch.normalized())) if stretch.length_squared()>.000001 else Basis.IDENTITY
	field.set_instance_transform(count,Transform3D(ax.scaled_local(Vector3(r,r+stretch.length(),r)),at))
	count+=1

func finish():
	field.visible_instance_count=count
	model.visible=count>0

func reset():
	count=0
	finish()

