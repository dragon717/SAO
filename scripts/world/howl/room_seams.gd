extends Node3D
## The interior keeps its original rigid deck transform throughout a trip.
## The glazed windows stay on the shell even when an observer leaves.
## The separate visibility layer keeps a real room behind the glass.
const Lens=preload("res://scripts/world/howl/through_glass.gd")
const Link=preload("res://scripts/world/howl/room_link.gd")
const Outer=preload("res://scripts/world/howl/outer_view.gd")
const TURN:=Basis(Vector3.UP,PI)
const UP:=Vector3.UP
var game
var home
var links:Array=[]
var screens:={}
var eyes:Array[Lens]=[]
var outer:=Outer.new()
var observer:Camera3D
var previous:Camera3D
var original_mask:=0
var saved_sun:=0
var saved_layers:={}
var occupied:=false
var unoccupied_view:=false
var full:MeshInstance3D
var host:=Transform3D.IDENTITY
var last:=Transform3D.IDENTITY
var measured:=false
var active:=[]
var used:=0
var outside:=false
var xr:=false
var light:=false
var draws:=0
var casts:=0
var release_point:=Vector3.ZERO
var last_slot:=-1
var last_field_size:=1.
var guest_field_size:=1.
var shape:CollisionShape3D
var handoff_error:=0.
var enabled:=true

func mount(env):
	name="RoomSeams"
	game=env
	home=game.keep.cabin
	game.keep.add_child(self)
	outer.install(game.keep.hull)
	for body in game.player.get_children():
		if body is CollisionShape3D and body.shape is CapsuleShape3D:shape=body
	process_priority=165
	light=RenderingServer.get_current_rendering_method()!="forward_plus"
	set_process(false)

func track():
	if not occupied and not unoccupied_view and links.is_empty():return
	last=host
	host=game.keep.hull.global_transform
	if not measured:
		last=host
		measured=true
	for link:Link in links:link.current()

func layer(node:Node,mask:int):
	if node not in saved_layers:saved_layers[node]=node.layers
	node.layers=mask

func open():
	if occupied:return
	if unoccupied_view:
		close(false)
		home.space.deck.show()
	occupied=true
	var hull=game.keep.hull
	if links.is_empty():links=Link.registry(home.space,hull.windows)
	measured=false
	track()
	outer.link_moving(home.space)
	if DisplayServer.get_name()=="headless":return
	if not full:
		for visual in home.space.deck.find_children("*","GeometryInstance3D",true,false):
			if visual.layers==Lens.CABIN:visual.layers=Lens.THE_ROOM
		for light_node in home.space.deck.find_children("*","Light3D",true,false):
			light_node.light_cull_mask|=Lens.THE_ROOM
		full=Lens.surface(home.space.deck)
		for item:Link in links:
			if not item.fixed_light and item.zone!=Link.TERRACE and item.zone!=Link.NORTH:screens[item.id]=Lens.surface(home.space.deck,item)
		outer.build(self,game)
	for obj in hull.find_children("*","GeometryInstance3D",true,false):
		if not outer.permanent.is_ancestor_of(obj):layer(obj,Lens.HATCH if hull.works.frame.is_ancestor_of(obj) else Lens.CAST)
	for obj in [game.keep.effects.lights,game.keep.effects.aura]:layer(obj,Lens.CAST)
	for actor in [game.player.avatar,game.keep.grasp.lift.passenger]:
		for obj in actor.find_children("*","GeometryInstance3D",true,false):layer(obj,Lens.CREW)
	saved_sun=game.sun.shadow_caster_mask
	game.sun.shadow_caster_mask=saved_sun&~(Lens.CAST|Lens.RELAY|Lens.HATCH)
	set_process(true)

func restore_camera():
	if is_instance_valid(previous):previous.cull_mask=original_mask
	previous=null

func close(allow_views:=true):
	if not occupied and not unoccupied_view:return
	var leave_view:bool=allow_views and full!=null and is_inside_tree() and is_instance_valid(game)
	set_process(false)
	occupied=false
	unoccupied_view=false
	restore_camera()
	if full:
		for pane:MeshInstance3D in screens.values():pane.hide()
		full.hide()
		outer.seal()
		game.sun.shadow_caster_mask=saved_sun
	for current in saved_layers:
		if is_instance_valid(current):current.layers=saved_layers[current]
	saved_layers.clear()
	for lens in eyes:lens.park()
	active.clear()
	used=0
	outside=false
	measured=false
	if leave_view:
		unoccupied_view=true
		home.space.deck.show()
		game.sun.shadow_caster_mask=saved_sun&~Lens.THE_ROOM
		set_process(true)
	elif home and is_instance_valid(home.space.deck):home.space.deck.hide()

func where(q:Vector3,actor) -> int:
	if actor.busy() and not actor.route.is_empty():
		if actor.route.window>=0:return links[actor.route.window].zone
		if actor.route.kind=="Rail":return Link.NORTH if actor.route.has("arc") else Link.TERRACE
	if q.y>2.97:
		if q.x< -5.855:return Link.TERRACE
		if home.space.north.on_deck(q,.118):return Link.NORTH
	return -1

func transport(actor,idx:int,at:Vector3,impulse:Vector3,dt:float):
	var link:Link=links[idx]
	var mapped:=link.point(host,at)
	var prior:=link.point(last,at)
	var ride:Vector3=(mapped-prior)/maxf(dt,.0001)
	actor.metric=link.metric
	actor.near_size=link.metric
	actor.nearest_exit=idx
	actor.world=mapped
	actor.speed=ride.limit_length(24.)+host.basis*link.proxy.basis.orthonormalized()*impulse
	last_slot=idx
	release_point=mapped
	handoff_error=maxf(handoff_error,link.reverse(host,mapped).distance_to(at))
	return link.change_axes(host,home.deck_frame)

func external(zone:int) -> Transform3D:
	if links.is_empty():return home.deck_frame
	return host*links[zone].proxy

func lens(key:int,reverse:=false) -> Lens:
	# Fixed render slots per eye and direction. A portrait camera never
	# reallocates a landscape buffer while the observer samples it.
	var root0:Node3D=self
	if reverse and is_instance_valid(observer):root0=observer
	for stream in eyes:
		if stream.channel==key and stream.buffer.get_parent()==root0:
			stream.touched=draws
			used+=1
			return stream
	var fresh:=Lens.new()
	fresh.install(root0,game.environment)
	fresh.channel=key
	fresh.touched=draws
	eyes.append(fresh)
	used+=1
	return fresh

func eye_pose(cam:Camera3D,side:int) -> Transform3D:
	if not xr:return cam.get_camera_transform()
	var interface:XRInterface=XRServer.primary_interface
	if interface and interface.get_view_count()>1:
		return interface.get_transform_for_view(side,game.xr.global_transform)
	return cam.global_transform.translated_local(Vector3(.032 if side else -.032,0.,0.))

func render_inside(cam:Camera3D):
	if not is_instance_valid(observer):outer.seal()
	var team=home.crossing
	var inner:Transform3D=home.deck_frame
	var near:Vector3=home.local_player(game)
	var aboard:bool=home.inside()
	var local:Vector3=inner.affine_inverse()*cam.global_position
	var backdrop:=-1
	var rows:=[]
	if aboard:
		if team.hero.busy():backdrop=where(near,team.hero)
		if backdrop<0 and (near.y>2.991 or local.y>3.33):
			if local.x< -5.695:backdrop=Link.TERRACE
			elif home.space.north.on_deck(local,.411) or local.x>3.014 and local.z< -4.841:backdrop=Link.NORTH
		for item:Link in links:
			if item.fixed_light or item.id==backdrop or item.door!="" and item.opening<.003:continue
			var source:Transform3D=inner*item.a
			var size:=Lens.area(cam,source,item.span)
			if size<128. or not Lens.visible_from(cam,source,item.span):continue
			if item.zone in [Link.NORTH,Link.TERRACE]:
				if backdrop<0:backdrop=item.zone
			else:rows.append([size,item])
	cam.cull_mask=original_mask&((Lens.INTERIOR|Lens.FEED) if backdrop>=0 else Lens.INTERIOR|Lens.FEED|Lens.FIELD)
	if not aboard or near.z>1.04 and near.y<.92:cam.cull_mask|=Lens.HATCH
	else:cam.cull_mask&=~Lens.HATCH
	var env:Environment=game.environment
	var size:=cam.get_viewport().get_visible_rect().size
	if backdrop>=0:
		var focus:Link=links[backdrop]
		var screen:ShaderMaterial=full.material_override
		var fraction:=minf(1.,(896. if light or xr else 1760.)/maxf(1.,size.x))
		var extent:=Vector2i(maxi(64,roundi(size.x*fraction)),maxi(64,roundi(size.y*fraction)))
		for side in (2 if xr else 1):
			var pose:=focus.view_frame(host,inner,eye_pose(cam,side))
			var photo=lens(90+side).backdrop(pose,cam,env,extent,focus.id)
			screen.set_shader_parameter("right_picture" if side else "picture",photo)
		screen.set_shader_parameter("stereo",xr)
		full.show()
		active.append(focus.key)
	rows.sort_custom(func(a,b):return a[0]>b[0])
	for row:Array in rows:
		if active.size()>=(1 if light or xr else 2):break
		var link:Link=row[1]
		var px:=640 if light or xr else ((1408 if size.x>=1720. else 960) if active.is_empty() else 576)
		var plane:MeshInstance3D=screens[link.id]
		var screen:ShaderMaterial=plane.material_override
		var valid:=true
		for side in (2 if xr else 1):
			var source:Transform3D=inner*plane.transform
			var target:Transform3D=host*link.b.translated_local(Vector3.FORWARD*(.098*link.metric))
			var stream:=lens(active.size()*2+side)
			var photo=stream.opening(source,target,eye_pose(cam,side).origin,link.span,link.metric,px,false,env,link.id)
			if not photo:
				valid=false
				continue
			screen.set_shader_parameter("coverage",stream.coverage)
			screen.set_shader_parameter("right_picture" if side else "picture",photo)
		screen.set_shader_parameter("stereo",xr)
		plane.visible=valid
		if valid:active.append(link.key)

func render_exterior(cam:Camera3D):
	var permitted:=Lens.FIELD|Lens.CAST|Lens.HATCH|Lens.RELAY
	if unoccupied_view:permitted=Lens.ALL&~(Lens.THE_ROOM|Lens.FEED)
	cam.cull_mask=(original_mask if cam==previous else Lens.ALL)&permitted
	outer.display(home,links,host,occupied)
	var n0:=active.size()
	var candidates:=[]
	for item:Link in links:
		if item.shade<.001 and item.door=="":continue
		var frame:Transform3D=outer.panes[item.id].view.global_transform
		frame.basis*=TURN
		var area:=Lens.area(cam,frame,item.mouth*item.metric)
		if area<(1728. if unoccupied_view and item.opening<.01 else 72.):continue
		candidates.append([area*(.437 if item.fixed_light else 1.+item.opening*1.72),item])
	candidates.sort_custom(func(a,b):return a[0]>b[0])
	for row:Array in candidates:
		if active.size()-n0>=(1 if light else 2):break
		var item:Link=row[1]
		var view:MeshInstance3D=outer.panes[item.id].view
		var src:=view.global_transform*Transform3D(TURN,Vector3.ZERO)
		var dst:Transform3D=home.deck_frame*item.a*Transform3D(TURN,Vector3.BACK*.017)
		var px:=(960 if not light else 640) if active.size()==n0 else 384
		var stream:=lens(120+active.size()-n0,true)
		var photo=stream.opening(src,dst,cam.global_position,view.mesh.size,1./item.metric,px,true,game.environment,item.id)
		if photo:
			outer.project(item,photo,stream.coverage)
			active.append(item.key)
	outer.finish()

func present():
	if not full or not enabled:return
	if unoccupied_view:
		if not home.space.deck.visible or game.place!="meadow":
			close(false)
			return
		track()
	elif not occupied:return
	var cam:=get_viewport().get_camera_3d()
	if not cam:return
	if previous!=cam:
		restore_camera()
		previous=cam
		original_mask=cam.cull_mask
	xr=game.xr_active() and cam==game.xr.head
	var actor=home.crossing.hero
	var ext:bool=unoccupied_view or cam.get_meta("field_observer",actor.landed or actor.dropping)
	if ext!=outside:
		game.sun.shadow_caster_mask=saved_sun&~Lens.THE_ROOM if ext else saved_sun&~(Lens.CAST|Lens.HATCH|Lens.RELAY)
		outside=ext
	active.clear()
	used=0
	full.hide()
	for m:MeshInstance3D in screens.values():m.hide()
	if ext:render_exterior(cam)
	else:
		render_inside(cam)
		if is_instance_valid(observer):render_exterior(observer)
	for stream in eyes:
		if stream.touched!=draws:stream.park()
	casts+=used
	draws+=1

func _process(_dt:float):
	present()

func _exit_tree():
	# Region changes detach and reattach this same castle. Keep the owner
	# and room references for the next arrival, but release camera state.
	close(false)

# Distance is measured in metres from the real sill or the *current*
# perimeter of the extended terrace. One uniform ratio for the skin,
# soles and capsule. Never stretch bones, never move a tracked head.
func distance_to_exit(idx:int,local:Vector3) -> float:
	var link:Link=links[idx]
	var scaled:Vector3=link.b.basis.transposed()*(local-link.b.origin)
	if idx==Link.NORTH or idx==Link.TERRACE:
		var q:=link.a.origin+link.a.basis*(scaled/link.metric)
		var floor0:=Vector3(q.x,Link.DECK_Y,q.z)
		if idx==Link.NORTH:
			floor0=home.space.north.clamp_foot(q)
		else:
			var bay=home.space.terrace
			floor0.z=clampf(q.z,-4.41,3.858)
			floor0.x=clampf(q.x,bay.X0,-5.9)
			var front:=Vector3(clampf(q.x,bay.X0-bay.travel,bay.X0),floor0.y,clampf(q.z,bay.MIN_Z,bay.MAX_Z))
			if q.distance_squared_to(front)<q.distance_squared_to(floor0):floor0=front
		return q.distance_to(floor0)*link.metric
	var low:float=-link.mouth.y*.5*link.metric
	var sill:=Vector3(clampf(scaled.x,-.5*link.mouth.x*link.metric,.5*link.mouth.x*link.metric),clampf(scaled.y,low-.18,0.),0.)
	return scaled.distance_to(sill)

func apparent_size(at:Vector3,preferred:=-1) -> float:
	if links.is_empty():return 1.
	var local:=host.basis.transposed()*(at-host.origin)
	if local.y< -5.58 or local.length_squared()>156.:return 1.
	var result:=1.
	var lock:=1.
	for i in 10:
		if i in [6,7]:continue
		var link:Link=links[i]
		var reach:=distance_to_exit(i,local)
		var contact:float=link.metric*(1.23 if i>=8 else 1.044)
		var factor:=smoothstep(contact,contact+2.433,reach)
		var ratio:=lerpf(link.metric,1.,factor)
		if i==preferred:
			# Keep the emerging traveller at the aperture scale until both
			# feet have cleared the rim, even between adjacent openings.
			lock=factor
			if factor<.224:return ratio
		result=minf(result,ratio)
	if preferred>=0 and lock<.61:
		var link:Link=links[preferred]
		result=lerpf(lerpf(link.metric,1.,lock),result,smoothstep(.224,.61,lock))
	return result

func adjust(traveller,at:Vector3,dt:float) -> float:
	var wanted:=apparent_size(at,traveller.nearest_exit)
	var limit:=minf(.068,dt*4.1)
	var size0:=move_toward(float(traveller.metric),wanted,limit)
	traveller.near_size=minf(traveller.near_size,size0)
	traveller.max_resize=maxf(traveller.max_resize,absf(size0-traveller.metric))
	if size0>.9999:traveller.nearest_exit=-1
	traveller.metric=size0
	return size0

func apply_shape(value:float,attached:bool):
	if not shape:return
	var p=game.player
	if not attached:
		p.avatar.scale=Vector3.ONE*value
		last_field_size=value
	shape.scale=Vector3.ONE*value
	shape.position.y=.91*value
	if not game.xr_active():
		p.eye.position.y=1.65*value
		p.update_camera(.0)

func travel_scale(dt:float):
	var party=home.crossing
	if party.hero.dropping or party.hero.landed:
		var extent:=adjust(party.hero,party.hero.world,dt)
		apply_shape(extent,occupied)
	if party.walking_together and (party.guest.dropping or party.guest.landed):
		var extent:=adjust(party.guest,party.guest.world,dt)
		if not occupied and party.visitor:
			party.visitor.scale=Vector3.ONE*extent
			guest_field_size=extent

func field_scale(dt:float):
	if links.is_empty() or game.place!="meadow":return
	var party=home.crossing
	var value:=adjust(party.hero,game.player.global_position,dt)
	if absf(value-last_field_size)>.00001:apply_shape(value,false)
	if party.ashore and party.visitor:
		guest_field_size=adjust(party.guest,party.visitor.global_position,dt)
		party.visitor.scale=Vector3.ONE*guest_field_size

func restore_scale():
	if not shape:return
	if absf(shape.scale.x-1.)>.000001 or last_field_size<.999999:apply_shape(1.,false)
	if home.crossing.visitor:home.crossing.visitor.scale=Vector3.ONE
	last_field_size=1.
	guest_field_size=1.
