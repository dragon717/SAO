"""The room-scale side of the exterior portal and the self-actuating camera."""
import os,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
studio.reset('03 · 谁在看谁',19.5,32,-.65)
from studio import *
from cabin import *
from guest import atelier,CENTER,LAB
from props import place
def room():
 world(ASSETS/'alps_field/2k.hdr',.79,-.81)
 selected=['Parquet','GreatRoom','LiftLobby','MoveEntry','Stair','StairPantry','StairPottery','Hutch','HutchGlass','ClockDrawers','WindowSeat','ChartDesk','Breakfast','MoveToast','MoveToastB','MoveCoffee','MoveCoffeeFill','MoveCeylon','MoveCeylonFill','MoveRunner','MoveBread0','MoveBread1','MoveBread2','MoveBread3','MoveBread4','MoveSlice','MoveSliceB','MoveBlanket','SharePlate','Casings','WallCords','Attic']
 selected+=['MoveSash'+str(j)+k for j in range(3) for k in 'LR']+['MoveCurtain'+str(j)+k for j in range(4)for k in 'LR']
 selected+=['MoveSetteeBack','MoveSetteeSeat']+['MoveSetteePillow'+str(j)for j in range(4)]
 items=loadset(ROOM,selected,'01 原内舱 · 客厅');weather_models(items)
 # The reference drawbridge foyer and all moveable sashes keep their anchors.
 for o in items.values():
  if o.name.startswith('MoveCurtain0'):
   o.hide_render=True;o.hide_set(True);continue
  if o.name.startswith('MoveCurtain'):
   silk=mat('抽纱 · 旧白','dfd8bb',.0,.741)
   nt=silk.node_tree;bs=nt.nodes.get('Principled BSDF')
   bs.inputs['Sheen Weight'].default_value=.44
   if not nt.nodes.get('Light Path'):
    lightpath=node(nt,'LightPath',-813,670)
    a=node(nt,'BsdfTransparent',35,366)
    q=node(nt,'MixShader',376,110);q.inputs[0].default_value=.4;connect(nt,bs,q,0,1);connect(nt,a,q,0,2)
    b=node(nt,'MixShader',635,110);connect(nt,lightpath,b,'Is Shadow Ray');connect(nt,q,b,0,1);connect(nt,a,b,0,2);connect(nt,b,nt.nodes.get('Material Output'))
   for j,old in enumerate(o.data.materials):
    if not old.name.startswith('03'):o.data.materials[j]=silk
  if o.name in ['MoveCeylonFill','MoveCoffeeFill']:
   for old in o.data.materials:
    bs=old.node_tree.nodes.get('Principled BSDF')
    if bs:bs.inputs['Roughness'].default_value=.092;bs.inputs['Coat Weight'].default_value=.34
 stove(-79)
 # The practical room receives an afternoon rim through the west mullions.
 light('箔镜 · 厨房高窗',(-4.98,3.05,1.94),(1.,4.56,1.),167.,'ffe5c4',2.34,height=1.59)
 light('焦内 · 桌面反射',(-3.62,-2.09,2.45),(-1.4,2.334,.852),57.,'bbcfea',2.42,height=1.057)
 light('侧窗 · 铜件',(4.46,3.803,2.63),(.72,5.,1.1),89.,'ffcea3',1.93,height=1.52)
 light('日光 · 楼梯窗',(3.65,-3.92,1.86),(1.76,0,1.31),143.,'aec8f9',1.468,height=1.48)
 light('斜阳',(-7,2.2,3.65),(1.38,4.72,1.12),3.52,'ffdb9d',.052,'SUN')
 light('天花漫返 · 客厅',(-.674,2.658,3.097),(-.9,4.4,1.26),29.,'ffcf91',2.81)
 light('壁灯 · 入口',(1.096,-1.426,2.23),None,6.1,'ffa845',.108,'POINT')
 # Match the firebox practical at the far end of the preceding shot.
 light('炉身 · 窗光',(-.894,3.88,1.923),(.7,5.04,.97),63.,'ffb276',1.05,height=1.67)
 light('隔窗天色',(1.803,2.778,2.131),(.682,5.11,.87),31.,'a6bfd6',1.46)
 place('brass_candleholders',(-3.022,3.026,.876),.284,.422,TRAY,index=2)
 import tea
 tea.setup(items);tea.voile()
 place('wooden_bucket_01',(-2.33,4.916,.013),.417,-.33,TRAY)
 place('pot_enamel_01',(2.095,3.43,.007),.424,.812,TRAY)
 place('book_encyclopedia_set_01',(-3.695,-3.79,.989),.306,.16,TRAY,index=4)
 # Light with size, direction and reflection over the bottle necks.
 atelier()
 light('书台 · 琥珀侧光',(.17,.16,2.018),(1.43,.12,1.27),23.7,'ffbd78',.32,height=.987)
 light('光闸 · 右反光',(2.79,-.09,1.652),(1.46,.122,1.22),21.,'fce5bd',.172,height=.942)
 light('照相台 · 边缘光',(1.102,.969,2.112),(1.506,.19,1.17),32.,'b4d9fc',.888,height=.417)
 light('镜头里的窗',(.649,-1.308,1.749),(1.51,.23,1.22),4.3,'ffe5af',.293,height=.346)
 # Dust is in the light cones, rather than glued to the sensor.
 dust=mat('细灰','c0b198',.07,.73)
 rs=random.Random(934)
 for i in range(231):
  x=rs.uniform(-4.21,2.09);y=rs.uniform(-.548,4.82);z=rs.uniform(.86,2.68)
  r=rs.uniform(.00048,.00181)
  o=orb('漂尘 · 暖逆光',(x,y,z),(r*.56,r,r*.75),dust,group=ARC,n=6)
  for k in range(9):
   t=k*2.65
   pose(o,round(1+t*FPS),p=(x+.027*t+.046*sin(.7*t+i*1.7),y+.076*sin(.461*t+i),z-.014*t+.08*sin(.82*t+i*.46)))
 return items
def photograph():
 # Match the window camera, arrive beside the fire and turn to breakfast.
 cut('炉膛 · 匹配推镜',1,True)
 for f in range(1,169):
  t=(f-1)/24
  v=inter(t,[(0.,*tuple(MATCH),*tuple(TARGET),32.,3.07,2.3,.07),
   (.33,.744,3.13,1.117,.75,5.062,.805,33.,2.01,2.68,-.13),
   (.87,.783,3.538,1.014,.756,5.06,.78,35.,1.55,3.2,.3),
   (1.96,1.067,3.612,.94,.847,5.11,.74,37.5,1.56,3.1,.18),
   (3.04,1.386,3.252,1.057,.434,5.09,.896,34.8,2.02,2.89,-.34),
   (4.44,1.558,2.33,1.406,-.083,4.753,1.219,29.,2.671,3.28,-1.09),
   (5.54,1.497,1.585,1.583,-.804,4.012,1.266,27.8,3.377,3.52,-.43),
   (7.,.663,.953,1.632,-1.777,3.55,1.244,28.9,3.136,3.19,.35)])
  cam(f,v[:3],v[3:6],v[6],v[7],v[8],v[9],.57+smooth(1.32,6.,t))
 cut('烟火 · 早茶',169)
 for f in range(169,289):
  follow([(7.,-3.52,1.093,1.321,-2.314,2.409,1.013,44.,1.599,3.7,-.87),
    (8.7,-2.533,1.057,1.224,-1.953,2.425,.955,49.,1.336,3.75,-.12),
    (10.06,-1.69,.97,1.172,-1.364,2.369,1.014,47.,1.34,3.46,.47),
    (11.25,-.921,.863,1.198,-1.076,2.453,1.023,44.,1.448,3.51,.64),
    (12.,-.281,.883,1.366,-1.27,2.92,1.17,41.,2.04,3.44,1.07)],f,shake=.81)
 cut('访客 · 反打',289)
 for f in range(289,469):
  t=(f-1)/24
  v=inter(t,[(12.,.344,-.814,1.226,.79,.159,1.076,46.,.974,4.21,-1.76),
    (13.2,.672,-.776,1.265,.936,.174,1.113,51.,.94,4.15,-.97),
    (14.11,1.006,-.93,1.266,1.223,.21,1.175,46.,1.145,4.,-.77),
    (15.54,1.257,-1.416,1.356,1.481,.169,1.182,38.,1.51,4.45,.08),
    (16.81,1.47,-1.342,1.338,1.539,.116,1.203,38.,1.302,4.33,.5),
    (17.91,1.517,-1.079,1.239,1.517,.109,1.183,46.,1.018,4.,.11),
    (18.81,1.512,-.717,1.187,1.516,.088,1.177,55.,.639,4.81,-.33),
    (19.5,1.505,-.681,1.204,1.516,.065,1.178,56.,.593,4.56,.16)])
  # The camera has noticed us, racked the lens and fired.
  pulse=max(0.,t-19.0)
  v[0]+=.019*sin(26.*pulse)*exp(-6.76*pulse)
  cam(f,v[:3],v[3:6],v[6],v[7],v[8],v[9]*1.18,.712)
 for frame,expo in [(1,-.73),(17,-.76),(46,-.595),(132,-.251),(285,-.21),(315,-.35),(450,-.32),(456,-.32),(458,2.8),(460,4.42),(462,2.63),(471,.43)]:
  S.view_settings.exposure=expo;S.view_settings.keyframe_insert('exposure',frame=frame)
room();photograph();save(frame=385)

