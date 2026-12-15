# All fittings work in a local frame: +Z faces the viewer.
def lantern(x,y,z,drop=.31):
    rod((x,y,z),(x,y-drop,z),.016,black,IRON)
    y-=drop
    lathe((x,y,z),[(.102,-.29),(.152,-.063),(.11,0)],'ffce76',LAMP,8)
    lathe((x,y,z),[(.178,-.085),(.071,.034),(.029,.076)],black,IRON,8)
    tube((x,y-.29,z),.119,.042,copper,BRASS,10)
    ball((x,y-.35,z),.042,gold,BRASS,n=8,v=5)
    for i in range(4):
        a=tau*i/4+pi/4
        rod((x+.149*cos(a),y-.064,z+.149*sin(a)),(x+.103*cos(a),y-.29,z+.103*sin(a)),.01,black,IRON,6)
def sconce(p):
    with frame(p):
        tube(O,.143,.05,copper,BRASS,18,rx(pi/2))
        pipe([(0,0,0),(0,.23,.17),(0,.25,.22),(0,.21,.28)],.022,gold,BRASS)
        lantern(0,.22,.28,.08)
def drape(x,y,z,w,h,c,tied=True):
    # Vary both depth and the hem. Tie bands also follow the gathers.
    for s in [-1,1]:
        def cloth(u,v):
            gather=sin(v*pi*.73)**3 if tied else 0
            reach=w*(.21-.124*gather)
            a=x+s*(w*.528+gather*.017-u*reach)
            wave=sin(u*9*pi+v*.34)
            f=z+.072*wave*(1.-gather*.52)+.14*(1-v)**2+.141*v**3
            b=y+h*(1.-v)-.033*(1.+wave)*v**4-.07*u*v**6
            return a,b,f
        grid(cloth,39,18,c,LINEN,uv=(w/5,h))
        grid(lambda u,v:cloth(u,.96+.036*v),39,2,champagne,BRASS)
        if tied:
            q=V(cloth(.57,.685))
            torus(q,.138,.013,edge,BRASS,n=14)
            rod(q+Z*.13,q+V((0,-.28,.14)),.012,honey,LINEN)
            ball(q+V((0,-.3,.14)),(.041,.08,.041),gold,BRASS)
def window(w,sill,h,cloth=None,arch_top=False,bars=3):
    r=w/2
    trans=.23*h if arch_top else 0.
    y=sill+h-trans
    box((0,sill-.015,.072),(w+.29,.135,.39),honey,WOOD,.019)
    box((0,sill-.115,.039),(w+.17,.092,.25),beam,WOOD,.012)
    for s in [-1,1]:
        box((s*(r+.028),sill+h/2,0),(.135,h+.07,.24),walnut,WOOD,.014)
        box((s*(r-.036),sill+h/2,.085),(.033,h,.086),edge,WOOD,.005)
    if not arch_top:apertures.append((G.name,B.copy(),A@Z,w,sill,h,bars))
    for alt in [y,sill+.05,sill+(h-trans)*.53]:
        first=len(G.tri)
        box((0,alt,0),(w,.075,.118),oak,WOOD,.006)
        box((0,alt+.034,.056),(w,.01,.02),edge,BRASS)
        if not arch_top and alt>sill+.06 and alt<y:mark(first,'Replace')
    first=len(G.tri)
    for j in range(1,bars):
        x=-r+w*j/bars
        box((x,(y+sill)/2,0),(.056,y-sill,.092),honey,WOOD,.006)
        box((x-.019,(y+sill)/2,.046),(.009,y-sill,.008),edge,WOOD)
    if arch_top:
        # Masonry spandrels terminate at the semicircular timber fanlight.
        def arc_fan(u,v):
            x=cos(u*pi)*r
            return x,y+trans*(sin(pi*u)*(1-v)+v),0.
        grid(arc_fan,32,2,beam,WOOD,uv=(w,trans))
        arch((0,y,.035),r,.051,honey,WOOD,trans/r)
        arch((0,y,.045),.31,.026,gold,BRASS,.84)
        for j in range(1,12):
            a=j*pi/12
            end=V((r*cos(a),y+trans*sin(a),.05))
            rod((0,y,.05),end,.017,walnut,WOOD,7)
        ball((0,y,.068),.112,gold,BRASS)
    else:
        for s in ([-1,1] if bars>1 else []):
            q=V((s*(r*.333 if bars%2 else .035),sill+h*.43,.077))
            rod(q,q+Z*.054,.017,gold,BRASS)
            rod(q+Z*.054,q+V((0,-.129,.092)),.021,gold,BRASS)
        mark(first,'Replace')
    if cloth:
        rod((-r-.27,sill+h+.076,.23),(r+.27,sill+h+.076,.23),.036,bronze,BRASS)
        for s in [-1,1]:ball((s*(r+.28),sill+h+.076,.23),.069,gold,BRASS)
        rails.append((G.name,B.copy(),A@Z,w,sill,h,cloth))
        first=len(G.tri)
        drape(0,sill-.27,.23,w+.18,h+.32,cloth)
        mark(first,'MoveDrapes'+str(sum(1 for row in ranges if row[-1].startswith('MoveDrapes'))))

def wall(width,height,openings=(),c='d3b78d',k=PLASTER,panels=True):
    # Openings (centre, width, height above floor, opening height).
    x=-width/2
    def field(l,r,a,b):
        if r-l<.001 or b-a<.001:return
        mid=(l+r)/2
        box((mid,(a+b)/2,0),(r-l,b-a,.16),c,k)
        if a<.1 and panels:
            for y,h,depth in [(.095,.19,.082),(.69,.062,.065)]:
                if y+h*.5<b:box((mid,y,.089),(r-l,h,depth),beam if y<.15 else oak,WOOD,.006)
            if b>.7:
                box((mid,.419,.084),(r-l,.478,.025),walnut,WOOD)
                count=max(1,int((r-l)/.44))
                for j in range(count):
                    box((l+(j+.5)*(r-l)/count,.42,.11),((r-l)/count-.023,.414,.035),cherry,WOOD,.011)
    for start,w,bottom,h in sorted(openings):
        l=start-w/2;r=start+w/2
        field(x,l,0,height)
        field(l,r,0,bottom)
        field(l,r,bottom+h,height)
        x=r
    field(x,width/2,0,height)
    box((0,height-.103,.064),(width,.2,.22),beam,WOOD,.013)

def wall_at(p,yaw,w,h,opens=(),color='dac69b',panels=True,solid=True):
    with frame(p,yaw):
        wall(w,h,opens,color,PLASTER,panels)
        if solid:hit((0,h*.5,0),(w,h,.18))
        for s in [-1,1]:box((s*(w/2-.068),h*.5,.04),(.16,h,.21),beam,WOOD,.015)

def door_frame(w,h):
    for s in [-1,1]:
        x=(w+.14)*s*.5
        box((x,h/2,0),(.143,h,.264),beam,WOOD,.012)
        for v in [.17,h-.1]:box((x,v,0),(.197,.156,.30),cherry,WOOD,.01)
        for z in [-.13,.13]:box((x,h*.5,z),(.041,h,.048),honey,WOOD,.006)
    box((0,h+.067,0),(w+.36,.165,.30),walnut,WOOD,.013)
    box((0,h+.17,0),(w+.50,.058,.34),edge,WOOD,.008)
    box((0,.016,0),(w,.036,.20),brass,BRASS,.01)

def medallion(p,motif):
    with frame(p):
        tube(O,.299,.036,gold,BRASS,36,rx(pi/2))
        tube(Z*.021,.269,.032,navy,VELVET,36,rx(pi/2))
        torus(Z*.039,.239,.009,champagne,BRASS,rx(pi/2))
        if motif=='Moon':
            tube((-.026,0,.044),.163,.02,champagne,BRASS,30,rx(pi/2))
            tube((.035,.04,.057),.153,.016,navy,VELVET,30,rx(pi/2))
            star((.085,.061,.067),.057)
            star((.122,-.068,.068),.032)
        elif motif=='Bath':
            ball((0,-.051,.06),(.103,.113,.021),pale,CHINA)
            lathe((0,-.05,.059),[(.102,0),(.074,.102),(.003,.228)],pale,CHINA,18,scale=(1,1,.18))
            for j in range(2):pipe([(-.26+.043*i,-.405-.085*j+.033*sin(i*1.16),.04) for i in range(13)],.013,gold,BRASS)
        elif motif=='Sun':
            ball((0,0,.058),(.119,.119,.028),gold,LAMP)
            for j in range(12):
                d=rz(tau*j/12)@Y
                rod(d*.14+Z*.058,d*.202+Z*.058,.021,champagne,BRASS,7,.006)
        else:flower((0,0,.057),.154,'9acdec',False,6)

def door(name,p,yaw,w,h,c,hinge=-1):
    old=G.name
    with frame(p,yaw):
        door_frame(w,h)
        part('Move'+name,(hinge*w*.5,0,0))
        box((0,h*.5,0),(w-.026,h-.044,.084),c,WOOD,.013)
        for s in [-1,1]:
            with frame(m=ry(0 if s==1 else pi)):
                for j in range(8):
                    box(((j-3.5)*w/8,h*.5,.046),(w/8-.011,h-.12,.019),c,WOOD)
                picture((0,h*.5,.06),(w-.14,h-.21),beam,WOOD,.066)
                picture((0,.47,.072),(w-.29,.61),honey,WOOD,.026)
                if name=='Sun':
                    # Glass cut-out effect is replaced by open double doors on the balcony.
                    star((0,.43,.096),.142)
                medallion((0,1.49,.092),name)
                x=-hinge*s*(w*.5-.13)
                tube((x,1.02,.094),.081,.05,bronze,BRASS,18,rx(pi/2))
                ball((x,1.02,.176),.066,gold,BRASS)
                for j in [0,1]:
                    q=(hinge*s*(w*.5-.106),.31+j*1.64,.089)
                    box(q,(.19,.073,.035),brass,BRASS,.008)
    part(old)
def lamp(p,scale=1):
    lathe(p,[(.164,0),(.169,.04),(.082,.085),(.066,.127),(.103,.201),(.054,.292),(.043,.39)],copper,BRASS)
    lathe(V(p),[(.256,.328),(.227,.42),(.177,.513),(.127,.632)],white,MOSAIC,36,caps=False)
    for y,r in [(.33,.256),(.632,.134)]:torus(V(p)+Y*y,r,.013,gold,BRASS)
    for j in range(10):
        d=ry(tau*j/10)@Z
        rod(V(p)+d*.256+Y*.33,V(p)+d*.134+Y*.63,.008,bronze,BRASS,6)
    ball(V(p)+Y*.685,.049,champagne,BRASS)
def vase(p,r,h,c,k=CHINA):
    lathe(p,[(r*a,h*b) for a,b in [(.69,0),(.71,.06),(1,.33),(.94,.64),(.46,.82),(.45,.95),(.56,.98),(.55,1),(.39,1),(.35,.86)]],c,k,16,smooth=True)
    torus(V(p)+Y*h*.723,r*.72,r*.046,gold,BRASS,n=14)
def bouquet(p,r=.109,h=.237,flowers=6):
    vase(p,r,h,pick(pots))
    for j in range(flowers):
        a=j*2.4
        q=V(p)+V((.132*cos(a),h+R(.105,.32),.127*sin(a)))
        rod(V(p)+Y*.74*h,q,.005,'546635',LEAF,5)
        ball(q-Y*.113,(.069,.026,.012),pick(leaves),LEAF,rz(a),8,4)
        with frame(q,ry(a*.36)):flower(O,.047,pick([milk,wine,ivory,'e58b72']),False,6)

def chest(p,w,h,d,color=walnut,cols=2,rows=3):
    x,y,z=p
    box((x,y+h*.477,z),(w,h*.955,d),color,WOOD,.018)
    box((x,y+h-.027,z),(w+.08,.068,d+.063),honey,WOOD,.014)
    for i in range(cols):
        for j in range(rows):
            q=V((x+((i+.5)/cols-.5)*(w-.08),y+.059+(j+.5)*(h-.18)/rows,z+d*.5))
            box(q,((w-.098)/cols-.022,(h-.18)/rows-.019,.055),color,WOOD,.012)
            box(q+Z*.032,(.123,.042,.014),bronze,BRASS,.004)
            ball(q+Z*.067,.026,gold,BRASS,n=8,v=5)
    hit((x,y+h*.5,z),(w,h,d))
def shelf(p,w,h,d,color=walnut,rows=4):
    x,y,z=p
    box((x,y+h*.5,z-d*.48),(w,h,.055),beam,WOOD,.012)
    for s in [-1,1]:box((x+s*(w*.5-.043),y+h*.5,z),(.086,h,d),color,WOOD,.014)
    for i in range(rows+1):box((x,y+i*h/rows,z),(w+.028,.063,d),color,WOOD,.009)
    hit((x,y+h*.5,z),(w,h,d))
bronze='8b572d'
brass='ce8a40'

def plate(p,r,c=milk,k=CHINA,detail=True,paint=IVY):
    # One profile from the foot to the well. Radial UVs keep the enamel
    # motif continuous across the rolled rim, even on upright shelf plates.
    profile=[(.61,.003),(.69,.003),(.73,.012),(.984,.037),(1.,.043),(.992,.047),(.942,.046),(.894,.043),(.768,.024),(.69,.018),(.01,.018)]
    h=min(1.,r/.221)
    with frame(p):
        lathe(O,[(r*a,y*h) for a,y in profile[:5]],c,k,36,caps=False,smooth=True)
        tube((0,.005,0),r*.648,.005,c,k,29)
        last=[]
        for index,(scale,y) in enumerate(profile[4:]):
            rad=r*scale
            row=[G.vert((rad*cos(i*tau/48),y*h,rad*sin(i*tau/48))) for i in range(48)]
            def mapping(rad,i):
                return (.5+.49*rad*cos(i*tau/48),.5+.49*rad*sin(i*tau/48))
            if last:
                prior=profile[index+3][0]
                for i in range(48):
                    u=(i+1)%48
                    G.face([last[i],row[i],row[u],last[u]],white if detail else c,paint if detail else k,
                        [mapping(prior,i),mapping(scale,i),mapping(scale,u),mapping(prior,u)],True)
            last=row
        tube(Y*.018*h,.011*r,.001,ivory,k,12)
        if detail:torus(Y*.045*h,.999*r,.00187,edge,BRASS,n=40)
def cup(p,s=1,c=ivory,motif=teal,filled=True):
    with frame(p):
        r=.093*s
        lathe(O,[(r*a,h*s) for a,h in [(.5,0),(.6,.02),(.87,.04),(1,.113),(1.03,.129),(.91,.129),(.76,.016)]],c,CHINA,21,smooth=True)
        torus(Y*.127*s,r,.003,gold,BRASS)
        torus((r,.069*s,0),r*.46,.012,ivory,CHINA,rx(pi/2),n=14)
        if filled:tube(Y*.114*s,r*.891,.005,'6f2817',CHINA,26)
        torus(Y*.115*s,.093*s,.0024,motif,CHINA,n=28)
        for i in range(6):
            with frame(ry(i*tau/6)@V((0,.078*s,r*.933)),ry(i*tau/6)@rx(-.145)):
                flower(O,.019,motif,n=5)
def tea(p,c=teal,s=1):
    with frame(p):
        dims=[(.092,0),(.128,.025),(.157,.125),(.151,.17),(.129,.221),(.086,.254),(.085,.266),(.064,.281),(.006,.298)]
        lathe(O,[(a*s,b*s) for a,b in dims],c,CHINA,26,smooth=True)
        for h,r in [(.232,.118),(.256,.093),(.047,.136)]:torus(Y*h*s,r*s,.005,gold,BRASS)
        ball(Y*.31*s,.03*s,gold,BRASS)
        torus((.154*s,.145*s,0),.081*s,.017*s,c,CHINA,rx(pi/2),n=17,ratio=1.23)
        rod(V((-.119,.111,0))*s,V((-.189,.154,0))*s,.056*s,c,CHINA,15,.033*s)
        rod(V((-.189,.154,0))*s,V((-.253,.259,0))*s,.033*s,c,CHINA,15,.025*s)
        torus(V((-.25,.26,0))*s,.027*s,.004,gold,BRASS)
        for i in range(9):
            with frame(ry(tau*i/9)@V((0,.121*s,.157*s)),tau*i/9):flower(O,.024*s,teal if c==ivory else milk,False,5)
def chair(p,yaw):
    with frame(p,yaw):
        hit((0,.315,0),(.59,.63,.575))
        for s in [-1,1]:
            for t in [-1,1]:
                turned((s*.213,0,t*.204),.467,.046,walnut,WOOD,9)
            rod((s*.21,.208,-.205),(s*.21,.208,.197),.024,walnut,WOOD)
        box((0,.458,0),(.56,.084,.534),honey,WOOD,.031)
        ball((0,.522,0),(.276,.053,.241),teal,VELVET,n=12,v=7,e=.51)
        pts=[(-.244,.489,-.218),(-.24,.831,-.26)]+[(.24*cos(a),.878+.21*sin(a),-.283) for a in [pi-i*pi/12 for i in range(13)]]+[(.24,.831,-.26),(.244,.489,-.218)]
        pipe(pts,.028,cherry,WOOD,10)
        for k in range(-2,3):
            x=.075*k
            rod((x,.5,-.216),(x,1.07-x*x*1.47,-.283),.013,honey,WOOD,8)
def clock(p,r=.29):
    with frame(p):
        tube(O,r,.11,walnut,WOOD,34,rx(pi/2))
        tube((0,0,.061),r*.88,.014,white,CLOCK,48,rx(pi/2))
        torus(Z*.076,r*.925,r*.042,gold,BRASS,rx(pi/2),32)
        for i in range(12):
            m=rz(tau*i/12)
            box(m@V((0,r*.754,.079)),(.019,r*.166,.014),walnut,WOOD,0,m)
        for a,l in [(.98,.58),(-1.12,.79)]:
            rod((0,0,.092),rz(a)@V((0,l*r,.092)),.009,black,IRON)
        ball(Z*.102,.019,gold,BRASS,n=8,v=4)
def open_book(p,w,c=wine):
    with frame(p):
        folios.append((G.name,B.copy(),A.copy(),w))
        for s in [-1,1]:
            box((s*w*.254,.02,0),(w*.52,.033,w*.659),c,LINEN,.009)
            def paper(u,v):
                return s*w*u*.50,.038+.072*sin(.37+u*2.17),w*.62*(v-.5)
            start_page=len(G.tri)
            grid(paper,20,6,white,NOTES)
            for j in range(8):
                pipe([V(paper(.14+i*.11,.15+j*.085))+Y*.004 for i in range(6)],.0024,walnut,INK,4)
            mark(start_page,'MovePage'+str(int(s>0)))
