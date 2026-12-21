#pragma once
#include "Equipment.h"
#include "People/Motion.h"
namespace rehearsal {
// Each roll is a sequence of compressed poses. Its root motion comes from
// the support surface of the actual skinned mesh, not a rotating camera.
inline void translate(Frame& f,V d){
    for(auto t:{&f.root,&f.abdomen,&f.ribs,&f.chest,&f.neck,&f.head})t->p=t->p+d;
    for(auto v:{&f.skull,&f.pelvis,&f.sight,&f.sternum,&f.nape,&f.mouth})*v=*v+d;
    for(auto& a:f.arms) {
        a.collar.p=a.collar.p+d;
        for(auto w:{&a.chain.a,&a.chain.m,&a.chain.b,&a.hand.wrist,&a.hand.grasp})*w=*w+d;
    }
    for(auto& l:f.legs){
        l.foot.p=l.foot.p+d;
        for(auto v:{&l.chain.a,&l.chain.m,&l.chain.b})*v=*v+d;
    }
}
inline const ain::people::MotionLibrary& referenceRoll(){
    static ain::people::MotionLibrary clips;
    if(!clips.ready){
        std::ifstream in("../clips/Roll.bin",std::ios::binary);
        vector<char> data((std::istreambuf_iterator<char>(in)),{});
        ok(clips.load(data.data(),data.size()),"project roll track");
    }
    return clips;
}
inline Frame coil(const BodyAsset& m,int id,double u){
    int side=id==53?-1:1;
    bool lateral=id==53||id==54;
    const auto& r=m.rest;
    double steer=lateral?side*pi*.5*hump(.0,.276,.712,.989,u):0.;
    if(id==53)steer=-pi*.5*hump(.116,.519,.619,.914,u);
    auto guide=referenceRoll().roll(u,{},steer,r.scale,id==53);
    const double fold=hump(.064,.269,.68,.907,u),contact=hump(.187,.337,.472,.688,u);
    const bool back=id==55;
    double shift=hump(.22,.431,.544,.765,u)*side;
    const double alpha=curve(u,{{0.,{-.02,.216,.059}},{.137,{.137,.664,.388}},{.246,{.527,1.096,.696}},
          {.341,{1.399,2.132,2.831}},{.421,{2.577,3.078,4.17}},{.53,{3.835,4.439,5.416}},
          {.618,{4.99,5.464,5.98}},{.69,{5.82,6.394,6.51}},{.771,{6.242,6.951,6.708}},
          {.899,{6.39,6.707,6.436}},{1.,{twopi-.02,twopi+.216,twopi+.059}}}).x;
    const double spine=curve(u,{{0.,{.236,.079,.0}},{.157,{.491,.237,0}},{.251,{.737,.421,0}},
          {.337,{.738,1.399,0}},{.422,{.736,1.806,0}},{.511,{.617,1.529,0}},
          {.618,{.474,.99,0}},{.69,{.605,.75,0}},{.779,{.701,.502,0}},{1.,{.236,.079,0}}}).x;
    double tuck=curve(u,{{0.,{.079,0,0}},{.159,{.237,0,0}},{.251,{.593,0,0}},{.34,{1.466,0,0}},
          {.422,{1.879,0,0}},{.511,{1.529,0,0}},{.618,{.99,0,0}},{.69,{.75,0,0}},
          {.779,{.502,0,0}},{1.,{.079,0,0}}}).x;
    double protect=hump(.293,.401,.484,.603,u);
    double tilt=((lateral?.408:.353)*shift+side*.759*protect)*(.053+.947*ramp(.331,.437,u));
    tuck+=.623*protect+(id==53?.279:lateral?.127:0.)*bell(u,.418,.047);
    Q base=Q::orient(steer);
    auto tiltBody=[&](double rotation,double bank,double yaw){
        return base*Q::about(X,-rotation)*Q::orient(yaw,0.,bank);
    };
    double drive=id==53?bell(u,.216,.101)*(1.-.934*ramp(.228,.318,u)):0.;
    auto pelvis=tiltBody(alpha,.15*shift+.517*drive,.086*shift+.13*drive);
    auto chest=tiltBody(alpha+spine,tilt+.415*drive,.36*shift-.254*drive);
    auto head=tiltBody(alpha+tuck,-.11*shift,.36*shift);
    Frame f;torso(r,f,{},pelvis,chest,head);
    f.face.focus=.396*fold;f.face.close=.92*hump(.311,.37,.492,.567,u);
    for(int j:{0,1}){
        double k=sign(j);
        auto& l=f.legs[j];auto& bone=r.side[j];double lead=k*side;
        double guideFlex=angle(guide.knee[j]-guide.thigh[j],guide.ankle[j]-guide.knee[j]);
        V q=curve(u,{{0.,{.371,.669,.0}},{.151,{1.061,1.808,0}},
            {.238,{1.527,2.16,0}},{.32,{.968,1.284,-.486}},
            {.402,{.868,1.236,-.312}},{.526,{1.386,1.593,-.264}},
            {.631,{1.657,1.998,-.324}},{.708,{1.73,2.292,-.141}},
            {.783,{1.556,2.26,.04}},{.926,{.65,1.081,0}},{1.,{.371,.669,0}}});
        double bend=clamp(mix(q.y,guideFlex,.175*fold)+.173*lead*contact,.105,2.396);
        double wrap=hump(.205,.312,.343,.46,u);
        double tight=hump(.317,.446,.516,.611,u);
        double hipAngle=q.x-.13*lead*contact+lead*(.125*(1.-fold));
        hipAngle=mix(hipAngle,std::min(2.245,alpha+1.076)+.029*lead,wrap);
        bend=mix(bend,2.339-.016*lead,wrap);
        hipAngle+=.207*tight;
        bend+=.267*tight;
        if(id==53){bend=mix(bend,1.871,.48*tight);hipAngle+=.109*lead*tight;}
        if(id==53){hipAngle+=.141*lead*drive;bend=clamp(bend+.179*lead*drive,.115,2.41);}
        Q thigh=pelvis*Q::about(Y,-k*(.099+.091*fold))*Q::about(X,hipAngle);
        Q calf=thigh*Q::about(X,-bend);
        Q shoe=calf*Q::about(X,.337+.26*fold+q.z)*Q::orient(k*.122);
        auto& a=l.chain;
        a.a=f.root(bone.hip);a.m=a.a-thigh.z()*bone.thigh;a.b=a.m-calf.z()*bone.shin;
        orientLeg(l,bone,thigh.x());
        auto flat=base*Q::orient(k*.14);
        shoe=mix(flat,shoe,hump(.211,.38,.667,.798,u));
        l.foot=Xform::anchor(bone.ankle,a.b,shoe);l.planted=false;
        ArmAim arm;
        V target=curve(u,{{0.,{.242,-.68,.792}},{.127,{.244,-.396,.823}},
            {.232,{.132,.026,.91}},{.307,{.0,.073,.933}},{.389,{.069,.255,.759}},
            {.462,{-.324,.119,.619}},{.55,{-.26,.061,.587}},{.63,{.151,.0,.863}},
            {.73,{.19,.214,.935}},{.85,{.291,-.28,.811}},{1.,{.242,-.68,.792}}});
        arc(arm,j,target.x-.146*contact*lead,target.y+.14*lead*contact,target.z,
            .63+.338*contact,-.239-.737*hump(.156,.304,.334,.448,u),.042,-.18*contact);
        if(back){
            double brace=hump(.272,.354,.438,.522,u);
            arm.goal=mix(arm.goal,V{k*.372,.496,.621},brace);
            arm.pole=mix(arm.pole,{k*.912,-.448,-.194},brace);
            arm.twist-=.269*brace;arm.flex-=.25*brace;
        }
        arm.fingers.amount=.24+.293*hump(.318,.447,.53,.612,u);
        if(back)arm.fingers.amount*=1.-.884*hump(.236,.33,.481,.544,u);
        arm.fingers.spread=.73*fold;
        solveArm(f,j,bone,arm);
    }
    double landing=hump(.202,.306,back?.393:.356,back?.472:.452,u);
    if(landing>.00001){
        auto nearS=std::min(f.arms[0].chain.a.z,f.arms[1].chain.a.z);
        double wristPlane=nearS-(back?.33:.338)*(r.female?.855:1.);
        for(int j:{0,1}){
            auto& a=f.arms[j];auto& bone=r.side[j];
            auto g=a.hand.fingers;
            double k=sign(j);
            double weight=landing;
            const V fwd=base.y(),outer=base.x()*k;
            auto pos=a.chain.a;
            double reach=(.225-.033*ramp(.299,.39,u))*(r.female?.889:1.);
            V near=pos+fwd*reach+outer*.064;
            near.z=wristPlane;
            V target=mix(a.chain.b,near,weight);
            auto dir=safe(target-pos,fwd);
            V old=safe(reject(a.chain.m-pos,dir),-fwd);
            V pole=safe(reject(-fwd+outer*.526,dir),-fwd);
            V guide0=safe(mix(old,pole,weight),pole);
            a.chain=solve(pos,target,bone.upper,bone.lower,guide0,7.*deg,140.*deg);
            V forearm=unit(a.chain.b-a.chain.m);
            V pivot=safe(cross(a.chain.m-a.chain.a,forearm)*k,Z);
            V sky=unit(reject(Z,forearm));
            auto twist=k*signedAngle(pivot,sky,forearm);
            g.item=Item::Plant;g.match=weight;
            g.amount=mix(g.amount,.0,weight);
            g.spread=mix(g.spread,.96,weight);
            hold(a,j,bone,g,mix(a.twist,twist,weight),a.flex*(1.-weight),a.ulnar*(1.-weight));
            auto& h=a.hand;
            V f0=safe(flat(forearm),fwd);
            Q surface=Q::basis(k*f0,cross(Z,k*f0),Z);
            auto max=turnAngle(surface,h.attitude);
            h.attitude=mix(h.attitude,surface,weight*std::min(1.,.842/std::max(max,.0001)));
            h.frameF=h.attitude.x()*k;h.thumb=h.attitude.y();h.down=-h.attitude.z();
            h.axis=h.thumb;h.edge=h.frameF;
            h.grasp=h.at(.0343*bone.handScale,0,.0125*bone.handScale+.012);
        }
    }
    return f;
}
inline void transferArm(Frame& pose,const Frame& a,const Frame& b,const Rest& rest,int j,double t){
    auto& lower=pose.arms[j];auto& bone=rest.side[j];
    auto& u=a.arms[j];auto& v=b.arms[j];int k=sign(j);
    auto bendFrame=[](const Arm& arm){
        V axis=unit(arm.chain.m-arm.chain.a);
        V normal=unit(cross(axis,arm.chain.b-arm.chain.m));
        return Q::basis(axis,cross(normal,axis),normal);
    };
    auto localPalm=[&](const Arm& arm){
        V fore=unit(arm.chain.b-arm.chain.m);
        return limbBasis(fore,bendFrame(arm).z()*k,j).inverse()*arm.hand.attitude;
    };
    auto base=mix(bendFrame(u),bendFrame(v),t);
    V upper=base.x(),fore=Q::about(base.z(),mix(u.chain.flexion(),v.chain.flexion(),t))(upper);
    lower.chain.m=lower.chain.a+upper*bone.upper;
    lower.chain.b=lower.chain.m+fore*bone.lower;
    Fingers g;
    g.item=Item::Plant;g.match=1.-ramp(.09,.84,t);
    g.amount=mix(u.hand.fingers.amount,v.hand.fingers.amount,t);
    g.spread=mix(u.hand.fingers.spread,v.hand.fingers.spread,t);
    hold(lower,j,bone,g,mix(u.twist,v.twist,t),mix(u.flex,v.flex,t),mix(u.ulnar,v.ulnar,t));
    auto& h=lower.hand;
    h.attitude=limbBasis(fore,base.z()*k,j)*mix(localPalm(u),localPalm(v),t);
    h.frameF=h.attitude.x()*k;h.thumb=h.attitude.y();h.down=-h.attitude.z();
    h.axis=h.thumb;h.edge=h.frameF;h.grasp=h.at(.0343*bone.handScale,0,.0125*bone.handScale+.012);
}
inline vector<Scene> rollSequence(const BodyAsset& m,int id){
    bool backward=id==55;
    auto count=score[id-1].frames;
    vector<Scene> result(count);
    Skin temp(m);
    double transfer=backward?.374:.355;
    double transferEnd=backward?.523:.506;
    Frame planted=coil(m,id,transfer),folded=coil(m,id,transferEnd);
    vector<V> old(m.raw.points.size());
    V at{};double lastHeight=0.;
    for(int i=0;i<count;i++){
        double play=i/double(count-1);
        double u=curve(play,{{0,{}},{.215,{.244,0,0}},{.298,{.306,0,0}},{.376,{.357,0,0}},
            {.476,{.453,0,0}},{.575,{.565,0,0}},{.7,{.733,0,0}},{.865,{.88,0,0}},{1.,{1,0,0}}}).x;auto& s=result[backward?count-1-i:i];
        s.id=id;s.phase=backward?1.-play:play;s.time=s.phase*(count-1)/60.;
        if(id!=54){
            u=curve(play,{{0,{}},{.173,{.219,0,0}},{.269,{.289,0,0}},{.327,{.333,0,0}},
                {.391,{.359,0,0}},{.45,{.389,0,0}},{.548,{.475,0,0}},{.652,{.613,0,0}},
                {.786,{.79,0,0}},{1.,{1.,0,0}}}).x;
        }
        auto& f=s.rig;
        f=coil(m,id,u);
        if(u>transfer&&u<transferEnd){
            double phase=ramp(transfer,transferEnd,u);
            if(backward)phase=phase*phase*(.46+.54*phase);
            for(int j:{0,1})transferArm(f,planted,folded,m.rest,j,phase);
        }
        temp.update(f);
        double low=100;
        unsigned n=unsigned(m.rest.female?m.hairBegin:m.raw.points.size());
        for(unsigned k=0;k<n;k++)low=std::min(low,double(temp.result.points[k].z));
        // The seated belt has a non-zero thickness as the hips rock back.
        if(u>.423&&u<.785)for(int k=0;k<28;k++){
            double a=k*twopi/28.;
            const auto waist=f.pelvis+f.root.r({(m.rest.female?.156:.166)*std::sin(a),
                .002+.122*std::cos(a),(m.rest.female?.114:.104)-.008*std::cos(a)});
            low=std::min(low,waist.z-.014);
        }
        if(i){
            V sum{};double total=0;
            for(unsigned k=0;k<n;k++){
                const V p=rgbpos(temp.result.points[k]);double depth=(p.z-low+old[k].z-lastHeight)*.5;
                if(depth>.055)continue;
                double weight=square(1.-depth/.055);
                sum=sum+flat(old[k]-p)*weight;total+=weight;
            }
            if(total>.001)at=at+clampLength(sum/total,.119);
        }
        for(unsigned k=0;k<n;k++)old[k]=rgbpos(temp.result.points[k]);
        lastHeight=low;
        translate(f,at+Z*(.0009-low));
        for(int j:{0,1}){
            double minZ=20.;
            for(auto vert:m.feet[j])minZ=std::min(minZ,f.legs[j].foot(rgbpos(m.raw.points[vert])).z);
            f.legs[j].planted=minZ<.0015;
        }
        if(i){
            auto& before=result[backward?count-i:i-1].rig;
            for(int j:{0,1})if(before.legs[j].planted&&f.legs[j].planted&&turnAngle(before.legs[j].foot.r,f.legs[j].foot.r)<1.e-5){
                V shift=flat(before.legs[j].foot.p-f.legs[j].foot.p);
                at=at+shift;translate(f,shift);break;
            }
        }
        if(i>0){
            auto& previous=result[backward?count-i:i-1].rig;
            for(int j:{0,1}){
                auto& l=f.legs[j];auto& oldLeg=previous.legs[j];
                if(!l.planted||!oldLeg.planted||turnAngle(l.foot.r,oldLeg.foot.r)>.00012)continue;
                V correction=flat(oldLeg.foot.p-l.foot.p);
                if(length(correction)<.0002||length(correction)>.038)continue;
                auto& b=m.rest.side[j];auto& a=l.chain;
                V hinge=a.m-a.a;
                a=solve(a.a,a.b+correction,b.thigh,b.shin,hinge,.56*deg,141.*deg);
                l.foot.p=a.b-l.foot.r(b.ankle);
                orientLeg(l,b,l.thigh.x());
            }
        }
        s.fall=hump(.143,.303,.776,.982,u);
    }
    auto origin=flat(result.front().rig.pelvis);
    for(auto& s:result)translate(s.rig,-origin);
    for(int i=0;i<count;i++){
        V center{};double weights=0.;
        for(int j=-21;j<=21;j++){
            double w=std::exp(-square(j/12.));
            center=center+flat(result[std::clamp(i+j,0,count-1)].rig.pelvis)*w;weights+=w;
        }
        result[i].track=center/weights;
    }
    return result;
}
inline Scene turnover(const BodyAsset& body,int id,double time){
    static std::map<int,vector<Scene>> cache;
    auto& reel=cache[id*2+body.rest.female];if(reel.empty())reel=rollSequence(body,id);
    return reel.at(size_t(std::lround(clamp(time)*(reel.size()-1))));
}
}
