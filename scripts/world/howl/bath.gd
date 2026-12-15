extends RefCounted
## Fixed step, physical height + velocity, capillary dispersion and caustics
## are shared with the river. Dry cells make an elliptical pinned boundary.
const Wave=preload("res://scripts/world/capillary.gd")
const Strands=preload("res://scripts/world/howl/strands.gd")
const CENTER=Vector3(-4.814,4.069,-3.825)
const RX:=.909
const RZ:=.487
const W:=65
const L:=37
const CELL:=.03125
const STEP:=1./90.
const SPEED:=1.23
const SURFACE_TENSION:=.000085
const UP:=Vector3.UP
const FLOOR:=3.45
const MAX_LEVEL:=.052
const DROPS:=20
var h:=PackedFloat32Array()
var v:=PackedFloat32Array()
var curvature:=PackedFloat32Array()
var wet:=PackedByteArray()
var blocked:=PackedByteArray()
var material:=ShaderMaterial.new()
var water:MeshInstance3D
var surface:ImageTexture
var drops:=Strands.new()
var streams:=Strands.new()
var splashes:Array[Dictionary]=[]
var petals:Array[Dictionary]=[]
var taps:Array[Node3D]=[]
var nozzles:Array[Vector3]=[]
var pressure:=0.
var spill:=0.
var incoming:=0.
var level:=0.
var active:=0.
var carry:=0.
var cut_time:=-5.
var start_time:=-5.
var clock:=0.
var last_tip:Dictionary={}
var deck:Node3D
var tilt:=Vector2.ZERO
var slope_speed:=Vector2.ZERO
var rnd:=RandomNumberGenerator.new()
var contacts:=0
var gravity:=Vector3.DOWN*9.81
var hand_point:=CENTER
var hand_time:=-1.

func setup(room,game):
	deck=room.deck
	for arr in [h,v,curvature,wet,blocked]:arr.resize(W*L)
	for j in L:
		for i in W:
			var r:=Vector2((i-32)*CELL/RX,(j-18)*CELL/RZ)
			wet[j*W+i]=int(r.length_squared()<1.)
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const SIDES=112
	const ROWS=37
	for j in ROWS+1:
		var r:=j/float(ROWS)
		for i in SIDES:
			var a:=TAU*i/SIDES
			var q:=Vector3(RX*r*cos(a),0.,RZ*r*sin(a))
			st.set_normal(UP)
			st.set_uv(Vector2(.5+q.x/(W*CELL),.5+q.z/(L*CELL)))
			st.set_uv2(Vector2(1.-r,0.))
			st.add_vertex(q)
			if j>0:
				var n:=j*SIDES+i
				var m:=j*SIDES+(i+1)%SIDES
				for idx in [n-SIDES,n,m,n-SIDES,m,m-SIDES]:st.add_index(idx)
	water=MeshInstance3D.new()
	water.mesh=st.commit()
	water.name="SpringWater"
	water.layers=32
	water.extra_cull_margin=.317
	water.position=CENTER
	water.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	material.shader=preload("res://shaders/howl_pool.gdshader")
	surface=ImageTexture.create_from_image(image())
	material.set_shader_parameter("caustic",game.land.river.material.get_shader_parameter("caustic"))
	material.set_shader_parameter("heights",surface)
	material.set_shader_parameter("step_m",CELL)
	material.set_shader_parameter("dimensions",Vector2(W,L))
	water.material_override=material
	deck.add_child(water)
	var wet_mat:=ShaderMaterial.new()
	wet_mat.shader=preload("res://shaders/howl_wet.gdshader")
	streams.install(deck,"RoseJets",DROPS*12,wet_mat)
	drops.install(deck,"Spray",384,wet_mat,true)
	for i in DROPS:
		var a:=i*2.391
		nozzles.append(room.pins.shower+Vector3(-cos(a),0.,-sin(a))*.028*sqrt(i))
	for i in 9:
		var m:Node3D=deck.get_node("MovePetal%d"%i)
		petals.append({"leaf":m,"rest":m.transform,"velocity":Vector2.ZERO})
	for i in 2:taps.append(deck.get_node("MoveMixer"+str(i)))
	reset()

func image() -> Image:
	return Image.create_from_data(W,L,false,Image.FORMAT_RF,h.to_byte_array())

func reset():
	rnd.seed=122077
	h.fill(0.)
	v.fill(0.)
	curvature.fill(0.)
	surface.update(image())
	active=0.
	pressure=0.
	clock=0.
	cut_time=-5.
	start_time=-5.
	level=0.
	spill=0.
	incoming=0.
	tilt=Vector2.ZERO
	slope_speed=Vector2.ZERO
	hand_time=-1.
	carry=0.
	contacts=0
	for petal in petals:
		petal.leaf.transform=petal.rest
		petal.velocity=Vector2.ZERO
	for tap in taps:tap.rotation.y=0.
	stop()

func stop():
	splashes.clear()
	drops.reset()
	streams.reset()
	last_tip.clear()
	hand_time=-1.
	pressure=0.
	start_time=-5.
	cut_time=-5.

func index(p:Vector3) -> int:
	var q:=p-CENTER
	if Vector2(q.x/RX,q.z/RZ).length_squared()>=1.:return -1
	return (roundi(q.z/CELL)+18)*W+roundi(q.x/CELL)+32

func height(p:Vector3) -> float:
	var idx:=index(p)
	return CENTER.y+level+(h[idx] if idx>=0 else 0.)+tilt.dot(Vector2(p.x-CENTER.x,p.z-CENTER.z))

func disturb(p:Vector3,velocity:float,radius:float):
	var idx:=index(p)
	if idx<0 or not wet[idx]:return
	var n:=ceili(radius/CELL)
	var row:=idx/W
	var col:=idx%W
	for y in range(maxi(row-n,1),mini(row+n+1,L-1)):
		for x in range(maxi(col-n,1),mini(col+n+1,W-1)):
			var k:=y*W+x
			if not wet[k]:continue
			var d:=Vector2(float(x-col),float(y-row)).length()*CELL/radius
			if d<=1.:v[k]=clampf(v[k]+velocity*(1.-smoothstep(.0,1.,d)),-1.37,1.37)
	active=4.7

func splash(p:Vector3,n:int):
	for i in n:
		if splashes.size()>=106:break
		var a:=rnd.randf_range(0.,TAU)
		splashes.append({"p":p+UP*.005,"v":Vector3(cos(a)*.266,rnd.randf_range(.344,1.464),sin(a)*.266),"size":rnd.randf_range(.0021,.0062)})

func touch(p:Vector3):
	hand_point=p
	hand_time=0.
	disturb(p,-.936,.169)
	splash(p,14)

func finger(key:StringName,global:Variant,dt:float):
	if global==null:
		last_tip.erase(key)
		return
	var p:=deck.to_local(global)
	if index(p)<0 or absf(p.y-height(p))>.239:
		last_tip.erase(key)
		return
	if last_tip.has(key):
		var previous:Vector3=last_tip[key]
		var dp:=p-previous
		if dp.length()<.181 and dp.length()>.0005 and minf(previous.y,p.y)<=height(p)+.022:
			disturb(p,clampf(dp.length()/maxf(.004,dt),0.,2.21)*(-.171 if dp.y<0. else .113),.103)
	last_tip[key]=p

func trajectory(p:Vector3,velocity:Vector3,t:float) -> Vector3:
	return p+velocity*t+gravity*(.5*t*t)

func shower(dt:float,on:bool):
	var prev:float=pressure
	pressure=move_toward(pressure,float(on),dt*(3.68 if on else 5.63))
	if prev==0. and pressure>.0:start_time=clock
	if prev>0. and pressure==0.:cut_time=clock
	streams.start()
	drops.start()
	if pressure>0. or clock-cut_time<.60:
		for i in DROPS:
			var root:=nozzles[i]
			var out:=Vector3(root.x-nozzles[0].x,0.,root.z-nozzles[0].z)
			var speed:=out*.865-UP*(1.091+.17*sin(i*1.11)+.07*cos(clock*3.))
			var dt_hit:float=(-speed.y-sqrt(speed.y*speed.y+2.*absf(gravity.y)*(root.y-CENTER.y-level)))/gravity.y
			var hit:=trajectory(root,speed,dt_hit)
			dt_hit+=clampf((height(hit)-hit.y)/(speed.y+gravity.y*dt_hit),-.036,.036)
			hit=trajectory(root,speed,dt_hit)
			var a:=maxf(0.,clock-cut_time) if pressure<=.0 else 0.
			var b:=minf(dt_hit,clock-start_time)
			if b<=a:continue
			var spray_t:=minf(b,.24+.045*sin(i*.941))
			if spray_t>a:
				var pt:=trajectory(root,speed,a)
				for j in 7:
					var age:=lerpf(a,spray_t,(j+1.)/7.)
					var q:=trajectory(root,speed,age)
					streams.line(pt,q,.0034-.00143*age/dt_hit)
					pt=q
			for j in 11:
				var t:float=.18+fposmod((clock+.1238*i)*3.733+j/11.,1.)*.319
				if t>a and t<b:
					var p:=trajectory(root,speed,t)
					drops.dot(p,.00275,(speed+gravity*t)*.0021)
			if b>=dt_hit and a<dt_hit and index(hit)>=0:
				contacts+=1
				var dose:=dt*.0081/DROPS
				incoming+=dose
				level+=dose
				if level>MAX_LEVEL:
					spill+=level-MAX_LEVEL
					level=MAX_LEVEL
				if rnd.randf()<dt*23.:
					disturb(hit,-rnd.randf_range(.061,.154),.062)
					if rnd.randf()<.36:splash(hit,1)
	for i in range(splashes.size()-1,-1,-1):
		var bead:=splashes[i]
		bead.p=trajectory(bead.p,bead.v,dt)
		bead.v+=gravity*dt
		if bead.p.y<height(bead.p) or index(bead.p)<0:
			splashes.remove_at(i)
		else:drops.dot(bead.p,bead.size,bead.v*.0045)
	streams.finish()
	drops.finish()

func update(game,room,dt:float,pos:Vector3):
	clock+=dt
	var near:=pos.distance_squared_to(CENTER)<14.
	if not near and not room.faucet and active==0. and pressure==0. and clock-cut_time>.71:return
	gravity=room.forces.at(CENTER)
	var target:=Vector2(gravity.x,gravity.z).limit_length(.75)*.051
	slope_speed+=((target-tilt)*48.-slope_speed*5.6)*dt
	tilt=(tilt+dt*slope_speed).limit_length(.043)
	for i in 2:taps[i].rotation.y=(1.-2.*i)*pressure*2.42
	shower(dt,room.faucet)
	if hand_time>=0.:
		hand_time+=dt
		if hand_time<.671:
			var q:=hand_point+Vector3(.234*sin(hand_time*6.4),0.,.072*sin(hand_time*9.33))
			disturb(q,.135*sin(hand_time*12.76),.121)
		else:hand_time=-1.
	if near and game.xr_active():
		for hand in [game.xr.action_hand,game.xr.support_hand]:
			finger(hand.tracker,game.xr.hands.hand_point(hand),dt)
	if active>0.:
		active=maxf(0.,active-dt)
		carry=minf(carry+dt,STEP*6.)
		while carry>=STEP:
			carry-=STEP
			Wave.integrate(h,v,curvature,wet,blocked,W,L,1,L-2,CELL,STEP,SPEED,SURFACE_TENSION,.965,.049)
		if active==0.:
			h.fill(0.)
			v.fill(0.)
			curvature.fill(0.)
		surface.update(image())
	for i in petals.size():
		var petal:=petals[i]
		var leaf:Node3D=petal.leaf
		var q:=leaf.position
		var idx:=index(q)
		var gradient:=tilt
		if idx>=0:gradient+=Vector2(h[idx+1]-h[idx-1],h[idx+W]-h[idx-W])/(2.*CELL)
		var speed:Vector2=petal.velocity
		speed+=(-gradient*1.474+Vector2(sin(.781*clock+i),cos(.633*clock-i))*.008-speed*2.219)*dt
		q+=Vector3(speed.x,0.,speed.y)*dt
		var offset:=Vector2((q.x-CENTER.x)/.776,(q.z-CENTER.z)/.428)
		if offset.length()>1.:
			offset=offset.normalized()
			q.x=CENTER.x+.776*offset.x
			q.z=CENTER.z+.428*offset.y
			speed*=.039
		q.y=height(q)+.004
		petal.velocity=speed
		leaf.position=q
		leaf.basis=Basis(Quaternion(UP,Vector3(-gradient.x,1.,-gradient.y).normalized()))*petal.rest.basis
	material.set_shader_parameter("world_time",clock)
	material.set_shader_parameter("warm",room.heat)
	material.set_shader_parameter("fill",level)
	material.set_shader_parameter("tilt",tilt)
	material.set_shader_parameter("evening",game.keep.cabin.sunlit.dusk)
	material.set_shader_parameter("sun_ray",game.keep.cabin.sunlit.last_light)
	material.set_shader_parameter("strength",game.keep.cabin.sunlit.strength)

