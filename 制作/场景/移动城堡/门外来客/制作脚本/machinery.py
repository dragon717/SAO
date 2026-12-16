
from studio import *
from transmission import alloys,transmission,baffle,MECH,PIPES,hw
from chassis import rzup
def luminaires(hub,parts):
 glassgrp='10 舷窗 · 灯光'
 wood=aged('胡桃色 · 立挺','543425',.06,.48,'medieval_wood',1.21,.80,.0018,.33,.16)
 trim=aged('雨水洗过的铜边','ad7958',.94,.31,'rusty_metal_02',1.89,.67,.00043,.31,.213)
 matte=aged('密封圈','262c30',.71,.44,'rust_coarse_01',2.4,.61,.00074,.29,.16)
 brass=aged('舷窗 · 袖钉','ad7543',.9,.31,'rusty_metal_02',1.42,.648,.00043,.38,.16)
 cold=mat('冷玻璃 · 背天','506b78',.43,.147,.40,0,.189)
 pane1=mat('半熄 · 雾灯','f3a155',.23,.221,.39,0,1.7)
 pane2=mat('有人住 · 近窗','ffc06c',.187,.154,.453,0,3.5)
 deep=mat('深井内 · 赭','774831',.34,.211,.34,0,.54)
 entrance=mat('跃迁 · 黄铜镜','ffb651',.161,.186,.62,0,3.2)
 for m in [cold,pane1,pane2,deep,entrance]:
  nt=m.node_tree;q=coord(nt,1.);deb=noise(nt,q,18.,3,-1050,33)
  bs=nt.nodes.get('Principled BSDF')
  stain=ramp(nt,deb,[(.08,'343437'),(.38,'b28c60'),(.57,'faf2d8'),(.91,'f9ecce')],-758,54)
  tinted=blend(nt,m.diffuse_color,stain,1.,x=-401,y=219);connect(nt,tinted,bs,0,'Emission Color')
  bump=node(nt,'Bump',-290,-134);bump.inputs['Strength'].default_value=.22;bump.inputs['Distance'].default_value=.0019
  connect(nt,deb,bump,0,'Height');connect(nt,bump,bs,0,'Normal')
 rows=json.loads((DIR/'制作脚本/portholes.json').read_text())
 for idx,row in enumerate(rows):
  pivot=obj('房间 · '+row['name'],p=rzup(row['center']),r=(0,0,row['yaw']),parent=hub,group=glassgrp)
  w,h=row['size'];rise=row['arch'];a=w*.5;b=h*.5
  m=[cold,pane1,entrance,pane2,deep,cold,pane1,deep,pane2,pane1,deep,pane2,pane1,cold,pane1,deep,cold,pane2,pane1,deep,pane2,cold,pane1][idx]
  pts=[(-a,-.029,-b),(a,-.029,-b)]
  if rise>.001:
   for j in range(23):pts.append((a*cos(j*pi/22),-.029,b-rise+rise*sin(j*pi/22)))
  else:pts+=[(a,-.029,b),(-a,-.029,b)]
  if idx!=2:mesh('压花灯罩 · '+row['name'],pts,[list(reversed(range(len(pts))))],m,parent=pivot,group=glassgrp)
  for sign in [-1,1]:
   box('嵌线 · 立挺',(sign*(a-.014),.011,-.5*rise),(.032,.071,h-rise),wood,.006,parent=pivot,group=glassgrp)
   box('包铜 · 旧嵌线',(sign*(a-.028),.042,-.5*rise),(.005,.013,h-rise),trim,.002,parent=pivot,group=glassgrp)
   for z in (-b+.04,b-rise-.04):orb('止水钉',(sign*(a-.011),.053,z),.009,brass,pivot,glassgrp,12)
  if idx!=2:
   box('中梃',(0,.014,0),(.026,.049,h),wood,.004,parent=pivot,group=glassgrp)
   box('下槛',(0,.014,.098*h),(w,.052,.024),wood,.003,parent=pivot,group=glassgrp)
  else:
   from cabin import stove_in_window
   stove_in_window(pivot)
   for sign in [-1,1]:
    sash=obj('开合扇',p=(sign*a,.047,0),parent=pivot,group=glassgrp)
    box('茶色玻璃',(-sign*a*.5,-.005,0.),(a-.016,.009,h-.04),entrance,.002,parent=sash,group=glassgrp)
    for z in (-b+.021,.04,b-.021):
     box('窗格 · 横木',(-sign*a*.5,0,z),(a,.043,.023),trim,.003,parent=sash,group=glassgrp)
    box('窗格 · 嵌条',(-sign*(a-.009),0,0),(.018,.046,h),wood,.003,parent=sash,group=glassgrp)
    for fr in [1,648,662,677,688,712]:
     pose(sash,fr,r=(0,0,-sign*1.71*smooth(646,692,fr)))
   socket=entrance.node_tree.nodes.get('Principled BSDF').inputs['Emission Strength']
   for fr,power in [(1,3.2),(645,3.2),(690,.436),(720,.19)]:socket.default_value=power;socket.keyframe_insert('default_value',frame=fr)
  if rise>.01:pipe('拱玻璃 · 铜边',[(a*cos(j*pi/32),.028,b-rise+rise*sin(j*pi/32))for j in range(33)],.019,trim,pivot,glassgrp,False,False)
 # A physical lens shaped around the existing engraved discs.
 blue=mat('蓝绿透镜','679eab',.045,.083,.34,.87)
 blue.node_tree.nodes.get('Principled BSDF').inputs['IOR'].default_value=1.52
 for i in range(2):
  a=(2*i-1)*.474
  mount=obj('镜座 · 厚铜法兰',r=(pi*.5,0,pi*.5-a),parent=parts['Iris'+str(i)],group=glassgrp)
  turn('护目镜 · 背壳',(0,0,0),[(.463,-.7),(.528,-.442),(.503,-.248),(.419,-.069),(.379,.048)],matte,64,parent=mount,group=glassgrp)
  for step in range(4):
   ring('风琴 · 遮光圈',(0,0,-.392+.063*step),.49-step*.018,.026,matte,parent=mount,group=glassgrp)
  ring('铜环 · 滚边',(0,0,-.116),.429,.027,brass,parent=mount,group=glassgrp)
  turn('弧面玻璃罩',(0,0,0),[(.289,.179),(.3,.19),(.285,.223),(.244,.263),(.176,.294),(.087,.309),(.002,.313)],blue,72,parent=mount,group=glassgrp)
  ring('铆环 · 镜片',(0,0,.181),.312,.021,trim,parent=mount,group=glassgrp)
  for j in range(12):
   q=tau*j/12
   orb('镍钉',(.354*cos(q),.354*sin(q),.114),.023,brass,mount,glassgrp,12)
def billboard(hub,parts):
 # The red pennant is sewn to a mast. Two travelling waves, with a fixed
 # leading edge, carry gusts through the free edge and back along the hem.
 p=hw(-.18,8.81,-.63);steel=alloys()[2];pole=alloys()[1]
 rod('桅杆',p-Z*4.42,p+Z*.128,.043,steel,18,.003,hub,MECH)
 orb('桅顶',p+Z*.134,.097,pole,hub,MECH,18)
 for j in (-1,1):
  pipe('桅杆 · 侧拉索',[tuple(p+Z*.065),(-.11+j*.54,.675+j*.37,7.36),(-.26+j*1.56,.946+j*.72,5.08)],.012,steel,hub,MECH)
 cloth=aged('缝制红帆','933018',0,.745,'denim_fabric',1.7,.81,.0016,.37,.127)
 vs=[];fs=[];n=36;h=10
 for y in range(h+1):
  for j in range(n+1):
   u=j/n;v=y/h
   vs.append((-1.92*u,.18*u*sin(6*u),-.735*v*(1-.313*u)-.153*u-.133*u*u))
   if y*j:
    k=y*(n+1)+j
    fs.append((k-n-2,k-n-1,k,k-1))
 flag=mesh('风向 · 船旗',vs,fs,cloth,tuple(p),parent=hub,group=MECH,smooth=True)
 flag.shape_key_add(name='基形')
 for k in range(4):
  key=flag.shape_key_add(name='传波 · '+str(k));key.slider_min=-1.
  for j,(x,y,z) in enumerate(vs):
   u=-x/1.92;wave=(5.35+4.43*(k//2))*u+z*1.41+pi*.5*k
   key.data[j].co.y+=sin(wave)*u*.206/(1.+k//2)
   key.data[j].co.z+=.161*u*cos(wave+.3)/(1.+k//2)
  for f in range(-3,S.frame_end+5,2):
   t=(f-1)/FPS
   key.value=sin((5.73+4.56*(k//2))*t+pi*.5*k+.75*sin(1.3*t));key.keyframe_insert('value',frame=f)

