"""Godot axes in metres. All surface profiles are in the Blender source."""
verdigris='39747a'; pitch='242733'; dull='71624e'; rust='85462e'
ore='be774c'; worn='dca363'; sunlit='ffcd7b'; sea='274957'; zinc='65778a'
def stud(p,r=.025,c=gold,axis=-Y):
    rod(V(p),V(p)+axis*r*.68,r,c,BRASS,8,r*.72)
def strap(points):
    pipe(points,.049,black,IRON,9)
    pipe([V(q)+Y*.015 for q in points],.039,ore,BRASS,9)
def track(dist):
    r=.238
    x=max(0.,dist-1.403)
    a=min(pi/2.,x/r)
    return min(dist,1.403)+sin(a)*r,-4.355+r*(1-cos(a))+max(0.,x-pi*.5*r),a
# Outer sleeve is attached to the cast legs. The inner shaft rides on a
# gimbal: no uphill lean is transferred to the horizontal passenger deck.
part('Throat')
# The inner, shorter well ends well above the original sliding carapace.
# Its mouth is completely covered by the hull when shut.
for i in range(4):
    with frame(m=ry(i*pi/2)):
        box((0,-3.846,1.893),(3.902,1.082,.144),pitch,IRON,.025)
        for j in range(9):
            x=(j-4)*.37
            box((x,-3.826,1.778),(.36,1.027,.056),pick(['302a2b','2a3836','3d4335']),WOOD,.007)
        for y in [-3.353,-3.784,-4.298]:
            box((0,y,1.77),(3.31,.061,.067),sea,IRON,.009)
            for j in range(7):stud(((j-3)*.484,y,1.726),.026,ore,-Z)
        for s in [-1,1]:
            for h in [-3.49,-3.916]:
                box((s*1.05,h,1.739),(.127,.192,.063),pitch,IRON,.004)
                box((s*1.05,h,1.694),(.069,.132,.031),sunlit,LAMP,.005)
        # Inner return darkens the recess behind the original curved doors.
        box((0,-4.414,2.371),(5.821,.109,1.633),pitch,IRON,.012)
        box((0,-4.48,1.874),(4.054,.054,.479),sea,IRON,.011)
        for j in [-1,0,1]:
            box((j*.871,-4.516,1.768),(.342,.031,.064),sunlit,LAMP,.006)
            for side in (-1,1):stud((j*.871+side*.20,-4.525,1.78),.026,worn)
        for j in range(8):
            x=(j-3.5)*.391
            box((x,-4.511,2.267),(.361,.014,.276),rust,BRASS,.003)
# A single elaborately carved linked slat is instanced twenty times.
part('Shutter')
box(O,(3.259,.072,.156),sea,IRON,.007)
box((0,-.039,0),(2.975,.025,.131),verdigris,WOOD,.007)
for s in [-1,1]:
    box((0,-.062,s*.062),(3.189,.012,.01),ore,BRASS,.002)
    for x in [.147,1.278,1.5]:
        box((s*x,-.068,0),(.097,.02,.148),ore if x>.5 else worn,BRASS,.006)
        stud((s*x,-.081,0),.021,champagne)
    rod((s*.236,-.056,.0),(s*1.143,-.056,.0),.012,worn,BRASS,6,.004)
    for x in [.252,1.16]:stud((s*x,-.063,0),.019,gold)
    tube((1.616*s,0,0),.057,.076,black,IRON,10,rz(pi*.5))
part('Track')
for s in [-1,1]:
    for k in [-1,1]:
        pts=[]
        for j in range(20):
            z,y,theta=track(j*.177)
            pts.append((s*1.648,y,z*k))
        pipe(pts,.051,ore,BRASS)
part('Drum')
tube(O,.178,.21,pitch,IRON,28,rz(pi/2))
for side in [-1,1]:
    torus(X*side*.097,.173,.021,worn,BRASS,rz(pi/2),22)
    for j in range(14):
        with frame(m=rx(j*tau/14)):
            box((0,.18,0),(.207,.055,.035),rust,BRASS,.004)

# Fit the outer carpentry to the actual irregular shell.
part('Lanterns')
for i,row in enumerate(facades):
    target=V(row[:3]);direction=V((row[3],0,row[4]))
    hit,n,_,d=probe.ray_cast(target+direction*.36,-direction,.82)
    if hit is None:continue
    if n.dot(direction)<0:n=-n
    if n.dot(direction)<.51:continue
    n=(n*.67+direction*.33).normalized()
    yaw=math.atan2(n.x,n.z)
    tilt=-math.asin(n.y)
    with frame(hit+n*.034,ry(yaw)@rx(tilt)):
        box((0,0,-.076),(.327,.49,.208),walnut,WOOD,.027)
        box((0,.003,.035),(.226,.375,.026),'8cd5e1',CHINA,.006)
        for s in [-1,1]:
            box((s*.134,0,.039),(.033,.434,.077),ore,BRASS,.008)
            box((0,s*.213,.049),(.353,.04,.142),worn,BRASS,.007)
        box((0,.017,.062),(.253,.017,.028),gold,BRASS,.003)
        box((0,0,.064),(.017,.402,.028),gold,BRASS,.003)
        if i%3==1:
            box((0,-.194,.098),(.417,.054,.196),sea,IRON,.008)
            for s in [-1,1]:span((s*.12,-.314,0),(s*.12,-.196,.139),.031,.041,ore,BRASS)
part('Tilework')
# Irregular standing seams, snow hooks and brass ventilation cowls follow
# the real dome and pitched roofs. No disconnected faux window planes.
def roof(x,z):
    p,n,idx,depth=probe.ray_cast((x,10.,z),(0,-1,0),9.)
    if p is None or abs(n.y)<.39:return None
    if n.y<0:n=-n
    return p+n*.014
for j in range(23):
    a=j*tau/23.+.03
    path=[]
    def flush():
        if len(path)>4:
            pipe(path,.022,sea if j%3 else ore,BRASS,6)
            for p in path[2::8]:stud(p,.026,worn,Y)
        path.clear()
    for h in range(32):
        r=.224+h*.107
        p=roof(.069+cos(a)*r,.142+sin(a)*r)
        if p is None or p.y<4.15 or (path and (p-path[-1]).length>.26):flush()
        if p is not None and 4.15<p.y<5.94:path.append(p)
    flush()
for i,row in enumerate([(-.237,-.952),(.048,1.66),(1.907,1.162),(-2.045,.597),(-1.61,-1.581)]):
    p=roof(*row)
    if p is None:continue
    with frame(p):
        lathe(O,[(.227,-.184),(.181,.047),(.104,.084),(.103,.296)],sea,IRON,15)
        for h in [.13,.189,.248]:tube(Y*h,.155,.016,worn,BRASS,14)
        lathe(O,[(.19,.273),(.176,.297),(.051,.427)],ore,BRASS,14)
        ball(Y*.441,.045,worn,BRASS,n=8,v=5)


# The two little lenses, lids and brow are attached to the head frame.
for i,z in enumerate([-.486,1.628]):
    p=V((6.644,1.261,z))
    part('Iris'+str(i),p)
    with frame(p,ry(pi/2+(-.158 if i else .137))@rx(-.099)):
        for h,r,th,c in [(-.105,.345,.057,pitch),(-.05,.334,.061,ore),(.032,.296,.032,worn),(.096,.234,.017,verdigris)]:
            torus(Z*h,r,th,c,BRASS,rx(pi/2),26)
        tube(Z*.045,.268,.156,pitch,IRON,26,rx(pi/2))
        ball(Z*.124,(.193,.207,.056),'296e73',CHINA,n=21,v=9)
        torus(Z*.151,.134,.014,'ffdb8c',LAMP,rx(pi/2),24)
        ball(Z*.17,(.115,.14,.047),'182336',IRON,n=15,v=7)
        ball((-.051,.074,.212),.036,'fff1b8',LAMP,n=8,v=5)
        for j in range(10):
            q=rz(tau*j/10.)@X*.321+Z*.036
            stud(q,.023,worn,Z)
        path=[V((.365*cos(pi*j/13.),.28*sin(pi*j/13.)+.063,.098)) for j in range(14)]
        pipe(path,.041,sea,IRON,8)
part('Jawplate')
# Segmented lower brass lip fits the actual arc of the chin.
def arc(s):
    return V((7.133-.196*s*s,-5.208+.245*s*s,.46+1.47*s))
for j in range(13):
    a,b=arc(j/6.5-1.),arc((j+1)/6.5-1.)
    span(a,b,.142,.177,ore if j%3 else rust,BRASS,.013)
    stud((a+b)*.5+X*.089,.03,champagne,X)
pipe([arc(j/19.-1.)-Y*.09+X*.02 for j in range(39)],.045,worn,BRASS,9)
for i in range(2):
    k=1 if i else -1
    p=V((6.764,-4.547,.46+k*1.508))
    part('Dimple'+str(i),p)
    with frame(p,ry(pi*.5-k*.408)):
        torus(O,.143,.055,ore,BRASS,rx(pi/2),20)
        tube(Z*.042,.091,.076,sea,IRON,12,rx(pi/2))
        stud(Z*.087,.046,gold,Z)
        for j in range(5):
            a=(j-2)*.26
            riv=V((.249*k*cos(a),.249*sin(a),.018))
            stud(riv,.022,ore,Z)
        for s in [-1,1]:
            pipe([(0,.15*s,-.025),(.087*k,.258*s,-.021),(.201*k,.38*s,-.106),(.276*k,.473*s,-.236)],.037,ore,BRASS,9)


# The landing is on local +X. Its doorway belongs to the real green
# door, not a fourth lift wall. The three returns end below the threshold.
part('Crown')
box((0,-.219,0),(3.978,.153,3.934),pitch,IRON,.019)
for j in range(4):
    with frame(m=ry(pi*.5*j)):
        if j==1:
            # Leave the entire entrance clear down to the sill. The beam
            # above the door and both guides sit outside the walking path.
            box((0,-.364,1.45),(3.27,.161,.139),pitch,IRON,.015)
            for s in [-1.,1.]:
                box((1.731*s,-1.817,1.372),(.14,3.036,.121),walnut,WOOD,.013)
            continue
        box((0,-1.823,1.866),(3.949,3.211,.126),pitch,IRON,.015)
        for h in [-.313,-1.426,-3.276]:
            box((0,h,1.772),(3.698,.081,.086),ore,BRASS,.006)
        for s in [-1.,1.]:
            box((s*1.693,-1.837,1.687),(.112,2.867,.131),dull,IRON,.012)
            box((s*.465,-.312,.974),(.554,.045,.16),sunlit,LAMP,.012)
# Decorative star ports set into the two side cheeks. Their real centres
# are the anchor points of the fantasy effect.
for i,(x,y,z) in enumerate([(5.808,-1.953,-1.404),(5.964,-1.961,2.327)]):
    p=V((x,y,z))
    s=i*2-1
    part('StarPort'+str(i),p)
    with frame(p,ry(pi/2-s*.474)):
        tube(-Z*.06,.352,.31,pitch,IRON,24,rx(pi/2))
        for z,r in ((-.122,.39),(.093,.355),(.149,.258)):
            torus(Z*z,r,.029,ore,BRASS,rx(pi/2),24)
        tube(Z*.097,.279,.087,'192735',IRON,24,rx(pi/2))
        tube(Z*.152,.136,.019,'205863',CHINA,18,rx(pi/2))
        for j in range(8):
            axis=rz(j*pi/4.)@Y
            rod(axis*.059+Z*.174,axis*(.228 if j%2==0 else .14)+Z*.174,.019,worn,BRASS,5,.003)
            stud(axis*.343+Z*.119,.016,worn,Z)


# Recessed side tracks. A dark metal return surrounds
# both moving leaves and closes the back faces of the cut on an oblique view.
part('Pocket')
def depth(x,z):
    p,_,_,_=probe.ray_cast((x,-10.,z),(0.,1.,0.),12.)
    return min(-4.498,max(-6.288,p.y+.169)) if p else -5.119
for side in [-1,1]:
    def section(u,v):
        x=7.846*(u-.5)
        y=depth(x,side*2.246)
        return x,y+(-4.312-y)*v,side*(2.24+.08*sin(pi*v))
    grid(section,44,6,'261f21',IRON)
    for h in [.187,.357,.789]:
        pipe([section(i/49.,h) for i in range(50)],.026,'503829',4,7)
    for i in range(1,9):
        pts=[section(i/9.,j/6) for j in range(7)]
        pipe(pts,.031,'47332a',4,7)
        for j in [2,4]:stud(pts[j],.021,'85604e',-Z*side)
    grid(lambda u,v:(side*3.91,-4.3-v*max(.092,-4.3-depth(side*3.91,4.536*(u-.5))),4.536*(u-.5)),24,7,'231f23',4)
    box((side*3.389,-4.332,0),(1.238,.053,4.415),'252427',4,.009)
