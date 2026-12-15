def spool(p,h,c):
    with frame(p):
        tube(Y*h*.5,.051,h,c,LINEN,16)
        for j in range(11):torus(Y*(j+.5)*h/11,.051,.0035,c,LINEN,n=12)
        for y in [0,h]:tube(Y*y,.064,.014,honey,WOOD)
        torus(Y*(h+.007),.044,.009,oak,WOOD,n=18)
        tube(Y*(h+.008),.016,.003,beam)
"""Independent second storey. Frames here are in final deck coordinates.
Upholstery, carved timber and metalwork can be edited separately in Blender.
"""
def cord(a,b,slack,r=.005,stone=None,number=18):
    a=V(a);b=V(b)
    q=[a.lerp(b,j/number)-Y*slack*sin(j*pi/number) for j in range(number+1)]
    pipe(q,r,bronze,BRASS,6)
    if stone:
        for j,v in enumerate(q):
            size=r*(2.32 if j%5 else 3.2)
            ball(v,size,pick(stone),CHINA if j%3==0 else BRASS,n=7,v=4)
    return q

def journal_case(p,w,h,n,c,abundance=1):
    with frame(p):
        shelf(O,w,h,.39,c,n)
        for j in range(n+1):
            box((0,j*h/n,.213),(w+.041,.024,.021),edge,WOOD,.004)
        for s in [-1,1]:
            x=s*(w*.5-.057)
            box((x,.52*h,.21),(.035,h*.952,.028),honey,WOOD,.008)
            for y in [.21,h-.167]:box((x,y,.209),(.105,.036,.059),brass,BRASS,.005)
        for layer in range(n):
            y=layer*h/n+.032
            left=-w*.5+.126
            if layer%4==1:
                stack((left+.17,y,.03),3,.81)
                left+=.346
            if layer%3==0 and w>1.:
                bottle((left+.07,y,.012),.082,.281,pick(jewels))
                left+=.21
            while left<w*.5-.179:
                width=R(.038,.081)
                height=R(.24,.364)*min(1.,(h/n)/.454)
                col=pick(books)
                if left+width>w*.5-.179:break
                book((left+width/2,y,R(-.023,.039)),width,height,.224,col,R(-.11,.07) if left>w*.32 else R(-.009,.011))
                left+=width+.007

jewels=['458488','4d5b79','4a835f','8873a1','a86745','8a3745']
pearls=[gold,champagne,'4b886b','86557b','6886a1','da8c62','47395b']
def bottle(p,r,h,color):
    with frame(p):
        lathe(O,[(a*r,b*h) for a,b in [(.71,0),(.95,.093),(1.,.44),(.91,.59),(.389,.754),(.334,.876),(.444,.901),(.426,.956),(.29,.954)]],color,CHINA,13,smooth=True)
        tube(Y*(h*.967),r*.298,h*.157,walnut,WOOD,n=10)
        torus(Y*(h*.893),r*.43,.004,gold,BRASS,n=13)
        panel((0,.37*h,r*1.01),(r*1.114,h*.27),white,LABEL)
def peacock(p,s,a):
    with frame(p,rz(a)):
        pts=[(.052*t*t,s*t,.022*sin(t*5)) for t in [j/16 for j in range(17)]]
        pipe(pts,.005,gold,BRASS,6)
        for j in range(26):
            t=.24+.708*j/26;v=V((.052*t*t,s*t,.022*sin(t*5)))
            for sign in [-1,1]:
                end=v+V((sign*s*(.022+.084*t*t),s*.109,.005))
                rod(v,end,.004,pick(['447064','547756','877a48']),LEAF,5,.001)
        for j,(k,sz) in enumerate([('426354',.122),('b79043',.091),('32989a',.066),(navy,.044)]):
            ball((.052,s*.979,j*.009),(s*sz*.781,s*sz*1.251,.012),k,CHINA,n=15,v=9)
def pendant(p,r):
    with frame(p):
        torus(O,r,.009,brass,BRASS,rx(pi/2),n=26)
        for j in range(6):
            d=rz(tau*j/6)
            rod(d@X*r*.424,d@X*r,.005,edge,BRASS,5)
            ball(d@X*r*.611,.018,pick(pearls),CHINA,n=8,v=5)
        ball(O,(r*.268,r*.474,.026),pick(jewels),CHINA,n=11,v=6)
        ball((0,-r*1.32,0),(.022,.037,.022),gold,BRASS,n=9,v=5)

def cushions(p,width,high,color,piped=True):
    with frame(p,rx(.34)@rz(R(-.124,.124))):
        # Piped cotton cushions with pinched corners, sunken buttons and
        # small diagonal wrinkles around the seam.
        def cloth(u,v):
            a=u*tau
            t=(v-.5)*pi
            x=.5*width*power(cos(a)*cos(t),.602)
            y=.5*high*power(sin(t),.584)
            z=.153*power(sin(a)*cos(t),.583)
            indent=.038*math.exp(-(x*x+y*y)*71)
            z=z*(1.-indent/.145)+.007*sin(29*a+3.*sin(t*6))*cos(t)**2
            return x,y,z
        grid(cloth,46,22,white if isinstance(color,int) else color,color if isinstance(color,int) else VELVET,flip=True)
        if piped:
            pipe([(.5*width*power(cos(j*tau/36),.606),.5*high*power(sin(j*tau/36),.59),0) for j in range(37)],.006,edge,LINEN,6)
            ball(Z*.121,(.019,.019,.009),brass,BRASS,n=9,v=5)

def mattress(w,d,pink=False):
    # Origin at the centre of the headboard. Leave the foot of the bed
    # walkable on both sides, with rounded turned finials at the corners.
    hit((0,.431,d*.5),(w+.134,.868,d+.098))
    box((0,.356,d*.5),(w,.189,d),walnut,WOOD,.032)
    for s in [-1,1]:
        for end in [.062,d-.071]:
            q=V((s*(w*.51),0,end))
            turned(q,.552,.08,cherry)
            for y in [.102,.489,.531]:torus(q+Y*y,.068,.008,brass,BRASS,n=16)
            h=1.398 if end<.2 else .805
            rod(q+Y*.522,q+Y*h,.036,gold,BRASS)
            ball(q+Y*h,(.081,.093,.081),gold,BRASS,n=16,v=10)
            torus(q+Y*(h-.095),.071,.009,bronze,BRASS)
        box((s*w*.5,.32,d*.5),(.044,.156,d-.131),honey,WOOD,.013)
    ball((0,.526,d*.504),(w*.502,.154,d*.48),ivory,LINEN,n=36,v=18,e=.341)
    # Gentle sag between ribs and a gathered broad selvedge at the foot.
    def quilt(u,v):
        x=(u-.5)*(w+.86);z=.259+v*(d+.211)
        a=max(0,(abs(x)-w*.495)/.43);b=max(0,(z-d*.987)/.484)
        x=min(w*.51,max(-w*.51,x)) + math.copysign((.052+.03*sin(v*42+sin(9*u)))*a**.44,x)
        z=min(d,z)+(.051+.036*sin(u*41))*b**.41
        t=sin(u*22+1.413*sin(7*v)+v*8.)
        wave=.033*t+.022*sin(u*48+v*49+.72*t)+.012*sin(71*u-12*v)
        y=.794-.49*max(a,b)**1.12 + wave-.035*(u-.5)**2
        y+=.061*math.exp(-((v-.127)*12)**2)+.019*sin((u+v)*39)
        return x,y,z
    bedding=len(G.tri)
    grid(quilt,70,61,white,QUILT if pink else ROSE,flip=True)
    for j in [.013,.037,.947,.984,.996]:
        pipe([V(quilt(i/77,j))+Z*(.012 if j>.9 else 0)+Y*.007 for i in range(78)],.008,edge if pink else walnut,LINEN,6)
    for j in range(41):
        p=V(quilt(.095+j*.0204,1))
        rod(p,p-Y*R(.033,.083),.005,ivory,LINEN,5)
    mark(bedding,"MoveQuilt"+str(int(pink)))
    for s in [-1.,1.]:
        bedding=len(G.tri)
        cushions((s*w*.218,.943,.322),w*.49,.43,ivory)
        cushions((s*w*.237,.954,.563),w*.377,.339,PILLOW if (s<0)!=pink else ROSE)
        mark(bedding,"MoveHeadrest"+str(2*int(pink)+int(s>0)))
# The gallery. Recesses, rafters, painted weaving, framed sketch, a window
# seat and a low table. The circulation line runs to the open terrace.
part('Gallery')
with frame((0,H,0)):
    for y in [-2.12,.62,3.578]:
        with frame((-1.049,0,y)):
            for side in [-1,1]:
                end=side*.863
                span((end,2.36,0),(.019*side,3.171,0),.117,.174,walnut,WOOD,.013)
                for k in [.22,.6]:
                    ball((end*(1.-k),2.36+.807*k,.098),.021,brass,BRASS,n=8,v=4)
    with frame((-1.18,1.963,-2.751)):
        for i in [-1,1]:
            span((i*.822,.45,0),(0,1.229,0),.125,.13,walnut,WOOD,.011)
    with frame((-3.031,0,1.251),pi):
        panel((-.539,1.766,.187),(.988,1.209),white,KILIM)
        picture((-.539,1.766,.197),(.997,1.219),walnut,WOOD,.05)
    with frame((-2.955,0,-.16),pi/2):
        chest((0,0,.197),1.42,.753,.371,cherry,2,2)
        stack((-.389,.766,.149),4,.838)
        bouquet((.386,.765,.189),.105,.181)
    with frame((-.166,0,.169),-pi/2):
        panel((0,1.759,.018),(.735,1.511),white,KILIM)
        rod((-.436,2.549,.02),(.436,2.549,.02),.021,gold,BRASS)
        for i in range(15):
            x=(i-7)*.049
            rod((x,1.011,.021),(x,.906+R(-.024,.012),.023),.008,wool,LINEN,6)
    with frame((-.176,0,-3.258),-pi/2):
        chest((0,0,.15),.81,.633,.319,green,1,2)
        lamp((.128,.659,.124))
        stack((-.21,.659,.154),2,.62)
        for j in range(2):
            q=V((-.152+j*.173,1.628+j*.597,.018))
            panel(q,(.514,.391),white,PASTORAL)
            picture(q+Z*.01,(.547,.421),walnut,WOOD,.045)
    with frame((-1.901,0,3.715),pi/2):
        chest((0,0,.149),.702,.786,.266,green,1,3)
        bouquet((.019,.801,.158),.119,.243)
    for z in [-1.966,.965,3.391]:
        with frame((-.22,2.155,z),-pi/2):sconce(O)
    # Short individually woven mats reveal the parquet between thresholds.
    for i in range(3):
        rug((-1.091,.011,-2.731+2.571*i),1.237,2.514)
    with frame((-1.07,2.897,-2.529)):
        for s in [-1,1]:
            pipe([(s*1.021*cos(q*pi/32),-.441+.583*sin(q*pi/32),.0) for q in range(17)],.062,walnut,WOOD,9)
            pipe([(s*1.016*cos(q*pi/32),-.48+.582*sin(q*pi/32),.024) for q in range(17)],.012,edge,BRASS,7)
# The moon chamber faces across the foot of the bed toward the main fanlight.
part('MoonRoom')
with frame((0,H,0)):
    rug((2.499,.011,-2.241),4.18,4.341)
    rug((2.303,.022,-2.689),2.731,2.731,True)
    with frame((2.241,.011,-4.327)):
        mattress(1.96,2.165)
    # A recessed deep-green lintel between two narrow bookcases. Stand the
    # books and potion bottles away from the fanlight above the desk.
    part('MoonCabinet')
    with frame((2.24,0,-4.494)):
        box((0,1.528,0),(2.988,3.085,.072),'284a40',PLASTER,.018)
        picture((0,1.672,.048),(2.806,2.768),honey,WOOD,.052,.007)
        picture((0,1.672,.071),(2.718,2.698),edge,BRASS,.011,.002)
        for side in [-1.,1.]:
            x=side*1.735
            with frame((x,1.512,.083)):
                # Overhead storage, above the reading lamps.
                shelf((0.,.023,.0),.627,1.517,.329,walnut,3)
                for j in range(3):
                    for i in range(3):
                        if j==1:book((-.174+i*.095,.568,.026),.085,.311+.031*i,.197,pick(books))
                        else:bottle((-.161+i*.155,.057+.50*j,.015),.061,R(.162,.349),pick(jewels))
            for j in range(4):
                x=side*(1.146+.128*cos(j))
                q=V((x,1.58+j*.217,.132))
                star(q,R(.037,.063),gold)
    part('MoonHead')
    with frame((2.241,0,-4.424)):
        def relief(u,v):
            x=(u-.5)*2.112
            peak=.569*sqrt(max(.0,1-(2*u-1)**2))
            y=.482+(.674+peak)*v
            a=sin(9*pi*u+7*pi*v);b=sin(9*pi*u-7*pi*v)
            roll=.042*abs(a*b)**.49
            return x,y,.035+roll+.012*sin(18*u)
        grid(relief,81,46,'bb8d59',VELVET)
        for r,t in [(1.112,.033),(1.049,.021),(.932,.012)]:
            arch((0,1.151,.095),r,t,gold,BRASS,.545)
        for j in range(21):
            a=(j+.5)*pi/21.
            with frame((.981*cos(a),1.151+.546*sin(a),.101),rz(a-pi/2)):
                ring=loop(O,.041,count=11,aspect=1.32)
                pipe(ring,.006,champagne,BRASS,6)
                ball((0,0,.016),.015,gold,BRASS,n=6,v=4)
        for i in range(8):
            for j in range(4):
                u=.106+i*.107+.045*(j%2);v=.509+j*.137
                q=V(relief(u,v))
                ball(q+Z*.019,.021,brass,BRASS,n=8,v=4)
        for side in [-1,1]:
            pts=[]
            for j in range(51):
                t=j/50
                a=t*3.41*pi
                pts.append((side*(.298+.371*(1-t)*cos(a)),1.368+.161*(1-t)*sin(a),.129))
            pipe(pts,.014,gold,BRASS)
            for i in range(6):
                x=.11+.168*i;y=1.671-.41*x*x
                with frame((side*x,y,.119),rz(-.63*side)):
                    ball(O,(.024,.067,.014),champagne,BRASS,n=9,v=5)
        pendant((0,1.716,.134),.147)
        ball((0,1.711,.174),(.079,.091,.036),'419384',CHINA,n=18,v=9)
        # Star chart with a receipt held by a wax seal.
        tube((0,2.198,.044),.42,.04,white,CHART,64,rx(pi/2))
        torus((0,2.198,.068),.363,.006,brass,BRASS,rx(pi/2),n=46)
        torus((0,2.198,.076),.423,.019,bronze,BRASS,rx(pi/2),n=42)
        with frame((.111,2.216,.096),rz(-.184)):
            first=len(G.tri)
            panel(O,(.351,.304),white,NOTES)
            quad([(-.176,.101,.006),(.176,.101,.006),(.001,-.071,.008),(-.088,.014,.009)],ivory,LINEN)
            pipe([(-.171,.101,.012),(0,-.071,.013),(.174,.101,.012)],.003,'ae7761',LINEN)
            ball((.046,-.029,.017),(.041,.041,.012),wine,CHINA)
            star((.046,-.029,.028),.023,gold)
            mark(first,"MoveLetter")
            ball((.019,.141,.01),(.026,.026,.017),gold,BRASS)
        for j in range(53):
            q=V((R(-1.24,1.242),R(1.377,2.824),.003))
            if (q-Y*2.19).length<.47:continue
            star(q,R(.01,.043))
    part('Canopy')
    with frame((2.241,3.072,-4.231)):
        # Cascading double swags, corner ropes, knotted tassels.
        for side in [-1.,1.]:
            for layer in range(2):
                def swag(u,v):
                    x=side*(u*1.374-.017)
                    a=sin(pi*u)
                    y=-.044-.493*a-.063*layer-v*(.336+.116*a)
                    z=.014+layer*.061+.064*sin(u*36.)+.286*v*a+.015*sin(v*18.)
                    return x,y,z
                grid(swag,53,15,'772b3c' if not layer else 'a14b53',VELVET,flip=side>0)
                pipe([V(swag(j/40,1.))+Z*.008 for j in range(41)],.012,edge,BRASS,6)
            def drape_side(u,v):
                return side*(1.126+.315*u+.066*sin(pi*v)), -v*2.421,.066*sin(u*17+1.9*v)+.155*v+.146*v*v
            grid(drape_side,28,26,'6f2939',VELVET,flip=side>0)
            pipe([V(drape_side(.02,j/24))+Z*.015 for j in range(25)],.012,brass,BRASS)
            cord((side*.012,-.109,.224),(side*1.336,-.052,.211),.713,.005,pearls,38)
            q=V((side*1.244,-1.492,.293))
            rod(q-X*.143,q+X*.149,.019,edge,BRASS)
            cord(q,(side*1.187,-1.883,.43),.018,.009)
            lathe((side*1.187,-1.883,.43),[(.051,-.172),(.033,-.017),(.027,.043)],gold,LINEN,13)
        for x in [-1.336,0.,1.336]:
            tube((x,-.098,.221),.12,.058,bronze,BRASS,19,rx(pi/2))
            torus((x,-.098,.256),.093,.012,champagne,BRASS,rx(pi/2))
            ball((x,-.098,.266),(.068,.068,.031),wine,CHINA)
    # Twin cabinets with stained lamps, hand-bound books and sleeping draughts.
    part('Nightstands')
    for side in [-1,1]:
        x=2.241+side*1.506
        with frame((x,0,-3.837)):
            chest(O,.729,.693,.638,cherry,1,2)
            lamp((-.061*side,.691,-.083))
            stack((side*.147,.711,.165),2,.648)
            for j in range(2):bottle((side*.244,.706,.096-.13*j),.051,.149+j*.059,pick(jewels))
            stack((side*.052,.011,.607),4,.84)
    pin('bedlamp',(3.731,1.19,-3.893))
    pin('other_lamp',(.757,1.19,-3.893))
    # Multiple hanging lengths break the symmetry. Connect each strand.
    part('MoonTreasury')
    for i in range(15):
        x=.398+(i%3)*.317 if i<7 else 3.232+.251*(i%5)
        t=V((x,3.143,-3.876+R(-.14,.726)))
        q=t-Y*R(.442,1.624)
        cord(t,q,.037,.006,pearls,9+i%5)
        if i%2:pendant(q-Y*.091,R(.067,.174))
        else:ball(q-Y*.078,(.048,.129,.044),pick(jewels),CHINA,n=9,v=6)
    # A stand for a moonstone pendant in the reader's line of sight.
    with frame((3.823,1.36,-3.533)):
        torus(O,.187,.012,gold,BRASS,rx(pi/2),n=33)
        cord((0.,1.679,.071),(.0,.191,.0),.018,.005,pearls,12)
        pendant(O,.154)
        ball((0,.0,.043),(.105,.138,.066),'307067',CHINA,n=16,v=9)
        ball((.034,.044,.112),.019,ivory,CHINA,n=8,v=6)
    # The little plum-coloured soft toy has individual stripes, inset eyes
    # and a crescent seam, in the same scale as the raised quilt.
    part('MoonPlush')
    with frame((2.411,.97,-2.941),ry(-.309)@rz(-.025)):
        for j in range(5):
            x=(j-2)*.143
            s=1.-.048*(j-1.7)**2
            ball((x,0.,0.),(.147,.16*s,.179*s),['97719f','bc91c0','b181bc','c296bf','ab87b6'][j],VELVET,n=20,v=14,e=.72)
            ball((x,.049,.166*s),(.021,.022,.012),pick([teal,'603e5a',wine]),CHINA,n=9,v=6)
            for side in [-1.,1.]:
                rod((x-.011,.042+side*.014,.181*s),(x+.011,.042-side*.004,.181*s),.0018,wool,LINEN,4)
            ball((x,-.119,.107),(.061,.052,.058),'dec3a1',VELVET,n=8,v=6)
        ball((.365,.004,0.),(.13,.136,.143),'eed4a9',VELVET,n=24,v=12)
        for s in [-1.,1.]:
            ball((.474,.027,.055*s),(.014,.019,.012),dark,n=10,v=6)
            ball((.489,.032,.055*s),.003,ivory,n=6,v=4)
            ball((.38,-.109,.116*s),(.061,.044,.043),'ddbe9a',VELVET,n=9,v=5)
        pipe([(.491,-.033-.009*sin(i*pi/9.),(i-4.5)*.007) for i in range(10)],.002,dark,LINEN,4)
    part('Scholar')
    with frame((4.639,0,-2.196),-pi/2):
        chest(O,1.721,.798,.554,walnut,3,2)
        open_book((-.177,.814,.139),.497)
        for j in range(4):bottle((-.386+.159*j,.824,-.157),.054,R(.131,.215),pick(jewels))
        for j in range(5):peacock((.373,.909,-.119),R(.568,.832),(j-2)*.287)
        vase((.37,.808,-.109),.114,.272,'347574')
        # Inclined armillary with a moving-looking ellipse of brass.
        with frame((-.631,1.139,.003),rz(.309)):
            for j in range(3):torus(O,.235,.009,gold,BRASS,rx(pi*.5)@ry(j*1.16),n=29)
            torus(O,.247,.012,bronze,BRASS,rx(.37))
            rod(-Y*.236,Y*.25,.009,brass,BRASS)
            ball(O,.072,'366a71',CHINA,n=16,v=10)
        turned((-.631,.821,.003),.136,.092,bronze,BRASS)
    with frame((2.631,0,.122),pi):
        journal_case(O,2.192,2.924,6,walnut)
    with frame((4.669,0,-.177),-pi/2):journal_case(O,.848,2.832,6,green)
    with frame((3.766,0,-1.072)):
        turned(O,.586,.131,cherry)
        tube((0,.597,0),.426,.071,green,WOOD,42)
        torus((0,.634,0),.407,.013,gold,BRASS,n=38)
        hit((0,.32,0),(.729,.64,.729))
        part('ScholarSewingChest')
        with frame((.0,.64,.0),ry(-.694)):
            for z in [-.133,.133]:box((0,.074,z),(.523,.148,.019),walnut,WOOD,.004)
            for x in [-.25,.0,.25]:box((x,.074,.0),(.016,.149,.249),cherry,WOOD,.003)
            for y in [.017,.137]:box((.0,y,.144),(.53,.01,.016),gold,BRASS)
            box((.0,.148,-.143),(.509,.275,.017),walnut,WOOD,.008,rx(-.138))
            with frame((0,.298,-.138),rx(-.148)):
                box(O,(.49,.27,.018),cherry,WOOD,.007)
                panel(Z*.011,(.429,.181),white,ROSE)
                picture(Z*.015,(.476,.248),edge,BRASS,.005)
            for i in range(4):spool((-.177+.098*(i%2),.067,-.06+.11*(i//2)),.104,pick([navy,green,wine]))
            ball((.118,.128,0),(.089,.059,.093),wine,VELVET)
            for i in range(5):
                tip=V((R(.064,.18),.242,R(-.06,.055)))
                rod((.105,.14,.0),tip,.0017,pewter,IRON,5)
                ball(tip,.009,pick(pearls),BRASS,n=6,v=4)
            grid(lambda u,v:(.174+(u-.5)*.071+sin(v*9)*.03,.168-max(0,v-.18)*.558,.047+min(v,.47)*.73+.016*sin(16*v)),8,28,wine,VELVET)
        stack((-.451,.014,.131),5,.917)

def button(p,r,c):
    tube(p,r,.006,c,CHINA,18)
    torus(V(p)+Y*.004,r*.85,.002,bronze,BRASS,n=13)
    for x in [-1,1]:tube(V(p)+V((x*r*.297,.004,0)),r*.071,.002,beam,MATTE,6)

part('SophieRoom')
with frame((0,H,0)):
    rug((2.592,.012,2.251),4.299,3.328)
    with frame((2.922,0,.611)):mattress(1.583,1.461,True)
    with frame((2.922,1.066,.616)):
        arch(O,.812,.034,honey,WOOD,.43)
        for s in [-1,1]:rod((s*.812,-.726,0),(s*.812,0,0),.032,honey,WOOD)
        for j in range(3):
            q=V(((j-1)*.472,.949,.006))
            picture(q,(.416,.583),walnut,WOOD,.049,.009)
            panel(q,(.412,.575),white,NOTES if j==1 else PASTORAL)
    with frame((.406,0,3.682),pi/2):journal_case(O,1.044,2.741,6,green)
    with frame((4.618,0,1.09),-pi/2):
        chest(O,.817,.711,.51,green,1,3)
        lamp((.088,.714,-.088))
        stack((-.211,.728,.097),2,.51)
    # Oak window workbench and shallow open drawer.
    part('Millinery')
    with frame((2.904,0,3.829),pi):
        chest(O,2.649,.804,.769,walnut,4,2)
        box((0,.815,0),(2.781,.058,.901),oak,WOOD,.012)
        panel((0,.848,.032),(2.136,.741),white,TOWEL,rx(-pi/2))
        for j in range(4):spool((.682+.136*(j%2),.858,-.073+.145*int(j/2)),[.174,.134,.161,.192][j],[navy,wine,'75a39b','6d422e'][j])
        with frame((.564,.852,.186),.256):
            panel(O,(.363,.236),white,NOTES,rx(-pi/2))
            for j in range(8):
                button(((j%4-1.5)*.061,.007,(j//4-.5)*.074),R(.02,.027),pick([walnut,oak,bronze,'497579']))
        # Segmented velvet pincushion, pins, needle and a loose thread.
        with frame((-.623,.858,.089)):
            ball((0,.059,0),(.12,.082,.12),wine,VELVET,n=24,v=14)
            for j in range(10):
                with frame(m=ry(j*tau/10)):
                    pipe([(.118*cos(i*pi/20),.056+.083*sin(i*pi/20),0) for i in range(11)],.0026,darkred,LINEN,5)
                    end=V((R(.04,.132),R(.17,.24),.0))
                    rod((.026,.062,.007),end,.0018,pewter,IRON,4)
                    ball(end,.009,pick(pearls),CHINA,n=8,v=4)
            tube(Y*.015,.123,.027,bronze,BRASS,n=23)
        for j in [-1,1]:
            first=len(G.tri)
            torus((-.884+j*.043,.863,.169),.041,.008,gold,BRASS,n=18)
            rod((-.884+j*.043,.863,.129),(-.884-j*.028,.863,-.08),.009,pewter,IRON,6,.002)
            if j<0:mark(first,"MoveScissorsB")
        ball((-.882,.871,.051),.013,gold,BRASS)
        mark(first,"MoveScissors")
        with frame((-1.117,.849,-.101)):
            box(Y*.108,(.297,.217,.291),green,WOOD,.016)
            picture((0,.109,.151),(.249,.15),edge,BRASS,.011,.002)
            for j in range(3):torus((0,.224+j*.012,0),.106,.01,pick(pearls),BRASS,n=20)
        bouquet((1.111,.849,-.121),.103,.235)
        for i in [-1,0,1]:button((-.417+.06*i,.859,.267),R(.017,.024),pick(pearls))
        part('SewHat')
        with frame((.012,.857,.036),.162):
            # Dished brim, raised braid and a pinched grosgrain bow.
            def brim(u,v):
                a=tau*u;r=.107+.252*v
                return cos(a)*r,.014+.019*v*v+.009*v*cos(3*a),sin(a)*r*.931
            grid(brim,76,11,'d29a53',12,flip=False)
            for j in range(22):
                pipe([brim(i/49,(j+.5)/22) for i in range(50)],.0042,'c38d47' if j%2 else 'dfaa61',12,5)
            lathe(O,[(.193,.014),(.196,.043),(.173,.178),(.163,.212),(.133,.229),(.004,.232)],'d8a15a',STRAW,52,smooth=True)
            for j in range(23):
                h=.02+j*.00848
                torus(Y*h,.2-max(0.,h-.036)*.169,.0044,'bd8640',STRAW,36)
            for j in range(16):torus(Y*(.236-.01*(j/16.)**2),.009+j*.009,.005,'d6a35a',STRAW,33)
            lathe(O,[(.207,.031),(.201,.055),(.19,.126)],'771d34',VELVET,46,caps=False)
            for s in [-1,1]:
                def bow(u,v):
                    w=sin(pi*u)
                    return s*(.121*w+.019),.083+(v-.5)*(.048+.071*w),.19+.049*cos(pi*u)+.019*v
                grid(bow,13,9,'851e3b',VELVET)
                grid(lambda u,v:((.036+.041*u+.113*v)*s,.087-.083*v+.009*u,.224+.051*v),5,7,'731531',VELVET)
            ball((0,.079,.214),(.036,.038,.027),wine,VELVET)
            flower((-.034,.099,.242),.056,'8cb2da')
            pin('ribbon',(.06,.122,.246))
            part('MoveFlower',(.06,.122,.246))
            flower((.06,.122,.246),.063,'588acc',False,7)
            ball((.10,.159,.241),(.057,.013,.023),'7b9656',LEAF,rz(.584),10,5)
        part('SewThread')
        pin('needle',(-.566,1.021,.128))
        pin('spare_flower',(-.424,.881,.116))
        first=len(G.tri)
        pipe([(-.616,.997,.09),(-.601,1.061,.102),(-.566,1.021,.128)],.0016,milk,LINEN,5)
        rod((-.125,.958,.29),(.024,.964,.261),.0019,pewter,IRON)
        mark(first,"Replace")
    with frame((4.97,1.,2.46),-pi/2):bouquet((0,0,0),.116,.192)

# Enamel bathroom, separate wet and dry ends. Steam and the tap follow
# one running state. The high shelf hangs outside the aisles.
part('BathRoom')
with frame((0,H,0)):
    with frame((-3.825,0,3.264),-pi/2):
        hit((0,.387,0),(1.943,.774,.977))
        for x in [-.704,.704]:
            for z in [-.322,.322]:
                turned((x,0,z),.206,.062,brass,BRASS)
                ball((x,.063,z),(.083,.059,.074),bronze,BRASS,n=10,v=6)
        # Deep two-tone porcelain basin with a separate rolled edge.
        lathe(O,[(.633,.156),(.744,.191),(.873,.336),(.983,.657),(1.012,.712),(.998,.75),(.941,.757),(.924,.653),(.822,.429),(.621,.291),(.009,.279)],'f5ecdb',CHINA,66,scale=(1,1,.539),smooth=True)
        torus(Y*.749,.991,.041,ivory,CHINA,n=56,ratio=.549)
        torus(Y*.678,.979,.012,'638994',CHINA,n=56,ratio=.538)
        first=len(G.tri)
        lathe((0,.619,0),[(.916,-.014),(.916,0)],'83b8b3',WATER,64,scale=(1,1,.54))
        mark(first,"Replace")
        # Tap and mixer: two proper hand wheels on a common pipe.
        for j in [-1,1]:
            x=.807;z=j*.195
            rod((x,.091,z),(x,.948,z),.026,brass,BRASS)
            for y in [.129,.709,.887]:torus((x,y,z),.044,.011,bronze,BRASS,n=14)
            tube((x,.974,z),.046,.066,bronze,BRASS,n=16)
            first=len(G.tri)
            for a in [0,pi/2.]:
                v=ry(a)@X*.081
                rod(V((x,1.029,z))-v,V((x,1.029,z))+v,.013,gold,BRASS)
                for s in [-1,1]:ball(V((x,1.029,z))+v*s,.023,gold,BRASS,n=8,v=5)
            mark(first,"MoveMixer"+str(int(j>0)))
        rod((.807,.911,-.197),(.807,.911,.197),.024,brass,BRASS)
        pipe([(.807,.911,0),(.758,.933,.0),(.677,.933,0),(.601,.889,0),(.587,.84,0)],.019,gold,BRASS)
        part('BathRose')
        pipe([(-.783,.106,.466),(-.783,2.133,.466),(-.742,2.221,.463),(-.676,2.265,.392),(-.633,2.279,.264),(-.632,2.284,.082),(-.632,2.241,.017)],.027,brass,BRASS)
        lathe((-.632,2.088,.017),[(.173,0),(.161,.049),(.054,.113),(.034,.163)],brass,BRASS,28)
        tube((-.632,2.088,.017),.158,.016,bronze,BRASS,28)
        for i in range(20):
            a=i*2.391;d=.028*sqrt(i)
            tube((-.632+d*cos(a),2.078,.017+d*sin(a)),.006,.006,dark,IRON,6)
        pin('shower',(-.632,2.078,.017));pin('faucet',(.812,1.022,.063))
        torus((-.783,1.111,.449),.111,.013,gold,BRASS,rx(pi/2))
        part('BathLinen')
        def cloth(u,v):
            return -.104+.423*u,.786+.016*cos(u*24)-max(0,v-.201)*.69,-.379-min(.203,v)+.019*sin(23*u)
        first=len(G.tri)
        grid(cloth,33,30,white,BATH_TOWEL)
        mark(first,"MoveTowel")
        # Floating petals and a soap dish at the dry end of the rim.
        for k in range(9):
            a=k*2.37
            q=V((.154+.273*cos(a),.622,.248*sin(a)))
            first=len(G.tri)
            ball(q,(.029,.004,.014),pick(['f5ba9d','edce9f','db8182']),LEAF,ry(a),8,5)
            mark(first,"MovePetal"+str(k))
        box((.48,.774,.03),(.178,.038,.938),oak,WOOD,.007)
        plate((.481,.79,-.275),.074,ivory,CHINA,False)
        ball((.481,.814,-.275),(.044,.016,.069),'edaba0',CHINA,n=11,v=7,e=.65)
        bottle((.475,.797,.257),.063,.177,'609a86')
    rug((-2.693,.016,2.595),.936,1.938)
    part('EnamelVanity')
    with frame((-3.88,0,1.534)):
        chest(O,2.029,.674,.481,green,4,2)
        lathe((0,.687,.043),[(.174,.0),(.211,.043),(.298,.218),(.301,.23),(.269,.236),(.187,.094),(.001,.078)],ivory,CHINA,35)
        torus((0,.919,.043),.291,.011,gold,BRASS,n=32)
        pipe([(0,.709,-.176),(0,1.057,-.176),(0,1.083,-.088),(0,1.029,-.03)],.021,gold,BRASS)
        for x in [-.723,-.512,.48,.696]:bottle((x,.688,-.018),R(.048,.087),R(.17,.281),pick(jewels))
        for s in [-1,1]:
            with frame((.768*s,1.128,-.092)):
                for j in [0,.462,.924]:
                    box((0,j,.035),(.378,.038,.193),green,WOOD,.006)
                    for t in [-1,1]:bottle((t*.081,j+.019,.039),.049,R(.131,.246),pick(jewels))
                for k in [-1.,1.]:box((k*.192,.658,.051),(.037,1.351,.207),green,WOOD,.007)
                panel((0,1.179,.171),(.34,.323),white,INLAY)
        box((0,1.834,-.215),(1.062,1.178,.081),'a0c9bf',25,.021)
        picture((0,1.834,-.156),(1.09,1.21),green,WOOD,.062,.008)
        picture((0,1.834,-.119),(1.03,1.15),gold,BRASS,.014,.003)
        arch((0,2.401,-.156),.541,.037,green,WOOD,.316)
        part('MoveSketch',(0,1.834,-.121))
        for j in range(6):
            rot=rz(j*pi/3)
            pipe([V((-.059,1.917,-.128))+rot@V((.059*cos(t),.134+.109*sin(t),0)) for t in [tau*i/16 for i in range(17)]],.008,'517579',INK,5)
        pipe([(-.059,1.911,-.129),(-.069,1.765,-.129),(-.032,1.71,-.129),(-.061,1.455,-.129)],.009,'517579',INK,6)
    part('BathLinen')
    with frame((-2.081,0,3.678),-pi*.5):
        shelf((0,0,.163),.874,2.498,.349,teal,5)
        for j in range(5):
            for i in range(3):
                if j%2:bottle(((i-1)*.215,.037+.499*j,.151),.079,R(.164,.297),pick(jewels))
                else:ball((0,.119+j*.499+i*.103,.16),(.307,.068,.143),['e1d9af','e39978','84a4ab'][i],LINEN,n=14,v=7,e=.341)
    lantern(-2.867,3.217,2.768,.389)
    # Painted mineral stains beyond the basin and flowing hand towel.
    with frame((-2.078,1.896,1.55),-pi/2):
        rod((-.193,.0,.116),(.196,0,.116),.016,brass,BRASS)
        first=len(G.tri)
        grid(lambda u,v:((u-.5)*.346,-v*.644,.147+.026*sin(u*29+v)),22,17,white,BATH_TOWEL)
        mark(first,"MoveHandTowel")
    with frame((-4.836,.981,2.697),-pi/2):
        for j in range(3):bottle(((j-1)*.244,.033,.022),.084,R(.16,.317),pick(jewels))

# Projecting terrace. The stove cabinet hardware reappears at the shutter
# catches and the riveted brackets carrying the extended fabric awning.
part('Terrace')
with frame((0,H,0)):
    boards(0,-4.43,3.888,4.35,7.151)
    for a,b in [((-4.41,0,4.365),(-4.41,0,7.115)),((-4.41,0,7.115),(3.858,0,7.115)),((3.858,0,7.115),(3.858,0,4.365))]:
        first=len(G.tri)
        a=V(a);b=V(b)
        count=math.ceil((b-a).length/.421)
        for j in range(count+1):
            q=a.lerp(b,j/count)
            tube(q+Y*.527,.023,1.053,black,IRON,8)
            for h in [.14,.93]:tube(q+Y*h,.032,.053,bronze,BRASS,8)
            ball(q+Y*1.074,.041,brass,BRASS,n=8,v=5)
        for y in [.134,.422,.751,1.071]:
            rod(a+Y*y,b+Y*y,.032 if y>1. else .016,walnut if y>1. else black,WOOD if y>1. else IRON)
        if a.z>7. and b.z>7.:mark(first,"Replace")
        hit((a+b)*.5+Y*1.094,(max(.086,abs(a.x-b.x)),2.187,max(.086,abs(a.z-b.z))))
    for x in [-4.33,.184,3.774]:
        turned((x,0,7.014),.599,.063,bronze,BRASS)
        rod((x,.56,7.014),(x,2.653,7.014),.031,black,IRON)
        ball((x,2.679,7.014),.071,brass,BRASS)
        rod((x,2.517,7.014),(x,3.092,4.392),.026,black,IRON)
        rod((x,1.614,7.014),(x,2.698,6.226),.023,bronze,BRASS)
        for y in [1.127,2.137,2.522]:tube((x,y,7.014),.044,.086,brass,BRASS,8)
    part('Awning')
    grid(lambda u,v:(-4.502+8.591*u,3.052-.489*v-.117*sin(pi*v)+.016*cos(tau*18*u),4.19+3.067*v),115,27,ivory,STRIPES,uv=(2.,1.),flip=True)
    for j in range(36):
        grid(lambda u,v:(-4.502+8.591*(j+u)/36,2.59-v*(.111+.114*sin(pi*u)),7.251+.026*sin(pi*u)),9,2,ivory if j%2==0 else wine,LINEN)
    rod((-4.491,2.54,7.171),(4.078,2.54,7.171),.043,walnut,WOOD)
    for i,x in enumerate([-3.13,-.414,2.961]):
        part('TerraceGeraniums'+str(i))
        box((x,.733,6.921),(1.137,.221,.263),cherry,WOOD,.016)
        box((x,.853,6.921),(1.182,.049,.301),oak,WOOD,.008)
        box((x,.877,6.921),(1.113,.021,.254),dark,MATTE)
        for s in [-1,1]:
            rod((x+s*.361,.614,6.802),(x+s*.361,1.062,7.17),.017,bronze,BRASS)
        for j in range(19):
            d=V((x+R(-.517,.517),.878,6.92+R(-.087,.087)))
            top=d+V((R(-.113,.113),R(.065,.354),R(-.144,.146)))
            rod(d,top,.006,green,LEAF,5)
            for s in [-1.,1.]:
                ball(d.lerp(top,.568)+X*s*.037,(.055,.024,.034),pick(leaves),LEAF,rz(.64*s),8,4)
            with frame(top,ry(pi+R(-1.,1.))@rx(R(-1.,.16))):flower(O,R(.032,.061),pick([wine,'c14d43','ffa062',ivory,milk]),False,5)
    part('AwningCord')
    rod((-4.179,2.392,6.572),(-1.689,2.379,6.572),.012,beam,WOOD)
    for j in range(2):
        pivot=V((-3.953+j*1.042,2.381,6.571))
        first=len(G.tri)
        for i in [0,.817]:box(pivot+X*i,(.028,.106,.041),honey,WOOD,.005,rx(.16))
        if j:mark(first,'Fasteners')
        part('MoveWash'+str(j),pivot)
        with frame(pivot):
            grid(lambda u,v:(u*.824+v*.083,-v*(1.094 if j else .721)+.019*cos(u*14)*v,.029*sin(u*18.+v*4.)+.045*v*v),28,21,white if j else ivory,BATH_TOWEL if j else STRIPES)
    part('TerraceFront')
    for x in [-4.731,-1.887,.015,3.945]:
        box((x,1.587,4.495),(.174,3.174,.163),walnut,WOOD,.022)
    for x,w,h,sill in [(2.51,2.32,1.89,.90),(-3.65,1.56,1.76,.97)]:
        picture((x,sill+h*.5,4.465),(w,h),green,WOOD,.105)
        box((x,sill,4.488),(w+.225,.124,.231),oak,WOOD,.012)
        for s in [-1,1]:
            for j in range(3):box((x+s*(w*.5+.102+.092*j),sill+h*.5,4.501),(.088,h,.083),teal,WOOD,.007)
            for y in [sill+.218,sill+h-.239]:
                box((x+s*(w*.5+.193),y,4.547),(.273,.062,.026),black,IRON,.005)
                for k in [-1,1]:ball((x+s*(w*.5+.193)+k*.085,y,4.568),.013,gold,BRASS,n=7,v=5)
    with frame((-.027,2.209,4.506)):sconce(O)
    part('TerraceTea')
    with frame((2.071,.0,5.507)):
        turned(O,.802,.163,honey)
        for j in range(4):
            pt=ry(j*tau/4)@X*.327
            rod(pt+Y*.046,Y*.317,.043,cherry,WOOD)
            ball(pt+Y*.033,(.054,.037,.054),bronze,BRASS,n=9,v=4)
        tube((0,.812,0),.581,.078,walnut,WOOD,48)
        tube((0,.859,0),.536,.011,white,MAT,64)
        hit((0,.416,0),(.97,.833,.97))
        for s in [-1,1]:
            chair((s*.871,.016,.0),-s*pi*.5)
            plate((s*.318,.87,.027),.144,ivory,CHINA,True,LILY if s<0 else AZURE)
            first=len(G.tri)
            cup((s*.318,.881,.027),.85,ivory,wine if s<0 else navy,filled=s<0)
            if s>0:mark(first,'MoveCup')
            else:old_balcony_cup=(first,len(G.tri))
        pin('pot',(.088,.87,-.239))
        part('MovePot',(.088,.87,-.239))
        with frame((.088,.87,-.239),pi):tea(O,ivory,.946)
        part('TerraceTea')
        pin('empty_cup',(.318,.929,.027))
        part('MoveTeaLevel',(.318,.929,.027))
        tube((.318,.929,.027),.069,.004,'712c17',CHINA,28)
        torus((.318,.931,.027),.066,.002,'b96519',CHINA,n=26)
        part('TerraceTea')
        plate((.021,.877,.202),.179,ivory,CHINA,True,LILY)
        for s in [-1,1]:
            first=len(G.tri)
            with frame((s*.082,.889,.214)):
                lathe(O,[(.054,.001),(.072,.072),(.068,.089)],'99532f',24,18)
                for j in range(9):
                    ball(ry(tau*j/9.)@X*.036+Y*.097,(.027,.027,.029),ivory,n=8,v=5)
                ball(Y*.125,.032,wine,CHINA,n=12,v=7)
                star(Y*.164,.009,green,LEAF)
            mark(first,"MoveCake"+str(int(s>0)))
        bouquet((-.252,.866,-.258),.071,.179,4)
        with frame((-.234,.872,.275),ry(-.487)@rx(-pi/2)):
            first=len(G.tri)
            panel(O,(.193,.118),white,PASTORAL)
            mark(first,"MoveCard")
        pin('balcony',(.0,.984,.12))
