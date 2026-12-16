"""Species distribution follows the shores, the trail and exposure. No camera-facing sprites."""
from cinema import *
import fields as g
from habitat import path,width,soil,lane
from library import place,capture,TREES
from gardening import crown,hedge
from plaza import collider
def sapling(index,col):
    rng=random.Random(440+index)
    name='Larch' if index==0 else 'Alder'
    b=Batch()
    b.lathe((0.,0.,0.),[(-.041,.026),(.117,.023),(.4,.013),(.8,.006),(.933,.001)],'Bark',6)
    size=132 if index==0 else 184
    mat=capture('fir_sapling_medium' if index==0 else 'tree_small_02',1)
    for j in range(size):
        a=j*2.399+rng.random()*.044
        h=rng.uniform(.134,.97) if index==0 else rng.uniform(.311,.936)
        r=(1.-h)**.78*.271 if index==0 else (max(.068,1.-((h-.644)/.346)**2))**.48*.407
        r*=rng.uniform(.18,1.116)
        center=polar(a,r)+UP*h
        side=polar(a+pi/2,.081 if index==0 else .103)
        if j%2:side=side*.51+UP*.083
        delta=polar(a,.109 if index==0 else .164)+UP*(rng.uniform(.01,.191)-.12 if not index else rng.uniform(.01,.194))
        u,v,q,w=(.293,.219,.648,.604) if index==0 else (.546,.333,.858,.974)
        b.poly([center-side-delta*.55,center+side-delta*.55,center+side+delta*.61,center-side+delta*.61],mat,uv=[(u,v),(q,v),(q,w),(u,w)])
        if j%23==2:
            b.rod(UP*h*.71,center,.008,'Bark',.57,n=4,tip=.002)
    ob=b.put(name+' · distant crown',col)
    ob.data['role']='canopy'
    return ob
def stand(col,solids,rng,settings):
    templates=[sapling(k,col) for k in (0,1)];used=set()
    for unit,center,patches,per,ring in settings:
        for j in range(patches):
            a=rng.random()*tau;r=rng.uniform(*ring)
            cx=center[0]+cos(a)*r;cy=center[1]+sin(a)*r
            if unit==10 and j<patches*.31:
                px,py,dist=rng.choice(((966.,1896.,37.),(1089.,1932.,43.),(1070.,2070.,77.),(1430.,2161.,106.),(1255.,1908.,51.)))
                cx=px+rng.uniform(-dist*.72,dist*.72);cy=py+rng.uniform(-dist*.69,dist*.67)
            elif unit==10 and j<patches*.68:
                t=rng.uniform(-pi,pi)
                cx=1040+cos(t)*rng.uniform(822,1091);cy=2312+sin(t)*rng.uniform(552,732)
            h0=rng.uniform(7.,16.)
            scale=rng.uniform(13,41.) if unit!=10 else rng.uniform(17,54.)
            deciduous=rng.uniform(.1,.9)
            for i in range(per):
                x=cx+rng.gauss(0.,scale);y=cy+rng.gauss(0.,scale)
                if math.hypot(x-center[0],y-center[1])<53:continue
                if math.hypot(x,y-4800)>4974 or y<322.:continue
                if unit==8:
                    ahead,cross=lane(x,y)
                    if 0.<ahead<192. and abs(cross)<21.+.179*ahead:continue
                    if 175.<ahead<362. and abs(cross)<49. and sin(cx*.043+cy*.062)<.614:continue
                if unit==9 and abs(path(y)-x)<2.84:continue
                if unit==11 and (math.hypot(x,y-g.LAB[1])<161 or abs(x+177)<71 and abs(y-9290)<65):continue
                z=float(g.sample(x,y))
                if y<4120. and x>174. and z<3.21:continue
                h=h0*rng.uniform(.59,1.32)
                k=int(rng.random()<deciduous);template=templates[k]
                if k not in used:o=template;used.add(k)
                else:o=instance(template,col,(0,0,0))
                o['unit']=unit;o['game']='canopy'
                o.location=(x,y,z-.21)
                o.scale=(h*rng.uniform(.67,1.02),h*rng.uniform(.68,.981),h)
                o.rotation_euler=(rng.uniform(-.105,.1),.054*sin(a+j),rng.uniform(0,tau))
                o.color=(rng.uniform(.56,.99),rng.uniform(.69,1.),rng.uniform(.578,.921),1.)
def clump(col,rng,x,y,z,scale,unit,swirl=False):
    q=place(col,'shrub_02',(x,y,z-.046),rng.random()*tau,scale,which=rng.randrange(4),lod=1 if unit==9 else 2,tag='undergrowth')
    q['unit']=unit
    if not swirl:return
    for i in range(3):
        dx=x+rng.uniform(-1.1,1.1);dy=y+rng.uniform(-1.1,1.1)
        t=place(col,'fern_02',(dx,dy,soil(dx,dy)-.059),rng.random()*tau,scale*rng.uniform(.55,1.48),which=rng.randrange(4),tag='undergrowth')
        t['unit']=unit
def hummock(col,rng,x,y,unit,scale):
    o=place(col,'rock_moss_set_01',(x,y,soil(x,y)+rng.uniform(-.21,.13)*scale),rng.random()*tau,scale,which=rng.randrange(6),lod=1,tag='outcrop')
    o['unit']=unit
def wave_front(col):
    # Reusable tufts on the middle slope. Each is a full, tapered clump.
    rng=random.Random(870)
    base=[]
    for i in range(3):
        b=Batch()
        for j in range(154):
            t=rng.uniform(0,tau)
            root=polar(t,math.sqrt(rng.random())*.744)-.095*UP
            a=t+2.034;r=rng.uniform(.266,.56)
            side=polar(a,rng.uniform(.012,.033))
            pt=root+UP*r*.62+X*r*.15
            tip=root+UP*r+X*r*.38+polar(a-pi/2,r*.275)
            c=rng.choice([(.153,.216,.042),(.203,.298,.047),(.281,.326,.081),(.196,.259,.031),(.179,.236,.026)])
            b.poly([root-side,root+side,pt+side*.63,pt-side*.63],'Seed stalks · transmission',[mul(c,.216),mul(c,.216),mul(c,.71),mul(c,.71)])
            b.poly([pt-side*.63,pt+side*.63,tip],'Seed stalks · transmission',[mul(c,.71),mul(c,.71),c])
        o=b.put('Late summer · tuft',col)
        base.append(o)
    for j in range(938):
        d=rng.uniform(4.61,44.);a=rng.uniform(-.57,1.59)
        x=g.GRASS[0]+d*cos(a);y=g.GRASS[1]+d*sin(a)
        o=base[j] if j<3 else instance(rng.choice(base),col,(0,0,0))
        along,cross=lane(x,y)
        if along>12. and abs(cross)<2.56:y+=3.01 if cross<0 else -3.01
        o.location=(x,y,soil(x,y)-.1)
        w=.91+d*.027
        o.scale=(w,w,rng.uniform(.62,1.061))
        o.rotation_euler.z=rng.uniform(-.75,.75);o['unit']=8
def create(col,solids):
    rng=random.Random(67543)
    belt=collection('01  Oak / scattered pasture',col)
    if bpy.data.materials.get('Seed stalks · transmission'):wave_front(belt)
    def tree(x,y,h,k,unit,lod=2,collision=True):
        z=soil(x,y)
        o=crown(belt,rng,x,y,z,h,k,lod,solid=solids if collision else None,tag='trees')
        o['unit']=unit
        return o
    for x,y,h,k in [(5.1,18.,10.4,0),(-7.,12.,8.83,0),(19.,8.1,11.1,1),(10.,39.,10.28,2),
                    (6.,38.,8.27,2),(9.,34.6,12.3,0),(12.,31.,6.73,2),(18.,54.,9.43,0),
                    (6.3,52.,10.,2),(-16.7,28.,13.01,1),(66.,8.,10.,0),(74.,14.,13.97,2)]:
        tree(g.GRASS[0]+x,g.GRASS[1]+y,h,k,8,1 if y<19 else 2)
    for j in range(33):
        x,y=g.GRASS
        u=rng.uniform(5.9,21.4);v=rng.uniform(8.21,27.3)
        if 9.<u<15. and v>13:continue
        if j%2:hummock(belt,rng,x+u,y+v,8,rng.uniform(.37,.98))
        else:clump(belt,rng,x+u,y+v,soil(x+u,y+v),rng.uniform(.49,1.32),8)
    forest=collection('02  Path · understorey',col)
    for j in range(84):
        y=g.PASS[1]+rng.uniform(-14,55)
        side=(-1)**j;x=path(y)+side*rng.uniform(5.21,32.)
        if -5<y-g.PASS[1]<16 and abs(x-g.PASS[0])<9.:continue
        h=rng.uniform(7.33,17.2);k=rng.choice((0,0,1,2,2))
        tree(x,y,h,k,9,1 if j<12 else 2)
    for j in range(73):
        y=g.PASS[1]+rng.uniform(-11,31)
        sign=(-1)**j
        x=path(y)+sign*(width(y)+rng.uniform(.46,7.15))
        if j%3==0:hummock(forest,rng,x,y,9,rng.uniform(.18,.73))
        else:clump(forest,rng,x,y,soil(x,y),rng.uniform(.46,1.28),9,j%2==0)
    # The meadow shoulder is open to the east. Smaller neighbours and grazed
    # clearings make the windward ridgeline read as groups of trees, not a row.
    mixed=random.Random(77131)
    for along,across,count,radius in [(47,-41,4,7.4),(97,36,8,9.1),(143,-58,5,11.4),
                                       (171,-33,6,7.1),(190,47,9,9.5),(219,-83,8,12.1),
                                       (245,-31,13,18.),(321,72,16,17.5)]:
        for j in range(count):
            u=mixed.gauss(along,radius*.69)
            v=mixed.gauss(across,radius)
            x,y=g.GRASS[0]+.789*u+.615*v,g.GRASS[1]+.615*u-.789*v
            if abs(lane(x,y)[1])<5.1:continue
            tall=mixed.uniform(9.5,17.2) if not j else mixed.uniform(2.37,10.36)
            style=mixed.choice([0,0,1,1,1,2] if across<0 else [0,1,2,2])
            q=crown(belt,mixed,x,y,soil(x,y)-.073,tall,style,1 if along<100. and j<2 else 2,solid=solids)
            q.rotation_euler.x=mixed.uniform(-.123,.099)
            q.rotation_euler.y=mixed.uniform(-.166,.05)
            q.scale.x*=mixed.uniform(.77,1.41)
            q.scale.y*=mixed.uniform(.66,1.29)
            q['unit']=8
            if j%3:
                clump(belt,mixed,x+mixed.uniform(-2.,2.),y,soil(x,y),mixed.uniform(.81,1.96),8)
    for x,y,h0,k in [(840,1768,16.,0),(850.7,1770,9.,1),(859.9,1762.1,15.,1),(867.6,1767.7,12.,0),(873.,1778.,17.5,2),(878,1778,11.8,0),(845,1779,11.,0)]:
        tree(x,y,h0,k,10,1 if k==0 else 2)
    for j in range(174):
        x=842+rng.uniform(-230.,366.)
        u=rng.uniform(-33.,28.)
        y=2312.-528.*sqrt(max(.0,1.-((x-1040)/813.)**2))+u
        z=soil(x,y)
        if abs(x-861)<22.:continue
        if z>3.4:
            tree(x,y,rng.uniform(6.2,17.86),rng.choice((0,1,2,2)),10,2)
        else:hummock(forest,rng,x,y,10,rng.uniform(.68,2.5))
    for j in range(46):
        x=rng.uniform(827,891);y=rng.uniform(1776,1795)
        z=soil(x,y)
        if z<2.93:hummock(forest,rng,x,y,10,rng.uniform(.32,1.55))
        elif abs(x-861)>4:clump(forest,rng,x,y,z,rng.uniform(.481,1.4),10)
    # Windward cliff pockets and broad bands beyond the immediate focal plane.
    stand(collection('03  Tree line',col),solids,rng,[
      (8,g.GRASS,41,14,(60,447)),(9,g.PASS,41,22,(71,368)),
      (10,(876.,1792.),77,27,(132,996)),(11,(-199.,9312.),41,15,(114,526)),
      (8,(213.,812.),45,27,(137,566)),(8,(374.,572.),29,19,(153,418))])
    valley=collection('04  Long grass and the chalk ledges',col)
    for group in range(12):
        x0,y0=rng.uniform(-23.,374.),rng.uniform(542.,907.)
        for i in range(rng.randrange(3,7)):
            x=x0+rng.gauss(0.,12.);y=y0+rng.gauss(0.,13.)
            if math.hypot(x-g.GRASS[0],y-g.GRASS[1])<49.:continue
            if i%3:hummock(valley,rng,x,y,8,rng.uniform(.73,4.2))
            else:
                o=place(valley,'namaqualand_cliff_01',(x,y,g.sample(x,y)-1.37),rng.uniform(0,tau),rng.uniform(1.41,3.8),lod=2,tag='outcrop')
                o['unit']=8
    for i in range(26):
        x=g.GRASS[0]+rng.uniform(9.,183.)
        y=g.GRASS[1]+rng.uniform(25.,138.)
        along,cross=lane(x,y)
        if abs(cross)<13. or (not i%3 and abs(cross)<45.):continue
        if not i%3:tree(x,y,rng.uniform(6.1,14.7),rng.choice((0,0,1)),8,2)
        else:clump(valley,rng,x,y,soil(x,y),rng.uniform(1.41,3.71),8)

