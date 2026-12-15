extends RefCounted
## The coffee, breakfast tea and pre-poured veranda tea are actual pieces
## of the Blender set. A sip moves the porcelain and lowers its own surface.
const UP:=Vector3.UP
const DURATION:=2.411
const STEPS:=3
var cups:Array[Dictionary]=[]
var index:=-1
var time:=-1.
var before:=0.
var taken:=0.
var deck:Node3D
var handle:=Vector3.ZERO
var tilted:=.0
var closest:=INF
var peak:=.0
var lean:=.0
var eye:Node3D
var eye_home:=Vector3.ZERO

func setup(room):
	deck=room.deck
	for row:Array in deck.get_meta("drinks"):
		var tag:String=row[0]
		var name:="Move"+tag
		var model:MeshInstance3D=deck.get_node(name)
		var fill:MeshInstance3D=deck.get_node(name+"Fill")
		var tea:bool=row[1]=="tea"
		var yaw:float=row[3]-(.019 if tag!="RoseTea" else .0)
		var vapor:MeshInstance3D=room.mist(deck,fill.position+UP*.142,Vector2(.146,.263),.117)
		cups.append({"tag":tag,"label":"红茶" if tea else "咖啡","node":model,"fill":fill,
			"s":float(row[2]),"yaw":yaw,"rest":model.transform,"surface":fill.transform,
			"level":1.,"sips":0,"steam":vapor,"sway":Vector2.ZERO})
	reset()

func reset():
	for c:Dictionary in cups:
		c.sips=0
		c.level=1.
		c.sway=Vector2.ZERO
	rest()
	closest=INF
	peak=0.
	taken=0.

func rest():
	release_view()
	index=-1
	time=-1.
	tilted=0.
	for c:Dictionary in cups:
		c.node.transform=c.rest
		liquid(c,.0)

func release_view():
	lean=0.
	if is_instance_valid(eye):eye.position=eye_home
	eye=null

func offer(room):
	if index>=0 or room.tea.drink>=0. or room.tea.serve>=0.:return
	var i:=0
	for c:Dictionary in cups:
		var pt:Vector3=c.rest.origin+UP*(.086*c.s)
		var near:Vector3=pt-room.eye
		var depth:float=near.dot(room.view_dir)
		if depth>.0 and depth<2.33 and (near-room.view_dir*depth).length()<.141:
			var label:String="喝一口"+c.label if c.level>.001 else c.label+"杯已空"
			room.offer("Drink"+str(i),label,pt,2.34,.967,.172)
		i+=1
	if room.tea.level>.039:
		room.offer("Brew","喝一口热茶",room.tea.cup.position+UP*.036,2.43,.994,.099)
	else:
		room.offer("Brew","倒一杯茶",room.tea.cup.position+UP*.036,2.39,.996,.065)
	room.offer("Brew","倒一杯茶" if room.tea.level<=.039 else "喝一口热茶",room.tea.pot.position+UP*.16,2.39,.993,.052)

func start(game,room,id:int):
	if index>=0 or room.tea.drink>=0. or room.tea.serve>=0.:return
	var c:=cups[id]
	if c.level<=.001:
		game.note(c.label+"已经喝完了")
		return
	index=id
	time=.0
	before=c.level
	closest=INF
	peak=0.
	if not game.xr_active():
		eye=game.player.eye
		eye_home=eye.position
	handle=c.rest.origin+Basis(UP,c.yaw)*Vector3(.117,.074,.0)*float(c.s)
	room.touch.cue("Drink",handle,DURATION)
	game.sound.field.hit(&"glass",c.node.global_position,-22.,1.59,1.44)

static func mouth_frame(game,parent:Node3D) -> Transform3D:
	var player=game.player
	var eye:Transform3D=game.xr.head.global_transform if game.xr_active() else player.eye.global_transform
	var forward:=(-eye.basis.z).slide(UP).normalized()
	if forward.length_squared()<.3:forward=player.facing()
	var mouth:=eye.origin+forward*(.226 if game.xr_active() else .125)-UP*.083
	return parent.global_transform.affine_inverse()*Transform3D(Basis.looking_at(forward,UP),mouth)

static func raise_to_lips(game,parent:Node3D,base:Vector3,yaw:float,s:float,lift:float,tilt:float) -> Transform3D:
	var mouth:=mouth_frame(game,parent)
	var straight:=Basis(UP,yaw)
	var axes:=straight.slerp(mouth.basis,lift)*Basis(Vector3.RIGHT,tilt)
	# Rotate at the drinking rim. A tilt about the centre would drive
	# the leading lip through the face as the cup is tipped.
	var to:=mouth.origin-axes*Vector3(.0,.128,.094)*s
	var slide:=smoothstep(.12,.97,lift)
	var pos:=base.lerp(to,slide)
	pos.y=lerpf(base.y,to.y,smoothstep(.0,.914,lift))+.121*sin(PI*lift)
	pos+=mouth.basis.x*(.096*sin(lift*PI))
	return Transform3D(axes,pos)

func liquid(c:Dictionary,angle:float):
	var height:float=(.027+.075*c.level)*c.s
	var frame:Transform3D=c.node.transform
	var up:=Vector3(-c.sway.x,1.,-c.sway.y).normalized()
	var surface:=Basis(Quaternion(UP,up))*frame.basis*Basis(UP,c.yaw)*Basis(Vector3.RIGHT,-angle)
	var r:float=.765+.235*c.level
	var stretched:=surface.scaled_local(Vector3(r,1.,r/maxf(.719,cos(angle))))
	c.fill.transform=Transform3D(stretched*Basis(UP,-c.yaw),frame*Vector3(.0,height,.0))
	c.fill.visible=c.level>.002
	c.steam.visible=c.level>.03
	c.steam.position=c.fill.position+UP*.135

func update(game,room,dt:float):
	if index>=0:
		var c:=cups[index]
		time+=dt
		var lift:=smoothstep(.317,1.024,time)*(1.-smoothstep(1.478,2.107,time))
		var distance:float=c.rest.origin.slide(UP).distance_to(deck.to_local(game.player.global_position).slide(UP))
		var near:=smoothstep(.0,.293,time)*(1.-smoothstep(2.11,2.405,time))
		lean=near*(1.-smoothstep(.12,.832,lift))*smoothstep(.319,.941,distance)
		if eye:
			eye.position=eye_home if game.player.third_person else eye_home+Vector3(.0,-.165,-.341)*lean
		var flow:=smoothstep(1.044,1.473,time)
		var level:=maxf(.0,before-flow/float(STEPS))
		taken+=float(c.level)-level
		c.level=level
		var sip:=smoothstep(.766,1.056,time)*(1.-smoothstep(1.478,1.797,time))
		tilted=sip*atan2(.028+.072*(1.-level),.086)
		var pose:=raise_to_lips(game,deck,c.rest.origin,c.yaw,c.s,lift,tilted)
		c.node.transform=pose*Transform3D(Basis(UP,-c.yaw),Vector3.ZERO)
		var lip:Vector3=pose*(Vector3(.0,.128,.094)*float(c.s))
		closest=minf(closest,lip.distance_to(mouth_frame(game,deck).origin))
		peak=maxf(peak,pose.origin.y-c.rest.origin.y)
		handle=pose*(Vector3(.134,.069,.0)*float(c.s))
		if time>=DURATION:
			release_view()
			c.node.transform=c.rest
			c.sips+=1
			time=-1.
			tilted=.0
			index=-1
			game.sound.field.hit(&"glass",c.node.global_position,-20.,1.44,1.4)
	for i in cups.size():
		var c:=cups[i]
		var g:Vector3=room.forces.at(c.node.position)
		c.sway=c.sway.lerp(Vector2(g.x,g.z).limit_length(1.24)*.065,1.-exp(-6.3*dt))
		liquid(c,tilted if i==index else .0)
