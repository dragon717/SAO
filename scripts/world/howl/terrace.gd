extends RefCounted
## Front railing, sliding floor, crossed stays and striped extension share
## the crank travel. Deck space X points *into* the house.
const X0:=-8.665
const MIN_Z:=-2.319
const MAX_Z:=.164
const FLOOR:=3.45
const STROKE:=1.947
const UP:=Vector3.UP
const LAYER:=32
const Art=preload("res://scripts/world/art.gd")
var requested:=false
var fraction:=0.
var travel:=0.
var speed:=0.
var opening:=false
var supported:=false
var carriage:Node3D
var shade:Node3D
var textile:Node3D
var board:Node3D
var crank:Node3D
var deck:Node3D
var movable:StaticBody3D
var platform:CollisionShape3D
var front:CollisionShape3D
var sidewalls:Array[CollisionShape3D]=[]
var bars:Array[Node3D]=[]
var pins:Array[Node3D]=[]
var cursor:=0
var rests:Dictionary={}
var lock:=false
var click:=0
var extension_at:=Vector3.ZERO

func collision(center:Vector3,dimensions:Vector3) -> CollisionShape3D:
	var shape:=CollisionShape3D.new()
	shape.shape=BoxShape3D.new()
	shape.shape.size=dimensions
	shape.position=center
	movable.add_child(shape)
	return shape

func setup(room):
	deck=room.deck
	carriage=deck.get_node("MoveBalustrade")
	branch("TerraceGeraniums1",1.356)
	shade=deck.get_node("MoveSunRail")
	textile=deck.get_node("MoveExtensionShade")
	board=deck.get_node("MoveBoarding")
	crank=deck.get_node("MoveCrank")
	extension_at=room.pins.extension
	for part in [carriage,shade,textile,board]:rests[part]=part.position
	movable=StaticBody3D.new()
	movable.name="SunDeck"
	movable.collision_layer=LAYER
	movable.collision_mask=0
	deck.add_child(movable)
	for ends in [Vector2(-4.41,MIN_Z),Vector2(MAX_Z,3.858)]:
		collision(Vector3(X0,FLOOR+1.094,(ends.x+ends.y)*.5),Vector3(.091,2.188,ends.y-ends.x))
	platform=collision(Vector3.ZERO,Vector3(STROKE,.181,2.489))
	front=collision(Vector3.ZERO,Vector3(.094,2.188,2.489))
	var dark=Art.material(Color("#463236"),.576)
	var gold=Art.material(Color("#bd8751"),.67)
	var wood=Art.material(Color("#83462b"),.092)
	for side:float in [MIN_Z,MAX_Z]:
		sidewalls.append(collision(Vector3.ZERO,Vector3(.06,2.19,.081)))
		for i in 21:
			var bar:=Art.spindle(deck,Vector3.ZERO,1.,1.,1.,wood if i==0 else gold if i in [2,6,14] else dark,9)
			bar.layers=LAYER
			bars.append(bar)
		for i in 4:
			var q=Art.gem(deck,Vector3.ZERO,Vector3(.068,.068,.041),gold,10)
			q.layers=LAYER
			pins.append(q)
	reset()

func branch(label:String,by:float):
	var flowers:Node3D=deck.get_node(label)
	flowers.position.z+=by

func above(foot:Vector3) -> bool:
	return foot.x<X0+.34 and foot.z>=MIN_Z-.23 and foot.z<=MAX_Z+.23 and absf(foot.y-FLOOR)<1.1

func command(game,pos:Vector3):
	var party=game.keep.cabin.crossing
	if requested and (above(pos) or (party.walking_together and above(party.guest_at)) or party.hero.busy() or party.guest.busy()):
		game.note("请先离开伸出的木台")
		return
	requested=not requested
	game.sound.field.hit(&"joint",deck.to_global(extension_at),-11.,.863,4.1)
	game.note("展开阳台" if requested else "收回阳台")

func reset():
	requested=false
	travel=0.
	fraction=0.
	speed=0.
	click=0
	lock=false
	pose()

func step(game,dt:float,pos:Vector3):
	# Reopen if someone has stepped on while the mechanism was starting.
	if not requested and fraction>.02 and above(pos):requested=true
	var before:=fraction
	var wanted:=float(requested)
	if fraction==wanted and speed==0.:return
	var delta:=wanted-fraction
	speed=move_toward(speed,clampf(delta*4.,-.439,.439),dt*1.046)
	fraction=clampf(fraction+speed*dt,0.,1.)
	if absf(wanted-fraction)<.0018 or (wanted-before)*(wanted-fraction)<0.:
		speed=0.
		fraction=wanted
		game.sound.field.hit(&"joint",deck.to_global(extension_at),-10.,.58,5.5)
		game.sound.field.hit(&"glass",deck.to_global(extension_at),-22.,.938,2.4)
	if floori(9.*fraction)!=click:
		click=floori(9.*fraction)
		game.sound.field.hit(&"joint",crank.global_position,-21.,1.073+.089*(click%2),3.36)
	pose()

func beam(a:Vector3,b:Vector3,r:float):
	var bar:=bars[cursor]
	cursor+=1
	var line:=b-a
	bar.visible=line.length_squared()>.00004 and travel>.001
	if not bar.visible:return
	bar.transform=Transform3D(Basis(Quaternion(UP,line.normalized())).scaled_local(Vector3(r,line.length(),r)),.5*(a+b))

func pose():
	travel=STROKE*fraction
	var lift:=smoothstep(.78,.999,fraction)
	var offset:=Vector3.LEFT*travel
	crank.rotation.x=-TAU*2.064*fraction
	carriage.position=rests[carriage]+offset
	shade.position=rests[shade]+offset
	textile.position=rests[textile]+offset-UP*.026
	board.position=rests[board]+offset+UP*(.131*lift)
	var px:=X0-travel
	var top:=FLOOR-.137+.131*lift
	platform.position=Vector3(px+.5*STROKE,top-.09,-1.0775)
	supported=fraction>.997
	front.position=Vector3(px,FLOOR+1.094,-1.0775)
	cursor=0
	for i in 2:
		var z:float=MAX_Z if i else MIN_Z
		var q:=Vector3(X0,FLOOR,z)
		var p:=q+offset
		sidewalls[i].position=q+offset*.5+UP*1.094
		sidewalls[i].shape.size=Vector3(maxf(.062,travel),2.19,.084)
		for y:float in [1.071,.751,.422,.134,2.526]:beam(q+UP*y,p+UP*y,.032 if y>1. else .017)
		for j in 4:
			var at:=q+offset*((j+1.)/5.)
			beam(at+UP*.062,at+UP*1.064,.017)
		# Crossed links retain their length as the two end carriages slide.
		var cell:=(travel+.38)*.25
		var drop:=sqrt(maxf(.0,.686*.686-cell*cell))
		for j in 4:
			var a:=q+Vector3(.38-cell*j,-.171,0.)
			var b:=a+Vector3.LEFT*cell
			beam(a,b-UP*drop,.033)
			beam(a-UP*drop+Vector3.BACK*.059,b+Vector3.BACK*.059,.034)
			pins[i*4+j].position=(a+b)*.5-UP*drop*.5+Vector3.BACK*.028
			pins[i*4+j].visible=travel>.001
		beam(q+Vector3(.38,-.176,.0),p-UP*.176,.039)
		beam(q+Vector3(.38,-.176-drop,.0),p-UP*(.176+drop),.032)
		beam(p+UP*1.209,p+Vector3(.0,2.479,.0),.019)
		# A stiff lower rail and two diagonal stays support the far edge.
		beam(p+UP*.021,p+Vector3(.0,-.174,.0),.027)
	assert(cursor==bars.size())
	movable.force_update_transform()

