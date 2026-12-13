"""Inset sleeve construction.

Cut a true armhole into the torso. Its boundary belongs to the garment, not
a second cap. A 48-to-24 ring transition meets the volume-changing sleeve
where every first-row shape displacement is constrained to zero.
"""
from .surface import *

def open_pattern(model,s,grid,m):
    garment=model["FieldCoat"]
    if not hasattr(model,'armholes'):model.armholes={}
    middle=(15,m-2)
    edges=[]
    x0,y0=middle
    base=[[garment.p[k] for k in row] for row in grid]
    def sample(x,y):
        i=int(x)
        j=int(y)
        return lerp(lerp(base[j][i],base[j][i+1],x-i),lerp(base[j+1][i],base[j+1][i+1],x-i),y-j)
    drop=set()
    for j in range(y0-13,y0+14):
        for i in range(x0-13,x0+14):
            dx=i-x0
            dy=j-y0
            r=max(abs(dx),abs(dy))
            index=grid[j][i]
            if r<=6:drop.add(index)
            if r==6:edges.append((atan2(dy,dx)%tau,index))
            if r==0:continue
            # Smooth the expanded edge loops as well as the boundary. The
            # seam passes from the shoulder blade, over the shoulder to the pit.
            f=1.-smooth(6.,13.,r)
            k=mix(1.,r/sqrt(dx*dx+dy*dy),f)
            x=x0+k*dx-.45*f*dy/6.
            y=y0+k*dy
            p=sample(x,y)
            garment.p[index]=p
            garment.bones[index]=spine(p[2])
    keep=[(face,mat) for face,mat in zip(garment.polys,garment.mats)
          if not (mat=='Midnight wool' and all(i in drop for i in face))]
    garment.polys=[f for f,c in keep]
    garment.mats=[c for f,c in keep]
    model.armholes[s]=[k for _,k in sorted(edges)]
    assert len(model.armholes[s])==48

def inset(model,s,side,first,sleeve,x=0.215):
    """Cut in a lowered position and invert the neutral linear blend map.
    A small amount of ease lets the deltoid pass under the cloth on elevation.
    """
    cloth=model["FieldCoat"]
    arm=side+"UpperArm"
    cap=model.armholes[s]
    def posed(p,w,reverse=False):
        a=s*p[0]-.167
        z=p[2]-1.411
        c=1.-w+w*cos(1.43)
        d=w*sin(1.43)
        if reverse:
            k=c*c+d*d
            return (s*(.167+(c*a-d*z)/k),p[1],1.411+(d*a+c*z)/k)
        return (s*(.167+c*a+d*z),p[1],1.411+c*z-d*a)
    def location(i,t):
        a=tau*i/48
        u=cos(a)
        v=sin(a)
        head=cloth.p[cap[i]]
        end=posed(sleeve(x,a),1.)
        above=max(0.,v)
        under=max(0.,-v)
        outward=abs(u)
        p1=add(head,(s*(.026*above+.015*outward+.005*under),
                     .006*u,-.002*above+.004*under-.003*outward))
        p2=add(end,(s*(.003-.006*under),.006*u,
                    .052*above+.027*outward-.024*under))
        a1=lerp(head,p1,t)
        b=lerp(p1,p2,t)
        c=lerp(p2,end,t)
        p=lerp(lerp(a1,b,t),lerp(b,c,t),t)
        rise=smooth(.01,.96,t)
        # Prevent a sharp pinch in the inward quadrant on arm lift.
        p=add(p,(s*.0026*above*sin(pi*t),.0008*u*sin(4*pi*t)*under,0.))
        lowered=posed(p,rise,True)
        # The axillary section unfolds as a triangular gusset. It must
        # not inherit the outward deltoid arc when the arm is overhead.
        bind=sleeve(x,a)
        b1=add(head,(s*.0025,.002*u,.022*under+.008*outward))
        b2=add(bind,(-s*.022,.003*u,-.012*under-.0036*outward))
        form=lerp(lerp(lerp(head,b1,t),lerp(b1,b2,t),t),
                  lerp(lerp(b1,b2,t),lerp(b2,bind,t),t),t)
        return lerp(lowered,form,smooth(.61,-.188,v)),rise
    table=[cap]
    for j in range(1,8):
        t=j/8
        line=[]
        for i in range(48):
            p,rise=location(i,t)
            weights={k:w*(1.-rise) for k,w in cloth.bones[cap[i]].items() if w*(1.-rise)>.00001}
            weights[arm]=1.-sum(weights.values())
            line.append(cloth.v(p,weights))
        table.append(line)
    cloth.grid(table,"Midnight wool",True,False,s<0)
    # Exact shared positions and bind weights at the seam into the flexors.
    assert len(first)==24
    layer=[cloth.v(model['Flexors'].p[k],model['Flexors'].bones[k]) for k in first]
    for i in range(24):
        e=(i+1)%24
        a,b,c=table[-1][2*i],table[-1][2*i+1],table[-1][(2*i+2)%48]
        cloth.f([a,b,layer[i]],'Midnight wool',s<0)
        cloth.f([b,layer[e],layer[i]],'Midnight wool',s<0)
        cloth.f([b,c,layer[e]],'Midnight wool',s<0)
    # A continuous bound edge crosses the armhole. Return the actual
    # ring vertices in longitudinal order, with the matching 48:24 index.
    return [k[14] for k in table]+[layer[7]]
