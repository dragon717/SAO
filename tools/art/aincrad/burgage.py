"""Oblique elevations for the aerial unit. Dimensions are taken from each house kit."""
from cinema import *

def sash(b,x,z,width,h,material,dye,drop,rng):
    p=V((x,-.027,z))
    b.box(p,(width,.097,h),'Window' if rng.random()>.076 else 'Ember pane',rng.uniform(.267,.711))
    b.box(p-Y*.079-UP*(h*.519),(width+.199,.184,.091),material,.768)
    b.box(p-Y*.079+UP*(h*.474),(width+.19,.143,.127),'Timber',.604)
    if not drop:b.box(p-Y*.061,(.049,.082,h*.923),'Timber',.743)
    else:
        b.box(p-Y*.061,(width*.96,.086,h*.92),'Sawn',dye)
        b.beam(p-Y*.133-X*width*.44-UP*h*.359,p-Y*.133+X*width*.47+UP*h*.362,.054,.071,'Timber',.755)

def elevation(b,w,d,base,step,floors,fy,rise,i,grade):
    rng=random.Random(7777+i)
    half=w*.5;z=base+step*(floors-1)
    # All four sides can be seen on the outward-facing portion of a lane.
    # The low resolution kit keeps the same silhouette and carries a shorter window schedule.
    for side in (-1,1):
        b.move((side*half,d*.5,0.),side*pi/2)
        paint=rng.choice(((.57,.37,.214),(.246,.37,.414),(.413,.57,.493),(.76,.383,.295)))
        count=3 if grade else 2
        for j in range(floors):
            start=base+step*(j-1) if j else .0
            if not grade:
                for x in (-.39,.39):
                    b.box((x*d,-.016,start+step*.49),(.182,.153,step+.04),'Sawn',.65)
            if j==0 and rng.random()<.76:continue
            for k in range(count):
                if rng.random()<(0.134 if grade else .407):continue
                x=((k+.5)/count-.5)*d
                sash(b,x,start+1.643,rng.uniform(.629,.996),step*rng.uniform(.382,.495),'Tuff',paint,rng.random()<.273,rng)
                if grade and rng.random()<.34:
                    b.box((x,-.127,start+1.723),(.996,.091,.076),'Sawn',.416)
            if j==floors-1:
                for sign in (-1,1):
                    b.beam((sign*(d*.5-.151),-.051,start+.123),(sign*d*.28,-.051,start+step-.174),.132,.149,'Sawn',.716)
    for side in (-1,1):
        b.move((0,d if side==1 else fy,0.),pi if side==1 else .0)
        if not grade:
            for j in range(floors):
                start=base+step*(j-1) if j else .0
                for x in (-.421,.0,.421):
                    b.box((x*w,-.048,start+step*.5),(.177,.135,step+.031),'Timber',.654)
                for x in (-.232,.232):
                    sash(b,x*w,start+1.524,1.18,1.521,'Tuff',paint,rng.random()<.31,rng)
        if not grade or side==1:
            b.box((.0,-.073,z),(w+.147,.179,.201),'Sawn',.641)
            b.box((.0,-.067,z+rise*.46),(.121,.145,rise*.918),'Timber',.741)
            for sign in (-1,1):
                b.beam((sign*w*.456,-.041,z+.03),(0.,-.061,z+rise*.86),.138,.161,'Timber',.714)
                b.beam((sign*half,-.101,z-.119),(0.,-.121,z+rise),.144,.257,'Sawn',.619)
                if rise>2.53:sash(b,sign*w*.16,z+.812,.586,.847,'Sawn',paint,False,rng)
    # Little pitched dormers, gutter braces and a lead return along the verge.
    if grade and rise>2.42:
        for side in (-1,1):
            if rng.random()>.734:continue
            b.move((side*w*.364,d*rng.uniform(.279,.723),z+rise*.229),side*pi/2)
            width=rng.uniform(1.18,1.731)
            h=rng.uniform(.823,1.285)
            depth=min(.269*w,.641*(h+.57)*w/rise)
            b.box((0.,depth*.46,h*.31),(width,depth,h*1.38),'Shingle',.721)
            b.prism([(-width*.5,h-.061),(width*.5,h-.061),(.0,h+.623)],depth*.46,depth,'Plaster',.771)
            sash(b,.0,h*.57,width*.51,h*.74,'Sawn',paint,False,rng)
            for sign in (-1,1):
                angle=atan2(.657,.61*width)
                b.box((sign*width*.316,depth*.54,h+.331),
                      (width*.652/cos(angle),depth*1.327,.117),'Slates',.734,rot=(0.,sign*angle,.0))
    b.move((0.,0.,0.))

def rooftops(col):
    """Older stone service towers and guild halls interrupt the skyline of the wooden wards."""
    rng=random.Random(6921)
    b=Batch()
    for i,(x,y,height,width) in enumerate(((-163.,89.,23.,7.6),(108.,118.,24.1,9.2),(-211.,-31.,22.,9.1),
                                   (76.,-91.,18.3,7.3),(-248.,117.,33.,10.7),(157.,57.,26.91,7.86),
                                   (-121.,-56.,21.87,8.66),(123.,-72.,27.63,9.11),(218.,78.,24.7,7.41))):
        # The tower takes the footprint of the nearest occupied block.
        anchors=[q for q in list(bpy.context.scene.objects) if q.get('game') in ('district','outskirts') and q.get('width')]
        if not anchors:continue
        house=min(anchors,key=lambda q:(q.location-V((x,y,0.))).length)
        centre=house.location+basis(house.rotation_euler.z)@V((0.,house['depth']*house.scale.y*.5,0.))
        b.move(centre,house.rotation_euler.z)
        w=min(width,house['width']*house.scale.x*.913)
        b.box((0,0,height*.611),(w,w,height*.786),'Rampart',rng.uniform(.641,.959))
        b.box((0,0,height*.923),(w+.347,w+.347,1.17),'Blocks',.71)
        for corner in range(4):
            b.move(centre,house.rotation_euler.z+corner*pi*.5)
            for k in (-1.,0.,1.):
                at=V((k*w*.258,-w*.5,height-3.126))
                b.box(at,(w*.109,.163,2.631),'Window',.531)
                b.arch(at.x,at.y,at.z+1.31,.469,.127,.271,'Tuff',.841,8)
                b.box(at-UP*1.31,(w*.141,.33,.23),'Sawn',.679)
            b.box((w*.463,-w*.472,height*.774),(.734,.664,height*.416),'Marl',.939)
        b.cyl(UP*(height+.071),w*.794,.372,'Shingle',.72,4,shade=False,rot=(0,0,pi*.25))
        b.cyl(UP*(height+w*.548+.27),w*.786,w*1.097,'Slates' if i%3 else 'Tavern roof',.71,n=4,
              top=w*.106,shade=False,rot=(0,0,pi*.25))
        b.rod(UP*(height+w*.933),UP*(height+w*1.43),.12,'Brass',.841,n=7,tip=.033)
        b.sphere(UP*(height+w*1.182),.369,'Gilt',.816,n=10,h=6)
    b.put('Guild roofs and weather vanes',col,game='district')

