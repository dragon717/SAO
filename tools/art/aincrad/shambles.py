"""Seasonal items on the shop side of the arcade. Leave the middle of the street open."""
from cinema import *
from library import place
def washing(col,origin,yaw,span,seed):
    rng=random.Random(seed)
    b=Batch(origin,yaw)
    drop=rng.uniform(.27,.551)
    def point(t):
        return V((span*(t-.5),.037*math.sin(2.26*t),-4.*t*(1.-t)*drop+.191*t))
    for side in (-1.,1.):
        end=point(.5+side*.5)
        b.rod(end,end+Y*.319,.018,'Gunmetal',n=8)
        b.torus(end,.037,.006,'Brass',n=12,section=5,rot=(pi*.5,0.,0.))
    b.tube([point(j/49.) for j in range(50)],.007,'Timber',.86,5)
    b.put('Flax cord · upper storey',col,game='market')
    start=rng.uniform(.08,.21)
    for n in range(7):
        width=rng.uniform(.25,.89)/span
        length=rng.uniform(.61,1.43) if n!=1 else .391
        if start+width>.943:break
        color=rng.choice(('#a97256','#84665b','#e9ddc3','#d2d2b9','#ae9d86','#d6d7cb','#4f6971'))
        p=Batch(origin,yaw)
        for offset in (.073,.934):
            peg=point(start+width*offset)
            p.box(peg,(.019,.027,.116),'Sawn',.931,rot=(.18,.0,-.22))
        verts=[];tones=[];uvw=[]
        amplitude=rng.uniform(.035,.135)
        for j in range(14):
            u=j/13.
            for k in range(17):
                t=k/16.
                f=start+t*width
                x=point(f)
                free=1.-math.sin(pi*t)**.41
                x.x+=u*u*.113
                x.y-=amplitude*(u*.7+.22)*sin(t*12.537+j*.153+n)-.127*u
                x.z+=.016-free*.073-u*length*(.971+sin(t*8.+n)*.023)
                verts.append(x)
                uvw.append((t,u))
                pigment=mul(color,(.78+.124*sin(t*11.+n))*(.63 if j in (11,12) and n%3==2 else 1.))
                tones.append(pigment)
        p.grid(verts,17,'Canvas',uv=uvw,colors=tones)
        o=p.put('Hemp · hung linen',col,game='market')
        o.shape_key_add(name='At rest')
        a=o.shape_key_add(name='Air from the square',from_mix=False)
        for k,row in enumerate(list(a.data)[-len(verts):]):
            t,u=uvw[k]
            row.co.x+=u**1.71*.12
            row.co.y+=u**1.74*(.127*sin(t*6.29+n*.3)+.093)
            row.co.z+=u**2*.035
        for f in range(663,876,6):
            a.value=.43+.29*sin(f*.066+seed*.77+n*.194)+.192*cos(f*.18+n*.712)
            a.keyframe_insert(data_path='value',frame=f)
        start+=width+rng.uniform(.014,.073)
def stairs(col,x,y,side,width,seed):
    rng=random.Random(seed)
    yaw=0. if side>0 else pi
    b=Batch((x,y,.012),yaw)
    for i in range(2):
        b.box((0.,-.197-i*.221,.151-.06*i),(width+.36+i*.112,.41,.294-.127*i),'Blocks',rng.uniform(.47,.83))
    for i in range(6):
        edge=rng.choice((-1.,1.))
        t=V((edge*rng.uniform(.417,.913),-.68,.031))
        b.sphere(t,(.056,.071,.011),'Lichen',.841,n=7,h=4)
    b.put('Doorstone · coins of moss',col,game='market')
def create(col):
    rng=random.Random(296701)
    for i,(x,side,height,width) in enumerate(((77.5,-1,5.114,4.02),(85.7,1,5.763,3.48),
          (96.1,-1,5.784,5.31),(112.3,1,5.967,3.71),(115.1,-1,5.8,3.73),(127.14,-1,6.91,5.17))):
        washing(col,(x,side*5.359,height),.0 if side==1 else pi,width,861+i*143)
    for j,(x,side) in enumerate(((74.91,-1),(77.81,1),(86.01,-1),(92.08,1),(97.21,-1),(106.83,1),
                                  (119.9,-1),(120.14,1),(126.93,-1),(132.17,1))):
        center=(x,side*5.326,.051)
        stairs(col,x,side*5.95,side,rng.uniform(1.04,1.331),831+j)
        if j not in (3,4,6):
            key='wooden_crate_01' if j%2==0 else 'wooden_barrels_01'
            place(col,key,center,rng.uniform(-.484,.29),.77 if j%2==0 else .69,lod=2,tag='market')
        for k in range(3):
            p=(x+.83+rng.uniform(-.37,.69),side*(5.473+rng.uniform(-.163,.381)),.032)
            place(col,rng.choice(('celandine_01','grass_medium_01','fern_02')),p,rng.uniform(-pi,pi),rng.uniform(.76,1.64),which=rng.randrange(4),lod=2,tag='garden')

