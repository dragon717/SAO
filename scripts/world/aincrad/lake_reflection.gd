extends RefCounted
## A camera reflected about the 3 m water plane. It draws the sky and opaque
## lakeshore into a smaller target. The lake, player UI and effects are excluded.
## Single-eye reflections are never attached to an XR viewport.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const MASK:=1<<19
var target:SubViewport
var reflected:Camera3D
var enabled:=false
var surface:ShaderMaterial
var active_eye:Camera3D

func prepare(parent) -> void:
	surface=parent.shallows.surface
	target=SubViewport.new()
	target.name="LakeReflection"
	target.size=Vector2i(512,288)
	target.render_target_update_mode=SubViewport.UPDATE_DISABLED
	target.disable_3d=false
	target.own_world_3d=false
	target.use_occlusion_culling=false
	target.mesh_lod_threshold=3.7
	target.gui_disable_input=true
	parent.add_child(target)
	reflected=Camera3D.new()
	target.add_child(reflected)
	reflected.cull_mask=MASK
	reflected.near=.084
	reflected.far=1170.
	reflected.current=true
	# Use a common visibility layer for just the objects that may appear in the water.
	for unit in [parent.disc,parent.country]:
		for part:GeometryInstance3D in unit.find_children("*","GeometryInstance3D",true,false):
			if part.material_override!=surface:
				part.layers|=MASK

func stop() -> void:
	if not enabled:return
	enabled=false
	target.render_target_update_mode=SubViewport.UPDATE_DISABLED
	surface.set_shader_parameter("use_reflection",false)
	surface.set_shader_parameter("reflection_buffer",null)
	active_eye=null

func follow(game,parent,requested:bool,quality:float) -> bool:
	if not requested or game.xr_active() or parent.mobile or DisplayServer.get_name()=="headless":
		stop()
		return false
	var viewport:Viewport=game.get_viewport()
	var eye:Camera3D=viewport.get_camera_3d()
	if not eye or eye.global_position.y<Geo.WATER+.061 or eye.projection!=Camera3D.PROJECTION_PERSPECTIVE:
		stop()
		return false
	if not target:prepare(parent)
	var size:=viewport.get_visible_rect().size
	var pixels:=Vector2i((size*minf(quality,1024./maxf(size.x,1.))).round()).maxi(32)
	if target.size!=pixels:target.size=pixels
	var t:=eye.get_camera_transform()
	var flip:=Vector3(1.,-1.,1.)
	reflected.global_transform=Transform3D(Basis(t.basis.x*flip,-t.basis.y*flip,t.basis.z*flip),
		t.origin*flip+Vector3.UP*(2.*Geo.WATER))
	reflected.keep_aspect=eye.keep_aspect
	reflected.fov=eye.fov
	if not enabled:
		target.render_target_update_mode=SubViewport.UPDATE_ALWAYS
		surface.set_shader_parameter("reflection_buffer",target.get_texture())
		surface.set_shader_parameter("use_reflection",true)
		enabled=true
	active_eye=eye
	return true

