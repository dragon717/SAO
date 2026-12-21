#pragma once
#include "Accessories.h"
namespace rehearsal {
inline Q attitude(const ToolFrame& t){return Q::basis(t.x,t.y,t.z);}
inline ToolFrame toolAt(V p,Q q){return {p,q.x(),q.y(),q.z()};}
inline ToolFrame transport(const Xform& x,const ToolFrame& t){
    return {x(t.p),x.r(t.x),x.r(t.y),x.r(t.z)};
}
inline Scene shoulder(const BodyAsset& m,int id,double time){
    const bool holster=id==40||id==59;
    int j=(id==56||id==59)?0:1;double k=sign(j);
    double u=holster?1.-time:time;
    if(holster)u+=.042*bell(u,.37,.088)-.042*bell(u,.541,.101);
    double turn=hump(.039,.278,.49,.797,u);
    double ready=ramp(.435,.827,u);
    double grip=ramp(.311,.381,u);
    double lift=hump(.164,.438,.652,.928,u);
    const V bind={-.78,2.24,.363},spin{.665,-.061,.168};
    Intent c;
    double chest=k*((j?.434:.633)*turn-.288*ready+.088*bell(u,.421,.093));
    c.travel={k*(.021+.057*turn-.058*lift),.054*ready,-.013-.029*turn-.072*lift-.051*ready};
    c.pelvis=Q::orient(.427*chest,-.018-.043*lift);
    c.chest=Q::orient(chest,-.021-.163*turn-.114*ready,-.079*k*lift);
    c.head=Q::orient(k*(.112+.216*turn),-.086-.168*turn+.136*lift,.062*k*turn);
    c.feet[j].center.x=k*.112;c.feet[1-j].center.x=-k*.135;
    stepAlong(c.feet[j],ramp(.482,.732,u),.222,.083);
    auto& a=c.arms[j];auto& b=c.arms[1-j];
    equip(a,Item::Blade,.17+.83*grip-.12*hump(.143,.29,.31,.371,u),grip);
    V pose=curve(u,{{0,{.586,-1.248,.962}},{.129,{.795,-.181,.78}},{.22,{.472,1.049,.64}},
        {.282,{-.348,1.935,.536}},{.318,bind},{.394,bind},
        {.514,{-.619,1.899,.852}},{.588,{.129,1.46,.935}},{.683,{.884,.773,.931}},
        {.788,{1.026,-.163,.891}},{.922,{.455,-.498,.788}},{1.,{.119,-.389,.774}}});
    V angles=curve(u,{{0,{.51,.193,.099}},{.138,{.616,.126,.08}},{.221,{.624,.38,.226}},
        {.318,spin},{.394,spin},{.515,{.844,.105,.153}},{.596,{.629,.327,.228}},
        {.695,{.718,.778,.253}},{.818,{.574,.882,.279}},{1.,{.536,.334,.224}}});
    drawStroke(a,j,pose,angles);
    a.flex=.041;
    arc(b,1-j,.218+.586*lift,-1.116+.859*lift+.556*ready,.953-.293*lift-.181*ready,.59,.143-.52*lift,.052);
    b.fingers.amount=.203+.39*ready;b.fingers.spread=.69*lift;
    c.face.focus=.51*ready;c.face.close=.82*bell(time,.817,.032);
    Scene s=actScene(m,c,id,time);
    Frame stored=basePose(m,c);
    drawStroke(a,j,bind,spin);equip(a,Item::Blade);
    solveArm(stored,j,m.rest.side[j],a);
    const auto holstered=tool(stored.arms[j].hand);
    ToolFrame current=u<.372?holstered:tool(s.rig.arms[j].hand);
    s.props[0]={Thing::Sword,u<.372?-1:j,current,1,0.,0.};
    s.props[1]={Thing::Bracket,-1,holstered,1.,1.-ramp(.377,.5,u),0.};
    s.hit=grip;s.wave=lift;
    return s;
}
inline void bracket(Shapes& g,const ToolFrame& t,double latch){
    for(double z:{.184,.37}){
        g.box(t.offset(0,-.016,z),{.084,.008,.034},.357);
        for(double w:{-1.,1.}){
            double x=w*(.029+.018*(1.-latch));
            g.box(t.offset(x,.001,z),{.008,.029,.028},.695);
            g.box(t.offset(x-w*.004,.014,z),{.017,.006,.03},.711);
        }
    }
    g.box(t.offset(0,-.022,.277),{.028,.012,.256},.342);
}
struct DropBody{
    // World-space rigid body. Inertia is divided by mass. Contact impulses
    // include both the normal and a Coulomb-limited tangential component.
    V origin{},speed{},omega{};
    Q rot{};
    double com=.182;
    bool landed=false;
    V inverseInertia(V x)const{
        V local=rot.inverse()(x);return rot({local.x/.074,local.y/.075,local.z/.00137});
    }
    ToolFrame geometry()const{return toolAt(origin-rot.z()*com,rot);}
    void impulse(V offset,V direction,double magnitude){
        V value=direction*magnitude;
        speed=speed+value;omega=omega+inverseInertia(cross(offset,value));
    }
    double mass(V r,V n)const{return 1./(1.+dot(n,cross(inverseInertia(cross(r,n)),r)));}
    struct Sphere{V p;double radius;};
    static constexpr Sphere shell[]={{{0,0,-.109},.0196},{{0,0,.075},.021},
        {{.085,0,.073},.008},{{-.085,0,.073},.008},{{0,0,.806},.0036},
        {{.021,0,.158},.004},{{-.021,0,.158},.004},{{0,0,.31},.008}};
    void tick(double dt){
        auto turn=length(omega);
        if(turn>.000001)rot=(Q::about(omega,turn*dt)*rot).normalized();
        omega=omega*std::exp(-dt*.045);
        speed.z-=9.81*dt;origin=origin+speed*dt;
        for(int pass=0;pass<3;pass++)for(const auto& ball:shell){
            auto r=rot(ball.p-Z*com);r.z-=ball.radius;
            double height=origin.z+r.z;
            if(height>.00001)continue;
            landed=true;
            if(height<0.)origin.z-=height;
            V v=speed+cross(omega,r);
            if(v.z>=0)continue;
            double bounce=v.z<-.62?.205:0.;
            double j=mass(r,Z)*(-v.z)*(1.+bounce);
            impulse(r,Z,j);
            V slip=flat(speed+cross(omega,r));
            if(length(slip)<.0000001)continue;
            V n=unit(slip);
            impulse(r,n,-std::min(j*.63,length(slip)*mass(r,n)));
        }
        if(landed){
            omega=omega*std::exp(-dt*2.83);speed=speed*std::exp(-dt*.67);
        }
    }
};
inline Scene releasePose(const BodyAsset& m,double u){
    Intent c;stance(c,.62,1,.123);
    double lean=hump(.048,.34,.476,.839,u);
    double drop=ramp(.288,.367,u);
    c.chest=Q::orient(-.177-.246*lean,-.072-.244*lean);
    c.travel.y=.082*lean;c.travel.z-=.025*lean;
    c.head=Q::orient(.13+.293*lean,-.04-.53*hump(.076,.476,.792,.991,u));
    auto& a=c.arms[1];equip(a,Item::Blade,1.-.947*drop,1.-drop);
    a.fingers.spread=.86*drop;
    V guide=curve(u,{{0,{.326,-.348,.756}},{.197,{.861,-.051,.788}},{.342,{1.033,-.39,.891}},
                    {.527,{.836,-.53,.928}},{.764,{.535,-1.087,.912}},{1.,{.334,-1.27,.949}}});
    V twist=curve(u,{{0,{.47,.331,.203}},{.228,{.64,.279,.294}},
                    {.391,{.222,-.749,.211}},{.588,{.422,-.834,.045}},{1.,{.665,.06,.16}}});
    drawStroke(a,1,guide,twist);
    arc(c.arms[0],0,.255+.313*lean,-.879-.185*lean,.796,.57,.071,.09);
    c.face.close=.89*bell(u,.679,.036);
    Scene s=actScene(m,c,49,u);s.use(Thing::Sword,0,1);
    return s;
}
inline vector<Scene> makeDrop(const BodyAsset& m){
    int n=score[48].frames;
    vector<Scene> samples;
    constexpr int release=56;
    DropBody b;
    for(int i=0;i<n;i++){
        auto s=releasePose(m,double(i)/(n-1));
        if(i==release){
            auto& t=s.props[0].t;auto& before=samples.back().props[0].t;
            b.rot=attitude(t);
            b.origin=t.at(0,0,b.com);
            b.speed=(b.origin-before.at(0,0,b.com))*60.;
            auto dq=b.rot*attitude(before).inverse();b.omega=dq.v*(dq.w>0.?120.:-120.);
        }
        if(i>=release){
            if(i!=release)for(int q=0;q<16;q++)b.tick(1./960.);
            s.props[0]={Thing::Sword,-1,b.geometry(),1.,0.,0.};
            s.fall=b.landed?2.:1.;
        }
        s.track={.186,.239,0};
        samples.push_back(s);
    }
    return samples;
}
inline Scene magnet(const BodyAsset& m,int id,double u){
    static vector<Scene> drop[2];
    auto& library=drop[m.rest.female];
    if(library.empty())library=makeDrop(m);
    if(id==49)return library.at(std::lround(clamp(u)*(library.size()-1)));
    Intent c;stance(c,.68,1,.136);
    double aim=hump(.041,.294,.589,.902,u),fly=ramp(.264,.598,u),snap=ramp(.57,.631,u);
    c.chest=Q::orient(-.201-.21*aim,-.145-.217*aim+.233*bell(u,.66,.072));
    c.head=Q::orient(.131+.275*aim,-.096-.497*aim*(1.-fly));
    c.travel.y+=.098*aim-.048*bell(u,.686,.069);
    c.travel.z-=.051*aim;
    auto& a=c.arms[1];equip(a,Item::Blade,.091+.909*snap,snap);a.fingers.spread=.976*(1.-snap);
    V q=curve(u,{{0,{.511,-1.161,.929}},{.286,{1.047,-.253,.837}},{.58,{.775,-.178,.936}},
                           {.723,{.454,.117,.724}},{.887,{.123,-.224,.696}},{1.,{.083,-.393,.773}}});
    arc(a,1,q.x,q.y,q.z,.642,.51-.669*aim,.199);
    c.arms[0].goal={-.341,.394-.136*aim,-.677};
    c.face.focus=.568*aim;c.face.close=.915*bell(u,.722,.033);
    Scene s=actScene(m,c,id,u);
    double shock=bell(u,.671,.063)*ramp(.59,.615,u);
    if(shock>.0001){
        q.y-=.347*shock;q.z-=.316*shock;
        arc(a,1,q.x,q.y,q.z,.642+.15*shock,.51-.669*aim,.199);
        solveArm(s.rig,1,m.rest.side[1],a);
    }
    auto rest=library.back().props[0].t,active=tool(s.rig.arms[1].hand);
    V p=mix(rest.p,active.p,fly);
    double arcHeight=std::sin(fly*pi);
    p=p+V{.072,.128,.295}*arcHeight;
    Q q0=attitude(rest),q1=attitude(active);
    Q roll=Q::about(Y,.901*arcHeight);
    Q attitudeWorld=roll*mix(q0,q1,fly);
    s.props[0]={Thing::Sword,u>=.598?1:-1,toolAt(p,attitudeWorld),1.,0.,0.};
    s.wave=hump(.139,.382,.577,.757,u);s.hit=snap;
    s.track={.186,.239,0};
    return s;
}
}
