"""Author draped rest lengths, normals and contact zones in the same frame
as the visible vertices. UVs run over the folds, not through a bounding box.
"""
layout['resting_linen']={}
def ease(x):
    x=min(1.,max(0.,x))
    return x*x*(3.-2.*x)

# y near .749 is the middle of the tub's 41 mm rolled edge. Two free ends,
# one towards the water and a longer one down the outside of the basin.
def bath_linen(u,v):
    x=(u-.5)*.433-.092
    bend=.991*.549*sqrt(1.-(x/.991)**2)
    r=.0481+.0018*sin(u*29.)
    theta=max(.0,min(pi,(v-.182)*pi/.221))
    side=-cos(theta)
    z=bend+side*r*.738
    y=.749+r*sin(theta)
    wave=.012*sin(u*26.+.4)+.005*sin(u*37.)+.005*cos(u*17.)
    if v<.182:
        h=(.182-v)*.661
        y-=h
        z-=.017*ease(h/.076)+.015*h+wave*h
    elif v>.403:
        h=(v-.403)*(.858+.021*cos(17*u))
        y-=h
        z+=.014*ease(h/.193)+(.013+wave)*ease(h/.362)
    n=V((side*x*.502,sin(theta),side)).normalized()
    return V((x,y,z)),n,.0 if .182<=v<=.403 else (.016 if v<.182 else max(.0,.059*(v-.52))),.192<=v<=.372

# The sofa is a rounded cushion. Sweep both surfaces continuously over
# its leading edge and leave the fringe just above the wood floor.
def sofa_throw(u,v):
    z=(u-.5)*.513-.056
    x=-.173
    wave=.006*cos(u*34.124)+.007*sin(17.*u+.42)
    theta=pi*.5*min(1.,max(.0,(v-.479)/.146))
    if v<.479:
        x+=.634*v/.479
        y=.525+.00165*cos(u*32.)+.0024*sin(u*17.+v*8.)-.007*ease((x-.35)/.12)
    else:
        y=.423+.098*cos(theta)
        x=.461+.108*sin(theta)
    if v>.625:
        h=(v-.625)/.375
        x+=.024*h+wave*ease(h*1.41)
        y-=h*(.362+.012*cos(u*24.))
    n=V((sin(theta),cos(theta),0))
    return V((x,y,z)),n,max(0.,v-.661)*.24,v<.547

# Both ends of the runner have distinct material coordinates, even at
# equal height. The centre follows the tabletop and the ceramic plate.
def runner(u,v):
    x=(u-.5)*.691
    t=abs(v-.5)*2.
    side=1 if v>.5 else -1
    theta=pi*.5*min(1.,max(.0,(t-.567)/.041))
    wave=.014*cos(u*23.+side*.7)+.0055*sin(u*34.7)
    if t<.567:
        z=.699*t/.567
        y=.887+.0009*sin(31*u)+.00065*cos(47*u)
    else:
        z=.699+.031*sin(theta)
        y=.856+.031*cos(theta)
    if t>.608:
        d=(t-.608)/.392
        y-=d*(.427+.006*cos(17.*u)+.009*cos(43.*u))
        z+=(.025+wave)*ease(d)
    n=V((0.,cos(theta),side*sin(theta)))
    return V((x,y,side*z)),n,.0 if t<=.608 else min(.065,.036*ease((t-.61)/.31)),t<.578

for name,base,yaw,profile,material,thickness in [
        ('MoveTowel',(-4.814,3.45,-3.825),0.,bath_linen,BATH_TOWEL,.009),
        ('MoveBlanket',(-4.497,0.,-2.803),0.,sofa_throw,TOWEL,.013),
        ('MoveRunner',(-1.886,.0,-2.511),-.019,runner,TOWEL,.0048)]:
    nx=9;ny=25
    panel=part(name,base)
    rest=[];normals=[];give=[];support=[]
    for j in range(ny):
        for i in range(nx):
            q,n,g,contact=profile(i/(nx-1.),j/(ny-1.))
            rest+=list(ry(yaw)@q)
            normals+=list(ry(yaw)@n)
            support.append(int(contact))
            give.append(g)
    layout['resting_linen'][name]=dict(nx=nx,ny=ny,p=rest,n=normals,give=give,contact=support,thickness=thickness)
    with frame(base,yaw):
        # The smooth face carries its own continuous cotton weave.
        grid(lambda u,v:profile(u,v)[0],48,96,white,material,flip=name!='MoveBlanket')

