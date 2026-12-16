"""Market morning. Dressed stalls, handcut hangers, canopies, woven baskets and produce."""
from cinema import *
from surfaces import plain,material,pbr
from library import place
from plaza import collider
def leaf(b,p,r,t,rng):
    d=polar(t,r);s=polar(t+pi/2,r*.217)
    tip=p+d+UP*rng.uniform(-.043,.061)
    mid=p+d*.53+UP*.019
    c=mul(rng.choice(('#809145','#968e41','#b5b557','#798039','#527637')),rng.uniform(.52,.91))
    b.poly([p,mid-s,tip,mid],'Dyed',c)
    b.poly([p,mid,tip,mid+s],'Dyed',c)
def canvas(col,name,o,yaw,w,d,height,drop,color,rng,game='market',motion=False):
    rows,cols=18,52
    seed=rng.uniform(0,tau)
    plies=rng.choice((7,9,11))
    def patch(u,v,wind):
        # Alternating radial creases. A sewn return folds under its own weight over the rail.
        travel=min(1.,v*18/15)
        valance=max(0.,v*6.-5.)
        sag=sin(travel*pi)
        fold=sin(u*pi*plies*2+seed+.21*wind+travel*.7)*.016
        x=(u-.5)*w
        y=travel*d-.021*sin(u*3*pi)-valance*.109*wind
        z=height-drop*travel-.191*sag-.061*sin(pi*u)+.064*wind*sin(u*5*pi+travel*6.2)*sag+fold
        z-=valance*(.181+.103*abs(sin(u*pi*plies)))
        return x,y,z
    pts=[];uv=[];colors=[]
    for j in range(rows+1):
        v=j/rows
        for i in range(cols+1):
            u=i/cols
            pts.append(patch(u,v,0.))
            uv.append((u*w,v*d))
            cloth=color if int(u*plies)%2==0 else '#e1ceb0'
            if i in (0,1,cols-1,cols) or j==rows:cloth='#c09c69'
            colors.append(mul(cloth,.94-.08*math.sin(u*9+seed)))
    a=obj_arrays(name,pts,gridfaces(rows+1,cols+1),col,'Canvas',uv,colors,game=game)
    a.location=o;a.rotation_euler.z=yaw;a['sail']=True
    if motion:
        a.shape_key_add(name='Tension')
        for i in range(2):
            key=a.shape_key_add(name=('Inlet wind','Stall eddy')[i])
            for j in range(rows+1):
                for k in range(cols+1):
                    key.data[j*(cols+1)+k].co=patch(k/cols,j/rows,1. if i==0 else -.77)
            for f in range(512,871,7):
                key.value=.36+.269*sin(f*.103+seed+i*2.7)+.09*sin(.24*f+seed+3.1*i)
                key.keyframe_insert(data_path='value',frame=f)
    return a
def barrow(col,solids,x,y,yaw):
    b=Batch((x,y,.02),yaw)
    b.box((0,0,.646),(1.125,1.931,.117),'Sawn')
    b.rod((-1.,.07,.59),(1.,.07,.59),.067,'Timber',n=12)
    for side in (-1,1):
        b.beam((side*.44,-2.9,.492),(side*.44,.94,.49),.089,.116,'Sawn',.81,ref=(1,0,0))
        b.box((side*.52,-.74,.275),(.102,.103,.57),'Sawn')
        for j in range(3):
            b.box((side*.588,0,.799+j*.164),(.064,1.924,.151),'Shingle',.73)
            b.box((0,side*.933,.799+j*.164),(1.109,.068,.162),'Sawn',.82)
        for j in range(4):b.box((side*.66,-.822+j*.549,.929),(.068,.066,.691),'Timber',.71)
        p=V((side*.819,.07,.59))
        b.torus(p,.546,.072,'Sawn',.78,n=48,section=6,rot=(0,pi/2,0))
        b.torus(p,.606,.018,'Gunmetal',n=48,section=6,rot=(0,pi/2,0))
        b.rod(p-X*.129,p+X*.129,.114,'Sawn',n=14)
        for j in range(12):
            t=tau*j/12
            b.rod(p,p+.539*V((0,cos(t),sin(t))),.029,'Sawn',.82,n=6)
    b.put('Wheelwright · handcart',col,.005,game='market',segments=1)
    collider(solids,'Handcart',(x,y,.68),(1.82,2.,1.32),yaw)
    for i,xi in enumerate((-.263,.257)):
        place(col,'wine_barrel_01',b.world((xi,.36,.703)),yaw+i,.681,0,1,tag='market')
    place(col,'wooden_crate_01',b.world((0,-.58,.7)),yaw+.1,1.,lod=1,tag='market')
def weighing(col,x,y,base):
    b=Batch((x,y,base))
    b.lathe((0,0,0),[(.0,.158),(.01,.163),(.023,.159),(.026,.14),(.038,.14),(.053,.126),(.063,.088),(.074,.071),(.089,.05),(.107,.034),(.32,.024),(.48,.019),(.535,.027),(.549,.027),(.591,.042),(.607,.033),(.652,.021),(.675,.031),(.701,.008)],'Worn brass',n=58)
    for z,r in [(.014,.161),(.046,.136),(.068,.081),(.096,.043),(.127,.035),(.513,.024),(.564,.033),(.65,.027)]:
        b.torus((0,0,z),r,.00261,'Gilt',n=36)
    b.sphere((0,0,.703),.013,'Gunmetal',n=22,h=11)
    b.put('Counter · brass column',col,game='market')
    b=Batch((x,y,base))
    balance=V((x,y,base+.604))
    b.rod((-.411,0,.63),(.411,0,.578),.014,'Gunmetal',n=14)
    b.rod((0.,-.046,.604),(.0,.046,.604),.019,'Gilt',n=16)
    for side in (-1,1):
        b.sphere((side*.411,0.,.604-.026*side),.024,'Gilt',n=15,h=9)
        b.torus((side*.36,0.,.601-.0228*side),.0147,.00341,'Brass',.913,n=18,section=6,rot=(pi/2,.0,.0))
    bar=b.put('Counter · pivoting balance',col,game='market')
    bar.data.transform(Matrix.Translation(-balance));bar.location=balance
    close=62.<x<66. and y<0
    def tilt(t):
        return .064*math.exp(-.427*t)*sin(4.25*t+.52)+.021*math.exp(-((t-3.36)/.74)**2)*sin(6.03*t-.37)
    if close:
        for f in range(528,695,2):
            t=(f-529)/24.
            bar.rotation_euler.y=tilt(t)
            putkey(bar,'rotation_euler',f)
    for s in (-1,1):
        b=Batch((x,y,base))
        z=.591-.0228*s
        p=V((s*.36,0,.307-.0228*s))
        b.lathe(p,[(.011,0),(.03,.096),(.067,.163),(.073,.161),(.035,.092),(.017,0)],'Worn brass',n=64,caps=False)
        b.torus(p+UP*.071,.161,.0031,'Gilt',n=58)
        for j in range(3):
            start=p+polar(j*tau/3,.151)+UP*.068
            b.torus(start,.00461,.0014,'Worn brass',.714,n=13,section=5,rot=(pi/2,.0,j*tau/3.))
            if close:
                for n in range(8):
                    direction=polar((j*8+n)*tau/24.)
                    b.sphere(p+direction*.158+UP*.07,(.0019,.0017,.0016),'Brass',.426,n=8,h=4)
            stop=V((s*.36,0,z))
            side_axis=polar(j*tau/3.+pi*.5)
            spoke=(stop-start).normalized()
            for k in range(44):
                # The bail passes through actual interlinked oval metal loops.
                around=side_axis if k%2 else spoke.cross(side_axis).normalized()
                mid=start.lerp(stop,k/43)
                b.tube([mid+around*(.00201*cos(tau*f/9))+spoke*(.0043*sin(tau*f/9)) for f in range(9)],.000551,'Gilt' if k%3 else 'Brass',.736,n=4,closed=True)
        for j in range(4):
            b.cyl(p+V((.005*sin(j),.004*j,.024+.007*j)),.033,.007,'Gilt',.78,n=32)
        # Heavier than the brass support, each suspended pan compensates for the lever rotation.
        fixed=V((x+s*.36,y,base+z))
        tray=b.put('Counter · hanging pan',col,game='market')
        tray.data.transform(Matrix.Translation(-fixed))
        tray.parent=bar
        tray.location=fixed-balance
        from abrasion import weigh_pan
        weigh_pan(tray,s)
        if close:
            for f in range(528,695,2):
                t=(f-529)/24.
                lag=.058*math.exp(-.419*t)*sin(5.88*t+.447*s)+.0073*sin(5.61*t+1.36*s)
                tray.rotation_euler.y=-tilt(t)+lag*s
                tray.rotation_euler.x=.035*math.exp(-.321*t)*cos(5.93*t+.61*s)+.008*sin(7.17*t-.136)
                putkey(tray,'rotation_euler',f)
def sign(col,x,y,side,j,rng):
    b=Batch((x,y,3.98+rng.uniform(.2,.66)),0 if side==-1 else pi)
    b.rod((0,.0,0),(0,1.79,.0),.041,'Gunmetal',n=8)
    b.rod((0,.0,-.54),(0,.85,.0),.03,'Gunmetal')
    b.sphere((0,1.79,.0),.097,'Brass',n=12,h=6)
    for py in (.766,1.412):b.rod((0,py,0),(0,py,-.42),.012,'Brass')
    p=V((0,1.07,-.726))
    motif=(j+(1 if side==1 else 0))%5
    if motif in (0,2):
        b.rod(p-X*.056,p+X*.056,.51,'Sawn',.46,n=24 if motif==0 else 8)
        b.torus(p,.5,.034,'Gilt',n=24 if motif==0 else 8,section=6,rot=(0,pi/2,0))
    elif motif==3:
        b.box(p,(.121,.854,.854),'Sawn',.61,rot=(.772,0.,0.))
        for j1 in range(4):
            t=tau*j1/4.
            b.rod(p+V((0,cos(t),sin(t)))*.61,p+V((0,-sin(t),cos(t)))*.61,.026,'Brass',n=6)
    else:
        for j1 in range(-2,3):
            b.box(p+Y*.216*j1,(.113,.21,.94-.09*abs(j1)),'Shingle',.83-.071*abs(j1))
        for q in (-1,1):
            b.box(p+UP*.382*q,(.151,1.11,.052),'Brass',.89)
            b.cyl(p+UP*.42*q+Y*.447*q,.039,.167,'Verde',n=9,rot=(0.,pi/2,0.))
    for dx in (-.072,.072):
        c=p+X*dx
        if (j+side)%3==0:
            b.torus(c,.283,.023,'Brass',n=20,rot=(0,pi/2,0))
            for k in range(8):b.rod(c,c+.27*V((0,cos(k*tau/8),sin(k*tau/8))),.011,'Gilt')
        elif (j+side)%3==1:
            b.rod(c-UP*.259,c+UP*.29,.017,'Brass')
            for k in range(5):
                for s in (-1,1):
                    b.sphere(c+Y*s*.071+UP*(k*.09-.157),(.031,.046,.083),'Gilt',n=7,h=4,rot=(s*.72,0,0))
        else:
            b.torus(c+UP*.051,.187,.034,'Brass',n=20,rot=(0,pi/2,0))
            b.rod(c-UP*.143,c-UP*.321,.026,'Gilt')
            b.rod(c-UP*.31-Y*.11,c-UP*.31+Y*.11,.014,'Gilt')
    b.put('Sign · %02d'%j,col,game='market')
def pack(edible,angle,seed):
    # The scans have their origin at the underside. Use the measured centre and
    # sphere below the dried calyx, not the mesh origin, to settle on the pile.
    origin,radius={
        'yellow_onion':((-.0005,.0071,.0397),.0366),
        'food_apple_01':((.0008,-.0019,.0403),.0425),
        'food_pomegranate_01':((-.0031,.0005,.0556),.0564)
    }[edible]
    offset=V(origin)
    pts=[];radii=[];out=[]
    g=np.random.default_rng(seed)
    for k in range(57):
        scale=g.uniform(.811,1.116)*(1.09 if edible=='yellow_onion' else .937)
        r=radius*scale*.982
        # Search the resting height field, favouring valleys and well-supported hollows.
        q=g.uniform(-1,1,(640,2))
        q*=np.array([.185-r,.134-r])
        z=np.full(len(q),.018+r)
        if k:
            arr=np.asarray(pts)
            d2=((arr[None,:,:2]-q[:,None,:])**2).sum(axis=-1)
            d2=(np.array(radii)[None,:]+r)**2-d2
            roof=np.where(d2>.0,np.sqrt(np.maximum(d2,0))+arr[None,:,2],0.)
            z=np.maximum(z,roof.max(axis=1))
        tilt=q[:,0]**2/.15**2+q[:,1]**2/.115**2
        choose=z+.034*tilt+g.normal(0,.0013,len(q))
        pick=choose.argmin()
        x,y=q[pick];h=z[pick]
        if h+r>.282-.039*tilt[pick] and k>10:break
        assert h>=.018+r
        assert abs(x)+r<=.185001 and abs(y)+r<=.134001
        if h>.018+r+.00001:
            gap=np.linalg.norm(arr-(x,y,h),axis=1)-np.asarray(radii)-r
            assert abs(gap.min())<1e-5
        pts.append((x,y,h));radii.append(r)
        pose=Euler((g.uniform(-.86,.81),g.uniform(-.75,.84),g.uniform(-pi,pi)))
        if g.uniform()<.22:pose.x=g.uniform(1.01,1.49)
        p=basis(angle)@V((x,y,h))-pose.to_matrix()@(offset*scale)
        tone=(g.uniform(.7,1.),g.uniform(.58,.994),g.uniform(.49,.977))
        out.append((p,pose,scale,tone))
    return out
def fill_wicker(col,rng,p,angle,what):
    seed=int(rng.random()*728421)
    for i,(o,rot,sc,tone) in enumerate(pack(what,angle,seed)):
        place(col,what,p+o,rot,sc,lod=0 if o.z>.071 else 1,color=tone,tag='market')
def market_litter(col,counter,h):
    b=Batch();rng=random.Random(4546)
    base=counter.world((0,2.32,h+.0006))
    for i in range(344):
        p=base+V((rng.uniform(-1.48,1.49),rng.uniform(-.273,.453),.0013))
        r=rng.uniform(.0006,.00286)
        b.sphere(p,(r,r*1.39,r*.61),'Dyed',rng.choice(('#dca254','#6a3d27','#927d41','#7c5637')),n=5,h=3,rot=(0,0,rng.uniform(0,tau)))
    for i in range(21):
        p=base+V((rng.uniform(-1.43,1.41),rng.uniform(-.27,.44),.0019))
        t=rng.uniform(0,tau)
        b.rod(p,p+polar(t,rng.uniform(.024,.127))+UP*.001,.00079,'Sawn',.7,n=4)
    for i in range(4):
        p=base+V((.249+rng.uniform(-.057,.021),.39+rng.uniform(-.053,.029),.002))
        b.cyl(p,.016,.002,'Gilt',rng.uniform(.46,.82),n=26)
        b.torus(p+UP*.001,.014,.00072,'Brass',n=18,section=4)
    b.put('Tarnished coins · spilled millet',col,game='market')

def produce(col,rng,p,angle,what,lod,detail):
    # Concentric layers fit inside the measured wicker or timber rim.
    b=Batch()
    if what in ('amber','pottery'):
        for i in range(3 if detail else 2):
            key=rng.choice(('ceramic_vase_02','jug_01','wooden_bowl_01'))
            scale=rng.uniform(.68,1.12)
            where=p+V((-.11+i*.115,rng.uniform(-.061,.061)+(.096 if i%2 else -.092),0))
            place(col,key,where,angle+rng.random()*tau,scale,lod=1 if not detail else 0,color=(.98,.841,.73),tag='market')
        return
    tray='wicker_basket_01' if rng.random()<.7 or detail else 'wooden_bowl_01'
    if detail and what=='food_pomegranate_01' and 65.<p.x<65.66 and p.y<0.:
        import harvest
        harvest.opened_pomegranate(col,p,angle,int(rng.random()*728421))
        return
    basket=place(col,tray,p,angle,1.19,lod=lod,tag='market')
    if detail and what in ('yellow_onion','food_apple_01','food_pomegranate_01'):
        if 62.61<p.x<66.37 and p.y<0.:
            import harvest
            seed=int(rng.random()*728421)
            harvest.basket(col,p,angle,basket,seed+356)
            harvest.boxful(col,p,angle,what,seed,pack(what,angle,seed))
        else:fill_wicker(col,rng,p,angle,what)
        return
    if what=='herbs':
        if detail:
            for i in range(5):
                place(col,'celandine_01',p+polar(i*2.399,.079)+UP*.054,i*1.7,1.16,i,0,tag='market')
            return
        for i in range(19):
            pt=p+polar(i*2.399,rng.uniform(.015,.169))+UP*.067
            dst=pt+UP*rng.uniform(.185,.521)+polar(i*2.4,.135)
            b.rod(pt,dst,.0039,'Leaf',.52,n=4)
            for j in range(4):leaf(b,dst.lerp(pt,.143*j),rng.uniform(.053,.104),rng.random()*tau,rng)
            b.sphere(dst,.024,'Dyed',rng.choice(('#f0d6a1','#ba7235','#a68baf')),6,4)
        b.put('Sage and marjoram',col,game='market')
        return
    small=what=='yellow_onion'
    r=.044 if small else (.054 if what=='food_pomegranate_01' else .049)
    for level,n in enumerate((8,5,2)):
        for i in range(n):
            radial=(.121,.073,.042)[level]
            t=tau*i/n+level*.829+angle
            where=p+V((radial*cos(t)*1.14,radial*sin(t)*.86,.048+level*(.071 if small else .079)+rng.uniform(-.007,.008)))
            axis=(rng.uniform(-.43,.49),rng.uniform(-.34,.43),rng.random()*tau)
            if what=='pear':
                b.lathe(where,[(0,.018),(.008,.034),(.027,.043),(.051,.041),(.08,.024),(.109,.016),(.115,.006)],'Peel',n=12,c=rng.choice(('#b7b341','#a08539','#bbab4b')),rot=axis)
                b.rod(where+Euler(axis).to_matrix()@V((0,0,.106)),where+Euler(axis).to_matrix()@V((.012,.001,.14)),.0021,'Timber',n=5)
            else:
                c=rng.choice(('#b48142','#be9657','#c89752')) if small else rng.choice(('#7f2323','#bb4721','#90211c','#8f2814','#62311f')) if what!='pear' else rng.choice(('#aba439','#8e8b2b','#b3a755'))
                b.sphere(where+UP*r,(r*.95,r,r*1.076),'Peel',c,n=9 if detail else 7,h=6 if detail else 4,rot=axis)
                b.rod(where+UP*r*1.75,where+UP*r*2.33+X*.012,.0021,'Timber',n=4)
            if detail and rng.random()<.17:leaf(b,where+UP*(r*1.91),.062,rng.random()*tau,rng)
    b.put('Autumn windfalls',col,game='market')
def stall(col,solid,x,y,side,w,rng,j,detail=False):
    # Local +Y points from the rear tie-off towards the street.
    yaw=0. if side==-1 else pi
    origin=V((x,y,.02));b=Batch(origin,yaw)
    z=.892+rng.uniform(-.049,.053);length=2.42
    if detail:length=2.83
    height=rng.uniform(2.91,3.57);drop=rng.uniform(.41,.71)
    segment=w-.12
    for q in (-1,1):
        h2=height-drop
        b.rod((q*segment*.5,0,0),(q*segment*.5,0,height+.11),.052,'Sawn',n=9)
        b.rod((q*segment*.5,length,0),(q*segment*.5,length,h2+.083),.047,'Sawn',n=9)
        b.beam((q*segment*.5,0,height),(q*segment*.5,length,h2),.067,.063,'Timber',ref=(1,0,0))
        b.beam((q*segment*.5,length,h2-.68),(q*(segment*.5-.54),length,h2),.059,.074,'Sawn',.61)
        for t in (0,length):
            for dz in (.143,.186,.233):
                b.torus((q*segment*.5,t,(height if not t else h2)-dz),.052,.008,'Lime',.5,n=9,section=4)
        for t in (length-.726,length-.08):b.box((q*(segment*.5-.17),t,z*.5),(.107,.112,z-.026),'Sawn')
    b.rod((-w*.536,length,height-drop),(w*.536,length,height-drop),.034,'Timber')
    b.rod((-w*.529,.0,height),(w*.529,.0,height),.046,'Timber')
    b.box((0,length-.183,z-.361),(w-.21,.146,.531),'Shingle',.84)
    for i in range(6):
        b.box((0.,length-.73+i*.134,z-.041),(w+.039,.128,.082),'Shingle',rng.uniform(.63,1.),uv0=(-.147+i*1.637,.29+i*1.167))
        if j==2:
            for x1 in (-w*.437,w*.437):
                point=V((x1+.0041*sin(8.*i),length-.725+i*.134,z))
                b.cyl(point,.00514,.00271,'Gunmetal',.854,n=9)
    for i in (length-.83,length+.05):
        if j==2 and i>length:
            from abrasion import rail
            rail(b,length,z,w)
        else:b.box((0,i,z+.054),(w+.047,.047,.101),'Shingle',.69)
    if j%4==2:
        weighing(col,*b.world((-.041,length-.374,z+.006)))
    if j==2:
        market_litter(col,b,z)
        import harvest
        harvest.cloth(col,b,z)
        # An open side faces sunlit lime plaster on the far side of the street.
        bounce=light(col,'Market · lime bounce',(66.9,-.9,2.54),(64.48,-3.31,1.036),172.,'#ffdda6',2.72,1.84)
        keys(bounce.data,'energy',[(521,172.),(564,179.),(579,149.),(587,133.),(596,144.),(626,169.),(651,184.),(688,191.)])
        gap=light(col,'Market · slit between awnings',(65.9,-3.94,2.48),(64.27,-3.296,.99),77.,'#ffc379',.94,.37)
        gap.data.specular_factor=.79
        keys(gap.data,'energy',[(537,79.),(580,86.),(620,78.),(635,63.),(648,93.),(689,89.)])
        lights=light(col,'Scale · skylight from the north',(63.24,-.384,3.7),(64.25,-3.3,1.24),123.,'#bad5ff',3.3,2.8)
        lights.data.specular_factor=.516
    tone=rng.choice(('#853928','#806747','#944231','#8b663a','#3f5f60','#dbc49b','#ceb079'))
    if detail:tone=('#9a3f34','#b6804d','#37585e')[j%3]
    canvas(col,'Hemp · %d'%j,origin+UP*.043,yaw,w+.262,length,height,drop,tone,rng,motion=detail or j%3==1)
    if j%3==1 or detail:
        b.box((0,length-.119,.621),(w-.11,.057,.647),'Dyed',tone)
        for i in range(7):
            b.box((w*(i-3)*.139,length-.077,.613),(.051,.039,.651),'Sailcloth',.41)
    b.put('Market · stall %02d'%j,col,.005 if detail else 0,game='market',segments=1)
    collider(solid,'Market · table',b.world((0,length-.414,z*.48)),(w+.07,.87,z+.22),yaw)
    collider(solid,'Market · rear',b.world((0,0,1.4)),(w,.13,2.85),yaw)
    goods=['food_apple_01','food_pomegranate_01','herbs','yellow_onion','pear','pottery','amber']
    count=5 if detail else 4
    for i in range(count):
        u=segment*((i+.5)/count-.5)
        if (j%4==2 and abs(u)<.546) or (j%3==0 and i==count-1):continue
        v=length-.267-rng.uniform(0,.198)
        item=goods[(i+j*2)%len(goods)] if detail else goods[(j+i)%len(goods)]
        if j==2:item=('herbs','yellow_onion','pear','food_apple_01','food_pomegranate_01')[i]
        produce(col,rng,b.world((u,v,z+.002)),yaw+rng.uniform(-.15,.15),item,0 if detail else 2,detail)
    for i in range(3 if detail else 1):
        p=b.world((rng.uniform(-.82,.82),.4+i*.456,0.))
        place(col,rng.choice(('wooden_crate_01','wooden_crate_02','wooden_stool_01')),p,yaw+rng.uniform(-.18,.23),rng.uniform(.77,1.12),lod=1,tag='market')
    if detail:
        xh=segment*.43 if j%4 else -.97
        p=b.world((xh,length-.269,z+.009))
        if j%3==0:place(col,'wooden_lantern_01',p,yaw-.46,.96,tag='market')
        if j%2==1:
            p=b.world((-w*.37,length-.29,height-drop-.707))
            place(col,'wooden_lantern_01',p,yaw+rng.random(),.94,tag='market')
            a=Batch()
            a.rod(p+UP*.443,p+UP*.745,.009,'Gunmetal')
            a.cyl(p+UP*.171,.036,.18,'Glow',.61,n=9)
            a.put('Iron hook and taper',col,game='market')
    if detail or j%2==0:
        p=b.world((w*.5+.417,length-.353,.0))
        key='wine_barrel_01' if j%2 else 'wooden_bucket_02'
        place(col,key,p,rng.random()*tau,rng.uniform(.92,1.19),lod=0 if detail else 1,tag='market')
        collider(solid,'Cask',p+UP*.371,(.729,.714,.793),kind='cylinder')
def hanging(col,x0,yaw,z,length,rng,j):
    b=Batch((x0,0,z),yaw)
    def p(t):return V((.214*sin(t*pi),length*(t-.5),-1.48*sin(t*pi)))
    b.tube([p(t) for t in np.linspace(0.,1.,43)],.018,'Timber',n=6)
    for i in range(19):
        t=.057+i*.049
        if rng.random()<.13:continue
        a=p(t);c=p(t+.034);l=rng.uniform(.34,.63)
        q=(a+c)*.5+V((rng.uniform(.04,.157),.03,-l))
        dy=rng.uniform(-.05,.05)
        mid=(a+c)*.5+V((.011,dy,-l*.24))
        tone=rng.choice(['#a05433','#385572','#ca9e5b','#9c3b2a','#dcd5b8','#5e705a'])
        b.poly([a,c,mid],'Dyed',tone)
        b.poly([c,q,mid],'Dyed',tone)
        b.poly([q,a,mid],'Dyed',tone)
    ob=b.put('Hemp · bunting %02d'%j,col,game='market')
    ob.shape_key_add(name='Natural')
    k=ob.shape_key_add(name='Sway')
    for i,pt in enumerate(k.data):
        co=pt.co
        if i>254:
            pt.co.x+=.14+.126*cos(co.y*5.)
            pt.co.z+=.086*cos(co.y*5.)
    for f in range(512,854,9):
        k.value=.51+.412*sin(.1321*f+j)
        k.keyframe_insert(data_path='value',frame=f)
def create(col,solids):
    pbr('Board · front edge','weathered_brown_planks',1.326,(.937,.851,.759),.884,normal=.973,weather=.81)
    pbr('Worn brass','rusty_metal_02',.289,(.65,.364,.206),.674,.8,.41,.34,kind='metal')
    plain('Peel','#f4dfbb',.427,.04,texture='#905e46',bump=.26,scale=118,coat=.135)
    m,s=material('Canvas')
    coords=s.node('TexCoord',-6).outputs['UV']
    fine=s.noise(coords,296,1.9,.54,-4)
    bleaching=s.noise(coords,4.3,4.7,.66,-5)
    fade=s.ramp(bleaching,[(.18,.41),(.67,1.)],-2)
    albedo=s.product(s.color(-1),fade,0)
    norm=s.bump(fine,.324,.0031,x=1)
    br=s.principled(albedo,.842,normal=norm,**{'Sheen Weight':.22})
    tr=s.node('BsdfTranslucent',4,inputs={'Color':albedo,'Normal':norm})
    mix=s.node('MixShader',6,inputs=[.31,br.outputs[0],tr.outputs[0]])
    s.output(mix.outputs[0],8)
    m['base']=[.82,.78,.68];m['rough']=.78
    import shambles
    shambles.create(collection('Window boxes and linen',col))
    rng=random.Random(787)
    stalls=collection('Hemp · awnings and scales',col)
    carts=collection('Guild street · vendors',col)
    for side,plan in [(-1,[(55.3,2.51),(60.61,3.19),(64.157,3.077),(68.79,3.54),(77.14,3.16),(81.25,3.45),(92.6,2.94),(111.,3.54)]),(1,[(53.7,3.61),(60.3,3.71),(66.67,2.88),(70.86,3.01),(80.1,3.42),(84.23,2.9),(89.5,3.9),(95.6,3.1),(117.7,3.4)])]:
        for j,(x,w) in enumerate(plan):
            hero=side==-1 and j in (1,2,3)
            y=side*(5.84 if not hero else 5.766)
            stall(stalls,solids,x,y,side,w,rng,j+(9 if side>0 else 0),hero)
        for j,x in enumerate((56.5,63.,72.,82.81,90.3,96.,111.3,119.5)):
            sign(carts,x+.62*side,5.69*side,side,j,rng)
    for j,x in enumerate((68.4,84.4,92.7,108.6,124.5,136.7)):
        hanging(carts,x,rng.uniform(-.27,.27),rng.uniform(6.98,8.71),13.83,rng,j)
    for x,y,t in ((75.12,3.56,pi*.46),(88.2,-3.95,pi*.51),(120.3,-2.91,-pi*.39),(26.4,16.4,1.65),(-19.4,21.9,.9)):
        barrow(carts,solids,x,y,t)
    for i,(x,y,side) in enumerate([(13.3,34.7,1),(-14.5,33.1,1),(-22.43,29.7,1),(-29.7,17.63,1),(28.3,17.59,1),(-27.,-19.,-1),(24.,-24.,-1)]):
        stall(stalls,solids,x,y,side,rng.uniform(3.36,4.49),rng,i+20)
    a=Batch()
    for side in (-1,1):
        for j in range(15):
            x=rng.uniform(55.,98.);y=side*rng.uniform(2.27,3.89)
            for k in range(6):
                p=V((x+rng.uniform(-.32,.32),y+rng.uniform(-.47,.47),.006))
                leaf(a,p,rng.uniform(.059,.154),rng.random()*tau,rng)
        for x in range(49,143):
            a.box((x,side*4.82,.039),(.989,.26,.103),'Stones',rng.uniform(.64,.91))
            if x%4==1:a.box((x,side*4.52,.019),(.77,.283,.051),'Patina',.46)
    a.put('Roadside · gutters and leaves',carts,.007,game='market',segments=1)

