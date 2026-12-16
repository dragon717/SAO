extends RefCounted
## Draw into the same glass, hit map and focus graph as the spatial System menu.
var opened:=false
var slot:="A"
var confirming:=false
var message:=""

func close(hud) -> void:
	opened=false
	confirming=false
	message=""
	hud.end_control()
	hud.set_focus("pic_edit")

func _tab(ui,rect:Rect2,id:String,caption:String,active:=false) -> void:
	ui.register_button(id,rect)
	ui.glass.pane(rect,13.,active,ui.hover==id)
	ui._center(rect.get_center()+Vector2(0,6),caption,18,ui.GOLD if active else ui.TYPE)

func toggle(ui,rect:Rect2,id:String,caption:String,value:bool) -> void:
	ui.register_button(id,rect)
	var center:=Vector2(rect.end.x-34,rect.get_center().y)
	ui._text(Vector2(rect.position.x+9,center.y+6),caption,18,ui.GOLD if ui.hover==id else ui.TYPE)
	ui.glass.toggle(id,center,value,ui.hover==id)

func system(ui) -> void:
	var p=ui.game.picture
	toggle(ui,Rect2(271,255,231,48),"pic_master","影视渲染",p.enabled)
	_tab(ui,Rect2(274,311,225,44),"pic_edit","画面方案　"+p.name_of_set()+"  ›")

func draw(ui) -> void:
	var game=ui.game
	var p=game.picture
	var rect:=Rect2(748,36,484,646)
	ui.handle("picture",rect)
	ui.glass.pane(rect,28.)
	ui._text(Vector2(780,100),"画面方案",26,ui.TYPE)
	toggle(ui,Rect2(1004,64,197,48),"pic_master","影视渲染",p.enabled)
	var hint:="已关闭 · 调整任一项可重新开启"
	if p.enabled:
		hint="实时预览  /  "+p.name_of_set()+"    ·    "+("Mobile" if game.aincrad.mobile else "Forward+")
		if game.place!="meadow" or game.keep.cabin.aboard():hint="回到第一层室外后生效"
		elif game.paint_style!=2:hint="日光与调色适用于写实淡彩画风"
	ui._text(Vector2(780,137),hint,16,ui.MIST)
	var current:String=p.name_of_set()
	for i in p.PRESETS.size():
		_tab(ui,Rect2(778+i*145,156,134,44),"pic_mode_"+str(i),p.PRESETS[i],current==p.PRESETS[i])
	for i in p.FEATURES.size():
		var key:String=p.FEATURES.keys()[i]
		var cell:=Rect2(772+(i%2)*220,214+floori(i*.5)*53,210,49)
		if not p.enabled:ui.ink_alpha=.58
		toggle(ui,cell,"pic_fx_"+key,p.FEATURES[key],p.options[key])
		ui.ink_alpha=1.
		ui._line(cell.position+Vector2(7,50),cell.end+Vector2(-10,1),Color(ui.SILVER,.4))
	ui._text(Vector2(780,460),"我的方案",19,ui.TYPE)
	if message!="":ui._text(Vector2(911,460),message,16,ui.GOLD)
	for i in p.SLOTS.size():
		var label:String=p.SLOTS[i]
		var state:="已存" if p.slots.has(label) else "空"
		_tab(ui,Rect2(778+i*145,477,134,42),"pic_slot_"+label,label+"   ·   "+state,slot==label)
	if confirming:
		_tab(ui,Rect2(778,534,204,43),"pic_cancel","取消")
		_tab(ui,Rect2(995,534,207,43),"pic_replace","确认覆盖 "+slot,true)
	else:
		_tab(ui,Rect2(778,534,204,43),"pic_save","保存到 "+slot)
		_tab(ui,Rect2(995,534,207,43),"pic_load","载入 "+slot)
	_tab(ui,Rect2(778,597,204,43),"pic_back","返回设置")
	_tab(ui,Rect2(995,597,207,43),"begin","继续探索",true)
	ui.group()

func activate(ui,id:String) -> void:
	var game=ui.game
	var p=game.picture
	var replace:=confirming and id=="pic_replace"
	confirming=false
	message=""
	game.sound.menu_click()
	if id=="pic_edit":
		opened=true
		ui.end_control()
		ui.set_focus("pic_master")
		return
	if id=="pic_back":
		close(ui)
		return
	if id=="pic_cancel":return
	if id.begins_with("pic_slot_"):
		slot=id.trim_prefix("pic_slot_")
		return
	if id=="pic_master":
		p.enabled=not p.enabled
	elif id.begins_with("pic_mode_"):
		p.preset(id.trim_prefix("pic_mode_").to_int())
	elif id.begins_with("pic_fx_"):
		var feature:=id.trim_prefix("pic_fx_")
		p.options[feature]=not p.options[feature]
		p.enabled=true
	elif id=="pic_load":
		if not p.slots.has(slot):
			message=slot+" 还没有保存方案"
			return
		p.options=p.slots[slot].duplicate()
		p.enabled=true
		message="已载入 "+slot
	elif id=="pic_save" or replace:
		if p.slots.has(slot) and not replace:
			confirming=true
			message="覆盖方案 "+slot+"？"
			ui.set_focus("pic_cancel")
			return
		var previous=p.slots.get(slot)
		p.slots[slot]=p.options.duplicate()
		if p.save()!=OK:
			if previous==null:p.slots.erase(slot)
			else:p.slots[slot]=previous
			message="写入失败，未保存"
			return
		message="已保存到 "+slot
		ui.set_focus("pic_save")
		return
	else:return
	game.apply_picture()
	if p.save()!=OK:
		message="本次生效，写入失败"
		game.note(message)
