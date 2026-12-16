"""Black Iron Palace. Ribbed dome and actual vaulted access to the central stele."""
from cinema import *
from surfaces import pbr,plain,lamp
from plaza import PALACE,collider,flag
def drum(b,z,r,h,n=48):
    for d,s,t,mt in [(0,1.055,.045,'Basalt'),(.038,1.074,.031,'Patina'),(.05,1.,.87,'Black iron'),(.91,1.026,.031,'Brass'),(.941,1.051,.061,'Basalt'),(.995,1.069,.034,'Patina')]:
        b.cyl((0,0,z+h*(d+t/2)),r*s,t*h,mt,n=n,shade=False)
def dome(b,z,r,ratio=1,n=24,metal='Patina',ornate=True):
    # Standing seams and meridian spars follow the same analytic profile.
    def point(t,a,offset=0):return polar(a,(r+offset)*cos(t))+UP*(z+(r+offset)*ratio*sin(t))
    steps=26 if ornate else 13
    b.lathe((0,0,z),[(r*ratio*sin(i*pi*.5/steps),r*cos(i*pi*.5/steps)) for i in range(steps+1)],metal,n=3*n,c=(.6,.645,.78),shade=True)
    for j in range(n):
        a=j*tau/n
        pts=[point(i*pi*.48/steps,a,.003*r) for i in range(steps+1)]
        b.tube(pts,r*(.0095 if j%3==0 else .0041),'Brass' if j%3==0 else 'Gunmetal',(.83,.87,.91),n=6 if ornate else 4)
    for i in (1,3,6,8):
        rad=r*cos(i*pi/20)
        b.torus((0,0,z+r*ratio*sin(i*pi/20)),rad,r*(.007 if i==1 else .003),'Gunmetal',n=n*3,section=5)
    z0=z+r*ratio
    b.lathe((0,0,z0),[(-r*.037,r*.213),(.024*r,.202*r),(.043*r,.17*r),(.069*r,.155*r),(.091*r,.111*r),(.136*r,.089*r),(.183*r,.061*r),(.31*r,.011*r)],'Brass' if ornate else 'Patina',n=16,shade=False)
    b.sphere((0,0,z0+.244*r),r*.045,'Gilt',n=13,h=6)
    b.rod((0,0,z0+.26*r),(0,0,z0+.41*r),r*.013,'Gunmetal',tip=r*.002,n=8)
def lancet(b,x,y,z,w,h,bar='Brass',glass='Window',thick=1.):
    # Pointed double lancet, returned stone sill, embrasure and bronze mullion.
    r=w*.5
    e=z+h-1.6*r
    b.prism([(x-r,z),(x+r,z),(x+r,e),(x+r*.74,e+.67*r),(x,e+1.6*r),(x-r*.74,e+.67*r),(x-r,e)],y,.16*thick,glass,.58)
    for side in [-1,1]:
        p=x+side*r
        b.beam((p,y-.11*thick,z),(p,y-.11*thick,e),.159*thick,.26*thick,'Basalt')
        b.beam((p,y-.11*thick,e),(x+.74*r*side,y-.11*thick,e+.67*r),.169*thick,.26*thick,'Basalt')
        b.beam((x+.74*r*side,y-.11*thick,e+.67*r),(x,y-.11*thick,z+h),.189*thick,.26*thick,'Basalt')
    b.box((x,y-.052*thick,z+h*.5),(.053*thick,.15*thick,h),bar)
    for u in [.31,.65]:
        b.box((x,y-.115*thick,z+u*(e-z)),(w,.117*thick,.059*thick),bar)
    b.box((x,y-.083*thick,z),(w+.37*thick,.41*thick,.24*thick),'Iron bead')
def tower(col,solid,x,y,height,r,name):
    b=Batch((x,y,0))
    rng=random.Random(int(height*50+x))
    h=height*.628
    b.lathe((0,0,0),[(-.25,r*1.37),(.98,r*1.28),(1.4,r*1.17),(h*.31,r*1.14),(h*.43,r),(h*.93,r*.83),(h,r*.98)],'Black iron',12,shade=False)
    for j in range(12):
        a=tau*j/12
        b.rod(polar(a,r*1.18),polar(a,r*.887)+UP*h,r*.076,'Basalt',n=6,tip=r*.058)
    for t in (.08,.31,.43,.62,.89,.94,1.):
        w=(1.25 if t<.43 else .98 if t<.91 else 1.1)*r
        b.cyl((0,0,h*t),w,.32,'Iron bead',n=12,shade=False)
        b.cyl((0,0,h*t+.24),w*.973,.116,'Brass',n=12,shade=False)
    b.lathe((0,0,h),[(-.4,r*1.1),(.2,r*1.35),(.8,r*1.35),(1.,r*1.18)],'Basalt',12,shade=False)
    b.cyl((0,0,h+height*.066),r*.73,height*.13,'Pitch',n=12,shade=False)
    for j in range(12):
        a=tau*j/12
        p=polar(a,r*1.044)
        b.lathe(p+UP*h,[(.41,.25),(.91,.3),(1.3,.19),(.117*height,.166),(.126*height,.266)],'Iron bead',n=8,shade=False)
        b.rod(p+UP*(h+height*.12),polar(a,r*.79)+UP*(h+height*.169),.135,'Brass',n=6)
        b.rod(p+UP*h,p+UP*(h+height*.11),.081,'Brass')
    b.lathe((0,0,h),[(height*.127,r*1.28),(height*.146,r*1.4),(height*.159,r*1.28),(height*.167,r*.99),(height*.351,.038)],'Slates',12,shade=False)
    for j in range(12):
        a=tau*j/12
        b.rod(polar(a,r)+UP*(h+.166*height),(0,0,h+.35*height),.062,'Patina',n=6,tip=.02)
    b.sphere((0,0,h+.337*height),r*.134,'Gilt',n=12,h=6)
    b.rod((0,0,h+.33*height),(0,0,height+.83),.083,'Gunmetal',tip=.012)
    b.put(name,col,game='abbey')
    collider(solid,name,(x,y,height*.366),(2.4*r,2.4*r,height*.74),kind='cylinder')
def entry(col,solids):
    rng=random.Random(571)
    x0,y0=0.,PALACE-34.
    b=Batch((0,y0,0))
    r,spring=5.8,9.82
    # No opaque solid runs across the centre of the porch.
    b.arcade(0,0,spring,r,20.8,13.,'Black iron',.96,32,1.35)
    for j in range(4):
        b.arch(0,-6.6-j*.22,spring,r+j*.378,.41,.45,'Iron bead' if j%2==0 else 'Black iron',lambda i:rng.uniform(.64,.98),33,.021,.3,1.35)
    for side in [-1,1]:
        x=side*8.12
        b.box((x,0,10.29),(4.64,12.986,20.84),'Black iron')
        for j in range(5):
            b.lathe((side*(r+.28+j*.43),-6.52-j*.19,0),[(0,.41),(.7,.41),(.94,.29),(1.34,.21),(8.96,.21),(9.31,.3),(9.45,.31),(9.65,.36),(9.86,.37)],'Iron bead' if j!=1 else 'Brass',n=12,shade=False)
        for j in range(3):
            b.box((side*9.38,-6.48,11.+j*3.4),(.68,.83,3.39),'Basalt')
        b.box((side*9,-6.93,9.55),(3.05,.97,.51),'Iron bead')
        b.box((side*9.26,-6.58,3.91),(2.29,.49,7.85),'Patina',.54)
        b.box((side*9.26,-6.91,4.6),(1.85,.17,5.76),'Pitch')
        lancet(b,side*9.26,-7.1,2.05,1.64,5.8,glass='Amber lancet',thick=.81)
        for dx in range(-2,3):
            b.box((side*9.26+dx*.245,-7.221,4.48),(.028,.068,4.75),'Gunmetal')
        for j in range(9):
            b.box((side*9.26,-7.26,2.52+j*.467),(1.5,.062,.027),'Gunmetal')
        b.lathe((side*9.21,-6.,19.6),[(0,1.19),(2.4,1.19),(2.55,1.33),(2.79,1.27),(5.8,.22),(7.3,0.)],'Black iron',8,shade=False)
        collider(solids,'Entrance pier',(x,y0,10.),(4.65,13.,20.))
        for u in (1.9,4.6,7.4):
            b.rod((side*5.2,-u,7.3),(side*5.76,-u,6.5),.054,'Gunmetal')
            b.sphere((side*5.2,-u,7.3),.19,'Glow')
    for z,w,h,m in [(19.88,21.3,.43,'Brass'),(20.38,22,.75,'Basalt'),(20.92,22.64,.48,'Iron bead'),(21.37,22.8,.34,'Brass')]:
        b.box((0,0,z),(w,14.99,h),m)
    b.torus((0,-7.56,18.76),.73,.091,'Gilt',n=24,rot=(pi/2,0,0))
    b.rod((0,-7.6,18.),(0,-7.6,19.51),.074,'Gilt')
    b.put('Northern entrance · deep arch',col,.022,game='abbey',segments=1)
    for side in (-1,1):
        flag(col,'Dark standard', (9.05*side,y0-7.38,18.49),0,1.69,7.65,'#283a46',side*1.9,'abbey')
def monument(col,solids):
    # Tablets with inlaid writing bands. No fabricated list of player names.
    b=Batch((0,PALACE+2,0))
    for j in range(5):
        b.box((0,0,.139+j*.24),(18.-.34*j,5.18-.31*j,.28),'Basalt',.95-.075*j)
    b.box((0,0,7.16),(15.,1.41,12.),'Iron bead')
    b.box((0,-.747,7.16),(14.3,.16,11.55),'Pitch')
    for i in range(9):
        b.box((-6.76+1.69*i,-.85,7.04),(.034,.039,11.18),'Brass')
    for j in (1.55,2.61,12.38,12.78,13.17):
        b.box((0,-.735,j),(14.68,.33,.105),'Gilt')
    b.box((0,0,13.55),(15.61,1.69,.68),'Basalt')
    b.put('生命之碑 · dark polished stone',col,.029,game='abbey')
    collider(solids,'Life',(0,PALACE+2,6.77),(17.9,5.18,13.63))
    rng=random.Random(35)
    b=Batch((0,PALACE+2,0))
    for j in range(8):
        x0=-6.6+j*1.69
        for row in range(78):
            z=2.84+.121*row
            b.box((x0+.042,-.842,z),(.07,.039,.043),'Gilt',.841)
            for i in (0,1):b.box((x0+.29+i*.582,-.84,z),(rng.uniform(.16,.435),.038,.016),'Brass',.6)
    b.put('Epigraphy bands',col,game='abbey')
    a=Batch((0,PALACE,0))
    a.cyl((0,0,.007),25.98,.08,'Stones',.72,n=64,shade=False)
    for r in (8,9.1,9.67,14.,14.61,20.13,20.6):
        a.torus((0,0,.04),r,.044,'Brass',n=110)
    a.put('Nave · polished paving',col,game='abbey')
    for s in (-1,1):
        light(col,'Stone · bounced light',(s*6,PALACE-5,14),(0,PALACE,5),1441,'#ffd492',5.8)
def create(col,solids):
    plain('Amber lancet','#ad6e33',.28,.51,.53,texture='#694a2c',scale=3.21)
    pbr('Iron bead','rusty_metal_02',2.94,(.136,.16,.212),.66,.66,.64,.38,kind='metal')
    rng=random.Random(31)
    b=Batch((0,PALACE,0))
    drum(b,20.,25.2,10.52,48)
    drum(b,30.36,24.1,4.7,48)
    dome(b,34.91,24.88,.875,36)
    b.put('Central dome · standing seams',col,game='abbey')
    for i in range(32):
        a=(i+.5)*tau/32-pi/2
        yaw=a-pi*.5;w=2*25.82*math.tan(pi/32)
        p=V((0,PALACE,0))+polar(a,25.82)
        b=Batch(p,yaw)
        if i not in (0,1,30,31):
            b.box((0,0,10.56),(w+.31,3.51,21.48),'Black iron')
            b.box((0,-1.76,1.24),(w+.31,.68,2.76),'Basalt')
            for z in (2.7,11.3,19.1):
                b.box((0,-1.72,z),(w+.37,.71,.42),'Iron bead')
            for z in (3.1,11.94):lancet(b,0,-1.78,z,2.43,6.74)
            b.lathe((-w*.5,-1.76,0),[(0,.93),(2,.84),(3,.71),(16.16,.42),(17.42,.56),(19.01,.47),(19.2,.69),(20.86,.47),(29.8,.01)],'Patina',n=8,shade=False)
            collider(solids,'Iron bay',p+UP*10.6,(w+.4,3.8,21.4),yaw)
        else:
            for k in [-1,1]:
                if abs((p.x+k*w*.5))>6.45:
                    b.box((k*w*.48,0,10.7),(.61,3.52,21.5),'Black iron')
                    collider(solids,'Interior pier',b.world((k*w*.48,0,10.7)),(.61,3.52,21.5),yaw)
        for k in [-1,1]:lancet(b,k*1.1,.396,22.01,1.34,6.14,glass='Glow' if i%7==1 and k<0 else 'Window',thick=.8)
        for j in range(3):
            b.box((-1.66+j*1.66,.72,31.53),(.57,1.79,2.88),'Black iron')
            b.box((-1.66+j*1.66,.262,31.87),(.159,.36,1.58),'Brass')
        if i%2==0:
            b.lathe((-w*.5,-.1,18.),[(0,2.),(1.4,1.59),(4.1,1.02),(12.06,.81),(13.,1.1),(14.26,.93),(14.65,1.03),(15.41,.83),(22.61,.045)],'Black iron',8,shade=False)
        b.put('Nave · meridian %02d'%i,col,game='abbey')
    # Two semi-domes flank the entrance. Western and eastern towers frame the skyline.
    for side in (-1,1):
        for y,r,z in [(PALACE-14,10.76,20.1),(PALACE+13,9.38,19.26)]:
            x=side*22.5
            b=Batch((x,y,0))
            drum(b,-.21,r,z,32)
            dome(b,z,r*1.07,.83,24,ornate=False)
            b.put('South-east conch',col,game='abbey')
            for i in range(18):
                a=i*tau/18
                b=Batch(polar(a,r)+V((x,y,0)),a-pi/2)
                lancet(b,0,-.06,5.,1.73,10.66,thick=.88)
                b.box((1.74,-.11,8.13),(.32,.51,16.49),'Iron bead')
                b.put('Conch · lights',col,game='abbey')
            collider(solids,'Dome',(x,y,z*.5),(r*2.04,r*2.04,z),kind='cylinder')
        for j,(x,y,h,r) in enumerate([(33.38,PALACE-23.,60.5,3.14),(33.38,PALACE+23.,57.5,3.14),(14.85,PALACE-28.,40.33,1.55)]):
            tower(col,solids,side*x,y,h,r,'Bell spire · %d'%j)
        b=Batch((0,0,0))
        for j in range(15):
            y=51.+j*2.64
            b.box((side*7.9,y,.24),(1.37,2.61,.54),'Blocks',.81)
            b.box((side*7.9,y,.56),(1.56,2.63,.17),'Tuff',.93)
            b.box((side*15.7,y,.24),(14.,2.69,.43),'Meadow')
        b.put('Garden · parapet',col,.017,game='abbey')
        collider(solids,'Raised bed',(side*7.9,69.5,.3),(1.49,39.56,.62))
    entry(col,solids)
    monument(col,solids)

