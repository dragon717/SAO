extends Node3D

const Arts=preload("res://scripts/gameplay/arts.gd")
const Art=preload("res://scripts/world/art.gd")
const SURFACE=preload("res://shaders/living_spell.gdshader")
static var materials:Array[ShaderMaterial]=[]
static var globe:SphereMesh
static var crystal:ArrayMesh
static var leaf_mesh:ArrayMesh
static var ribbon:ArrayMesh
var kind:=0
var age:=0.
var core:Node3D
var orbit:Node3D
var marker:Node3D
var accents:Array[Node3D]=[]

static func _resources() -> void:
	if globe: return
	globe=SphereMesh.new()
	globe.radial_segments=22
	globe.rings=10
	crystal=Art.gem_mesh(6)
	for i in 6:
		var m:=ShaderMaterial.new()
		m.shader=SURFACE
		m.set_shader_parameter("element",i)
		materials.append(m)
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 36:
		var u:=i/36.
		var v:=(i+1)/36.
		var a:=Vector3(cos(u*TAU*1.35),u-.5,sin(u*TAU*1.35))
		var b:=Vector3(cos(v*TAU*1.35),v-.5,sin(v*TAU*1.35))
		var wa:=Vector3.UP*.065*sin(PI*u)
		var wb:=Vector3.UP*.065*sin(PI*v)
		for pt in [a-wa,b-wb,b+wb,a-wa,b+wb,a+wa]:
			st.add_vertex(pt)
	st.generate_normals()
	ribbon=st.commit()
	st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 8:
		var a:=i/8.
		var b:=(i+1)/8.
		var ra:=.22*pow(sin(PI*a),.8)
		var rb:=.22*pow(maxf(0.,sin(PI*b)),.8)
		var spine_a:=Vector3(0,a,sin(PI*a)*.10)
		var spine_b:=Vector3(0,b,sin(PI*b)*.10)
		for sign_ in [-1.,1.]:
			var edge_a:=spine_a+Vector3(sign_*ra,0,-ra*.52)
			var edge_b:=spine_b+Vector3(sign_*rb,0,-rb*.52)
			for v in [spine_a,edge_a,edge_b,spine_a,edge_b,spine_b]: st.add_vertex(v)
	st.generate_normals()
	leaf_mesh=st.commit()

func part(mesh:Mesh,mat:Material,pos:Vector3,dimensions:Vector3) -> MeshInstance3D:
	var piece:=Art.model(self,mesh,pos,mat)
	piece.scale=dimensions
	piece.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return piece

func build(id:int,sorcery) -> void:
	_resources()
	kind=id
	match kind:
		Arts.FIRE:
			core=part(globe,materials[0],Vector3.ZERO,Vector3(.80,.82,.80))
			orbit=part(globe,materials[1],Vector3.UP*.06,Vector3(1.03,1.10,1.03))
			for i in 5:
				accents.append(part(crystal,materials[0],Vector3.ZERO,Vector3(.022,.047,.022)))
		Arts.FROST:
			part(crystal,materials[2],Vector3.DOWN*.35,Vector3(.10,.09,.10))
			for i in 7:
				var a:=i*2.399
				var p:=Vector3(cos(a),0,sin(a))*(.26 if i else 0.)
				var shard:=part(crystal,materials[2],p,Vector3.ONE)
				shard.rotation=Vector3(.28*sin(a),a,.32*cos(a)) if i else Vector3.ZERO
				accents.append(shard)
		Arts.WIND,Arts.TORNADO:
			var funnel:=CylinderMesh.new()
			funnel.height=1.40
			funnel.top_radius=.54
			funnel.bottom_radius=.06
			funnel.radial_segments=28
			funnel.rings=9
			funnel.cap_top=false
			funnel.cap_bottom=false
			var mist:=ShaderMaterial.new()
			mist.shader=preload("res://shaders/vortex.gdshader")
			core=part(funnel,mist,Vector3.ZERO,Vector3.ONE)
			orbit=part(globe,materials[3],Vector3.ZERO,Vector3.ONE)
			for i in 3: accents.append(part(ribbon,materials[3],Vector3.ZERO,Vector3.ONE))
		Arts.GROWTH:
			for i in 7:
				var leaf:=part(leaf_mesh,materials[4],Vector3.ZERO,Vector3(.87,.65,.85))
				leaf.rotation.y=i*TAU/7.
				accents.append(leaf)
		Arts.EXPLOSION:
			core=sorcery.meteor(self,.39)
			core.scale=Vector3.ONE*.38
			marker=sorcery.seal(self,.54,0)
			marker.rotation.x=1.05
		Arts.SINGULARITY:
			core=part(globe,Art.material(Color("#100b1c")),Vector3.ZERO,Vector3.ONE*.78)
			marker=sorcery.seal(self,.68,3)
			marker.rotation.x=.56
			orbit=sorcery.seal(self,.56,3)
			orbit.rotation.x=-.8
		Arts.TIME:
			marker=sorcery.seal(self,.67,1)
			marker.rotation.x=PI*.46
			orbit=sorcery.seal(self,.45,0)
			orbit.rotation.x=PI*.46
			orbit.position.z=.02
		Arts.CLEAVE:
			for i in 3:
				var slash:=part(crystal,materials[5],Vector3((i-1)*.17,0,0),Vector3(.05,.65,.035))
				slash.rotation.z=-.64
				accents.append(slash)
	animate(0.)

func animate(t:float) -> void:
	age=t
	match kind:
		Arts.FIRE:
			core.set_instance_shader_parameter("clock_s",t)
			orbit.set_instance_shader_parameter("clock_s",t)
			for i in accents.size():
				var u:=fposmod(t*.9+i*.23,1.)
				var a:=i*2.4+u
				accents[i].position=Vector3(cos(a)*(.25+u*.23),u*.8-.05,sin(a)*.34)
		Arts.FROST:
			var cycle:=fposmod(t/3.2,1.)
			for i in accents.size():
				var growth:=maxf(.008,smoothstep(.02+i*.025,.34+i*.025,cycle)*(1.-smoothstep(.61+i*.014,.95,cycle)))
				var height:=(.68 if i==0 else .38+.1*sin(i))*growth
				accents[i].position.y=height*.72-.44
				accents[i].scale=Vector3(.15*sqrt(growth),height,.13*sqrt(growth))
		Arts.WIND,Arts.TORNADO:
			var phase:=fposmod(t/4.2,1.)
			var sphere:=smoothstep(.43,.65,phase)*(1.-smoothstep(.78,1.,phase)) if kind==Arts.WIND else .0
			var breeze:=smoothstep(.18,.34,phase)*(1.-smoothstep(.43,.62,phase)) if kind==Arts.WIND else .13
			core.scale=Vector3(1.+breeze*.2,maxf(.035,1.-breeze*.78-sphere*.97),1.)
			core.material_override.set_shader_parameter("phase",t)
			orbit.visible=sphere>.02
			orbit.scale=Vector3.ONE*maxf(.01,sphere*1.05)
			orbit.set_instance_shader_parameter("clock_s",t)
			for i in 3:
				accents[i].position.y=(i-1)*.18*(1.-breeze*.7)
				accents[i].scale=Vector3(.26+i*.10+breeze*.18,.50-breeze*.32,.26+i*.10)
				accents[i].rotation.y=t*3.2+i*TAU/3
		Arts.GROWTH:
			for i in accents.size():
				var a:=i*TAU/7.
				var spread:=.28+.14*sin(t*1.7)
				accents[i].basis=Basis(Vector3.UP,a)*Basis(Vector3.RIGHT,.69+spread*1.45)
				accents[i].scale=Vector3(.76,.64,.82)
				accents[i].position=Vector3(sin(a)*.06,-.29,cos(a)*.06)
		Arts.EXPLOSION:
			var u:=fposmod(t*.6,1.)
			core.position=Vector3(.26-u*.54,.13-u*u*.47,.1)
			core.rotation.z=-.37
			marker.position.y=-.39
			marker.rotation.y=t*.6
		Arts.SINGULARITY:
			marker.rotation.y=t*.82
			orbit.rotation.y=-t
		Arts.TIME:
			marker.rotation.z=sin(t*.68)*1.2
			orbit.rotation.z=-sin(t*.68)*1.8
		Arts.CLEAVE:
			for i in accents.size():
				var u:=fposmod(t*.86+i*.11,1.)
				accents[i].scale=Vector3(.052,.12+.57*sin(PI*u),.032)
				accents[i].position.y=u*.26-.13
