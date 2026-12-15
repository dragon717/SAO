"""Shallow rebates in the painted skin, using local sill centres.
Positive Z points into the castle. The cast side of each reveal extends
back through the plaster. All exterior details stay under the old eaves.
"""
part('CastGlazing')
rail='6b4d32'
gold='b99159'
bronze='88613f'
casing=['bb8a54','987348','51707a','ae804b','496067','c7975b','46594e','594a36']
for i,r in enumerate(links):
    w,h=r['size'];a=w/2;b=h/2
    rise=r['arch'];c=casing[i%8]
    thick=.042 if i<10 else .026
    depth=r['depth']+.043
    sibling=[0,1,3,5,9,9,4,4,4][i-14] if i>=14 else i
    if i>=14:
        thick=.042
        c=casing[sibling%8]
    with frame(r['center'],r['yaw']):
        for side in [-1.,1.]:
            x=side*(a+.021)
            box((x,-rise*.5,.5*(depth-.023)),(.063,h-rise+.068,depth+.023),rail,WOOD,.004)
            if not rise or side<0:box((.0,side*(b+.023),depth*.5),(w+.094,.058,depth+.053),rail,WOOD,.006)
            box((x,-rise*.5,-.036),(thick+.013,h-rise+.086,.089),c,WOOD,.007)
            box((side*(a+.004),-rise*.5,-.084),(.012,h-rise+.017,.009),bronze,BRASS,.003)
            for y in [-b+.04,b-rise-.04]:
                box((x,y,-.079),(thick+.011,.049,.016),rail,WOOD,.004)
                ball((x,y,-.091),(.008,.008,.004),gold,BRASS,n=7,v=4)
        box((0,-b-.021,-.043),(w+.149,.061,.193),'456565' if sibling in [0,3] else c,WOOD,.009)
        box((0,-b-.014,-.139),(w+.131,.011,.017),bronze,BRASS,.003)
        box((0,-b-.069,.006),(w+.072,.033,.094),c,WOOD,.005)
        if rise>.0:
            grid(lambda u,v: (cos(pi*u)*(a+.006),b-rise+(rise+.006)*sin(pi*u),-.027+v*depth),36,2,rail,WOOD)
            grid(lambda u,v: (cos(pi*u)*(a+.054*v),b-rise+(rise+.054*v)*sin(pi*u),-.017),36,2,c,WOOD)
            arch((0,b-rise,-.039),a+.022,.027,c,WOOD,rise/(a+.022))
            arch((0,b-rise,-.067),a+.014,.007,bronze,BRASS,rise/(a+.014))
            if i>=10:
                box((0,b-rise,-.05),(w,.023,.051),rail,WOOD,.004)
                for k in range(1,6):
                    angle=pi*k/6.
                    rod((0,b-rise,-.05),(a*cos(angle),b-rise+rise*sin(angle),-.05),.009,bronze,BRASS,7)
                box((0,-.5*rise,-.034),(.024,h-rise,.063),rail,WOOD)
                box((0,-.5*rise,-.038),(w,.021,.054),rail,WOOD)
                if w>.57:
                    for x in [-.249*w,.249*w]:box((x,-.5*rise,-.041),(.017,h-rise,.047),bronze,BRASS)
        else:
            box((0,b+.026,-.027),(w+.107,.071,.118),c,WOOD,.009)
            box((0,b+.053,-.063),(w+.148,.033,.141),c,WOOD,.007)
            box((0,b+.058,-.129),(w+.163,.012,.014),bronze,BRASS,.002)
        if i>=14:
            box((0,0,-.041),(.024,h+.014,.056),honey,WOOD,.003)
            box((0,0,-.043),(w+.007,.021,.048),honey,WOOD,.004)
            for s in [-1.,1.]:
                box((s*(a-.014),.0,-.043),(.024,h+.012,.061),honey,WOOD,.003)
        if i<8:
            for side in [-1,1]:
                for y in [-.338*h,.289*h]:
                    tube((a*side,y,-.072),.014,.077,bronze,BRASS,10)
                    for h0 in [-.036,.036]:
                        ball((a*side,y+h0,-.072),.014,gold,BRASS,n=8,v=4)
        if sibling<6:
            # An aged ledge with two small corbels is part of the sill.
            for side in [-1,1]:
                q=V((side*a*.73,-b-.058,-.106))
                span(q,q+V((0.,-.094,.133)),.039,.03,rail,WOOD,.004)
                ball(q,.013,bronze,BRASS,n=7,v=4)
