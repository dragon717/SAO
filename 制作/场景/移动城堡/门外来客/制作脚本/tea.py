"""Set dressing for the existing breakfast table. Retain the cloth, seats,
boards and apron. Replace the grouped gameplay dishes only in this copy."""
from studio import *
from guest import book
from props import props,place,setprop
G='12 搪瓷与茶点'
def clear(o):
 bm=bmesh.new();bm.from_mesh(o.data)
 remove=[]
 for f in bm.faces:
  p=o.matrix_world@f.calc_center_median()
  if p.z>.87577 and abs(p.x+1.886)<1.26 and abs(p.y-2.511)<.733:remove.append(f)
 bmesh.ops.delete(bm,geom=remove,context='FACES')
 bm.to_mesh(o.data);bm.free();o.data.update()
def china(indices,p,zoom,yaw):
 models,_=props('tea_set_01',True)[0]
 m=[models[i] for i in indices]
 v=np.array([v.co[:]for me in m for v in me.vertices])
 low=v.min(0);hi=v.max(0)
 middle=(low+hi)*.5;middle[2]=low[2]
 root=obj('蓝花 · 茶具',p=p,r=(0,0,yaw),group=G)
 root.scale=(zoom,)*3
 for me in m:obj(me.name,me,p=-V(middle),parent=root,group=G)
 return root,v-middle
def tea(x,y,z,yaw,index=0):
 saucer,v=china([4+index],(x,y,z),1.39,yaw)
 c,rim=china([index],(x,y,z+.0078),1.29,yaw)
 # Register the meniscus to the circular top edge, excluding the handle.
 h=rim[:,2].max();top=rim[rim[:,2]>.971*h]
 a,b,c1=np.linalg.lstsq(np.column_stack((2*top[:,0],2*top[:,1],np.ones(len(top)))),(top[:,:2]**2).sum(1),rcond=None)[0]
 radius=sqrt(a*a+b*b+c1)
 if not .023<radius<.063:a,b,radius=0.,.007,.049
 water=mat('红茶 · 热液','3d1907',.151,.064,.483,.12)
 turn('茶 · 表面',(a,b,h-.008),[(radius*.2,-.006),(radius*.826,-.004),(radius*.888,.001),(radius*.865,.00015),(radius*.814,0),(.0001,0)],water,64,parent=c,group=G,caps=False)
 for i in range(14):
  q=.63+i*.034
  orb('茶沫',(a+radius*.835*cos(q),b+radius*.835*sin(q),h-.008),U(.00031,.00097),mat('茶 · 乳沫','ba8441',.21,.25),c,G,8)
def setup(items):
 clear(items['Breakfast'])
 for label in ['MoveBread0','MoveBread1','MoveBread2','MoveBread3','MoveBread4','MoveSlice','MoveSliceB','MoveToast','MoveToastB','MoveCoffee','MoveCeylon','MoveCoffeeFill','MoveCeylonFill','SharePlate']:
  if label in items:D.objects.remove(items.pop(label),do_unlink=True)
 tea(-2.655,2.117,.876,.86)
 tea(-1.084,2.111,.876,-.83,1)
 china([8,9],(-1.239,2.712,.876),1.537,1.31)
 china([6,7],(-2.341,2.403,.876),1.24,-.13)
 china([2],(-1.865,2.301,.893),1.87,.36)
 china([3],(-2.612,2.777,.876),1.71,.075)
 for i,(x,y,tag,sz,angle) in enumerate([
 (-1.946,2.362,'food_apple_01',.129,-.47),(-1.814,2.314,'food_pears_asian_01',.123,1.08),(-1.908,2.247,'food_lime_01',.083,.36),
 (-2.606,2.79,'food_pomegranate_01',.158,.04),(-2.712,2.72,'food_ginger_01',.119,-.8422),
 (-1.669,2.914,'food_pomegranate_01',.142,-.82),(-1.899,2.976,'food_apple_01',.117,.21),(-1.739,2.788,'food_apple_01',.108,-.915)]):
  place(tag,(x,y,.904 if i<3 else .886 if i<5 else .892),sz,angle,G)
 for i,(x,y) in enumerate([(-2.518,2.701),(-2.543,2.866),(-1.835,2.173),(-2.206,2.124),(-1.488,2.246)]):
  place('food_lychee_01',(x,y,.891 if i<2 else .916 if i==2 else .896 if i==3 else .876),.049,.37*i,G)
 place('wooden_spoon',(-2.371,2.044,.878),.243,-.11,G)
 place('brass_vase_02',(-2.244,3.014,.878),.324,.68,G)
 book((-1.02,3.024,.876),.341,.238,.036,'5b3925',.047)
 book((-1.028,3.014,.912),.324,.207,.041,'334841',-.105)
 for j in range(9):
  x=-2.244;y=3.014
  a=j*tau/9.
  pt=V((x+cos(a)*U(.108,.193),y+sin(a)*U(.108,.192),U(1.384,1.57)))
  begin=V((x,y,1.17));m=mat('枯枝','865923',.02,.65)
  pipe('干花 · 茎',[begin,begin.lerp(pt,.54)+Z*.024,pt],.00173,m,group=G)
  for k in range(10):
   q=pt+V((U(-.032,.032),U(-.03,.034),U(-.049,.038)))
   pipe('干花 · 支茎',[pt-.043*Z,q],.00052,m,group=G,detail=0)
   orb('干花 · 穗',q,(.0036,.0036,.0068),mat('满天星','b68c52',0,.79),group=G,n=7,r=(.3,1.41*k,.46*k))
 for j in range(126):
  x=U(-2.904,-.818);y=U(1.946,2.943)
  q=(x,y,.895 if abs(x+1.89)<.346 else .877)
  sz=U(.00051,.00331)
  orb('碎屑',q,(sz,sz*.74,sz*.46),mat('干籽','664422',.02,.782),group=G,n=6)
def voile():
 # Pole stay and a light lower edge with enough clearance for the sofa.
 m=mat('棉纱 · 透光','fae9cb',.0,.861)
 nt=m.node_tree;bs=nt.nodes.get('Principled BSDF')
 bs.inputs['Sheen Weight'].default_value=.423
 threads=coord(nt,(232.,152.,230.));n=noise(nt,threads,4.73,2)
 bn=node(nt,'Bump',-261,-322);bn.inputs['Distance'].default_value=.0003;bn.inputs['Strength'].default_value=.235
 connect(nt,n,bn,0,'Height');connect(nt,bn,bs,0,'Normal')
 t=node(nt,'BsdfTranslucent',-158,543);t.inputs[0].default_value=col('ffe6bb')
 mix1=node(nt,'MixShader',339,295);mix1.inputs[0].default_value=.44;connect(nt,bs,mix1,0,1);connect(nt,t,mix1,0,2)
 tr=node(nt,'BsdfTransparent',292,489)
 mix2=node(nt,'MixShader',620,293);mix2.inputs[0].default_value=.57;connect(nt,mix1,mix2,0,1);connect(nt,tr,mix2,0,2);connect(nt,mix2,nt.nodes.get('Material Output'))
 gold=mat('窗帘 · 织金线','b99d59',.37,.63)
 for side in [-1.,1.]:
  pts=[];fs=[];wts=[];n=64;h=18
  for j in range(h+1):
   v=j/h
   for k in range(n+1):
    u=k/n;curl=tau*(4.4*u+v*.145*sin(u*7.89)+.5*side)
    x=-4.918+(.049-.018*v)*cos(curl)+.124*v**2
    y=3.003+side*(1.742-u*(.733+.121*v+.052*sin(v*tau))+.019*sin(u*13.17+v*3.53)+v**3*.096)
    z=2.904-v*(1.923-.017*cos(curl)+.008*sin(curl*.54)+.023*sin(u*2.1))
    pts.append((x,y,z));wts.append(v**1.55*(.055+.021*cos(curl))*(.63+.475*u))
    if j*k:
     a=j*(n+1)+k;fs.append((a-n-2,a-n-1,a,a-1))
  o=mesh('轻纱 · 风眼',pts,fs,m,group=G,smooth=True)
  o.data.materials.append(gold)
  for f in o.data.polygons:
   if f.index%n==n-2:f.material_index=1
  o.shape_key_add(name='自然落幅')
  for j in range(2):
   key=o.shape_key_add(name='气流 '+str(j));key.slider_min=-1
   for k,(x,y,z) in enumerate(pts):
    key.data[k].co.x+=wts[k]*sin(2.78*y+1.03*z+1.57*j)
    key.data[k].co.y+=wts[k]*.26*cos(3.4*y+z*6+j*1.57)
   for f in range(1,S.frame_end+6,7):
    key.value=.365*sin(f*.047+j*1.57)+.43*cos(f*.09+.41*side)
    key.keyframe_insert('value',frame=f)

