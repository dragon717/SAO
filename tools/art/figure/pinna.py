"""A shaped ear bowl with a turned helix and an embedded bifurcating ridge."""
from .surface import *

def sculpt(face,s):
    # Posterior and superior coordinates at the outer margin, in millimetres.
    # Sweep counterclockwise from the posterior root and roll into the bowl.
    perimeter=[(15.6,.7),(17.3,9.1),(16.2,18.5),(11.6,24.8),(3.1,26.1),
               (-4.,23.6),(-9.3,18.8),(-11.8,11.7),(-12.,4.8),(-9.1,1.5),
               (-10.7,-2.1),(-9.6,-6.9),(-10.1,-12.8),(-8.6,-18.6),(-4.7,-22.8),
               (1.7,-23.3),(6.21,-19.9),(8.3,-14.7),(11.7,-8.7)]
    def put(h,y,z):
        x=s*(.086+(h+.24*y+.108*z)*.001)
        p=(x,.001+y*.001,1.628+z*.001)
        return face.v(p,"Head",(.5+s*.43,.369+.0038*z),"ear")
    contour=[(.69,-7.9),(.93,-.8),(1.,4.9),(.978,8.4),(.904,10.71),
             (.784,10.38),(.704,7.64),(.651,6.25),(.505,6.28),
             (.42,4.72),(.318,3.65),(.18,2.8),(.036,2.7)]
    rows=[]
    for f,x in contour:
        line=[]
        for j in range(34):
            u=j/34
            y,z=spline(perimeter,u,True)
            z=z*f-(1.-f)*1.9
            y=y*f-(1.-f)*2.8
            cartilage=smooth(.02,.73,f)
            # Height of the rear curl and antitragus taper into the lobe.
            h=x+2.3*gauss(z+16.,6.8)*cartilage+1.42*gauss(y-7.,6.)*gauss(z,11.)
            line.append(put(h,y,z))
        rows.append(line)
    face.grid(rows[:8],"Skin",True,False,s<0)
    face.grid(rows[7:],"Amber skin",True,False,s<0)
    face.f(rows[-1],"Amber skin",s<0)
    face.f(rows[0],"Skin",s>0)
    def ridge(nodes):
        points=[]
        radii=[]
        for i in range(15):
            y,z,h,r=spline(nodes,i/14.)
            points.append((s*(.086+.001*(h+.24*y+.108*z)),.001+.001*y,1.628+.001*z))
            radii.append(max(.00008,r*.001))
        face.tube(points,radii,"Head","Skin",7,"ear",guide=X,flat=.83)
    ridge([(.9,-15,5.2,.6),(2.3,-10.1,7.62,1.74),(5.,-2.,7.75,2.14),
           (6.3,6.4,8.17,1.87),(7.7,11.5,8.13,1.25),(10.9,17.5,7.4,.12)])
    ridge([(5.8,4.3,8.,.59),(3.1,8.7,7.26,1.51),(-2.4,10.4,7.1,1.33),(-8.,11.3,6.1,.14)])
    ridge([(-9.2,-7.,6.,.56),(-6.,-4.,8.,2.05),(-6.5,-1.4,8.,1.91),(-9.,3.,6.1,.36)])
