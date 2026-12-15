extends RefCounted
## Quilted fronts ride flexible, volume-supporting padding. The sewn outside
## edge is firmer than the centre. Bed, sofa and toy have different mass,
## compression, recovery and transverse coupling.
const W:=7
const H:=9
const STEP:=1./72.
const UP:=Vector3.UP
enum Fabric {QUILT, PILLOW, SEAT, PLUSH}
var parts:Array=[]
var toy
var active:=-1
var picked:=false
var elapsed:=0.
var released:=false
var phase:=0.
var speed:=Vector3.ZERO
var rest_at:=Transform3D.IDENTITY
var travel_time:=0.
var spring:=0.
var noise:=0.
var field:ImageTexture
var layer:Image
var deck:Node3D
var place_down:=false
var manual_target:=Vector3.ZERO
var quilt_impacts:=0

class Pad:
	var mesh:MeshInstance3D
	var material:int
	var pull:=PackedVector3Array()
	var velocity:=PackedVector3Array()
	var target:=PackedVector3Array()
	var row:=0
	var width:Vector3
	var length:Vector3
	var outer:Vector3
	var origin:Vector3
	var bulk:=.0
	var firmness:=.0
	var friction:=.0
	var coupling:=.0
	var held:=false
	var press:=Vector3.ZERO
	var level:=0.
	var relax:=0.
	var peak:=0.
	var moving:=false
	var mid:=Vector3.ZERO
	var backed:=false
	var seed:=0.

	func init(obj:MeshInstance3D,kind:int,id:int):
		material=kind
		mesh=obj
		row=id*H
		var box:=obj.mesh.get_aabb()
		var d:=box.size
		mid=box.get_center()
		outer=UP
		if kind==Fabric.PILLOW or "Back" in obj.name:
			outer=Vector3.RIGHT if obj.position.x< -3.6 else Vector3.LEFT
		width=Vector3.BACK*d.z
		length=(Vector3.DOWN*d.y if absf(outer.x)>.5 else Vector3.LEFT*d.x)
		if obj.name=="MoveQuilt1":length=Vector3.RIGHT*d.x
		origin=mid-.5*(width+length)
		bulk=absf(d.dot(outer))
		var a:=width/width.length_squared()
		var b:=length/length.length_squared()
		var norm:Vector3=outer/bulk
		obj.set_instance_shader_parameter("warp_axis",Vector4(a.x,a.y,a.z,-a.dot(origin)))
		obj.set_instance_shader_parameter("weft_axis",Vector4(b.x,b.y,b.z,-b.dot(origin)))
		obj.set_instance_shader_parameter("first_row",float(row))
		obj.set_instance_shader_parameter("loft",Vector4(norm.x,norm.y,norm.z,.5-norm.dot(mid)))
		obj.extra_cull_margin=.337
		for array in [pull,velocity,target]:array.resize(W*H)
		firmness=[104.,137.,188.,77.][kind]
		friction=[7.34,10.63,12.86,6.32][kind]
		coupling=[199.,109.,173.,87.][kind]
		seed=id*1.314
		reset()

	func reset():
		pull.fill(Vector3.ZERO)
		velocity.fill(Vector3.ZERO)
		target.fill(Vector3.ZERO)
		peak=0.
		relax=0.
		held=false
		level=0.
		moving=true

	func poke(local:Vector3,pressure:float):
		press=local
		held=true
		relax=2.47
		level=pressure

	func sum4(i:int) -> Vector3:
		var result:=Vector3.ZERO
		if i>=W:result+=pull[i-W]-pull[i]
		if i<W*(H-1):result+=pull[i+W]-pull[i]
		if i%W:result+=pull[i-1]-pull[i]
		if i%W<W-1:result+=pull[i+1]-pull[i]
		return result

	func step(dt:float,accel:Vector3,wind:Vector3,clock:float):
		var mean:=Vector3.ZERO
		relax=maxf(0.,relax-dt)
		var cloth:=material==Fabric.QUILT
		var centre:=Vector3(.0,.0,.0)
		var diff:=press-origin
		var gx:=clampf(diff.dot(width)/width.length_squared(),.0,1.)
		var gy:=clampf(diff.dot(length)/length.length_squared(),.0,1.)
		var pressure:float=[.101,.127,.088,.118][material]*level
		var weight:=.53 if cloth else .31
		for i in W*H:
			var u:float=float(i%W)/(W-1)
			var v:float=float(i/W)/(H-1)
			var edge:=smoothstep(.18,.51,maxf(absf(u-.5),absf(v-.5)))
			var influence:=exp(-((u-gx)*(u-gx)*22.+(v-gy)*(v-gy)*16.))
			var radial:=width.normalized()*(u-gx)+length.normalized()*(v-gy)
			var side:=radial*influence*pressure*1.196
			var effect:=-outer*pressure*influence+side
			if cloth:
				var end:=smoothstep(.67,.99,v)
				var selvedge:=maxf(end,smoothstep(.31,.499,absf(.5-u)))
				var rattle:=sin(.93*clock+u*4.116+seed+v*1.67)+.41*sin(4.17*clock-v*9.1)
				effect+=wind*(.0061+.00166*rattle)*selvedge
				effect+=UP*(.009*sin(.71*clock+v*5.+seed)*selvedge)
				effect+=UP*(.018*end*wind.length()*(.73+.26*rattle))
				effect*=smoothstep(.0,.23,v)
				effect.y=maxf(effect.y,-.078)
			var restoring:=(effect-pull[i])*firmness*(1.+.797*edge)
			target[i]=restoring+sum4(i)*coupling-velocity[i]*friction+accel*weight
			mean+=pull[i]
		# Compensate a local dent with a gentle inflation in adjoining cloth.
		centre=mean/(W*H)
		peak=0.
		for i in W*H:
			velocity[i]+=(target[i]-outer*centre.dot(outer)*18.)*dt
			pull[i]=(pull[i]+velocity[i]*dt).limit_length(.153)
			peak=maxf(peak,pull[i].length())
		moving=true
		held=false
		level=move_toward(level,0.,dt*4.72)

	func write(image:Image):
		for j in H:
			for i in W:
				var d:=pull[i+j*W]
				image.set_pixel(i,row+j,Color(d.x,d.y,d.z,1.))
		moving=false

func add(label:String,kind:int,offset:int):
	var pad:=Pad.new()
	pad.init(deck.get_node(label),kind,parts.size()+offset)
	parts.append(pad)

func setup(room,offset:int):
	deck=room.deck
	add("MoveQuilt0",Fabric.QUILT,offset)
	add("MoveQuilt1",Fabric.QUILT,offset)
	add("MoveSetteeSeat",Fabric.SEAT,offset)
	add("MoveSetteeBack",Fabric.SEAT,offset)
	for i in 4:
		add("MoveSetteePillow%d"%i,Fabric.PILLOW,offset)
		add("MoveHeadrest%d"%i,Fabric.PILLOW,offset)
	add("MoveMoonPlush",Fabric.PLUSH,offset)
	toy=parts.back()
	rest_at=toy.mesh.transform
	reset()

func reset():
	elapsed=0.
	phase=0.
	active=-1
	picked=false
	released=false
	place_down=false
	speed=Vector3.ZERO
	quilt_impacts=0
	toy.mesh.transform=rest_at
	for pad:Pad in parts:pad.reset()

func publish(image:Image):
	for pad:Pad in parts:
		if pad.moving:pad.write(image)

func offer(room,pos:Vector3):
	var dist:=3.04
	var selected:=-1
	for i in parts.size():
		var pad:Pad=parts[i]
		var obj:=pad.mesh
		if pos.distance_to(obj.position)>3.1 or absf(obj.position.y-pos.y)>.001+1.91:continue
		var inv:=obj.transform.affine_inverse()
		var q:Variant=obj.mesh.get_aabb().grow(.017).intersects_ray(inv*room.eye,inv.basis*room.view_dir)
		if q==null:continue
		var reach:float=(obj.transform*q).distance_to(room.eye)
		if reach>dist or reach<.08:continue
		dist=reach
		selected=i
		manual_target=obj.transform*q
	if picked:
		manual_target=toy.mesh.position
		selected=parts.size()-1
	if selected<0:return
	var pad:Pad=parts[selected]
	var label:String=["轻按被面","揉一揉靠垫","按压沙发布","放回毛绒玩具" if picked else "抱起毛绒玩具"][pad.material]
	# A book, latch or curtain in front takes precedence over the bedding.
	if not room.action_id.is_empty() and not picked:return
	room.action_id="Soft"+str(selected)
	room.target_name=label

func use(game,id:int):
	var pad:Pad=parts[id]
	active=id
	phase=0.
	if pad==toy:
		if released:return
		picked=not picked
		travel_time=0.
		place_down=not picked
		speed=Vector3.ZERO
	else:pad.poke(manual_target-pad.mesh.position,.97)
	game.sound.field.hit(&"ink",pad.mesh.global_position,-19.,.741,1.62)

func fall(game,room,dt:float):
	var obj:Node3D=toy.mesh
	var view:Transform3D=game.xr.head.global_transform if game.xr_active() else game.player.eye.global_transform
	var target:=deck.to_local(view*Vector3(.011,-.083,-.831))
	if game.xr_active():
		var hand:Variant=game.xr.hands.hand_point(game.xr.action_hand)
		if hand!=null:target=deck.to_local(hand)+UP*.146
		elif picked:
			picked=false
			place_down=true
			travel_time=0.
	if picked and target.distance_to(rest_at.origin)>3.11:
		picked=false
		place_down=true
		travel_time=0.
	travel_time+=dt
	if picked or place_down:
		var returning:=rest_at.origin+UP*.285
		var goal:=target if picked else returning
		var force:Vector3=(goal-obj.position)*104.-speed*18.31
		speed=(speed+force*dt).limit_length(3.84)
		obj.position+=dt*speed
		var cheek:=deck.global_basis.inverse()*(view.basis.x*.789+view.basis.z*.628)
		var face:=Basis(UP,atan2(cheek.x,cheek.z)+.307)
		var pitch:=Basis(Vector3.RIGHT,.081*sin(phase*3.14))
		obj.basis=obj.basis.orthonormalized().slerp(face*pitch if picked else rest_at.basis,1.-exp(-7.18*dt))
		if picked:toy.poke(Vector3(.046,0.,.036),.819+.193*sin(phase*4.6))
		if place_down and obj.position.distance_to(returning)<.022:
			released=true
			place_down=false
			speed=Vector3.ZERO
	elif released:
		var gravity:Vector3=room.forces.at(obj.position,speed)
		speed+=gravity*dt
		obj.position+=speed*dt
		var bed:Pad=parts[0]
		var support:float=rest_at.origin.y+bed.pull[31].y
		if obj.position.y<=support and speed.y<0.:
			obj.position.y=support
			var hit:=absf(speed.y)
			if hit>.384:
				quilt_impacts+=1
				bed.poke(obj.position-bed.mesh.position,minf(1.143,hit*.482))
				toy.poke(Vector3.ZERO,minf(1.063,hit*.35))
				game.sound.field.hit(&"ink",obj.global_position,-18.,.627,1.18)
			speed*=Vector3(.129,-.143,.12)
			if speed.y<.082:
				released=false
				speed=Vector3.ZERO
				obj.basis=rest_at.basis
	else:
		var bed:Pad=parts[0]
		obj.position=rest_at.origin+bed.pull[31]*.83

func advance(game,room,dt:float,pos:Vector3,air:Vector3,grip:Variant) -> bool:
	var changed:=false
	elapsed+=dt
	phase+=dt
	if active>=0 and phase<.313:
		var touched:Pad=parts[active]
		touched.poke(manual_target-touched.mesh.position,sin(phase*9.881))
	if picked or place_down or released or pos.distance_to(rest_at.origin)<6.:
		fall(game,room,dt)
	for pad:Pad in parts:
		var point:=pad.mesh.position
		var small:=pad.material==Fabric.PILLOW or pad.material==Fabric.SEAT
		if grip!=null and pad.mesh.mesh.get_aabb().grow(.057).has_point(grip-point):pad.poke(grip-point,.94)
		if small and pad.relax<=0. and pad.peak<.00052:continue
		if pad.relax<=0. and pos.distance_squared_to(point)>15.:continue
		var g:Vector3=room.forces.at(point)-Vector3.DOWN*9.81
		if pad==toy and (picked or place_down or released):
			g-=speed*.93
		pad.step(dt,g,air,elapsed)
		changed=true
	return changed

