extends RefCounted
## Low coastal islands and the glass-roofed platform. The survey function
## provides the same shore elevation to plants, travellers and the mesh.
const Batch=preload("res://scripts/world/palette_batch.gd")
const Art=preload("res://scripts/world/art.gd")
const FIELD=preload("res://art/effects/jetstream.tres")
const SEA:=-4.16
const LIGHT:=Vector3(47.,.0,-49.)
const WOOD:="#733d2d"
const ENAMEL:="#127483"
const INK:="#253743"
const CREAM:="#ffebbd"
var bare:=ShaderMaterial.new()
var living:=ShaderMaterial.new()
var b:=Batch.new()
var island:Node3D
var rng:=RandomNumberGenerator.new()
var boats:Array[Node3D]=[]
var sweep:=Node3D.new()
var clock_hand:=Node3D.new()
var lamp:=OmniLight3D.new()
var signs:Array[Label3D]=[]
var flora:Array=[]
var bathymetry:ImageTexture

static func elevation(p:Vector2) -> float:
	var r:=((p-Vector2(-11.,9.))/Vector2(21.,31.)).length()
	r+=.047*sin(p.x*.44+p.y*.25)+.022*sin(.86*p.y-.19*p.x)+.017*cos(p.y*1.61)
	var shore:=1.-smoothstep(.611,1.072,r)
	var hill:=.43+.54*sin(p.x*.26+p.y*.108)+.53*cos(p.y*.26-p.x*.14)
	hill*=smoothstep(3.,11.,absf(p.x+4.))
	var h:=lerpf(-5.76,.038+hill,shore)
	if p.x>-7. and absf(p.y)<14.: h=minf(.002,h)
	return h

func make(root:Node3D,activity:ImageTexture) -> void:
	island=root
	rng.seed=9713
	bare.shader=preload("res://shaders/coast/strand.gdshader")
	bare.set_shader_parameter("field",FIELD)
	bare.set_shader_parameter("changes",activity)
	living.shader=preload("res://shaders/coast/flowers.gdshader")
	_ground()
	_station()
	_beacon()
	_sailing()
	b.flush(root)
	_field()

func _ground() -> void:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const NX:=105
	const NZ:=147
	var bed:=Image.create_empty(NX,NZ,false,Image.FORMAT_RF)
	for y in NZ:
		for x in NX:
			var p:=Vector2(-42.+x*.6,-35.+y*.6)
			var h:=elevation(p)
			bed.set_pixel(x,y,Color(h,0,0))
			st.add_vertex(Vector3(p.x,h,p.y))
			if y and x:
				var k:=y*NX+x
				for idx:int in [k-NX-1,k-NX,k,k-NX-1,k,k-1]: st.add_index(idx)
	st.generate_normals()
	bathymetry=ImageTexture.create_from_image(bed)
	var floor_mesh:=Art.model(island,st.commit(),Vector3.ZERO,bare)
	floor_mesh.create_trimesh_collision()
	for i in 124:
		var a:=TAU*i/124.
		var p:=Vector2(-11.+cos(a)*rng.randf_range(17.,24.),9.+sin(a)*rng.randf_range(24.,34.))
		var h:=elevation(p)
		if h>SEA+1.48: continue
		var span:=rng.randf_range(.4,2.2)
		var yaw:=Basis(Vector3.UP,rng.randf()*TAU)
		for j in 3:
			var size:=span*rng.randf_range(.18,.86)
			b.oval(Vector3(p.x+rng.randf(),h-.11,p.y+rng.randf()),Vector3(size*1.25,size*.55,size),["#638083","#a5aaa1","#778d84"][j],yaw)
	# Receding islets share the same weathered rock and meadow palette.
	# Several asymmetric ridges break each skyline. No spherical silhouettes.
	var slopes:=SurfaceTool.new()
	slopes.begin(Mesh.PRIMITIVE_TRIANGLES)
	var index:=0
	const SLICES:=57
	const SIDES:=18
	for i in 26:
		var a:=i*2.39996
		var length:=rng.randf_range(229.,348.)
		var centre:=Vector3(94.+cos(a)*length,-4.18,-32.+sin(a)*length)
		var h:=rng.randf_range(3.4,17.3)
		if i==0:
			centre=LIGHT
			h=1.04
		var rx:=8.43 if i==0 else rng.randf_range(28.,64.)
		var rz:=7.61 if i==0 else rng.randf_range(15.,38.)
		for j in SIDES+1:
			var r:=float(j)/SIDES
			for k in SLICES+1:
				var u:=TAU*k/SLICES
				var sector:=u+a
				var w:=1.+.121*sin(3.*sector+1.)+.086*sin(5.*sector-3.)+.073*sin(11.*sector)
				var x:=cos(u)*r*w
				var z:=sin(u)*r*w
				var peak:=.62+.23*cos(7.*x+a)+.15*sin(11.*z-.41*a)
				peak+=.074*sin(x*24.+z*28.)+.048*cos(47.*z-12.*x)
				var y:=h*peak*(1.-smoothstep(.17,1.,r))-3.3*smoothstep(.71,.994,r)
				if i==0: y=.76-.68*r+peak*.41-4.9*smoothstep(.23,.92,r)
				slopes.add_vertex(centre+Vector3(x*rx,y,z*rz))
				if k>0 and j>0:
					for idx:int in [index-SLICES-2,index-1,index,index-SLICES-2,index,index-SLICES-1]: slopes.add_index(idx)
				index+=1
	slopes.generate_normals()
	var crag:=preload("res://scripts/world/highlands.gd").material(.0)
	var distant:=Art.model(island,slopes.commit(),Vector3.ZERO,crag)
	distant.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func _station() -> void:
	var p:=Vector3(-4.43,.0,.0)
	b.block(p+Vector3.UP*.377,Vector3(5.59,1.29,32.1),"#807e73")
	Batch.solid(island,p+Vector3.UP*.377,Vector3(5.59,1.29,32.1))
	for j in 32:
		b.block(p+Vector3(0,1.044,j-15.5),Vector3(5.62,.075,.986),"#c9c5ac" if j%4 else "#c5bfac")
		b.block(p+Vector3(2.36,1.088,j-15.5),Vector3(.394,.015,.958),"#ffbd39")
		b.block(p+Vector3(2.71,1.088,j-15.5),Vector3(.061,.014,.991),"#fffad7")
	for i in 8:
		var z:=-12.6+i*3.6
		for x:float in [-6.66,-3.26]:
			var post:=Vector3(x,1.06,z)
			b.block(post+Vector3.UP*1.534,Vector3(.17,3.283,.17),ENAMEL)
			b.block(post+Vector3.UP*.119,Vector3(.293,.488,.293),INK)
			Batch.solid(island,post+Vector3.UP*1.48,Vector3(.172,3.059,.172))
			for s:float in [-1.,1.]:
				b.bar(post+Vector3.UP*2.38,post+Vector3(0.,3.057,s*.952),.089,.098,ENAMEL)
			for h:float in [.5,.563,2.372,2.501]: b.block(post+Vector3.UP*h,Vector3(.188,.034,.188),CREAM)
		b.block(Vector3(-4.69,4.13,z),Vector3(5.6,.123,.18),WOOD)
		if i%2==1:
			b.block(Vector3(-4.73,3.944,z),Vector3(1.213,.148,.296),"#ffedbd")
		for s:float in [-1.,1.]:
			b.bar(Vector3(-4.7,4.96,z),Vector3(-4.7+s*2.93,4.16,z),.133,.117,WOOD)
	for i in 31:
		var z:=-13.5+i*.901
		for s:float in [-1.,1.]:
			b.block(Vector3(-4.7+s*1.51,4.575,z),Vector3(3.18,.115,.891),"#347980" if i%2 else "#498689",Basis(Vector3.BACK,-.255*s))
	for x:float in [-7.66,-4.7,-1.74]:
		b.block(Vector3(x,4.205 if x!=-4.7 else 5.001,0),Vector3(.113,.141,28.),INK)
	for i in 9:
		var height:=1.07*(1.-float(i)/9.)
		var at:=Vector3(-7.4-.31*i,height-.66,6.5)
		b.block(at,Vector3(.34,1.32,2.14),"#b6b7a4")
	Batch.solid(island,Vector3(-8.52,.427,6.5),Vector3(3.17,.251,2.15),Basis(Vector3.BACK,.36))
	for n in [-1,1]:
		var location:=Vector3(-4.99,3.538,n*9.)
		b.block(location,Vector3(2.76,.797,.108),CREAM)
		b.block(location-Vector3.UP*.247,Vector3(2.808,.252,.14),ENAMEL)
		for angle:float in [0.,PI]:
			var d:=cos(angle)
			signs.append(Batch.signboard(island,"风   见   海   岸",location+Vector3(.0,.116,d*.063),angle,.269,Color("#154e59")))
			signs.append(Batch.signboard(island,"K A Z A M I      •      0 1",location+Vector3(0,-.236,d*.081),angle,.114,Color("#fffad7")))
		for x:float in [-.887,.887]: b.rod(location+Vector3.RIGHT*x,location+Vector3(x,.784,0),.018,WOOD)
	var t:=Vector3(-4.854,3.451,-3.71)
	b.rod(t,t+Vector3.BACK*.146,.454,INK)
	b.rod(t+Vector3.BACK*.148,t+Vector3.BACK*.17,.408,CREAM)
	for i in 12:
		var a:=i*TAU/12.
		b.block(t+Vector3(-sin(a)*.347,cos(a)*.347,.177),Vector3(.028,.062,.009),INK,Basis(Vector3.BACK,a))
	b.bar(t+Vector3.BACK*.188,t+Vector3(.16,.105,.187),.036,.026,INK)
	island.add_child(clock_hand)
	clock_hand.position=t+Vector3.BACK*.202
	Art.box(clock_hand,Vector3.UP*.147,Vector3(.026,.307,.027),Art.material(Color("#99361d")))
	for z:float in [-9.2,1.,10.29]:
		for i in 5:
			b.block(Vector3(-6.17+.103*i,1.497,z),Vector3(.092,.046,2.79),"#aa6036")
			b.block(Vector3(-6.22,1.617+.11*i,z),Vector3(.086,.096,2.79),"#a75e31")
		for foot:float in [-1.,1.]:
			b.block(Vector3(-6.05,1.259,z+.84*foot),Vector3(.44,.413,.18),INK)
		Batch.solid(island,Vector3(-6.052,1.354,z),Vector3(.51,.571,2.78))
	for i in 22:
		var z:=-15.8+i*1.48
		if absf(6.5-z)<1.7: continue
		var pole:=Vector3(-7.048,1.06,z)
		b.rod(pole,pole+Vector3.UP*.996,.051,CREAM)
		for y:float in [.29,.68,.96]:
			b.rod(pole+Vector3.UP*y,pole+Vector3(0,y,1.48),.033,CREAM)

func _beacon() -> void:
	for i in 85:
		var t:=i*2.3999
		var r:=rng.randf_range(1.5,10.)
		var size:=rng.randf_range(2.1,5.)
		var p:=LIGHT+Vector3(r*cos(t),-2.-r*.22,r*sin(t))
		b.oval(p,Vector3(size,size*rng.randf_range(.75,1.3),size*.85),["#616f71","#658378","#998e7a","#627e75"][i%4])
	for i in 185:
		var a:=i*2.39997
		var r:=2.52+sqrt(rng.randf())*2.8
		var p:=LIGHT+Vector3(cos(a)*r,1.49-r*.468,sin(a)*r)
		var size:=rng.randf_range(.245,.774)
		b.add("bud",p,Vector3(size,size*1.3,size),["#3f722d","#60943b","#445e28","#82a735"][i%4])
	for x:float in [-1.,1.]:
		var at:=LIGHT+Vector3(3.51*x,.356,-.41)
		b.block(at,Vector3(2.73,2.47,2.67),"#fad8a1")
		for side:float in [-1.,1.]:
			b.block(at+Vector3(0.,1.38,side*.716),Vector3(3.113,.13,1.731),"#ac5039",Basis(Vector3.RIGHT,side*.52))
		b.block(at+Vector3(-1.39,.4,.3),Vector3(.045,.72,.49),INK)
	var tower:=LIGHT+Vector3.UP*.47
	b.rod(tower,tower+Vector3.UP*12.,2.12,"#fff3cf","taper")
	b.rod(tower+Vector3.UP*7.268,tower+Vector3.UP*8.743,1.758,"#b94935")
	for j in 4: b.rod(tower+Vector3.UP*(11.847+j*.234),tower+Vector3.UP*(12.105+j*.239),1.723+j*.133,INK)
	b.rod(tower+Vector3.UP*12.826,tower+Vector3.UP*14.761,1.162,"#8dd4dc")
	b.rod(tower+Vector3.UP*14.71,tower+Vector3.UP*16.175,1.639,"#a13825","cone")
	for i in 17:
		var a:=TAU*i/17.
		var p:=tower+Vector3(cos(a),0,sin(a))*2.07+Vector3.UP*12.947
		b.rod(p,p+Vector3.UP*.93,.044,CREAM)
		b.rod(p+Vector3.UP*.921,tower+Vector3(cos(a+TAU/17.),0,sin(a+TAU/17.))*2.07+Vector3.UP*13.868,.044,CREAM)
		if i%2: b.rod(p-Vector3(cos(a),0,sin(a))*.939,p+Vector3.UP*1.885-Vector3(cos(a),0,sin(a))*.939,.065,INK)
	for j in range(1,4):
		var point:=tower+Vector3(-1.701+.085*j,2.73*j,.523)
		b.block(point,Vector3(.591,1.24,.56),INK)
		point=tower+Vector3(-.612,2.73*j,1.642-.1*j)
		b.block(point,Vector3(.69,1.24,.51),INK)
	island.add_child(sweep)
	sweep.position=tower+Vector3.UP*13.58
	sweep.add_child(lamp)
	lamp.position=Vector3(0,0,1.7)
	lamp.omni_range=11.
	lamp.light_color=Color("#ffe987")
	var bulb:=Art.material(Color("#fff7bd"),.2,2.4)
	Art.gem(sweep,Vector3(0,0,1.34),Vector3(.42,.402,.153),bulb,12)
	for i in 4:
		var house:=Vector3(-13.+4.*i,.82,23.+cos(i)*2.)
		house.y=elevation(Vector2(house.x,house.z))
		b.block(house+Vector3.UP*1.18,Vector3(3.65,2.82,3.132),"#ecdaad")
		Batch.solid(island,house+Vector3.UP*1.18,Vector3(3.61,2.85,3.13))
		for s in [-1.,1.]:
			b.block(house+Vector3(0,2.927,s*.879),Vector3(4.12,.14,2.056),"#b54b32",Basis(Vector3.RIGHT,s*.46))
			b.block(house+Vector3(.906*s,1.48,-1.591),Vector3(.86,.872,.052),"#27475c")

func _sailing() -> void:
	for i in 15:
		var v:=Node3D.new()
		island.add_child(v)
		var a:=TAU*i/15.
		var r:=rng.randf_range(42.,117.)
		v.position=Vector3(86.+r*cos(a),SEA,-24.+r*sin(a))
		v.rotation.y=1.06*i
		if i<4: v.position=Vector3(-38.-16.*i,SEA,-29.+13.*i)
		v.scale=Vector3.ONE*rng.randf_range(.68,1.34)
		boats.append(v)
		var ship:=Batch.new()
		ship.oval(Vector3.ZERO,Vector3(1.96,1.29,6.32),"#f7eecf")
		ship.rod(Vector3.ZERO,Vector3.UP*7.8,.057,WOOD)
		var cloth:=SurfaceTool.new()
		cloth.begin(Mesh.PRIMITIVE_TRIANGLES)
		for row in 18:
			var u:=row/17.
			for j in 9:
				var x:=j/8.
				var yellow:=Color("#fffde9")
				if row in [3,4,6]: yellow=Color("#3688b3" if i%2 else "#b45441")
				cloth.set_color(yellow.srgb_to_linear())
				cloth.add_vertex(Vector3(.719*sin(PI*x)*(.97-u),.84+u*6.74,.083+2.89*(1.-u)*x))
				if row and j:
					var k:=row*9+j
					for idx:int in [k-10,k-9,k,k-10,k,k-1]: cloth.add_index(idx)
		cloth.generate_normals()
		var sail:=Art.material(Color.WHITE)
		sail.vertex_color_use_as_albedo=true
		sail.cull_mode=BaseMaterial3D.CULL_DISABLED
		var canvas:=Art.model(v,cloth.commit(),Vector3.ZERO,sail)
		canvas.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		ship.flush(v,false)

func _field() -> void:
	var seedstalk:=SurfaceTool.new()
	seedstalk.begin(Mesh.PRIMITIVE_TRIANGLES)
	for k in 5:
		var a:=k*2.397
		var side:=Vector3(cos(a),0,sin(a))
		var offset:=Vector3(-side.z,0,side.x)
		var base:=offset*.033+Vector3.DOWN*.043
		var mid:=offset*.117+Vector3.UP*(.392+.071*sin(k))
		var tip:=offset*.292+Vector3.UP*(.716+.151*sin(k*2.85))
		for tri in [base-side*.047,base+side*.047,mid+side*.048,mid+side*.048,mid-side*.048,base-side*.047,mid-side*.048,mid+side*.048,tip]:
			seedstalk.set_normal(Vector3.UP)
			seedstalk.add_vertex(tri)
	var seedling:=seedstalk.commit()
	var petals:=SurfaceTool.new()
	petals.begin(Mesh.PRIMITIVE_TRIANGLES)
	for j in 5:
		var angle:=j*1.2566
		var radial:=Vector3(cos(angle),.0,sin(angle))
		var base:=Vector3.UP*.72
		var end:=base+radial*.118+Vector3.UP*.044
		var across:=Vector3(-radial.z,0.,radial.x)*.044
		for tri in [base,end+across,end+radial*.021,end+radial*.021,end-across,base]:
			petals.set_normal(Vector3.UP)
			petals.add_vertex(tri)
	var flower:=petals.commit()
	var shoots:=[]
	var blooms:=[]
	var green:=[]
	var light:=[]
	for j in 13220:
		var x:=rng.randf_range(-32.,7.4)
		var z:=rng.randf_range(-24.,39.)
		if x>-7.31 and absf(z)<16.: continue
		if absf(x)<2.87: continue
		var h:=elevation(Vector2(x,z))
		if h<SEA+1.36: continue
		var ht:=rng.randf_range(.79,1.19)*(.38+.288*smoothstep(.0,.77,sin(x*.44+z*.58)))
		var basis:=Basis(Vector3.UP,rng.randf()*TAU).scaled_local(Vector3(.98,ht,1.))
		var stalk:=Transform3D(basis,Vector3(x,h-.016,z))
		shoots.append(stalk)
		green.append(Color("#35864d").lerp(Color("#c5d855"),rng.randf()).srgb_to_linear())
		if rng.randf()<.155+.19*sin(.74*x+z*.876):
			blooms.append(stalk)
			light.append(Color(["#fff6de","#ffdd41","#fdf4fc","#a1b3f3"][j%4]).srgb_to_linear())
	flora=[Art.instances(island,seedling,shoots,green,living),Art.instances(island,flower,blooms,light,living)]
	for batch in flora: batch.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func pose(train,dusk:float) -> void:
	bare.set_shader_parameter("tick",train.clock)
	living.set_shader_parameter("tick",train.clock)
	living.set_shader_parameter("car",train.cars[0].position)
	living.set_shader_parameter("wind",.64+.21*sin(train.clock*.35))
	living.set_shader_parameter("speed",train.speed/train.SPEED)
	clock_hand.rotation.z=-1.14-train.clock*.1047
	sweep.rotation.y=train.clock*.52
	lamp.light_energy=.61+3.66*dusk
	for k in boats.size():
		boats[k].position.y=SEA+.144*sin(1.96*train.clock+k)
		boats[k].rotation.z=.062*cos(1.57*train.clock+k)
