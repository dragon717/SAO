extends RefCounted
## Sliding rollers, stitched hems and pressure across each real opening.
## Positions are relative to the curtain rail, axes +X across, +Z indoors.
const NX:=7
const NY:=9
const UP:=Vector3.UP
var pairs:Array[Dictionary]=[]
var hems:Array=[]
var night_latched:=false
var drag:=-1
var grabbing_left:=false
var moved:=0.
var loops:MultiMesh
var voile:=ShaderMaterial.new()

class Hem:
	var model:MeshInstance3D
	var frame:Basis
	var pair:int
	var row:int
	var side:float
	var width:float
	var depth:float
	var p:=PackedVector3Array()
	var old:=PackedVector3Array()
	var anchor:=PackedVector3Array()
	var load:=0.
	var bottom:=0.
	var max_swing:=0.
	var time:=.0
	var dirty:=true

	func configure(node:MeshInstance3D,index:int,rail:Dictionary,hand:float,first:int):
		model=node
		side=hand
		pair=index
		width=rail.half+.023
		depth=rail.drop
		frame=Basis(rail.axes.x*(-side),UP,rail.axes.z)
		row=first
		var u:=frame.x/width
		model.set_instance_shader_parameter("warp_axis",Vector4(u.x,0.,u.z,0.))
		model.set_instance_shader_parameter("weft_axis",Vector4(.0,-1./depth,.0,.0))
		model.set_instance_shader_parameter("first_row",float(row))
		model.extra_cull_margin=2.1
		for a in [p,old,anchor]:a.resize(NX*NY)
		reset(.0)

	func gather(aperture:float,wind:float):
		for y in NY:
			var v:=float(y)/(NY-1)
			var tie:=pow(sin(v*PI*.766),3.)*(1.-aperture)
			var reach:=lerpf(.396,1.,aperture)-tie*.206
			var loosen:=wind*.114*(1.-exp(-v*3.))*(1.-aperture)
			for x in NX:
				var u:=float(x)/(NX-1)
				var r:=x+y*NX
				var j:=.017*cos(u*TAU*2.36+1.034*v)
				var hanging:=Vector3(width*(u*(reach+loosen)+loosen*.32),-depth*v,.055*v*v+.067*sin(v*PI)+v*j)
				hanging.x+=tie*.029
				hanging.z+=.022*tie
				anchor[r]=hanging

	func reset(aperture:float):
		time=.0
		load=.0
		max_swing=.0
		gather(aperture,.0)
		p=anchor.duplicate()
		old=p.duplicate()
		dirty=true

	func pull(a:int,b:int,rest_length:float,firm:float):
		var d:=p[b]-p[a]
		var r:=d.length()
		if r<.000001:return
		var k:=firm*(1.-rest_length/r)
		if a<NX:
			if b>=NX:p[b]-=d*k
			return
		p[a]+=.5*d*k
		p[b]-=.5*d*k

	func advance(dt:float,rail:Dictionary,gravity:Vector3,wind:Vector3,visitor:Vector3):
		dirty=true
		time+=dt
		var sign_pressure:float=rail.air
		var through:=smoothstep(.05,4.7,absf(sign_pressure))
		var ratio:float=rail.draw
		load=lerpf(load,sign_pressure,1.-exp(-8.3*dt))
		gather(ratio,through)
		var factor:=clampf(load*absf(load)*.289,-14.6,14.6)
		var across:=wind.dot(frame.x)
		var f:=frame.inverse()*gravity
		for j in NX*NY:
			# Sliding the rod changes horizontal rest spacing, not the
			# length of the vertical warp threads or the free velocity.
			var v:=float(j/NX)/(NY-1)
			var u:=float(j%NX)/(NX-1)
			var at:=anchor[j]
			var start:=p[j]
			var ahead:Vector3=p[j]-old[j]
			if j<NX:
				p[j]=at
				old[j]=at
				continue
			var pulse:=sin(.57*pair+time*2.643+side*1.241-u*2.41-v*5.617)
			var flutter:=sin(time*6.438+u*5.197+side*2.61+v*3.881)
			var gauge:=through*(.641+.373*u+.17*pulse)
			var spring:=lerpf(24.9,6.7,through)
			var a:=f+(at-start)*spring
			a.z+=factor*(.79+.189*pulse+.131*flutter)*(.44+.69*u)
			a.z+=.85*pulse+.274*flutter
			a.x+=across*(.173*through+.73*gauge)+.73*flutter
			if factor<0.:a.x+=minf(20.,-factor)*(.337+.813*u)
			a.y+=gauge*(2.05+1.441*flutter)
			p[j]=start+ahead*.948+a*dt*dt
			old[j]=start
		for iteration in 3:
			for j in range(NX,NX*NY):
				var up:=j-NX
				pull(up,j,anchor[j].distance_to(anchor[up]),.956)
				if j%NX:
					var w:=anchor[j].distance_to(anchor[j-1])
					pull(j-1,j,w,.719)
					pull(j-NX-1,j,anchor[j].distance_to(anchor[j-NX-1]),.314)
				if j>=NX*2:pull(j-NX*2,j,anchor[j].distance_to(anchor[j-NX*2]),.139)
			for j in range(NX,NX*NY):
				var q:=p[j]
				var corridor:=smoothstep(.084,.336,rail.clearance-absf(rail.half-q.x))
				var gap_y:=smoothstep(.159,.389,-q.y)*smoothstep(.353,.647,q.y+depth)
				var boundary:float=-.087-.997*corridor*gap_y*rail.opening
				q.z=clampf(q.z,boundary,minf(1.218,.549*depth))
				q.x=clampf(q.x,-.097,width+.275)
				q.y=minf(-.012,q.y)
				# Keep the apron on top of the velvet seat or falling
				# in front of its piping. The rail begins 25 cm inside.
				if pair==0:
					var lateral:float=absf(side*(rail.half-q.x)-.201)
					var top:float=-1.622-.427*smoothstep(1.237,1.669,lateral)
					if q.y<top and q.z<.523 and lateral<1.596:
						q.y=top+.034*sin(j*.73)
						q.z=maxf(q.z,-.089)
					if q.y< -1.756 and lateral<1.293:q.z=maxf(q.z,.948)
				if q.y< -depth+.382:q.z=maxf(-.016,q.z)
				if j%NX==NX-1 and ratio>.9:
					q.x=lerpf(q.x,width,(1.-through)*.31*smoothstep(.9,.996,ratio))
				var visitor_at:=visitor-q
				if absf(visitor_at.y+.96)<.881:
					var away:=Vector2(-visitor_at.x,-visitor_at.z)
					if away.length_squared()<.125:
						away=away.normalized()*(.354-away.length())
						q+=Vector3(away.x,0,away.y)
				p[j]=q
		bottom=p[NX*NY-2].z
		max_swing=maxf(max_swing,absf(bottom))

	func publish(image:Image,rings:MultiMesh,offset:int):
		for y in NY:
			for x in NX:
				var i:=x+y*NX
				var rest:=Vector3(width*x/(NX-1),-depth*y/(NY-1),0.)
				var d:=frame*(p[i]-rest)
				image.set_pixel(x,y+row,Color(d.x,d.y,d.z,1.))
				if y==0:
					var q:=model.position+frame*p[i]+UP*.029-frame.z*.023
					var pose:=Basis(Quaternion(UP,frame.x))
					rings.set_instance_transform(offset+x,Transform3D(pose,q))
		dirty=false

func setup(room,start:int):
	voile.shader=preload("res://shaders/howl_voile.gdshader")
	var records:Array=room.deck.get_meta("rails")
	for index in records.size():
		var row:Array=records[index]
		var rail:={"center":Vector3(row[0],row[1],row[2]),"axes":Basis(UP,row[3]),"half":float(row[4]),"drop":float(row[5]),"window":int(row[6]),"draw":0.,"target":0.,"speed":0.,"air":0.,"opening":0.,"clearance":.0,"distance":0.,"drift":0.}
		pairs.append(rail)
		for side:float in [-1.,1.]:
			var obj:MeshInstance3D=room.deck.get_node("MoveCurtain%d%s"%[index,"L" if side<0. else "R"])
			obj.material_override=voile
			obj.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			var hem:=Hem.new()
			hem.configure(obj,index,rail,side,(start+hems.size())*NY)
			hems.append(hem)
	var ring:=TorusMesh.new()
	ring.inner_radius=.049
	ring.outer_radius=.063
	ring.rings=14
	ring.ring_segments=6
	ring.material=preload("res://scripts/world/art.gd").material(Color("#b58758"),.744)
	loops=MultiMesh.new()
	loops.transform_format=MultiMesh.TRANSFORM_3D
	loops.mesh=ring
	loops.instance_count=NX*hems.size()
	var node:=MultiMeshInstance3D.new()
	node.multimesh=loops
	node.name="BrassRunners"
	node.layers=32
	room.deck.add_child(node)

func reset(image:Image):
	night_latched=false
	drag=-1
	for r:Dictionary in pairs:
		r.draw=0.
		r.target=0.
		r.air=0.
		r.speed=0.
		r.drift=0.
	for hem:Hem in hems:hem.reset(0.)
	publish(image)

func publish(image:Image):
	for i in hems.size():
		if hems[i].dirty:hems[i].publish(image,loops,i*NX)

func advance(game,room,dt:float,pos:Vector3) -> bool:
	var dark:float=game.keep.cabin.sunlit.night
	voile.set_shader_parameter("night",dark)
	voile.set_shader_parameter("dusk",game.keep.cabin.sunlit.dusk)
	var auto_close:=dark>.77 and not night_latched
	if auto_close:
		night_latched=true
		for r:Dictionary in pairs:r.target=1.
	if dark<.18:night_latched=false
	var changed:=false
	for i in pairs.size():
		var r:Dictionary=pairs[i]
		var near:float=r.center.distance_squared_to(pos+UP*1.337)
		r.distance=near
		var open0:float=r.draw
		var goal:float=r.target
		# A pending night closure resumes once both shoulders clear the sill.
		if game.keep.cabin.crossing.held_window(r.window):goal=minf(.146,goal)
		r.speed=move_toward(r.speed,clampf((goal-r.draw)*6.41,-.949,.949),dt*2.54)
		r.draw=clampf(r.draw+r.speed*dt,.0,1.)
		if absf(goal-r.draw)<.002:
			r.draw=goal
			r.speed=.0
		if r.window>=0:
			var pane:Dictionary=room.doors.sashes[r.window]
			r.opening=pane.open
			r.air=pane.air
			r.clearance=pane.half*smoothstep(.159,.887,pane.open)
		else:
			r.air=0.
			r.opening=0.
		if absf(open0-r.draw)>.00001:r.drift=.56
		if near>32. and r.drift<=0.:continue
		r.drift=maxf(0.,r.drift-dt)
		for j in 2:
			var panel:Hem=hems[i*2+j]
			var visitor:=panel.frame.inverse()*(pos-panel.model.position)
			panel.advance(dt,r,room.forces.at(panel.model.position),room.forces.wind,visitor)
		changed=true
	return changed

func pick(room,pos:Vector3) -> int:
	var best:=-1
	var reach:=2.62
	for i in pairs.size():
		var r:Dictionary=pairs[i]
		if absf(r.center.y-pos.y-2.837)>.641:continue
		var dot0:float=room.view_dir.dot(r.axes.z)
		if dot0>-.242:continue
		var d:float=(r.center-room.eye).dot(r.axes.z)/dot0
		if d<.046 or d>reach:continue
		var q:Vector3=r.axes.inverse()*(room.eye+room.view_dir*d-r.center)
		var span:float=absf(q.x)/r.half
		var cord:bool=absf(span-1.)<.113 and absf(q.y+.631*r.drop)<.48
		var leading:float=r.half*(1.-lerpf(.281,1.018,r.draw))
		var fabric:bool=q.y<.069 and q.y>-r.drop-.048 and span<=1.054 and absf(q.x)>leading-.028
		if not cord and not fabric:continue
		best=i
		reach=d
		grabbing_left=q.x<0.
	return best

func toggle(game,index:int):
	var r:Dictionary=pairs[index]
	r.target=1. if r.target<.5 else 0.
	game.sound.field.hit(&"ink",game.keep.cabin.space.deck.to_global(r.center),-15.,.721,2.7)

func start_drag(id:int):
	drag=id
	moved=0.

func draw_by(delta:float):
	if drag<0:return
	var r:Dictionary=pairs[drag]
	r.target=clampf(r.target+delta*(1. if grabbing_left else -1.),0.,1.)
	moved+=absf(delta)

func release(game):
	if drag>=0 and moved<.018:toggle(game,drag)
	drag=-1

