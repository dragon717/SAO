extends RefCounted
## Meter-scale folds around the village. The two road axes rise gently through
## the saddles. The rock outcrops share their sites with the elevation function.
const Art=preload("res://scripts/world/art.gd")
const RIDGES:=[
	Vector4(-26.,17.,13.6,6.8),Vector4(-28.,-13.,10.4,6.4),
	Vector4(29.,-21.,11.6,7.9),Vector4(28.,11.,10.4,5.3),
	Vector4(-13.,-39.,14.6,9.2),Vector4(-18.,40.,12.3,6.6),
	Vector4(44.,35.,14.7,10.4),Vector4(-42.,-34.,14.4,12.5),
	Vector4(38.,-43.,13.6,8.8),Vector4(-47.,26.,10.5,7.2)]

static func hills(x:float,z:float,shore:float) -> float:
	if shore<=.64: return 0.
	var p:=Vector2(x,z)
	var radius:=p.length()
	var village:=smoothstep(13.,24.,radius)
	# House and tower foundations and the approach to the bridge remain level.
	village*=smoothstep(5.4,10.2,p.distance_to(Vector2(-12,-19)))
	village*=smoothstep(3.,6.1,p.distance_to(Vector2(8,-15)))
	var upland:=smoothstep(14.,47.,radius)
	var meander:=1.8*sin(z*.14)
	var road:=minf(absf(x-meander),absf(z+4.+1.35*sin(x*.26)))
	var off_path:=smoothstep(1.2,10.,road)
	var rolls:=1.55*sin(x*.22+z*.085)+1.3*cos(z*.24)+.62*sin(x*.34-z*.21)
	var shoulder:=0.
	if village>.0:
		for ridge:Vector4 in RIDGES:
			var delta:=p-Vector2(ridge.x,ridge.y)
			var d2:=delta.length_squared()
			if d2<ridge.z*ridge.z:
				var a:=sqrt(d2)/ridge.z
				shoulder+=ridge.w*(1.-smoothstep(.04,1.,a))
	var detail:=.18*sin(x*.68+z*.4)*cos(z*.71-x*.18)
	var h:=village*(.81+upland*4.2+rolls*(.31+.69*off_path)+shoulder+detail*off_path)
	h+=.72*smoothstep(8.,13.,radius)*off_path*smoothstep(2.,9.,z)
	return maxf(.0,h)*smoothstep(.64,8.+upland*6.,shore)

static func crag(x:float,z:float) -> bool:
	for ridge:Vector4 in RIDGES:
		var d:=Vector2(x-ridge.x,z-ridge.y)
		if d.length_squared()<25.: return true
	return false

static func material(distance:float) -> ShaderMaterial:
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/highlands.gdshader")
	mat.set_shader_parameter("distance_band",distance)
	mat.set_shader_parameter("schist",preload("res://art/world/schist.png"))
	return mat

static func build(land) -> void:
	_bluffs(land)
	for band in 2: _range(land,band)

static func _bluffs(land) -> void:
	var random:=RandomNumberGenerator.new()
	random.seed=218917
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for ridge:Vector4 in RIDGES:
		var bearing:=random.randf_range(.0,TAU)
		var axis:=Vector2(cos(bearing),sin(bearing))
		for k in 23:
			var flank:=k>=7
			var along:=(k-3.)*1.19 if not flank else random.randf_range(-5.1,5.1)
			var center:=Vector2(ridge.x,ridge.y)+axis*along+axis.orthogonal()*random.randf_range(-1.,1.)
			if flank: center+=axis.orthogonal()*random.randf_range(1.6,4.3)*(-1. if k%2==0 else 1.)
			var base:float=land.height_at(center.x,center.y)
			var radius:=random.randf_range(.38,1.29) if flank else random.randf_range(1.24,2.39)
			var height:float=ridge.w*random.randf_range(.32,.82)*(1.-.15*absf(along))
			if flank: height=radius*random.randf_range(.56,1.47)
			var lean:=(axis*(.23+.13*sin(k*3.6))+axis.orthogonal()*.14)*height
			var points:=[]
			var crown:=[]
			const SIDES:=10
			for i in SIDES:
				var a:=TAU*i/SIDES+bearing
				var r:=random.randf_range(.76,1.23)*radius
				points.append(Vector2(sin(a),cos(a))*r)
				crown.append(random.randf_range(-.18,.18)*radius)
			var previous:=[]
			for tier in 6:
				var y:float=[-3.8,-.12,height*.41,height*.81,height,height+.19][tier]
				var width:float=[1.29,1.19,1.07,.83,.63,.045][tier]
				var ring:=[]
				for i in SIDES:
					var offset:Vector2=points[i]*(width+random.randf_range(-.061,.061)*minf(width,1.))+lean*maxf(.0,y/height)
					offset+=axis*(.14 if tier==2 else 0.)
					ring.append(Vector3(center.x+offset.x,base+y+crown[i]+points[i].x*.19,center.y+offset.y))
				if tier>0:
					for i in SIDES:
						var j:=(i+1)%SIDES
						# Godot front faces are clockwise.
						for point:Vector3 in [previous[i],ring[i],previous[j],previous[j],ring[i],ring[j]]:
							st.set_smooth_group(-1)
							st.add_vertex(point)
				previous=ring
			for i in range(1,SIDES-1):
				for point:Vector3 in [previous[0],previous[i+1],previous[i]]:
					st.set_smooth_group(-1)
					st.add_vertex(point)
	st.generate_normals()
	var rocks:=Art.model(land,st.commit(),Vector3.ZERO,material(.0))
	rocks.name="Ridgetops"
	rocks.create_trimesh_collision()

static func _range(land,band:int) -> void:
	# A folded slope with independent depth at each radius. Leave the two
	# river exits and the view of the city open between the peaks.
	const N:=512
	const ROWS:=10
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for row in ROWS+1:
		var u:=float(row)/ROWS
		for i in N+1:
			var a:=TAU*i/N
			var t:=a+.87*band+.024*sin(3.*a+u*6.)
			var summit:=absf(sin(t*3.+.42))*absf(cos(t*4.-1.29))
			var fold:=.153*cos(165.*t+u*13.)+sin(t*18.+u*1.7)+.44*cos(t*47.+u)+.23*sin(t*109.)
			var gap:=smoothstep(.0,.42,absf(cos(a)-.14))
			var h:=(9.+band*14.+summit*(18.+band*24.)+fold*4.8)*lerpf(.32,1.,gap)
			var r:=lerpf(63.+band*36.,101.+band*40.,u)+4.*fold
			var y:=lerpf(-8.,h,pow(u,1.37))+1.28*fold
			if i%3==0: y+=.32*sin(87.*t+u*8.)
			st.add_vertex(Vector3(cos(a)*r,y,sin(a)*r))
			if row<ROWS and i<N:
				var k:=row*(N+1)+i
				for j in [k,k+N+1,k+1,k+1,k+N+1,k+N+2]: st.add_index(j)
	st.generate_normals()
	var mountains:=Art.model(land,st.commit(),Vector3.ZERO,material(float(band+1)))
	mountains.name="Highland%d"%band
	mountains.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
