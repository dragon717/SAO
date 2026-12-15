extends RefCounted
## All motion and sweep tests are evaluated in the cabin's moving frame.
const LAYER:=32
const UP:=Vector3.UP
const LEAF_GAP:=.39
const LABELS:={"Moon":"月亮门","Bath":"浴室门","Hat":"制帽房门","Sun":"阳台门","Entry":"绿门","Lookout":"观景门"}
var panels:Dictionary
var sashes:Array[Dictionary]=[]
var landing:=0.
var draft:=0.
var last_blocked:=""
var clear_steps:=0
var flow:=Vector3.ZERO

func setup(room):
	panels=room.panels
	panels.Entry={"door":room.entry,"latch":room.entry_body,"open":0.,"angle":1.928,"swing":1.,"center":Vector3(0.,1.203,1.674)}
	for key:String in panels:
		var d:Dictionary=panels[key]
		d.arm=(d.center-d.door.position)*Vector3(2,0,2)
		d.label=LABELS[key]
		d.request=false
		d.latched=false
		d.speed=0.
		d.yielding=false
		d.sweep=0.
	var deck:Node3D=room.deck
	var entries:Array=deck.get_meta("casements")
	for i in entries.size():
		var row:Array=entries[i]
		var s:={"center":Vector3(row[0],row[1],row[2]),"basis":Basis(UP,row[3]),"half":float(row[4]),"height":float(row[5]),"width":float(row[6]),"open":0.,"speed":0.,"air":0.,"pressure":0.,"unlatched":false,"parts":[]}
		# Wider throws above the balcony clear the side-way dismount.
		s.arc=1.983 if i in [6,7] else 1.274
		s.index=i
		for side:float in [-1.,1.]:
			var leaf:MeshInstance3D=deck.get_node("MoveSash%d%s"%[i,"L" if side<0 else "R"])
			s.parts.append(leaf)
			_glass(leaf,room.atmosphere.glass,Transform3D(s.basis,s.basis*Vector3(-side*s.half*.5,0.,.019)),s.half-.062,s.height-.051)
			var outer:float=(s.width-.15)*.5-s.half
			if outer>.006:
				_glass(deck,room.atmosphere.glass,Transform3D(s.basis,s.center+s.basis*Vector3(side*(s.half+.5*outer),0.,.0)),outer,s.height)
			# The open sash is solid on the terrace too.
			var hinge:=StaticBody3D.new()
			hinge.collision_layer=LAYER
			hinge.collision_mask=0
			var col:=CollisionShape3D.new()
			col.shape=BoxShape3D.new()
			col.shape.size=Vector3(s.half,s.height,.056)
			col.transform=Transform3D(s.basis,s.basis*Vector3(-side*s.half*.5,0.,.023))
			leaf.add_child(hinge)
			hinge.add_child(col)
			hinge.name="CasementBody"
		sashes.append(s)
	reset()

func _glass(parent:Node3D,mat:Material,pose:Transform3D,width:float,height:float):
	var pane:=MeshInstance3D.new()
	pane.mesh=QuadMesh.new()
	pane.mesh.size=Vector2(width,height)
	pane.material_override=mat
	pane.transform=pose
	pane.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	pane.layers=LAYER
	parent.add_child(pane)

func close_trip():
	for d:Dictionary in panels.values():
		d.open=0.
		d.speed=0.
		d.sweep=0.
		d.latched=false
		d.request=false
		d.yielding=false
		d.door.rotation.y=0.
	last_blocked=""

func reset():
	close_trip()
	draft=0.
	flow=Vector3.ZERO
	landing=0.
	for s:Dictionary in sashes:
		s.open=0.
		s.air=.0
		s.pressure=.0
		s.unlatched=false
		s.speed=0.
		for part in s.parts:part.rotation.y=0.

func handle(d:Dictionary,u:float) -> Vector3:
	return d.door.position+Basis(UP,d.swing*d.angle*u)*(d.arm*.89)+UP*1.074

func doorway_distance(d:Dictionary,q:Vector3,u:float) -> float:
	var v:Vector3=Basis(UP,d.swing*d.angle*u)*d.arm
	var p:Vector3=(q-d.door.position)*Vector3(1,0,1)
	var along:=clampf(p.dot(v)/v.length_squared(),0.,1.)
	return p.distance_to(v*along)

func throw_latch(game,key:String):
	var d:Dictionary=panels[key]
	d.request=not d.request
	d.latched=not d.request
	d.yielding=false
	d.speed=0.
	game.sound.field.hit(&"joint",game.keep.cabin.space.deck.to_global(handle(d,d.open)),-16.,1.21,2.4)
	if d.latched:game.note("关好"+d.label)
	else:game.note("打开"+d.label)

func sash(game,key:int):
	var s:=sashes[key]
	s.unlatched=not s.unlatched
	game.sound.field.hit(&"joint",s.parts[0].global_position,-17.,1.57,3.1)

func crosses_leaf(s:Dictionary,pos:Vector3,u:float) -> bool:
	if absf(pos.y+.95-s.center.y)>=1.17 or pos.distance_to(s.center)>2.46:return false
	for i in 2:
		var leaf:Node3D=s.parts[i]
		var dir:Vector3=s.basis.x*(1.-2.*i)*s.half
		var swept:Vector3=Basis(UP,(1.-2.*i)*s.arc*u)*dir
		var v:Vector3=(pos-leaf.position)*Vector3(1,0,1)
		var old:Vector3=leaf.basis*dir
		var close:=Geometry3D.get_closest_point_to_segment(v,Vector3.ZERO,swept).distance_to(v)
		var prior:=Geometry3D.get_closest_point_to_segment(v,Vector3.ZERO,old).distance_to(v)
		if close<.353 and close<prior-.00001:return true
	return false

func clearance(pos:Vector3,step:Vector3,dt:float,tracked:bool) -> Vector3:
	# A visitor approaching from the hinge side takes the short way around
	# the tip. A tracked head is never driven by an avoidance animation.
	for d:Dictionary in panels.values():
		if not tracked and d==panels.Lookout and d.latched and d.open>.028 and pos.z< -5.27 and absf(pos.y-3.45)<.28:
			# Leave space for the tip before pulling the door towards us.
			# Walk around it along the railing. The rail still blocks motion.
			var v0:Vector3=(pos-d.door.position).slide(UP)
			var radius:float=d.arm.length()+LEAF_GAP+.037
			if v0.length()<radius and d.open*d.angle>atan2(-v0.z,v0.x)-.092:
				var room:=sqrt(maxf(.0,radius*radius-v0.z*v0.z))-v0.x
				var safe:=Vector3.RIGHT if pos.x<4.711 else Vector3.FORWARD
				var adjust:=clampf(room*6.74,.346,1.281)
				if step.dot(safe)<adjust:step+=safe*(adjust-step.dot(safe))
				clear_steps+=1
		if not d.yielding or absf(pos.y-d.door.position.y)>.68:continue
		var arm:Vector3=d.door.basis*d.arm
		var v:Vector3=(pos-d.door.position)*Vector3(1,0,1)
		var contact:Vector3=arm*clampf(v.dot(arm)/arm.length_squared(),0.,1.)
		var away:Vector3=(v-contact).normalized()
		if away.is_zero_approx():continue
		var opening:bool=d.request
		var back:=away.dot(step)
		if back<0. and opening:step-=away*back
		if not tracked and opening:
			var pace:float=minf(.73,.23+2.*d.sweep)
			var escape:Vector3=(away*.836+arm.normalized()*.544).normalized()
			if step.dot(escape)<pace:
				step+=escape*(pace-step.dot(escape))*minf(1.,dt*33.)
				clear_steps+=1
	return step

func step(game,dt:float,pos:Vector3,gate:float):
	var cabin=game.keep.cabin
	var deck:Node3D=cabin.space.deck
	var velocity:Vector3=deck.global_basis.inverse()*game.player.velocity
	var next:=pos+Vector3(velocity.x,0.,velocity.z)*minf(dt*2.,.054)
	last_blocked=""
	for id:String in panels:
		var d:Dictionary=panels[id]
		if id=="Entry" and not cabin.inside():
			d.open=gate
			d.request=gate>.1
			d.speed=0.
			d.latched=false
			d.door.rotation.y=d.swing*d.angle*gate
			d.latch.force_update_transform()
			continue
		var center:Vector3=d.center
		var r:=Vector2(pos.x-center.x,pos.z-center.z).length()
		var on_level:bool=absf(pos.y-d.door.position.y)<.69
		var behind:Vector3=cabin.crossing.guest_at
		var nearby:bool=cabin.crossing.walking_together and absf(behind.y-d.door.position.y)<.64 and behind.distance_to(center-UP*1.13)<1.399
		if (r>2.21 or not on_level) and not nearby:d.latched=false
		if nearby and cabin.crossing.following and r>1.68:d.latched=false
		if nearby and not d.latched:d.request=true
		if not d.latched and on_level and r<(1.264 if id=="Lookout" else 1.887):
			if not d.request:
				game.sound.field.hit(&"joint",deck.to_global(center),-19.,1.32,2.)
				d.request=true
		# Bounded angular velocity with a soft stop. Never turn off the
		# collider, including when interrupted mid stroke.
		var target:=float(d.request)
		d.speed=move_toward(d.speed,clampf((target-d.open)*10.45,-1.731,2.177),dt*13.5)
		var u:=clampf(d.open+d.speed*dt,0.,1.)
		if absf(u-target)<.0015:u=target
		var prev:float=doorway_distance(d,pos,d.open)
		var after:=minf(doorway_distance(d,pos,u),doorway_distance(d,next,u))
		d.yielding=on_level and absf(u-d.open)>.00001 and after<LEAF_GAP and after<prev-.00001
		if nearby:
			var guest_before:=doorway_distance(d,behind,d.open)
			var guest_after:=doorway_distance(d,behind,u)
			if guest_after<LEAF_GAP and guest_after<guest_before-.0001:
				d.speed=0.
				continue
		if d.yielding:
			last_blocked=id
			d.speed=0.
			d.sweep+=dt
			continue
		d.sweep=0.
		if d.open>0. and u==0.:game.sound.field.hit(&"joint",deck.to_global(center),-17.,.816,3.)
		d.open=u
		d.door.rotation.y=d.swing*d.angle*d.open
		d.latch.force_update_transform()
	var wind:Vector3=cabin.space.forces.wind
	flow=Vector3.ZERO
	var opened:=0.
	for s:Dictionary in sashes:
		s.speed=move_toward(s.speed,clampf((float(s.unlatched)-s.open)*7.8,-1.71,1.71),dt*9.79)
		var u:=clampf(s.open+s.speed*dt,0.,1.)
		if absf(u-float(s.unlatched))<.001:u=float(s.unlatched)
		var blocked:bool=u<s.open and cabin.crossing.held_window(s.index)
		if not is_equal_approx(u,s.open):
			blocked=blocked or crosses_leaf(s,pos,u) or (cabin.crossing.walking_together and crosses_leaf(s,cabin.crossing.guest_at,u))
		if blocked:
			s.speed=0.
		else:
			s.open=u
			for i in 2:
				var leaf:Node3D=s.parts[i]
				leaf.rotation.y=(1.-2.*i)*s.arc*s.open
				leaf.get_node("CasementBody").force_update_transform()
		var area:float=smoothstep(.0,.87,s.open)
		var normal:Vector3=s.basis.z
		var relative:Vector3=wind-cabin.space.forces.spin.cross(s.center-Vector3(0.,0.,2.95))
		var incident:=normal.dot(relative)
		s.pressure=incident*absf(incident)
		opened+=area
	landing=panels.Lookout.open
	resolve_air(opened)

func resolve_air(opened:float):
	# Signed dynamic pressure, including leakage to the stairwell. The
	# mean shifts when opposite windows are opened, allowing crossflow.
	var pressure:=0.
	var area:=1.28
	for s:Dictionary in sashes:
		var gap:float=smoothstep(.0,.87,s.open)*s.half*s.height
		pressure+=s.pressure*gap
		area+=gap
	pressure/=area
	flow=Vector3.BACK*landing*.69
	for s:Dictionary in sashes:
		var head:float=s.pressure-pressure
		s.air=signf(head)*sqrt(absf(head))*smoothstep(.021,.875,s.open)
		flow+=s.basis.z*s.air
	draft=clampf(opened+landing,0.,1.)
	flow=flow.limit_length(4.6)

