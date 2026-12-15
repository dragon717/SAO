"""The breakfast alcove is behind the original set. Seen in the walking
video but outside the 22–25 s source camera frustum."""
part('WindowSeat')
with frame((-4.497,0,-2.803),pi/2):
    hit((0,.53,0),(2.88,1.06,1.096))
    for side in [-1.,1.]:
        for end in [-1.,1.]:
            turned((side*1.226,0,end*.414),.222,.082,walnut)
            ball((side*1.226,.059,end*.414),(.047,.035,.047),bronze,BRASS)
    box((0,.211,.018),(2.753,.215,1.036),beam,WOOD,.042)
    box((0,.234,.546),(2.602,.045,.029),honey,WOOD,.011)
    def stuffed(u,v):
        theta=(v-.5)*pi*.999
        x=1.451*power(cos(u*tau)*cos(theta),.577)
        y=.693+.474*power(sin(theta),.658)
        d=sum(.064*math.exp(-((x-.354*j)**2+(y-.705)**2)*115.) for j in range(-3,4))
        z=-.336+(.223-d)*power(sin(tau*u)*cos(theta),.68)
        return x,y,z
    seatstart=len(G.tri)
    grid(stuffed,92,27,'993d4b',VELVET,flip=True)
    for j in range(-3,4):ball((j*.354,.708,-.163),.022,'5b2530',VELVET,n=11,v=5)
    mark(seatstart,'MoveSetteeBack')
    seatstart=len(G.tri)
    ball((0,.386,.046),(1.284,.132,.486),'963643',VELVET,n=44,v=17,e=.43)
    pipe([(1.298*power(cos(k*tau/64),.43),.410,.049+.494*power(sin(k*tau/64),.43)) for k in range(65)],.009,edge,LINEN,6)
    mark(seatstart,"MoveSetteeSeat")
    for s in [-1,1]:
        with frame((1.305*s,.568,0)):
            ball(O,(.217,.234,.546),wine,VELVET,n=30,v=15,e=.61)
            torus((0,0,.546),.172,.011,gold,BRASS,rx(pi/2),n=28)
            ball(Z*.546,(.177,.177,.023),'5e242c',VELVET)
            for i in range(5):
                m=rz(tau*i/5)
                ball(m@V((0,.091,.569)),(.045,.058,.021),wine,VELVET,m,9,6)
            ball(Z*.581,.027,gold,BRASS)
    for j,x in enumerate([-.923,-.581,.674,.989]):
        softstart=len(G.tri)
        p=V((x,.739,.064+(j in [1,2])*.077))
        angle=(-1)**j*.19
        m=rz(angle)@rx(-.184)
        ball(p,(.231,.236,.112),wool if j in [0,3] else white,VELVET if j in [0,3] else PILLOW,m,36,18,.567)
        with frame(p,m):
            pipe([(.232*power(cos(t*tau/42),.592),.237*power(sin(t*tau/42),.592),.0) for t in range(43)],.0056,edge,LINEN,6)
            if j in [0,3]:ball(Z*.115,.013,brass,BRASS)
        mark(softstart,"MoveSetteePillow"+str(j))
    def blanket(u,v):
        t=v*.853
        return -.142+u*.396,.529+.009*cos(u*34)-max(0.,t-.414)*.87,.154+min(t,.414)+.013*sin(u*34)*v
    first=len(G.tri)
    grid(blanket,36,42,white,TOWEL,flip=True)
    for j in range(24):
        q=V(blanket((j+.5)/24.,1))
        rod(q,q-Y*R(.043,.087),.004,wool,LINEN,6)
    mark(first,"MoveBlanket")
    for q in [(-1.36,.886,-.43),(1.382,.883,-.42)]:bouquet(q,.076,.169)
part('ChartDesk')
with frame((-3.308,0,3.798),pi):
    chest(O,1.376,.86,.692,green,2,2)
    box((0,.94,.0),(1.455,.086,.739),walnut,WOOD,.02,rx(.092))
    pin('helm',(0,1.358,.457))
    for side in [-1,1]:
        clock((side*.484,1.128,.172),.109)
        ball((side*.511,1.032,.253),.036,coals if side<0 else mint,CHINA)
    open_book((-.371,.99,-.126),.411)
    tube((.0,1.14,.372),.087,.37,bronze,BRASS)
    torus((0,1.42,.439),.338,.039,oak,WOOD,rx(pi/2),38)
    torus((0,1.42,.439),.308,.012,gold,BRASS,rx(pi/2),38)
    pin('rim',(0,1.42,.439))
    for j in range(8):
        ax=rz(j*tau/8.)@X
        q=V((0,1.42,.443))
        rod(q,q+ax*.448,.018,brass,BRASS)
        ball(q+ax*.407,(.061,.024,.025),walnut,WOOD,rz(j*tau/8.),12,6)
    tube((0,1.42,.43),.091,.156,bronze,BRASS,16,rx(pi/2))
    for j in [-1.,1.]:
        rod((.51*j,1.01,-.11),(.51*j,1.31,-.11),.017,gold,BRASS)
        ball((.51*j,1.31,-.11),.052,'992d32' if j<0 else teal,CHINA)
# Breakfast. All cutlery, crumbs and tea share the top of the boards.
old_cups=[]
part('Breakfast')
with frame((-1.886,.0,-2.511),-.019):
    rug((0,.011,.0),4.27,4.27,True)
    hit((0,.433,0),(2.44,.874,1.387))
    for s in [-1,1]:
        for t in [-1,1]:
            x=s*1.026;z=t*.537
            turned((x,.0,z),.821,.108,walnut)
            for y in [.107,.174,.641,.733]:torus((x,y,z),.067,.007,bronze,BRASS,n=13)
        box((0,.717,s*.564),(2.089,.157,.076),walnut,WOOD,.016)
        box((s*1.04,.717,0),(.127,.16,1.137),cherry,WOOD,.016)
        box((0,.702,s*.606),(2.09,.012,.015),edge,WOOD,.003)
    chair((1.371,.015,-.034),-pi/2-.075)
    chair((-1.159,.015,-.789),.453)
    chair((.664,.015,-.953),-.131)
    box((0,.804,0),(2.451,.095,1.422),walnut,WOOD,.022)
    box((0,.851,0),(2.494,.041,1.437),honey,WOOD,.014)
    for j in range(6):box((0,.867,(j-2.5)*.229),(2.412,.017,.227),pick([oak,cherry,'864832','925539']),WOOD,.004)
    for j in [-1,1]:
        box((0,.879,.691*j),(2.415,.008,.009),edge,BRASS)
        box((1.211*j,.878,0),(.01,.008,1.394),edge,BRASS)
    def linen(u,v):
        x=(u-.5)*.691
        t=abs(v-.5)*2.41
        drop=max(0.,t-.719)
        y=.891-drop-.0019*sin(31*u)-.0014*cos(47*u)
        z=math.copysign(min(.731,t)+(.009*cos(31.*u)+.005*sin(17.*u))*min(1.,drop*7.),v-.5)
        return x,y,z
    first=len(G.tri)
    grid(linen,42,104,white,TOWEL,flip=True)
    for j in range(43):
        q=V(linen(j/42,1))
        rod(q,q-Y*R(.049,.079)+Z*R(-.008,.02),.0031,wool,LINEN,5)
    mark(first,"MoveRunner")
    # Crisp irregular whites burnished at a different rate on every edge.
    plate((0,.891,.185),.307,paint=IVY)
    def egg(x,z,r,a):
        with frame((x,.905,z),a):
            for factor,k,offset in [(1.05,'ab6937',.001),(1.01,'efc277',.003),(1.,'f9ebd3',.006)]:
                def white_of_egg(u,v):
                    theta=tau*u
                    d=r*v*factor*(.958+.095*cos(theta*3)+.053*sin(6*theta)+.029*cos(13*theta)+.011*sin(23*theta))
                    y=offset+.009*(1-v*v)+.0015*cos(6*theta)*v
                    return (cos(theta)*d,y,.8*sin(theta)*d)
                grid(white_of_egg,36,4,k,CHINA)
            ball((.0,.026,.005),(.055,.035,.052),'eb982c',CHINA,n=23,v=13,e=.81)
            ball((.014,.053,.024),(.009,.002,.004),'ffdc87',CHINA,n=8,v=5)
            for i in range(21):
                theta=i*2.4
                d=R(.056,.091)
                ball((cos(theta)*d,.012,.78*sin(theta)*d),R(.0009,.0024),'715037',MATTE,n=5,v=3)
    egg(-.104,.138,.108,-.282);egg(.104,.129,.105,.145)
    for j in range(3):
        def strip(u,v):
            return (u-.5)*(.342+.024*cos(j*2.4)),.9135+.005*sin(u*18.+j)+.005*cos(7*v)+.012*(j==1),.241+.047*j+.043*v+.011*cos(15*u+j*.473)+.006*sin(27*u)
        grid(strip,34,6,'9d4636')
        for i,c in [(0.,'6f241e'),(.195,'edb385'),(.64,'cf8053'),(.94,'65261c')]:
            pipe([V(strip(jj/27,i+.056*sin(jj*.62)))+Y*.003 for jj in range(28)],.0037,c,MATTE,5)
    for i in range(3):
        q=V((-.169+.049*i,.931,.057-.023*i))
        ball(q,.024,'ba3624',CHINA,n=12,v=7)
        for j in range(4):ball(q+Y*.023+ry(tau*j/4)@X*.007,(.012,.002,.004),green,LEAF,ry(j*tau/4),6,4)
    for j in range(5):
        t=V((.018+j*.035,.917,.036-.014*cos(j*.7)))
        ball(t,(.029,.006,.011),pick(leaves),LEAF,ry(.91*(-1)**j),8,5)
    for side in [-1,1]:
        with frame((side*.749,.877,.321),.032*side):
            plate(O,.142,ivory,CHINA,True,AZURE if side>0 else LILY)
            cup_start=len(G.tri)
            cup((0,.013,.0),.894,ivory,navy if side>0 else wine)
            old_cups.append((cup_start,len(G.tri)))
            pin('tea'+str(side),(0,.092,0))
            rod((.057,.037,.091),(.193,.055,.03),.004,pewter,IRON,7)
            ball((.058,.034,.091),(.036,.006,.015),pewter,IRON,ry(.31),9,5)
        with frame((side*.415,.88,.251),.047*side):
            ball((0,.014,.058),(.017,.012,.093),walnut,WOOD,n=11,v=6,e=.66)
            for v in [.022,.101]:tube((0,.026,v),.003,.003,gold,BRASS,6)
            if side<0:
                box((0,.016,-.069),(.037,.008,.074),pewter,IRON,.003)
                for j in range(4):rod(((j-1.5)*.011,.016,-.10),((j-1.5)*.011,.029,-.175),.0035,pewter,IRON,6,.0017)
            else:
                box((0,.017,-.091),(.031,.01,.142),pewter,IRON,.004)
                ball((0,.017,-.162),(.016,.005,.022),pewter,IRON)
    for j in [-1,1]:
        turned((j*.073,.888,-.127),.104,.039,ivory if j==1 else dark,CHINA)
        ball((j*.073,.991,-.127),(.041,.021,.041),bronze,BRASS,n=12,v=6)
        for i in [-1,0,1]:tube((j*.073+.011*i,1.012,-.127),.002,.002,dark,MATTE,6)
    # Pears are tapered revolved profiles. Apple stems stand clear of the bowl.
    lathe((.817,.879,-.172),[(.11,0),(.191,.028),(.25,.113),(.243,.124),(.212,.106),(.171,.05),(.006,.029)],teal,CHINA,32,smooth=True)
    torus((.817,.999,-.172),.247,.005,edge,BRASS,n=36)
    for i in range(7):
        q=V((.816+cos(i*2.4)*(.153 if i<5 else .068),.997+.109*(i>=5),-.175+(.141 if i<5 else .053)*sin(i*2.4)))
        with frame(q,rz(R(-.281,.30))):
            if i in [2,5]:
                lathe(O,[(.018,-.063),(.067,-.044),(.078,.0),(.064,.045),(.034,.084),(.028,.123),(.012,.127)],'a4b442',CHINA,18,smooth=True)
                top=.127
            else:
                ball(O,(.073,.066,.071),['bf3526','a72925','dfbe54','b4ba58','c44529','c94423','ba2529'][i],CHINA,n=18,v=12,e=.812)
                top=.066
            rod(Y*top,(.008,top+.03,.0),.004,beam)
            ball((.03,top+.018,.0),(.037,.006,.016),leaves[1],LEAF,rz(.32),8,5)
    # A half boule. Split the cut end away from the scored crust, with
    # toasted edges, pores and a buttered slice on the actual board.
    with frame((-.794,.881,-.208),-.055):
        box((0,.023,0),(.711,.042,.396),walnut,WOOD,.015)
        box((0,.044,0),(.672,.007,.356),oak,WOOD,.003)
        first=len(G.tri)
        def loaf(u,v):
            x=-.109+(u-.5)*.372
            a=pi*v
            radius=.127*sqrt(1.-min(.999,max(.0,.30-u)**2*10.9))*(1+.014*sin(19*v))
            gap=min(abs(u-k) for k in [.282,.496,.728,.922])
            return x,.054+radius*(1.14*sin(a)+.047*cos(x*91))* (1-.083*math.exp(-gap*gap*430)),cos(a)*radius
        grid(loaf,46,26,'bd7335',24)
        for u in [.282,.496,.728,.922]:
            grid(lambda s,t:V(loaf(u+(s-.5)*.057,.14+t*.703))+V((0,.002,0)),6,19,'e2ac69',24)
        for x in [-.296,.077]:
            with frame((x,.056,.0),ry(pi/2)):
                q=.22 if x<0 else 1.
                grid(lambda u,v:(q*.124*cos(u*pi)*v,q*.142*sin(u*pi)*v,0),24,6,'e1ac68' if x>0 else 'b37138',24)
        mark(first,'Replace')
        first=len(G.tri)
        with frame((.203,.064,.042),rz(-.072)):
            ball((0,0,0),(.119,.022,.126),'a96135',24,n=21,v=8,e=.54)
            ball(Y*.018,(.11,.009,.112),'eebd7c',24,n=21,v=8,e=.64)
            box((.015,.036,0),(.078,.017,.066),'efbf48',CHINA,.004)
            for i in range(3):ball((-.032+i*.018,.038,.045),.019,darkred,CHINA,n=9,v=6)
        mark(first,"MoveToast")
        for i in range(26):
            ball((R(-.26,.19),.052,R(.136,.248)),(.004,.003,.003),pick([honey,edge,'d8965a']),24,n=5,v=3)
    plate((-1.069,.877,.206),.117,ivory,CHINA,True,AZURE)
    box((-1.068,.923,.206),(.134,.067,.079),'f0bf51',CHINA,.007)
    for i in range(3):box((-1.056+i*.028,.895,.286),(.028,.007,.034),'f0c15a',CHINA,.002)
    with frame((-.454,.881,-.446)):
        lathe(O,[(.053,0),(.068,.027),(.068,.091),(.053,.114),(.044,.12)],'782332',CHINA)
        panel((0,.063,.07),(.073,.055),white,LABEL)
        grid(lambda u,v:((.052+v*.032+.004*sin(34*u))*cos(u*tau),.126-.054*v+.007*cos(28*u)*v,(.052+v*.032+.004*sin(34*u))*sin(u*tau)),40,5,wool,LINEN)
        tube((0,.125,0),.056,.006,ivory,LINEN,28)
        torus((0,.099,0),.068,.004,walnut,LINEN)
    bouquet((-.195,.888,-.461),.059,.168,4)
    # The video shows a high cream jug, with an open lip and a large handle.
    with frame((.253,.892,-.321)):
        lathe(O,[(.077,.001),(.112,.043),(.128,.137),(.103,.203),(.092,.243),(.115,.289),(.111,.301),(.102,.30),(.078,.251),(.081,.154)],ivory,CHINA,34,smooth=True)
        for y,r in [(.064,.119),(.189,.109),(.228,.097),(.29,.114)]:torus(Y*y,r,.004,teal,CHINA,n=32)
        pipe([(.105,.264,0),(.176,.239,0),(.185,.181,0),(.164,.114,0),(.11,.091,0)],.016,ivory,CHINA,9)
        for j in range(8):
            with frame(ry(tau*j/8)@Z*.126+Y*.122,tau*j/8):flower(O,.019,teal,False,5)
        tube(Y*.201,.091,.005,'c6b694',CHINA,32)
    # Wedge of cheese, wooden paddle and little knife on the left.
    with frame((-1.009,.885,.465),ry(-.164)):
        box((0,.018,0),(.369,.033,.235),honey,WOOD,.009)
        box((.164,.022,.0),(.224,.028,.061),oak,WOOD,.012)
        first=len(G.tri)
        tri=[V((-.128,.039,-.079)),V((.121,.039,.019)),V((-.105,.039,.083))]
        for j in range(3):
            q,r=tri[j],tri[(j+1)%3]
            quad([q,r,r+Y*.113,q+Y*.113],'e8b657',24)
        G.face([G.vert(v+Y*.113) for v in reversed(tri)],'f7d68a',24,[(0,0),(1,0),(.5,1)])
        for x,z in [(-.084,-.017),(-.034,.024),(-.062,.042),(.024,.019)]:tube((x,.153,z),.014,.003,'c28b43',24,10)
    
        mark(first,'MoveCheese')
    pin('kettle',(.989,1.083,.162))
    with frame((1.058,.885,.151),.611):
        tea(O,'b1833f',.732)

