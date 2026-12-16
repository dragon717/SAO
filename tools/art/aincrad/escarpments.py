"""The stone-and-iron outer skin. Open courts alternate with blind sloping ramparts.
Large bays are laid over a continuous 100-level section, so small fittings need not
carry the reading of the silhouette from a distance of thirty kilometres.
"""
from cinema import *
from shell import radius,STEPS,LEVEL,spire
from surfaces import pbr

def colonnades(col):
    pbr('Dressed schist','medieval_wall_02',(1.43,1.86),(.761,.793,.844),.799,.13,.87,.818)
    pbr('Lime joints · rain','old_stone_wall_02',(2.871,2.36),(1.511,1.371,1.231),.887,.09,.871,.66)
    pbr('Weathered coping','rock_pitted_mossy',(1.651,1.376),(.782,.883,.871),.833,.18,.917,.611,True)
    rng=random.Random(4516)
    for i,(lo,hi) in enumerate(zip(STEPS,STEPS[1:])):
        z=lo*LEVEL;r=radius(lo)
        upper=radius(hi)+.981
        dz=LEVEL*(hi-lo)
        b=Batch()
        sectors=[29,24,26,21,19,17,22,17,14,14,9,8][i]
        period=tau/sectors
        # Overlapping tapered shells with occasional recessed open galleries.
        roofs=['Dressed schist','Lime joints · rain','Meridian · silvered iron','Verdigris bronze',
               'Dressed schist','Weathered coping','Lime joints · rain']
        color=roofs[(i*3+i//3)%len(roofs)]
        for j in range(sectors):
            phi=period*j+i*.157
            if (j+3*i)%9 in ((0,1,4) if i in (3,8) else (4,)) or rng.random()<.071:continue
            left=phi+.007
            right=phi+period*rng.uniform(.714,1.024)
            ht=rng.uniform(.689,.993) if i%3 else rng.uniform(.461,.814)
            base=rng.uniform(.014,.166)
            rise=rng.uniform(.054,.344)
            material=rng.choice((color,color,'Dressed schist','Lime joints · rain','Weathered coping'))
            if j%7 in (0,1):
                material='Meridian · silvered iron'
                base=rng.uniform(.331,.433)
            def arc(a,u,d=.0):
                rr=lerp(r,upper,u)+.163+rise*(1.-u)**2+d
                return polar(a,rr)+UP*(z+dz*u)
            def panel(a0,a1,u0,u1,d,m,grade=1.):
                points=(arc(a0,u0,d),arc(a1,u0,d),arc(a1,u1,d),arc(a0,u1,d))
                v0=u0*dz;v1=u1*dz
                u=(a0-phi)*r+i*.397;w=(a1-phi)*r+i*.397
                b.poly(points,m,grade,[(u,v0),(w,v0),(w,v1),(u,v1)])
            n=max(5,min(10,math.ceil((right-left)*r/1.123)))
            style=(j+2*i)%7
            for k in range(n):
                a=lerp(left,right,k/n);v=lerp(left,right,(k+1)/n)
                shade=rng.uniform(.61,.846)
                # Vertical bed joints are offset at the larger ledges.
                taper=.11*sin(k*.734+j) if i in (2,7,8) else .0
                cap=ht-.131 if style==2 and k in (2,3) else ht
                panel(a,v,base,cap,taper,material,shade)
                width=(v-a)*r
                if k in (0,n-1) and cap-base>.26:
                    b.beam(arc(a,base-.046,taper+.106),arc(a,cap,taper+.087),.198,.234,'Verdigris bronze',.72,ref=polar(a))
                panel(a,v,cap-.034,cap+.006,taper+.05,'Meridian · silvered iron',.681)
                panel(a,v,base-.028,base+.024,taper+.037,'Brunished edge',.821)
                b.poly((arc(a,cap,taper),arc(v,cap,taper),arc(v,cap,-.87),arc(a,cap,-.87)),'Garden · cliff',.593)
                if style!=3 and k%6!=1:
                    t=.5*(a+v)
                    du=(v-a)*rng.uniform(.066,.145)
                    high=cap-(.113 if i%2 else .164)
                    low=max(base+.061,high-(.167 if style!=5 else .039))
                    if high>low:
                        panel(t-du,t+du,low,high,taper+.029,'Recess · windows',.219)
                        if style in (0,1,6):b.poly((arc(t-du,high,taper+.031),arc(t+du,high,taper+.031),
                                                 arc(t,high+.021,taper+.031)),'Recess · windows',.216)
                        if rng.random()<.13:panel(t-du,t+du,low,low+.008,taper+.034,'Windows · amber',.172)
                if style in (2,5,6) and k%3:
                    u=arc((a+v)*.5,cap,.047)
                    h=rng.uniform(.112,.417)
                    b.box(u+UP*h*.5,(width*.49,width*.341,h),'Chalk rampart',rng.uniform(.56,.887),rot=a)
                    b.box(u+UP*h,(width*.51,width*.357,.073),'Fired clay · gables',.719,rot=a)
                    if not (i+j+k)%4:spire(b,u+UP*h,.078,rng.uniform(.431,.92),detailed=False)
            for a in (left,right):
                b.poly([arc(a,base),arc(a,ht),arc(a,ht,-1.1),arc(a,base,-1.1)],'Dressed schist',.516,reverse=a==left)
        b.put('Ramparts · F%03d'%(lo+1),col,game='outerwall')
    high_spires(col)
    granite(col)
def high_spires(col):
    # Varied silhouettes above court stairways, with copper returns and service turrets.
    rng=random.Random(7441)
    for j,i in enumerate((1,9,23,28,37,49,57,63,77,89)):
        b=Batch()
        r=radius(i)
        for k in range(int(r*.357)):
            angle=rng.random()*tau
            if cos(3.*angle-.71*j)<-.24:continue
            h=rng.uniform(1.79,6.74)
            off=rng.uniform(.82,1.327)
            if i==1:off=2.38
            p=polar(angle,r+off)+UP*(i*LEVEL)
            width=rng.uniform(.143,.414)
            spire(b,p,width,h,'Lime joints · rain','Verdigris bronze')
            b.rod(p-UP*1.351,p+UP*.084,.416*width,'Dressed schist',.767,n=9,tip=width*1.361)
            b.beam(p-UP*.706,polar(angle,r-.277)+UP*(i*LEVEL-1.784),width*1.187,.624,'Meridian · silvered iron',.812,ref=polar(angle+pi*.5))
            for side in (-1,1):
                q=polar(angle+side*.0181,r+off-.23)+UP*(i*LEVEL)
                spire(b,q,width*.521,h*rng.uniform(.481,.76),'Chalk rampart','Bastion · blue-grey slate',False)
        b.put('Service turrets · '+str(i),col,game='buttress')

def granite(col):
    """Eroded columns are bedded into the keel at their upper end."""
    rng=random.Random(9314)
    from library import geometry
    mesh=geometry('rock_face_02',0,2).copy()
    mesh.materials[0]=bpy.data.materials['Keel · cliff']
    colors=mesh.color_attributes.new('Tint','BYTE_COLOR','POINT')
    colors.data.foreach_set('color',np.full((len(mesh.vertices),4),.719,dtype='f').ravel())
    uv=mesh.uv_layers.active.data
    tex=np.empty((len(uv),2),np.float32)
    uv.foreach_get('uv',tex.ravel())
    uv.foreach_set('uv',(tex*17.).ravel())
    mesh.update()
    for i in range(93):
        a=i*tau/93.+rng.uniform(-.021,.04)
        u=rng.uniform(.016,.621)
        r=49.86*(1.-u)**1.307
        p=polar(a,r-.183)-UP*(u*34.01+.693)
        o=link('Weathered fracture · %02d'%i,mesh,col)
        o.location=p
        o.rotation_euler=(pi+rng.uniform(-.23,.23),rng.uniform(-.31,.21),a+rng.uniform(-1.86,1.73))
        o.scale=(rng.uniform(.71,1.93),rng.uniform(.671,2.11),rng.uniform(1.647,3.94))

