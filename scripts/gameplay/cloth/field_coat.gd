extends RefCounted
## The upper edge of each authored panel stays on Hips. Only the folded cloth
## below it is dynamic. Both eyes sample the same field once per physics step.
const COLS:=9
const ROWS:=8
const PANEL:=COLS*ROWS
const COUNT:=2*PANEL
const DT:=1./60.
const Model=preload("res://scripts/gameplay/cloth/cloth_neural.gd")
var optimizer:=Model.new()
var skeleton:Skeleton3D
var coat:MeshInstance3D
var material:=ShaderMaterial.new()
var texture:ImageTexture
var image:=Image.create_empty(COLS*2,ROWS*2,false,Image.FORMAT_RGBAH)
var rest:=PackedVector3Array()
var points:=PackedVector3Array()
var prev:=PackedVector3Array()
var targets:=PackedVector3Array()
var outside:=PackedVector3Array()
var mobile:=PackedFloat32Array()
var links:=PackedInt32Array()
var length:=PackedFloat32Array()
var stiffness:=PackedFloat32Array()
var bones:=PackedInt32Array()
var capsules:=PackedVector3Array()
var waist:=0
var inverse_bind:Transform3D
var use_learned:=true
var accumulator:=0.
var first:=true
var origin:=Transform3D.IDENTITY
var velocity:=Vector3.ZERO
var angular:=Vector3.ZERO
var fly:=Vector2.ZERO
var fly_speed:=Vector2.ZERO
var steps:=0
var peak_stretch:=0.
var lift:=0.
var step_us:=0
var contact_corrections:=0
var dynamic_pose:=false
var follow_through:=0.
var last_work:=0.

func setup(skel:Skeleton3D) -> void:
	skeleton=skel
	coat=skeleton.get_node("Mantle")
	waist=skeleton.find_bone("Hips")
	inverse_bind=skeleton.get_bone_global_rest(waist).affine_inverse()
	for side in ["Left","Right"]:
		for joint in ["UpperLeg","LowerLeg","Foot"]:
			bones.append(skel.find_bone(side+joint))
	capsules.resize(6)
	rest.resize(COUNT)
	mobile.resize(COUNT)
	outside.resize(COUNT)
	targets.resize(COUNT)
	var data:=coat.mesh.surface_get_arrays(0)
	var pos:PackedVector3Array=data[Mesh.ARRAY_VERTEX]
	var uv:PackedVector2Array=data[Mesh.ARRAY_TEX_UV]
	# Pull the relaxation lattice from the actual imported cutting pattern.
	# This also works after adjusting panels by hand in the Blender file.
	var best:=PackedFloat32Array()
	best.resize(COUNT)
	best.fill(INF)
	for i in pos.size():
		var side:int=int(uv[i].x>=.5)
		var x:=clampf((uv[i].x-.025-.5*side)/.45,.0,1.)*(COLS-1)
		var y:=clampf(uv[i].y,.0,1.)*(ROWS-1)
		var j:=PANEL*side+roundi(x)+COLS*roundi(y)
		var distance:=absf(x-roundf(x))+absf(y-roundf(y))
		if distance<best[j]:
			best[j]=distance
			rest[j]=pos[i]
	for h in 2:
		for r in ROWS:
			for c in COLS:
				var j:=h*PANEL+r*COLS+c
				assert(best[j]<.07,"The hem chart has a missing anchor")
				mobile[j]=float(r>0)
				outside[j]=Vector3(rest[j].x,0.,rest[j].z+.027).normalized()
				if c>0: _link(j,j-1,.863)
				if r>0: _link(j,j-COLS,.977)
				if r and c:
					_link(j,j-COLS-1,.49)
					_link(j-1,j-COLS,.49)
				if c>1: _link(j,j-2,.244)
				if r>1: _link(j,j-2*COLS,.294)
	# Towards the nape of the split, the panels are one seam. The lower
	# rows are free to separate during a turn.
	for r in range(1,4):
		var i:=(r+1)*COLS-1
		_link(i,i+PANEL,.974)
	material.shader=preload("res://shaders/coat_fall.gdshader")
	var stock:=coat.get_active_material(0) as StandardMaterial3D
	if stock: material.set_shader_parameter("dye",stock.albedo_color)
	coat.material_override=material
	coat.extra_cull_margin=.86
	reset()

func _link(a:int,b:int,strength:float) -> void:
	links.append(a)
	links.append(b)
	length.append(rest[a].distance_to(rest[b]))
	stiffness.append(strength)

func reset() -> void:
	first=true
	accumulator=0.
	velocity=Vector3.ZERO
	angular=Vector3.ZERO
	fly=Vector2.ZERO
	fly_speed=Vector2.ZERO
	steps=0
	last_work=0.
	peak_stretch=0.
	contact_corrections=0
	follow_through=0.
	lift=0.
	optimizer.reset()
	points=rest.duplicate()
	prev=rest.duplicate()
	targets=rest.duplicate()
	_upload()

func _upload() -> void:
	peak_stretch=0.
	lift=.0
	for h in 2:
		var begin:=h*PANEL
		var sign_x:=1. if h==0 else -1.
		for r in ROWS:
			for c in COLS:
				var i:=begin+r*COLS+c
				var du:=points[i+int(c<COLS-1)]-points[i-int(c>0)]
				var dv:=points[i+COLS*int(r<ROWS-1)]-points[i-COLS*int(r>0)]
				var n:=dv.cross(du).normalized()*sign_x
				if n.length_squared()<.015: n=outside[i]
				var d:=points[i]-rest[i]
				var strain:=.0
				if r>0:
					strain=absf(points[i].distance_to(points[i-COLS])/rest[i].distance_to(rest[i-COLS])-1.)
					peak_stretch=maxf(peak_stretch,strain)
				if r==ROWS-1: lift=maxf(lift,d.y)
				image.set_pixel(h*COLS+c,r,Color(d.x,d.y,d.z,minf(strain*7.,1.)))
				image.set_pixel(h*COLS+c,r+ROWS,Color(n.x,n.y,n.z,1.))
	if not texture:
		texture=ImageTexture.create_from_image(image)
		material.set_shader_parameter("garment",texture)
	else:
		texture.update(image)

func _project_stitches(mass:float,pass_id:int) -> void:
	for k in length.size():
		var j:=k if pass_id%2==0 else length.size()-1-k
		var a:=links[j*2]
		var b:=links[j*2+1]
		var axis:=points[b]-points[a]
		var w:=mobile[a]+mobile[b]
		if w==0.: continue
		var hardness:=stiffness[j]
		if hardness<.4: hardness*=1.+.24*(mass-1.)
		var move:=axis*((1.-length[j]/maxf(.000001,axis.length()))*hardness/w)
		if mobile[a]>0.:points[a]+=move
		if mobile[b]>0.:points[b]-=move

static func _radius(j:int,t:float) -> float:
	# These are the actual sleeve/trouser radii, including an allowance
	# for the fold crest and the surface between two adjacent samples.
	if j%3==0:return lerpf(.096,.068,t)
	return lerpf(.073,.059,t)

func _contact(deep:bool) -> void:
	# Test the four tapered limbs and sample the longest diagonals too.
	# A free triangle can still cut the shin when its corners are clear.
	for h in 2:
		for r in range(1,ROWS):
			for c in COLS:
				var i:=h*PANEL+r*COLS+c
				var p:=points[i]
				for k in [0,1,3,4]:
					var a:=capsules[k]
					var axis:=capsules[k+1]-a
					var t:=clampf((p-a).dot(axis)/maxf(.00001,axis.length_squared()),0.,1.)
					var delta:Vector3=p-(a+t*axis)
					var radius:=_radius(k,t)+(.007 if k%3==0 else .0128)
					if delta.length_squared()<radius*radius:
						var l:=delta.length()
						var normal:=delta/l if l>.001 else outside[i]
						p+=normal*(radius-l)
						contact_corrections+=1
				points[i]=p
				if not deep or c==0:continue
				var center:=(p+points[i-1]+points[i-COLS]+points[i-COLS-1])*.25
				for k in [0,1,3,4]:
					var a:=capsules[k]
					var axis:=capsules[k+1]-a
					var t:=clampf((center-a).dot(axis)/maxf(.00001,axis.length_squared()),0.,1.)
					var delta:Vector3=center-(a+t*axis)
					var radius:=_radius(k,t)+(.004 if k%3==0 else .008)
					if delta.length_squared()<radius*radius:
						var l:=delta.length()
						var normal:=delta/l if l>.001 else outside[i]
						var move:=normal*(radius-l)*(.99 if r>1 else 1.6)
						points[i]+=move
						points[i-1]+=move
						if r>1:
							points[i-COLS]+=move
							points[i-COLS-1]+=move
						contact_corrections+=1

func _swept_panel() -> void:
	# A rapid swing can move a whole leg past a free vertex. Test a face
	# against each nearby limb, then put all four corners on the same side
	# of a separating plane. This stops cloth folding through a moving knee.
	for j in [0,1,3,4]:
		var a:=capsules[j]
		var b:=capsules[j+1]
		var shaft:=b-a
		var d2:=shaft.length_squared()
		if d2<.00001:continue
		var axis:=shaft.normalized()
		var r0:=_radius(j,.0)+(.0074 if j%3==0 else .013)
		var r1:=_radius(j,1.)+(.009 if j%3==0 else .013)
		var taper:=(r0-r1)/sqrt(d2)
		var turn:=Quaternion(Vector3.DOWN,axis)
		for h in 2:
			for r in range(1,ROWS):
				for c in range(1,COLS):
					var i:=h*PANEL+r*COLS+c
					var top:=i-COLS
					var mid:=(points[i]+points[i-1]+points[top]+points[top-1])*.25
					var t:=clampf((mid-a).dot(shaft)/d2,.0,1.)
					var gap:=mid-a-t*shaft
					var clearance:=lerpf(r0,r1,t)+.094
					if gap.length_squared()>clearance*clearance:continue
					var original:=turn*(outside[i]+outside[i-1]).normalized()
					var normal:=gap.normalized()
					if gap.length_squared()<.00185: normal=original
					var radial:=normal.slide(axis).normalized()
					if t>.001 and t<.999:normal=(radial+axis*taper).normalized()
					if r==1 and gap.length_squared()>r0*r0:
						continue
					var level:=maxf(normal.dot(a)+r0,normal.dot(b)+r1)
					if level-mid.dot(normal)>.155: continue
					for k in [i,i-1,top,top-1]:
						if mobile[k]==0.:continue
						var move:=level-normal.dot(points[k])
						if move<=.0:continue
						var offset:=normal*minf(move,.052)
						points[k]+=offset
						prev[k]+=offset*.73

func _integrate(relative:Vector3,accel:Vector3,spin:Vector3,gravity:Vector3,mass:float,floor_level:float) -> void:
	var resistance:float=.918-.032*(mass-1.)
	var dt2:=DT*DT
	for side in 2:
		var hip:=capsules[side*3]
		var knee:=capsules[side*3+1]
		var v:=(knee-hip).normalized()
		var q:=Quaternion(Vector3.DOWN,v)
		var raise:=smoothstep(.04,.86,1.+v.y)
		var sign_x:=1. if side==0 else -1.
		for r in range(1,ROWS):
			var f:=float(r)/(ROWS-1)
			var swing:=Quaternion.IDENTITY.slerp(q,smoothstep(.0,.68,f)*(.4+.36*raise))
			for c in COLS:
				var i:=side*PANEL+r*COLS+c
				var p:=points[i]
				var u:=float(c)/(COLS-1)
				var target:=rest[i]
				var follow:=1.-.883*smoothstep(.04,.96,u)
				target=target.lerp(hip+swing*(target-hip),follow)
				target.x+=sign_x*.118*raise*f*(1.-u)
				target.y=maxf(target.y,floor_level)
				# Fast turns and step-ups carry the front clear of the leg,
				# leaving the lower back free to lag behind the waist.
				var carried:=(target-targets[i]).limit_length(.093)
				targets[i]=target
				var radial:=p-Vector3(0.,.92,0.)
				var passing:=(relative-1.54*spin.cross(radial)).limit_length(10.)
				var drag:=(passing-(p-prev[i])/DT*.43).limit_length(9.)
				var pressure:=drag.dot(outside[i])
				var gust:=(drag*2.61+outside[i]*pressure*absf(pressure)*.84)*(.29+.71*f)/mass
				var tether:=(target-p)*(44.+74.*(1.-f)+21.*follow)
				var force:Vector3=gravity+tether+gust-accel*(.12+.59*f)
				var drift:=(p-prev[i])*resistance+force*dt2
				prev[i]=p+carried*.38
				points[i]=p+drift.limit_length(.079)+carried*.63
	if use_learned:
		optimizer.relax(points,links,length,mobile,.0033)
		last_work=optimizer.last_work
	else:
		last_work=0.
	for j in 3:
		_project_stitches(mass,j)
		if j!=1:_contact(j==2)
	# Finishing down the warp avoids transferring a hip contact into a
	# long bulge in the first free row. Recheck the body after the pass.
	for h in 2:
		for j in range(h*PANEL+COLS,(h+1)*PANEL):
			var parent:=points[j-COLS]
			var rest_len:=rest[j].distance_to(rest[j-COLS])
			var delta:=points[j]-parent
			if delta.length_squared()>rest_len*rest_len*1.02:
				points[j]=parent+delta.normalized()*(rest_len*1.01)
	if dynamic_pose:_swept_panel()
	_contact(false)
	for i in COUNT:
		if mobile[i]>0.:
			points[i].y=maxf(floor_level,points[i].y)
			# Keep both the rest sample and the velocity on the allowed side.
			prev[i]=points[i]+(prev[i]-points[i]).limit_length(.064)
	steps+=1

func tick(dt:float,wind:Vector3,wet:float,hem_gain:=1.,ground_height:float=-INF) -> void:
	if dt<=0.:return
	var started:=Time.get_ticks_usec()
	accumulator+=minf(dt,DT*3.)
	if accumulator<DT-.000001:return
	var sample_time:=maxf(DT,accumulator)
	var anchor:=skeleton.get_bone_global_pose(waist)*inverse_bind
	var frame:=skeleton.global_transform*anchor
	var inv:=anchor.affine_inverse()
	for i in bones.size():
		capsules[i]=inv*skeleton.get_bone_global_pose(bones[i]).origin
	var sweeping:bool=capsules[0].y-capsules[1].y<.342 or capsules[3].y-capsules[4].y<.342 or angular.length_squared()>51.
	follow_through=.46 if sweeping else maxf(.0,follow_through-dt)
	dynamic_pose=follow_through>0.
	var change:=frame.origin-origin.origin
	if not first and change.length_squared()>2.25:
		reset()
		accumulator=DT
	if first:
		first=false
		origin=frame
		change=Vector3.ZERO
	var v:=(change/sample_time).limit_length(11.)
	var accel:=(frame.basis.inverse()*((v-velocity)/sample_time)).limit_length(43.)
	var rot:=(origin.basis.inverse()*frame.basis).orthonormalized().get_rotation_quaternion()
	if rot.w<0.:rot=-rot
	var omega:=Vector3(rot.x,rot.y,rot.z)*2./sample_time
	omega=omega.limit_length(11.)
	angular=angular.lerp(omega,.53)
	origin=frame
	velocity=v
	var relative:=frame.basis.inverse()*(wind-v*.93)*hem_gain
	var gravity:=frame.basis.inverse()*Vector3.DOWN*9.81
	var floor_level:=ground_height-frame.origin.y+.016 if frame.basis.y.y>.79 else -INF
	var mass:=1.+.79*wet
	while accumulator>=DT-.000001:
		accumulator-=DT
		var free_flow:=Vector2(relative.x,relative.z)*.0011+Vector2(-angular.y,angular.x)*.00072
		fly_speed+=((free_flow.limit_length(.0071)-fly)*137.-fly_speed*12.)*DT
		fly=(fly+fly_speed*DT).limit_length(.007)
		_integrate(relative,accel,angular,gravity,mass,floor_level)
	_upload()
	coat.set_instance_shader_parameter("wetness",wet)
	step_us=Time.get_ticks_usec()-started
