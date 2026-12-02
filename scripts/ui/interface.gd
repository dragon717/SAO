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
var hover_levels:Dictionary={}
const GLASS_PREFS:="user://lens.cfg"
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
var slash_flash:=0.
var last_pointer:=Vector2(-1,-1)
var drawn_mode := ""
var fit:=1.
var inset:=Vector2.ZERO

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	theme=Theme.new()
	theme.default_font=UI_FONT
	cover.texture=COVER
	cover.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	cover.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_COVERED
	cover.mouse_filter=Control.MOUSE_FILTER_IGNORE
	cover.z_index=-3
	add_child(cover)
	add_child(glass)
	var prefs:=ConfigFile.new()
	if prefs.load(GLASS_PREFS)==OK:
		glass.thickness=clampf(prefs.get_value("lens","thickness",.78),0.,1.)
		desktop_fan=prefs.get_value("lens","fan",false)

func build_previews(sorcery) -> void:
	add_child(previews)
	previews.build(sorcery)

func _process(dt:float) -> void:
	if game and previews.is_inside_tree():
		previews.step(dt,game.mode in ["book","palette"] or (game.mode=="play" and not game.xr_active() and not game.single_sword))
	if detail_progress!=detail_goal:
		detail_progress=move_toward(detail_progress,detail_goal,dt/(.46 if detail_goal==1. else .30))
		if detail_progress==0. and detail_goal==0.:
			item_page=next_page
			next_page=""
			if item_page!="":
				detail_origin=next_origin
				detail_goal=1.
		queue_redraw()
	for id:String in hover_levels.keys():
		hover_levels[id]=move_toward(hover_levels[id],1. if id==hover else 0.,dt*8.)
		if hover_levels[id]<=0.: hover_levels.erase(id)
	if hover!="": hover_levels[hover]=move_toward(hover_levels.get(hover,0.),1.,dt*8.)

func group(id:String="") -> void:
	ink_alpha=1.
	inside_sheet=false
	group_offset=window_offsets.get(id,Vector2.ZERO)
	glass.offset=group_offset
	draw_set_transform(inset+group_offset*fit,0,Vector2.ONE*fit)

func handle(id:String,frame:Rect2,header:Rect2) -> void:
	group(id)
	window_frames[id]=frame
	buttons.append({"id":"move_"+id,"rect":Rect2(header.position+group_offset,header.size)})

func register_button(id:String,r:Rect2) -> void:
	buttons.append({"id":id,"rect":Rect2(r.position+group_offset,r.size)})

func highlighted(p:Vector2,id:String) -> Vector2:
	var to_focus:=(last_pointer-inset)/fit-group_offset-p
	return p+to_focus.limit_length(1.5)*float(hover_levels.get(id,0.))

func thickness_slider(r:Rect2) -> void:
	slider_rect=Rect2(r.position+group_offset,r.size)
	glass.pane(r,15.)
	_text(r.position+Vector2(14,22),"透镜厚度    %d%%"%roundi(glass.thickness*100.),15,TYPE)
	var a:=r.position+Vector2(17,39)
	var b:=a+Vector2(r.size.x-34,0)
	_line(a,b,Color(1,1,1,.65),2.)
	draw_circle(a.lerp(b,glass.thickness),5.,GOLD,true,-1,true)
	register_button("thickness",r)

func save_lens() -> void:
	var prefs:=ConfigFile.new()
	prefs.set_value("lens","thickness",glass.thickness)
	prefs.set_value("lens","fan",desktop_fan)
	prefs.save(GLASS_PREFS)

func begin_control(view_pos:Vector2) -> bool:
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
		var frame:Rect2=window_frames[key]
		window_offsets[key]=(grab_offset+p-press_position).clamp(-frame.position+Vector2(6,6),Vector2(1274,714)-frame.end)
	queue_redraw()

func end_control() -> void:
	if ui_capture=="thickness" or stick_slider: save_lens()
	ui_capture=""
	stick_slider=false

func _emblem(center:Vector2, index:int, diameter:float) -> void:
	if index<9 and game.mode in ["play","book","palette"] and previews.is_inside_tree():
		var unit:=Vector2.ONE*previews.CELL
		var source:=Rect2(Vector2(index%3,index/3)*unit,unit)
		draw_texture_rect_region(previews.get_texture(),Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),source)
		return
	var tile:=1 if index==14 else (2 if index==15 else 0)
	var cell:=Vector2.ONE*SYSTEM_MARKS.get_height()
	var source:=Rect2(Vector2(tile*cell.x,0),cell)
	draw_texture_rect_region(SYSTEM_MARKS,Rect2(center-Vector2.ONE*diameter*.5,Vector2.ONE*diameter),source)

func _text(p:Vector2,t:String,sz:int,c:Color=IVORY,font:Font=null) -> void:
	c.a*=ink_alpha
	var f:Font=font if font else sans
	var line_size:=f.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz)
	glass.text_region(Rect2(p-Vector2(0,f.get_ascent(sz)),line_size))
	if game and game.mode not in ["title","loading"]:
		draw_string_outline(f,p+Vector2(0,1),t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,2,Color(.025,.042,.05,.88))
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
	var on:=hover==id or active
	var center:=highlighted(rect.get_center(),id)
	rect.size*=1.+.033*float(hover_levels.get(id,0.))
	rect.position=center-rect.size*.5
	glass.pane(rect,15.,on,hover==id)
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
	glass.begin_layout()
	group()
	cover.visible=game.mode in ["title","loading"]
	if cover.visible:
		if game.xr_active():
			cover.position=inset+Vector2(475,105)*fit
			cover.size=Vector2(745,471)*fit
		else:
			cover.position=Vector2.ZERO
			cover.size=size
	drawn_mode=game.mode
	match game.mode:
		"title": _title()
		"pause": _menu()
		"confirm": _confirm()
		"book": _book()
		"palette": _palette()
		"tutorial": _tour()
		"glass_lab": _glass_lab()
		"loading": _loading()
		_: _play()
	var touch:=(last_pointer-inset)/fit if hover!="" else Vector2(-10000,-10000)
	glass.present(inset,fit,touch,game.place=="room" or game.mode=="play")

func _input_hint(desktop:String, hand:String, sense:String) -> String:
	if not game.xr_active(): return desktop
	return game.xr.labels(sense if game.xr.uses_sense_layout() else hand)

func _title() -> void:
	if game.xr_active(): glass.pane(Rect2(32,27,412,645),24.)
	_emblem(Vector2(76,65),8,49.)
	_text(Vector2(114,65),"S W O R D   A R T   O N L I N E",15,IVORY,small)
	_text(Vector2(116,82),"刀 剑 神 域",11,MIST)
	_line(Vector2(58,114),Vector2(421,114),Color(GOLD,.39))
	_diamond(Vector2(426,114),3,GOLD,true)
	_text(Vector2(60,218),"A I N C R A D    /    F L O O R   0 1",13,GOLD,small)
	_text(Vector2(53,307),"风见原野",73,IVORY,serif)
	_text(Vector2(60,348),"Windward Meadow",29,Color("#d1e2d8"),serif)
	_line(Vector2(61,383),Vector2(99,383),GOLD,2)
	_text(Vector2(60,418),"艾恩葛朗特第一层",17,MIST)
	_button(Rect2(60,470,270,51),"begin","进入原野",true)
	_button(Rect2(60,536,270,45),"book","剑技手册")
	_button(Rect2(60,591,148,40),"tour","操作教程")
	_button(Rect2(218,591,152,40),"glass_lab","玻璃试映")
	_text(Vector2(60,675),_input_hint("ENTER  确认","看向按钮，右手捏合确认","右手指向按钮，按 R2 或 × 确认"),12,Color(IVORY,.77),small)
	_line(Vector2(60,691),Vector2(1220,691),Color(IVORY,.27))


func _sheet(rect: Rect2, caption: String) -> void:
	handle(caption,rect,Rect2(rect.position,Vector2(rect.size.x,52)))
	inside_sheet=true
	glass.pane(rect,21.)
	_center(Vector2(rect.get_center().x,rect.position.y+38),caption,23,TYPE,small)
	var y := rect.position.y+54
	_line(Vector2(rect.position.x+15,y),Vector2(rect.end.x-15,y),SILVER)

func _row(rect: Rect2, id: String, caption: String, selected := false) -> void:
	var active := hover==id or selected
	var hit:=rect
	var strength:float=hover_levels.get(id,0.)
	var center:=highlighted(rect.get_center(),id)
	rect.size*=1.+.033*strength
	rect.position=center-rect.size*.5
	if active or not inside_sheet or id=="reset": glass.pane(rect,rect.size.y*.38,active,hover==id,id=="reset")
	_text(rect.position+Vector2(18,rect.size.y/2+6),caption,17,Color("#ffe296") if hover==id else TYPE)
	if ink_alpha>.96: register_button(id,hit)

func _round(p: Vector2, radius: float, id: String, tint: Color) -> void:
	var sr:=radius*(1.+.048*float(hover_levels.get(id,0.)))
	glass.pane(Rect2(p-Vector2.ONE*sr,Vector2.ONE*sr*2.),sr,tint==AMBER,hover==id,id=="yes" and game.mode=="confirm")
	buttons.append({"id":id,"rect":Rect2(p+group_offset-Vector2.ONE*radius,Vector2.ONE*radius*2),
		"center":p+group_offset,"radius":radius})

func _category_icon(p:Vector2,index:int,diameter:=35.) -> void:
	var width:=MENU_MARKS.get_width()/5.
	var src:=Rect2(width*index,MENU_MARKS.get_height()*.222,width,MENU_MARKS.get_height()*.57)
	var id:="tab%d"%index
	var d:=diameter*(1.+.045*float(hover_levels.get(id,0.)))
	draw_texture_rect_region(MENU_MARKS,Rect2(highlighted(p,id)-Vector2.ONE*d*.5,Vector2.ONE*d),src)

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
	_sheet(Rect2(261,192,251,331),"Self")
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
		_center(Vector2(rect.get_center().x,rect.position.y+38),title,23,TYPE,small)
		return true
	return false

func on_menu_open() -> void:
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
	rail_only=false
	category=index
	item_page=""
	next_page=""
	detail_progress=1.
	detail_goal=1.
	pending_item=""
	game.sound.menu_click()

func _menu() -> void:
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
		_sheet(Rect2(261,192,251,331),TABS[category])
		_category_icon(Vector2(386,335),category,69.)
		_line(Vector2(280,389),Vector2(493,389),SILVER)
		_center(Vector2(386,425),TAB_HELP[category],15,TYPE)
	group()
	if category in [0,3,4]:
		handle("actions",Rect2(620,169,283,355),Rect2(630,172,241,38))
		glass.pane(Rect2(697,187,97,8),4.)
	var x:=622.
	match category:
		0:
			_row(Rect2(x,285,240,42),"items","Items · 物品",item_page=="items")
			_row(Rect2(x,333,240,42),"book","Skills · 剑技")
			_row(Rect2(x,381,240,42),"equipment","Equipment · 装备",item_page=="equipment")
			if item_page in ["items","equipment"]:
				if detail_sheet(Rect2(890,239,300,243),"Items" if item_page=="items" else "Equipment"):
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
			_sheet(Rect2(x,276,281,144),"Party")
			_text(Vector2(x+25,377),"Kirito     Lv. 1      1 / 1",18,TYPE,small)
		2:
			_sheet(Rect2(x,216,388,277),"Information")
			var recent: Array=game.journal.slice(-5)
			if recent.is_empty(): _text(Vector2(x+22,321),"暂无系统消息",16,TYPE)
			for i in recent.size():
				_text(Vector2(x+22,307+32*i),recent[i],15,TYPE)
		3:
			_row(Rect2(x,281,244,42),"quests","讨伐委托",item_page=="quests")
			_row(Rect2(x,331,244,42),"places","地区转移",item_page=="places")
			if item_page=="places":
				if detail_sheet(Rect2(879,238,300,211),"Transfer"):
					_row(Rect2(895,315,268,49),"world","风见原野" if game.place=="arena" else "回廊竞技场")
			elif item_page=="quests":
				if detail_sheet(Rect2(879,238,300,239),"Quest"):
					_text(Vector2(899,334),"狂暴山猪   ·   完成 %d 次"%game.trial.rounds,16,TYPE)
					if game.near_crystal() and not game.trial.active() and not game.time_stopped:
						_row(Rect2(895,378,268,42),"trial","接受试炼")
					else:
						_text(Vector2(899,402),"讨伐中" if game.trial.active() else "靠近青色水晶接受委托",15,TYPE)
		4:
			_row(Rect2(x,223,275,40),"sound","声音    "+("关" if game.sound.muted else "开"))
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
		thickness_slider(Rect2(914,394,285,57))
		_row(Rect2(888,548,198,42),"glass_lab","透镜预览")
		if game.xr_active():
			_row(Rect2(914,273,294,40),"hands","操作手    "+("左手" if game.xr.left_handed else "右手"))
			_row(Rect2(914,323,294,40),"layout","法术栏    "+("扇形" if game.xr.fan_layout else "竖列"))
			_row(Rect2(914,465,285,40),"gaze","注视反馈    "+("开" if game.xr.gaze_enabled else "关"))
		else: _row(Rect2(914,323,294,40),"layout","法术栏    "+("扇形" if desktop_fan else "竖列"))
	if game.xr_active() and category==0 and item_page=="items":
		_center(Vector2(1036,506),"捏住物品，拉出后松手放置",15,IVORY)

	_rail()

func _rail() -> void:
	group()
	glass.join_within(Rect2(525,180,86,361),1.-rail_open)
	for i in tab_order.size():
		var id:=tab_order[i]
		var p:=Vector2(568,221+i*69)
		_round(p,29.,"tab%d"%id,AMBER if category==id else SILVER)
		_category_icon(p,id)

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
	var hints:=["右键下划或 Esc 唤出菜单。","在 Self 的 Items 中选武器，按绿勾装备。","靠近青色水晶，打开 Quest 接受讨伐。","Quest 的地区转移可往返原野和浮空竞技场。"]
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
	handle("palette",Rect2(227,30,827,632),Rect2(566,32,148,38))
	glass.pane(Rect2(591,42,98,8),4.)
	var fan:bool=game.xr.fan_layout if game.xr_active() else desktop_fan
	for i in Arts.LIST.size():
		var p:=Vector2(640,96+i*64)
		if fan:
			var angle:=lerpf(-PI*.93,-PI*.07,i/8.)
			p=Vector2(640,476)+Vector2(cos(angle),sin(angle))*338.
		var id:="spell%d"%i
		var r:=Rect2(p-Vector2(92,27),Vector2(184,54)) if not fan else Rect2(p-Vector2(34,34),Vector2(68,68))
		var scale_:=1.+.047*float(hover_levels.get(id,0.))
		p=highlighted(p,id)
		glass.pane(Rect2(p-r.size*scale_*.5,r.size*scale_),30.,game.slot==i or hover==id,hover==id)
		_emblem(p if fan else p-Vector2(52,0),i,48.*scale_)
		if not fan: _text(p+Vector2(-12,7),Arts.LIST[i][0],20,IVORY)
		register_button(id,r)
	if fan: _center(Vector2(640,454),Arts.LIST[game.slot][0],24,IVORY)
	_row(Rect2(791,596,145,45),"begin","收起")

func _loading() -> void:
	glass.pane(Rect2(415,295,450,134),21.)
	_center(Vector2(640,352),"风见原野",32,IVORY)
	_center(Vector2(640,392),game.loading_detail,18,IVORY)

func _glass_lab() -> void:
	var r:=Rect2(335,166,610,296)
	handle("lens",r,Rect2(r.position,Vector2(r.size.x,65)))
	glass.pane(r,42.)
	_text(Vector2(375,223),"A I N C R A D",14,IVORY,small)
	_text(Vector2(372,293),"厚底透镜",35,IVORY)
	_text(Vector2(375,424),"观察拱门经过边缘时的折射",16,IVORY)
	group()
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

func _book() -> void:
	_sheet(Rect2(220,123,840,474),"Sword Skills")
	for i in 9:
		var id:="skill%d"%i
		var r:=Rect2(240+(i%3)*268,190+floori(i/3.)*81,257,77)
		var chosen:=book_index==i or hover==id
		if chosen: glass.pane(r,22.,true,hover==id)
		_emblem(highlighted(r.position+Vector2(50,41),id),i,82.*(1.+.045*float(hover_levels.get(id,0.))))
		_text(r.position+Vector2(99,48),str(Arts.LIST[i][0]),21,IVORY)
		register_button(id,r)
	_text(Vector2(253,452),str(Arts.LIST[book_index][3]),16,TYPE)
	_row(Rect2(253,503,187,44),"back","返回")
	_row(Rect2(811,503,214,44),"equip","装备并进入")

func _hp() -> void:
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
	draw_rect(Rect2(267,62,129,22),Color(.18,.20,.21,.76))
	_text(Vector2(276,78),"%d / 100    Lv. 1"%ceili(game.trial.player_hp),13,Color.WHITE,small)

func _play() -> void:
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
	_poly([Vector2(1080,28),Vector2(1250,28),Vector2(1241,57),Vector2(1071,57)],Color(.045,.10,.13,.68))
	_text(Vector2(1088,47),_input_hint("V  "+view_text+"    TAB  手册","左手捏合   主菜单","L2 / Options   主菜单"),12,IVORY)
	if game.cleave_mode or game.time_stopped or (game.slot==Arts.TIME and game.held and game.charge>.32):
		draw_rect(Rect2(-inset/fit,size/fit),Color(.19,.14,.43,.18))
		_center(Vector2(640,103),"时 停   /   拖 划 斩 线" if game.cleave_mode else "时 间 结 界",19,GOLD,serif)
		if game.cleave_mode:
			_center(Vector2(640,130),_input_hint("按住左键划线，松开斩击  ·  右键取消","再次捏合，横划松开出斩","按住 R2 横划，松开出斩"),13,IVORY)
	if game.trial.active():
		draw_rect(Rect2(35,90,225,50),Color(.042,.088,.11,.78))
		_text(Vector2(44,110),"狂暴山猪",12,IVORY)
		_text(Vector2(170,110),"%d / 100"%ceili(game.trial.health),11,MIST)
		draw_rect(Rect2(44,118,209,5),Color("#4d5150"))
		draw_rect(Rect2(44,118,209*game.trial.health/100.,5),Color("#e68d61"))
	elif game.near_crystal():
		_center(Vector2(640,518),"菜单 → Quest   接受试炼" if game.xr_active() else "E   水晶试炼 · 讨伐狂暴山猪",15,IVORY)
	if game.trial.phase in ["won","lost"]:
		var cleared:bool=game.trial.phase=="won"
		draw_rect(Rect2(479,65,322,43),Color(.045,.10,.13,.82))
		_center(Vector2(640,91),"试炼完成   /   QUEST CLEAR" if cleared else "试炼失败   /   可返回水晶再挑战",17,GOLD)
	var mid:=Vector2(640,360)
	if not game.cleave_mode:
		draw_arc(mid,5.,0,TAU,16,Color(INK,.6),2.,true)
		draw_arc(mid,4.,0,TAU,16,Color(IVORY,.86),1.,true)
		draw_circle(mid,1.4,IVORY)
		if game.held:
			draw_arc(mid,12.,-PI/2,-PI/2+TAU*clampf(game.charge/1.25,.01,1.),44,Arts.tint(game.slot),2.,true)
	elif game.drawing:
		var a:Vector2=(game.line_start-inset)/fit
		var b:Vector2=(game.line_end-inset)/fit
		if a.distance_to(b)>1:
			_line(a,b,Color("#ad8ad9"),6.)
			_line(a,b,IVORY,1.6)
			_diamond(a,4.5,GOLD)
			_diamond(b,4.5,GOLD)
	if slash_flash>0:
		var a:Vector2=(game.line_start-inset)/fit
		var b:Vector2=(game.line_end-inset)/fit
		_line(a,b,Color(1,.90,.99,slash_flash/.38),3.+slash_flash*20.)
		draw_rect(Rect2(Vector2.ZERO,Vector2(1280,720)),Color(.91,.83,.99,slash_flash*.45))
	var art:int=game.slot
	var label:=str(Arts.LIST[art][0])+"   /   "+str(Arts.LIST[art][1])
	if game.single_sword: label="单手剑    /    SWORD"
	if game.xr_active() and game.xr.travel: label=_input_hint("","看向地面 · 右手捏合转移","右手指向地面 · R2 转移")
	glass.pane(Rect2(514,592,252,31),12.)
	_center(Vector2(640,613),label,16,IVORY)
	for i in (0 if game.single_sword else 9):
		var x:=640.+(i-4)*50.
		var pt:=Vector2(x,653)
		var on:=art==i
		glass.pane(Rect2(pt-Vector2(22,22),Vector2(44,47)),10.,on)
		_emblem(pt-Vector2(0,4),i,31.)
		_center(pt+Vector2(0,19),str(i+1),9,IVORY,small)
	if game.status_time>0:
		glass.pane(Rect2(480,542,320,29),12.)
		_center(Vector2(640,562),game.status,14,IVORY)
	_text_shadow(Vector2(31,681),_input_hint("WASD  移动     ⇧  冲刺     空格  跳跃","左手捏合  菜单","左摇杆  移动    右摇杆  转向    L1  格挡"))
	_text_shadow(Vector2(1032,681),_input_hint("左键  施法     ESC  菜单","右手捏合  施法","R1  切换武器    R2  施法"))

func _text_shadow(p:Vector2,t:String) -> void:
	draw_string_outline(sans,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,13,3,Color(INK,.72))
	_text(p,t,13,IVORY)

func button_at(view_pos:Vector2) -> String:
	if drawn_mode!=game.mode: return ""
	var pos:=(view_pos-inset)/fit
	for i in range(buttons.size()-1,-1,-1):
		var b:=buttons[i]
		if b.rect.has_point(pos) and (not b.has("radius") or pos.distance_to(b.center)<=b.radius):
			return b.id
	return ""

func set_focus(id:String) -> void:
	hover=id
	if hover.begins_with("skill"): book_index=hover.substr(5).to_int()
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
		for candidate in ["tab%d"%category,"spell%d"%game.slot,"skill%d"%book_index,"begin"]:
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
	activate(hover)

func activate(id:String) -> void:
	if id=="" or drawn_mode!=game.mode or not buttons.any(func(b):return b.id==id): return
	set_focus(id)
	if id.begins_with("spell"):
		game.choose_spell(id.substr(5).to_int())
		return
	match hover:
		"begin":game.begin()
		"book":
			book_index=game.slot
			game.book()
		"back":
			if game.was_started: game.menu()
			else: game.mode="title"
		"items","equipment","quests","places":
			open_detail(hover)
		"world":game.travel_to("meadow" if game.place=="arena" else "arena")
		"distance":game.xr.surface.next_distance(game.xr.head.global_transform)
		"mixed":game.travel_to(game.xr.previous_virtual if game.place=="room" else "room")
		"choose_potion":game.use_potion()
		"choose_map":
			select_category(3)
			item_page="places"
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
				select_category(hover.substr(3).to_int())
			elif hover.begins_with("skill"):
				game.select_slot(book_index)
				game.begin()
	queue_redraw()
