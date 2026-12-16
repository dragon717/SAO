extends RefCounted
## Interactions use the same water level, terrain interpolation and reversible clock as the lake mesh.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const LIMIT:=8
var surface:ShaderMaterial
var wavefronts:=PackedVector4Array()
var next:=0
var active:=false

func _init(mat:ShaderMaterial) -> void:
	surface=mat
	wavefronts.resize(LIMIT)
	update()

func contains(p:Vector3) -> bool:
	return Geo.in_lake(p.x,p.z)

func depth(p:Vector3) -> float:
	return maxf(0.,Geo.WATER-p.y)

func disturb(p:Vector3,energy:float,width:float) -> void:
	wavefronts[next]=Vector4(p.x,p.z,0.,clampf(absf(energy)*width*1.82,.042,1.))
	next=(next+1)%LIMIT
	active=true
	update()

func advance(dt:float) -> void:
	if not active or dt<=0.:return
	active=false
	for i in LIMIT:
		var w:=wavefronts[i]
		if w.w==.0:continue
		w.z+=dt
		if w.z>=2.9:w.w=.0
		else:active=true
		wavefronts[i]=w
	update()

func update() -> void:
	surface.set_shader_parameter("fronts",wavefronts)
	surface.set_shader_parameter("disturbed",active)

func capture() -> Dictionary:
	if not active:return {}
	return {"fronts":wavefronts.duplicate(),"next":next}

func restore(data:Dictionary) -> void:
	next=data.get("next",0)
	active=data.has("fronts")
	if active:wavefronts=data.fronts.duplicate()
	else:wavefronts.fill(Vector4.ZERO)
	update()
