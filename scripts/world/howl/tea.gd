extends RefCounted
## A moving spout releases finite parcels. A cup only fills when they cross
## the surface inside the rim. Tilting back cannot erase an airborne drop.
const Strands=preload("res://scripts/world/howl/strands.gd")
const Art=preload("res://scripts/world/art.gd")
const Drink=preload("res://scripts/world/howl/hot_drinks.gd")
const STEP:=1./120.
const EYE:=Vector3(0.,.24596,.2365)
const EXIT:=Vector3(0.,.854,.521)
const LIMIT:=226.
const FLOW:=281.
const RIM:=.069
const UP:=Vector3.UP
var line:=Strands.new()
var drops:=Strands.new()
var deck:Node3D
var pot:Node3D
var cup:Node3D
var infusion:Node3D
var seat:Vector3
var saucer:Vector3
var bottom:Vector3
var packets:Array[Dictionary]=[]
var spray:Array[Dictionary]=[]
var kettle:=LIMIT*4.
var level:=0.
var residual:=0.
var caught:=0.
var wasted:=0.
var consumed:=0.
var serve:=-1.
var drink:=-1.
var peak_curve:=0.
var capacity:=0.
var carry:=0.
var last_tip:=Vector3.ZERO
var tip_speed:=Vector3.ZERO
var wave:=0.
var excitation:=0.
var sound_time:=-1.
var tilt:=Vector2.ZERO
var rnd:=RandomNumberGenerator.new()
var target_shift:=Vector3.ZERO

func setup(room):
	deck=room.deck
	pot=room.teapot
	cup=deck.get_node("MoveCup")
	infusion=room.infusion
	seat=room.pins.pot
	saucer=cup.position
	bottom=room.pins.empty_cup-UP*.032
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/howl_wet.gdshader")
	mat.set_shader_parameter("amber",true)
	line.install(deck,"TeaFilament",60,mat)
	drops.install(deck,"LastDrop",68,mat,true)
	reset()

func reset():
	rnd.seed=81647
	serve=-1.
	drink=-1.
	kettle=LIMIT*4.
	consumed=0.
	wasted=0.
	caught=0.
	level=0.
	residual=0.
	peak_curve=0.
	tilt=Vector2.ZERO
	wave=0.
	excitation=0.
	target_shift=Vector3.ZERO
	return_tools()

func return_tools():
	if not pot:return
	serve=-1.
	drink=-1.
	pot.transform=Transform3D(Basis.IDENTITY,seat)
	cup.transform=Transform3D(Basis.IDENTITY,saucer)
	wasted+=residual
	residual=0.
	carry=0.
	last_tip=seat+EYE
	tip_speed=Vector3.ZERO
	packets.clear()
	spray.clear()
	line.reset()
	drops.reset()
	liquid()

func use(game):
	if serve>=0. or drink>=0. or residual>.004:return
	if level>.039:
		drink=0.
		capacity=level
		game.sound.field.hit(&"glass",cup.global_position,-18.,1.49,2.1)
	elif kettle<1.:
		game.note("壶里的茶倒完了")
	else:
		serve=0.
		sound_time=-1.
		game.sound.field.hit(&"upwind",pot.global_position,-23.,.79,2.)

func serve_pose(dt:float,forces):
	# Guide the hand to a position upstream of the cup. The stream itself
	# receives no steering or correction after leaving the lip.
	var f:=smoothstep(0.,.602,serve)*(1.-smoothstep(2.086,2.857,serve))
	var pour:=smoothstep(.52,.912,serve)*(1.-smoothstep(1.791,2.133,serve))
	var tilt_angle:=1.125*pour
	var basis:=Basis(UP,-.836*f)*Basis(Vector3.RIGHT,tilt_angle)
	var v:=basis*EXIT*.847
	var accel:Vector3=forces.at(bottom)
	var fall:=.218-.048*level
	var flight:float=(-v.y-sqrt(maxf(.0,v.y*v.y-2.*accel.y*fall)))/accel.y
	var offset:Vector3=v*flight+accel*(.5*flight*flight)
	offset.y=0.
	var goal:=bottom+UP*.238-offset-basis*EYE+target_shift
	pot.basis=basis
	pot.position=seat.lerp(goal,f)+UP*.107*sin(PI*f)
	var tip:Vector3=pot.transform*EYE
	tip_speed=tip_speed.lerp(((tip-last_tip)/dt).limit_length(.91),1.-exp(-15.*dt))
	last_tip=tip
	var rate:=FLOW*smoothstep(.804,1.045,tilt_angle)
	var amount:=minf(minf(kettle,rate*dt),maxf(.0,LIMIT*(1.-level)-residual))
	if amount>.0001 and serve<1.97:
		var velocity:=v+tip_speed*.62
		packets.append({"pos":tip,"v":velocity,"amount":amount,"start":tip,"age":.0})
		kettle-=amount
		residual+=amount

func _advance(game,forces,dt:float):
	if serve>=0.:
		serve+=dt
		serve_pose(dt,forces)
		if serve>=2.857:
			game.sound.field.hit(&"glass",pot.global_position,-18.,1.27,2.)
			serve=-1.
	for i in range(packets.size()-1,-1,-1):
		var drop:=packets[i]
		var a:Vector3=forces.at(drop.pos,drop.v)
		var old:Vector3=drop.pos
		drop.pos=old+drop.v*dt+.5*a*dt*dt
		drop.v+=a*dt
		drop.age+=dt
		var high:=bottom.y+level*.074
		# An earlier parcel can lift the free surface past this parcel
		# between two steps. Treat immersion as contact as well as crossing.
		var landed:bool=old.y>=bottom.y-.0001 and drop.pos.y<=high and drop.v.y<0.
		var taken:=false
		if landed:
			var cross_at:=old.lerp(drop.pos,clampf((old.y-high)/maxf(.000001,old.y-drop.pos.y),0.,1.))
			var radial:=Vector2(cross_at.x-bottom.x,cross_at.z-bottom.z)
			if radial.length()<RIM:
				var quantity:=minf(drop.amount,maxf(.0,(1.-level)*LIMIT))
				level+=quantity/LIMIT
				caught+=quantity
				excitation+=quantity*.000029
				wasted+=drop.amount-quantity
				peak_curve=maxf(peak_curve,.125*absf(a.y)*drop.age*drop.age)
				if sound_time<0.:
					sound_time=serve
					game.sound.field.hit(&"rain",deck.to_global(cross_at),-21.,1.96,1.14)
				if rnd.randf()<.18:
					spray.append({"pos":cross_at,"v":Vector3(rnd.randf_range(-.225,.225),rnd.randf_range(.292,.615),rnd.randf_range(-.225,.225))})
				taken=true
		if not taken and (drop.pos.y<bottom.y-.032 or drop.age>.84):
			wasted+=drop.amount
			taken=true
		if taken:
			residual=maxf(.0,residual-drop.amount)
			packets.remove_at(i)
	for i in range(spray.size()-1,-1,-1):
		var bead:=spray[i]
		bead.v+=forces.gravity*dt
		bead.pos+=bead.v*dt
		if bead.pos.y<bottom.y+level*.074:spray.remove_at(i)

func liquid():
	infusion.visible=level>.012
	var angle:=Basis(Vector3.BACK,tilt.x)*Basis(Vector3.RIGHT,-tilt.y)
	infusion.position=cup.transform*(bottom-saucer+UP*(.074*level+wave))
	var radius:=.773+.227*level
	infusion.basis=angle.scaled_local(Vector3(radius,1.,radius))

func update(game,forces,dt:float):
	if drink>=0.:
		drink+=dt
		var f:=smoothstep(0.,.748,drink)*(1.-smoothstep(1.314,2.05,drink))
		var amount:=smoothstep(.853,1.361,drink)
		var base:=bottom-UP*.016
		var inclination:=smoothstep(.67,.929,drink)*(1.-smoothstep(1.322,1.865,drink))*atan2(.024+.072*amount,.085)
		var pose:=Drink.raise_to_lips(game,deck,base,-PI*.5,.85,f,inclination)
		cup.transform=pose*Transform3D(Basis(UP,PI*.5),Basis(UP,PI*.5)*(saucer-base))
		var previous:=level
		level=capacity*(1.-amount)
		consumed+=LIMIT*(previous-level)
		if drink>=2.05:
			cup.transform=Transform3D(Basis.IDENTITY,saucer)
			game.sound.field.hit(&"glass",cup.global_position,-19.,1.37,2.2)
			drink=-1.
	if serve>=0. or not packets.is_empty() or not spray.is_empty():
		carry=minf(carry+dt,STEP*10.)
		while carry>=STEP:
			carry-=STEP
			_advance(game,forces,STEP)
		line.start()
		drops.start()
		var prev:Vector3=pot.transform*EYE
		for i in range(packets.size()-1,-1,-1):
			var drop:=packets[i]
			var r:=sqrt(drop.amount/maxf(.3,drop.v.length())/(STEP*PI*1000000.))
			if prev.distance_to(drop.pos)<.029:
				line.line(prev,drop.pos,r)
			else:drops.dot(drop.pos,r,drop.v*.003)
			prev=drop.pos
		for bead in spray:drops.dot(bead.pos,.0021,bead.v*.0036)
		line.finish()
		drops.finish()
	var a:Vector3=forces.at(cup.position)
	tilt=tilt.lerp(Vector2(a.x,a.z).limit_length(1.1)*.051,1.-exp(-7.1*dt))
	excitation-=(313.*wave+6.91*excitation)*dt
	wave+=excitation*dt
	liquid()

func balance() -> float:
	return kettle+residual+LIMIT*level+wasted+consumed

