"""Playback of time-resolved OpenVDB, in metres. One world-space soot
domain for all four moving chimneys, and one impact domain per touchdown.
"""
from studio import *
def sequence(key,first=1,name='',offset=0):
 file=f'//流体/{key}/{key}_0001.vdb'
 vol=D.volumes.new(name or key)
 vol.filepath=file;vol.is_sequence=True;vol.sequence_mode='CLIP'
 vol.frame_start=first;vol.frame_offset=offset
 vol.frame_duration={'soot':720,'ash':48,'fire':324,'steam':36}[key]-offset
 vol.display.density=2.4;vol.render.space='OBJECT'
 return vol
def vapour(name,soot=True):
 m=D.materials.new(name);m.use_nodes=True
 nt=m.node_tree;nt.nodes.clear()
 a=node(nt,'VolumeInfo',-1244,134)
 # Eliminate a visible cutoff where a plume has passed out of the domain.
 tc=node(nt,'TexCoord',-1521,-480)
 wind=node(nt,'VectorMath',-1177,-429);wind.operation='ADD';connect(nt,tc,wind,'Object')
 for fr,v in [(1,(0.,0.,0.)),(S.frame_end,(S.frame_end/FPS*2.86,.26,-S.frame_end/FPS*.66))]:
  wind.inputs[1].default_value=v;wind.inputs[1].keyframe_insert('default_value',frame=fr)
 turbulent=noise(nt,wind,2.58 if soot else 6.42,3,-988,-415,.37)
 cuts=ramp(nt,turbulent,[(.24,(.11,)*3),(.52,(.88,)*3),(.825,(1.65,)*3)],-739,-381)
 mul=node(nt,'Math',-512,0);mul.operation='MULTIPLY';connect(nt,a,mul,'Density');connect(nt,cuts,mul,0,1)
 if soot:
  x=node(nt,'SeparateXYZ',-971,-881);connect(nt,tc,x,'Object')
  fade=node(nt,'MapRange',-561,-746);connect(nt,x,fade,'X');fade.inputs['From Min'].default_value=.22;fade.inputs['From Max'].default_value=8.05
  end=node(nt,'Math',-208,0);end.operation='MULTIPLY';connect(nt,mul,end);connect(nt,fade,end,0,1)
 else:end=mul
 density=node(nt,'Math',-73,134);density.operation='MULTIPLY';connect(nt,end,density);density.inputs[1].default_value=3.38 if soot else 4.82
 scatter=node(nt,'VolumeScatter',138,20);absorb=node(nt,'VolumeAbsorption',145,263)
 scatter.inputs['Color'].default_value=(.46,.459,.465,1) if soot else (.66,.545,.411,1)
 scatter.inputs['Anisotropy'].default_value=.22 if soot else .39
 absorb.inputs['Color'].default_value=(.045,.042,.037,1) if soot else (.69,.625,.565,1)
 connect(nt,density,scatter,0,'Density');connect(nt,density,absorb,0,'Density')
 both=node(nt,'AddShader',460,143);connect(nt,scatter,both);connect(nt,absorb,both,0,1);connect(nt,both,node(nt,'OutputMaterial',714,95),0,'Volume')
 return m
def atmosphere(t0,contacts):
 from chassis import track
 S.cycles.volume_step_rate=3.49;S.cycles.volume_max_steps=86
 v=sequence('soot',1,'四烟道 · 合流',round(t0*FPS));v.materials.append(vapour('焦炭与蒸汽'))
 g='05 四路烟柱与落足'
 ob=obj('煤烟 · 随风场',v,group=g)
 for fr in range(-11,S.frame_end+19,12):
  pose(ob,fr,p=track((fr-1)/FPS+t0)+V((-24,-6.70,14.70)))
 ob.display_type='WIRE'
 ash=vapour('扬土 · 散射',False)
 dirt=[mat('焦土 '+tone,tone,0,.78)for tone in ['55412d','433d32','675545']]
 rs=random.Random(60114)
 for t,i,p in contacts:
  if t+1.96<0 or t>=(S.frame_end/24):continue
  start=round(t*24)+1
  v=sequence('ash',start,'石灰与土 · '+str(i));v.materials.append(ash)
  dust=obj('冲击尘 · %04d'%start,v,V(p)+V((-2.60,-2.44,-.11)),group=g)
  dust.visible_shadow=False;dust.display_type='WIRE'
  for ff,b in [(start-2,True),(start,False),(start+47,False),(start+48,True)]:
   dust.hide_render=b;dust.keyframe_insert('hide_render',frame=ff)
  for j in range(27):
   a=rs.uniform(0,tau);v=V((cos(a),sin(a),0));pos=V(p)+v*rs.uniform(.76,1.19)
   rock=orb('足下 · 碎石',pos,.036,rs.choice(dirt),group=g,n=6)
   velocity=v*rs.uniform(1.24,2.74)+Z*rs.uniform(.86,2.53)
   size=rs.uniform(.008,.034)
   for k in range(0,25,2):
    age=k/24.
    q=pos+velocity*age-Z*(4.905*age*age)
    pose(rock,start+k,p=q,r=(11.2*age,7.14*age,a),s=(size,size*.718,size*.57) if k>0 and q.z>pos.z-.06 else (0,0,0))
def blaze(at=(.73,5.07,.37),start=1):
 v=sequence('fire',start,'松柴 · 炉心')
 center=V(at)
 fire=obj('炉心 · 热对流',v,center+V((-.63,-.33,-.07)),group='09 炉膛 · 等温面');fire.visible_shadow=False
 fire.visible_diffuse=False;fire.visible_glossy=True
 m=D.materials.new('热气 · 自发光');m.use_nodes=True;v.materials.append(m)
 nt=m.node_tree;nt.nodes.clear()
 info=node(nt,'VolumeInfo',-987,180);hot=node(nt,'VolumePrincipled',274,90)
 hot.inputs['Density'].default_value=.18
 power=node(nt,'MapRange',-714,257);power.inputs[1].default_value=.22;power.inputs[2].default_value=.87
 connect(nt,info,power,'Density')
 color=ramp(nt,power,[(0.,'711504'),(.16,'e9480a'),(.50,'ff7411'),(.85,'ff9e2d'),(1.,'ffce69')],-398,90)
 connect(nt,color,hot,0,'Emission Color')
 t=node(nt,'Math',-462,371);t.operation='POWER';t.inputs[1].default_value=1.77;connect(nt,power,t)
 intensity=node(nt,'Math',-190,418);intensity.operation='MULTIPLY';intensity.inputs[1].default_value=139.;connect(nt,t,intensity)
 connect(nt,intensity,hot,0,'Emission Strength');connect(nt,hot,node(nt,'OutputMaterial',553,90),0,'Volume')
 for j in range(2):
  lamp=light('炉芯 · 漫反射',center+V((-.226+.38*j,-.23,.26+.12*j)),None,38.,['ff8b39','ffac52'][j],.233,'POINT')
  for fr in range(1,S.frame_end+3,2):
   sec=fr/24.;w=1.+.158*sin(12.31*sec+2*j)+.085*sin(7.16*sec)+.10*sin(sec*16.74-j)+.057*sin(sec*24.1)
   lamp.data.energy=w*(34.+9*j);lamp.data.keyframe_insert('energy',frame=fr)
 return fire


def whistle(hub,t0=0.):
 from transmission import alloys
 from chassis import MECH
 gold,brass,dark,chrome,rust=alloys()
 socket=V((2.91,-5.17,-4.11))
 pipe('泄压弯管',[(2.85,-5.04,-4.39),(2.92,-5.10,-4.26),(2.964,-5.135,-4.167),tuple(socket)],.055,gold,hub,MECH)
 direction=V((-.36,-.62,.76)).normalized()
 rod('排汽唇',socket-direction*.047,socket,.089,brass,20,.005,hub,MECH)
 end=socket+direction*.066
 rod('节流口',socket,end,.046,dark,18,.005,hub,MECH)
 rot=(-X).rotation_difference(direction)
 m=D.materials.new('水汽 · 冷凝');m.use_nodes=True;nt=m.node_tree;nt.nodes.clear()
 density=node(nt,'VolumeInfo',-720,53);mult=node(nt,'Math',-427,87);mult.operation='MULTIPLY';mult.inputs[1].default_value=10.
 connect(nt,density,mult,'Density')
 vol=node(nt,'VolumeScatter',-170,62)
 vol.inputs['Color'].default_value=(.87,.86,.822,1)
 vol.inputs['Anisotropy'].default_value=.285;connect(nt,mult,vol,0,'Density')
 connect(nt,vol,node(nt,'OutputMaterial',98,180),0,'Volume')
 for start in [3.47,8.99,14.51,17.27,20.03,25.55]:
  frame=1+round((start-t0)*24)
  if frame+36<0 or frame>S.frame_end:continue
  seq=sequence('steam',frame,'排汽');seq.materials.append(m)
  o=obj('排汽 · '+str(frame),seq,end+rot@V((-3.648,-.744,-.779)),rot,hub,'05 四路烟柱与落足')
  o.visible_shadow=False;o.display_type='WIRE'
  for t,b in [(frame-1,True),(frame,False),(frame+35,False),(frame+36,True)]:o.hide_render=b;o.keyframe_insert('hide_render',frame=t)

