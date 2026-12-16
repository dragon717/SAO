"""Machined leaves, enamel selector and escapement. Local Z is the face normal."""
from studio import *
def arcplate(name,parent,ri,ro,start,end,z,h,m,n=26,b=.001):
 vs=[];fs=[]
 for j in range(n+1):
  a=mix(start,end,j/n)
  for rr,zz in [(ri,z),(ro,z),(ro,z+h),(ri,z+h)]:vs.append((rr*cos(a),rr*sin(a),zz))
  if j:
   for l in range(4):
    k=(j-1)*4
    fs.append((k+l,k+(l+1)%4,k+(l+1)%4+4,k+l+4))
 fs+=[(0,1,2,3),(4*n+3,4*n+2,4*n+1,4*n)]
 return bevel(mesh(name,vs,fs,m,parent=parent,group='03 机械 · 珐琅'),b,3)
def dial(parent,p,r=(pi/2,0,0)):
 grp='03 机械 · 珐琅'
 body=obj('四季罗盘 · 固定盘背',p=p,r=r,parent=parent,group=grp)
 spin=obj('黄铜棘轮 · 转动轴',parent=body,group=grp)
 agedbronze=aged('熟铜 · 油手印','b07447',.87,.38,'rusty_metal_02',2.6,.66,.00038,.26,.22)
 brass=aged('铜 · 车床亮边','e5b76a',.93,.255,'fine_grained_wood',3.4,.29,.00014,.18,.17,coat=.09)
 copper=aged('玫瑰铜线','c48056',.84,.28,'rusty_metal_02',4,.25,.00022,.19,.11)
 black=aged('黑钢 · 蝶簧','332f2a',.9,.372,'rusty_metal_02',3.7,.67,.00045,.42,.26)
 silver=aged('铬钢 · 旧镍','b4ac98',.97,.296,'rusty_metal_02',5,.29,.00022,.22,.2)
 dark=mat('十字槽 · 氧化','160f0c',.38,.56)
 green=aged('青锈 · 螺丝根','355b50',.53,.47,'green_metal_rust',5,.8,.00027,.35,.12)
 pearl=mat('骨白 · 刻度','ffe4a5',.38,.34,coat=.33)
 for m in [brass,agedbronze,copper,silver,black]:scour(m)
 def lat(n,pr,m,at=body,N=128):return turn(n,(0,0,0),pr,m,N,parent=at,group=grp)
 def tor(n,a,z,b,m,at=body):return ring(n,(0,0,z),a,b,m,parent=at,n=128,group=grp)
 def polar(a,l,z):return (cos(a)*l,sin(a)*l,z)
 def screw(p,rr,at=body,mat=brass):
  x,y,z=p;a=U(-2.3,2.3)
  q=turn('埋头一字 · 陶瓷压片',p,[(rr*1.16,0),(rr*1.16,rr*.15),(rr*.95,rr*.35),(rr*.94,rr*.47),(rr*.85,rr*.53)],mat,20,parent=at,group=grp)
  box('旋槽',(0,0,rr*.536),(rr*1.66,rr*.213,.00007),dark,0,(0,0,a),q,grp)
 lat('黑色铸铁机座',[(.233,-.019),(.251,-.01),(.261,-.005),(.26,.008),(.256,.011),(.242,.015),(.237,.029),(.223,.035),(.2,.035)],black)
 lat('四爪座铸件',[(.252,0),(.254,.011),(.249,.022),(.246,.028),(.241,.03),(.224,.031),(.217,.024),(.207,.019)],agedbronze)
 for j,(rr,z,b,m) in enumerate([(.259,.010,.0026,copper),(.244,.028,.0026,brass),(.238,.031,.0012,black),(.222,.031,.0031,brass),(.215,.029,.001,copper),(.224,.03,.0008,green)]):tor('双卷边',rr,z,b,m)
 for j in range(80):
  a=tau*j/80+.019
  if j%10==0:screw(polar(a,.231,.0312),.0064,body,silver)
  else:orb('钉帽',polar(a,.230,.0305),(.00145,.00145,.0011),copper,body,grp,n=12)
 lat('齿圈内托',[(.198,.017),(.213,.032),(.211,.038),(.176,.043)],dark,spin)
 for j in range(60):
  a=tau*j/60
  ds=.00037*sin(j*17.62)
  box('斜肩外齿',polar(a,.204+ds,.044),(.021,.016+ds*.7,.016+.00052*cos(j*7.67)),agedbronze,.00135+ds,(0,0,a+.125+ds*40),spin,grp)
  box('磨亮齿尖',polar(a,.213,.050),(.0028,.014,.0038),brass,.0008,(0,0,a+.12),spin,grp)
 lat('分度环 · 精密磨边',[(.196,.036),(.198,.051),(.195,.059),(.191,.062),(.168,.062),(.16,.056)],brass,spin)
 for rr,z,b,m in [(.193,.061,.00125,copper),(.1873,.062,.00044,black),(.174,.062,.00044,agedbronze),(.168,.062,.00156,black),(.165,.062,.0029,brass)]:
  tor('车床刻边',rr,z,b,m,spin)
 for j in range(120):
  a=tau*j/120;l=.012 if j%10==0 else .009 if j%5==0 else .0048
  box('蚀刻的分度',polar(a,.1865-l*.5,.06203),(l,.00151 if j%5==0 else .00083,.00017),dark,0,(0,0,a),spin,grp)
  if j%10==0:orb('象牙嵌点',polar(a,.189,.0623),.00168,pearl,spin,grp,n=10)
 for i,(n,c) in enumerate([('荒原 · 苔绿','227464'),('故乡 · 朱砂','992e1a'),('港口 · 海蓝','1a4b7b'),('无尽 · 乌青','1c1b20')]):
  e=aged(n,c,.18,.203,'fine_grained_wood',1.08,.31,.00015,.24,.088,.72)
  scour(e,True)
  a=i*pi*.5+pi*.25
  arcplate(n,spin,.031,.162,a+.012,a+pi*.5-.012,.050,.012,e,48,.0024)
  box('鎏金十字',polar(a,.097,.058),(.132,.004,.012),brass,.0016,(0,0,a),spin,grp)
  for r0 in (.045,.154):screw(polar(a,r0,.064),.00315,spin,agedbronze)
  # Enamel crazing and tiny worn gold trails in the glaze.
  for j in range(24):
   aa=U(a+.09,a+1.45);rr=U(.064,.159);width=U(.009,.14)
   pipe('发丝划痕',[polar(aa+width*q/6,rr+U(-.000067,.000067),.06204) for q in range(7)],U(.000022,.000076),copper if j%4 else dark,spin,grp,smooth=False,detail=0)
 lat('油封',[(.042,.051),(.044,.063),(.04,.071),(.032,.072),(.028,.076)],black,spin)
 tor('轴承 · 亮边',.037,.072,.0034,brass,spin)
 lat('轴套',[(.028,.061),(.027,.086),(.034,.089),(.035,.099),(.033,.102),(.023,.106)],agedbronze,spin)
 tor('中央压环',.032,.102,.0019,copper,spin)
 lat('六角盖帽',[(.017,.103),(.018,.114),(.014,.117)],brass,spin,6)
 screw((0,0,.117),.009,spin,black)
 for j in range(6):
  a=tau*j/6
  screw(polar(a,.025,.105),.0031,spin,silver)
 # A fixed sprung pointer sits proud of the moving face.
 catch=obj('限位销 · 弹回',p=(0,.236,.066),parent=body,group=grp)
 box('弹簧座',(0,.252,.024),(.062,.075,.053),black,.006,parent=body,group=grp)
 box('压簧盖',(0,.260,.055),(.055,.063,.016),agedbronze,.003,parent=body,group=grp)
 for x in [-.018,.018]:screw((x,.273,.064),.0049,body,silver)
 for k in range(3):
  z=.005*k
  a=[(-.024,.016,z),(-.027,-.027,z),(0,-.100,z),(.027,-.027,z),(.024,.016,z)]
  b=[(x,y,z+.005)for x,y,_ in a]
  fs=[(4,3,2,1,0),(5,6,7,8,9)]+[(j,(j+1)%5,(j+1)%5+5,j+5)for j in range(5)]
  bevel(mesh('楔形游标',a+b,fs,[agedbronze,black,brass][k],parent=catch,group=grp),.0012,2)
 orb('限位销顶珠',(0,-.013,.015),(.0125,.0125,.0065),copper,catch,grp,n=32)
 pipe('发亮的指针脊',[(0,-.016,.016),(0,-.045,.017),(0,-.093,.0153)],.00145,pearl,catch,grp)
 for j in [-1,1]:
  for k in range(3):
   box('导轨',(j*(.272+.006*k),0,-.006),(.004,.538-.024*k,.013),[agedbronze,black,brass][k],.0013,parent=body,group=grp)
 for fr in range(1,153):
  t=(fr-1)/FPS;progress=smooth(1.45,3.81,t)
  # Flywheel climbs each tooth, settles into the next notch.
  climb=(progress*15)%1;engaged=smooth(1.44,1.75,t)*(1.-smooth(3.47,3.84,t))
  rebound=max(t-3.8,0.)
  travel=progress*pi*.5+.098*smooth(.88,1.39,t)*(1-smooth(1.42,1.86,t))
  travel+=.0072*sin(climb*tau-.35)*engaged+.099*sin(rebound*25)*exp(-rebound*6.9)
  travel+=.018*sin(16*t+.45)*engaged+.008*sin(49*t)*engaged
  pose(spin,fr,r=(0,0,travel-pi*.5))
  kick=.009*engaged*(smooth(0,.76,climb)*(1-smooth(.76,1.,climb)))+.013*smooth(3.51,3.85,t)*(1.-smooth(3.85,3.96,t))+.0047*abs(sin(rebound*34))*exp(-rebound*9)
  pose(catch,fr,p=(0,.236+kick,.066+.34*kick))
 return body

def scour(m,enamel=False):
 nt=m.node_tree;bs=nt.nodes.get('Principled BSDF')
 for a in nt.nodes:
  if a.type not in ['OUTPUT_MATERIAL','BSDF_PRINCIPLED']:a.location.y+=730
 uv=coord(nt,1/.6,x=-1600,y=-100)
 q=node(nt,'VectorMath',-1210,-70);q.operation='ADD';q.inputs[1].default_value=(.5,.5,.5);connect(nt,uv,q)
 pat=img(nt,tex(DIR/'制作脚本'/'rotor.png',True),-1015,-40,q)
 def wire(inp):return bs.inputs[inp].links[0].from_node
 dust=ramp(nt,pat,[(.04,'f8eedb'),(.24,'c2b7a6'),(.46,'5c412b'),(.58,'211c19'),(.71,'080808')],-722,19)
 aged=blend(nt,wire('Base Color'),dust,.72 if enamel else .83,x=-441,y=193)
 chip=ramp(nt,pat,[(.493,'000000'),(.694,'eeeeee')],-748,-240)
 rubbed=blend(nt,aged,'844526' if enamel else '3a483a',chip,'MIX',-236,306)
 connect(nt,rubbed,bs,0,'Base Color')
 rough=ramp(nt,pat,[(0,(.12,)*3),(.16,(.215,)*3),(.4,(.41,)*3),(.69,(.81,)*3)],-460,-120)
 connect(nt,rough,bs,0,'Roughness')
 if enamel:
  connect(nt,rough,bs,0,'Coat Roughness')
  bs.inputs['Coat Weight'].default_value=.44
 bump=node(nt,'Bump',-215,-296);bump.invert=True;bump.inputs['Strength'].default_value=.39;bump.inputs['Distance'].default_value=.00068
 layer=node(nt,'Bump',-436,-515);layer.invert=True;layer.inputs['Distance'].default_value=.00086;layer.inputs['Strength'].default_value=.48
 connect(nt,chip,layer,0,'Height');connect(nt,layer,bump,0,'Normal')
 contact=node(nt,'Math',-142,667);contact.operation='MULTIPLY_ADD';contact.inputs[1].default_value=-.62;contact.inputs[2].default_value=bs.inputs['Metallic'].default_value
 connect(nt,chip,contact);connect(nt,contact,bs,0,'Metallic')
 connect(nt,pat,bump,0,'Height');connect(nt,bump,bs,0,'Normal')
 if enamel:connect(nt,bump,bs,0,'Coat Normal')
