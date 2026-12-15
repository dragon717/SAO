extends RefCounted
## Verlet prediction with pinned edges, shear, stretch and bend constraints.
## A single deck-space field is shared by both eyes and the shadow caster.
const NX:=7
const NY:=9
const FRAME:=1./48.
const UP:=Vector3.UP
enum Type { WASH, DRAPE, RUNNER, TOWEL, PAGE, CARD, LETTER, SHADE }
var items:Array=[]
var pages:Array=[]
const TURNABLE:=6
var bindings:Array[Array]=[]
var atlas:Image
var texture:ImageTexture
var carry:=0.
var current_time:=0.
var pads:=preload("res://scripts/world/howl/stuffing.gd").new()
var resting:=preload("res://scripts/world/howl/contact_linen.gd").new()
var curtains:=preload("res://scripts/world/howl/curtains.gd").new()

class Sheet:
	var model:MeshInstance3D
	var kind:int
	var p:=PackedVector3Array()
	var previous:=PackedVector3Array()
	var base:=PackedVector3Array()
	var inverse:=PackedFloat32Array()
	var first:=PackedInt32Array()
	var last:=PackedInt32Array()
	var rest:=PackedFloat32Array()
	var elasticity:=PackedFloat32Array()
	var phase:=0.
	var binding:=-1
	var leaf:=0
	var start_height:=0.
	var breadth:Vector3
	var length_axis:Vector3
	var normal:Vector3
	var pivot:Vector3
	var row:=0
	var open:=false
	var amount:=0.
	var settling:=0.
	var drag:=.976
	var local_time:=0.
	var max_bend:=0.
	var paper:=false
	var moving:=false
	var edges:=PackedInt32Array()
	var iterations:=5
	var accelerator=preload("res://scripts/gameplay/cloth/cloth_neural.gd").new()
	var use_nedo:=false
	var pinched:=false
	var last_delta:=Vector3.ZERO

	func connect_pair(a:int,b:int,k:float):
		edges.append(a)
		edges.append(b)
		first.append(a)
		last.append(b)
		rest.append(base[a].distance_to(base[b]))
		elasticity.append(k)

	func initialize(obj:MeshInstance3D,material:int,index:int):
		model=obj
		kind=material
		row=index*NY
		phase=.736*index
		paper=kind in [Type.PAGE,Type.CARD,Type.LETTER]
		var aabb:=obj.mesh.get_aabb()
		var size:=aabb.size
		var across:=Vector3.RIGHT if size.x>size.z else Vector3.BACK
		var down:=Vector3.DOWN
		if kind in [Type.PAGE,Type.CARD,Type.SHADE]:
			across=Vector3.BACK
			down=Vector3.LEFT
		var mid:=aabb.get_center()
		breadth=across*maxf(.01,absf(across.dot(size)))
		length_axis=down*maxf(.01,absf(down.dot(size)))
		normal=breadth.cross(length_axis).normalized()
		pivot=mid-.5*(breadth+length_axis)
		var u:=breadth/breadth.length_squared()
		var v:=length_axis/length_axis.length_squared()
		model.set_instance_shader_parameter("warp_axis",Vector4(u.x,u.y,u.z,-pivot.dot(u)))
		model.set_instance_shader_parameter("weft_axis",Vector4(v.x,v.y,v.z,-pivot.dot(v)))
		model.set_instance_shader_parameter("first_row",float(row))
		model.extra_cull_margin+=1.64
		drag=.921 if paper else .986 if kind==Type.WASH else .956
		var shear:=.829 if paper else .338
		var flex:=.873 if paper else .163
		for y in NY:
			for x in NX:
				var q:=pivot+breadth*float(x)/(NX-1)+length_axis*float(y)/(NY-1)
				var pinned:=y==0
				if kind==Type.DRAPE:pinned=pinned or y==5
				if kind==Type.SHADE:pinned=y==0 or y==NY-1
				if kind==Type.WASH:pinned=y==0 and (x==0 or x==NX-1)
				if kind==Type.LETTER:pinned=y==0 and x==3
				base.append(q)
				inverse.append(0. if pinned else 1.)
				var i:=x+y*NX
				if x:connect_pair(i-1,i,.963)
				if y:connect_pair(i-NX,i,.968)
				if x and y:
					connect_pair(i-NX-1,i,shear)
					connect_pair(i-1,i-NX,shear)
				if x>1:connect_pair(i-2,i,flex)
				if y>1:connect_pair(i-2*NX,i,flex)
		reset()

	func reset():
		accelerator.reset()
		p=base.duplicate()
		previous=base.duplicate()
		open=false
		amount=0.
		settling=.53
		local_time=0.
		if binding>=0:model.position.y=start_height-.00082*leaf
		last_delta=Vector3.ZERO
		pinched=false
		max_bend=0.
		moving=true

	func update(air:Vector3,gravity:Vector3,visitor:Vector3,dt:float,grip:Variant):
		var wind:=air
		var t:=local_time+phase
		local_time+=dt
		var drag0:=pow(drag,dt/FRAME)
		var l:=length_axis.length()
		var load:=1.
		var recovery:=0.
		var lift:=0.
		var torque:=0.
		match kind:
			Type.WASH:
				load=1.84
				recovery=.72
			Type.SHADE:
				load=.65
				recovery=44.
			Type.RUNNER,Type.TOWEL:
				load=.31
				recovery=58.
			Type.DRAPE:
				load=.76
				recovery=21.
			Type.LETTER:
				recovery=69.
				load=.61
			Type.CARD:
				recovery=162.
				load=.31
			Type.PAGE:
				recovery=314.
				load=.081
		if paper:
			var was:=amount
			amount=move_toward(amount,float(open),dt*(1.29 if kind==Type.PAGE else 1.78))
			if amount!=was:settling=.786
			if binding>=0:model.position.y=start_height+lerpf(-leaf*.00082,(leaf+1)*.00118,smoothstep(.0,1.,amount))
			var u:=smoothstep(0.,1.,amount)
			torque=u*(PI-.069 if kind==Type.PAGE else 1.06 if kind==Type.CARD else .741)
			lift=sin(u*PI)
		if kind==Type.WASH:wind.y+=.617*sin(t*1.37)
		var force:=wind*(1.+.26*sin(t*2.93)+.13*cos(t*6.5))*load
		for j in NY:
			var v:=float(j)/(NY-1)
			for i in NX:
				var k:=j*NX+i
				if inverse[k]==0.:continue
				var u:=float(i)/(NX-1)
				var old:=p[k]
				var acceleration:=gravity+force*(.847+.346*sin(t*2.661+v*3.9+u*4.82))
				var ref:=base[k]
				if paper:
					var flexion:=torque-.288*lift*(1.-v)*(1.09-u*.26)
					var curl:=.123*l*lift*sin(PI*v)*(1.23-u*.418)
					var outward:=Vector3.LEFT if kind==Type.LETTER else UP
					ref+=length_axis*v*(cos(flexion)-1.)+outward*(sin(flexion)*l*v+curl)
					if kind==Type.CARD:acceleration.y+=minf(8.,absf(air.x)*1.04)*v
					if kind==Type.PAGE:acceleration.y+=9.41
					if kind==Type.LETTER:
						ref.x-=.014*sin(v*PI)
						acceleration.x-=.491
				acceleration+=(ref-old)*recovery
				var q:=old+(old-previous[k])*drag0+acceleration*(dt*dt)
				previous[k]=old
				if kind==Type.CARD:q.y=maxf(base[k].y,q.y)
				if kind==Type.LETTER:q.x=minf(base[k].x+.004,q.x)
				if kind==Type.PAGE:q.y=maxf(base[k].y-.003,q.y)
				if kind==Type.WASH or kind==Type.DRAPE:
					var delta:Vector3=q-visitor
					var d:=Vector2(delta.x,delta.z)
					if absf(delta.y-.99)<.911 and d.length_squared()<.147:
						d=d.normalized()*(.384-d.length())
						q+=Vector3(d.x,0.,d.y)
				if grip!=null:
					var displacement:Vector3=grip-q
					if displacement.length_squared()<.026:
						q+=displacement*.401
				p[k]=q
		# A reverse sweep every other projection keeps the hem unbiased.
		var pairs:=first.size()
		for it in 4 if paper else iterations:
			if it==1 and use_nedo and not paper:
				accelerator.relax(p,edges,rest,inverse,.0033)
			for j in pairs:
				var k:=j if it%2==0 else pairs-1-j
				var a:=first[k]
				var b:=last[k]
				var wa:=inverse[a]
				var wb:=inverse[b]
				var mass:=wa+wb
				if mass<=0.:continue
				var axis:=p[b]-p[a]
				var r:=axis.length()
				if r<.000001:continue
				var amount0:=elasticity[k]*(1.-rest[k]/r)/mass
				p[a]+=axis*(wa*amount0)
				p[b]-=axis*(wb*amount0)
			if kind==Type.WASH:
				for i in range(1,NX-1):
					p[i].y=maxf(base[i].y-.083,p[i].y)
			if kind==Type.PAGE or kind==Type.CARD:
				for i in p.size():
					if p[i].y<base[i].y:p[i].y=base[i].y
		moving=true
		settling=maxf(0.,settling-dt)

	func write(atlas0:Image):
		max_bend=0.
		for j in NY:
			for i in NX:
				var n:=j*NX+i
				var d:=p[n]-base[n]
				max_bend=maxf(max_bend,d.length())
				atlas0.set_pixel(i,row+j,Color(d.x,d.y,d.z,1.))
		moving=false

func attach(obj:MeshInstance3D,kind:int):
	var cloth:=Sheet.new()
	cloth.initialize(obj,kind,items.size())
	items.append(cloth)
	if cloth.paper:pages.append(cloth)

func setup(room):
	var deck:Node3D=room.deck
	for name:String in ["MoveWash0","MoveWash1"]:attach(deck.get_node(name),Type.WASH)
	attach(deck.get_node("MoveHandTowel"),Type.TOWEL)
	attach(deck.get_node("MoveExtensionShade"),Type.SHADE)
	for name:String in ["MoveLetter","MovePage1","MoveCard"]:
		attach(deck.get_node(name),Type.LETTER if name=="MoveLetter" else Type.CARD if name=="MoveCard" else Type.PAGE)
	var lower:MeshInstance3D=deck.get_node_or_null("MovePage1_001")
	if lower:attach(lower,Type.PAGE)
	for seed_id in [1,3]:
		if seed_id>=pages.size():continue
		var prime:Sheet=pages[seed_id]
		var folio:=[]
		for j in TURNABLE:
			var leaf:Sheet=prime
			if j>0:
				var sheet:=prime.model.duplicate() as MeshInstance3D
				sheet.name="BoundLeaf%d_%02d"%[seed_id,j]
				deck.add_child(sheet)
				attach(sheet,Type.PAGE)
				leaf=pages.back()
			leaf.binding=bindings.size()
			leaf.leaf=j
			leaf.start_height=prime.model.position.y
			leaf.model.set_instance_shader_parameter("paper_id",float(j+1))
			folio.append(leaf)
		bindings.append(folio)
	curtains.setup(room,items.size())
	pads.setup(room,items.size()+curtains.hems.size())
	resting.setup(room)
	atlas=Image.create(NX,(items.size()+curtains.hems.size()+pads.parts.size())*NY,false,Image.FORMAT_RGBAF)
	texture=ImageTexture.create_from_image(atlas)
	room.wood.set_shader_parameter("fabric_delta",texture)
	curtains.voile.set_shader_parameter("fabric_delta",texture)
	reset()

func reset():
	carry=0.
	current_time=0.
	curtains.reset(atlas)
	resting.reset()
	pads.reset()
	pads.publish(atlas)
	for item:Sheet in items:
		item.reset()
		item.write(atlas)
	texture.update(atlas)

func interact(i:int,game):
	var page:Sheet=pages[i]
	if page.binding>=0:
		for active:Sheet in bindings[page.binding]:
			if active.amount>.0 and active.amount<1.:return
	page.open=not page.open
	page.settling=1.7
	game.sound.field.hit(&"ink",page.model.global_position,-13.,1.6,1.67)

func offer(room,pos:Vector3):
	for i in pages.size():
		var sheet:Sheet=pages[i]
		var m:=sheet.model
		if sheet.binding>=0:
			var book:Array=bindings[sheet.binding]
			if sheet.open and sheet.leaf<TURNABLE-1 and book[sheet.leaf+1].open:continue
			if not sheet.open and sheet.leaf>0 and not book[sheet.leaf-1].open:continue
		if absf(m.position.y-pos.y-1.353)>1.07:continue
		if sheet.kind==Type.CARD and pos.x> -5.97:continue
		var title:="翻回上一页" if sheet.open else "翻一页"
		if sheet.kind==Type.LETTER:title="放回信纸" if sheet.open else "掀起信纸"
		if sheet.kind==Type.CARD:title="放下明信片" if sheet.open else "拿起明信片"
		var focus:=m.position
		if sheet.open:focus+=sheet.p[31]-sheet.base[31]
		room.offer("Page"+str(i),title,focus,2.938 if sheet.kind==Type.LETTER else 1.968,.979,.07)

func step(game,room,dt:float,pos:Vector3):
	carry=minf(.0834,carry+dt)
	if carry<FRAME:return
	var air:Vector3=room.doors.flow
	var force:Vector3=room.forces.wind
	var grip:Variant=null
	if game.xr_active():
		var hand:Variant=game.xr.hands.hand_point(game.xr.action_hand)
		if hand!=null:grip=room.deck.to_local(hand)
	var dirty:=false
	while carry>=FRAME:
		current_time+=FRAME
		carry-=FRAME
		if curtains.advance(game,room,FRAME,pos):dirty=true
		if pads.advance(game,room,FRAME,pos,air,grip):dirty=true
		resting.advance(room,FRAME,pos,air,grip)
		for s:Sheet in items:
			if s.binding>=0 and s.settling<=0.:continue
			var q:Vector3=s.model.position
			var d2:=q.distance_squared_to(pos)
			var out:=s.kind in [Type.WASH,Type.SHADE,Type.CARD]
			if d2>(45. if out else 19.) and s.settling<=0.:continue
			var wind:=air*(1.+.46*sin(current_time*3.27+.34*q.z))
			if out:
				wind=Vector3(-2.68+.971*sin(current_time*1.9),.56,.779)+force*.726
				wind+=Vector3.LEFT*game.keep.flight.spread*4.
				wind=wind.limit_length(9.4)
			elif s.kind==Type.DRAPE:
				wind+=Vector3(.158,0.,-.132)*sin(current_time*1.394+s.phase)
			var gravity:Vector3=room.forces.at(q)
			var tip:Variant=grip-s.model.position if grip!=null else null
			s.update(wind,gravity,pos-q,FRAME,tip)
			dirty=true
	if dirty:
		curtains.publish(atlas)
		pads.publish(atlas)
		for s:Sheet in items:
			if s.moving:s.write(atlas)
		texture.update(atlas)

