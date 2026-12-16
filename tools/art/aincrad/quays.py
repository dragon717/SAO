"""Architecture at the outer rim. One unit here is a hundred metres.

At this distance a dwelling is 3–8 pixels high. Read the wall by the neighbouring
clusters, the height of a storey and its cast shadow. Service pipes follow the ribs,
not arbitrary surface scratches.
"""
from geometry import *
from surfaces import pbr
LIME='Chalk rampart'
DARK='Dressed schist'
STEEL='Meridian · silvered iron'
COPPER='Verdigris bronze'
EDGE='Brunished edge'
PITCH='Recess · windows'
ROOF='Bastion · blue-grey slate'
TILE='Fired clay · gables'
PLANT='Fir tips'

def turret(b,pos,r,h,m,cap,detail):
    # Distinct termination and fenestration. The ruby crown retains its own axial profile.
    if cap.startswith('Ruby'):return False
    seed=int(abs(pos.x*5293+pos.y*9721+pos.z*456.39+h*9821+r*1091))
    rng=random.Random(seed)
    kind=rng.randrange(9)
    if kind<3:return False
    straight=kind in (3,6,8)
    n=rng.choice([4,6,8]) if straight else rng.choice([9,11,14])
    if not detail:n=min(9,n)
    crown=.532+rng.uniform(-.096,.169)
    z=crown*h
    tinting=rng.uniform(.441,1.031)
    foot=rng.uniform(.8,1.18)*r
    skin=rng.choice([m,m,m,STEEL,LIME]) if not m.startswith('Ruby') else m
    color=rng.choice([cap,cap,'Cinabrese',STEEL,'Brunished edge'])
    b.lathe(pos,[(-.171*h,foot*1.21),(.043*h,foot*1.17),(.066*h,foot),
                 (z*.816,foot*.89),(z*.857,r*1.073),(z*.907,r*1.086),(z*.916,r*.881),(z,r*.894)],
             skin,n=n,c=tinting,shade=False)
    if kind in (6,7):
        # Raised copper lantern and open lower gallery.
        b.cyl(pos+UP*(z+.063*h),r*.74,.136*h,PITCH,.543,n=n,shade=False)
        for k in range(n):
            q=pos+polar(tau*k/n,r*.823)
            b.rod(q+UP*(z-.01),q+UP*(z+.127*h),r*.079,skin,tinting,n=4,tip=r*.067)
        z+=.119*h
        b.cyl(pos+UP*z,r*1.086,.047*h,EDGE,.614,n=n,shade=False)
    if kind==8:
        # An uncovered lookout, with a recessed parapet rather than another roof.
        b.lathe(pos,[(z*.961,r*1.196),(z*1.013,r*1.266),(z*1.042,r*1.261),(z*1.042,r*.961),
                     (z*1.013,r*.961)],skin,n=8,c=.781,shade=False)
        for i in range(8):
            b.box(pos+polar(i*tau/8,1.139*r)+UP*(z*1.042),(.31*r,.421*r,.47*r),skin,.748,rot=i*tau/8.)
        return True
    left=max(.16*h,h-z)
    shape={
        3:[(-.037,1.262),(.036,1.177),(.71,.453),(.817,.398),(.839,.144)],
        4:[(-.051,1.26),(.097,1.051),(.44,.638),(.53,.591),(.56,.683),(.614,.47),(1.11,.013)],
        5:[(-.027,1.19),(.163,1.071),(.291,.916),(.381,.696),(.451,.418),(.467,.17),(.769,.023)],
        6:[(-.044,1.119),(.032,1.126),(.421,.637),(.741,.026)],
        7:[(-.049,1.077),(.013,1.176),(.14,.961),(.81,.231),(.941,.134),(.989,.056)]
    }[kind]
    b.lathe(pos,[(z+t*left,r*size) for t,size in shape],color,n=n,c=rng.uniform(.48,.941),shade=False)
    if r>.146 and detail:
        for k in range(n):
            t=(k+.5)*tau/n
            face=pos+polar(t,foot*.941*cos(pi/n))+UP*(.705*crown*h)
            b.box(face,(r*.163,r*.276,h*.133),PITCH,.36,rot=t)
            if rng.random()<.21:b.box(face+polar(t,r*.11),(r*.053,r*.117,h*.037),'Windows · amber',.479,rot=t)
        if r>.304:
            for j in range(4):
                b.cyl(pos+UP*(z*(.114+j*.15)),r*1.004,.0161*h,EDGE,.686,n=n,shade=False)
    if kind in (3,4,7):
        tip=pos+UP*(z+left*shape[-1][0])
        b.rod(tip-UP*.06*h,tip+UP*(.113*h),r*.034,EDGE,.69,n=6,tip=.0017)
    return True

def roofline(b,origin,angle,rng,kind,ink,deep=1.):
    # Real units in this section: walls span 6–23 m, rooms are 3–4 m high.
    b.move(origin,angle+pi*.5)
    w=rng.uniform(.069,.217)*deep
    floor=rng.randrange(2,6)
    storey=rng.uniform(.031,.042)
    h=floor*storey
    depth=rng.uniform(.113,.207)
    tone=rng.uniform(.673,1.187)
    b.box((0,0,h*.47),(w,depth,h*1.16),kind,tone)
    rise=rng.uniform(.031,.098)
    if rng.random()<.77:
        b.prism([(-w*.563,h),(.58*w,h),(.073*w,h+rise)],0.,depth*1.191,ink,tone)
        if rng.random()<.263:
            b.box((w*.268,.024,h+rise*.611),(.018,.027,.112),kind,.721)
    else:
        b.box((.0,.0,h+.009),(w*1.17,depth*1.071,.03),ink,.82)
    if rng.random()<.419:
        z=rng.randrange(1,floor)*storey
        for i in range(1 if w<.123 else 2):
            m='Windows · amber' if rng.random()<.175 else PITCH
            b.box((w*(.53*i-.216),-depth*.494,z),(.018,.017,.024),m,rng.uniform(.21,.67))
    return w

def bank(b,at,theta,w,rng):
    # Alternating forked crowns, wind-stunted firs and overhanging ivy.
    b.move(at,theta+pi*.5)
    tone=rng.choice(('#a2a063','#647b4e','#5a623c','#858847','#445f37','#736137'))
    for j in range(rng.randrange(3,9)):
        h=rng.uniform(.047,.186)
        p=V((rng.gauss(0.,w*.27),rng.gauss(.0,w*.061),.0))
        mat='Canopy · cloudslope'
        if j%4==3:
            b.cyl(p+UP*h*.396,h*.26,h*1.237,mat,mul(tone,rng.uniform(.67,1.2)),n=5,top=.004)
        else:
            b.sphere(p+UP*h*.461,(.37*h,.43*h,.424*h),mat,mul(tone,rng.uniform(.81,1.28)),n=5,h=3,
                     rot=(rng.uniform(-.29,.17),rng.uniform(-.31,.19),rng.random()*tau))
    if rng.random()<.346:
        b.move(at,theta+pi*.5)
        for j in range(rng.randrange(4,9)):
            height=rng.uniform(.128,.726)
            c=rng.uniform(-.25,.25)
            b.poly([(c-.056,-.03,.0),(c+.059,-.03,.001),(c+.03,-.051,-height*.71),(c-.023,-.041,-height)],
                   'Canopy · cloudslope',mul(tone,.746))

def quartiers(col):
    from shell import radius,STEPS,LEVEL
    from surfaces import plain
    plain('Canopy · cloudslope','#c5cdb4',.873,texture='#887950',bump=.36,scale=39.)
    pbr('Chalk · patchwork courses','medieval_blocks_02',(.48,.556),(1.437,1.37,1.248),.814,.043,.86,.83)
    pbr('Stratified slate','medieval_wall_02',(.897,.96),(.719,.817,.874),.946,.15,.746,.947)
    pbr('Streaked bronze','rusty_metal_02',(.714,.807),(.426,.714,.67),.667,.643,.82,.85)
    rain='Streaked bronze'
    rng=random.Random(193073)
    # The profile of the bearing band governs the available terrace width. Each
    # neighbourhood has a different density, function, age, tree cover and roof type.
    for j,(low,high) in enumerate(zip(STEPS,STEPS[1:])):
        r0=radius(low)
        outer=[2.73,1.66,1.66,1.66,.41,1.66,.51,.97,.97,.42,.97,.97][j]
        living=Batch()
        street=Batch()
        infrastructure=Batch()
        t=-pi+rng.uniform(-.047,.037)
        while t<pi:
            span=rng.uniform(2.91,10.91)/r0
            face=(t+span*.5)
            # The north and south elevations are intentionally asymmetric.
            family=int(math.floor(1.71*face+.73*math.sin(face*2.3+j)+j*.618))%5
            zone=rng.choice((LIME,'Chalk · patchwork courses','Stratified slate',STEEL,'Lime joints · rain'))
            roof=rng.choice(([TILE,ROOF,ROOF] if family in (0,2) else [COPPER,ROOF,COPPER,STEEL]))
            first=low+rng.randrange(0,max(1,min(high-low,3)))
            r=radius(first)
            elevation=first*LEVEL
            proj=outer if first==low else .23
            if family in (0,1,4) and rng.random()<.91:
                # A cantilevered range of covered walks. Sustaining braces and rain
                # channels fall back to the plate below the projecting masonry.
                width=rng.uniform(.92,1.94)
                n=max(2,int((span*r)/width))
                margin=span*r/n
                cover=rng.uniform(.197,.43) if j in (0,4,6,10) else rng.uniform(.201,.32)
                edge=r+proj+cover
                bearing=rng.uniform(.053,.212)
                for k in range(n):
                    a=t+(k+.5)*span/n
                    p=polar(a,edge)+UP*elevation
                    infrastructure.move(p,a+pi/2)
                    infrastructure.box((0.,.39,.0),(margin+.039,1.12,.154),zone,rng.uniform(.581,.879))
                    if k==n-1 or not k%3:
                        infrastructure.box((.0,-.217,.101),(.234,.183,.531),zone,.711)
                    if k%2==0:
                        infrastructure.beam((.0,-.123,-.019),(.0,.91,-.827),.129,.136,STEEL,.817,ref=X)
                    if rng.random()<.67:
                        infrastructure.box((0.,-.147,bearing),(margin+.006,.093,.046),rain,.681)
                    if k%3==0 and j<7:
                        infrastructure.rod((.091,-.241,bearing+.046),(.091,-.164,-.796),.046,rain,.71,n=6,tip=.037)
                # Individual gables follow the masonry; occasional open paths lead to the parapet.
                u=t+.014
                end=t+span-.0021
                while u<end and abs(u)<3.01:
                    step=rng.uniform(.119,.197)
                    if family==4 or rng.random()<.103:
                        bank(street,polar(u,edge+.064)+UP*(elevation+.091),u,step*1.46,rng)
                        step*=rng.uniform(1.11,2.18)
                    else:
                        at=polar(u,edge-rng.uniform(.02,.169))+UP*(elevation+.087)
                        step=roofline(living,at,u,rng,zone,roof)
                    u+=(step+rng.uniform(.009,.04))/edge
            elif family==3 and rng.random()<.74:
                # The back wall of an old reservoir is faced in dark mineral blocks.
                # Buttresses die into the gallery using different openings in the return.
                mid=low+1
                rise=min(3.63,(high-mid)*LEVEL*.86)
                if rise>.19:
                    count=rng.randint(3,6)
                    w=r0*span/count
                    for k in range(count):
                        a=t+(k+.5)*span/count
                        p=polar(a,radius(mid)+.381)+UP*(mid*LEVEL)
                        infrastructure.move(p,a+pi*.5)
                        roof0=rise*rng.uniform(.831,1.064)
                        d=w*.81
                        infrastructure.box((0.,.76,.49*roof0),(w+.021,2.09,roof0),zone,.739)
                        infrastructure.box((.0,-.33,roof0),(w+.089,.649,.083),EDGE,.573)
                        if k in (0,count-1):infrastructure.box((.0,-.226,roof0*.442),(.216,.913,roof0*1.16),STEEL,.591)
                        if not k%2:
                            for n in range(rng.randrange(3,7)):
                                z=.21+n*.247
                                if z+.19>=roof0:break
                                infrastructure.box((.0,-.311,z),(d,.12,.101),PITCH,rng.uniform(.171,.439))
                        if rng.random()<.234:
                            bank(street,p+UP*(roof0+.016)+polar(a,.35),a,d*.82,rng)
            t+=span+rng.uniform(.31,2.69)/r0
        living.put('Housing · eaves, kilns and light wells %02d'%j,col)
        street.put('Grove · wind and run-off %02d'%j,col)
        infrastructure.put('Riverstone · covered walks %02d'%j,col,game='outerwall')


def housing(col):
    from shell import radius,LEVEL,STEPS
    # For scale, secondary wall details are tied to actual floors, not to a tiled UV.
    # There are open galleries behind the projecting bays and darker cut-stone frames.
    for j,(lo,hi) in enumerate(zip(STEPS,STEPS[1:])):
        rng=random.Random(12297+j*37)
        outer=Batch();cuts=Batch()
        z0=lo*LEVEL
        n=int(radius(lo)*rng.uniform(.69,1.41))
        style=rng.choice((DARK,'Stratified slate','Lime joints · rain',LIME))
        district=rng.choice((TILE,COPPER,ROOF,'Streaked bronze'))
        for k in range(n):
            t=(k+rng.uniform(-.31,.34))*tau/n+.112*j
            z=lo+rng.randrange(0,max(1,hi-lo-2))
            r=radius(z)
            width=rng.uniform(.536,2.32)
            # Exposed sides have buttressed water stairs. On the sheltered sides,
            # clusters of arched windows are relieved by broad planes of masonry.
            profile=math.sin(3.37*t+1.71*j)+.33*math.sin(7.37*t-j*.71)
            h=rng.uniform(.783,3.416)
            over=rng.uniform(.267,.773)
            brick=rng.choice((style,style,STEEL,LIME,'Chalk · patchwork courses'))
            spread=rng.uniform(.746,1.14)
            datum=polar(t,r+over)+UP*(z*LEVEL+rng.uniform(-.214,.034))
            outer.move(datum,t+pi*.5)
            cuts.move(datum,t+pi*.5)
            if profile>.137:
                # An oriel projects out in front of a service shaft, with a corbelled foot.
                base=rng.uniform(.056,.391)
                upper=.117
                front=-.623
                outer.box((.0,.121,h*.43),(width,1.183,h),brick,spread)
                for v in (-1.,1.):
                    edge=v*width*.438
                    outer.beam((edge,-.44,.036),(edge,.643,-.891),.143,.173,brick,.711,ref=X)
                    cuts.box((edge,-.513,h*.394),(.053,.139,h*.918),STEEL,.673)
                outer.box((0.,-.028,h*.903),(width+.131,1.137,.136),district,spread)
                for n0 in range(2 if h>1.66 else 1):
                    origin=.91*h-.236-.583*n0
                    size=rng.uniform(.176,.393)
                    segments=max(2,int(width/.2))
                    gap=(width-.146)/segments
                    for i in range(segments):
                        if rng.random()<.19:continue
                        x=(i-(segments-1)*.5)*gap
                        sill=rng.uniform(.043,.112)
                        cuts.box((x,-.476,origin-size*.51),(.617*gap,.041,size),PITCH,.191)
                        cuts.box((x,-.514,origin-size),(.811*gap,.093,sill*.623),LIME,.584)
                        if rng.random()<.293:
                            cuts.box((x,-.501,origin-.51*size),(.174*gap,.046,.146*size),'Windows · amber',rng.uniform(.183,.847))
                        if rng.random()<.48:
                            cuts.box((x,-.519,origin-.419*size),(.046*gap,.061,.847*size),brick,.673)
                if rng.random()<.5 and width>.732:
                    outer.prism([(-width*.541,h*.955),(width*.528,h*.955),(.0,h+.213)],0.,1.164,district,.876)
                if rng.random()<.407:
                    cuts.rod((-.49*width,-.573,-.463),(-.49*width,-.573,h*.934),.031,'Streaked bronze',.797,n=7)
            else:
                # Lapped sheets over the galleries. The seam spacing changes with the span;
                # each outlet has a darker casing and a lip below it.
                h=rng.uniform(.217,.539)
                w=width*rng.uniform(.794,1.41)
                outer.box((.0,.271,h*.27),(w,1.474,h*.731),DARK,spread)
                outer.box((.0,.211,h*.686),(w+.091,1.578,.069),district,.842)
                if k%4:
                    for i in range(rng.randrange(3,10)):
                        x=rng.uniform(-.417,.435)*w
                        cuts.box((x,-.477,.217*h),(.028,.044,h*.541),PITCH,.283)
                        cuts.box((x,-.506,-.06*h),(.037,.087,.029),brick,.643)
                if k%4==1:
                    outer.rod((-.39*w,-.421,-.27),(-.39*w,-.416,h+.38),.047,COPPER,.821,n=7)
                if rng.random()<.331 and r>19.:
                    distance=.51
                    for cube in range(4):
                        at=datum+UP*(h*.686+.051)+polar(t,distance)+polar(t+pi/2,(-1.51+cube)*.147)
                        roofline(cuts,at,t,rng,brick,district,.86)
        outer.put('Oriel and catchments · %02d'%(j+1),col,game='outerwall')
        cuts.put('Casements · %02d'%(j+1),col)

def clutches(col):
    from shell import radius,LEVEL,STEPS
    rng=random.Random(8531)
    # Iron expansion joints recur less often on the small, sheltered upper floors.
    weather=Batch()
    for band,i in enumerate(STEPS[:-1]):
        protrusion=(2.73 if i==0 else 1.66 if i in (9,17,28,47) else .97 if i in (63,73,89,95) else .513)
        r=radius(i)+protrusion+.184
        n=int(r*rng.uniform(1.91,3.72))
        height=.713 if band%3 else .811
        for j in range(n):
            a=(j+.11)*tau/n+.063*math.sin(i*.756)
            if math.sin(2.*a+i)+.711*math.cos(7.*a+1.39*i)>.79:continue
            n1=rng.randint(1,3)
            weather.move(polar(a,r)+UP*(i*LEVEL-.431),a+pi*.5)
            if j%4==0 and band<6:
                weather.box((.0,.081,-.093),(.164,.188,height+.396),DARK,.651)
                weather.beam((.0,.0,-.38),(.0,.539,-.736),.136,.183,'Streaked bronze',.837,ref=X)
            for k in range(n1):
                x=k*rng.uniform(.031,.074)
                weather.box((x,.036,.0),(.039,.161,height),STEEL,rng.uniform(.321,.743))
                weather.box((x,-.053,.18),(.076,.04,.069),EDGE,.617)
            if j%6==1:
                q=rng.uniform(.107,.613)
                weather.box((-.026,-.047,-.113),(q,.22,.117),COPPER,.482)
                weather.box((-.026,-.179,-.091),(q*.571,.076,.047),PITCH,.47)
    weather.put('Metal expansion shoes · overflow ducts',col,game='outerwall')
