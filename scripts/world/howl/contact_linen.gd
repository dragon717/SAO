extends RefCounted
## Cloth resting across a support. Each node follows the material's UV
## through the bend. Two equal heights can lie on opposite sides of a rim.
const W:=9
const H:=25
const N:=W*H
const UP:=Vector3.UP
const End=preload("res://scripts/gameplay/cloth/cloth_neural.gd")
const NAMES:={"MoveTowel":"拂动浴巾","MoveBlanket":"掀起沙发巾","MoveRunner":"拂动桌布"}
var panels:Array=[]
var data:Image
var field:ImageTexture
var active:=-1
var grab:=-1
var age:=-1.
var touches:=0
var target:=Vector3.ZERO

class Drape:
	var model:MeshInstance3D
	var row:int
	var rest:=PackedVector3Array()
	var normals:=PackedVector3Array()
	var p:=PackedVector3Array()
	var previous:=PackedVector3Array()
	var supports:=PackedVector3Array()
	var flex:=PackedFloat32Array()
	var allowance:=PackedFloat32Array()
	var pairs:=PackedInt32Array()
	var lengths:=PackedFloat32Array()
	var weights:=PackedFloat32Array()
	var optimizer:=End.new()
	var learned:=true
	var settle:=.0
	var max_shift:=.0
	var peak:=.0
	var wet:=false
	var mass:=1.
	var drag:=.94
	var touch_index:=-1

	func join(a:int,b:int,k:float):
		if flex[a]+flex[b]==0.:return
		pairs.append(a)
		pairs.append(b)
		lengths.append(rest[a].distance_to(rest[b]))
		weights.append(k/(flex[a]+flex[b]))

	func build(node:MeshInstance3D,r:Dictionary,index:int):
		row=index*H
		model=node
		model.extra_cull_margin=.57
		model.set_instance_shader_parameter("cloth_row",float(row))
		assert(r.nx==W and r.ny==H)
		mass=clampf(r.thickness/.008,.61,1.7)
		wet=node.name=="MoveTowel"
		drag=.942 if wet else .969 if node.name=="MoveRunner" else .92
		for i in N:
			var a:=3*i
			rest.append(Vector3(r.p[a],r.p[a+1],r.p[a+2]))
			normals.append(Vector3(r.n[a],r.n[a+1],r.n[a+2]).normalized())
			allowance.append(r.give[i])
			flex.append(1.-r.contact[i])
		for j in H:
			for i in W:
				var k:=i+j*W
				if i:join(k,k-1,.971)
				if j:join(k,k-W,.979)
				if i and j:
					join(k,k-W-1,.45)
					join(k-1,k-W,.45)
				if i>1:join(k,k-2,.244)
				if j>1:join(k,k-2*W,.268)
		reset()

	func reset():
		optimizer.reset()
		p=rest.duplicate()
		supports=rest.duplicate()
		previous=p.duplicate()
		touch_index=-1
		peak=0.
		max_shift=0.
		settle=.816

	func support_at(seat):
		# The cloth on the settee rides the very same nodes as the cushion.
		if model.name!="MoveBlanket":return
		for i in N:
			var foot:Vector3=model.position+rest[i]-seat.mesh.position-seat.origin
			var u:=clampf(foot.dot(seat.width)/seat.width.length_squared(),.0,1.)*6.
			var v:=clampf(foot.dot(seat.length)/seat.length.length_squared(),.0,1.)*8.
			var x:=mini(5,floori(u))
			var y:=mini(7,floori(v))*7+x
			var upper:Vector3=seat.pull[y].lerp(seat.pull[y+1],u-x)
			var lower:Vector3=seat.pull[y+7].lerp(seat.pull[y+8],u-x)
			var displace:Vector3=upper.lerp(lower,v-floorf(v)).limit_length(.079)
			var factor:=smoothstep(.071,.491,rest[i].y)
			supports[i]=rest[i]+displace*factor

	func project(i:int):
		# Static friction on the crest and the portion held by crockery.
		# All unsupported tails, including both ends of the towel, are free.
		if flex[i]==0.:
			p[i]=supports[i]
			return
		var n:=normals[i]
		var gap:float=(p[i]-supports[i]).dot(n)+allowance[i]
		if gap<.0:p[i]-=n*gap
		var floor0:=.011 if not wet else .029
		p[i].y=maxf(p[i].y,floor0-model.position.y)

	func simulate(dt:float,gravity:Vector3,air:Vector3,at:Vector3,amount:float,hand:Variant):
		max_shift=0.
		settle=maxf(.0,settle-dt)
		for i in N:
			var q:=p[i]
			if flex[i]==0.:
				p[i]=supports[i]
				previous[i]=p[i]
				continue
			var motion:=(q-previous[i])*drag
			var incident:float=air.dot(normals[i])
			var pressure:Vector3=normals[i]*(incident*absf(incident)*.643/mass)
			var pull:Vector3=gravity+pressure+air*.422/mass
			if wet and q.y<.66:
				motion*=.53
				pull+=UP*5.04
			if amount>.0:
				var radius:=rest[i].distance_squared_to(at)
				pull+=(normals[i]*23.+UP*14.)*amount*exp(-radius*32.)
			if hand!=null:
				var delta:Vector3=hand-q
				if delta.length_squared()<.029:motion+=delta*.167
			previous[i]=q
			p[i]=q+motion.limit_length(.093)+pull*(dt*dt)
			project(i)
		var count:=lengths.size()
		for iteration in 5:
			if iteration==1 and learned:optimizer.relax(p,pairs,lengths,flex,.0021)
			for t in count:
				var k:=t if iteration%2==0 else count-1-t
				var a:=pairs[2*k]
				var b:=pairs[2*k+1]
				var span:=p[a]-p[b]
				var delta:=span*((1.-lengths[k]/maxf(.00001,span.length()))*weights[k])
				p[a]-=delta*flex[a]
				p[b]+=delta*flex[b]
			for i in N:project(i)
		for i in N:
			max_shift=maxf(max_shift,p[i].distance_to(rest[i]))
		peak=maxf(peak,max_shift)

	func write(image:Image):
		for j in H:
			for i in W:
				var k:=j*W+i
				var a:=k-1 if i>0 else k
				var b:=k+1 if i<W-1 else k
				var c:=k-W if j>0 else k
				var d:=k+W if j<H-1 else k
				var r:=(rest[b]-rest[a]).cross(rest[d]-rest[c]).normalized()
				var n:=(p[b]-p[a]).cross(p[d]-p[c]).normalized()
				var change:=n-r
				if r.dot(normals[k])<0.:change=-change
				var delta:=p[k]-rest[k]
				image.set_pixel(i,row+j,Color(delta.x,delta.y,delta.z,1.))
				image.set_pixel(i+W,row+j,Color(change.x,change.y,change.z,1.))

func setup(room):
	var rows:Dictionary=room.deck.get_meta("resting_linen")
	for name:String in NAMES:
		var layer:=Drape.new()
		layer.build(room.deck.get_node(name),rows[name],panels.size())
		panels.append(layer)
	data=Image.create(W*2,H*panels.size(),false,Image.FORMAT_RGBAF)
	field=ImageTexture.create_from_image(data)
	room.wood.set_shader_parameter("resting_delta",field)
	reset()

func reset():
	age=-1.
	active=-1
	touches=0
	for panel:Drape in panels:
		panel.reset()
		panel.write(data)
	field.update(data)

func offer(room):
	if room.view_dir.y>-.156:return
	for i in panels.size():
		var cloth:Drape=panels[i]
		var m:=cloth.model
		if room.eye.distance_squared_to(m.position)>6.4:continue
		var closest:=.081
		var index:=-1
		for j in range(0,N,2):
			if cloth.flex[j]==0.:continue
			var delta:Vector3=m.position+cloth.p[j]-room.eye
			var depth:float=room.view_dir.dot(delta)
			if depth<.11 or depth>2.052:continue
			var radial:float=(delta-room.view_dir*depth).length()
			if radial<closest:
				index=j
				closest=radial
		if index>=0:
			cloth.touch_index=index
			room.offer("Hem"+str(i),NAMES[m.name],m.position+cloth.p[index],2.087,.972,.092)

func brush(game,i:int):
	if age>=0.:return
	var cloth:Drape=panels[i]
	if cloth.touch_index<0:return
	grab=cloth.touch_index
	active=i
	age=0.
	target=cloth.model.position+cloth.p[grab]
	cloth.settle=2.96
	touches+=1
	game.sound.field.hit(&"ink",cloth.model.global_position,-19.,.671,2.)

func advance(room,dt:float,pos:Vector3,wind:Vector3,hand:Variant):
	var dirty:=false
	if age>=0.:
		age+=dt
		if age>.71:
			active=-1
			age=-1.
	for i in panels.size():
		var layer:Drape=panels[i]
		var q:=layer.model.position
		var grip:Variant=null if hand==null else hand-q
		var seat=room.linen.pads.parts[2]
		var cushion:bool=i==1 and seat.relax>.0
		var near:bool=pos.distance_squared_to(q)<11.
		if cushion or (near and (wind.length_squared()>.201 or hand!=null)):layer.settle=maxf(.879,layer.settle)
		if layer.settle<=0.:continue
		if i==1:layer.support_at(seat)
		var strength:=.0
		var origin:=Vector3.ZERO
		if active==i:
			origin=layer.rest[grab]
			strength=smoothstep(.045,.185,age)*(1.-smoothstep(.273,.437,age))
			target=q+layer.p[grab]
		layer.simulate(dt,room.forces.at(q),wind,origin,strength,grip)
		layer.write(data)
		dirty=true
	if dirty:field.update(data)
