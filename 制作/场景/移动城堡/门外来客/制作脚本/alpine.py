"""Alpine cirque; real rippled interface, reflected mountain dome and
world-positioned, wind-strained flower clusters. Distances in metres.
In this set distance d grows away from the bedroom, in world -Y.
"""
from studio import *
from props import props,setprop
from wilds import clump,grid,flora,wash
garden='05 湖畔 · 花海'
far='06 冰斗湖与高岸'
WATER=-3.32
def basin(x,d):
 # Erosion along both margins, with a long sand spit to the left.
 q=x-5.-4.*np.sin(.061*d)
 edge=np.sqrt((q*.878)**2+((d-104.)*1.012)**2)-64.+2.61*np.sin(.186*x+.037*d)+1.17*np.sin(.034*x-.166*d)+.77*np.cos(.381*x+.151*d)
 spit=10.*np.exp(-((x+29.)*.055)**2-((d-61.)*.059)**2)
 return edge+spit
def surface(x,d):
 edge=basin(x,d)
 rise=np.tanh(.173*edge)
 top=(.412*np.sin(.274*d+.136*x)+.286*np.cos(.384*x-.391*d)+.086*np.sin(1.735*x+.434*d)+.038*np.cos(2.313*d-1.23*x)+.026*np.sin(x*4.61+d*2.41))
 slope=(np.clip((abs(x)-14.)*.034,0.,1.)**1.71)*np.clip(edge*.087,0.,1.)
 bluff=(np.clip((d-79.)*.028,0.,1.)*np.clip(edge*.037,0.,1.))
 mountain=(2.7+1.4*np.sin(.094*d)+np.cos(.207*x)+.66*np.sin(.332*d+.071*x))
 sweep=1.7*np.exp(-((d-33.8)*.112)**2)*np.cos(x*.104)
 return WATER+rise*3.58+np.clip(.265*edge,0,1.)*(top+sweep)+slope*mountain*.796+bluff*(4.22+mountain*.83)
def g(x,d):
 edge=math.hypot((x-5.-4.*sin(.061*d))*.878,(d-104.)*1.012)-64.+2.61*sin(.186*x+.037*d)+1.17*sin(.034*x-.166*d)+.77*cos(.381*x+.151*d)+10.*exp(-((x+29.)*.055)**2-((d-61.)*.059)**2)
 top=(.412*sin(.274*d+.136*x)+.286*cos(.384*x-.391*d)+.086*sin(1.735*x+.434*d)+.038*cos(2.313*d-1.23*x)+.026*sin(x*4.61+d*2.41))
 slope=sat((abs(x)-14.)*.034)**1.71*sat(edge*.087)
 bluff=sat((d-79.)*.028)*sat(edge*.037)
 m=(2.7+1.4*sin(.094*d)+cos(.207*x)+.66*sin(.332*d+.071*x))
 return WATER+math.tanh(.173*edge)*3.58+sat(.265*edge)*(top+1.7*exp(-((d-33.8)*.112)**2)*cos(.104*x))+slope*m*.796+bluff*(4.22+m*.83)
def xyz(x,d,dz=0.):return (x,-5.15-d,g(x,d)+dz)
def earth():
 xs=np.r_[np.linspace(-182,-13,126,endpoint=False),np.linspace(-13,13,213,endpoint=False),np.linspace(13,186,146)]
 ds=np.r_[np.linspace(-4,47,286,endpoint=False),np.linspace(47,192,124)][::-1]
 x,d=np.meshgrid(xs,ds);h=surface(x,d)
 mat0=aged('山甸 · 碎叶根层','73903b',.0,.841,'aerial_grass_rock',.127,.872,.09,.546,.142)
 nt=mat0.node_tree;b=nt.nodes.get('Principled BSDF')
 uv=coord(nt,(.053,.053,.14),x=-1332,y=1021)
 breakup=noise(nt,uv,3.5,6,-861,840,.43)
 value=ramp(nt,breakup,[(.19,'293920'),(.389,'426523'),(.48,'648632'),(.65,'96ac46'),(.811,'c3ba54')],-633,974)
 base=b.inputs['Base Color'].links[0].from_node
 grass=blend(nt,base,value,.723,'MIX',-357,1105)
 geo=node(nt,'NewGeometry',-1299,1683)
 split=node(nt,'SeparateXYZ',-1030,1687);connect(nt,geo,split,'Position')
 sea=node(nt,'MapRange',-809,1712);sea.inputs[1].default_value=WATER+.05;sea.inputs[2].default_value=WATER+1.35
 connect(nt,split,sea,'Z')
 grav=img(nt,tex(ASSETS/'lichen_rock/Diffuse.jpg'),-844,1437,uv,'BOX')
 shorecolor=blend(nt,grav,(.518,.479,.389),.387,'MULTIPLY',-460,1562)
 final=blend(nt,shorecolor,grass,sea,'MIX',-217,1279);connect(nt,final,b,0,'Base Color')
 wash(mat0,(.422,.538,.706),.682,26.,243.)
 grid('冰川 · 环岸',x,-5.15-d,h,mat0,far)
def lake():
 # Three travelling normal bands sit above long, geometric swells.
 m=mat('星湖 · 碧水','123c46',.241,.059,.22)
 nt=m.node_tree;bs=nt.nodes.get('Principled BSDF')
 bs.inputs['IOR'].default_value=1.333;bs.inputs['Coat IOR'].default_value=1.333
 bs.inputs['Coat Roughness'].default_value=.07
 geo=node(nt,'NewGeometry',-1726,251)
 up=coord(nt,(.042,.045,.031),x=-1566,y=964)
 swell=noise(nt,up,2.36,5,-855,924,.23)
 c=ramp(nt,swell,[(.13,'083044'),(.5,'154457'),(.87,'26737a')],-474,749)
 connect(nt,c,bs,0,'Base Color')
 prev=None
 for j,(freq,dist,stretch,strength,v0,v1) in enumerate([(1.5,.081,.42,.41,1.13,.548),(4.84,.029,.244,.337,.38,.223),(17.14,.004,.38,.24,-.097,.103)]):
  yy=186-j*493
  off=node(nt,'VectorMath',-1431,yy);off.operation='ADD';connect(nt,geo,off,'Position')
  for fr in range(-19,509,12):
   t=fr/24.
   off.inputs[1].default_value=(v0*t,v1*t,j*.681+t*.025);off.inputs[1].keyframe_insert('default_value',frame=fr)
  uv=node(nt,'VectorMath',-1177,yy);uv.operation='MULTIPLY';uv.inputs[1].default_value=(stretch,1.,.75);connect(nt,off,uv)
  q=noise(nt,uv,freq,3,-891,yy,.172)
  bn=node(nt,'Bump',-509,yy);bn.inputs['Strength'].default_value=strength;bn.inputs['Distance'].default_value=dist;connect(nt,q,bn,0,'Height')
  if prev:connect(nt,prev,bn,0,'Normal')
  prev=bn
 connect(nt,prev,bs,0,'Normal');connect(nt,prev,bs,0,'Coat Normal')
 x,y=np.meshgrid(np.linspace(-84,86,246),np.linspace(-188,-28,238))
 z=WATER+.053*np.sin(.84*x+.922*y)+.041*np.sin(y*1.32-.48*x+.23*np.sin(.64*y))
 surface_o=grid('星湖 · 水面',x,y,z,m,far)
 surface_o.shape_key_add(name='平潮')
 for j in range(2):
  a=surface_o.shape_key_add(name='岸浪 · '+str(j));a.slider_min=-1
  coords=np.column_stack((x.ravel(),y.ravel(),(z+.064*np.sin(.74*x+1.383*y+pi*.5*j)).ravel())).astype(np.float32)
  a.data.foreach_set('co',coords.ravel())
  for fr in range(-4,489,6):
   a.value=.804*sin(fr*.062+pi*.5*j);a.keyframe_insert('value',frame=fr)
def foliage(key):
 options=props(key);mats=set()
 for ms,_ in options:
  for me in ms:
   mats.update(m for m in me.materials if m)
 for m in mats:
  if m.get('calibrated'):continue
  m['calibrated']=1
  nt=m.node_tree;bs=next((s for s in nt.nodes if s.type=='BSDF_PRINCIPLED'),None)
  if not bs:continue
  sa=bs.inputs['Base Color'];tex0=sa.links[0].from_node if sa.links else None
  tag=tex0.image.name if tex0 and tex0.type=='TEX_IMAGE' else ''
  if 'bark' in tag:continue
  alpha=next((ASSETS/key/f for f in ['Alpha.jpg','opacity.jpg','twig_alpha.jpg'] if (ASSETS/key/f).is_file()),None)
  if alpha:
   op=img(nt,tex(alpha,True),-535,-681);cut=node(nt,'Math',-260,-684);cut.operation='GREATER_THAN';cut.inputs[1].default_value=.421
   connect(nt,op,cut);connect(nt,cut,bs,0,'Alpha')
  bs.inputs['Roughness'].default_value=.626
  bs.inputs['Sheen Weight'].default_value=.104
  if tex0 and 'pine' not in key:
   # Thin, backlit petals scatter the sky into the underside.
   if not alpha:
    tx=node(nt,'BsdfTranslucent',-188,581);connect(nt,tex0,tx)
    q=node(nt,'MixShader',396,285);q.inputs[0].default_value=.371;connect(nt,bs,q,0,1);connect(nt,tx,q,0,2)
    connect(nt,q,nt.nodes.get('Material Output') or next(z for z in nt.nodes if z.type=='OUTPUT_MATERIAL'))
   else:
    bs.inputs['Subsurface Weight'].default_value=.062
    bs.inputs['Subsurface Scale'].default_value=.0007
 return options
def wind_bend(me,phase,depth):
 if me.shape_keys:return
 src=obj('造风 · 临时工作副本',me,group=garden)
 src.shape_key_add(name='茎 · 直立')
 n=len(me.vertices);p=np.empty((n,3),'f');me.vertices.foreach_get('co',p.ravel())
 h=max(.0001,float(np.max(p[:,2])));t=np.clip(p[:,2]/h,0.,1.)
 for j in range(2):
  k=src.shape_key_add(name='微风 · '+str(j));k.slider_min=-1.
  deformed=p.copy()
  strength=depth*h*t*t
  deformed[:,0]+=strength*(.84 if j==0 else .437)
  deformed[:,1]+=strength*(.474 if j==0 else -.68)
  deformed[:,2]-=strength*.17
  k.data.foreach_set('co',deformed.ravel())
  for frame in range(-5,493,5):
   s=frame/24.
   k.value=.435*sin(3.81*s+phase+.82*j)+.33*sin(s*5.14+.34*phase+2.7*j)+.21*sin(1.64*s+phase*1.9)
   k.keyframe_insert('value',frame=frame)
 D.objects.remove(src,do_unlink=True)
def wildflower(kind,side,short=False):
 # Petals cup towards the anthers. The centre has a real phyllotactic head.
 rs=random.Random(kind*7123+side*178+143)
 hue=['fff8e7','efb12c','b73c46','cb718c','6279c4','834792'][kind]
 green=mat('细茎','3f671c',0,.716)
 tone=mat('花瓣 · '+hue,hue,0,.518)
 if not tone.get('blush'):
  tone['blush']=1
  nt=tone.node_tree;bs=nt.nodes.get('Principled BSDF')
  attr=node(nt,'Attribute',-905,228);attr.attribute_name='tint'
  rgb=ramp(nt,attr,[(0.,'d69524' if kind in (0,1) else '571b27'),(.32,hue),(.72,hue),(1.,tuple(1.29*c+.041 for c in colors(hue)))],-563,316,'Fac')
  connect(nt,rgb,bs,0,'Base Color')
  bs.inputs['Sheen Weight'].default_value=.34
  trans=node(nt,'BsdfTranslucent',-228,603);connect(nt,rgb,trans)
  q=node(nt,'MixShader',358,267);q.inputs[0].default_value=.337;connect(nt,bs,q,0,1);connect(nt,trans,q,0,2);connect(nt,q,nt.nodes.get('Material Output'))
 head=mat('花心 · 赭黄' if kind<2 else '花药 · 深赭','c68317' if kind<2 else '43251d',0,.73)
 stamen=mat('花粉','ffbd40',0,.78)
 vs=[];fs=[];ids=[];age=[]
 def pt(p,v=.38):
  vs.append(tuple(p));age.append(v);return len(vs)-1
 def face(vertices,i):
  fs.append(vertices);ids.append(i)
 h=rs.uniform(.308,.506);rad1=rs.uniform(.032,.049)
 lean=V((rs.uniform(-.057,.057),rs.uniform(-.063,.071),0))
 def bend(u):return lean*(u*u)+V((.031*u-.029*u*u,.019*sin(u*pi),h*u))
 for i in range(10):
  u=i/9
  for j in range(5):
   a=tau*j/5;p=pt(bend(u)+V((.00169*cos(a),.00169*sin(a),0)))
   if i:
    l=i*5+(j+1)%5;face((p-5,l-5,l,p),0)
 for i in range(5):
  t=.104+i*.139;a=2.4*i+rs.uniform(-.43,.43)
  r=V((cos(a),sin(a),.418));v=Z.cross(r)
  size=rs.uniform(.043,.086)*(1.23-t)
  for j in range(5):
   u=j/4
   for k in [-1,0,1]:
    p=pt(bend(t)+r*(size*u)+v*(size*.168*k*sin(pi*u))+Z*(.016*sin(pi*u)+.002*(1.-abs(k))))
    if j and k!=-1:face((p-4,p-3,p,p-1),0)
 q=Euler((rs.uniform(-.69,.24),rs.uniform(-.388,.376),rs.uniform(0,6))).to_quaternion()
 # Face some blossoms towards the approaching camera.
 q=Euler((rs.uniform(-.984,-.136),rs.uniform(-.64,.68),rs.uniform(-.382,.583))).to_quaternion()
 c=bend(1.)
 count=[18,13,7,9,7,9][kind]
 for j in range(count):
  a=tau*j/count+rs.uniform(-.089,.079);v=V((cos(a),sin(a),0));ac=Z.cross(v)
  r=rad1*rs.uniform(.84,1.16);taper=rs.uniform(.191,.438) if count<11 else rs.uniform(.095,.218)
  depth=rs.uniform(.016,.037) if kind in (2,3) else rs.uniform(-.007,.018)
  for l in range(5):
   u=l/4
   for k in range(-2,3):
    x=k*.5
    d=v*(r*(.143+.857*u)-.00148*abs(x)*u)+ac*(x*taper*r*(.15+sin(u*pi*.869)**.85))+Z*(depth*u*u-.0041*sin(u*pi)+.00217*x*x+.00171*sin(x*3+u*6))
    p=pt(c+q@d,sat(u+.046*x))
    if l and k!=-2:face((p-6,p-5,p,p-1),1)
 for j in range(28 if short else 92):
  a=j*2.399963;d=sqrt((j+.5)/(28 if short else 92))
  center=c+q@V((cos(a)*d*rad1*.247,sin(a)*d*rad1*.247,.0068-.005*d*d))
  r=.0023 if short else .00161
  for y in range(3):
   a=y*tau/3;pt(center+q@V((r*cos(a),r*sin(a),-.001)))
  p=pt(center+q@V((0,0,rs.uniform(.00021,.00168))))
  for k in range(3):face((p-3+k,p-3+(k+1)%3,p),2 if j%5 else 3)
 o=mesh('小野花',vs,fs,green,group=garden,smooth=True)
 for m in [tone,head,stamen]:o.data.materials.append(m)
 o.data.polygons.foreach_set('material_index',np.int32(ids));o.data.attributes.new('tint','FLOAT','POINT').data.foreach_set('value',np.float32(age))
 me=o.data;o.hide_render=True;o.hide_set(True)
 wind_bend(me,kind*3.28+.27*side,.254)
 return ([me],V((rad1*2,rad1*2,h)))


def carpet():
 rs=random.Random(79542)
 shades=['374c18','60812a','97b637','d3bf7a']
 mats=[mat('细草 '+h,h,0,.611)for h in shades]
 for m in mats:
  nt=m.node_tree;bs=nt.nodes.get('Principled BSDF')
  tx=node(nt,'BsdfTranslucent',22,560);tx.inputs[0].default_value=m.diffuse_color
  q=node(nt,'MixShader',382,280);q.inputs[0].default_value=.329;connect(nt,bs,q,0,1);connect(nt,tx,q,0,2);connect(nt,q,nt.nodes.get('Material Output'))
 groups=[clump('密草 · 弯曲'+str(i),mats,i,True) for i in range(10)]
 for v in groups:v.hide_render=True;v.hide_set(True)
 for i in range(2790):
  d=rs.uniform(3.5,39.33);x=rs.uniform(-1,1)*(4.71+.19*d)
  if i%4==0:x=rs.uniform(-4.,3.26);d=rs.uniform(8.,25.)
  z=g(x,d)
  if z<WATER+.14:continue
  q=rs.choice(groups)
  s=rs.uniform(.674,1.61)*(.9+.14*sin(d*1.41+.67*x)+.15*cos(x*1.72-.07*d))
  o=dup(q,(x,-5.15-d,z-.025),(0.,0.,rs.uniform(-.37,.39)),(1.69*s,1.64*s,s*1.217),group=flora,name='风线')
 meadow=[]
 for key in ['grass_bermuda_01','grass_medium_02']:
  for piece in foliage(key)[:4]:
   for m in piece[0]:wind_bend(m,rs.random()*tau,.231)
   meadow.append(piece)
 for i in range(515):
  x=rs.uniform(-6.,6.34);d=rs.uniform(8.,35.)
  p=rs.choice(meadow)
  if g(x,d)<WATER+.23:continue
  setprop(p,xyz(x,d,-.013),rs.uniform(.243,.83),rs.uniform(-.647,.67),flora,stretch=(1,1,.963))
def flowers():
 rs=random.Random(513)
 meadow=[]
 for k in range(6):meadow.append([wildflower(k,j,True)for j in (2,3)])
 scans=[]
 for key in ['flower_empodium','flower_ursinia','flower_gazania','periwinkle_plant','flower_heliophila','flower_stinkkruid']:
  batch=foliage(key)[:3]
  for ms,dim in batch:
   for m in ms:wind_bend(m,rs.uniform(-2,2),.224 if key!='periwinkle_plant' else .145)
  scans.append(batch)
 for j in range(355):
  u=rs.uniform(-1,1)
  d=rs.uniform(5.17,36.31)
  x=u*(4.613+.31*d)
  if j%3==0:d=rs.uniform(9.,24.5);x=rs.uniform(-4.82,4.)
  index=rs.choices(range(6),[29,23,19,14,12,6])[0]
  p=rs.choice(meadow[index])
  count=rs.randint(5,18)
  span=rs.uniform(.175,.714)
  for k in range(count):
   qx,qd=x+rs.gauss(0.,span),d+rs.gauss(0.,span)
   if g(qx,qd)<WATER+.235:continue
   z=rs.uniform(.27,.61)*(1.+.122*cos(d*.71+1.3*x))
   branch=p if k%3 else rs.choice(meadow[index])
   if k%8==3:branch=rs.choice(rs.choice(scans));z*=.84
   if (qx+1.1)**2+(qd-14.4)**2<.42:continue
   setprop(branch,xyz(qx,qd,-.023),z,rs.uniform(-1.07,1.18),garden,stretch=(1,1,rs.uniform(.78,1.22)))
 for j,(x,d,id0) in enumerate([(-1.14,14.481,2),(-1.019,14.635,0),(-1.273,14.634,1),(-.921,14.011,3),(-.752,14.47,0)]):
  a=wildflower(id0,j+7,False)
  setprop(a,xyz(x,d,-.019),.638-j*.039,rs.uniform(-.24,.217),garden,stretch=(1.15,1.15,1.))
 # A sagging band of small, low wildflowers extends beyond the close plots.
 verts=[];faces=[];ids=[];grass=mat('茎 · 远处','66752a',0,.868)
 colors=['efdc9a','f7eac5','fbba4f','bb6556','ba88be','8e93bb']
 blooms=[mat('花甸 · '+a,a,0,.621) for a in colors]
 for j in range(752):
  x0=rs.uniform(-32.,37.);y0=rs.uniform(11.,45.2)
  color=rs.randrange(6)
  for k in range(16):
   x=x0+rs.gauss(0.,.713);d=y0+rs.gauss(0.,.72)
   if abs(x)<5 and d<25. or g(x,d)<WATER+.36:continue
   c=V(xyz(x,d,-.018));m=len(verts)
   height=rs.uniform(.169,.43);radius=rs.uniform(.023,.055)
   h=c+Z*height;verts.extend((tuple(c),tuple(c+X*.014),tuple(h)))
   faces.append((m,m+1,m+2));ids.append(0)
   for l in range(6):
    a=l*tau/6
    verts.append(tuple(h+V((radius*cos(a),radius*sin(a),.011-radius*.398*sin(a)))))
   for l in range(6):faces.append((m+2,m+3+l,m+3+(l+1)%6));ids.append(1+color)
 o=mesh('花毯 · 远景',verts,faces,grass,group=garden,smooth=True)
 for m in blooms:o.data.materials.append(m)
 o.data.polygons.foreach_set('material_index',np.asarray(ids,'i'))
def forest():
 rs=random.Random(8831)
 # Distant firs, not billboard images. A shaft carries irregular overlapping
 # whorls with bare gaps on the windward side.
 needled=[mat('冷杉 · '+c,c,0,.788)for c in ['213629','253e2d','1a2a20','324834','425739']]
 for m in needled:wash(m,(.305,.38,.482),.77,38.,292.)
 wood=mat('冷杉 · 树干','332823',0,.81)
 trees=[]
 for i in range(9):
  vs=[];fs=[];assign=[]
  for j in range(6):
   a=tau*j/6;vs.extend([(.017*cos(a),.017*sin(a),-.046),(.003*cos(a),.003*sin(a),1.)])
  for j in range(6):fs.append((j*2,(j*2+2)%12,(j*2+3)%12,2*j+1));assign.append(0)
  span=rs.uniform(.129,.211)
  for l in range(16):
   t=(l+.6)/16
   for j in range(rs.randint(6,10)):
    theta=j*tau/7+l*2.38+rs.uniform(-.427,.547)
    u=V((cos(theta),sin(theta),0));v=Z.cross(u)
    p=V((0,0,.085+t*.897));q=span*(1.1-t)**.648*rs.uniform(.592,1.25)
    start=len(vs);tone=rs.choices(range(1,6),[23,31,19,14,13])[0]
    for a,b,z in [(0,0,.039),(.47,.256,-.1),(.53,.039,.115),(.44,-.235,-.12),(1,0,-.17),(.74,.156,-.146),(.72,-.145,-.19)]:
     vs.append(tuple(p+a*q*u+b*q*v+Z*(z*q+rs.uniform(-.012,.012))))
    for order in [(0,1,2),(2,3,0),(2,1,5),(3,2,6),(5,4,2),(2,4,6)]:
     fs.append(tuple(start+k for k in order));assign.append(tone)
  temp=mesh('冷杉种源',vs,fs,wood,group=far,smooth=True)
  for m in needled:temp.data.materials.append(m)
  temp.data.polygons.foreach_set('material_index',np.array(assign,'i'))
  temp.hide_render=True;temp.hide_set(True);trees.append(temp)
 for i in range(2140):
  theta=rs.uniform(.0,tau);d=104+rs.uniform(62,97)*sin(theta);x=6+rs.uniform(67,110)*cos(theta)
  if abs(x)<37 and d<100:continue
  z=g(x,d)
  if z<WATER+.42:continue
  h=rs.uniform(3.29,10.2)*(1.+sin(.053*d-.17*x)*.23)
  dup(rs.choice(trees),(x,-5.15-d,z-.18),r=(rs.uniform(-.07,.06),rs.uniform(-.07,.07),rs.uniform(-pi,pi)),sc=(h,h,h),group=far,name='林线')
 rock=props('rock_moss_set_02')+props('rock_07')
 for i in range(685):
  if i<236:
   x=rs.uniform(-26,26);d=rs.uniform(33.,45.29)
  else:
   theta=rs.uniform(0.,tau);x=5.+rs.uniform(60.,83.)*cos(theta);d=104.+rs.uniform(58.,75.)*sin(theta)
  if abs(x)<4.2 and d<39.:continue
  h=rs.uniform(.312,3.532) if d<52. else rs.uniform(.9,7.32)
  if g(x,d)<WATER-1.17:continue
  setprop(rs.choice(rock),xyz(x,d,-h*.216),h,(rs.uniform(-.18,.13),rs.uniform(-.22,.22),rs.uniform(0,tau)),far)
 pines=foliage('pine_sapling_small')
 for x0,d0 in [(-18.,25.6),(24.,28.2),(-24.,37.6),(41.,42.33),(-43.,51.27),(35.,40.97)]:
  for j in range(11):
   x=x0+rs.gauss(0,2.44);d=d0+rs.gauss(0,2.24)
   if g(x,d)<WATER+.131:continue
   setprop(rs.choice(pines),xyz(x,d,-.17),rs.uniform(1.81,7.73),rs.uniform(-pi,pi),far,stretch=(1,1,1.14))

