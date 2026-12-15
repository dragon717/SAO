extends "res://tests/howl_clockwork_movie.gd"
## One continuous 15 s flight with live input and a close view of the feet.
const Flight=preload("res://scripts/world/howl/flight.gd")

func rail(t:float):
	var axes:=Basis(UP,k.yaw)
	var h:float=k.flight.height
	var base:Vector3=k.origin+UP*h
	var eye:Vector3
	var aim:Vector3
	if t<6.85:
		var u:=smoothstep(-1.,7.45,t)
		var r:=lerpf(33.6,31.2,u)
		var angle:=lerpf(.756,.465,u)
		eye=Vector3(r*sin(angle),6.42-.46*h,-r*cos(angle))
		aim=Vector3(.63,8.60-1.16*u,0.)
		film.fov=40.8
	elif t<13.28:
		var u:=smoothstep(6.38,14.25,t)
		var angle:=lerpf(.469,.551,u)
		var r:=lerpf(22.1,16.16,u)
		eye=Vector3(r*sin(angle),3.05-.431*h,-r*cos(angle))
		aim=Vector3(.05,1.16+.98*u,0.)
		film.fov=lerpf(25.3,38.2,u)
	else:
		var u:=smoothstep(12.,16.,t)
		eye=Vector3(15.35+u*3.18,6.83+u*1.85,-25.15-2.68*u)
		aim=Vector3(.1,8.81,0.)
		film.fov=42.
	film.current=true
	film.position=base+axes*eye
	film.look_at(base+axes*aim,UP)

func itinerary():
	var phases:=[]
	var suspended:=0
	var gathered:=0
	var bones:Skeleton3D=k.hull.legs
	for n in 900:
		wake()
		match n:
			0,184,857:button(true)
			52,322:button(false)
			54,506:tap(KEY_SPACE)
		game._physics_process(DT)
		rail(n*DT)
		if not k.stage in phases:phases.append(k.stage)
		var shortest:=INF
		var longest:=0.
		for i in 4:
			var hip:=bones.get_bone_pose_position(1+3*i)
			var ankle:=bones.get_bone_pose_position(3+3*i)
			var drop:float=(k.hull.global_basis*(hip-ankle)).y/k.hull.joints[i].reach
			shortest=minf(shortest,drop)
			longest=maxf(longest,drop)
		if k.stage==Flight.Stage.FLY and shortest>.98:suspended+=1
		if k.stage==Flight.Stage.DESCEND and k.flight.height>Flight.CLEAR_HEIGHT and longest<.75:gathered+=1
		if n%60==0:print("FLIGHT ",n," stage ",k.stage," height ",k.flight.height," reach ",shortest," to ",longest)
		await draw()
	ensure(k.pilot and phases.size()==7 and k.stage==Flight.Stage.GROUND and highest>=11.99,"Lift off, fly and settle")
	ensure(suspended>=60 and gathered>=20,"Free suspension followed by gradual flexion before landing")
	ensure(k.landing_contacts==4 and k.contacts>7,"Four contacts and return to walk")
