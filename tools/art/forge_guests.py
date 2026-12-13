"""Adapt the supplied garden VR footage to articulated metre-scale meshes.
Blender -b --factory-startup --python tools/art/forge_guests.py
Coordinates below use Godot axes (+Y up, +Z forward). Each painted part is a
single vertex-coloured primitive. No frame, logo, original mesh or audio embedded.
"""
from pathlib import Path
from math import cos, sin, pi, sqrt, radians
from mathutils import Vector as V, Euler
import bpy
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from figure.studio import save_studio
from figure.surface import sections,gauss,smooth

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

def witch():
    # 02:00 red bow span ≈ 1.52 head widths, 02:06 profile, 02:08 grip.
    root=group("Broom")
    m=Paint()
    skin="f6c7ac"
    dress="30314e"
    hair="2e2330"
    bow="c62237"
    m.rings([(0,.568,-.06,.16,.185),(0,.593,-.059,.235,.235),(0,.72,-.058,.247,.211),
             (0,.835,-.042,.196,.152),(0,.929,-.018,.144,.119),(0,1.12,.049,.165,.109),
             (0,1.219,.065,.153,.092),(0,1.254,.067,.084,.067)],dress,32,.023)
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
        m.stroke([(s*.086,.726,-.074),(s*.124,.62,.165),(s*.165,.54,.214),
                  (s*.148,.506,.069),(s*.15,.47,-.106)],[.12,.126,.107,.092,.073],dress,18)
        m.stroke([(s*.15,.47,-.103),(s*.162,.41,-.201),(s*.173,.34,-.342)],[.061,.054,.036],skin,16)
        m.oval((s*.17,.292,-.323),(.052,.05,.114),"b4423e",(18,0,0))
        m.oval((s*.17,.262,-.31),(.05,.027,.107),"4e3140",(18,0,0))
    m.stroke([(-.102,1.227,.11),(-.131,1.236,.032),(-.147,1.16,-.052),
              (-.192,.968,-.128),(-.222,.901,-.072)],.018,"9d5435",10)
    m.oval((-.227,.871,-.111),(.079,.148,.136),"af6031",(-14,0,-9))
    m.oval((-.271,.914,-.108),(.041,.074,.121),"cd7843")
    m.oval((-.311,.891,-.073),(.009,.012,.012),"ffc14f")
    m.stroke([(-.125,1.228,.14),(-.12,1.145,.151),(-.126,1.068,.143),
              (-.152,.964,.094),(-.191,.89,.04)],.012,"aa4e2b")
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
    m.stroke([(0,.762,1.023),(0,.764,.445),(0,.719,-.349),(0,.79,-.85)],.019,"a65924",14)
    m.oval((0,.762,1.023),(.019,.019,.022),"ac6736")
    for i in range(27):
        a=i*2*pi/27
        end=-1.17-.094*sin(i*3.6)
        m.stroke([(0,.775,-.643),(.109*sin(a),.878+.091*cos(a),-.93),
                  (.166*sin(a),.956+.116*cos(a),end)],[.021,.035,.008],["c28634","d79b3b","f2b74e"][i%3])
    m.stroke([(0,.79,-.686),(0,.806,-.746)],[.058,.071],"823629")
    m.part("Broomstick",root)
    save("broom_guest")

def small():
    # Supplied VR reference at 00:07 and 02:34. Model the entire volume
    # from base to crown. Non-planar lobes leave space for the curved face.
    m=Paint()
    root=group("Ember")
    pattern=[(-.065,.003,.004,.0),(-.062,.019,.014,.0),(-.056,.032,.025,.0),
             (-.043,.043,.037,.0),(-.022,.051,.046,.0),(.001,.056,.05,.0),
             (.021,.055,.048,.0),(.038,.051,.043,.001),(.056,.044,.036,.002),
             (.069,.035,.03,.003),(.082,.023,.023,.004),(.101,.013,.014,.001),
             (.116,.007,.007,-.004),(.128,.0036,.003,-.005),(.141,.00032,.0004,.001)]
    def mantle(y,a):
        w,d,x=sections(pattern,y)
        s,c=sin(a),cos(a)
        mix_=.006*sin(3.1*a+5*y)+.004*cos(5*a+3.)
        k=1.+mix_*smooth(.0,.064,y)*9.
        u=gauss(y-.066,.023)
        ridge=max(.0,-cos(a*2))**3.1
        upper=.011*sin(3*a+.6)*u
        lift=u*(.007+.019*ridge+.006*cos(a*3.))*(1.-.34*max(.0,c))
        return x+s*k*w+.003*u*sin(a*2),y+lift+upper*.34,d*k*c
    for i in range(53):
        f=i/52
        y=-.065+.206*f
        for j in range(52):
            angle=2*pi*j/52
            p=mantle(y,angle)
            energy=(p[1]+.063)/.209+.23*abs(sin(angle))
            m.add(p,"ffea6b" if energy<.42 else "ff922a" if energy<.67 else "ea370d")
    m.connect(0,52,53)
    for i in range(5):
        a=i*2*pi/5+.572
        spiked=[]
        for t in [k/9 for k in range(10)]:
            y=-.023+t*(.089+.023*sin(a*2+.13))
            scale=.043+.019*t+.008*sin(t*4.+a)
            spiked.append((scale*sin(a)+.003*sin(t*6.),y,.828*scale*cos(a)))
        m.stroke(spiked,[.0162*(1.-(k/9)**1.36)+.00012 for k in range(10)],"f35b1b",12)
    m.part("Flame",root)
    # Each eye follows the cheek tangent. The eyelid controls stay at their
    # own centres, so a blink cannot translate the face through the shell.
    def feature(cx,cy,w,h,z,c,tilt=0.,smile=False):
        start=len(m.v)
        for i in range(10):
            el=(i/9-.5)*3.12
            for j in range(20):
                a=2*pi*j/20
                x=cx+w*cos(el)*sin(a)
                y=cy+h*sin(el)+tilt*(x-cx)
                if smile: y+=.0047*((x-cx)/w)**2
                rx,rz,mx=sections(pattern,y)
                base=rz*sqrt(max(.0,1.-((x-mx)/rx)**2))
                m.add((x,y,base+z+.0016*cos(el)*cos(a)),c)
        m.connect(start,20,10)
    for s in (-1,1):
        x=.0184*s
        feature(x,.003,.01355,.019,.00113,"9d4019",-.12*s)
        feature(x,.003,.01199,.0169,.00221,"fff9eb",-.12*s)
        feature(x-.0009*s,.003,.00324,.0055,.0041,"30232b")
        feature(x-.0017*s,.0053,.00106,.00138,.0053,"fffaff")
        m.part("BlinkL" if s<0 else "BlinkR",root,(x,.003,.048))
    feature(.0,-.028,.0149,.008,.00164,"672529",smile=True)
    feature(.0,-.031,.0104,.0042,.0032,"e65b42",smile=True)
    m.part("Laugh",root,(0,-.028,.043))
    for i in range(11):
        a=i*2.399963
        m.oval((.032*sin(a),.063+.008*i,.032*cos(a)),(.0014,.0022,.00142),
               "ffdfa1" if i%3 else "fffbe4",n=7,rows=4)
    m.part("Cinders",root)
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
    m.oval((0,.041,0),(.046,.044,.043),"282435")
    for i in range(56):
        a=i*2*pi/56
        m.stroke([(0,.041+.035*cos(a),.033*sin(a)),(.003,.041+.050*cos(a),.049*sin(a))],
                 [.005,.0004],"2e2a3c",5)
    for i in range(76):
        a=i*2*pi/76
        m.stroke([(.036*cos(a),.041+.036*sin(a),0),(.054*cos(a),.041+.05*sin(a),.004)],[.005,.0003],"292333",5)
    for s in (-1,1):
        m.oval((s*.016,.044,.04),(.015,.016,.008),WHITE)
        m.oval((s*.014,.043,.047),(.006,.008,.004),INK)
    m.part("Fuzz",root)
    save("dust_guest")

if __name__ == "__main__":
    forest()
    mask()
    scarecrow()
    witch()
    small()
