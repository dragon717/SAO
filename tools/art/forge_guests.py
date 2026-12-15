"""Adapt the supplied garden VR footage to articulated metre-scale meshes.
Blender -b --factory-startup --python tools/art/forge_guests.py
Coordinates below use Godot axes (+Y up, +Z forward). Each painted part is a
single vertex-coloured primitive. No frame, logo, original mesh or audio embedded.
"""
from pathlib import Path
from random import Random
from math import cos, sin, pi, sqrt, radians
from mathutils import Vector as V, Euler
import bpy
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from figure.studio import save_studio
from figure.surface import sections,gauss,smooth,spline,unit

DEST = Path(__file__).resolve().parents[2] / "art/characters"
INK, WHITE = "211d2a", "fffaf0"
def xyz(p):
    return (p[0],-p[2],p[1])

def group(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    root=bpy.data.objects.new(name,None)
    bpy.context.collection.objects.link(root)
    return root

def save(name):
    args=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    only=args[args.index("--only")+1] if "--only" in args else None
    if only and name!=only:return
    if "--sources" not in args:
        bpy.ops.export_scene.gltf(filepath=str(DEST/(name+'.glb')),export_format='GLB',
        export_vertex_color='ACTIVE',export_all_vertex_colors=False,export_active_vertex_color_when_no_material=True,
        export_materials='NONE',export_animations=False,export_yup=True,export_cameras=False,export_lights=False)
    # Preserve the animation pivots and paint layers for modelling. The
    # studio never goes into the GLB and author files stay out of exports.
    bpy.context.view_layer.update()
    bounds=[]
    for obj in bpy.context.scene.objects:
        if obj.type=='EMPTY':obj.empty_display_size=.021
        if obj.type!='MESH':continue
        bounds.extend([obj.matrix_world@V(v) for v in obj.bound_box])
        mat=bpy.data.materials.new(obj.name+" · 设色")
        if not mat.node_tree:mat.use_nodes=True
        color=mat.node_tree.nodes.new("ShaderNodeVertexColor")
        color.layer_name='Paint'
        shader=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        mat.node_tree.links.new(color.outputs['Color'],shader.inputs['Base Color'])
        shader.inputs['Roughness'].default_value=.78
        if obj.name in ('Flame','Cinders'):
            mat.node_tree.links.new(color.outputs['Color'],shader.inputs['Emission Color'])
            shader.inputs['Emission Strength'].default_value=.62
        obj.data.materials.append(mat)
    for area in bpy.context.screen.areas if bpy.context.screen else []:
        if area.type=='VIEW_3D':area.spaces.active.shading.color_type="VERTEX"
    lo=V([min(v[i] for v in bounds) for i in range(3)])
    hi=V([max(v[i] for v in bounds) for i in range(3)])
    label=dict(forest_guest="龙猫",turnip_guest="稻草人",masked_guest="无脸男",broom_guest="琪琪",
               grove_guest="树精",dust_guest="煤球",ember_guest="卡西法")[name]
    save_studio(DEST.parents[1]/'制作/角色/来客'/(label+'.blend'),hi.z-lo.z,(hi+lo)*.5,extent=max(hi-lo)*1.34)

class Paint:
    def __init__(self):
        self.v,self.colors,self.faces=[],[],[]
    def add(self,pos,color):
        self.v.append(V(pos))
        self.colors.append(color)
    def connect(self,first,n,levels,caps=True):
        for j in range(levels-1):
            for k in range(n):
                a=first+j*n+k
                b=first+j*n+(k+1)%n
                self.faces.append((a,b,b+n,a+n))
        if caps:
            self.faces.append(tuple(first+i for i in reversed(range(n))))
            self.faces.append(tuple(first+(levels-1)*n+i for i in range(n)))
    def rings(self,rows,c,n=28,ruffle=0):
        start=len(self.v)
        for x,y,z,w,d in rows:
            for k in range(n):
                a=2*pi*k/n
                m=1+ruffle*(sin(7*a)+.48*sin(13*a))
                self.add((x+w*sin(a)*m,y,z+d*cos(a)*m),c)
        self.connect(start,n,len(rows))
    def oval(self,p,r,c,rot=(0,0,0),n=20,rows=12):
        off=len(self.v)
        m=Euler(tuple(radians(t) for t in rot)).to_matrix()
        for j in range(rows+1):
            a=(j/rows-.5)*3.13
            for i in range(n):
                b=2*pi*i/n
                self.add(V(p)+m@V((r[0]*cos(a)*sin(b),r[1]*sin(a),r[2]*cos(a)*cos(b))),c)
        self.connect(off,n,rows+1)
    def stroke(self,path,radius,c,n=9):
        path=[V(p) for p in path]
        off=len(self.v)
        axis=(path[1]-path[0]).normalized()
        cross=axis.orthogonal().normalized()
        for j,p in enumerate(path):
            axis=(path[min(len(path)-1,j+1)]-path[max(0,j-1)]).normalized()
            cross=(cross-axis*cross.dot(axis)).normalized()
            front=cross.cross(axis)
            r=radius[j] if isinstance(radius,list) else radius
            for i in range(n):
                a=2*pi*i/n
                self.add(p+(cross*sin(a)+front*cos(a))*r,c)
        self.connect(off,n,len(path))
    def part(self,name,parent,pivot=(0,0,0)):
        data=bpy.data.meshes.new(name)
        data.from_pydata([xyz(v-V(pivot)) for v in self.v],[],self.faces)
        data.update()
        for f in data.polygons: f.use_smooth=len(f.vertices)<=4
        color=data.color_attributes.new(name='Paint',type='BYTE_COLOR',domain='POINT')
        for i,c in enumerate(self.colors):
            color.data[i].color_srgb=(*[x/255 for x in bytes.fromhex(c)],1)
        data.color_attributes.active_color=color
        obj=bpy.data.objects.new(name,data)
        bpy.context.collection.objects.link(obj)
        obj.parent=parent
        obj.location=V(xyz(pivot))-V(parent.get('origin',(0,0,0)))
        obj['origin']=xyz(pivot)
        self.__init__()
        return obj

def arch(m,x,y,z,w,h,edge,c):
    m.stroke([(x+w*u,y+h*(1-u*u),z) for u in [i/8 for i in range(-8,9)]],edge,c)

def forest():
    # 01:14 three-quarter silhouette, 01:22 contact, 01:26 and 01:31 expressions.
    root=group("Forest")
    m=Paint()
    gray,cream,mark="89817a","fff2cb","716962"
    rows=[(.045,.18,.22),(.11,.47,.4),(.24,.626,.535),(.43,.729,.633),
          (.72,.791,.723),(.93,.796,.717),(1.19,.754,.654),(1.39,.683,.587),
          (1.60,.575,.503),(1.79,.52,.478),(1.97,.475,.426),
          (2.11,.41,.35),(2.21,.32,.258),(2.276,.187,.165),(2.30,.07,.06)]
    def cross(y):
        for (ya,a,b),(yb,d,e) in zip(rows,rows[1:]):
            if ya<=y<=yb:
                u=(y-ya)/(yb-ya)
                return (a+(d-a)*u,b+(e-b)*u)
        return (.001,.001)
    def front(x,y):
        a,b=cross(y)
        return b*sqrt(max(.0,1-(x/a)**2))
    m.rings([(0,y,0,w,d) for y,w,d in rows],gray,56)
    for s in (-1,1):
        m.oval((s*.407,.171,.242),(.276,.193,.357),gray,(0,11*s,0),n=28)
        for i in range(3):
            m.oval((s*(.36+i*.085),.079,.577-i*.028),(.032,.027,.066),"d1bf99",(-8,s*11,0),12,6)
        m.oval((s*.723,.961,.014),(.146,.573,.21),"80766e",(-12,0,s*10),n=24)
        for i in range(3):
            m.oval((s*.799,.455,.047+i*.064),(.024,.076,.032),"dfd1b0",(-10,0,s*-6),12,7)
        m.rings([(s*.262,2.128,-.039,.064,.068),(s*.287,2.246,-.04,.054,.047),
                 (s*.307,2.326,-.045,.103,.073),(s*.32,2.43,-.043,.092,.065),
                 (s*.344,2.547,-.043,.058,.041),(s*.37,2.64,-.042,.012,.012)],gray,24)
        m.oval((s*.326,2.416,.012),(.058,.136,.018),"726966",(0,0,-s*11))
        for k in (-1,0,1):
            m.stroke([(s*.432,1.873+k*.057,.199),(s*.584,1.878+k*.088,.235),
                      (s*.786,1.902+k*.133,.229),(s*.893,1.9+k*.15,.20)],[.013,.013,.01,.003],INK)
    m.oval((0,.344,-.7),(.342,.321,.581),gray,(15,0,0))
    # The pale bib hugs the actual body profile, including the chevrons.
    bands=[(.116,.12),(.167,.347),(.318,.534),(.52,.64),(.746,.675),(.945,.665),
           (1.164,.621),(1.354,.537),(1.493,.429),(1.583,.29),(1.62,.143),(1.625,.012)]
    # Include the body rings so oblique views cannot see a dark seam.
    for y,_,_ in rows:
        for (low,r0),(high,r1) in zip(bands,bands[1:]):
            if low<y<high:
                bands.append((y,r0+(r1-r0)*(y-low)/(high-low)))
                bands.sort()
                break
    off=len(m.v)
    n=49
    for y,w in bands:
        for j in range(n):
            u=j*2/(n-1)-1
            x=u*w
            m.add((x,y,front(x,y)+.011),cream)
    for i in range(len(bands)-1):
        for j in range(n-1):
            a=off+i*n+j
            m.faces.append((a,a+1,a+n+1,a+n))
    for count,y in ((3,1.375),(4,1.132)):
        for j in range(count):
            cx=(j-(count-1)*.5)*.29
            path=[]
            for k in range(-8,9):
                x=cx+k*.0113
                h=y-.13*cx*cx+.071*(1-(abs(k)/8)**1.45)
                path.append((x,h,front(x,h)+.021))
            m.stroke(path,[.009+.026*cos(i*pi/16) for i in range(-8,9)],mark,12)
    m.oval((0,1.974,.426),(.111,.045,.042),"392d31")
    m.oval((-.018,1.994,.457),(.044,.008,.008),"776967")
    body=m.part("Breath",root)
    for s in (-1,1):
        x,y=s*.286,1.965
        z=front(x,y)
        m.oval((x,y,z),(.102,.108,.032),WHITE,(0,33*s,0))
        m.oval((x-.002*s,y+.001,z+.032),(.043,.053,.019),"292536",(0,30*s,0))
        m.oval((x-.009*s,y+.022,z+.05),(.010,.012,.006),WHITE)
        m.part("BlinkR" if s==1 else "BlinkL",body,(x,y,z))
    # A closed smile and a curved tooth row are alternative poses.
    m.stroke([(x,1.762+.21*x*x,front(x,1.762+.21*x*x)+.008) for x in [i*.018 for i in range(-14,15)]],.0045,"453a40")
    m.part("Quiet",body)
    def lip(u,b):
        x=.362*u
        y=1.792+.084*u*u-b*.091*(1-u*u)
        return V((x,y,front(x,y)+.015))
    off=len(m.v)
    for j in range(3):
        for k in range(41): m.add(lip((k-20)/20,1-j*.5),"fff8de")
    for j in range(2):
        for k in range(40):
            a=off+41*j+k
            m.faces.append((a,a+1,a+42,a+41))
    for v in [0,.5,1]:
        m.stroke([lip(k/20,v)+V((0,0,.007)) for k in range(-20,21)],.005,INK)
    for j in range(-5,6):
        m.stroke([lip(j/6,t)+V((0,0,.007)) for t in (0,.5,1)],.0034,INK)
    m.part("Grin",body)
    save("forest_guest")

def mask():
    # 01:50–01:52. Long cloth, convex mask, forearm and a separate offering.
    root=group("Veil")
    m=Paint()
    m.rings([(0,y,z,w,d) for y,z,w,d in [
        (.008,-.06,.36,.36),(.04,-.06,.385,.378),(.48,-.04,.337,.32),(.98,-.02,.298,.286),
        (1.51,0,.274,.237),(1.76,0,.227,.191),(1.88,0,.183,.142),(1.96,0,.11,.10),(1.99,0,.02,.02)]],"24222e",48,.036)
    for s in (-1,1):
        for j in range(3):
            a=j*.35+.73
            m.stroke([(s*w*sin(a),y,z+w*.936*cos(a)) for y,w,z in [(.015,.385,-.049),(.42,.341,-.04),(.86,.316,-.02),(1.24,.272,0)]],
                [.018,.015,.011,.002],"302c3b" if j==1 else "201e29",8)
    m.part("Cloak",root)
    m.oval((0,1.638,.231),(.162,.291,.074),"f4edf0",n=32,rows=22)
    for s in (-1,1):
        x=.089*s
        for k in (-1,1):
            m.rings([(x,1.688+k*.058,.295,.019,.006),(x*.99,1.688+k*.085,.292,.021,.005),
                     (x*.96,1.688+k*(.13 if k==1 else .16),.281,.013,.006),
                     (x*.91,1.688+k*(.15 if k==1 else .186),.275,.002,.003)],"967c9f",12)
        m.oval((x,1.688,.293),(.033,.021,.009),"171428",(0,s*17,0))
        m.oval((x,1.645,.295),(.021,.004,.007),"605568")
    m.oval((0,1.452,.291),(.054,.013,.008),INK)
    m.oval((0,1.427,.284),(.033,.004,.006),"7a7181")
    porcelain=m.part("Mask",root,(0,1.655,.20))
    porcelain.location.y-=.027
    m.stroke([(-.183,1.10,.15),(-.225,.994,.301),(-.231,.97,.40),(-.218,1.012,.514),
              (-.177,1.06,.584)],[.067,.062,.058,.053,.041],"393544",16)
    m.oval((-.149,1.076,.657),(.072,.031,.113),"393544",(-6,14,0))
    for j in range(4):
        m.oval((-.19+.032*j,1.1,.752),(.015,.015,.071-j*.004),"3c394b",(-12,7,0),10,6)
    arm=m.part("Offering",root,(-.18,1.1,.15))
    for x,y,z in [(-.164,1.145,.66),(-.114,1.143,.71),(-.125,1.20,.664)]:
        m.oval((x,y,z),(.042,.042,.04),"ffc744",(14,26,12),6,4)
    m.part("Gold",arm,(-.15,1.146,.668))
    save("masked_guest")

def scarecrow():
    # VR source 00:50–00:56. Ragged sleeves and tails end in individual folds.
    m=Paint()
    root=group("Turnip")
    coat,lapel,straw="373748","48485d","e4ad3b"
    m.stroke([(0,0,0),(.014,.82,0),(-.01,1.76,0)],[.028,.022,.029],"945c3a",14)
    m.part("Stick",root)
    m.rings([(0,.83,0,.117,.066),(0,1.,0,.154,.078),(0,1.31,0,.245,.107),(0,1.394,0,.235,.092),(0,1.423,0,.092,.064)],coat,32,.02)
    m.rings([(0,1.038,.077,.005,.008),(0,1.386,.081,.098,.044),(0,1.475,.05,.064,.044)],"c9d4ea")
    for s in (-1,1):
        m.stroke([(s*.153,1.311,0),(s*.315,1.311,0),(s*.52,1.317,0),(s*.761,1.31,.024)],
                 [.108,.1,.099,.125],coat,22)
        for j in range(6):
            a=2*pi*j/6
            m.stroke([(s*.686,1.308+.073*cos(a),.025+.073*sin(a)),
                      (s*(.751+.023*cos(j*4)),1.28+.078*cos(a),.025+.08*sin(a)),
                      (s*(.786+.024*cos(j*5)),1.24+.105*cos(a),.025+.101*sin(a))],
                     [.047,.039,.006],coat)
        m.stroke([(s*.73,1.36,.018),(s*.889,1.36,.018)],.023,"905735")
        for j in range(13):
            ang=(j-6)*.135
            m.stroke([(s*.836,1.36,.024),(s*.904,1.36+.036*sin(ang),.024),
                      (s*(.901+(.121+.038*cos(j*4))*cos(ang)),1.36+.167*sin(ang),.033*sin(j*1.9))],
                     [.009,.011,.004],straw if j%2==0 else "f1cd63",6)
        m.stroke([(s*.125,.947,.024),(s*.165,.717,0),(s*.233,.39,-.08),(s*.302,.228,-.11)],[.11,.129,.097,.021],coat,18)
        for j in range(4):
            m.stroke([(s*(.16+.042*j),.445,-.061),(s*(.19+.04*j),.247+.05*(j%2),-.10),
                      (s*(.194+.047*j),.125+.088*sin(j*2),-.12)],[.044,.035,.001],coat)
        m.stroke([(s*.085,1.427,.08),(s*.119,1.302,.089),(s*.081,1.214,.102),(.0,1.02,.083)],[.032,.049,.026,.01],lapel)
        m.oval((s*.052,1.373,.155),(.056,.06,.029),"86aee7",(0,0,-s*18))
        m.oval((s*.052,1.37,.177),(.026,.039,.009),"5976ac")
        m.stroke([(s*.013,1.367,.146),(s*.062,1.24,.145),(s*.094,1.193,.136)],[.021,.037,.026],"92c0f4")
        m.oval((s*.141,1.414,.044),(.072,.043,.019),lapel,(0,0,s*14))
    m.oval((0,1.365,.177),(.026,.036,.024),"6389c3")
    for y in [.946,1.036]: m.oval((0,y,.089),(.013,.019,.009),"cf8b3e")
    torso=m.part("Jacket",root,(0,.824,0))
    m.oval((0,1.702,0),(.178,.194,.162),"faf5e9",n=32,rows=20)
    for s in (-1,1):
        m.oval((s*.078,1.727,.149),(.009,.029,.007),INK)
        m.oval((s*.044,1.866,.095),(.027,.085,.018),"719552",(16,0,-s*44))
    m.stroke([(u*.105,1.595+.067*u*u,.137-.024*u*u) for u in [j/12 for j in range(-12,13)]],.0053,INK)
    head=m.part("TurnipHead",torso,(0,1.54,0))
    m.rings([(0,1.843,0,.262,.234),(0,1.857,0,.263,.237),(0,1.861,0,.241,.209)],"28243a",48)
    m.rings([(0,1.855,0,.167,.139),(0,2.041,0,.154,.14),(0,2.222,0,.171,.152),(0,2.238,0,.158,.149)],"343041",40)
    m.rings([(0,1.86,0,.169,.144),(0,1.927,0,.168,.146)],"8a3d48",40)
    m.part("Hat",head,(0,1.846,0))
    save("turnip_guest")

# The cloth and the shaft use one rest curve (z, y), in metres.
SHAFT=[(-.85,.79),(-.349,.719),(.445,.764),(1.023,.762)]
SHAFT_RADIUS=.019


def riding_skirt(m,root):
    """One saddle drape. Both returns follow the crown of the wooden shaft.

    The four paths run from the front to the back on one half of the body.
    The first and last columns meet the other half above the handle. From
    there the hem falls down on either side, instead of closing across it.
    """
    def rest(z):
        return next(y0+(z-z0)*(y1-y0)/(z1-z0) for (z0,y0),(z1,y1)
                    in zip(SHAFT,SHAFT[1:]) if z0<=z<=z1)
    def lip(z,x):
        return (x,rest(z)+sqrt(max(0.,.0245**2-x*x))+.002,z)
    hem=[lip(.222,0),lip(.221,.014),lip(.221,.022),
         (.043,.709,.23),(.064,.615,.244),(.091,.521,.265),
         (.122,.47,.266),(.164,.45,.251),(.212,.443,.22),
         (.251,.454,.166),(.27,.464,.069),(.269,.473,-.034),
         (.246,.481,-.104),(.22,.49,-.144),(.164,.518,-.173),
         (.112,.568,-.19),(.076,.634,-.199),(.046,.697,-.228),
         lip(-.263,.022),lip(-.27,.014),lip(-.272,0)]
    lap=[(.0,.815,.146),(.015,.813,.148),(.032,.808,.151),
         (.055,.79,.163),(.081,.769,.186),(.106,.741,.207),
         (.145,.713,.225),(.181,.69,.22),(.206,.679,.201),
         (.232,.66,.149),(.247,.646,.058),(.252,.663,-.05),
         (.241,.674,-.131),(.212,.681,-.188),(.173,.699,-.217),
         (.136,.715,-.233),(.096,.74,-.25),(.065,.763,-.241),
         (.034,.774,-.229),(.016,.78,-.227),(0,.783,-.226)]
    count=60
    levels=25
    points=[]
    flow=[]
    for j in range(levels+2):
        t=min(1.,j/(levels-1))
        row=[]
        for k in range(count*2):
            s=1 if k<=count else -1
            u=min(k,2*count-k)/count
            a=pi*u
            waist=(.148*sin(a),.963,-.009+.116*cos(a))
            hip=(.186*sin(a),.847,-.038+.151*cos(a))
            anchor=spline(lap,u)
            edge=spline(hem,u)
            x,y,z=sections([(0.,*waist),(.278,*hip),(.61,*anchor),(1.,*edge)],t)
            # Uneven radiating folds, deepest below the bag. Fade to zero
            # at the two contact arches and at the waist seam.
            free=smooth(.026,.132,x)*smooth(.0,.93,t)
            pleat=sin(12*a-.48*s+1.3*t)+.47*cos(21*a+s*.6-t)
            wave=free*(.013*pleat+.005*sin(7.*a-2*t))
            x+=wave*sin(a)
            y+=free*.008*sin(9.*a+s*.9)*t
            z+=wave*cos(a)
            # Return the last rows under the hem to give the edge thickness.
            if j>=levels:
                k0=points[levels-1]
                along=(V(k0[(k+1)%len(k0)])-V(k0[k-1])).normalized()
                up=(V(points[levels-2][k])-V(k0[k])).normalized()
                n=along.cross(up).normalized()
                fold=j-levels
                p=V(k0[k])-n*(.0014+.0016*fold)-up*(.0013-.0015*fold)
                x,y,z=s*p.x,p.y,p.z
            side=s*x
            row.append((side,y,z))
            # Two low-frequency bend modes with fixed roots. Near the
            # handle a flare can only lift or open the fold, never close it.
            gain=(t**2)*smooth(.028,.147,x)*(.65-.35*cos(a))
            gain*=1.-.81*smooth(.546,.824,y)
            flow.append((s,gain,pleat,cos(a)))
        points.append(row)
    for j,row in enumerate(reversed(points)):
        for p in row:m.add(p,"211e39" if j<=1 else "30314e")
    # The upper dress continues from the same waist loop. A closed torso
    # overlapping the skirt left a second, flickering seam above the bag.
    chest=[(.982,-.002,.148,.114),(1.01,.009,.15,.108),
           (1.12,.049,.165,.109),(1.219,.065,.153,.092),
           (1.254,.067,.084,.067)]
    for y,z,w,d in chest:
        for k in range(count*2):
            a=pi*k/count
            ripple=1.+.009*(sin(7*a)+.48*sin(13*a))
            m.add((w*sin(a)*ripple,y,z+d*cos(a)*ripple),"30314e")
    m.connect(0,count*2,len(points)+len(chest),False)
    m.faces.append(tuple(range(len(m.v)-count*2,len(m.v))))
    skirt=m.part("Skirt",root)
    uv=skirt.data.uv_layers.new(name="Drape")
    for poly in skirt.data.polygons:
        seam=poly.index%(2*count)==2*count-1
        for idx in poly.loop_indices:
            j,k=divmod(skirt.data.loops[idx].vertex_index,2*count)
            uv.data[idx].uv=(1. if seam and not k else k/(2*count),j/(levels+1+len(chest)))
    skirt.shape_key_add(name="Basis")
    for side,label in ((1,"LiftL"),(-1,"LiftR")):
        key=skirt.shape_key_add(name=label,from_mix=False)
        for i,vertex in enumerate(key.data):
            if i>=len(flow):break
            j,k=divmod(i,2*count)
            s,gain,ridge,front=flow[(levels+1-j)*2*count+k]
            if s!=side:continue
            d=(s*(.067+.007*ridge),.074+.007*ridge,-.042+.035*front)
            vertex.co+=V(xyz(d))*gain
    return skirt



def witch():
    # 02:00 red bow span ≈ 1.52 head widths, 02:06 profile, 02:08 grip.
    root=group("Broom")
    m=Paint()
    skin="f6c7ac"
    dress="30314e"
    hair="2e2330"
    bow="c62237"
    riding_skirt(m,root)
    m.stroke([(0,1.18,.065),(0,1.344,.089)],[.064,.056],skin,20)
    m.oval((0,1.247,.07),(.08,.019,.075),"4c405d")
    for s in [-1,1]:
        m.stroke([(s*.128,1.176,.078),(s*.151,1.12,.132),(s*.125,.991,.215)],
                 [.075,.086,.079],dress,20)
        m.stroke([(s*.122,1.044,.18),(s*.126,.97,.218),(s*.03,.788,.356)],
                 [.041,.042,.026],skin,16)
        m.oval((s*.027,.788+s*.009,.367),(.037,.045,.055),skin,(12,0,s*-24))
        for j in range(4):
            m.oval((s*.026,.765+j*.012,.387+j*.005),(.016,.009,.023),skin,(0,s*19,0),12,6)
        # Dark lining under each knee. The fabric remains opaque from
        # below, with a clear central channel throughout the full pose.
        m.stroke([(s*.111,.741,-.057),(s*.124,.617,.106),(s*.151,.553,.145),
                  (s*.152,.528,.07),(s*.15,.492,-.088)],
                 [.071,.065,.056,.062,.063],"221f3b",20)
        m.stroke([(s*.15,.47,-.103),(s*.162,.41,-.201),(s*.173,.34,-.342)],[.061,.054,.036],skin,16)
        m.oval((s*.17,.292,-.323),(.052,.05,.114),"b4423e",(18,0,0))
        m.oval((s*.17,.262,-.31),(.05,.027,.107),"4e3140",(18,0,0))
    m.stroke([(-.102,1.227,.11),(-.131,1.236,.032),(-.147,1.16,-.052),
              (-.214,.968,-.128),(-.257,.901,-.072)],.018,"9d5435",10)
    m.oval((-.26,.882,-.109),(.059,.138,.125),"af6031",(-14,0,-9))
    m.oval((-.298,.927,-.108),(.028,.074,.115),"cd7843")
    m.oval((-.325,.904,-.073),(.009,.012,.012),"ffc14f")
    m.stroke([(-.125,1.228,.14),(-.12,1.145,.151),(-.126,1.068,.143),
              (-.152,.964,.094),(-.262,.895,.004)],.012,"aa4e2b")
    m.oval((-.138,1.083,.146),(.014,.025,.009),"eaa24b")
    m.part("Dress",root)
    # Rounded cheeks, pointed chin, asymmetric swept fringe.
    m.rings([(0,1.308,.157,.019,.037),(0,1.326,.133,.064,.076),(0,1.372,.113,.117,.103),
             (0,1.427,.104,.146,.123),(0,1.498,.098,.152,.132),(0,1.555,.087,.146,.129),
             (0,1.604,.083,.119,.103),(0,1.647,.088,.047,.043)],skin,40)
    m.oval((0,1.409,.224),(.009,.012,.016),"efaf90",(-20,0,0))
    m.oval((0,1.377,.216),(.038,.019,.006),"a33143",(-16,0,0))
    m.oval((0,1.368,.222),(.022,.007,.004),"fe8173",(-16,0,0))
    m.oval((0,1.39,.221),(.031,.004,.004),WHITE)
    for s in (-1,1):
        m.oval((s*.134,1.423,.098),(.026,.048,.025),skin,(0,0,-s*22))
        m.oval((s*.143,1.425,.11),(.014,.031,.015),"e6a184",(0,0,-s*19))
        m.oval((s*.084,1.401,.207),(.022,.007,.004),"f5a494",(0,s*21,0))
        arch(m,.059*s,1.504,.224,.028,.014,.0038,hair)
    head=m.part("Face",root,(0,1.29,.078))
    for s in (-1,1):
        x=s*.059
        m.oval((x,1.455,.218),(.024,.042,.009),WHITE,(0,s*23,0))
        m.oval((x-.002*s,1.455,.226),(.018,.036,.008),"2f2431",(0,s*23,0))
        m.oval((x-.005*s,1.468,.234),(.005,.011,.004),WHITE)
        arch(m,x,1.473,.225,.022,.022,.0036,hair)
        m.part("BlinkL" if s<0 else "BlinkR",head,(x,1.45,.218))
    m.oval((0,1.502,.031),(.189,.18,.166),hair)
    m.oval((0,1.552,.083),(.178,.133,.152),hair)
    for s in (-1,1):
        for k in range(6):
            x=.073+k*.017
            m.stroke([(s*x*.82,1.566,.054),(s*x,1.484,.021),
                      (s*(x+.016),1.39,.032),(s*(x+.033+.014*cos(k*2)),1.328+.016*sin(k*3),.001)],
                     [.052,.053,.041,.002],hair,12)
        m.stroke([(s*.103,1.567,.185),(s*.14,1.474,.169),(s*.136,1.408,.148)],[.03,.023,.002],hair)
        for k in range(4):
            m.stroke([(s*.015,1.642,.166),(s*(.026+k*.021),1.592,.20),
                      (s*(.067+.028*k),1.544,.197-k*.009),(s*(.087+.03*k),1.493+.01*k,.18-k*.017)],
                     [.018,.044,.029,.0015],hair,12)
        m.oval((s*.089,1.614,.173),(.041,.005,.009),"564056",(0,0,-s*39))
    m.stroke([(-.007,1.634,.204),(-.014,1.556,.226),(-.044,1.506,.223)],[.022,.024,.002],hair,12)
    m.stroke([(.029,1.637,.197),(.009,1.572,.227),(.011,1.529,.233)],[.023,.013,.001],hair)
    for s in (-1,1):
        for j in range(4):
            x=.113+.016*j
            m.stroke([(s*.13,1.569,.019),(s*x,1.48,-.017),(s*(.196+.009*j),1.431+.036*j,-.078),
                      (s*(.204+.003*j),1.405+.029*j,-.097)],
                      [.026,.032,.021,.001],hair)
    m.part("Hair",head)
    m.stroke([(.173*cos(i*pi/22),1.492+.187*sin(i*pi/22),.074) for i in range(23)],.013,bow)
    for s in [-1,1]:
        m.stroke([(0,1.687,.079),(s*.084,1.743,.078),(s*.171,1.786,.068),
                  (s*.214,1.807,.06),(s*.239,1.826,.053)],[.03,.081,.121,.103,.046],bow,20)
        m.stroke([(s*.039,1.7,.119),(s*.089,1.724,.151),(s*.153,1.744,.168)],
                 [.011,.016,.001],"8d1732")
    m.oval((0,1.693,.11),(.046,.047,.052),"e52c3d")
    m.part("Ribbon",head,(0,1.669,.081))
    m.stroke([(0,y,z) for z,y in reversed(SHAFT)],SHAFT_RADIUS,"a65924",18)
    m.oval((0,.762,1.023),(.019,.019,.022),"ac6736")
    for i in range(27):
        a=i*2*pi/27
        end=-1.17-.094*sin(i*3.6)
        m.stroke([(0,.775,-.643),(.109*sin(a),.878+.091*cos(a),-.93),
                  (.166*sin(a),.956+.116*cos(a),end)],[.021,.035,.008],["c28634","d79b3b","f2b74e"][i%3])
    m.stroke([(0,.79,-.686),(0,.806,-.746)],[.058,.071],"823629")
    m.part("Broomstick",root)
    save("broom_guest")

def soot(m,root):
    """A dark undercoat and a whole sphere of combed, split tufts."""
    rng=Random(8273)
    center=V((0,.041,0))
    radii=V((.0446,.043,.0425))
    m.oval(center,radii,"201e31",n=36,rows=23)
    m.part("Fuzz",root)
    for s in (-1,1):
        m.oval((s*.016,.044,.0395),(.0154,.0166,.0085),WHITE,(0,s*16,0),28,17)
        m.oval((s*.014,.043,.0473),(.0057,.0077,.0026),INK,(0,s*9,0),22,12)
        m.oval((s*.014-.0018,.046,.04946),(.00138,.00157,.00066),"fff9e7",n=10,rows=7)
    m.part("Gaze",root)
    count=2314
    for i in range(count):
        # Jitter the area-uniform sequence, not a pair of great circles.
        y=(i+.5)*2./count-1.
        a=i*2.39996323
        r=sqrt(1.-y*y)
        n=(V((r*sin(a),y,r*cos(a)))+V([rng.uniform(-.026,.026) for _ in range(3)])).normalized()
        p=V([u*v for u,v in zip(n,radii)])
        edge=smooth(.017,.027,sqrt((abs(p.x)-.016)**2+(p.y-.003)**2)) if p.z>.013 else 1.
        if edge<.035:continue
        base=center+p
        grain=V((.45*sin(n.y*5.-n.z*3.),-.53+.41*cos(n.x*6.),-.24+.52*sin(n.x*7.+n.y)))
        grain-=n*grain.dot(n)
        ax=n.orthogonal().normalized()
        ay=n.cross(ax)
        tilt=rng.random()*2*pi
        sideways=cos(tilt)*ax+sin(tilt)*ay
        lean=grain*.79+sideways*rng.uniform(-.42,.42)
        loft=(.0081+.00152*sin(6.*n.z+5.*n.x+.9*sin(n.y*8.)))*rng.uniform(.65,1.37)
        length=loft*edge
        # Contact with the ground flattens the lowest tufts.
        length*=1.-.54*smooth(.72,1.,-n.y)
        width=.00178*rng.uniform(.62,1.24)*edge
        mid=rng.choice(("292639","272536","302b40","242134","2a293e"))
        tip=rng.choice(("383349","35304a","322e42","2b293e"))
        def strand(u,w,h,splay):
            k=len(m.v)
            v=u.cross(n)
            turn=v*splay+lean
            root=base-.0015*n
            bow=base+h*(n*.59+turn*.31)
            end=base+h*(n+turn*.87+v*.12)
            m.add(root-u*w,"211d2f")
            m.add(root+u*w,"211d2f")
            m.add(bow-(u+v*.2)*w*.46,mid)
            m.add(bow+(u+v*.2)*w*.46,mid)
            m.add(end,tip)
            m.faces.extend(((k,k+1,k+3,k+2),(k+2,k+3,k+4)))
        strand(sideways,width,length,.11)
        strand(n.cross(sideways),width*.73,length*rng.uniform(.68,1.16),-.19)
        if rng.random()<.63:
            strand((sideways+ax*.63).normalized(),width*.27,length*rng.uniform(1.18,1.61),.22)
    fluff=m.part("Down",root)
    # Use a smooth nap normal in Blender and the game, so a subpixel
    # strand turning edge-on doesn't flip the highlight from black to white.
    origin=V(xyz(center))
    fluff.data.normals_split_custom_set_from_vertices([(v.co-origin).normalized() for v in fluff.data.vertices])



def ember(m,root):
    # The supplied 00:07 and 02:34 views have a quiet, warm face. Grow
    # the entire silhouette from one ember, including its folded underside.
    profile=[(-.065,.0,.0,.0),(-.064,.008,.007,.0),(-.061,.018,.015,.0),
             (-.056,.029,.024,.0),(-.043,.043,.037,.0),(-.022,.051,.046,.0),
             (.001,.056,.05,.0),(.021,.055,.048,.0),(.038,.051,.043,.001),
             (.055,.044,.036,.002),(.071,.034,.028,.003),(.082,.022,.022,.004),
             (.101,.013,.014,.001),(.117,.006,.007,-.004),(.129,.003,.003,-.004),
             (.141,.0,.0,.001)]
    def flame(y,a):
        w,d,x=sections(profile,y)
        s,c=sin(a),cos(a)
        # Draw two rounded shoulders out of the same rings. Keep the
        # cheek tangent undisturbed, even when seen from a grazing angle.
        side=sin(a-.17)**2
        cheek=smooth(.62,.93,c)*(1.-smooth(.023,.046,y))
        ridge=side**3*gauss(y-.053,.021)
        back=max(.0,-c)**4*gauss(y-.061,.021)
        delta=(1.-cheek)*(.0033*sin(a*3.+y*37.)+.0019*cos(5*a-y*63.))
        bell=smooth(-.064,-.025,y)*(1.-smooth(.028,.096,y))
        reach=.009*ridge+.004*back
        rim=bell*delta+reach
        return (x+s*(w+rim),y+ridge*(.027+.004*s)+.011*back+delta*bell,c*(d+rim))
    count=64
    heights=[-.0647,-.064,-.063,-.061,-.059,-.056,-.053,-.05]
    heights.extend(-.048+.003*i for i in range(63))
    levels=len(heights)
    for y in heights:
        for j in range(count):
            a=2*pi*j/count
            p=flame(y,a)
            heat=(y+.063)/.21+.16*abs(sin(a))
            m.add(p,"ffec83" if heat<.44 else "ff9428" if heat<.68 else "ed380e")
    m.connect(0,count,levels,False)
    # Shared pole vertices close both ends without a planar n-gon or a
    # zero-area ring. This is also the surface seen from under the palm.
    for k in range(2):
        index=len(m.v)
        m.add(flame(.141 if k else -.065,0.),"ec3509" if k else "fff9ba")
        row=(levels-1)*count*k
        for j in range(count):
            a,b=row+j,row+(j+1)%count
            m.faces.append((index,a,b) if k else (index,b,a))
    m.part("Flame",root)

    # Expressions follow the actual surface in both states. Scaling a
    # rigid ellipsoid about its centre buries the eyelid in the cheek.
    def face(x,y,depth):
        rx,rz,mx=sections(profile,y)
        return (x,y,rz*sqrt(max(.0,1.-((x-mx)/rx)**2))+depth)
    def patch(cx,cy,w,h,z,c,tilt=0.,smile=False):
        # Concentric rings give the eyes smooth silhouettes without a
        # second back shell passing through the eyelids at grazing angles.
        n=48
        start=len(m.v)
        m.add(face(cx,cy,z),c)
        for i in range(1,7):
            r=i/6
            for j in range(n):
                a=2*pi*j/n
                x=cx+w*r*cos(a)
                y=cy+h*r*sin(a)+tilt*(x-cx)
                if smile:y+=.0047*((x-cx)/w)**2
                m.add(face(x,y,z+.00021*(1-r*r)),c)
        for j in range(n):
            m.faces.append((start,start+1+j,start+1+(j+1)%n))
        for i in range(5):
            for j in range(n):
                a=start+1+i*n+j
                b=start+1+i*n+(j+1)%n
                m.faces.append((a,a+n,b+n,b))
    def expression(name,pivot,eye=False):
        closed=[]
        for p,color in zip(m.v,m.colors):
            x,y,z=p
            depth=z-face(x,y,0)[2]
            dy=y-pivot[1]
            if eye:
                q=(x-pivot[0])/.01355
                height=.09 if color=="9d4019" else .025
                point=face(x,pivot[1]+height*dy-.0021*(1.-q*q),depth)
            else:
                height=.29 if color=="672529" else .037
                point=face(x,pivot[1]+dy*height+.0029*(x/.0149)**2,depth)
            closed.append(V(xyz(point))-V(xyz(pivot)))
        obj=m.part(name,root,pivot)
        obj.shape_key_add(name="Basis")
        key=obj.shape_key_add(name="Closed",from_mix=False)
        for i,point in enumerate(closed):key.data[i].co=point

    for s in (-1,1):
        x=.0184*s
        patch(x,.003,.01355,.019,.00135,"9d4019",-.09*s)
        patch(x,.003,.0121,.0172,.00192,"fff8e8",-.09*s)
        patch(x-.0009*s,.003,.00341,.0055,.00246,"301f2e")
        patch(x-.0017*s,.0053,.00112,.00138,.003,"fffcf5")
        expression("BlinkL" if s<0 else "BlinkR",(x,.003,.048),True)
    patch(.0,-.028,.0149,.008,.001,"672529",smile=True)
    patch(.0,-.031,.0104,.0042,.00172,"ef6241",smile=True)
    expression("Laugh",(0,-.028,.043))
    for i in range(11):
        a=i*2.399963
        m.oval((.032*sin(a),.063+.008*i,.032*cos(a)),(.0014,.0022,.00142),
               "ffdfa1" if i%3 else "fffbe4",n=7,rows=4)
    m.part("Cinders",root)


def small():
    m=Paint()
    root=group("Ember")
    ember(m,root)

    save("ember_guest")
    root=group("Grove")
    m.oval((0,.079,0),(.043,.061,.033),"e5eadc")
    for s in (-1,1):
        m.stroke([(s*.019,.074,0),(s*.027,.028,0),(s*.026,.007,.013)],[.016,.011,.009],"e6eadc")
        m.stroke([(s*.031,.108,0),(s*.056,.081,.014),(s*.056,.052,.021)],[.012,.011,.007],"e6eadc")
    m.part("Sprite",root)
    m.oval((.006,.17,.01),(.079,.069,.06),"f9fbef",(0,0,-13))
    m.oval((-.022,.177,.067),(.011,.015,.006),INK)
    m.oval((.039,.185,.063),(.017,.021,.008),INK)
    m.oval((.023,.148,.067),(.008,.006,.003),INK)
    m.part("Tilt",root,(0,.123,0))
    save("grove_guest")
    root=group("Dust")
    soot(m,root)
    save("dust_guest")

if __name__ == "__main__":
    forest()
    mask()
    scarecrow()
    witch()
    small()
