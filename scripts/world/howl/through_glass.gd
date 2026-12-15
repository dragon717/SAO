extends RefCounted
## One draw into an off-axis frustum in the live World3D. The culling
## masks prevent a second capture of the same portal at either end.
const UP:=Vector3.UP
const CABIN:=32
const CAST:=1<<10
const FEED:=1<<11
const HATCH:=1<<12
const CREW:=1<<13
const PHYSICAL:=1<<14
const RELAY:=1<<15
const THE_ROOM:=1<<17
const ALL:=(1<<20)-1
const FIELD:=ALL&~(CABIN|CAST|FEED|HATCH|CREW|RELAY|THE_ROOM)
const INTERIOR:=CABIN|CREW|HATCH|THE_ROOM
const PHOTO=preload("res://shaders/howl_meadow_view.gdshader")
var lens:Camera3D
var buffer:SubViewport
var channel:=-1
var touched:=-1
var id:=-1
var reverse:=false
var used:=false
var coverage:=Vector2.ONE
var offset_error:=0.
var active_passes:=0
var target_pose:=Transform3D.IDENTITY
var extent:=Vector2.ZERO
var canvas:Environment

func install(parent:Node3D,env:Environment):
	buffer=SubViewport.new()
	buffer.size=Vector2i(96,96)
	buffer.use_hdr_2d=true
	buffer.render_target_update_mode=SubViewport.UPDATE_DISABLED
	buffer.canvas_cull_mask=0
	buffer.gui_disable_input=true
	buffer.positional_shadow_atlas_size=0
	buffer.world_3d=parent.get_world_3d()
	parent.add_child(buffer)
	lens=Camera3D.new()
	lens.cull_mask=FIELD
	buffer.add_child(lens)
	lens.current=true
	# The main lens applies the display transform, exposure and grain once.
	canvas=env.duplicate(false)
	canvas.tonemap_mode=Environment.TONE_MAPPER_LINEAR
	canvas.tonemap_exposure=1.
	canvas.glow_enabled=false
	canvas.adjustment_enabled=false
	canvas.volumetric_fog_enabled=false
	canvas.ssr_enabled=false
	canvas.ssil_enabled=false
	canvas.ssao_enabled=false
	canvas.sdfgi_enabled=false
	lens.environment=canvas

func sky(env:Environment):
	canvas.sky=env.sky
	canvas.background_energy_multiplier=env.background_energy_multiplier
	canvas.ambient_light_color=env.ambient_light_color
	canvas.ambient_light_energy=env.ambient_light_energy
	canvas.fog_enabled=env.fog_enabled
	canvas.fog_density=env.fog_density
	canvas.fog_light_color=env.fog_light_color

func update(view:Transform3D,size:Vector2i,layers:int,env:Environment,idx:int):
	if size!=buffer.size:buffer.size=size
	lens.cull_mask=layers
	lens.global_transform=view
	lens.force_update_transform()
	sky(env)
	id=idx
	active_passes+=1
	used=true
	buffer.render_target_update_mode=SubViewport.UPDATE_ONCE
	return buffer.get_texture()

func backdrop(eye:Transform3D,scene:Camera3D,env:Environment,size:Vector2i,idx:int):
	reverse=false
	lens.keep_aspect=scene.keep_aspect
	lens.set_perspective(scene.fov,.033,278.)
	return update(eye,size,FIELD,env,idx)

func opening(src:Transform3D,dst:Transform3D,eye:Vector3,span:Vector2,metric:float,px:int,inside:bool,env:Environment,idx:int):
	var local:=src.affine_inverse()*eye
	if local.z<.009:return null
	reverse=inside
	target_pose=dst
	# The buffer never changes size mid-shot. Crop the off-axis
	# frustum in UVs instead of reallocating a render pass per pane.
	var size:=Vector2i(px,px)
	extent=span*metric
	var pose:=Transform3D(dst.basis,dst*(local*metric))
	lens.keep_aspect=Camera3D.KEEP_WIDTH
	var wide:=maxf(extent.x,extent.y)
	coverage=extent/wide
	lens.set_frustum(wide,-Vector2(local.x,local.y)*metric,local.z*metric,293.)
	var texture=update(pose,size,INTERIOR if inside else FIELD,env,idx)
	var center:Vector3=lens.get_camera_transform().affine_inverse()*dst.origin
	var uv:=lens.get_camera_projection()*Vector4(center.x,center.y,center.z,1.)
	offset_error=Vector2(uv.x,uv.y).length()/maxf(.0001,uv.w)
	return texture

func park():
	if used:
		used=false
		id=-1
		buffer.render_target_update_mode=SubViewport.UPDATE_DISABLED

static func surface(home:Node3D,link=null) -> MeshInstance3D:
	var obj:=MeshInstance3D.new()
	obj.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	obj.layers=FEED
	obj.ignore_occlusion_culling=true
	var paint:=ShaderMaterial.new()
	paint.shader=PHOTO
	obj.material_override=paint
	if not link:
		var quad:=QuadMesh.new()
		quad.size=Vector2(2.,2.)
		obj.mesh=quad
		obj.extra_cull_margin=240.
		obj.name="FarMeadow"
		paint.set_shader_parameter("horizon",true)
	else:
		var span:Vector2=link.span
		var builder:=SurfaceTool.new()
		builder.begin(Mesh.PRIMITIVE_TRIANGLES)
		var subdivisions:=32 if link.arch>.001 else 1
		for j in subdivisions:
			for uv:Vector2 in [Vector2.ZERO,Vector2.RIGHT,Vector2.ONE,Vector2.ZERO,Vector2.ONE,Vector2.DOWN]:
				var u:float=(j+uv.x)/subdivisions
				var x:=u*2.-1.
				var ymax:float=span.y-link.arch*(1.-sqrt(maxf(.0,1.-x*x)))
				var y:=uv.y*ymax
				builder.set_uv(Vector2(u,1.-y/span.y))
				builder.add_vertex(Vector3(x*span.x*.5,y-span.y*.5,0.))
		obj.mesh=builder.commit()
		obj.name="View_"+link.key
		obj.transform=link.a.translated_local(Vector3.FORWARD*.098)
	home.add_child(obj)
	obj.hide()
	return obj

static func area(camera:Camera3D,plane:Transform3D,span:Vector2) -> float:
	var pose:=camera.get_camera_transform()
	var heading:=-pose.basis.z
	var to:=plane.origin-pose.origin
	if to.dot(plane.basis.z)>-.027 or to.dot(heading)<-span.length()*.5:return .0
	var pixels:=camera.get_viewport().get_visible_rect().size
	var lo:=Vector2(INF,INF)
	var hi:=-lo
	var seen:=0
	for q:Vector2 in [Vector2.ONE,Vector2(-1,1),Vector2(-1,-1),Vector2(1,-1),Vector2.ZERO]:
		var point:=plane*Vector3(q.x*span.x*.5,q.y*span.y*.5,.0)
		if (point-pose.origin).dot(heading)<.012:continue
		seen+=1
		var at:=camera.unproject_position(point)
		lo=lo.min(at)
		hi=hi.max(at)
	if not seen:return 0.
	if seen<4 and to.length()<span.length()*.64:return pixels.x*pixels.y
	var projected:=(hi.min(pixels)-lo.max(Vector2.ZERO)).max(Vector2.ZERO)
	return projected.x*projected.y

static func visible_from(camera:Camera3D,pose:Transform3D,span:Vector2) -> bool:
	var space:=camera.get_world_3d().direct_space_state
	for uv:Vector2 in [Vector2.ZERO,Vector2(.37,.231),Vector2(-.37,.244)]:
		var point:=pose*Vector3(span.x*uv.x,span.y*uv.y,.172)
		var hit:=space.intersect_ray(PhysicsRayQueryParameters3D.create(camera.global_position,point,CABIN))
		if hit.is_empty() or hit.position.distance_to(point)<.306:return true
	return false
