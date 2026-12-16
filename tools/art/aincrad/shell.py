"""Aincrad from the air. One modelling unit represents a hundred metres in this scene.
Numbered plates are distinct objects. All lifts, ribs and bastions refer to the same radius function.
"""
from cinema import *
from surfaces import material,plain,pbr,lamp
from mathutils import noise
LEVEL=1.086
STEPS=[0,9,17,28,36,47,55,63,73,81,89,95,99]
def radius(i):
    # Major setbacks leave room for cliff gardens. Base diameter is 10,000 m.
    t=i/99.
    return 50.-18.27*t-13.36*t*t-.981*sum(1 for j in STEPS[1:] if i>=j)
def surface(name,mapid,base,scale,metal=.4,rough=.62,streaks=1.,lights=False):
    mat,s=material(name)
    geo=s.node('NewGeometry',-12)
    p=geo.outputs['Position']
    tex=s.node('TexCoord',-11)
    n=tex.outputs['UV']
    uv=s.vec('MULTIPLY',n,(1/scale,1/scale,1.),x=-10)
    corrosion=s.tex(mapid,'Diffuse',uv,-9)
    raw=s.tex(mapid,'Rough',uv,-9)
    bump=s.tex(mapid,'nor_gl',uv,-9)
    streak=s.vec('MULTIPLY',p,(4.7*streaks,4.7*streaks,.321*streaks),-8)
    run=s.noise(streak,1.47,6.14,.681,x=-7,distortion=.12)
    coarse=s.noise(p,.24,5.85,.741,x=-7)
    scuff=s.noise(p,6.38,4.7,.67,x=-7)
    verd=s.ramp(run,[(.15,(.23,.161,.116)),(.48,(.602,.581,.517)),(.79,(1.,.98,.976))],-6)
    weather=s.ramp(coarse,[(.176,(.19,.241,.259)),(.49,(.516,.579,.609)),(.716,(.93,.894,.811))],-5)
    col=s.product(corrosion,base,-5)
    col=s.product(s.product(col,s.color(-3),-2),s.product(verd,weather,-3),-1)
    # Long wet runs from the expansion joints. Their size is defined in world space.
    runoff=s.vec('MULTIPLY',p,(.284,.284,.0183),-9)
    plume=s.noise(runoff,1.01,5.66,.633,x=-6,distortion=.273)
    wash=s.ramp(plume,[(.22,(.98,.92,.763)),(.468,(.938,.903,.826)),(.572,(.664,.741,.772)),(.634,(.519,.536,.452)),(.803,(.322,.391,.344))],-2)
    col=s.product(s.product(col,wash,0),(2.29,2.414,2.693),1)
    nmap=s.node('NormalMap',-3,inputs={'Strength':.81,'Color':bump}).outputs[0]
    norm=s.bump(run,.286,.067,nmap,-2)
    norm=s.bump(scuff,.233,.027,norm,0)
    ro=s.math('MULTIPLY_ADD',raw,rough,.044,x=1,clamp=True)
    lum=None;power=0.
    if lights:
        freq=s.vec('MULTIPLY',p,(8.,8.,10.),x=-5)
        blocks=s.node('TexVoronoi',-4,inputs={'Vector':freq,'Scale':1.0,'Randomness':.39})
        lamp_mask=s.ramp(blocks.outputs['Distance'],[(.062,1.),(.152,.0)],-1)
        scatter=s.ramp(scuff,[(.572,0.),(.63,.91)],0)
        power=s.math('MULTIPLY',s.math('MULTIPLY',lamp_mask,scatter,x=1),3.13,x=2)
        lum=(1.,.462,.107)
    br=s.principled(col,ro,metal,norm,lum,power,x=4)
    s.output(br.outputs[0],6)
    mat['scan']=mapid;mat['tiling']=[scale,scale];mat['base']=list(tint(base));mat['rough']=float(rough);mat['metallic']=float(metal)
    mat.diffuse_color=(*tint(base),1)
    return mat
def finish():
    surface('Meridian · silvered iron','rusty_metal_02',(.44,.531,.59),1.93,.73,.655)
    surface('Brunished edge','rusty_metal_02',(.383,.211,.084),1.71,.79,.55)
    surface('Verdigris bronze','medieval_blocks_03',(.69,1.14,1.28),1.68,.623,.641)
    surface('Chalk rampart','sandstone_blocks_05',(1.059,1.021,.857),2.93,.336,.817)
    surface('Recess · windows','medieval_wall_02',(.34,.439,.533),1.111,.267,.773,.61,True)
    surface('Garden · cliff','aerial_grass_rock',(.781,1.29,.671),1.98,.0,.86,.31)
    surface('Bedrock','mossy_rock',(.78,.75,.735),6.37,.097,.916,.33)
    surface('Keel · cliff','rock_pitted_mossy',(.398,.513,.597),8.591,.296,.743,.33)
    surface('Cinabrese','clay_roof_tiles_02',(.893,.284,.211),1.346,.46,.725)
    plain('Ruby · glazed cinnabar','#b1271c',.261,.395,texture='#411c1b',bump=.47,scale=1.39,coat=.314)
    plain('Banner · cardinal','#982525',.64,.21,texture='#6d3931',bump=.266,scale=6.21)
    plain('Fir tips','#485632',.81,texture='#3f4636',scale=16.3,bump=.61)
    lamp('Windows · amber','#ffc671',3.6,True)
    lamp('Windows · white','#b0e2ff',1.31,True)
def wall(b,r,z,w,h,material,c=.92,n=176):
    # A rolled strip carries a separate coping. It is continuous at the horizontal horizon.
    b.lathe((0,0,z),[(0,r-w),(0,r),(.081*h,r+.021),(.802*h,r),(.991*h,r-.029),(h,r-w),(0,r-w)],material,n=n,c=c,shade=False,caps=False)
def spire(b,pos,r,h,m='Chalk rampart',cap='Verdigris bronze',detailed=True):
    from quays import turret
    if turret(b,V(pos),r,h,m,cap,detailed):return
    seg=10 if detailed else 7
    b.lathe(pos,[(-.169*h,1.034*r),(.03*h,1.08*r),(.051*h,r),(.452*h,.86*r),(.515*h,1.17*r),(.606*h,1.098*r),(.62*h,.742*r)],m,n=seg,c=.866,shade=False)
    b.lathe(pos,[(.59*h,1.28*r),(.622*h,1.29*r),(.702*h,.772*r),(.96*h,.076*r),(.992*h,.01*r)],cap,n=seg,c=.94,shade=False)
    if detailed:
        for k in (.166,.459,.596):
            b.cyl(pos+UP*(k*h),r*(1.223 if k>.2 else 1.09),h*.021,'Brunished edge',n=seg,shade=False)
        b.rod(pos+UP*h*.846,pos+UP*h*1.068,r*.0612,'Brass',n=6,tip=.0008)
        b.sphere(pos+UP*h*.884,r*.14,'Gilt',.78,n=8,h=5)
def level(i,col):
    rng=random.Random(3711+83*i)
    r=radius(i);z=i*LEVEL
    b=Batch()
    b.lathe((0,0,0),[(-.086,r-.16),(-.061,r-.042),(-.042,r),(.0,r-.009)],'Meridian · silvered iron',n=192,c=rng.uniform(.73,.99),shade=False)
    if i<99:
        taper=max(.633,r-radius(i+1)+.34)
        inside=r-taper
        b.lathe((0,0,0),[(0.,inside+.137),(.129,inside-.161),(.836,inside-.185),(1.,inside+.09)],'Recess · windows',n=168,c=rng.uniform(.23,.749),shade=False,caps=False)
        # Sunlit lips differ with rainfall and the growth in the district.
        top=rng.choice(('Chalk rampart','Meridian · silvered iron','Verdigris bronze','Brunished edge'))
        b.lathe((0,0,0),[(.005,r-.018),(.018,r-.027),(.044,r-.134),(.038,inside-.009)],'Garden · cliff' if i%6!=4 else top,n=192,c=rng.uniform(.48,.99),shade=False,caps=False)
        wall(b,r-.041,.014,.062,.055,top,n=144)
        # Thin silhouettes, separated from bulkhead armour by clear air.
        k=max(32,round(r*4.17))
        for j in range(k):
            a=tau*j/k+.028*sin(i*.71)
            d=polar(a)
            rr=inside+rng.uniform(.08,.31)
            if j%3!=0:
                b.box(d*rr+UP*.51,(.19,.119,.951),'Meridian · silvered iron',rng.uniform(.33,.861),rot=a)
            if j%5==0:
                b.box(d*(rr+.03)+UP*.89,(.41,.53,.193),top,.718,rot=a)
        if i in STEPS or i%3==1:
            wall(b,r+.051,-.183,.154,.116,top,.86,n=168)
            for j in range(36):
                a=tau*j/36+.09
                b.box(polar(a,r-.067)+UP*.041,(.377,.39,.312),'Chalk rampart',.813,rot=a)
    ob=b.put('F%03d · Gallery'%(i+1),col,game='floorband',tags={'floor':i+1,'radius_m':r*100,'height_m':z*100,'clearance_m':100})
    ob.location.z=z
def parapet(col,i):
    rng=random.Random(7242+i)
    r=radius(i)
    z=i*LEVEL
    a=Batch()
    n=max(56,round(r*3.73))
    material='Chalk rampart' if i%3!=2 else 'Meridian · silvered iron'
    # These are retaining walls and not extra stories.
    wall(a,r+.417,-.732,.671,.642,material,n=232)
    wall(a,r+.576,-.791,.316,.128,'Brunished edge',n=232)
    wall(a,r+.551,-.184,.473,.147,'Verdigris bronze',n=232)
    for j in range(n):
        t=tau*j/n
        d=polar(t)
        p=d*(r+.46)
        a.box(p-UP*.417,(.17,.092,.596),'Meridian · silvered iron',.674,rot=t)
        if j%4==0:
            a.box(p-UP*.633,(.512,.442,.493),'Brunished edge',.8,rot=t)
            a.rod(p+UP*.049,d*(r-.808)-UP*1.84,.148,'Meridian · silvered iron',n=5,tip=.096)
        if i<85 and j%13==0:
            spire(a,p,.114,rng.uniform(.8,1.63),material,detailed=False)
    o=a.put('F%03d · Great cornice'%(i+1),col,game='buttress');o.location.z=z
def settlements(col):
    rng=random.Random(229)
    for i in range(0,99):
        r=radius(i);z=i*LEVEL
        b=Batch()
        count=round(r*3.892)
        for j in range(count):
            a=j*tau/count+.17*sin(i*3.2)+rng.uniform(-.006,.006)
            d=polar(a)
            p=d*(r-rng.uniform(.126,.447))
            ht=rng.uniform(.074,.306)
            if j%9==0:ht*=1.682
            if rng.random()<.41:
                b.cyl(p+UP*(ht*.5),rng.uniform(.047,.177),ht,'Fir tips',rng.uniform(.41,.91),n=5,top=.007,shade=False)
            else:
                w=rng.uniform(.129,.417)
                b.box(p+UP*ht*.5,(.193,w,ht),'Chalk rampart',rng.uniform(.23,.93),rot=a)
                if i%2==1:
                    b.box(p+UP*(ht+.021),(.208,w+.016,.066),'Cinabrese' if rng.random()<.4 else 'Verdigris bronze',rng.uniform(.47,.976),rot=a)
                if rng.random()<.5:
                    b.box(p+d*.098+UP*ht*.63,(.012,w*.454,.031),'Windows · amber' if j%4 else 'Windows · white',rng.uniform(.22,.91),rot=a)
        if i%6==0:
            for j in range(12):
                a=j*tau/12+.144*cos(i*.31)
                spire(b,polar(a,r-.079),.147,.93,detailed=False)
        o=b.put('F%03d · Roofline and trees'%(i+1),col)
        o.location.z=z
def counterforts(col):
    # Rain channels and buttresses bind several storeys into a single load path.
    rng=random.Random(17931)
    for band in range(len(STEPS)-1):
        i=STEPS[band];j=STEPS[band+1];r=radius(i)
        z0=i*LEVEL;z1=j*LEVEL;h=z1-z0
        n=[35,36,37,31,32,37,28,33,24,18,16,12][band]
        b=Batch()
        for k in range(n):
            t=tau*k/n+.239*sin(band*.89)
            d=polar(t);side=polar(t+pi/2)
            w=rng.uniform(.284,.823)
            if k%6==0:w*=1.81
            bottom=d*(r+.307)+UP*z0
            top=d*(radius(j)+.391)+UP*z1
            b.beam(bottom,top,w,.53,'Meridian · silvered iron',rng.uniform(.75,.974),ref=d)
            for side0 in (-1,1):
                b.beam(bottom+side*w*.502*side0+d*.183,top+side*w*.502*side0+d*.183,.083,.16,'Brunished edge',.773,ref=d)
            p0=bottom+d*.251
            b.rod(p0-UP*(.331*h),p0+UP*(.172*h),.283*w,'Verdigris bronze',n=8,tip=.69*w)
            b.rod(p0-UP*(.41*h),p0-UP*(.192*h),.011,'Brunished edge',n=6,tip=.374*w)
            if k%4==0:
                a0=polar(t+tau*.8/n)
                b.beam(bottom,a0*(radius(j)+.12)+UP*(z1-.24),.186,.298,'Meridian · silvered iron',.842,ref=d)
            if k%7==0:
                spire(b,p0,w*.6,h*.81,'Chalk rampart','Verdigris bronze',False)
                b.box(d*(r+.656)+UP*(z0+h*.136),(.246,w+.27,.54),'Brass',.637,rot=t)
        b.put('Rainscreen · girders %02d'%band,col,game='buttress')
def skirt(col):
    # The underside narrows into a keel. Multi-scale coordinates keep large fracture lines independent of tessellation.
    rings=109;n=679
    u,t=np.mgrid[0.:1.:complex(0,rings),0.:tau:complex(0,n)]
    a=t+.048*u+.015*np.sin(t*5+u*7)
    fall=1.-u
    r=49.99*fall**1.307
    broken=np.sin(a*9.0+u*3.6)*1.883+1.233*np.cos(17*a-u*3.5)+.791*np.sin(49*a+u*9)
    broken+=.713*np.cos(86*a-2.1*u)+.53*np.sin(141*a+u*8.17)+.381*np.cos(a*198-u*19.)
    crag=(.576+.41*np.sin(18.*t+u*35.)+.984*np.sin(a*36.+1.83*u))*np.cos(u*162.-39.*t)*.862
    r+=np.sin(pi*u)**.593*(broken*1.55+crag)
    z=-.85-34.34*u+.91*np.sin(pi*u)*(broken+1.84*crag)
    # Successive beds split at different angles. Long dams of stone occlude the
    # repetitive lower points, with local terraces and a wetter eroded east face.
    slip=.41*np.cos(2.*t+1.78)+.61*np.sin(5.*t-1.187)+.39*np.sin(8.*t+1.17)
    folded=u+.054*np.sin(t*3.-u*3.3)*np.sin(u*math.pi)+.021*np.sin(11.*t+14.*u)
    fracture=np.power(np.abs(np.sin(t*71.753+2.6*np.sin(25.*t+u)+37.*u)),.39)-.61
    jitter=np.sin(t*261.+1.75*np.cos(t*141.+131.*u)+19.*u)*.193
    layers=.86*np.cos(37.*folded)+.47*np.sin(76.*folded+3.457)
    bed=(slip*3.1+layers+fracture*2.077+jitter)*np.sin(pi*u)**.617
    r=np.maximum(.001,r+bed)
    z+=np.sin(pi*u)**.71*(slip*1.69+layers*.59+.84*fracture)
    # Seal the seam of the periodic surface exactly.
    z[:,-1]=z[:,0];r[:,-1]=r[:,0]
    x=r*np.cos(t);y=r*np.sin(t)
    xyz=np.stack((x,y,z),axis=-1)
    ledges=1.-.25*np.cos(u*69.1+3.1*np.sin(t*4.21))
    rgb=np.ones_like(xyz)*np.clip((.439+crag[:,:,None]*.308)*ledges[:,:,None],.143,.893)
    uv=np.stack((a*30.,z*1.43),axis=-1)
    obj_arrays('Keel · fault rock',xyz,gridfaces(rings,n)[:,::-1].copy(),col,'Keel · cliff',uv,rgb,True,game='keel')
    b=Batch()
    rng=random.Random(89117)
    for j in range(78):
        t=tau*j/78.
        d=polar(t);side=polar(t+pi*.5)
        p=d*49.16-UP*.392
        depth=rng.uniform(6.,16.4)
        span=rng.uniform(.43,1.21)
        q=d*(49.6*(1-depth/35)**1.46+2.34)-UP*depth
        b.beam(p,q,span,.963,'Meridian · silvered iron',.483,ref=d)
        for k in (-1,1):
            b.beam(p+side*span*.47*k,q+side*span*.31*k,.29,.41,'Verdigris bronze',.71,ref=d)
        if j%3==0:
            b.rod(p-UP*rng.uniform(4.71,11.2),p,.106,'Brunished edge',n=7,tip=.992)
        for k in range(1 if sin(t*5.+1.73)<.24 else 4):
            a=t+.059*rng.random();f=rng.uniform(.113,.81)
            radius0=49.*(1-f)**1.46
            pt=polar(a,radius0)+UP*(-f*34.-1.)
            extension=rng.uniform(1.,4.71)*(.41+.69*sin(3.2*t)**2)
            b.rod(pt-UP*extension,pt+UP*1.31,rng.uniform(.035,.37),'Bedrock',rng.uniform(.31,.79),n=7,tip=rng.uniform(.34,1.43),shade=False)
    b.cyl((0,0,-.714),50.15,1.21,'Keel · cliff',.76,n=224,shade=False)
    for r0,z0,w in ((48.1,-2.1,.34),(37.8,-7.641,.42),(26.63,-13.88,.32),(16.4,-20.1,.41),(7.8,-26.,.33)):
        wall(b,r0,z0,.837,w,'Meridian · silvered iron',.33,n=176)
    b.lathe((0,0,0),[(-39.7,0.),(-32.1,.893),(-31.2,2.42),(-28.86,2.68),(-24.1,6.1),(-19.6,13.4)],'Bedrock',n=19,shade=False)
    b.put('Keel · ribbing and stalactites',col,game='keel')
    faults(col)


def banners(b,pos,yaw,width,height):
    # Dovetail cuts at the foot, pressed gilt piping on both sides.
    front=polar(yaw);side=polar(yaw+pi/2)
    p=[pos+side*width*u-UP*height*v+front*(.091*math.sin(u*5+v*3)+.112*v) for u,v in ((-.5,.0),(.5,.0),(.49,1.),(.0,.88),(-.49,1.))]
    b.poly(p,'Banner · cardinal',.84)
    for j in range(4):b.rod(p[j]+front*.023,p[j+1]+front*.023,.028,'Brass',n=4)
    c=pos-UP*height*.31+front*.203
    for j in range(4):
        t=tau*j/4;a=t+pi*.5
        b.rod(c+side*width*.33*cos(t)+UP*width*.56*sin(t),c+side*width*.33*cos(a)+UP*width*.56*sin(a),.016,'Gilt',n=4)
def galleries(col):
    rng=random.Random(5619)
    for i in [0,17,36,55,73,89]:
        r=radius(i);z=i*LEVEL
        b=Batch()
        count=[24,16,18,12,14,9][[0,17,36,55,73,89].index(i)]
        for j in range(count):
            a=j*tau/count+.0297*i;d=polar(a);v=polar(a+pi/2)
            p=d*(r+.471)+UP*z
            h=rng.uniform(3.29,7.81)*(1. if i!=0 else 1.63)
            spire(b,p,.521 if i>0 else .823,h,'Chalk rampart','Verdigris bronze',True)
            b.rod(p-UP*(h*.831),p+UP*.31,.017,'Meridian · silvered iron',n=8,tip=.837,shade=False)
            b.rod(p-UP*2.84,p+UP*.43,.76,'Brunished edge',n=8,tip=.993,shade=False)
            b.rod(p-UP*1.88,p+UP*.29,.97,'Chalk rampart',n=8,tip=.946,shade=False)
            if not j%2:
                banners(b,p+d*1.01+UP*.06,a,1.17,4.37 if i>0 else 6.32)
                for k in (-1,1):
                    b.rod(p+v*.69*k-UP*1.11,p+v*.86*k+UP*(h*.37),.178,'Verdigris bronze',n=7,tip=.039,shade=False)
            # Long outriggers are supported arches, with a terminus at each end.
            if (j+i)%5!=0:continue
            length=rng.uniform(6.6,11.8) if i>0 else rng.uniform(11.2,18.3)
            end=p+d*length
            b.beam(p-UP*.336,end-UP*.336,.71,.51,'Chalk rampart',.87,ref=UP)
            for side in (-1,1):
                b.rod(p+v*.402*side,end+v*.402*side,.077,'Brunished edge',.94,6)
                for m in range(3):
                    start=p.lerp(end,m/3.)+v*.362*side
                    pts=[start+d*(length*tm/3)-UP*(.71+1.52*(2*tm-1.)**4) for tm in np.linspace(.0,1.,15)]
                    b.tube(pts,.153,'Meridian · silvered iron',.981,n=6)
                    for k in (0,3,7,11):
                        b.rod(pts[k],V((pts[k].x,pts[k].y,z)),.083,'Chalk rampart',n=5)
            for t in (1/3,2/3,1.):
                p2=p.lerp(end,t)
                b.rod(p2-UP*(4.1 if t<1. else 8.61),p2,.011,'Verdigris bronze',n=8,tip=.713,shade=False)
                spire(b,p2,.489 if t<1. else .687,1.4 if t<1. else rng.uniform(5.,7.),'Chalk rampart','Meridian · silvered iron',t==1.)
        b.put('Sky piers · %03d'%(i+1),col,game='sky_pier')
    # Detached buttress arcs following the first-floor outer wall.
    for i in [0,28,63]:
        r=radius(i);z=i*LEVEL
        n=24 if i==0 else 12
        b=Batch()
        for j in range(n):
            t=tau*j/n+.035*i
            rr=r+(3.841 if not i else 2.14)
            da=tau/n
            if j%5!=3:
                b.lathe((0,0,z),[(-.346,rr-.57),(-.392,rr-.04),(-.284,rr),(.034,rr),(.061,rr-.64),(-.346,rr-.57)],'Verdigris bronze',n=12,shade=False,caps=False,a0=t,arc=da+.0003)
                b.tube([polar(t+da*k/24,rr)-UP*(.37+3.47*(abs(k/12-1.)**4))+UP*z for k in range(25)],.166,'Chalk rampart',n=6)
            d=polar(t)
            p=d*rr+UP*z
            b.beam(p,d*r+UP*z,.61,.58,'Chalk rampart',ref=UP)
            b.rod(p-UP*(8.117 if j%2 else 5.748),p,.001,'Meridian · silvered iron',n=8,tip=.784,shade=False)
            spire(b,p,.46,5.32 if j%4==2 else 2.56,'Chalk rampart','Brunished edge',False)
        b.put('Ring promenade · '+str(i+1),col,game='sky_pier')
def red_crown(col):
    z=LEVEL*99;r=radius(99)
    rng=random.Random(480)
    b=Batch()
    wall(b,r+.096,z-.147,.52,.368,'Chalk rampart')
    b.cyl(UP*(z+.244),r*.886,.43,'Garden · cliff',.764,n=89,shade=False)
    for x,h,d,m in [(.81,.62,.354,'Chalk rampart'),(.62,1.1,.691,'Brunished edge'),(.55,1.76,.71,'Ruby · glazed cinnabar'),(.57,2.39,.51,'Chalk rampart'),(.43,3.16,.846,'Ruby · glazed cinnabar')]:
        b.cyl(UP*(z+h),r*x,d,m,.87,n=24,shade=False)
    for i in range(18):
        t=tau*i/18.
        p=polar(t,r*.724)+UP*(z+.643)
        spire(b,p,r*.065,rng.uniform(2.37,4.58),'Chalk rampart','Cinabrese',True)
        b.beam(p-UP*.23,p*.0+polar(t,r*.221)+UP*(z+2.41),.284,.276,'Brunished edge',.85,ref=UP)
    for i in range(9):
        t=tau*i/9.
        spire(b,polar(t,r*.34)+UP*(z+2.64),r*.115,rng.uniform(3.29,5.91),'Chalk rampart','Ruby · glazed cinnabar',True)
    spire(b,UP*(z+2.114),r*.266,10.3,'Ruby · glazed cinnabar','Ruby · glazed cinnabar',True)
    for k in range(24):
        t=tau*k/24.;u=polar(t)
        b.rod(u*r*.217+UP*(z+4.7),UP*(z+11.83),.086,'Gilt',n=5,tip=.026)
        b.box(u*r*.558+UP*(z+1.746),(.08,.251,.454),'Windows · amber',.898,rot=t)
    b.put('F100 · The Ruby Palace',col,game='crown')
def create():
    finish()
    for k in range(10):
        col=collection('%02d  F%03d – F%03d'%(1+k,10*k+1,10*k+10))
        for i in range(10*k,10*k+10):level(i,col)
    trim=collection('11  Great rings · flying buttresses')
    for i in STEPS:parapet(trim,i)
    counterforts(trim)
    galleries(collection('12  Outer quays · banners'))
    settlements(collection('13  Habitations in section'))
    skirt(collection('14  Inverted keel · crags'))
    red_crown(collection('15  红玉宫'))
    bulwarks(collection('12  Iron and marble · reveals'))
    cliff_gardens(collection('12  Garden terraces'))
    import districts
    districts.dress(collection('18  Curved galleries · gutters · settlement'))
    import escarpments
    escarpments.colonnades(collection('19  Palisades · salt and schist'))
    import quays
    quays.quartiers(collection('20  宅屋、覆廊和蓄水墙'))
    quays.housing(collection('21  塔楼修缮 · 分段窗洞'))
    quays.clutches(collection('22  山脊 · 排水道和铜铆板'))

def bulwarks(col):
    """Staggered stone-clad coves, with smaller deep-set aperture slots and inspection galleries."""
    rng=random.Random(832)
    for j,(lo,hi) in enumerate(zip(STEPS,STEPS[1:])):
        n=[21,17,19,16,15,16,13,13,12,11,10,9][j]
        dz=(hi-lo)*LEVEL
        z0=lo*LEVEL
        r0=radius(lo)
        r1=radius(hi)
        b=Batch()
        for k in range(n):
            district=random.Random(42971+(k+j*38)*19)
            a=tau*(k+.5)/n+j*.172+district.uniform(-.17,.17)*tau/n
            delta=tau/n
            if (k+2*j)%7==1 or j in (2,6,9) and district.random()<.41:continue
            left=a-delta*rng.uniform(.239,.426)
            right=a+delta*rng.uniform(.216,.387)
            low=district.uniform(-.016,.211) if rng.random()>.27 else .19
            high=lerp(.659,.985,district.uniform(.16,1.))
            high-=rng.uniform(.0,.056)
            mat=district.choice((['Meridian · silvered iron','Verdigris bronze','Chalk rampart'] if j in (1,5,8)
                      else ['Chalk rampart','Chalk rampart','Patina','Meridian · silvered iron']))
            def face(t,u,offset=.0):
                # Buttresses spring from the bearing at the base of this district.
                z=z0+u*dz
                r=lerp(r0,r1+.58,u)+.36+offset+.46*(1.-u)**2
                return polar(t,r)+UP*z
            def panel(t0,t1,u0,u1,d,mt,c=.91):
                p,q,r,s=face(t0,u0,d),face(t1,u0,d),face(t1,u1,d),face(t0,u1,d)
                w=(q-p).length;h=(s-p).length
                off=k*.106
                b.poly([p,q,r,s],mt,c,[(off,0.),(off+w,.0),(off+w,h),(off,h)])
            # The curtain does not read as another floor. Every window bay carries a deep reveal.
            ncols=max(2,int((right-left)*r0/district.uniform(.577,2.161)))
            pattern=district.randrange(4)
            archwin=district.uniform(.163,.312)
            width=district.uniform(.14,.34)
            colour=district.choice((.61,.682,.726,.772,.831,.952))
            if j in (1,5,7):colour*=.87
            seams=np.linspace(left,right,6)
            for f in range(5):
                panel(seams[f],seams[f+1],low,high,.0,mat,rng.uniform(.88,1.)*colour)
                panel(seams[f],seams[f+1],low+.033,low+.063,.04,'Brunished edge',.637)
                panel(seams[f],seams[f+1],high-.071,high+.013,.092,'Verdigris bronze',.768)
            for t in (left,right):
                b.beam(face(t,low),face(t,high+.021),.277,.366,'Meridian · silvered iron',.913,ref=polar(t))
                b.beam(face(t,high,.052),face(t,high,-1.72),.421,.367,'Chalk rampart',ref=UP)
                b.poly([face(t,low),face(t,high),face(t,high,-1.46),face(t,low,-1.46)],'Verdigris bronze',.561,reverse=t==left)
            for f in range(ncols):
                t=lerp(left,right,(f+.5)/ncols)
                da=(right-left)/ncols*width
                z2=high-.124
                z1=max(low+.093,z2-archwin)
                if pattern==1 and f in (0,ncols-1):continue
                if pattern==2 and not f%3:da*=.39
                if pattern==0:
                    z1=z2-archwin*.359
                    panel(t-da*.71,t+da*.71,low+.071,low+.103,.096,'Recess · windows',.461)
                if district.random()<( .174 if j in (2,7,9) else .052):continue
                panel(t-da,t+da,z1,z2,.082,'Recess · windows',.216)
                if da*r0>.136 and z2>z1+.054:
                    for x0 in (-.55,0.,.55):
                        delta=.0091/r0
                        panel(t+da*x0-delta,t+da*x0+delta,z1,z2,.096,'Verdigris bronze',.544)
                    for q in range(max(1,round((z2-z1)*dz/.27))):
                        low0=z1+.018+.27*q/dz
                        if low0<z2:panel(t-da,t+da,low0,low0+.024/dz,.092,'Brunished edge',.617)
                panel(t-da,t+da,z1+.067,z1+.087,.102,'Brunished edge',.71)
                if f%4==1:
                    b.rod(face(t,low-.16,.131),face(t,high,.143),.017,'Verdigris bronze',.827,6,tip=.19)
                if district.random()<.164 and z2-z1>.134:
                    panel(t-da*.38,t+da*.38,z2-.091,z2-.076,.117,'Windows · amber',.344)
                if pattern==3:
                    # Lancets are individual recesses below a pointed lintel.
                    b.poly([face(t-da,z2,.082),face(t+da,z2,.082),face(t,z2+.036,.082)],'Recess · windows',.231)
                    for edge in (-1,1):
                        b.rod(face(t+da*edge,z2,.089),face(t,z2+.036,.089),.022,'Chalk rampart',.94,n=5)
            if k%3==1 and hi-lo>=6:
                t=(left+right)*.5
                spire(b,face(t,high-.043,.281),.47,dz*.64,'Chalk rampart','Verdigris bronze',False)
        b.put('Clad drum · district %d'%(j+1),col,game='outerwall')
def cliff_gardens(col):
    rng=random.Random(3738)
    for j,i in enumerate((0,9,17,28,47,63,73,89,95)):
        r=radius(i)
        z=i*LEVEL
        reach=(2.73 if i==0 else 1.66 if i<37 else .97)
        b=Batch()
        wall(b,r+reach,z-.874,reach+1.12,.913,'Chalk rampart',.834,n=196)
        wall(b,r+reach+.116,z-.609,.37,.154,'Brunished edge',.91,n=196)
        b.lathe(UP*z,[(.041,r+reach),(.134,r+reach-.14),(.177,r+.136),(.148,r-.49)],'Garden · cliff',n=224,c=.973,shade=False,caps=False)
        if i in (0,28,63):
            for n in range(56):
                a=n*tau/56+.042
                s=rng.uniform(.62,1.)
                b.rod(polar(a,r+.121)+UP*(z-2.719),polar(a,r+reach)+UP*(z-.537),.162,'Meridian · silvered iron',s,n=7,tip=.499)
                if n%7==0:
                    banners(b,polar(a,r+reach+.151)+UP*(z-.337),a,1.67,5.34)
        y=Batch()
        for group in range(int(r*3.4)):
            a=group*tau/int(r*3.4)+rng.uniform(-.04,.04)
            t0=rng.uniform(.16,.97)
            height=rng.uniform(.141,.469)
            count=rng.randint(5,21)
            for k in range(count):
                t=a+rng.gauss(.0,.373/r)
                d=polar(t)
                p=d*(r+max(.034,min(.962,t0+rng.gauss(.0,.145)))*reach)+UP*((.138 if i!=0 else .143))
                u=rng.uniform(.48,1.32)*height
                m=rng.uniform(.57,.993)
                if group%4:
                    y.cyl(p+UP*u*.5,rng.uniform(.18,.45)*u,u,'Fir tips',m,n=5,top=.011,shade=False)
                else:
                    w=rng.uniform(.12,.42)
                    y.box(p+UP*u*.5,(.27,w,u),'Chalk rampart',m,rot=t)
                    y.box(p+UP*u,(.31,w+.033,.086),'Cinabrese',m,rot=t)
                    if k==0:spire(y,p,.123,.873,'Chalk rampart','Cinabrese',False)
        ob=y.put('Terrace planting · %d'%i,col)
        ob.location.z=z
        b.put('F%03d · Gallery apron'%(i+1),col,game='outerwall')

def faults(col):
    """Columnar fractures in the darker mass below the city, including outcropping lighter strata."""
    rng=random.Random(512)
    for sector in range(8):
        b=Batch()
        for j in range(72):
            angle=(sector+rng.random())*tau/8
            f=.015+.781*(rng.random()**2.18)
            r0=49.94*(1.-f)**1.307
            width=rng.uniform(.41,3.28)*min(1.,r0*.23)
            deep=rng.uniform(.81,2.83)*width
            length=min(37.-f*34.2,width*rng.uniform(1.04,4.43)*(.84+.48*math.sin(4.13*angle-1.34*f)))
            radial=polar(angle);abit=polar(angle+pi*.5,1.)
            p=radial*(r0-width*.11)+UP*(-34.43*f-.81)
            shear=radial*rng.uniform(-.29,.29)+abit*rng.uniform(-.59,.59)
            n=rng.randrange(5,9)
            ring=[(tau*k/n+rng.uniform(-.16,.165),rng.uniform(.69,1.284)) for k in range(n)]
            levels=[(0.,rng.uniform(.11,.81)),(.126,.716),(.213,.689),(.37,.867),(.576,.791),(.64,.962),(.7,.937),(.916,1.),(1.13,.69)]
            prev=None
            strength=rng.uniform(.272,.711)
            mat=rng.choice(('Keel · cliff','Keel · cliff','Bedrock','Keel · cliff'))
            for level,(s,c) in enumerate(levels):
                pts=[]
                for a,w in ring:
                    patch=w*c*(1.+rng.uniform(-.076,.081))
                    v=radial*math.cos(a)*deep*.5+abit*math.sin(a)*width*.5
                    pts.append(p+v*patch+UP*length*(s-.898+rng.uniform(-.043,.041))+shear*width*(1-s)-radial*max(0.,s-.951)*deep)
                if level:
                    for ix in range(n):
                        iy=(ix+1)%n
                        b.poly((prev[ix],prev[iy],pts[iy],pts[ix]),mat,strength*(.73 if level==3 else rng.uniform(.71,1.)))
                else:b.poly(pts,mat,strength*.41,reverse=True)
                prev=pts
            b.poly(prev,mat,strength*.63)
        b.put('Fracture group · '+str(sector),col,game='keel')
