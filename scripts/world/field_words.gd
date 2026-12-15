extends Node3D
## World lettering follows the metre-scale glyph cache and swept contact
## approach of 上海滩/scripts/quay_words.gd. No screen-space label or HUD depth.
const FACE:=preload("res://art/fonts/NotoSansCJKsc-Regular.otf")
const LEAD:=.046
var cache:={}
var letters:Array[MeshInstance3D]=[]
var at:PackedVector3Array
var touched:PackedFloat32Array
var push:PackedVector3Array
var ink:=StandardMaterial3D.new()
var trail:={}
var age:=0.
var duration:=0.
var active:=0
var size_m:=.164
var relief:=StandardMaterial3D.new()

func _ready() -> void:
	ink.albedo_color=Color("#fff2bf")
	ink.roughness=.47
	ink.emission_enabled=true
	ink.emission=Color("#ffe9a6")
	ink.emission_energy_multiplier=.62
	relief.albedo_color=Color("#213337")
	relief.roughness=.94
	clear()

func clear() -> void:
	active=0
	trail.clear()
	hide()

func _letter(c:String) -> TextMesh:
	if not cache.has(c):
		var glyph:=TextMesh.new()
		glyph.font=FACE
		glyph.font_size=80
		glyph.pixel_size=1./80.
		glyph.curve_step=2.25
		glyph.depth=.072
		glyph.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
		glyph.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
		glyph.text=c
		cache[c]=glyph
	return cache[c]

func say(line:String,view:Transform3D,seconds:=3.1) -> void:
	clear()
	if line.is_empty():return
	# Capture the reading position just once. Looking away must not drag a
	# subtitle through the scene, and either eye must be free to see its side.
	var forward:=-view.basis.z
	forward.y=clampf(forward.y,-.29,.27)
	forward=forward.normalized()
	global_position=view.origin+forward*2.42+Vector3.UP*.19
	# TextMesh reads from +Z. The default -Z camera convention mirrors text.
	look_at(view.origin,Vector3.UP,true)
	age=0.
	duration=maxf(seconds,line.length()*LEAD+1.3)
	active=line.length()
	at.resize(active)
	touched.resize(active)
	touched.fill(INF)
	push.resize(active)
	for i in maxi(active,letters.size()):
		if i>=letters.size():
			var letter:=MeshInstance3D.new()
			letter.material_override=ink
			add_child(letter)
			var shadow:=MeshInstance3D.new()
			shadow.material_override=relief
			shadow.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			shadow.position=Vector3(.018,-.026,-.087)
			letter.add_child(shadow)
			letters.append(letter)
		letters[i].hide()
		if i>=active:continue
		letters[i].mesh=_letter(line[i])
		letters[i].get_child(0).mesh=letters[i].mesh
		var x:float=(i-.5*(active-1))*size_m*1.23
		at[i]=Vector3(x,.0,.164*x*x)
	show()

func _sweep(tracker:StringName,tip:Variant) -> void:
	if tip==null:
		trail.erase(tracker)
		return
	var p:=to_local(tip)
	var last:Vector3=trail.get(tracker,p)
	trail[tracker]=p
	if last.distance_to(p)>.32:last=p
	for i in active:
		if not letters[i].visible or is_finite(touched[i]):continue
		var q:=p if last==p else Geometry3D.get_closest_point_to_segment(at[i],last,p)
		if q.distance_to(at[i])<size_m*.58:
			touched[i]=age
			push[i]=(at[i]-q+(p-last)*.87+Vector3.UP*.056).normalized()*.23

func step(game,dt:float) -> void:
	if not active:return
	age+=dt
	if age>=duration:
		clear()
		return
	if game.xr_active():
		for hand:XRController3D in [game.xr.support_hand,game.xr.action_hand]:
			_sweep(hand.tracker,game.xr.hands.hand_point(hand))
	for i in active:
		var onset:=smoothstep(0.,.29,age-LEAD*i)
		var drift:=smoothstep(.0,.48,age-touched[i]) if is_finite(touched[i]) else 0.
		var end:=maxf(drift,smoothstep(duration-.77+i*LEAD*.55,duration,age))
		var presence:=onset*(1.-end)
		var letter:=letters[i]
		letter.visible=presence>.015
		if not letter.visible:continue
		letter.position=at[i]+Vector3.UP*(.043*(1.-onset)+.006*sin(age*1.8+i)+.084*end)+push[i]*drift
		letter.rotation.y=(1.-onset)*.63-.2*at[i].x
		letter.scale=Vector3.ONE*size_m*presence
