"""Carpentry and the town plan. East runs along the market. Main blocks have metre UVs."""
from cinema import *
from surfaces import pbr,plain,lamp
from plaza import PLAZA,PALACE,collider,lamps,flag
from math import atan
HOUSE_TONES=['#e4c898','#eadbbf','#9f6651','#e1ac7f','#cebaa4','#c2c4b8','#dbcba9','#cea785','#efd8b1','#d9b799','#a8a49d','#d2c8a1']
SHUTTERS=['#22403c','#5c2824','#46291c','#385159','#594535','#67412e','#483f33','#5f3026','#344749','#465646']
def window(b,x,fy,z,w,h,rng,shutters=True,grade=1,arch=False):
    dh=h*.5
    darkness=rng.uniform(.2,.8)
    m='Window' if rng.random()>.103 else 'Ember pane'
    b.box((x,fy-.045,z+dh),(w+.08,.125,h+.08),'Pitch',.68)
    b.box((x,fy-.112,z+dh),(w-.084,.024,h-.095),m,darkness)
    stone=rng.uniform(.6,.93)
    if grade>=2 and z<1.1 and bpy.data.materials.get('Sill · tufa'):
        from abrasion import coping
        coping(b,x,fy,z,w+.34,stone)
    else:b.box((x,fy-.17,z-.04),(w+.34,.28,.124),'Tuff',stone)
    b.box((x,fy-.177,z+h+.016),(w+.28,.19,.117),'Sawn',.66)
    for side in (-1,1):b.box((x+w*side*.497,fy-.139,z+dh),(.085,.102,h),'Sawn',.65)
    for j in (-1,1):
        b.box((x,fy-.14,z+dh+j*dh*.347),(w-.1,.045,.034),'Brass' if rng.random()<.15 else 'Timber')
    b.box((x,fy-.158,z+dh),(.047,.041,h-.082),'Timber')
    if grade>=2:
        for side in (-1,1):
            b.box((x+side*w*.234,fy-.14,z+dh),(.016,.028,h-.06),'Gunmetal',.51)
        if arch:
            b.arch(x,fy-.1,z+h+.056,w*.5,.15,.19,'Tuff',lambda j:rng.uniform(.56,.92),9,.007,.05,.46)
            b.prism([(x-w*.47,z+h+.048),(x+w*.47,z+h+.048),(x+w*.3,z+h+.18),(x,z+h+.25),(x-w*.3,z+h+.18)],fy-.066,.088,'Sawn',.6)
    if shutters and rng.random()<.75:
        c=rng.choice(SHUTTERS)
        for side in (-1,1):
            if rng.random()<.077:continue
            angle=-side*rng.uniform(.015,.55)
            vec=polar(angle,side*w*.232)
            p=V((x+side*w*.54,fy-.151,z+dh))+vec
            b.box(p,(w*.456,.074,h*.973),'Sawn',mul(c,2.45),rot=angle)
            for dz in (-.34,.34):
                b.box(p+UP*h*dz+polar(angle-pi/2,.047),(w*.46,.055,.093),'Dyed',c,rot=angle)
            if grade>=2:
                b.beam(p+UP*h*.34+polar(angle-pi/2,.045)-vec*.76,p-UP*h*.34+polar(angle-pi/2,.045)+vec*.76,.076,.041,'Dyed',c)
                for dz in (-.34,.34):
                    b.cyl(p+UP*h*dz-vec+polar(angle-pi/2,.093),.021,.1,'Gunmetal',n=6)
    if grade>=2 and rng.random()<.36:
        b.box((x,fy-.324,z+.096),(w*.879,.286,.238),'Shingle',.67)
        for i in range(29):
            u=rng.uniform(-.391,.391)
            p=V((x+u*w,fy-.345,z+.19))
            e=V((rng.uniform(-.18,.18),rng.uniform(-.36,.03),rng.uniform(-.16,.37)))
            b.poly((p,p+Y*.061+X*.063,p+e),'Leaf',rng.uniform(.26,.92))
            if i%4==1:
                b.sphere(p+e,.046,'Dyed',rng.choice(['#c25537','#f1cb9e','#f19d97','#9e242a']),n=5,h=3)
def door(b,x,y,w,h,rng,grade=1):
    r=w/2;spring=h-r*.8
    b.box((x,y-.034,spring/2),(w+.18,.165,spring),'Pitch')
    b.prism([(x+r*cos(i*pi/16),spring+.83*r*sin(i*pi/16)) for i in range(17)],y-.06,.11,'Pitch')
    n=10
    for i in range(n):
        mid=(i+.5)/n*2-1
        z=spring+r*.781*sqrt(max(0,1.-mid*mid))
        b.box((x+r*mid,y-.129,z*.5),(.972*w/n,.061,z),'Sawn',rng.uniform(.45,.93))
    b.arch(x,y-.113,spring,r+.044,.223,.406,'Blocks',lambda i:rng.uniform(.51,.94),13,.014,.079,.85)
    for side in (-1,1):
        for j in range(6):
            b.box((x+side*(r+.17),y-.108,(j+.5)*spring/6),(.26,.42,spring/6-.009),'Tuff',rng.uniform(.42,.875))
        if grade>1:
            for upper in (.42,1.51):
                b.box((x+side*(r-.264),y-.189,upper),(.54,.044,.077),'Gunmetal')
                b.cyl((x+side*(r-.54),y-.212,upper),.067,.029,'Gunmetal',n=6,rot=(pi/2,0,0))
            b.torus((x+side*.138,y-.22,.98),.081,.017,'Brass',n=20,rot=(pi/2,0,0))
            b.sphere((x+side*.138,y-.204,1.06),.038,'Gilt',n=10,h=4)
    b.box((x,y-.18,.082),(w+.62,.69,.16),'Rampart')
    b.box((x,y-.34,.047),(w+.86,.94,.094),'Blocks',.58)
def gallery(b,x,y,z,w,rng):
    b.box((x,y-.432,z),(w,.878,.188),'Shingle',.7)
    for i in range(4):
        p=x-w*.446+i*w*.298
        b.beam((p,y,z-.672),(p,y-.837,z-.081),.125,.157,'Sawn',.68,ref=(1,0,0))
        b.box((p,y-.848,z+.486),(.083,.093,1.18),'Timber',.72)
        b.cyl((p,y-.85,z+1.104),.066,.127,'Patina',n=7,top=.016)
    for h in (.19,.957):
        b.box((x,y-.835,z+h),(w,.104,.082),'Sawn',.91)
        for side in (-1,1):b.box((x+side*w*.47,y-.418,z+h),(.095,.829,.077),'Sawn',.79)
    for i in range(18):
        p=x-w*.456+i*w*.912/17
        b.box((p,y-.839,z+.57),(.031,.043,.78),'Timber')
    if rng.random()<.65:
        c=rng.choice(SHUTTERS)
        b.box((x+.21,y-.933,z+.621),(.676,.066,.676),'Dyed',c)
        for k in [-1,1]:b.box((x+.21+k*.21,y-.974,z+.621),(.029,.017,.664),'Sailcloth',.86)
def roof(b,w,d,y,h,rise,mat,tone,rng,grade):
    # Local ridge runs along Y. Sawn rafter ends, tile kick, flashing and ridge caps.
    over=.358 if grade else .263
    front=y-.423;length=d+.75
    a=atan(rise/(w*.5));span=w*.5+over;peak=h+rise
    slope=span/cos(a)
    for side in (-1,1):
        mid=V((side*span*.5,front+length*.5,peak-span*.5*math.tan(a)))
        m=Euler((0,side*a,0)).to_matrix()
        # Two separately editable roof slopes, with v pointing towards the ridge.
        p0=V((side*span,front,peak-span*math.tan(a)))
        p1=V((0,front,peak))
        uv=((0,0),(length,0),(length,slope),(0,slope))
        b.poly([p0,p0+Y*length,p1+Y*length,p1],mat,tone,uv=uv,reverse=side<0)
        b.box(mid-m@UP*.125,(slope+.029,length,.231),'Sawn',.72,rot=m)
        b.beam(p0-Y*.048-UP*.049,p1-Y*.048-UP*.049,.22,.187,'Sawn',.848)
        if grade>=1:
            b.beam(p0-Y*.089+UP*.033,p1-Y*.089+UP*.033,.083,.121,'Timber',.88)
            b.rod(p0-UP*.065,p0+Y*length-UP*.065,.082,'Patina',.71,n=8)
            for j in range(13):
                p=p0+Y*(j+.51)*length/13
                b.beam(p+X*(-side*.59)+UP*.26,p+X*side*.072-UP*.184,.13,.13,'Sawn',.66,ref=(0,1,0))
        if grade>=2:
            # Rows follow the pitch. Some tiles slip a few centimetres.
            rows=int(slope/.269)
            for j in range(rows):
                p=p0.lerp(p1,j/rows)
                b.rod(p+UP*.011,p+UP*.011+Y*length,.0158,'Brick' if mat=='Tavern roof' else 'Basalt',rng.uniform(.46,.93),n=5)
            if mat=='Tavern roof':
                for j in range(int(length/.206)):
                    y0=.206*j+.051
                    b.rod(p0+Y*y0+UP*.027,p1+Y*y0+UP*.027,.037,'Brick',rng.uniform(.61,.97),n=6)
    b.rod((0,front-.077,peak+.046),(0,front+length+.046,peak+.046),.149,'Brick' if mat=='Tavern roof' else 'Basalt',.74,n=10)
    if grade:
        for j in range(4):
            b.rod((0,front+j*length/4,peak+.045),(0,front+.097+j*length/4,peak+.045),.165,'Patina',.71,n=10)
    if rng.random()>.16:
        x=rng.choice([-1,1])*w*.19;cy=front+length*rng.uniform(.24,.82)
        z=peak-rise*.65;ht=rise*.63+rng.uniform(.64,1.6)
        b.box((x,cy,z+ht*.5),(.83,.7,ht),'Rampart',rng.uniform(.45,.85))
        b.box((x,cy,z+ht),(.94,.81,.173),'Blocks',.57)
        for j in (-1,1):
            b.cyl((x+j*.189,cy,z+ht+.273),.145,.54,'Brick',.57,n=9,top=.12)
            if grade:b.cyl((x+j*.189,cy,z+ht+.544),.133,.058,'Basalt',.56,n=9)
def tenement(col,i,w,d,floors,grade=2):
    rng=random.Random(4703+i)
    b=Batch();base=3.81+rng.uniform(-.39,.41);step=rng.uniform(2.67,3.29)
    wood=rng.choice([(.64,.59,.51),(.88,.71,.58),(.54,.44,.41),(.82,.737,.67)])
    stucco=rng.choice(HOUSE_TONES)
    xhalf=w*.5
    b.box((0,d*.5,base*.5-.085),(w,d,base+.17),rng.choice(('Rampart','Wall','Ashlar')),rng.uniform(.69,.97))
    b.box((0,d*.5,.281),(w+.092,d+.189,.703),'Lichen',.82)
    if grade:
        x0=rng.choice([-1,1])*w*.216
        door(b,x0,-.096,1.41+rng.random()*.31,2.68+rng.uniform(-.06,.34),rng,grade)
        window(b,-x0,-.045,.96,1.57,1.51,rng,False,grade,True)
        for side in (-1,1):
            for j in range(8):
                b.box((side*(xhalf-.162),-.019,(j+.5)*base/8),(.51 if j%2 else .368,.36,base/8-.012),'Blocks',rng.uniform(.58,.92))
    motifs=rng.choice((0,1,2))
    for f in range(1,floors):
        z=base+step*(f-1)
        fy=-min(.44,.172*f)
        inset=fy-.06
        b.box((0,(d+fy)*.5,z+step*.5),(w,d-fy,step+.015),'Plaster',stucco)
        b.box((0,(d+fy)*.5,z+.038),(w+.051,d-fy+.39,.247),'Sawn',wood)
        if grade:
            b.box((0,fy-.108,z-.15),(w,.191,.108),'Timber')
            for j in range(8):
                x=-xhalf+w*(.066+.124*j)
                b.beam((x,fy+.212,z-.65),(x,fy-.18,z-.11),.142,.15,'Sawn',wood,ref=(1,0,0))
        if grade:
            count=2 if w<6.75 else 3
            for j in range(count+1):
                x=-xhalf+.138+(w-.276)*j/count
                b.box((x,inset,z+.5*step),(.153,.152,step),'Sawn',wood)
                if j<count:
                    span=(w-.276)/count
                    if motifs==0 or j%2:
                        side=1 if j%2==0 else -1
                        b.beam((x+span*.5-side*(span*.5-.044),inset,z+.181),(x+span*.5+side*(span*.5-.044),inset,z+.94),.085,.118,'Sawn',wood)
                    window(b,x+span*.5,fy-.073,z+.878,min(1.127,span*.49),step*.507,rng,True,grade)
            b.box((0,inset,z+.83),(w,.118,.114),'Sawn',wood)
            if motifs!=2 or grade==2:
                for side in (-1,1):
                    for dz in (.129,.82):b.box((side*xhalf,d/2,z+dz),(.131,d,.144),'Sawn',wood)
                    for j in range(4):
                        b.box((side*xhalf,d*j/3,z+.5*step),(.179,.178,step),'Sawn',wood)
                    if grade==2:
                        for j in range(3):
                            b.beam((side*xhalf,j*d/3,z+step-.104),(side*xhalf,(j+1)*d/3,z+.88),.141,.091,'Sawn',wood,ref=(1,0,0))
            if f==1 and rng.random()<.43:gallery(b,0,fy,z+.46,w*.79,rng)
    # Rear elevations are visible from the parapet and during the crane shot.
    if grade:
        rr=random.Random(1130+i)
        b.move((0,d,0),pi)
        for k in range(floors):
            storey=0. if k==0 else base+(k-1)*step
            for j in (-1,1):
                if k==0 and j==-1:
                    b.box((j*w*.231,-.043,1.23),(1.14,.086,2.51),'Sawn',.61)
                    continue
                window(b,j*w*.236,-.074,storey+.81,1.02,1.43,rr,True,1)
            b.box((0,-.066,storey+.11),(w,.135,.177),'Sawn',wood)
            for side in (-1,1):
                b.box((side*w*.46,-.074,storey+.5*step),(.132,.138,step+.042),'Sawn',wood)
        b.move((0,0,0))
    z=base+step*(floors-1);rise=rng.uniform(.34,.68)*w
    b.prism([(-xhalf,z-.06),(xhalf,z-.06),(0,z+rise)],(d+fy)*.5,d-fy,'Plaster',stucco)
    if grade:
        b.box((0,d+.097,z+.911),(.66,.235,1.16),'Window',.52)
        b.box((0,d+.22,z+.911),(.046,.059,1.16),'Brass',.8)
        b.box((0,fy-.124,z),(w+.157,.203,.228),'Sawn',wood)
        b.box((0,fy-.088,z+rise*.483),(.147,.185,rise*.968),'Sawn',wood)
        for side in (-1,1):
            b.beam((side*xhalf*.92,fy-.124,z+.09),(0,fy-.124,z+rise*.72),.154,.126,'Sawn',wood)
            if rise>2.13:window(b,side*w*.138,fy-.112,z+.32,.572,min(rise*.36,1.16),rng,False,1)
        if grade>=2:
            x=-xhalf+.121
            b.rod((x,-.37,.14),(x,-.37,z-.23),.065,'Patina',.65,n=10)
            for i0 in range(floors*2):b.cyl((x,-.37,i0*1.59+.75),.075,.064,'Brass',.7,n=8)
    tone=mul(rng.choice(['#eedbd1','#d8c9b7','#bbc4be','#dfcfc9']),rng.uniform(.64,.99))
    mat=rng.choice(['Tavern roof','Tavern roof','Tavern roof','Slates'])
    import burgage
    burgage.elevation(b,w,d,base,step,floors,fy,rise,i,grade)
    roof(b,w,d-fy,fy,z,rise,mat,tone,rng,grade)
    ob=b.put(('East · ' if grade==2 else 'Guild · ' if grade else 'Outlying · ')+str(i),col,.0095 if grade==2 else 0.,game='highstreet' if grade==2 else 'district',segments=1)
    ob['width']=w;ob['depth']=d;ob['eaves']=z
    return ob
def archway(col,solids,origin,angle,width=10,tag='highstreet',major=False):
    b=Batch(origin,angle);rng=random.Random(int(origin[0]*10+origin[1]*28))
    r=width*.5;z=rng.uniform(4.1,5.76);h=z+r+3.87
    b.arcade(0,0,z,r,h,4.1,'Rampart',.85,24)
    for side in (-1,1):
        for x in (-1,1):
            p=V((x*(r+1.33),0,h*.5))
            if side==1:
                b.box(p,(2.66,4.11,h+.12),'Rampart',.95)
                collider(solids,'City gate',b.world(p),(2.67,4.33,h+.12),angle)
            for j in range(9):
                b.box((x*(r+.43),side*2.09,(j+.5)*z/9),(.88,.517,z/9-.009),'Blocks',rng.uniform(.68,1.))
        b.arch(0,side*2.17,z,r,.87,.53,'Blocks',lambda i:rng.uniform(.72,.96),29,.027,.23)
        b.arch(0,side*2.12,z,r+.91,.167,.347,'Tuff',.72,31,.013)
        for j in range(-3,4):
            b.box((j*1.87,side*2.077,h-1.36),(.71,.136,1.56),'Window',.31)
            b.box((j*1.87,side*2.14,h-2.22),(.96,.267,.19),'Tuff',.82)
        b.box((0,side*2.034,h-2.61),(2*r+5.47,.68,.269),'Patina',.86)
    b.box((0,0,h),(2*r+6.05,4.88,.319),'Tuff')
    for side in (-1,1):
        b.box((0,side*1.19,h+1.104),(2*r+6.12,3.52,.214),'Slates',rot=(-side*.62,0,0))
    b.rod((-r-3.,0,h+2.09),(r+3.,0,h+2.09),.176,'Verde',n=12)
    b.put('Gatehouse · open passage',col,.027,game=tag,segments=1)
    collider(solids,'Gate head',b.world((0,0,z+(h-z)*.5)),(width,4.,h-z),angle)
    for side in (-1,1):
        if major:
            flag(col,'Gate · indigo',b.world((side*(r+1.69),-2.78,h-.37)),angle,1.61,6.44,'#244061',side*1.442,tag)
def wall(col,solids):
    rng=random.Random(273)
    n=112
    for j in range(n):
        th=(j+.5)*pi/n
        if j in (0,27,55,56,84,111):continue
        d=500*math.cos(.5*pi/n);span=1000*math.sin(.5*pi/n)
        p=V((0,-200,0))+polar(th,d);a=th-pi/2
        b=Batch(p,a)
        b.box((0,0,7.4),(span+.19,5.44,15.1),'Rampart',rng.uniform(.62,.89))
        b.box((0,0,1.51),(span+.23,6.29,3.76),'Lichen',.89)
        b.box((0,0,13.96),(span+.51,5.98,1.5),'Blocks',.73)
        b.box((0,0,14.96),(span+.62,6.37,.39),'Tuff',.91)
        for k in range(7):
            b.box((k*span/7-span*.41,1.78,15.78),(1.2,1.61,1.5),'Blocks',.86)
        if j%4==2:
            b.cyl((0,0,9.7),5.56,20.5,'Rampart',.83,n=14,shade=False)
            b.cyl((0,0,18.91),5.92,2.67,'Blocks',n=14,shade=False)
            b.cyl((0,0,25.),6.16,10.,'Tavern roof',.93,n=14,top=.07,shade=False)
            b.rod((0,0,29.72),(0,0,32.23),.12,'Gilt',n=6)
            for k in range(12):
                ang=tau*k/12
                b.box(polar(ang,5.41)+UP*15,(.246,.46,1.94),'Pitch',rot=ang)
            collider(solids,'Bastion',p+UP*10.,(11.12,11.12,20.),kind='cylinder')
        b.put('The southern town · curtain %03d'%j,col,game='perimeter')
        collider(solids,'Curtain',p+UP*7.6,(span+.24,5.72,15.6),a)
    archway(col,solids,(0,300,0),0,16,'perimeter',True)
    for side in (-1,1):
        p=polar(pi*.2455 if side>0 else pi*.7545,500)+V((0,-200,0))
        archway(col,solids,p,(-1 if side>0 else 1)*pi*.25,9.37,'perimeter',True)
    b=Batch()
    # Southern promenade: the back of the town looks straight into the cloud sea.
    for j in range(100):
        p=V((-495+j*10,-201,0))
        b.box(p+UP*.42,(9.99,1.2,1.),'Blocks',.74)
        b.box(p+UP*.91,(10.,1.24,.17),'Patina')
        b.box(p+UP*1.12,(.68,.68,2.39),'Tuff')
        b.sphere(p+UP*2.38,.39,'Gilt',n=10,h=6)
    b.put('Seaward · parapet',col,game='perimeter')
    collider(solids,'Parapet',(0,-201,1.),(1002.,1.27,2.))
def create(col,solids):
    pbr('Sill · tufa','rock_pitted_mossy',1.53,(.851,.947,1.117),.961,normal=.913,weather=.851)
    pbr('Ashlar','sandstone_blocks_05',3.176,(.89,.856,.819),.8,normal=.73,weather=.83)
    pbr('Marl','medieval_wall_02',3.5,(1.31,1.22,1.21),.88,normal=.86,weather=.77)
    lamp('Ember pane','#ffbc77',.71,True)
    rng=random.Random(844)
    street=collection('01  East street · shopfronts',col)
    lots=collection('02  Guild houses',col)
    outskirts=collection('03  Outer wards',col)
    walls=collection('04  Town wall · 500 metre radius',col)
    def place(ob,p,yaw,scale,name,physical=True):
        ob.location=p;ob.rotation_euler.z=yaw;ob.scale=scale
        if physical:
            width,depth,height=ob['width']*scale[0],ob['depth']*scale[1],ob['eaves']*scale[2]
            collider(solids,name,p+basis(yaw)@V((0,.5*depth-.138,.5*height)),(width,depth+.54,height+.25),yaw)
        return ob
    # First keep a continuous carriageway. On either side the fronts turn slightly with the road.
    for side in (-1,1):
        x=51.75
        for j in range(13):
            if 97.4<x<108.:x=109.2
            w=rng.uniform(5.88,8.28);d=rng.uniform(8.,11.02)
            if x<97.5 and x+w>99.1:w=99.1-x
            if w<3.9:x=109.1;w=6.6
            t=0. if side>0 else pi
            ob=tenement(street,j+18*(side+1),w,d,rng.choice([3,3,4,4]),2)
            place(ob,V((x+w/2,side*rng.uniform(5.96,6.53),0)),t+rng.uniform(-.018,.018),(1.,1.,1.),'East guild')
            x+=w+rng.uniform(.061,.227)
    archway(street,solids,(103.6,0,0),pi/2,10.,'highstreet',True)
    archway(street,solids,(168.31,.0,.0),pi/2,13.86,'district',False)
    lamps(street,[(x,sg*4.64,.0) for x in (49.44,56.55,73.,86.,98.,112.,123.,135.) for sg in (-1,1)],'highstreet')
    # The same house kits remain instanced. Unique rooves, chimneys and textiles break their rhythm.
    library=[tenement(lots,j+84,rng.uniform(5.81,8.4),rng.uniform(7.64,9.87),rng.choice([3,3,4,4,5]),1) for j in range(18)]
    farlib=[tenement(outskirts,j+133,rng.uniform(7.55,10.33),rng.uniform(9.81,12.),rng.choice([3,3,3,4,4,5]),0) for j in range(16)]
    used=set()
    def house(col,lib,p,yaw,width,depth,layer,near=True):
        key=rng.choice(lib)
        if key.name in used:
            ob=instance(key,col,p,game=layer)
            for k in ('width','depth','eaves'):ob[k]=key[k]
        else:
            used.add(key.name);ob=key;ob['game']=layer
        return place(ob,p,yaw,(width/key['width'],depth/key['depth'],rng.uniform(.85,1.126)),'House',near)
    for r,count in ((51.62,46),(66.58,56)):
        for j in range(count):
            a=tau*(j+.5)/count
            if min((a%(pi/4)),(pi/4-a%(pi/4)))*r<8.8:continue
            p=polar(a,r)
            if abs(p.x)<23. and p.y>0.:continue
            if p.x>37 and abs(p.y)<18.3:continue
            house(lots,library,p,a-pi/2+rng.uniform(-.025,.025),tau*r/count*.97,9.81,'district')
    # Plots are set back from roads and gardens. A diagonal avenue leads to each of two outer gates.
    for row in range(-8,13):
        y=22.8*row
        for j in range(-40,41):
            x=j*12.05+.95*sin(row*3.5)
            if x*x+(y+200.)**2>472**2:continue
            if math.hypot(x,y)<89. or abs(x)<14. or abs(y)<12.:continue
            if x>0 and x<163 and abs(y)<37.:continue
            if abs(x)<53. and 39<y<181:continue
            if abs(x)<65 and 177<=y<=216 and abs(x)>25:continue
            if abs(abs(x)-y)<14.5 or (y<0 and abs(abs(x)+y)<14.2):continue
            if abs(abs(x)-.53*y-11)<9:continue
            if rng.random()<.076:continue
            t=pi if row%2==1 else 0.
            p=V((x+rng.uniform(-.38,.38),y-5.8*cos(t)+rng.uniform(-1.6,1.3),0.))
            near=math.hypot(x,y)<153
            house(lots if near else outskirts,library if near else farlib,p,t+rng.uniform(-.093,.093),rng.uniform(8.37,11.54),rng.uniform(10.4,13.78),'district' if near else 'outskirts')
    for ob in library+farlib:
        if ob.name not in used:bpy.data.objects.remove(ob,do_unlink=True)
    from burgage import rooftops
    rooftops(lots)
    wall(walls,solids)

