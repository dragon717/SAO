"""Sculpt the supplied player's short hair as a combed volume.

Guides are in millimetres, with Blender Z up. Each guide has an irregular
lenticular section, a changing ridge and a release angle. Narrow separations
continue along the same guide into independently skinned wisps. The nape
follows the skull into the neck instead of hanging in a ring at full radius.
"""
from math import acos
from .surface import *


def style(model):
    body,edge=model["Locks"],model["Flyaways"]
    direct=model.direct
    def lock(path,width,thick,out,seed,primary=False,split=0.,fine=False,twist=0.):
        fine=fine or width<6.
        mesh=edge if fine else body
        guide=[mul(v,.001) for v in path]
        n=(12 if primary else 9) if direct else (9 if primary else 7)
        if fine:n=8
        section=[(1.,0.),(.877,.46),(.619,.74),(.316,.829),(.104,1.12),
                 (-.21,.98),(-.59,.663),(-.9,.408),(-1.,0.),(-.78,-.51),(-.06,-.676),(.72,-.593)]
        if not primary:section=[(1.,0.),(.727,.697),(.211,1.1),(-.218,.833),
                                (-.694,.712),(-1.,.0),(-.634,-.49),(.13,-.68),(.73,-.423)]
        if fine:section=[(1.,0.),(.41,.75),(-.38,.833),(-1.,0.),(-.42,-.55),(.49,-.55)]
        # Start at a buried root. The grooming frame rolls away from the
        # crown and toward the surface normal at the end of each parting.
        def basis(t):
            p=spline(guide,t)
            d=unit(sub(spline(guide,t+.005),spline(guide,t-.005)))
            target=unit(lerp((.26*out[0],.26*out[1],1.),out,smooth(.06,.692,t)))
            if fine:target=unit(out)
            u=unit(cross(target,d))
            v=cross(d,u)
            angle=twist*smooth(.08,.912,t)+(.062 if not fine else .033)*sin(seed*1.25+3*t)
            side=add(mul(u,cos(angle)),mul(v,sin(angle)))
            top=cross(d,side)
            if direct:
                amp=(.356+.644*sin(pi*t)**.63)*(1.-.992*t**2.73)
                amp*=1.+.067*sin(t*5.57+seed*.7)
            else:
                amp=sections([(0.,.345),(.201,.91),(.394,1.043),(.591,.892),
                              (.772,.59),(.892,.299),(1.,.008)],t)[0]
            return p,side,top,width*.001*amp,thick*.001*amp
        lines=[]
        for i in range(n+1):
            t=i/n
            p,u,v,w,h=basis(t)
            row=[]
            for x,y in section:
                # The ridge crosses the section as the lock rotates.
                if direct and y>0.: y*=.86+.117*abs(x)
                y*=1.+.14*x*sin(2*t+seed)
                a=add(p,add(mul(u,x*w),mul(v,y*h)))
                row.append(mesh.v(a,"Head",(.5+.483*x,t),"Flow"))
            lines.append(row)
        material='Hair tint' if seed%8 in (1,6) else 'Hair'
        mesh.grid(lines,material,True,True)
        if not split or fine:return
        # Carry one section past the tip or release it laterally. Each tip
        # has a taper and solid profile, even in a strict side view.
        for b in range(2 if primary else 1):
            orientation=1. if split>0 else -1.
            if b:orientation=-orientation
            lines=[]
            for i in range(9):
                f=i/8
                t=mix(.194+.089*b,.927+.071*(.5+.5*sin(1.72*seed+b)),f)
                p,u,v,w,h=basis(t)
                s=smooth(.27,.996,f)
                travel=orientation*(w*(.519+.141*b)+s*(.0019+.001*abs(split))*(.612 if b else 1.))
                p=add(p,mul(u,travel))
                p=add(p,mul(v,h*(.533+.336*sin(f*2.56))+.00149*sin(f*pi)))
                p=add(p,mul((.39*sin(seed*2.113),.28*cos(seed),-.72),s*.0062*cos(seed*3.13+b)))
                r=min(.00338,width*.000206)*(.609+.391*sin(f*pi))*(1.-.996*f**2.63)
                row=[]
                for k in range(6):
                    a=tau*k/6
                    q=add(p,add(mul(u,r*cos(a)),mul(v,r*.506*sin(a))))
                    row.append(edge.v(q,'Head',(.5+.462*cos(a),t),"Rift"))
                lines.append(row)
            edge.grid(lines,'Hair tint' if (seed+b)%5==3 else 'Hair',True,True)

    def direction(a):return (sin(a),-cos(a),.0)
    def shell(a,t,size=1.):
        bottom=1.562+.135*smooth(-.36,1.,cos(a))+.016*cos(3.12*a)
        bottom+=.054*gauss(abs(a)-1.61,.245)
        q=(1.-t)*acos(max(-.954,(bottom-1.677)/.124))
        return ((.102*size)*sin(a)*sin(q)-.013*t*t,
                .007-(.109*size)*cos(a)*sin(q)+.006*t*t,1.677+.124*cos(q))
    rows=[]
    for j in range(13):
        row=[]
        for k in range(40):
            a=(k/40-.5)*tau
            row.append(body.v(shell(a,.982*j/12),'Head',(.5,1.-j/12)))
        rows.append(row)
    body.grid(rows,'Hair',True,True)
    # Four main regions are combed out from an offset whorl. Each falls
    # along an S, exposing the outer corner of the eye before the temple.
    for i in range(19):
        a=1.19+(tau-2.38)*i/18
        if a>pi:a-=tau
        s=1. if a>0 else -1.
        a+=.034*sin(2.476*i)
        q=direction(a)
        low=1582+12*sin(2.22*i)+7.94*sin(i*.876)+69*gauss(abs(a)-1.585,.226)
        reach=.837+.053*sin(i*3.84)
        travel=.065*sin(2.04*i)
        if abs(a)>2.12:
            low-=13.6*gauss(abs(a)-2.61,.38)
            reach-=.062
        path=[]
        for j,t in enumerate((.0,.196,.366,.529,.714)):
            pt=mul(shell(a+.288*(1-t)**2+.088*sin(4*i)*t,1.-t,1.057),1000)
            path.append(add(pt,(q[0]*6.87,q[1]*6.87,3.74)))
        mid=(sin(a+travel*.39)*102.,7.-105*cos(a+travel*.39),low+29.7)
        end=(sin(a+travel)*110.*reach,8.-111*reach*cos(a+travel),low)
        if abs(a)<1.99:
            end=(s*(96+3.47*sin(i)),end[1]+4.6,end[2]+9.)
            mid=(s*103,mid[1]+1.,max(mid[2],1641.))
        path.extend([mid,end])
        lock(path,18.42+2.38*sin(2*i),8.25,q,i,split=(4.1*s if i%4 else 0.),twist=.41*sin(i))
        upper=path[1:4]+[add(path[4],(s*(7.+3.9*sin(i)),6.,16.)),add(mid,(s*(11.+3*sin(4*i)),7.,1.+6*sin(1.43*i)))]
        if i%3!=1:lock(upper,10.+1.5*sin(i),5.,q,97+i,twist=s*.34)
        if abs(a)>1.79:
            path=[path[3],path[4],add(mid,(s*1.8,.0,-.5)),add(end,(s*2.,.0,-7.-4.*cos(i)))]
            lock(path,4.36,2.32,q,i+55,fine=True,twist=-.13)
    fringe=[
        ([(-13,8,1807),(-21,-44,1799),(-25,-87,1763),(-14,-109,1715),(3,-112,1669),(11,-106,1629)],24.2,9.6,-.13,-5.2,.218),
        ([(-12,-4,1807),(-19,-74,1784),(-14,-106,1739),(-2,-114,1683),(7,-113,1643)],12.5,6.9,-.06,3.1,-.284),
        ([(-7,3,1806),(10,-56,1791),(18,-95,1748),(21,-104,1699),(19,-102,1657)],19.6,8.1,.24,3.3,.178),
        ([(-4,11,1808),(19,-49,1797),(36,-88,1761),(49,-99,1719),(56,-92,1666)],17.4,8.3,.447,-4.5,-.123),
        ([(-8,2,1807),(31,-39,1794),(56,-74,1764),(69,-79,1718),(75,-71,1678),(76,-56,1623)],18.6,8.,.766,4.73,.371),
        ([(-13,9,1807),(-43,-41,1792),(-55,-80,1754),(-68,-84,1712),(-78,-66,1668),(-80,-52,1620)],17.9,8.47,-.78,-6.,-.227),
        ([(-16,6,1806),(-32,-56,1793),(-38,-97,1752),(-42,-102,1711),(-53,-94,1662)],14.9,7.73,-.443,3.8,-.124),
        ([(-15,-4,1808),(-28,-69,1789),(-37,-103,1759),(-56,-101,1726),(-78,-85,1691)],8.16,5.41,-.52,2.8,.13)]
    for i,(points,width,depth,a,separation,twist) in enumerate(fringe):
        if direct:
            points=list(points)
            x,y,z=points[-1]
            points[-1]=(x+2.8*cos(i*2.3),y-1.,z+4.4*sin(i*1.73))
        lock(points,width,depth,direction(a),i+24,True,separation,twist=twist)
    # Finer, uneven breaks over the temples and the lower nape.
    accents=[
        ([(-21,-25,1790),(-43,-75,1771),(-48,-96,1727),(-59,-93,1692),(-66,-79,1660)],4.,2.22,-.66),
        ([(-8,-54,1789),(-29,-99,1751),(-21,-111,1713),(-5,-113,1677),(4,-114,1640)],2.12,1.39,-.21),
        ([(7,-39,1789),(27,-88,1769),(42,-107,1728),(55,-101,1701),(66,-86,1677)],4.,2.46,.492),
        ([(21,-53,1783),(53,-79,1751),(72,-82,1709),(82,-69,1661),(85,-57,1614)],3.83,1.97,.75),
        ([(15,-42,1799),(46,-78,1761),(79,-83,1731),(98,-63,1716)],2.67,1.77,.49),
        ([(-31,-16,1796),(-61,-65,1765),(-78,-78,1723),(-88,-61,1687),(-93,-54,1642)],3.72,1.84,-.91),
        ([(-11,-34,1803),(5,-91,1775),(14,-108,1732),(12,-109,1693),(6,-111,1669)],2.51,1.81,.13)]
    for i,(points,w,d,a) in enumerate(accents):
        lock(points,w,d,direction(a),i+78,fine=True,twist=.24)
    for s in (-1,1):
        # Major locks at the ear turn toward the back and split over
        # the helix. The shorter pieces point away from the cheek.
        for j,(path,w,d,separation) in enumerate([
            ([(7,7,1804),(47,-33,1787),(78,-54,1751),(91,-57,1701),(93,-38,1659),(86,-33,1606)],17.8,7.7,3.9),
            ([(2,11,1806),(61,1,1782),(97,-18,1743),(106,-21,1695),(97,-24,1642)],19.4,8.,5.31),
            ([(11,20,1805),(64,11,1781),(98,-2,1748),(112,-9,1725),(128,-7,1714)],12.4,5.4,3.18),
            ([(5,-4,1805),(43,-39,1794),(74,-52,1772),(95,-62,1741),(119,-52,1726)],14.5,6.4,-5.14),
            ([(17,23,1798),(80,15,1763),(108,19,1713),(112,26,1680),(122,47,1650)],13.,5.8,4.5),
            ([(8,36,1793),(67,54,1761),(94,73,1722),(106,81,1689),(118,98,1669)],13.,6.73,0.),
            ([(13,3,1796),(63,-33,1766),(77,-59,1722),(89,-57,1666),(84,-41,1611)],7.4,5.51,2.94),
            ([(53,41,1758),(89,65,1706),(99,55,1652),(82,41,1590)],11.,6.22,-5.11),
            ([(35,27,1780),(89,42,1729),(97,48,1674),(104,43,1646)],5.,3.04,0.)
        ]):
            curve=[(s*x-2.,y+3.6*s,z+s*(3.19+sin(j*2.2)*2.39)) for x,y,z in path]
            lock(curve,w,d,(s*.94,-.31,.05),j+51+s,primary=j<2,split=separation*s,twist=.4*s*cos(j))
        for j in range(4):
            y=39.+j*7.42
            path=[(s*(78-3.*j),y*.67,1679),(s*(92-3.1*j),y,1640),
                  (s*(83-2.7*j),y+4.,1591+j*2.),(s*(65-2.4*j),y-2.3,1556+9.8*sin(2.46*j))]
            lock(path,4.6+.4*j,2.72,(s*.84,.53,.0),132+j,twist=.261)
    # A small offset whorl breaks the upper silhouette without growing a spike.
    lock([(-53,-9,1777),(-29,-20,1798),(-4,-8,1810),(22,6,1811),(61,9,1802)],8.71,4.8,(0.,0.,1.),71,split=2.)
    lock([(16,10,1787),(-7,-12,1802),(-33,-11,1808),(-58,-12,1801),(-82,-4,1780)],7.9,4.,(0.,0.,1.),73)
    lock([(-17,13,1805),(32,47,1801),(74,66,1776),(88,89,1741)],11.,5.81,(.24,.59,.82),75,split=4.1,twist=.342)
