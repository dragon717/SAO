#pragma once
#include "Draw.h"
#include <cstring>
#include <utility>

namespace ain::play::avatar {
// All dimensions in metres, in the pelvis frame. Elliptical sections are
// offset at the calf, heel, jaw and scapula so joints retain their volume.
struct Cut { double z,x,y,offset=0; };
inline void shell(Model& g,Pose f,std::initializer_list<Cut> cuts,double tone,int n=14){
    auto at=[&](Cut c,int i){double a=2*pi*i/n;return f.at({c.x*std::cos(a),c.offset+c.y*std::sin(a),c.z});};
    auto first=cuts.begin(),last=cuts.end()-1;
    for(int i=0;i<n;i++){
        for(auto k=first;k!=last;k++)
            g.quad(at(*k,i),at(*k,i+1),at(k[1],i+1),at(k[1],i),tone);
        g.tri(f.at({0,first->offset,first->z}),at(*first,i+1),at(*first,i),tone);
        g.tri(f.at({0,last->offset,last->z}),at(*last,i),at(*last,i+1),tone);
    }
}
inline Pose along(V base,V top,V guide=X){
    V z=unit(top-base),y=unit(cross(z,guide));
    if(length(y)<.8)y=unit(cross(z,Y));
    return {base,{cross(y,z),y,z}};
}
inline V hinge(V a,V b,V pole,double upper,double lower){
    V d=b-a,u=unit(d),v=unit(pole-u*dot(u,pole));
    if(length(v)<.8)v=unit(cross(u,X));
    double l=std::max(.01,length(d)),x=(upper*upper-lower*lower+l*l)/(2*l);
    return a+u*x+v*std::sqrt(std::max(0.,upper*upper-x*x));
}
struct Gesture {
    double spin=0,lean=0,twist=0,side=0,down=0,rise=0,reach=0,wrist=0,elevation=0;
    double fold=0,roll=0,pitch=0,drive=0,trail=0,step=0;
    Gesture(int move,double t,double travel,double hand){
        double a=smooth(t/.21)*(1-smooth((t-.71)/.29));
        double cut=smooth((t-.23)/.43),beat=std::sin(pi*cut);
        double take=smooth((t-.13)/.68);
        double effort=sat(std::abs(travel)/2.3);
        double snap=std::sin(pi*smooth((t-.52)/.37));
        double s=1.-2.*cut;
        drive=a;
        lean=.08*a;down=.083*a;reach=.24+.23*a;
        wrist=.39+.96*a*s;elevation=.44-.38*a;
        twist=hand*a*.42*s;trail=a*(.08+.23*effort);
        step=hand*(.059+.126*a);
        switch(move){
        case 1: spin=hand*2*pi*take;rise=.18*std::sin(pi*take);side=-hand*.22*beat;
            wrist=.39+1.05*a;elevation+=.32*std::sin(4*pi*t)*a;break;
        case 2: lean=a*(-.16+.59*cut);twist=hand*a*(.65-1.05*cut);
            wrist=.39*(1-a)+a*(1.24*(1-cut)+.025);reach+=a*(.14*cut-.19*(1-cut));
            elevation=.44*(1-a)+a*(.42-.427*cut);down+=.107*a*cut;step+=hand*.136*a*cut;break;
        case 3: rise=1.14*std::sin(pi*take);down+=.17*snap;lean+=.42*snap;
            elevation=.44+a*(1.13-2.19*smooth((t-.45)/.27));wrist=.39-.31*a;
            step+=hand*.11*beat;break;
        case 4: down+=.225*snap;lean+=.51*snap;twist*=.48;
            elevation=.44+a*(1.09-2.22*cut);wrist=.39-.29*a;break;
        case 5: side=-hand*.245*beat;twist*=1.57;elevation+=a*(.69-1.22*cut);
            wrist+=.34*a*s;down+=.083*beat;break;
        case 6: twist=hand*.59*a*std::cos(3*pi*t);wrist=.39+1.23*a*std::cos(3*pi*t);
            elevation=.44+a*(-.36+.44*std::sin(3*pi*t));side=.17*hand*a*std::sin(3*pi*t);break;
        case 7: down+=.12*a*(1-cut);rise=.29*beat;lean-=.21*beat;
            elevation=.44+a*(-.84+1.66*cut);wrist=.39+a*(.26-.91*cut);break;
        case 8:case 9:case 10:{
            double flip=smooth((t-.115)/.76),dir=move==8?-1.:1.;
            fold=smooth(t/.27)*(1.-smooth((t-.71)/.29));
            double air=std::sin(pi*flip);
            down=.48*fold;step=hand*.059*(1-fold);lean=fold*(move==10?1.24:.61);
            twist=.19*hand*fold;
            if(move==10)pitch=-2*pi*flip;
            else roll=-dir*2*pi*flip;
            rise=(move==10?.038:.23+.17*effort)*air;
            trail=.085*fold;break;
        }
        case 11: lean=-.41*beat+.33*snap;side=hand*(.31*beat-.14*snap);
            down=.14*beat+.15*snap;step+=.096*hand*snap;wrist=.39+.94*beat;reach-=.19*a;break;
        default:break;
        }
    }
};

// FieldSwordsman.bin is generated from the project's own GLB by convert.py.
// Call load on the game thread before starting the renderer. Input bytes
// may be released immediately. Invalid data leaves the last good rig intact.
struct Point {float p[3];uint8_t bones[4];float weights[4];uint32_t mantle;};
struct Face {uint16_t a,b,c,surface;};
static_assert(sizeof(Point)==36 && sizeof(Face)==8);
struct MorphDelta {uint16_t vertex,key;float x,y,z;};
struct FaceFrame {uint8_t weight[52];};
struct BodyFrame {int16_t rotation[20][4];};
template<class T> struct Clip {
    float duration=0;
    std::vector<T> frames;
    double position(double seconds)const{
        return std::fmod(std::max(0.,seconds),duration)/duration*(frames.size()-1);
    }
};
struct Rig {
    std::vector<MorphDelta> deltas;
    Clip<FaceFrame> neutral,happy;
    Clip<BodyFrame> idle,walk,run;
    std::array<V,53> rest{};
    std::array<Pigment,64> palette{};
    std::vector<Point> points;
    std::vector<Face> faces;
};
inline Rig& source(){static Rig asset;return asset;}
inline bool load(const void* bytes,size_t size){
    if(!bytes||size<16)return false;
    bool animated=std::memcmp(bytes,"FS02",4)==0;
    if(!animated && std::memcmp(bytes,"FS01",4))return false;
    const auto* data=static_cast<const uint8_t*>(bytes)+4;
    auto copy=[&](void* out,size_t count){std::memcpy(out,data,count);data+=count;};
    uint32_t n[3];copy(n,sizeof n);
    if(!n[0]||n[0]>65535||!n[1]||n[1]>200000||n[2]!=53 ||
       size<16+53*12+64*20+n[0]*sizeof(Point)+n[1]*sizeof(Face))return false;
    Rig asset;
    for(auto& p:asset.rest){float v[3];copy(v,sizeof v);p={v[0],v[1],v[2]};if(!(length(p)<4))return false;}
    for(auto& p:asset.palette){float v[5];copy(v,sizeof v);for(float c:v)if(!(c>=0 && c<=1))return false;
        p={v[0],v[1],v[2],v[3],v[4]};}
    asset.points.resize(n[0]);asset.faces.resize(n[1]);
    copy(asset.points.data(),n[0]*sizeof(Point));copy(asset.faces.data(),n[1]*sizeof(Face));
    for(const auto& p:asset.points){
        double sum=0;
        for(float x:p.p)if(!(std::abs(x)<4))return false;
        for(int j=0;j<4;j++){if(p.bones[j]>=53 || !(p.weights[j]>=0))return false;sum+=p.weights[j];}
        if(std::abs(sum-1)>.001)return false;
    }
    for(const auto& a:asset.faces)if(a.surface>=64 || std::max({a.a,a.b,a.c})>=n[0])return false;
    const auto* end=static_cast<const uint8_t*>(bytes)+size;
    if(animated){
        if(end-data<4)return false;
        uint32_t count;copy(&count,4);
        if(count>200000 || size_t(end-data)<count*sizeof(MorphDelta))return false;
        asset.deltas.resize(count);copy(asset.deltas.data(),count*sizeof(MorphDelta));
        for(auto& d:asset.deltas)if(d.vertex>=n[0] || d.key>=52 ||
            !(std::abs(d.x)+std::abs(d.y)+std::abs(d.z)<1.))return false;
        auto readClip=[&](auto& clip){
            if(end-data<8)return false;
            uint32_t frames;copy(&frames,4);copy(&clip.duration,4);
            size_t amount=frames*sizeof(clip.frames[0]);
            if(frames<2||frames>20000||!(clip.duration>.001f && clip.duration<1000.f)||size_t(end-data)<amount)return false;
            clip.frames.resize(frames);copy(clip.frames.data(),amount);return true;
        };
        if(!readClip(asset.neutral)||!readClip(asset.happy)||!readClip(asset.idle)||!readClip(asset.walk)||!readClip(asset.run))return false;
    }
    if(end!=data)return false;
    source()=std::move(asset);return true;
}
inline Pigment material(int id){return id>=128 && id<192?source().palette[id-128]:pigment(id);}
inline Basis swingTo(V initial,V goal){
    V a=unit(initial),b=unit(goal),v=cross(a,b);double c=dot(a,b);
    if(c<-.999999){V p=unit(cross(a,std::abs(a.z)<.8?Z:X));
        auto turnHalf=[&](V u){return p*(2*dot(u,p))-u;};return {turnHalf(X),turnHalf(Y),turnHalf(Z)};}
    auto rotate=[&](V u){return u+cross(v,u)+cross(v,cross(v,u))/(1+c);};
    return {rotate(X),rotate(Y),rotate(Z)};
}
inline std::array<double,52> expressions(const Rig& rig,double time,double emotion){
    std::array<double,52> result{};
    auto add=[&](const Clip<FaceFrame>& clip,double factor){
        if(!factor || clip.frames.empty())return;
        double f=clip.position(time);size_t i=std::min(size_t(f),clip.frames.size()-2);
        double u=f-i;
        for(size_t j=0;j<result.size();++j)
            result[j]+=factor*((1-u)*clip.frames[i].weight[j]+u*clip.frames[i+1].weight[j])/255.;
    };
    add(rig.neutral,1.-sat(emotion));add(rig.happy,sat(emotion));return result;
}
inline Basis rotationAt(const Clip<BodyFrame>& clip,int bone,double time){
    double f=clip.position(time);size_t i=std::min(size_t(f),clip.frames.size()-2);
    auto a=clip.frames[i].rotation[bone],b=clip.frames[i+1].rotation[bone];
    double dotQ=0;for(int j=0;j<4;j++)dotQ+=double(a[j])*b[j];
    double q[4],norm=0;
    for(int j=0;j<4;j++){q[j]=a[j]*(1-(f-i))+b[j]*(dotQ<0?-1:1)*(f-i);norm+=q[j]*q[j];}
    if(norm<1.)return {};
    V v{q[0],q[1],q[2]};
    auto rotate=[&](V x){return x+(cross(v,x)*q[3]+cross(v,cross(v,x)))*(2./norm);};
    return {rotate(X),rotate(Y),rotate(Z)};
}
inline Basis mixed(Basis a,Basis b,double u){
    V x=unit(a.x*(1-u)+b.x*u),z=unit(cross(x,a.y*(1-u)+b.y*u));
    if(length(z)<.9)return u<.5?a:b;
    return {x,cross(z,x),z};
}
// worldTime is simulation time in seconds. expression blends neutral to
// HappyB. speed is ground speed in m/s. A supplied action takes priority.
inline void draw(Model& g,V foot,double yaw,int move,double t,double travel,Tool tool,int dominant,
                 double worldTime,double expression,double speed=0.){

    using namespace dye;
    const auto& rig=source();if(rig.points.empty())return;
    const auto& r=rig.rest;
    t=sat(t);
    double hand=dominant==left?-1.:1.;
    Gesture m(move,t,travel,hand);
    Basis frame=axes(yaw+m.spin,m.pitch,m.roll);
    Basis spine=axes(m.twist,-m.lean,m.side);
    std::array<Pose,53> skin{};
    auto place=[&](int j,V p,Basis rot){skin[j]={p-rot.world(r[j]),rot};};
    auto link=[&](int j,V a,V b){place(j,a,swingTo(r[j+1]-r[j],b-a));};
    place(0,-r[1],{});place(1,{},{});
    auto at=[&](double x,double y,double z){return spine.world({x,y,z});};
    for(int j:{10,11,12,13,34,32})place(j,spine.world(r[j]-r[1]),spine);
    place(33,spine.world(r[33]-r[1]),spine.combine(axes(-m.twist*.59,.62*m.lean-.85*m.fold)));
    V grip{},bladeDir{};
    for(double s:{-1.,1.}){
        int leg=s<0?2:6,arm=s<0?14:35;
        V hip=r[leg]-r[1];
        V ankle{(.135+.041*m.drive)*s,s*m.step-.112*m.fold,-.765+m.down+.055*m.fold};
        if(move==3||move==7)ankle.z+=std::min(.239,m.rise*.42)*(s==hand?1.:.38);
        double upper=length(r[leg+1]-r[leg]),lower=length(r[leg+2]-r[leg+1]);
        ankle=hip+clampLength(ankle-hip,upper+lower-.001);
        V knee=hinge(hip,ankle,{s*.22,1,0},upper,lower);
        link(leg,hip,knee);link(leg+1,knee,ankle);
        place(leg+2,ankle,axes(.089*s,-.45*m.fold));skin[leg+3]=skin[leg+2];
        V shoulder=spine.world(r[arm]-r[1]);
        bool main=s==hand;
        double swing=main?m.wrist:-.63-.72*m.drive;
        V aim=forward(hand*swing,main?m.elevation:-.48);
        V handAt=shoulder+spine.world(aim*(main?m.reach:.31)+V{.049*s,.082,main?-.37+.25*m.drive:-.386});
        V guard=at(s*.205,.291,.389);
        handAt=handAt*(1-m.fold)+guard*m.fold;
        if(move==10 && !main){
            // The free hand meets the floor before the shoulder, then
            // folds away as contact travels across the rounded back.
            double brace=smooth((t-.165)/.117)*(1-smooth((t-.327)/.123));
            V palm=shoulder+frame.local(axes(yaw).world({.043*s,.159,-.408+.172*smooth((t-.27)/.14)}));
            handAt=handAt*(1-brace)+palm*brace;
        }

        upper=length(r[arm+1]-r[arm]);lower=length(r[arm+2]-r[arm+1]);
        handAt=shoulder+clampLength(handAt-shoulder,upper+lower-.001);
        V elbow=hinge(shoulder,handAt,spine.world({s*.71,-.73,-.81}),upper,lower);
        link(arm,shoulder,elbow);link(arm+1,elbow,handAt);
        Basis palm=skin[arm+1].r;
        place(arm+2,handAt,palm);
        for(int j=arm+3;j<arm+18;++j){
            int parent=(j-arm-3)%3==0?arm+2:j-1;
            double flex=main && tool!=Tool::Palm?.97:.34;
            if(j>=arm+15)flex*=.44;
            place(j,skin[parent].at(r[j]),skin[parent].r.combine(axes(0,0,-s*flex)));
        }
        if(main){
            grip=handAt+palm.world({s*.071,0,-.023});
            V carry=frame.local(axes(yaw).world(unit({hand*.48,.86,.113})));
            bladeDir=unit(spine.world(aim)*(1-m.fold)+carry*m.fold);
        }
    }
    if(!rig.idle.frames.empty()){
        constexpr int joint[]={1,2,3,4,6,7,8,10,11,12,13,14,15,16,32,33,34,35,36,37};
        constexpr int from[]={0,1,2,3,1,6,7,1,10,11,12,13,14,15,12,32,12,34,35,36};
        double walk=smooth(std::abs(speed)/1.12),run=smooth((std::abs(speed)-1.65)/1.65);
        double body=move==0?1.:1.-smooth(t/.14)*(1-smooth((t-.84)/.16));
        for(int j=0;j<20;j++){
            int k=joint[j];
            Basis rot=rotationAt(rig.idle,j,worldTime);
            if(walk>0)rot=mixed(rot,rotationAt(rig.walk,j,worldTime),walk);
            if(run>0)rot=mixed(rot,rotationAt(rig.run,j,worldTime),run);
            // Preserve the action pose and aim under load. A small amount
            // of the original head performance remains during sword arts.
            double amount=k==33 && move<8?std::max(.16,body):body;
            if(amount==0)continue;
            V target=k==1?V{}:skin[from[j]].at(r[k]);
            auto old=skin[k];
            place(k,old.at(r[k])*(1.-body)+target*body,mixed(old.r,rot,amount));
            if(k==4||k==8)skin[k+1]=skin[k];
            if(k==16 || k==37){
                Basis delta=skin[k].r.combine(old.r.inverse());
                V palm=skin[k].at(r[k]),before=old.at(r[k]);
                for(int digit=k+1;digit<=k+15;digit++)
                    place(digit,palm+delta.world(skin[digit].at(r[digit])-before),delta.combine(skin[digit].r));
                if((k==16)==(hand<0))grip=palm+delta.world(grip-before);
            }
        }
    }
    g.begin("Field.Roadwarden");
    auto& mesh=g.w.parts.back().tris;
    mesh.reserve(rig.faces.size()+512);
    std::vector<V> points(rig.points.size());
    auto weights=expressions(rig,worldTime,expression);
    for(auto& d:rig.deltas)if(weights[d.key]>0)
        points[d.vertex]=points[d.vertex]+V{d.x,d.y,d.z}*weights[d.key];
    double low=10.;
    for(size_t i=0;i<points.size();++i){
        auto& p=rig.points[i];V v=V{p.p[0],p.p[1],p.p[2]}+points[i],q{};
        for(int k=0;k<4;++k)if(p.weights[k]>0)q=q+skin[p.bones[k]].at(v)*p.weights[k];
        if(p.mantle){
            double u=smooth((.951-v.z)/.73);
            q.y-=u*(m.trail+.025*m.drive*std::sin(t*10+v.x*11));
            q.z+=u*(.47*m.fold+.62*m.down+.05*m.trail);
            q.x+=u*(.104*m.side+.056*std::sin(6*t+v.x*7)*m.drive);
        }
        points[i]=frame.world(q);
        if(!p.mantle)low=std::min(low,points[i].z);
    }
    V shift=foot+Z*(m.rise-low);
    for(auto& v:points){v.z=std::max(v.z,low);v=v+shift;}
    for(const auto& f:rig.faces)g.tri(points[f.a],points[f.b],points[f.c],shade(128+f.surface,.9));
    if(tool!=Tool::Palm){
        double hide=shade(Leather,.61),steel=shade(Steel,.74),bronze=shade(DarkGold,.86),lining=shade(Inlay,.75);
        V handAt=shift+frame.world(grip),direction=frame.world(bladeDir);
        double limit=-std::clamp((handAt.z-foot.z-.013)/1.013,0.,.995);
        if(direction.z<limit){
            V horizontal=flat(direction);
            if(length(horizontal)<.0001)horizontal=heading(yaw);
            direction=unit(horizontal)*std::sqrt(1.-limit*limit)+Z*limit;
        }
        auto first=mesh.size();
        Pose blade=along(handAt,handAt+direction,frame.world(spine.x));
        auto edge=[&](double x,double z){return blade.at({x,0,z});};
        g.line(edge(0,-.139),edge(0,.12),.018,.016,hide,10);
        g.ball(edge(0,-.139),{.026,.026,.025},bronze,10,5,blade.r);
        if(tool==Tool::Spell){
            g.line(handAt,edge(0,.382),.014,.021,bronze,9);
            g.band(edge(0,.407),blade.r.x,blade.r.z,.07,.008,steel,18);
            g.ball(edge(0,.411),{.027,.027,.049},lining,8,5,blade.r);
        }else{
            for(double sign:{-1.,1.})g.line(edge(0,.106),edge(sign*.127,.139),.021,.008,bronze,9);
            shell(g,blade,{{.105,.037,.011},{.159,.042,.011},{.843,.025,.008},{1.0126,.001,.001}},steel,4);
            g.line(edge(0,.165)-blade.r.y*.011,edge(0,.83)-blade.r.y*.008,.004,.001,lining,5);
        }

        for(size_t j=first;j<mesh.size();j++)for(V* p:{&mesh[j].a,&mesh[j].b,&mesh[j].c})p->z=std::max(foot.z,p->z);
    }
}
inline void draw(Model& g,V foot,double yaw,int move,double t,double travel,Tool tool,int dominant){
    draw(g,foot,yaw,move,t,travel,tool,dominant,t,0.,0.);
}
} // namespace ain::play::avatar
