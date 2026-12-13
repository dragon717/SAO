"""One bifurcating trouser shell, fitted from the waistband to both boots."""
from .surface import *
from .anatomy import SIDES

CALF=[(.145,.047,.044,.007),(.183,.047,.047,.006),(.218,.052,.049,.003),
      (.246,.052,.056,.003),(.279,.049,.052,.004),(.349,.061,.061,.008),
      (.388,.066,.065,.002),(.426,.064,.061,-.009),(.463,.061,.061,-.018),
      (.489,.062,.062,-.023),(.521,.063,.063,-.014),(.559,.067,.067,-.009),
      (.63,.076,.074,-.005),(.696,.08,.084,.001),(.738,.084,.088,.002),
      (.763,.087,.092,.002),(.813,.091,.1,.0),(.866,.087,.097,.0),(.942,.073,.084,0.)]
SEAT=[(.751,.17,.096,.006),(.794,.173,.102,.006),(.833,.174,.108,.006),
      (.869,.168,.109,.006),(.902,.157,.102,.004),(.95,.145,.096,.001),
      (.966,.139,.093,.0),(.994,.135,.090,.0),(1.026,.132,.086,-.001),
      (1.046,.13,.084,-.001)]

def cut(model):
    cloth=model['Flexors']
    body=model['FieldCoat']
    n=24 if not model.direct else 20
    seam={}
    rows=[.145,.183,.206,.213,.219,.224,.233,.241,.247,.255,.273,.298,.328,
          .352,.387,.407,.424,.437,.447,.458,.467,.478,.488,.499,.512,.524,
          .54,.561,.589,.625,.661,.693,.719,.736,.751,.757,.768,.784,.799,
          .82,.843,.86,.881,.903,.917,.94,.96,.984,1.011,1.033,1.046]
    for s,side in SIDES:
        thigh=side+"UpperLeg"
        shin=side+"LowerLeg"
        def weights(z,u):
            if z>=.938:return spine(z)
            if z>.71:
                # Spread the central seat over the pelvis even when a leg
                # lifts completely. The outer cloth still follows the thigh.
                side_fall=sin(pi*u)**.6
                w=smooth(.738+.064*side_fall,.8+.116*side_fall,z)
                return bind(thigh,"Hips",w)
            return bind(shin,thigh,smooth(.432,.533,z))
        def point(z,u):
            a=tau*(u-.5)
            rx,ry,cy=sections(CALF,z)
            centre=mix(.098,.087,smooth(.098,.751,z))
            knee=gauss(z-.465,.063)
            ankle=gauss(z-.238,.041)
            # Fold density follows the compression at the inside of a knee.
            fold=cos(126*z+2.7*sin(2.*a+.1*s))*(.0038*ankle+.00334*knee*(.63+.36*sin(a)))
            fold+=.00221*sin(62*z+4.*cos(a+.063*s))*(ankle+knee)
            fold+=.0022*sin(5*a+4*z)*(.52+.48*gauss(z-.664,.211))
            fold*=1.-smooth(.671,.751,z)
            px=centre+(rx+fold)*cos(a)
            py=cy+(ry+fold)*sin(a)
            if z>=.751:
                width,depth,offset=sections(SEAT,z)
                t=sat((z-.751)/.122)
                v=1.-(1.-t)**2.57
                px=mix(px,width*sin(pi*u),v)
                py=mix(py,offset-depth*cos(pi*u),v)
                py+=.0046*gauss(z-.84,.048)*gauss(u-.79,.183)
                # Inseam and the seam below the fly cross at one saddle vertex.
                px*=smooth(.0,.04,min(u,1.-u))
                if u==.0 or u==1.:
                    py=mix(.002,offset+(-1. if u==.0 else 1.)*depth,v)
                else:
                    py-=.0025*gauss(z-.816-.15*u,.008)*gauss(u-.21,.24)*sin(pi*u)
                    py+=.0027*gauss(z-.882+.057*u,.008)*gauss(u-.21,.24)*sin(pi*u)
            return s*px,py,z
        panels=[]
        fast={}
        slow={}
        for z in rows:
            row=[]
            for j in range(n+1):
                u=j/n
                if j==n and z<=.751:
                    row.append(row[0])
                    continue
                if z>=.751 and j in (0,n) and s<0:
                    row.append(seam[(z,j)])
                    continue
                p=point(z,u)
                center=z>=.751 and j in (0,n)
                k=cloth.v(p,spine(z) if center else weights(z,u))
                if center:seam[(z,j)]=k
                row.append(k)
                f=sat((.883-z)/.399)
                bulge=sin(pi*f)**1.57*(1.-smooth(.684,.805,z))*smooth(.0,.083,min(u,1.-u))
                if bulge>.00004:
                    a=tau*(u-.5)
                    fast[k]=mul((s*.0066*cos(a),.0083*sin(a)-.0034,.0038),bulge)
                    slow[k]=mul((s*.0031*cos(a),-.0058,.005*sin(tau*f)),bulge)
            panels.append(row)
        cloth.grid(panels,"Tunic",reverse=s<0)
        cloth.f(panels[0][:-1],"Tunic",s>0)
        cloth.shapes[thigh+'Flex']=fast
        cloth.shapes[thigh+'Sheath']=slow
        # The crease at the hip terminates in the waistband. No rigid seam
        # crosses the volume-changing thigh or the articulated knee.
        curve=[add(point(z,.295-.122*(z-.81)/.136),(0,-.0011,0))
               for z in [mix(.815,.947,i/18) for i in range(19)]]
        body.tube(curve,.00117,lambda p:weights(p[2],.235),'Leather',6)
    back=[idx for (z,col),idx in seam.items() if z>=.867 and col==0]
    body.tube([add(cloth.p[k],(.008*smooth(.868,.907,cloth.p[k][2]),-.00102,0.)) for k in back],.00144,lambda p:spine(p[2]),"Leather",6)
