"""Removable porcelain services, coffee crema and a sliced berry gâteau."""
layout['drinks']=[]
def porcelain(s,colour):
    r=.093*s
    lathe(O,[(r*a,h*s) for a,h in [(.5,0),(.564,.013),(.793,.034),(.945,.078),(1.,.115),(1.024,.128),(.98,.132),(.922,.128),(.881,.079),(.692,.028),(.04,.022)]],ivory,CHINA,48,smooth=True)
    torus(Y*.129*s,r*.981,.0022,gold,BRASS,n=44)
    torus(Y*.115*s,r,.0022,colour,CHINA,n=42)
    torus(Y*.014*s,r*.577,.0026,colour,CHINA,n=38)
    # Curve out of the wall, never in through the drink.
    path=[V((x,y,0))*s for x,y in [( .089,.101),(.102,.106),(.12,.113),(.134,.110),(.145,.101),(.148,.087),(.144,.074),(.133,.059),(.117,.047),(.097,.038),(.078,.037)]]
    pipe(path,.0097*s,ivory,CHINA,12)
    for v in [path[0],path[-1]]:
        ball(v,(.008*s,.014*s,.013*s),colour,CHINA,n=11,v=5)
    # The cobalt ornament is enamel on the outer wall. Project every
    # petal onto the actual lathed profile so no paint enters the cup.
    def wall_at(x,y,offset=.00085):
        t=min(1.,max(0.,(y/s-.034)/.044))
        radius=r*(.793+(.945-.793)*t)
        if y>.078*s:radius=r*(.945+(.055*(y/s-.078)/.037))
        return V((x,y,sqrt(max(.00001,radius*radius-x*x))+offset))
    for i in range(8):
        if i==2:continue
        with frame(m=ry(i*tau/8)):
            for j in range(5):
                def petal(u,v):
                    a=u*pi
                    x=sin(a)*.0055*s*(v-.5)*2.
                    y=(.001+.017*u)*s
                    d=rz(j*tau/5.)@V((x,y,0))
                    return wall_at(d.x,.074*s+d.y)
                grid(petal,6,2,colour,CHINA)
            ball(wall_at(0,.074*s),(.004,.004,.0015),gold,BRASS,n=9,v=4)
            for j in [-1,1]:
                grid(lambda u,v:wall_at((.003+u*.018)*s*j,(.056-.013*u+.006*(v-.5)*sin(pi*u))*s),8,2,teal,CHINA)
def drinks(tag,flavour,origin,yaw,scale,colour):
    with frame(origin,yaw):
        label='Move'+tag
        part(label)
        porcelain(scale,colour)
        pin('rim'+tag,(0,.124*scale,0))
        lev=.102*scale
        part(label+'Fill',Y*lev)
        radius=.0802*scale
        tube(Y*lev,radius,.003,'572418' if flavour=='coffee' else 'ac4b16',5,50)
        torus(Y*(lev+.0017),radius-.0019,.0019,'d98d44' if flavour=='coffee' else 'f8bb60',5,n=45)
        if flavour=='coffee':
            # Flecked crema and layers of milk poured across the surface.
            for i in range(8):
                z=-.037+.0093*i
                size=.0525-.00071*i*i
                for side in [-1.,1.]:
                    def cream(u,v):
                        a=pi*u
                        stroke=sin(a)**.56*(.0091-.00043*i)
                        reach=size*(1.-cos(a))*.5
                        ox=reach+.003*sin(a)*v
                        oz=z+.012*u*u-.009*sin(a)+stroke*(v-.5)
                        return (ox*side+.003*sin(oz*72),lev+.00275+.000037*i,oz)
                    grid(cream,21,4,'ffe8c6',5)
            pipe([(.003*sin(z*72.),lev+.00336,z) for z in [-.054+.0036*i for i in range(30)]],.00131,'fff3d7',5,7)
            for side in [-1.,1.]:
                def leaf(u,v):
                    return (side*.011*sin(pi*u)**.72*v,lev+.0036,.031+u*.02+.006*v)
                grid(leaf,10,4,'ffe5bd',5)
            for j in range(61):
                a=R(0,tau)
                ball(ry(a)@X*R(.061,.069)+Y*(lev+.002),R(.00062,.00167),pick(['cc8544','ffc879','f0b571']),5,n=5,v=3)
        else:
            for i in range(14):
                a=i*.111+.1
                ball(ry(a)@X*(radius-.004)+Y*(lev+.002),R(.00068,.00174),'ffd792',5,n=6,v=3)
        layout['drinks'].append([tag,flavour,scale,yaw])
with frame((-1.886,0,-2.511),-.019):
    drinks('Coffee','coffee',(-.749,.89,.321),-.032,.894,'8d3230')
    drinks('Ceylon','tea',(.749,.89,.321),.032,.894,navy)
drinks('RoseTea','tea',(-7.084,4.331,1.753),-pi/2,.85,wine)
part('MoveCup',(-7.084,4.386274,2.411681))
with frame((-7.084,4.331,2.389),-pi/2):
    porcelain(.85,navy)
# The old pointed wedge on the paddle is now a rounded rose-and-strawberry
# cheesecake. Each side of the cut owns its crumb, coulis, fruit and glaze.
def berry(p,s,seed):
    with frame(p,ry(.367*seed)@rz(.174*(-1)**seed)):
        def fruit(u,v):
            a=u*tau
            radius=s*.025*max(.008,sin(pi*(.116+.883*v)))**.667*(1.17-.471*v)
            return (radius*cos(a),s*.058*v,radius*sin(a))
        grid(fruit,24,15,'c62e33',5,flip=True)
        for i in range(32):
            v=.109+.78*(i+.37)/32.
            u=i*.38196
            ball(fruit(u,v),(.0011*s,.0016*s,.0011*s),'fbc68c',5,n=5,v=3)
        for i in range(5):
            with frame(m=ry(i*tau/5)):
                ball((0,.002,.016*s),(.007*s,.002,.018*s),'668638',LEAF,rx(.197),9,4)
def rosette(center,scale):
    with frame(center):
        def cream(u,v):
            a=tau*u
            r=.0211*(1.+.168*sin(7*a+v*4.2))*scale*(1.-v**1.53)
            return (cos(a)*r+.006*v*v*scale,.0367*scale*v,r*sin(a))
        grid(cream,36,9,'fff1d2',26,flip=True)
def edge_line(x):
    # A curved rear crust and a blunt rounded tip.
    d=max(.0,.124-x)
    r=.016+.297*d
    if x<-.098:r*=sqrt(max(.00013,1.-((x+.098)/.031)**2))
    if x>.104:r*=sqrt(max(.00013,1.-((x-.104)/.02)**2))
    return r
with frame((-1.886,.0,-2.511),-.019):
    with frame((-1.009,.885,.465),-.164):
        for i,(a,b) in enumerate([(-.129,.002),(.002,.124)]):
            part('MoveSlice'+('B' if i else ''),((a+b)/2,.092,0))
            points=[]
            for side in [-1,1]:
                for j in range(29):
                    u=(j/28. if side<0 else (28-j)/28.)
                    x=a+(b-a)*(.5-.5*cos(pi*u))
                    points.append(V((x,0,side*edge_line(x))))
            ct=V(((a+b)/2,0,0))
            def layer(y,height,c,k,bevel):
                lines=[]
                for inset,h in [(bevel,0),(.0,bevel),(.0,height-bevel),(bevel,height)]:
                    line=[]
                    for n,q in enumerate(points):
                        v=q.lerp(ct,inset/.079)
                        v.y=y+h+.00058*sin(n*.871+height*600)
                        line.append(G.vert(v))
                    if lines:
                        last=lines[-1]
                        for n in range(len(line)):
                            j=(n+1)%len(line)
                            G.face([last[n],line[n],line[j],last[j]],c,k,[(n/30,0),(n/30,.118),((n+1)/30,.118),((n+1)/30,0)],True)
                    lines.append(line)
                for side in [0,-1]:
                    ids=lines[side]
                    middle=G.vert(ct+Y*(y+(height if side else 0)))
                    for j in range(len(ids)):
                        n=(j+1)%len(ids)
                        tri=[middle,ids[j],ids[n]]
                        if side:tri.reverse()
                        G.face(tri,c,k,[(.5,.5),(.22,.26),(.38,.514)])
            for y,h,c,k,d in [(.036,.016,'b57332',24,.002),(.051,.029,'f3ba68',26,.003),
                               (.079,.012,'fff2cf',26,.002),(.09,.008,'bc3638',5,.002),
                               (.097,.024,'edb469',26,.003),(.12,.025,'f5e5c8',26,.004),
                               (.144,.004,'f09283',5,.0011)]:
                layer(y,h,c,k,d)
            for j in range(47):
                x=R(a+.005,b-.005)
                level=R(.055,.075) if j%2 else R(.101,.116)
                ball((x,level,edge_line(x)*(.985 if j%3 else -.985)),(.0012,.0016,.0014),pick(['b0753a','c9934c','f8d98b']),26,n=5,v=3)
            if i==0:
                for j in range(6):rosette((-.101+.007*sin(pi*j/5),.143,(j-2.5)*.026),.82)
                berry((-.056,.144,.022),1.09,2)
                berry((-.044,.144,-.028),.814,3)
                for j in range(3):
                    ball((-.053,.157,-.046),(.012,.003,.029),'78984a',LEAF,ry(j*.87)@rx(.21),10,5)
            else:
                rosette((.027,.143,.004),1.01)
                berry((.062,.146,.002),.83,4)
                rosette((.098,.144,.004),.52)
        pin('slice',(-.034,.133,.0))
