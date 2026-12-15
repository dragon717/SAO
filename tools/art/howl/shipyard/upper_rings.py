"""Upper cast ornaments. Black interiors stay matte in every lighting preset."""
for i,z in enumerate([-.486,1.628]):
    p=V((6.644,1.261,z))
    part('StarPort'+str(i),p)
    with frame(p,ry(pi/2+(-.158 if i else .137))@rx(-.099)):
        for h,r,th,c in [(-.105,.345,.057,'262830'),(-.05,.334,.061,'7e5236'),
                          (.032,.318,.034,'815339'),(.109,.298,.021,'433537')]:
            torus(Z*h,r,th,c,BRASS,rx(pi/2),36)
        tube(Z*.053,.301,.143,'020202',14,48,rx(pi/2))
        torus(Z*.122,.303,.011,'9b7455',BRASS,rx(pi/2),36)
        for j in range(10):
            q=rz(tau*j/10.)@X*.338+Z*.055
            ball(q,(.015,.015,.008),'bb7e55',BRASS,n=8,v=4)
