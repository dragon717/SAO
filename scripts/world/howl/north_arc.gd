extends RefCounted
## Shared by the walkable footprint, the jump, the handholds, the XR ray
## and the distance field. Source data is exported by semicircle.py.
var center:=Vector3(4.125,3.45,-5.139)
var radius:=1.988
var rail:=1.941
var spans:=32

func read(deck:Node3D):
	var record:Array=deck.get_meta("lookout")
	assert(record.size()==6)
	center=Vector3(record[0],record[1],record[2])
	radius=record[3]
	rail=record[4]
	spans=int(record[5])

func clamp_foot(point:Vector3) -> Vector3:
	var local:=point-center
	var flat:=Vector3(local.x,0.,minf(local.z,0.))
	return center+flat.limit_length(radius)

func on_deck(p:Vector3,margin:=.0) -> bool:
	return p.z<=center.z+.028 and Vector2(p.x-center.x,p.z-center.z).length()<=radius+margin

func surface(p:Vector3) -> bool:
	return on_deck(p,-.337) and absf(p.y-center.y)<.109

func axis(p:Vector3) -> Vector3:
	var radius0:=p-center
	radius0.y=0.
	return radius0.normalized()

func support(p:Vector3) -> Vector3:
	return center+axis(p)*rail+Vector3.UP*1.093

func handhold(angle:float) -> Vector3:
	return center+Vector3(rail*sin(angle),1.093,-rail*cos(angle))
