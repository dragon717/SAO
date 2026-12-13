extends RefCounted
## Height and vertical speed on a 20 cm grid wrapped along the channel.
## Ice and dry banks pin the surface. Only rows reached by a wave are stepped.
const W:=33
const L:=641
const CELL:=.2
const STEP:=1./40.
const SPEED:=2.12
# Effective capillary dispersion at this resolution. Exaggerated for visible crests.
const TENSION:=.026
var h:=PackedFloat32Array()
var v:=PackedFloat32Array()
var curvature:=PackedFloat32Array()
var wet:=PackedByteArray()
var blocked:=PackedByteArray()
var material:ShaderMaterial
var surface:ImageTexture
var row_start:=L
var row_end:=-1
var carry:=0.
var last_feet:Variant
var last_tips:Dictionary={}
var body_contacts:Dictionary={}
var tension:=TENSION
var noise_strength:=0.
var noise_at:=Vector3.ZERO

func setup(land,water:ShaderMaterial) -> void:
	material=water
	for buffer in [h,v,curvature,wet,blocked]: buffer.resize(W*L)
	for row in L:
		var z:=row*CELL-64.
		var center:float=land.stream_x(z)
		for col in W:
			wet[row*W+col]=int(land.shore(center+col*CELL-3.2,z)<-.012)
	surface=ImageTexture.create_from_image(_image())
	material.set_shader_parameter("heights",surface)

func _image() -> Image:
	return Image.create_from_data(W,L,false,Image.FORMAT_RF,h.to_byte_array())

func index_at(land,p:Vector3) -> int:
	var col:=roundi((p.x-land.stream_x(p.z)+3.2)/CELL)
	var row:=roundi((p.z+64.)/CELL)
	return row*W+col if col>=1 and col<W-1 and row>=1 and row<L-1 else -1

func depth(land,p:Vector3) -> float:
	if absf(p.x-land.stream_x(p.z))>3.2 or land.shore(p.x,p.z)>=0.: return 0.
	if land.ice_tiles.has(land.cell_at(p)): return 0.
	var i:=index_at(land,p)
	return maxf(0.,land.WATER_Y+(h[i] if i>=0 else 0.)-p.y)

func flow(land,p:Vector3) -> Vector3:
	var slope:float=(land.stream_x(p.z+.1)-land.stream_x(p.z-.1))*5.
	return Vector3(slope,0,1).normalized()*lerpf(.09,.54,smoothstep(.0,1.7,-land.shore(p.x,p.z)))

func freeze_cell(land,cell:Vector2i,frozen:bool) -> void:
	var first:=maxi(1,cell.y*5)
	for row in range(first,mini(L-1,cell.y*5+5)):
		var x0:float=land.stream_x(row*CELL-64.)-3.2
		for col in W:
			if floori(x0+col*CELL)+64!=cell.x: continue
			var i:=row*W+col
			blocked[i]=int(frozen)
			if frozen:
				h[i]=0.
				v[i]=0.
				curvature[i]=0.

func disturb(land,p:Vector3,power:float,radius:=.32) -> bool:
	var idx:=index_at(land,p)
	if idx<0 or wet[idx]==0 or blocked[idx]!=0 or land.ice_tiles.has(land.cell_at(p)): return false
	var loudness:=minf(1.,absf(power)*(.14+.26*radius))
	if loudness>=noise_strength:
		noise_strength=loudness
		noise_at=p
	var r:=clampi(ceili(radius/CELL),1,8)
	@warning_ignore("integer_division")
	var y:=idx/W
	var x:=idx%W
	for row in range(maxi(1,y-r),mini(L-1,y+r+1)):
		for col in range(maxi(1,x-r),mini(W-1,x+r+1)):
			var j:=row*W+col
			if wet[j]==0 or blocked[j]!=0: continue
			var d:=Vector2(col-x,row-y).length()*CELL/radius
			if d>1.: continue
			v[j]=clampf(v[j]+power*(1.-smoothstep(.0,1.,d)),-2.8,2.8)
	row_start=maxi(1,mini(row_start,y-r-1))
	row_end=mini(L-2,maxi(row_end,y+r+1))
	return true

func _integrate() -> void:
	var first:=maxi(1,row_start-2)
	var last:=mini(L-2,row_end+2)
	var start:=L
	var end:=-1
	for row in range(first,last+1):
		for i in range(row*W+1,row*W+W-1):
			if wet[i]==0 or blocked[i]!=0: continue
			curvature[i]=(h[i-1]+h[i+1]+h[i-W]+h[i+W]-4.*h[i])/(CELL*CELL)
	for row in range(first,last+1):
		var moving:=false
		for i in range(row*W+1,row*W+W-1):
			if wet[i]==0 or blocked[i]!=0: continue
			var lap:=curvature[i]
			var fourth:=(curvature[i-1]+curvature[i+1]+curvature[i-W]+curvature[i+W]-4.*lap)/(CELL*CELL)
			v[i]=(v[i]+STEP*(SPEED*SPEED*lap-tension*fourth))*.948
			h[i]=clampf(h[i]+v[i]*STEP,-.11,.11)
			# Retire sub-pixel motion below 0.06 mm and 1.2 mm/s.
			if absf(h[i])>.00006 or absf(v[i])>.0012: moving=true
		if moving:
			start=mini(start,row)
			end=row
		else:
			for i in range(row*W,row*W+W):
				h[i]=0.
				v[i]=0.
				curvature[i]=0.
	row_start=start
	row_end=end

func advance(dt:float) -> void:
	noise_strength=move_toward(noise_strength,0.,dt*.54)
	if row_end<row_start: return
	carry=minf(carry+dt,STEP*4.)
	if carry<STEP: return
	while carry>=STEP and row_start<=row_end:
		carry-=STEP
		_integrate()
	if row_start>row_end: carry=0.
	surface.update(_image())

func feet(land,p:Vector3,impact:float) -> void:
	if depth(land,p)<.012:
		last_feet=null
		return
	if last_feet==null or last_feet.distance_to(p)>.36:
		disturb(land,p,-clampf(.45+impact*.14,.45,2.4),.42)
		last_feet=p

func finger(land,key:StringName,p:Variant,dt:float) -> void:
	if p==null or absf(p.y-land.WATER_Y)>.25 or land.shore(p.x,p.z)>=0.:
		last_tips.erase(key)
		return
	if last_tips.has(key):
		var before:Vector3=last_tips[key]
		var step:=before.distance_to(p)
		if step<=.18 and step>.001 and minf(before.y,p.y)<=land.WATER_Y+.015 and maxf(before.y,p.y)>=land.WATER_Y-.075:
			disturb(land,p,clampf(step/maxf(.005,dt),0.,2.)*(-.32 if p.y<before.y else .19),.26)
	last_tips[key]=p

func buoyancy(land,ruins,dt:float) -> void:
	var contacts:={}
	for i:int in ruins.loose:
		var piece:RigidBody3D=ruins.pieces[i]
		if piece.freeze or piece.sleeping or ruins.hidden.has(i): continue
		var size:Vector3=ruins.dimensions[i]
		var span:=maxf(.12,absf(piece.basis.x.y)*size.x+absf(piece.basis.y.y)*size.y+absf(piece.basis.z.y)*size.z)
		var foot:=piece.position-Vector3.UP*span*.5
		var fraction:=clampf(depth(land,foot)/span,0.,1.)
		if fraction<=0.: continue
		contacts[i]=true
		var wood:bool=ruins.materials[i] in [ruins.wood,ruins.trim]
		var lift:=Vector3.UP*(15.4 if wood else 4.2)
		var relative:=piece.linear_velocity-flow(land,foot)
		var drag:=relative*minf(8.,2.3+relative.length()*.82)
		piece.apply_central_force((lift-drag)*piece.mass*fraction)
		piece.apply_torque(-piece.angular_velocity*piece.mass*fraction*.16)
		if not body_contacts.has(i) and relative.y<-.25:
			disturb(land,foot,-minf(2.6,-relative.y*.48),clampf(size.length()*.23,.28,.7))
		elif fraction<1. and relative.length_squared()>.64:
			disturb(land,foot,-minf(4.,relative.length())*dt,.32)
	body_contacts=contacts

func capture() -> Dictionary:
	if row_start>row_end: return {}
	return {"start":row_start,"end":row_end,"h":h.slice(row_start*W,(row_end+1)*W),
		"v":v.slice(row_start*W,(row_end+1)*W),"carry":carry}

func restore(frame:Dictionary) -> void:
	noise_strength=0.
	h.fill(0.)
	v.fill(0.)
	curvature.fill(0.)
	last_tips.clear()
	body_contacts.clear()
	last_feet=null
	row_start=frame.get("start",L)
	row_end=frame.get("end",-1)
	carry=frame.get("carry",0.)
	for i in range(row_start*W,(row_end+1)*W):
		h[i]=frame.h[i-row_start*W]
		v[i]=frame.v[i-row_start*W]
	surface.update(_image())
