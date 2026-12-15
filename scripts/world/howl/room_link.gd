extends RefCounted
## Both coordinates are right handed, +Y up and +Z into the room.
## The existing lantern registration gives the actual painted window on
## the casting. No second building, extra collision or edits to the cabin.
const UP:=Vector3.UP
const WEST:=PI/2.
const EAST:=-PI/2.
const ATTIC:=Transform3D(Basis(Vector3.UP,-PI/2.),Vector3(-1.55,0,0))
const BACK_WALL:=-5.9
const DECK_Y:=3.45
const KEYS:=["Sofa","Wheel","Steps","Milliner","Bathroom","Shower","Table","Wash","Sun","Lookout","ChartArch","HearthArch","AtticArch","BedroomArch"]
const SLOTS:=[20,9,10,16,2,17,35,34,-1,7,21,5,0,31]
const TERRACE:=8
const NORTH:=9
const WIDTHS:=[4.026,2.50,1.95,2.47,3.91,2.08,2.32,1.56]
var id:=0
var key:=""
var a:=Transform3D.IDENTITY
var b:=Transform3D.IDENTITY
var metric:=1.
var span:=Vector2.ZERO
var mouth:=Vector2.ZERO
var arch:=0.
var zone:=-1
var proxy:=Transform3D.IDENTITY
var pane:=-1
var door:=""
var depth:=.818
var latch:={}
var shade:=0.
var fixed_light:=false
var opening:=0.

static func mark(row:Array) -> Transform3D:
	var normal:=Vector3(-row[3],0.,-row[4])
	return Transform3D(Basis(UP,atan2(normal.x,normal.z)),Vector3(row[0],row[1],row[2]))

static func porch_map(zone_id:int,marks:Array) -> Transform3D:
	if zone_id==NORTH:
		# The original twin dormer has a lower cornice at 0.18 and
		# eaves at 1.48. The door clears both lintel and sill.
		var target:Transform3D=mark(marks[7])
		target.origin=(target.origin+mark(marks[6]).origin)*.5+Vector3(.0,-.144,.125)
		return Transform3D(target.basis.scaled(Vector3.ONE*.403),target.origin)*Transform3D(Basis.IDENTITY,Vector3(4.125,4.8075,-5.139)).affine_inverse()
	var loft:Transform3D=mark(marks[35])
	var laundry:Transform3D=mark(marks[34])
	var ratio:float=(loft.origin.z-laundry.origin.z)/(2.51+3.65)
	var mounted:Vector3=(loft.origin+laundry.origin)*.5-Vector3(BACK_WALL,5.3155,-.57)*ratio
	mounted.x-=.414
	return Transform3D(Basis.IDENTITY.scaled(Vector3.ONE*ratio),mounted)

static func registry(room,marks:Array) -> Array:
	var all:=[]
	var arches:=[
		[Transform3D(Basis(UP,WEST),Vector3(-5.15,1.805,2.4465)),2.626,2.03,.282],
		[Transform3D(Basis(UP,EAST),Vector3(5.15,1.8975,-4.481)),2.412,1.811,.296],
		[ATTIC*Transform3D(Basis.IDENTITY,Vector3(4.342,5.4035,-4.65)),.76,1.881,.29],
		[ATTIC*Transform3D(Basis(UP,EAST),Vector3(5.15,5.27,-2.05)),3.58,2.24,.218]]
	for i in KEYS.size():
		var link=new()
		link.id=i
		link.key=KEYS[i]
		link.zone=TERRACE if i in [6,7,8] else i
		if i<8:
			var s:Dictionary=room.doors.sashes[i]
			link.pane=i
			link.latch=s
			link.a=Transform3D(s.basis,s.center)
			link.span=Vector2(s.width,s.height+.132)
			link.mouth=Vector2(2.*s.half,s.height)
		elif i==TERRACE:
			link.a=Transform3D(Basis(UP,WEST),Vector3(BACK_WALL,4.745,-1.01))
			link.span=Vector2(1.36,2.59)
			link.door="Sun"
		elif i==NORTH:
			link.a=Transform3D(Basis.IDENTITY,Vector3(4.125,4.8075,-5.139))
			link.span=Vector2(1.346,2.715)
			link.arch=.611
			link.door="Lookout"
		else:
			var entry:Array=arches[i-10]
			link.a=entry[0]
			link.span=Vector2(entry[1],entry[2])
			link.arch=entry[2]*.23
			link.metric=entry[3]
		if i>=8:link.mouth=link.span
		if not link.door.is_empty():link.latch=room.panels[link.door]
		if link.zone in [TERRACE,NORTH]:
			var base:=porch_map(link.zone,marks)
			link.metric=base.basis.x.length()
			link.b=Transform3D((base.basis*link.a.basis).orthonormalized(),base*link.a.origin)
			link.depth=1.24
		else:
			link.b=mark(marks[SLOTS[i]])
			if i<6:
				# Tangent to the six painted dormers. Keep the head jamb under
				# the tiles and the sill above the supporting beam.
				link.b.basis*=Basis(UP,deg_to_rad([ -31.,-10.,-11.,-27.,-9.,-8. ][i]))
				link.b.origin-=link.b.basis.z*[.073,.117,.114,.134,.101,.111][i]
				link.b.origin.y+=[-.016,-.009,-.041,-.013,-.006,.0][i]
				link.metric=[.296,.274,.334,.277,.274,.294][i]
				link.depth=[.497,.548,.61,.674,.413,.493][i]
		link.proxy=Transform3D(link.b.basis.scaled(Vector3.ONE*link.metric),link.b.origin)*link.a.affine_inverse()
		all.append(link)
	# The neighbouring fixed lights are laid out from the same surveyed
	# sill, height, wall tangent and cornice as the moving sash. They
	# look through the side panes of the same room.
	for pair in [[0,1.013],[1,.848],[3,.588],[5,-.677],[9,-.584],[9,.584],[4,1.148],[4,-1.042],[4,-2.233]]:
		var i:int=pair[0]
		var offset:float=pair[1]
		var parent=all[i]
		var link=new()
		link.id=all.size()
		link.zone=i
		link.key=parent.key+"Light"+str(link.id)
		link.fixed_light=true
		link.a=parent.a
		link.b=parent.b.translated_local(Vector3.RIGHT*offset)
		link.metric=parent.metric
		link.span=parent.span
		link.mouth=parent.mouth
		if i==9:
			# The two flanking lights of the stair dormer are distinct
			# from the hard-swing panel. Both have one level sill.
			link.mouth=Vector2(.846,1.109)
			link.b.origin.y=.87
			link.b.origin.z-=.038
			link.a.origin+=link.a.basis*Vector3(signf(offset)*.478,.113,.251)
		elif i==4:
			# The round upper tank bends away from its centre window.
			# Each upright is vertical; the horizontal axis follows the arc.
			var original:=1 if offset>0. else 3 if offset> -1.5 else 4
			link.b=mark(marks[original])
			var degrees:float={1:-18.,3:9.,4:26.}[original]
			link.b.basis*=Basis(UP,deg_to_rad(degrees))
			link.b.origin-=link.b.basis.z*.088
			link.b.origin.y=parent.b.origin.y
			link.a.origin+=link.a.basis.x*signf(offset)*1.019
		else:
			link.a.origin+=link.a.basis.x*signf(offset)*minf(parent.span.x*.29,1.154)
		link.depth=.509
		link.proxy=Transform3D(link.b.basis.scaled(Vector3.ONE*link.metric),link.b.origin)*link.a.affine_inverse()
		all.append(link)
	return all

func point(base:Transform3D,inside:Vector3) -> Vector3:
	var relative:=a.basis.transposed()*(inside-a.origin)
	return base.origin+base.basis*(b.origin+b.basis*(relative*metric))

func reverse(base:Transform3D,at:Vector3) -> Vector3:
	var local:=base.basis.transposed()*(at-base.origin)
	return a.origin+a.basis*((b.basis.transposed()*(local-b.origin))/metric)

func change_axes(base:Transform3D,interior:Transform3D) -> Basis:
	return (base.basis*b.basis*a.basis.inverse()*interior.basis.inverse()).orthonormalized()

func view_frame(base:Transform3D,interior:Transform3D,pose:Transform3D) -> Transform3D:
	return Transform3D(change_axes(base,interior)*pose.basis,point(base,interior.affine_inverse()*pose.origin))

func current():
	opening=clampf(latch.get("open",.0),.0,1.)
	shade=1. if door.is_empty() else smoothstep(.0,.036,opening)

static func architectural(casements:Array,marks:Array) -> Array:
	var room:={"doors":{"sashes":[]},"panels":{"Lookout":{},"Sun":{}}}
	for row:Array in casements:
		room.doors.sashes.append({"center":Vector3(row[0],row[1],row[2]),"basis":Basis(UP,row[3]),"half":row[4],"height":row[5],"width":row[6]})
	return registry(room,marks)
