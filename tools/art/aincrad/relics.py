"""Centuries of erosion at the forest pass, the windmills and the labyrinth connector."""
from cinema import *
import fields as g
from habitat import path,width,soil
from library import place
from gardening import crown,ivy
from plaza import collider
from surfaces import plain,pbr,lamp
def tagset(col,unit):
    for obj in col.all_objects:
        if obj.type not in ('EMPTY','LIGHT'):obj['unit']=unit
def course(b,rng,x,y,z,w,d,h,c):
    worn=.8+rng.random()*.2
    # Slight wedge, spalled corner and a larger lower bed.
    corners=[(-.5,-.32),(-.387,-.5),(.41,-.5),(.5,-.395),(.5,.419),(.394,.5),(-.434,.5),(-.5,.44)]
    lo=[];hi=[]
    for a,v in corners:
        dx=rng.uniform(-.037,.041)
        dy=rng.uniform(-.04,.04)
        lo.append((x+w*(a+dx*.41),y+d*(v+dy*.41),z+rng.uniform(-.021,.021)))
        hi.append((x+w*(a+dx)*.996,y+d*(v+dy)*.99,z+h+rng.uniform(-.047,.049)))
    b.poly(hi,c,worn)
    b.poly(lo[::-1],c,worn)
    for i in range(8):
        j=(i+1)%8
        b.poly((lo[i],lo[j],hi[j],hi[i]),c,worn)
def broken_arch(col,solids,center,yaw,n,scale=1.,full=True):
    rng=random.Random(n)
    b=Batch(center,yaw)
    z=3.24*scale;r=2.57*scale;d=1.89*scale
    for side in (-1,1):
        x=(r+.804*scale)*side
        turns=7 if full else rng.randrange(3,7)
        for j in range(-2,turns):
            h=z/7.
            m='Lichen' if j<2 else rng.choice(('Blocks','Marl','Rock'))
            course(b,rng,x,.012,j*h,1.83*scale,d+.11,h+.006,m)
        top=turns*z/7.
        b.box((x,0,.165),(2.27*scale,d+.51,.55),'Lichen',.78)
        b.box((x,0,top),(2.126*scale,d+.37,.24),'Rock',.91,rot=(.021,0,.011))
        for j in (-1,1):
            b.lathe((x-.27*scale*side,j*d*.54,-.059),[(0.,.4*scale),(.71*scale,.33*scale),(.78*scale,.246*scale),(top-.318,.229*scale),(top-.24,.341*scale),(top-.12,.35*scale),(top+.012,.48*scale)],'Rock',10,c=.9,shade=False)
        collider(solids,'Waystation',b.world((x,0,top*.5-.42)),(1.93*scale,d+.56,top+1.19),yaw)
        if not full:
            # Fallen, mossed facing stones sit inside the footprint of the surviving pier.
            # A wind-borne fern takes root in a horizontal bedding joint.
            debris=random.Random(6839+n*39+side)
            for j in range(3):
                w=rng.uniform(.63,1.21)
                u=x+(-.43+.432*j)*scale
                reaches=debris.uniform(.223,.591)
                course(b,debris,u,debris.uniform(.04,.334),top+.069,w*.89,1.11*scale,reaches,'Lichen' if j!=1 else 'Rock')
            for k in range(debris.randrange(2,5)):
                p=b.world((x+debris.uniform(-.58,.58)*scale,debris.uniform(-.08,.67),top+.21))
                place(col,'rock_moss_set_02',p,debris.uniform(-.71,.73),debris.uniform(.41,1.021),
                      which=debris.choice([0,1,2,4,5]),lod=1,tag='ruin',color=(.753,.773,.671))
            for k in range(debris.randint(6,17)):
                p=b.world((x+debris.uniform(-.86,.86)*scale,debris.uniform(-.56,-.22)*d,top+.093))
                key='fern_02' if k%5==0 else 'grass_medium_01'
                place(col,key,p,debris.random()*tau,debris.uniform(.37,1.16),which=debris.randrange(4),lod=1,tag='undergrowth')
            for k in range(debris.randint(1,4)):
                p=b.world((x+debris.uniform(-.74,.74)*scale,-.5*d-.172,top+.072))
                ivy(col,debris,p,yaw,debris.uniform(.42,min(top,1.983)),debris.uniform(.48,1.372),'ruin')
    if full:
        # The recessed mortar bed remains continuous behind the individual arch stones.
        # Daylight must not leak through a vertical joint in the masonry.
        b.arch(0,.057,z,r+.043*scale,.914*scale,d-.201,'Basalt',.371,38,.0,.0,1.116)
        b.arch(0,0,z,r,.941*scale,d,'Rock',lambda _:rng.uniform(.63,.921),19,.016,.251,1.117)
        b.arch(0,0,z,r+.891*scale,.18*scale,d+.131,'Lichen',lambda _:rng.uniform(.63,.947),21,.009,.2,1.111)
        b.arcade(0,.04,z,r+.976*scale,7.431*scale,d-.297,'Marl',.72,22,1.103)
        for side in (-1,1):
            b.box((side*(r+1.216*scale),0.,5.17*scale),(1.06*scale,d*.83,4.08*scale),'Marl',.75)
            for j in range(7):
                course(b,rng,side*(r+1.017*scale),.0,(3.34+j*.55)*scale,1.12*scale,d-.209,.536*scale,'Rock')
        growth=random.Random(9311+n)
        for j in range(11):
            x=(j-5)*.824*scale
            course(b,rng,x,0.,7.314*scale,.844*scale,d+.26*scale,.341*scale,'Lichen')
            if j%3!=0:
                course(b,rng,x,.162,7.611*scale,.849*scale,d*.673,.32*scale,'Rock')
            if growth.random()<.783:
                for _ in range(growth.randrange(3,12)):
                    t=x+growth.uniform(-.38,.38)*scale
                    pos=b.world((t,growth.uniform(-d*.49,-d*.382),7.61*scale-.031))
                    place(col,'moss_01',pos,growth.random()*tau,growth.uniform(2.71,6.24),which=growth.randrange(12),lod=1)
        b.torus((0.,-d*.52,6.941*scale),.321*scale,.072*scale,'Verde',n=24,rot=(pi/2,0,0))
        collider(solids,'Vault',b.world((0.,0.,6.91*scale)),(2.*r,d,2.21*scale),yaw)
    b.put('Old passage · %02d'%n,col,.023,game='ruin',segments=1)
    for j in range(9 if full else 4):
        if full:
            u=rng.uniform(-3.84,3.8)
            p=b.world((u*scale,-d*.524,7.69*scale))
        else:
            p=b.world((rng.choice((-1,1))*(r+.71*scale),-d*.55,1.18*scale))
        ivy(col,rng,p,yaw,rng.uniform(.51,2.68)*scale,rng.uniform(.41,1.63),'ruin')
def ruins(col,solids):
    rng=random.Random(8420)
    pbr('Marl','medieval_wall_02',3.84,(1.11,1.059,1.06),.82,normal=.94,weather=.81)
    cx,cy=g.PASS
    y=cy+1.92;x=path(y)
    yaw=-math.atan(float(path(y+.51)-path(y-.51)))
    broken_arch(col,solids,(x,y,soil(x,y)-.07),yaw,18,1.129,True)
    for j,(dy,dx,angle,scale) in enumerate([(17.,-1.36,.47,1.06),(-5.2,6.6,1.18,.712),(21.,13.,.98,1.218),(38.,-6.2,1.03,.986)]):
        y=cy+dy;x=path(y)+dx
        broken_arch(col,solids,(x,y,soil(x,y)-.21),angle,j+119,scale,False)
    b=Batch()
    for side in (-1,1):
        for j in range(47):
            y=cy-16.+j*1.2
            x=path(y)+side*rng.uniform(2.22,3.78);z=soil(x,y)
            if j%8 in (0,1,2):continue
            for k in range(rng.randint(1,4)):
                b.box((x,y,z+.179*k-.115),(.651,.964,.351),'Lichen' if k%2 else 'Rock',rng.uniform(.58,.91),rot=(rng.uniform(-.21,.18),rng.uniform(-.31,.31),rng.random()*pi))
    b.put('Dry stone · collapsed field wall',col,.051,game='ruin',segments=1)
    b=Batch()
    for j in range(3206):
        y=cy+rng.uniform(-8.,24.6)
        x=path(y)+rng.choice((-1,1))*rng.uniform(.028,2.53)
        z=soil(x,y)
        r=rng.uniform(.007,.028)+.088*rng.random()**4
        if abs(x-path(y))<.52:r*=.61
        b.sphere((x,y,z+.008),(r*1.24,r*.83,r*.51),'Rock',rng.uniform(.58,.97),n=5,h=3,rot=(.07,rng.uniform(-.54,.57),rng.uniform(0.,tau)))
    b.put('Scree · footfall',col)
    for j in range(63):
        y=cy+rng.uniform(-6.,24.);x=path(y)+rng.choice((-1,1))*rng.uniform(1.51,3.4)
        key=rng.choice(('dandelion_01','celandine_01','fern_02','grass_medium_01'))
        place(col,key,(x,y,soil(x,y)-.051),rng.random()*tau,rng.uniform(.76,1.34),which=rng.randrange(4),lod=0)
    # The broken strata of the outcrop come through the soil at a common dip.
    # Place undercut pieces below crests and leave the walk clear between them.
    banks=random.Random(13963)
    for j in range(21):
        y=cy+15.3+j*2.43+banks.gauss(0.,2.28)
        x=path(y)-banks.uniform(11.6,24.3)
        size=banks.uniform(1.46,3.5)
        yaw=-.317+banks.uniform(-.86,.66)
        z=soil(x,y)
        rock=place(col,'rock_face_02',(x,y,z-size*.31),
                   (banks.uniform(-.13,.34),banks.uniform(-.21,.1),yaw),
                   (size*banks.uniform(.91,1.77),size,size*banks.uniform(.79,1.53)),
                   lod=1,tag='outcrop',color=(.763,.819,.716))
        for k in range(3):
            u,v=x+banks.uniform(.21,6.31),y+banks.gauss(.0,1.942)
            place(col,'rock_moss_set_02',(u,v,soil(u,v)-.19),banks.uniform(-pi,pi),
                  banks.uniform(1.03,3.71),which=banks.randrange(7),lod=1,tag='outcrop')
        if j%2==1:
            xp=x+banks.uniform(3.07,5.43)
            crown(col,banks,xp,y,soil(xp,y),banks.uniform(7.11,14.84),banks.choice((0,1,2,2)),1 if j==1 else 2,solids)
    for i in range(19):
        y=cy+banks.uniform(-8.6,33.8)
        x=path(y)+banks.choice((-1,1))*banks.uniform(3.72,7.41)
        s=banks.uniform(.54,1.47)
        if i%4==3:
            place(col,'dead_tree_trunk_02',(x,y,soil(x,y)-s*.081),banks.uniform(.9,2.27),s,lod=1,tag='outcrop')
        else:place(col,'tree_stump_01',(x,y,soil(x,y)-.041),banks.random()*tau,s,lod=1,tag='outcrop')
    # The scree is punctuated by small groups of real scanned pebbles. Pivot each
    # glTF piece about its own base, so the mesh cannot hover above the verge.
    for j in range(103):
        y=cy+banks.uniform(-12.37,27.9)
        x=path(y)+banks.choice((-1.,1.))*banks.uniform(.63,2.24)
        for k in range(banks.randrange(1,6)):
            u=x+banks.gauss(0.,.17);v=y+banks.gauss(0.,.131)
            s=banks.uniform(.29,1.19)
            which=banks.randrange(5)
            a=banks.random()*tau
            delta=(-.905,-.675,-.42,-.205,.025)[which]*s
            place(col,'namaqualand_stones_01',(u-delta*cos(a),v-delta*sin(a),soil(u,v)-.014),
                  a,s,which=which,lod=1,color=(.67,.617,.583))
    leaf_litter=Batch()
    for index in range(174):
        y=cy+banks.uniform(-11.,27.)
        x=path(y)+banks.choice((-1.,1.))*banks.uniform(.741,3.329)
        for l in range(banks.randint(3,14)):
            u=x+banks.gauss(.0,.294);v=y+banks.gauss(.0,.261)
            if abs(u-path(v))<.504:continue
            p=V((u,v,soil(u,v)+.009))
            a=banks.uniform(.0,tau)
            length=banks.uniform(.036,.127)
            q=polar(a,length)
            t=polar(a+.5*pi,banks.uniform(.164,.41)*length)
            c=banks.choice(('#85732f','#70572c','#85663e','#605734','#a78642','#77584a'))
            ridge=p+q*.497+UP*banks.uniform(.003,.011)
            for side in (-1,1):
                tip=p+q+UP*.01
                out=p+q*.41+t*side
                leaf_litter.poly((p,out,ridge),'Dyed',c,reverse=side>0)
                leaf_litter.poly((ridge,out,tip),'Dyed',c,reverse=side>0)
    leaf_litter.put('Old track · hazel litter in the ruts',col)
    # Shafts originate in actual gaps in the canopy. The light itself is the shared sun.
    b=Batch()
    for i in range(630):
        p=V((cx+rng.uniform(-4.,7.),cy+rng.uniform(-6.,28.),rng.uniform(25.54,34.2)))
        b.sphere(p,rng.uniform(.0023,.0096),'Seed hull' if 'Seed hull' in bpy.data.materials else 'Lime',.87,n=4,h=3)
    motes=b.put('Blown down · dust on the trail',col)
    keys(motes,'location',[(1151,(0,0,.18)),(1319,(2.61,.714,-.26))])
    tagset(col,9)
def mill(col,solids,x,y,scale,i):
    z=float(g.sample(x,y))
    b=Batch()
    b.lathe((0,0,0),[(-1.,3.54),(.98,3.44),(1.29,3.29),(8.,2.419),(9.7,2.35),(10.2,2.76),(11.3,2.64)],'Plaster',n=24,c=1.,shade=False)
    for h,r in ((.67,3.57),(5.6,2.937),(9.82,2.78),(10.25,2.91),(11.03,2.83)):
        b.cyl((0,0,h),r,.31,'Blocks' if h<8 else 'Shingle',n=22,shade=False)
    b.cyl((0,0,12.661),3.16,3.38,'Tavern roof',.713,n=16,top=.236,shade=False)
    for j in range(9):
        a=tau*j/9
        b.box(polar(a,2.59)+UP*7.7,(.341,.679,1.439),'Window',.73,rot=a)
        b.box(polar(a,2.67)+UP*6.98,(.49,.89,.224),'Blocks',.84,rot=a)
    # Timber gallery, door and handed braces give the rotating sail a readable support.
    b.box((0,-3.354,1.147),(1.437,.284,2.47),'Sawn',.56)
    b.arch(0,-3.37,2.244,.71,.241,.341,'Blocks',.77,n=11)
    b.cyl((0,0,5.34),3.72,.294,'Sawn',.66,n=24,shade=False)
    b.torus((0,0,6.23),3.62,.066,'Timber',.87,n=36)
    for j in range(25):
        t=j*tau/25
        p=polar(t,3.56)
        b.rod(p+UP*5.41,p+UP*6.281,.052,'Sawn',.81,n=5)
        if j%2:b.rod(p+UP*5.31,polar(t,2.91)+UP*4.03,.091,'Sawn',.71,6)
    b.rod((0,0,10.9),(0,-3.81,10.9),.31,'Sawn',n=14)
    b.sphere((0,-3.67,10.9),.61,'Patina',n=14,h=8)
    body=b.put('Tolbana · windmill '+str(i),col,game='windmill')
    body.location=(x,y,z);body.scale=(scale,)*3
    a=Batch()
    linen=random.Random(7135+i)
    for j in range(4):
        theta=j*pi*.5
        u=V((cos(theta),0,sin(theta)));v=V((-sin(theta),0,cos(theta)))
        a.rod(u*.36,u*8.5,.126,'Timber',.72,n=7,tip=.088)
        # Tensioned linen bulges between the wooden battens. Sun-faded repairs
        # occupy complete panels, with a bare lattice on the third mill.
        earned=linen.uniform(.73,.979)
        tension=linen.uniform(.032,.112)
        furled=(i==2 and j in (0,2)) or (i==4 and j in (1,3))
        def sail(s,t):
            span=.91+.347*s
            billow=tension*math.sin(pi*t)*(.54+.46*abs(math.sin(s*11*pi)))
            return u*(1.76+6.523*s)+v*(.031+t*span)+Y*(billow+.023*math.cos(t*11.+j)*s)
        for row in range(11):
            tone=earned*linen.uniform(.963,1.041)
            if linen.random()<.093:tone*=linen.uniform(.517,.862)
            if furled and row>6:continue
            for band in range(3):
                start=(row+band/3.)/11.;end=start+1./33.
                for column in range(6):
                    low=column/6.;high=(column+1)/6.
                    a.poly((sail(start,low),sail(end,low),sail(end,high),sail(start,high)),
                           'Sailcloth',tone,uv=((start*5.,low),(end*5.,low),(end*5.,high),(start*5.,high)),shade=True)
        a.beam(u*1.76+v*.921,u*8.26+v*1.26,.068,.071,'Timber')
        a.rod(u*.71-Y*.061,u*1.75+v*.91-Y*.076,.014,'Timber',.69,n=5)
        for rail in (.33,.67):
            a.rod(sail(.0,rail)-Y*.073,sail(1.,rail)-Y*.073,.018,'Sawn',.57,n=6)
        for lashing in (2.11,4.81,7.911):
            for spot in (-.039,.0,.039):
                a.torus(u*(lashing+spot),.134-.0051*lashing,.018,'Timber',.471,n=11,section=4,rot=(.0,pi*.5-theta,.0))
        for k in range(12):
            p=u*(1.76+k*.593)
            a.beam(p- Y*.035,p+v*(.99+.031*k)-Y*.035,.059,.071,'Sawn')
    blade=a.put('Tolbana · canvas rotor '+str(i),col,game='rotor')
    blade.location=(x,y-3.91*scale,z+10.9*scale);blade.scale=(scale,)*3
    keys(blade,'rotation_euler',[(1450,(0,i*1.379,0)),(1638,(0,i*1.379+3.41+.13*i,0))])
    linear(blade)
    collider(solids,'Tower mill',(x,y,z+5.52*scale),(6.5*scale,6.5*scale,12.25*scale),kind='cylinder')
def tower(col,solids):
    rng=random.Random(1905)
    cx,cy=g.LAB
    base=V((cx,cy,0))
    # First-floor dungeon, a squat cylinder. There is one walkable south entrance.
    n=80;h=tau/n
    w=2*145.61*math.tan(h*.5)
    lamp('Windows · firelight','#ffcc7e',1.25,True)
    accent=random.Random(773519)
    for i in range(n):
        a=(i+.5)*h-pi/2
        angle=a+pi*.5
        p=base+polar(a,145.72)
        b=Batch(p,angle)
        if i not in (0,n-1):
            b.box((0,0,47.4),(w+1.1,7.96,99.24),'Black iron',rng.uniform(.68,.99))
            collider(solids,'Labyrinth',p+UP*48.,(w+.8,8.11,100.),angle)
        else:
            b.box((0,0,64.2),(w+1.1,7.96,68.01),'Black iron',.87)
        for z in (32.3,48.4,64.5,80.6,94.4):
            b.box((0,-4.,z),(w+.52,.96,1.326),'Basalt',.83)
            b.box((0,-4.59,z+.62),(w+.59,.411,.23),'Patina',.91)
        if i not in (0,n-1):
            b.box((0,-4.1,2.1),(w+.57,1.37,4.91),'Rock',.71)
            b.box((0,-4.2,17.59),(w+.54,1.35,1.43),'Blocks',.637)
            b.box((w*.5-.27,-4.1,47.8),(1.59,2.26,97.5),'Patina',.476)
            if i%2==0:
                b.beam((w*.51,-4.67,2.5),(-w*.51,-4.67,16.85),1.24,.81,'Black iron')
            if min(i,n-i)<23:
                for j in range(5):
                    z=5.61+16.14*j
                    for side in (-1,1):
                        x=2.628*side
                        b.box((x,-4.11,z+4.64),(2.12,.41,8.77),'Pitch')
                        opened=accent.random()<(.22 if j==0 else .091)
                        dim=.352+.647*accent.random()
                        for pane in range(5):
                            z0=z+1.09+pane*1.766
                            lit=opened and accent.random()<.673
                            glass='Windows · firelight' if lit else 'Window'
                            b.box((x,-4.446,z0),(1.027,.321,1.69),glass,dim*(.214 if lit else .51))
                            if accent.random()<.242 and not lit:
                                b.box((x,-4.72,z0),(.97,.264,1.267),'Patina',accent.uniform(.41,.84))
                            b.box((x,-4.703,z0-.79),(2.09,.27,.139),'Brass',.417)
                        b.arch(x,-4.31,z+8.94,1.15,.56,.87,'Rock',.543,9,.019,.19)
                        b.box((x,-4.782,z+4.611),(.112,.129,8.632),'Black iron',.714)
                # Alternate projecting ribs, with separate brackets, iron shoes and
                # narrow inspection galleries tied into the stepped floor rings.
                if i%5!=4:
                    reach=1.213 if i%3 else 1.866
                    for q in range(8):
                        height=13.96+10.41*q
                        foot=4.63+(.47 if q in (0,7) else .0)
                        b.box((w*.48,-foot,height),(.86,reach,10.61),'Black iron',accent.uniform(.661,.861))
                        b.box((w*.48,-foot-.041,height-4.99),(1.381,reach+.45,.584),'Patina',.684)
                        for k in (-1,1):
                            b.cyl((w*.48+.393*k,-foot-reach*.5-.254,height-4.946),.147,.174,'Brass',.434,n=8,rot=(pi*.5,0.,0.))
                    if i%5 in (1,2):
                        deck=32.57 if (i//5)%2 else 65.1
                        b.box((0.,-5.031,deck),(w,2.44,.351),'Patina',.81)
                        b.beam((-w*.49,-6.163,deck+1.28),(w*.49,-6.163,deck+1.28),.11,.11,'Brass',.694)
                        for p0 in range(8):
                            x0=w*(-.49+.14*p0)
                            b.box((x0,-6.163,deck+.619),(.131,.14,1.321),'Black iron')
                            if p0%2:b.beam((x0,-4.19,deck-2.32),(x0,-6.114,deck-.19),.294,.267,'Black iron')
            if i%5==4:
                b.lathe((0,-3.84,.0),[(-.614,6.3),(5.13,5.847),(17.9,4.08),(20.91,4.811),(22.37,4.634),(58.7,2.16),(67.,2.08),(77.,2.16),(92.,4.4),(96.3,4.61)],'Black iron',n=12,c=.81,shade=False)
                collider(solids,'Buttress',b.world((0,-3.62,24.)),(9.3,9.3,50.),kind='cylinder')
                for z,r in [(2.,6.61),(19.61,5.11),(36.,4.11),(57.,3.11),(91.,4.51)]:
                    b.cyl((0,-3.84,z),r,1.099,'Patina',.78,n=12,shade=False)
        b.put('Labyrinth · bay %02d'%i,col,game='labyrinth')
    b=Batch(base)
    for z,r,t in ((32.,150.,2.22),(48.,150.52,2.64),(64.,151.,2.93),(79.,149.7,2.13),(92.,153.,2.62),(96.,162.,4.21),(99.,170.,2.3)):
        b.lathe((0,0,z),[(-t*.5,r-4.),(-t*.5,r-.75),(-t*.27,r),(t*.48,r),(t*.5,r-2.)],'Patina',n=176,c=.81,shade=False,caps=False)
        b.torus((0,0,z-.43*t),r-.61,.166,'Brass',.663,n=176,section=5)
    b.cyl((0,0,97.5),162.5,5.312,'Basalt',.744,n=148,shade=False)
    b.cyl((0,0,99.745),170.13,2.66,'Black iron',.72,n=192,shade=False)
    for i in range(80):
        t=i*tau/80
        b.beam(polar(t,146.)+UP*85.16,polar(t,166.15)+UP*99.43,1.29,1.64,'Patina',.682,ref=polar(t+pi*.5))
    # Main radial girders disappear into the overhead slab. Their lower ribs pass
    # below the 100 m datum and occlude the sky at the crown of the labyrinth.
    for row,r in enumerate((172.4,193.87,237.7)):
        b.lathe((0,0,98.837),[(-.91,r-.61),(-.92,r+.74),(-.67,r+.74),
                 (-.59,r+.17),(1.42,r+.17),(1.42,r-.24),(-.54,r-.24),(-.64,r-.61)],
                 'Patina' if row!=2 else 'Black iron',n=260,c=.71,shade=False,caps=False,a0=pi,arc=pi)
    for j in range(49):
        theta=pi+j*pi/48.
        edge=polar(theta);cross=polar(theta+pi*.5)
        heavy=(j%3==0)
        height=95.161 if heavy else 97.844
        radius=357. if heavy else 265.
        breadth=1.419 if heavy else .81
        b.beam(edge*164.+UP*height,edge*radius+UP*99.78,breadth,1.997,'Black iron',.78,ref=cross)
        b.beam(edge*163.+UP*(height-.817),edge*radius+UP*99.067,.34,3.186 if heavy else 1.977,'Patina',.93,ref=cross)
        b.beam(edge*151.94+UP*87.42,edge*179.37+UP*height,1.791,1.496,'Patina',.741,ref=cross)
        if not heavy:continue
        for k in range(8):
            along=166.+k*11.9
            cap=edge*along+UP*(height+((along-164.)/(radius-164.))*(99.78-height))
            b.box(cap,(2.811,4.786,1.618),'Black iron',.773,rot=theta)
            b.beam(cap,edge*(along+11.9)+UP*99.859,.491,.812,'Patina',.684,ref=cross)
            for side in (-1,1):
                b.cyl(cap+cross*(1.74*side)-UP*.931,.247,.291,'Brass',.764,n=7)
    b.put('Labyrinth · collar and load transfer',col,game='labyrinth')
    b=Batch((0,cy-150.,0))
    b.arcade(0,0,15.04,11.4,33.,10.27,'Black iron',.8,29,1.297)
    for i in range(4):
        b.arch(0,-5.21-i*.61,15.04,11.38+i*.89,.87,1.18,'Patina' if i==1 else 'Blocks',.768,35,.049,.57,1.231)
    for side in (-1,1):
        b.box((side*14.2,.31,15.96),(5.781,13.21,32.63),'Black iron',.819)
        b.box((side*14.2,.31,2.54),(6.81,14.35,6.13),'Rock')
        for j in range(3):b.cyl((side*(11.8+j*.964),-6.46,8.1),.673,16.4,'Patina',.869,n=14)
        b.box((side*16.3,-6.71,24.681),(2.169,1.513,18.61),'Black iron',.728)
        collider(solids,'Labyrinth walk',b.world((side*14.3,.44,12.1)),(5.89,14.22,26.))
    for side in (-1,1):
        for j in range(7):
            x=side*(9.14+j*.91)
            y=-7.41-j*5.71
            rise=float(g.sample(x,cy-150.+y))
            b.cyl((x,y,rise+1.237),.467,2.657,'Rock',.614,n=8,top=.313)
            b.cyl((x,y,rise+2.57),.481,.216,'Patina',.746,n=8)
            b.cyl((x,y,rise+3.076),.217,.791,'Windows · firelight',.739,n=6)
            for k in range(6):
                t=k*pi/3.
                b.rod((x+.23*cos(t),y+.23*sin(t),rise+2.674),(x+.23*cos(t),y+.23*sin(t),rise+3.521),.034,'Black iron',.81,n=5)
            b.cyl((x,y,rise+3.581),.438,.287,'Patina',.618,n=8,top=.078)
            collider(solids,'Entrance light',b.world((x,y,rise+1.474)),(.91,.91,2.996),kind='cylinder')
    b.put('Labyrinth · southern aperture',col,.112,game='labyrinth',segments=1)
    # A chronological location; only the entrance hall of the dungeon is staged.
    c=Batch(base)
    c.box((0,-106.,15.5),(75.,4.,34.),'Rock',.489)
    c.box((0,-127.3,28.1),(41.,44.5,1.79),'Basalt',.397)
    for idx in range(4):
        depth=-145.6+10.31*idx
        c.arch(0,depth,13.41,11.23,.892,1.373,'Patina',.653,29,.03,.4)
        for side in (-1,1):
            c.box((side*11.71,depth,6.64),(.993,1.413,13.71),'Patina',.691)
            c.box((side*10.974,depth,5.162),(.247,.33,.967),'Windows · firelight',.791)
    c.box((0,-127.,.062),(24.,47.,.244),'Blocks',.673)
    collider(solids,'Hall',c.world((0,-106.,10.5)),(75.,4.,24.))
    for side in (-1,1):
        c.box((side*12.3,-127.,14.26),(1.31,47.,29.61),'Black iron')
        collider(solids,'Hall flanks',c.world((side*12.3,-127.,11.01)),(1.41,47.,23.))
    c.put('First vestibule',col,game='labyrinth')
    for i,(x,y,size) in enumerate([(-191.,9331.,1.17),(-140.,9355.,.972),(-112.,9334.,.88),(-224.,9323.,1.23),(-152.,9298.,.916)]):
        mill(col,solids,x,y,size,i)
    import town
    if not bpy.data.materials.get('Ashlar'):pbr('Ashlar','sandstone_blocks_05',3.14,(.95,.91,.88),weather=.58)
    if not bpy.data.materials.get('Ember pane'):lamp('Ember pane','#ffcb83',.73,True)
    for j in range(23):
        x=-253+(j%8)*19.+rng.uniform(-2.,2.);y=9252+(j//8)*20.+rng.uniform(-3.,3.)
        if j in [20,21]:continue
        z=float(g.sample(x,y))
        o=town.tenement(col,280+j,rng.uniform(6.,8.),7.91,2,1 if j>10 else 0)
        o['game']='tolbana';o.location=(x,y,z-.57)
        collider(solids,'Windmill town',(x,y+4.,z+2.92),(o['width'],8.16,7.16))
    # Staggered field boundaries, carts' tracks and a line of orchard trees.
    boundaries=Batch()
    for j in range(8):
        x0=-281.+j*31.4
        row=9311.+(j%3)*7.16
        for k in range(27):
            x=x0+math.sin(k*.527)*1.89
            y=row+2.391*k
            z=float(g.sample(x,y))
            if any((x-a)**2+(y-b)**2<25.1 for a,b in [(-191.,9331.),(-140.,9355.),(-112.,9334.),(-224.,9323.)]):continue
            boundaries.box((x,y,z+.16),(.69,2.36,rng.uniform(.5,.817)),'Lichen',.78,rot=(.09,0,.19*cos(k*.527)))
            if accent.random()<.163:
                px=x+1.9 if abs(x+184.)>4.61 else x-3.14
                if min(math.hypot(px-a,y-b) for a,b in ((-191.,9331.),(-140.,9355.),(-112.,9334.),(-224.,9323.),(-152.,9298.)))>7.21:
                    crown(col,rng,px,y,g.sample(px,y),rng.uniform(3.491,7.187),rng.choice([0,0,1]),2)
    boundaries.put('Fields · weathered boundaries',col,game='tolbana')
    for j in range(94):
        x=rng.uniform(-340.,86.);y=rng.uniform(9320.,9470.)
        if -201.<x<-37. and y<9416. and j%3!=0:continue
        # Keep the footpath and the angular sweep of each windmill open.
        if abs(x)<14.67 and y>9374.:x=math.copysign(17.81+abs(x)*.43,x)
        if -191.<x<-171. and 9296.<y<9324.:x-=12.76
        crown(col,rng,x,y,g.sample(x,y),rng.uniform(7.1,15.6),rng.choice((2,2,0)),2,solids)
    for j in range(19):
        x=rng.uniform(-384.,-218.) if j%2 else rng.uniform(91.,186.)
        y=rng.uniform(9321.,9468.)
        o=place(col,'namaqualand_cliff_01',(x,y,g.sample(x,y)-2.15),rng.uniform(0,tau),rng.uniform(2.8,9.53),lod=1,tag='outcrop')
    tagset(col,11)

