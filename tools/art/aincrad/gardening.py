"""Sunlit avenues, herb patches and wind in the old stonework."""
from cinema import *
from plaza import collider,PLAZA
from library import place,TREES,PLANTS
def hedge(col,rng,x,y,z,width,grade=2):
    return place(col,'shrub_02',(x,y,z),rng.random()*tau,width,which=rng.randrange(4),lod=grade,color=(.85,.91,.71),tag='garden')
def crown(col,rng,x,y,z,height,style=None,lod=2,solid=None,tag='trees'):
    style=style if style!=None else rng.randrange(2)
    k=TREES[style]
    s=height/[5.,4.49,8.74,3.39,1.047][style]
    wide=rng.uniform(.69,.96) if style not in (2,4) else rng.uniform(.73,1.1)
    color=rng.choice([(.93,.98,.89),(.93,.89,.81),(.74,.84,.7),(.97,.91,.66),(.81,.92,.74)])
    obj=place(col,k,(x,y,z-.111),rng.random()*tau,(s*wide,s*wide,s),0,lod,color=color,tag=tag)
    if lod<2:
        # Slight wind response in complete clusters. Do not rotate the trunk or move its base.
        oak_sway(obj,col,height)
    if solid:collider(solid,'Tree',(x,y,z+height*.29),(height*.057,height*.057,height*.58),kind='cylinder')
    return obj
def oak_sway(obj,col,height):
    mesh=obj.data
    if mesh.shape_keys:return
    co=np.empty((len(mesh.vertices),3),np.float32)
    mesh.vertices.foreach_get('co',co.ravel())
    x,y,z=co.T
    radius=np.maximum(np.sqrt(x*x+y*y),.01)
    support=np.clip(z/max(z.max(),.01),0.,1.)**2
    support*=.34+.66*np.clip(radius*.83,.0,1.)
    obj.shape_key_add(name='Still air')
    for j in range(2):
        u=support*(.051+.021*np.cos(4.3*x+1.39*z))*np.cos(1.71*y+x+.73*z+pi*.5*j)
        end=co.copy()
        end[:,0]+=u;end[:,1]+=u*(.3+j*.14)
        end[:,2]-=u*x/radius*.27
        key=obj.shape_key_add(name='Crown · breeze',from_mix=False)
        key.slider_min=-1.
        key.data.foreach_set('co',end.ravel())
        for frame in range(165,1649,11):
            key.value=.684*math.cos(.0294*frame+j*pi/2.+height*.147)+.29*math.sin(.1067*frame+j*pi/2)
            key.keyframe_insert(data_path='value',frame=frame)

def bench(b,p,angle):
    b.move(p,angle)
    for x in (-.8,.8):
        for y in (-.194,.18):
            b.beam((x,y*1.17,0),(x,y*.85,.438),.1,.097,'Gunmetal')
        b.beam((x,.18,.379),(x,.293,.967),.067,.077,'Gunmetal')
    for j in range(5):
        b.box((0.,-.194+j*.097,.474),(2.21,.087,.077),'Sawn',.64)
    for i in range(3):
        b.box((0.,.192+i*.032,.614+.126*i),(2.21,.062,.116),'Shingle',.82,rot=(-.11,0,0))
def ivy(col,rng,center,angle,length,width=1.,tag=None):
    b=Batch(center,angle)
    for j in range(max(3,int(width*6))):
        px=rng.uniform(-width*.48,width*.48)
        h=rng.uniform(.31,1.16)*length
        pnts=[V((px+.123*sin(i*.59+j)+.046*sin(i*.34+j*.4),-.052-.064*abs(sin(i*.705+j)), -i*h/13.)) for i in range(14)]
        b.tube(pnts,.013 if tag=='ruin' else .009,'Timber',.47,n=5)
        for i in range(1,14):
            p=pnts[i]
            for q in range(3):
                u=V((rng.uniform(-.17,.169),rng.uniform(-.132,.013),rng.uniform(-.11,.081)))
                side=u.cross(Y).normalized()*rng.uniform(.027,.091)
                p1=p+u
                c=rng.choice(['#929440','#6c743a','#686a2f','#7a8135','#a4973f'])
                b.poly([p,p1+side,p1+u*.85,p1-side],'Dyed',c)
    return b.put('Ivy · masonry joint',col,game=tag)
def create(col,solids):
    rng=random.Random(8419)
    beds=collection('Palace · hornbeam walk',col)
    forum=collection('Stone planters · plinths',col)
    rampart=collection('Ivy and plane trees',col)
    b=Batch()
    for side in (-1,1):
        for j in range(6):
            y=51.88+7.04*j
            h=(9.6+rng.uniform(-.9,2.34))*(1.+j*.016)
            crown(beds,rng,side*(12.91+rng.uniform(-.6,.4)),y,.452,h,2 if j%3!=1 else 0,lod=0 if j<3 else 1,solid=solids)
            crown(beds,rng,side*(19.76+rng.uniform(-.55,.38)),y+1.68,.41,rng.uniform(10.,13.34),rng.choice([0,2,2]),2,solids)
        for j in range(34):
            y=51.06+j*1.115
            hedge(beds,rng,side*(9.16+rng.uniform(0.,.58)),y,.46,rng.uniform(.59,.88),grade=2)
        for j in range(3):bench(b,(side*6.18,55.6+10.5*j,.01),-side*pi*.5)
    b.put('Path seats',beds,game='garden')
    # Set the beds well outside the processional lane.
    a=Batch()
    for j in range(16):
        theta=(.5+j)*tau/16
        p=polar(theta,rng.uniform(31.52,33.66))
        a.move(p,theta-pi/2)
        a.cyl((0,0,.215),2.19,.48,'Rampart',.7,n=12,shade=False)
        a.cyl((0,0,.471),2.27,.163,'Blocks',.91,n=12,shade=False)
        a.cyl((0,0,.56),1.959,.06,'Meadow',.64,n=12,shade=False)
        collider(solids,'Cistern',p+UP*.28,(4.49,4.49,.63),kind='cylinder')
        if j%4!=0:
            crown(forum,rng,p.x,p.y,.56,rng.uniform(7.81,12.28),0 if j%3 else 1,1 if j in (2,3,4,5,6) else 2)
        for k in range(6):
            q=p+polar(k*1.047,1.229)
            hedge(forum,rng,q.x,q.y,.56,rng.uniform(.496,.871))
        bench(a,p+polar(theta,-2.63),theta-pi/2)
    a.put('Elm beds · compass street',forum,.012,game='garden',segments=1)
    for j in range(64):
        if j%8 in (0,1,7) or rng.random()<.506:continue
        a=(j+.5)*tau/64
        ivy(rampart,rng,polar(a,43.76)+UP*10.65,a-pi/2,rng.uniform(1.31,6.42),rng.uniform(1.3,3.49),'garden')
    for side in (-1,1):
        for j in range(8):
            ivy(rampart,rng,(55+11.57*j,side*5.563,rng.choice([6.81,4.245,9.104])),0 if side==1 else pi,rng.uniform(1.67,3.77),rng.uniform(1.05,2.21),'garden')
        for j in (0,1,3,5):
            x=115+j*5.32
            crown(rampart,rng,x,side*3.81,.02,rng.uniform(5.26,7.5),rng.choice([1,0]),1,solids)
        for j in range(11):
            crown(rampart,rng,152+7.85*j,side*(7.61+rng.uniform(-.99,1.61)),.0,rng.uniform(10.,19.2),rng.choice([0,1,2]),2,solids)
    for j in range(72):
        theta=j*tau/72+.011
        if j%9==0:continue
        p=polar(theta,rng.uniform(78.86,82.3))
        if (abs(p.x)<25.6 and p.y>0.) or (p.x>0 and abs(p.y)<15.8):continue
        crown(rampart,rng,p.x,p.y,.01,rng.uniform(9.37,18.4),rng.choice([0,1,2]),2,solids)

