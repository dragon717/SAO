extends RefCounted
## Only presentation values cross the GM boundary. A trial never writes
## the active profile. A packaged build never reads a host override.
const SOURCE:="res://art/direction/cues.json"
const BOUNDS:={
	"cloud":{"fov":[35,55,43],"roll":[-290,80,-177],"caster_x":[275,610,355],
		"caster_y":[320,611,457],"sweep_ms":[600,1030,760],"hush_ms":[460,1110,977],"cloth":[45,145,100]},
	"sword":{"fov":[43,69,54],"distance":[79,127,100],"roll":[-98,98,0],"width":[64,148,100],"light":[38,156,100]}
}
var profile:Dictionary

func load_settings() -> void:
	var path:=SOURCE
	if OS.has_feature("editor") and OS.has_environment("SAO_GM_TRIAL_FILE"):
		path=OS.get_environment("SAO_GM_TRIAL_FILE")
	var raw:Variant=JSON.parse_string(FileAccess.get_file_as_string(path)) if FileAccess.file_exists(path) else {}
	var supplied:Dictionary=raw if raw is Dictionary else {}
	for k in range(1,9):
		var name_:String="cloud" if k==1 else "sword%d"%k
		var bounds:Dictionary=BOUNDS.cloud if k==1 else BOUNDS.sword
		var src:Variant=supplied.get(name_,{})
		var values:={}
		for key:String in bounds:
			var spec:Array=bounds[key]
			var v:Variant=src.get(key,spec[2]) if src is Dictionary else spec[2]
			values[key]=clampi(int(v),spec[0],spec[1]) if typeof(v) in [TYPE_FLOAT,TYPE_INT] else spec[2]
		profile[name_]=values
