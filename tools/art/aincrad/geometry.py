"""Metre-space geometry library. Local y points north. The street façade faces -Y."""
import bpy, math, random, os, json
from pathlib import Path
from math import cos,sin,pi,tau,sqrt,atan2,radians
from mathutils import Vector as V, Matrix, Euler, Quaternion
import numpy as np

ROOT=Path(__file__).resolve().parents[3]
WORK=Path(os.environ.get('AINCRAD_WORK',str(ROOT/'build'/'sky100')))
SRC=WORK/'sources'
DELIVERY=ROOT/'制作'/'场景'/'艾恩葛朗特'
UP=V((0,0,1))
X=V((1,0,0))
Y=V((0,1,0))
WHITE=(1.,1.,1.)
def xyz(p):return V(p)
def lerp(a,b,t):return a+(b-a)*t
def sat(t):return max(0,min(1,t))
def smooth(t):
    t=sat(t)
    return t*t*(3-2*t)
def polar(angle,radius=1):return V((radius*cos(angle),radius*sin(angle),0))
def basis(a):return Matrix.Rotation(a,3,'Z')
def sRGB(hexstring):
    c=hexstring.lstrip('#')
    rgb=(int(c[j:j+2],16)/255 for j in (0,2,4))
    return tuple(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in rgb)
def tint(c):
    return sRGB(c) if isinstance(c,str) else (c,c,c) if isinstance(c,(int,float)) else c
def mul(c,ratio):return tuple(i*ratio for i in tint(c))
def collection(name,parent=None):
    c=bpy.data.collections.new(name)
    (parent or bpy.context.scene.collection).children.link(c)
    return c
def link(name,data,parent):
    ob=bpy.data.objects.new(name,data)
    parent.objects.link(ob)
    return ob
def empty(name,co,parent):
    ob=link(name,None,parent);ob.location=co;ob.empty_display_type='PLAIN_AXES';ob.empty_display_size=.2
    return ob
def mark(ob,tag):
    if tag:ob['game']=tag
    return ob
def instance(src,col,location,rotation=0,scale=1,name=None,game=None):
    obj=link(name or src.name,src.data,col)
    obj.location=location
    if isinstance(rotation,Quaternion):
        obj.rotation_mode='QUATERNION';obj.rotation_quaternion=rotation
    else:obj.rotation_euler=(0,0,rotation) if isinstance(rotation,(int,float)) else rotation
    obj.scale=tint(scale)
    if game is None:game=src.get('game')
    if game:mark(obj,game)
    return obj
def edge_bevel(ob,width,segments=2,angle=.61):
    if width<=0:return ob
    b=ob.modifiers.new('Light-catching arrises','BEVEL')
    b.width=width;b.segments=segments;b.limit_method='ANGLE';b.angle_limit=angle;b.harden_normals=True
    b.use_clamp_overlap=False
    w=ob.modifiers.new('Face weights','WEIGHTED_NORMAL');w.keep_sharp=True;w.weight=65
    return ob

class Batch:
    """One draw group, metric UV islands, corner tint, edit-friendly quads."""
    def __init__(self,origin=(0.,0.,0.),yaw=0.):
        self.v=[];self.f=[];self.mi=[];self.uv=[];self.rgb=[];self.smooth=[];self.slots={}
        self.move(origin,yaw)
    def move(self,p,yaw=0.):
        self.offset=V(p);self.rot=basis(yaw) if isinstance(yaw,(int,float)) else yaw
        self.identity=(yaw==0 and tuple(p)==(0.,0.,0.))
        return self
    def world(self,p):return self.offset+self.rot@V(p)
    def add(self,points):
        i=len(self.v)
        if self.identity:self.v.extend(points)
        else:self.v.extend(self.offset+self.rot@V(p) for p in points)
        return i
    def face(self,idx,m,c=WHITE,uv=None,shade=False):
        self.f.append(idx)
        if m not in self.slots:self.slots[m]=len(self.slots)
        self.mi.append(self.slots[m]);self.smooth.append(shade)
        if isinstance(c,list):self.rgb.extend((*tint(k),1.) for k in c)
        else:self.rgb.extend([(*tint(c),1.)]*len(idx))
        if uv is None:
            pts=[V(self.v[j]) for j in idx]
            v0=pts[0];e=(pts[1]-v0).normalized();a=e.cross(pts[-1]-v0).normalized()
            if abs(a.z)>.77:u,v=X,Y
            else:u=UP.cross(a).normalized();v=a.cross(u)
            uv=[(p.dot(u),p.dot(v)) for p in pts]
        self.uv.extend(uv)
    def poly(self,p,m,c=WHITE,uv=None,shade=False,reverse=False):
        p=list(p);i=self.add(p)
        idx=tuple(range(i,i+len(p)))
        self.face(idx[::-1] if reverse else idx,m,c,uv[::-1] if reverse and uv is not None else uv,shade)
    def box(self,p,size,m,c=WHITE,rot=None,uv0=None):
        x,y,z=(d/2 for d in size)
        if min(x,y,z)<=0:return
        pts=((-x,-y,-z),(x,-y,-z),(x,y,-z),(-x,y,-z),(-x,-y,z),(x,-y,z),(x,y,z),(-x,y,z))
        if rot is not None:
            r=basis(rot) if isinstance(rot,(int,float)) else (Euler(rot).to_matrix() if isinstance(rot,tuple) else rot)
            p=V(p);i=self.add([p+r@V(pt) for pt in pts])
        else:i=self.add([(p[0]+a,p[1]+b,p[2]+d) for a,b,d in pts])
        u,v=uv0 if uv0 is not None else (p[0]+.387*p[1],p[2])
        for ids,a,b in (((0,1,5,4),x,z),((1,2,6,5),y,z),((2,3,7,6),x,z),((3,0,4,7),y,z),((4,5,6,7),x,y),((3,2,1,0),x,y)):
            self.face(tuple(i+k for k in ids),m,c,((u-a,v-b),(u+a,v-b),(u+a,v+b),(u-a,v+b)))
    def beam(self,p,q,w,d,m,c=WHITE,ref=(0,1,0)):
        p,q=V(p),V(q);along=q-p
        if along.length<1e-6:return
        up=along.normalized();side=V(ref).cross(up)
        if side.length<.001:side=up.orthogonal()
        side.normalize();normal=up.cross(side)
        self.box((p+q)*.5,(w,d,along.length),m,c,Matrix((side,normal,up)).transposed())
    def lathe(self,p,profile,m,n=24,c=WHITE,shade=True,caps=True,rot=None,a0=0.,arc=tau):
        """profile is a sequence of (height,radius) pairs from base upwards."""
        if rot is None:r=Matrix.Identity(3)
        elif isinstance(rot,tuple):r=Euler(rot).to_matrix()
        else:r=rot
        p=V(p)
        ring=[r@polar(a0+arc*j/n) for j in range(n+int(arc<tau))]
        k=len(ring);axis=r@UP;prev=0;v=0.
        for h,(z,rad) in enumerate(profile):
            o=p+axis*z
            row=self.add([o+t*max(rad,1e-5) for t in ring])
            if h:
                za,ra=profile[h-1]
                du=arc*(rad+ra)*.5/n;v1=v+math.hypot(z-za,rad-ra)
                for j in range(n):
                    l=(j+1)%k
                    self.face((prev+j,prev+l,row+l,row+j),m[h-1] if isinstance(m,list) else m,c,((j*du,v),((j+1)*du,v),((j+1)*du,v1),(j*du,v1)),shade)
                v=v1
            if caps and arc>=tau and h in (0,len(profile)-1) and rad>0.0001:
                self.face(tuple(range(row,row+n))[::1 if h else -1],(m[-1] if h else m[0]) if isinstance(m,list) else m,c)
            prev=row
    def cyl(self,p,r,h,m,c=WHITE,n=16,top=None,shade=True,rot=None):
        self.lathe(p,[(-h/2,r),(h/2,r if top is None else top)],m,n,c,shade,True,rot)
    def rod(self,p,q,r,m,c=WHITE,n=8,tip=None,shade=True):
        p,q=V(p),V(q);v=q-p
        if v.length<1e-6:return
        self.cyl((p+q)*.5,r,v.length,m,c,n,tip,shade,UP.rotation_difference(v.normalized()).to_matrix())
    def sphere(self,p,r,m,c=WHITE,n=16,h=9,rot=None):
        size=tint(r)
        rs=Matrix.Diagonal(size)
        if rot is not None:rs=(Euler(rot).to_matrix() if isinstance(rot,tuple) else rot)@rs
        self.lathe(p,[(sin(pi*(i/h-.5)),max(.0001,cos(pi*(i/h-.5)))) for i in range(h+1)],m,n,c,True,False,rs)
    def tube(self,points,r,m,c=WHITE,n=7,closed=False):
        pts=[V(pt) for pt in points];axis=None;first=0;prev=None;v=0
        for j,p in enumerate(pts):
            t=(pts[(j+1)%len(pts) if closed else min(j+1,len(pts)-1)]-pts[j-1 if closed else max(0,j-1)]).normalized()
            if axis is None:axis=t.orthogonal().normalized()
            else:axis=(axis-t*axis.dot(t)).normalized()
            side=t.cross(axis)
            rad=float(r[j] if isinstance(r,list) else r)
            row=self.add([p+rad*(axis*cos(tau*i/n)+side*sin(tau*i/n)) for i in range(n)])
            if j==0:first=row
            if j>0:
                v1=v+(p-pts[j-1]).length
                for i in range(n):
                    k=(i+1)%n;u=rad*tau/n
                    self.face((prev+i,prev+k,row+k,row+i),m,c,((i*u,v),((i+1)*u,v),((i+1)*u,v1),(i*u,v1)),True)
                v=v1
            prev=row
        if closed:
            for i in range(n):
                k=(i+1)%n
                self.face((prev+i,prev+k,first+k,first+i),m,c,shade=True)
    def torus(self,p,r,wire,m,c=WHITE,n=32,section=6,rot=None):
        mat=Matrix.Identity(3) if rot is None else (Euler(rot).to_matrix() if isinstance(rot,tuple) else rot)
        self.tube([V(p)+mat@polar(tau*j/n,r) for j in range(n)],wire,m,c,section,True)
    def prism(self,outline,y,depth,m,c=WHITE):
        """CCW in elevation, extruded in depth."""
        strip=list(outline)
        i=self.add([(x,f,z) for f in (y-depth*.5,y+depth*.5) for x,z in strip])
        n=len(strip)
        self.face(tuple(range(i,i+n)),m,c,strip)
        self.face(tuple(reversed(range(i+n,i+2*n))),m,c,strip[::-1])
        for j in range(n):
            k=(j+1)%n
            self.face((i+j,i+j+n,i+k+n,i+k),m,c)
    def arch(self,x,y,z,r,w,d,m,c=WHITE,n=17,gap=.006,keystone=0,ratio=1):
        for i in range(n):
            a=i*pi/n+gap*.5/r;b=(i+1)*pi/n-gap*.5/r
            extra=keystone if i==n//2 else 0.
            self.prism([(x+cos(t)*rr,z+sin(t)*rr*ratio) for t,rr in ((a,r),(a,r+w+extra),(b,r+w+extra),(b,r))],y-extra*.26,d+extra*.52,m,c if not callable(c) else c(i))
    def arcade(self,x,y,z,r,top,d,m,c=WHITE,n=16,ratio=1):
        # Solid spandrels with a real clear opening underneath.
        for i in range(n):
            a=pi-i*pi/n;b=pi-(i+1)*pi/n
            p=(x+cos(a)*r,z+sin(a)*r*ratio);q=(x+cos(b)*r,z+sin(b)*r*ratio)
            self.prism((p,q,(q[0],top),(p[0],top)),y,d,m,c)
    def grid(self,points,n,m,uv=None,colors=None,reverse=False,smooth=True,c=WHITE):
        k=len(points)//n;i=self.add(points)
        for y in range(k-1):
            for x in range(n-1):
                j=y*n+x;quad=(j,j+1,j+n+1,j+n)
                if reverse:quad=quad[::-1]
                self.face(tuple(i+q for q in quad),m,c if colors is None else [colors[q] for q in quad],None if uv is None else [uv[q] for q in quad],smooth)
    def put(self,name,col,bevel=0,game=None,tags=None,segments=2):
        if not self.f:return None
        data=bpy.data.meshes.new(name)
        data.from_pydata(self.v,[],self.f)
        for m in self.slots:
            mat=bpy.data.materials[m] if isinstance(m,str) else m
            data.materials.append(mat)
        data.polygons.foreach_set('material_index',np.asarray(self.mi,dtype=np.int32))
        data.polygons.foreach_set('use_smooth',np.asarray(self.smooth,dtype=np.bool_))
        data.uv_layers.new(name="UVMap").data.foreach_set('uv',np.asarray(self.uv,dtype=np.float32).reshape(-1))
        data.color_attributes.new('Tint','BYTE_COLOR','CORNER').data.foreach_set('color',np.asarray(self.rgb,dtype=np.float32).reshape(-1))
        data.update()
        obj=link(name,data,col)
        if tags:
            for k,v in tags.items():obj[k]=v
        return mark(edge_bevel(obj,bevel,segments),game)
def obj_arrays(name,verts,faces,col,mat,uv=None,colors=None,flat=False,game=None):
    mesh=bpy.data.meshes.new(name)
    verts=np.ascontiguousarray(verts,dtype=np.float32).reshape(-1,3)
    faces=np.ascontiguousarray(faces,dtype=np.int32)
    mesh.vertices.add(len(verts));mesh.vertices.foreach_set('co',verts.ravel())
    mesh.loops.add(faces.size);mesh.loops.foreach_set('vertex_index',faces.ravel())
    mesh.polygons.add(len(faces))
    mesh.polygons.foreach_set('loop_start',np.arange(0,faces.size,faces.shape[1],dtype=np.int32))
    if not flat:mesh.polygons.foreach_set('use_smooth',np.ones(len(faces),dtype=np.bool_))
    if uv is not None:
        layer=mesh.uv_layers.new(name='UVMap')
        layer.data.foreach_set('uv',np.ascontiguousarray(uv,np.float32).reshape(-1,2)[faces.ravel()].ravel())
    if colors is not None:
        rgb=np.ones((len(verts),4),dtype=np.float32);rgb[:,:3]=np.asarray(colors).reshape(-1,3)
        mesh.color_attributes.new('Tint','BYTE_COLOR','POINT').data.foreach_set('color',rgb.ravel())
    mesh.materials.append(bpy.data.materials[mat] if isinstance(mat,str) else mat)
    mesh.update(calc_edges=True)
    return mark(link(name,mesh,col),game)
def gridfaces(rows,cols):
    a=np.arange(rows*cols,dtype=np.int32).reshape(rows,cols)[:-1,:-1].ravel()
    return np.stack((a,a+1,a+1+cols,a+cols),axis=-1)

