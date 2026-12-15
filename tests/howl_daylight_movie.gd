extends "res://tests/howl_movie.gd"
## Same gameplay inputs as the exterior take. Track low over the meadow,
## then climb with the wing hinge, and allow the evening sun into frame.
func rail(t:float):
	if t==0.:
		game.set_process_unhandled_input(false)
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	var up:=smoothstep(2.704,8.956,t)
	var ahead:=smoothstep(-1.21,4.759,t)
	var landing:=smoothstep(8.464,15.185,t)
	var az:=2.267+.131*ahead-2.17*up+.053*landing
	var tilt:float=-.147+.182*up+.041*landing+.193*sin(up*PI)
	var radius:=34.45-1.07*ahead+2.82*up-4.01*landing
	var target:Vector3=keep.origin+Vector3.UP*(8.819+keep.flight.height)
	var cam:Camera3D=game.vista
	cam.current=true
	cam.fov=39.612+.262*up+1.61*landing
	var q:=target+Vector3(sin(az)*cos(tilt),sin(tilt),cos(az)*cos(tilt))*radius
	q.y=maxf(q.y,game.land.height_at(q.x,q.z)+1.327)
	cam.position=q
	cam.look_at(target,Vector3.UP)
