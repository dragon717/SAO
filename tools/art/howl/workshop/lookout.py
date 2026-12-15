"""Arched north door at the stair landing and its guarded lookout."""
part('NorthLanding')
with frame((4.125,3.45,-5.139)):
    r=.673
    spring=2.104
    rise=.611
    def crown(x):
        return spring+rise*sqrt(max(0.,1.-(x/r)**2))
    for side in [-1,1]:
        with frame((side*(1.025+r)*.5,0,0)):
            wall(1.025-r,3.284,[], 'e1bc89')
            hit((0,1.641,0),(1.025-r,3.282,.181))
        x=side*(r+.049)
        box((x,spring*.5,0),(.112,spring,.274),beam,WOOD,.011)
        for z in [-.132,.132]:
            box((x,spring*.5,z),(.111,spring,.056),walnut,WOOD,.012)
            box((x-side*.039,spring*.5,z*1.216),(.022,spring,.023),honey,WOOD,.007)
        for y,h in [(.139,.278),(spring-.021,.104)]:
            box((x,y,0),(.159,h,.346),cherry,WOOD,.013)
            box((x,y+h*.26,0),(.17,.018,.355),copper,BRASS,.004)
    for sign in [-1,1]:
        def spandrel(u,v):
            x=cos(pi*u)*r
            bottom=crown(x)
            return (x,bottom+(3.284-bottom)*v,sign*.082)
        grid(spandrel,50,3,'e1bc89',PLASTER,flip=sign>0)
        arch((0,spring,sign*.118),r+.049,.066,walnut,WOOD,(rise+.049)/(r+.049))
        arch((0,spring,sign*.159),r+.014,.016,honey,WOOD,(rise+.014)/(r+.014))
        arch((0,spring,sign*.159),r+.078,.011,champagne,BRASS,(rise+.078)/(r+.078))
    grid(lambda u,v:(r*cos(u*pi),spring+rise*sin(u*pi),.178*(v-.5)),54,1,beam,WOOD)
    box((0,3.167,.04),(2.078,.242,.226),beam,WOOD,.018)
    hit((0,3.014,0),(r*2,.541,.198))
    box((0,.006,0),(1.407,.024,.317),bronze,BRASS,.008)
    for x in [-.486,0,.486]:
        for z in [-.084,.084]:tube((x,.021,z),.013,.008,gold,BRASS,10)
    with frame((.867,1.912,.101)):sconce(O)
    pivot=V((-.653,0,-.117))
    part('MoveLookout',pivot)
    # Both skins use identical arch samples. One inset backing closes
    # the V-shaped joints between the staves, including the curved top.
    leaf=.652
    def leaf_top(x):return crown(x)-.037
    def face_panel(x0,x1,z,c,n):
        grid(lambda u,v:(x0+u*(x1-x0),.028+(leaf_top(x0+u*(x1-x0))-.028)*v,z),n,3,c,WOOD,uv=(x1-x0,2.031),flip=z<0)
    face_panel(-leaf,leaf,-.079,green,57)
    face_panel(-leaf,leaf,-.146,spruce,57)
    for x in [-leaf,leaf]:
        grid(lambda u,v:(x,.028+(leaf_top(x)-.028)*v,-.158+.104*u),1,1,walnut,WOOD)
    grid(lambda u,v:((2*u-1)*leaf,leaf_top((2*u-1)*leaf),-.158+.104*v),57,1,oak,WOOD)
    box((0,.046,-.106),(1.306,.035,.103),teal,WOOD,.004)
    for i in range(9):
        x=-leaf+2*leaf*i/9
        for z in [-.057,-.151]:
            face_panel(x+.002,x+2*leaf/9-.002,z,['24604e','225b4c','296650'][i%3],7)
    for sign in [-1,1]:
        z=-.108+.061*sign
        for x in [-.589,.589]:
            box((x,1.071,z),(.123,2.04,.066),green,WOOD,.011)
            box((x*.909,1.057,z+sign*.038),(.016,1.913,.014),honey,WOOD,.004)
        for y in [.162,1.04,2.001]:
            box((0,y,z),(1.292,.144,.079),'214e43',WOOD,.014)
            box((0,y-.046,z+sign*.042),(1.206,.018,.021),honey,WOOD,.006)
            for x in [-.572,.564]:
                ball((x,y+.011,z+sign*.044),(.015,.015,.009),gold,BRASS,n=10,v=6)
        for h in [.62,1.526]:
            picture((0,h,z+sign*.019),(.955,.624 if h<1 else .681),teal,WOOD,.041)
            picture((0,h,z+sign*.032),(.897,.576 if h<1 else .634),honey,BRASS,.009,.002)
        arch((0,2.059,z+.013*sign),.599,.032,teal,WOOD,.96)
        arch((0,2.059,z+.032*sign),.539,.007,champagne,BRASS,.937)
        for i in range(7):
            a=(i+1)*pi/8
            q=V((.369*cos(a),2.074+.354*sin(a),z+.033*sign))
            ball(q,(.013,.042,.009),gold,BRASS,rz(a-pi/2),9,5)
        # A convex sun and star in hammered brass.
        med=V((0,1.549,z+.016*sign))
        tube(med,.197,.024,bronze,BRASS,44,rx(pi/2))
        tube(med+Z*.016*sign,.178,.011,spruce,WOOD,42,rx(pi/2))
        torus(med+Z*.024*sign,.176,.006,champagne,BRASS,rx(pi/2),42)
        with frame(med+Z*.031*sign):
            ball(O,(.061,.061,.015),gold,BRASS,n=20,v=10)
            for j in range(12):
                v=ry(0)@rz(j*tau/12)@X
                rod(v*.076,v*(.149 if j%2 else .122),.009,champagne,BRASS,7,.002)
        key=V((.463,1.054,z+.05*sign))
        tube(key,.071,.016,bronze,BRASS,28,rx(pi/2))
        torus(key+Z*.012*sign,.064,.005,gold,BRASS,rx(pi/2))
        rod(key,key+Z*sign*.084,.027,gold,BRASS,14)
        ball(key+Z*sign*.084,(.054,.052,.047),gold,BRASS,n=20,v=12)
        pipe([key+Z*sign*.098,key+V((-.068,-.019,sign*.101)),key+V((-.14,-.008,sign*.101))],.016,gold,BRASS,10)
        ball(key+V((-.142,-.008,sign*.101)),.024,champagne,BRASS)
    for height in [.291,1.117,1.907]:
        tube(pivot+Y*height,.026,.17,bronze,BRASS)
        for v in [-.082,.082]:ball(pivot+Y*(height+v),.027,gold,BRASS,n=13)
    pin('lookout',(.456,1.056,.096))
    part('NorthLookout')
    # Timber boards overlap the threshold. One iron bracket bears each end.
    box((0,-.129,-.95),(2.121,.139,1.945),beam,WOOD,.011)
    for i in range(11):
        z=-.092-i*.1665
        box((0,-.032,z),(2.091,.064,.165),pick(floorwoods),WOOD,.006)
        for x in [.862,-.862]:tube((x,.001,z),.009,.007,bronze,BRASS,8)
    hit((0,-.096,-.922),(2.077,.192,1.876))
    for side in [-1.,1.]:
        x=.921*side
        span((x,-1.081,.081),(x,-.16,-1.711),.101,.098,black,IRON,.014)
        span((x,-1.046,0),(x,-.162,0),.142,.134,walnut,WOOD,.011)
        box((x,-.147,-.93),(.122,.226,1.923),cherry,WOOD,.008)
        for z in [-1.726,-.394]:
            ball((x,-.22,z),(.071,.072,.054),gold,BRASS,n=10,v=6)
    for a,b,count in [((-.994,0,-.14),(-.994,0,-1.819),5),((.994,0,-.14),(.994,0,-1.819),5),((-.994,0,-1.819),(.994,0,-1.819),6)]:
        a,b=V(a),V(b)
        for h in [.137,.417,.993,1.067]:
            rod(a+Y*h,b+Y*h,.037 if h>1 else .018,walnut if h>1 else black,WOOD if h>1 else IRON,12)
        for i in range(count+1):
            v=a.lerp(b,i/count)
            tube(v+Y*.519,.021,1.058,black,IRON,9)
            for h in [.13,.907,1.04]:
                tube(v+Y*h,.031,.043,bronze,BRASS,9)
            ball(v+Y*1.104,.041,gold,BRASS,n=10,v=6)
            if i<count:
                middle=v.lerp(a.lerp(b,(i+1)/count),.5)
                m=I if abs(a.x-b.x)>.2 else ry(pi/2)
                with frame(middle+Y*.71,m):torus(O,.129,.01,copper,BRASS,rx(pi/2),20,1.435)
        hit((a+b)*.5+Y*.993,(max(.076,abs(a.x-b.x)),1.987,max(.076,abs(a.z-b.z))))
