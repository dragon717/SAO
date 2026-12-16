extends RefCounted
## Gameplay only. The four channels are heat, frost, petals and integrity.
## Rendering reads this state after resolution and cannot report hits.
const Arts=preload("res://scripts/gameplay/arts.gd")
const Climate=preload("res://scripts/gameplay/fur_climate.gd")
var coats:={}
const HEALTHY:=Vector4(0,0,0,1)
var actors:Array[Node3D]=[]
var colliders:Array=[]
var heights:=PackedFloat32Array()
var radii:=PackedFloat32Array()
var state:Array[Vector4]=[]
var hostile:=-1
var trial
var land
var guests
var cooldown:=PackedFloat32Array()
var fracture_at:={}
var fragments:=0
var relayed:=0

func setup(game) -> void:
	land=game.land
	trial=game.trial
	if game.place=="meadow":
		guests=game.guests
		for i in guests.actors.size():
			register(guests.actors[i],guests.blocks[i],[1.13,1.05,1.16,1.05][i],[.71,.34,.37,.34][i])
		for i in guests.sprites.size():
			register(guests.sprites[i],null,.11 if i<3 else .04,.11 if i<3 else .05)
	elif game.place=="arena":
		register(land.keeper,null,.95,.37)
	hostile=actors.size()
	register(trial.model,trial.actor,.67,.55)
	if game.place=="meadow":
		coats[0]=Climate.new()
		coats[0].setup(guests.body,false)
	coats[hostile]=Climate.new()
	coats[hostile].setup(trial.model.get_child(0),true)

func register(actor:Node3D,collider,height:float,radius:float) -> void:
	actors.append(actor)
	colliders.append(collider)
	heights.append(height)
	radii.append(radius)
	state.append(HEALTHY)
	cooldown.append(0.)

func position_of(i:int) -> Vector3:
	if fracture_at.has(i): return fracture_at[i]
	return actors[i].global_position+Vector3.UP*heights[i]

func distance_to(i:int,p:Vector3) -> float:
	var offset:=p-position_of(i)
	offset.y=maxf(0.,absf(offset.y)-heights[i]*.67)
	return offset.length()-radii[i]

func interactable(i:int) -> bool:
	return state[i].w>0. and state[i].y<.55

func hit(game,slot:int,at:Vector3,radius:float,amount:float,hot:=false) -> void:
	if slot==Arts.TIME or game.place=="room" and not trial.active(): return
	for i in actors.size():
		if i==hostile and not trial.active(): continue
		if distance_to(i,at)>radius: continue
		var s:=state[i]
		if s.w<=0. and slot!=Arts.GROWTH: continue
		var damage:=0.
		if coats.has(i):
			var climate:Climate=coats[i]
			var lost:=climate.shed
			climate.expose(slot,at,amount)
			if climate.shed>lost:
				var fx=game.fx.sorcery.particles
				for j in mini(36,climate.shed-lost):
					var a:=j*2.39996
					fx.grain(fx.STAR,at,Vector3(cos(a),.38+sin(a*3.11),sin(a)),.54,Vector2(.052,.026),Color("#a6edff"),.4,3.2,.0,a,5.)
			if slot==Arts.FIRE and climate.wet>.08 and climate.heat<.45: s.y=0.
		match slot:
			Arts.FIRE,Arts.EXPLOSION:
				if s.y>.46:
					s.y=0.
					s.x=.23
				else:
					s.x=1.
				s.z=0.
				damage=1. if slot==Arts.EXPLOSION else .31+.19*amount
				if coats.has(i) and slot==Arts.FIRE:
					s.x=coats[i].heat
					damage*=lerpf(.18,1.,s.x)
			Arts.FROST:
				s.x=0.
				s.y=1.
				s.z=0.
			Arts.WATER:
				s.x=0.
				s.y=maxf(0.,s.y-.29*amount)
			Arts.GROWTH:
				s=Vector4(0.,0.,1.,1.)
			Arts.WIND,Arts.TORNADO:
				if guests and i==3 and s.y<.55:guests.gust(at,amount)
				damage=1. if s.y>.6 else (.14+.19*amount if slot==Arts.WIND else .09)
				if hot: s.x=1.
				s.z*=.5
			Arts.SINGULARITY: damage=.155*amount
			Arts.CLEAVE: damage=1.
		# The trial remains the sole authority for enemy HP and victory.
		if i!=hostile: s.w=maxf(0.,s.w-damage)
		_apply_state(game,i,s)

func slice(game,origin:Vector3,a:Vector3,b:Vector3) -> void:
	var normal:=a.cross(b).normalized()
	if normal.is_zero_approx(): return
	for i in hostile:
		var delta:=position_of(i)-origin
		if delta.length()>36. or absf(delta.dot(normal))>radii[i]+.06: continue
		var flat:=delta.slide(normal).normalized()
		if a.angle_to(flat)+flat.angle_to(b)>a.angle_to(b)+.015: continue
		var s:=state[i]
		s.w=0.
		_apply_state(game,i,s)

func _apply_state(game,i:int,s:Vector4) -> void:
	if state[i]==s: return
	if state[i].w>.0 and s.w<=.0:
		fracture_at[i]=position_of(i)
		fragments+=1
		var particles=game.fx.sorcery.particles
		var count:=12 if radii[i]<.17 else 52
		var color:=Color("#92dbff") if s.y>.4 else Color("#ffd693")
		for j in count:
			var a:=j*2.39996
			var direction:=Vector3(cos(a),sin(a*3.47)*.9+.4,sin(a))
			var p:=position_of(i)+Vector3(direction.x*radii[i]*.6,(j/float(count)-.5)*heights[i],direction.z*radii[i]*.6)
			particles.grain(particles.STAR,p,direction*(.8+.4*sin(a*5.)),.57+.22*cos(a),Vector2(.058,.037),color,1.3,.36,.06,a,4.)
	if s.w>0.: fracture_at.erase(i)
	var transition:bool=(state[i].w>0.)!=(s.w>0.)
	state[i]=s
	if transition: _resolve(i)

func _resolve(i:int) -> void:
	if i==hostile: return
	var alive:=state[i].w>0.
	actors[i].visible=alive
	if colliders[i]!=null:
		colliders[i].collision_layer=([1,1,1,8][i] if alive else 0)

func advance_coats(dt:float) -> void:
	for i:int in coats:
		if state[i].w<=0. or (i==hostile and not trial.active()): continue
		var climate:Climate=coats[i]
		var foot:=actors[i].global_position
		var burning:bool=land.fires.has(land.cell_at(foot)) and state[i].y<.2
		climate.advance(dt,burning)

func environmental_tick(game,dt:float) -> void:
	for i in actors.size():
		if i==hostile and not trial.active():
			state[i]=HEALTHY
			continue
		var s:=state[i]
		if s.w<=0.: continue
		var foot:=actors[i].global_position
		var cell:Vector2i=land.cell_at(foot)
		var mapped:=Rect2i(0,0,land.SIZE,land.SIZE).has_point(cell)
		var surface:Color=land.image.get_pixelv(cell) if mapped else Color.BLACK
		var wet:bool=game.place=="meadow" and land.shore(foot.x,foot.z)<0. and foot.y<land.WATER_Y+.08
		cooldown[i]=maxf(0.,cooldown[i]-dt)
		s.x=maxf(0.,s.x-dt*.26)
		s.y=maxf(0.,s.y-dt*.22)
		s.z=maxf(0.,s.z-dt*.16)
		if wet: s.x=0.
		if surface.g>.5 and s.y<.22 and s.x<=0. and not wet:
			s.y=.41
		if land.fires.has(cell) and not wet and s.y<.2:
			if s.x<=.01: relayed+=1
			s.x=maxf(s.x,.87)
			s.z=0.
		elif surface.g>.5 and s.x>.0:
			s.x=0.
		if s.x>.24:
			if i!=hostile: s.w=maxf(0.,s.w-dt*.23)
			elif trial.active(): trial.strike(position_of(i),.96,dt*4.)
			if cooldown[i]<=0.:
				# A hot body can carry fire onto another dry cell. Never keep
				# feeding spent ash or overwrite a frozen cell on the way.
				cooldown[i]=.61
				for off in [Vector2i.ZERO,Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN]:
					var adj:Vector2i=cell+off
					if not Rect2i(0,0,land.SIZE,land.SIZE).has_point(adj): continue
					var pigment:Color=land.image.get_pixelv(adj)
					if pigment.r>.5 or pigment.g>.5: continue
					var p:=Vector3(adj.x-63.5,0,adj.y-63.5)
					if game.place=="meadow" and land.shore(p.x,p.z)<0.: continue
					land.paint(p,.1,land.ASH,true)
					relayed+=1
					break
		_apply_state(game,i,s)

func capture() -> Dictionary:
	var fields:={}
	for i:int in coats: fields[i]=coats[i].capture()
	return {"coats":fields,"fractures":fracture_at.duplicate(),"surface":state.duplicate(),"cooldown":cooldown.duplicate(),"fragments":fragments,"relayed":relayed}

func restore(frame:Dictionary) -> void:
	for i:int in coats: coats[i].restore(frame.coats[i])
	fracture_at=frame.fractures.duplicate()
	state.assign(frame.surface)
	cooldown=frame.cooldown.duplicate()
	fragments=frame.fragments
	relayed=frame.relayed
	for i in hostile: _resolve(i)
