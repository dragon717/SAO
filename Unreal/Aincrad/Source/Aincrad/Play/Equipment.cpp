#include "Draw.h"
namespace ain::play {
void heldEquipment(Model& g,const Session& s){
    using namespace dye;
    if(s.mode!=Entry::Field)return;
    g.begin("Player.Held");
    for(int j:{0,1}){
        const auto& hand=s.hand[j];
        bool carried=s.kept.fruit.hand==j,weapon=s.dominant==j&&!carried&&s.equipped!=Tool::Palm;
        if(!hand.valid)continue;
        V center=hand.grasp.p;
        Basis r=hand.grasp.r;
        double side=j==0?-1.:1.;
        bool live=hand.hasJoints||hand.controller;
        double phase=s.attack.index>=0&&s.attack.tool==Tool::Sword?s.attack.age:0;
        if(!live && weapon && s.equipped==Tool::Sword){
            if(phase>0 && s.attack.index==0){
                double beat=art(0).beats[0];
                double travel=dot(s.attack.firstRay,r.x)<0?-1.:1.;
                double weight=smooth(phase/.095)*(1.-smooth((phase-beat-.088)/.17));
                double reach=(2.*smooth((phase-beat+.093)/.186)-1.)*travel;
                center=center+r.x*(side*.024+weight*(.205*reach-side*.227))
                             +r.z*(weight*(.175-.108*reach*travel));
                r=r.combine(axes(-side*.26*(1.-weight)+.88*reach*weight,
                                 .69*(1.-weight)+weight*(.045-.44*reach*travel),0));
            }else{
                double sweep=0;
                if(phase>0){
                    const auto& spec=art(s.attack.index);
                    for(int k=0;k<spec.count;k++){
                        double t=(phase-spec.beats[k])/.18;
                        if(std::abs(t)<1.78)sweep=std::max(sweep,std::exp(-t*t));
                    }
                }
                center=center+r.x*(side*(.024-.427*sweep))+r.z*(.122*sweep);
                r=r.combine(axes(-side*(.26+sweep*1.16),.69-.51*sweep,0));
            }
        }
        if(!weapon)continue;
        V dir=live && length(hand.bladeEnd-center)>.21?unit(hand.bladeEnd-center):r.y;
        V across=unit(cross(dir,r.z));
        if(length(across)<.01)across=r.x;
        if(s.equipped==Tool::Sword){
            V base=center+dir*.155,tip=center+dir*1.063;
            V up=unit(cross(across,dir));
            V l=base-across*.031,rr=base+across*.031;
            g.line(center-dir*.158,base,.014,.015,shade(BarkFace,.55),9);
            for(int k=0;k<9;k++){
                V q=center+dir*((k-4)*.024);g.line(q,q+dir*.006,.016,shade(Leather,.782));
            }
            for(int sign:{-1,1}){
                V mid=base+up*(.009*sign);
                g.tri(mid,l,tip,shade(Steel,.91));
                g.tri(mid,tip,rr,shade(Silver,.61));
            }
            g.line(base-across*.147,base+across*.147,.014,.021,shade(DarkGold,.723),8);
            g.ball(base,{.029,.038,.033},shade(Gold,.74),12,6);
            g.ball(base+up*.021,{.017,.016,.018},shade(Inlay,.81),8,5);
            g.ball(center-dir*.161,{.031,.038,.026},shade(DarkGold,.73),9,6);
        }else{
            if(!live)dir=unit(r.z*.82+r.y*.84-r.x*(side*.206));
            V head=center+dir*.436;
            g.line(center-dir*.52,head,.019,.021,shade(BarkFace,.701),10);
            for(int k=0;k<3;k++)g.line(head-dir*(k*.031),head-dir*(k*.031+.011),.029,.03,shade(DarkGold,.8),12);
            g.band(head,across,dir,.071,.012,shade(Gold,.794),32);
            g.ball(head,{.032,.033,.044},shade(Inlay,.85),9,5);
        }
    }
}
} // namespace ain::play
