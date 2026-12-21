#pragma once
#include "People/Performance.h"
#include "Play/WeaponDraw.h"
namespace ain::people {
// Both weapons and the suspension use the same shoulder and belt frame.
// Reconstruct it after the posture and armour limits, including inversion.
struct SwordHarness {
    V shoulders;
    Basis back;
    double scale,depth;
    SwordHarness(const BodyPose& p,int layer){
        shoulders=(p.shoulder[0]+p.shoulder[1])*.5;
        V up=unit(shoulders-p.hip);
        if(length(up)<.9 || dot(up,p.chest.z)<.45)up=p.chest.z;
        V forward=unit(cross(up,p.chest.x));
        back={unit(cross(forward,up)),forward,up};
        scale=std::clamp(p.scale,.785,.945);
        depth=.116+.011*layer;
    }
    Weapon attach(const Weapon& original)const{
        Weapon sword=original;
        const double sign=sword.side?1.:-1.;
        const double gap=depth+(sword.side?0.:.036);
        sword.center=shoulders+back.x*(sign*.126)-back.y*gap+back.z*.049;
        sword.axis=unit(-back.z-back.x*(sign*.332)-back.y*.045);
        sword.across=unit(back.x-sword.axis*dot(sword.axis,back.x));
        return sword;
    }
    void draw(Model& gear,const Weapon& w)const{
        if(!w.onBack())return;
        const auto sword=attach(w);
        // Scale the whole dressed weapon about its grip for the wearer's
        // skeleton. Right and left slots have independent release states.
        auto& tris=gear.w.parts.back().tris;
        const size_t from=tris.size();
        drawWeapon(gear,sword,dye::Inlay);
        for(size_t i=from;i<tris.size();++i)for(auto* q:{&tris[i].a,&tris[i].b,&tris[i].c})
            *q=sword.center+(*q-sword.center)*scale;
        const double sign=w.side?1.:-1.;
        for(int i:{0,1}){
            const V seat=sword.center+sword.axis*((i?.482:.226)*scale);
            const V anchor=shoulders+back.x*(sign*(i?.096:.127))-back.z*(i?.323:.021)-back.y*.072;
            V along=unit(seat-anchor),across=unit(cross(along,back.x));
            if(length(across)<.9)across=back.z;
            const auto shadeA=shade(dye::Leather,.48);
            auto strap=[&](V a,V b,double width,V offset,double dyeColor){
                gear.quad(a-across*width+offset,a+across*width+offset,b+across*width+offset,b-across*width+offset,dyeColor);
            };
            strap(anchor,seat,.019,{},shadeA);
            strap(anchor,seat,.002,across*.014-back.y*.0006,shade(dye::Brass,.64));
            const auto crossAxis=unit(cross(sword.axis,sword.across));
            gear.box({seat,{sword.across,crossAxis,sword.axis}},{.028,.015,.013},shade(dye::DarkGold,.64));
            gear.box({seat+crossAxis*.014,{sword.across,crossAxis,sword.axis}},{.022,.003,.009},shadeA);
        }
    }
};
}
