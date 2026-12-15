extends SceneTree
## Compare the production CPU sheets with/without the local distilled NeDO
## pass. Measure the solver only, after warm-up, on the same cloth topology.
const Cloth=preload("res://scripts/world/howl/sheets.gd")
const DT=Cloth.FRAME
const GRAVITY=Vector3(0.,-9.81,0.)
const FAR=Vector3(100.,100.,100.)
const REPS=4
var failures:=0

func _initialize():call_deferred("run")
func trial(sheet,passes:int,learned:bool) -> Array:
	sheet.iterations=passes
	sheet.use_nedo=learned
	sheet.reset()
	var samples:=PackedFloat64Array()
	var peak:=0.
	var drift:=0.
	var squared:=0.
	var n:=0
	var late:=.0
	var sway:=0.
	for i in 456:
		var t:=i*DT
		var gust:=smoothstep(.491,1.624,t)*(1.-smoothstep(4.518,5.239,t))
		var air:=Vector3(7.71*sin(t*1.782),1.208*sin(4.3*t),6.34*cos(.652*t))*gust
		var start:=Time.get_ticks_usec()
		sheet.update(air,GRAVITY,FAR,DT,null)
		if i>=24:samples.append(Time.get_ticks_usec()-start)
		for j in sheet.base.size():
			if sheet.inverse[j]==0.:drift=maxf(drift,sheet.p[j].distance_to(sheet.base[j]))
			if not sheet.p[j].is_finite():failures+=1
		if i>=24:
			for j in sheet.rest.size():
				# Warp and weft only. Longer bending ties are meant to flex.
				if sheet.elasticity[j]<.91:continue
				var a:Vector3=sheet.p[sheet.first[j]]
				var b:Vector3=sheet.p[sheet.last[j]]
				var strain:=absf(a.distance_to(b)/sheet.rest[j]-1.)
				peak=maxf(peak,strain)
				squared+=strain*strain
				n+=1
			sway=maxf(sway,sheet.p[59].distance_to(sheet.base[59]))
			if i>=408:late=maxf(late,sheet.p[59].distance_to(sheet.previous[59])/DT)
	if drift>.000001 or learned and sheet.accelerator.applied==0:failures+=1
	samples.sort()
	return [samples[samples.size()/2],samples[int(.95*samples.size())],sqrt(squared/n)*100.,peak*100.,drift,sway,late]

func run():
	var cabin=load("res://art/world/howl/cabin.scn").instantiate()
	root.add_child(cabin)
	var jobs:=[[3,false],[3,true],[4,false],[2,true],[5,false]]
	for label:String in ["MoveWash1","MoveHandTowel","MoveRunner"]:
		var cloth=Cloth.Sheet.new()
		cloth.initialize(cabin.get_node(label),Cloth.Type.WASH if "Wash" in label else Cloth.Type.TOWEL,0)
		print("CLOTH ",label," vertices ",cloth.base.size()," edges ",cloth.first.size())
		var all:={}
		for repeat in REPS:
			for j in jobs.size():
				var idx:=(j+repeat)%jobs.size()
				var job:Array=jobs[idx]
				if not all.has(idx):all[idx]=[]
				all[idx].append(trial(cloth,job[0],job[1]))
		for idx in jobs.size():
			var med:=PackedFloat64Array()
			var tail:=PackedFloat64Array()
			for row in all[idx]:
				med.append(row[0])
				tail.append(row[1])
			med.sort()
			tail.sort()
			var r:Array=all[idx][0]
			print("%s p=%d nedo=%d median_us=%.1f p95_us=%.1f rms_pct=%.4f peak_pct=%.4f drift_m=%.6f displacement_m=%.4f residual_mps=%.5f"%[label,jobs[idx][0],int(jobs[idx][1]),.5*(med[1]+med[2]),.5*(tail[1]+tail[2]),r[2],r[3],r[4],r[5],r[6]])
	cabin.free()
	print("cloth benchmark errors=",failures)
	quit(1 if failures else 0)
