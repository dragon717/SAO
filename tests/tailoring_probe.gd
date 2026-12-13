extends RefCounted
## Audit the high-resolution cut against moving legs, not just solver nodes.
## This is intentionally offline. The game uses texture-filtered interpolation.
var source:=PackedVector3Array()
var grid:=PackedInt32Array()
var fraction:=PackedVector2Array()
var high:=0.
var peak:=Vector3.ZERO
var example:=PackedVector3Array()
var stamp:=-1
var place:=-1
var collider:=-1
var samples:=0
var twin:PackedVector3Array
var width:=9

func build(drape) -> void:
	var surface:Array=drape.coat.mesh.surface_get_arrays(0)
	source=surface[Mesh.ARRAY_VERTEX]
	var uv:PackedVector2Array=surface[Mesh.ARRAY_TEX_UV]
	grid.resize(source.size())
	fraction.resize(source.size())
	width=drape.COLS
	for i in source.size():
		var s:=int(uv[i].x>.5)
		var x:float=clampf((uv[i].x-.025-.5*s)/.45,0.,1.)*(drape.COLS-1)
		var y:float=clampf(uv[i].y,.0,1.)*(drape.ROWS-1)
		var a:=mini(drape.COLS-2,int(x))
		var b:=mini(drape.ROWS-2,int(y))
		grid[i]=drape.PANEL*s+a+b*drape.COLS
		fraction[i]=Vector2(x-a,y-b)
	twin.resize(drape.COUNT)

func sample(drape,n:int) -> void:
	# Read back the same half-float displacements as coat_fall.gdshader.
	# The upper row must stay pinned without any additional shader fade.
	for side in 2:
		for row in drape.ROWS:
			for col in drape.COLS:
				var dx:Color=drape.image.get_pixel(side*drape.COLS+col,row)
				var delta:=Vector3(dx.r,dx.g,dx.b)
				twin[side*drape.PANEL+row*drape.COLS+col]=delta
				if row==0 and not delta.is_zero_approx():
					high=INF
					stamp=n
	var barrier:PackedVector3Array=drape.capsules
	for i in source.size():
		var k:=grid[i]
		var f:=fraction[i]
		var p:=source[i]+twin[k].lerp(twin[k+1],f.x).lerp(twin[k+width].lerp(twin[k+width+1],f.x),f.y)
		samples+=1
		for j in [0,1,3,4]:
			var a:=barrier[j]
			var b:=barrier[j+1]
			var d:=b-a
			var t:=clampf((p-a).dot(d)/d.length_squared(),.0,1.)
			var allowance:float=drape._radius(j,t)-p.distance_to(a+t*d)
			if allowance>high:
				high=allowance
				peak=p
				stamp=n
				place=k
				collider=j
				example=barrier.duplicate()

func report() -> void:
	print("cloth chart tests ",samples," max inside ",high," at frame ",stamp," node ",place," point ",peak)

	if high>.001: print("closest ",collider," limbs ",example)
