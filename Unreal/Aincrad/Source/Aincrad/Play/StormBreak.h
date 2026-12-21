#pragma once
#include "Draw.h"
namespace ain::play::storm {
// The broken shell is stored in existing serializable Blocks. Negative tier
// is reserved for individual boards and cannot participate in arch support.
inline bool isPlank(const Block& b){return b.material==Material::Oak&&b.tier==-2;}
inline bool breakCrate(Session& s,int id,V hit){
    if(id<0||id>=int(s.sim.blocks.size()))return false;
    Block old=s.sim.blocks[id];
    if(old.material!=Material::Oak||isPlank(old)||length(old.cut)>.01||
       s.sim.blocks.size()+10>160||std::min({old.half.x,old.half.y,old.half.z})<.18)return false;
    auto& list=s.sim.blocks;
    V h=old.half;
    Basis basis=old.basis();
    constexpr double w=.029;
    struct Piece {V center,half;};
    Piece parts[11];
    int n=0;
    // Leave the floor in the old slot. The right-front lid fragment peels
    // away first, exposing the interior before the side walls fall outward.
    parts[n++]={{0,0,w-h.z},{h.x,h.y,w}};
    for(int k=0;k<3;k++){
        parts[n++]={{(k-1)*2*h.x/3.,0,h.z-w},{h.x/3.-.004,h.y,w}};
    }
    for(int k=0;k<4;k++){
        parts[n++]={{(k-1.5)*h.x*.5,w-h.y,0},{h.x*.25-.003,w,h.z-2*w}};
    }
    parts[n++]={{0,h.y-w,0},{h.x,w,h.z-2*w}};
    for(int k:{-1,1})parts[n++]={{k*(h.x-w),0,0},{w,h.y-2*w,h.z-2*w}};
    double volume=0;
    for(const auto& part:parts)volume+=part.half.x*part.half.y*part.half.z;
    for(int k=0;k<n;k++){
        Block b=old;
        b.half=parts[k].half;b.position=old.position+basis.world(parts[k].center);
        b.base=b.position;b.from=b.to=-1;b.tier=-2;
        b.free=true;b.resting=false;b.integrity=.13;
        b.mass=old.mass*b.half.x*b.half.y*b.half.z/volume;
        V out=unit(b.position-old.position);
        double force=k==3?5.4:k==7?4.6:k<=2?2.3:1.35;
        b.velocity=k==0?V{}:old.velocity*.12+out*(.45*force)+Z*(force*.81)+basis.x*((noise(13*k+17)-.48)*2.9);
        b.spin=k==0?V{}:V{1.9*std::sin(k*5.),2.5*std::cos(k),1.8*std::sin(k)}*(force*.86);
        if(k==0)list[id]=b;else list.push_back(b);
    }
    s.emit(Sound::Timber,hit,.9,id,Element::Water);
    return true;
}
inline void plank(Model& g,const Block& b){
    using namespace dye;
    Pose f{b.position,b.basis()};V h=b.half;
    g.box(f,h,shade(Wood,.47),b.cut,b.cutOffset,shade(Grain,.74));
    V axis=h.z>.18?Z:Y,thin=h.z<.06?Z:h.x<.06?X:Y;
    double size=dot(h,axis),depth=dot(h,thin);
    for(int sign:{-1,1}){
        V edge=axis*(size*sign);
        g.box({f.at(edge),f.r},h-axis*(size-.006),shade(Grain,.82));
        for(int face:{-1,1}){
            V p=f.at(edge*.73+thin*(face*depth));
            g.ball(p,{.016,.016,.016},shade(Iron,.57),5,3);
        }
    }
}
} // namespace ain::play::storm
