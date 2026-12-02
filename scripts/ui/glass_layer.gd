extends ColorRect

const DESIGN:=Vector2(1280,720)
const LIMIT:=32
var panes:=PackedVector4Array()
var styles:=PackedVector4Array()
var desktop:=ShaderMaterial.new()
var spatial:=ShaderMaterial.new()
var passthrough:=ShaderMaterial.new()
var backing:MeshInstance3D
var previous:ShaderMaterial
var previous_panes:=PackedVector4Array()
var previous_styles:=PackedVector4Array()
var variant:=0
var last_variant:=-1
var last_point:=Vector2(-10000,-10000)

func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	z_index=-1
	desktop.shader=preload("res://shaders/liquid_canvas.gdshader")
	spatial.shader=preload("res://shaders/liquid_spatial.gdshader")
	passthrough.shader=preload("res://shaders/liquid_passthrough.gdshader")
	spatial.render_priority=90
	passthrough.render_priority=90
	material=desktop

func attach_spatial(mesh:MeshInstance3D) -> void:
	backing=mesh
	material=null
	visible=false
	previous=null

func begin_layout() -> void:
	panes.clear()
	styles.clear()

func pane(rect:Rect2,radius:float,accent:=false,focused:=false) -> void:
	if panes.size()>=LIMIT: return
	var c:=rect.get_center()
	panes.append(Vector4(c.x,c.y,rect.size.x*.5,rect.size.y*.5))
	styles.append(Vector4(minf(radius,minf(rect.size.x,rect.size.y)*.5),float(accent),float(focused),0))

func present(offset:Vector2,fit:float,point:Vector2,cheap:bool) -> void:
	var selected:=desktop
	if is_instance_valid(backing):
		selected=passthrough if cheap else spatial
		backing.visible=not panes.is_empty()
		backing.material_override=selected
	else:
		position=offset
		size=DESIGN*fit
		visible=not panes.is_empty()
	if selected!=previous or panes!=previous_panes or styles!=previous_styles:
		previous_panes=panes.duplicate()
		previous_styles=styles.duplicate()
		var count:=panes.size()
		var boxes:=panes.duplicate()
		var parameters:=styles.duplicate()
		boxes.resize(LIMIT)
		parameters.resize(LIMIT)
		selected.set_shader_parameter("pane_count",count)
		selected.set_shader_parameter("pane_bounds",boxes)
		selected.set_shader_parameter("pane_style",parameters)
	if selected!=previous or variant!=last_variant:
		selected.set_shader_parameter("glass_variant",variant)
		last_variant=variant
	if selected!=previous or point!=last_point:
		selected.set_shader_parameter("focus_point",point)
		last_point=point
	previous=selected
