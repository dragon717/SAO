#include "Draw.h"
namespace ain::play {
namespace {
using namespace dye;
void talon(Model& g,const Finger& finger,bool leftSide,bool holds,bool weapon,V elbow){
    Pose f=finger.grasp;
    const double mirror=leftSide?-1.:1.;
    auto q=[&](double a,double b,double c){return f.at({mirror*a,b,c});};
    V wrist=q(.021,-.124,-.014),palm=q(.012,-.055,-.01);
    if(finger.hasJoints){
        wrist=finger.joints[0];palm=(finger.joints[0]+finger.joints[9])*.5;
        for(int j=0;j<5;j++){
            V base=wrist;
            for(int k=0;k<4;k++){
                V p=finger.joints[1+j*4+k];double radius=k==0?.0133:(j==0?.0111:.0094)-.00049*k;
                g.line(base,p,radius*1.09,radius,shade(Glove,.771),7);
                g.ball(p,{radius,radius,radius},shade(k>1?Leather:Glove,.71),7,5);
                base=p;
            }
        }
    }else{
        double flex=holds?1.0:weapon?.954:.19;
        for(int i=0;i<4;i++){
            double x=(i-1.52)*.0228;
            double reach=1.-std::abs(i-1.3)*.119;
            V joint=q(x,-.044,.002);
            for(int j=0;j<3;j++){
                double t=flex*(.86+j*.81);
                V next=joint+f.r.world({mirror*(i-1.55)*.001,.032*reach*std::cos(t),-.034*reach*std::sin(t)});
                if(holds)next=next+f.r.z*.014+f.r.x*(mirror*.009);
                g.line(joint,next,.0111-.0011*j,.0096-.001*j,shade(Glove,.73),7);
                g.ball(next,{.0101,.0103,.0101},shade(j==2?Leather:Glove,.79),8,5);joint=next;
            }
        }
        V root=q(-.028,-.093,0),hinge=q(-.069,-.061,-.016),point=q(holds?-.041:-.033,.002,-.002);
        g.line(root,hinge,.018,.015,shade(Glove,.687));
        g.line(hinge,point,.015,.009,shade(Glove,.8));
    }
    g.ball(palm,{.051,.069,.024},shade(Glove,.711),14,8,f.r);
    V arm=finger.hasJoints?f.r.y*(-1.):unit(elbow-wrist);
    g.line(wrist,wrist+arm*.151,.038,.052,shade(Leather,.522),13);
    g.line(wrist-arm*.014,wrist+arm*.013,.046,.046,shade(DarkGold,.716),12);
    g.line(wrist+arm*.066,wrist+arm*.148,.048,.058,shade(Cloth,.772),13);
    g.line(wrist+arm*.135,wrist+arm*.146,.061,.061,shade(Brass,.675),12);
    if(!finger.hasJoints)g.line(wrist+arm*.144,elbow,.056,.077,shade(Cloth,.61),13);
}
}
void actorHands(Model& g,const Session& s){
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
        [[maybe_unused]] V elbow=s.head()+hand.grasp.r.world({side*.254,.08,-.39});
        Finger glove=hand;glove.grasp={center,r};
#if AINCRAD_VISIONOS
        // The OS composites the real upper limbs. Only held equipment and
        // the explicitly enabled tracking overlay belong over a live hand.
        if(!hand.controller && !hand.hasJoints)talon(g,glove,j==0,carried,weapon,elbow);
#else
        if(!hand.controller)talon(g,glove,j==0,carried,weapon,elbow);
#endif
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
