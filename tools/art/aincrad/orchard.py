"""Measured peel, leaf lamina and the curls left by a snapped pedicel."""
from cinema import *
from surfaces import plain

def resurface(mesh,old,p,q):
    # Raw glTF corners carry source normals. After changing the outline, average
    # geometric normals across the *original* seam pairs and preserve UV islands.
    keys=np.round(old*100000).astype('i')
    _,inv=np.unique(keys,axis=0,return_inverse=True)
    inv=inv.reshape(-1)
    a,b,c=p[q].transpose((1,0,2))
    normal=np.cross(b-a,c-a)
    smooth=np.zeros((int(inv.max())+1,3),'f')
    for k in range(3):np.add.at(smooth,inv[q[:,k]],normal)
    normal=smooth[inv]
    normal/=np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1.e-10)
    mesh.normals_split_custom_set_from_vertices(normal)
    mesh.update()

def pedicel(col,ob,old,raw,datum,scale,generator):
    rng=random.Random(int(generator.integers(0,2**31)))
    if not bpy.data.materials.get('Apple · russet lamina'):
        plain('Apple · russet lamina','#f8f5da',.573,texture='#a99d85',scale=736,bump=.051,sheen=.084)
        plain('Apple · twig','#e5cda1',.764,texture='#7a6151',scale=365,bump=.137)
    # Root the stem in the fruit's dimple. Its location follows the individual scan warp.
    mask=np.flatnonzero((np.hypot(old[:,0]+.0014,old[:,1]+.0014)<.0078)&(old[:,2]>.047))
    if len(mask)<2:return
    j=mask[np.argmin(old[mask,2])]
    root=V((raw[j]+datum)*scale)-UP*.0013
    heading=rng.uniform(-pi,pi)
    drift=polar(heading,rng.uniform(.003,.009))
    length=rng.uniform(.017,.037)
    stem=[root+UP*(length*t)+drift*(t*t-.136*t)+Y*.0012*sin(pi*t) for t in np.linspace(0.,1.,11)]
    b=Batch()
    b.tube(stem,[.001487-.000467*k/10.+.000167*sin(k*.74) for k in range(11)],
           'Apple · twig',rng.choice(('#5d5025','#78603b','#655235','#804d2b')),n=11)
    b.sphere(stem[-1],(.001163,.001112,.000537),'Apple · twig','#b18450',n=8,h=4)
    for j in range(4):
        q=stem[-1]+polar(heading+j*2.399,.000731)
        b.rod(q,q+polar(heading+j*2.399,.00027)+UP*rng.uniform(.00009,.00147),.000147,'Apple · twig','#855939',5,tip=.000044)
    if rng.random()>.34:
        i0=len(b.v)
        petiole=stem[rng.randrange(6,10)]
        a=heading+rng.uniform(-1.11,1.16)
        side=polar(a+pi*.5)
        along=polar(a)
        reach=rng.uniform(.033,.067)
        width=reach*rng.uniform(.168,.293)
        curl=rng.uniform(.0031,.0117)
        bend=rng.uniform(.004,.017)
        slope=rng.uniform(-.12,.39)
        twist=rng.uniform(-.861,.936)
        slant=rng.uniform(-.47,.51)
        tooth=rng.uniform(.0,pi)
        bite=rng.uniform(.26,.759)
        loss=rng.uniform(.0,.46) if rng.random()<.431 else .0
        root=petiole+along*.0061+UP*.001
        b.tube([petiole,root-along*.0017+UP*.00065,root],[.00053,.000412,.000367],
               'Apple · twig','#76672d',n=7)
        def point(t,r):
            mid=root+along*(reach*t)+UP*(slope*reach*t+curl*sin(t*pi)-bend*t**2)+side*.0034*sin(pi*t)
            toothmark=.96+.046*cos(117.3*t+tooth)+.031*sin(41.*t+tooth)
            if r>.0:toothmark*=1.-loss*math.exp(-((t-bite)/.044)**2)
            shape=width*max(.001,sin(pi*t))**.811*(1.236-.57*t)*toothmark
            roll=slant+twist*t+.231*sin(t*5.31+tooth)
            w=r*shape
            return mid+side*(w*cos(roll))+UP*(w*sin(roll)-shape*(.279*r*r+.14*abs(r))+.000519*r*r*sin(t*24.+r*3.1))
        # The continuous surface has curled edges and a profiled midrib. The left
        # and right vein fans emerge at slightly different stations on that rib.
        vein='#94a552' if rng.random()>.43 else '#9a8c39'
        face=rng.choice(('#68732a','#536525','#4b6324','#75803b','#807126','#4b571a'))
        pts=[];colors=[];uv=[]
        for k in range(101):
            t=k/100.
            for j in range(17):
                r=(j-8.)/8.
                pts.append(point(t,r));uv.append((t,.5+.5*r))
                green=tint(face)
                dry=max(.0,(abs(r)-.73)*2.56)*(.31+.31*cos(t*32.+tooth))+.41*t**9
                tinting=tuple((green[v]*(1.-dry)+tint('#a47025')[v]*dry)*
                           (.872+.134*cos(r*6.31+t*4.716)+rng.uniform(-.09,.06)) for v in range(3))
                colors.append(tinting)
        b.grid(pts,17,'Apple · russet lamina',uv=uv,colors=colors,reverse=True)
        b.tube([point(t,0.)+UP*.00005 for t in np.linspace(0.,1.,50)],
               list(np.linspace(.000329,.000044,50)),'Apple · russet lamina',vein,n=6)
        for sign in (-1,1):
            for j in range(8):
                t0=.048+.101*j+rng.uniform(-.024,.018)
                pts=[point(min(.99,t0+.166*k**1.63),sign*.913*k)+UP*.000041 for k in np.linspace(.0,1.,11)]
                b.tube(pts,list(np.linspace(.000129,.000029,11)),'Apple · russet lamina',vein,n=4)
        obj=b.put('Apple · fine venation and stem',col)
        obj.shape_key_add(name='Calm')
        key=obj.shape_key_add(name='Leaf · lifted edge',from_mix=False)
        for row in list(key.data)[i0:]:
            along_blade=(row.co-petiole).dot(along)/max(.021,reach)
            weight=min(1.,max(.0,along_blade))**1.813
            row.co+=UP*(weight*.0054)+side*(weight*.000921)
        phase=rng.uniform(-pi,pi)
        for frame in range(521,703,4):
            t=(frame-541)/24.
            key.value=.31+.086*cos(3.66*t+phase)+.13*sin(5.37*t+phase)+.416*math.exp(-((t-4.64)/.39)**2)
            key.keyframe_insert(data_path='value',frame=frame)
    else:obj=b.put('Apple · splintered stem',col)
    obj.location=ob.location
    obj.rotation_euler=ob.rotation_euler
    return obj

