"""The working lift is parked beside the editable house at X=10 metres.
Runtime packing separates the car from the shaft and the walking layers."""
def rivet(q,r=.015):
    ball(q,(r,r,r*.68),'d1a372',BRASS,n=7,v=4)
def bracket(q,size=.32):
    with frame(q):
        for s in [-1,1]:
            pts=[(s*size*(1.-math.cos(j*pi/24)), -size*(1.-math.sin(j*pi/24)),0) for j in range(13)]
            pipe(pts,.018,bronze,BRASS)
            torus((s*.084,-.079,0),.057,.011,brass,BRASS,rx(pi/2),n=15)
def filigree(center,r,dark=False):
    with frame(center):
        metal=bronze if dark else gold
        torus(O,r,.009,metal,BRASS,rx(pi/2),24)
        torus(O,r*.76,.005,brass,BRASS,rx(pi/2),20)
        for s in range(8):
            d=rz(s*pi/4)@X
            rod(d*.24*r,d*r*(1.33 if s%2==0 else .826),.011,metal,BRASS,7,.001)
            if s%2==1:rivet(d*r,.011)
        tube(O,r*.36,.035,bronze,BRASS,12,rx(pi/2))
        ball(Z*.023,(.039,.039,.024),'4d9789',CHINA,n=10,v=5)
def guard(w,emblem=True):
    # Pierced railing, curved scrolls and flat safety boards below knee level.
    for h in [.103,.311,.858,.914]:
        box((0,h,0),(w,.034,.06),bronze,BRASS,.005)
    box((0,.209,0),(w,.181,.055),green,WOOD,.008)
    box((0,.967,0),(w+.012,.078,.082),walnut,WOOD,.018)
    for j in range(int(w/.14)+1):
        x=(j/int(w/.14)-.5)*(w-.06)
        for s in [-1.,1.]:rivet((x,.21,s*.031),.011)
    cells=2 if w<1.5 else 4
    for j in range(cells):
        x=(j+.5-cells/2)*w/cells
        for sign in [-1,1]:
            side=sign*(w/cells-.018)*.5
            pipe([(x,.312,0),(x+side,.584,0),(x,.857,0)],.012,black,IRON)
            arch((x+sign*.092,.589,0),.072,.011,bronze,BRASS,1.11)
        if cells==4:rivet((x,.59,.005),.017)
    if emblem:filigree((0,.59,.021),.147)
def car_lamp(p):
    with frame(p):
        turned((0,-.226,0),.124,.092,bronze,BRASS,n=12)
        lathe(O,[(.084,-.12),(.107,-.081),(.106,.085),(.071,.14)],'fbb360',LAMP,12)
        for h in [-.123,.131]:tube(Y*h,.113,.041,'6c4c2c',BRASS,12)
        for h in [-.08,.085]:torus(Y*h,.106,.008,gold,BRASS,n=12)
        for j in range(6):
            d=ry(j*tau/6)@X
            rod(d*.106-Y*.11,d*.106+Y*.11,.009,bronze,BRASS,6)

with frame((10,0,0)):
    part('CarBody',O)
    box((0,-.139,0),(2.246,.134,2.299),green,WOOD,.027)
    for j in range(10):
        x=(j-4.5)*.217
        box((x,-.04,0),(.212,.08,2.168),pick(floorwoods),WOOD,.006)
        for s in [-1,1]:tube((x,.002,s*.961),.012,.007,black,IRON,7)
    # A floor compass echoes the little star on the hall doors.
    for r in [.359,.388]:torus((0,.002,0),r,.005,edge,BRASS,n=52)
    for i in range(16):
        m=ry(tau*i/16)
        tip=.445 if i%4==0 else .301 if i%2==0 else .204
        for s in [-1,1]:
            q=[m@V(t) for t in [(0,.004,0),(.062*s,.004,.135),(0,.004,tip),(.0,.004,.144)]]
            quad(q,edge if s<0 else beam,WOOD)
    for side in [-1,1]:
        with frame((0,0,side*1.115),0 if side==1 else pi):
            guard(2.075)
            box((0,-.061,0),(2.333,.202,.131),black,IRON,.017)
            for j in range(11):rivet(((j-5)*.202,-.046,.073),.023)
            for x in [-1.04,1.04]:
                tube((x,1.116,0),.058,2.24,'433d39',IRON,14)
                for h in [.089,.94,1.081,1.558,2.062,2.146]:
                    tube((x,h,0),.081,.058 if h!=.089 else .165,bronze,BRASS,12)
                    torus((x,h+.017,0),.079,.009,champagne,BRASS,n=12)
                for j in range(6):
                    q=V((x,1.082,0))+ry(tau*j/6.)@Z*.06
                    rod(q,q+Y*.471,.006,copper,BRASS,5)
                car_lamp((x,1.855,0))
                bracket((x,2.206,-.024))
            box((0,2.237,0),(2.347,.155,.156),green,WOOD,.019)
            for h in [2.17,2.298]:box((0,h,0),(2.372,.018,.189),edge,BRASS,.005)
    with frame((-1.047,0,0),pi/2):
        guard(2.078)
        # Inlaid emblem faces the player walking up the ramp.
        filigree((0,.587,.067),.168)
    for s in [-1,1]:
        with frame((s*1.044,0,0),pi/2):
            box((0,2.217,0),(2.316,.144,.141),walnut,WOOD,.013)
            for x in [-.981,.981]:bracket((x,2.162,.012),.337)
            for h in [2.156,2.292]:box((0,h,0),(2.362,.021,.161),bronze,BRASS,.005)
    # Recessed ceiling and carriage-light rosette.
    for j in range(12):box((0,2.291,(j-5.5)*.181),(2.12,.067,.174),pick([beam,walnut,'71432b']),WOOD,.005)
    box((0,2.358,0),(2.288,.085,2.331),black,IRON,.008)
    for r in [.147,.293,.393]:torus((0,2.241,0),r,.016,bronze,BRASS,n=24)
    ball((0,2.236,0),(.152,.064,.152),'ffb959',LAMP,n=20,v=9)
    for j in range(8):
        with frame(m=ry(j*pi/4)):span((0,2.24,.133),(0,2.24,.414),.014,.015,brass,BRASS)
    # Drums are local to the basket and revolve with the length of paid-out line.
    for j,(x,z) in enumerate([(-1.04,-1.10),(-1.04,1.10),(1.04,-1.10),(1.04,1.10)]):
        pivot=V((x,2.404,z))
        part('CarDrum'+str(j),pivot)
        with frame(pivot,pi/2):
            tube(O,.102,.104,walnut,WOOD,22,rx(pi/2))
            for s in [-1,1]:
                tube(Z*s*.061,.145,.015,bronze,BRASS,24,rx(pi/2))
                torus(Z*s*.071,.121,.009,gold,BRASS,rx(pi/2),18)
                for k in range(6):rivet(rz(k*tau/6.)@X*.079+Z*s*.075,.015)
            tube(O,.043,.219,black,IRON,10,rx(pi/2))
    for i,side in enumerate([-1,1]):
        pivot=V((1.033,0,side*1.049))
        part('CarGate'+str(i),pivot)
        with frame(pivot-Z*side*.515,pi/2):
            guard(1.014)
            for s in [-1.,1.]:
                box((s*.492,.529,0),(.035,.945,.065),black,IRON,.006)
                for h in [.098,.334,.852]:tube((s*.489,h,0),.038,.092,bronze,BRASS,9)
            ball((side*.414,1.021,0),.035,brass,BRASS)
    part('CarRamp',O)
    for j in range(7):
        x=(j-3)/7.
        box((x,0,0),(.141,.084,1.701),pick([oak,cherry,honey]),WOOD,.005)
        for s in [-1,1]:tube((x,.044,.739*s),.013,.004,bronze,BRASS,6)
    for s in [-1,1]:box((0,0,s*.829),(1.,.097,.063),bronze,BRASS,.008)
    # A permanent shaft starts under the hatch. Its clearance hides the
    # transition between exterior and interior while still in the same view.
    part('CarShaft',O)
    for j in range(4):
        with frame(m=ry(j*pi*.5)):
            box((0,-1.41,-1.298),(2.718,2.862,.105),'493432',WOOD,.012)
            for k in range(8):
                box(((k-3.5)*.308,-1.436,-1.237),(.30,2.787,.068),pick(['305543','355844','3b6554','365950']),WOOD,.007)
            for y in [-2.829,-2.52,-1.769,-1.01,-.24,-.026]:
                box((0,y,-1.207),(2.576,.064,.072),black,IRON,.006)
                for k in [-1,0,1]:rivet((k*.816,y,-1.159),.019)
            for side in [-1,1]:
                box((side*.847,-1.427,-1.165),(.043,2.808,.063),bronze,BRASS,.009)
                for y in [-2.48,-1.73,-.971,-.20]:tube((side*.847,y,-1.161),.046,.089,brass,BRASS,10)
            box((0,-2.87,-1.467),(3.243,.141,.591),'735245',IRON,.018)
            box((0,-2.946,-1.54),(3.362,.029,.418),bronze,BRASS,.008)
            for i in range(11):
                tube(((i-5)*.294,-2.978,-1.435),.028,.032,brass,BRASS,7)
            for s in [-1,1]:
                for v in [-2.37,-.65]:
                    box((1.016*s,v,-1.175),(.111,.212,.031),'995328',BRASS,.015)
                    box((1.016*s,v,-1.156),(.067,.138,.018),'da7723',LAMP,.006)
