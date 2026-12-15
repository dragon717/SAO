extends RefCounted
## Fixed-step shallow surface with capillary dispersion. Called by the
## river and the porcelain tub, each with its own spacing, boundary and
## stable step. The returned rows cover the remaining moving surface.
static func integrate(h:PackedFloat32Array,v:PackedFloat32Array,curvature:PackedFloat32Array,
		wet:PackedByteArray,blocked:PackedByteArray,width:int,rows:int,
		first:int,last:int,cell:float,dt:float,speed:float,tension:float,
		retention:float,limit:float) -> Vector2i:
	var start:=rows
	var end:=-1
	for row in range(first,last+1):
		for i in range(row*width+1,row*width+width-1):
			if wet[i]==0 or blocked[i]!=0:continue
			curvature[i]=(h[i-1]+h[i+1]+h[i-width]+h[i+width]-4.*h[i])/(cell*cell)
	for row in range(first,last+1):
		var moving:=false
		for i in range(row*width+1,row*width+width-1):
			if wet[i]==0 or blocked[i]!=0:continue
			var lap:=curvature[i]
			var fourth:=(curvature[i-1]+curvature[i+1]+curvature[i-width]+curvature[i+width]-4.*lap)/(cell*cell)
			v[i]=(v[i]+dt*(speed*speed*lap-tension*fourth))*retention
			h[i]=clampf(h[i]+v[i]*dt,-limit,limit)
			if absf(h[i])>.00006 or absf(v[i])>.0012:moving=true
		if moving:
			start=mini(start,row)
			end=row
		else:
			for i in range(row*width,row*width+width):
				h[i]=0.
				v[i]=0.
				curvature[i]=0.
	return Vector2i(start,end)
