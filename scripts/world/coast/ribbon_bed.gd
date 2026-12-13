extends Node3D
## Eight-link kelp blades. Based on the fixed collar, added mass, transverse
## drag and length projection in the MIT Codevember 17 blade-rod.js.
## A small palette of simulated flows is sampled in the leaf's local plane.
## Stipe deflection and the wake of a swimmer remain specific to each plant.
const KELP=preload("res://shaders/coast/kelp.gdshader")
const FIELD=preload("res://art/effects/jetstream.tres")
const LINKS:=8
const GROUPS:=24
const STEP:=1./30.
const MISS:=Vector3(0.,-600.,0.)
var segments:=PackedVector3Array()
var velocities:=PackedVector3Array()
var rest:=PackedVector3Array()
var trial:=PackedVector3Array()
var roots:=PackedVector3Array()
var lengths:=PackedFloat32Array()
var folds:=PackedVector3Array()
var rates:=PackedVector3Array()
var table:Image
var offsets:ImageTexture
var blades:=ShaderMaterial.new()
var shown:=MultiMeshInstance3D.new()
var background:MultiMeshInstance3D
var timer:=0.
var sim_t:=0.
var river:=false
var source
var wake:=MISS
var kick:=0.
var reach:=1.
var contact:=0.
var rng:=RandomNumberGenerator.new()

func stream(land) -> void:
	river=true
	source=land
	rng.seed=7206
	for z0:float in [-34.,-25.,-13.,-8.,-.6,2.7,5.36,11.9,18.2,28.,42.]:
		for i in 7:
			var z:=z0+.64*sin(i*2.63)+rng.randf_range(-.31,.31)
			var x:float=land.stream_x(z)+(1. if int(z0*12.3)%2 else -1.)*rng.randf_range(.25,1.51)+sin(i*.56)*.21
			var y:float=land.height_at(x,z)
			if land.WATER_Y-y<.36: continue
			roots.append(Vector3(x,y-.057,z))
			lengths.append((land.WATER_Y-y)*rng.randf_range(.36,.73))
	_build()

func ocean() -> void:
	rng.seed=1706
	for plant in 85:
		var a:=2.399963*plant
		var r:=2.86+sqrt(plant/85.)*20.7
		var pos:=Vector3(cos(a)*r,-18.96+rng.randf_range(-.1,.22),sin(a)*r)
		if plant==0: pos=Vector3(1.83,-18.94,-2.47)
		if plant==1: pos=Vector3(-1.71,-18.94,-2.14)
		if plant==2: pos=Vector3(-2.8,-18.72,2.56)
		if absf(pos.x)<1.51 and absf(pos.z)<11.: pos.x+=signf(pos.x)*1.67
		for stem in (3 if plant<8 else 2):
			var lean:=Vector3(cos(a+stem*2.1),0.,sin(a+stem*2.1))
			roots.append(pos+.276*lean)
			lengths.append(rng.randf_range(14.9,19.13) if stem else rng.randf_range(9.4,17.51))
	_build()

func phase_angle(index:int) -> float: return float(index)*.811

func _build() -> void:
	# Relative positions stay in metres. RGB is a centre line, alpha is
	# twist or the blocking state. Each section is exactly 1/8 in rest space.
	trial.resize(LINKS+1)
	for profile in GROUPS:
		var roll:=-.16+float(profile%6)*.204
		var p:=Vector3.ZERO
		for k in LINKS+1:
			if k>0:
				var tilt:=roll-float(k)*.101+.52*sin(phase_angle(profile)+k*.71)
				p+=Vector3(cos(tilt),sin(tilt),.06*sin(profile+float(k))).normalized()/LINKS
			rest.append(p)
			segments.append(p)
			velocities.append(Vector3.ZERO)
	for i in roots.size():
		folds.append(Vector3.ZERO)
		rates.append(Vector3.ZERO)
	var count:=roots.size() if river else 41
	for layer in (1 if river else 2):
		var first:=0 if layer==0 else count
		var last:=count if layer==0 else roots.size()
		if layer==1: background=MultiMeshInstance3D.new()
		var node:=shown if layer==0 else background
		var multi:=MultiMesh.new()
		multi.transform_format=MultiMesh.TRANSFORM_3D
		multi.use_custom_data=true
		multi.mesh=_colony(layer==1)
		multi.instance_count=last-first
		for i in range(first,last):
			multi.set_instance_transform(i-first,Transform3D(Basis(Vector3.UP,rng.randf()*TAU),roots[i]))
			multi.set_instance_custom_data(i-first,Color(float(i),lengths[i],rng.randf(),rng.randf()))
		node.multimesh=multi
		node.material_override=blades
		node.custom_aabb=AABB(Vector3(-.2,-1.8,-55.),Vector3(26.,3.3,112.)) if river else AABB(Vector3(-30.,-22.,-30.),Vector3(60.,26.,60.))
		node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF if river or layer==1 else GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED
		add_child(node)
	table=Image.create_empty(LINKS+1,GROUPS+roots.size(),false,Image.FORMAT_RGBAF)
	offsets=ImageTexture.create_from_image(table)
	blades.shader=KELP
	blades.set_shader_parameter("joints",offsets)
	blades.set_shader_parameter("grain",FIELD)
	blades.set_shader_parameter("shallow",river)
	blades.set_shader_parameter("profiles",GROUPS)
	blades.set_shader_parameter("surface",-.17 if river else -4.16)
	_write()

func _colony(distant:bool) -> ArrayMesh:
	var s:=SurfaceTool.new()
	s.begin(Mesh.PRIMITIVE_TRIANGLES)
	var index:=0
	# UV2 is the collar height and organ identity. The vertex x component
	# carries the azimuth of the blade around the stem.
	var count:=7 if river else (35 if distant else 79)
	var sections:=10 if river else (22 if distant else 53)
	for i in sections+1:
		for k in 6:
			var v:=TAU*k/6.
			s.set_uv(Vector2(k/6.,0.))
			s.set_uv2(Vector2(float(i)/sections,-1.))
			s.set_normal(Vector3(cos(v),0.,sin(v)))
			s.add_vertex(Vector3(cos(v),float(i)/sections,sin(v)))
			if i:
				var a:=index+k
				var b:=index+(k+1)%6
				for j:int in [a-6,b-6,b,a-6,b,a]: s.add_index(j)
		index+=6
	for i in count:
		var h:=.038+.941*(i+.29*sin(i*3.67))/count
		var bearing:=PI*(i%2)+.068*i+.58*sin(i*.38)+rng.randf_range(-.319,.326)
		var ratio:=rng.randf_range(.61,1.39)
		# Pear-shaped pneumatocyst joins stipe and flexible blade.
		if not river and not distant:
			for j in 5:
				for k in 6:
					var u:=j/4.
					var a:=TAU*k/6.
					s.set_uv(Vector2(u,k/6.))
					s.set_uv2(Vector2(h,-2.))
					s.set_normal(Vector3(cos(a),0.,sin(a)))
					s.add_vertex(Vector3(bearing,ratio,0.))
					if j:
						var x:=index+k
						var y:=index+(k+1)%6
						for idx:int in [x-6,y-6,y,x-6,y,x]: s.add_index(idx)
				index+=6
		var across:=1 if distant else (2 if river else 4)
		var edges:=4 if distant else (8 if river else 16)
		for j in edges+1:
			for k in across+1:
				var v:=float(k)/across
				s.set_uv(Vector2(float(j)/edges,v))
				s.set_uv2(Vector2(h,i))
				s.set_normal(Vector3.UP)
				s.add_vertex(Vector3(bearing,ratio,float(j)*LINKS/edges))
				if k and j:
					var a:=index+k
					for idx:int in [a-across-2,a-across-1,a,a-across-2,a,a-1]: s.add_index(idx)
			index+=across+1
	return s.commit()

func _solve(row:int) -> void:
	var start:=row*(LINKS+1)
	var phase:=.732*row
	var whorl:=.62*sin(.74*sim_t+phase)+.33*sin(1.07*sim_t-1.46*row)
	var current:=Vector3(.47+.37*whorl,.04+.16*cos(phase+.91*sim_t),.36*sin(phase*3.+sim_t))
	trial[0]=Vector3.ZERO
	for k in range(1,LINKS+1):
		var index:=start+k
		var p:=segments[index]
		var tangent:=segments[index-1].direction_to(p)
		var u:=float(k)/LINKS
		var v:=velocities[index]
		var diff:=current-v
		var broad:=diff.slide(tangent)
		var width:=pow(maxf(.0,sin(PI*pow(u,.92))),.72)
		var drag:=2.8*broad.length()*(.58+.73*width)
		# Lateral added mass and pressure dominate thin edges. Axial
		# friction is much smaller. A spring confines motion at the collar.
		var lift:=Vector3.UP*(.11*whorl-.19)
		var accel:Vector3=lift+(rest[index]-p)*lerpf(19.,2.4,u)+broad*drag+(diff-broad)*.071
		var pred:=v+STEP*accel/(1.+drag*STEP)
		trial[k]=p+pred*STEP*.976
	for sweep in 4:
		for j in LINKS:
			var k:=j+1 if sweep%2==0 else LINKS-j
			var v:=trial[k]-trial[k-1]
			var error:=v-v.normalized()/LINKS
			if k==1: trial[k]-=error
			else:
				trial[k-1]+=error*.5
				trial[k]-=error*.5
	for k in range(1,LINKS+1):
		var idx:=start+k
		var p:=trial[k-1]+trial[k-1].direction_to(trial[k])/LINKS
		trial[k]=p
		velocities[idx]=((p-segments[idx])/STEP).limit_length(2.26)
		segments[idx]=p

func disturb(at:Vector3,radius:float,amount:float) -> void:
	wake=to_local(at)
	reach=maxf(.15,radius)
	kick=amount

func _write() -> void:
	for row in GROUPS:
		for k in LINKS+1:
			var point:=segments[row*(LINKS+1)+k]
			var torsion:=sin(.83*sim_t+row*.76-k*.41)*.72*k/LINKS
			table.set_pixel(k,row,Color(point.x,point.y,point.z,torsion))
	for i in roots.size():
		var v:=folds[i]
		var frozen:=float(river and source.ice_tiles.has(source.cell_at(roots[i])))
		table.set_pixel(0,GROUPS+i,Color(v.x,v.y,v.z,frozen))
	offsets.update(table)
	blades.set_shader_parameter("clock",sim_t)

func step(dt:float,viewer:Vector3,hands:Array=[]) -> void:
	timer+=minf(dt,.11)
	if timer<STEP: return
	var viewer_local:=to_local(viewer)
	var points:=[viewer_local]
	for p:Variant in hands:
		if p!=null: points.append(to_local(p))
	while timer>=STEP:
		timer-=STEP
		sim_t+=STEP
		kick=move_toward(kick,0.,STEP*.88)
		for i in GROUPS: _solve(i)
		contact=.0
		for i in roots.size():
			var target:=Vector3.ZERO
			var zone:=.54 if river else 2.4
			for p:Vector3 in points:
				var d:=roots[i]-p
				if d.y>zone or d.y+lengths[i]<-zone: continue
				d.y=0.
				var nearness:=1.-smoothstep(.0,zone,d.length())
				if nearness<=0.: continue
				contact=maxf(nearness,contact)
				target+=d.normalized()*nearness*zone*.91
			if kick>.01:
				var d:=roots[i]-wake
				d.y=0.
				target+=d.normalized()*kick*(1.-smoothstep(.0,reach,d.length()))*zone*.64
			var still:bool=river and source.ice_tiles.has(source.cell_at(roots[i]))
			if still: continue
			if river and source.river.noise_strength>.0:
				var d:Vector3=roots[i]-source.river.noise_at
				d.y=0.
				target+=d.normalized()*.22*source.river.noise_strength*(1.-smoothstep(.0,1.63,d.length()))
			rates[i]+=((target-folds[i])*34.-rates[i]*7.1)*STEP
			folds[i]+=rates[i]*STEP
	_write()

func capture() -> Array:
	return [sim_t,timer,wake,reach,kick,segments.duplicate(),velocities.duplicate(),folds.duplicate(),rates.duplicate()]

func restore(data:Array) -> void:
	if data.is_empty(): return
	sim_t=data[0]
	timer=data[1]
	wake=data[2]
	reach=data[3]
	kick=data[4]
	segments=data[5].duplicate()
	velocities=data[6].duplicate()
	folds=data[7].duplicate()
	rates=data[8].duplicate()
	_write()
