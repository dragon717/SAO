"""Metre-scale pattern making. Coordinates are right handed, front is -Y.

The same measurements can be cut as sparse cages for Blender subdivision or
sampled directly as continuous cross-sections for the independent GLB writer.
"""
from math import cos, sin, tau, sqrt, pi, exp, floor, atan2

X,Y,Z = (1.,0.,0.),(0.,1.,0.),(0.,0.,1.)
ORIGIN = (0.,0.,0.)
def add(p,q): return tuple(a+b for a,b in zip(p,q))
def sub(p,q): return tuple(a-b for a,b in zip(p,q))
def mul(p,w): return tuple(a*w for a in p)
def dot(p,q): return sum(a*b for a,b in zip(p,q))
def unit(p): return mul(p,1./max(1e-10,sqrt(dot(p,p))))
def cross(p,q): return (p[1]*q[2]-p[2]*q[1],p[2]*q[0]-p[0]*q[2],p[0]*q[1]-p[1]*q[0])
def mix(a,b,t): return a+(b-a)*t
def lerp(a,b,t): return tuple(mix(v,w,t) for v,w in zip(a,b))
def sat(t): return min(1.,max(0.,t))
def smooth(a,b,t):
    u=sat((t-a)/(b-a))
    return u*u*(3.-2.*u)
def gauss(x,r): return exp(-(x/r)**2)
def frame(direction,guide):
    d=unit(direction)
    if abs(dot(d,unit(guide)))>.997:guide=Z if abs(d[2])<.9 else X
    v=unit(cross(d,guide))
    return cross(v,d),v

def spline(rows,f,loop=False):
    """Cardinal interpolation, with natural end tangents."""
    n=len(rows)
    t=sat(f)*(n if loop else n-1)
    i=floor(t)
    u=t-i
    p,q,r,s=[rows[j%n if loop else min(n-1,max(0,j))] for j in (i-1,i,i+1,i+2)]
    return tuple(b+.5*u*((c-a)+u*((2*a-5*b+4*c-d)+u*(3*b-a-3*c+d))) for a,b,c,d in zip(p,q,r,s))

def at(rows,u):
    if u<=rows[0][0]:return rows[0][1:]
    for a,b in zip(rows,rows[1:]):
        if u<=b[0]:return lerp(a[1:],b[1:],(u-a[0])/(b[0]-a[0]))
    return rows[-1][1:]

def bind(a,b,t):
    if t<=.0001:return {a:1.}
    if t>=.9999:return {b:1.}
    return {a:1.-t,b:t}

def spine(z):
    if z<1.06:return bind("Hips","Spine",smooth(.904,1.053,z))
    if z<1.286:return bind("Spine","Chest",smooth(1.077,1.252,z))
    return bind("Chest","UpperChest",smooth(1.287,1.409,z))

# Linear reflectance. No photographs or camera-projected decals.
DYES={
    "Skin":((.975,.694,.53),0.,.87), "Amber skin":((.917,.548,.398),0.,.88),
    "Lids":((.026,.015,.024),0.,.95), "Ink":((.013,.009,.017),0.,.9),
    "Sclera":((.92,.915,.87),0.,.27), "Lip":((.24,.082,.058),0.,.84),
    "Tongue":((.53,.129,.132),0.,.8), "Mouth":((.077,.018,.021),0.,.89),
    "Hair":((.022,.027,.044),0.,.67), "Hair tint":((.03,.038,.061),0.,.58),
    "Midnight wool":((.019,.025,.041),0.,.77), "Tunic":((.036,.042,.065),0.,.86),
    "Facing":((.049,.058,.086),0.,.62), "Leather":((.033,.031,.047),0.,.54),
    "Piping":((.427,.505,.58),.16,.45), "Dark steel":((.14,.179,.235),.45,.4),
    "Silver":((.63,.72,.781),.77,.29), "Onyx":((.025,.041,.067),.48,.41),
    "Storm hem":((.019,.024,.045),0.,.76)
}

class Surface:
    def __init__(self,name):
        self.name=name
        self.p=[]
        self.uv=[]
        self.bones=[]
        self.labels=[]
        self.polys=[]
        self.mats=[]
        self.shapes={}
    def v(self,p,bone,uv=None,tag=""):
        self.p.append(tuple(p))
        self.bones.append({bone:1.} if isinstance(bone,str) else bone)
        self.uv.append(uv if uv is not None else (.5+atan2(p[1],p[0])/tau,p[2]/1.9))
        self.labels.append(tag)
        return len(self.p)-1
    def f(self,indices,mat,reverse=False):
        self.polys.append(tuple(reversed(indices)) if reverse else tuple(indices))
        self.mats.append(mat)
    def grid(self,lines,mat,closed=False,caps=False,reverse=False):
        for a,b in zip(lines,lines[1:]):
            for j in range(len(a) if closed else len(a)-1):
                k=(j+1)%len(a)
                self.f([a[j],a[k],b[k],b[j]],mat,reverse)
        if caps:
            self.f(lines[0],mat,not reverse)
            self.f(lines[-1],mat,reverse)
    def tube(self,points,r,bone,mat,n=8,tag="",guide=X,loop=False,flat=1.0,uv=None):
        lines=[]
        L=len(points)
        for j,p in enumerate(points):
            d=sub(points[(j+1)%L if loop else min(L-1,j+1)],points[(j-1)%L if loop else max(0,j-1)])
            u,v=frame(d,guide)
            guide=u
            radius=r[j] if isinstance(r,(list,tuple)) else r
            bind_at=bone(p) if callable(bone) else bone
            line=[]
            for i in range(n):
                t=tau*i/n
                q=add(p,add(mul(u,cos(t)*radius),mul(v,sin(t)*radius*flat)))
                line.append(self.v(q,bind_at,uv(j,i) if uv else None,tag))
            lines.append(line)
        self.grid(lines+[lines[0]] if loop else lines,mat,True,not loop)
    def ellipsoid(self,p,r,bone,mat,tag="",n=14,m=9):
        lines=[]
        for i in range(m+1):
            v=(i/m-.5)*3.085
            line=[]
            for j in range(n):
                u=tau*j/n
                pt=add(p,(r[0]*cos(u)*cos(v),r[1]*sin(u)*cos(v),r[2]*sin(v)))
                line.append(self.v(pt,bone,None,tag))
            lines.append(line)
        self.grid(lines,mat,True,True)
    def section(self,profile,bone,mat,n=24,fn=None,caps=True,tag=""):
        lines=[]
        for z,rx,ry,y,*other in profile:
            x=other[0] if other else 0.
            line=[]
            for j in range(n):
                t=tau*j/n
                p=(x+rx*cos(t),y+ry*sin(t),z)
                if fn:p=fn(p,t)
                line.append(self.v(p,bone(p) if callable(bone) else bone,None,tag))
            lines.append(line)
        self.grid(lines,mat,True,caps)
    def validate(self):
        assert len(self.p)==len(self.bones)==len(self.uv)==len(self.labels)>0,self.name
        assert all(abs(sum(w.values())-1.)<1.e-5 and len(w)<=4 for w in self.bones)
        assert all(m in DYES for m in self.mats) and len(self.polys)==len(self.mats)
        assert all(0<=i<len(self.p) for poly in self.polys for i in poly)
        assert all(len(val)>0 for val in self.shapes.values())
        assert all(-3.<k<3. for p in self.p for k in p)

class Figure:
    def __init__(self,direct=False):
        self.direct=direct
        self.parts={n:Surface(n) for n in ('Face','Locks','Flyaways','FieldCoat','Flexors','Mantle','Plate')}
        self.joints={}
        self.clips={}
    def joint(self,name,p,q,parent=None):
        assert name not in self.joints and (not parent or parent in self.joints)
        self.joints[name]=(p,q,parent)
    def __getitem__(self,name):return self.parts[name]

def sections(rows,t):
    """Cubic interpolation with shape-preserving tangent limits in height."""
    if t<=rows[0][0]:return rows[0][1:]
    if t>=rows[-1][0]:return rows[-1][1:]
    for i in range(len(rows)-1):
        a,b=rows[i:i+2]
        if t>b[0]:continue
        h=b[0]-a[0]
        v=(t-a[0])/h
        first=rows[max(0,i-1)]
        last=rows[min(len(rows)-1,i+2)]
        def slope(j,a,b):return (b[j]-a[j])/max(1.e-9,b[0]-a[0])
        def limit(p,q):return 0. if p*q<=0. else 2.*p*q/(p+q)
        values=[]
        for j in range(1,len(a)):
            v1=slope(j,a,b)
            m0=limit(slope(j,first,a),v1) if i else v1
            m1=limit(v1,slope(j,b,last)) if last!=b else v1
            values.append(mix(a[j],b[j],v*v*(3.-2.*v))+h*(v*(1.-v)**2*m0-v*v*(1.-v)*m1))
        return tuple(values)
