extends RefCounted
## User preference, independent of region saves, world time and the renderer backend.
const FEATURES:={
	"sun":"日光与薄雾","grade":"电影色彩",
	"crystal":"水晶辉光","cloud":"云海细节",
	"surface":"摊位材质","lamps":"市集灯影",
	"sky":"摊位遮挡","bounce":"摊位反弹光"
}
const PRESETS:=["流畅","均衡","精细"]
const SLOTS:=["A","B","C"]
var enabled:=true
var options:Dictionary={}
var slots:Dictionary={}
var path:String

func _init(file:="user://picture.cfg") -> void:
	path=file
	preset(1)
	var config:=ConfigFile.new()
	if path.is_empty() or config.load(path)!=OK:return
	var master=config.get_value("current","enabled",true)
	if master is bool:enabled=master
	for key in FEATURES:
		var value=config.get_value("current",key,options[key])
		if value is bool:options[key]=value
	for slot in SLOTS:
		var values:Dictionary={}
		for key in FEATURES:
			if not config.has_section_key(slot,key):continue
			var value=config.get_value(slot,key)
			if value is bool:values[key]=value
		if values.size()==FEATURES.size():slots[slot]=values

func on(key:String) -> bool:
	return enabled and options[key]

func _defaults(index:int) -> Dictionary:
	var values:Dictionary={}
	for key in FEATURES:
		values[key]=index==2 or (index==1 and key!="cloud") or key in ["sun","grade","crystal"]
	return values

func preset(index:int) -> void:
	enabled=true
	options=_defaults(index)

func name_of_set() -> String:
	for index in PRESETS.size():
		if options==_defaults(index):return PRESETS[index]
	return "自定义"

func save() -> Error:
	if path.is_empty():return OK
	var config:=ConfigFile.new()
	config.set_value("current","enabled",enabled)
	for key in FEATURES:config.set_value("current",key,options[key])
	for slot in slots:
		for key in FEATURES:config.set_value(slot,key,slots[slot][key])
	var temp:=path+".tmp"
	var err:=config.save(temp)
	if err!=OK:return err
	return DirAccess.rename_absolute(ProjectSettings.globalize_path(temp),ProjectSettings.globalize_path(path))
