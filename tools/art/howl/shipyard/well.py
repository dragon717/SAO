"""Nested guide sleeves in the opening left by the two original skin leaves.
All four sides are built from the same cross section, with overlapping ends.
"""
for name,extent,top,bottom in [
    ('LiftLanding',1.448,-3.164,-4.297),
    ('LiftMouth',1.629,-4.469,-5.711),
    ('LiftCollar',1.533,-4.522,-5.649),
    ('LiftCuff',1.435,-4.557,-5.643)]:
    part(name)
    h=top-bottom
    mid=(top+bottom)/2.
    for i in range(4):
        with frame(m=ry(i*pi/2)):
            wood=['583d32','6c4332','825239','794b35','754832','654335','75442c']
            box((0,mid,extent),(2*extent+.031,h,.032),'414547',IRON,.004)
            for j in range(12):
                w=extent/6.
                x=(j-5.5)*w
                box((x,mid,extent-.023),(w-.003,h-.006,.019),wood[(j+i)%7],WOOD,.004)
                for y in [top-.047,bottom+.047]:
                    ball((x,y,extent-.042),(.009,.009,.006),'dcab69',BRASS,n=7,v=4)
            for y in [top-.043,bottom+.043]:
                box((0,y,extent-.037),(2.*extent-.04,.073,.022),'306059',WOOD,.005)
                box((0,y+.021,extent-.049),(2.*extent-.08,.011,.009),'d8a565',BRASS,.003)
            for x in (-1.161,1.161):
                box((x,mid,extent-.042),(.098,h,.016),'234841',WOOD,.004)
                for side in [-1,1]:
                    box((x+side*.038,mid,extent-.056),(.012,h,.009),'bc884f',BRASS)
                if name in ['LiftCuff','LiftLanding']:
                    box((x,mid,extent-.058),(.074,.286,.023),'edb868',LAMP,.008)
                    for dy in [-.126,.0,.126]:
                        box((x,mid+dy,extent-.075),(.086,.016,.009),'765238',BRASS)
            if name in ['LiftMouth','LiftCuff']:
                # An inset brass compass passes the rider just before entry.
                with frame((0,mid,extent-.038)):
                    tube(O,.227,.008,'214842',WOOD,40,rx(pi/2))
                    torus(-Z*.008,.216,.009,'dda451',BRASS,rx(pi/2),36)
                    torus(-Z*.009,.174,.004,'d5ba79',BRASS,rx(pi/2),32)
                    for j in range(8):
                        axis=rz(j*tau/8.)@X
                        rod(axis*.051-Z*.016,axis*(.171 if j%2==0 else .123)-Z*.016,.018,'d6aa6c',BRASS,7,.001)
                    ball(-Z*.014,(.046,.046,.019),'eaa94d',LAMP,n=10,v=6)
            if name=='LiftLanding':
                box((0,top-.007,1.359),(2.993,.021,.25),'73472d',WOOD,.004)
            if name=='LiftCuff':
                box((0,bottom+.026,extent-.025),(2.*extent,.048,.085),'aa6f44',BRASS,.007)
                for j in range(9):
                    ball(((j-4)*.289,bottom-.002,extent-.026),(.019,.009,.019),'e5b366',BRASS,n=7,v=4)

# Capture the actual casting, including its uneven depth on opposite sides.
# These return surfaces sit on the cut edge and close the exposed wall of
# the boiler. The rolled flange on the bottom sleeve is a separate piece.
def surface(x,z):
    hit,_,_,dist=keel.ray_cast((x,-9.4,z),(0,1,0),4.1)
    return min(-6.269,max(-7.555,hit.y+.072)) if hit else -6.694
part('KeelReturn')
for sign in [-1,1]:
    def edge_back(u,v):
        x=(u-.5)*5.27
        z=sign*(2.168+.12*v)
        y=surface(x,sign*2.204)
        return (x,y+v*(-4.348-y),z)
    grid(edge_back,69,8,'383a3d',IRON)
    def rail_back(u,v):
        z=(u-.5)*4.55
        x=sign*2.59
        y=surface(x,z)
        return (x,y+v*(-4.348-y),z)
    grid(rail_back,44,7,'37373b',IRON)
    for v in [.247]:
        pipe([edge_back(j/64.,v)for j in range(65)],.026,'8d5c3e',BRASS,7)
    # Continuous ceiling behind the bay, with generous overlap under
    # the right-angled hood of the next side.
    for i in range(2):
        with frame(m=ry(pi*.5*i)):
            box((0,-4.399,sign*2.207),(5.439,.073,.958),'493934',IRON)
# Square-to-round transition. The brass reinforcements lie on the shell,
# not in front of the light wood lining. The leather folds into the collar.
part('LiftBell')
for k in range(4):
    m=ry(k*pi/2)
    def lip(u,v):
        x=2.*u-1.
        inside=V((x*1.429,-6.932,1.429))
        p=m@V((x,0.,1.))*(2.573-.392*abs(x)**3)
        y=surface(p.x,p.z)
        edge=V((x,0.,1.))*(2.573-.392*abs(x)**3)
        edge.y=y+.052
        t=inside.lerp(edge,v)
        t.y-=sin(pi*v)*(.167+.036*sin(pi*16*u)**2)+.047*sin(pi*v*5.8)*sin(v*pi)
        return m@t
    def wrap(points,r,c,k):
        pipe(points,r,c,k,8)
    grid(lip,64,22,'624236',WOOD)
    for v,r,c in [(.0,.034,'593426'),(.037,.015,'cd9446'),(.176,.021,'966042'),(.505,.026,'353635'),(.671,.019,'966042'),(.921,.026,'75462e')]:
        wrap([lip(j/64.,v)-Y*.014 for j in range(65)],r,c,BRASS)
    for j in range(8):
        wrap([lip(j/8.,x/23.)-Y*.015 for x in range(24)],.021,'473933',IRON)
        for h in [.122,.374,.831]:
            ball(lip(j/8.,h)-Y*.038,(.023,.013,.023),'deac69',BRASS,n=9,v=4)
    # Short overlapping shields soften the outer silhouette of the socket.
    for j in range(8):
        def shield(u,v):
            row=.136+.086*(1.-sin(pi*u))
            at=lip((j+.034+.932*u)/8.,row+v*(.486-row))
            at.y-=.022+.039*sin(pi*u)*sin(pi*v)
            return at
        grid(shield,9,8,'455355' if (j+k)%3 else '855738',IRON)
        wrap([shield(u/10.,0)-Y*.006 for u in range(11)],.011,'ba7e51',BRASS)
