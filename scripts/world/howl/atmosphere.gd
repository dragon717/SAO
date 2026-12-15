extends Node3D
## HowlsCastle effects.ts and sound.ts. Plumes follow the source's four stack
## anchors. The dust and the spatial impact share a single contact event.
const Rig=preload("res://scripts/world/howl/rig.gd")
const Art=preload("res://scripts/world/art.gd")
var jets:=[Rig.mount(-1.78,7.97,-2.05),Rig.mount(-3.82,6.87,3.2),Rig.mount(-3.82,6.87,-3.2),Rig.mount(-1.73,7.77,.19)]
var smoke:=MultiMesh.new()
var leaves:MultiMeshInstance3D
var ages:=PackedFloat32Array()
var angles:=PackedFloat32Array()
var dust:Array[Dictionary]=[]
var banner:=ShaderMaterial.new()
var lights:MultiMeshInstance3D
var aura:MultiMeshInstance3D
var glow:=ShaderMaterial.new()
var windows:=StandardMaterial3D.new()
var steps:Array[AudioStreamPlayer3D]=[]
var cursor:=0
var seed_value:=200

func rand_value() -> float:
	seed_value=(1664525*seed_value+1013904223)&0xffffffff
	return seed_value/4294967296.

func puff() -> Texture2D:
	var pic:=Image.create_empty(256,256,false,Image.FORMAT_R8)
	for i in 54:
		var a:=rand_value()*TAU
		var centre:=Vector2(128,128)+Vector2.from_angle(a)*rand_value()*79.
		var b:=17.+rand_value()*27.
		for y in range(int(centre.y-b),int(centre.y+b)+1):
			for x in range(int(centre.x-b),int(centre.x+b)+1):
				var alpha:=.49*(1.-smoothstep(b*.37,b,centre.distance_to(Vector2(x,y))))
				pic.set_pixel(x,y,Color(lerpf(pic.get_pixel(x,y).r,1.,alpha),0,0))
	pic.generate_mipmaps()
	return ImageTexture.create_from_image(pic)

func impact() -> AudioStreamWAV:
	var clip:=AudioStreamWAV.new()
	clip.format=AudioStreamWAV.FORMAT_16_BITS
	clip.mix_rate=24000
	var bytes:=PackedByteArray()
	bytes.resize(2*15600)
	for i in 15600:
		var value:=0.
		for note:Vector4 in [Vector4(102,31,.49,.65),Vector4(179,61,.15,.3),Vector4(650,531,.037,.19)]:
			var t:=float(i)/24000.-(.11 if note.x==650. else 0.)
			if t<0. or t>note.w:continue
			var rate:=log(note.y/note.x)/note.w
			var wave:=sin(TAU*note.x*(exp(rate*t)-1.)/rate)
			if note.x!=102.:wave=asin(wave)*2./PI
			value+=wave*note.z*minf(t/.021,1.)*pow(.0001/note.z,maxf(0.,t-.021)/(note.w-.021))
		bytes.encode_s16(i*2,roundi(value*32767.))
	clip.data=bytes
	return clip

func build(hull:Rig,bus:StringName):
	var audio:=impact()
	for i in 6:
		var player:=AudioStreamPlayer3D.new()
		player.stream=audio
		player.bus=bus
		player.max_distance=80.
		player.unit_size=12.
		player.volume_db=-5.
		add_child(player)
		steps.append(player)
	smoke.transform_format=MultiMesh.TRANSFORM_3D
	smoke.use_colors=true
	smoke.mesh=QuadMesh.new()
	smoke.instance_count=106
	var clouds:=MultiMeshInstance3D.new()
	clouds.multimesh=smoke
	clouds.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m:=ShaderMaterial.new()
	m.shader=preload("res://shaders/howl_steam.gdshader")
	m.set_shader_parameter("plume",puff())
	clouds.material_override=m
	add_child(clouds)
	for j in 88:
		ages.append(rand_value())
		angles.append(rand_value()*TAU)
	var blade:=Art.gem_mesh(6)
	var starts:=[]
	var hues:=[]
	for i in 105:
		starts.append(Transform3D.IDENTITY)
		hues.append([Color("#d49b33"),Color("#c5c23c"),Color("#67a84b"),Color("#9fbf5a")][i%4].srgb_to_linear())
	var tint:=StandardMaterial3D.new()
	tint.vertex_color_use_as_albedo=true
	tint.cull_mode=BaseMaterial3D.CULL_DISABLED
	tint.roughness=.84
	leaves=Art.instances(self,blade,starts,hues,tint)
	leaves.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	leaves.hide()
	var flag:=MeshInstance3D.new()
	var cloth:=QuadMesh.new()
	cloth.subdivide_width=17
	cloth.subdivide_depth=3
	flag.mesh=cloth
	banner.shader=preload("res://shaders/howl_banner.gdshader")
	flag.material_override=banner
	flag.position=Rig.mount(-.18,8.81,-.63)
	flag.extra_cull_margin=3.
	hull.add_child(flag)
	var pole:=CylinderMesh.new()
	pole.top_radius=.038
	pole.bottom_radius=.054
	pole.height=4.2
	var cap:=SphereMesh.new()
	cap.radius=.11
	cap.height=.22
	for item in [pole,cap]:
		var model:=MeshInstance3D.new()
		model.mesh=item
		model.material_override=Art.material(Color("#a86827" if item==pole else "#ffbf4a"))
		model.position=flag.position+Vector3.UP*(-1.68 if item==pole else .42)
		hull.add_child(model)
	var transforms:=[]
	var colors:=[]
	var halos:=[]
	for anchor in hull.windows:
		var facing:=Vector3(anchor[3],0,anchor[4])
		transforms.append(Transform3D(Basis(Quaternion(Vector3.BACK,facing)),Rig.vec(anchor)+facing*.065))
		halos.append(Transform3D(Basis.IDENTITY,Rig.vec(anchor)+facing*.175))
		colors.append(Color.WHITE)
	var pane:=QuadMesh.new()
	pane.size=Vector2(.18,.31)
	windows.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	windows.emission_enabled=true
	windows.emission=Color("#ffbd48")
	lights=Art.instances(hull,pane,transforms,colors,windows)
	lights.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var sprite:=QuadMesh.new()
	sprite.size=Vector2.ONE*1.57
	glow.shader=preload("res://shaders/howl_glow.gdshader")
	aura=Art.instances(hull,sprite,halos,colors,glow)
	aura.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func land(game,p:Vector3):
	if not game.sound.muted:
		var voice:=steps[cursor%steps.size()]
		cursor+=1
		voice.position=p
		voice.play()
	while dust.size()>12:dust.pop_front()
	for i in 6:dust.append({"start":p,"age":0.,"angle":i*TAU/6.})

func update(w,dt:float,dusk:float):
	var t:float=w.clock
	gust_leaves(w)
	var f=w.flight
	var boost:float=f.spread*f.power
	var trail:Vector3=-w.hull.basis.x*f.velocity
	banner.set_shader_parameter("seconds",t)
	banner.set_shader_parameter("gust",clampf(w.grasp.pressure.length()*.13,0.,1.))
	lights.visible=dusk*.67>.12
	aura.visible=dusk*.67>.01
	glow.set_shader_parameter("seconds",t)
	glow.set_shader_parameter("darkness",dusk*.67)
	windows.albedo_color=Color.BLACK
	windows.emission=Color(1.,.57,.083).linear_to_srgb()
	windows.emission_energy_multiplier=minf(2.,dusk*2.01)
	for i in 88:
		var j:=i%4
		var a:=angles[i]
		var q:=fposmod(ages[i]+dt*(.23 if j%2 else .19)*(1.+boost),1.)
		ages[i]=q
		var p:Vector3=w.hull.transform*jets[j]+trail*q*1.45
		p.x-=q*(10.+cos(a))*(.77 if j%2 else 1.)
		p.y+=q*(6.+sin(a))+sin(q*3.)*1.2
		p.z+=q*(cos(a+t*.4)*1.45+.3)
		p+=w.grasp.pressure*.57*q
		var tint:=Color("#fff9e9" if j%2 else "#b8afad").srgb_to_linear()
		tint.a=pow(1.-q,1.47)*.74
		smoke.set_instance_transform(i,Transform3D(Basis.from_scale(Vector3.ONE*(.92+q*(6.2+3.*boost))),p))
		smoke.set_instance_color(i,tint)
	for i in range(dust.size()-1,-1,-1):
		dust[i].age+=dt
		if dust[i].age>=1.:dust.remove_at(i)
	for i in dust.size():
		var d:=dust[i]
		var r:float=.4+d.age*1.47
		var pos:Vector3=d.start+Vector3(r*cos(d.angle),d.age*.68,r*sin(d.angle))
		smoke.set_instance_transform(88+i,Transform3D(Basis.from_scale(Vector3.ONE*r*1.25),pos))
		smoke.set_instance_color(88+i,Color(.871,.708,.346,.44*(1.-d.age)))
	smoke.visible_instance_count=88+dust.size()

func silence():
	for voice in steps:voice.stop()

func gust_leaves(w):
	var force:Vector3=w.grasp.pressure
	var power:=smoothstep(.92,6.,force.length())
	leaves.visible=power>.01
	if not leaves.visible:return
	var center:Vector3=w.grasp.anchor.origin if w.grasp.fixed() else w.origin+Vector3.UP*4.
	var dir:=force.normalized()
	var side:=dir.cross(Vector3.UP)
	var t:float=w.clock
	for j in leaves.multimesh.instance_count:
		var phase:=fposmod(t*(.48+(j%6)*.047)+j*.618034,1.)
		var a:=float(j)*2.40
		var p:=center+dir*(phase-.5)*18.+side*4.5*cos(a*5.4)
		p.y+=sin(phase*TAU+a)*.47+sin(a)*3.76
		var size:float=power*(.066+.044*sin(a*9.1))*smoothstep(0.,.16,minf(phase,1.-phase))
		var base:=Basis.from_euler(Vector3(t*4.3+a*.7,t*7.+a*1.1,phase*6.+a))
		leaves.multimesh.set_instance_transform(j,Transform3D(base.scaled_local(Vector3(size,.14*size,.51*size)),p))
