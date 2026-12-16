"""The working side of the market: spalled stone, an end-grain crack and worn metal."""
from geometry import *

def coping(b,x0,y0,z,width,tone):
    # A projection with a crumbling arris and a drip check under the front lip.
    rng=random.Random(round(x0*73119)+113)
    base=z-.109
    y0-=.17
    n=92
    profile=[(.129,.0),(-.077,.0),(-.087,.013),(-.097,.013),(-.108,.0),
             (-.123,.0),(-.147,.019),(-.149,.086),(-.143,.111),(-.136,.124),(.038,.131),(.13,.128)]
    count=len(profile)
    scars=[(rng.uniform(.009,.992),rng.uniform(.0031,.031),rng.uniform(.003,.019)) for j in range(17)]
    prev=None;shades=[]
    for j in range(n+1):
        t=j/n
        x=x0+width*(t-.5)
        wear=sum(depth*math.exp(-((t-loc)/s)**2) for loc,s,depth in scars)
        joint=(j in (26,66))
        row=[]
        for h,(y,z0) in enumerate(profile):
            chip=wear*(1. if h in (7,8,9) else .34 if h in (5,6) else .0)
            pigment=.613 if joint else .923
            dy=rng.uniform(-.0031,.0016)+.0024*sin(6.*x+z0)+chip
            dz=rng.uniform(-.0017,.0014)+.0021*cos(3.*x+z0)-chip*.413
            if joint:
                if y<-.12:dy+=.006
                if z0>.111:dz-=.007
            row.append(V((x,y+y0+dy,base+z0+dz)))
        if j==0:b.poly(row,'Sill · tufa',tone)
        if j==n:b.poly(row[::-1],'Sill · tufa',tone)
        if prev:
            for k in range(count):
                h=(k+1)%count
                arr=(prev[k],row[k],row[h],prev[h])
                # Texture coordinates run uninterrupted around the worn face.
                uv=[(p.x,.47*p.y+p.z+(.017 if k==3 else 0.)) for p in arr]
                b.poly(arr,'Sill · tufa',tone*(pigment if k>5 else .71),uv=uv,reverse=True)
        prev=row
    for j in range(11):
        dx=width*rng.uniform(-.46,.46)
        if abs(dx)<width*.33 and j%4:continue
        b.sphere((x0+dx,y0-.101,z+.009),(rng.uniform(.004,.026),.0081,.01),'Lichen',.628,n=5,h=4)
    # One corner holds a small seedling. Only the roots break through the joint.
    if x0>0.:
        p=V((x0-width*.407,y0-.124,z+.016))
        for j in range(18):
            a=2.399*j
            out=polar(a)
            cross=polar(a+.5*pi)
            w=rng.uniform(.006,.024)
            ht=rng.uniform(.029,.117)
            c=rng.choice(('#535520','#968343','#727432','#66702d','#586530'))
            end=p+out*ht*.71+UP*ht*rng.uniform(.073,.984)
            m=p.lerp(end,.73)+UP*.021
            b.poly((p,m-cross*w,end,m+cross*w),'Dyed',c)
            b.rod(p,m,.00086,'Timber',.93,n=4,tip=.00026)

def weigh_pan(obj,side):
    # Roll the outer flange unevenly and give the sheet a pair of small dents. All rings at
    # each chain attachment receive the same warp as the adjacent pan, including the first link.
    mesh=obj.data
    dents=[(.69*side,.107,.00237),(3.93*side,.187,.00143),(-.81*side,.069,.0017)]
    for v in mesh.vertices:
        x,y,z=v.co
        r=math.hypot(x,y)
        if r<.04 or z>-.184:continue
        lip=min(1.,max(.0,(r-.065)/.092))
        near=min(1.,max(.0,(-z-.184)/.031))
        angle=atan2(y,x)
        wear=sum(h*math.exp(-((math.remainder(angle-theta,tau))/width)**2) for theta,width,h in dents)
        corr=.00043*sin(angle*7.-side)+.000216*cos(angle*18.-1.9)+.000094*sin(angle*37.+side)
        dr=near*(corr-.46*wear)*lip
        v.co.x+=cos(angle)*dr
        v.co.y+=sin(angle)*dr
        v.co.z+=near*lip*(.00043*cos(angle*3.+side)+corr*.43-wear)
    mesh.update()

def rail(b,length,z,w):
    # Timber at the camera side of the stall. The linen rests on the unbroken upper face.
    rng=random.Random(69261)
    knots=[(-.834,.039,.005),(-.15,.063,.004),(.197,.021,.005),(.936,.061,.007),(1.24,.089,.004)]
    def damage(x):
        return sum(dx*math.exp(-((x-u)/s)**2) for u,s,dx in knots)
    w=w+.047
    seam=[(-.0235,.0035),(-.021,.1045),(.0185,.1045),(.0235,.0995),(.0235,.013),(.021,.0035)]
    p0=None
    for j in range(257):
        x=-.5*w+w*j/256
        lost=damage(x)
        row=[]
        for k,(y,h) in enumerate(seam):
            s=lost if k in (2,3,4) else .000
            y+=rng.uniform(-.00037,.00016)-s*(1. if k in (2,3) else .14)
            h-=s*(1. if k in (2,3) else .0)+rng.uniform(0.,.00052)
            row.append(V((x,y+length+.05,h+z)))
        if p0:
            for k in range(len(seam)):
                n=(k+1)%len(seam)
                q=(p0[k],row[k],row[n],p0[n])
                uv=[(v.x+.29,v.z*1.46-v.y*.61) for v in q]
                b.poly(q,'Board · front edge',.856,uv=uv)
        if j in (0,256):b.poly(row,'Board · front edge',.721,reverse=j==0)
        p0=row
    for u in [-1.43,-.996,-.326,-.193,1.171,1.42]:
        if abs(u)>w*.49:continue
        hz=z+rng.uniform(.032,.068)
        for n in (0,1):
            x=u+n*.013
            b.cyl((x,length+.0738,hz),.00471,.00234,'Gunmetal',.817,n=8,rot=(pi/2,0.,0.))
            b.torus((x,length+.0739,hz),.0062,.0011,'Timber',.384,n=9,section=5,rot=(pi/2,0.,0.))
        length0=rng.uniform(.097,.324)
        for k in range(3):
            pts=[V((u+length0*t,length+.0735,hz+.0016*sin(t*18.+k)+.009*t+.003*sin(11*t))) for t in np.linspace(0.,1.,18)]
            b.tube(pts,list(np.linspace(.00073,.00013,len(pts))),'Timber',.371,n=4)

