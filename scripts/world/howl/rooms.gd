extends RefCounted
## Local machinery and light. The real meadow behind the openings is still
## rendered by the player's camera in the main viewport (also both XR eyes).
const Art=preload("res://scripts/world/art.gd")
const LAYER:=32
const UP=Vector3.UP
const DOORS:={
	"Moon":Vector4(-.07,-1.065,1.,1.29),
	"Hat":Vector4(-.07,1.87,-1.,1.29),
	"Bath":Vector4(-1.95,2.535,-1.,1.24),
	"Sun":Vector4(-1.01,4.35,-1.,1.36)}
const PATH:="res://art/world/howl/cabin.scn"
var deck:Node3D
var atmosphere:=preload("res://scripts/world/howl/atmosphere_room.gd").new()
var wood:=ShaderMaterial.new()
var pins:Dictionary={}
var panels:Dictionary={}
var touch:=preload("res://scripts/world/howl/reach.gd").new()
var doors:=preload("res://scripts/world/howl/joinery.gd").new()
var north:=preload("res://scripts/world/howl/north_arc.gd").new()
var terrace:=preload("res://scripts/world/howl/terrace.gd").new()
var eye:=Vector3.ZERO
var view_dir:=Vector3.FORWARD
var action_id:=""
var focus_score:=0.
var target_name:=""

const Hearth=preload("res://scripts/world/howl/hearth.gd")
var hearth:Hearth
const ATTIC=Transform3D(Basis(Vector3(0,0,1),Vector3(0,1,0),Vector3(-1,0,0)),Vector3(-1.55,0,0))
var entry:Node3D
var entry_body:StaticBody3D
var flower_motion:=0.
var pour:=-1.
var teapot:Node3D
var forces:=preload("res://scripts/world/howl/deck_forces.gd").new()
var snacks:=preload("res://scripts/world/howl/portions.gd").new()
var bath:=preload("res://scripts/world/howl/bath.gd").new()
var tea:=preload("res://scripts/world/howl/tea.gd").new()
var drinks:=preload("res://scripts/world/howl/hot_drinks.gd").new()
var tea_level:=0.
var infusion:Node3D
var sewing:=preload("res://scripts/world/howl/sewing.gd").new()
var bed_lights:Array[OmniLight3D]=[]
var flower:Node3D
var sketch:Node3D
var linen:=preload("res://scripts/world/howl/sheets.gd").new()
var vapour:Array[ShaderMaterial]=[]
var shower:Node3D
var faucet:=false
var blossom:=false
var heat:=0.
var timer:=0.
var light_enabled:=true
var steam_tap:AudioStreamPlayer3D
var pending:=false
var focus:Camera3D
var watching:=-1.
var watch_yaw:=Vector2.ZERO
var return_time:=0.
var prior_view:Camera3D

func preload_rooms():
	if deck or pending:return
	pending=ResourceLoader.load_threaded_request(PATH)==OK

func finish_loading():
	if pending:
		ResourceLoader.load_threaded_get(PATH)
		pending=false

func register(parent:Node3D,game):
	if deck:return
	var raw:PackedScene=ResourceLoader.load_threaded_get(PATH) if pending else load(PATH)
	pending=false
	deck=raw.instantiate()
	deck.hide()
	parent.add_child(deck)
	wood.shader=preload("res://shaders/howl_home.gdshader")
	wood.set_shader_parameter("incoming",deck.get_meta("incoming"))
	var surfaces:=Texture2DArray.new()
	var images:Array[Image]=[]
	images.assign(deck.get_meta("surfaces"))
	var error:=surfaces.create_from_images(images)
	assert(error==OK)
	wood.set_shader_parameter("surfaces",surfaces)
	for name:String in deck.get_meta("sockets"):
		var a:Array=deck.get_meta("sockets")[name]
		pins[name]=Vector3(a[0],a[1],a[2])
	for part in deck.get_children():
		if part is MeshInstance3D:
			part.material_override=wood
			part.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED
	for name:String in DOORS:
		var info:Vector4=DOORS[name]
		var panel:=deck.get_node("Move"+name) as Node3D
		var collider:=StaticBody3D.new()
		var cs:=CollisionShape3D.new()
		var center:=ATTIC*Vector3(info.x,4.71,info.y)
		cs.shape=BoxShape3D.new()
		cs.shape.size=Vector3(info.w,2.54,.09) if name!="Sun" else Vector3(.09,2.54,info.w)
		cs.position=center-panel.position
		collider.add_child(cs)
		collider.collision_mask=0
		collider.collision_layer=LAYER
		panel.add_child(collider)
		panels[name]={"door":panel,"open":0.,"latch":collider,"center":center,"swing":info.z,"angle":2.57 if name=="Moon" else 2.366 if name=="Hat" else 1.574}
	var arched:=deck.get_node("MoveLookout") as Node3D
	var body:=StaticBody3D.new()
	body.collision_mask=0
	body.collision_layer=LAYER
	arched.add_child(body)
	var north_leaf:=CollisionShape3D.new()
	north_leaf.shape=BoxShape3D.new()
	north_leaf.shape.size=Vector3(1.304,2.254,.142)
	north_leaf.position=Vector3(.653,1.141,.009)
	body.add_child(north_leaf)
	panels.Lookout={"door":arched,"open":0.,"latch":body,"center":arched.position+north_leaf.position,"swing":1.,"angle":1.657}
	flower=deck.get_node("MoveFlower")
	sketch=deck.get_node("MoveSketch")
	teapot=deck.get_node("MovePot")
	infusion=deck.get_node_or_null("MoveTeaLevel")
	snacks.setup(self)
	tea.setup(self)
	drinks.setup(self)
	bath.setup(self,game)
	sewing.setup(self)
	linen.setup(self)
	var slab:=CollisionShape3D.new()
	slab.shape=BoxShape3D.new()
	slab.shape.size=Vector3(2.36,.154,2.42)
	slab.position=Vector3(0,-.077,2.956)
	deck.get_node("Walkable").add_child(slab)
	entry=deck.get_node("MoveEntry")
	entry_body=StaticBody3D.new()
	entry_body.collision_mask=0
	entry_body.collision_layer=LAYER
	var leaf:=CollisionShape3D.new()
	leaf.shape=BoxShape3D.new()
	leaf.shape.size=Vector3(1.501,2.404,.086)
	leaf.position=Vector3(.768,1.217,.0)
	entry_body.add_child(leaf)
	entry.add_child(entry_body)
	hearth=Hearth.new()
	var firelight:=lamp(pins.fire_light,Color("#ff964f"),3.87,2.11)
	hearth.init(deck,pins,firelight)
	focus=Camera3D.new()
	focus.name="KitchenLens"
	focus.near=.036
	focus.far=240.
	deck.add_child(focus)
	firelight.shadow_enabled=RenderingServer.get_current_rendering_method()=="forward_plus" and not game.xr_active()
	firelight.shadow_blur=1.55
	firelight.light_volumetric_fog_energy=.35
	lamp(Vector3(-3.265,2.557,-2.108),Color("#fff1d6"),4.196,1.465)
	lamp(Vector3(-4.668,2.078,-2.861),Color("#ffeaca"),3.216,.677)
	lamp(Vector3(-2.96,1.796,2.965),Color("#ffbf79"),3.03,.585)
	lamp(Vector3(4.421,2.169,1.376),Color("#ffbd75"),3.46,1.533)
	lamp(Vector3(4.926,5.36,-4.588),Color("#ffc781"),2.89,1.233)
	for pos in [pins.bedlamp,pins.other_lamp]:
		bed_lights.append(lamp(pos+UP*.12+Vector3.LEFT*.232,Color("#ffae58"),2.562,.984))
	lamp(ATTIC*Vector3(2.809,5.317,3.132),Color("#ffdfa4"),2.749,1.179)
	lamp(ATTIC*Vector3(4.132,4.88,1.032),Color("#fcc780"),2.14,.577)
	lamp(ATTIC*Vector3(-3.012,5.434,2.826),Color("#ffebbd"),3.023,.553)
	for z in [-1.973,.698,3.684]:lamp(ATTIC*Vector3(-1.045,5.898,z),Color("#ffbb71"),2.617,.64)
	mist(deck,pins.kettle,Vector2(.18,.485),.22)
	shower=Node3D.new()
	deck.add_child(shower)
	for i in 5:
		mist(shower,pins.shower+Vector3(.28*sin(i*1.8),-.654+i*.102,.20*cos(i*1.8)),Vector2(1.26,1.15),.177)
	atmosphere.setup(deck,ATTIC,RenderingServer.get_current_rendering_method()=="forward_plus" and not game.xr_active())
	north.read(deck)
	doors.setup(self)
	terrace.setup(self)
	steam_tap=AudioStreamPlayer3D.new()
	steam_tap.bus=game.sound.field.bus
	steam_tap.stream=game.sound.field.CLIPS[&"rain"]
	steam_tap.unit_size=1.4
	steam_tap.volume_db=-16.
	steam_tap.position=pins.shower
	deck.add_child(steam_tap)
	shower.hide()
	sketch.hide()

func lamp(p:Vector3,c:Color,r:float,energy:float) -> OmniLight3D:
	var bulb:=OmniLight3D.new()
	bulb.light_cull_mask=LAYER
	bulb.light_volumetric_fog_energy=.089
	bulb.omni_range=r
	bulb.light_color=c
	bulb.light_energy=energy
	bulb.position=p
	deck.add_child(bulb)
	return bulb

func mist(parent:Node3D,p:Vector3,size:Vector2,opacity:float,jet:=false) -> MeshInstance3D:
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/howl_vapour.gdshader")
	mat.set_shader_parameter("streaks",jet)
	mat.set_shader_parameter("opacity",opacity)
	var mesh:=QuadMesh.new()
	mesh.size=size
	var node:=Art.model(parent,mesh,p,mat)
	node.layers=LAYER
	node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	vapour.append(mat)
	return node

func clear():
	if not deck:return
	stop_watching()
	atmosphere.leave()
	hearth.leave()
	touch.leave()
	deck.hide()
	steam_tap.stop()
	tea.return_tools()
	drinks.rest()
	bath.stop()
	forces.reset()
	doors.close_trip()
	linen.curtains.drag=-1

func reset():
	clear()
	if deck:
		doors.reset()
		terrace.reset()
		snacks.reset()
		tea.reset()
		drinks.reset()
		bath.reset()
		sewing.reset()
		linen.reset()
	faucet=false
	blossom=false
	flower_motion=0.
	pour=-1.
	tea_level=0.
	heat=0.
	if hearth:hearth.reset()
	timer=0.
	light_enabled=true

func see(game):
	var ray:Transform3D=game.xr.aim_ray() if game.xr_active() else game.player.eye.global_transform if game.player.third_person else game.player.camera.global_transform
	var local:=deck.global_transform.affine_inverse()*ray
	eye=local.origin
	view_dir=-local.basis.z.normalized()

func offer(key:String,label:String,at:Vector3,reach:float,cone:float,priority:=0.):
	var delta:=at-eye
	var distance:=delta.length()
	if distance>reach or distance<.044:return
	var alignment:=view_dir.dot(delta/distance)
	if alignment<cone:return
	var score:=alignment+.026*(reach-distance)+priority
	if score<=focus_score:return
	focus_score=score
	action_id=key
	target_name=label

func prompt(pos:Vector3) -> String:
	focus_score=0.
	action_id=""
	target_name=""
	if watching>=0.:return "和卡西法打招呼"
	var curtain:int=linen.curtains.pick(self,pos)
	if curtain>=0:
		action_id="Curtain"+str(curtain)
		return "拉开窗帘" if linen.curtains.pairs[curtain].target>.5 else "拉上窗帘"
	for key:String in panels:
		var d:Dictionary=panels[key]
		if absf(d.door.position.y-pos.y)>.67:continue
		var at:Vector3=doors.handle(d,d.open)
		var title:String=("关上" if d.request else "打开")+d.label
		offer("Door"+key,title,at,1.96,.83)
		if key=="Lookout":
			var mid:Vector3=d.door.position+d.door.basis*d.arm*.5+UP*1.491
			offer("Door"+key,title,mid,2.32,.707,.025)
			if d.open>.7:offer("Door"+key,title,d.center+UP*.196,1.99,.734)
		if d.open>.94:offer("Door"+key,title,at.lerp(d.door.position+UP*1.53,.409),1.75,.913)
	for i in doors.sashes.size():
		var s:Dictionary=doors.sashes[i]
		if absf(s.center.y-pos.y-1.46)>.926:continue
		var label:="关窗" if s.unlatched else "推开窗户"
		offer("Sash"+str(i),label,pins["window"+str(i)],2.337,.991)
		if s.unlatched:
			for j in 2:
				var v:=Vector3((1.-2.*j)*(float(s.half)-.073),-.18,.08)
				offer("Sash"+str(i),label,s.parts[j].transform*(s.basis*v),2.434,.963)
	if pos.y>3.24:
		var title:="收回阳台" if terrace.requested else "展开阳台"
		offer("Bay",title,pins.extension,2.56,.766)
		if pos.x< -6.618 and pos.z> -2.23 and pos.z<.05:
			offer("Bay",title,Vector3(-8.68-terrace.travel,4.573,-1.081),2.83,.809)
	if pos.y>3.24:
		offer("Sew","取下蓝花" if blossom else "缝上蓝花",pins.ribbon,1.77,.86,.034)
		if view_dir.y<-.45:offer("Swirl","拨动水面",bath.CENTER,2.086,.936,.058)
		offer("Bath","关掉花洒" if faucet else "打开花洒",pins.shower-UP*.7,2.07,.803,.036)
		offer("Bath","关掉花洒" if faucet else "打开花洒",pins.faucet,2.361,.87,.022)
	linen.offer(self,pos)
	linen.resting.offer(self)
	drinks.offer(self)
	if action_id.begins_with("Drink"):return target_name
	if view_dir.y<-.12 and (pos.y<1. or pos.x< -5.97):
		var piece:int=snacks.selected(self)
		if piece>=0:
			action_id="Food"+str(piece)
			return snacks.prompt(piece)
	if not target_name.is_empty():return target_name
	linen.pads.offer(self,pos)
	if not target_name.is_empty():return target_name
	if pos.y<1.:
		if pos.distance_to(pins.ember)<2.39:return "和卡西法打招呼"
		if pos.distance_to(pins.helm)<2.49:return "舵轮"
	elif pos.y>3.24:
		var upper:=ATTIC.affine_inverse()*pos
		if upper.x< -1.91 and upper.z>1.13 and upper.z<4.35:return "关掉花洒" if faucet else "打开花洒"
		if pos.distance_to(pins.ribbon)<1.93:return "取下蓝花" if blossom else "缝上蓝花"
		if upper.x>.08 and upper.z<.32 and (pos.distance_to(pins.bedlamp)<2.62 or pos.distance_to(pins.other_lamp)<2.63):return "熄灭床头灯" if light_enabled else "点亮床头灯"
		if pos.distance_to(pins.balcony)<2.05:return "倒一杯茶" if tea_level<.039 else "喝一口热茶"
	return ""

func use(game,pos:Vector3) -> bool:
	if drinks.index>=0 or tea.drink>=0.:return true
	see(game)
	var name:=prompt(pos)
	if action_id.begins_with("Drink"):
		drinks.start(game,self,action_id.trim_prefix("Drink").to_int())
		return true
	if action_id.begins_with("Door"):
		touch.cue(action_id,Vector3.ZERO,.592)
		doors.throw_latch(game,action_id.trim_prefix("Door"))
		return true
	if action_id.begins_with("Curtain"):
		var rail:=action_id.trim_prefix("Curtain").to_int()
		linen.curtains.toggle(game,rail)
		touch.cue("Curtain",linen.curtains.pairs[rail].center,.71)
		return true
	if action_id.begins_with("Sash"):
		touch.cue("Sash",pins["window"+action_id.trim_prefix("Sash")],.641)
		var idx:=action_id.trim_prefix("Sash").to_int()
		if not game.keep.cabin.crossing.held_window(idx):doors.sash(game,idx)
		return true
	if action_id.begins_with("Hem"):
		linen.resting.brush(game,action_id.trim_prefix("Hem").to_int())
		touch.cue("Hem",linen.resting.target,.674)
		return true
	if action_id.begins_with("Soft"):
		var part:=action_id.trim_prefix("Soft").to_int()
		touch.cue("Pad",linen.pads.manual_target,.636)
		linen.pads.use(game,part)
		return true
	if action_id.begins_with("Page"):
		touch.cue("Paper",linen.pages[action_id.trim_prefix("Page").to_int()].model.position,.735)
		linen.interact(action_id.trim_prefix("Page").to_int(),game)
		return true
	if action_id.begins_with("Food"):
		touch.cue("Food",snacks.portions[action_id.trim_prefix("Food").to_int()].model.position,.729)
		snacks.begin(game,action_id.trim_prefix("Food").to_int())
		return true
	if action_id=="Swirl":
		var q:=eye+view_dir*((bath.CENTER.y-eye.y)/minf(-.075,view_dir.y))
		if bath.index(q)<0:q=bath.CENTER
		touch.cue("Swirl",q,.712)
		bath.touch(q)
		game.sound.field.hit(&"plunge",deck.to_global(q),-19.,1.81,1.1)
		return true
	if action_id=="Bay":
		touch.cue("Bay",pins.extension,1.31)
		terrace.command(game,pos)
		return true
	if name.is_empty():return false
	if name=="舵轮":return false
	if "卡西法" in name:
		if watching>=0.:
			stop_watching()
			return true
		if hearth.elapsed>=0.:return true
		if not game.xr_active() and not game.player.third_person and game.player.velocity.length()<.12 and pos.x>-.06:
			prior_view=game.player.camera
			watch_yaw=Vector2(game.player.rotation.y,game.player.pitch)
			watching=0.
			focus.global_transform=prior_view.global_transform
			focus.fov=prior_view.fov
			focus.current=true
		else:hearth.feed()
		game.sound.field.hit(&"ash",deck.to_global(pins.ember),-7.,1.17,4.)
	elif "花洒" in name:
		touch.cue("Tap",pins.faucet,.632)
		faucet=not faucet
	elif "蓝花" in name:
		touch.cue("Sew",pins.ribbon,1.428)
		sewing.begin(game)
		return true
	elif "床头灯" in name:
		touch.cue("Lamp",pins.bedlamp if pos.distance_to(pins.bedlamp)<pos.distance_to(pins.other_lamp) else pins.other_lamp,.42)
		light_enabled=not light_enabled
	elif name in ["倒一杯茶","喝一口热茶"]:
		touch.cue("Serve",pins.pot,1.924 if tea_level>.51 else 2.718)
		tea.use(game)
		return true
	game.sound.field.hit(&"glass",deck.to_global(pos)+UP,-18.,1.24,1.7)
	return true

func step(game,dt:float,pos:Vector3,gates:float):
	timer+=dt
	forces.sample(game,deck,dt)
	var dusk:float=game.flight.evening
	if watching>=0.:observe_fire(game,dt)
	atmosphere.settle(self,pos,dt)
	var before:=hearth.elapsed
	drinks.update(game,self,dt)
	touch.step(game,self,pos,dt)
	hearth.follow(game,dt,pos)
	hearth.update(dt,pos)
	if before<.472 and hearth.elapsed>=.472:game.sound.field.hit(&"ash",deck.to_global(pins.ember),-9.,1.41,3.6)
	if before<1.098 and hearth.elapsed>=1.098:game.sound.field.hit(&"glass",deck.to_global(pins.ember),-19.,1.835,3.7)
	for bulb in bed_lights:bulb.visible=light_enabled
	wood.set_shader_parameter("flame",hearth.weight)
	wood.set_shader_parameter("to_room",deck.global_transform.affine_inverse())
	wood.set_shader_parameter("seconds",timer)
	wood.set_shader_parameter("evening",dusk)
	wood.set_shader_parameter("skylight",Vector3(.897,.934,1.02).lerp(Vector3(.72,.411,.325),dusk)*(1.-.54*game.rite.rain))
	wood.set_shader_parameter("lamps",1.+dusk*.34)
	wood.set_shader_parameter("bedside",float(light_enabled))
	wood.set_shader_parameter("flow",heat)
	sewing.update(game,self,dt)
	blossom=sewing.attached
	flower_motion=sewing.progress
	snacks.step(game,forces,dt)
	tea.update(game,forces,dt)
	tea_level=tea.level
	pour=tea.serve
	heat=move_toward(heat,float(faucet),dt*.64)
	bath.update(game,self,dt,pos)
	shower.visible=heat>.08
	sketch.visible=heat>.46
	if faucet and not game.sound.muted:
		if not steam_tap.playing:steam_tap.play()
	elif steam_tap.playing:steam_tap.stop()
	for mat in vapour:mat.set_shader_parameter("clock",timer)
	see(game)
	doors.step(game,dt,pos,gates)
	linen.step(game,self,dt,pos)
	terrace.step(game,dt,pos)

func stop_watching():
	if watching<0.:return
	if focus.current and is_instance_valid(prior_view):prior_view.current=true
	prior_view=null
	watching=-1.

func observe_fire(game,dt:float):
	var player=game.player
	var moving:=Vector2(player.velocity.x,player.velocity.z).length()>.06
	if game.xr_active() or player.third_person or moving or game.keep.stage!=0 and game.keep.stage!=3:
		if hearth.elapsed<0.:hearth.feed()
		stop_watching()
		return
	if absf(angle_difference(watch_yaw.x,player.rotation.y))>.016 or absf(watch_yaw.y-player.pitch)>.016:
		if hearth.elapsed<0.:hearth.feed()
		stop_watching()
		return
	var next:=watching+dt
	if watching<1.575 and next>=1.575:hearth.feed()
	watching=next
	if watching>=6.38:
		stop_watching()
		return
	var t:=watching-.78
	var blend:=smoothstep(0.,.827,watching)*(1.-smoothstep(5.57,6.38,watching))
	var lens_angle:=hearth.lens(t)
	focus.global_transform=prior_view.global_transform.interpolate_with(hearth.shot,blend)
	focus.fov=lerpf(prior_view.fov,lens_angle,blend)
	focus.current=true
	watch_yaw.x=player.rotation.y

func illuminate(game,sky):
	atmosphere.update(sky,timer)
	wood.set_shader_parameter("skylight",Vector3(.759,.924,1.241).lerp(Vector3(1.061,.731,.796),sky.dusk).lerp(Vector3(.216,.285,.493),sky.night)*(1.-.54*game.rite.rain))
	wood.set_shader_parameter("evening",sky.dusk)
	wood.set_shader_parameter("lamps",1.+sky.dusk*.52+sky.night*.361)
