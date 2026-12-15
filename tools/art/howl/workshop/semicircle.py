"""A radial compass lays out the arc, its rail and the walkable footprint."""
bronze="946038";brass="c08c4b"
center=V((4.125,3.45,-5.139))
RADIUS=1.988
railing=1.941
sectors=32
width=2*railing
layout['lookout']=[*center,RADIUS,railing,sectors]
def spoke(t,r,h):
    return V((sin(t)*r,h,-cos(t)*r))
def rail_points(r,y):
    return [spoke(pi*(i/96.-.5),r,y) for i in range(97)]
part('NorthLookout',center)
with frame(center):
    # One convex floor with no adjoining triangles at coincident heights.
    # Overlap the landing by 38 mm inside the door, never the walking skins.
    ring=[center+spoke(pi*(j/sectors-.5),RADIUS,.0) for j in range(sectors+1)]
    ring[0].z+=.038;ring[-1].z+=.038
    layout['walk_prisms']=[[list(v-Y*h) for h in [.0,.187] for v in ring]]
    # Dovetailed planks cut right to the circular rim. The continuous
    # dark backing sits 13 mm below their tops and closes every joint.
    for y in [-.013,-.167]:
        grid(lambda u,v:spoke(pi*(u-.5),RADIUS*max(.0001,v),y),92,2,beam,WOOD,flip=y<-.1)
    grid(lambda u,v:spoke(pi*(u-.5),RADIUS,-.013-.155*v),94,2,walnut,WOOD)
    box((0,-.093,.009),(2*RADIUS,.141,.046),walnut,WOOD,.006)
    top=RADIUS-.027
    for j in range(13):
        a=.002+j*top/13.
        b=(j+1)*top/13.-.0015
        def chord(u,v):
            depth=a+(b-a)*v
            return V(((2.*u-1.)*sqrt(max(.0001,top*top-depth*depth)),0.,-depth))
        c=pick(['885435','955d3b','925b37','875035','915a3b'])
        grid(chord,8,9,c,WOOD,uv=(3.2,.187))
        for k in [.0,1.]:
            grid(lambda u,v:chord(u,k)-Y*.019*v,8,1,beam,WOOD)
        for sign in [-1,1]:
            nail=chord(.0 if sign<0 else 1.,.5)-X*sign*.067
            if j<12:tube(nail+Y*.0025,.009,.004,bronze,BRASS,9)
    for r,h,thick,c in [(RADIUS-.026,-.026,.031,honey),(RADIUS,-.082,.015,bronze),(RADIUS-.004,-.149,.024,beam)]:
        pipe(rail_points(r,h),thick,c,BRASS if c==bronze else WOOD,10)
    # The curved rail has a warm hand-polished crown over a thin iron web.
    for h,t,c in [(.146,.018,black),(.358,.017,black),(.958,.019,black),(1.039,.034,walnut),(1.076,.015,honey)]:
        pipe(rail_points(railing,h),t,c,IRON if c==black else WOOD,11)
    for j in range(sectors):
        angle=pi*((j+.5)/sectors-.5)
        radius=railing*cos(.5*pi/sectors)
        hit(spoke(angle,radius,.984),(2*railing*sin(.5*pi/sectors)+.012,1.968,.076),ry(-angle))
    posts=16
    for j in range(posts+1):
        t=pi*(j/posts-.5)
        q=spoke(t,railing,0.)
        fat=j%4==0
        r=.029 if fat else .019
        tube(q+Y*.517,r,1.056,black,IRON,n=12)
        for h,m in [(.092,1.67),(.336,1.25),(.968,1.44)]:
            tube(q+Y*h,r*m,.063,copper,BRASS,n=11)
            torus(q+Y*(h+.015),r*m,.0045,champagne,BRASS,n=14)
        if fat:
            tube(q+Y*1.095,.042,.104,bronze,BRASS,n=12)
            ball(q+Y*1.166,.06,brass,BRASS,n=12,v=8)
        else:ball(q+Y*1.084,.031,gold,BRASS,n=10,v=6)
        if j==posts:break
        a=t+.5*pi/posts
        with frame(spoke(a,railing-.012,0.),ry(-a)):
            torus(Y*.661,.156,.012,'725136',BRASS,rx(pi/2),n=26,ratio=1.64)
            for sign in [-1.,1.]:
                scroll=[]
                for k in range(21):
                    v=k/20.
                    rad=.065*(1.-.81*v)
                    scroll.append((sign*(.072+rad*cos(v*tau*1.36)),.663+sign*(.088+.087*sin(v*tau*1.36)*(1.-v)),0.))
                pipe(scroll,.007,'403530',IRON,6)
            rod(Y*.358,Y*.955,.007,black,IRON,8)
            ball(Y*.662,(.026,.041,.021),gold,BRASS,n=9,v=5)
    # Short straight returns flank the wall, leaving the door and hinge clear.
    for side in [-1.,1.]:
        a=V((side*.852,0.,0.))
        b=V((side*railing,.0,.0))
        for y,r in [(.141,.019),(.761,.018),(1.047,.036)]:
            rod(a+Y*y,b+Y*y,r,walnut if y>1. else black,WOOD if y>1. else IRON,10)
        for i in range(4):tube(a.lerp(b,i/4.)+Y*.519,.022,1.061,black,IRON,n=9)
        hit((a+b)*.5+Y*.993,(railing-.85,1.986,.117))
        # Structural arc and its two load paths under the deck.
        span((side*.47,-.179,.07),(side*.91,-.162,-1.643),.119,.112,cherry,WOOD,.011)
        span((side*.76,-1.034,.071),(side*.91,-.176,-1.632),.078,.091,black,IRON,.009)
        span((side*.76,-1.068,.071),(side*.76,-.129,.071),.113,.119,walnut,WOOD,.009)
        ball((side*.76,-.973,.0),.066,copper,BRASS,n=10,v=6)
