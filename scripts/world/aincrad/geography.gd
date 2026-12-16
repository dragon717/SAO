extends RefCounted
## One raster shared with tools/art/aincrad/fields.py. -Z is north, units are metres.
const RASTER:Image=preload("res://art/world/aincrad/contours.res")
const CENTRE:=Vector2(0.,-4466.)
const RADIUS:=5000.
const START:=Vector3(0.,0.,334.)
const PALACE:=Vector3(0.,0.,201.)
const MAZE:=Vector3(0.,0.,-9302.)
const WATER:=3.
const LAKE:=Vector2(1040.,-1978.)
const MILL:=Vector2(-186.,-8953.)
const PASS:=Vector2(-736.,-1056.)
const STEP:=16.
const MIN_CORNER:=Vector2(-5120.,-9600.)
const LIMIT:=640
const FIELD:=Rect2(-64.,-64.,128.,96.)
# Two external camera decks. Separated from the disc by more than the longest camera range.
const OUTSIDE:=Vector3(0.,23.,3300.)
const BELOW:=Vector3(-43.,.0,3479.)
const ABOVE:=Vector3(123.,168.,3405.)
const DECK_RADIUS:=6.5
const WET_AREA:=Rect2(112.,-3232.,3056.,2048.)
const CLEAR_RIM:=14.

static func on_deck(p:Vector3) -> bool:
	return p.z>2350.

static func deck(p:Vector3) -> Vector3:
	return ABOVE if Vector2(p.x-ABOVE.x,p.z-ABOVE.z).length_squared()<1600. else BELOW

static func deck_center(anchor:Vector3) -> Vector3:
	if anchor.y<1.:return anchor
	var offset:=OUTSIDE-anchor
	offset.y=0.
	return anchor-offset.normalized()*(DECK_RADIUS-1.037)

static func at(x:float,z:float) -> float:
	if z>2350.:return deck(Vector3(x,0,z)).y
	var u:=clampf((x-MIN_CORNER.x)/STEP,0.,639.99999)
	var v:=clampf((z-MIN_CORNER.y)/STEP,0.,639.99999)
	var i:=floori(u)
	var j:=floori(v)
	var a:=u-i
	var b:=v-j
	var h1:=RASTER.get_pixel(i+1,j).r
	var h2:=RASTER.get_pixel(i,j+1).r
	if a+b<1.:
		var h:=RASTER.get_pixel(i,j).r
		return h+(h1-h)*a+(h2-h)*b
	var h3:=RASTER.get_pixel(i+1,j+1).r
	return h3+(h2-h3)*(1.-a)+(h1-h3)*(1.-b)

static func ground(p:Vector2,rise:=.0) -> Vector3:
	return Vector3(p.x,at(p.x,p.y)+rise,p.y)

static func in_lake(x:float,z:float) -> bool:
	return WET_AREA.has_point(Vector2(x,z)) and at(x,z)<WATER

