extends RefCounted
## Main-viewport timestamps are independent of the time spent waiting for
## presentation. Never infer GPU cost from an inter-frame interval alone.
var viewport:RID
var cpu:=PackedFloat64Array()
var gpu:=PackedFloat64Array()

func start(target:Viewport) -> void:
	viewport=target.get_viewport_rid()
	RenderingServer.viewport_set_measure_render_time(viewport,true)

func clear() -> void:
	cpu.clear()
	gpu.clear()

func sample() -> void:
	cpu.append(RenderingServer.viewport_get_measured_render_time_cpu(viewport))
	gpu.append(RenderingServer.viewport_get_measured_render_time_gpu(viewport))

func summary() -> Dictionary:
	var result:={}
	for key:String in ["cpu","gpu"]:
		var times:PackedFloat64Array=cpu if key=="cpu" else gpu
		times.sort()
		var start:=times.bsearch(0.,false)
		var n:=times.size()-start
		result[key+"_samples"]=n
		# Some drivers expose no timestamps. Preserve the absence of a
		# measurement instead of reporting instantaneous rendering.
		if n==0:continue
		result[key+"_p50_ms"]=times[start+(n>>1)]
		result[key+"_p95_ms"]=times[start+floori(n*.95)]
	return result
