extends MultiMeshInstance3D
## One draw for a school at each of four reaches. Each fish advances using
## the same world clock as refraction, turns upstream and recoils from waves.
const REACHES:=[-31.,-12.,2.6,24.]
const SCHOOL:=7
var spook:=PackedFloat32Array()
var stopped:=PackedByteArray()
var local_time:=PackedFloat32Array()

func _ready() -> void:
	var fish:=MultiMesh.new()
	fish.transform_format=MultiMesh.TRANSFORM_3D
	fish.use_colors=true
	fish.use_custom_data=true
	fish.mesh=_fish()
	fish.instance_count=SCHOOL*REACHES.size()
	spook.resize(fish.instance_count)
	stopped.resize(fish.instance_count)
	local_time.resize(fish.instance_count)
	for i in fish.instance_count:
		fish.set_instance_color(i,[Color(.88,.51,.18),Color(.125,.32,.31),Color(.21,.46,.45)][i%3])
	multimesh=fish
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/shoal.gdshader")
	material_override=mat
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func _fish() -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const N:=10
	var index:=0
	for row in 10:
		var u:=row/9.
		var width:=.023+pow(maxf(.0,sin(PI*u)),.74)*(1.-.43*u)
		for i in N:
			var a:=i*TAU/N
			var normal:=Vector3(cos(a),.927*sin(a),-.328*cos(PI*u)).normalized()
			var tint:=Color(.64,.794,.781).lerp(Color(1.16,1.17,1.22),.5-.5*sin(a))
			if i in [0,5]:tint=Color(1.17,1.17,.945)
			st.set_uv(Vector2(u*.79,float(i)/N))
			st.set_color(tint)
			st.set_normal(normal)
			st.add_vertex(Vector3(.053*cos(a)*width,.064*sin(a)*width,lerpf(-.157,.13,u)))
			if row:
				var prev:=index-N+i
				var next:=index-N+(i+1)%N
				for j:int in [prev,next,next+N,prev,next+N,prev+N]:st.add_index(j)
		index+=N
	for side:float in [-1.,1.]:
		for p:Vector3 in [Vector3.BACK*.091,Vector3(.0,.053*side,.204),Vector3.BACK*.17,
				Vector3(side*.024,0,-.067),Vector3(.078*side,-.02,.031),Vector3(side*.031,0,.014)]:
			st.set_uv(Vector2(clampf((p.z+.157)/.361,0.,1.),.5))
			st.set_normal(Vector3.UP)
			st.set_color(Color(.67,.78,.72))
			st.add_vertex(p)
			st.add_index(index)
			index+=1
		for i in 6:
			for a in [TAU*i/6.,TAU*(i+1)/6.,-1.]:
				var eye:=Vector3(side*.034,.012,-.102)
				st.set_color(Color(.015,.018,.025))
				st.set_uv(Vector2(.15,.5))
				st.set_normal(Vector3(side,.04,-.12).normalized())
				st.add_vertex(eye+(Vector3(0.,.0077*cos(a),.0077*sin(a)) if a>=.0 else Vector3.ZERO))
				st.add_index(index)
				index+=1
	return st.commit()

func swim(land,dt:float) -> void:
	for reach in REACHES.size():
		for k in SCHOOL:
			var i:=reach*SCHOOL+k
			if not stopped[i]: local_time[i]+=dt
			var t:=local_time[i]
			var phase:=t*(.44+.037*k)+k*.92
			var z:float=REACHES[reach]+cos(phase)*1.68+(k-3.)*.27
			var x:float=land.stream_x(z)+.52*sin(phase*2.)+.29*sin(phase+k*.4)
			var pos:=Vector3(x,land.WATER_Y-.195-.094*(.5+.5*cos(phase*1.4)),z)
			var index:int=land.river.index_at(land,pos)
			if index<0: continue
			stopped[i]=int(land.river.blocked[index]!=0)
			if stopped[i] and dt>0.: continue
			var impulse:=smoothstep(.045,.38,absf(land.river.v[index]))
			spook[i]=maxf(impulse,spook[i]-dt*1.41)
			var motion:=spook[i]
			pos.x+=sin(float(i)*3.71)*motion*.24
			pos.y-=motion*.113
			var dir:=Vector3(1.04*cos(phase*2.)+.29*cos(phase+k*.4),0,-1.68*sin(phase))
			dir.x+=dir.z*.364*cos(.13*z)+.115*sin(t*11.+k)
			var size:=.58+.37*sin(1.+k*2.)*.5+.18
			var turn:=atan2(-dir.x,-dir.z)+.1*motion*sin(t*22.+i)
			multimesh.set_instance_custom_data(i,Color(fposmod(t*(1.3+.041*k)+i*.116,1.),motion,0.,0.))
			multimesh.set_instance_transform(i,Transform3D(Basis(Vector3.UP,turn).scaled(Vector3.ONE*size),pos))

func capture() -> Array:
	return [local_time.duplicate(),stopped.duplicate(),spook.duplicate()]

func restore(land,state:Array) -> void:
	local_time=state[0].duplicate()
	stopped=state[1].duplicate()
	spook=state[2].duplicate()
	swim(land,0.)
