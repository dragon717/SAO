extends Control

const Arts=preload("res://scripts/gameplay/arts.gd")
const IVORY=Color("#f4efde")
const GOLD=Color("#e9c787")
const MIST=Color("#b5d1cf")
const INK=Color("#172b32")
var game
var sans:=SystemFont.new()
var serif:=SystemFont.new()
var small:=SystemFont.new()
var buttons:Array[Dictionary]=[]
const PAPER := Color("#edf0edf4")
const SILVER := Color("#c7cbca")
const TYPE := Color("#40444a")
const AMBER := Color("#d89b37")
const TABS := ["Self", "Party", "Messages", "Quest", "System"]
const TAB_HELP := ["查看自己的武器和剑技。","查看当前队伍成员。","回看原野里发生的事。","接受讨伐，或前往回廊。","调整视角、声音和空间模式。"]
const TOUR := ["唤出菜单","选择装备","接受试炼","转移地点"]
var tab_order: Array[int]=[1,2,0,3,4]
var item_page := ""
var pending_item := ""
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
var scrim:=GradientTexture2D.new()
var drawn_mode := ""
var fit:=1.
var inset:=Vector2.ZERO

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	sans.font_names=PackedStringArray(["PingFang SC","Microsoft YaHei","Noto Sans CJK SC","Arial"])
	serif.font_names=PackedStringArray(["Songti SC","Noto Serif CJK SC","STSong","Georgia"])
	small.font_names=PackedStringArray(["Avenir Next","Trebuchet MS","Arial"])
	var gradient:=Gradient.new()
	gradient.offsets=PackedFloat32Array([0.0,.27,.54,.80,1.0])
	gradient.colors=PackedColorArray([Color(.027,.075,.09,.96),Color(.032,.083,.10,.90),Color(.04,.09,.10,.54),Color(.045,.09,.10,.08),Color(.05,.09,.10,.015)])
	scrim.gradient=gradient
	scrim.fill_from=Vector2(0,.5)
	scrim.fill_to=Vector2(1,.5)
	scrim.width=1024
	scrim.height=4

func _text(p:Vector2,t:String,sz:int,c:Color=IVORY,font:Font=null) -> void:
	draw_string(font if font else sans,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,c)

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

func _seal(p:Vector2,r:float) -> void:
	draw_arc(p,r,PI*.08,PI*.92,32,GOLD,1.4,true)
	draw_arc(p,r,PI*1.08,PI*1.92,32,GOLD,1.4,true)
	_diamond(p,r*.84,Color(GOLD,.55))
	_poly([p+Vector2(0,-r*1.13),p+Vector2(r*.12,-r*.40),p+Vector2(0,r*.44),p+Vector2(-r*.12,-r*.4)],IVORY)
	_line(p+Vector2(-r*.30,r*.14),p+Vector2(r*.30,r*.14),GOLD,2)
	_line(p+Vector2(0,r*.42),p+Vector2(0,r*.75),GOLD,2)

func _glyph(p:Vector2,id:int,s:float,color:Color) -> void:
	# Nine hand-drawn marks stay legible at the small in-game hotbar size.
	var shapes:Array
	match id:
		0: shapes=[[0,-10,2,-4,6,-6,7,1,4,7,0,9,-5,6,-7,1,-3,-4,-3,1,0,-2,0,-10]]
		1: shapes=[[-8,5,8,-5],[-8,-5,8,5],[0,-10,0,10],[-3,-7,0,-4,3,-7],[-3,7,0,4,3,7]]
		2: shapes=[[-9,-3,3,-3,7,-5,6,-8,3,-9,1,-7],[-7,1,7,1,9,3,8,6,5,7],[-9,5,-1,5,2,7,0,9]]
		3: shapes=[[-7,8,5,-6],[-4,5,-7,0,-5,-5,0,-7,8,-8,6,-1,2,4,-4,5]]
		4: shapes=[[0,-10,2,-4,7,-7,5,-2,10,0,4,2,6,7,1,4,-1,10,-3,4,-8,6,-5,0,-10,-2,-4,-3,0,-10]]
		5: shapes=[[-8,4,-9,0,-7,-5,-2,-8,4,-7,8,-3,8,2,4,6,-1,7,-5,4,-5,0,-2,-3,2,-3,4,0,2,2,0,2]]
		6: shapes=[[-9,-7,0,-9,8,-7,7,-4,0,-3,-6,-4],[-6,-1,1,0,7,-2],[5,2,-2,4,-4,3],[-2,6,3,5,0,9]]
		7: shapes=[[-6,-8,6,-8,5,-5,1,0,5,5,6,8,-6,8,-5,5,-1,0,-5,-5,-6,-8]]
		_: shapes=[[-8,8,-4,0,6,-8,9,-9,8,-5,-1,4,-8,8],[-7,0,0,7],[-7,7,-10,10]]
	for raw: Array in shapes:
		var path:=PackedVector2Array()
		for i in range(0,raw.size(),2):
			path.append(p+Vector2(raw[i],raw[i+1])*s)
		draw_polyline(path,color,maxf(1.2,1.35*s),true)

func _button(rect:Rect2,id:String,title:String,active:=false) -> void:
	var on:=hover==id or active
	draw_rect(rect,Color("#e7c78a") if on else Color("#253e45"))
	draw_rect(rect,Color("#fff1c9") if on else Color("#78908c"),false,1)
	var fg:=INK if on else IVORY
	_diamond(rect.position+Vector2(22,rect.size.y*.5),4.1,fg,true)
	_text(rect.position+Vector2(42,rect.size.y*.5+6),title,18,fg)
	_text(rect.end-Vector2(30,rect.size.y*.5-5),"›",23,fg,small)
	buttons.append({"rect":rect,"id":id})

func _draw() -> void:
	if game==null:
		return
	fit=minf(size.x/1280.,size.y/720.)
	inset=(size-Vector2(1280,720)*fit)*.5
	draw_set_transform(inset,0,Vector2.ONE*fit)
	buttons.clear()
	drawn_mode=game.mode
	match game.mode:
		"title": _title()
		"pause": _menu()
		"confirm": _confirm()
		"book": _book()
		"tutorial": _tour()
		_: _play()

func _title() -> void:
	draw_texture_rect(scrim,Rect2(-inset/fit,size/fit),false)
	_seal(Vector2(77,67),20)
	_text(Vector2(114,65),"S W O R D   A R T   O N L I N E",15,IVORY,small)
	_text(Vector2(116,82),"刀 剑 神 域",11,MIST)
	_line(Vector2(58,114),Vector2(421,114),Color(GOLD,.39))
	_diamond(Vector2(426,114),3,GOLD,true)
	_text(Vector2(60,218),"A I N C R A D    /    F L O O R   0 1",13,GOLD,small)
	_text(Vector2(53,307),"风见原野",73,IVORY,serif)
	_text(Vector2(60,348),"Windward Meadow",29,Color("#d1e2d8"),serif)
	_line(Vector2(61,383),Vector2(99,383),GOLD,2)
	_text(Vector2(60,418),"艾恩葛朗特第一层    ·    元素与剑技沙盒",16,MIST)
	_button(Rect2(60,470,270,51),"begin","进入原野",true)
	_button(Rect2(60,536,270,45),"book","剑技手册")
	_button(Rect2(60,591,270,40),"tour","操作教程")
	_text(Vector2(60,675),"看向按钮，右手捏合确认" if game.xr_active() else "ENTER  确认",12,Color(IVORY,.77),small)
	_line(Vector2(60,691),Vector2(1220,691),Color(IVORY,.27))
	_text(Vector2(1089,675),"A I N C R A D    /    0 1",11,IVORY,small)

func _sheet(rect: Rect2, caption: String) -> void:
	draw_rect(Rect2(rect.position+Vector2(3,5),rect.size), Color(0.07,0.10,0.12,0.27))
	draw_rect(rect, PAPER)
	draw_rect(rect.grow(-4), Color("#aeb4b5"), false, 1)
	_center(Vector2(rect.get_center().x,rect.position.y+38),caption,23,TYPE,small)
	var y := rect.position.y+54
	_line(Vector2(rect.position.x+15,y),Vector2(rect.end.x-15,y),SILVER)

func _row(rect: Rect2, id: String, caption: String, selected := false) -> void:
	var active := hover==id or selected
	draw_rect(rect, AMBER if active else Color("#dce0df"))
	draw_rect(rect, Color("#b5bbba"), false, 1)
	_diamond(rect.position+Vector2(21,rect.size.y/2),4,Color.WHITE if active else TYPE,true)
	_text(rect.position+Vector2(39,rect.size.y/2+6),caption,17,Color.WHITE if active else TYPE)
	buttons.append({"id":id,"rect":rect})

func _round(p: Vector2, radius: float, id: String, tint: Color) -> void:
	draw_circle(p+Vector2(1,3),radius+2,Color(0.12,0.13,0.14,0.27),true,-1,true)
	draw_circle(p,radius+1,Color("#e6e9e8"),true,-1,true)
	draw_circle(p,radius-3,tint.lightened(.15) if hover==id else tint,true,-1,true)
	draw_arc(p,radius-7,0,TAU,48,Color.WHITE,1,true)
	buttons.append({"id":id,"rect":Rect2(p-Vector2.ONE*radius,Vector2.ONE*radius*2),
		"center":p,"radius":radius})

func _category_icon(p: Vector2, index: int, fg: Color) -> void:
	match index:
		0,1:
			if index==1:
				draw_circle(p+Vector2(7,-5),4,fg)
				draw_arc(p+Vector2(7,6),5,PI,TAU,16,fg,3,true)
			var q:=p+Vector2(-4 if index==1 else 0,0)
			draw_circle(q+Vector2(0,-6),5,fg,true,-1,true)
			draw_arc(q+Vector2(0,8),8,PI,TAU,24,fg,4,true)
		2:
			var box:=Rect2(p-Vector2(10,7),Vector2(20,14))
			draw_rect(box,fg,false,2)
			draw_polyline(PackedVector2Array([box.position,p+Vector2(0,2),Vector2(box.end.x,box.position.y)]),fg,2,true)
		3:
			draw_arc(p-Vector2(0,3),7,0,TAU,24,fg,2,true)
			_poly([p+Vector2(-6,0),p+Vector2(6,0),p+Vector2(0,11)],fg)
		4:
			draw_arc(p,7,0,TAU,32,fg,3,true)
			for j in 8:
				var d:=Vector2.RIGHT.rotated(j*TAU/8)
				_line(p+d*7,p+d*11,fg,3)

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

func on_menu_open() -> void:
	item_page=""
	pending_item=""
	if menu_tween: menu_tween.kill()
	modulate.a=.3
	menu_tween=create_tween()
	menu_tween.tween_property(self,"modulate:a",1.,.15)

func select_category(index: int) -> void:
	var other:=tab_order.find(index)
	if other>=0:
		tab_order[other]=category
		tab_order[2]=index
	category=index
	item_page=""
	pending_item=""
	game.sound.menu_click()

func _menu() -> void:
	if category==0:
		_profile()
	else:
		_sheet(Rect2(261,192,251,331),TABS[category])
		_category_icon(Vector2(386,335),category,TYPE)
		_line(Vector2(280,389),Vector2(493,389),SILVER)
		_center(Vector2(386,425),TAB_HELP[category],15,TYPE)
	for i in tab_order.size():
		var id:=tab_order[i]
		var p:=Vector2(568,221+i*69)
		_round(p,27,"tab%d"%id,AMBER if category==id else Color("#99a1a3"))
		_category_icon(p,id,Color.WHITE)
	var x:=622.
	match category:
		0:
			_row(Rect2(x,285,240,42),"items","Items · 物品",item_page=="items")
			_row(Rect2(x,333,240,42),"book","Skills · 剑技")
			_row(Rect2(x,381,240,42),"equipment","Equipment · 装备",item_page=="equipment")
			if item_page in ["items","equipment"]:
				_sheet(Rect2(890,239,300,243),"Items" if item_page=="items" else "Equipment")
				if item_page=="items":
					_row(Rect2(906,311,268,45),"choose_sword","单手剑",game.single_sword)
					_row(Rect2(906,365,268,45),"choose_staff","元素杖",not game.single_sword)
				else:
					var plated:bool=game.player.avatar.rig.armor.visible
					_row(Rect2(906,311,268,45),"choose_plate","回廊钢甲",plated)
					_row(Rect2(906,365,268,45),"choose_cloth","原野轻装",not plated)
				_text(Vector2(914,454),"Kirito   ·   Lv. 1",14,TYPE,small)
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
				_sheet(Rect2(879,238,300,211),"Transfer")
				_row(Rect2(895,315,268,49),"world","风见原野" if game.place=="arena" else "回廊竞技场")
			elif item_page=="quests":
				_sheet(Rect2(879,238,300,239),"Quest")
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
			else:
				_row(Rect2(x,273,275,40),"view","视角    "+("肩后" if game.player.third_person else "第一人称"))
			_row(Rect2(x,323,275,40),"reset","复原当前区域")
			_row(Rect2(x,373,275,40),"tour","操作教程")
	_row(Rect2(623,548,238,42),"begin","继续探索")
	if not pending_item.is_empty():
		buttons.clear()
		_dialog("装备"+str({"sword":"单手剑","staff":"元素杖","plate":"回廊钢甲","cloth":"原野轻装"}.get(pending_item))+"？","item_yes","item_no")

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
	if game.xr_active(): hints[0]="左手快捷键或向下划唤出菜单，向左划收起。"
	_sheet(Rect2(349,188,582,339),"Operation Guide")
	_text(Vector2(390,297),"%02d / %02d"%[tour_step+1,TOUR.size()],14,TYPE,small)
	_text(Vector2(390,350),TOUR[tour_step],25,TYPE)
	_text(Vector2(390,393),hints[tour_step],16,TYPE)
	if tour_step>0: _row(Rect2(385,445,146,41),"previous","上一步")
	_row(Rect2(540,445,138,41),"end_tour","关闭")
	_row(Rect2(690,445,194,41),"next","完成" if tour_step==3 else "下一步")

func _confirm() -> void:
	_dialog("将当前区域和试炼恢复到开局？","yes","no")

func _dialog(message:String,accept_id:String,cancel_id:String) -> void:
	draw_rect(Rect2(-inset/fit,size/fit),Color(.07,.09,.10,.28))
	_sheet(Rect2(425,238,430,242),"Message")
	_center(Vector2(640,343),message,20,TYPE)
	for i in 2:
		var p:=Vector2(575+i*130,411)
		_round(p,26,accept_id if i==0 else cancel_id,Color("#419359") if i==0 else Color("#bd5359"))
		if i==0:
			draw_polyline(PackedVector2Array([p+Vector2(-9,0),p+Vector2(-2,7),p+Vector2(10,-8)]),Color.WHITE,3,true)
		else:
			_line(p-Vector2(7,7),p+Vector2(7,7),Color.WHITE,3)
			_line(p+Vector2(-7,7),p+Vector2(7,-7),Color.WHITE,3)

func _book() -> void:
	draw_rect(Rect2(-inset/fit,size/fit),Color(.07,.09,.10,.26))
	_sheet(Rect2(220,123,840,474),"Sword Skills")
	for i in 9:
		_row(Rect2(244+(i%3)*268,207+floori(i/3.)*69,252,51),"skill%d"%i,
			"%d    %s"%[i+1,Arts.LIST[i][0]],i==book_index)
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
	_text(Vector2(1088,47),"左手捏合   主菜单" if game.xr_active() else "V  "+view_text+"    TAB  手册",12,IVORY)
	if game.cleave_mode or game.time_stopped or (game.slot==Arts.TIME and game.held and game.charge>.32):
		draw_rect(Rect2(-inset/fit,size/fit),Color(.19,.14,.43,.18))
		_center(Vector2(640,103),"时 停   /   拖 划 斩 线" if game.cleave_mode else "时 间 结 界",19,GOLD,serif)
		if game.cleave_mode:
			_center(Vector2(640,130),"再次捏合，横划松开出斩" if game.xr_active() else "按住左键划线，松开斩击  ·  右键取消",13,IVORY)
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
	if game.xr_active() and game.xr.travel: label="看向地面 · 右手捏合转移"
	draw_rect(Rect2(514,592,252,31),Color(.045,.10,.13,.71))
	_center(Vector2(640,613),label,16,IVORY)
	for i in (0 if game.single_sword else 9):
		var x:=640.+(i-4)*50.
		var pt:=Vector2(x,653)
		var on:=art==i
		_poly([pt+Vector2(-20,-20),pt+Vector2(15,-20),pt+Vector2(21,-14),pt+Vector2(21,17),pt+Vector2(16,22),pt+Vector2(-20,22)],Color("#354a4e") if on else Color(.055,.11,.14,.78))
		if on:
			draw_rect(Rect2(pt-Vector2(22,22),Vector2(45,46)),Arts.tint(art),false,1.6)
			_diamond(pt+Vector2(0,-27),3.5,Arts.tint(art),true)
		_glyph(pt-Vector2(0,2),i,1.10,Arts.tint(i))
		_center(pt+Vector2(0,19),str(i+1),9,IVORY,small)
	if game.status_time>0:
		draw_rect(Rect2(480,542,320,29),Color(.055,.10,.12,.68))
		_center(Vector2(640,562),game.status,14,IVORY)
	_text_shadow(Vector2(31,681),"左手捏合  菜单" if game.xr_active() else "WASD  移动     ⇧  冲刺     空格  跳跃")
	_text_shadow(Vector2(1032,681),"右手捏合  施法" if game.xr_active() else "左键  施法     ESC  菜单")

func _text_shadow(p:Vector2,t:String) -> void:
	draw_string_outline(sans,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,13,3,Color(INK,.72))
	_text(p,t,13,IVORY)

func hover_at(view_pos:Vector2) -> void:
	last_pointer=view_pos
	var pos:=(view_pos-inset)/fit
	hover=""
	if drawn_mode!=game.mode: return
	for b in buttons:
		if b.rect.has_point(pos) and (not b.has("radius") or pos.distance_to(b.center)<=b.radius):
			hover=b.id
			if hover.begins_with("skill"):
				book_index=hover.substr(5).to_int()
	queue_redraw()

func click(view_pos:Vector2) -> void:
	hover_at(view_pos)
	match hover:
		"begin":game.begin()
		"book":
			book_index=game.slot
			game.book()
		"back":
			if game.was_started: game.menu()
			else: game.mode="title"
		"items","equipment","quests","places":
			item_page=hover
			game.sound.menu_click()
		"world":game.travel_to("meadow" if game.place=="arena" else "arena")
		"mixed":game.travel_to(game.xr.previous_virtual if game.place=="room" else "room")
		"choose_sword","choose_staff","choose_plate","choose_cloth":pending_item=hover.trim_prefix("choose_")
		"item_yes":accept_item()
		"item_no":pending_item=""
		"tour":game.open_tutorial()
		"next":advance_tour(1)
		"previous":advance_tour(-1)
		"end_tour":game.close_tutorial()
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
