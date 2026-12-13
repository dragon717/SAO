"""Cut a bevelled strap following the actual yoke and rectangular pattern.
Both edges, the ferrule and punched centre bar are measured on the garment.
"""
from .surface import *


def straps(model,s,grid,waist_rows):
    body=model['FieldCoat']
    metal=model['Plate']
    m=len(grid)-1-waist_rows
    n=len(grid[0])-1
    def sample(u,v):
        a=sat(u)*n
        b=waist_rows*sat(v)+sat(v-1.)*m
        i=min(n-1,int(a))
        j=min(len(grid)-2,int(b))
        one=lerp(body.p[grid[j][i]],body.p[grid[j][i+1]],a-i)
        two=lerp(body.p[grid[j+1][i]],body.p[grid[j+1][i+1]],a-i)
        return lerp(one,two,b-j)
    def axes(u,v):
        # Sample both sides of a seam to avoid kinks at row boundaries.
        a=mul(sub(sample(u+.006,v),sample(u-.006,v)),1./.012)
        b=mul(sub(sample(u,v+.018),sample(u,v-.018)),1./.036)
        return a,b,mul(unit(cross(a,b)),s)
    end=(1.266 if s<0 else 1.19)
    front=(1.257 if s<0 else 1.313)
    path=[(.012 if s<0 else .103,(front-.958)/.435),(.078 if s<0 else .101,.889),
          (.101,1.),(.143,1.124),(.224,1.26),(.324,1.348),(.421,1.379),
          (.526,1.37),(.624,1.314),(.734,1.213),(.791,1.097),(.812,1.),
          (.81,.887),(.824,.799),(.821,(end-.958)/.435)]
    def anchor(t):
        u,v=spline(path,t)
        pos=sample(u,v)
        a,b,normal=axes(u,v)
        curve=unit(sub(sample(*spline(path,t+.006)),sample(*spline(path,t-.006))))
        width=unit(cross(curve,normal))
        g=dot(a,a)
        h=dot(a,b)
        l=dot(b,b)
        # Transform a width in metres back to the local triangle chart.
        factor=1./max(.0000001,g*l-h*h)
        du=factor*(l*dot(width,a)-h*dot(width,b))
        dv=factor*(g*dot(width,b)-h*dot(width,a))
        def along(x,r):
            x1,y1=u+x*du,v+x*dv
            return add(sample(x1,y1),mul(axes(x1,y1)[2],r))
        return pos,width,curve,normal,along
    rings=[]
    for j in range(65):
        t=j/64
        pos,width,curve,normal,along=anchor(t)
        span=.0156+.0012*sin(pi*t)
        extra=.0074*(1.-smooth(.004,.14,t))+.0071*smooth(.86,.99,t)
        lift=extra+.00179+.00098*gauss(t-.46,.19)
        row=[]
        cut=[(-1.,.0),(-.991,.76),(-.928,1.),(-.53,1.06),
             (0.,1.14),(.53,1.06),(.928,1.),(.991,.76),(1.,.0),
             (.76,-.245),(.0,-.247),(-.76,-.245)]
        for fraction,r in cut:
            p=along(span*fraction,lift+r*.00282)
            row.append(body.v(p,spine(p[2])))
        rings.append(row)
    body.grid(rings,'Leather',True,True)
    for j in (2,6):
        border=[body.p[r[j]] for r in rings]
        body.tube(border,.00113,lambda q:spine(q[2]),'Facing',5)
    for f in ([.967,.032] if s>0 else [.962]):
        k=round(f*64)
        _,width,tan,nor,along=anchor(k/64)
        pos=add(body.p[rings[k][4]],mul(nor,.00241))
        lip=[(-.84,1.),(.84,1.),(1.,.8),(1.,-.8),(.84,-1.),(-.84,-1.),(-1.,-.8),(-1.,.8)]
        loop=[add(pos,add(mul(width,x*.019),mul(tan,y*.0127))) for x,y in lip]
        metal.tube(loop,.00243,lambda q:spine(q[2]),'Dark steel',8,loop=True,guide=nor)
        metal.tube([add(pos,mul(width,sign*.0187)) for sign in (-1,1)],
                   .0019,lambda q:spine(q[2]),'Silver',8)
        # The row beyond the tongue is tucked beneath the fitting.
        for k2 in [k-1,k+1]:
            for i in rings[k2]:body.p[i]=sub(body.p[i],mul(nor,.00064))
