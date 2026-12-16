"""门外来客 — photographic stage helpers; metres, Z up, 24 fps.
Source sets are appended, never saved over. Each shot packs its own maps.
"""
import bpy, bmesh, math, os, sys, json, random, time
from math import sin,cos,sqrt,pi,tau,exp,atan2,radians as rad
from mathutils import Vector as V, Matrix,Quaternion,Euler
from pathlib import Path
import numpy as np
DIR=Path(__file__).resolve().parents[1]
SRC=DIR.parent
GAME=SRC.parents[2]
WORK=Path(os.getenv('D',DIR/'中间文件'))
ASSETS=Path(os.getenv('BIRD_MAPS',WORK/'ref'))
SET=DIR/'摄影棚'
FPS=24
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
rng=random.Random(10472)
U=rng.uniform
S=bpy.context.scene
D=bpy.data
def mix(a,b,t):return a+(b-a)*t
def sat(t):return min(1.,max(0.,t))
def smooth(a,b,t):
 q=sat((t-a)/(b-a));return q*q*(3-2*q)
def bez(p0,p1,p2,p3,t):
 q=1-t;return p0*(q*q*q)+p1*(3*q*q*t)+p2*(3*q*t*t)+p3*t**3
def inter(t,keys):
 # Nonuniform Hermite path. Duplicate knots where the camera comes to rest.
 if t<=keys[0][0]:return np.array(keys[0][1:],float)
 if t>=keys[-1][0]:return np.array(keys[-1][1:],float)
 i=next(i for i in range(len(keys)-1) if keys[i][0]<=t<keys[i+1][0])
 a,b,c,d=[np.array(keys[max(0,min(len(keys)-1,h))],float) for h in (i-1,i,i+1,i+2)]
 length=c[0]-b[0]
 return bez(b[1:],b[1:]+(c-a)[1:]*length/(3*(c[0]-a[0])),c[1:]-(d-b)[1:]*length/(3*(d[0]-b[0])),c[1:],(t-b[0])/length)
def col(h):
 if not isinstance(h,str):return tuple(h) if len(h)==4 else (*h,1)
 return tuple(((int(h[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4))+(1,)
def colors(h):return col(h)[:3]
def reset(name,seconds,lens=45,expo=0):
 global S
 bpy.ops.wm.read_factory_settings(use_empty=True)
 S=bpy.context.scene;S.name=name;S.frame_start=1;S.frame_end=round(seconds*FPS)
 S.render.engine='CYCLES';S.cycles.device='GPU'
 S.render.fps=24;S.render.fps_base=1
 S.render.resolution_percentage=100;S.render.resolution_x=3840;S.render.resolution_y=1608
 S.render.use_persistent_data=True;S.cycles.use_auto_tile=True;S.cycles.tile_size=864
 S.cycles.samples=32;S.cycles.preview_samples=12;S.cycles.use_denoising=True;S.cycles.use_adaptive_sampling=True
 S.cycles.adaptive_threshold=.055;S.cycles.adaptive_min_samples=3
 S.cycles.max_bounces=5;S.cycles.diffuse_bounces=2;S.cycles.glossy_bounces=3;S.cycles.transmission_bounces=4
 S.cycles.transparent_max_bounces=6;S.cycles.volume_bounces=0
 S.cycles.caustics_reflective=False;S.cycles.caustics_refractive=False
 S.cycles.sample_clamp_indirect=2.2;S.cycles.blur_glossy=1.
 S.render.use_motion_blur=True;S.render.motion_blur_shutter=.46
 S.render.film_transparent=False;S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGB';S.render.image_settings.color_depth='16'
 S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast';S.view_settings.exposure=expo
 S.render.filepath='//../逐帧/'+name+'/'
 S.render.use_file_extension=True
 S['项目']='门外来客  /  The Visitor';S['片门']='3840 × 1608 • 24 fps • 35 mm • 正片居中封装 UHD'
 S.unit_settings.system='METRIC'
 D.worlds.new('天幕');S.world=D.worlds['天幕'];S.world.use_nodes=True
 S.world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.06
 cd=D.cameras.new('负片 · 35mm');cd.sensor_width=36.;cd.clip_start=.008;cd.clip_end=2600
 cam=obj('A 机 · 跟焦',cd,group='00 摄影机');S.camera=cam
 cd.lens=lens;cd.dof.use_dof=True;cd.dof.aperture_blades=9;cd.dof.aperture_ratio=1.25;cd.dof.aperture_fstop=3.5
 return S
def layer(name):
 co=D.collections.get(name)
 if co is None:
  co=D.collections.new(name);S.collection.children.link(co)
 return co
def obj(name,me=None,p=(0,0,0),r=(0,0,0),parent=None,group='02 置景'):
 o=D.objects.new(name,me);layer(group).objects.link(o)
 if parent is not None:o.parent=parent
 o.location=p
 if isinstance(r,Quaternion):o.rotation_mode='QUATERNION';o.rotation_quaternion=r
 else:o.rotation_euler=r
 if me is None:o.empty_display_size=.12;o.empty_display_type='PLAIN_AXES'
 return o
def adopt(o,parent):
 m=o.matrix_world.copy();o.parent=parent;o.matrix_world=m;return o
def mesh(name,vs,fs,m=None,p=(0,0,0),r=(0,0,0),parent=None,group='02 置景',smooth=False):
 me=D.meshes.new(name)
 me.from_pydata(vs,[],fs);me.update()
 if m:me.materials.append(m)
 if smooth:me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),bool))
 return obj(name,me,p,r,parent,group)
def dup(old,p,r=(0,0,0),sc=1,parent=None,group=None,name=None):
 o=obj(name or old.name.split('.')[0],old.data,p,r,parent,group or old.users_collection[0].name)
 o.scale=(sc,)*3 if isinstance(sc,(float,int)) else sc
 for a in old.modifiers:
  if a.type=='BEVEL':bevel(o,a.width,a.segments)
 return o
def loadset(filename,selected=None,group='01 原件'):
 with D.libraries.load(str(SRC/filename),link=False)as (data,output):
  output.objects=[n for n in data.objects if selected is None or n in selected]
 ret={}
 for o in output.objects:
  if not o:continue
  if not o.users_collection or not any(o in list(c.objects)for c in S.collection.children):layer(group).objects.link(o)
  if o.animation_data:o.animation_data_clear()
  ret[o.name]=o
 bpy.context.view_layer.update()
 return ret
def bevel(o,b,n=3):
 if not b:return o
 m=o.modifiers.new('边缘高光','BEVEL');m.width=b;m.segments=n;m.harden_normals=True;m.limit_method='ANGLE';m.angle_limit=.5
 return o
def box(name,p,size,m,b=0,r=(0,0,0),parent=None,group='02 置景'):
 vs=[(.5*a*size[0],.5*b1*size[1],.5*c*size[2]) for c in [-1,1] for a,b1 in [(-1,-1),(1,-1),(1,1),(-1,1)]]
 fs=[(3,2,1,0),(4,5,6,7)]+[(j,(j+1)%4,(j+1)%4+4,j+4)for j in range(4)]
 return bevel(mesh(name,vs,fs,m,p,r,parent,group),b)
def turn(name,p,profile,m,n=64,r=(0,0,0),parent=None,group='02 置景',caps=True):
 vs=[(max(1.e-6,a)*cos(tau*i/n),max(1.e-6,a)*sin(tau*i/n),z)for a,z in profile for i in range(n)]
 fs=[(j*n+i,j*n+(i+1)%n,j*n+(i+1)%n+n,j*n+i+n)for j in range(len(profile)-1)for i in range(n)]
 if caps:fs.extend((tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))))
 o=mesh(name,vs,fs,m,p,r,parent,group,True)
 if caps:o.data.polygons[-1].use_smooth=False;o.data.polygons[-2].use_smooth=False
 return o
def rod(name,a,b,rad,m,n=24,edge=0,parent=None,group='02 置景'):
 a,b=V(a),V(b);v=b-a;h=v.length*.5
 o=turn(name,(a+b)*.5,[(rad,-h),(rad,h)],m,n,v.to_track_quat('Z','Y'),parent,group)
 return bevel(o,edge,2)
def ring(name,p,major,minor,m,r=(0,0,0),parent=None,group='02 置景',n=72,k=10):
 return turn(name,p,[(major+minor*cos(tau*j/k),minor*sin(tau*j/k)) for j in range(k+1)],m,n,r,parent,group,False)
def orb(name,p,sc,m,parent=None,group='02 置景',n=18,r=(0,0,0)):
 if isinstance(sc,(int,float)):sc=(sc,)*3
 o=turn(name,p,[(cos(a),sin(a))for a in np.linspace(-pi/2,pi/2,n//2+2)],m,n,r,parent,group,False);o.scale=sc;return o
def pipe(name,pts,width,m,parent=None,group='02 置景',loop=False,smooth=True,detail=2):
 cr=D.curves.new(name,'CURVE');cr.dimensions='3D';cr.bevel_depth=width;cr.bevel_resolution=detail;cr.resolution_u=4;cr.use_fill_caps=True
 s=cr.splines.new('BEZIER' if smooth else 'POLY')
 if smooth:
  s.bezier_points.add(len(pts)-1)
  for pt,v in zip(s.bezier_points,pts):
   pt.co=v[:3];pt.handle_left_type='AUTO';pt.handle_right_type='AUTO'
   if len(v)>3:pt.radius=v[3]
 else:
  s.points.add(len(pts)-1)
  for pt,v in zip(s.points,pts):
   pt.co=(*v[:3],1)
   if len(v)>3:pt.radius=v[3]
 s.use_cyclic_u=loop
 cr.materials.append(m)
 return obj(name,cr,parent=parent,group=group)
def node(nt,kind,x=0,y=0):
 n=nt.nodes.new('ShaderNode'+kind);n.location=(x,y);return n
def connect(nt,a,b,out=0,into=0):
 nt.links.new(a.outputs[out],b.inputs[into])
def mat(name,color,metal=0,rough=.48,coat=0,trans=0,em=0):
 if name in D.materials:return D.materials[name]
 m=D.materials.new(name);m.diffuse_color=col(color);m.use_nodes=True
 bs=m.node_tree.nodes.get('Principled BSDF')
 for k,v in [('Base Color',col(color)),('Metallic',metal),('Roughness',rough),('Coat Weight',coat),('Coat Roughness',.24),('Transmission Weight',trans),('Emission Color',col(color)),('Emission Strength',em)]:
  bs.inputs[k].default_value=v
 return m
def glow(name,color,strength):
 m=mat(name,color);nt=m.node_tree;nt.nodes.clear()
 a=node(nt,'Emission',-240);a.inputs[0].default_value=col(color);a.inputs[1].default_value=strength
 connect(nt,a,node(nt,'OutputMaterial'))
 return m
def tex(path,linear=False):
 im=D.images.load(str(path),check_existing=True)
 if linear:im.colorspace_settings.name='Non-Color'
 return im
def img(nt,im,x,y,coord=None,projection='FLAT'):
 a=node(nt,'TexImage',x,y);a.image=im;a.projection=projection
 if projection=='BOX':a.projection_blend=.19
 if coord:connect(nt,coord,a)
 return a
def coord(nt,scale,ref=None,x=-1510,y=0):
 q=node(nt,'TexCoord',x,y);q.object=ref
 a=node(nt,'VectorMath',x+180,y);a.operation='MULTIPLY';a.inputs[1].default_value=(scale,)*3 if isinstance(scale,(float,int)) else scale
 connect(nt,q,a,'Object');return a
def ramp(nt,q,stops,x=-400,y=0,out=0):
 a=node(nt,'ValToRGB',x,y);cr=a.color_ramp;cr.elements.remove(cr.elements[1])
 for i,(pos,c) in enumerate(stops):
  e=cr.elements.new(pos) if i else cr.elements[0];e.position=pos;e.color=col(c)
 connect(nt,q,a,out);return a
def noise(nt,xyz,scale,detail=3,x=-700,y=-150,dist=.12):
 q=node(nt,'TexNoise',x,y);q.inputs['Scale'].default_value=scale;q.inputs['Detail'].default_value=detail;q.inputs['Roughness'].default_value=.62
 q.inputs['Distortion'].default_value=dist;connect(nt,xyz,q)
 return q
def blend(nt,q,t,amount,mode='MULTIPLY',x=-270,y=0):
 a=node(nt,'MixRGB',x,y);a.blend_type=mode
 for i,v in enumerate([amount,q,t]):
  if hasattr(v,'outputs'):connect(nt,v,a,0,i)
  else:a.inputs[i].default_value=v if i==0 else col(v)
 return a
def finish(m,pattern,scale=1.,tint=.6,depth=.0015,strength=.33,variation=.20,ref=None):
 nt=m.node_tree;bs=nt.nodes.get('Principled BSDF');tone=tuple(bs.inputs['Base Color'].default_value);rough=bs.inputs['Roughness'].default_value
 uv=coord(nt,scale,ref)
 path=ASSETS/pattern
 if (path/'Diffuse.jpg').exists():
  pic=img(nt,tex(path/'Diffuse.jpg'),-1080,320,uv,'BOX')
  pat=img(nt,tex(path/'Rough.jpg',True),-1080,-30,uv,'BOX') if (path/'Rough.jpg').exists() else pic
  pre=blend(nt,pic,(2.3,2.3,2.3),1.,x=-800,y=370)
  c=blend(nt,tone,pre,tint,x=-465,y=375)
 else:
  pat=noise(nt,uv,19.,5,-1020,140)
  c=ramp(nt,pat,[(.24,tuple(.42*i for i in tone[:3])),(.75,tuple(1.35*i for i in tone[:3]))],-725,270)
 connect(nt,c,bs,0,'Base Color')
 a=node(nt,'MapRange',-446,-58);a.inputs['From Min'].default_value=.15;a.inputs['From Max'].default_value=.9
 a.inputs['To Min'].default_value=max(.035,rough-variation);a.inputs['To Max'].default_value=min(.98,rough+variation)
 connect(nt,pat,a);connect(nt,a,bs,0,'Roughness')
 if strength>0:
  bn=node(nt,'Bump',-250,-330);bn.inputs['Distance'].default_value=depth;bn.inputs['Strength'].default_value=strength
  connect(nt,pat,bn,0,'Height');connect(nt,bn,bs,0,'Normal')
 return m
def aged(name,color,metal,rough,pattern,scale=1,tint=.6,depth=.0014,strength=.3,variation=.2,coat=0):
 if name in D.materials:return D.materials[name]
 return finish(mat(name,color,metal,rough,coat),pattern,scale,tint,depth,strength,variation)
def light(name,p,aim,power,color,size=1,typ='AREA',height=None,parent=None):
 l=D.lights.new(name,typ);l.color=colors(color);l.energy=power
 if typ=='AREA':
  l.shape='DISK' if height is None else 'RECTANGLE';l.size=size
  if height is not None:l.size_y=height
 elif typ=='SUN':l.angle=size
 else:l.shadow_soft_size=size
 o=obj(name,l,p,parent=parent,group='00 现场光')
 if aim is not None:o.rotation_euler=(V(aim)-V(p)).to_track_quat('-Z','Y').to_euler()
 return o
def world(filename,strength=.5,angle=0):
 nt=S.world.node_tree;bg=nt.nodes.get('Background')
 coord=node(nt,'TexCoord',-970);mp=node(nt,'Mapping',-725);mp.inputs[2].default_value[2]=angle
 connect(nt,coord,mp,'Generated');im=node(nt,'TexEnvironment',-410);im.image=tex(filename);connect(nt,mp,im);connect(nt,im,bg);bg.inputs['Strength'].default_value=strength
 return bg
def pose(o,frame,p=None,r=None,s=None):
 if p is not None:o.location=p;o.keyframe_insert('location',frame=frame)
 if r is not None:
  if isinstance(r,Quaternion):o.rotation_mode='QUATERNION';o.rotation_quaternion=r;o.keyframe_insert('rotation_quaternion',frame=frame)
  else:o.rotation_euler=r;o.keyframe_insert('rotation_euler',frame=frame)
 if s is not None:o.scale=s if hasattr(s,'__len__') else (s,)*3;o.keyframe_insert('scale',frame=frame)
def cam(f,p,aim,lens,focus=None,aperture=3.5,roll=0,shake=1.):
 c=S.camera;cd=c.data;t=(f-1)/24
 u=V(p);a=V(aim)
 # Low frequency breathing and minute rotational correction of a loaded head.
 u+=shake*V((.002*sin(t*3.1)+.00045*cos(10*t),.0026*cos(2.5*t),.0012*sin(3.6*t)+.00023*sin(14.7*t)))
 q=(a-u).to_track_quat('-Z','Y')@Euler((.00068*shake*sin(4.2*t),.00055*shake*sin(5.08*t),rad(roll)+.0011*shake*cos(3.7*t))).to_quaternion()
 if c.rotation_mode=='QUATERNION' and c.rotation_quaternion.dot(q)<0:q.negate()
 pose(c,f,u,q)
 fd=(a-u).length if focus is None else (focus if isinstance(focus,(float,int,np.floating)) else (V(focus)-u).dot((a-u).normalized()))
 cd.lens=lens*(1+.006*min(2.,1/max(.12,fd)));cd.keyframe_insert('lens',frame=f)
 cd.dof.focus_distance=fd;cd.dof.keyframe_insert('focus_distance',frame=f)
 cd.dof.aperture_fstop=aperture;cd.dof.keyframe_insert('aperture_fstop',frame=f)
def save(name=None,frame=1):
 S.frame_set(frame);bpy.context.view_layer.update()
 for screen in D.screens:
  for area in screen.areas:
   if area.type=='VIEW_3D':
    a=area.spaces.active;a.region_3d.view_perspective='CAMERA';a.overlay.show_overlays=False;a.clip_end=2600
 for im in D.images:
  if im.users and im.source=='FILE' and not im.packed_file:
   if not Path(bpy.path.abspath(im.filepath)).exists():print('MISSING',im.filepath);continue
   im.pack()
   im.filepath='//贴图/'+im.name
 bpy.ops.outliner.orphans_purge(do_recursive=True)
 bpy.context.preferences.filepaths.save_version=0
 bpy.ops.wm.save_as_mainfile(filepath=str(SET/((name or S.name)+'.blend')),compress=True,relative_remap=False)
 print('STAGE',S.name,len(S.objects),S.frame_end,flush=True)

def cut(label,start,first=False):
 """Each cut owns an independent lens. No shutter transform crosses an edit."""
 if first:c=S.camera
 else:
  data=D.cameras.new(label);data.sensor_width=36.;data.clip_start=.006;data.clip_end=2600.
  data.dof.use_dof=True;data.dof.aperture_blades=9;data.dof.aperture_ratio=1.25
  c=obj(label,data,group='00 摄影机')
 c.name=label;mk=S.timeline_markers.new(label,frame=start);mk.camera=c;S.camera=c
 return c
def follow(keys,f,base=V((0,0,0)),shake=1.,t0=0.):
 t=(f-1)/24+t0
 a=inter(t,keys)
 cam(f,base+V(a[:3]),base+V(a[3:6]),a[6],a[7] if a[7]>0 else None,a[8],a[9],shake)

