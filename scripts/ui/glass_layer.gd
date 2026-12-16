extends ColorRect

const DESIGN:=Vector2(1280,720)
const LIMIT:=32
var panes:=PackedVector4Array()
var styles:=PackedVector4Array()
const FocusLens=preload("res://scripts/ui/focus_lens.gd")
var lenses:Array[FocusLens]=[]
var desktop:=ShaderMaterial.new()
var spatial:=ShaderMaterial.new()
var passthrough:=ShaderMaterial.new()
var backing:MeshInstance3D
var previous:ShaderMaterial
var previous_panes:=PackedVector4Array()
var previous_styles:=PackedVector4Array()
var thickness:=.78
var smoked:=false
var last_smoked:=false
var last_ink:=false
const SWITCH_LIMIT:=10
var switches:=PackedVector4Array()
var prior_switches:=PackedVector4Array()
var travel:Dictionary={}
var targets:Dictionary={}
var grips:=PackedVector4Array()
var previous_grips:=PackedVector4Array()
var offset:=Vector2.ZERO
var flow:=0.
var flow_box:=Vector4.ZERO
var last_flow_box:=Vector4.ZERO
var letters:=PackedVector4Array()
var prior_letters:=PackedVector4Array()
var last_thickness:=-1.
var last_flow:=-1.
var last_point:=Vector2(-10000,-10000)
var rail_force:=Vector4.ZERO
var rail_wave:=Vector4.ZERO
var rail_wave_center:=Vector2.ZERO
var last_rail_force:=Vector4.ZERO
var last_rail_wave:=Vector4.ZERO
var last_rail_wave_center:=Vector2.ZERO
var drift:=Vector2.ZERO
var velocity:=Vector2.ZERO

func displace(delta:Vector2) -> void:
	velocity=(velocity-delta*7.).limit_length(85.)

func _process(dt:float) -> void:
	for id in targets:
		if travel[id]==targets[id]:continue
		travel[id]=move_toward(travel[id],targets[id],dt*6.25)
		get_parent().queue_redraw()
	if not previous or (drift==Vector2.ZERO and velocity==Vector2.ZERO): return
	# Damped spring only moves the refracted scenery, never the button hit area.
	var step:=minf(dt,1./30.)
	velocity-=(drift*165.+velocity*12.)*step
	drift+=velocity*step
	if velocity.length()<.024 and drift.length()<.02:
		velocity=Vector2.ZERO
		drift=Vector2.ZERO
	previous.set_shader_parameter("drift",drift)

func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	z_index=-1
	desktop.shader=preload("res://shaders/liquid_canvas.gdshader")
	spatial.shader=preload("res://shaders/liquid_spatial.gdshader")
	passthrough.shader=preload("res://shaders/liquid_passthrough.gdshader")
	spatial.render_priority=90
	passthrough.render_priority=90
	material=desktop
	for i in 3:
		var lens:=FocusLens.new()
		lens.desktop(self)
		lenses.append(lens)

func attach_spatial(mesh:MeshInstance3D) -> void:
	backing=mesh
	for lens in lenses:lens.spatial(mesh)
	material=null
	visible=false
	previous=null

func begin_layout() -> void:
	panes.clear()
	styles.clear()
	grips.clear()
	switches.clear()
	targets.clear()
	letters.clear()
	offset=Vector2.ZERO
	flow=0.
	rail_force=Vector4.ZERO
	rail_wave=Vector4.ZERO
	rail_wave_center=Vector2.ZERO

func join_within(rect:Rect2,amount:float) -> void:
	if amount<=flow: return
	flow=amount
	var c:=rect.get_center()+offset
	flow_box=Vector4(c.x,c.y,rect.size.x*.5,rect.size.y*.5)

func pane(rect:Rect2,radius:float,accent:=false,focused:=false,danger:=false) -> void:
	if panes.size()>=LIMIT: return
	var c:=rect.get_center()+offset
	panes.append(Vector4(c.x,c.y,rect.size.x*.5,rect.size.y*.5))
	styles.append(Vector4(minf(radius,minf(rect.size.x,rect.size.y)*.5),float(accent),float(focused),float(danger)))

func toggle(id:String,center:Vector2,value:bool,hovered:bool) -> void:
	assert(switches.size()<SWITCH_LIMIT)
	var target:=float(value)
	targets[id]=target
	if not travel.has(id):travel[id]=target
	var p:=center+offset
	switches.append(Vector4(p.x,p.y,smoothstep(0.,1.,travel[id]),float(hovered)))

func grip(center:Vector2,half_width:float,radius:float) -> void:
	var c:=center+offset
	grips.append(Vector4(c.x,c.y,half_width,radius))

func text_region(rect:Rect2) -> void:
	if rect.size.x<1:return
	var c:=rect.get_center()+offset
	# Dynamic prompts use the current font metrics, including window drag.
	# Add a capsule only when no existing pane contains the caption.
	var covered:=false
	for b in panes:
		var reach:Vector2=(c-Vector2(b.x,b.y)).abs()+rect.size*.5
		if reach.x<=b.z+1. and reach.y<=b.w+2.:
			covered=true
			break
	if not covered:
		pane(rect.grow_individual(15.,7.,15.,7.),16.)
	if letters.size()>=40:return
	letters.append(Vector4(c.x,c.y,rect.size.x*.5+2.,rect.size.y*.5+1.))

func present(inset:Vector2,fit:float,point:Vector2,cheap:bool,dark_type:bool) -> void:
	var selected:=desktop
	if is_instance_valid(backing):
		selected=passthrough if cheap else spatial
		backing.visible=not panes.is_empty()
		backing.position.z=-lerpf(.001,.009,thickness)
		backing.material_override=selected
	else:
		position=inset
		size=DESIGN*fit
		visible=not panes.is_empty()
	if selected!=previous:
		selected.set_shader_parameter("drift",drift)
	if selected!=previous or dark_type!=last_ink:
		selected.set_shader_parameter("dark_type",dark_type)
		last_ink=dark_type
	if selected!=previous or switches!=prior_switches:
		prior_switches=switches.duplicate()
		var states:=switches.duplicate()
		states.resize(SWITCH_LIMIT)
		selected.set_shader_parameter("switch_bounds",states)
		selected.set_shader_parameter("switch_count",switches.size())
	if selected!=previous or grips!=previous_grips:
		previous_grips=grips.duplicate()
		var handles:=grips.duplicate()
		handles.resize(4)
		selected.set_shader_parameter("grip_bounds",handles)
		selected.set_shader_parameter("grip_count",mini(grips.size(),4))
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
	if selected!=previous or letters!=prior_letters:
		prior_letters=letters.duplicate()
		var bounds:=letters.duplicate()
		bounds.resize(40)
		selected.set_shader_parameter("text_count",letters.size())
		selected.set_shader_parameter("text_bounds",bounds)
	if selected!=previous or thickness!=last_thickness:
		selected.set_shader_parameter("thickness",thickness)
		last_thickness=thickness
	if selected!=previous or smoked!=last_smoked:
		selected.set_shader_parameter("smoked",smoked)
		last_smoked=smoked
	if selected!=previous or flow!=last_flow or flow_box!=last_flow_box:
		selected.set_shader_parameter("flow_box",flow_box)
		last_flow_box=flow_box
		selected.set_shader_parameter("rail_flow",flow)
		last_flow=flow
	if selected!=previous or point!=last_point:
		selected.set_shader_parameter("focus_point",point)
		last_point=point
	if selected!=previous or rail_force!=last_rail_force:
		selected.set_shader_parameter("rail_force",rail_force)
		last_rail_force=rail_force
	if selected!=previous or rail_wave!=last_rail_wave or rail_wave_center!=last_rail_wave_center:
		selected.set_shader_parameter("rail_wave",rail_wave)
		selected.set_shader_parameter("rail_wave_center",rail_wave_center)
		last_rail_wave=rail_wave
		last_rail_wave_center=rail_wave_center
	previous=selected
