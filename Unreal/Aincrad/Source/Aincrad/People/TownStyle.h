#pragma once
#include "People/Traveler.h"
#include "People/Outfit.h"
#include <unordered_map>

namespace ain::people::town {
enum class Local:int { Potter, Courier, Herbalist, Scout, Smith, Orchard, Warden, Bard };
struct Identity {
    uint32_t skin,hair,glint,iris,coat,shirt,trim,panel,sash;
    double width,chin,height,eye,slant,brow,nose,grin,turn,tilt;
};
// Values are authored in face space. Each resident has an individual skull,
// eyelid pitch, iris and resting expression, independent of hair and costume.
inline constexpr Identity looks[]={
 {0xe5bc9e,0x191b29,0x47465c,0x975031,0x183f45,0x315456,0xb59564,0x184247,0x674635,
    1.00,.93,1.024,.75,.0021,.010,.001,.0036,-.10,.104},
 {0xf0c2a2,0x4b261c,0xa25a32,0xb25b2c,0x9e3327,0xefe2c9,0xe0b46d,0x98432c,0x794028,
    1.055,1.07,.946,.87,.0011,.003,.000,.0065,.091,-.145},
 {0xeed0be,0x171522,0x45415a,0x566550,0x394866,0xacc5c7,0xb2aa8b,0x465677,0x527e7f,
    .956,.91,1.046,.714,.0004,.006,.002,.0032,.125,.078},
 {0xd29a78,0xd9c8b6,0xfff1d5,0xb28339,0x273f32,0x9c5240,0xc29d62,0x284235,0x603429,
    1.009,1.052,1.058,.81,.0025,.009,.003,.0043,-.14,-.084},
 {0xdba487,0x181b2d,0x494967,0x625043,0x843126,0x9e3830,0xbd8856,0x2f2527,0x413332,
    1.057,1.094,1.055,.75,.0026,.004,.002,.0038,-.087,-.10},
 {0xe8bca0,0x553023,0xb06e44,0x83933f,0x293f31,0xe4d1ad,0xc7a567,0x264238,0x6c4128,
    1.023,.94,.994,.827,.0004,.008,.0,.0061,.073,.133},
 {0xe7c5b0,0xbec8df,0xf6f7ff,0x4989bd,0x192b50,0x23335a,0xd6b889,0x425888,0x222532,
    .989,1.032,1.101,.688,.0032,-.005,.0039,.0005,-.226,.015},
 {0xe6b8a6,0x2b192e,0x714564,0xc78636,0x48243e,0xefe2cd,0xdaa952,0x472842,0x653346,
    .958,.927,1.066,.685,.0021,.007,.0033,.0032,.161,-.123},
};
inline const Identity& style(Local id){return looks[int(id)];}
inline bool lady(Local id){return int(id)<4;}
inline int variant(Local id){return lady(id)?1:id==Local::Smith?2:0;}
inline double height(Local id){
    constexpr double sizes[]={.938,.902,.946,.962,1.018,.968,1.05,1.004};
    return sizes[int(id)];
}
inline uint32_t tintMix(uint32_t a,uint32_t b,double weight){
    uint32_t c=0;
    for(int n:{0,8,16}){
        double s=double((a>>n)&255u),t=double((b>>n)&255u);
        c|=uint32_t(std::clamp(s+(t-s)*weight,0.,255.))<<n;
    }
    return c;
}
inline double gauss(double q){return std::exp(-q*q);}
inline double faceScale(const BodyPose& p){return p.scale*1.116;}
inline V headPoint(const BodyPose& p,V local){return p.eyes+p.skull.world(local)*faceScale(p);}
inline void stature(BodyPose& p,Local id,double yaw,double time){
    const auto& m=style(id);
    p.scale*=lady(id)?.937:.944;
    const V top=(p.shoulder[0]+p.shoulder[1])*.5;
    const double height0=dot(p.eyes-top,p.chest.z);
    const double pitch[]={.059,.12,-.018,.123,.112,.086,.115,.206};
    p.skull=axes(yaw+m.turn+.043*std::sin(time*1.17),pitch[int(id)]+.018*std::cos(.88*time+int(id)),m.tilt);
    const double projection=dot(p.eyes-top,p.chest.y);
    p.eyes=p.eyes+p.chest.z*(.183*p.scale-height0)+p.chest.y*(.088*p.scale-projection);
    p.head=p.eyes+p.skull.world({0,-.061,-.077})*p.scale;
    p.crown=p.eyes+p.skull.world({0,-.063,.125})*faceScale(p);
    p.neck=top+(p.chest.z*.024+p.chest.y*.015)*p.scale;
    for(int j:{0,1}){
        const auto shift=(top-p.shoulder[j])*(lady(id)?.118:.072);
        p.shoulder[j]=p.shoulder[j]+shift;p.wrist[j]=p.wrist[j]+shift;p.elbow[j]=p.elbow[j]+shift;
    }
}
struct FaceBase {
    struct Sample {
        V p,n;std::array<V,4> change{};
        uint32_t rgb;
        uint8_t part,highlight;
    };
    std::vector<Sample> points;
    std::vector<uint32_t> triangles;
    bool ready()const{return !triangles.empty();}
    bool load(const void* data,size_t size){
        Traveler source;
        return source.load(data,size,true) && take(source);
    }
    bool take(const Traveler& skin){
        if(skin.points.empty())return false;
        const auto center=Traveler::vec(skin.info.rest.eyes);
        std::unordered_map<uint64_t,uint32_t> cells;
        std::vector<uint32_t> indices(skin.points.size(),~0u);
        points.clear();triangles.clear();
        for(size_t i=0;i<skin.points.size();++i){
            const auto& v=skin.points[i];
            if(v.part!=1 && v.part!=3)continue;
            const V delta=Traveler::vec(v.pos)-center;
            const double tolerance=v.part==3?.00052:.00064;
            auto coord=[&](double v0){return uint64_t(std::round(v0/tolerance)+1024)&2047u;};
            const auto code=coord(delta.x)+(coord(delta.y)<<11)+(coord(delta.z)<<22)+(uint64_t(v.rgb)<<33);
            auto add=cells.emplace(code,uint32_t(points.size()));
            indices[i]=add.first->second;
            if(!add.second)continue;
            points.push_back({delta,Traveler::vec(v.normal),{},v.rgb,v.part,v.reserved});
        }
        for(auto& d:skin.shapes)if(indices[d.index]!=~0u)
            points[indices[d.index]].change[d.code]=Traveler::vec(d.delta);
        for(size_t i=0;i<skin.triangles.size();i+=3){
            auto a=indices[skin.triangles[i]],b=indices[skin.triangles[i+1]],c=indices[skin.triangles[i+2]];
            if(a==~0u||b==~0u||c==~0u||a==b||b==c||a==c)continue;
            triangles.insert(triangles.end(),{a,b,c});
        }
        return ready();
    }
    void apply(Mesh& mesh,Local id,const BodyPose& p,double time,double enthusiasm,V target,double observing=0.)const{
        const auto& m=style(id);double now=time+int(id)*.619;
        double cycle=std::fmod(now,3.43+.211*int(id));
        double shut=smooth((cycle-.38)/.065)*smooth((.537-cycle)/.085);
        const double smile=std::clamp(.42+.42*enthusiasm+.12*std::sin(now*1.2),.0,1.);
        const double words=enthusiasm*(.079+.082*std::sin(now*9.75));
        const double wink=id==Local::Courier?smooth((enthusiasm-.77)/.195):0.;
        auto focus=p.skull.local(target-p.eyes);
        double sideView=focus.y>.0?std::clamp(std::atan2(focus.x,focus.y),-.42,.42):0.;
        double tilt=focus.y>.0?std::clamp(std::atan2(focus.z,std::hypot(focus.x,focus.y)),-.25,.25):0.;
        auto start=uint32_t(mesh.vertices.size());
        mesh.vertices.reserve(start+points.size());
        for(const auto& q:points){
            const double sign=q.p.x>0?1.:-1.;
            const double blink=std::max(shut,q.p.x>0?wink:.997*observing);
            const double closure=.034+.966*blink;
            V v=q.p+q.change[0]*closure+q.change[1]*std::max(0.,words)*.32+
                q.change[2]*(smile*(id==Local::Orchard||id==Local::Courier?.115:.026))+
                q.change[3]*(id==Local::Warden?.28:.0);
            double x=std::abs(v.x);
            auto rgb=q.rgb;
            const bool iris=q.part==3;
            const bool skin=rgb==0xd5b39d||rgb==0xe8c7b0;
            const double front=smooth((v.y+.046)/.024);
            const double lid=front*smooth((.060-x)/.011)*smooth((x-.006)/.009)*gauss(v.z/.030);
            const double chin=smooth((-v.z-.029)/.05);
            const double lip=front*gauss((v.z+.052)/.008)*gauss(x/.017);
            v.z+=(m.slant*.51*(x-.033)/.024-(.92-m.eye)*v.z)*lid;
            if(!lady(id))v.z+=.0019*front*gauss((x-.021)/.021)*gauss((v.z-.017)/.009);
            v.z+=front*gauss((v.z-.024)/.012)*gauss((x-.034)/.026)*m.brow*.56;
            v.z+=front*gauss((v.z+.052)/.012)*smooth(x/.014)*gauss(x/.021)*m.grin*smile;
            v.y+=front*gauss(x/.009)*gauss((v.z+.026)/.014)*m.nose;
            v.x*=(m.width+(m.chin-m.width)*chin*.69)*(1.+lip*.236);
            if(!lady(id)){
                v.x*=1.+.074*chin+.063*lid;
                v.z-=.006*chin;
            }
            if(id==Local::Bard)v.z-=.0023*lid*std::max(0.,v.z/.01);
            if(id==Local::Orchard||id==Local::Courier){
                v.z+=front*gauss((x-.032)/.026)*gauss((v.z+.015)/.008)*smile*.0024;
                v.z+=front*gauss((v.z+.049)/.014)*gauss((x-.015)/.009)*smile*.0035;
            }
            if(id==Local::Smith)v.z+=front*gauss((v.z+.047)/.012)*gauss((v.x-.015)/.012)*.0048;
            v.z-=.0019*front*gauss((v.z+.052)/.01)*gauss(x/.021);
            v.z*=m.height;
            if(iris){
                v.x+=(sideView*.0054-sign*.00025)*(1.-blink);
                v.z+=tilt*.0039*(1.-blink);
                v.y+=.00025;
                if(!q.highlight){
                    const double value=(.32*double(rgb>>16)+.51*double((rgb>>8)&255u)+.17*double(rgb&255u))/255.;
                    rgb=tintMix(0x100b13,m.iris,1.47*smooth((value-.052)/.69));
                }
            }else if(skin){
                double blush=front*gauss((x-.035)/.019)*gauss((v.z+.018)/.012);
                rgb=tintMix(m.skin,0xd56c64,blush*.317);
                rgb=tintMix(rgb,0xad4346,lip*(lady(id)?.46:.26));
                if(id==Local::Smith && q.p.x<0 && std::abs(x-.042)<.015)
                    rgb=tintMix(rgb,0x513a39,blush*.56*(.4+.6*std::abs(std::sin(731.*q.p.x+420.*q.p.z))));
            }else if(rgb==0x151a22||rgb==0x91542c)rgb=m.hair;
            else if(rgb==0x763e29||rgb==0x221e23)rgb=tintMix(m.hair,0x392124,.62);
            mesh.add({headPoint(p,v),p.skull.world(q.n),0.,0.,rgb,iris?(q.highlight?.061f:.246f):.58f,0.});
        }
        mesh.indices.reserve(mesh.indices.size()+triangles.size());
        for(unsigned i:triangles)mesh.indices.push_back(start+i);
    }
};
} // namespace ain::people::town
