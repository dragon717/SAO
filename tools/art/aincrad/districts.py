"""Exterior silhouettes at three scales: residential terraces, waterworks and flying arcades."""
from cinema import *
from shell import radius,LEVEL,STEPS,spire,banners
from surfaces import pbr
MINERAL='Chalk rampart'
ARMOUR='Meridian · silvered iron'
COPPER='Verdigris bronze'
WARM='Brunished edge'
WINDOW='Recess · windows'
def dress(col):
    rng=random.Random(10843)
    pbr('Bastion · blue-grey slate','roof_slates_02',2.36,(.493,.562,.593),.824,.236,.671,.56)
    pbr('Pale watercourse','mossy_stone_wall',3.66,(1.474,1.411,1.295),.743,.09,.936,.83)
    pbr('Fired clay · gables','clay_roof_tiles_02',1.16,(1.091,.863,.671),.812,.1,.689,.54)
    # Outer arcs leave large spans of the original silhouette completely open.
    for band,(lo,hi) in enumerate(zip(STEPS,STEPS[1:])):
        a=Batch()
        r=radius(lo)
        districts=max(6,int(.42*r))
        spacing=tau/districts
        shape=[1,0,2,2,1,3,0,2,1,3,2,0][band]
        for j in range(districts):
            theta=(j+.36*math.sin(j*1.4+band)+.75*band)*spacing
            kind=shape if rng.random()<.62 else rng.randrange(4)
            if ((j+band)%9 in (3,4) and kind!=1) or rng.random()<.172:continue
            steps=hi-lo
            level=lo+rng.randrange(max(1,steps//3))
            z=LEVEL*level
            st=radius(level)
            depth=rng.uniform(.721,1.471)
            ext=.56 if level else 2.38
            if kind==1:
                # A vertical city gate above the expanded terrace. Ribs rise slightly above the roofline.
                width=min(3.4,.43*st*spacing)*rng.uniform(.611,1.05)
                ht=LEVEL*min(steps-.16,rng.uniform(2.45,7.36))
                c=polar(theta,st+ext)+UP*z
                a.move(c,theta+pi*.5)
                base=rng.choice((MINERAL,'Pale watercourse',ARMOUR))
                a.box((0.,.63,ht*.41),(width,2.31,ht*.901),base,rng.uniform(.51,.954))
                a.box((0.,-.456,ht*.387),(width*.592,.216,ht*.796),WINDOW,.31)
                a.arch(.0,-.653,.522*ht,width*.267,width*.128,.314,base,.86,13,.012,.068,1.315)
                for side in (-1,1):
                    u=side*width*.399
                    a.box((u,-.56,ht*.473),(.269,.357,ht*.941),ARMOUR,.786)
                    a.lathe((u,-.63,.07),[(0.,.199),(.39*ht,.089),(.60*ht,.139),(.91*ht,.136)],COPPER,n=7,c=.717)
                    spire(a,V((u,-.641,ht*.894)),.109,ht*.271,MINERAL,COPPER,False)
                for k in range(6):
                    a.box(((k-2.5)*width*.089,-.571,ht*.297),(.027,.186,ht*.61),WARM,.758)
                a.box((.0,.437,ht*.853),(width+.231,2.67,.314),COPPER,.86)
                a.box((.0,.41,ht*.896),(width+.17,2.28,.247),'Garden · cliff',.861)
                for k in range(6):
                    a.cyl((width*(k/6.-.41),-.389,.947*ht),.079,.42,'Fir tips',rng.uniform(.551,.992),n=5,top=.007)
                if j%2==0:banners(a,V((width*.227,-.817,.764*ht)),1.5*pi,.336,1.146)
            elif kind==2 or kind==3:
                # The truss line takes rain channels down to the next large catchment.
                h=LEVEL*(hi-level)
                q=polar(theta)
                side=polar(theta+pi/2)
                p=q*(st+.78)+UP*z
                cap=q*(radius(hi)+.931)+UP*(hi*LEVEL)
                a.move((0.,0.,0.))
                w=rng.uniform(.318,.897)
                a.beam(p,cap,w,.698,COPPER if kind==2 else ARMOUR,.794,ref=q)
                for edge in (-1,1):
                    p0=p+side*(edge*w*.49)+q*.391
                    p1=cap+side*(edge*w*.16)+q*.274
                    a.rod(p0,p1,.067,MINERAL if kind==3 else WARM,.917,n=6,tip=.049)
                    if edge==1 and kind==3:
                        u=polar(theta+spacing*.121,st+1.06)+UP*(z+.079)
                        a.rod(u-UP*.76,p1,.113,ARMOUR,.789,n=8,tip=.054)
                        a.beam(p,u,.861,.51,MINERAL,.918,ref=UP)
                for s in (0.,.37,.811,1.):
                    a.box(p.lerp(cap,s),(.89,w*1.28,.153),MINERAL,.763,rot=theta)
                if j%3==0:
                    spire(a,cap,.257,rng.uniform(.81,3.26),'Pale watercourse','Bastion · blue-grey slate',False)
            else:
                # Buttressed gallery with a sloping inner roof, ahead of the residential scale.
                n=rng.randrange(3,7)
                w=min(.98,.63*st*spacing/n)
                height=rng.uniform(.71,1.76)
                shade=rng.choice((MINERAL,'Pale watercourse',ARMOUR))
                for k in range(n):
                    t=theta+(k-(n-1)*.5)*w/(st+ext+depth*.5)
                    a.move(polar(t,st+ext+depth*.44)+UP*z,t+pi/2)
                    a.box((0.,.21,-.14),(w+.031,2.18,.266),shade,.881)
                    a.box((0.,-.274,height),(w+.043,1.18,.179),COPPER,.811)
                    a.cyl((-.5*w,-.63,height*.33),w*.115,height*.743,shade,.721,n=7)
                    a.arch(.0,-.627,height*.6,w*.403,w*.116,.224,shade,.866,8,.006,.0,.953*height/w)
                    a.box((0.,.216,.417*height),(w,1.069,.971*height),WINDOW,.235)
                    a.rod((-.47*w,-.431,-1.16),(-.47*w,-.624,-.085),.0031,ARMOUR,.76,n=6,tip=.141)
                if band%2==0:spire(a,V((0.,-.52,height+.11)),.22,rng.uniform(.74,1.96),MINERAL,'Fired clay · gables',False)
        a.put('F%03d · bastions and aqueducts'%(lo+1),col,game='outerwall')
    suburbs(col)
    apron(col)
def suburbs(col):
    rng=random.Random(471)
    for i in (0,1,9,17,25,28,36,47,55,63,73,81,89,95,99):
        b=Batch()
        z=i*LEVEL;r=radius(i)
        roof=rng.choice(('Fired clay · gables',COPPER,'Bastion · blue-grey slate'))
        # Crowded roof ridges occupy the wider set-backs; the next district is more sparsely wooded.
        for k in range(max(9,int(r*.763))):
            theta=rng.uniform(0,tau)
            size=rng.randint(5,28)
            span=rng.uniform(.58,1.11) if i else rng.uniform(.82,2.29)
            pitch=rng.uniform(.114,.216)
            interval=rng.uniform(.117,.24)
            at=rng.uniform(.31,1.34) if i else rng.uniform(.67,2.09)
            gable=rng.uniform(.167,.426)
            m=rng.choice((MINERAL,MINERAL,'Pale watercourse',COPPER,ARMOUR))
            for j in range(size):
                t=theta+(j-size*.5)*interval/max(3.,r)
                r0=r+at+.17*math.cos(.71*j)
                u=.121 if i in (0,9,17,28,47,63,73,89,95) else -.041
                if i not in (0,9,17,28,47,63,73,89,95):r0=r-.096
                center=polar(t,r0)+UP*(z+u)
                b.move(center,t+pi/2+.073*sin(3*j))
                ht=round(gable*rng.uniform(.84,1.46)*31.)/31.
                if j%4 or i==99:
                    w=interval*.48;d=pitch*.739
                    b.box((.0,.0,ht*.407),(w*2.,d*2.,ht*1.17),m,rng.uniform(.44,.974))
                    b.prism([(-w-.019,ht-.018),(w+.019,ht-.018),(.0,ht+.143)],.0,d*2.23,roof,.871)
                    if j%3==0:b.box((-.56*w,d*.17,ht+.102),(.041,.04,.172),m,.791)
                    if rng.random()<.12:b.box((0.,-d-.002,ht*.64),(w*.73,.014,.024),'Windows · amber',.346)
                else:
                    b.cyl((0.,0.,ht*.727),.087,ht*1.6,'Fir tips',rng.uniform(.417,.961),n=6,top=.009)
            if not k%7:
                spire(b,V((.0,.0,.16)),.126,rng.uniform(.56,1.21),MINERAL,roof,False)
        b.put('F%03d · tiled quarters and spires'%(i+1),col)
def apron(col):
    rng=random.Random(113)
    b=Batch()
    # A limestone belt and drainage in the southern retaining wall soften the exposed rock interface.
    for j in range(101):
        theta=tau*j/101
        p=polar(theta,51.23)-UP*.58
        b.move(p,theta+pi/2)
        width=3.22
        h=rng.uniform(1.56,3.48)
        lean=rng.uniform(.21,.86)
        base=V((-width*.39,.13,.0))
        m='Pale watercourse' if j%4 else ARMOUR
        for sign in (-1,1):
            b.beam((sign*width*.49,-.073,.4),(sign*width*.26,1.44,-h),.163,.533,m,.682)
            b.rod((sign*width*.381,-.111,.13),(sign*width*.261,1.02,-h*.671),.04,WARM,.848,n=6)
        b.box((0.,.41,-.014),(width+.42,3.19,.326),m,rng.uniform(.51,.894))
        if j%7 in (1,2,5):b.box((0.,.211,.06),(width*.824,2.03,.672),m,.734)
        if j%5 in (0,1,3):b.rod((.0,-.13,-h*1.23),(.0,.131,.04),.007,ARMOUR,.713,n=8,tip=.341)
    b.put('Aged apron · underside of the promenades',col,game='outerwall')
