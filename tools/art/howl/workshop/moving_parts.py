"""Replacement fittings in final deck coordinates. Baked from Blender."""
groups=OrderedDict()
replacements=groups
A=I;B=O;G=None
sockets=layout['sockets']
layout['casements']=[]
# Rectangular windows keep the sill, trim and posts from the original mesh.
# Fanlights are fixed. The centre pair has its own glass, latch and hinges.
for i,(key,center,normal,w,sill,h,bars) in enumerate(apertures):
    if key=='UpperWalls':
        center=shift+attic@V((-center.x,center.y,center.z))
        normal=attic@V((-normal.x,normal.y,normal.z))
    yaw=math.atan2(normal.x,normal.z)
    half=min(w*.46,.738)
    if key=='UpperWalls' and normal.x>.98:half=.56
    frame_mid=center+Y*(sill+.5*h+.018)
    height=h-.141
    layout['casements'].append([*frame_mid,yaw,half,height,w])
    with frame(frame_mid,yaw):
        for side in [-1,1]:
            part('Casings')
            span0=(w-.15)*.5-half
            if span0>.01:
                x=side*(half+.5*span0)
                box((x,0,.0),(span0,.053,.093),honey,WOOD,.008)
                box((x,.025,.048),(span0,.009,.009),edge,WOOD)
            box((side*(half+.015),0,0),(.049,height+.036,.116),oak,WOOD,.005)
            pivot=V((side*half,0,-.055))
            part('MoveSash%d%s'%(i,'L' if side<0 else 'R'),pivot)
            with frame(pivot):
                for x in [-side*.025,-side*(half-.031)]:
                    box((x,0,.018),(.047,height,.078),honey,WOOD,.005)
                for yy in [height*.5-.022,0.,-height*.5+.022]:
                    box((-side*half*.5,yy,.016),(half-.034,.047,.076),oak,WOOD,.005)
                    box((-side*half*.5,yy+.017,.055),(half-.025,.009,.008),edge,WOOD)
                for y in [-.323,.323]:
                    tube((0,height*y,-.012),.023,.128,bronze,BRASS,12)
                    for dy in [-.056,.056]:torus((0,height*y+dy,-.012),.022,.005,gold,BRASS,n=11)
                grip=V((-side*(half-.043),-.148,.055))
                tube(grip,.031,.072,brass,BRASS,12,rx(pi/2))
                rod(grip+Z*.035,grip+V((0,-.137,.094)),.014,gold,BRASS,11,.021)
                ball(grip+V((0,-.137,.094)),.023,brass,BRASS,n=11,v=6)
        pin('window'+str(i),(0,-.219,.103))

# Independent loaf sections. Each slice has a closed crumb face and a
# scored outside. Splitting along one of the seams exposes a soft core.
with frame((-1.886,0,-2.511),-.019):
    with frame((-.794,.881,-.208),-.055):
        bounds=[0.,.282,.496,.728,.922,1.]
        def crust(u,t):
            x=-.109+(u-.5)*.372
            a=pi*t
            radius=.128*sqrt(1.-min(.998,max(0.,.30-u)**2*10.9))*(1+.012*sin(19*t))
            gap=min(abs(u-k) for k in bounds[1:-1])
            return V((x,.055+radius*1.14*sin(a)*(1.-.086*math.exp(-gap*gap*430))+.002*sin(a)*cos(11.*a+u*8.),cos(a)*radius))
        for j in range(5):
            a,b=bounds[j:j+2]
            cx=-.109+(.5*(a+b)-.5)*.372
            part('MoveBread'+str(j),(cx,.055,0))
            grid(lambda u,v:crust(a+u*(b-a),v),17,27,'b86d31',24)
            for x,flip in [(a,False),(b,True)]:
                base=V((crust(x,0).x,.055,0))
                grid(lambda u,v:base.lerp(crust(x,u),max(.0001,v)),27,6,'efc98a' if x>0. else 'a65e2e',26,flip=flip)
                if x==b:
                    for n in range(27):
                        t=(n+.4)/27.;d=.29+.52*(.5+.5*cos(n*21.3))
                        q=base.lerp(crust(x,t),d)
                        ball(q+X*.0002,(.0012,.0016+(n%4)*.00051,.0025),'cb995e',26,n=5,v=3)
            grid(lambda u,v:crust(a+u*(b-a),0).lerp(crust(a+u*(b-a),1.),v),9,1,'995627',24)
            if j>0:
                grid(lambda u,v:crust(a+u*.026,.149+v*.687)+Y*.0011,4,19,'dc9e5c',24)
        pin('bread',(-.039,.15,0.))
    pin('sideplate',(-.53,.924,.557))
    part('SharePlate')
    plate((-.53,.884,.557),.142,ivory,CHINA,True,AZURE)

# Sliding middle bay. Existing side flower boxes, columns and table stay put.
def rail(left,right):
    a=V(left);b=V(right)
    count=math.ceil((b-a).length/.385)
    for j in range(count+1):
        q=a.lerp(b,j/count)
        tube(q+Y*.527,.023,1.053,black,IRON,9)
        for h in [.14,.93]:tube(q+Y*h,.032,.053,bronze,BRASS,8)
        ball(q+Y*1.074,.041,brass,BRASS,n=10,v=5)
    for y in [.134,.422,.751,1.071]:
        rod(a+Y*y,b+Y*y,.032 if y>1. else .016,walnut if y>1. else black,WOOD if y>1. else IRON)
with frame((-1.55,3.45,0),attic):
    part('OuterRails')
    for start,stop in [(-4.41,-2.319),(.164,3.858)]:
        rail((start,0,7.115),(stop,0,7.115))
    part('MoveBalustrade',(-1.0775,0,7.115))
    rail((-2.319,0,7.115),(.164,0,7.115))
    for side in [-1.,1.]:
        x=-1.0775+1.237*side
        rod((x,.026,7.115),(x,2.512,7.115),.021,bronze,BRASS,9)
        tube((x,1.225,7.115),.031,.078,brass,BRASS,10)
        ball((x,2.531,7.115),.063,champagne,BRASS,n=11,v=7)
    # A gear and crank on the fixed right post, reachable from both sides.
    pivot=V((.184,1.165,6.847))
    part('MoveCrank',pivot)
    with frame(pivot):
        torus(O,.176,.019,brass,BRASS,rx(pi/2),n=27)
        for j in range(6):rod(O,rz(j*pi/3)@X*.176,.011,bronze,BRASS,8)
        tube(O,.046,.34,bronze,BRASS,12,rx(pi/2))
        rod(X*.169,X*.169-Z*.157,.028,walnut,WOOD,12)
        ball(X*.169-Z*.157,.026,champagne,BRASS)
    pin('extension',pivot)
    part('MoveBoarding',(-1.0775,-.137,7.115))
    for i in range(13):
        z=7.115-(i+.5)*.15
        box((-1.0775,-.168,z),(2.49,.06,.146),pick(floorwoods),WOOD,.004)
        for side in [-1,1]:tube((-1.0775+1.104*side,-.137,z),.009,.005,bronze,BRASS,8)
    for x in [-2.244,.089]:box((x,-.244,6.15),(.094,.104,2.051),black,IRON,.008)
    part('MoveSunRail',(-1.0775,2.56,7.157))
    rod((-2.334,2.56,7.157),(.179,2.56,7.157),.041,bronze,BRASS,10)
    for j in range(12):
        col=wine if j%2 else ivory
        grid(lambda u,v:(-2.324+2.49*(j+u)/12.,2.57-v*(.111+.113*sin(pi*u)),7.179+.024*sin(pi*u)),9,3,col,LINEN)
    part('MoveExtensionShade',(-1.0775,2.567,7.127))
    grid(lambda u,v:(-2.318+u*2.481,2.562-.029*sin(v*pi)+.013*cos(u*tau*6.),7.172-1.947*(1.-v)),54,15,ivory,STRIPES,uv=(.667,1.),flip=True)


part('SharedDessert')
# A small side saucer on the tea table for the first separated morsel.
plate((-7.437,4.319,2.344),.103,ivory,CHINA,True,LILY)
pin('cakeplate',(-7.437,4.337,2.344))

# Drapery is authored unfurled: one independent, double-sided linen panel
# for each traversal rod. Its real selvedge, lining and hem travel together.
layout['rails']=[]
for i,(key,center,n,w,sill,h,color) in enumerate(rails):
    upper=key=='UpperWalls'
    if upper:
        center=shift+attic@V((-center.x,center.y,center.z))
        n=attic@V((-n.x,n.y,n.z))
    yaw=math.atan2(n.x,n.z)
    axis=ry(yaw)@X
    mid=center+Y*(sill+h+.037)+n*.253
    half=w*.5+.121
    drop=h+.307
    # Sill-length linen above the high sofa, clear of the upholstered crest.
    if i==0:drop=mid.y-1.254
    fixed=-1
    for k,row in enumerate(layout['casements']):
        if (V(row[:3])-center-Y*(sill+h*.5)).length<.071:fixed=k
    layout['rails'].append([*mid,yaw,half,drop,fixed])
    for side in [-1.,1.]:
        label='MoveCurtain'+str(i)+('L' if side<0 else 'R')
        anchor=mid+axis*side*half
        with frame(anchor,yaw):
            part(label)
            def hanging(u,v):
                a=u*tau*6.+.151*v+side*.07
                return V((-(half+.023)*u*side,-drop*v-.027*sin(pi*u)*v-.016*cos(a)*v**3,.049*sin(a)+.058*v*v))
            grid(hanging,52,24,color,LINEN,uv=(1.,1.),flip=side<0)
            for y in [.924,.971]:
                grid(lambda u,v:hanging(u,y+.006*v)+Z*.0034,52,1,wool if i in [1,6] else chalk,LINEN,flip=side<0)
            for u in [.021,.976]:
                grid(lambda s,v:hanging(u+s*.006,v)+Z*.0033,1,24,honey if i==1 else ivory,LINEN,flip=side<0)
            # The tassel stays on the wall next to its pulley.
            part('WallCords')
            q=V((side*.012,-drop*.572,.084))
            rod(q-Z*.381,q+Z*.082,.017,bronze,BRASS,10)
            torus(q+Z*.098,.048,.009,brass,BRASS,rx(pi/2),20)
            pipe([(-.011*side,0.,.094),q,(q.x,q.y-.212,q.z+.039)],.006,edge,LINEN,8)
            turned(q+V((0.,-.32,.04)),.153,.028,gold,BRASS)
            for j in range(9):
                d=ry(tau*j/9)@X
                rod(q-Y*.301+Z*.04+d*.008,q-Y*.442+Z*.043+d*.039,.005,edge,LINEN,5)
            pin('cord%d%s'%(i,'L'if side<0 else'R'),q+V((0.,-.18,.028)))
# Real, uncompressed deckled edges. The inked flippable leaf lies above
# a second open spread, covering both greyboard faces after each turn.
layout['books']=[]
for book_id,(key,center,axes,w) in enumerate(folios):
    if key=='Scholar':
        center=shift+attic@center
        axes=attic@axes
    layout['books'].append([*center,w])
    with frame(center,axes):
        layers=28 if key=='Scholar' else 20
        part('FolioEdges'+str(book_id))
        for s in [-1.,1.]:
            def page(u,v,delta=.0):
                return V((s*w*u*.5,.038+.072*sin(.37+u*2.17)+delta,w*.62*(v-.5)))
            def skin(u,v,f):
                q=page(u,v)
                q.y=.036+(q.y-.043)*f
                return q
            for j in range(layers):
                f0=j/layers;f1=(j+.992)/layers
                c=pick(['d3aa74','eed5ae','e7c591','f5ddb2','dac195','f1ddbf'])
                a=R(-.003,.002)
                for end in [.0,1.]:
                    grid(lambda u,v:skin(u,end,f0+v*(f1-f0))+Z*(a*sin(u*pi*.52))*(end-.5)*2.,14,1,c,29,flip=(s>0)==(end==1.))
                grid(lambda u,v:skin(1.,u,f0+v*(f1-f0))+X*(s*a),6,1,c,29,flip=s<0)
            grid(lambda u,v:page(u,v,-.006),24,8,white,NOTES,flip=s>0)
            for line in range(10):
                end=R(.546,.91)
                v=.087+.087*line
                def letters(u,k):
                    return page(.13+u*(end-.13),v+k*.004+.0007*sin(u*21.),-.0052)
                grid(letters,18,1,walnut,INK,flip=s>0)
            for z in [-1,1]:
                rod((0,.043,z*w*.314),(.5*w*s,.04,z*w*.314),.0026,champagne,LINEN,6)
        tube((0,.046,0),.018,w*.69,darkred,LINEN,13,rx(pi/2))
        # A ribbon marker follows the centre gutter and falls across the fore-edge.
        path=[(0.,.068,-.151),(.0,.068,.148),(.008,.043,.171),(.008,.011,.184),(.041,.006,.224)]
        for a,b in zip(path,path[1:]):span(a,b,.014,.002,wine,VELVET)
# Additional sewn signatures under the notes at the millinery bench.
part('MillinersNotes')
with frame(shift+attic@V((2.904,4.302,3.829)),attic@ry(pi)):
    with frame((.564,0.,.186),.256):
        for j in range(11):
            with frame((-.008+.001*j,-.002-.00063*j,.008-.0014*j),R(-.052,.052)):
                box((0,0,0),(.37,.00059,.244),pick([ivory,'e7d1ac','b0926d']),29)
        for j in range(7):
            torus((-.17,j*.0001,.084-.028*j),.009,.0013,brass,BRASS,rx(pi/2),10)


# The outer cheek of the two-deck bay is visible to anyone crossing a
# window. A weathered timber coaming, copper seams and braces wrap all
# four edges, kept clear of the two opening casements and sill.
part('BayMouldings')
for i,row in enumerate(layout['casements']):
    if i>=6:continue
    x,y,z,angle,half,height,w=row
    with frame((x,y,z),angle):
        low=-height*.5
        top=height*.5
        for sign in [-1,1]:
            box((sign*(w*.5+.076),0,-.161),(.173,height+.292,.194),walnut,WOOD,.015)
            box((sign*(w*.5+.047),0,-.262),(.051,height+.333,.049),bronze,BRASS,.006)
            for high in [low-.092,top+.101]:
                box((sign*(w*.5+.061),high,-.209),(.254,.152,.307),green,WOOD,.021)
                ball((sign*(w*.5+.061),high,-.361),.037,brass,BRASS,n=10,v=5)
            for j in range(6):
                p=V((sign*(w*.5+.047),(j-2.5)*height/6.,-.288))
                rod(p,p-Z*.024,.021,edge,BRASS,8)
        box((0,low-.099,-.179),(w+.346,.103,.421),walnut,WOOD,.016)
        box((0,low-.044,-.294),(w+.221,.036,.213),copper,BRASS,.005)
        box((0,top+.129,-.179),(w+.534,.131,.423),cherry,WOOD,.024)
        for high in [low-.164,top+.199]:
            box((0,high,-.302),(w+.387,.044,.119),bronze,BRASS,.009)
        for j in range(int(w/.249)+1):
            n=int(w/.249)+1
            px=((j+.5)/n-.5)*(w+.57)
            box((px,top+.264,-.328),((w+.57)/n-.005,.064,.52),pick(['7e492f','8b4a30','ad5936','9b4d31']),WOOD,.008,rx(-.29))
        for sign in [-1,1]:
            start=V((sign*w*.351,low-.168,-.329))
            span(start,start+V((0,-.327,.219)),.086,.076,walnut,WOOD,.01)
            box((start.x,low-.227,-.148),(.131,.526,.112),green,WOOD,.011)
            tube((start.x,low-.426,-.23),.044,.05,brass,BRASS,10,rx(pi/2))
# Overlapping curved copper plates over the seam below the breakfast bay.
with frame((-5.15,.0,-3.0045),pi/2):
    for j in range(13):
        x=(j-6)*.348
        bow=x*x*.012
        box((x,.363,-.129-bow),(.341,.632,.139),pick(['50443f','395854','4e4b4a','464246']),IRON,.028)
        for y in [.117,.612]:tube((x,y,-.214-bow),.025,.068,brass,BRASS,8,rx(pi/2))
    for sign in [1,-1]:
        path=[(sign*2.357,.137,-.247),(sign*2.361,.421,-.253),(sign*2.53,.718,-.236),(sign*2.53,2.716,-.223),(sign*2.287,2.991,-.246),(sign*2.201,3.241,-.089)]
        pipe(path,.067,copper,BRASS,11)
        for p in path[1:4]:tube(p,.086,.083,bronze,BRASS,12)

