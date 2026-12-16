"""Littoral succession on the islands: submerged gravel, damp wood, old trees and new shrubs."""
from cinema import *
import fields as grid
from habitat import soil
from library import place
from gardening import crown
from surfaces import pbr
from groundcover import wind

FIRST=(966.,1896.,46.,78.)
ISLANDS=[FIRST,(1089.,1932.,56.,45.),(1070.,2070.,139.,91.),(1430.,2161.,84.,152.),(702.,2035.,60.,95.),(1255.,1908.,61.,42.)]
def swale(x,y):
    return .67*grid.fieldnoise(x,y,4.673,.36)+.37*grid.fieldnoise(x,y,1.63,7.9)+.17*grid.fieldnoise(x,y,.931,2.1)
def growing(col,rng,x,y,h,species,distance,solids):
    # Screen-space size changes by a factor of 8 during the approach. Use full
    # individual leaves for the backlit silhouettes that pass the camera.
    d=1 if distance<83. else 2
    if distance<34. and species in (0,1):d=0
    tree=crown(col,rng,x,y,soil(x,y)-.041,h,species,d,solids)
    tree.scale.x*=rng.uniform(.817,1.237)
    tree.scale.y*=rng.uniform(.773,1.264)
    tree.rotation_euler.y=rng.uniform(-.197,.219)
    tree.rotation_euler.x=rng.uniform(-.133,.116)
    tone=rng.choice(((.743,.771,.553),(.621,.732,.511),(.877,1.04,.691),(.811,.741,.536),(.994,.996,.718)))
    tree.color=(*tone,1.)
    return tree
def berm(col,rng,p,heading,s,kind='Sod and root'):
    x,y,z=p
    b=Batch();segments=29
    u=rng.uniform(.57,.961);v=rng.uniform(.731,1.28)
    points=[];colors=[];uv=[]
    for row in range(8):
        radius=.01+row*.143
        for j in range(segments+1):
            t=tau*j/segments
            size=radius*s*(1.+.159*sin(t*5.1+heading)+.061*cos(t*13.1))
            du=u*size*cos(t);dv=v*size*sin(t)
            pos=x+du;y1=y+dv
            ht=float(soil(pos,y1))+.019+.071*(1.-radius)**2+.011*sin(13.*du+6.7*dv)
            if row==7:ht-=.098
            points.append((pos,y1,ht))
            uv.append((du+.11*x,dv+.11*y))
            shade=.31+.57*radius+.101*sin(.37*j)
            colors.append((shade,shade*.957,shade*.861))
    b.grid(points,segments+1,kind,uv=uv,colors=colors)
    b.put('Bank · old leaf mould',col)
def field(col,solids):
    rng=random.Random(934247)
    pbr('Sod and root','forest_ground_04',3.15,(1.372,1.27,1.04),.924,normal=.96,weather=.917)
    pbr('Drift line','leaf_scattered_gravel',1.8,(1.261,1.17,.961),.886,normal=.887,weather=.76)
    pbr('Weathered gravel','aerial_ground_rock',4.97,(.861,.91,1.061),.831,normal=.883,weather=.829)
    pbr('Wet silt','aerial_mud_1',8.,(.82,.876,.913),.817,normal=.771,weather=.84)
    pediments=collection('01  Exposed roots and coppice',col)
    rng_np=np.random.default_rng(5641)
    # Root and boulder placement follows the actual, tilted island terrain.
    for tree in [n for n in col.all_objects if n.get('game')=='trees']:
        x,y,z=tree.location
        distance=math.hypot(x-915.,y-1854.)
        if distance>165:continue
        size=rng.uniform(1.33,3.73) if distance<98 else rng.uniform(.73,2.86)
        berm(pediments,rng,(x,y,z),tree.rotation_euler.z,size)
        if distance<89 and rng.random()<.93:
            place(pediments,'pine_roots',(x,y,z+.147),rng.uniform(-pi,pi),
                       (size*.69,size*.79,rng.uniform(.873,1.54)),which=0 if rng.random()<.7 else 1,lod=1)
        for k in range(rng.randint(4,13)):
            t=rng.uniform(-pi,pi)
            d=rng.uniform(.37,size*1.91)
            u=x+cos(t)*d;v=y+sin(t)*d
            datum=soil(u,v)
            if datum<2.84:continue
            shade=rng.uniform(.61,.96)
            s=rng.uniform(.48,1.999)
            species='fern_02' if k%5==0 else 'shrub_02' if k%5==1 else 'grass_medium_01'
            place(pediments,species,(u,v,datum-.066),rng.random()*tau,s,
                  which=rng.randrange(4),lod=2,color=(shade,.937*shade,.72*shade),tag='undergrowth' if k%5==1 else '')
    px=[];py=[]
    cluster=collection('02  Strands of rush and reed',col)
    sand=collection('03  Intertidal stones and gravel',col)
    sedge=Batch();pebbles=Batch()
    for ix,iy,w,h in ISLANDS:
        count=round(6.8*w*h) if ix==966 else round(1.46*w*h)
        t=rng_np.uniform(0,tau,count)
        r=np.sqrt(rng_np.random(count))*1.4
        xx=ix+w*r*np.cos(t);yy=iy+h*r*np.sin(t)
        xx+=grid.fieldnoise(xx,yy,6.64,1.7)*3.71
        yy+=grid.fieldnoise(xx,yy,8.41,-1.136)*5.4
        elevation=grid.sample(xx,yy)
        patch=swale(xx,yy)
        wet=(elevation>2.54)&(elevation<3.69)
        high=(elevation>3.17)&(patch>-.623)
        chance=np.clip(.21+.141*patch,.029,.871) if ix==966 else np.clip(.073+.063*patch,.017,.37)
        active=high&(rng_np.random(count)<chance)
        px.extend(xx[active]);py.extend(yy[active])
        # Patches alternate between a cove of fine gravel and a raised stony shelf.
        possible=np.where(wet&(rng_np.random(count)<.189))[0]
        for idx in possible:
            x=xx[idx];y=yy[idx];z=elevation[idx]
            nutrient=float(patch[idx])
            if ix!=966 and rng.random()<.738:continue
            if nutrient>.319 and z>2.74:
                for k in range(rng.randint(5,19)):
                    u=x+rng.gauss(.0,.284);v=y+rng.gauss(.0,.267)
                    p=V((u,v,grid.sample(u,v)-.124))
                    growth=rng.uniform(.46,1.24)
                    bend=polar(rng.uniform(0,tau),rng.uniform(.087,.376))
                    tip=p+UP*growth+bend+X*growth*.19
                    mid=p.lerp(tip,.71)+UP*.063
                    side=polar(rng.uniform(0,tau),rng.uniform(.012,.036))
                    tone=rng.choice(((.143,.216,.041),(.334,.293,.087),(.082,.197,.04)))
                    sedge.poly((p-side,p+side,mid+side*.59,mid-side*.59),'Seed stalks · transmission',tone)
                    sedge.poly((mid-side*.59,mid+side*.59,tip),'Seed stalks · transmission',mul(tone,1.43))
                    if k==3:sedge.rod(tip,tip+UP*.167,.022,'Timber',.82,n=5,tip=.01)
            else:
                if idx%8==0:
                    q=V((x,y,z))
                    berm(sand,rng,q,rng.uniform(0,tau),rng.uniform(.413,1.463),'Drift line')
                if idx%5==2 and z>2.68:
                    s=rng.uniform(.341,1.39)
                    place(sand,'rock_moss_set_02',(x,y,z-.132*s),rng.random()*tau,
                          (s,s*rng.uniform(.66,1.337),s*rng.uniform(.49,1.119)),which=rng.randrange(7),lod=1,tag='outcrop')
                for k in range(rng.randrange(4,14)):
                    u=x+rng.gauss(.0,.368);v=y+rng.gauss(.0,.517)
                    r=rng.uniform(.027,.216)*(.41+.767*rng.random())
                    q=V((u,v,grid.sample(u,v)+.023))
                    pebbles.sphere(q,(r,r*rng.uniform(.413,1.23),r*rng.uniform(.31,.907)),
                        'Weathered gravel',rng.uniform(.316,1.061),n=5,h=3,rot=(.13,.19,rng.random()*tau))
    # Forest-grass layers are real mesh instances over the whole island, not a ribbon
    # along its outer radius. Randomly faded patches stop the lawn at stony ground.
    wind(collection('04  Forest margin · shelter',col),10,px,py,
         rng_np.uniform(.813,2.38,len(px)),1.34,8821)
    sedge.put('Cattails · at the water line',cluster)
    pebbles.put('Waterworn slate and pebble banks',sand)
    # Sandy scarp broken by a fallen log, young pine, brash and exposed roots.
    for j in range(26):
        x=rng.uniform(921.,997.)
        y=rng.uniform(1831.,1889.)
        z=soil(x,y)
        if z<2.856 or abs(y-(1823.+(x-904)*.535))<4.:continue
        if j%4==0:
            place(pediments,'dead_tree_trunk_02',(x,y,z-.09),rng.uniform(-pi,pi),rng.uniform(.747,1.617),lod=1,tag='outcrop')
        elif j%4==1:
            place(pediments,'tree_stump_02',(x,y,z-.077),rng.uniform(-pi,pi),rng.uniform(.691,1.46),lod=1,tag='outcrop')
        elif j%4==2:
            place(pediments,'pine_sapling_small',(x,y,z-.046),rng.random()*tau,rng.uniform(1.4,3.18),lod=1,tag='trees')
        else:
            berm(sand,rng,V((x,y,z)),rng.random()*tau,rng.uniform(.47,1.43),'Wet silt')
    print('BANK',len(px),'patches',len(pebbles.v),'stone vertices',flush=True)

