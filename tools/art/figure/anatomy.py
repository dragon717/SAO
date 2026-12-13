"""Body measurements, continuous expression surfaces and hand landmarks."""
from .surface import *
from . import pinna

SIDES=((1,'Left'),(-1,'Right'))
FINGERS=(('Index',-.029,.079),('Middle',-.0096,.085),('Ring',.010,.078),('Little',.028,.063))
JOINTS=('Proximal','Intermediate','Distal')
THUMB=('Metacarpal','Proximal','Distal')
SHAPES="""browDownLeft browDownRight browInnerUp browOuterUpLeft browOuterUpRight cheekPuff cheekSquintLeft cheekSquintRight eyeBlinkLeft eyeBlinkRight eyeLookDownLeft eyeLookDownRight eyeLookInLeft eyeLookInRight eyeLookOutLeft eyeLookOutRight eyeLookUpLeft eyeLookUpRight eyeSquintLeft eyeSquintRight eyeWideLeft eyeWideRight jawForward jawLeft jawOpen jawRight mouthClose mouthDimpleLeft mouthDimpleRight mouthFrownLeft mouthFrownRight mouthFunnel mouthLeft mouthLowerDownLeft mouthLowerDownRight mouthPressLeft mouthPressRight mouthPucker mouthRight mouthRollLower mouthRollUpper mouthShrugLower mouthShrugUpper mouthSmileLeft mouthSmileRight mouthStretchLeft mouthStretchRight mouthUpperUpLeft mouthUpperUpRight noseSneerLeft noseSneerRight tongueOut""".split()

def skeleton(model):
    """Shared retargeting frame. All animation samples are local to joint rest."""
    model.joint("Root",ORIGIN,(0,0,.08))
    parent="Root"
    for key,z,h in [('Hips',.873,1.),('Spine',1.,1.177),('Chest',1.177,1.32),
                    ('UpperChest',1.32,1.46),('Neck',1.46,1.569),('Head',1.569,1.795)]:
        model.joint(key,(0,0,z),(0,0,h),parent)
        parent=key
    for sign,side in SIDES:
        def pt(x,y,z):return (sign*x,y,z)
        def chain(parent,labels,line):
            for n,a,b in zip(labels,line,line[1:]):
                model.joint(side+n,a,b,parent)
                parent=side+n
        chain('Hips',['UpperLeg','LowerLeg','Foot','Toes'],
              [pt(.088,0,.883),pt(.093,-.022,.484),pt(.098,.009,.101),
               pt(.099,-.103,.043),pt(.098,-.178,.041)])
        chain('UpperChest',['Shoulder','UpperArm','LowerArm','Hand'],
              [pt(.042,0,1.401),pt(.167,0,1.411),pt(.459,0,1.411),
               pt(.713,0,1.411),pt(.802,0,1.411)])
        for i,(finger,y,length) in enumerate(FINGERS):
            base=.795-abs(1-i)*.0037
            chain(side+'Hand',[finger+j for j in JOINTS],
                  [pt(base+t*length,y*(1.+t*.115),1.409-.003*t-.004*(i==3))
                   for t in (0,.452,.773,1.)])
        chain(side+'Hand',['Thumb'+j for j in THUMB],
              [pt(.731,-.021,1.407),pt(.76,-.041,1.396),
               pt(.784,-.052,1.391),pt(.809,-.056,1.393)])

def gloves(model):
    skin=model['FieldCoat']
    for s,side in SIDES:
        palm=side+'Hand'
        x0=.713
        def pt(x,y,z):return (s*x,y,1.411+z)
        profile=[(-.018,.027,.022),(.0,.029,.023),(.011,.032,.023),
                 (.026,.036,.023),(.043,.04,.021),(.064,.041,.017),
                 (.074,.039,.014),(.079,.035,.011),(.084,.031,.006)]
        def outer(t,c,d):
            w,h=sections(profile,t)
            y=w*c
            z=h*d-.0027-.0047*max(0.,c)**2
            # Offset knuckles, hand arch and thenar pad. The palm-facing
            # surface stays concave when the fingers close.
            z+=d*(.0022*gauss(c+.51,.29)+.0009)*gauss(t-.044,.018)
            z+=.0027*max(0.,-d)*gauss(c-.1,.52)
            z+=.00137*max(0.,d)*gauss(t-.069,.018)*cos(3.65*pi*c)
            y-=.0023*gauss(t-.047,.02)*gauss(c+.79,.34)
            x=x0+t-smooth(.048,.086,t)*(.006*max(.0,c)+.0029*abs(c))
            return pt(x,y,z)
        lines=[]
        for k in range(17):
            t=mix(-.018,.084,k/16)
            row=[]
            for j in range(28):
                a=tau*j/28
                p=outer(t,cos(a),sin(a))
                row.append(skin.v(p,bind(side+'LowerArm',palm,smooth(-.014,.012,t))))
            lines.append(row)
        skin.grid(lines,'Leather',True,True,s<0)
        # Inset knuckle panel. Its rim is cut on the same domed surface,
        # and tucks under the cuff at the proximal end.
        panel=[]
        for j in range(13):
            strip=[]
            for k in range(17):
                u=k/16
                c=(u-.5)*1.646
                t=mix(.008+.012*c*c,.073-.009*c*c-.002*sin(u*3*pi)**2,j/12)
                p=outer(t,c,sqrt(1.-c*c))
                strip.append(skin.v(add(p,(0.,c*.001,.00154)),palm))
            panel.append(strip)
        skin.grid(panel,'Facing',reverse=s>0)
        for idx in (0,-1):
            skin.tube([skin.p[r[idx]] for r in panel],.00113,palm,'Leather',6,guide=Z)
        for k in (4,8,12):
            run=[add(skin.p[r[k]],(0.,.0,.00073)) for r in panel[3:11]]
            skin.tube(run,[.00013,.00072,.00123,.00147,.00138,.00112,.00081,.00017],
                      palm,'Leather',6,guide=Y)
        # The glove folds over the knuckles. Each distal pad is one continuous
        # sleeve of skin, with no gap under a bent finger.
        for i,(finger,y,length) in enumerate(FINGERS):
            row=[side+finger+j for j in JOINTS]
            a=model.joints[row[0]][0]
            b=model.joints[row[2]][1]
            lines=[]
            # Taper between the two knuckles and flatten the nail side of
            # each distal pad. The middle and little finger differ in length.
            cut=[(-.177,.862),(-.09,.984),(.0,1.057),(.119,1.079),(.214,1.022),
                 (.239,1.045),(.258,1.04),(.264,.93),(.317,.891),(.4,.914),
                 (.466,.946),(.54,.874),(.661,.792),(.731,.771),(.773,.804),
                 (.822,.775),(.902,.752),(.951,.713),(.993,.513),(1.016,.231),(1.023,.064)]
            def finger_bind(u):
                if u<.26:return bind(palm,row[0],smooth(-.14,.146,u))
                if u<.615:return bind(*row[:2],smooth(.322,.569,u))
                return bind(*row[1:],smooth(.65,.874,u))
            def finger_pt(u,r,c,d):
                p=lerp(a,b,u)
                radius=.00938*r*(.876 if i==3 else 1.)
                z=radius*d*(.975-.139*smooth(.74,.93,u)*max(.0,d))
                z-=.00084*smooth(.74,1.,u)
                z+=.00081*gauss(u-.464,.071)*max(.0,d)
                z-=.00061*gauss(u-.966,.061)*max(.0,-d)
                return add(p,(0,radius*c,z))
            for u,r in cut:
                w=finger_bind(u)
                lines.append([skin.v(finger_pt(u,r,cos(tau*j/12),sin(tau*j/12)),w)
                              for j in range(12)])
            skin.grid(lines[:8],'Leather',True,False,s<0)
            skin.grid(lines[7:],'Skin',True,False,s<0)
            skin.f(lines[-1],'Skin',s<0)
            skin.tube([skin.p[v] for v in lines[5]],.00081,row[0],'Facing',6,loop=True)
            nail=[]
            for j in range(6):
                strip=[]
                for k in range(7):
                    t=(k/6-.5)*1.28
                    u=mix(.815+.063*t*t,.985-.04*t*t,j/5)
                    p=finger_pt(u,sections(cut,u)[0],t,sqrt(1.-t*t))
                    strip.append(skin.v(add(p,(0.,0.,.00041+.00015*sin(pi*j/5))),finger_bind(u)))
                nail.append(strip)
            skin.grid(nail,'Skin',reverse=s>0)
        thumb=[side+'Thumb'+n for n in THUMB]
        points=[model.joints[n][0] for n in thumb]+[model.joints[thumb[-1]][1]]
        lines=[]
        for j in range(15):
            f=j/14
            p=spline(points,f)
            tangent=sub(spline(points,f+.01),spline(points,f-.01))
            u,v=frame(tangent,Z)
            r=.0172-.0078*f-.0075*smooth(.885,1.,f)
            w=bind(thumb[0],thumb[1],smooth(.21,.46,f)) if f<.5 else bind(thumb[1],thumb[2],smooth(.55,.78,f))
            lines.append([skin.v(add(p,add(mul(u,r*cos(tau*i/10)),mul(v,r*sin(tau*i/10)))),w) for i in range(10)])
        skin.ellipsoid(pt(.744,-.028,-.011),(.025,.0161,.0162),bind(palm,thumb[0],.449),'Leather',n=12,m=9)
        skin.grid(lines[:10],'Leather',True)
        skin.tube([skin.p[k] for k in lines[9]],.00087,thumb[1],'Facing',6,loop=True)
        skin.grid(lines[9:],'Skin',True)
        skin.f(lines[-1],'Skin')

# Jaw line through the canine fossa into the zygoma and occipital vault.
# Each row is height, transverse radius, sagittal radius, centre offset.
HEAD=[(1.543,.003,.008,-.067),(1.546,.013,.021,-.059),(1.55,.021,.033,-.05),
      (1.559,.037,.051,-.035),(1.571,.053,.064,-.024),(1.581,.064,.073,-.016),
      (1.597,.074,.082,-.009),(1.616,.082,.088,-.004),(1.633,.086,.091,.000),
      (1.651,.0869,.093,.001),(1.667,.088,.096,.002),(1.687,.092,.098,.004),
      (1.707,.092,.096,.005),(1.732,.087,.091,.006),(1.749,.078,.085,.008),
      (1.763,.066,.074,.009),(1.777,.047,.057,.01),(1.786,.024,.031,.01),
      (1.788,.005,.006,.01)]

def skull(model):
    face=model["Face"]
    # Both constructions place eyelids, mouth and brows on the same section
    # evaluator as the head. This avoids flat features when seen in stereo.
    def depth(x,z):
        rx,ry,y=sections(HEAD,z)
        side=abs(x)
        t=sqrt(sat(1.-(x/rx)**2))
        if model.direct:
            t=.67*t+.33*sqrt(sat(1.-(side/rx)**3.0))
        else:
            t=.8*t+.2*sqrt(sat(1.-(side/rx)**3.55))
        # Profile measurements run from the columella through the nasal
        # bridge into the glabella. The wings and the brow have separate arcs.
        bridge,width=sections([
            (1.598,.001,.015),(1.604,.0052,.0145),(1.609,.013,.0156),
            (1.614,.0201,.0144),(1.618,.0229,.0132),(1.621,.0218,.0128),
            (1.627,.0166,.0124),(1.638,.0098,.0128),(1.649,.0058,.0135),
            (1.657,.0044,.0146),(1.669,.0026,.016),(1.686,0.,.019)],z)
        cheek=.0041*gauss(z-1.623,.018)*gauss(side-.053,.023)
        wing=.0057*gauss(z-1.611,.0048)*gauss(side-.0102,.0047)
        wing-=.0019*gauss(z-1.607,.0027)*gauss(side-.0067,.0028)
        brow=.0073*gauss(z-1.669-.0057*gauss(side-.049,.019),.0105)*gauss(side-.033,.028)
        orbit=-.0114*gauss(z-1.649,.015)*gauss(side-.0388,.021)
        philtrum=-.00072*gauss(z-1.6,.004)*gauss(x,.006)+.00141*gauss(z-1.6,.0048)*gauss(side-.0043,.0026)
        corners=gauss(side-.0175,.0048)*gauss(z-1.5892,.0032)
        lip=.0049*gauss(z-1.59,.011)*gauss(x,.026)
        lip+=.00233*gauss(z-1.5907-.00128*gauss(side-.0035,.0028),.00236)*gauss(x,.014)
        lip+=.00268*gauss(z-1.5845,.00288)*gauss(x,.014)
        lip-=.00164*gauss(z-1.588-.0015*(x/.017)**2,.00125)*gauss(x,.014)
        lip-=.00191*corners
        chin=.0036*gauss(z-1.566,.010)*gauss(x,.019)
        relief=bridge*gauss(side,width)+wing+brow+orbit+cheek+philtrum+lip+chin
        return y-ry*t-t*relief
    # Extra longitudinal loops stay on the central ridge. A near-profile
    # silhouette must survive when the eye is almost tangent to the cheek.
    n=64 if model.direct else 80
    levels=set()
    for a,b in zip(HEAD,HEAD[1:]):
        levels.update((a[0],(a[0]+b[0])*.5,b[0]))
    levels.update(z/1000 for z in (1552,1556,1563,1578,1583,1584,1585.5,1587,1588,1589.5,1591,1592.5,1594,1600,1604,
        1609,1612,1614,1618,1621,1624,1627,1638,1646,1649,1654,1657,1662,1669,1674,1678))
    rows=[]
    for z in sorted(levels):
        rx,ry,cy=sections(HEAD,z)
        row=[]
        for k in range(n):
            a=tau*k/n
            phase=a-.39*sin(a)-.074*sin(2*a)-.046*sin(3*a)
            x=rx*sin(phase)
            y=depth(x,z) if cos(phase)>0 else cy-ry*cos(phase)
            row.append(face.v((x,y,z),'Head',(.5+x/.208,(z-1.537)/.26),'face'))
        rows.append(row)
    face.grid(rows,'Skin',True,True)
    def skin(x,z,t=.0009,tag='ink',uv=None):
        return face.v((x,depth(x,z)-t,z),'Head',uv or (.5+x/.208,(z-1.537)/.26),tag)
    def line(points,material,tag,offset=.0029,n=18):
        strip=[]
        for i in range(n+1):
            x,z,r=spline(points,i/n)
            strip.append([skin(x,z+sign*max(.000035,r),offset,tag+('+' if sign>0 else '-')) if tag.startswith('lash') else skin(x,z+sign*max(.000035,r),offset,tag) for sign in (-1,1)])
        face.grid(strip,material,reverse=points[0][0]<points[-1][0])
    for s,lr in ((1,"L"),(-1,"R")):
        def mirror(points):return [(s*x,z,r) for x,z,r in points]
        # A lenticular eye opening with a shallow cornea. UV follows the
        # neutral pupil rather than the camera. Lashes have independent volume.
        def bounds(t):
            x=.0164+.0476*t
            arc=max(0.,sin(pi*t))**.64
            inner=1.6491+.0043*t
            return x,inner-.0132*arc,inner+(.0094+.0041*t)*arc
        lines=[]
        for j in range(25):
            t=j/24
            x,l,h=bounds(t)
            strip=[]
            for i in range(8):
                v=i/7.
                z=mix(l-.00028,h+.00028,v)
                # A bulging cornea recessed under the orbital ridge. This
                # height field is continuous at the inner and outer margins.
                cap=1.-(2.*t-1.)**2
                thickness=.00114+(.00345+.00153*sin(pi*v))*cap*max(.0,sin(pi*v))**.74
                strip.append(skin(x*s,z,thickness,'eye'+lr,(.5+(s*x-s*.0378)/.0575,.5+(z-1.65)/.030)))
            lines.append(strip)
        face.grid(lines,'Sclera',reverse=s>0)
        # Rolled margins wrap the opening on both sides. The upper lid
        # has a crease, thicker outside corner and thinner inner return.
        for upper in (True,False):
            rings=[]
            for j in range(25):
                t=j/24
                x,l,h=bounds(t)
                arc=sin(pi*t)**.57
                lid=[]
                profile=[(-.00029,.00104),(.0015,.00293),(.0036,.00217),(.0067,.00056),(.0088,-.0007)] if upper else [
                    (.0001,.00093),(.0011,.00159),(.0038,.00064),(.006,-.00059)]
                for a,d in profile:
                    z=(h+a*arc) if upper else (l-a*arc)
                    lid.append(skin(s*x,z,d*(.26+.74*arc),'hood'+lr if upper else 'rim'+lr))
                rings.append(lid)
            face.grid(rings,'Skin',reverse=(s>0)==upper)
        lashes=[]
        for j in range(9):
            x,l,h=bounds(j/8)
            lashes.append((x,h+.00075,.0006+.0022*sin(pi*(j/8)**1.44)**.68))
        lashes.extend([(.066,1.657,.00058),(.0678,1.658,.00003)])
        line(mirror(lashes),'Ink','lash'+lr,.00338,32)
        # A narrow second welt makes the lash readable almost edge-on.
        path=[]
        for j in range(21):
            x,l,h=bounds(j/20)
            path.append((s*x,depth(s*x,h)-.0028,h+.00083))
        face.tube(path,[.00032+.00113*sin(pi*(j/20.)**1.43)**.63 for j in range(21)],
                  'Head','Ink',6,'margin'+lr,guide=Z,flat=.63)
        line(mirror([(.0202,1.6427,.00009),(.030,1.6376,.00039),(.043,1.638,.00046),
                     (.053,1.6428,.00036),(.0592,1.6484,.00005)]),'Lids','lower'+lr,.00167)
        line(mirror([(.019,1.657,.00008),(.033,1.6657,.00049),(.049,1.6669,.00057),
                     (.059,1.663,.0001)]),'Amber skin','fold'+lr,.00257)
        line(mirror([(.015,1.6711,.00017),(.024,1.6738,.00121),(.044,1.6771,.00183),
                     (.057,1.6787,.00097),(.067,1.676,.00004)]),'Lids','brow'+lr,.00189)
        inner=mirror([(.015,1.6711,.00009),(.026,1.674,.00071),(.044,1.6776,.00096),
                      (.057,1.6787,.00074),(.067,1.676,.00007)])
        fibres=[spline(inner,k/16) for k in range(17)]
        face.tube([(x,depth(x,z)-.00175,z) for x,z,r in fibres],[r for x,z,r in fibres],
                  'Head','Lids',6,'brow'+lr,guide=Z,flat=.8)
        pinna.sculpt(face,s)
    for s in (-1.,1.):
        line([(s*.0014,1.588,.00004),(s*.0051,1.588,.00043),(s*.012,1.5884,.00079),
              (s*.016,1.5891+.00031*s,.00032),(s*.0172,1.5893+.00037*s,.00004)],
              'Lip','upperlip',.00091,14)
    line([(-.0085,1.585,.00001),(-.0003,1.5844,.00054),(.007,1.5849,.00001)],
         'Amber skin','lowerlip',.00068)
    mouth=[]
    for j in range(21):
        u=j/20
        x=(u-.5)*.029
        z=1.5879+.001*(2*u-1)**2
        mouth.append([skin(x,z-d*.0001,.00042,'maw'+str(d),(u,d)) for d in (0,1)])
    face.grid(mouth,'Mouth')
    face.ellipsoid((0.,-.085,1.583),(.013,.0036,.0026),'Head','Tongue','tongue',n=12,m=6)
    shape_keys(face,depth)

def shape_keys(face,depth):
    for name in SHAPES:
        offsets={}
        for i,((x,y,z),tag) in enumerate(zip(face.p,face.labels)):
            if name.endswith("Left") and x<0 or name.endswith("Right") and x>0:continue
            side=1 if x>=0 else -1
            dx=dy=dz=0.
            if name.startswith("brow") and tag.startswith("brow"):
                t=sat((abs(x)-.015)/.05)
                dz=-.0075*(1.-t*.61) if "Down" in name else .011*(1.-t if "Inner" in name else t)
            elif name.startswith('eye') and tag.startswith(('eye','lower','lash','fold','hood','rim','margin')):
                t=sat((abs(x)-.0164)/.0476)
                rest=1.6465+.0038*t-.006*sin(pi*t)
                if 'Blink' in name:
                    dz=(rest-z)*.998
                    if tag.startswith('lash'):dz+=(1. if tag.endswith('+') else -1.)*.00151*sin(pi*t)**.57
                    if tag.startswith('fold'):dz+=.007
                    if tag.startswith('hood'):dz+=max(.0,z-1.658)*.5
                    if tag.startswith('rim'): dz-=.0021
                    if tag.startswith('margin'): dz+=.00027
                    if tag.startswith(('eye','hood','rim','margin')): dy+=.0024
                elif 'Squint' in name:dz=(1.65-z)*.52
                elif 'Wide' in name:dz=(z-1.648)*.24
                elif tag.startswith("eye"):
                    w=max(0.,sin(pi*t))
                    dx=w*side*(.0021 if 'Out' in name else -.0021 if 'In' in name else 0.)
                    dz=w*(.0017 if 'Up' in name else -.0017 if 'Down' in name else 0.)
            elif name.startswith('jaw') and z<1.619:
                w=smooth(1.619,1.543,z)
                if tag in ('maw0','upperlip'): w=.04
                elif tag in ('lowerlip','maw1','tongue'):w=.83*gauss(x,.0165)
                if 'Left' in name:dx=.012*w
                if 'Right' in name:dx=-.012*w
                if 'Forward' in name:dy=-.009*w
                if 'Open' in name:
                    dz=-.024*w
                    if tag.startswith('maw'):
                        t=face.uv[i][0]
                        dz=-.023*sin(pi*t)**.79*face.uv[i][1]
                        dy=-.0059*sin(pi*t)
                    if tag=='lowerlip':dy=.0023
                    if tag=='tongue':dy=.002
            elif name.startswith('cheek') and tag=='face' and y<-.02:
                w=gauss(z-1.619,.022)*gauss(abs(x)-.051,.023)
                if 'Puff' in name:dx=w*.007*side;dy=-w*.005
                else:dz=w*.01;dx=-w*.004*side
            elif name.startswith('mouth') and tag in ('upperlip','lowerlip','tongue','maw0','maw1'):
                low=tag in ('maw1','lowerlip','tongue')
                f=sat(abs(x)/.019)
                if 'Smile' in name:dz=.0085*f;dx=side*.004*f
                elif 'Frown' in name:dz=-.0071*f
                elif 'Dimple' in name:dy=.0024*f;dx=.0031*side*f
                elif 'Stretch' in name:dx=.0082*side*f
                elif 'Pucker' in name or 'Funnel' in name:
                    dx=-x*.42;dy=-.005;dz=(-.004 if low else .003) if 'Funnel' in name else 0.
                elif 'Roll' in name and (('Lower' in name)==low):dy=.0023;dz=.0025 if low else -.003
                elif 'Shrug' in name and (('Lower' in name)==low):dz=.0056
                elif 'UpperUp' in name and not low:dz=.008
                elif 'LowerDown' in name and low:dz=-.008
                elif 'Close' in name or 'Press' in name:dz=(1.588-z)*(.95 if 'Close' in name else .72)
                elif name in ('mouthLeft','mouthRight'):dx=.006 if name=='mouthLeft' else -.006
            elif name.startswith('nose') and (tag=='nose' or (tag=='face' and y<-.076)):
                w=gauss(x,.019)*gauss(z-1.619,.015)
                dz=.005*w;dx=.0024*side*w
            elif name=='tongueOut' and tag=='tongue':dy=-.015;dz=-.003
            if dx or dz:
                if tag not in ('face','ear','tongue') and not (name=='jawOpen' and tag in ('maw0','maw1','upperlip','lowerlip')):
                    dy+=depth(x+dx,z+dz)-depth(x,z)
            if abs(dx)+abs(dy)+abs(dz)>1.e-6:offsets[i]=(dx,dy,dz)
        assert offsets,name
        face.shapes[name]=offsets
