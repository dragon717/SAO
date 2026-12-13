extends Node3D

const Art = preload("res://scripts/world/art.gd")
const Highlands=preload("res://scripts/world/highlands.gd")
const SIZE := 128
const WATER_Y := -0.17
const ASH := Color(1, 0, 0)
const FROST := Color(0, 1, 0)
const BLOOM := Color(0, 0, 1)
var image := Image.create_empty(SIZE, SIZE, false, Image.FORMAT_RGBA8)
var texture: ImageTexture
var fires: Dictionary = {}
var moisture:Dictionary={}
var warm:Image
var warmth:ImageTexture
var hot_last:=false
var ice_tiles: Dictionary = {}
var dirty := false
var rng := RandomNumberGenerator.new()
var weather_time:=0.
var animated:Array[ShaderMaterial]=[]
var seedlings:MultiMeshInstance3D
const River=preload("res://scripts/world/river.gd")
var river:River
const Shoal=preload("res://scripts/world/shoal.gd")
var shoal:Shoal
const Reeds=preload("res://scripts/world/coast/ribbon_bed.gd")
var reeds:Reeds


static func stream_x(z: float) -> float:
	return 13.0 + 2.8 * sin(z * 0.13)

# Signed metres from the wetted edge. Positive points are on land.
# The bridge stays fixed. At its abutments the bank is less eroded.
static func river_width(z:float,side:float) -> float:
	var u:=z+side*9.3
	var variation:=.29*sin(u*.66)+.13*sin(1.83*u+.51)+.064*sin(u*4.72)+.032*sin(8.*u)
	return 2.49+variation*smoothstep(.9,3.,absf(z+4.8))

static func shore(x:float,z:float) -> float:
	var dx:=x-stream_x(z)
	return absf(dx)-river_width(z,signf(dx))

static func sand_width(z:float,side:float) -> float:
	return .80+.17*sin(z*1.7+side*3.)+.14*cos(z*.46+side*2.)+.44*maxf(0.,-side*sin(z*.13))

static func height_at(x: float, z: float) -> float:
	var edge:=shore(x,z)
	if edge<0.:
		return WATER_Y-.98*pow(smoothstep(0.,2.38,-edge),.82)
	return lerpf(WATER_Y,0.,smoothstep(0.,.91,edge))+Highlands.hills(x,z,edge)

func path_distance(x: float, z: float) -> float:
	return minf(absf(x - 1.8 * sin(z * 0.14)), absf(z + 4 + 1.35 * sin(x * 0.26)))

func update_embers() -> void:
	if not warm or (fires.is_empty() and not hot_last): return
	warm.fill(Color.BLACK)
	for c:Vector2i in fires:
		warm.set_pixelv(c,Color(smoothstep(.0,1.35,float(fires[c])),0.,0.))
	warmth.update(warm)
	hot_last=not fires.is_empty()

func generate() -> void:
	warm=Image.create_empty(SIZE,SIZE,false,Image.FORMAT_R8)
	warmth=ImageTexture.create_from_image(warm)
	image.fill(Color.BLACK)
	texture=ImageTexture.create_from_image(image)
	var scenery:Node3D=load("res://art/world/windward-scenery.scn").instantiate()
	add_child(scenery)
	rng.state=scenery.get_meta("rng_state")
	shoal=Shoal.new()
	shoal.name="RiverSchool"
	scenery.add_child(shoal)
	for node in scenery.find_children("*","GeometryInstance3D",true,false):
		var mat:=node.material_override as ShaderMaterial
		if not mat or mat in animated: continue
		if mat.shader in [preload("res://shaders/canopy.gdshader"),preload("res://shaders/pebble.gdshader"),preload("res://shaders/highlands.gdshader")]:
			animated.append(mat)
		if mat.shader in [preload("res://shaders/meadow.gdshader"),preload("res://shaders/water.gdshader"),preload("res://shaders/grass.gdshader")]:
			mat.set_shader_parameter("field",texture)
			animated.append(mat)
			if mat.shader==preload("res://shaders/meadow.gdshader"): mat.set_shader_parameter("heat",warmth)
			if mat.shader==preload("res://shaders/water.gdshader"):
				river=preload("res://scripts/world/river.gd").new()
				river.setup(self,mat)
			if not seedlings and mat.shader==preload("res://shaders/grass.gdshader") and not mat.get_shader_parameter("petals"):
				_sow_at_feet(node.multimesh.mesh,mat)

	reeds=Reeds.new()
	add_child(reeds)
	reeds.stream(self)

func _sow_at_feet(clump:Mesh,material:ShaderMaterial) -> void:
	var random:=RandomNumberGenerator.new()
	random.seed=1713
	var poses:=[]
	var colors:=[]
	for i in 240:
		var angle:=i*2.39996
		var r:=.14+sqrt(random.randf())*1.53
		var root:=Vector3(.2+cos(angle)*r,-.015,11.4+sin(angle)*r)
		var height:=random.randf_range(.22,.53)*(1.-.6*smoothstep(1.1,1.65,r))
		var basis:=Basis(Vector3.UP,random.randf()*TAU)*Basis.from_scale(Vector3(.74,height,.74))
		poses.append(Transform3D(basis,root))
		colors.append(Color("#4f9a57").lerp(Color("#bdde54"),random.randf()))
	var shoots:=material.duplicate() as ShaderMaterial
	shoots.set_shader_parameter("first_shoots",true)
	animated.append(shoots)
	seedlings=Art.instances(self,clump,poses,colors,shoots)
	seedlings.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func clear_floorboards(houses:Dictionary) -> void:
	# Read the actual GM transforms on entry. Clear just the two footprints,
	# without discarding the authored seed or changing the elemental field.
	for mat in animated:
		if mat.shader!=preload("res://shaders/grass.gdshader"):continue
		for key in houses:mat.set_shader_parameter(key,houses[key])

func advance_weather(dt:float,opening:float,evening:=0.,feet:=Vector3(0,-100,0),gust:=Vector4.ZERO) -> void:
	weather_time+=dt
	if shoal: shoal.swim(self,dt)
	for mat in animated:
		mat.set_shader_parameter("world_time",weather_time)
		mat.set_shader_parameter("opening",opening)
		mat.set_shader_parameter("evening",evening)
		if mat.shader==preload("res://shaders/grass.gdshader"):
			mat.set_shader_parameter("step_point",feet)
			mat.set_shader_parameter("gust",gust)

func generate_source() -> void:
	rng.seed = 717013
	image.fill(Color.BLACK)
	texture = ImageTexture.create_from_image(image)
	_ground()
	_grass()
	rng.state=-8693165578803020729 # original tree distribution independent of grass density
	_scenery()
	_floating_castle()

func _field_material(shader: Shader) -> ShaderMaterial:
	var m := ShaderMaterial.new()
	m.shader = shader
	m.set_shader_parameter("field", texture)
	return m

# Quads narrow near the stream. The same vertices form the collision mesh.
func _ground() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const ROWS:=384
	for row in ROWS+1:
		var z:=128.*row/ROWS-64.
		var mid:=stream_x(z)
		var columns:=PackedFloat32Array()
		for side:float in [-1.,1.]:
			var bank:=mid+river_width(z,side)*side
			var half_row:=PackedFloat32Array()
			for i in 11: half_row.append(lerpf(mid,bank,i*.1))
			for i in range(1,9): half_row.append(bank+side*i*.18)
			var start:=half_row[-1]
			var count:=64 if side<0. else 42
			for i in range(1,count+1): half_row.append(lerpf(start,side*64.,float(i)/count))
			if side<0.: half_row.reverse()
			else: half_row.remove_at(0)
			columns.append_array(half_row)
		var stride:=columns.size()
		for col in stride:
			var x:=columns[col]
			var distance:=shore(x,z)
			var grass:=smoothstep(.43,1.25,distance/sand_width(z,signf(x-mid)))
			var bed:=1.-smoothstep(-1.12,.19,distance)
			st.set_color(Color(grass,1.-grass-bed,bed))
			st.set_normal(Vector3(height_at(x-.08,z)-height_at(x+.08,z),.16,height_at(x,z-.08)-height_at(x,z+.08)).normalized())
			st.set_uv2(Vector2(x+64,z+64)/128.)
			st.add_vertex(Vector3(x,height_at(x,z),z))
			if row<ROWS and col<stride-1:
				var i:=row*stride+col
				for j in [i,i+1,i+stride,i+1,i+stride+1,i+stride]:
					st.add_index(j)
	var mesh := st.commit()
	var terrain := Art.model(self, mesh, Vector3.ZERO, _field_material(preload("res://shaders/meadow.gdshader")))
	terrain.create_trimesh_collision()
	var caustic:=_caustic_map()
	terrain.material_override.set_shader_parameter("caustic",caustic)
	st = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	# Parameterise the actual surface by the width of each bank. UV2 carries
	# depth and distance to shore, UV addresses the fixed physical wave grid.
	const COLUMNS:=40
	for row in 769:
		var z:=row/6.-64.
		var center:=stream_x(z)
		for col in COLUMNS+1:
			var u:=col/20.-1.
			var width:=river_width(z,signf(u))
			var x:=center+u*width
			st.set_uv(Vector2((u*width/.2+16.5)/33.,((z+64.)/.2+.5)/641.))
			st.set_uv2(Vector2(maxf(0.,WATER_Y-height_at(x,z)),(1.-absf(u))*width))
			st.set_normal(Vector3.UP)
			st.add_vertex(Vector3(x,WATER_Y,z))
			if row<768 and col<COLUMNS:
				var idx:=row*(COLUMNS+1)+col
				for j in [idx,idx+1,idx+41,idx+1,idx+42,idx+41]:
					st.add_index(j)
	var water:=_field_material(preload("res://shaders/water.gdshader"))
	water.set_shader_parameter("caustic",caustic)
	var sheet:=Art.model(self,st.commit(),Vector3.ZERO,water)
	sheet.name="River"
	sheet.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var bank_contact:=_pebbles(caustic)
	water.set_shader_parameter("bank_contact",bank_contact)
	terrain.material_override.set_shader_parameter("bank_contact",bank_contact)

# Four size classes share a single mesh and one draw per pass. The beaches
# include submerged stones, so the bed is legible through the shallow water.
func _pebbles(caustic:Texture2D) -> Texture2D:
	# Red stores contact shade, green marks boulders breaking the surface.
	var shade:=Image.create_empty(320,2560,false,Image.FORMAT_RG8)
	var random:=RandomNumberGenerator.new()
	random.seed=274823
	var poses:=[]
	var colors:=[]
	var radii:=[.046,.097,.17,.31]
	for patch in 160:
		var zc:=random.randf_range(-51.,51.)
		var side:float=1. if random.randf()<.5 else -1.
		var edge:=random.randf_range(-1.17,.46)
		if patch<5:
			zc=[3.84,1.32,-.65,-2.4,5.8][patch]
			side=[-1.,1.,1.,-1.,1.][patch]
			edge=[-.17,-.08,.16,-.31,.18][patch]
		if absf(zc+4.8)<1.7: continue
		var large:=random.randf()<.35 or patch<5
		for k in random.randi_range(6,17):
			var z:=zc+random.randfn(0.,.46)
			var dx:=edge+random.randfn(0.,.24)
			var x:=stream_x(z)+side*(river_width(z,side)+dx)
			var r:float=radii[3 if k==0 and large else random.randi_range(0,2)]*random.randf_range(.76,1.21)
			var y:=height_at(x,z)+r*.026
			var pos:=Vector3(x,y,z)
			var rot:=Vector3(random.randf_range(-.23,.23),random.randf()*TAU,random.randf_range(-.17,.17))
			var axes:=Vector3(1.17,.55,random.randf_range(.68,1.04))*r
			poses.append(Transform3D(Basis.from_euler(rot)*Basis.from_scale(axes),pos))
			var mx:=int((x-5.)*20.)
			var mz:=int((z+64.)*20.)
			var reach:=ceili(r*38.)
			var c:=cos(rot.y)
			var sn:=sin(rot.y)
			for iz in range(maxi(0,mz-reach),mini(2560,mz+reach+1)):
				for ix in range(maxi(0,mx-reach),mini(320,mx+reach+1)):
					var delta:=Vector2((ix+.5)*.05+5.-x,(iz+.5)*.05-64.-z)
					var local:=Vector2(delta.x*c-delta.y*sn,delta.y*c+delta.x*sn)
					var dist:=(local/Vector2(axes.x,axes.z)).length()
					var prior:=shade.get_pixel(ix,iz)
					var contact:=1.-smoothstep(.62,1.58,dist)
					var island:=1.-smoothstep(.6,1.44,dist)
					if y+axes.y<WATER_Y: island=0.
					shade.set_pixel(ix,iz,Color(maxf(prior.r,contact),maxf(prior.g,island),0))
			var tone:=random.randf_range(.22,.55)
			colors.append(Color(tone*.83,tone,tone*.89))
	# Split at bends, so a distant view of one bank never submits every pebble.
	var groups:={}
	for i in poses.size():
		var tile:=Vector2i(floori(poses[i].origin.z/12.),int(poses[i].basis.x.length()>.205))
		if not groups.has(tile): groups[tile]=[[],[]]
		groups[tile][0].append(poses[i])
		groups[tile][1].append(colors[i])
	var rock:=ShaderMaterial.new()
	rock.shader=preload("res://shaders/pebble.gdshader")
	rock.set_shader_parameter("caustic",caustic)
	for k in 2:
		var stone:=SphereMesh.new()
		stone.radial_segments=10 if k==0 else 16
		stone.rings=4 if k==0 else 7
		stone.radius=1.
		stone.height=2.
		for tile:Vector2i in groups:
			if tile.y!=k: continue
			var node:=Art.instances(self,stone,groups[tile][0],groups[tile][1],rock)
			node.visibility_range_end=19. if k==0 else 36.
			node.visibility_range_end_margin=1.
			if k==0: node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	shade.generate_mipmaps()
	return ImageTexture.create_from_image(shade)

# Seamless light network baked once. Adjacent Voronoi cells share a highlight.
func _caustic_map() -> Texture2D:
	const N:=256
	const CELLS:=9
	var img:=Image.create_empty(N,N,false,Image.FORMAT_L8)
	var random:=RandomNumberGenerator.new()
	random.seed=2208
	var sites:=PackedVector2Array()
	for i in CELLS*CELLS: sites.append(Vector2(random.randf(),random.randf()))
	for y in N:
		for x in N:
			var uv:=Vector2(x,y)/N
			var p:=uv*CELLS+Vector2(sin(uv.y*TAU*3.+sin(uv.x*TAU)),cos(uv.x*TAU*4.))*.18
			var base:=p.floor()
			var nearest:=5.
			var second:=5.
			for dy in range(-1,2):
				for dx in range(-1,2):
					var q:=base+Vector2(dx,dy)
					var site:=sites[posmod(int(q.y),CELLS)*CELLS+posmod(int(q.x),CELLS)]
					var d:=p.distance_squared_to(q+site)
					second=minf(second,maxf(nearest,d))
					nearest=minf(nearest,d)
			var line:=sqrt(second)-sqrt(nearest)
			var value:=.68*exp(-line*22.)+.32*exp(-line*5.)
			img.set_pixel(x,y,Color(value,value,value))
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)

# One curved ribbon per leaf. A single root carries colour, movement and magic.
func _clump(count:int,far:=false) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in count:
		var a:=i*2.399+.21*count
		var out:=Vector3(cos(a),0,sin(a))
		var side:=Vector3(-out.z,0,out.x)
		var length:=.75+.5*fposmod(1.36*(i+1)+.53*count,1.)
		var base:=out*(.035+.022*(i%3))
		var mid:=base+Vector3.UP*length*.59+out*.045
		var tip:=base+Vector3.UP*length+out*(.109+.037*(i%3))
		var w:=side*(.026+.008*(i%3))
		if far: w*=1.61
		var pts:=[base-w,base+w,mid+w*.75,mid-w*.75,tip]
		for n in ([0,1,4] if far else [0,1,2,0,2,3,3,2,4]):
			st.set_normal(Vector3.UP)
			st.add_vertex(pts[n])
	st.index()
	return st.commit()

func _grass() -> void:
	var blades:=[_clump(3),_clump(4),_clump(5)]
	var fields:={}
	var flower_patches:={}
	var bloom_patches:={}
	var flower_palette:=[Color("#afaaff"),Color("#ffefad"),Color("#ff8463"),Color("#fffbea")]
	for i in 89000:
		var x:=rng.randf_range(-46.,46.)
		var z:=rng.randf_range(-44.,43.)
		if Vector2(x+2.05,z-7.75).length_squared()<.65: continue
		var sand:=shore(x,z)/sand_width(z,signf(x-stream_x(z)))
		var road:=path_distance(x,z)
		if sand<rng.randf_range(.62,1.18) or road<rng.randf_range(.8,1.42): continue
		var density:=.5+.25*sin(.86*x+.55*z)+.25*cos(1.21*z-.14*x)
		var fringe:=smoothstep(.62,1.68,sand)*smoothstep(.77,1.69,road)
		var y:=height_at(x,z)
		var alpine:=smoothstep(5.,12.,y)
		var h:=(.27+density*.22)*rng.randf_range(.75,1.25)*lerpf(.28,1.,fringe)*(1.-.54*alpine)
		var basis:=Basis(Vector3.UP,rng.randf()*TAU)*Basis.from_scale(Vector3(1.,h,1.))
		var tile:=Vector2i(floori((x+46.)/11.5),floori((z+44.)/10.875))
		var patch:=Vector2i(tile.x>>1,tile.y>>1)
		if not fields.has(tile): fields[tile]=[[],[]]
		fields[tile][0].append(Transform3D(basis,Vector3(x,y-.022,z)))
		var tint:=Color("#45934e").lerp(Color("#b0cf42"),.49*density+rng.randf()*.42)
		tint.h+=rng.randf_range(-6.,6.)/360.
		tint=tint.lerp(Color("#bead56"),alpine*.64)
		fields[tile][1].append(tint)
		if fringe>.55 and i%5==0 and sin(x*.88+z*.36)+cos(z*1.06-x*.24)>.65:
			var w:=rng.randf_range(.043,.091)
			if not flower_patches.has(patch): flower_patches[patch]=[[],[]]
			flower_patches[patch][0].append(Transform3D(Basis(Vector3.UP,rng.randf()*TAU)*Basis.from_scale(Vector3(w,h+.09,w)),Vector3(x,y,z)))
			flower_patches[patch][1].append(flower_palette[posmod(floori(x*.19+sin(z*.34))+int(i%13==0),4)])
		if i%7==0:
			if not bloom_patches.has(patch): bloom_patches[patch]=[[],[]]
			bloom_patches[patch][0].append(Transform3D(Basis(Vector3.UP,rng.randf()*TAU)*Basis.from_scale(Vector3(.12,h+.23,.12)),Vector3(x,y,z)))
			bloom_patches[patch][1].append(flower_palette[i%4])
	var m:=_field_material(preload("res://shaders/grass.gdshader"))
	var skyline:=_clump(3,true)
	for tile:Vector2i in fields:
		var node:=Art.instances(self,blades[(tile.x+tile.y*2)%3],fields[tile][0],fields[tile][1],m)
		node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		node.extra_cull_margin=.41
		node.visibility_range_end=15.
		var layer:=Art.instances(self,skyline,fields[tile][0].slice(0,fields[tile][0].size(),2),fields[tile][1].slice(0,fields[tile][1].size(),2),m)
		layer.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		layer.visibility_range_begin=15.
		layer.visibility_range_end=39.
		layer.visibility_range_end_margin=1.5
		layer.extra_cull_margin=.41
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 5:
		var a:=Vector3(cos(i*TAU/5),0,sin(i*TAU/5))
		var b:=Vector3(-a.z,0,a.x)
		var root:=Vector3.UP*.89
		var mid:=root+a*.61+Vector3.UP*.034
		var tip:=root+a*.96+Vector3.UP*.067
		for v in [root,mid+b*.34,mid-b*.34,mid-b*.34,mid+b*.34,tip+b*.2,tip+b*.2,tip-b*.2,mid-b*.34]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
	for v in [Vector3(-.046,0,0),Vector3(.046,0,0),Vector3(.02,.93,0),Vector3(0,0,-.046),Vector3(0,0,.046),Vector3(0,.93,0)]:
		st.set_normal(Vector3.UP)
		st.add_vertex(v)
	st.index()
	var flowers:=st.commit()
	var flower_mat:=_field_material(preload("res://shaders/grass.gdshader"))
	flower_mat.set_shader_parameter("petals",true)
	var grown:=flower_mat.duplicate() as ShaderMaterial
	grown.set_shader_parameter("bloom_only",true)
	for patches:Dictionary in [flower_patches,bloom_patches]:
		var planting:bool=is_same(patches,bloom_patches)
		for item:Array in patches.values():
			var node:=Art.instances(self,flowers,item[0],item[1],grown if planting else flower_mat)
			node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			node.visibility_range_end=30.
			node.visibility_range_end_margin=1.5

# The cards have a real world orientation. No per-eye billboard rotation.
func _foliage(fir:bool) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for k in 3:
		var angle:=PI*k/3.
		var axis:=Vector3(cos(angle),0,sin(angle))
		var rise:=Vector3.UP
		if not fir:
			rise=rise.rotated(axis,[.27,-.42,1.18][k])
		for uv:Vector2 in [Vector2.ZERO,Vector2.RIGHT,Vector2.ONE,Vector2.ZERO,Vector2.ONE,Vector2.DOWN]:
			var up:=1.-uv.y
			var tint:=lerpf(1.,.78,up) if fir else lerpf(.67,1.,up)
			st.set_color(Color(tint,tint,tint))
			st.set_normal(Vector3.UP)
			st.set_uv(uv)
			var dx:=(uv.x-(.481 if fir else .5))*(1. if k%2==0 else -1.)
			st.add_vertex(axis*dx+rise*(up-(.0 if fir else .5)))
	return st.commit()

func _scenery() -> void:
	var bark := Art.material(Color("#70543e"))
	var firs:=[]
	var fir_colors:=[]
	var leaves: Array = []
	var leaf_colors: Array = []
	var trunks: Array = []
	var trunk_colors: Array = []
	var landmark := Vector2(-16,-8)
	var tree_positions := [Vector2(-16,-8),Vector2(14,-16),Vector2(-14,5),Vector2(18,1),Vector2(-4,-22)]
	for i in 218:
		var p := Vector2(rng.randf_range(-59,59),rng.randf_range(-56,56))
		if p.length()>23 and absf(p.x-stream_x(p.y))>3.2 and path_distance(p.x,p.y)>1.6:
			tree_positions.append(p)
	for p: Vector2 in tree_positions:
		var root := Vector3(p.x,height_at(p.x,p.y),p.y)
		if root.y>8.3 or Highlands.crag(p.x,p.y): continue
		var ancient := p==landmark
		var near_water := absf(p.x-stream_x(p.y))<8.
		var h := 9.2 if ancient else rng.randf_range(3.8,6.8)*(1.-.32*smoothstep(4.,8.,root.y))
		var fir:=root.y>3.9 or near_water or (not ancient and p.length()>23 and sin(p.y*.3+p.x*.7)>.02)
		var spread := .52 if ancient else .39
		var bark_radius := h*(.087 if ancient else (.031 if fir else .05))
		var trunk_h:=h*(.48 if fir else 1.)
		trunks.append(Transform3D(Basis.from_scale(Vector3(bark_radius,trunk_h+.06,bark_radius)),root+Vector3.UP*(trunk_h*.5-.04)))
		trunk_colors.append(Color.WHITE)
		# Nearby trunks stop the player and the camera.
		if maxf(absf(p.x),absf(p.y))<53.:
			var body := StaticBody3D.new()
			body.position = root+Vector3.UP*h*.5
			var shape := CylinderShape3D.new()
			shape.height = h
			shape.radius = bark_radius*.85
			var collision := CollisionShape3D.new()
			collision.shape = shape
			body.add_child(collision)
			add_child(body)
		if fir:
			var w:=h*rng.randf_range(.57,.81)
			var orientation:=Basis(Vector3.UP,rng.randf()*TAU)*Basis.from_scale(Vector3(w,h*1.32,w))
			firs.append(Transform3D(orientation,root-Vector3.UP*.037))
			fir_colors.append(Color("#a6ccbc").lerp(Color("#f7fcdb"),rng.randf()))
			continue
		var limbs := 16 if ancient else 8
		var rotation_offset := rng.randf()*TAU
		for k in limbs:
			var angle := rotation_offset+k*2.399+rng.randf_range(-.21,.21)
			var tier := float(k)/(limbs-1)
			var outward := Vector3(cos(angle),0,sin(angle))
			var base := root+Vector3.UP*h*lerpf(.36,.85,tier)
			var crown := base+outward*h*spread*(1.-tier*.65)+Vector3.UP*h*(.26+.16*tier)
			var elbow := base.lerp(crown,.53)+outward*h*.06
			for segment in [[base,elbow,.39],[elbow,crown,.23]]:
				var axis: Vector3 = segment[1]-segment[0]
				var radius: float = bark_radius*segment[2]
				var basis := Basis(Quaternion(Vector3.UP,axis.normalized()))*Basis.from_scale(Vector3(radius,axis.length(),radius))
				trunks.append(Transform3D(basis,(segment[0]+segment[1])*.5))
				trunk_colors.append(Color.WHITE)
			var r := h*rng.randf_range(.20,.28)
			var scale_leaf := Vector3(r*3.12,r*1.75,r*3.12)
			leaves.append(Transform3D(Basis(Vector3.UP,angle)*Basis.from_scale(scale_leaf),crown))
			var shade:=Color("#6caca9")
			var light:=Color("#fffbca") if ancient else Color("#e9f6d0")
			leaf_colors.append(shade.lerp(light,.13+.64*tier+rng.randf()*.19))
	var trunk := CylinderMesh.new()
	trunk.top_radius = .56
	trunk.bottom_radius = 1.0
	trunk.height = 1
	trunk.radial_segments = 7
	trunk.rings = 0
	Art.instances(self,trunk,trunks,trunk_colors,bark)
	for conifer:bool in [false,true]:
		var mat:=ShaderMaterial.new()
		mat.shader=preload("res://shaders/canopy.gdshader")
		mat.set_shader_parameter("fir",conifer)
		mat.set_shader_parameter("foliage",preload("res://art/world/wind-fir.png") if conifer else preload("res://art/world/elm.png"))
		var grove:=Art.instances(self,_foliage(conifer),firs if conifer else leaves,fir_colors if conifer else leaf_colors,mat)
		grove.name="Firs" if conifer else "Canopy"
	Highlands.build(self)

func _floating_castle() -> void:
	var castle := Node3D.new()
	add_child(castle)
	castle.position = Vector3(13,33,-119)
	castle.scale=Vector3(1.32,1.31,1.32)
	castle.rotation.y = .26
	var lower := Art.material(Color("#4d6267"))
	var stone := Art.material(Color("#e0d8b9"))
	var lawn := Art.material(Color("#81a68a"))
	var roof := Art.material(Color("#357596"),.18)
	Art.spindle(castle,Vector3(0,-2.8,0),14.8,3.2,5.8,lower,24)
	for k in 22:
		var a:=TAU*k/22
		var radial:=rng.randf_range(7.,12.)
		var rock:=Art.gem(castle,Vector3(cos(a)*radial,-2.2-rng.randf(),sin(a)*radial),Vector3(2.7,rng.randf_range(2.6,4.5),2.5),lower)
		rock.rotation.z=sin(a)*.22
	for i in 6:
		var r := 15.2-i*2.05
		var y := i*1.7
		Art.spindle(castle,Vector3(0,y,0),r-.8,r,1.25,stone,32)
		Art.spindle(castle,Vector3(0,y+.72,0),r-.85,r-.42,.24,lawn,32)
		for k in 8:
			var a := TAU*k/8+i*.4
			var p := Vector3(cos(a)*(r-1.1),y+.98,sin(a)*(r-1.1))
			Art.spindle(castle,p,.27,.4,1.45,stone)
			Art.spindle(castle,p+Vector3.UP*1.25,0,.49,1.5,roof)
	Art.spindle(castle,Vector3(0,11,0),.85,1.6,5.4,stone)
	Art.spindle(castle,Vector3(0,15,0),0,1.1,4.9,roof)
	var copper:=Art.material(Color("#b35943"))
	var lights:=Art.material(Color("#ffca72"),.1,.34)
	# Keep the silhouette readable from below as well as level with the towers.
	for k in 49:
		var a:=TAU*(k+.02)/49.
		var axis:=Vector3(cos(a),0,sin(a))
		var base:=axis*14.67
		var height:=rng.randf_range(1.8,4.4)
		if k%6==0: height*=1.88
		Art.spindle(castle,base+Vector3.UP*(height*.5-.36),.47,.61,height,stone,7)
		Art.spindle(castle,base+Vector3.UP*(height+.59),.01,.72,1.98,copper if k%4==1 else roof,7)
		Art.box(castle,base+axis*.49+Vector3.UP*(height-.94),Vector3(.3,.53,.3),lights)
		if k%3!=0:
			var depth:=rng.randf_range(1.6,5.8)
			Art.spindle(castle,base*.89-Vector3.UP*(depth*.5+.55),.75,0.,depth,lower,6)
	for i in 36:
		var angle:=TAU*i/36.
		var at:=Vector3(cos(angle)*15.26,.05,sin(angle)*15.26)
		var rail:=Art.box(castle,at,Vector3(.33,.28,2.83),copper)
		rail.rotation.y=-angle
	# Far architecture never breaks or needs local material coordinates.
	var batches:={}
	for node:MeshInstance3D in castle.get_children():
		var surface:Material=node.material_override
		if not batches.has(surface): batches[surface]=SurfaceTool.new()
		batches[surface].append_from(node.mesh,0,node.transform)
		node.free()
	for surface:Material in batches:
		var merged:=Art.model(castle,batches[surface].commit(),Vector3.ZERO,surface)
		merged.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func cell_at(pos: Vector3) -> Vector2i:
	return Vector2i(floori(pos.x)+64,floori(pos.z)+64)

func soak(pos:Vector3,radius:float) -> void:
	var center:=cell_at(pos)
	var reach:=ceili(radius)
	for y in range(-reach,reach+1):
		for x in range(-reach,reach+1):
			var cell:=center+Vector2i(x,y)
			if Vector2(x,y).length()>radius or not Rect2i(0,0,SIZE,SIZE).has_point(cell): continue
			var pigment:=image.get_pixelv(cell)
			fires.erase(cell)
			if pigment.g>.5: continue
			moisture[cell]=7.
			pigment.a=0.
			image.set_pixelv(cell,pigment)
			dirty=true

func paint(pos: Vector3, radius: float, state: Color, ignite := false) -> void:
	var center := cell_at(pos)
	var reach := ceili(radius)
	for dy in range(-reach,reach+1):
		for dx in range(-reach,reach+1):
			var cell := center+Vector2i(dx,dy)
			if Vector2(dx,dy).length() > radius or not Rect2i(0,0,SIZE,SIZE).has_point(cell):
				continue
			if ignite and moisture.has(cell):
				moisture[cell]=maxf(0.,moisture[cell]-3.)
				continue
			if state.g>.5: moisture.erase(cell)
			var in_river := river!=null and shore(cell.x-63.5,cell.y-63.5)<0.
			if ignite and in_river:
				set_cell(cell,Color.BLACK)
				continue
			set_cell(cell,state)
			if ignite:
				fires[cell] = 2.4+rng.randf()*2.1

func set_cell(cell: Vector2i, value: Color) -> void:
	fires.erase(cell)
	if image.get_pixelv(cell).is_equal_approx(value):
		return
	image.set_pixelv(cell,value)
	dirty = true
	var p := Vector3(cell.x-63.5,WATER_Y-.08,cell.y-63.5)
	if value.g>.5 and height_at(p.x,p.z)<WATER_Y and not ice_tiles.has(cell):
		if river: river.freeze_cell(self,cell,true)
		var body := StaticBody3D.new()
		body.position = p
		var s := BoxShape3D.new()
		s.size = Vector3(1,.17,1)
		var c := CollisionShape3D.new()
		c.shape = s
		body.add_child(c)
		add_child(body)
		ice_tiles[cell] = body
	elif value.g<.5 and ice_tiles.has(cell):
		if river: river.freeze_cell(self,cell,false)
		ice_tiles[cell].queue_free()
		ice_tiles.erase(cell)

func tick_fire(dt: float) -> Array:
	for cell:Vector2i in moisture.keys():
		moisture[cell]=maxf(0.,moisture[cell]-dt)
		var tint:=image.get_pixelv(cell)
		tint.a=1.-moisture[cell]/7.
		image.set_pixelv(cell,tint)
		dirty=true
		if moisture[cell]<=0.: moisture.erase(cell)
	var embers: Array = []
	var spread: Array = []
	for cell: Vector2i in fires.keys():
		fires[cell] -= dt
		if fires[cell] <= 0:
			fires.erase(cell)
		else:
			var pos := Vector3(cell.x-63.5,0,cell.y-63.5)
			pos.y = height_at(pos.x,pos.z)
			if rng.randf()<.22 and embers.size()<36:
				embers.append(pos)
			if rng.randf()<.075 and fires.size()<110:
				var next := cell+Vector2i([Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN][rng.randi_range(0,3)])
				if Rect2i(0,0,SIZE,SIZE).has_point(next) and image.get_pixelv(next).r<.5 and not moisture.has(next) and (not river or shore(next.x-63.5,next.y-63.5)>0.) and image.get_pixelv(next).g<.5:
					spread.append(next)
	for c: Vector2i in spread:
		set_cell(c,ASH)
		fires[c]=2.7
	return embers

func refresh_texture() -> void:
	if dirty:
		texture.update(image)
		dirty = false

func restore_snapshot(pixels: PackedByteArray, fire_state: Dictionary) -> void:
	var restored:=Image.create_from_data(SIZE,SIZE,false,Image.FORMAT_RGBA8,pixels)
	for c: Vector2i in ice_tiles.keys():
		if restored.get_pixelv(c).g<.5:
			set_cell(c,Color.BLACK)
	for z in SIZE:
		var x_center:=floori(stream_x(z-63.5))+64
		for x in range(x_center-3,x_center+4):
			var c:=Vector2i(x,z)
			if restored.get_pixelv(c).g>.5 and not ice_tiles.has(c):
				set_cell(c,FROST)
	image=restored
	fires=fire_state.duplicate()
	dirty=true
	refresh_texture()
