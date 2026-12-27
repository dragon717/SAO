#include "SupportHand.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace handtest;
int main(){
    int directions=0,ordinary=0,dodges=0,raised=0;
    for(int hz:{20,30,60,90,120})for(int side:{left,right}){
        const double dt=1./hz;
        GripStick stick;double now=0;
        const V pivot={side==left?-.2:.2,.32,.79};
        auto read=[&](V offset={},Grip grip=Grip::Loose,bool live=true,bool permitted=true,bool locked=false,double yaw=0.){
            auto h=pose(side,{},grip,pivot+offset).h;
            // The old wrist point is deliberately unusable on every frame.
            h[0]={std::numeric_limits<double>::quiet_NaN(),0,0};
            auto f=live?FingerGrip::read(h,false,stick.centredAt>=0):FingerGrip{};
            return stick.sample(f,{},side,now+=dt,yaw,permitted,locked,X*4.,true);
        };
        auto rest=[&](){for(int k=0;k<=hz*.35;k++)assert(!length(read().velocity));};
        for(auto grip:{Grip::Point,Grip::Pinch,Grip::Open,Grip::Fist})assert(!read({},grip).engaged);
        rest();assert(stick.ready);
        for(int dir=0;dir<8;dir++)for(int trial=0;trial<20;trial++){
            const V way=heading(pi*dir/4);
            const bool fast=trial%2;
            for(int k=0;k<hz/3;k++){
                auto m=read(way*(fast?.12:.035)+Z*(std::sin(k)*.012),
                    trial%3?Grip::Loose:Grip::Relaxed,true,true,false,k?.98:0.);
                assert(m.engaged && dot(unit(m.velocity),way)>.998 && !length(m.roll));
                if(fast)assert(length(m.velocity)>3.35);
                else assert(length(m.velocity)>.12 && length(m.velocity)<.77);
            }
            ++directions;rest();
        }
        for(int trial=0;trial<50;trial++){
            for(int k=0;k<hz*.65;k++){
                const auto m=read(heading(trial*.4+k*.004)*(.091*smooth(k*dt/.29)));
                assert(!length(m.roll));
            }
            rest();++ordinary;
            for(int k=0;k<hz*.42;k++){
                auto m=read(Z*(.39*std::sin(k*dt*pi/.42)));
                assert(!length(m.roll) && !length(m.velocity));
            }
            ++raised;
        }
        for(int dir=0;dir<8;dir++)for(int kind=0;kind<7;kind++){
            const V way=heading(pi*dir/4);int fired=0;
            for(int k=0;k<hz;k++){
                double t=k*dt;
                auto pulse=[&](double at){return .115*std::sin(pi*sat((t-at)/.19));};
                V offset=way*pulse(.05);
                if(kind!=1)offset=offset+(kind==2?-way:way)*pulse(kind==3?.695:.34);
                if(kind==4)offset=offset*.11;
                auto m=read(offset,kind==6 && t>.24 && t<.32?Grip::Open:Grip::Loose,!(kind==5 && t>=.24 && t<.31));
                if(length(m.roll)>.1){assert(dot(m.roll,way)>.99);++fired;}
            }
            assert(fired==(kind==0));dodges+=fired;
            // A new grip gets its own position. No stale neutral or flick.
            read({},Grip::Open);rest();
        }
        assert(read(X*.09).velocity.x>1.);
        assert(!length(read({},Grip::Loose,false).velocity));
        for(int i=0;i<hz;i++)assert(!length(read(X*.09).velocity));
        assert(stick.ready && read(X*.18).velocity.x>1.);
        assert(!read(X*.09,Grip::Loose,true,false).engaged);rest();
        auto strafe=read(X*.09,Grip::Loose,true,true,true);
        assert(dot(unit(strafe.velocity),-Y)>.999);rest();
        stick.sensitivity=.5;auto slow=length(read(Y*.05).velocity);
        rest();stick.sensitivity=2;auto fast=length(read(Y*.05).velocity);
        assert(fast>slow*3);
        read({},Grip::Open);assert(!stick.ready && !stick.walking);
        rest();assert(stick.ready);
        // Feed the integrated combat path a valid C-shaped hand with NO
        // forearm and NO wrist. Physical movement of the player base cannot
        // feed back into the next input sample.
        Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.dominant=1-side;
        xr::Loadout kit;
        for(int i=0;i<3*hz;i++){
            Command c;c.physical=true;
            const V push=i<hz?V{}:i<2*hz?Y*.085:-Y*.085;
            auto h=pose(side,{},Grip::Loose,s.feet()+pivot+push).h;
            h[0]={NAN,NAN,NAN};
            kit.bareHand(s,c,h,{},true,false,100.+i*dt,dt,s.head(),false);
            kit.finishDrag(s,c,dt);
            if(i<hz)assert(!length(c.bodyStep));
            if(i>=hz && i<2*hz)assert(c.bodyStep.y>dt);
            if(i>2*hz+hz/6)assert(c.bodyStep.y<-dt);
            s.player.foot=s.player.foot+c.bodyStep;
        }
    }
    std::cout<<"Five fingers, no wrist/forearm: "<<directions<<" moves, "<<ordinary<<" holds, "<<raised
             <<" vertical lifts, "<<dodges<<" directional double pushes. Sensitivity, drop-outs, fresh centre and sustained travel passed.\n";
}
