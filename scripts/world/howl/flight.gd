extends RefCounted
## Adapted from HowlsCastle src/flight.ts. Motion is in seconds and metres.
enum Stage {GROUND, PREPARE, TAKEOFF, FLY, BRAKE, DESCEND, SETTLE}
var stage:=Stage.GROUND
var time:=0.
var height:=0.
var velocity:=0.
var climb:=0.
var bank:=0.
var pitch:=0.
var beat:=0.
var spread:=0.
var power:=0.
var compression:=0.
var approach:=0.
var duration:=0.

func tuck() -> float:return smoothstep(0.,3.6,height)
func airborne() -> bool:return stage not in [Stage.GROUND,Stage.PREPARE]
func enter(value:Stage):
	stage=value
	time=0.

func toggle():
	if stage==Stage.GROUND:
		power=1.
		beat=0.
		enter(Stage.PREPARE)
	elif stage==Stage.FLY:enter(Stage.BRAKE)

func step(dt:float,throttle:float,turn:float,vertical:float,boost:bool,planted:bool):
	if stage==Stage.GROUND:return
	time+=dt
	var pilot:=stage==Stage.FLY
	var ratio:=1. if pilot else smoothstep(4.,11.,height) if stage==Stage.TAKEOFF else 0.
	var speed:=throttle*(5. if throttle<0. else 17. if boost else 9.)
	velocity=lerpf(velocity,speed*ratio,1.-exp(-dt*(1.65 if ratio>0. else 4.)))
	climb=lerpf(climb,vertical*(12. if boost else 7.) if pilot else 0.,1.-exp(-dt*3.))
	bank=lerpf(bank,-turn*.24*tuck(),1.-exp(-dt*3.))
	var flare:=.1 if stage==Stage.TAKEOFF else .09 if stage==Stage.BRAKE else 0.
	pitch=lerpf(pitch,tuck()*(climb*.012-velocity*.004+flare),1.-exp(-dt*3.2))
	match stage:
		Stage.PREPARE:
			spread=smoothstep(.08,1.24,time)
			compression=.27*smoothstep(.3,.91,time)*(1.-smoothstep(.91,1.24,time))
			if time>=1.24 and planted:enter(Stage.TAKEOFF)
			return
		Stage.TAKEOFF:
			height=12.*smoothstep(0.,3.,time)
			if time>=3.:enter(Stage.FLY)
		Stage.FLY,Stage.BRAKE:
			height=clampf(height+climb*dt,4.,64.)
			if height==4. or height==64.:climb=0.
			if stage==Stage.BRAKE and time>=1.25:
				velocity=0.
				climb=0.
				approach=height
				duration=1.8+height/7.
				enter(Stage.DESCEND)
		Stage.DESCEND:
			height=approach*(1.-smoothstep(0.,duration,time))
			if time>=duration:enter(Stage.SETTLE)
		Stage.SETTLE:
			compression=.22*sin(PI*smoothstep(0.,.64,time))*(1.-smoothstep(.1,.64,time))
			spread=1.-smoothstep(.12,1.32,time)
			if time>=1.32:enter(Stage.GROUND)
	var effort:=clampf(.46+climb*.06+absf(velocity)*.012,.18,1.) if pilot else 1.
	power=lerpf(power,effort,1.-exp(-dt*3.))
	beat+=dt*TAU*(.44+power*.42)

func heave() -> float:
	return -compression+tuck()*(.12*sin(beat*.43)-.15*cos(beat-.7))
