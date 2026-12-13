extends RefCounted
## Grow stable bundles from the authored mesh, including the pale bib and
## chevrons, rather than covering it with repeated shells or a UV sine wave.
static func chart(p:Vector3,boar:bool) -> Vector2:
	return Vector2(fposmod(.5+atan2(p.x,p.z)/TAU,1.),clampf(p.y+.5 if boar else p.y/2.665,.0,1.))

static func _locks(fine:bool) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for j in (5 if fine else 3):
		var a:=j*2.39996
		var x:=Vector3(cos(a),sin(a),.0)
		var root:=x*(.22+.17*sin(j*5.1))
		var side:=Vector3(-x.y,x.x,0.)*(.129 if fine else .27)
		var mid:=root+x*.078+Vector3.FORWARD*-.53
		var tip:=root+x*.23+Vector3.BACK*(.87+.16*cos(j*2.05))
		for vertex in ([root-side,root+side,mid+side*.7,root-side,mid+side*.7,mid-side*.7,mid-side*.7,mid+side*.7,tip] if fine else [root-side,root+side,tip]):
			st.set_normal(Vector3.UP)
			st.set_uv(Vector2(vertex.z,float(j)/5.))
			st.add_vertex(vertex)
	st.index()
	return st.commit()

static func _tip_mesh(crystal:bool) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	if not crystal:
		# Two thin crossed plumes stay attached to a specific guard hair.
		for side in 2:
			for k in 4:
				for j in 2:
					st.set_uv(Vector2(j,k/3.))
					st.set_normal(Vector3.UP)
					st.add_vertex(Vector3(j-.5,k/3.,side))
				if k:
					for index:int in [0,1,2,2,1,3]: st.add_index(8*side+(k-1)*2+index)
		return st.commit()
	for j in 5:
		var q:=Vector3(cos(j*TAU/5.),sin(j*TAU/5.),0.)
		var r:=q.rotated(Vector3.BACK,TAU/5.)
		var a:=q*.43
		var b:=r*.43
		for pt:Vector3 in [a,b,Vector3.BACK+q*.11,a,Vector3.FORWARD*.45,b]:
			st.set_uv(Vector2(q.x,pt.z))
			st.set_normal((q+Vector3.BACK*.4).normalized())
			st.add_vertex(pt)
	return st.commit()

# Hidden roots from the torso must not grow through the overlying bib.
static func _under_bib(p:Vector3) -> bool:
	const EDGE:=[Vector2(.116,.12),Vector2(.167,.347),Vector2(.318,.534),Vector2(.52,.64),Vector2(.746,.675),Vector2(.945,.665),Vector2(1.164,.621),Vector2(1.354,.537),Vector2(1.493,.429),Vector2(1.583,.29),Vector2(1.62,.143),Vector2(1.625,.012)]
	if p.z<.1: return false
	for k in range(1,EDGE.size()):
		var a:Vector2=EDGE[k-1]
		var b:Vector2=EDGE[k]
		if p.y<a.x or p.y>b.x: continue
		return absf(p.x)<lerpf(a.y,b.y,inverse_lerp(a.x,b.x,p.y))+.012
	return false

static func make(mesh:Mesh,boar:bool) -> Array[MultiMesh]:
	var arrays:=mesh.surface_get_arrays(0)
	var vertices:PackedVector3Array=arrays[Mesh.ARRAY_VERTEX]
	var normals:PackedVector3Array=arrays[Mesh.ARRAY_NORMAL]
	var indices:PackedInt32Array=arrays[Mesh.ARRAY_INDEX]
	var colors:Variant=arrays[Mesh.ARRAY_COLOR]
	var random:=RandomNumberGenerator.new()
	random.seed=8083 if boar else 5159
	var total:=0.
	var cdf:=PackedFloat32Array()
	var keep:=PackedInt32Array()
	for k in range(0,indices.size(),3):
		var v:=vertices[indices[k]]
		if not boar and colors!=null:
			var color:Color=colors[indices[k]]
			if color.r<.117 or (color.r>.41 and color.g<.7): continue
		var area:float=(vertices[indices[k+1]]-v).cross(vertices[indices[k+2]]-v).length()*.5
		if area<.000001: continue
		total+=area
		cdf.append(total)
		keep.append(k)
	var count:=4800 if boar else 17200
	var layers:Array[MultiMesh]=[]
	for i in 4:
		var multi:=MultiMesh.new()
		multi.transform_format=MultiMesh.TRANSFORM_3D
		multi.use_colors=true
		multi.use_custom_data=true
		multi.mesh=_locks(i==0) if i<2 else _tip_mesh(i==2)
		multi.instance_count=[count,count/4,count/6,count/28][i]
		layers.append(multi)
	for i in count:
		var k:=keep[mini(keep.size()-1,cdf.bsearch(random.randf()*total))]
		var a:=indices[k]
		var b:=indices[k+1]
		var c:=indices[k+2]
		var u:=sqrt(random.randf())
		var v:=random.randf()
		var p:=vertices[a].lerp(vertices[b].lerp(vertices[c],v),u)
		var n:=normals[a].lerp(normals[b].lerp(normals[c],v),u).normalized()
		if n.is_zero_approx(): n=Vector3.UP
		var comb:=Vector3(0,-.38,1.) if boar else Vector3(p.x*.24,-1.,-.24)
		var tangent:=comb.slide(n)
		if tangent.length_squared()<.001: tangent=Vector3.RIGHT.slide(n)
		tangent=tangent.normalized().rotated(n,random.randf_range(-.29,.29))
		var strand:=(n*random.randf_range(.47,.84)+tangent).normalized()
		var width:=(.038 if boar else .021)*random.randf_range(.58,1.31)
		var length:=(.079 if boar else .054)*random.randf_range(.63,1.39)
		if not boar and p.y>1.60 and p.z>.15:
			length*=.37
			width*=.64
		var color:Color=colors[a] if colors!=null else Color(.12,.057,.035)
		if not boar:
			if color.r>.226 and color.r<.30 and _under_bib(p):
				length=.001
				width=.001
			if color.r<.22: length*=.48
			if p.y>1.67 and p.z>.195 and absf(p.x)<.391:
				length*=.13
				width*=.21
		var uv:=chart(p,boar)
		var side:=n.cross(strand).normalized()
		var seed_:=random.randf()
		for j in 4:
			if i>=layers[j].instance_count: continue
			var w:=width*(1.23 if j==1 else 1.)
			var basis:=Basis(side*w,strand.cross(side)*w,strand*length)
			layers[j].set_instance_transform(i,Transform3D(basis,p-n*.0025))
			layers[j].set_instance_color(i,color)
			layers[j].set_instance_custom_data(i,Color(uv.x,uv.y,seed_,random.randf()))
	return layers
