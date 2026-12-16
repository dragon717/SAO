"""The southern square. Colonnade, transfer stone, compass, a walk to the north."""
from cinema import *
from surfaces import material, pbr, plain,lamp
PLAZA=45.
PALACE=133.
OFFSET=334.
# Everything exported in game coordinates uses (east, up, OFFSET - north).
def collider(col,name,at,size,yaw=0,kind='box'):
    ob=empty('∷ '+name,at,col)
    ob.empty_display_type='CUBE' if kind=='box' else 'CIRCLE'
    ob.empty_display_size=.5
    ob.scale=size;ob.rotation_euler.z=yaw;ob['shape']=kind
    ob.hide_render=True;ob.hide_set(True)
    return ob
def flag(col,name,pos,yaw,w,h,color,phase=0,game='plaza',trim=True):
    rng=random.Random(int(phase*1000))
    rows,cols=20,10
    pts=[];uv=[];rgb=[]
    for j in range(rows+1):
        v=j/rows
        for i in range(cols+1):
            u=i/cols
            fringe=max(0.,(v-.82)/.18)
            x=w*(u-.5)+v**1.7*.32*w
            y=.048*w*sin(u*8*pi+v*3)+.13*w*sin(v*pi*1.6+u*2.3+phase)*v-v*.21
            z=-v*h+fringe*.42*w*abs(2*u-1)
            pts.append((x,y,z))
            uv.append((u,v))
            tone=rng.uniform(.81,1.)*(.82+.15*cos(v*6.3))
            rgb.append(mul(color,tone))
    # Face normal points into the court.
    ob=obj_arrays(name,pts,gridfaces(rows+1,cols+1)[:,::-1].copy(),col,'Woad banner' if trim else 'Dyed',uv,rgb,False,game)
    ob.location=pos;ob.rotation_euler.z=yaw
    ob['sail']=True
    ob.shape_key_add(name='Hoist')
    for j in range(2):
        key=ob.shape_key_add(name=('Gust','Return')[j])
        for hnd,co in enumerate(pts):
            u,v=uv[hnd]
            key.data[hnd].co=V(co)+V((.15*w*v*v*(1 if j else -1),.21*w*v*sin(v*6-j*1.5+phase+u*3),.082*v*v*h*(1+sin(u*4+v*6-2*j))))
        for f in range(168,1012,9):
            key.value=.44+.32*sin(f*.106+phase-1.7*j)+.117*sin(.193*f+phase+v+j)
            key.keyframe_insert(data_path='value',frame=f)
    return ob
def masonry_ring(b,r0,r1,z,drop,n,m,rng,seam=.012,col=(1.,1.,1.),offset=0):
    for j in range(n):
        a=tau*j/n+offset+seam/(r0+r1);q=tau*(j+1)/n+offset-seam/(r0+r1)
        base=[polar(a,r0),polar(a,r1),polar(q,r1),polar(q,r0)]
        z1=z+rng.uniform(-.0025,.002)
        u=rng.uniform(-21,21);v=rng.uniform(-21,21)
        d=r1-r0;t=(r0+r1)*pi/n
        b.poly([pt+UP*z1 for pt in base],m,mul(col,rng.uniform(.74,1.)),[(u,v),(u,v+d),(u+t,v+d),(u+t,v)])
        for p,k in ((1,2),(3,0),(0,1),(2,3)):
            b.poly((base[p]+UP*(z-drop),base[k]+UP*(z-drop),base[k]+UP*z1,base[p]+UP*z1),m,mul(col,.57))
def pavement(col,collisions):
    rng=random.Random(820)
    pbr('Tread','patterned_cobblestone_02',2.41,(1.16,1.18,1.19),.84,normal=.65,weather=.82,damp=True,displace=.014)
    a=Batch()
    # A fine relief patch and a coarse continuation share exact texture coordinates.
    for x0,x1,y0,y1 in [(-650,-17,-218,357),(17,650,-218,357),(-17,17,-218,-24),(-17,17,7,357)]:
        a.poly(((x0,y0,-.01),(x1,y0,-.01),(x1,y1,-.01),(x0,y1,-.01)),'Pavement',.87)
    a.put('Ground · bonded setts',col,game='pavement')
    img=bpy.data.images.load(str(SRC/'cobblestone_floor_08/Displacement.jpg'),check_existing=True)
    img.colorspace_settings.name='Non-Color'
    data=np.empty(img.size[1]*img.size[0]*4,dtype=np.float32)
    img.pixels.foreach_get(data)
    h=data.reshape(img.size[1],img.size[0],4)[:,:,0]
    y,x=np.mgrid[-24:7:531j,-17:17:585j]
    u=np.mod(x/1.72,1.)
    v=np.mod(y/1.72,1.)
    z=h[(v*h.shape[0]).astype(int),(u*h.shape[1]).astype(int)]
    w=np.clip(np.minimum(np.minimum(x+17,17-x),np.minimum(y+24,7-y))*4,0.,1.)
    z=(z-.5)*.055+.003*(np.cos(x*.85)*np.sin(y*.93)+np.sin(x*.28+y*2.9))
    z=w*z-(1-w)*.01
    pts=np.stack((x,y,z),axis=-1)
    rgb=np.ones_like(pts)*.87
    obj_arrays('Treads · measured relief',pts,gridfaces(*x.shape),col,'Pavement',np.stack((x,y),axis=-1),rgb)
    b=Batch();b.box((0,-8.5,-.039),(34.03,31.05,.058),'Pavement',.87,uv0=(0,-8.5))
    ob=b.put('Low-poly treads · headset',col,game='pavement');ob.hide_render=True;ob.hide_set(True)
    a=Batch()
    for r,width,n in [(2.35,.34,24),(3.1,.26,32),(4.01,.64,42),(5.2,.29,53),(7,.4,64),(7.5,.19,72),(12.2,.38,92),(12.8,.21,110),(22,.56,142),(34,.53,151),(43.4,.84,179)]:
        masonry_ring(a,r,r+width,.03,.12,n,'Stones' if width<.4 else 'Blocks',rng,.014)
    a.put('Compass · individual voussoirs',col,.009,game='plaza',segments=1)
    a=Batch()
    for r in (2.84,3.91,4.69,6.95,7.47,12.68,22.62):
        a.torus((0,0,.019),r,.024,'Brass',.91,n=324,section=6)
    for i in range(64):
        t=i*tau/64
        r=7.88
        p=polar(t,r)+UP*.019
        h=3.65 if i%8==0 else 1.42 if i%4==0 else .56 if not i%2 else .28
        wid=.29 if not i%8 else .086
        l=p+polar(t+pi*.5,wid);q=p+polar(t-pi*.5,wid)
        a.poly([l,q,p+polar(t,h)],'Verde' if i%4 else 'Gilt')
        if not i%8:
            a.rod(l,p+polar(t,h),.015,'Gilt');a.rod(q,p+polar(t,h),.015,'Gilt')
        if not i%2:
            a.cyl(polar(t,5.83)+UP*.021,.063,.035,'Gilt',n=12)
    a.put('Bronze · eight bearings',col,game='plaza')
    a=Batch()
    for j in range(2100):
        x=rng.uniform(-16,16);y=rng.uniform(-22,10)
        if x*x+y*y<8.:continue
        r=.004+rng.random()**5*.036
        a.sphere((x,y,.007),(r*.86,r*1.3,r*.47),'Tuff',rng.uniform(.12,.86),5,3,rot=(0,0,rng.random()*tau))
    for i in range(176):
        x=rng.uniform(-28,29);y=rng.uniform(-32,36)
        if min(abs(x),abs(y))<.4:continue
        t=rng.uniform(0,tau);r=rng.uniform(.046,.101)
        p=V((x,y,.018))
        u=polar(t,r);v=polar(t+pi/2,.41*r)
        c=rng.choice(('#a07125','#ac6c3c','#83933a','#77682c'))
        a.poly([p-u,p-v,p+u+UP*.023,p+UP*.008],'Dyed',c)
        a.poly([p-u,p+UP*.008,p+u+UP*.023,p+v],'Dyed',c)
    a.put('Gravel · fallen elm leaves',col)
    a=Batch()
    # Low-relief runnels with dark wet margins; no offsets between media.
    for j in range(51):
        x=rng.uniform(-17,18);y=rng.uniform(-25,11)
        if x*x+y*y<10:continue
        angle=rng.random()*tau
        u=polar(angle,rng.uniform(.17,.86));v=polar(angle+pi*.5,rng.uniform(.097,.35))
        a.poly([(V((x,y,.0034))+rng.uniform(.64,1.12)*(u*cos(a)+v*sin(a))) for a in np.linspace(0,tau,22,endpoint=False)],'Rain',rng.uniform(.5,.8))
    a.put('Pooled rainfall',col,game='plaza')
def crystal(col,collisions):
    rng=random.Random(3905)
    a=Batch()
    for r,z,d,m in [(2.31,.05,.17,'Blocks'),(2.17,.132,.119,'Black iron'),(2.08,.195,.073,'Blocks'),(1.91,.236,.051,'Patina'),(1.74,.269,.032,'Gilt'),(1.69,.279,.04,'Basalt')]:
        a.cyl((0,0,z),r,d,m,n=96,shade=False)
    for j in range(16):
        t=tau*j/16
        p=polar(t,1.45)
        a.box(p+UP*.284,(.39,.17,.088),'Brass',rot=t)
        a.box(p+UP*.326,(.29,.07,.022),'Verde',rot=t)
        a.cyl(polar(t,2.12)+UP*.195,.063,.05,'Gilt',n=8)
    a.put('Socket · incised brass and slate',col,.011,game='plaza')
    collider(collisions,'Transfer plinth',(0,0,.12),(4.42,4.42,.26),kind='cylinder')
    mat,s=material('Aqua beryl')
    p=s.node('TexCoord',-6)
    n=s.noise(p.outputs['Generated'],4.8,5,.65,-5)
    z=s.node('SeparateXYZ',-5,inputs=[p.outputs['Generated']]).outputs[2]
    grade=s.ramp(z,[(0.,'#004d6a'),(.21,'#17788c'),(.48,'#c5fbff'),(.5,'#a9effb'),(.53,'#63cfe9'),(.8,'#0d637a'),(1.,'#3297ba')],-3)
    f=s.node('LayerWeight',-4,inputs={'Blend':.28}).outputs[1]
    facets=s.product(s.color(-4),s.ramp(f,[(.0,.36),(.66,1.)],-2),-1)
    glass=s.product(facets,grade,0)
    veins=s.ramp(n,[(.1,.12),(.56,.67),(.63,1.)],-3)
    gloss=s.product(glass,veins,1)
    bs=s.principled(glass,.123,.27,None,gloss,1.84,.29,**{'IOR':1.53,'Coat Weight':1.,'Coat Roughness':.069})
    s.output(bs.outputs[0]);mat['base']=[.087,.59,.77];mat['glow']=.82;mat['metallic']=.39;mat['rough']=.12
    b=Batch()
    rings=[]
    for i,(z,r,t) in enumerate([(-2.23,.002,.0),(-.12,1.45,.0),(.0,1.51,.0),(.10,1.45,.0),(1.36,.72,.27),(2.24,.003,.1)]):
        rings.append([polar(tau*j/8+t,r)+UP*z for j in range(8)])
    for j in range(8):
        for k in range(len(rings)-1):
            p,q=rings[k],rings[k+1];l=(j+1)%8
            a0,a1,b1,b0=p[j],p[l],q[l],q[j]
            if k in (1,2):b.poly((a0,a1,b1,b0),mat,.97)
            else:
                b.poly((a0,a1,b0),mat,rng.uniform(.17,.96));b.poly((a1,b1,b0),mat,rng.uniform(.26,.87))
    ob=b.put('Transfer · 8-sided crystal',col,.021,game='crystal')
    for f in range(161,1060,12):
        ob.location=(0,0,3.37+.087*sin(.043*f))
        ob.rotation_euler=(0,0,.0043*f)
        putkey(ob,'location rotation_euler',f)
    lamp('Refraction','#98f7ff',4.5,True)
    a=Batch()
    for i in range(109):
        t=rng.random()*tau
        r=1.1+rng.random()*1.12
        p=polar(t,r)+UP*rng.uniform(.28,4.89)
        r0=rng.uniform(.0014,.011)
        a.sphere(p,(r0,r0,r0*rng.uniform(1.07,2.17)),'Refraction',rng.uniform(.07,.9),n=5,h=3)
    ob=a.put('Salt light',col)
    keys(ob,'rotation_euler',[(176,(0,0,-.51)),(432,(0,0,.79))])
    keys(ob,'location',[(176,(0,0,-.29)),(432,(0,0,1.1))])
    light(col,'Return through the stone',(0.,-.13,1.5),None,91,'#64eaff',.7,kind='POINT',shadow=False)
def arcades(col,collisions):
    rng=random.Random(8704)
    # Eight approach roads, with the larger cuts toward the palace and market.
    n=64;h=tau/n;radius=PLAZA;w=2*radius*math.tan(h/2)
    for j in range(n):
        if j%8 in (0,7):continue
        a=(j+.5)*h
        center=polar(a,radius)
        b=Batch(center,a-pi/2)
        b.box((0,2.87,5.46),(w+.62,1.84,11.21),'Rampart',rng.uniform(.84,1.))
        b.box((0,.52,.18),(w+.13,3.1,.39),'Lichen',.91)
        b.box((0,.4,.455),(w+.13,3.3,.16),'Blocks')
        b.arcade(0,0,6.46,w*.5,10.45,1.06,'Blocks',(.83,.765,.731),16,.93)
        b.arch(0,-.61,6.46,w*.46,.41,.45,'Blocks',lambda _:rng.uniform(.67,.98),17,.01,.143,.94)
        for z,d,y,m in [(8.93,.212,1.8,'Verde'),(9.25,.44,1.61,'Blocks'),(9.57,.19,1.95,'Tuff'),(10.51,.41,2.38,'Blocks'),(10.85,.22,2.51,'Slates')]:
            b.box((0,0,z),(w+.27,y,d),m)
        for k in range(7):
            b.box((-w*.42+k*w*.14,-.9,9.97),(.24,.39,.69),'Tuff')
            b.box((-w*.427+k*w*.14,-.91,9.44),(.18,.35,.28),'Lime')
        for k in (-1,1):
            b.box((k*.45,1.917,3.58),(.15,.091,1.26),'Pitch')
        b.put('Portico · bay %02d'%(j+1),col,.023,game='plaza',segments=1)
        collider(collisions,'Bay %02d'%j,center+polar(a,1.49)+UP*5.,(w+.4,4.9,10.55),a-pi/2)
    for j in range(n):
        if j%8==0:continue
        a=j*h;p=polar(a,radius/math.cos(h*.5))
        b=Batch(p,a-pi*.5)
        b.box((0,.3,.39),(1.41,2.68,.78),'Blocks')
        b.lathe((0,-.69,0),[(.42,.79),(.92,.77),(.98,.64),(1.11,.57),(1.23,.61),(1.43,.59),(1.57,.51),(2.,.685),(2.72,.65),(4.1,.434),(5.09,.391),(5.19,.45),(5.35,.45),(5.49,.54),(5.72,.53),(5.81,.70),(6.39,.71),(6.5,.8)],'Tuff',n=16,shade=False)
        for z,r,d in [(1.19,.63,.076),(1.56,.556,.079),(4.97,.405,.051),(5.37,.493,.068),(5.81,.716,.16),(6.21,.736,.086)]:
            b.cyl((0,-.69,z),r,d,'Brass' if z<5.5 else 'Patina',n=16)
        b.box((0,-.33,7.8),(1.14,2.45,3.12),'Wall',(.78,.665,.66))
        b.box((0,-.57,8.),(.81,2.08,4.17),'Blocks',(.7,.54,.467))
        b.box((0,-.52,10.22),(.68,1.93,2.22),'Tuff')
        b.lathe((0,-.65,0),[(11.21,.65),(11.49,.65),(11.71,.48),(12.02,.19),(12.25,.13),(12.69,0)],'Patina',n=8,shade=False)
        if j%2==0 or j%8 in (1,7):
            b.rod((0,-1.15,10.61),(1.38,-3.83,10.61),.061,'Gunmetal')
            b.rod((0,-1.55,9.45),(.88,-2.86,10.6),.034,'Gunmetal')
            b.sphere((1.39,-3.84,10.61),.152,'Gilt')
            flag(col,'Woad · %02d'%j,b.world((.91,-2.98,10.46)),a+.499,1.66,4.45,'#224060' if j%8 not in (3,5) else '#6b2e2b',j*.74)
        b.put('Gallery · column %02d'%(j+1),col,.015,game='plaza',segments=1)
def lamps(col,points,tag='plaza'):
    b=Batch()
    b.lathe((0,0,0),[(-.19,.215),(.16,.215),(.21,.157),(.43,.104),(.62,.08),(.7,.072),(2.98,.044),(3.06,.094),(3.12,.113),(3.22,.17)],'Gunmetal',14)
    for z,r in [(.21,.171),(.63,.106),(2.98,.083),(3.22,.235)]:
        b.cyl((0,0,z),r,.057,'Brass')
    b.cyl((0,0,3.5),.143,.53,'Lamp · hand blown',.77,n=6,top=.216,shade=False)
    for z,r in [(3.273,.158),(3.651,.206),(3.704,.218)]:b.cyl((0,0,z),r,.017,'Gunmetal',.82,n=6,shade=False)
    for j in range(6):
        b.rod(polar(j*tau/6,.145)+UP*3.21,polar(j*tau/6,.22)+UP*3.79,.015,'Gunmetal')
    b.lathe((0,0,0),[(3.75,.24),(3.8,.26),(3.94,.094),(4.16,.016)],'Patina',6,shade=False)
    b.sphere((0,0,4.1),.042,'Gilt',n=9,h=5)
    ob=b.put('Lantern · cast iron',col,game=tag)
    ob.location=points[0]
    for p in points[1:]:instance(ob,col,p)
def create(col,solids):
    curb=collection('01  Compass · worn rain paths',col)
    pavement(curb,solids)
    crystal(collection('02  Well · 01',col),solids)
    arcades(collection('03  Circular arcade · 8 passages',col),solids)
    lamps(collection('04  Perimeter lamps',col),[polar(i*tau/24+.105,40.2) for i in range(24)]+[(k*6.64,51+8*j,.02) for j in range(7) for k in [-1,1]])

