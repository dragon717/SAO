"""The pass. A continuous path shared by the threshold, tracks and the walking rig."""
from studio import *
from props import props,setprop
from mathutils import noise as perlin
flora='07 石楠 · 风草'
ridge='06 冰川谷 · 碎石'
skygroup='08 层云与谷雾'
def height(x,y):
 # An old drove route passes over the crest. Keep the rise at the doorway
 # flush with the wooden sill. Sample exactly the same ground for toe pins.
 a=sat((y-.24)*.56)
 d=sin(.32*x+.24*y)+.66*sin(.57*y-.17*x+1.54)+.2*cos(.64*x+1.63*y)
 hill=.33*sin(.105*x+.17*y)+.23*sin(.116*y-.218*x)
 return -.036+a*(.1*d+hill+.042*sin(1.64*x+.41*y)+.036*cos(1.65*y-1.66*x)+.021*sin(4.25*x+1.73*y))+.021*max(0.,y-29.)
def zmap(x,y):
 a=np.clip((y-.24)*.56,0,1)
 d=np.sin(.32*x+.24*y)+.66*np.sin(.57*y-.17*x+1.54)+.2*np.cos(.64*x+1.63*y)
 hill=.33*np.sin(.105*x+.17*y)+.23*np.sin(.116*y-.218*x)
 return -.036+a*(.1*d+hill+.042*np.sin(1.64*x+.41*y)+.036*np.cos(1.65*y-1.66*x)+.021*np.sin(4.25*x+1.73*y))+.021*np.maximum(0.,y-29.)
def grid(name,x,y,h,mat,group=ridge):
 ny,nx=h.shape
 a=(np.arange(ny-1)[:,None]*nx+np.arange(nx-1)).ravel()
 fs=np.stack((a,a+1,a+nx+1,a+nx),axis=-1)
 vs=np.stack((x,y,h),axis=-1).reshape((-1,3))
 return mesh(name,vs.tolist(),fs.tolist(),mat,group=group,smooth=True)
def wash(m,hue,power,start,end):
 nt=m.node_tree;output=nt.nodes.get('Material Output')
 original=output.inputs['Surface'].links[0].from_node
 lightpath=node(nt,'LightPath',-80,-510)
 depth=node(nt,'MapRange',140,-430);depth.inputs[1].default_value=start;depth.inputs[2].default_value=end;depth.inputs[3].default_value=.02;depth.inputs[4].default_value=power
 connect(nt,lightpath,depth,'Ray Length')
 sky=node(nt,'Emission',335,-203);sky.inputs[0].default_value=col(hue);sky.inputs[1].default_value=1.
 q=node(nt,'MixShader',570,110);connect(nt,depth,q);connect(nt,original,q,0,1);connect(nt,sky,q,0,2);connect(nt,q,output)
 output.location=(805,140)
 return m
def hills(garden=False):
 # A succession of ridged eroded spurs. The valley dips towards the lake.
 peaks=4 if garden else 3
 for i in range(peaks):
  n,m=(1196,89) if garden else (1012,78)
  t=np.linspace(0,tau,n)
  dist=(62+62*i) if not garden else 140+102*i
  u=np.linspace(-.95,1.05,m)
  a,b=np.meshgrid(t,u)
  pp=a*3.2+2.4*i
  radius=dist*(1+b*.48+.095*np.cos(pp)+.076*np.sin(5*a+i))
  x=radius*np.cos(a);y=radius*np.sin(a)+11
  # Warped ridges vary across two axes; no radial saw-tooth outline.
  seed=np.random.default_rng(937+i*112)
  def value(u,v):
   table=seed.normal(size=(147,147))
   ix=np.floor(u).astype(int);iy=np.floor(v).astype(int)
   dx=u-ix;dy=v-iy
   ax=dx*dx*(3-2*dx);ay=dy*dy*(3-2*dy)
   return (table[iy%147,ix%147]*(1-ax)+table[iy%147,(ix+1)%147]*ax)*(1-ay)+(table[(iy+1)%147,ix%147]*(1-ax)+table[(iy+1)%147,(ix+1)%147]*ax)*ay
  u=x/dist*3.6;v=y/dist*3.6
  u=u+.25*value(u,v);v=v+.31*value(u,v)
  hfield=np.zeros_like(x)
  for k in range(7):
   freq=2**k
   hfield+=abs(value(u*freq,v*freq))*(.52**k)
   u+=value(u*freq,v*freq)*.064/freq
  bank=np.clip(.89+.27*np.sin(4*a-i*3)+.13*np.cos(7*a+i*1.88)+.12*value(u,v),.44,1.32)
  highest=(.074+.031*i) if not garden else .148+.114*i
  z=dist*highest*(1.22-.32*hfield)*bank
  z=z*np.maximum(0.,1.-np.abs(b+.10*value(u,v))*1.05)-dist*.067*np.abs(b)-1.4
  mat1=aged('山体 · '+str(i),'584f3d' if i==0 else '596068',0,.86,'lichen_rock',.24/(1.+i),.82,.36,.66,.14)
  if garden and i>0:
   nt=mat1.node_tree;bs=nt.nodes.get('Principled BSDF');c=bs.inputs[0].links[0].from_node
   geo=node(nt,'NewGeometry',-1560,912);sep=node(nt,'SeparateXYZ',-1110,1010);connect(nt,geo,sep,'Position')
   v=node(nt,'MapRange',-925,990);connect(nt,sep,v,2);v.inputs[1].default_value=23+7.5*i;v.inputs[2].default_value=55+14.*i
   norm=node(nt,'SeparateXYZ',-1004,717);connect(nt,geo,norm,'Normal')
   w=node(nt,'Math',-674,860);w.operation='MULTIPLY';connect(nt,v,w);connect(nt,norm,w,2,1)
   snow=ramp(nt,w,[(.19,'000000'),(.39,'ffffff')],-480,830)
   tint=blend(nt,c,'e2e7ee',snow,'MIX',-217,561);connect(nt,tint,bs,0,'Base Color')
  wash(mat1,(.39,.465,.53) if garden else (.449,.512,.614),.864,21.,520 if garden else 243.)
  grid('支脉 · '+str(i),x,y,z,mat1)
def fogbank(center,scale,density,shift,name='风口 · 低层云',tint=(.75,.79,.80),group=skygroup,coarseness=3.):
 m=D.materials.new(name);m.use_nodes=True;nt=m.node_tree;nt.nodes.clear()
 a=node(nt,'TexCoord',-1340,0)
 sub=node(nt,'VectorMath',-1110,0);sub.operation='SUBTRACT';sub.inputs[1].default_value=(.5,.5,.5);connect(nt,a,sub)
 rb=node(nt,'VectorMath',-915,174);rb.operation='LENGTH';connect(nt,sub,rb)
 fade=node(nt,'MapRange',-645,218);fade.inputs[1].default_value=.052;fade.inputs[2].default_value=.498;fade.inputs[3].default_value=1.;fade.inputs[4].default_value=0.;connect(nt,rb,fade,'Value')
 mv=node(nt,'VectorMath',-930,-111);mv.operation='MULTIPLY';mv.inputs[1].default_value=(coarseness,coarseness,1.31);connect(nt,sub,mv)
 off=node(nt,'VectorMath',-758,-162);off.operation='ADD';connect(nt,mv,off);off.inputs[1].default_value=U(-2,0),U(0,3),-1
 off.inputs[1].keyframe_insert('default_value',frame=1)
 off.inputs[1].default_value[0]-=shift
 off.inputs[1].keyframe_insert('default_value',frame=S.frame_end)
 cloud=noise(nt,off,2.48,3,-553,-185,.44)
 value=node(nt,'MapRange',-337,-88);value.inputs[1].default_value=.325;value.inputs[2].default_value=.654;value.inputs[3].default_value=0.;value.inputs[4].default_value=density
 connect(nt,cloud,value)
 mul=node(nt,'Math',-83,220);mul.operation='MULTIPLY';connect(nt,value,mul);connect(nt,fade,mul,0,1)
 vol=node(nt,'VolumeScatter',113,77);vol.inputs['Color'].default_value=col(tint);vol.inputs['Anisotropy'].default_value=.31
 connect(nt,mul,vol,0,'Density');connect(nt,vol,node(nt,'OutputMaterial',361,73),0,'Volume')
 o=box(name,center,scale,m,group=group);o.display_type='WIRE';o.visible_shadow=False;o.visible_diffuse=False;o.visible_glossy=False
 return o
def clump(name,mats,i,green=False):
 vs=[];fs=[];faceidx=[];weights=[]
 for j in range(121 if i<6 else 71):
  a=U(0,tau);d=U(0,1)**.69
  x,y=.204*d*cos(a),.204*d*sin(a)
  h=U(.13,.435)*(1-.38*d)*(1.03 if green else .94)
  r=U(.0012,.004);q=U(0,tau);u,v=r*cos(q),r*sin(q)
  ax,ay=(.56+.45*cos(a))*h*(.29+.6*d),.42*h*sin(a)*d
  bend=rng.random();k=len(vs)
  grade=rng.choices([0,1,2,3],[22,44,27,7])[0]
  for t in (0.,.37,.70,1.):
   for side in [-1,1]:
    w=side*(1.-t**1.7)
    vs.append((x+ax*t*t+w*u,y+ay*t*t+w*v,-.055+h*(t-.16*bend*t**4)))
    weights.append((.09+.16*bend)*h*t**1.9)
  for j0 in range(3):
   l=k+j0*2;fs.append((l,l+1,l+3,l+2));faceidx.append(grade)
  if i in (1,3,6,7) and j%11==1:
   tip=V(vs[-1]);hw=U(.024,.062);l=len(vs)
   for j0 in range(4):
    d=j0/3
    for s in [-1,1]:
     width=.78*(.04+sin(pi*d)**.73)
     vs.append(tuple(tip+V((u*s*width+.48*d*hw,v*s*width+.1*d*hw,d*hw))))
     weights.append(weights[k+7]*(1.+d*.32))
   for j0 in range(3):
    a0=l+j0*2;fs.append((a0,a0+1,a0+3,a0+2));faceidx.append(3)
 o=mesh(name,vs,fs,None,group=flora,smooth=True)
 for m in mats:o.data.materials.append(m)
 o.data.polygons.foreach_set('material_index',np.asarray(faceidx,np.int32))
 o.shape_key_add(name='基部 · 扎根');gust=o.shape_key_add(name='风压');gust.slider_min=-1
 for k,w in enumerate(weights):
  gust.data[k].co.x+=w;gust.data[k].co.z-=.275*w
 for fr in range(-3,S.frame_end+5,4):
  t=fr/24;gust.value=.5*sin(t*3.53+i*.832)+.37*sin(t*5.65+.48*i)+.115*sin(t*10.+1.87*i);gust.keyframe_insert('value',frame=fr)
 return o
def grasses(ground=height,garden=False,door=False):
 rs=random.Random(643)
 colors1=['4b501f','6d7932','aec65a','e3c680'] if garden else ['54472e','89814b','9c824c','d1b575']
 mats=[mat('披针叶 · '+h,h,0,.65) for h in colors1]
 for m in mats:
  nt=m.node_tree;bs=nt.nodes.get('Principled BSDF')
  t=node(nt,'BsdfTranslucent',60,-333);t.inputs[0].default_value=m.diffuse_color
  q=node(nt,'MixShader',342,110);q.inputs[0].default_value=.32;connect(nt,bs,q,0,1);connect(nt,t,q,0,2);connect(nt,q,nt.nodes.get('Material Output'))
 grass=[clump('芒 · '+str(i),mats,i,garden)for i in range(10)]
 for v in grass:v.hide_render=True;v.hide_set(True)
 count=2210 if door else 3260
 for j in range(count):
  if garden:
   y=rs.uniform(-6,22);x=rs.uniform(-1.,1.)*(3+.39*(y+6))
  elif door:
   y=.38+rs.random()**1.6*22;x=rs.uniform(-1,1)*(.98+.658*y)
   if abs(x-.28*sin(y*.73))<.66 and y<8. and rs.random()<.98:continue
  else:
   y=rs.uniform(-7,30);x=rs.uniform(-26,26)
  if not garden and 10.<y<22. and abs(x)<14 and rs.random()<.65:continue
  if not garden and (sin(x*2.04+.24*y)+.81*sin(y*.98-x*3.11)+.4*sin(.4*y+6.*x))<-.53 and rs.random()<.59:continue
  b=.5+.3*sin(1.3*x+.45*y)+.2*sin(2.41*y-.31*x)
  z=ground(x,y);s=rs.uniform(.42,1.63)*(.57+.84*b)*(1.33 if garden else 1.0)
  if not garden:s*=1.36 if y>9 else .86
  rot=rs.uniform(-.82,.78);q=rs.choice(grass)
  dup(q,(x,y,z-.009),(0,0,rot),(s*rs.uniform(.75,1.4),s*rs.uniform(.84,1.22),s),group=flora,name='芒草')
def rubble(door=False,ground=height,garden=False):
 rock=props('rock_moss_set_01')+props('rock_moss_set_02')
 rs=random.Random(1953)
 for i in range(420 if door else 700):
  if door:
   x=rs.uniform(-1.,1.);y=.39+rs.random()**1.58*29;x*=.62+.71*y
   size=rs.uniform(.055,.42)*(.7+.06*y) if i>41 else rs.uniform(.84,2.1)
   if y<10.2 and (abs(x)<1.01+size*.49 or y<1.52):size*=.065
   if y<7.9:size=min(.46*abs(x),size)
   if y<7.6 and abs(x)<.52:size=min(.088,size)
   if y<5 and x<0 and size>.35:continue
  else:
   x,y=rs.uniform(-34,37),rs.uniform(-9,48);size=rs.uniform(.26,3.7)
   if abs(x-3.4)<21.5 and y<24.:
    size*=.044 if y>8. else .19
   if abs(x-17.)<13.4 and y<8.:size*=.54
   if 2.<x<22. and y<-2.:size*=.24
  if garden and abs(x)<6:size*=.14
  choice=rs.choice(rock)
  if choice[1].z<.0001:continue
  setprop(choice,(x,y,ground(x,y)-size*.258),size,(rs.uniform(-.38,.38),rs.uniform(-.28,.28),rs.uniform(0,tau)),ridge,stretch=(1,1,rs.uniform(.8,1.65)))
def moor(door=False):
 if not door:
  x0,y0=np.meshgrid(np.linspace(-280,280,231),np.linspace(-255,285,176))
  m=aged('低地 · 山麓','5a503b',0,.814,'aerial_grass_rock',.065,.57,.41,.52,.165)
  wash(m,(.41,.48,.55),.86,53,261)
  grid('下游 · 近谷',x0,y0,-1.47-.36*np.cos(.254*y0)+.34*np.sin(.31*x0+.047*y0),m)
 if door:
  xx=np.r_[np.linspace(-57,-8,55,endpoint=False),np.linspace(-8,8,506,endpoint=False),np.linspace(8,57,55)]
  yy=np.r_[np.linspace(.15,15.,501,endpoint=False),np.linspace(15.,65.,136)]
  x,y=np.meshgrid(xx,yy)
 else:x,y=np.meshgrid(np.linspace(-57,57,462),np.linspace(-44,65,412))
 ground=aged('高地 · 湿砂岩','8b7956',.0,.886,'brown_mud_rocks_01',.86,.89,.019,.46,.069)
 wash(ground,(.46,.52,.54),.775,6,97)
 nt=ground.node_tree;bs=nt.nodes.get('Principled BSDF');uv=coord(nt,.154,x=-1740,y=930)
 low=noise(nt,uv,1.12,4,-1090,978)
 moss=img(nt,tex(ASSETS/'aerial_grass_rock/Diffuse.jpg'),-815,930,uv,'BOX')
 color=blend(nt,moss,(.72,.46,.22),.7,x=-469,y=807)
 factor=ramp(nt,low,[(.29,'000000'),(.56,'e2e2e2')],-695,1240)
 old=bs.inputs[0].links[0].from_node
 c=blend(nt,old,color,factor,'MIX',-259,628);connect(nt,c,bs,0,'Base Color')
 z=zmap(x,y)
 if door:
  z=erode(x,y,z);contact_zone()
 grid('风蚀 · 主脊',x,y,z,ground)
 hills();rubble(door);grasses(door=door);scrub(door);shale(door)
 light('穿云日光',(-8,22,6.1),(0,0,0),5.85,'ffcc91',.103,'SUN')
 fogbank((3,33,3.3),(120,38,15),.092,2.9,'越岭的云影',(.624,.74,.85),coarseness=6.14)
 fogbank((-8,14,1.1),(51,8.2,3.9),.076,3.83,'草际 · 被风扯散的雾',(.861,.782,.645),coarseness=5.04)
 S.cycles.volume_step_rate=3.2
 S.cycles.volume_max_steps=112


def weather(bg,opening=False):
 nt=S.world.node_tree
 src=bg.inputs[0].links[0].from_node
 texcoord=node(nt,'TexCoord',-1330,740)
 mp=node(nt,'Mapping',-1110,755);mp.inputs[2].default_value[2]=rad(-103)
 connect(nt,texcoord,mp,'Generated')
 dawn=node(nt,'TexEnvironment',-855,784);dawn.image=tex(ASSETS/'qwantani_dusk_1_puresky/2k.hdr');connect(nt,mp,dawn)
 blue=blend(nt,dawn,(.74,.87,1.09),1.,x=-531,y=788)
 billow=blend(nt,blue,src,.66,'MULTIPLY',-309,636)
 # Angular solar glow anchored at the key lamp's direction.
 dot=node(nt,'VectorMath',-850,1214);dot.operation='DOT_PRODUCT'
 dot.inputs[1].default_value=V((-8,22,6.1)).normalized()
 connect(nt,texcoord,dot,'Generated')
 # Explicit angular functions keep the sun below a degree on a wide lens.
 pos=node(nt,'Math',-655,1228);pos.operation='MAXIMUM';pos.inputs[1].default_value=0.;connect(nt,dot,pos,'Value')
 a=billow
 for i,(exponent,intensity) in enumerate([(22,(.84,.46,.19)),(430,(.98,.53,.235)),(6300,(2.54,1.38,.68)),(68000,(27.,16.,9.))]):
  shape=node(nt,'Math',-421+i*137,1282+i*158);shape.operation='POWER';shape.inputs[1].default_value=exponent;connect(nt,pos,shape)
  a=blend(nt,a,intensity,shape,'ADD',-268+184*i,677+i*77)
 if opening:
  old=blend(nt,src,a,0.,'MIX',-57,439);connect(nt,old,bg)
  for f,v in [(1,0.),(124,0.),(145,1.)]:
   old.inputs[0].default_value=v;old.inputs[0].keyframe_insert('default_value',frame=f)
 else:connect(nt,a,bg)
def scrub(door):
 meadow=props('grass_medium_02')
 brush=props('wild_rooibos_bush') if (ASSETS/'wild_rooibos_bush/wild_rooibos_bush.gltf').exists() else meadow
 ferns=props('fern_02')
 rs=random.Random(50167)
 for i in range(312 if door else 246):
  y=.55+rs.random()**1.2*20 if door else rs.uniform(-9,34)
  x=rs.uniform(-1,1)*(.64+.73*y) if door else rs.uniform(-22,22)
  if door and y<8.6 and abs(x)<.7:continue
  if not door and ((8<y<23 and abs(x)<17) or (y<9 and 0<x<26)):continue
  v=rs.choice(brush if i%17==2 and door else ferns if i%7==1 else meadow)
  s=rs.uniform(.3,.94)*(1.42 if y>12 else 1.)
  setprop(v,(x,y,height(x,y)-.05),s,rs.uniform(-pi,pi),flora,stretch=(1.,1.,rs.uniform(.7,1.17)))
 # Scree runs and pebble islands, kept away from the threshold bore.
 rocks=props('rock_moss_set_02')
 for j in range(37):
  cx=rs.uniform(-6.,6.);cy=rs.uniform(.91,15.)
  if not door:cx*=3;cy=cy*2-4
  for i in range(rs.randint(5,17)):
   x=cx+rs.gauss(0,.18);y=cy+rs.gauss(0,.37);size=rs.uniform(.017,.112)
   setprop(rs.choice(rocks),(x,y,height(x,y)-.15*size),size,(0.,.085,rs.uniform(-pi,pi)),ridge)


def shale(door):
 vs=[];faces=[];ids=[];rs=random.Random(723)
 for i in range(3900 if door else 4700):
  if door:
   y=rs.uniform(.46,13.);x=rs.uniform(-1.,1.)*(.67+y*.28)
  else:x=rs.uniform(-12,12);y=rs.uniform(3,21)
  l=(.006+rs.betavariate(.84,3.8)*.071)*(1 if door else 1.44)
  w=l*rs.uniform(.46,.81);a=rs.uniform(-pi,pi)
  k=len(vs);z=height(x,y)-l*.22-.004
  for q in range(6):
   angle=q*pi/3+rs.uniform(-.18,.18)
   u=l*cos(angle);v=w*sin(angle)
   vs.append((x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a),z+rs.uniform(0,.27*l)))
  radius=rs.uniform(.34,.66);alt=l*rs.uniform(.31,.54)
  for q in range(6):
   xx,yy,zz=vs[k+q];vs.append((x+radius*(xx-x)+.16*l,y+radius*(yy-y),z+alt+rs.uniform(-.078,.078)*l))
  shade=rs.randrange(4)
  for q in range(6):
   faces.append((k+q,k+(q+1)%6,k+6+(q+1)%6,k+6+q));ids.append(shade)
  faces.append(tuple(range(k+6,k+12)));ids.append(shade)
 o=mesh('碎页岩 · 山道',vs,faces,group=ridge,smooth=True)
 for tone in ['524338','423835','7b6956','8d7759']:o.data.materials.append(mat('石英 '+tone,tone,.036,.63))
 o.data.polygons.foreach_set('material_index',np.array(ids,'i'))
def gusts(start,seconds,seed=65):
 rs=random.Random(seed)
 m=mat('风中草屑','ba9559',0,.57)
 for i in range(62):
  y=rs.uniform(1.8,9.5);x=rs.uniform(-3.7,2.67);z=height(x,y)+.079
  l=rs.uniform(.012,.062);wid=l*rs.uniform(.036,.128)
  blade=mesh('干叶',[(-l,0,0),(.0,wid,-.17*l),(l,0,.36*l),(0,-wid,-.18*l)],[(0,1,2),(0,2,3)],m,group=flora)
  t0=start+rs.uniform(.1,seconds);span=rs.uniform(.94,2.28);h=rs.uniform(.36,1.44);dx=rs.uniform(1.54,4.05)
  for q in range(12):
   u=q/11
   pose(blade,round((t0+u*span)*24),p=(x+dx*(u+.12*sin(7*u)),y+u*.47+.16*sin(11*u),z+h*4*u*(1-u)),r=(sin(13*u),u*11,u*8),s=min(1.,u*9,(1-u)*9))


def erode(x,y,base):
 # Interpolate the same registered height scan used on the material. The
 # root systems displace soil upwards on both sides of the shallow track.
 leaf=tex(ASSETS/'brown_mud_rocks_01/Displacement.jpg',True)
 w,h=leaf.size
 raw=np.empty(w*h*4,np.float32);leaf.pixels.foreach_get(raw)
 lum=raw.reshape(h,w,4)[:,:,0]
 ix=np.int32(np.floor(x*.86*w))%w;iy=np.int32(np.floor(y*.86*h))%h
 grit=(lum[iy,ix]-np.mean(lum))*.105
 distance=np.abs(x-.28*np.sin(.73*y)-.08*np.sin(3.21*y+x))+.05*np.cos(3.79*y+2*x)
 rough=np.clip((distance-.44)*4.1,0.,1.)
 toe=np.clip(1.-np.abs(distance-.66)*3.45,0,1)
 morph=np.minimum(np.clip((y-.27)*1.9,0,1),np.clip((14.-y)*.19,0,1))*np.clip((8.-np.abs(x))*.54,0,1)
 roots=.029*toe+.012*rough*np.sin(11.21*x+1.56*y)+.007*np.sin(27*x-7.2*y)+.018*rough+.011*np.cos(13.5*x-9.28*y)
 rut=.027*np.exp(-((distance-.333)/.091)**2)
 return base+morph*(grit+roots-rut)
def contact_zone():
 # Fine irregular chaff is carried into the ruts by wind and feet.
 rs=random.Random(8129);vs=[];fs=[];groups=[]
 for j in range(220):
  y0=rs.uniform(.47,12.);x0=rs.choice([-1.,1.])*rs.uniform(.34,1.55)+.28*sin(.73*y0)
  for k in range(int(rs.uniform(12,43))):
   x=x0+rs.gauss(0,.134);y=y0+rs.gauss(0,.185)
   z=height(x,y)+rs.uniform(.0,.029)
   a=rs.uniform(-pi,pi)
   l=rs.uniform(.018,.122);h=rs.uniform(.026,.115)
   u,v=cos(a)*l,sin(a)*l;w=rs.uniform(.012,.073)
   i=len(vs);bend=rs.uniform(-.21,.35)
   for level in [0,.62,1.]:
    for sense in [-1,1]:
     s=sense*w*(1-level*.94)
     vs.append((x+u*level-v*s,y+v*level+u*s,z-.032+h*level+bend*l*sin(level*pi)))
   hue=rs.choice([0,1,1,1,2,2,3,4])
   for a in (i,i+2):
    fs.append((a,a+1,a+3,a+2));groups.append(hue)
 o=mesh('草根与茎秆 · 细碎层',vs,fs,group=flora)
 for c in ['433728','776545','8f7743','a88554','6d6733']:
  o.data.materials.append(mat('残茬 '+c,c,0,.79))
 o.data.polygons.foreach_set('material_index',np.int32(groups))


def footprint(falls):
 # Bake contact times into terrain attributes, not into the albedo. A
 # wet print develops under each locked toe, stays visible after lift-off.
 o=D.objects['风蚀 · 主脊'];me=o.data
 p=np.empty((len(me.vertices),3),np.float32);me.vertices.foreach_get('co',p.ravel())
 weight=np.zeros(len(p),np.float32)
 when=np.zeros(len(p),np.float32)
 for time,i,(x,y,z) in sorted(falls):
  idx=np.flatnonzero((abs(p[:,0]-x)<1.68)&(abs(p[:,1]-y)<1.68))
  dx=p[idx,0]-x;dy=p[idx,1]-y
  a=np.arctan2(dy,dx)
  extent=.963+.202*np.cos(a*6+.25*i)+.084*np.sin(3*a)
  w=np.clip(1.-(np.sqrt(dx*dx+dy*dy)-extent)*2.,0.,1.)
  when[idx]=1+time*FPS
  weight[idx]=w
 for key,values in [('Footfall',when),('Compaction',weight)]:
  me.attributes.new(key,'FLOAT','POINT').data.foreach_set('value',values)
 nt=me.materials[0].node_tree;bs=nt.nodes.get('Principled BSDF')
 attr=node(nt,'Attribute',-1318,-888);attr.attribute_name='Footfall'
 map1=node(nt,'Attribute',-785,-1102);map1.attribute_name='Compaction'
 time=node(nt,'Value',-1356,-671)
 for f in range(-23,S.frame_end+33,24):
  time.outputs[0].default_value=f;time.outputs[0].keyframe_insert('default_value',frame=f)
 age=node(nt,'Math',-991,-788);age.operation='SUBTRACT';connect(nt,time,age);connect(nt,attr,age,'Fac',1)
 r=node(nt,'MapRange',-726,-690);r.inputs[1].default_value=-1;r.inputs[2].default_value=2.3;connect(nt,age,r)
 q=node(nt,'Math',-429,-768);q.operation='MULTIPLY';connect(nt,r,q);connect(nt,map1,q,'Fac',1)
 hue=bs.inputs[0].links[0].from_node
 c=blend(nt,hue,(.267,.215,.19),q,'MULTIPLY',-125,669);connect(nt,c,bs,0,'Base Color')
 rough=bs.inputs['Roughness'].links[0].from_node
 polish=node(nt,'Math',-246,-1104);polish.operation='MULTIPLY_ADD';polish.inputs[1].default_value=-.424
 connect(nt,q,polish);connect(nt,rough,polish,0,2);connect(nt,polish,bs,0,'Roughness')
def far_plate():
 # The distant alpine ridge is part of the light dome. Blend only near
 # the horizon; the mountain pass, fog, moving clouds and sun stay in 3D.
 nt=S.world.node_tree;bg=nt.nodes.get('Background');a=bg.inputs[0].links[0].from_node
 tc=node(nt,'TexCoord',-1340,-521)
 vec=node(nt,'Mapping',-1132,-534);vec.inputs[2].default_value[2]=-2.64
 vec.inputs[3].default_value[2]=.784
 connect(nt,tc,vec,'Generated')
 im=node(nt,'TexEnvironment',-916,-593);im.image=tex(ASSETS/'alps_field/4k-long.hdr');connect(nt,vec,im)
 cool=blend(nt,im,(.41,.51,.64),.39,'MIX',-645,-535)
 v=node(nt,'SeparateXYZ',-937,-882);connect(nt,tc,v,'Generated')
 band=ramp(nt,v,[(0.,(.78,)*3),(.122,(.84,)*3),(.206,(.62,)*3),(.29,(0.,)*3)],-504,-823,'Z')
 mix1=blend(nt,a,cool,band,'MIX',461,741);connect(nt,mix1,bg)

