#pragma once
#include "People/Resident.h"
#include "Play/Draw.h"

namespace ain::people {
// foot is the original market mark. Keep yaw fixed to the stall, including
// when the viewer moves. Props append to a model cleared by the caller.
inline void trade(Cast& library,Person& person,ain::play::Model& props,int shop,int variant,V foot,double yaw,double time,bool detailed){
    person.clear();
    if(!library.valid)return;
    const bool smith=shop==2;
    const double scale=variant==1?.94:variant==2?1.034:1.;
    const auto basis=axes(yaw);
    const V rightward=basis.x,ahead=basis.y;
    const double cycle=time*(smith?.69:.205)+shop*.31;
    const double phase=cycle-std::floor(cycle);
    const double offer=.5-.5*std::cos(2*pi*phase);
    const double stroke=smooth((phase-.10)/.57)*(1.-smooth((phase-.67)/.24));
    const Motion clip=smith?Motion::Idle:Motion::Talk;
    auto p=library.clips.sample(clip,.28+.24*offer,foot,yaw,scale);
    V centre=foot+ahead*((.364+.074*offer)*scale)+Z*((1.14+.103*offer)*scale);
    V target=smith?foot+rightward*.117+ahead*.425+Z*.954:centre+Z*.13;
    const double attention=smith?0.:smooth((offer-.08)/.45);
    V customer=foot+ahead*4.24+rightward*.6+Z*1.57;
    V gaze=target+(customer-target)*attention;
    p.skull=axes(yaw+.133*attention,smith?-.34:-.32*(1.-attention));
    p.eyes=p.head+p.skull.world({0,.069,.081})*scale;
    p.crown=p.eyes+p.skull.world({0,-.08,.106})*scale;
    // Preserve both lengths from the sampled skeleton, with the elbow
    // pointing out and down. Wrist is the constraint, not the elbow.
    auto reach=[&](int j,V wrist,V fingers,V palm){
        V shoulder=p.shoulder[j],dir=unit(wrist-shoulder);
        double a=length(p.elbow[j]-shoulder),b=length(p.wrist[j]-p.elbow[j]),d=length(wrist-shoulder);
        double along=(a*a-b*b+d*d)/(2*d);
        V pole=rightward*(j?.53:-.53)-Z;
        p.elbow[j]=shoulder+dir*along+unit(pole-dir*dot(dir,pole))*std::sqrt(std::max(0.,a*a-along*along));
        p.wrist[j]=wrist;p.fingers[j]=fingers;p.palm[j]=palm;
    };
    if(smith){
        reach(1,target+Z*(.168+.164*stroke)+rightward*.028-ahead*.067,ahead,-rightward);
    }else for(int j=0;j<2;j++){
        double sign=j?1.:-1.;
        reach(j,centre+rightward*(sign*.118)-ahead*.077,unit(ahead-rightward*(sign*.38)),Z);
    }
    library.compose(person,p,variant,time,detailed,smith?Tool::Sword:Tool::Palm,1,smith?.02:.14+.45*attention,-1.,&gaze);
    auto& g=props;
    const double oak=shade(dye::Wood,.55),iron=shade(dye::Iron,.64),gold=shade(dye::Brass,.78);
    if(smith){
        // Solve the tool from the closed fist; the die bottoms out on
        // the blank. The base, billet and cutting face share one datum.
        Weapon::Contact grip;
        if(!Weapon::palm(person.fingers[1],1,grip))return;
        person.prop=Weapon{};
        V handle=grip.p+ahead*.005,base=handle-Z*.158019;
        // Relax the grip before fitting skin to the cylindrical handle.
        auto& mesh=person.parts[Hands];mesh.clear();
        for(int j=0;j<2;j++){
            auto bones=library.handRig(variant,j).script(handrig::Pose::Staff,Cast::source(p.wrist[j]),
                Cast::source(p.fingers[j]),Cast::source(p.palm[j]),j?.79f:.24f);
            auto& f=person.fingers[j];
            for(int k=0;k<21;k++)f.joints[k]=Cast::game(bones[k]);
            f.tip=f.joints[8];f.grasp.p=(f.tip+f.joints[4])*.5;
            library.palmMesh(mesh,j,bones,p.elbow[j],0.,variant);
        }
        for(auto& v:mesh.vertices){
            V d=flat(v.position-handle);
            if(std::abs(v.position.z-handle.z)>.084||length(d)>=.014)continue;
            V normal=unit(d);
            v.position=v.position+normal*(.014-length(d));
            v.normal=unit(v.normal-normal*.5);
        }
        V stock=foot+rightward*.117+ahead*.425;
        auto block=[&](double z,V half,double color){
            g.box({stock+Z*z,basis},half,color,{},0,.009);
        };
        g.line(stock,stock+Z*.705,.204,.172,oak,16);
        for(double z:{.064,.639})g.line(stock+Z*z,stock+Z*(z+.038),.211-.045*z,.209-.045*z,iron,16);
        block(.736,{.204,.146,.031},iron);
        block(.814,{.113,.091,.047},iron);
        block(.897,{.256,.126,.036},shade(dye::Steel,.53));
        block(.9435,{.174,.057,.0105},gold);
        g.line(base,handle+Z*.125,.0128,.0128,oak,18);
        g.line(base,base+Z*.055,.033,.024,iron,16);
        g.line(handle+Z*.102,handle+Z*.128,.024,.024,iron,14);
        return;
    }
    // Use fully extended palms instead of the default relaxed curl.
    Mesh& hands=person.parts[Hands];hands.clear();
    double support=-1.;
    for(int j=0;j<2;j++){
        auto joints=library.handRig(variant,j).script(handrig::Pose::Open,Cast::source(p.wrist[j]),Cast::source(p.fingers[j]),Cast::source(Z));
        auto& f=person.fingers[j];
        for(int k=0;k<21;k++)f.joints[k]=Cast::game(joints[k]);
        f.tip=f.joints[8];f.grasp.p=(f.tip+f.joints[4])*.5;
        library.palmMesh(hands,j,joints,p.elbow[j],0.,variant);
    }
    for(auto& v:hands.vertices){
        V delta=v.position-centre;
        if(length(flat(delta))<.187)support=std::max(support,delta.z);
    }
    centre=centre+Z*support;
    const int n=detailed?36:18;
    auto disk=[&](double a,double b,double r,double s,double color){
        g.line(centre+Z*a,centre+Z*b,r,s,color,n);
    };
    disk(0,.016,.187,.19,oak);
    disk(.006,.011,.19,.191,gold);
    if(shop==1){
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            V c=centre+rightward*(i*.095)+ahead*(j*.093)+Z*.061;
            g.ball(c,{.046,.046,.045},shade((i==j)?dye::Orange:dye::AppleSkin,.65+.08*i),14,10);
            g.line(c+Z*.041,c+Z*.055+rightward*.005,.003,oak);
        }
        return;
    }
    // Revolve a continuous hollow profile with an actual lip and foot.
    const double clay=shade(dye::Terra,.77),glaze=shade(dye::Blue,.59);
    struct Ring{double r,z,c;};
    Ring rings[]={{.062,.016,clay},{.065,.028,glaze},{.062,.034,clay},{.094,.072,clay},
        {.104,.111,gold},{.105,.116,glaze},{.105,.142,gold},{.104,.147,clay},
        {.093,.17,clay},{.057,.197,clay},{.055,.226,glaze},{.065,.232,glaze},
        {.065,.241,gold},{.055,.241,clay},{.046,.224,clay},{.048,.19,clay},
        {.089,.152,clay},{.093,.108,clay},{.054,.036,clay}};
    auto point=[&](Ring r,int i){return centre+radial(2*pi*i/n)*r.r+Z*r.z;};
    for(size_t k=1;k<sizeof(rings)/sizeof(*rings);k++)for(int i=0;i<n;i++){
        auto a=rings[k-1],b=rings[k];
        g.quad(point(a,i),point(a,i+1),point(b,i+1),point(b,i),a.c);
    }
    disk(.016,.036,.062,.054,clay);
}
}
