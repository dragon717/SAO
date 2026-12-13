extends RefCounted
## Shared, low-draw-call drawing primitives. Each section owns batches for a
## single culling region. Colours are per instance, sizes are world metres.
const Art=preload("res://scripts/world/art.gd")
const FONT=preload("res://art/fonts/NotoSansCJKsc-Regular.otf")
var entries:Dictionary={}
var palette:Dictionary={}
var surface:Material

func _init(material:Material=null) -> void:
	surface=material
	if not surface:
		var mat:=ShaderMaterial.new()
		mat.shader=preload("res://shaders/coast/paint.gdshader")
		surface=mat

func _shape(kind:String) -> PrimitiveMesh:
	if kind=="block":
		var b:=BoxMesh.new()
		b.size=Vector3.ONE
		return b
	if kind=="oval" or kind=="bud":
		var ball:=SphereMesh.new()
		ball.radius=.5
		ball.height=1.
		ball.radial_segments=16 if kind=="oval" else 7
		ball.rings=8 if kind=="oval" else 4
		return ball
	if kind=="loop":
		var ring:=TorusMesh.new()
		ring.inner_radius=.39
		ring.outer_radius=.5
		ring.rings=16
		ring.ring_segments=6
		return ring
	var cylinder:=CylinderMesh.new()
	cylinder.height=1.
	cylinder.top_radius=.5 if kind=="rod" else .0 if kind=="cone" else .33
	cylinder.bottom_radius=.50
	cylinder.rings=0
	cylinder.radial_segments=12 if kind=="rod" else 16
	return cylinder

func add(kind:String,p:Vector3,dims:Vector3,c:String,rot:=Basis.IDENTITY) -> void:
	if not entries.has(kind): entries[kind]=[[],[]]
	if not palette.has(c): palette[c]=Color(c).srgb_to_linear()
	entries[kind][0].append(Transform3D(rot.scaled_local(dims),p))
	entries[kind][1].append(palette[c])

func block(p:Vector3,dims:Vector3,c:String,rot:=Basis.IDENTITY) -> void:
	add("block",p,dims,c,rot)

func oval(p:Vector3,dims:Vector3,c:String,rot:=Basis.IDENTITY) -> void:
	add("oval",p,dims,c,rot)

func rod(a:Vector3,b:Vector3,r:float,c:String,kind:="rod") -> void:
	var span:=a.distance_to(b)
	if span<.00001: return
	add(kind,(a+b)*.5,Vector3(2.*r,span,2.*r),c,Basis(Quaternion(Vector3.UP,a.direction_to(b))))

func bar(a:Vector3,b:Vector3,w:float,h:float,c:String) -> void:
	var span:=a.distance_to(b)
	if span>.00001: block((a+b)*.5,Vector3(w,h,span),c,Basis(Quaternion(Vector3.FORWARD,a.direction_to(b))))

func flush(parent:Node3D,shadows:=true) -> Array:
	var out:=[]
	for key:String in entries:
		var batch:=Art.instances(parent,_shape(key),entries[key][0],entries[key][1],surface)
		if not shadows: batch.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		out.append(batch)
	entries.clear()
	return out

static func signboard(parent:Node3D,words:String,at:Vector3,yaw:float,h:float,ink:Color) -> Label3D:
	var letters:=Label3D.new()
	parent.add_child(letters)
	letters.position=at
	letters.rotation.y=yaw
	letters.font=FONT
	letters.text=words
	letters.font_size=72
	letters.pixel_size=h/72.
	letters.outline_size=0
	letters.modulate=ink
	letters.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	letters.shaded=false
	return letters

static func solid(parent:Node3D,at:Vector3,dims:Vector3,basis:=Basis.IDENTITY) -> StaticBody3D:
	var body:=StaticBody3D.new()
	var col:=CollisionShape3D.new()
	var box:=BoxShape3D.new()
	box.size=dims
	col.shape=box
	body.add_child(col)
	parent.add_child(body)
	body.transform=Transform3D(basis,at)
	return body
