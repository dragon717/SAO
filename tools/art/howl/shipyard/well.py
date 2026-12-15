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
