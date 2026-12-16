"""The retained living set. The same practical hearth also sits, scaled,
behind the hull opening. The aperture and co-moving lens agree at the cut."""
from studio import *
from props import props,place,setprop
from effluvia import blaze
ROOM='移动城堡内舱·可动.blend'
STOVE=['HearthStones','HearthBack','HearthHood','HearthCauldron','HearthTools','HearthKindling']
POWER='09 炉膛 · 等温面'
TRAY='11 柜台与生活痕迹'
ARC='08 天光与反光板'
COLD='afc7eb'
def weather_models(items):
 seen=set()
 for o in items.values():
  if o.type!='MESH':continue
  for m in o.data.materials:
   if m is None or m in seen:continue
   seen.add(m)
   h=m.name.split('-')[0]
   if not h.isdigit():continue
   t=int(h)
   nt=m.node_tree;shader=nt.nodes.get('Principled BSDF')
   if not shader:continue
   if t in (1,3,4,19,20,21,2,6,12,14,7,8,9):
    pattern,rep,tint,hgt,gain,mr,roughness,var={
     1:('wood_table_worn',(1.18,1.11,1.76),.82,.0031,.52,.02,.435,.25),
     2:('clay_plaster',.6,.56,.007,.48,.0,.765,.142),
     3:('rusty_metal_02',3.64,.6,.00068,.33,.858,.32,.182),
     4:('rust_coarse_01',2.72,.61,.0019,.66,.66,.488,.206),
     19:('rock_face_02',2.59,.86,.023,.773,0.,.81,.14),
     20:('brown_mud_rocks_01',2.1,.86,.022,.65,0.,.89,.13),
     21:('medieval_wood',1.26,.95,.006,.5,0.,.844,.154),
     14:('leather_red_02',2.04,.68,.0022,.51,0.,.64,.245)
    }.get(t,('denim_fabric',2.65,.64,.0028,.38,.0,.758,.141))
    color=list(m.diffuse_color)
    for link in list(shader.inputs['Base Color'].links):nt.links.remove(link)
    if t==1:
     if color[2]>color[0]*.59:pattern='medieval_wood';rep=(.77,.81,1.09);tint=.72
     color=[x*1.48 for x in color[:3]]+[1.]
    if t in (3,4):
     color=[x*.906 for x in color[:3]]+[1.]
     shader.inputs['Coat Weight'].default_value=.14
    if t in (6,7,8,9,12,14):
     shader.inputs['Sheen Weight'].default_value=.39
     shader.inputs['Sheen Roughness'].default_value=.61
    shader.inputs['Base Color'].default_value=color
    shader.inputs['Metallic'].default_value=mr;shader.inputs['Roughness'].default_value=roughness
    finish(m,pattern,rep,tint,hgt,gain,var)
   elif t==5:
    shader.inputs['Coat Weight'].default_value=.50;shader.inputs['Roughness'].default_value=.224
    shader.inputs['Coat Roughness'].default_value=.172
    uv=coord(nt,1.)
    n=noise(nt,uv,178,3,-812,357)
    bump=node(nt,'Bump',-229,-102);bump.inputs['Distance'].default_value=.00031;bump.inputs['Strength'].default_value=.205;connect(nt,n,bump,0,'Height');connect(nt,bump,shader,0,'Normal')
   elif t==10:
    shader.inputs['Emission Color'].default_value=col('ffac55')
    shader.inputs['Emission Strength'].default_value=4.
   elif t==0:
    shader.inputs['Roughness'].default_value=.581
   elif t>=32:
    shader.inputs['Roughness'].default_value=.604
    tx=next((n for n in nt.nodes if n.type=='TEX_IMAGE'),None)
    if tx:
     bump=node(nt,'Bump',-266,-280);bump.inputs['Distance'].default_value=.0016;bump.inputs['Strength'].default_value=.254
     connect(nt,tx,bump,0,'Height');connect(nt,bump,shader,0,'Normal')
def bed_of_coals():
 rs=random.Random(28171)
 base=aged('煤 · 压实的灰','231c19',.068,.78,'brown_mud_rocks_01',6.03,.6,.008,.55,.087)
 heat=mat('炽热木炭 · 裂隙','431410',.149,.751)
 nt=heat.node_tree;q=coord(nt,1.45)
 grain=noise(nt,q,4.31,5,-907,206,.53)
 burn=ramp(nt,grain,[(.264,'060303'),(.438,'1b0705'),(.539,'a42203'),(.594,'ff5d04'),(.74,'ffbd41')],-580,224)
 bs=nt.nodes.get('Principled BSDF');connect(nt,burn,bs,0,'Emission Color')
 bs.inputs['Emission Strength'].default_value=3.86
 bs.inputs['Subsurface Weight'].default_value=.097;bs.inputs['Subsurface Scale'].default_value=.008
 bn=node(nt,'Bump',-351,-23);bn.invert=True;bn.inputs['Strength'].default_value=.581;bn.inputs['Distance'].default_value=.021
 connect(nt,grain,bn,0,'Height');connect(nt,bn,bs,0,'Normal')
 for i in range(246):
  x=rs.uniform(.08,1.456);y=rs.uniform(4.68,5.456)
  z=.336+.062*(1.-.98*abs(x-.75))+.052*rs.uniform(0,1)
  s=rs.uniform(.016,.081)
  o=orb('半焦 · 木炭',(x,y,z),(s*rs.uniform(.62,1.42),s*.73,s*.54),heat if rs.random()<.57 else base,group=POWER,n=8,r=(rs.uniform(-.54,.54),rs.uniform(-.36,.36),rs.uniform(0,tau)))
  for v in o.data.vertices:v.co*=rs.uniform(.814,1.127)
 # Radial split bark and ember lines on the logs nearest the fire.
 bark=aged('硬薪 · 栎木','41322a',0,.847,'medieval_wood',(2.3,1.75,6.4),.83,.0044,.53,.126)
 for j,(ab,cd) in enumerate([((.245,4.81,.37),(1.226,4.985,.475)),((.54,5.305,.483),(1.21,4.804,.455)),((.339,5.322,.457),(.665,4.802,.516))]):
  a,b=V(ab),V(cd);r=.066-.008*j
  rod('乌木 · 阴面',a,b,r,bark,14,.005,group=POWER)
  for l in range(8):
   p=rs.uniform(.13,.47);q=rs.uniform(.36,.51);ang=rs.uniform(-1.,1.)
   ar=[tuple(a.lerp(b,p+q*k/8)+V((0,-r*cos(ang),r*sin(ang)))+V((0,rs.uniform(-.004,.004),rs.uniform(-.012,.012))))for k in range(9)]
   pipe('木炭 · 火线',ar,rs.uniform(.0014,.0058),heat,group=POWER,smooth=False,detail=1)
def ember_motion(start):
 rs=random.Random(142)
 ink=glow('浮动的火星','ff8b19',28.)
 for i in range(61):
  t0=rs.uniform(.0,13.12)
  x=rs.uniform(.22,1.219);y=rs.uniform(4.75,5.257)
  span=rs.uniform(.39,1.35);r=rs.uniform(.00074,.0046)
  shard=orb('热流 · 星火',(0,0,0),.001,ink,group=POWER,n=6)
  a=rs.uniform(-1.,1.);b=rs.uniform(-.21,.21)
  for k in range(9):
   u=k/8
   xy=V((x+b*u+.044*sin(a*4+u*7),y+.051*u+.028*cos(a*8+u*8),.513+u*span*(1.13-.266*u)))
   sc=r*max(0,sin(u*pi))**.59
   pose(shard,round(start+(t0+u*span)*24),xy,(a*u,.2*sin(a*5*u),0),(sc,sc,.64*sc+sc*(1-u)))
def stove(start,miniature=False):
 before=set(D.objects)
 items=loadset(ROOM,STOVE,'04 温炉 · 原木与砖石')
 weather_models(items)
 bed_of_coals()
 ember_motion(start)
 fire=blaze((.754,5.071,.428),start)
 if not miniature:fire.data.sequence_mode='REPEAT'
 companion()
 # Firebox wrap. The front remains open and the practical is in the same
 # local coordinates on both sides of the scale change.
 dark=aged('烟熏 · 赤陶砖','462e28',0,.871,'brick_wall_006',.88,.73,.008,.631,.226)
 wall=aged('灰泥 · 炉后','a6946d',0,.81,'clay_plaster',.83,.62,.006,.633,.08)
 if miniature:
  box('后罩',(.72,6.61,1.42),(4.03,.13,2.987),wall,.006,group=POWER)
  box('遮裙',(.72,4.44,-.068),(4.03,4.93,.135),dark,.001,group=POWER)
  box('烟道 · 上沿',(.72,4.43,2.916),(4.08,5.11,.021),dark,group=POWER)
  for side in [-1,1]:box('烟道 · 两翼',(.72+side*1.94,4.46,1.304),(.105,4.64,3.03),dark,group=POWER)
  light('炉身 · 窗光',(-.894,3.88,1.923),(.7,5.04,.97),63.,'ffb276',1.05,height=1.67)
  light('隔窗天色',(1.803,2.778,2.131),(.682,5.11,.87),31.,'a6bfd6',1.46)
 return list(set(D.objects)-before)
MATCH=V((.713,2.04,1.153))
TARGET=V((.72,5.092,.804))
SCALE=.118
def stove_in_window(pivot):
 # One-to-one transform between the moving window camera and shot 03.
 stage=obj('折叠空间 · 取景器',p=(0,0,0),r=(0,0,pi),parent=pivot,group=POWER)
 stage.scale=(SCALE,)*3
 anchor=obj('起居室 · 基准点',p=-MATCH,parent=stage,group=POWER)
 subset=stove(641,True)
 for o in subset:
  if o.parent is None:o.parent=anchor
  for fr,value in [(1,True),(639,True),(640,False)]:
   o.hide_render=value;o.keyframe_insert('hide_render',frame=fr)
  if o.type=='LIGHT':
   o.data.energy*=SCALE*SCALE
   if o.data.animation_data:
    for layer1 in o.data.animation_data.action.layers:
     for strip in layer1.strips:
      for bag in strip.channelbags:
       for fc in bag.fcurves:
        for key in fc.keyframe_points:
         key.co.y*=SCALE**2;key.handle_left.y*=SCALE**2;key.handle_right.y*=SCALE**2
   if o.data.type=='POINT':o.data.shadow_soft_size*=SCALE
 return stage


def companion():
 # Visible in both the co-moving window set and the full-size master.
 rs=random.Random(427)
 wood=aged('薪 · 木皮','704229',0,.653,'medieval_wood',1.96,.72,.006,.49,.17)
 steel=aged('壁炉铸铁','3b3029',.78,.46,'rusty_metal_02',2.16,.74,.0015,.52,.15)
 copper=aged('暖炉包铜','bc7954',.84,.352,'rusty_metal_02',1.98,.66,.0017,.42,.185)
 place('wicker_basket_01',(-.622,3.927,.003),.782,-.39,POWER)
 for i in range(7):
  x0=-.63+rs.uniform(-.188,.163)
  z=.246+.057*i
  rod('劈柴',(x0-.068,3.76,z),(x0+.079,4.19,z+rs.uniform(.044,.15)),.063,wood,10,.004,group=POWER)
 place('brass_pot_01',(2.193,4.024,.009),.465,.68,POWER)
 place('wooden_bucket_01',(-.934,3.36,.01),.367,.91,POWER)
 rod('炉边 · 长柄',(2.126,3.936,.04),(2.35,4.073,.834),.015,steel,14,.002,group=POWER)
 orb('防烫顶珠',(2.35,4.073,.834),.03,copper,group=POWER)
 for i in range(2):
  x0=-.74 if i==0 else 2.26
  rod('护火柱',(x0,4.42,.237),(x0,4.42,1.044),.019,steel,16,.002,group=POWER)
  ring('护火圈',(x0,4.42,.987),.035,.018,copper,group=POWER)
  orb('顶珠',(x0,4.42,1.057),.053,copper,group=POWER)
  rod('柱脚',(x0,4.42,.239),(x0,4.42,.297),.079,steel,16,.006,group=POWER)
  for j in range(3):
   ring('炉边 · 铜箍',(x0,4.42,.834+.042*j),.021,.005,copper,group=POWER,n=18,k=7)
 for j in range(97):
  x=rs.uniform(-.53,1.93);y=rs.uniform(3.46,4.32);s=rs.uniform(.003,.014)
  orb('炉灰 · 散落',(x,y,s*.45),(s*1.7,s,s*.53),wood if j%5 else steel,group=POWER,n=7)

