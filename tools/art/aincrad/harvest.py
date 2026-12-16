"""Close-up market dressing. Orient each scan first, then settle its *actual* profile.
A 1 mm support map describes the liner and all the lower fruit. Horizontal moves
only lower gravitational potential. The base scans are untouched and remain reusable.
"""
from cinema import *
from library import place,geometry
from surfaces import plain,material,Nodes,pbr
from functools import lru_cache
from orchard import resurface,pedicel

@lru_cache(None)
def stock(key):
    mesh=geometry(key,0,0)
    v=np.empty((len(mesh.vertices),3),'f')
    mesh.vertices.foreach_get('co',v.ravel())
    ids=np.empty((len(mesh.loop_triangles),3),'i')
    mesh.loop_triangles.foreach_get('vertices',ids.ravel())
    n=np.empty_like(v)
    mesh.vertices.foreach_get('normal',n.ravel())
    return mesh,v,ids,n

def deform(key,rng):
    base,v,faces,n=stock(key)
    p=v.astype(float)
    centre=np.median(p,axis=0)
    q=p-centre
    a=np.arctan2(q[:,1],q[:,0])
    length=np.linalg.norm(q,axis=1)
    phi=rng.uniform(-pi,pi)
    iris=np.hypot(q[:,0],q[:,1])
    t=q[:,2]/(np.max(length)+.0001)
    # Hand-selected planting stock still varies in shoulder, lobe count and blossom end.
    pitch=rng.integers(3,7)
    amp=rng.uniform(.016,.048)
    warp=1.+amp*np.cos(a*pitch+phi+t*.57)+.019*np.sin(7*a+3.4*t+phi)
    lean=q[:,2]*rng.uniform(-.093,.112)
    q[:,0]*=warp*rng.uniform(.934,1.06)
    q[:,0]+=lean
    q[:,1]*=warp*rng.uniform(.931,1.061)
    q[:,1]+=.034*q[:,0]*np.sin(t*2.8+phi)
    q[:,2]*=rng.uniform(.868,1.089)
    if key=='food_apple_01':
        # Some fruit are squat and ribbed, others tapered with a lopsided cheek.
        variety=rng.uniform(-.89,1.)
        taper=1.+.123*variety*t+.051*np.sin(2.*a+phi)*t
        q[:,0]*=taper
        q[:,1]*=taper
        q[:,2]*=1.+.111*variety
        q[:,2]+=.00216*np.sin(3.*a+phi)*np.minimum(iris/.021,1.)*np.abs(t)
    q[:,2]+=.073*iris*np.cos(a*3.61+phi)*np.abs(t)
    # A shallow bruise, well away from the profile used to locate the stem.
    bruise=np.array([cos(phi),sin(phi),rng.uniform(-.37,.42)])
    bruise=bruise/np.linalg.norm(bruise)
    unit=q/np.maximum(1e-7,np.linalg.norm(q,axis=1))[:,None]
    spot=np.clip((unit@bruise-.878)/.119,0,1)**2
    if key!='food_apple_01':spot*=.46
    q*=(1.-rng.uniform(.016,.066)*spot[:,None])
    q[:,0]+=.00027*np.sin(229*q[:,1]+124*q[:,2])
    return q,faces,spot,n,centre

def profiles(q,faces):
    # Subdivide all triangle edges and fill the closest bearing surface in millimetre cells.
    a,b,c=q[faces].transpose(1,0,2)
    points=np.vstack((q,a*.5+b*.5,b*.5+c*.5,a*.5+c*.5,(a+b+c)/3.,.63*a+.185*(b+c),.63*b+.185*(a+c),.63*c+.185*(a+b)))
    x,y=np.rint(points[:,:2]*1000).astype(np.int32).T
    w=int(x.max()-x.min()+1);h=int(y.max()-y.min()+1)
    index=(y-y.min())*w+x-x.min()
    top=np.full(w*h,-10.,'f')
    bottom=np.full(w*h,10.,'f')
    np.maximum.at(top,index,points[:,2])
    np.minimum.at(bottom,index,points[:,2])
    good=top>-1.
    j=np.where(good)[0]
    return j%w+x.min(),j//w+y.min(),top[good],bottom[good]

def basket(col,p,angle,tray,seed):
    rng=np.random.default_rng(seed)
    mesh=tray.data.copy()
    tray.data=mesh
    v=np.empty((len(mesh.vertices),3),'f')
    mesh.vertices.foreach_get('co',v.ravel())
    x,y,z=v.T
    phi=rng.uniform(-pi,pi)
    # Baskets spread outward and slump at the ends with age and under load.
    z+=.0031*np.sin(x*34+phi)*np.cos(y*27+phi)+.0047*np.sin(y*21+phi)*(z/.115)
    x+=.0043*np.sin(5*y+21*z+phi)+.023*y
    y+=.0071*np.sin(11*x+phi)*(z/.117)+.0019*np.cos(98*x+phi)
    wear=.29+.71*np.clip(z/.114,0.,1.)
    x+=.0037*wear*np.sin(y*41.+15.*z+phi)
    y+=.0034*wear*np.sin(32*x-51*z+phi)
    z+=.0031*wear*np.sin(51.*x+26.*y+phi)+wear*.0013*np.cos(129.*y+35.*z-x*15.)
    z-=z.min()+.0021
    mesh.vertices.foreach_set('co',v.ravel());mesh.update()
    src=np.asarray([tuple(v.co) for v in mesh.vertices],np.float32)
    faces=np.empty((len(mesh.loop_triangles),3),'i')
    mesh.loop_triangles.foreach_get('vertices',faces.ravel())
    resurface(mesh,src,v,faces)
    tray.color=(*tuple(rng.uniform(.61,.939,3)),1.)
    b=Batch(p,angle)
    for i in range(23):
        edge=(-1.)**i
        x0=rng.uniform(-.183,.179)
        y0=rng.uniform(.13,.165)*edge
        z0=rng.uniform(.028,.116)
        spin=rng.uniform(-.74,.74)
        layer=rng.uniform(.033,.071)
        direction=(-1.)**(i//2)
        pts=[V((x0+direction*u*layer,y0+.011*sin(u*2.3+spin)*edge,z0+.018*spin*u+.0061*(u**3))) for u in np.linspace(.0,1.,9)]
        b.tube(pts,[.00123*(1.-.93*u) for u in np.linspace(0.,1.,9)],'Timber' if i%3 else 'Sawn',rng.uniform(.41,.81),n=5)
    # Narrow leather bindings run between real wicker crossings.
    for i in range(3):
        edge=(-1.)**i
        x0=rng.uniform(-.171,.171)
        for j in range(rng.integers(2,6)):
            t=x0+j*.00321
            b.tube([(t,.132*edge,.077),(t,.143*edge,.112),(t,.156*edge,.136),
                (t,.166*edge,.142),(t,.178*edge,.136),(t,.177*edge,.123),
                (t,.164*edge,.081)],.00133,'Timber',.792,n=6)
    # Individual split willow fibres sprout from actual scan vertices near the worn lip.
    points=v*1.19
    candidates=points[points[:,2]>.036]
    # Hair-fine strands and a few longer split ends along the two loaded sides.
    outer=candidates[np.abs(candidates[:,1])>.132]
    for idx in rng.choice(len(outer),min(51,len(outer)),replace=False):
        pt=V(outer[idx]);direction=1. if idx%2 else -1.
        length=rng.uniform(.012,.066)
        bias=rng.uniform(-.007,.007)
        points=[pt+V((direction*length*t,bias*t+.002*sin(t*4.51),.011*t*t)) for t in np.linspace(.0,1.,18)]
        b.tube(points,list(np.linspace(.00074,.00006,len(points))),'Sawn',rng.uniform(.43,.94),n=4)
    for idx in rng.choice(len(candidates),min(813,len(candidates)),replace=False):
        point=V(candidates[idx])
        axis=V((point.x*.71,point.y,0.)).normalized()
        tangent=axis.cross(UP)
        length=rng.uniform(.002,.014)
        tip=point+tangent*length*rng.choice([-1,1])+axis*rng.uniform(.00091,.004)+UP*rng.uniform(-.002,.006)
        mid=point.lerp(tip,.64)+axis*.00057
        b.tube([point-axis*.00054,mid,tip],[.000361,.000176,.000056],'Sailcloth' if idx%5==0 else 'Sawn',rng.uniform(.41,.87),n=3)
    b.put('Wicker · splint and lashing',col)

@lru_cache(None)
def skin(what):
    src=stock(what)[0].materials[0]
    mat=src.copy()
    mat.name='Harvest · '+what
    s=Nodes(mat.node_tree,False)
    k=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    exposure=s.node('VertexColor',-4,'Contact',layer_name='Occlusion').outputs['Color']
    xyz=s.node('TexCoord',-10).outputs['Object']
    fine=s.noise(xyz,1149.,2.67,.65,-9)
    wax=s.noise(xyz,86.,4.6,.753,-9,distortion=.28)
    bloom=s.ramp(wax,[(.22,(.461,.364,.297)),(.426,(.889,.826,.717)),(.58,(1.,.97,.876)),(.71,(.962,.827,.713))],-7)
    broken=s.ramp(fine,[(.24,(.33,.419,.267)),(.416,(.78,.81,.756)),(.682,(1.,.971,.927)),(.726,(.32,.197,.105))],-6)
    old=k.inputs['Base Color'].links[0].from_socket
    albedo=s.product(s.product(s.product(old,exposure,-1),bloom,0),s.mix((1.,1.,1.),broken,.47,x=-2),1)
    # Warm lenticels on the peel pick up diffused light above the darker sunward blush.
    if what=='food_apple_01':
        lenticels=s.node('TexVoronoi',-7,inputs={'Vector':xyz,'Scale':685.}).outputs['Distance']
        dots=s.ramp(lenticels,[(.044,.46),(.086,.0)],-4)
        albedo=s.mix(albedo,s.product(exposure,(.433,.189,.023),-1),dots,x=2)
        k.inputs['Subsurface Weight'].default_value=.071
        k.inputs['Subsurface Scale'].default_value=.0023
    s.t.links.new(albedo,k.inputs['Base Color'])
    old=k.inputs['Roughness'].links[0].from_socket
    smear=s.math('MULTIPLY_ADD',wax,.247,.256 if what=='food_apple_01' else .303,x=-4)
    s.t.links.new(s.math('MULTIPLY_ADD',old,.251,smear,x=-2),k.inputs['Roughness'])
    norm=k.inputs['Normal'].links[0].from_socket
    s.t.links.new(s.bump(fine,.233,.000089,norm,x=2),k.inputs['Normal'])
    k.inputs['Specular IOR Level'].default_value=.418
    return mat

def colour_grade(what,rand):
    # Broad palette ranges, independent of the randomised rotation of the scan.
    if what=='food_apple_01':
        palette=[(1.06,.58,.48),(.697,.54,.47),(.754,.932,.695),(.421,.366,.34),(.811,.599,.381),(.956,.936,.747),(.544,.762,.381)]
    elif what=='yellow_onion':
        palette=[(.819,.617,.62),(1.02,.887,.81),(.936,.879,.699),(.66,.737,.543)]
    else:palette=[(.877,.711,.617),(.741,.426,.352),(.86,.821,.692),(.64,.734,.911),(.93,.584,.403)]
    return tuple(rand.choice(palette)*rand.uniform(1.067,1.342))

def boxful(col,p,angle,what,seed,layout):
    rng=np.random.default_rng(seed)
    local=basis(angle)
    roof=np.full((344,470),.019,dtype=np.float32)
    # Candidate seeds are the coarse simulation. A second settling pass uses deformed triangles.
    offset=V({'yellow_onion':(-.0005,.0071,.0397),'food_apple_01':(.0008,-.0019,.0403),'food_pomegranate_01':(-.0031,.0005,.0556)}[what])
    seeds=[]
    for o,rot,sc,_ in layout:
        center=local.transposed()@(o+rot.to_matrix()@(offset*sc))
        seeds.append((center,rot,sc))
    seeds.sort(key=lambda entry:entry[0].z)
    fruit=[]
    next_to=0
    stock_mesh,pristine,_,_=stock(what)
    for i,(centre,rot,scale) in enumerate(seeds):
        raw,faces,spot,normal,datum=deform(what,rng)
        r=np.asarray(local.transposed()@rot.to_matrix())
        scale*=rng.uniform(.807,1.071) if what=="food_apple_01" else rng.uniform(.921,1.041)
        q=(raw*scale)@r.T
        x,y,upper,lower=profiles(q,faces)
        ix=int(round(centre.x*1000))+235;iy=int(round(centre.y*1000))+172
        xmin=46-x.min();xmax=424-x.max()
        ymin=36-y.min();ymax=308-y.max()
        support={}
        def search(u,v,open_edge=False):
            if not open_edge and (u<xmin or u>xmax or v<ymin or v>ymax):return 100.
            if (u,v) not in support:support[u,v]=float(np.max(roof[v+y,u+x]-lower))
            return support[u,v]
        def settle(x0,y0):
            u0=int(np.clip(x0,xmin,xmax));v0=int(np.clip(y0,ymin,ymax))
            h=search(u0,v0)
            offsets=((-1,0),(1,0),(0,-1),(0,1),(-1,-1),(1,-1),(-1,1),(1,1))
            for width in (11,6,3,1):
                for _ in range(4):
                    best=(h,u0,v0)
                    for u,v in offsets:
                        next_x=u0+u*width;next_y=v0+v*width
                        lifted=search(next_x,next_y)
                        if lifted<best[0]-.00007:best=(lifted,next_x,next_y)
                    if best[1:]==(u0,v0):break
                    h,u0,v0=best
            if h+float(upper.max())>.304:return None
            if h>.119:
                # The wicker wall ends here. High fruit near the edge must not lean
                # against it in air. Reject a perch if it rolls away even at rest.
                for k in (3,7):
                    for a in range(12):
                        dx=round(k*cos(a*pi/6));dy=round(k*sin(a*pi/6))
                        if search(u0+dx,v0+dy,True)<h-.00047:return None
                if h>.153 and (u0<=xmin+7 or u0>=xmax-7 or v0<=ymin+7 or v0>=ymax-7):return None
            return h,u0,v0
        base_x=ix;base_y=iy
        slot=settle(ix,iy)
        if not slot:
            for k in range(1,16):
                u=round(235+(base_x-235)*.739+cos(2.4*k+i)*sqrt(k)*12.137)
                v=round(172+(base_y-172)*.773+sin(2.4*k+i)*sqrt(k)*11.676)
                slot=settle(u,v)
                if slot:break
        if not slot:continue
        height,ix,iy=slot
        assert height<.32 and abs(height-search(ix,iy))<1.e-6
        np.maximum.at(roof,(iy+y,ix+x),upper+height)
        pos=V(((ix-235)*.001,(iy-172)*.001,height))
        if height+lower.min()>.024:next_to+=1
        mesh=stock_mesh.copy()
        mesh.materials[0]=skin(what)
        mesh.name='Harvest · '+what+' · %02d'%i
        mesh.vertices.foreach_set('co',(raw+datum).astype('f').ravel())
        mesh.update()
        resurface(mesh,pristine,raw+datum,faces)
        ob=link(mesh.name,mesh,col)
        ob.location=p+local@pos-rot.to_matrix()@V(datum*scale)
        ob.rotation_euler=rot;ob.scale=(scale,)*3
        ob.color=(*colour_grade(what,rng),1.)
        ob['game']='market'
        ob['contact_gap_mm']=0.
        fruit.append((ob,raw,normal,scale,spot,q,np.array(pos)))
    if not fruit:return
    # Each intercepted solid angle reduces indirect illumination in the small gaps.
    centres=np.stack([arr[-1] for arr in fruit])
    radii=np.array([np.percentile(np.linalg.norm(arr[-2],axis=1),42) for arr in fruit])
    for i,(ob,raw,normal,sc,spot,q,centre) in enumerate(fruit):
        point=q+centre
        nrm=q/np.maximum(1e-7,np.linalg.norm(q,axis=1))[:,None]
        shadow=np.zeros(len(point))
        for j in np.where(np.linalg.norm(centres-centre,axis=1)<radii[i]+radii+.041)[0]:
            if i==j:continue
            delta=centres[j]-point
            d=np.linalg.norm(delta,axis=1)
            cosine=np.clip(np.sum(nrm*delta,axis=1)/np.maximum(d,.001),0.,1.)
            shadow+=np.exp(-np.maximum(.0,d-radii[j])/.023)*cosine
        base=np.exp(-np.maximum(0.,point[:,2]-.019)/.016)
        edge=np.minimum(.197-np.abs(point[:,0]),.144-np.abs(point[:,1]))
        wicker=np.exp(-np.maximum(.0,edge)/.018)*np.clip((.15-point[:,2])/.059,0.,1.)
        falloff=np.exp(-.311*shadow-.27*base-.264*wicker)
        buffer=np.ones((len(point),4),np.float32)
        t=raw[:,2]/max(.001,raw[:,2].max())
        buffer[:,:3]=falloff[:,None]*(.919+.065*t)[:,None]*np.stack((1.-spot*.365,1.-spot*.56,1.-spot*.619),1)
        attr=ob.data.color_attributes.new('Occlusion','BYTE_COLOR','POINT')
        attr.data.foreach_set('color',buffer.ravel())
        if what=='food_apple_01' and point[:,2].max()>.136 and rng.uniform()<.81:
            pedicel(col,ob,pristine,raw,datum,sc,rng)
    print('HARVEST',what,len(fruit),'settled on floor or fruit, elevated',next_to,'top',round(roof.max()*1000,1),'mm',flush=True)
def cloth(col,counter,z):
    """Read two equilibria of a weight-constrained textile over the measured guard rail."""
    path=WORK/'library/flax.bin'
    ny,nx,poses=np.fromfile(path,'<i4',count=3)
    assert poses==2 and nx>60 and ny>100
    samples=np.fromfile(path,dtype='<f4',offset=12).reshape(poses,ny,nx,3)
    assert np.all(np.isfinite(samples))
    samples[:,:,:,2]+=z
    transform=np.asarray(counter.rot,dtype='f')
    samples=samples@transform.T+np.float32(counter.offset)
    name='Huckaback · flax'
    if not bpy.data.materials.get(name):
        pbr(name,'rough_linen',(.2327,.2223),(1.623,1.093,.667),1.13,.0,.837,.242)
    uv=np.mgrid[0:ny,0:nx].transpose(1,2,0)[:,:,:2][:,:,::-1].astype('f')*.006
    shade=np.ones((ny,nx,3),np.float32)
    i=np.arange(nx)[None,:]
    j=np.arange(ny)[:,None]
    # Uneven strips of indigo close to the original selvage. A single faded red pick marks the hem.
    shade[:,[4,8,9,10,11,nx-4,nx-9,nx-10,nx-11],:]=(.17,.271,.33)
    shade[:,[5,12,nx-6,nx-13],:]=(.61,.718,.79)
    shade[[ny-8,ny-11,ny-12],:,:]=(.583,.23,.141)
    shade*=np.clip(.919+.053*np.sin(i*.23+j*.17)+.049*np.cos(i*.57+.41*j),.69,.99)[:,:,None]
    item=obj_arrays('Linen · held by apples',samples[0],gridfaces(ny,nx),col,name,uv,shade)
    item.shape_key_add(name='Settled under weight')
    free=item.shape_key_add(name='A light breeze',from_mix=False)
    free.data.foreach_set('co',np.ascontiguousarray(samples[1]).ravel())
    for f in range(519,703,6):
        free.value=.41+.214*sin(.071*f+.41)+.106*sin(.189*f+1.38)+.21*math.exp(-((f-636.)/12.71)**2)
        free.keyframe_insert(data_path='value',frame=f)
    # Twisted yarns, shallow hand stitches and broken ends follow the simulated free edge.
    fibres=[]
    for k in range(2):
        b=Batch();r=random.Random(208)
        for x in (1,nx-2):
            b.tube([V(samples[k,h,x]) for h in range(ny)],.000973,'Sailcloth',.76,n=5)
            for j in range(90,ny-2,3):
                pt=V(samples[k,j,x]);next_pt=V(samples[k,j+1,x])
                to=pt.lerp(next_pt,.47)+Y*.0014
                b.tube([pt,to,next_pt],.000386,'Wool' if bpy.data.materials.get('Wool') else 'Sailcloth',.486,n=4)
        for x in range(nx):
            p=V(samples[k,-1,x]);v=(p-V(samples[k,-2,x])).normalized()
            for j in range(r.randrange(2,5)):
                t=v*r.uniform(.003,.019)+X*r.uniform(-.003,.003)+Y*r.uniform(-.003,.002)
                b.tube([p,p+t*.31+Y*.00055,p+t],[.000419,.00031,.000117],'Sailcloth',r.uniform(.533,.937),n=4)
        fibres.append(b)
    selvage=fibres[0].put('Linen · twisted selvage',col)
    selvage.shape_key_add(name='Rest')
    k=selvage.shape_key_add(name='Hem lifts',from_mix=False)
    k.data.foreach_set('co',np.ascontiguousarray(fibres[1].v,dtype=np.float32).ravel())
    for f in range(519,703,6):
        k.value=.41+.214*sin(.071*f+.41)+.106*sin(.189*f+1.38)+.21*math.exp(-((f-636.)/12.71)**2)
        k.keyframe_insert(data_path='value',frame=f)
    # Fallen peel curls up along one edge; rows preserve thickness at the cut.
    rng=random.Random(93851)
    debris=Batch()
    for j in range(12):
        x=rng.uniform(-.993,-.272);y=rng.uniform(2.62,2.799)
        t=rng.uniform(-pi,pi)
        p=counter.world((x,y,z+.00153))
        length=rng.uniform(.016,.072)
        tint=rng.choice(('#854131','#9b4d1e','#d28237','#a05423'))
        grid=[]
        for u in np.linspace(.0,1.,11):
            center=p+polar(t,length*(u-.5))+UP*(.00071+.012*u**3)
            for q in [-1.,.0,1.]:
                grid.append(center+polar(t+pi*.5,(.0013+.0081*sin(pi*u))*q)+UP*.00271*q*q)
        debris.grid(grid,3,'Dyed',c=tint)
    debris.put('Onion skins and papery outer husks',col)

def opened_pomegranate(col,p,angle,seed):
    """A cut segment on a stoneware foot, with separate locules, pith and jewel-like seed cases."""
    rng=random.Random(seed)
    for name,paint,rough,kw in [
      ('Earthenware · slip','#d4b78b',.371,{'texture':'#806750','scale':63.,'bump':.48,'coat':.52}),
      ('Indigo slip','#274754',.296,{'texture':'#6a786e','scale':217.,'bump':.371,'coat':.41}),
      ('Peel · dried calyx','#932d23',.527,{'texture':'#c79f6f','scale':766.,'bump':.472}),
      ('Pith · cream','#f1c98a',.772,{'texture':'#a86846','scale':461.,'bump':.613}),
      ('Aril · ruby','#ba1721',.211,{'texture':'#bd727f','scale':314.,'bump':.191,'coat':.524}),
      ('Aril · garnet','#75161d',.173,{'texture':'#4d222c','scale':551.,'bump':.236,'coat':.479}),
      ('Aril · blush','#e53e2a',.239,{'texture':'#902434','scale':877.,'bump':.351,'coat':.639})]:
        if name not in bpy.data.materials:plain(name,paint,rough,**kw)
    b=Batch(p,angle)
    dish='Earthenware · slip'
    b.lathe((0,0,0),[(-.002,.117),(.007,.119),(.013,.116),(.017,.134),(.021,.163),(.027,.193),
        (.041,.218),(.049,.219),(.053,.217),(.053,.212),(.047,.209),(.038,.184),(.029,.153),(.024,.118),(.023,.021)],dish,n=109)
    b.torus((0,0,.049),.2186,.00147,'Indigo slip',n=91)
    b.torus((0,0,.0528),.2151,.00091,'Indigo slip',n=98)
    b.torus((0,0,.0386),.1845,.00068,'Indigo slip',n=87)
    for i in range(78):
        t=tau*i/78
        if i%11==1:continue
        q=polar(t,.197)+UP*.042
        b.rod(q-polar(t-.48,.006),q+polar(t+.48,.006),.000893,'Indigo slip',rng.uniform(.44,.97),n=5)
    for i in range(len(b.v)):
        v=V(b.v[i]);q=v-p
        t=atan2(q.y,q.x)
        v.z+=max(.0,q.z-.005)*(.029*cos(5*t+.76)+.036*sin(3*t))
        b.v[i]=v
    b.put('Pearl slip · serving dish',col,game='market')
    # Whole fruit lies behind the wedge, with an additional curl of calyx and one leaf.
    for j,(x,y,s,t) in enumerate([(.052,-.076,1.146,.81),(-.081,-.069,1.074,-.37),(.096,.039,.961,2.67)]):
        bearing=Euler([(.124,.237,t),(-.461,.926,t),(.41,-.67,t)][j])
        centre=V((-.0031,.0005,.0556))
        scale=V((s*(1.019-.039*j),s*(.961+.027*j),s*(1.04-.043*j)))
        fruit=p+V((x,y,.081))-bearing.to_matrix()@(centre*scale)
        item=place(col,'food_pomegranate_01',fruit,bearing,scale,
              color=[(1.,.783,.39),(.673,.927,.431),(.881,.513,.643)][j],tag='market')
        base_z=min((bearing.to_matrix()@(v.co*scale)).z for v in item.data.vertices)
        item.location.z=p.z+.0239-base_z
    # A torn cut, canted towards the light. Locules have different axes and depths.
    axis=V((-.287,.602,.741)).normalized()
    origin=p+V((-.041,.064,.105))
    orientation=UP.rotation_difference(axis).to_matrix()@basis(.371)
    b=Batch(origin,orientation)
    r=.0675
    n=139
    angles=[.0,.942,2.27,3.63,5.073,tau]
    shades=['Aril · ruby','Aril · garnet','Aril · blush','Aril · ruby','Aril · garnet']
    def edge(t):return r*(1.+.048*cos(t*5.+.379)+.051*sin(3.*t-.498)+.014*cos(t*9.)+.011*sin(t*16.))
    def pitch(t):
        return .0061*cos(t*3.+.47)+.0031*sin(t*7.)+.0034*cos(t*5.1)+.000947*sin(31*t)
    def outline(t,s):
        return V((edge(t)*cos(t)*s,edge(t)*sin(t)*s,pitch(t)*s))
    # Real millimetre variations in rind thickness; rough torn pith behind it.
    for j in range(n):
        start=tau*j/n;end=tau*(j+1)/n
        for k in range(14):
            pts=[]
            for theta,turn in [(start,k),(end,k),(end,k+1),(start,k+1)]:
                t=pi*.5*(turn/14.-1.)
                v=outline(theta,cos(t))+UP*(r*sin(t)*1.037)
                v+=polar(theta,.000337*sin(theta*41.+k))
                pts.append(v)
            b.poly(pts,'Peel · dried calyx',.886-.067*cos(2*start),shade=True)
        for a0,a1,z0,z1,m in [(1.,.966,.0,.0013,'Peel · dried calyx'),(.966,.898,.0013,.0022,'Pith · cream'),(.898,.838,.0022,-.0031,'Pith · cream'),(.838,.0,-.0031,-.012,'Aril · garnet')]:
            pts=[outline(t,u)+UP*h for t,u,h in [(start,a0,z0),(end,a0,z0),(end,a1,z1),(start,a1,z1)]]
            b.poly(pts,m,rng.uniform(.61,.97))
    b.sphere((-.0061,-.004,-.001),(.0077,.0091,.0037),'Pith · cream',.713,n=14,h=8)
    for i,a in enumerate(angles[:-1]):
        pts=[]
        for k in range(23):
            f=k/22.;t=a+.107*sin(f*5.+i*.87)*(.64+.2*f)
            q=outline(t,f*.955)+V((-.0061,-.004,.0))*(1.-f)
            q+=UP*(-.0031+.0016*sin(f*6+i*.531)+.0011*cos(f*22.))
            pts.append(q)
        b.tube(pts,[.00114+rng.uniform(.0,.00076)+.00091*abs(k/11-1.) for k in range(23)],'Pith · cream',.761,n=6)
    # A close-packed, jittered distribution on five separate membranes. Arils are elongated,
    # flattened against their neighbours, and recessed into a deeper red core.
    seeds=[]
    for ix in range(2109):
        angle0=rng.uniform(.0,tau)
        distance=math.sqrt(rng.uniform(.011,.817))
        local=outline(angle0,distance)
        local+=V((-.0061,-.004,0.))*(1.-distance)
        pos=local.xy
        size=rng.uniform(.00347,.00543)
        if min(abs(angle0-a-.107*sin(distance*5.+i*.87)*(.64+.2*distance))*distance*r for i,a in enumerate(angles))<.0013:continue
        if any((pt-pos).length<(size+sz)*.747 for pt,sz in seeds):continue
        seeds.append((pos,size))
        depth=.0011+.0043*cos(angle0*5.2+sin(distance*3.))+.0021*sin(distance*17.+angle0*1.1)
        local.z+=depth+rng.uniform(-.0034,.0027)
        u=polar(angle0)
        up=V((u.x*.571+.261*rng.random(),u.y*.671+.31*rng.random(),1.)).normalized()
        if angle0>5.4 and distance>.64 and rng.random()>.29:
            local.z-=.0073
        mat=rng.choice(shades)
        b.sphere(local,(size*1.09,size*rng.uniform(.87,1.07),size*rng.uniform(1.29,1.856)),mat,rng.uniform(.54,.948),n=7,h=5,
                 rot=UP.rotation_difference(up).to_matrix()@basis(angle0))
        if rng.random()<.247:
            b.sphere(local+up*size*1.137,(size*.57,size*.39,size*.73),'Aril · blush',.433,n=7,h=4,rot=UP.rotation_difference(up).to_matrix())
        if rng.random()<.13:
            b.rod(local,local+u*size*1.4+UP*size*.79,.00056,'Pith · cream',.672,n=4,tip=.00012)
    palette=shades
    step=(p.z+.0236)-min(float(v[2]) for v in b.v)
    b.v=[V(v)+UP*step for v in b.v]
    b.put('Pomegranate · five locules',col,game='market')
    b=Batch(p)
    for j in range(13):
        t=rng.uniform(.739,2.971)
        rr=rng.uniform(.129,.181)
        b.sphere(polar(t,rr)+UP*(.0287+max(.0,rr-.127)*.221),(.0042,.0071,.0043),rng.choice(palette),.746,n=7,h=5,rot=(0,.05,t))
    b.put('Pomegranate · fallen arils',col,game='market')
    # A double leaf and its midrib curve over the rim.
    b=Batch(p)
    for j in range(2):
        t=-2.87+j*1.36
        root=V((-.041,-.068,.116))
        pts=[]
        for u in np.linspace(0.,1.,27):
            theta=t+.071*cos(u*6.3+j)
            center=root+polar(theta,u*(.097+j*.023))+UP*(.044*sin(pi*u)-.064*u)
            width=.00048+.0123*sin(pi*u)**.709
            side=polar(theta+pi*.5,width)+UP*(.0063*sin(7.*u))
            pts.extend([center-side-UP*.002*abs(sin(17*u)),center,center+side-UP*.0026])
        b.grid(pts,3,'Leaf',c=rng.uniform(.286,.486))
        b.tube(pts[1::3],.00037,'Timber',.417,n=5)
    b.put('Pomegranate · olive green leaves',col)
