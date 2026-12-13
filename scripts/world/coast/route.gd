extends RefCounted
## One arc-length coordinate drives track geometry, train axles, the
## water contact map and the two beats of each passing joint.
const Batch=preload("res://scripts/world/palette_batch.gd")
const WATER:=-4.16
const ORIGIN:=Vector2(-74.,-212.)
const BOUNDS:=Vector2(384.,384.)
const N:=512
var path:=Curve3D.new()
var length:=0.
var spacing:=0.
var texture:ImageTexture
var spans:=0

func _init() -> void:
	path.bake_interval=.35
	var keys:=[
		Vector3.ZERO,Vector3(.0,.0,-27.),Vector3(15.,.35,-88.),Vector3(84.,.66,-148.),
		Vector3(185.,.34,-164.),Vector3(242.,.18,-83.),Vector3(211.,.1,34.),
		Vector3(115.,.38,100.),Vector3(38.,.42,77.),Vector3(0.,0.,31.)]
	for i in keys.size()+1:
		var p:Vector3=keys[i%keys.size()]
		var tangent:Vector3=(keys[(i+1)%keys.size()]-keys[posmod(i-1,keys.size())]).normalized()
		if i in [0,1,9,10]: tangent=Vector3.FORWARD
		var l:=p.distance_to(keys[posmod(i-1,keys.size())])
		var r:=p.distance_to(keys[(i+1)%keys.size()])
		path.add_point(p,-tangent*l*.34,tangent*r*.34)
	length=path.get_baked_length()
	spans=roundi(length/17.5)
	spacing=length/spans

func point(s:float) -> Vector3:
	return path.sample_baked(fposmod(s,length),true)

func pose(s:float,axle:=.49) -> Transform3D:
	var along:=point(s-axle).direction_to(point(s+axle))
	return Transform3D(Basis.looking_at(along,Vector3.UP),point(s))

func build(parent:Node3D) -> void:
	var deck:=Batch.new()
	var count:=spans*8
	var step:=length/count
	var foundation:=StaticBody3D.new()
	parent.add_child(foundation)
	for i in count:
		var s:=step*i
		var a:=pose(s)
		var b:=pose(s+step)
		var joint:=pose(s+step*.5)
		deck.block(joint*Vector3(0,-.324,0),Vector3(5.9,.554,step+.15),"#7c7868",joint.basis)
		deck.block(joint*Vector3(0,-.664,0),Vector3(4.94,.289,step+.11),"#3e4850",joint.basis)
		var col:=CollisionShape3D.new()
		var cap:=BoxShape3D.new()
		cap.size=Vector3(5.84,.52,step+.095)
		col.shape=cap
		col.transform=joint.translated_local(Vector3.DOWN*.107)
		foundation.add_child(col)
		for k in 4:
			var bed:=pose(s+step*k/4.)
			deck.block(bed.origin,Vector3(2.61,.147,.224),"#684835" if i%7 else "#71533a",bed.basis)
		for side:float in [-1.,1.]:
			var strip:=side*.773
			deck.bar(a*Vector3(strip,.142,0),b*Vector3(strip,.142,0),.099,.19,"#613e2e")
			deck.bar(a*Vector3(strip,.247,0),b*Vector3(strip,.247,0),.117,.044,"#ece0bb")
			var rim:=2.83*side
			deck.bar(a*Vector3(rim,.034,0),b*Vector3(rim,.034,0),.214,.217,"#c4bda7")
			deck.bar(a*Vector3(side*2.81,-.37,0),b*Vector3(side*2.81,-.37,0),.33,.28,"#9d9f8e")
			if (minf(s,length-s)>17. or side>0.):
				for h:float in [.55,1.035]:
					deck.rod(a*Vector3(rim,h,0),b*Vector3(rim,h,0),.037,"#efe0ba")
				deck.rod(a*Vector3(rim,.09,0),a*Vector3(rim,1.057,0),.054,"#bdb493")
				var guard:=CollisionShape3D.new()
				var panel:=BoxShape3D.new()
				panel.size=Vector3(.12,1.06,step+.11)
				guard.shape=panel
				guard.transform=joint.translated_local(Vector3(rim,.588,0))
				foundation.add_child(guard)
		if i%8==0:
			deck.block(a*Vector3(0,-.95,0),Vector3(5.51,.57,1.78),"#ccc4a7",a.basis)
			deck.block(a*Vector3(0,-1.27,0),Vector3(4.2,.18,1.65),"#6f7772",a.basis)
			deck.add("taper",a*Vector3(0,WATER-2.96,0),Vector3(4.12,11.74,2.11),"#c3bfaa",a.basis)
			deck.add("rod",a*Vector3(0,WATER-.18,0),Vector3(3.51,.68,1.86),"#596f68",a.basis)
		if i%32==31 or i==count-1:
			deck.flush(parent)
	_chart()

func _chart() -> void:
	# Float cells store the nearest pier's exact centre, lateral distance
	# and rail coordinate. Water never loops over every pier per fragment.
	var map:=Image.create_empty(N,N,false,Image.FORMAT_RGBAF)
	map.fill(Color(-600.,-600.,44.,-80.))
	for i in spans*10:
		var s:float=i*spacing*.1
		var centre:=point(s)
		var pier:=point(roundf(s/spacing)*spacing)
		var uv:=(Vector2(centre.x,centre.z)-ORIGIN)/BOUNDS*N
		for y in range(int(uv.y)-13,int(uv.y)+14):
			for x in range(int(uv.x)-13,int(uv.x)+14):
				if x<0 or x>=N or y<0 or y>=N: continue
				var d:=Vector2(x+.5,y+.5).distance_to(uv)*(BOUNDS.x/N)
				if d>=map.get_pixel(x,y).b: continue
				map.set_pixel(x,y,Color(pier.x,pier.z,d,s))
	texture=ImageTexture.create_from_image(map)
