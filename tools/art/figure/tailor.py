"""Garment construction. Sleeves and trousers follow the animated landmarks.
The two open lower panels keep a single cloth coordinate chart at both LODs.
"""
from math import acos
from .surface import *
from .anatomy import SIDES
from .bindings import straps
from .sleeve import open_pattern, inset
from .trousers import cut as trousers

TORSO=[
    (.882,.151,.101,.007),(.912,.148,.097,.004),(.962,.14,.094,0.),
    (1.012,.131,.085,0.),(1.069,.131,.083,-.002),(1.127,.137,.09,-.004),
    (1.2,.152,.1,-.004),(1.253,.163,.107,-.002),(1.312,.173,.108,-.003),
    (1.349,.176,.104,-.003),(1.382,.184,.099,-.001),(1.417,.185,.088,.005),
    (1.437,.161,.079,.004),(1.452,.122,.067,.003),(1.467,.054,.049,.004)]
def torso_pt(z,a,extra=0.,wrinkle=True):
    rx,ry,cy=sections(TORSO,z)
    r=extra
    if wrinkle:
        r+=.0034*gauss(z-1.084,.093)*sin(z*83.-3.1*sin(a)+2.4*sin(a*2.))
        r+=.0017*gauss(z-1.25,.15)*sin(a*8.+z*8.)
        # Compression at the belt, release over the ribs and two oblique
        # pull lines at the edge of the underarm.
        r+=.00385*gauss(z-1.027-.041*(.75*sin(a)+.25*sin(2.*a)),.011)
        r-=.00214*gauss(z-1.054-.036*(.75*sin(a)+.25*sin(2.*a)),.009)
        r+=.0027*gauss(z-1.113-.086*sin(a),.024)*max(0.,cos(a))
        r+=.0031*gauss(z-1.331+.064*cos(2.*a),.022)*gauss(acos(cos(a))-1.12,.57)
    return (sin(a)*(rx+r),cy-cos(a)*(ry+r),z)

WAIST=1.037

def belt(body,metal):
    # Only the centre of the belt is exposed. Both ends tuck under the
    # open jacket. Follow the spine blend through the whole waistband.
    def contour(a,z,off=0.):
        drop=.0048*sin(a)+.002*sin(a*2.)
        hidden=smooth(.413,.612,acos(cos(a)))
        return torso_pt(z+drop,a,.0065+off-.011*hidden,False)
    def edge(z,off):
        return [contour(tau*j/48,z,off) for j in range(48)]
    layers=[[body.v(p,spine(p[2])) for p in edge(WAIST+dz,d)] for dz,d in [
        (-.022,-.008),(-.021,.0003),(-.017,.002),(.016,.002),(.020,.0008),(.021,-.007)]]
    body.grid(layers,'Leather',True)
    for h in (-.016,.016):
        body.tube(edge(WAIST+h,.002),.00132,lambda p:spine(p[2]),'Facing',6,guide=Z,loop=True)
    for a in (-.303,.283):
        line=[contour(a,WAIST+dz,extra) for dz,extra in
              [(-.024,-.004),(-.022,.005),(-.017,.006),(.016,.006),(.021,.005),(.024,-.003)]]
        body.tube(line,[.004,.005,.005,.005,.005,.004],lambda p:spine(p[2]),"Tunic",8,guide=X,flat=.37)
    # Nested bevels hold the backing plate, brushed frame and recessed slot
    # on one rigid fitting. A curved pin sits over the central recess.
    buckle=[]
    corners=[(-.83,1.),(-1.,.73),(-1.,-.73),(-.83,-1.),
             (.83,-1.),(1.,-.73),(1.,.73),(.83,1.)]
    for w,h,y in [(.028,.0172,-.0945),(.029,.0182,-.0982),(.028,.0172,-.1016),
                  (.0244,.0133,-.1022),(.0224,.0118,-.1001),(.0219,.0113,-.0996)]:
        buckle.append([metal.v((u*w,y,WAIST+v*h),spine(WAIST)) for u,v in corners])
    metal.grid(buckle[:3],"Dark steel",True)
    metal.grid(buckle[2:5],"Silver",True)
    metal.grid(buckle[4:],"Onyx",True)
    metal.f(buckle[0],"Dark steel",True)
    metal.f(buckle[-1],"Dark steel")
    metal.tube([(-.024,-.1024,WAIST),(-.019,-.1047,WAIST),(.012,-.103,WAIST),(.017,-.099,WAIST)],
               [.002,.0016,.0016,.00135],spine(WAIST),'Silver',7)


def chest_pocket(model,wrap):
    """Sew a small folded flap just below the adjuster."""
    body=model['FieldCoat']
    def pt(u,v,r):
        a=.076+.153*u
        z=1.266+.029*v+.006*u+.005*abs(2.*u-1.)**3*(1.-v)
        x,y,z=wrap(z,a)
        return add((x,y,z),mul(unit((x,y,0.)),r))
    loops=[]
    for j in range(12):
        t=j/11
        row=[]
        for v,h in [(.0,.0036),(.075,.0055),(.51,.0052),(.91,.0038),(1.,.0022),(.947,-.001),(.064,-.001)]:
            p=pt(t,v,h)
            row.append(body.v(p,spine(p[2])))
        loops.append(row)
    body.grid(loops,"Facing",True,True,True)
    seam=[pt(k/13,.108,.0057) for k in range(14)]
    body.tube(seam,.000864,lambda p:spine(p[2]),'Leather',5)
    p=pt(.54,.417,.0066)
    model['Plate'].ellipsoid(p,(.0022,.0023,.0028),spine(p[2]),"Onyx",n=7,m=4)


def welt(model,s,wrap):
    """The overlapping lip of a slanted pocket follows the hip seam."""
    body=model["FieldCoat"]
    def point(t,v,r):
        u=.023+.218*t-.017*(v-.5)
        z=.981+.068*t+.030*(v-.5)
        x,y,z=wrap(z,u)
        n=unit((x,y,0.))
        return x+n[0]*r,y+n[1]*r,z
    rings=[]
    for j in range(17):
        t=j/16
        row=[]
        for v,r in [(0.,.0014),(.057,.0048),(.48,.0051),(.93,.0043),(1.,.0016),(.89,-.002),(.071,-.002)]:
            p=point(t,v,r+.00136+.00142*sin(t*pi))
            row.append(body.v(p,spine(p[2])))
        rings.append(row)
    body.grid(rings,'Facing',True,True,s>0)
    border=[body.p[row[1]] for row in rings]+[body.p[k] for k in rings[-1][2:4]]
    border+=[body.p[row[3]] for row in rings[-2::-1]]+[body.p[rings[0][2]]]
    body.tube(border,.0013,lambda q:spine(q[2]),'Piping',5,loop=True)


def upper(model):
    body=model['FieldCoat']
    armor=model['Plate']
    # The shirt and the top of the coat part independently at the chest.
    # A curved V notch exposes the base of the neck.
    lines=[]
    for j in range(26):
        f=j/25
        layer=[]
        for i in range(52):
            a=tau*i/52
            top=1.454-.07*max(0.,1.-2.06*abs(sin(a)))**.86*max(0.,cos(a))
            p=torso_pt(mix(1.031,top,f),a)
            p=(p[0]*(1.-.143*smooth(1.279,1.404,p[2])),p[1],p[2])
            layer.append(body.v(p,spine(p[2])))
        lines.append(layer)
    body.grid(lines,'Tunic',True)
    # Stretched from the underside of the jaw into the clavicles. Lateral
    # contours follow the two sternomastoid tendons; the throat is softer.
    neck_profile=[(1.333,.05,.065,-.021),(1.37,.091,.083,-.011),
                  (1.397,.106,.083,-.007),(1.414,.114,.082,-.004),
                  (1.427,.113,.077,-.002),(1.438,.106,.072,.0),
                  (1.454,.079,.063,.0),(1.468,.061,.054,.004),
                  (1.486,.048,.048,.002),(1.51,.044,.045,.001),
                  (1.534,.045,.049,.002),(1.56,.049,.05,.001),(1.582,.056,.054,-.004)]
    neck=[]
    for j in range(41):
        z=mix(1.333,1.578,j/40)
        rx,ry,cy=sections(neck_profile,z)
        row=[]
        for k in range(48):
            a=tau*k/48
            x=rx*sin(a)
            y=cy-ry*cos(a)
            if cos(a)>0.:
                dx=abs(x)
                y-=.0048*gauss(z-1.419-.217*dx,.0049)*smooth(.003,.021,dx)
                y+=.0035*gauss(x,.018)*gauss(z-1.420,.015)
                y-=.0037*gauss(dx-.0125-.281*(z-1.422),.0067)*gauss(z-1.475,.054)
                y-=.00314*gauss(x,.008)*gauss(z-1.478,.011)
                # Keep the throat behind the V facing on oblique views,
                # including the few millimetres of clavicle rise on a reach.
                rx0,ry0,cy0=sections(TORSO,z)
                under=cy0-ry0*sqrt(sat(1.-(x/rx0)**2))+.0075
                y=mix(max(under,y),y,smooth(1.433,1.463,z))
            row.append(body.v((x,y,z),bind('UpperChest','Neck',smooth(1.432,1.536,z))))
        neck.append(row)
    body.grid(neck,"Skin",True,True)
    # A bias facing around the opening has a real return into the garment.
    opening=[body.p[k] for k in lines[-1]]
    borders=[]
    for inward,lower in ((.008,.002),(.003,-.002),(-.0031,.0),(-.004,.007),(-.0031,.012),(.003,.013)):
        row=[]
        for x,y,z in opening:
            normal=unit((x,y,.0))
            point=(x-inward*normal[0],y-inward*normal[1],z-lower)
            row.append(body.v(point,spine(z)))
        borders.append(row)
    body.grid(borders,"Facing",True,False,True)
    for s,side in SIDES:
        def coat_edge(z):
            return sections([(.917,.539),(.967,.484),(1.087,.384),(1.21,.344),
                     (1.288,.328),(1.35,.35),(1.383,.401),(1.411,.498)],z)[0]
        def wrap(z,u):
            a=mix(coat_edge(z),pi,u)
            p=torso_pt(z,s*a,.0085+.0036*gauss(u-.041,.06))
            # Seat the bodice over the same curve as the pinned skirts.
            # The 5 mm overlap prevents a slit during waist rotation.
            q=panel(s,.009+.991*u,0.,model.direct)
            hip=(q[0]+.0017*s*sin(a),q[1]-.0017*cos(a),z)
            p=lerp(hip,p,smooth(.958,1.032,z))
            # Ease the underlap outside the belt below the lower ribs.
            seat=.0026*gauss(z-1.039,.033)
            p=add(p,(s*sin(a)*seat,-cos(a)*seat,.0))
            return add(p,(0,0,-.004*sin(u*pi)**3*smooth(1.302,1.395,z)))
        welt(model,s,wrap)
        if s>0:chest_pocket(model,wrap)
        # Meet the two skirt bindings under the pocket. Both rings turn on
        # the hips alone at this seam, including when the torso twists.
        folded=[wrap(z,.058) for z in (.956,.961,.968,.976,.982,.989,.993)]
        body.tube(folded,[.00151]*5+[.00108,.00032],lambda p:spine(p[2]),"Piping",6)
        # The top edge of the bodice is also the first row of the collar.
        # The lining, rolled edge and two trim lines follow that same pattern.
        layers=[]
        m=30 if model.direct else 36
        count=36
        for j in range(m+1):
            z=mix(.958,1.393,j/m)
            row=[]
            for i in range(count+1):
                u=i/count
                p=wrap(z,u)
                row.append(body.v(p,spine(z)))
            layers.append(row)
        body.grid(layers,'Midnight wool',reverse=s<0)
        collar=[layers[-1]]
        for j in range(1,17):
            f=j/16
            row=[]
            for i in range(count+1):
                u=i/count
                x0,y0,z0=body.p[layers[-1][i]]
                a=mix(.704,pi,u)
                # Front corners turn out. The rear dips towards the neck
                # before rolling outwards under the weight of the facing.
                roll=smooth(.0,.67,f)
                flare=smooth(.425,1.18,f)
                neck=.097+.01*abs(sin(a))+.003*u
                x=mix(x0,s*neck*sin(a),roll)
                y=mix(y0,.004-.103*cos(a),roll)
                x+=s*(.027-.004*u)*sin(a)*flare
                y+=(.003-.012*cos(a))*flare
                z=mix(z0,1.517+.016*u+.025*sin(a)**2-.003*gauss(u,.056),f)
                z+=.006*sin(pi*f)*sin(a)
                row.append(body.v((x,y,z),'UpperChest'))
            collar.append(row)
        body.grid(collar,"Midnight wool",reverse=s<0)
        straps(model,s,layers[:-1]+collar,m)
        open_pattern(model,s,layers[:-1]+collar,m)
        # Turn a true two-layer edge towards the inside, including a
        # millimetre-scale bevel. Innermost rows end inside the chest.
        lining=[collar[-1]]
        for j in range(16,-1,-1):
            f=j/16
            row=[]
            for i in range(count+1):
                u=i/count
                a=mix(.704,pi,u)
                x,y,z=body.p[collar[j][i]]
                depth=.0037+.0048*(1.-f)
                row.append(body.v((x-s*depth*sin(a),y+depth*cos(a),z-.0012),"UpperChest"))
            lining.append(row)
        body.grid(lining,'Leather',reverse=s<0)
        # The corner and the outer fillet are a single rail, not two
        # intersecting capped cylinders. A seam inside follows the fold.
        for j in range(len(collar)-1):
            n=len(collar)-j-1
            body.f([collar[j][0],collar[j+1][0],lining[n][0],lining[n+1][0]],"Leather",s<0)
        edge=[body.p[line[0]] for line in layers[:-1]+collar[:-1]]
        edge.append(lerp(body.p[collar[-1][0]],body.p[collar[-1][1]],.16))
        end=len(edge)
        edge.extend(body.p[k] for k in collar[-1][1:])
        body.tube(edge,[.00278+.00083*smooth(end-7,end,j) for j in range(len(edge))],
                  lambda p:spine(p[2]),"Piping",9,flat=.84)
        inside=[body.p[line[1]] for line in layers[:-1]+collar[:-3]]
        body.tube(inside,.00108,lambda p:spine(p[2]),"Facing",5)
        interior=[body.p[k] for k in lining[5][1:]]
        body.tube(interior,.00137,"UpperChest","Facing",7)
        # Stitched pocket construction. Follow the tangential cut rather
        # than drawing floating rods through the shoulder.
        for index in (4,30):
            path=[body.p[layer[index]] for layer in layers]
            body.tube(path,.00156,lambda p:spine(p[2]),"Facing",6)
        run=[wrap(1.298+.02*cos(u*pi),.534+.466*u) for u in (k/26 for k in range(27))]
        body.tube(run,.00163,lambda p:spine(p[2]),"Facing",6)
    belt(body,armor)
    # A crossing leather shoulder strap follows the chest sections. Its
    # fittings live on the same skin weights so they never drift under twist.
    def band(curve,width,mat,off,dressing=True):
        rows=[]
        for j in range(49):
            z,a=spline(curve,j/48)
            strip=[]
            for i in range(5):
                h=(i/4-.5)*width
                p=torso_pt(z+h,a,off+.0018*sin(i*pi/4))
                strip.append(body.v(p,spine(z+h)))
            rows.append(strip)
        body.grid(rows,mat,reverse=True)
        if dressing:
            for i in (0,-1):
                body.tube([body.p[k[i]] for k in rows],.0017,lambda p:spine(p[2]),"Piping",6)
    band([(1.25,-.412),(1.237,-.245),(1.208,.13),(1.177,.669),(1.154,1.293),
          (1.164,1.86),(1.193,2.46),(1.229,3.04),(1.269,3.56),(1.275,3.649)],
          .038,"Leather",.017)
    def star(p):
        x,y,z=p
        # A small fastener is machined in three solid sections, with
        # independent rings and a recessed centre.
        b="Chest"
        border=[(-.047,-.036),(-.029,-.016),(-.018,.009),(-.016,.031),(-.006,.042),
                (.012,.037),(.021,.026),(.019,.009),(.027,-.01),(.046,-.016),(.05,-.031),
                (.034,-.047),(.017,-.039),(.003,-.027),(-.014,-.029),(-.027,-.046)]
        loop=[(x+u,y+.002-u*.19,z+v) for u,v in border][::-1]
        ring=[[armor.v(add(p,(0,d,0)),b) for p in loop] for d in (.006,-.001)]
        armor.grid(ring,"Dark steel",True,True)
        armor.tube([add(q,(0,-.001,0)) for q in loop],.0021,b,'Silver',6,loop=True,guide=Y)
        for u,v in ((.001,.024),(-.032,-.031),(.032,-.03)):
            seat=(x+u,y-.004-u*.19,z+v)
            armor.tube([add(seat,(.011*cos(i*pi/6),0,.011*sin(i*pi/6))) for i in range(12)],
                       .0021,b,"Silver",6,loop=True,guide=Y)
            armor.ellipsoid(seat,(.009,.0047,.009),b,"Onyx",n=12,m=5)
    star((-.062,-.132,1.262))


def lower(model):
    body=model['FieldCoat']
    shell=model['Flexors']
    metal=model['Plate']
    steps=24
    for s,side in SIDES:
        upper_arm=side+'UpperArm'
        lower_arm=side+'LowerArm'
        cuff=side+'Hand'
        def arm_weights(x):
            if x<.59:return bind(upper_arm,lower_arm,smooth(.419,.502,x))
            return bind(lower_arm,cuff,smooth(.685,.736,x))
        arm_sections=[(.192,.067,.065,-.002),(.202,.065,.064,-.001),
                      (.219,.063,.063,-.001),(.232,.062,.063,.0),(.295,.058,.0575,-.001),
                      (.36,.054,.053,-.003),(.423,.051,.053,.0),(.449,.052,.054,.001),
                      (.468,.054,.052,.003),(.497,.056,.053,.001),(.538,.054,.051,-.002),
                      (.598,.047,.047,-.002),(.646,.041,.042,-.002),(.697,.04,.04,-.002),(.712,.039,.04,-.002)]
        def sleeve(x,a,d=0.):
            ry,rz,z=sections(arm_sections,x)
            crease=(.0014+.0032*gauss(x-.458,.055))*smooth(.161,.235,x)
            crease*=sin(6*a+31*x)+.44*sin(151*x+1.8*cos(a)+s)
            crease+=.0027*cos(147*x+2.*sin(a)-s)*gauss(x-.647,.027)
            # The broad sleeve-to-yoke transition is asymmetric. Prevent the
            # back edge from curling inward when the arm drops from T pose.
            z*=1.-.98*max(0.,cos(a))**1.63*gauss(x-.151,.045)
            back=.0038*gauss(x-.158,.033)*max(.0,cos(a))**2
            return (s*x,(ry+crease+d+back)*cos(a),1.411+z+(rz+crease+d)*sin(a))
        layers=[]
        flex={}
        lag={}
        run=[r[0] for r in arm_sections]+[.403,.431,.438,.455,.478,.486,.513,.581,.617,.636,.657,.674,.688]
        for x in [.215]+sorted(v for v in run if v>.215):
            row=[]
            u=sat((x-.166)/.291)
            amount=sin(pi*u)**1.74*smooth(.215,.279,x)
            for i in range(steps):
                a=tau*i/steps
                p=sleeve(x,a)
                w=arm_weights(x)
                k=shell.v(p,w)
                row.append(k)
                if amount>.00001:
                    front=max(0.,-cos(a))
                    flex[k]=mul((-s*.0028,.0067*cos(a)-.0042*front,.0053*sin(a)),amount)
                    lag[k]=mul((.0048*s*sin(tau*u),-.004*front,.0024*sin(a)),amount)
            layers.append(row)
        shell.grid(layers,'Midnight wool',True,False,s<0)
        edge=inset(model,s,side,layers[0],sleeve)
        shell.shapes[upper_arm+'Flex']=flex
        shell.shapes[upper_arm+'Sheath']=lag
        # One uninterrupted seam. Do not join two cylinders of different
        # angular widths at the sleeve cap. Pins copy the skin of their row.
        head=[body.p[k] for k in edge]
        tangent=unit(sub(head[1],head[0]))
        points=[add(head[0],mul(tangent,-.007))]
        weights=[body.bones[edge[0]]]
        for j,p in enumerate(head):
            points.append(add(p,(s*.00153,.00018,.00042)))
            weights.append(body.bones[edge[j]])
        for x in sorted(v for v in run if .215<v<.66):
            bump=sin(pi*sat((x-.166)/.291))**1.74
            a=7.*tau/24-.164*smooth(.295,.63,x)
            points.append(sleeve(x,a,.00168+.0042*bump))
            weights.append(arm_weights(x))
        start=len(body.p)
        body.tube(points,.00198,upper_arm,"Piping",7,guide=Y)
        for i,w in enumerate(weights):
            for j in range(7):body.bones[start+i*7+j]=w
        bands=[(.659,.707,'Leather'),(.658,.665,'Piping')]
        if s<0:bands.extend([(.232,.307,"Leather"),(.232,.236,"Piping"),(.301,.306,"Piping")])
        for lo,hi,mat in bands:
            rows=[]
            for t,d in [(0.,-.001),(.0,.002),(.065,.004),(.26,.0044),(.56,.0041),(.876,.0043),(.97,.0041),(1.,.003),(1.,-.0024)]:
                x=mix(lo,hi,t)
                offset=d+(.003 if mat=='Piping' else 0.)
                rows.append([body.v(sleeve(x,i*tau/steps,offset),arm_weights(x)) for i in range(steps)])
            body.grid(rows,mat,True,False,s<0)
        if s>0:
            # Trim follows the deltoid, there is no separate spherical shoulder.
            rows=[]
            for j in range(8):
                v=j/7
                row=[]
                for i in range(12):
                    u=i/11
                    a=mix(.72,2.63,u)
                    x=.214+.054*v+.014*sin(pi*u)*(v-.5)
                    row.append(metal.v(sleeve(x,a,.0045+.003*sin(pi*v)),upper_arm))
                rows.append(row)
            metal.grid(rows,'Dark steel')
            for x,a in [(.23,2.29),(.245,2.37),(.256,2.19),(.247,1.05)]:
                metal.ellipsoid(sleeve(x,a,.009),(.0043,.0043,.0043),upper_arm,"Onyx",n=8,m=5)
        boots(body,metal,s,side)
    trousers(model)

def boots(body,metal,s,side):
    ankle=side+'LowerLeg'
    foot=side+'Foot'
    toe=side+'Toes'
    def weight(p):
        if p[2]>.074:return bind(foot,ankle,smooth(.084,.145,p[2]))
        return bind(foot,toe,smooth(.082,.144,-p[1]))
    def shape(z,a,r=0.):
        rx,ry,cy=at([(.003,.056,.135,-.058),(.019,.057,.136,-.058),
            (.026,.056,.135,-.058),(.042,.056,.133,-.058),
            (.057,.054,.125,-.054),(.066,.054,.117,-.05),
            (.078,.053,.099,-.035),(.094,.051,.077,-.018),
            (.111,.049,.066,-.006),(.134,.05,.055,.002),(.164,.053,.052,.004),
            (.198,.058,.057,.004),(.214,.061,.058,.004)],z)
        def rounded(v):return (1 if v>=0 else -1)*abs(v)**.78
        x=rounded(cos(a))*(rx+r)*(.977-.087*sin(a))
        y=(ry+r)*rounded(sin(a))+cy
        return (s*(.098+x-.043*y),y,z+.0038*smooth(-.12,-.193,y))
    for levels,mat,m in [([.003,.007,.02,.024],'Leather',.002),
                         ([.022,.025,.029],'Facing',.002),
                         ([.026,.043,.055,.065,.078,.094,.111,.135,.163,.198,.214],"Leather",0.),
                         ([.171,.177,.192,.196],"Dark steel",.006),
                         ([.201,.205,.214],"Piping",.004)]:
        part=metal if mat=="Dark steel" else body
        lines=[]
        for z in levels:
            line=[]
            for j in range(32):
                p=shape(z,tau*j/32,m)
                line.append(part.v(p,weight(p)))
            lines.append(line)
        part.grid(lines,mat,True,True,s<0)
    for a in (-2.36,-.74):
        path=[shape(z,a,.0019) for z in [.038,.054,.062,.075,.084,.099,.112,.128,.143,.164]]
        body.tube(path,.002,weight,"Facing",7)
    for i in range(3):
        u=pi*1.5
        z=.102+i*.016
        body.tube([shape(z,u-.54+1.08*k/10,.004) for k in range(11)],.0046,weight,"Facing",7)
    metal.ellipsoid(shape(.1825,-.52,.008),(.004,.017,.011),ankle,"Onyx",n=12,m=7)
    metal.ellipsoid(shape(.183,-.52,.012),(.003,.008,.006),ankle,"Silver",n=10,m=6)

def panel(s,u,f,direct):
    """Open fronts, stitched centre back and separated lower vent. All hems
    are measured in their relaxed shape including the permanent pleats."""
    notch=smooth(.24,.88,f)
    a=mix(.487+.468*smooth(.015,.9,f),pi-.061*notch,u)
    radius=smooth(.0,.76,f)**.79
    crease=(.0038+.0094*f)*sin(4.55*a+.43*f+.76*s)*sin(pi*u)**.6
    if direct:
        crease+=f*.008*sin(a*8.+s*.66+.34*f)*sin(pi*u)
    x=(.151+.107*f+.025*radius+.028*gauss(f-.18,.18)+crease)*sin(a)
    y=.006+.062*f-(.117+.106*f+.014*gauss(f-.19,.16)+crease)*cos(a)
    z=.963-.746*f+.012*notch*cos(3*a+s)+.029*f*sin(pi*u)+.008*f*cos(11*a)
    return (s*x,y,z)

def mantle(model):
    cloth=model['Mantle']
    for s,side in SIDES:
        layers=[]
        for j in range(29):
            row=[]
            # The bound edge has a real roll. Keep all 9x8 solver
            # landmarks and place intermediate loops inside its first cell.
            for u in (0.,.0021,.0076,.0148,.0225,*(k/32 for k in range(1,33))):
                f=j/28
                uv=(.025+.45*u+(.5 if s<0 else .0),f)
                x,y,z=panel(s,u,f,model.direct)
                rim=sections([(0.,-.0029),(.0021,.00068),(.0076,.00256),
                              (.0148,.0021),(.0225,.00057),(.03125,0.)],u)[0] if u<.03125 else 0.
                n=unit((x,y-.006-.062*f,.0))
                row.append(cloth.v((x+n[0]*rim,y+n[1]*rim,z),"Hips",uv))
            layers.append(row)
        cloth.grid(layers,'Storm hem',reverse=s>0)
