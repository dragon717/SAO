extends RefCounted
## A small reusable pool lets the old row settle while the new one rises.
## All positions and dimensions are in the same design units as the glass.
const SIZE:=Vector2(1280,720)
const PAD:=Vector2(11,14)
var sheet:ColorRect
var dome:MeshInstance3D
var material:=ShaderMaterial.new()
var key:=""
var lift:=0.
var rect:=Rect2()

func desktop(parent:Control) -> void:
	sheet=ColorRect.new()
	sheet.mouse_filter=Control.MOUSE_FILTER_IGNORE
	material.shader=preload("res://shaders/focus_canvas.gdshader")
	sheet.material=material
	sheet.hide()
	parent.add_child(sheet)

func spatial(parent:MeshInstance3D) -> void:
	material=ShaderMaterial.new()
	material.shader=preload("res://shaders/focus_spatial.gdshader")
	material.render_priority=95
	dome=MeshInstance3D.new()
	var surface:=QuadMesh.new()
	surface.size=Vector2.ONE
	surface.subdivide_width=20
	surface.subdivide_depth=8
	dome.mesh=surface
	dome.material_override=material
	dome.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	dome.gi_mode=GeometryInstance3D.GI_MODE_DISABLED
	dome.hide()
	parent.add_child(dome)

func retire() -> void:
	key=""
	lift=0.
	if dome:dome.hide()
	elif sheet:sheet.hide()

func present(id:String,hit:Rect2,level:float,selected:bool,point:Vector2,fit:float,light:bool,mixed:bool) -> void:
	key=id
	lift=smoothstep(.0,1.,level)
	var presence:=maxf(.84 if selected else .0,smoothstep(.0,.46,level))
	var wing:=clampf(hit.size.x*.083,4.,22.)
	var extent:=hit.size*.5+Vector2(lerpf(1.,wing,lift),lerpf(-1.,1.8,lift))
	var center:=hit.get_center()+Vector2.UP*3.*lift
	rect=Rect2(center-extent,extent*2.)
	material.set_shader_parameter("extent",extent)
	material.set_shader_parameter("elevation",lift)
	material.set_shader_parameter("presence",presence)
	material.set_shader_parameter("light_face",light)
	material.set_shader_parameter("mixed_room",mixed)
	var pointer:=(point-center)/extent
	material.set_shader_parameter("pointer",pointer if pointer.length()<1.35 else Vector2.ZERO)
	var span:=(extent+PAD)*2.
	if dome:
		var panel:=dome.get_parent() as MeshInstance3D
		var scale_m:Vector2=(panel.mesh as QuadMesh).size/SIZE
		var plane:=(center-SIZE*.5)*scale_m
		# At 1.7 m viewing distance the apex rises about 22 mm. Reduce
		# the distance proportionally for a small, hand-anchored menu.
		var raised:float=scale_m.y*(.6+11.4*lift)
		dome.position=Vector3(plane.x,-plane.y,raised-panel.position.z)
		dome.scale=Vector3(span.x*scale_m.x,span.y*scale_m.y,1.)
		material.set_shader_parameter("crown",scale_m.y*(.26+3.74*lift))
		dome.show()
	else:
		sheet.position=(center-span*.5)*fit
		sheet.size=span*fit
		sheet.show()
