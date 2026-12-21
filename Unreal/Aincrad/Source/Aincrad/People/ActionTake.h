#pragma once
#include "People/Resident.h"
#include "Play/WorldGrip.h"
#include "Play/CombatGestures.h"
#include "Play/Charge.h"
namespace ain::visit {
using namespace ain::play;
// Scripted inputs for the offline camera. They go through the normal world
// step. No health, coin count, destruction, movement or charge is keyed.
enum class Action {Roll,Pull,Skirmish,Cut,Meteor,Storm,Loot,Recall,Fire,Frost,Gale,Bloom,Vortex,Tornado,Time,Water};
inline int spellFor(Action key){
    switch(key){
        case Action::Fire:return 0;case Action::Frost:return 1;
        case Action::Gale:return 2;case Action::Bloom:return 3;
        case Action::Vortex:return 5;case Action::Tornado:return 6;
        case Action::Time:return 7;case Action::Water:return 9;
        default:return -1;
    }
}
struct Take {
    int tick=-1;
    Command input;
    xr::WorldGrip tether;
    xr::Stroke cut;
    Weapon held;
    V viewAt{};
    double lens=80.;
    void begin(Session& s,Action key){
        s=Session{};s.mode=Entry::Field;s.page=Page::Hidden;
        s.kept.fruit.stowed=false;
        if(key==Action::Roll)s.player.foot=origin+V{1.79,1.04,0};
        if(key==Action::Recall)s.player.foot=origin+V{-1.28,1.93,0};
        if(key==Action::Pull||key==Action::Skirmish){
            s.player.foot=origin+V{.06,2.27,0};
            s.equipped=Tool::Palm;
        }
        if(spellFor(key)>=0){
            s.equipped=Tool::Spell;s.magic=key==Action::Time?8:spellFor(key);
            s.player.foot=origin+V{-.86,2.27,0};
        }
        if(key==Action::Cut){s.equipped=Tool::Spell;s.magic=8;}
        if(key==Action::Storm || key==Action::Meteor){
            s.equipped=Tool::Spell;s.magic=key==Action::Meteor?4:9;
        }
        if(key==Action::Loot){
            // A previous trial's pending reward. Only aim and input can open
            // it. The chest is also reached from scratch in Skirmish.
            s.kept.earned=s.kept.chest.available=true;
            s.kept.noticed=0;s.kept.worldTime=3.;
            s.kept.chest.p={0,3.,0};s.player.foot=origin+V{0,1.8,0};
        }
        held.select(s.equipped,s.dominant,s.head(),Y);
        if(key==Action::Recall){
            held.state=Weapon::State::Grounded;
            held.center=s.feet()+V{-.34,1.52,.045};held.axis=unit(X+Y*.48);held.across=unit(cross(held.axis,Z));
        }
    }
    void simulate(Session& s,const World& world,Action key,int n){
        if(!n)begin(s,key);
        double t=n/30.;
        input={};auto& c=input;c.source=InputType::Replay;c.physical=true;c.look=true;
        auto& animal=s.sim.boar;
        V eye=s.head(),aim=animal.p+Z*.69;
        if(key==Action::Roll){
            if(n==28)c.roll=10;
            aim=eye+Y*7.1-Z*.83;
        }
        if(key==Action::Pull||key==Action::Skirmish){
            const V ray=unit(aim-eye);
            if(n==12)tether.select(s,eye,ray,0);
            if(n<53){
                DragOutput out;
                out.consume=out.active=n>=16;
                double amount=smooth((n-16.)/21.);
                const V point=eye+V{-.122,.65-.23*amount,-.105-.077*amount};
                tether.gesture(s,c,out,0,eye,point,point,true,false,n<16,false,false);
            }
            if(key==Action::Skirmish){
                if(n==67||n==85){
                    V from=eye+V{.085,.26,-.55};
                    c.jab=true;c.punchSpeed=3.9;c.fistFrom=from;c.fistTo=from+V{-.12,.28,-.14};
                }
                if(n==94){c.choose=8;c.book=Tool::Sword;}
                if(n==112){
                    c.gripped=c.oneCut=true;c.muzzle=eye+Y*.46+X*.16;
                    c.cutAlong=unit(X*(n==112?-1.:1.)-Z*.49)*.253;
                }
                if(s.kept.chest.available && n>=143){
                    V go=s.chestHandle();
                    aim=aim+(go-aim)*smooth((n-143.)/23.);
                    if(length(eye-go)>1.84)c.drive=.24;
                    if(n==176)c.order=Order::Open;
                    if(n==221||n==254){
                        auto& box=s.kept.chest;
                        c.treasurePick=s.treasureRay(eye,(n==221?box.stone():box.pile(1)+Z*.07)-eye);
                    }
                }
            }
        }
        if(key==Action::Cut||key==Action::Meteor||key==Action::Storm){
            c.muzzle=eye+V{.231,.514,.072};c.gripped=true;
            aim=key==Action::Storm?V{.14,8.4,10.9}:V{2.13,12.4,2.39};
            if(key==Action::Cut){
                const double u=smooth((n-26.)/9.);
                V p=eye+V{.56-1.09*u,.55,.32-.54*u};
                c.cutAlong=cut.sample(p-eye,1./30.,unit(aim-eye),.79,.064);
                c.oneCut=length(c.cutAlong)>.04;c.muzzle=p;
            }else{
                c.press=n==12;c.release=n==(key==Action::Meteor?79:58);
            }
        }
        if(spellFor(key)>=0){
            const double sweep=smooth((n-14.)/48.);
            const bool dark=key==Action::Vortex,cyclone=key==Action::Tornado;
            const bool garden=key==Action::Bloom || key==Action::Frost;
            const bool clock=key==Action::Time;
            const double rewind=clock?smooth((n-51.)/30.)*(1.-smooth((n-108.)/26.)):0.;
            if(clock && n==42){c.book=Tool::Spell;c.choose=7;}
            aim=V{1.51,12.47,2.74};
            if(key==Action::Fire)aim={2.,12.,1.26};
            if(garden)aim={-2.24+4.84*sweep,6.51+.73*std::sin(sweep*pi),.015};
            if(key==Action::Water)aim={-2.27,6.79,.012};
            if(dark)aim={1.63,12.38,.16};
            if(cyclone)aim={-1.47+3.52*sweep,10.81,.015};
            if(key==Action::Gale)aim={.24,8.04,.042};
            if(dark)aim.z=.01;
            viewAt=aim;
            if(garden)viewAt={-.14,7.4,.68};
            if(key==Action::Water)viewAt={-1.12,7.32,.89};
            if(dark)viewAt={1.57,12.,4.21+1.71*smooth(n/55.)};
            if(cyclone)viewAt={.58,12.,4.28};
            if(key==Action::Gale)viewAt={.14,8.45,.94};
            if(clock)viewAt.z+=rewind*2.4;
            const V front=unit(viewAt-eye),side=unit(cross(front,Z)),up=unit(cross(side,front));
            int release=dark||cyclone?101:garden?72:clock?127:54;
            int press=clock?54:10;
            const double raised=smooth((n-press)/16.)*(1.-smooth((n-release+7.)/8.));
            const double cast=smooth((n-release+7.)/8.)*(1.-smooth((n-release)/18.));
            double slash=clock?smooth((n-9.)/9.)*(1.-smooth((n-20.)/18.)):0.;
            held.state=Weapon::State::Gripped;held.tool=Tool::Spell;held.clock=t;
            held.center=eye+front*(.641-.083*raised+.11*cast)+side*(.336-.12*sweep*(garden?1.:0.)-.65*slash)
                        -up*(.285-.071*raised+.13*slash+.012*std::sin(2.1*t));
            held.axis=unit(up+front*(.62-.22*raised+1.25*cast)-side*(.27+.39*slash+.08*raised));
            held.across=unit(cross(front,held.axis));
            c.gripped=true;c.muzzle=held.tip();
            c.press=n==press;c.release=n==release;
            if(clock && n==13){c.oneCut=true;c.cutAlong=unit(-X-Z*.41)*.29;}
            lens=dark || cyclone?91.:garden?81.:clock?84.+7.*rewind:83.;
        }
        if(key==Action::Loot){
            auto& box=s.kept.chest;
            if(n==17)c.order=Order::Open;
            if(n==68||n==100)c.treasurePick=s.treasureRay(eye,(n==68?box.stone():box.pile(1)+Z*.07)-eye);
            aim=box.p+Z*.59;
        }
        if(key==Action::Recall){
            Finger f;f.controller=f.valid=true;f.grasp.p=eye+V{.223,.47,-.37+.041*std::sin(t*2.)};f.held=n>=22;
            if(n==22 && held.call(f.grasp.p))s.emit(Sound::Wind,held.center,.48,-13);
            bool flying=held.returning();
            held.update(1./30.,f,eye,Y,true,[](V){return 0.;});
            if(flying && held.held())s.emit(Sound::Grip,held.center,.65,-13);
        }
        c.hasRay=true;c.rayOrigin=eye;c.ray=unit(aim-eye);
        c.yaw=std::atan2(c.ray.x,c.ray.y);c.pitch=std::asin(c.ray.z);
        s.advance(world,c,1./30.);
    }
    void to(Session& s,const World& w,Action k,int n){
        if(n<tick)*this=Take{};
        while(tick<n){++tick;simulate(s,w,k,tick);}
    }
};
} // namespace ain::visit
