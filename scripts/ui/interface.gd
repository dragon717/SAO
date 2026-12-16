extends Control

const Arts=preload("res://scripts/gameplay/arts.gd")
const IVORY=Color("#f4efde")
const GOLD=Color("#e9c787")
const MIST=Color("#b5d1cf")
const INK=Color("#172b32")
var game
const UI_FONT=preload("res://art/fonts/NotoSansCJKsc-Regular.otf")
var sans:Font=UI_FONT
var serif:Font=UI_FONT
var small:Font=UI_FONT
const COVER=preload("res://art/ui/aincrad-title.png")
const SYSTEM_MARKS=preload("res://art/ui/system-emblems.png")
const WATER_ICON=preload("res://art/ui/water-sigil.svg")
const MEDALLIONS=preload("res://art/effects/small_magic/medallions.png")
const MENU_MARKS=preload("res://art/ui/menu-marks.png")
var window_offsets:Dictionary={}
var window_frames:Dictionary={}
var group_offset:=Vector2.ZERO
var ink_alpha:=1.
var inside_sheet:=false
var ui_capture:=""
var press_position:=Vector2.ZERO
var grab_offset:=Vector2.ZERO
var slider_rect:=Rect2()
var stick_slider:=false
var desktop_fan:=false
var handles_below:=false
var text_shadow:=Vector2(.5,1.)
var shade_alpha:=.75
var ui_weight:=FontVariation.new()
var dark_type:=false
var hover_levels:Dictionary={}
var lens_rest:=""
const RAIL_RIPPLE_TIME:=.32
var rail_hand_pixel:=Vector2(-1,-1)
var rail_bend_id:=""
var rail_bend:=Vector2.ZERO
var rail_ripple_id:=""
var rail_ripple_point:=Vector2.ZERO
var rail_ripple_age:=RAIL_RIPPLE_TIME
const GLASS_PREFS:="user://lens.cfg"
var lens_path:=GLASS_PREFS
var picture_panel:=preload("res://scripts/ui/picture_panel.gd").new()
var glass:=preload("res://scripts/ui/glass_layer.gd").new()
var cover:=TextureRect.new()
var previews:=preload("res://scripts/ui/spell_previews.gd").new()
var buttons:Array[Dictionary]=[]
const PAPER := Color("#edf0edf4")
const SILVER := Color("#cadcd890")
const TYPE := Color("#f2f3eb")
const AMBER := Color("#d89b37")
const TABS := ["Self", "Party", "Messages", "Quest", "System"]
const TAB_HELP := ["查看自己的武器和剑技。","查看当前队伍成员。","回看原野里发生的事。","接受讨伐，或前往回廊。","调整视角、声音和空间模式。"]
const TOUR := ["唤出菜单","选择装备","接受试炼","转移地点"]
var tab_order: Array[int]=[1,2,0,3,4]
var item_page := ""
var pending_item := ""
var pending_destination:=""
var rail_only:=false
var rail_open:=1.
var detail_progress:=1.
var detail_goal:=1.
var next_page:=""
var detail_origin:=Vector2.ZERO
var next_origin:=Vector2.ZERO
var tour_step := 0
var hit_flash:=0.
var displayed_hp:=100.
var menu_tween: Tween
var portrait: SubViewport
var mannequin: Node3D
var category := 0
var book_index:=0
var hover:=""
var last_pointer:=Vector2(-1,-1)
var drawn_mode := ""
var fit:=1.
var inset:=Vector2.ZERO

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	theme=Theme.new()
	theme.default_font=UI_FONT
	ui_weight.base_font=UI_FONT
	sans=ui_weight
	small=ui_weight
	cover.texture=COVER
	cover.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	cover.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_COVERED
	cover.mouse_filter=Control.MOUSE_FILTER_IGNORE
	cover.z_index=-3
	add_child(cover)
	add_child(glass)
	load_lens()

func load_lens() -> void:
	var prefs:=ConfigFile.new()
	prefs.load(lens_path)
	glass.thickness=clampf(prefs.get_value("lens","thickness",.78),0.,1.)
	desktop_fan=prefs.get_value("lens","fan",false)
	glass.smoked=prefs.get_value("lens","smoked",false)
	handles_below=prefs.get_value("lens","handles_below",false)

func build_previews() -> void:
	add_child(previews)
	previews.build()

func _process(dt:float) -> void:
	if game and previews.is_inside_tree():
		previews.step(dt,game.mode=="book")
	if detail_progress!=detail_goal:
		detail_progress=move_toward(detail_progress,detail_goal,dt/(.46 if detail_goal==1. else .30))
		if detail_progress==0. and detail_goal==0.:
			item_page=next_page
			next_page=""
			if item_page!="":
				detail_origin=next_origin
				detail_goal=1.
		queue_redraw()
	var redraw_rail:=false
	for id:String in hover_levels.keys():
		redraw_rail=redraw_rail or id.begins_with("tab")
		hover_levels[id]=move_toward(hover_levels[id],1. if id==hover else 0.,dt*(6.3 if id==hover else 4.9))
		if hover_levels[id]<=0.: hover_levels.erase(id)
	if hover!="": hover_levels[hover]=move_toward(hover_levels.get(hover,0.),1.,dt*6.3)
	if redraw_rail or hover.begins_with("tab"): queue_redraw()
	if game: _step_rail_glass(dt)

# Viewport coordinates enter once; glass geometry and hit areas use design pixels.
func set_rail_hand(view_pixel:Vector2) -> void:
	rail_hand_pixel=view_pixel

func _step_rail_glass(dt:float) -> void:
	if game.mode!="pause" or picture_panel.opened or not pending_item.is_empty() or pending_destination!="":
		rail_hand_pixel=Vector2(-1,-1)
		rail_bend_id=""
		rail_bend=Vector2.ZERO
		rail_ripple_id=""
		rail_ripple_age=RAIL_RIPPLE_TIME
		return
	var p:=rail_hand_pixel
	if not game.xr_active(): p=last_pointer if hover.begins_with("tab") else Vector2(-1,-1)
	var nearest:=""
	var target:=Vector2.ZERO
	var distance:=42.
	if p!=Vector2(-1,-1) and ui_capture=="" and fit>0.:
		p=(p-inset)/fit
		for button in buttons:
			if not str(button.id).begins_with("tab"): continue
			var delta:Vector2=p-button.center
			if delta.length()<distance:
				distance=delta.length()
				nearest=button.id
				target=(delta*.27).limit_length(8.)*(1.-smoothstep(31.,42.,distance))
	if nearest!="" and nearest!=rail_bend_id:
		rail_bend_id=nearest
		rail_bend=Vector2.ZERO
	if nearest=="": target=Vector2.ZERO
	var before:=rail_bend
	rail_bend=rail_bend.lerp(target,1.-exp(-27.*dt))
	if target==Vector2.ZERO and rail_bend.length()<.08:
		rail_bend=Vector2.ZERO
		rail_bend_id=""
	var rippling:=rail_ripple_age<RAIL_RIPPLE_TIME
	if rippling: rail_ripple_age=minf(RAIL_RIPPLE_TIME,rail_ripple_age+dt)
	if rippling or before!=rail_bend:
		queue_redraw()

func _rail_confirm(id:String,center:Vector2,view_point:Vector2) -> void:
	rail_ripple_id=id
	var point:=center if view_point==Vector2(-1,-1) else (view_point-inset)/fit
	rail_ripple_point=center+(point-center).limit_length(25.)
	rail_ripple_age=0.

func group(id:String="") -> void:
	ink_alpha=1.
	inside_sheet=false
	group_offset=window_offsets.get(id,Vector2.ZERO)
	glass.offset=group_offset
	draw_set_transform(inset+group_offset*fit,0,Vector2.ONE*fit)

func handle(id:String,frame:Rect2,extra_height:=0.) -> void:
	var bounds:=frame.grow_individual(0.,0.,0.,extra_height)
	window_frames[id]=bounds
	# The same group can change size, e.g. switching from Items to System.
	if window_offsets.has(id):
		window_offsets[id]=window_offsets[id].clamp(Vector2(6,6)-bounds.position,Vector2(1274,714)-bounds.end)
	group(id)
	var key:="move_"+id
	var center:=Vector2(frame.get_center().x,frame.end.y-13. if handles_below else frame.position.y+13.)
	var hit:=Rect2(center-Vector2(70,14),Vector2(140,28))
	register_button(key,hit)
	var pointer:=(last_pointer-inset)/fit-group_offset
	var near:=frame.has_point(pointer) and last_pointer!=Vector2(-1,-1)
	var pressure:=1. if ui_capture==key else float(hover_levels.get(key,0.))
	var w:=31.+(3. if near else 0.)+pressure*7.
	if id=="palette":glass.pane(Rect2(center-Vector2(50,11),Vector2(100,22)),11.)
	glass.grip(center,w,4.+pressure*1.5)

func register_button(id:String,r:Rect2) -> void:
	buttons.append({"id":id,"rect":Rect2(r.position+group_offset,r.size)})

func highlighted(p:Vector2,id:String) -> Vector2:
	var to_focus:=(last_pointer-inset)/fit-group_offset-p
	return p+to_focus.limit_length(1.5)*float(hover_levels.get(id,0.))

func thickness_slider(r:Rect2) -> void:
	slider_rect=Rect2(r.position+group_offset,r.size)
	glass.pane(r,22.)
	_text(r.position+Vector2(14,22),"透镜厚度    %d%%"%roundi(glass.thickness*100.),15,TYPE)
	var a:=r.position+Vector2(17,39)
	var b:=a+Vector2(r.size.x-34,0)
	var thumb:=a.lerp(b,glass.thickness)
	_line(a,b,Color(INK,.46),5.)
	_line(a,thumb,Color(GOLD,.98),4.)
	draw_circle(thumb,10.,Color(.07,.14,.2,.31),true,-1,true)
	draw_circle(thumb,8.5,Color(IVORY,.78),true,-1,true)
	draw_arc(thumb,8.,PI,1.83*PI,24,Color.WHITE,1.4,true)
	register_button("thickness",r)

func save_lens() -> void:
	var prefs:=ConfigFile.new()
	prefs.load(lens_path)
	prefs.set_value("lens","thickness",glass.thickness)
	prefs.set_value("lens","fan",desktop_fan)
	prefs.set_value("lens","smoked",glass.smoked)
	prefs.set_value("lens","handles_below",handles_below)
	if prefs.save(lens_path)!=OK:game.note("玻璃设置未能保存")

func begin_control(view_pos:Vector2) -> bool:
	if ui_capture!="":return false
	var id:=button_at(view_pos)
	if id!="thickness" and not id.begins_with("move_"): return false
	ui_capture=id
	press_position=(view_pos-inset)/fit
	grab_offset=window_offsets.get(id.trim_prefix("move_"),Vector2.ZERO)
	move_control(view_pos)
	return true

func move_control(view_pos:Vector2) -> void:
	if ui_capture=="": return
	var p:=(view_pos-inset)/fit
	if ui_capture=="thickness":
		glass.thickness=clampf((p.x-slider_rect.position.x-17.)/maxf(1.,slider_rect.size.x-34.),0.,1.)
	else:
		var key:=ui_capture.trim_prefix("move_")
		if not window_frames.has(key):
			end_control()
			return
		var frame:Rect2=window_frames[key]
		var before:Vector2=window_offsets.get(key,Vector2.ZERO)
		window_offsets[key]=(grab_offset+p-press_position).clamp(-frame.position+Vector2(6,6),Vector2(1274,714)-frame.end)
		glass.displace(window_offsets[key]-before)
	queue_redraw()

func end_control() -> void:
	if ui_capture=="thickness" or stick_slider: save_lens()
	ui_capture=""
	stick_slider=false

func _emblem(center:Vector2, index:int, diameter:float) -> void:
	if index<Arts.LIST.size() and game.mode=="book" and previews.is_inside_tree():
		var unit:=Vector2.ONE*previews.CELL
		var source:=Rect2(Vector2(index%3,index/3)*unit,unit)
		draw_texture_rect_region(previews.get_texture(),Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),source)
		return
	if index==Arts.WATER:
		draw_texture_rect(WATER_ICON,Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),false)
		return
	if index<Arts.WATER and game.mode in ["play","palette"]:
		var unit:=Vector2.ONE*256.
		draw_texture_rect_region(MEDALLIONS,Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),Rect2(Vector2(index%3,index/3)*unit,unit))
		return
	var tile:=1 if index==14 else (2 if index==15 else 0)
	var cell:=Vector2.ONE*SYSTEM_MARKS.get_height()
	var source:=Rect2(Vector2(tile*cell.x,0),cell)
	draw_texture_rect_region(SYSTEM_MARKS,Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),source)

func _light_on_type() -> void:
	# Keep one polarity for a whole window and both eyes.
	dark_type=not glass.smoked and game.mode not in ["play","loading"] and game.place!="room" and not (game.xr_active() and game.xr.arrival_room)
	var weight:=.86 if game.xr_active() else .67
	if not is_equal_approx(ui_weight.variation_embolden,weight):ui_weight.variation_embolden=weight
	if not game.sun.is_inside_tree():return
	var eye:Camera3D=game.xr.head if game.xr_active() else game.get_viewport().get_camera_3d()
	if not eye:return
	var light:Vector3=eye.global_basis.inverse()*game.sun.global_basis.z
	var power:=clampf(game.sun.light_energy,0.,1.)
	text_shadow=Vector2(0,.45)+Vector2(-light.x,light.y)*(.6+power)
	shade_alpha=.61+.18*power

func _text(p:Vector2,t:String,sz:int,c:Color=IVORY,font:Font=null) -> void:
	c.a*=ink_alpha
	var f:Font=font if font else sans
	var line_size:=f.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz)
	glass.text_region(Rect2(p-Vector2(0,f.get_ascent(sz)),line_size))
	# Contact shadow is attached to the glyph. The longer cast component
	# follows the sun in view space, independent of the user's glass tint.
	var cast:=text_shadow*clampf(sz/18.,.84,2.1)
	if dark_type:
		c=Color(Color("#703b0d") if c.is_equal_approx(GOLD) else Color("#10202b"),c.a)
		draw_string_outline(f,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,2,Color(.97,.99,1.,ink_alpha*.26))
		draw_string(f,p+cast,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,Color(.05,.082,.116,ink_alpha*.15))
	else:
		var shade:=Color(.026,.045,.062,ink_alpha*shade_alpha)
		draw_string_outline(f,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,2,shade)
		draw_string(f,p+cast,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,shade)
	draw_string(f,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,c)

func _center(p:Vector2,t:String,sz:int,c:Color=IVORY,font:Font=null) -> void:
	var f:Font=font if font else sans
	_text(p-Vector2(f.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz).x*.5,0),t,sz,c,f)

func _line(a:Vector2,b:Vector2,c:Color,w:=1.) -> void:
	draw_line(a,b,c,w,true)

func _poly(pts:Array,c:Color) -> void:
	draw_colored_polygon(PackedVector2Array(pts),c)

func _diamond(p:Vector2,r:float,c:Color,filled:=false) -> void:
	var pts:=PackedVector2Array([p+Vector2.UP*r,p+Vector2.RIGHT*r,p+Vector2.DOWN*r,p+Vector2.LEFT*r,p+Vector2.UP*r])
	if filled:
		draw_colored_polygon(pts.slice(0,4),c)
	else:
		draw_polyline(pts,c,1.25,true)

func _button(rect:Rect2,id:String,title:String,active:=false) -> void:
	var hit:=rect
	var center:=highlighted(rect.get_center(),id)
	rect.size*=1.+.033*float(hover_levels.get(id,0.))
	rect.position=center-rect.size*.5
	glass.pane(rect,15.,active)
	_text(rect.position+Vector2(24,rect.size.y*.5+6),title,18,IVORY)
	_text(rect.end-Vector2(30,rect.size.y*.5-5),"›",23,IVORY,small)
	register_button(id,hit)

func _draw() -> void:
	if game==null:
		return
	fit=minf(size.x/1280.,size.y/720.)
	inset=(size-Vector2(1280,720)*fit)*.5
	draw_set_transform(inset,0,Vector2.ONE*fit)
	buttons.clear()
	lens_rest=""
	window_frames.clear()
	_light_on_type()
	glass.begin_layout()
	group()
	cover.visible=game.mode=="loading" and not game.xr_active()
	if cover.visible:
		cover.position=Vector2.ZERO
		cover.size=size
	drawn_mode=game.mode
	match game.mode:
		"title": _title()
		"pause": _menu()
		"confirm": _confirm()
		"book": _book()
		"techniques":_techniques()
		"palette": _palette()
		"tutorial": _tour()
		"glass_lab": _glass_lab()
		"loading": _loading()
		_: _play()
	var touch:=(last_pointer-inset)/fit if hover!="" else Vector2(-10000,-10000)
	var mixed:bool=game.place=="room" or (game.xr_active() and game.xr.arrival_room)
	glass.present(inset,fit,touch,mixed,dark_type)
	_focus_lenses(touch,mixed)

func _focus_lenses(point:Vector2,mixed:bool) -> void:
	# Only use authored hit rectangles. Never sample the moving silhouettes.
	var visible_count:=0
	for b in buttons:
		var id:String=b.id
		if id.begins_with("move_") or id=="thickness" or glass.targets.has(id):continue
		var level:float=hover_levels.get(id,0.)
		if level<=0. and lens_rest!=id:continue
		if visible_count==glass.lenses.size():break
		glass.lenses[visible_count].present(id,b.rect,level,id==lens_rest,point,fit,dark_type,mixed)
		visible_count+=1
	for i in range(visible_count,glass.lenses.size()):
		glass.lenses[i].retire()

func _notification(what:int) -> void:
	if what==NOTIFICATION_WM_MOUSE_EXIT and game and not game.xr_active():
		last_pointer=Vector2(-1,-1)
		set_focus("")

func _input_hint(desktop:String, hand:String, sense:String) -> String:
	if not game.xr_active(): return desktop
	return game.xr.labels(sense if game.xr.uses_sense_layout() else hand)

func _title() -> void:
	if game.xr_active():
		var frame:=Rect2(35,75,391,592)
		handle("welcome",frame)
		glass.pane(frame,36.)
		_text(Vector2(75,154),"艾恩葛朗特    /    01",22,GOLD)
		_text(Vector2(71,254),game.home_title,59 if game.home_title.length()>4 else 65,IVORY)
		_line(Vector2(78,292),Vector2(383,292),Color(GOLD,.55))
		_text(Vector2(78,331),"伸手接住"+game.flight.companion_name,25,IVORY)
		_text(Vector2(78,367),"轻抬手掌，放它飞走",21,IVORY)
		if game.xr.supports_mixed():
			_button(Rect2(62,397,160,53),"arrival_room","预览全景" if game.xr.arrival_room else "现实背景")
		_button(Rect2(233,397,160,53),"quick","直接进入")
		if game.status_time>0.: _center(Vector2(636,660),game.status,18,IVORY)
		_button(Rect2(62,465,331,56),"begin",game.connect_label+"    LINK START",true)
		_button(Rect2(62,527,331,46),"book","剑技手册")
		_button(Rect2(62,581,331,49),"tour","操作教程")
		return
	var frame:=Rect2(31,12,416,688)
	handle("welcome",frame)
	glass.pane(frame,38.)
	_emblem(Vector2(76,65),8,49.)
	_text(Vector2(114,65),"S W O R D   A R T   O N L I N E",15,IVORY,small)
	_text(Vector2(116,82),"刀 剑 神 域",11,MIST)
	_line(Vector2(58,114),Vector2(421,114),Color(GOLD,.39))
	_diamond(Vector2(426,114),3,GOLD,true)
	_text(Vector2(60,218),"A I N C R A D    /    F L O O R   0 1",13,GOLD,small)
	_text(Vector2(53,307),game.home_title,63 if game.home_title.length()>4 else 73,IVORY,serif)
	_text(Vector2(60,348),game.home_caption,29,Color("#d1e2d8"),serif)
	_line(Vector2(61,383),Vector2(99,383),GOLD,2)
	_text(Vector2(60,418),"艾恩葛朗特第一层",17,MIST)
	_button(Rect2(60,470,320,51),"begin",game.connect_label+"    LINK START",true)
	_button(Rect2(60,536,320,45),"book","剑技手册")
	_button(Rect2(60,591,148,40),"tour","操作教程")
	_button(Rect2(218,591,162,40),"quick","直接进入")
	_text(Vector2(60,663),"ENTER  确认",12,IVORY,small)


func _sheet(rect: Rect2, caption: String) -> void:
	handle(caption,rect)
	inside_sheet=true
	glass.pane(rect,21.)
	_center(Vector2(rect.get_center().x,rect.position.y+46),caption,23,TYPE,small)
	var y := rect.position.y+59
	_line(Vector2(rect.position.x+15,y),Vector2(rect.end.x-15,y),SILVER)

func _row(rect: Rect2, id: String, caption: String, selected := false) -> void:
	var active := hover==id or selected
	var hit:=rect
	var strength:float=hover_levels.get(id,0.)
	var center:=highlighted(rect.get_center(),id)
	rect.size*=1.+.033*strength
	rect.position=center-rect.size*.5
	if selected or not inside_sheet or id=="reset":glass.pane(rect,12. if inside_sheet else rect.size.y*.49,selected,false,id=="reset")
	var branch:=id in ["items","book","equipment","quests","places"]
	if inside_sheet and not active:
		_line(Vector2(rect.position.x+11.,rect.end.y),rect.end-Vector2(12,0),Color(IVORY,.21))
	if branch:
		var icon:=Vector2(rect.position.x+24,rect.get_center().y)
		_diamond(icon,5.,GOLD if active else MIST,active)
		_text(Vector2(rect.end.x-29,icon.y+6),"›",20,IVORY)
	var size_px:=20 if game.xr_active() else 17
	var padding:=43 if branch else 18
	while size_px>16 and sans.get_string_size(caption,HORIZONTAL_ALIGNMENT_LEFT,-1,size_px).x>rect.size.x-padding-12.:
		size_px-=1
	_text(rect.position+Vector2(padding,rect.size.y*.5+size_px*.36),caption,size_px,Color("#fff2c8") if hover==id else TYPE)
	if ink_alpha>.96: register_button(id,hit)

func _round(p: Vector2, radius: float, id: String, tint: Color) -> void:
	var sr:=radius*(1.+(.03 if id.begins_with("tab") else .048)*float(hover_levels.get(id,0.)))
	glass.pane(Rect2(p-Vector2.ONE*sr,Vector2.ONE*sr*2.),sr,tint==AMBER,hover==id,id=="yes" and game.mode=="confirm")
	buttons.append({"id":id,"rect":Rect2(p+group_offset-Vector2.ONE*radius,Vector2.ONE*radius*2),
		"center":p+group_offset,"radius":radius})

func _category_icon(p:Vector2,index:int,diameter:=35.,still:=false) -> void:
	var width:=MENU_MARKS.get_width()/5.
	var src:=Rect2(width*index,MENU_MARKS.get_height()*.222,width,MENU_MARKS.get_height()*.57)
	var id:="tab%d"%index
	var d:=diameter if still else diameter*(1.+.045*float(hover_levels.get(id,0.)))
	var center:=p if still else highlighted(p,id)
	draw_texture_rect_region(MENU_MARKS,Rect2(center-Vector2.ONE*d*.5,Vector2.ONE*d),src,INK if dark_type else Color.WHITE)

func refresh_portrait() -> void:
	if not portrait:
		portrait=SubViewport.new()
		portrait.size=Vector2i(320,360)
		portrait.transparent_bg=true
		portrait.world_3d=World3D.new()
		portrait.msaa_3d=Viewport.MSAA_2X
		add_child(portrait)
		var camera:=Camera3D.new()
		portrait.add_child(camera)
		camera.projection=Camera3D.PROJECTION_ORTHOGONAL
		camera.size=2.22
		camera.current=true
		camera.position=Vector3(-1.12,1.24,-3.7)
		camera.look_at(Vector3(0,.97,0))
		var light:=DirectionalLight3D.new()
		portrait.add_child(light)
		light.rotation_degrees=Vector3(-32,154,0)
		light.light_energy=1.15
		var env:=Environment.new()
		env.background_mode=Environment.BG_COLOR
		env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
		env.ambient_light_color=Color("#e2e7ee")
		env.ambient_light_energy=.85
		portrait.world_3d.environment=env
	if mannequin:
		portrait.remove_child(mannequin)
		mannequin.queue_free()
	# Share the equipped meshes and materials, without duplicating gameplay scripts.
	mannequin=game.player.avatar.duplicate(0) as Node3D
	mannequin.visible=true
	portrait.add_child(mannequin)
	portrait.render_target_update_mode=SubViewport.UPDATE_ONCE

func _profile() -> void:
	_sheet(Rect2(261,192,251,344),"Self")
	var center := Vector2(386,358)
	draw_arc(center,78,0,TAU,72,SILVER,1,true)
	draw_arc(center,65,0,TAU,64,Color("#d9dcdb"),1,true)
	if portrait:
		draw_texture_rect(portrait.get_texture(),Rect2(294,252,184,207),false)
	for marker: Vector2 in [Vector2(-44,-34),Vector2(49,19)]:
		var point:=center+marker
		_line(point,point+Vector2(signf(marker.x)*20,0),Color("#a5aaab"))
		draw_circle(point,4,PAPER)
		draw_arc(point,4,0,TAU,24,AMBER,1.4,true)
	_center(Vector2(386,477),"Kirito    Lv. 1",16,TYPE,small)
	_center(Vector2(386,502),"HP   %d / 100"%ceili(game.trial.player_hp),14,TYPE,small)

func open_detail(id:String) -> void:
	var origin:=Vector2(850,350)
	for button in buttons:
		if button.id==id: origin=Vector2(button.rect.end.x-9.,button.rect.get_center().y)
	if item_page=="":
		item_page=id
		detail_origin=origin
		detail_progress=0.
		detail_goal=1.
	else:
		next_page="" if item_page==id else id
		next_origin=origin
		detail_goal=0.
	game.sound.menu_click()

func detail_sheet(rect:Rect2,title:String) -> bool:
	# The material grows out of the pressed row. Text and its hit zones appear together.
	if detail_progress>=1. and detail_goal==1.:
		_sheet(rect,title)
		return true
	group(title)
	var start:=detail_origin-group_offset
	var t:=smoothstep(0.,1.,detail_progress)
	var size_:=Vector2(44,31).lerp(rect.size,t)
	var center:=start.lerp(rect.get_center(),t)
	glass.pane(Rect2(center-size_*.5,size_),minf(22.,size_.y*.5))
	var neck:=sin(t*PI)
	if neck>.02:
		var near:=Vector2(center.x-size_.x*.5+6.,center.y)
		var middle:=start.lerp(near,.54)
		var span:=Vector2(maxf(10.,absf(near.x-start.x)+14.),maxf(5.,32.*(1.-t)))
		glass.pane(Rect2(middle-span*.5,span),span.y*.49)
	glass.join_within(Rect2(start,Vector2.ZERO).expand(center).grow(62.),neck)
	if detail_progress>.75:
		inside_sheet=true
		ink_alpha=smoothstep(.75,.995,detail_progress)
		_center(Vector2(rect.get_center().x,rect.position.y+46),title,23,TYPE,small)
		return true
	return false

func on_menu_open() -> void:
	if picture_panel.opened:picture_panel.close(self)
	pending_destination=""
	rail_hand_pixel=Vector2(-1,-1)
	rail_bend_id=""
	rail_bend=Vector2.ZERO
	rail_ripple_id=""
	rail_ripple_age=RAIL_RIPPLE_TIME
	rail_only=false
	rail_open=1.
	hover=""
	item_page=""
	next_page=""
	detail_progress=1.
	detail_goal=1.
	pending_item=""
	if menu_tween: menu_tween.kill()
	modulate.a=.3
	menu_tween=create_tween()
	menu_tween.tween_property(self,"modulate:a",1.,.15)

func show_droplets() -> void:
	rail_only=true
	rail_open=0.
	if menu_tween: menu_tween.kill()
	modulate.a=1.
	menu_tween=create_tween()
	menu_tween.tween_property(self,"rail_open",1.,.38).set_trans(Tween.TRANS_CUBIC).set_ease(Tween.EASE_OUT)

func select_category(index: int) -> void:
	if picture_panel.opened:picture_panel.close(self)
	pending_destination=""
	rail_only=false
	category=index
	item_page=""
	next_page=""
	detail_progress=1.
	detail_goal=1.
	pending_item=""
	game.sound.menu_click()

func _menu() -> void:
	if picture_panel.opened:
		picture_panel.draw(self)
		return
	if pending_destination!="":
		var destination:String={"meadow":game.home_region,"coast":"风见海岸","arena":"回廊竞技场","room":"现实空间"}[pending_destination]
		_dialog("转移至"+destination+"？","transfer_yes","transfer_no")
		return
	if not pending_item.is_empty():
		_dialog("装备"+str({"sword":"单手剑","staff":"元素杖","plate":"回廊钢甲","cloth":"原野轻装","potion":"血瓶"}.get(pending_item))+"？","item_yes","item_no")
		return
	if rail_only:
		_rail()
		_row(Rect2(487,565,155,46),"begin","收起")
		return
	if category==0:
		_profile()
	else:
		var pictures:bool=category==4 and "picture" in game
		_sheet(Rect2(261,176,251,347) if pictures else Rect2(261,192,251,331),TABS[category])
		if category==4:
			if pictures:picture_panel.system(self)
			else:_category_icon(Vector2(386,302),category,55.)
			picture_panel.toggle(self,Rect2(274,366 if pictures else 353,225,49),"glass_tint","暗色玻璃",glass.smoked)
			_row(Rect2(274,421,225,49),"grip_edge","拖拽条　"+("下方" if handles_below else "上方")+"    ⇄")
		else:
			_category_icon(Vector2(386,335),category,69.)
			_line(Vector2(280,389),Vector2(493,389),SILVER)
			_center(Vector2(386,425),TAB_HELP[category],15,TYPE)
	group()
	if category in [0,3,4]:
		var frame:=Rect2(609,164,291,380 if game.xr_active() else 283) if category==4 else Rect2(610,169,264,285)
		handle("actions",frame)
		glass.pane(frame,25.)
		inside_sheet=true
		if category!=4:
			_center(Vector2(742,241),"个人菜单" if category==0 else "冒险日志",20,IVORY)
			_line(Vector2(628,266),Vector2(856,266),Color(IVORY,.36))
	var x:=622.
	match category:
		0:
			_row(Rect2(x,285,240,42),"items","Items · 物品",item_page=="items")
			_row(Rect2(x,333,240,42),"book","Skills · 剑技")
			_row(Rect2(x,381,240,42),"equipment","Equipment · 装备",item_page=="equipment")
			if item_page in ["items","equipment"]:
				if detail_sheet(Rect2(890,239,300,260),"Items" if item_page=="items" else "Equipment"):
					if item_page=="items":
						for i in 4:
							var kind:String=["sword","staff","potion","map"][i]
							var r:=Rect2(906,292+i*43,268,40)
							var text_:String=game.gear.LABELS[kind]
							if game.gear.carried(kind):
								_row(r,"choose_"+kind,text_,(game.single_sword and i==0) or (not game.single_sword and i==1))
							else:
								_text(r.position+Vector2(16,27),text_+" · 已放置",16,TYPE)
					else:
						var plated:bool=game.player.avatar.rig.armor.visible
						_row(Rect2(906,311,268,45),"choose_plate","回廊钢甲",plated)
						_row(Rect2(906,365,268,45),"choose_cloth","原野轻装",not plated)
					if item_page=="equipment": _text(Vector2(914,454),"Kirito   ·   Lv. 1",14,TYPE,small)
		1:
			_sheet(Rect2(x,196,368,316),"Party  ·  同行")
			_text(Vector2(x+25,289),"Kirito     Lv. 1      1 / 1",18,TYPE,small)
			if game.place=="meadow":
				_row(Rect2(x+18,309,325,45),"companion","掌心伙伴    "+game.flight.companion_name+"   ⇄",true)
				_text(Vector2(x+25,392),"左边草坡有龙猫，右边有无脸男。",16,TYPE)
				_text(Vector2(x+25,426),"桥头有稻草人，琪琪在木屋前。",16,TYPE)
				_text(Vector2(x+25,471),_input_hint("走近按 E 互动","伸手轻触，或看向来客捏合","走近指向来客，按 R2"),16,TYPE)
		2:
			_sheet(Rect2(x,216,388,277),"Information")
			var recent: Array=game.journal.slice(-5)
			if recent.is_empty(): _text(Vector2(x+22,321),"暂无系统消息",16,TYPE)
			for i in recent.size():
				_text(Vector2(x+22,307+32*i),recent[i],15,TYPE)
		3:
			_row(Rect2(x,281,244,42),"quests","讨伐委托",item_page=="quests")
			_row(Rect2(x,331,244,42),"places","地区转移",item_page=="places")
			if game.place=="meadow":
				if game.flight.gifted:
					_text(Vector2(x+19,409),"河上初星  ·  已送达",17,GOLD)
				elif game.xr_active():
					_row(Rect2(x,381,244,42),"invite","呼唤"+game.flight.companion_name+"  ·  送春")
				else:
					_text(Vector2(x+12,409),"向河面松开 H  ·  送春",16,TYPE)
			if item_page=="places":
				if detail_sheet(Rect2(879,211,300,330),"Transfer"):
					_row(Rect2(895,292,268,47),"world","回廊竞技场" if game.place=="meadow" else game.home_region)
					if game.place!="coast":
						_row(Rect2(895,345,268,47),"coast","风见海岸 · 海上列车")
					else:
						_row(Rect2(895,345,268,47),"aux","盛夏 / 夕照")
						_row(Rect2(895,398,268,47),"station","返回站台")
						_row(Rect2(895,451,268,47),"reef","浮出水面" if game.land.diving() else "潜入海草林")
			elif item_page=="quests":
				if detail_sheet(Rect2(879,238,300,239),"Quest"):
					_text(Vector2(899,334),"狂暴山猪   ·   完成 %d 次"%game.trial.rounds,16,TYPE)
					if game.near_crystal() and not game.trial.active() and not game.time_stopped:
						_row(Rect2(895,378,268,42),"trial","接受试炼")
					else:
						_text(Vector2(899,402),"讨伐中" if game.trial.active() else game.trial_hint if game.place=="meadow" else "靠近青色水晶接受委托",15,TYPE)
		4:
			picture_panel.toggle(self,Rect2(x,223,275,40),"sound","声音",not game.sound.muted)
			if game.xr_active():
				if game.place!="room": _row(Rect2(x,273,275,40),"travel","转移到视线落点")
				if game.xr.supports_mixed(): _row(Rect2(x,423,275,40),"mixed","返回虚拟世界" if game.place=="room" else "进入现实空间")
				_row(Rect2(x,473,275,40),"distance","菜单距离    %.1f 米"%game.xr.surface.distance_m)
			else:
				_row(Rect2(x,273,275,40),"view","视角    "+("肩后" if game.player.third_person else "第一人称"))
			_row(Rect2(x,323,275,40),"reset","复原当前区域")
			_row(Rect2(x,373,275,40),"tour","操作教程")
	group()
	_row(Rect2(623,548,238,42),"begin","继续探索")
	if category==4:
		var settings:=Rect2(912,60,322,482)
		handle("appearance",settings,48.)
		glass.pane(settings,23.)
		inside_sheet=true
		_row(Rect2(924,157,297,41),"art_style","画风    "+game.STYLES[game.paint_style])
		var methods:=["网格","神经着色","体高斯","神经着色 + 体高斯","神经着色 + 面高斯"]
		_row(Rect2(924,207,297,41),"art_layer","材质    "+methods[game.appearance.mode])
		thickness_slider(Rect2(930,394,285,57))
		_row(Rect2(924,94,297,44),"strength","魔力    %d    ⇄"%game.rite.magic_power)
		inside_sheet=false
		_row(Rect2(930,548,285,42),"glass_lab","玻璃试映")
		inside_sheet=true
		if game.xr_active():
			_row(Rect2(924,273,294,40),"hands","操作手    "+("左手" if game.xr.left_handed else "右手"))
			_row(Rect2(924,323,294,40),"layout","法术栏    "+("扇形" if game.xr.fan_layout else "竖列"))
			picture_panel.toggle(self,Rect2(924,465,285,40),"gaze","注视反馈",game.xr.gaze_enabled)
		else: _row(Rect2(924,323,294,40),"layout","法术栏    "+("扇形" if desktop_fan else "竖列"))
	if game.xr_active() and category==0 and item_page=="items":
		group("Items")
		_center(Vector2(1036,538),"捏住物品，拉出后松手放置",15,IVORY)

	_rail()

func _rail() -> void:
	group()
	glass.join_within(Rect2(525,180,86,361),1.-rail_open)
	for i in tab_order.size():
		var id:=tab_order[i]
		var p:=Vector2(568,221+i*69)
		var key:="tab%d"%id
		_round(p,29.,key,AMBER if category==id else SILVER)
		_category_icon(p,id,35.,true)
		if key==rail_bend_id:
			glass.rail_force=Vector4(p.x,p.y,rail_bend.x,rail_bend.y)
		if key==rail_ripple_id and rail_ripple_age<RAIL_RIPPLE_TIME:
			glass.rail_wave=Vector4(rail_ripple_point.x,rail_ripple_point.y,rail_ripple_age/RAIL_RIPPLE_TIME,1.)
			glass.rail_wave_center=p

func accept_item() -> void:
	match pending_item:
		"sword": game.equip_sword()
		"staff":
			game.select_slot(game.slot)
			game.begin()
			game.note("已装备元素杖")
		"plate","cloth":
			game.player.avatar.rig.armor.visible=pending_item=="plate"
			game.note("已换上回廊钢甲" if pending_item=="plate" else "已换上原野轻装")
			refresh_portrait()
	pending_item=""

func confirm_transfer() -> void:
	var target:=pending_destination
	pending_destination=""
	if target!="" and game.mode=="pause":
		game.travel_to(target)
	queue_redraw()

func update_damage(dt:float) -> void:
	var hp:float=game.trial.player_hp
	if hp<displayed_hp: hit_flash=.28
	else: hit_flash=maxf(0.,hit_flash-dt)
	displayed_hp=hp

func advance_tour(direction:int) -> void:
	if tour_step+direction>=TOUR.size(): game.close_tutorial()
	else: tour_step=clampi(tour_step+direction,0,TOUR.size()-1)
	queue_redraw()

func _tour() -> void:
	var hints:=["右键下划或 Esc 唤出菜单。","在 Self 的 Items 中选武器，按绿勾装备。",game.trial_tour,"在 Quest 的地区转移可往返"+game.home_region+"和竞技场。"]
	if game.xr_active():
		hints[0]=_input_hint("","左手下划开菜单，上划拉出法术栏。","L2 开菜单，摇杆选项，R2 确认。")
		hints[1]=_input_hint("","捏住法术拖到右手，松开装备。","R3 切换下一法术，L3 打开法术栏。")
	_sheet(Rect2(349,188,582,339),"Operation Guide")
	_text(Vector2(390,297),"%02d / %02d"%[tour_step+1,TOUR.size()],14,TYPE,small)
	_text(Vector2(390,350),TOUR[tour_step],25,TYPE)
	_text(Vector2(390,393),hints[tour_step],16,TYPE)
	if tour_step>0: _row(Rect2(385,445,146,41),"previous","上一步")
	_row(Rect2(540,445,138,41),"end_tour","关闭")
	_row(Rect2(690,445,194,41),"next","完成" if tour_step==3 else "下一步")

func _palette() -> void:
	handle("palette",Rect2(227,30,827,662))
	var fan:bool=game.xr.fan_layout if game.xr_active() else desktop_fan
	for i in Arts.LIST.size():
		var p:=Vector2(640,92+i*60)
		if fan:
			var angle:=lerpf(-PI*.93,-PI*.07,float(i)/(Arts.LIST.size()-1))
			p=Vector2(640,476)+Vector2(cos(angle),sin(angle))*338.
		var id:="spell%d"%i
		var r:=Rect2(p-Vector2(92,27),Vector2(184,54)) if not fan else Rect2(p-Vector2(34,34),Vector2(68,68))
		var scale_:=1.+.047*float(hover_levels.get(id,0.))
		p=highlighted(p,id)
		glass.pane(Rect2(p-r.size*scale_*.5,r.size*scale_),30.)
		if game.slot==i:lens_rest=id
		_emblem(p if fan else p-Vector2(52,0),i,48.*scale_)
		if not fan: _text(p+Vector2(-12,7),Arts.LIST[i][0],20,IVORY)
		register_button(id,r)
	if fan: _center(Vector2(640,454),Arts.LIST[game.slot][0],24,IVORY)
	_row(Rect2(791,596,145,45),"begin","收起")

func _loading() -> void:
	glass.pane(Rect2(415,295,450,134),21.)
	_center(Vector2(640,352),game.home_title,32,IVORY)
	_center(Vector2(640,392),game.loading_detail,18,IVORY)

func _glass_lab() -> void:
	var r:=Rect2(335,166,610,296)
	handle("lens",r,184.)
	glass.pane(r,42.)
	_text(Vector2(375,223),"A I N C R A D",14,IVORY,small)
	_text(Vector2(372,293),"厚底透镜",35,IVORY)
	_text(Vector2(375,424),"观察拱门经过边缘时的折射",16,IVORY)
	thickness_slider(Rect2(425,505,430,63))
	_row(Rect2(552,603,176,43),"glass_back","返回")

func _confirm() -> void:
	_dialog("将当前区域和试炼恢复到开局？","yes","no")

func _dialog(message:String,accept_id:String,cancel_id:String) -> void:
	_sheet(Rect2(425,238,430,242),"Message")
	_center(Vector2(640,343),message,20,TYPE)
	for i in 2:
		var p:=Vector2(575+i*130,411)
		_round(p,26,accept_id if i==0 else cancel_id,Color("#419359") if i==0 else Color("#bd5359"))
		if game.mode=="confirm": _center(p+Vector2(0,7),"✓" if i==0 else "×",23,TYPE)
		else: _emblem(p,14+i,33.)

func _techniques() -> void:
	_sheet(Rect2(183,89,914,539),"剑招    /    风见演武")
	var names:=["挥剑"]
	for entry in game.dance.BOOK: names.append(entry[0])
	names.append("雷闪")
	for i in names.size():
		var r:=Rect2(212+(i%3)*291,174+floori(i/3.)*99,269,84)
		var art:="dance%d"%i
		if game.single_sword and game.dance.selected==i-1:lens_rest=art
		var tint:=GOLD if i==0 or i==8 else Color(game.dance.BOOK[i-1][2])
		glass.pane(r,16.)
		draw_arc(r.position+Vector2(46,41),24.,-2.64+.29*i,1.53+.269*i,30,tint,2.8,true)
		_diamond(r.position+Vector2(46,41),6.+i*.37,tint,true)
		_text(r.position+Vector2(87,50),names[i],20,IVORY)
		_text(r.position+Vector2(227,29),"%02d"%(i+1),13,MIST)
		register_button(art,r)
	var info:=_input_hint("选好后按 F 或单击左键起招，B 换招","选好后用操作手捏合起招","选好后按 R2 起招")
	if hover.begins_with("dance"):
		var idx:=hover.trim_prefix("dance").to_int()-1
		if idx in range(7): info=game.dance.BOOK[idx][1]
		elif idx==7: info=Arts.LIST[Arts.CLEAVE][3]
	_center(Vector2(640,514),info,16,IVORY)
	_row(Rect2(222,551,185,45),"begin","返回"+game.home_region)
	_row(Rect2(879,551,186,45),"book","十种魔法")

func _book() -> void:
	_sheet(Rect2(220,123,840,513),"Sword Skills")
	for i in Arts.LIST.size():
		var id:="skill%d"%i
		var r:=Rect2(240+(i%3)*268,190+floori(i/3.)*81,257,77)
		if i==Arts.WATER: r=Rect2(508,435,257,77)
		if book_index==i:lens_rest=id
		_emblem(highlighted(r.position+Vector2(50,41),id),i,82.*(1.+.045*float(hover_levels.get(id,0.))))
		_text(r.position+Vector2(99,48),str(Arts.LIST[i][0]),21,IVORY)
		register_button(id,r)
	_row(Rect2(247,452,225,45),"techniques","剑招   /   演武")
	var preview:=hover.substr(5).to_int() if hover.begins_with("skill") else book_index
	_text(Vector2(253,543),str(Arts.LIST[preview][3]),16,TYPE)
	_row(Rect2(253,568,187,44),"back","返回")
	_row(Rect2(811,568,214,44),"equip","装备并进入")

func _hp() -> void:
	glass.pane(Rect2(22,11,405,83),21.)
	var hp:=clampf(game.trial.player_hp/100.,0,1)
	var a:=Vector2(38,42)
	_poly([a,a+Vector2(369,0),a+Vector2(358,19),a+Vector2(228,19),a+Vector2(221,29),a+Vector2(0,29)],Color("#dddeda"))
	_poly([a+Vector2(2,2),a+Vector2(365,2),a+Vector2(356,16),a+Vector2(225,16),a+Vector2(219,26),a+Vector2(2,26)],Color("#555d59"))
	var meter:=Color("#84da44") if hp>.5 else (Color("#e5b83b") if hp>.25 else Color("#d75c49"))
	# Clip the stepped silhouette at the current HP instead of scaling its terminal bevel.
	var polygon:=PackedVector2Array([Vector2(4,4),Vector2(361,4),Vector2(355,14),Vector2(224,14),Vector2(218,24),Vector2(4,24)])
	if hp>0:
		var rect:=Rect2(0,0,4+357*hp,30)
		var result:=Geometry2D.intersect_polygons(polygon,PackedVector2Array([rect.position,Vector2(rect.end.x,0),rect.end,Vector2(0,30)]))
		if not result.is_empty():
			var vertices:PackedVector2Array=result[0]
			for j in vertices.size(): vertices[j]+=a
			draw_colored_polygon(vertices,meter)
	_line(a+Vector2(5,5),a+Vector2(4+357*hp,5),Color(1,1,1,.55),1)
	draw_string_outline(small,Vector2(41,38),"Kirito",HORIZONTAL_ALIGNMENT_LEFT,-1,18,3,INK)
	_text(Vector2(41,38),"Kirito",18,Color.WHITE,small)
	_text(Vector2(276,78),"%d / 100    Lv. 1"%ceili(game.trial.player_hp),13,Color.WHITE,small)

func _sky_rite() -> void:
	var r=game.rite
	if r.releasing(): return
	var lit:bool=r.can_press()
	var ice:=Color("#99e8ff")
	var colour:=GOLD if lit else ice
	var centre:=Vector2(640,561)
	glass.pane(Rect2(489,530,302,66),31.,lit)
	glass.pane(Rect2(458,528,69,69),33.,lit)
	var key:=_input_hint("Q","捏合","R2")
	var key_at:=Vector2(492,562)
	draw_arc(key_at,25.,0.,TAU,64,Color(IVORY,.29),1.,true)
	var amount:float=1.-r.fraction() if lit else 1.-clampf((r.cue_opens-r.age)/r.DURATIONS[r.stage],0.,1.)
	draw_arc(key_at,26.,-PI*.5,-PI*.5+TAU*maxf(.002,amount),72,colour,2.5,true)
	_center(key_at+Vector2(0,7),key,19 if key.length()==1 else 15,IVORY)
	var title:String=r.TITLES[r.stage]
	_text(centre+Vector2(-101,-5),"云海归一    /    "+title,14,colour)
	var action:String=r.ACTIONS[r.stage] if lit else ("已接住" if r.buffered else "等下一阵风" if r.attempts and r.timing()>=1. else "等圆环亮起")
	_text(centre+Vector2(-101,19),action,18,IVORY)
	for i in 4:
		var u:=centre+Vector2(62+i*16,-1)
		_diamond(u,4. if r.stage!=i+1 else 6.,GOLD if i<r.confirmations else colour if r.stage==i+1 else MIST,i<=r.confirmations)
	if game.xr_active(): _center(Vector2(640,619),"魔力  %d"%r.magic_power,14,IVORY)
	else: _text_shadow(Vector2(493,622),"[  ]  魔力  %d          Esc   返回地面"%r.magic_power)

func _inside_castle() -> void:
	var home=game.keep.cabin
	var title:String=home.title(home.local_player(game))
	var status:String=home.guide(game)
	if game.status_time>0.:status=game.status
	var bar:=Rect2(422,638,436,49)
	glass.pane(bar,23.)
	_center(Vector2(506,669),title,16,GOLD)
	_line(Vector2(585,650),Vector2(585,675),Color(IVORY,.35),1.)
	_center(Vector2(715,669),status,15,IVORY)

func _play() -> void:
	if game.link.active:
		var t:float=game.link.clock
		if t<1.04:
			var frame:=Rect2(431,291,418,138)
			glass.pane(frame,37.)
			_center(Vector2(640,337),"L I N K    S T A R T",21,IVORY)
			_center(Vector2(640,373),"Kirito    ·    第一层    /    "+game.home_region,16,IVORY)
			_line(Vector2(473,397),Vector2(807,397),Color(SILVER,.57),2.)
			_line(Vector2(473,397),Vector2(473+334*smoothstep(.01,.88,t),397),Color("#b7faff"),3.)
		return
	if game.place=="meadow" and game.keep.cabin.aboard():
		_inside_castle()
		return
	if game.place=="meadow" and game.keep.cabin.active() and not game.keep.cabin.at_gate(game):
		glass.pane(Rect2(471,473,338,47),19.)
		_center(Vector2(640,502),game.keep.cabin.guide(game),16,IVORY)
		return
	if game.place=="meadow" and game.keep.engaged():
		var keep=game.keep
		var caption:String="移动城堡    环视     W S  升降镜头     滚轮  远近     E  接管     C  返回"
		if keep.pilot:
			var hint:="WASD  驾驶     空格  起降     V  跟随     E  交还"
			if game.xr_active():
				hint="副手摇杆驾驶    主扳机起降    主手 B / ○ 交还" if game.xr.platform.controller_aim() else "主手捏住引航    轻捏起降    副手捏合交还"
			elif keep.stage==keep.Flight.Stage.FLY:
				hint="WASD 驾驶    Q Z 升降    空格 降落    V 跟随    E 交还"
			caption="移动城堡   %s   %02d m      %s"%[keep.LABELS[keep.stage],roundi(keep.flight.height),hint]
		if keep.pilot:
			var guide:="G / J  抓取   F / T  停靠   B  风   L  梯   左键  星弹   右键  点头"
			if game.xr_active():
				guide="主手确认键抓取 · 握把停靠 · 摇杆右拨选钢管" if game.xr.platform.controller_aim() else "主手捏住时副手轻捏 · 低位抓取 高位停靠"
			if keep.grasp.active():
				var alt:="G  松爪   X  近景" if not keep.grasp.fixed() else "F  召回离站   X  近景"
				if game.xr_active():alt="原动作松爪 / 离站"
				guide=keep.grasp.message()+"     "+alt
			if game.status_time>0.:guide=game.status
			glass.pane(Rect2(352,589,576,42),21.)
			_center(Vector2(640,616),guide,16,IVORY)
		glass.pane(Rect2(352,642,576,43),21.)
		_center(Vector2(640,670),caption,16,IVORY)
		if not keep.pilot and game.status_time>0.:_center(Vector2(640,615),game.status,17,IVORY)
		return
	var nearby:String=game.local_prompt()
	if game.place=="coast" and game.site.controls_motion() and game.land.train.clock-game.land.last_board>4.2: nearby=""
	if game.place=="coast" and not game.site.controls_motion() and not game.xr_active():
		_text_shadow(Vector2(503,465),"K   潜入海草林       T   盛夏 / 夕照")
	if not nearby.is_empty():
		var loc:=Vector2(640,503)
		glass.pane(Rect2(loc-Vector2(149,23),Vector2(298,37)),18.)
		_center(loc,_input_hint("E    ","捏合    ","R2    ")+nearby,16,IVORY)
	if game.site and game.site.controls_motion() and not game.held:
		if game.status_time>0.: _center(Vector2(640,557),game.status,17,IVORY)
		return
	if game.rite.running():
		_sky_rite()
		return
	if game.xr_active():
		# Keep the world unobstructed: quiet play submits no HUD pixels or panel depth.
		if game.trial.active():
			_text(Vector2(45,83),"HP  %d / 100"%ceili(game.trial.player_hp),18,IVORY)
		if game.status_time>0: _center(Vector2(640,539),game.status,17,IVORY)
		if game.cleave_mode: _center(Vector2(640,126),"划线斩击",20,GOLD)
		return
	if hit_flash>0.:
		draw_rect(Rect2(-inset/fit,size/fit),Color(.72,.12,.09,hit_flash*.44))
	_hp()
	glass.pane(Rect2(495,3,290,48),20.)
	glass.pane(Rect2(1064,19,198,48),20.)
	# Compact compass follows the actual yaw.
	var heading:=fposmod(-rad_to_deg(game.player.rotation.y),360)
	for i in range(-5,6):
		var absolute:=roundi(heading/15.)*15+i*15
		var x:float=640+(absolute-heading)*1.85
		if x<519 or x>761: continue
		_line(Vector2(x,27),Vector2(x,31 if absolute%45 else 35),Color(IVORY,.76))
		if absolute%45==0:
			var names:=["N","NE","E","SE","S","SW","W","NW"]
			var letter:String=names[posmod(roundi(absolute/45.),8)]
			draw_string_outline(small,Vector2(x-5,21),letter,HORIZONTAL_ALIGNMENT_LEFT,-1,11,3,Color(INK,.7))
			_text(Vector2(x-5,21),letter,11,IVORY,small)
	_diamond(Vector2(640,38),3.3,GOLD,true)
	var view_text:="第三人称" if game.player.third_person else "第一人称"
	_text(Vector2(1088,47),_input_hint("V  "+view_text+"    TAB  手册","左手捏合   主菜单","L2 / Options   主菜单"),12,IVORY)
	if game.cleave_mode or game.time_stopped or (game.slot==Arts.TIME and game.held and game.charge>.32):
		draw_rect(Rect2(-inset/fit,size/fit),Color(.19,.14,.43,.18))
		_center(Vector2(640,103),"时 停   /   拖 划 斩 线" if game.cleave_mode else "时 间 结 界",19,GOLD,serif)
		if game.cleave_mode:
			_center(Vector2(640,130),_input_hint("按住左键划线，松开斩击  ·  右键取消","再次捏合，横划松开出斩","按住 R2 横划，松开出斩"),13,IVORY)
	if game.trial.active():
		glass.pane(Rect2(28,95,238,45),15.)
		_text(Vector2(44,110),"狂暴山猪",12,IVORY)
		_text(Vector2(170,110),"%d / 100"%ceili(game.trial.health),11,MIST)
		draw_rect(Rect2(44,118,209,5),Color("#4d5150"))
		draw_rect(Rect2(44,118,209*game.trial.health/100.,5),Color("#e68d61"))
	elif game.near_crystal():
		_center(Vector2(640,518),"菜单 → Quest   接受试炼" if game.xr_active() else "E   水晶试炼 · 讨伐狂暴山猪",15,IVORY)
	if game.trial.phase in ["won","lost"]:
		var cleared:bool=game.trial.phase=="won"
		glass.pane(Rect2(464,59,352,50),19.)
		_center(Vector2(640,91),"试炼完成   /   QUEST CLEAR" if cleared else "试炼失败   /   可返回水晶再挑战",17,GOLD)
	if game.place=="meadow" and not game.near_crystal() and game.guests.eligible(game):
		var guest:int=game.guests.nearby(game.player.eye.global_transform)
		if guest>=0:
			var prompt:String=game.guests.PROMPTS[guest]
			if guest==1 and game.guests.received: prompt="回礼"
			glass.pane(Rect2(512,495,256,32),16.)
			_center(Vector2(640,516),"E   "+game.guests.NAMES[guest]+"  ·  "+prompt,15,IVORY)
	var mid:=Vector2(640,360)
	if not game.cleave_mode:
		glass.pane(Rect2(mid-Vector2.ONE*16.,Vector2.ONE*32.),16.)
		draw_arc(mid,5.,0,TAU,16,Color(INK,.6),2.,true)
		draw_arc(mid,4.,0,TAU,16,Color(IVORY,.86),1.,true)
		draw_circle(mid,1.4,IVORY)
		if game.held:
			draw_arc(mid,12.,-PI/2,-PI/2+TAU*clampf(game.charge/1.25,.01,1.),44,Arts.tint(game.slot),2.,true)
	elif game.drawing:
		var a:Vector2=(game.line_start-inset)/fit
		var b:Vector2=(game.line_end-inset)/fit
		if a.distance_to(b)>1:
			# The transient line is a gesture trace. Both flat controls sit on glass.
			glass.pane(Rect2(a-Vector2.ONE*10.,Vector2.ONE*20.),10.)
			glass.pane(Rect2(b-Vector2.ONE*10.,Vector2.ONE*20.),10.)
			_line(a,b,Color("#efbd71"),6.)
			_line(a,b,IVORY,1.6)
			_diamond(a,4.5,GOLD)
			_diamond(b,4.5,GOLD)
	var art:int=game.slot
	var label:=str(Arts.LIST[art][0])+"   /   "+str(Arts.LIST[art][1])
	if game.single_sword: label="单手剑    /    SWORD" if game.dance.selected<0 else str(game.dance.BOOK[game.dance.selected][0])+"    /    B 换招"
	if game.xr_active() and game.xr.travel: label=_input_hint("","看向地面 · 右手捏合转移","右手指向地面 · R2 转移")
	glass.pane(Rect2(514,592,252,31),12.)
	_center(Vector2(640,613),label,16,IVORY)
	for i in (0 if game.single_sword else Arts.LIST.size()):
		var x:=640.+(i-(Arts.LIST.size()-1)*.5)*50.
		var pt:=Vector2(x,653)
		var on:=art==i
		glass.pane(Rect2(pt-Vector2(22,22),Vector2(44,47)),10.,on)
		_emblem(pt-Vector2(0,4),i,31.)
		_center(pt+Vector2(0,19),str((i+1)%10),9,IVORY,small)
	if game.slot==Arts.WATER and game.place=="meadow" and not game.single_sword and game.status_time<=0.:
		glass.pane(Rect2(477,542,326,29),14.)
		_center(Vector2(640,562),"Q    "+game.rite.hint(),14,Color("#b7efff"))
	if game.status_time>0:
		glass.pane(Rect2(480,542,320,29),12.)
		_center(Vector2(640,562),game.status,14,IVORY)
	_text_shadow(Vector2(31,681),_input_hint("WASD  移动     ⇧  冲刺     空格  跳跃","左手捏合  菜单","左摇杆  移动    右摇杆  转向    L1  格挡"))
	_text_shadow(Vector2(1032,681),_input_hint("左键  施法     ESC  菜单","右手捏合  施法","R1  切换武器    R2  施法"))

func _text_shadow(p:Vector2,t:String) -> void:
	_text(p,t,13,IVORY)

func button_at(view_pos:Vector2,slop:=0.) -> String:
	if drawn_mode!=game.mode: return ""
	var pos:=(view_pos-inset)/fit
	for i in range(buttons.size()-1,-1,-1):
		var b:=buttons[i]
		if b.rect.has_point(pos) and (not b.has("radius") or pos.distance_to(b.center)<=b.radius):
			return b.id
	if slop>0.:
		var nearby:=""
		for b in buttons:
			if b.id.begins_with("move_") or b.id in ["reset","yes","item_yes","transfer_yes"]:continue
			if not b.rect.grow(slop).has_point(pos):continue
			if b.has("radius") and pos.distance_to(b.center)>b.radius+slop:continue
			if nearby!="":return ""
			nearby=b.id
		return nearby
	return ""

func set_focus(id:String) -> void:
	hover=id
	queue_redraw()

func hover_at(view_pos:Vector2) -> void:
	last_pointer=view_pos
	set_focus(button_at(view_pos))

func focus_button(id:String) -> void:
	for b in buttons:
		if b.id==id:
			last_pointer=inset+Vector2(b.rect.get_center())*fit
			set_focus(id)
			return

func navigate(direction:Vector2) -> void:
	if buttons.is_empty() or drawn_mode!=game.mode: return
	var origin:=Vector2.ZERO
	var index:=-1
	for i in buttons.size():
		if buttons[i].id==hover: index=i
	if index<0:
		var initial:String=buttons[0].id
		for candidate in ["pic_master" if picture_panel.opened else "tab%d"%category,"spell%d"%game.slot,"skill%d"%book_index,"begin"]:
			if buttons.any(func(b):return b.id==candidate):
				initial=candidate
				break
		focus_button(initial)
		for button in buttons:
			if button.id==initial:
				origin=button.rect.get_center()
				break
	else: origin=buttons[index].rect.get_center()
	var best:=INF
	var next:=hover
	for button in buttons:
		if button.id.begins_with("move_"): continue
		var delta:Vector2=button.rect.get_center()-origin
		var along:=delta.dot(direction)
		if along<2.: continue
		var side:=absf(delta.cross(direction))
		var score:=along+side*2.8+side*side/along
		if score<best:
			best=score
			next=button.id
	focus_button(next)

func click(view_pos:Vector2) -> void:
	hover_at(view_pos)
	activate(hover,view_pos)

func activate(id:String,view_point:=Vector2(-1,-1)) -> void:
	if id=="" or drawn_mode!=game.mode or not buttons.any(func(b):return b.id==id): return
	if id.begins_with("pic_"):
		if game.mode!="pause" or category!=4 or not "picture" in game:return
		if not picture_panel.opened and id not in ["pic_master","pic_edit"]:return
		set_focus(id)
		picture_panel.activate(self,id)
		queue_redraw()
		return
	set_focus(id)
	if id.begins_with("dance"):
		game.learn(id.trim_prefix("dance").to_int()-1)
		return
	if id.begins_with("spell"):
		game.choose_spell(id.substr(5).to_int())
		return
	match hover:
		"begin":game.begin(game.mode=="title")
		"quick":game.begin()
		"arrival_room":
			if not game.xr.set_arrival_room(not game.xr.arrival_room):
				game.note("系统透视暂不可用，仍可直接进入")
		"techniques":game.open_techniques()
		"book":
			book_index=game.slot
			game.book()
		"back":
			if game.was_started: game.menu()
			else: game.mode="title"
		"items","equipment","quests","places":
			open_detail(hover)
		"companion":
			game.flight.companion(not game.flight.fire_first)
			game.sound.menu_click()
		"invite":
			game.begin()
			game.flight.invite(game)
		"world":pending_destination="arena" if game.place=="meadow" else "meadow"
		"coast":pending_destination="coast"
		"transfer_no":pending_destination=""
		"transfer_yes":confirm_transfer()
		"aux":
			if game.site: game.site.auxiliary(game)
			game.begin()
		"reef":
			game.begin()
			if game.place=="coast": game.land.toggle_dive(game)
		"station":
			if game.place=="coast": game.site.return_station(game)
			game.begin()
		"distance":game.xr.surface.next_distance(game.xr.head.global_transform)
		"mixed":pending_destination=game.xr.previous_virtual if game.place=="room" else "room"
		"choose_potion":game.use_potion()
		"choose_map":
			select_category(3)
			item_page="places"
		"strength":game.rite.adjust(1)
		"art_style":game.next_style()
		"art_layer":game.next_material()
		"hands":game.xr.set_left_handed(not game.xr.left_handed)
		"gaze":game.xr.toggle_gaze()
		"layout":
			if game.xr_active(): game.xr.set_fan_layout(not game.xr.fan_layout)
			else:
				desktop_fan=not desktop_fan
				save_lens()
		"choose_sword","choose_staff","choose_plate","choose_cloth":pending_item=hover.trim_prefix("choose_")
		"item_yes":accept_item()
		"item_no":pending_item=""
		"tour":game.open_tutorial()
		"next":advance_tour(1)
		"previous":advance_tour(-1)
		"end_tour":game.close_tutorial()
		"glass_lab":game.open_glass_lab()
		"glass_back":game.close_glass_lab()
		"glass_tint":
			glass.smoked=not glass.smoked
			save_lens()
		"grip_edge":
			handles_below=not handles_below
			save_lens()
		"thickness":
			stick_slider=not stick_slider
			if not stick_slider: save_lens()
		"reset":game.ask_reset()
		"yes":game.reset_meadow()
		"no":game.dismiss_reset()
		"sound":game.sound.muted=not game.sound.muted
		"view":game.player.set_view(not game.player.third_person)
		"travel":game.xr.arm_travel()
		"trial":
			game.begin()
			game.start_trial()
		"equip":
			game.select_slot(book_index)
			game.begin()
		_:
			if hover.begins_with("tab"):
				var confirmed:=hover
				for button in buttons:
					if button.id==confirmed:
						_rail_confirm(confirmed,button.center,view_point)
						break
				select_category(confirmed.substr(3).to_int())
			elif hover.begins_with("skill"):
				book_index=hover.substr(5).to_int()
				game.select_slot(book_index)
				game.begin()
	queue_redraw()
