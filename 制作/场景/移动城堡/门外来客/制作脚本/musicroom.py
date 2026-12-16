"""Bedroom, old brass orrery and suspended silk. Work in the existing
upstairs coordinates. The aperture at the right leads into the last set."""
from studio import *
from cabin import ROOM,weather_models
from props import props,place,setprop
from guest import book
G='11 护符与星盘'
H='12 线 · 琥珀与玻璃'
def materials():
 return (aged('黄道仪 · 老黄铜','ce934b',.914,.305,'rusty_metal_02',4.49,.627,.000411,.31,.22),
 aged('金 · 镶边','dfbb71',.951,.212,'fine_grained_wood',8,.269,.00013,.186,.124),
 aged('珐琅 · 蓝绿','145051',.46,.284,'green_metal_rust',4,.464,.000425,.417,.211,.58),
 aged('鎏铜 · 乌黑','442923',.851,.436,'rust_coarse_01',2.36,.64,.00214,.524,.198),
 aged('穗 · 丝绸','8b3121',.01,.523,'denim_fabric',3.43,.43,.0028,.352))
def jewel(name,p,r,m,parent,sides=11,angle=0.):
 h=[(.29,-1.18),(.77,-.61),(1.,-.14),(.97,.277),(.607,.79),(.292,1.11)]
 vs=[];fs=[]
 for j,(size,z) in enumerate(h):
  for i in range(sides):
   a=tau*i/sides+angle+pi/sides*(j%2)
   vs.append((size*r*cos(a),size*r*sin(a),z*r))
   if j>0:
    v=j*sides+i;w=j*sides+(i+1)%sides
    fs.extend([(v-sides,w-sides,w),(v-sides,w,v)] if j%2==0 else [(v-sides,w-sides,v),(v,w-sides,w)])
 fs.extend([tuple(range(sides-1,-1,-1)),tuple(range(sides*5,sides*6))])
 return mesh(name,vs,fs,m,p,parent=parent,group=G)
def amulet(early=False):
 brass,gold,green,iron,silk=materials()
 gem=mat('秘色 · 露石','35837b',.185,.113,.53,.49,.074)
 red=mat('宝石 · 红榴','9c1724',.09,.136,.63,.47,.019)
 pale=mat('碎星 · 珍珠','ffdda1',.216,.188,.396,.03,.148)
 thread=aged('绳索 · 丝线','a96c3e',.1,.482,'brown_leather',3,.62,.00091,.353)
 # The large pendant hangs from a collar on the ceiling rail.
 rail_x=.154;rail_y=-1.527;rail_z=6.59
 rod('楣梁 · 星轨',(rail_x,-.21,rail_z),(rail_x,-4.872,rail_z),.027,iron,24,.004,group=G)
 for y in [-.318,-1.531,-2.784,-4.663]:
  rod('顶座',(rail_x,y,rail_z),(rail_x,y,6.80),.029,brass,22,.005,group=G)
  ring('挂钩',(rail_x,y,rail_z),.037,.009,gold,(pi/2,0,0),group=G,n=26)
 root=obj('坠饰 · 悬点',p=(rail_x,rail_y,rail_z),group=G)
 height=1.263
 rod('绞线',(0,0,-.022),(0,0,-height+.137),.00191,thread,12,0,root,G)
 for j in range(54):
  if j%7==0:ring('盘花绳',(0,0,-.071-.019*j),.0068,.00184,brass,parent=root,group=G,n=20)
  orb('串珠',(0,0,-.065-.019*j),(.006,.006,.008),pale if j%3==2 else gold,root,G,14)
 ring('吊芯',(0,0,-height+.134),.016,.0038,brass,(0,pi/2,0),root,G,32)
 disc=obj('星盘 · 双轴',p=(0,0,-height),r=(pi/2,0,-pi/2),parent=root,group=G)
 for r,z,w,m in [(.124,0,.0048,brass),(.114,.002,.0018,gold),(.104,-.003,.0037,green),(.095,0,.0017,iron),(.073,0,.003,gold),(.04,.005,.0019,brass)]:
  ring('星历 · 分度',(0,0,z),r,w,m,parent=disc,group=G,n=98,k=9)
 for j in range(72):
  a=tau*j/72;v=V((cos(a),sin(a),0))
  if j%6==0:
   rod('宫界',v*.073,v*.124,.00195,brass,10,.0004,disc,G)
   orb('星位',v*.104+Z*.001,.0062,red if j%12==0 else pale,disc,G,16)
  else:rod('分线',v*.114,v*(.124 if j%2==0 else .12),.00072,gold,7,0,disc,G)
 for j in range(6):
  a=tau*j/6;v=V((cos(a),sin(a),0))
  pipe('金丝花楹',[v*.034+Z*.001,v*.054+Z*.003,(v*.065+V((-v.y,v.x,0))*.016),(v*.061+V((-v.y,v.x,0))*.028),v*.042+V((-v.y,v.x,0))*.031+Z*.005],.00143,brass,disc,G)
  orb('冰片',v*.039+Z*.011,.0047,pale,disc,G,n=12)
 for j in range(4):
  q=ring('浑仪 · 交轨',(0,0,0),.069-j*.005,.00175,gold if j%2 else green,parent=disc,group=G,n=88)
  for f in range(-4,254,6):pose(q,f,r=(.7*cos(j*1.36+f*.018),.81*sin(j*1.395+f*.013),.55*j+f*.014))
 obj1=jewel('抛光祖母绿',(0,0,.005),.0358,gem,disc,13)
 for f in range(-4,248,4):
  t=f/FPS
  pose(obj1,f,r=(.63+t*.132,.16*sin(t),t*.063))
  pose(root,f,r=(.028*sin(3.373*t+.52)+.008*sin(1.4*t),.025*cos(2.75*t)+.011*cos(.81*t),.103*sin(t*1.19)))
 for i in [-1,0,1]:
  end=V((.044*i,-.116+.004*abs(i),0));h=.10 if i else .162
  rod('悬针',end,end-Y*h,.00126,brass,9,0,disc,G)
  jewel('坠珠',end-Y*h,.013,red if i else gem,disc,9)
 for i in range(33):
  u=i/32;ang=i*2.3999
  path=[(cos(ang)*.005,-.306,sin(ang)*.005),(cos(ang)*.008,-.349,sin(ang)*.008),(.006+cos(ang)*.021,-.431+.009*sin(i*.73),sin(ang)*.021)]
  pipe('流苏 · 单股',path,.00094,silk if i%4 else gold,disc,G,detail=1)
def treasure():
 brass,gold,green,iron,silk=materials()
 colors=['1b796a','9a4630','294675','572854','8e8259','e6ab67','8a1931','6e975b']
 stones=[mat('石 · '+q,q,.2,.186,.42,.27,.058) for q in colors]
 oldpearl=mat('淡水珠','d3bf89',.148,.227,.291)
 rs=random.Random(389)
 for i in range(33):
  x=rs.uniform(.83,2.51);y=rs.uniform(-1.08,-.502) if i%2 else rs.uniform(-3.921,-3.39)
  length=rs.uniform(.521,1.92);r=rs.uniform(.021,.068)
  o=obj('护身符 · 悬点',p=(x,y,6.766),group=H)
  rod('编绳',(0,0,0),(0,0,-length),.00221,brass if i%3 else silk,9,0,o,H)
  for j in range(6+i%7):
   t=rs.uniform(.087,.922);s=rs.uniform(.0041,.0144)
   orb('串珠 · 护身符',(0,0,-length*t),(s,s,s*1.3),rs.choice(stones) if j%3==0 else oldpearl,o,H,12)
  ring('花托',(0,0,-length),r*.45,r*.064,gold,parent=o,group=H,n=23)
  if i%3:
   a=jewel('护身石',(0,0,-length-r),r,rs.choice(stones),o,sides=rs.randint(7,11));a.scale.z=1.31
   ring('托圈',(0,0,-length-r),r*1.53,.0028,gold,(0,pi*.5,rs.uniform(-1.,1.)),o,H,n=35)
  else:
   ring('月相',(0,0,-length-r),r,.0052,brass,(0,pi/2,rs.uniform(-.43,.43)),o,H,n=37)
   orb('内珠',(0,0,-length-r),r*.74,rs.choice(stones),o,H,14)
  for fr in range(-7,244,7):
   t=fr/FPS;w=sqrt(9.81/length)
   pose(o,fr,r=(.045*sin(t*w+i*1.141),.018*cos(t*w+.47*i),.11*sin(2*t+.415*i)))
 # Slack strings from peg to peg. Beads and chains share the same arc.
 for i in range(6):
  x=1.61+.132*i;lo=-3.72-.025*i;hi=-.762+.022*i;z=6.647-.033*i
  d=rs.uniform(.281,.75)
  def pos(t):return (x+.042*cos(t*7+i),mix(lo,hi,t),z-d*4*t*(1-t))
  for t in [0,1]:
   p=V(pos(t));rod('吊杆',p,(p.x,p.y,6.824),.0064,brass,8,0,group=H)
  pipe('绕梁 · 金绳',[pos(j/20) for j in range(21)],.0034,silk if i%2 else brass,group=H)
  for j in range(47):
   t=(j+.5)/47
   size=rs.uniform(.009,.021)
   orb('护符 · 垂珠',pos(t),size,rs.choice(stones)if j%3 else gold,group=H,n=11)
   if j%9==0:
    p=V(pos(t));rod('枝梗',p,p-Z*.135,.00189,gold,8,0,group=H)
    jewel('月长石',p-Z*.16,.038,rs.choice(stones),None)
 book((.222,-2.04,3.497),.316,.246,.045,'894126',.167)
 book((.246,-2.044,3.543),.295,.214,.041,'195554',-.027)
 place('brass_diya_lantern',(.753,-3.593,3.492),.326,.87,H)
 place('vintage_oil_lamp',(-.95,-.49,3.479),.412,.63,H)
 place('brass_vase_04',(1.664,-3.861,3.47),.41,.171,H)
 place('brass_pot_02',(1.162,-3.892,3.47),.292,.86,H)
 place('binder_notebook',(.438,-3.23,3.487),.296,.312,H)
def moon():
 names=['Attic','UpperWalls','MoonRoom','Canopy','Nightstands','MoonHead','MoonCabinet','MoonTreasury','MoveQuilt0','MoveHeadrest0','MoveHeadrest1','MoveLetter','Scholar','ScholarSewingChest','MoveMoon','MovePage0','MovePage1','Gallery','Casings','MoveCurtain4L','MoveCurtain4R','MoveMoonPlush','WallCords']
 items=loadset(ROOM,names,'01 原内舱 · 二层')
 weather_models(items)
 return items
def upper_light():
 light('床头 · 玻璃罩',(2.213,-.807,4.93),None,11.5,'ffab60',.16,'POINT')
 light('床头 · 读书灯',(2.406,-3.422,4.92),None,16.1,'ffbc79',.113,'POINT')
 light('五斗橱 · 反射',(-1.054,-2.44,5.12),(2.19,-1.7,4.459),48.,'ffcc88',.95,height=1.74)
 light('山窗 · 微蓝',(.368,-4.711,5.576),(.279,-.61,5.43),137.,'bed7fb',2.324,height=1.42)
 light('定向 · 逆光',(3.01,-6.724,7.5),(-.52,-1,4.67),2.21,'ffe5b6',.108,'SUN')
 light('针尖 · 烛火',(-.123,-1.108,5.76),(.1,-1.52,5.26),2.31,'ffdeba',.087,height=.362)
def keylines():
 cut('第一束光 · 宝石',1,True)
 for f in range(1,154):
  t=(f-1)/24
  v=inter(t,[(0.,-.584,-1.498,5.307,.145,-1.503,5.313,65.,.54,4.83,.28),
    (.641,-.655,-1.523,5.336,.121,-1.532,5.305,61.,.793,4.17,.09),
    (1.873,-.791,-1.755,5.336,.148,-1.553,5.276,52.,.967,4.01,-1.38),
    (2.831,-.971,-2.135,5.188,.732,-1.807,5.142,41.,1.428,3.717,-1.12),
    (4.026,-1.135,-2.246,5.008,1.927,-2.123,4.97,33.,2.84,3.64,-.52),
    (5.195,-1.058,-1.796,4.954,2.204,-2.333,5.019,28.,3.45,4.52,.593),
    (6.47,-.819,-1.151,4.872,1.928,-2.856,4.926,26.83,3.19,4.67,.821)])
  cam(f,v[:3],v[3:6],v[6],v[7],v[8],v[9],.53+t*.158)
 cut('余光 · 床幔',154)
 for f in range(154,229):
  follow([(6.375,.472,-1.812,4.619,2.113,-3.041,4.951,43.,1.969,2.831,-1.2),
   (7.9,.623,-2.298,4.752,2.162,-3.564,5.016,41.,1.841,2.916,.13),
   (9.5,.535,-2.834,4.873,1.156,-4.441,5.066,39.,1.84,3.026,1.03)],f,shake=.74)
 for f,e in [(1,1.72),(9,-.09),(24,-.576),(127,-.48),(225,-.36)]:
  S.view_settings.exposure=e;S.view_settings.keyframe_insert('exposure',frame=f)

