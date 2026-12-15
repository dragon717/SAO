"""Cabin workshop. Metres, Y up. Inside the cabin, -Z looks at the stove.
Names are stable handles for collisions, light sockets and moving props.
Blender is used off-line; no Blender dependency in the running game.
"""
import math, random, os, json
from contextlib import contextmanager
from math import sin,cos,pi,sqrt,tau
from mathutils import Matrix,Vector as V,Quaternion
from collections import OrderedDict

rng=random.Random(8314)
R=rng.uniform
pick=rng.choice
X,Y,Z=V((1,0,0)), V((0,1,0)), V((0,0,1))
O=V((0,0,0))
I=Matrix.Identity(3)
def rx(a):return Matrix.Rotation(a,3,'X')
def ry(a):return Matrix.Rotation(a,3,'Y')
def rz(a):return Matrix.Rotation(a,3,'Z')
def along(n):return Y.rotation_difference(V(n).normalized()).to_matrix()

# Surface families. The second UV carries the shading family and baked AO.
MATTE,WOOD,PLASTER,BRASS,IRON,CHINA,LINEN,RUG,DAMASK,STRIPES,LAMP,TILE,STRAW,LEAF,VELVET,PLAID,WATER,INK,STAR=range(19)
MEDAL,HERIZ,TOWEL,ROSE,QUILT,PILLOW,BATH_TOWEL,KILIM,MAT,IVY,AZURE,LILY,INLAY,CHART,NOTES,LABEL,CLOCK,MOSAIC,PASTORAL=range(32,51)
white='ffffff'
walnut='583728'; beam='492922'; honey='ac693c'; edge='c29255'; dark='281d20'
cherry='80412b'; oak='925735'; ivory='f7e7c1'; milk='fff1d8'; darkred='6c2328'
green='1e584b'; teal='347568'; spruce='133f37'; mint='90b591'; copper='bf6339'
gold='e6ac56'; champagne='f6cf7d'; pewter='626668'; black='292629'; wine='9e3942'
coals='f67427'; chalk='e2c288'; wool='dfc39d'; navy='314361'; pale='c3e1df'
leaves=['467249','6e944d','90a34e','476850','9aa753']
books=['923835','234b46','86613d','45566a','c89857','a36b44','683640']
floorwoods=['965d3d','885234','935433','8a4e32','9f6745','814c37','a46947']
pots=['dcba7c','934633','386d62','efe0b7','567f79','456587','b66b41']
class Group:
    def __init__(self,name,pivot):
        self.name=name;self.pivot=V(pivot)
        self.vertices=[];self.tri=[];self.colors=[];self.uv=[];self.smooth=[]
    def vert(self,p):
        self.vertices.append(tuple(A@V(p)+B-self.pivot))
        return len(self.vertices)-1
    def face(self,ids,c,k,uv,smooth=False):
        self.tri.append(tuple(ids));self.colors.append((c,k));self.uv.extend(uv);self.smooth.append(smooth)
# Optional face ranges for separating parts in the existing artist file.
# The unmodified workshop layout and face order remain the source of truth.
groups=OrderedDict()
ranges=[]
apertures=[]
rails=[]
folios=[]
def mark(first,name):
    ranges.append((G.name,first,len(G.tri),name))
shapes=[]
sockets={}
A=I; B=O; G=None
def part(name,pivot=(0,0,0)):
    global G
    G=groups.setdefault(name,Group(name,A@V(pivot)+B))
    return G
@contextmanager
def frame(p=(0,0,0),m=I):
    global A,B
    if isinstance(m,(int,float)):m=ry(m)
    old=A,B
    B=A@V(p)+B;A=A@m
    try:yield
    finally:A,B=old

def pin(name,p):
    sockets[name]=list(A@V(p)+B)
def hit(p,d,m=I):
    with frame(p,m):shapes.append([*B,*A.col[0],*A.col[1],*A.col[2],*d])
def quad(points,c,k=MATTE,uv=None):
    ps=list(map(V,points))
    if not uv:
        w=(ps[1]-ps[0]).length; h=(ps[-1]-ps[0]).length
        uv=[(0,0),(w,0),(w,h),(0,h)]
    G.face([G.vert(p) for p in ps],c,k,uv)
def panel(p,d,c,k=MATTE,m=I):
    x,y=[a/2 for a in d]
    with frame(p,m):quad([(-x,-y,0),(x,-y,0),(x,y,0),(-x,y,0)],c,k,[(0,0),(1,0),(1,1),(0,1)])
def box(p,d,c=walnut,k=WOOD,b=0.,m=I,solid=False):
    if solid:hit(p,d,m)
    half=V(d)*.5
    b=min(b,min(half)*.73)
    with frame(p,m):
        # A small chamfer catches the sky and hearth along the edges.
        corners={}
        for i in range(3):
            j,l=(i+1)%3,(i+2)%3
            for s in (1,-1):
                ids=[];uv=[]
                for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]:
                    unit=V();unit[i]=s;unit[j]=u;unit[l]=s*v
                    pos=V([unit[z]*(half[z]-(0 if z==i else b)) for z in range(3)])
                    idx=G.vert(pos)
                    ids.append(idx);corners[i,tuple(unit)]=(idx,pos)
                    uv.append((pos[j],pos[l]) if d[j]>=d[l] else (pos[l],pos[j]))
                G.face(ids,c,k,uv)
        if b<=0:return
        for i in range(3):
            j,l=(i+1)%3,(i+2)%3
            for sj in [-1,1]:
                for sl in [-1,1]:
                    edge_ids=[]
                    for f,si in [(j,-1),(l,-1),(l,1),(j,1)]:
                        v=V();v[i]=si;v[j]=sj;v[l]=sl
                        edge_ids.append(corners[f,tuple(v)][0])
                    if sj*sl<0:edge_ids.reverse()
                    G.face(edge_ids,c,k,[(0,0),(0,b),(d[i],b),(d[i],0)])
        for sx in [-1,1]:
            for sy in [-1,1]:
                for sz in [-1,1]:
                    v=(sx,sy,sz)
                    face=[corners[i,v][0] for i in range(3)]
                    if sx*sy*sz<0:face.reverse()
                    G.face(face,c,k,[(0,0),(b,0),(0,b)])
def span(a,b,w,d,c=walnut,k=WOOD,bev=0):
    a,b=V(a),V(b)
    box((a+b)*.5,(w,(b-a).length,d),c,k,bev,along(b-a))
def grid(fn,u,v,c,k=MATTE,uv=(1,1),smooth=True,flip=False):
    prev=[]
    for j in range(v+1):
        row=[G.vert(fn(i/u,j/v)) for i in range(u+1)]
        if j:
            for i in range(u):
                winding=[prev[i],prev[i+1],row[i+1],row[i]]
                tex=[(x*uv[0]/u,y*uv[1]/v) for x,y in ((i,j-1),(i+1,j-1),(i+1,j),(i,j))]
                if flip:winding.reverse();tex.reverse()
                G.face(winding,c,k,tex,smooth)
        prev=row
def lathe(p,profile,c,k=MATTE,n=20,m=I,caps=True,scale=(1,1,1),smooth=False):
    with frame(p,m):
        rows=[]
        for i,(r,h) in enumerate(profile):
            row=[G.vert((r*cos(tau*j/n)*scale[0],h*scale[1],r*sin(tau*j/n)*scale[2])) for j in range(n)]
            if i:
                prev=rows[-1]
                for j in range(n):
                    l=(j+1)%n
                    G.face([prev[j],row[j],row[l],prev[l]],c,k,[(j/n,(i-1)/(len(profile)-1)),(j/n,i/(len(profile)-1)),((j+1)/n,i/(len(profile)-1)),((j+1)/n,(i-1)/(len(profile)-1))],smooth)
            rows.append(row)
        if caps:
            for which in [0,-1]:
                ids=rows[which];tex=[(.5+.5*cos(tau*j/n),.5+.5*sin(tau*j/n)) for j in range(n)]
                if which:ids=ids[::-1];tex.reverse()
                G.face(ids,c,k,tex)
def tube(p,r,h,c,k=MATTE,n=16,m=I,r2=None):
    lathe(p,[(r,-h*.5),(r2 if r2 is not None else r,h*.5)],c,k,n,m)
def rod(a,b,r,c,k=MATTE,n=10,r2=None):
    a,b=V(a),V(b)
    if (a-b).length>.00001:tube((a+b)*.5,r,(a-b).length,c,k,n,along(b-a),r2)
def power(q,e):return math.copysign(abs(q)**e,q)
def ball(p,r,c,k=MATTE,m=I,n=14,v=8,e=1.):
    if isinstance(r,(int,float)):r=(r,r,r)
    def point(u,w):
        t=(w-.5)*pi*.9999
        return r[0]*power(cos(u*tau)*cos(t),e),r[1]*power(sin(t),e),r[2]*power(sin(u*tau)*cos(t),e)
    with frame(p,m):grid(point,n,v,c,k,flip=True)
def torus(p,r,t,c=gold,k=BRASS,m=I,n=24,ratio=1.):
    def point(u,v):
        ring=r+t*cos(v*tau)
        return (cos(u*tau)*ring,sin(v*tau)*t,sin(u*tau)*ring*ratio)
    with frame(p,m):grid(point,n,6,c,k,flip=True)
def pipe(points,r,c,k=MATTE,n=7):
    # Parallel transport around every bend.
    pts=[V(p) for p in points]
    prev=None;side=None
    for i,p in enumerate(pts):
        axis=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        side=axis.orthogonal().normalized() if side is None else (side-axis*axis.dot(side)).normalized()
        normal=axis.cross(side)
        row=[G.vert(p+side*(r*cos(tau*j/n))+normal*(r*sin(tau*j/n))) for j in range(n)]
        if i:
            for j in range(n):
                l=(j+1)%n
                G.face([prev[j],prev[l],row[l],row[j]],c,k,[(j/n,0),((j+1)/n,0),((j+1)/n,1),(j/n,1)],True)
        prev=row
def loop(p,r,m=I,count=28,lo=0.,hi=tau,aspect=1.):
    return [V(p)+m@V((r*cos(t),r*sin(t)*aspect,0)) for t in (lo+(hi-lo)*j/count for j in range(count+1))]
def arch(p,r,thick,c,k=WOOD,aspect=1.):
    pipe(loop(p,r,count=32,hi=pi,aspect=aspect),thick,c,k,10)
def picture(p,d,c,k=WOOD,thick=.046,bevel=.007):
    w,h=d;x,y,z=p
    for sign in [-1,1]:
        box((x+sign*w/2,y,z),(thick,h+thick,thick),c,k,bevel)
        box((x,y+sign*h/2,z),(w-thick,thick,thick),c,k,bevel)
def star(p,r,c=champagne,k=BRASS):
    with frame(p):
        for i in range(4):
            with frame(m=rz(i*pi*.5)):
                quad([(-r*.16,0,0),(r*.16,0,0),(0,r,0),(0,0,0)],c,k)
def flower(p,s,c,stem=False,n=6):
    with frame(p):
        if stem:rod((0,-s*4,0),(0,0,0),s*.06,leaves[0],LEAF,5)
        for i in range(n):
            m=rz(tau*i/n)
            ball(m@V((0,s*.55,0)),(s*.32,s*.59,s*.105),c,LEAF,m,7,4)
        ball((0,0,s*.12),(s*.29,s*.29,s*.15),gold,MATTE,n=9,v=4)
def turned(p,h,r,c=walnut,k=WOOD,n=12):
    lathe(p,[(r*a,h*b) for a,b in [(1,0),(1,.08),(.62,.13),(.72,.2),(.4,.28),(.49,.64),(.82,.71),(.63,.80),(.96,.90),(.96,1)]],c,k,n)
def rug(p,w,d,round_=False):
    if round_:
        tube(p,w*.5,.009,white,MEDAL,96)
    else:
        x,y,z=p
        with frame((x,y,z),rx(-pi/2)):panel(O,(w,d),white,HERIZ)
def book(p,w,h,d,c=None,tilt=0):
    c=c or pick(books)
    with frame(p,rz(tilt)):
        box((0,h*.5,0),(w,h,d),c,LINEN,.009)
        for f in [.12,.19,.83]:
            box((0,h*f,d*.503),(w*.88,.009,.006),gold,BRASS)
        if w>.058:panel((0,h*.63,d*.509),(w*.71,h*.196),white,LABEL)
def volumes(x,y,z,num,sz=1):
    for i in range(num):
        w=R(.045,.086)*sz
        book((x+w/2,y,z),w,R(.21,.33)*sz,.19*sz,tilt=.18 if i==num-1 else 0)
        x+=w+.005
def stack(p,count,sz=1):
    for j in range(count):
        with frame(V(p)+Y*j*.066*sz,R(-.18,.18)):
            c=pick(books)
            box((0,.031*sz,0),(.321*sz,.047*sz,.244*sz),ivory,LINEN)
            for f in [.005,.058]:box((0,f*sz,0),(.334*sz,.01*sz,.26*sz),c,LINEN)
            box((0,.032*sz,-.123*sz),(.334*sz,.062*sz,.02*sz),c)
