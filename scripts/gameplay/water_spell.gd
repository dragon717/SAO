extends Node3D
## Tenth spell. The held lens and the released drops share mesh and optics.
## The release path is part of the standard projectile history.
const Art=preload("res://scripts/world/art.gd")
const Orb=preload("res://shaders/water_orb.gdshader")
var held_orb:MeshInstance3D
var satellites:Array[MeshInstance3D]=[]
var drops:Array[MeshInstance3D]=[]
var previous:=Vector3.ZERO
var velocity:=Vector3.ZERO
var tension:=0.
var tension_rate:=0.
var sphere:=SphereMesh.new()
var mat:=ShaderMaterial.new()

func _ready() -> void:
	sphere.radius=1.
	sphere.height=2.
	sphere.radial_segments=32
	sphere.rings=16
	mat.shader=Orb
	held_orb=_orb()
	for i in 6: satellites.append(_orb())

func _orb() -> MeshInstance3D:
	var shell:=Art.model(self,sphere,Vector3.ZERO,mat)
	shell.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	shell.visible=false
	return shell

func origin(game) -> Vector3:
	if game.xr_active():
		var palm:Variant=game.xr.hands.socket_point()
		if palm!=null and game.xr.head.global_position.distance_to(palm)>.24:
			return palm+Vector3.UP*.115
		return game.xr.aim_ray()*Vector3(.12,-.128,-.48)
	if not game.player.third_person:
		return game.player.eye.global_transform*Vector3(.172,-.112,-.51)
	return game.player.cast_origin()

func gather(game,dt:float) -> void:
	var desired:=origin(game)
	if not held_orb.visible:
		previous=desired
		held_orb.position=desired
		velocity=Vector3.ZERO
		tension=0.
		tension_rate=0.
	var acceleration:=((desired-previous)/maxf(dt,.001)-velocity).limit_length(2.)
	velocity=(desired-previous)/maxf(dt,.001)
	previous=desired
	tension_rate+=(acceleration.length()*9.-tension*112.-tension_rate*9.)*dt
	tension=clampf(tension+tension_rate*dt,-.28,.78)
	var t:float=game.charge
	var amount:=smoothstep(0.,1.12,t)
	var r:=.041+.096*amount
	held_orb.visible=true
	held_orb.position=held_orb.position.lerp(desired,1.-exp(-20.*dt))
	held_orb.scale=Vector3.ONE*r
	held_orb.set_instance_shader_parameter("age",t)
	held_orb.set_instance_shader_parameter("stretch",tension)
	held_orb.set_instance_shader_parameter("kick",.23+minf(.74,velocity.length()))
	for i in satellites.size():
		var u:=fposmod(t*.93+.17*i,1.)
		var a:=i*2.399+t*1.9
		var drop:=satellites[i]
		drop.visible=true
		drop.position=held_orb.position+Vector3(cos(a),.36*sin(t*3.+i),sin(a))*r*(1.03+1.28*(1.-u))
		drop.scale=Vector3.ONE*r*(.023+.111*sin(PI*u))
		drop.set_instance_shader_parameter("age",t+i)

func stop() -> void:
	if not held_orb: return
	held_orb.hide()
	for drop in satellites: drop.hide()

func launch(game,p:Vector3,power:float) -> void:
	var source:=held_orb.position if held_orb.visible else origin(game)
	var duration:=clampf(source.distance_to(p)/18.,.085,1.24)
	game.pending.append({"at":p,"remaining":duration,"duration":duration,"source":source,
		"slot":game.Arts.WATER,"power":power,"dir":source.direction_to(p)})
	stop()

func point(shot:Dictionary,t:float) -> Vector3:
	return shot.source.lerp(shot.at,t)+Vector3.UP*(4.7*shot.duration*shot.duration*t*(1.-t))

func present(game) -> void:
	var count:=0
	for shot:Dictionary in game.pending:
		if shot.slot!=game.Arts.WATER: continue
		if count==drops.size(): drops.append(_orb())
		var orb:=drops[count]
		var u:=clampf(1.-float(shot.remaining)/shot.duration,0.,1.)
		orb.visible=true
		orb.position=point(shot,u)
		orb.scale=Vector3.ONE*(.069+.14*shot.power)
		orb.set_instance_shader_parameter("age",u*shot.duration)
		orb.set_instance_shader_parameter("stretch",-.15)
		count+=1
	for i in range(count,drops.size()): drops[i].hide()

func travel(game,shot:Dictionary,old:float) -> bool:
	var a:=point(shot,clampf(1.-old/shot.duration,0.,1.))
	var b:=point(shot,clampf(1.-float(shot.remaining)/shot.duration,0.,1.))
	var hit:Dictionary=game.player.trace(a,b,11)
	if hit.is_empty() and shot.remaining>0.: return false
	splash(game,hit.get("position",b),shot.power,shot.dir)
	return true

func splash(game,p:Vector3,power:float,dir:Vector3) -> void:
	var radius:=1.18+power*1.84
	game.land.soak(p,radius)
	if game.site: game.site.splash(p,power)
	var on_water:bool=game.place=="meadow" and game.land.shore(p.x,p.z)<0. and p.y<game.land.WATER_Y+.4
	game.sound.field.hit(&"plunge",p,-9.,.84 if on_water else 1.2,6.)
	if not on_water: game.sound.field.hit(&"pearls",p,-17.,1.16,4.)
	game.elements.hit(game,game.Arts.WATER,p,radius,power)
	if game.place=="meadow" and p.y<game.land.WATER_Y+.16:
		game.land.river.disturb(game.land,p,-1.36-power,.44+.52*power)
		game.land.reeds.disturb(p,radius,power)
	game.fx.sorcery.melt(p,radius)
	var particles=game.fx.sorcery.particles
	for i in 36:
		var a:=2.39996*i
		var v:=Vector3(cos(a),.6+.68*sin(i*1.6),sin(a))*(1.5+power*2.)+dir*.35
		particles.grain(particles.SPARK,p,v,.46+.18*cos(i),Vector2(.028,.018),Color("#7decff"),1.3,5.,.0,a,2.)
	game.sound.play(game.Arts.WATER)
