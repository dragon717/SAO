extends RefCounted
## Exterior hinges and the rear gallery use their original meshes permanently.
## The only proxies created for an observer share the actors' live skeletons.
const Lens=preload("res://scripts/world/howl/through_glass.gd")
const Link=preload("res://scripts/world/howl/room_link.gd")
const DECKS=preload("res://art/world/howl/porches.scn")
const IMAGE=preload("res://shaders/howl_window_depth.gdshader")
const GLASS=preload("res://shaders/howl_painted_glass.gdshader")
var permanent:Node3D
var pigment:=ShaderMaterial.new()
var parts:=[]
var actors:=[[],[]]
var panes:=[]
var scaffold:Node3D
var opened:=false
var drift:=.0
var count:=0
var prior_dusk:=-1.
var max_hinge_error:=.0

func panel(parent:Node3D,mat:ShaderMaterial,pose:Transform3D,d:Vector2) -> MeshInstance3D:
	var m:=MeshInstance3D.new()
	var plate:=QuadMesh.new()
	plate.size=d
	m.mesh=plate
	m.transform=pose
	m.layers=Lens.RELAY
	m.material_override=mat
	m.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(m)
	return m

func install(hull):
	permanent=DECKS.instantiate()
	hull.add_child(permanent)
	pigment.shader=preload("res://shaders/howl_gallery.gdshader")
	for piece in permanent.find_children("*","MeshInstance3D",true,false):
		piece.layers=Lens.RELAY
		if piece.get_parent().name!="Brackets":piece.material_override=pigment
		if piece.name.begins_with("MoveSash"):piece.set_instance_shader_parameter("exposed_wood",1.)
	var records:Array=permanent.get_meta("casements")
	var frames:=Link.architectural(records,hull.windows)
	var windows:=Node3D.new()
	windows.name="Reveals"
	permanent.add_child(windows)
	for link:Link in frames:
		var depth:=ShaderMaterial.new()
		depth.shader=IMAGE
		depth.set_shader_parameter("arch",link.arch/link.mouth.y)
		depth.set_shader_parameter("door",not link.door.is_empty())
		# Place the image down the rebate, behind the moving latch. Keep
		# the same projection plane when the leaves change direction.
		var exterior:Transform3D=link.b.translated_local(Vector3.BACK*.017*link.metric)
		var view:=panel(windows,depth,exterior,link.mouth*link.metric+Vector2(.019,.019))
		view.name=link.key
		var enamel:=ShaderMaterial.new()
		enamel.shader=GLASS
		enamel.set_shader_parameter("arch",link.arch/link.mouth.y)
		var leaves:=[]
		if link.pane>=0:
			var s:Array=records[link.pane]
			var f:=Basis(Vector3.UP,s[3])
			for j in 2:
				var label:="MoveSash%d%s"%[link.pane,"L" if j==0 else "R"]
				var leaf:=permanent.find_child(label,true,false) as MeshInstance3D
				var offset:=Vector3((.5 if j==0 else -.5)*float(s[4]),0.,.016)
				var part:=panel(leaf,enamel,Transform3D(f,f*offset),Vector2(s[4]-.061,s[5]-.048))
				part.name="Glazing"
				leaves.append(leaf)
		elif link.door.is_empty():
			var surface:=link.b.translated_local(Vector3.FORWARD*.036)
			panel(windows,enamel,surface,link.mouth*link.metric)
		panes.append({"view":view,"depth":depth,"glass":enamel,"leaves":leaves,"selected":false})

func link_moving(room):
	if not parts.is_empty():return
	pigment.set_shader_parameter("fabric_delta",room.linen.texture)
	for anchor:Node3D in permanent.get_children():
		if anchor.name in ["Brackets","Reveals"]:continue
		for piece:MeshInstance3D in anchor.get_children():
			var name0:=String(piece.name)
			if not name0.begins_with("Move"):continue
			var real:MeshInstance3D=room.deck.get_node(NodePath(name0))
			if name0.begins_with("MoveCake"):piece.mesh=real.mesh
			for field in ["warp_axis","weft_axis","first_row","loft"]:
				var value:Variant=real.get_instance_shader_parameter(field)
				if value!=null:piece.set_instance_shader_parameter(field,value)
			parts.append([real,piece])
	for unit in room.terrace.bars+room.terrace.pins:
		var item:=MeshInstance3D.new()
		item.layers=Lens.RELAY
		item.mesh=unit.mesh
		item.material_override=unit.material_override
		permanent.get_node("Aft").add_child(item)
		parts.append([unit,item])

func tone(dusk:float):
	if absf(prior_dusk-dusk)>.0005:
		prior_dusk=dusk
		pigment.set_shader_parameter("evening",dusk)
		for item:Dictionary in panes:
			item.glass.set_shader_parameter("evening",dusk)
			item.depth.set_shader_parameter("evening",dusk)

func follow(dusk:float):
	tone(dusk)
	for row:Array in parts:
		var src:MeshInstance3D=row[0]
		var piece:MeshInstance3D=row[1]
		if piece.transform!=src.transform:piece.transform=src.transform
		if piece.visible!=src.visible:piece.visible=src.visible
		if src.name=="MoveBalustrade":drift=maxf(drift,piece.position.distance_to(src.position))

func synchronize(links:Array):
	for i in 8:
		var item:Dictionary=panes[i]
		var state:Dictionary=links[i].latch
		item.glass.set_shader_parameter("parting",state.open)
		for j in 2:
			var leaf:MeshInstance3D=item.leaves[j]
			var source:MeshInstance3D=state.parts[j]
			max_hinge_error=maxf(max_hinge_error,absf(angle_difference(source.rotation.y,leaf.rotation.y)))

func copy_piece(src:MeshInstance3D) -> MeshInstance3D:
	var m:=MeshInstance3D.new()
	m.mesh=src.mesh
	m.material_override=src.material_override
	m.layers=Lens.RELAY
	m.extra_cull_margin=src.extra_cull_margin+.25
	m.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	m.custom_aabb=src.custom_aabb
	for j in src.get_surface_override_material_count():
		m.set_surface_override_material(j,src.get_surface_override_material(j))
	scaffold.add_child(m)
	return m

func build(parent:Node3D,game):
	scaffold=Node3D.new()
	scaffold.name="OutsideObserver"
	parent.add_child(scaffold)
	var rigs:=[game.player.avatar.rig,game.keep.grasp.lift.passenger]
	for i in 2:
		var sk:Skeleton3D=rigs[i].skeleton
		for m in sk.find_children("*","MeshInstance3D",true,false):
			if not m.mesh:continue
			var echo:=copy_piece(m)
			if m.skin:
				echo.skeleton=echo.get_path_to(sk)
				echo.skin=m.skin
			actors[i].append([m,echo])
	scaffold.hide()

func remove_view(panel0:Dictionary):
	panel0.depth.set_shader_parameter("transmission",0.)
	panel0.depth.set_shader_parameter("inside_view",null)
	panel0.glass.set_shader_parameter("reveal",0.)
	panel0.selected=false

func seal():
	if not opened:return
	for panel0:Dictionary in panes:
		if panel0.selected:remove_view(panel0)
	if scaffold:scaffold.hide()
	opened=false
	count=0

func display(home,links:Array,host:Transform3D,with_people:bool):
	scaffold.visible=with_people
	opened=true
	count=0
	for target:Dictionary in panes:target.selected=false
	if not with_people:return
	var source:Transform3D=home.deck_frame.affine_inverse()
	for i in 2:
		var traveller=home.crossing.hero if i==0 else home.crossing.guest
		var projection:=Transform3D.IDENTITY
		var active:bool=i==0 or home.crossing.walking_together
		var outside:bool=traveller.dropping or traveller.landed
		if outside:
			var size0:float=traveller.metric
			var target:Vector3=traveller.world
			projection=Transform3D(Basis.IDENTITY.scaled(Vector3.ONE*size0),target*(1.-size0))
		else:
			var pos:Vector3=home.local_player(home.seam.game) if i==0 else home.crossing.guest_at
			var zone:int=home.seam.where(pos,traveller)
			if zone>=0:projection=host*links[zone].proxy*source
			else:active=false
		for row:Array in actors[i]:
			var src:MeshInstance3D=row[0]
			var echo:MeshInstance3D=row[1]
			echo.visible=active and src.is_visible_in_tree()
			if not echo.visible:continue
			echo.layers=Lens.PHYSICAL if outside else Lens.RELAY
			echo.global_transform=projection*src.global_transform
			for p in ["head_side","head_axis","heraldry","wear"]:
				var value:Variant=src.get_instance_shader_parameter(p)
				if value!=null:echo.set_instance_shader_parameter(p,value)

func project(link:Link,texture:Texture2D,coverage:Vector2):
	if not texture:return
	var panel0:Dictionary=panes[link.id]
	panel0.depth.set_shader_parameter("coverage",coverage)
	panel0.depth.set_shader_parameter("inside_view",texture)
	panel0.depth.set_shader_parameter("transmission",link.shade)
	panel0.glass.set_shader_parameter("reveal",link.shade)
	panel0.selected=true
	count+=1

func finish():
	for panel0:Dictionary in panes:
		if not panel0.selected:remove_view(panel0)
