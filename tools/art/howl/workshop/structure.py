# The lower floor is at y=0. Under the back hall the actual lift opens
# onto a flush landing. Its guard and doors are separate moving assemblies.
H=3.45
RIM=5.15
WALL=-4.65
REAR=4.35
LIFT=2.95
FF=3.10
LAND=-2.24
STEPS=18
base=0.
def boards(y,x1,x2,z1,z2,along_x=True):
    if along_x:
        w=x2-x1;d=z2-z1;rot=I
    else:
        w=z2-z1;d=x2-x1;rot=ry(pi/2)
    with frame(((x1+x2)*.5,y,(z1+z2)*.5),rot):
        count=max(1,round(d/.285))
        box((0,-.115,0),(w,.106,d),beam,WOOD)
        for i in range(count):
            z=((i+.5)/count-.5)*d
            x=-w*.5
            while x<w*.5-.002:
                width=min(R(1.38,3.12),w*.5-x)
                if w*.5-x-width<.51:width=w*.5-x
                box((x+width*.5,-.04,z),(width-.003,.08,d/count-.003),pick(floorwoods),WOOD,.005)
                if i%3==0:
                    for dir in [-1,1]:tube((x+.052,-.0003,z+.071*dir),.006,.003,black,IRON,7)
                x+=width
        hit((0,-.104,0),(w,.208,d))


APRON=-6.357
part('Parquet')
boards(0,-RIM,-1.17,APRON,REAR)
boards(0,1.17,RIM,APRON,REAR)
boards(0,-1.17,1.17,APRON,1.76)
boards(0,-1.17,1.17,4.14,REAR)
# The ceiling is open only over the staircase.
for l,r,z1,z2 in [(-RIM,FF,APRON,REAR),(FF,RIM,APRON,LAND),(FF,RIM,1.18,REAR)]:
    box(((l+r)*.5,H-.241,(z1+z2)*.5),(r-l,.097,z2-z1),'bfab86',PLASTER)
for z in [-6.18,-4.36,-2.389,-.54,1.533,3.964]:
    x2=RIM if z<LAND or z>=1.5 else FF
    box(((x2-RIM)/2,H-.36,z),(x2+RIM,.195,.197),beam,WOOD,.015)
for x in [-4.979,-2.784,-.518,2.933]:
    box((x,H-.37,-.969),(.162,.204,10.618),walnut,WOOD,.017)
part('GreatRoom')
wall_at((0,0,APRON),0,10.3,H,[],color='d0bd8c')
wall_at((-RIM,0,-1.0035),pi/2,10.707,H,[(-3.45,2.626,.79,2.03),(2.001,4.026,.836,2.027)])
with frame((-RIM,0,-3.0045),pi/2):window(4.026,.836,2.027,ivory,False,4)
with frame((-RIM,0,2.4465),pi/2):window(2.626,.79,2.03,'b7caba',True,3)
wall_at((RIM,0,-1.0035),-pi/2,10.707,H,[(-3.478,2.412,.992,1.811)])
with frame((RIM,0,-4.481),-pi/2):window(2.412,.992,1.811,ivory,True,3)
wall_at((0,0,REAR),pi,10.3,H,[(-3.52,1.95,.99,1.59),(3.23,2.50,.89,1.99)])
with frame((-3.23,0,REAR),pi):window(2.50,.89,1.99,ivory,False,3)
with frame((3.52,0,REAR),pi):window(1.95,.99,1.59,bars=2)
for x,z in [(-4.931,-.756),(-4.931,-5.43),(2.974,-6.146),(3.022,1.584),(-2.733,-6.158),(-.91,-6.158)]:
    box((x,1.58,z),(.157,3.151,.181),beam,WOOD,.017)
    for y in [.25,2.84]:box((x,y,z),(.197,.105,.237),oak,WOOD,.016)
    hit((x,1.56,z),(.18,3.12,.2))
for x in [-3.3,1.72]:lantern(x,3.075,1.439)
# Collar around the existing lift, including a timber-lined shaft.
part('LiftLobby')
for side in [-1,1]:
    box((side*1.273,1.515,LIFT),(.117,3.06,2.54),green,WOOD,.014)
    hit((side*1.217,1.48,LIFT),(.151,3.,2.53))
    box((side*.999,1.47,1.72),(.41,3.04,.158),walnut,WOOD,.02)
    hit((side*.999,1.47,1.72),(.41,3.04,.158))
    for j in range(6):
        box((side*1.297,1.49,LIFT+(j-2.5)*.404),(.056,3.02,.39),'487362',WOOD)
    for z in [1.704,4.18]:
        box((side*1.224,1.49,z),(.246,3.1,.246),beam,WOOD,.018)
    with frame((side*1.02,2.26,1.61),pi):sconce(O)
    for y in [.12,.83,2.4,3.]:box((side*1.326,y,LIFT),(.11,.084,2.46),honey,WOOD)
box((0,1.516,4.26),(2.48,3.075,.126),walnut,WOOD)
box((0,2.75,1.7),(2.46,.55,.18),beam,WOOD)
hit((0,1.45,4.19),(2.47,3.1,.15))

# One hinged entrance as in the moving door shot at 27.3–28.6 s.
with frame((0,0,1.674)):
    door_frame(1.546,2.439)
    part('MoveEntry',(-.77,0,0))
    for j in range(9):
        x=(j-4)*.168
        color=pick(['225f50','286455','215849','246051'])
        box((x,.628,0),(.172,1.25,.086),color,WOOD,.006)
        if abs(x)>.464:box((x,1.82,0),(.172,1.186,.087),color,WOOD,.006)
        elif abs(x)>.299:box((x,2.246,0),(.172,.339,.087),color,WOOD,.006)
        else:box((x,2.313,0),(.172,.204,.087),color,WOOD,.006)
    # The fanlight is open. The fireplace can be seen through its real panes.
    for face in [-1.,1.]:
        with frame(m=ry(0. if face>0 else pi)):
            picture((0,1.231,.057),(1.418,2.287),green,WOOD,.091,.006)
            for j in [-1,0,1]:rod((j*.221,1.258,.069),(j*.221,1.992,.069),.021,edge,BRASS,8)
            for y in [1.249,1.503,1.728,1.954]:box((0,y,.062),(1.019,.031,.068),honey,WOOD,.008)
            arch((0,1.944,.073),.462,.044,walnut,WOOD,.64)
            arch((0,1.944,.097),.452,.012,brass,BRASS,.635)
            for a in [pi/4,pi/2,3*pi/4]:rod((0,1.939,.074),(.452*cos(a),1.94+.281*sin(a),.074),.012,bronze,BRASS)
            for x in [-.45,.45]:box((x,1.601,.057),(.069,.746,.073),walnut,WOOD,.01)
            for y in [.221,2.147]:
                x=-.666*face
                box((x,y,.093),(.17,.187,.034),bronze,BRASS,.015)
                span((x,y,.104),(x+.34*face,y,.104),.078,.046,brass,BRASS,.01)
                for j in [.013,.135,.273]:ball((x+j*face,y,.129),.016,gold,BRASS,n=8,v=5)
            ring_at=V((0,.831,.131))
            torus(ring_at,.162,.024,gold,BRASS,rx(pi/2),n=29)
            ball(ring_at+Y*.171,(.088,.054,.062),bronze,BRASS)
            tube((.582*face,.987,.107),.101,.083,bronze,BRASS,16,rx(pi/2))
            ball((.582*face,.987,.197),.078,gold,BRASS)
            box((0,.126,.095),(1.442,.047,.03),bronze,BRASS)
    part('LiftLobby')
    for x in [-.998,.998]:
        with frame((x,1.822,.11)):sconce(O)
    rug((0,.014,-1.084),1.477,1.72)
# One smooth walking ramp under the visual steps. Both banisters are solid.
part('Stair')
STAIR_N=18
run=4.88
depth=run/STAIR_N;step=H/STAIR_N
footZ=LAND+run
for i in range(STAIR_N):
    y=(i+1)*step; z=footZ-(i+.5)*depth
    box((4.12,y*.5-.026,z),(1.96,y-.034,depth+.005),cherry,WOOD)
    box((4.12,y-.038,z+.014),(1.955,.076,depth+.042),oak,WOOD,.012)
    box((4.12,y-.061,z+depth*.5+.037),(1.93,.018,.025),gold,BRASS)
    if i%2==0:
        for x in [3.228,4.987]:turned((x,y,z),.89,.053,walnut,WOOD,9)
pitch=math.atan(H/run)
mid=LAND+run*.5
hit((4.12,H*.5-.073,mid),(1.94,.152,math.hypot(run,H)+.132),rx(pitch))
for x in [3.197,4.983]:
    span((x,.933,footZ),(x,H+.933,LAND),.11,.114,walnut,WOOD,.013)
    span((x,.89,footZ),(x,H+.89,LAND),.142,.131,cherry,WOOD,.009)
    # A tilted guard box protrudes past the newel and blocks the turn
    # into the flight. Use vertical sections, ending at the actual posts.
    for segment in range(6):
        frac=(segment+.5)/6
        hit((x,H*frac+.46,footZ-run*frac),(.156,1.67,run/6+.076))
    for y,z in [(.0,footZ),(H,LAND)]:
        box((x,y+.526,z),(.144,1.05,.144),walnut,WOOD,.015)
        ball((x,y+1.135,z),.105,honey,WOOD)
        for h in [.18,.21,.97,1.012]:box((x,y+h,z),(.174,.028,.174),brass,BRASS)
# Under-stair cladding, cabinets and a runner.
for j in range(22):
    z=LAND+(j+.5)*run/22
    h=(footZ-z)*H/run
    box((3.155,h*.5,z),(.081,h,run/22-.008),pick([walnut,beam,cherry]),WOOD)
hit((3.189,.484,mid),(.15,.968,run))
with frame((3.157,0,-1.04),-pi/2):
    chest((0,0,.237),1.55,.90,.46,green,2,2)
    vase((.33,.913,.21),.142,.282,copper)
    for i in range(4):ball((-.25,.94+i*.055,.22),(.245,.058,.219),ivory,CHINA)
with frame((5.035,1.98,1.72),-pi/2):sconce(O)
with frame((5.035,2.79,.45),-pi/2):
    panel((0,0,.025),(1.73,1.10),white,KILIM)
    rod((-.99,.596,.029),(.99,.596,.029),.033,bronze,BRASS)
    for j in range(22):
        x=(j-10.5)*.079
        rod((x,-.53,.029),(x,-.68+R(-.01,.013),.029),.013,edge,LINEN)
# Upper storey. A high opening over the stairs and a continuous gallery.

# Top landing outside the attic's east end. The attic lies across the
# stairs, with a continuous passage ending at the canvas awning.
part('StairPantry')
with frame((3.132,0,-4.261),-pi/2):
    for i in range(17):
        x=(i-8)*.237
        box((x,1.594,.036),(.23,3.176,.143),pick(['6a372b','5d382b','613728']),WOOD,.008)
    hit((0,1.522,0), (4.051,3.044,.16))
    for h in [.219,1.659,2.779]:
        box((0,h,.128),(4.095,.076,.069),walnut,WOOD,.011)
    span((-1.963,2.911,.153),(1.957,.331,.153),.116,.09,beam,WOOD,.014)
    chest((-.402,0,.319),1.386,1.009,.429,'28523f',2,1)
    for x in [-.761,-.064]:
        picture((x,.471,.711),(.567,.656),green,WOOD,.031)
    chest((.839,.0,.358),1.031,.923,.508,cherry,2,4)
    for i in range(5):
        lathe((-.39,1.015+.047*i,.448),[(.078,.0),(.134,.04),(.147,.091),(.129,.091)],mint if i%2 else ivory,CHINA,24,smooth=True)
    for x in [-.93,-.766,-.607]:vase((x,1.029,.264),.082,.262,ivory)
    vase((.84,.931,.388),.152,.336,teal)
    stack((.356,.937,.41),2)
    with frame((-.482,2.133,.134)):sconce(O)
    rod((-.194,2.471,.177),(1.343,2.471,.177),.016,bronze,BRASS)
    for i in range(4):
        q=V((.104+i*.278,2.451,.18));length=R(.121,.194)
        rod(q,q-Y*length,.006,wool,LINEN,6)
        for j in range(12):
            v=q-Y*(length+.021*j)+ry(j*2.41)@X*.049
            ball(v,(.021,.061,.035),pick(leaves),LEAF,rz(.617*(-1)**j),8,4)
part('Landing')
boards(H,3.10,5.15,-5.15,LAND)
box((4.126,6.792,-1.048),(2.10,.178,8.296),'c3a677',PLASTER)
hit((4.124,6.792,-1.048),(2.10,.17,8.296))
wall_at((5.15,H,-1.0),-pi/2,8.30,3.284,[],color='dabf8d')
old_end_start=len(G.tri)
wall_at((4.125,H,-5.139),0,2.05,3.284,[(0,1.364,.662,2.246)])
with frame((4.125,H,-5.139)):
    window(1.364,.662,2.246,None,True,2)
    first=len(G.tri)
    # High arched green shutters over the upper landing.
    for i in range(9):
        x=(i-4)*.143
        y=2.388+.367*sqrt(max(0.,1.-(x/.693)**2))
        box((x,y*.5,.112),(.14,y,.054),pick(['1f503f','2e6552','285440']),WOOD,.007)
    arch((0,2.357,.154),.681,.054,honey,WOOD,.63)
    for y in [.231,1.14,2.061]:box((0,y,.18),(1.308,.079,.051),black,IRON,.009,rz(-.156))
    tube((.43,1.297,.239),.064,.112,gold,BRASS,14,rx(pi/2))
    mark(first,"MoveLandingShutter")
    with frame((.798,1.968,.24)):sconce(O)
old_end_stop=len(G.tri)
wall_at((4.125,H,3.135),pi,2.05,3.284)
# High saddle arch at the top of the stairs.
with frame((4.129,H,-2.613)):
    arch((0,2.13,0),.957,.092,walnut,WOOD,.682)
    arch((0,2.139,.049),.863,.017,gold,BRASS,.683)
    for side in [-1,1]:box((side*.951,1.105,0),(.159,2.21,.175),walnut,WOOD,.012)
upper_group_start=len(groups)
upper_hit_start=len(shapes)
part('Attic')
boards(H,-RIM,RIM,WALL,REAR,False)
box((0,6.865,-.15),(RIM*2+.12,.2,9.15),'cfb48b',PLASTER)
hit((0,6.865,-.15),(RIM*2+.12,.2,9.15))
for x in [-5.,-2.26,.065,2.88,5.]:
    box((x,6.711,-.15),(.22,.21,9.),beam,WOOD,.019)
for z in [-4.48,-2.29,-.25,1.86,4.18]:
    box((0,6.674,z),(10.25,.186,.198),beam,WOOD,.016)
part('UpperWalls')
with frame((0,H,0)):
    # The north wall opens onto the landing at x=3.57 (before mirroring).
    with frame((0,0,WALL)):
        wall(10.3,3.36,[(-4.342,.76,1.013,1.881),(3.557,1.487,0,2.671)],'d3c096')
        for l,r in [(-5.15,2.815),(4.301,5.15)]:hit(((l+r)*.5,1.69,0),(r-l,3.36,.175))
    with frame((-4.342,0,WALL)):window(.76,1.013,1.881,'9f444b',True,1)
    wall_at((-RIM,0,-.15),pi/2,9.,3.36,[(-2.53,2.47,.86,2.01),(1.9,3.58,.70,2.24)],'b5816f')
    with frame((-RIM,0,-2.05),pi/2):window(3.58,.70,2.24,'f3d7a2',True,4)
    with frame((-RIM,0,2.38),pi/2):window(2.47,.86,2.01,'6275a0',False,3)
    wall_at((RIM,0,-.15),-pi/2,9.,3.36,[(-1.21,3.91,.94,1.97),(2.86,2.08,.92,1.88)],'b8c39e')
    with frame((RIM,0,-1.36),-pi/2):window(3.91,.94,1.97,ivory,False,4)
    with frame((RIM,0,2.71),-pi/2):window(2.08,.92,1.88,None,False,2)
    wall_at((0,0,REAR),pi,10.3,3.36,[(-3.65,1.56,.97,1.76),(-1.01,1.36,0,2.59),(2.51,2.32,.90,1.89)],solid=False)
    hit((-2.41,1.68,REAR),(5.48,3.36,.168))
    hit((3.42,1.68,REAR),(3.46,3.36,.168))
    with frame((-2.51,0,REAR),pi):window(2.32,.90,1.89,'6376a6',False,3)
    with frame((3.65,0,REAR),pi):window(1.56,.97,1.76,None,False,2)
    # The two rooms on the left of the plan meet a common passage.
    for z1,z2,door_at,color in [(WALL,.44,-1.065,'aa786a'),(.44,REAR,1.87,'e7cb91')]:
        x=.07
        with frame((x,0,(z1+z2)*.5),pi/2):
            wall(z2-z1,3.36,[((z1+z2)*.5-door_at,1.29,0,2.52)],color)
        for a,b in [(z1,door_at-.645),(door_at+.645,z2)]:
            hit((x,1.64,(a+b)*.5),(.17,3.28,b-a))
    box((-2.54,1.674,.44),(5.22,3.348,.155),green,PLASTER,solid=True)
    box((3.53,1.674,1.16),(3.23,3.348,.15),'c3c6aa',PLASTER,solid=True)
    with frame((1.95,0,2.755),-pi/2):wall(3.19,3.36,[(-.22,1.24,0,2.51)],'c9aa76')
    for a,b in [(1.16,1.915),(3.155,4.35)]:hit((1.95,1.65,(a+b)*.5),(.165,3.3,b-a))
    for j,z in enumerate([-2.1,.60,3.58]):
        box((1.62,3.07,z),(3.06,.158,.155),beam,WOOD,.011)
        for x in [.185,3.005 if j<2 else 1.862]:
            box((x,1.539,z),(.128,3.08,.135),walnut,WOOD,.009)
            span((x,2.39,z),(x+(.65 if x<1 else -.65),3.05,z),.115,.12,beam)
        lantern(1.056,3.13,z,.423)
    door('Moon',(.07,0,-1.065),pi/2,1.29,2.52,cherry,1)
    door('Hat',(.07,0,1.87),pi/2,1.29,2.52,green,-1)
    door('Bath',(1.95,0,2.535),-pi/2,1.24,2.51,'407c68',-1)
    door('Sun',(1.01,0,REAR),pi,1.36,2.59,green,-1)
