"""Front room. Model the connected wall visible as the camera passes
through the door, approaches the hearth, pans to breakfast and the settee.
Floor Y = 0. Camera faces -Z. Measurements from the moving 26–48 s shot.
"""
S=.398
stove_origin=V((.764,.427,-5.082))
pin('fire_root',stove_origin)
pin('ember',stove_origin)
pin('fire_light',stove_origin+V((0,.278,.218)))
bronzed='97643c'
charcoal='342828'
slate='6d6260'
def copper_pan(p,r,theta=.0):
    with frame(p,rz(theta)):
        torus((0,-.05,0),.041,.008,brass,BRASS,rx(pi/2),13)
        rod((0,-.064,.013),(0,-.304,.023),.013,bronzed,BRASS)
        with frame((0,-.27-r,0),rx(pi/2)):
            lathe(O,[(.006,0),(r*.78,0),(r*.936,.027),(r,.071),(r*.947,.07),(r*.83,.022),(r*.72,.017),(.003,.017)],copper,BRASS,27,caps=False,smooth=True)
            torus(Y*.069,r*.988,.008,'d0975f',BRASS,n=27)
def crock(p,r,h,c):
    with frame(p):
        lathe(O,[(a*r,b*h) for a,b in [(.63,.01),(.778,.054),(1.,.4),(.95,.653),(.577,.781),(.47,.922),(.578,.964),(.579,1.),(.428,1.),(.411,.811),(.501,.689)]],c,CHINA,24,smooth=True)
        for t,m in [(.087,.828),(.703,.801),(.91,.486)]:torus(Y*t*h,r*m,.004,edge,BRASS,n=22)
        pipe([(.59*r,.917*h,0),(1.13*r,.86*h,0),(1.239*r,.678*h,0),(.95*r,.469*h,0)],.107*r,c,CHINA,9)
part('HearthStones')
with frame((.798,.0,-6.163)):
    hit((0,.965,.871),(3.574,1.93,1.874))
    # Front hearthstone top and chamfered individual edge pieces.
    box((0,.093,.879),(3.684,.184,1.828),'514446',MATTE,.019)
    for j in range(6):
        x=(j-2.5)*.612
        box((x,.188,.889),(.603,.101,1.788),pick(['948982','98867a','8c8071','80766e','897a6d']),19,.014)
        box((x,.093,1.756),(.604,.105,.086),'786b66',19,.012)
    # Soot is strongest in the recess under the iron hood. The arch is a
    # separate cast fireback, preserving the uninterrupted face of the bricks.
    bricks=['724e40','755043','755146','67463e','855846','805140','68433d']
    box((-.285,1.12,.171),(2.628,1.81,.341),'362524',MATTE,.019)
    for j in range(7):
        xl=-1.604
        while xl<1.024:
            width=min(1.024-xl,R(.423,.696) if xl> -1.603 or j%2 else .337)
            if 1.024-xl-width<.274:width=1.024-xl
            box((xl+width*.5,.358+j*.262,.222),(.992*width,.251,.281+R(.0,.024)),pick(bricks),19,.016)
            xl+=width
    part('HearthBack')
    with frame((-.251,.237,.399)):
        box((0,.401,0),(1.902,.793,.091),'2f2322',IRON,.027)
        grid(lambda u,v:(.951*(2*u-1),.779+v*.396*sqrt(max(.0,1.-(2*u-1)**2)),.04),40,2,'2e2525',IRON)
        for i in range(3):
            r=.951-i*.047; h=.799-i*.021
            arch((0,h,.058+i*.003),r,.024 if i==0 else .011,'553930',IRON,.43)
            for s in [-1,1]:rod((s*r,0.,.053),(s*r,h,.053),.022,'4d332c',IRON)
        for i in range(36):
            a=(i+.5)*pi/36
            ball((.867*cos(a),.758+.364*sin(a),.071),.017,bronzed,BRASS,n=7,v=5)
        for s in [-1,1]:
            for j in range(15):
                p=V((s*.557,.621,.065))
                a=j*pi/7.5
                t=V((cos(a)*.13,.177*sin(a),0))
                rod(p+t*.54,p+t,.008,'493032',IRON,6)
    part('HearthHood')
    # Carved lintel, riveted folded sheet, two rolled edges and a raised neck.
    for h,w,d,c,k in [(2.093,3.535,1.036,beam,WOOD),(2.171,3.647,1.118,walnut,WOOD),(2.242,3.496,1.02,black,IRON)]:
        box((0,h,d*.461),(w,.086,d),c,k,.017)
    lathe((0,2.272,.238),[(1.453,.0),(1.372,.094),(.996,.169),(.707,.306),(.51,.511),(.485,.787),(.498,.902)],'373033',IRON,36,scale=(1.,1.,.582))
    for h,r in [(2.284,1.433),(2.38,1.339),(2.787,.506),(3.012,.492)]:
        torus((0,h,.238),r,.024,'564439',IRON,n=39,ratio=.589)
    for s in [-1.,1.]:
        turned((s*1.608,.224,.391),1.839,.083,walnut,WOOD,n=16)
        span((s*1.608,1.584,.416),(s*1.608,2.02,.881),.074,.093,beam,WOOD,.012)
    for i in range(20):
        ball(((i-9.5)*.162,2.235,.991),.014,bronzed,BRASS,n=6,v=4)
    # Black cauldron hangs to the right and behind the flame.
    part('HearthCauldron')
    for h in [.33,1.48,1.989]:tube((1.129,h,.708),.043,.098,bronzed,BRASS,n=14)
    rod((1.129,.207,.708),(1.129,2.108,.708),.026,black,IRON)
    rod((.299,1.856,.715),(1.16,1.856,.715),.024,black,IRON)
    rod((1.129,1.503,.713),(.719,1.856,.713),.024,black,IRON)
    for j in range(3):
        torus((.332,1.796-j*.074,.713),.046,.009,black,IRON,rx(pi/2) if j%2 else rz(pi/2),14)
    with frame((.332,.689,.713)):
        lathe(O,[(.109,.0),(.231,.031),(.321,.109),(.374,.252),(.342,.405),(.321,.463),(.369,.499),(.361,.545),(.333,.546),(.301,.471),(.298,.131),(.005,.076)],'49332e',IRON,38,smooth=True)
        torus(Y*.518,.362,.022,'906548',BRASS,n=42)
        torus(Y*.475,.332,.013,'704938',BRASS,n=34)
        arch((0,.461,.013),.398,.019,'8a654a',BRASS,1.355)
        for s in [-1.,1.]:ball((s*.369,.391,.032),(.073,.047,.033),bronze,BRASS)
    # Three standing tools and a black kettle. The loops are legible at eye height.
    part('HearthTools')
    for i in range(3):
        top=1.467+i*.125
        x=1.021+i*.137
        with frame((x,.241,1.037),rz(-.031*i)):
            rod(O,(0,top-.073,0),.014,black,IRON)
            torus(Y*top,.082,.013,black,IRON,rx(pi/2)@ry(.808),n=24,ratio=1.132)
            if i==1:ball((0,.111,.0),(.061,.131,.024),black,IRON,rx(.087),13,8,.582)
            elif i==0:rod((0,.01,0),(.078,.148,.02),.015,black,IRON)
            else:
                for j in [-1,1]:rod((0,.304,0),(j*.051,.043,.0),.012,black,IRON)
    with frame((1.291,.246,1.423),.341):
        lathe(O,[(.121,0),(.211,.064),(.233,.176),(.213,.244),(.144,.318),(.124,.331),(.138,.356),(.041,.382)],'30292c',IRON,29,smooth=True)
        ball((0,.397,0),.045,black,IRON)
        arch((0,.22,.032),.221,.041,'25232a',IRON,1.839)
        pipe([(-.14,.111,0),(-.214,.159,0),(-.283,.286,0),(-.333,.321,0)],.044,black,IRON,12)
        torus((-.333,.323,0),.041,.006,'73594a',BRASS,n=16)
    rod((-.973,2.994,1.702),(1.459,2.994,1.702),.019,walnut,WOOD)
    for x in [-.925,1.397]:rod((x,2.991,1.702),(x,3.193,1.702),.016,black,IRON)
    for x,r in [(-.681,.13),(-.328,.172),(.077,.194),(.474,.154)]:copper_pan((x,2.997,1.703),r,R(-.136,.12))
    part('HearthKindling')
    # Charred faces, cut wood and sparks use separate maps built by the
    # reference. Both sides of each log have their own end-grain disc.
    for j in range(3):
        q=V((-.11+j*.043,.323+.052*j,.968+.129*j))
        with frame(q,ry(.057*(-1)**j)@rz(.024),):
            rod((-.734,0,0),(.704,.003,0),.076,'b78962',21,13,.071)
            for s in [-1,1]:tube((.722*s-.015,0,0),.073,.008,'edcfa8',22,18,rz(pi/2))
    for j in [-1.,1.]:
        q=V((-.027+j*.498,.239,1.46))
        turned(q,.307,.033,'362825',IRON,n=12)
        ball(q+Y*.329,.044,'513831',IRON)
    for h in [.289,.403]:rod((-.584,h,1.46),(.535,h,1.46),.016,'473230',IRON)
    for i in range(114):
        a=i*2.4;r=R(.017,1.)**.531
        q=V((cos(a)*r*.672,.256+R(0,.017),1.17+sin(a)*r*.537))
        size=R(.005,.029)
        ball(q,(size*1.31,size*.69,size),pick(['713325',charcoal,'413032','8b7a65']),23 if i%6==0 else MATTE,n=6,v=4)
    with frame((-.796,.247,1.447),ry(-.441)):
        lathe(O,[(.016,0),(.217,.005),(.238,.072),(.226,.075),(.205,.019),(.01,.019)],black,IRON,24)
        rod((.187,.052,0),(.643,.126,.0),.019,black,IRON)
    part('MoveShell',(0.,1.6,1.523))
    # A real thin, chipped half-shell. Its path is driven by the fire's gaze.
    with frame((0,1.6,1.523)):
        def egg_shell(u,v):
            a=u*tau
            t=v*(pi*.557+.122*sin(8*a)+.088*sin(13*a))
            return .114*sin(t)*cos(a),-.124*cos(t),.114*sin(t)*sin(a)
        grid(egg_shell,44,12,'f1cfa3',CHINA)
        pipe([V(egg_shell(i/43,1)) for i in range(44)],.0026,ivory,CHINA,4)

part('Hutch')
with frame((-3.628,0,-5.846)):
    # Four lower panels, fluted corner posts, a curved top and a scalloped bead.
    chest(O,2.118,.868,.697,'235044',4,1)
    for j in range(4):
        q=V(((j-1.5)*.506,.407,.379))
        picture(q,(.441,.55),'7e6940',BRASS,.019,.003)
        panel(q+Z*.013,(.424,.531),white,INLAY)
        ball(q+V((.154,.043,.039)),.017,gold,BRASS)
    shelf((0,.949,-.035),2.078,1.617,.49,'275744',3)
    for j in range(37):
        x=(j-18)*.054
        h=.285*sqrt(max(.002,1-(x/.996)**2))
        box((x,2.552+h*.5,-.035),(.055,h,.236),'254437',WOOD)
        if j%2==0:ball((x,2.519+h,.203),.021,'c29757',BRASS,n=7,v=4)
    for r,t,c,h in [(1.061,.051,green,2.56),(1.028,.018,gold,2.56),(.966,.022,teal,2.539)]:
        arch((0,h,.192),r,t,c,WOOD if t!=.018 else BRASS,.286)
    for side in [-1,1]:
        turned((side*.99,.909,.196),1.662,.053,green,WOOD)
        box((side*.994,2.576,.187),(.129,.112,.155),green,WOOD,.01)
        ball((side*.904,2.733,.162),.048,brass,BRASS)
    for i in range(3):
        with frame(((i-1)*.487,2.257,-.016),rx(1.375)):
            plate(O,.198,ivory,CHINA,True,AZURE if i!=1 else LILY)
    for x in [-.805,.858]:crock((x,2.072,.051),.098,.297,navy)
    for i in [-1,1]:crock((i*.236,2.072,.102),.074,.168,'a04d36')
    part('HutchGlass')
    crock((-.72,1.52,.026),.129,.343,ivory)
    for j in range(4):
        x=-.447+j*.157
        bottle((x,1.52,.081),R(.048,.077),R(.186,.36),pick(jewels))
    for j in range(5):plate((.346,1.52+.025*j,.094),.152,milk,CHINA,j==4)
    crock((.711,1.52,.021),.148,.374,'9e4a31')
    tea((-.32,.981,.046),ivory,.919)
    for x,c,h in [(-.772,green,.237),(.158,'a45337',.274),(.391,teal,.288),(.733,ivory,.192)]:crock((x,.982,.079),.108,h,c)
    for j in range(3):plate((.723,.937+j*.025,.071),.149,ivory,CHINA,False)
    for j in range(5):ball((-.742+j*.104,.938,.286),(.049,.053,.051),pick([wine,'b3442a','d78d37']),MATTE,n=9,v=5)
part('ClockDrawers')
with frame((-1.779,0,-5.87)):
    chest(O,1.267,.972,.556,'925337',2,4)
    for x in [-.313,.313]:
        for j in range(4):
            q=V((x,.157+.198*j,.319))
            picture(q,(.518,.151),bronze,BRASS,.009,.002)
    bottle((-.456,.986,.074),.115,.267,teal)
    stack((.321,.984,.046),2,.83)
    bouquet((.246,1.103,-.056),.05,.126,3)
    box((0,2.171,-.137),(1.414,.064,.327),beam,WOOD,.008)
    for j in [-1,0,1]:copper_pan((j*.421,2.181,.044),.155-j*.025,.052*j)
    for x in [-.479,-.292,.401,.546]:bottle((x,2.203,-.097),.063,R(.16,.26),pick(pots))
    clock((.018,2.557,-.207),.241)
with frame((-4.989,0,-5.64),pi/2):
    for j in range(3):
        y=1.273+j*.436
        box((0,y,.092),(.66,.054,.256),walnut,WOOD,.008)
        for i in range(3):bottle(((i-1)*.194,y+.032,.091),.065,R(.154,.321),pick(jewels))
    turned((-.018,.0,.296),.609,.283,walnut,WOOD,18)
    for j in range(7):ball((.164*cos(j*2.4),.596+R(0,.07),.291+.149*sin(j*2.4)),.071,pick(['dfaa4f','bd7a48']))
# Soft sheaves at the foot of the stairs.
part('StairPottery')
with frame((2.678,0,1.139)):
    crock(O,.301,.708,'9d533c')
    for j in range(19):
        a=R(-.42,.42)
        p=V((.041,.566,.0));q=p+rz(a)@Y*R(.604,1.)
        rod(p,q,.005,honey,LEAF,6)
        for u in range(6):ball(q-Y*u*.022+X*sin(u)*.012,(.011,.034,.012),edge,LEAF,rz(-a),7,4)
    crock((-.341,0,.266),.168,.314,teal)
    crock((.193,0,.389),.127,.239,ivory)
    hit((0,.389,0),(.571,.778,.561))
