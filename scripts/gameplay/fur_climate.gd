extends RefCounted
## A low-frequency material simulation on the animal's own cylindrical chart.
## A cell holds heat, retained liquid, solid rime, and lasting singe. No screen
## coordinates or frame-dependent noise. A fibre samples the field at its root.
const Arts=preload("res://scripts/gameplay/arts.gd")
const W:=28
const H:=22
const STEP:=1./24.
var anchor:MeshInstance3D
var boar:=false
var cells:=PackedVector4Array()
var texture:ImageTexture
var image:=Image.create_empty(W,H,false,Image.FORMAT_RGBA8)
var clock:=0.
var debt:=0.
var busy:=false
var heat:=0.
var ice:=0.
var wet:=0.
var scorch:=0.
var shed:=0
var ruffle_age:=4.
var ruffle_strength:=0.
var touch_uv:=Vector2(.5,.44)

func ruffle(at:Vector3,gain:float) -> void:
	ruffle_age=0.
	ruffle_strength=gain
	touch_uv=chart(at)

# Eight stations, as in the Feather reference. Skin pressure reaches the
# contact patch first. A shorter settling wave follows the main lift.
func lift_profile() -> PackedFloat32Array:
	var values:=PackedFloat32Array()
	for j in 8:
		var along:=float(j)/7.
		var t:=ruffle_age-absf(along-touch_uv.y)*.42
		var rise:=smoothstep(0.,.118,t)
		var release:=1.-smoothstep(.26,.76,t)
		var rest:=maxf(0.,t-.26)
		var recoil:=sin(rest*17.)*.21*exp(-rest*5.)
		values.append(ruffle_strength*(rise*release+recoil))
	return values

func setup(part:MeshInstance3D,is_boar:bool) -> void:
	anchor=part
	boar=is_boar
	cells.resize(W*H)
	image.fill(Color(0,0,0,0))
	texture=ImageTexture.create_from_image(image)

func chart(world:Vector3) -> Vector2:
	var q:=anchor.to_local(world)
	var y:=q.y+.5 if boar else q.y/2.665
	return Vector2(fposmod(.5+atan2(q.x,q.z)/TAU,1.),clampf(y,.0,1.))

func _publish() -> void:
	heat=0.
	ice=0.
	wet=0.
	scorch=0.
	for i in cells.size():
		var s:=cells[i]
		heat=maxf(heat,s.x)
		wet=maxf(wet,s.y)
		ice=maxf(ice,s.z)
		scorch=maxf(scorch,s.w)
		@warning_ignore("integer_division")
		image.set_pixel(i%W,i/W,Color(s.x,s.y,s.z,s.w))
	texture.update(image)
	busy=maxf(heat,maxf(ice,wet))>.0001

func expose(slot:int,at:Vector3,power:float) -> void:
	var uv:=chart(at)
	ruffle(at,.88 if slot in [Arts.WIND,Arts.TORNADO] else .43)
	var radius:=.21+.13*clampf(power,0.,1.)
	var force:=slot in [Arts.WIND,Arts.TORNADO,Arts.SINGULARITY,Arts.CLEAVE]
	if slot==Arts.EXPLOSION: radius=.53
	var changed:=false
	for y in H:
		var dy:=absf((y+.5)/H-uv.y)
		for x in W:
			var i:=y*W+x
			var dx:=absf((x+.5)/W-uv.x)
			var d:=Vector2(minf(dx,1.-dx)*1.57,dy).length()
			var intensity:=1.-smoothstep(radius*.29,radius,d)
			if not force and intensity<=0. and slot!=Arts.GROWTH: continue
			var s:=cells[i]
			var before:=s
			match slot:
				Arts.WATER:
					s.y=minf(1.,s.y+intensity*(.46+.54*power))
					s.x=maxf(0.,s.x-intensity*1.8)
				Arts.FIRE,Arts.EXPLOSION:
					# Melting and evaporating consume energy before a tip can char.
					var energy:=intensity*(1.04+power*.41)
					var melt:=minf(s.z,energy/.81)
					s.z-=melt
					s.y=minf(1.,s.y+melt)
					energy-=melt*.81
					var vapour:=minf(s.y,energy/1.25)
					s.y-=vapour
					s.x=clampf(s.x+energy-vapour*1.25,0.,1.)
				Arts.FROST:
					var chill:=maxf(0.,intensity-s.x*.35)
					s.x=maxf(0.,s.x-intensity*2.)
					var solid:=minf(s.y,chill*.77)
					s.y-=solid
					# Magic supplies a thin layer of frost even on a dry coat.
					s.z=minf(1.,s.z+solid+chill*.145)
				Arts.GROWTH:
					s=Vector4.ZERO
				_:
					if force:
						if s.z>.12: shed+=1
						s.z*=.24
						s.y*=.45
						s.x*=.68
			if s!=before:
				cells[i]=s
				changed=true
	if changed: _publish()

func _step() -> void:
	var next:=cells.duplicate()
	for y in H:
		for x in W:
			var i:=y*W+x
			var s:=cells[i]
			var left:=cells[y*W+posmod(x-1,W)]
			var right:=cells[y*W+(x+1)%W]
			var down:=cells[maxi(0,y-1)*W+x]
			var up:=cells[mini(H-1,y+1)*W+x]
			# Short lateral conduction and a stronger plume above the source.
			var input:float=.46*down.x+.23*(left.x+right.x)+.08*up.x
			var ignition:=smoothstep(.19,.6,s.x+input*.42)*(1.-s.w)*(1.-s.y)*(1.-s.z)
			s.x=clampf(s.x+STEP*((input-s.x)*3.4+ignition*1.32-.57-.96*s.y),0.,1.)
			s.w=minf(1.,s.w+STEP*smoothstep(.43,.91,s.x)*.67)
			var melt:=minf(s.z,STEP*(.125+.75*s.x))
			s.z-=melt
			var drain:=maxf(.0,s.y-.36)*.65
			var drip:=maxf(.0,up.y-.36)*.65 if y<H-1 else 0.
			s.y=clampf(s.y+melt+STEP*(drip-drain-.067-.46*s.x),0.,1.)
			next[i]=s
	cells=next

func advance(dt:float,standing_fire:bool) -> void:
	ruffle_age=minf(4.,ruffle_age+dt)
	if not busy and not standing_fire: return
	clock+=dt
	debt=minf(debt+dt,.18)
	if debt<STEP: return
	while debt>=STEP:
		debt-=STEP
		if standing_fire:
			for i in W*3:
				cells[i].x=clampf(cells[i].x+STEP*1.4*(1.-cells[i].y),0.,1.)
		_step()
	_publish()

func capture() -> Dictionary:
	return {"age":ruffle_age,"power":ruffle_strength,"touch":touch_uv,"cells":cells.duplicate(),"clock":clock,"debt":debt,"shed":shed}

func restore(data:Dictionary) -> void:
	ruffle_age=data.age
	ruffle_strength=data.power
	touch_uv=data.touch
	cells=data.cells.duplicate()
	clock=data.clock
	debt=data.debt
	shed=data.shed
	_publish()

func reset() -> void:
	ruffle_age=4.
	ruffle_strength=0.
	cells.fill(Vector4.ZERO)
	clock=0.
	debt=0.
	shed=0
	_publish()
