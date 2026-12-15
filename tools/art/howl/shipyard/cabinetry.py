"""Shingles, timber joints, ridge flashings and gutters. All surfaces follow
the original casting in the coordinate frames of its measured dormers.
Fresh clay is laid in courses, with an exposed curved nose, side returns,
dark undercut, taper, upper lap, and different kiln colours on each piece.
"""
TILE=6
TIMBER=7
clay=['b87948','a7643d','b47b43','b5663a','c78a4e','a96238','b87d4c','a6643e','9b5832']
smoked=['936542','845237','744432','98633c','ad7041','925834','82543c']
zinc=['415160','455363','3d4d5d','53606a','5c6467','3e535e']
old=['624632','504337','67533a','654933','725038']
oak=['9a6a45','97683c','8c603c','8a5c38','b18054','905d36']
copper='996240'
dark='34343b'
verdigris='355950'
gold='c69757'
def survey_box(row):
    o=V(row['center']);m=ry(row['yaw'])
    def scan(x,y):
        face,n,index,d=survey.ray_cast(o+m@V((x,y,-1.6)),m@Z,3.7)
        return (d-1.6,abs(n.y)) if face is not None else (3.,0.)
    return scan

# Positions measured on each independent roof, not a common house grid.
# left,right,lower eave,ridge,front lip,side slope,rise slope,taper,rows,material
roofs={
    0:(-.638,1.537,.701,1.43,-.233,.061,.966,.289,6,clay),
    1:(-.731,1.323,.823,1.649,-.207,-.029,.763,.211,6,smoked),
    3:(-.483,1.152,.489,1.151,-.087,.108,1.219,.063,6,clay),
    5:(-1.281,.67,.426,1.387,-.271,-.011,1.11,.19,7,clay),
    8:(-2.062,2.054,1.023,2.22,.057,.014,.435,.043,8,clay),
    9:(-1.194,1.195,.724,1.358,-.074,.001,1.219,.326,6,smoked),
}
part('HandLaidRoofs')
total=0
for slot,(left,right,bottom,top,lip,skew,slope,taper,rows,colours) in roofs.items():
    rec=links[slot]
    ray=survey_box(rec)
    with frame(rec['center'],ry(rec['yaw'])):
        middle=(left+right)/2.
        def front(x,y):
            z=lip+(y-bottom)*slope+(x-middle)*skew
            if slot==8:z+=.052*(x+.118)**2
            if slot==5:z-=.129*(x+.118)**2
            if slot==9:z-=.008*x*x
            return z
        def sample(x,y):
            f=front(x,y)
            z,ny=ray(x,y)
            if abs(z-f)<.205:return min(z-.027,f+.075)
            return f-.013
        # Measured, gently smoothed longitudinal rails keep the small
        # tiles attached to the scanned, occasionally lumpy, roof.
        cols=36
        track=[]
        for j in range(rows+1):
            y=bottom+(top-bottom)*j/rows
            track.append([sample(left+(right-left)*k/cols,y)for k in range(cols+1)])
        def surface(x,y):
            u=max(.0,min(cols-.001,(x-left)*cols/(right-left)))
            v=max(.0,min(rows-.001,(y-bottom)*rows/(top-bottom)))
            a,b=int(u),int(v)
            i=u-a;j=v-b
            distance=(track[b][a]*(1.-i)+track[b][a+1]*i)*(1.-j)+(track[b+1][a]*(1.-i)+track[b+1][a+1]*i)*j
            return V((x,y,distance))
        def limits(t):
            return left+(right-left)*t*taper*t,right-(right-left)*t*taper*t
        def lining(u,v):
            x0,x1=limits(v)
            return surface(x0+u*(x1-x0),bottom+v*(top-bottom))+Z*.011
        grid(lining,24,rows,'513729',TIMBER,flip=True)
        for side in [0,1]:
            grid(lambda u,v:lining(side,u)+Z*v*.061,rows*3,1,dark,IRON)
            pipe([lining(side,j/(rows*3))-Z*.007 for j in range(rows*3+1)],.024,copper,BRASS,8)
        for j in range(rows):
            y=bottom+(top-bottom)*j/rows
            extent=(top-bottom)/rows
            lo,hi=limits(j/rows)
            lo1,hi1=limits((j+1)/rows)
            count=max(4,round((hi-lo)/(.198 if slot==8 else .184)))
            cuts=[0.]+[(k+(.411 if j%2 else .0))/count for k in range(1,count)]+[1.]
            for a,b in zip(cuts,cuts[1:]):
                colour=pick(colours)
                if (total*83+slot*17)%7!=0:
                    q=pick(colours)
                    colour="".join("%02x"%round(.64*int(colour[n:n+2],16)+.36*int(q[n:n+2],16)) for n in (0,2,4))
                bow=R(.021,.034);skew0=R(-.006,.006);height=R(.001,.011)
                def shell(u,v):
                    t=a+(b-a)*u
                    x=lo+(hi-lo)*t
                    x+=((lo1-lo)*(1.-t)+(hi1-hi)*t)*v
                    x+=(.5-u)*.0031
                    sag=.014*(.61-(u-.5)**2*4.)
                    yy=y+v*extent-(1.-v)*(sag+.009+skew0*(u-.5))
                    q=surface(x,yy)
                    if yy<bottom:q.z-=(bottom-yy)*slope
                    q.z-=height+.008+.034*(1.-v)+bow*sin(u*pi)**.64
                    q.y+=.014*(1.-v)*sin(u*pi)
                    return q
                grid(shell,6,3,colour,TILE,flip=True)
                grid(lambda u,v:shell(u,0)+V((0.,-.016,.058))*v,6,1,pick(['673925','73402a','78452b']),TILE)
                for end in (0.,1.):
                    grid(lambda u,v:shell(end,u)+Z*v*(.035-.013*u),3,1,'623421',TILE)
                if (total+slot)%7==0:
                    q=shell(.511,.233)
                    ball(q-Z*.005,(.007,.009,.005),copper,BRASS,n=6,v=3)
                total+=1
        rail=[surface(left+(right-left)*j/23.,bottom)-Y*.061+Z*.003 for j in range(24)]
        pipe(rail,.043,'3c3434',IRON,10)
        pipe([q-Z*.037+Y*.014 for q in rail],.008,copper,BRASS,7)
        for n in range(2,23,4):
            q=rail[n]
            torus(q,.044,.008,verdigris,BRASS,rz(pi/2),n=12)
            span(q+Y*.018,q+Z*.185+Y*.038,.016,.023,copper,BRASS)
        for s in [-1,1]:
            q=rail[0 if s<0 else -1]
            ball(q,(.042,.048,.041),copper,BRASS,n=10,v=5)
        print('Courses',rec['name'],rows)
print('Shingles',total)

# Timber posts turn the painted diagonals and broad plaster into a tied
# frame. Studs, laps and strapped pipe joints follow actual wall samples.
walls={
    0:(-.566,1.487,-.855,.568,.061,.0),
    1:(-.642,1.392,-.817,.659,.091,-.034),
    3:(-.422,.996,-.682,.412,.116,.138),
    5:(-1.219,.55,-1.57,.34,.094,-.073),
    8:(-1.791,1.806,-.7,.874,.217,.061),
    9:(-1.024,1.041,-.566,.648,.094,.0),
    11:(-.642,.568,-.861,1.094,.007,.0)
}
part('OakAndDownpipes')
for slot,(left,right,bottom,top,base_z,slant) in walls.items():
    rec=links[slot]
    ray=survey_box(rec)
    def face_point(x,y,forward=.0):
        z=base_z+slant*x
        if slot==8:z+=.048*x*x
        hit,_=ray(x,y)
        if abs(hit-z)<.17:z=min(z+.008,hit)
        return V((x,y,z-forward))
    with frame(rec['center'],ry(rec['yaw'])):
        def tie(a,b,size,colour,front):
            a=V(a);b=V(b)
            n=max(2,round((a-b).length/.329))
            path=[face_point(*a.lerp(b,i/n),front) for i in range(n+1)]
            for i in range(n):
                span(path[i],path[i+1],size,size*.864,colour,TIMBER,.004)
            for q in [path[0].lerp(path[1],.24),path[-1].lerp(path[-2],.24)]:
                ball(q-Z*(size*.488),(.011,.011,.006),gold,BRASS,n=8,v=4)
        pal=old if slot in [1,8,9,11] else oak
        for x in [left,right]:
            tie((x,bottom),(x,top),.084,pick(pal),.038)
            for y in [bottom+.109,top-.069]:
                q=face_point(x,y,.045)
                box(q,(.104,.079,.098),copper if slot!=9 else verdigris,BRASS,.009)
                ball(q-Z*.054,.012,gold,BRASS,n=7,v=4)
        tie((left-.047,top),(right+.047,top),.085,pick(pal),.059)
        tie((left-.058,bottom),(right+.058,bottom),.093,pick(pal),.068)
        if slot in [0,1,3,5]:
            y=-.397 if slot!=3 else -.344
            tie((left,y),(right,y),.046,pick(pal),.024)
            div={0:.5065,1:.424,3:.294,5:-.3385}[slot]
            tie((div,bottom),(div,top),.056,pick(pal),.033)
            for a,b in [(left,div),(div,right)]:
                if slot==5:
                    tie((a+.041,bottom+.102),(b-.045,y-.037),.061,pick(pal),.039)
                else:
                    m=(a+b)/2
                    tie((a+.032,y-.023),(m,bottom+.032),.047,pick(pal),.046)
                    tie((m,bottom+.032),(b-.032,y-.023),.047,pick(pal),.046)
        if slot in [0,1,5,8,11]:
            x=right-.103 if slot!=5 else left+.128
            y=top+.093
            spout=face_point(x,top,.09)
            depth=face_point(x,bottom,.079)
            line=[spout+Y*.121-Z*.042,spout,spout-Y*.078,depth+Y*.064,depth,depth-Y*.066-Z*.058]
            pipe(line,.031,verdigris,BRASS,11)
            for pt in [line[0],line[2],line[4],line[5]]:
                tube(pt,.038,.046,copper,BRASS,n=10)
                torus(pt,.04,.004,old[0],IRON,n=10)
        if slot==9:
            # A small bone-coloured eyebrow on the dormer under the eave.
            for s in [-1.,1.]:
                tie((s*.347,top-.019),(s*.347,bottom+.031),.048,'655034',.042)
        if slot==8:
            for s in [-1.,1.]:
                q=face_point(s*1.529,.757,.274)
                rod(q+Y*.179,q,.012,dark,IRON,7)
                ball(q,(.054,.079,.054),'ffcb76',LAMP,n=11,v=6)
                for h in [-.062,.062]:tube(q+Y*h,.051,.018,old[0],BRASS,n=10)


# Standing zinc seams follow each individual rise on the existing domes.
# Break the flashing at skylights, chimneys, and larger changes in slope.
part('DomeSeams')
def drape(points,r,colour,gap=.225,metal=BRASS,studs=False):
    strip=[]
    def end():
        if len(strip)>2:
            pipe(strip,r,colour,metal,7)
            if studs:
                for q in strip[1:-1:5]:ball(q+Y*r,r*1.078,'aa784e',BRASS,n=6,v=4)
        strip.clear()
    for point in points:
        if point is None or (strip and (strip[-1]-point).length>gap):end()
        if point is not None:strip.append(point)
    end()

def roof_ray(x,z,high=6.784,low=3.65):
    p,n,i,d=survey.ray_cast((x,high,z),(0,-1,0),high-low)
    if p is None or not low<p.y<high-.039 or abs(n.y)<.408:return None
    if n.y<0:n=-n
    return p+n*.011
for j in range(37):
    a=tau*(j+.283)/37.
    path=[]
    for k in range(38):
        r=.942+k*.071
        p=roof_ray(.122+cos(a)*r,.162+sin(a)*r)
        if p and p.y<6.164:
            path.append(p)
        else:path.append(None)
    drape(path,.011 if j%4 else .016,'465463' if j%4 else '8b6a50',.153,BRASS,j%3==1)
for j,rad in enumerate([1.715,2.349,3.034,3.175]):
    pts=[]
    for i in range(161):
        a=i*tau/160.
        p=roof_ray(.122+cos(a)*rad,.162+sin(a)*rad)
        if p and p.y<6.16:pts.append(p)
        else:pts.append(None)
    drape(pts,.017 if j<3 else .027,'414951' if j in [1,3] else '885e42',.207,BRASS,j==2)

# The upper tank has a copper welt above and below the painted row of
# windows. It turns the corners of the casting and stops at attachments.
def radial(a,y,radius):
    axis=V((cos(a),0.,sin(a)))
    p,n,i,d=survey.ray_cast(V((.19,y,.21))+axis*radius,-axis,radius-1.82)
    if p is None or abs(axis.dot(n))<.603:return None
    if d<.526 or d>1.766:return None
    return p+axis*.018
for y,col,r in [(2.688,'393f44',.035),(2.767,'9a704a',.013),(3.786,'7f634a',.019),(3.858,'434f56',.038)]:
    arc=[]
    for k in range(169):
        a=k*tau/168.
        q=radial(a,y,4.359)
        if q is not None and -1.122<q.x<.58 and q.z>2.19 and y>2.78:q=None
        arc.append(q)
    drape(arc,r,col,.21,BRASS,r<.023)
for k in range(19):
    a=k*tau/19.+.241
    path=[]
    for j in range(12):
        q=radial(a,2.816+.078*j,4.359)
        if q is None or any((q-V(port['center'])).length<max(port['size'])*.84 for port in links):
            path.append(None)
        else:path.append(q)
    drape(path,.015,'50493e',.126,IRON,True)

part('Cornices')
# Paired eave lamps and shaped braces frame the original doors.
for i in [4,8,9,10,11,12,13]:
    m=links[i]
    with frame(m['center'],ry(m['yaw'])):
        w,h=m['size']
        half=w*.5
        crown=h*.5
        if i in [4,10,11,12,13]:
            box((0,-crown-.082,-.059),(w+.132,.038,.157),verdigris,TIMBER,.006)
            for s in [-1.,1.]:
                x=(half+.053)*s
                y=-crown-.097
                span((x,y,-.138),(x,y-.139,.071),.036,.045,copper,BRASS,.004)
                tube((x,-.01,-.073),.014,h*.87,pick(old),TIMBER,n=9)
                for height in [-.37*h,.0,.36*h]:
                    tube((x,height,-.073),.024,.039,gold,BRASS,n=8)
                if i in [10,11,13]:
                    arc=V((s*(half+.027),crown-m['arch']+.014,-.054))
                    ball(arc,.027,copper,BRASS,n=8,v=4)
                    span(arc,arc+V((s*.028,crown*.44,.0)),.032,.035,walnut,TIMBER,.003)
            if i in [10,11,13]:
                for s in [-1.,1.]:
                    span((.0,crown+.127,.036),(s*(half+.122),crown-.083,-.083),.049,.058,old[2],TIMBER,.006)
                    rod((.0,crown+.104,-.017),(s*(half+.126),crown-.096,-.128),.012,bronze,BRASS,7)
                ball((.0,crown+.121,-.015),.033,gold,BRASS,n=8,v=5)
        # Individual tiny iron finials and a brass roundel decorate the lintel.
        if i in [8,9]:
            for s in [-1.,1.]:
                x=s*(half+.068)
                for y in [-crown+.071,crown-m['arch']-.04]:
                    torus((x,y,-.063),.028,.005,copper,BRASS,rx(pi/2),13)
                    ball((x,y,-.074),(.009,.012,.012),gold,BRASS,n=9,v=5)
                box((x,-crown+.206,-.046),(.038,.304,.065),'6e4d37',TIMBER,.004)
        if i==11:
            for sign in [-1.,1.]:
                strip_begin=V((sign*.553,crown-.046,.127))
                rod(strip_begin,strip_begin+Y*.565,.017,copper,BRASS,7)
                span(strip_begin+Y*.562,V((0.,1.015,.088)),.071,.065,walnut,TIMBER,.006)
            med=V((0.,.691,.001))
            tube(med,.127,.042,'355352',TIMBER,22,rx(pi/2))
            torus(med-Z*.025,.125,.013,gold,BRASS,rx(pi/2),29)
            for j in range(8):
                axis=rz(j*pi/4)@X
                rod(med-Z*.037+axis*.022,med-Z*.037+axis*.102,.009,gold,BRASS,6,.002)
            ball(med-Z*.039,.023,champagne,BRASS,n=10,v=6)
