extends "res://scripts/gameplay/magic_particles.gd"
## Small Magic v2.2.1 spell emitters, in linear RGB and metres.
const GOLD := Color(1,.65,.2)
const VIOLET := [Color(.75,.5,1),Color(1,.95,1),Color(1,.8,.45),Color(.5,.35,1)]
const PETALS := [Color(1,.55,.75),Color(1,.97,.9),Color(1,.85,.3),Color(.35,.72,.16),Color(.5,.82,.2)]
const HEIGHTS := [3.5,7.5,11.5,16.,21.,27.]
const RADII := [9.,4.8,7.2,3.8,11.5,3.]
const SIDES := [3,4,6,5,8,3]
const FIELD_SCALE := 6.3/13.0

func number(rate: float, dt: float) -> int:
	var n := rate*dt
	return floori(n) + int(randf() < fmod(n,1.))

func circle() -> Vector3:
	var a := randf()*TAU
	return Vector3(cos(a),0,sin(a))

func noise_vector(width: float) -> Vector3:
	return Vector3(randf_range(-width,width),randf_range(-width,width),randf_range(-width,width))

func gather(slot: int, tip: Vector3, power: float, dt: float) -> void:
	if slot == Arts.FIRE:
		for i in number(24.+50.*power,dt):
			grain(FLAME,tip+Vector3(randf_range(-.05,.05),-.03,randf_range(-.05,.05)),Vector3(randf_range(-.12,.12),randf_range(.2,.5),randf_range(-.12,.12)),randf_range(.2,.38),Vector2(.022+.04*power,.04+.055*power),Color(1,1,1,.9))
	elif slot == Arts.WIND:
		for i in number(40.*(.4+power),dt):
			var radial := circle()
			grain(STREAK,tip+radial*randf_range(.05,.1),radial.cross(Vector3.UP)*.5,.3,Vector2.ONE*.004,Color(.9,1,.95,.5))

func launch(slot: int, tip: Vector3, direction: Vector3) -> void:
	if slot == Arts.FIRE:
		for i in 14: grain(SPARK,tip,direction*6.+noise_vector(3.),randf_range(.3,.6),Vector2(.03,.01),GOLD,2.)
	else:
		for i in 26: grain(STREAK,tip+noise_vector(.3),direction*26.+noise_vector(7.),randf_range(.22,.37),Vector2.ONE*.012,Color(.92,1,.96,.5),0,0,0,randf_range(30,60))

func fire_trail(p: Vector3, v: Vector3, power: float, age: float, dt: float) -> void:
	for i in number(130.+150.*power,dt):
		var size := Vector2(.13+.2*power,.24+.34*power)*minf(1.,.25+age*3.)
		grain(FLAME,p+noise_vector(.1+.2*power),v*.12+Vector3(randf_range(-.6,.6),.8,randf_range(-.6,.6)),randf_range(.22,.47),size,Color.WHITE,0,0,0,randf()*TAU)
	grain(SPARK,p,v,.05,Vector2((.12+.14*power)*minf(1.,.2+age*3.),.1+.1*power),Color(1,.72,.3,.9))
	grain(GLOW,p,Vector3.ZERO,.07,Vector2.ONE*(.6+.6*power),Color(1,.5,.12,.16))
	if randf()<20.*dt: grain(SPARK,p,noise_vector(3),randf_range(.5,1.),Vector2(.035,.01),GOLD,1.,-4.)
	if randf()<14.*dt: grain(MIST,p,Vector3.UP*.6,1.1,Vector2(.25,1.1+power),Color(.12,.12,.15,.3))

func fire_burst(p: Vector3, power: float, water: bool) -> void:
	if water:
		for i in ceili(14.+18.*power):
			var spray:=circle()*randf_range(.6,2.4)
			grain(MIST,p+spray*.13,spray+Vector3.UP*randf_range(1.13,3.8),randf_range(.55,1.57),Vector2(.47,.87),Color(.74,.864,.93,.24),1.)
			grain(SPARK,p+spray*.12,spray*1.71+Vector3.UP*randf_range(1.4,4.4),.51,Vector2(.023,.012),Color(.53,.83,.87),1.,-8.)
		return
	for i in ceili(31.+56.*power):
		var up := randf()
		var speed := randf_range(2,9)*(1.+power)
		var v := circle()*speed*(1.-up*.6)+Vector3.UP*(1.+up*speed*.8)
		grain(FLAME,p+Vector3(randf_range(-.3,.3),.2,randf_range(-.3,.3)),v,randf_range(.35,.9),Vector2(.27+.44*power,.59+.83*power),Color(1.,1.,1.,.74),2.4)
	for i in ceili(40.+90.*power):
		grain(SPARK,p+Vector3.UP*.3,circle()*randf_range(4,16)+Vector3.UP*randf_range(3,12),randf_range(.8,2.),Vector2(.045,.012),GOLD,.6,-9.)
	for i in ceili(7.+9.*power):
		var width := (1.5+2.3*power)*.5
		grain(MIST,p+Vector3(randf_range(-width,width),randf_range(.6,1.6),randf_range(-width,width)),Vector3(randf_range(-1.2,1.2),randf_range(1.8,3.6),randf_range(-1.2,1.2)),randf_range(2.6,4.6),Vector2(.9+power,3.2+2.4*power),Color(.163,.141,.166,.34),.5,0,1.)
	grain(GLOW,p+Vector3.UP*.8,Vector3.ZERO,.28,Vector2(2.+2.5*power,5.+7.*power),Color(1,.76,.43,.36))
	grain(GLOW,p+Vector3.UP*1.2,Vector3.ZERO,1.3,Vector2(3.+3.*power,6.+7.*power),Color(1,.4,.08,.108))

func gust(p: Vector3, direction: Vector3, power: float, age: float, dt: float) -> void:
	var forward := Vector3(direction.x,0,direction.z).normalized()
	var side := forward.cross(Vector3.UP)
	var wide := 4.5+4.5*power
	var fade := minf(1.,age/.12)
	for i in number(150.*(.3+.7*fade)*wide/4.5,dt):
		var pt := p+side*randf_range(-wide,wide)-forward*randf_range(0,9)+Vector3.UP*(.25+3.2*randf()**2)
		grain(STREAK,pt,forward*25.3+Vector3.UP*randf_range(-1.2,1.2),randf_range(.35,.65),Vector2.ONE*.03,Color(.94,1,.97,.5),0,0,0,randf_range(55,125))
	for i in number(34.*fade,dt):
		grain(MIST,p+side*randf_range(-wide,wide)+Vector3.UP*.5,forward*11.+Vector3.UP*randf_range(.6,1.6),randf_range(.9,1.6),Vector2(.35,1.7),Color(.97,.98,.9,.13),1.4)
	for i in number(90.,dt):
		var petal := randf()<.25
		grain(LEAF,p+side*randf_range(-wide,wide)*.8+Vector3.UP*.25,forward*randf_range(9,18)+Vector3.UP*randf_range(2,6),randf_range(1.2,2.2),Vector2.ONE*(.045 if petal else .07),PETALS.pick_random() if petal else Color(.3,.62,.12),.9,-5,0,randf()*TAU,randf_range(-9,9))

func pour(slot: int, tip: Vector3, target: Vector3, hold: float, dt: float) -> void:
	var ice := slot == Arts.FROST
	var far := maxf(.01,tip.distance_to(target))
	var direction := tip.direction_to(target)
	var spread := 1.2+4.3*(1.-exp(-hold*.55)) if ice else 1.4+4.4*(1.-exp(-hold*.5))
	for i in number(200. if ice else 150.,dt):
		var speed := randf_range(16,22) if ice else randf_range(13,17)
		var life := far/speed
		var v := direction*speed
		var tint := Color(.3,.72,1) if randf()<.5 else Color(.75,.95,1)
		var gravity := 0.
		if ice:
			v+=noise_vector(speed*.055)
			life=minf(life,1.1)
		else:
			v+=noise_vector(.7)+Vector3.UP*(3.5*life)
			tint=Color(1,.88,.4) if randf()<.35 else Color(.45,1,.3)
			gravity=-7.
		var pick := randf()
		if pick < (.36 if ice else .34): grain(SPARK,tip,v,life,Vector2(.03,.06),tint,0,gravity)
		elif pick < (.6 if ice else .58): grain(STAR,tip,v*(.95 if ice else 1.),life,Vector2(.05,.1),Color(.85,.97,1) if ice else tint,.1 if ice else 0.,gravity)
		elif pick < (.8 if ice else .78): grain(GLOW,tip,v,life,Vector2(.12,.75) if ice else Vector2(.1,.6),Color(.25,.65,1,.2) if ice else Color(.35,.9,.25,.16),0,gravity)
		elif ice: grain(MIST,tip,v,minf(.9,life),Vector2(.07,.8),Color(.42,.66,1,.3),.2)
		else: grain(LEAF,tip,v,life,Vector2(.012,.085),PETALS.pick_random(),0,gravity,0,randf()*TAU,randf_range(-9,9))
	if ice:
		frost_ground(target,spread,dt)
		return
	for i in number(150.,dt):
		var radial:=circle()
		var pick:=randf()
		var at:=target+radial*spread*sqrt(randf())+Vector3.UP*.14
		var tint := Color(1,.9,.45) if randf()<.4 else Color(.5,1,.35)
		if pick<.3: grain(STAR,at,Vector3.UP*randf_range(.8,2.6),randf_range(1,2),Vector2(.13,.04),tint)
		elif pick<.5: grain(STREAK,at,Vector3.UP*randf_range(2.2,3.7),randf_range(.9,1.5),Vector2.ONE*.02,Color(tint,.7),0,0,0,randf_range(22,38))
		elif pick<.78: grain(LEAF,at,radial.cross(Vector3.UP)*2.4+Vector3.UP*randf_range(.9,2.7),randf_range(1.4,2.4),Vector2(.1,.15),PETALS.pick_random(),.5,-.6,0,randf()*TAU,randf_range(-8,8))
		elif pick<.9: grain(STREAK,at,radial*5.,minf(1.2,spread/5.),Vector2.ONE*.02,Color(tint,.8),0,0,0,randf_range(12,22))
		else: grain(GLOW,at,Vector3.ZERO,randf_range(1,1.6),Vector2(1,2.4),Color(.6,1,.3,.09))
	for i in number(22.,dt):
		var at := target+circle()*spread*randf_range(.8,1.)+Vector3.UP*.35
		var tint:Color=PETALS[randi()%3]
		grain(STAR,at,Vector3.ZERO,.4,Vector2(.3,.08),Color(1,.95,.6))
		for k in 6: grain(LEAF,at,Vector3(randf_range(-1.3,1.3),randf_range(1.4,3.),randf_range(-1.3,1.3)),randf_range(.9,1.5),Vector2(.07,.1),tint,.6,-4,0,randf()*TAU,randf_range(-10,10))

func blast_charge(center: Vector3, charge: float, dt: float) -> void:
	var s := FIELD_SCALE
	for i in number(5.+22.*charge,dt):
		var radial := circle()
		var p := radial*(4.+8.*charge)*randf_range(.25,1.)+Vector3.UP*randf_range(.5,2.5)
		grain(RUNE,center+p*s,(radial.cross(Vector3.UP)*2.2+Vector3.UP*randf_range(1.5,4.))*s,randf_range(1.4,2.2),Vector2(.3,.55)*s,Color(1,.5,.12),0,0,0,0)
	var top := center+Vector3.UP*27.*s
	for i in number(20.+130.*charge,dt):
		var el := randf_range(-.35,.65)*1.6
		var radial := circle()*cos(el)+Vector3.UP*sin(el)
		var d := randf_range(9,21)
		var speed := randf_range(13,22)
		grain(SPARK,top+radial*d*s,-radial*speed*s,d/speed,Vector2(.09,.03)*s,Color(1,.45,.1))
	grain(GLOW,top,Vector3.ZERO,.07,Vector2.ONE*(1.+4.*charge)*s,Color(1,.45,.1,.5*charge))

func blast_burst(p: Vector3, s: float) -> void:
	for i in 110:
		grain(FLAME,p+Vector3(randf_range(-1,1),randf_range(.5,1.1),randf_range(-1,1))*s,(circle()*randf_range(16,46)+Vector3.UP*randf_range(.5,3.5))*s,randf_range(.5,1.2),Vector2(randf_range(.8,1.8),randf_range(1.8,3.4))*s,Color.WHITE,1.8)
	for i in 320:
		grain(SPARK,p+Vector3.UP*s,(circle()*randf_range(12,58)+Vector3.UP*randf_range(8,46))*s,randf_range(1.5,4.3),Vector2(.1,.03)*s,GOLD,.35,-14.*s)
	for j in HEIGHTS.size():
		for i in 16:
			var radial := circle()
			grain(RUNE,p+(radial*float(RADII[j])+Vector3.UP*float(HEIGHTS[j]))*s,(radial*randf_range(6,18)+Vector3.UP*randf_range(-3,3))*s,randf_range(1.,1.8),Vector2(.9,.3)*s,Color(1,.75,.4),1.2,0,0,0)
	grain(GLOW,p+Vector3.UP*4.*s,Vector3.ZERO,.5,Vector2(12,70)*s,Color(1,.85,.6,1.2))
	grain(GLOW,p+Vector3.UP*6.*s,Vector3.ZERO,2.4,Vector2(16,44)*s,Color(1,.35,.06,.35))

func draw_field(slot: int, p: Vector3, age: float, heat: float, dt: float) -> void:
	var s := FIELD_SCALE
	if slot==Arts.TORNADO and age>=1.45 and age-dt<1.45: tornado_strike(p)
	field_kind=slot
	field_center=p
	field_scale=s
	field_power=smoothstep(0.,.6,age)*(.45+.55*(.3+.7*(1.-exp(-age*.5)))) if slot==Arts.SINGULARITY else smoothstep(1.15,1.45,age)
	var hole := slot==Arts.SINGULARITY
	for i in number((30.+170.*field_power) if hole else 95.*field_power,dt):
		var radial:=circle()
		var p0:=p+radial*(randf_range(8,30) if hole else randf_range(.6,12.))*s
		p0.y+=(-13.+.3+randf()**2*16. if hole else randf_range(.3,1.3))*s
		var v:Vector3=(radial.cross(Vector3.UP)*randf_range(4,9)+Vector3.UP*randf_range(1,3))*s
		var pick:=randf()
		if hole:
			if pick<.42: grain(SPARK,p0,v,randf_range(2.4,3.4),Vector2(.1,.03)*s,VIOLET.pick_random())
			elif pick<.66: grain(STAR,p0,v,randf_range(2.4,3.4),Vector2(.14,.05)*s,VIOLET.pick_random())
			elif pick<.93: grain(LEAF,p0,v,randf_range(2.4,3.4),Vector2.ONE*.09*s,PETALS.pick_random(),0,0,0,randf()*TAU,randf_range(-9,9))
			else: grain(RUNE,p0,v,randf_range(2.4,3.4),Vector2(.4,.2)*s,Color(.8,.6,1),0,0,0,0)
		elif heat>.25 and pick<.5: grain(FLAME,p0,v,randf_range(1.6,2.4),Vector2(.5,.2)*s,Color.WHITE)
		elif pick<.34: grain(MIST,p0,v,randf_range(2,3.2),Vector2(.9,3.6)*s,Color(.66,.59,.47,.45))
		else: grain(LEAF,p0,v,randf_range(3,4.5),Vector2.ONE*.1*s,PETALS.pick_random(),0,0,0,randf()*TAU,randf_range(-9,9))

func hole_burst(center: Vector3) -> void:
	for i in 420:
		grain(SPARK,center,(circle()*randf_range(14,64)+Vector3.UP*randf_range(-5,5))*FIELD_SCALE,randf_range(.8,2.4),Vector2(.12,.03)*FIELD_SCALE,VIOLET.pick_random(),.6,-3.*FIELD_SCALE)
	for i in 34:
		grain(RUNE,center,(circle()*randf_range(10,36)+Vector3.UP*randf_range(-3,3))*FIELD_SCALE,randf_range(.8,1.4),Vector2(.5,.2)*FIELD_SCALE,Color(.6,.4,1),1.,0,0,0)
	grain(GLOW,center,Vector3.ZERO,.28,Vector2(2,16)*FIELD_SCALE,Color(.85,.75,1,.9))

func frost_ground(target:Vector3, spread:float, dt:float) -> void:
	for i in number(46.,dt):
		var radial:=circle()
		var pt:=target+radial*spread*.2*randf()+Vector3.UP*.2
		grain(MIST,pt,radial*randf_range(2.4,5.4)+Vector3.UP*.15,randf_range(.8,1.4),Vector2(.25,1.),Color(.48,.7,1,.2),.9)
	for i in number(34.,dt):
		var radial:=circle()
		var speed:=randf_range(6,9)
		grain(STREAK,target+radial*spread*.12+Vector3.UP*.14,radial*speed,minf(1.1,spread*.9/speed),Vector2.ONE*.012,Color(.35,.78,1,.8),0,0,0,randf_range(14,26))
	for i in number(40.,dt):
		var pt:=target+circle()*spread*randf_range(.75,1.)+Vector3.UP*randf_range(.1,.5)
		grain(STAR,pt,Vector3.UP*.5,.6,Vector2(.07,.02),Color(.8,.95,1))

func tornado_strike(center:Vector3) -> void:
	var s:=FIELD_SCALE
	for i in 90:
		var radial:=circle()
		grain(MIST,center+(radial*1.5+Vector3.UP*.4)*s,(radial*randf_range(6,18)+Vector3.UP*randf_range(.5,2.))*s,randf_range(1.4,2.4),Vector2(.7,3.6)*s,Color(.8,.74,.62,.32),1.3)
	for i in 110:
		grain(SPARK,center+Vector3.UP*.5*s,(circle()*randf_range(6,26)+Vector3.UP*randf_range(3,17))*s,randf_range(.5,1.3),Vector2(.09,.02)*s,Color(.7,.9,1) if randf()<.5 else Color.WHITE,.8,-14.*s)
	for i in 26:
		var radial:=circle()
		var h:float=[.2,.45,.72][i%3]*34.
		grain(RUNE,center+(radial*6.+Vector3.UP*h)*s,(radial*randf_range(5,15)+Vector3.UP*randf_range(-2,2))*s,randf_range(.7,1.2),Vector2(.7,.25)*s,Color(.7,.95,1),1.5,0,0,0)
	grain(GLOW,center+Vector3.UP*2.*s,Vector3.ZERO,.3,Vector2(5,26)*s,Color(.75,.85,1))
