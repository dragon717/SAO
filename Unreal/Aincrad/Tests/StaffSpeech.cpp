#include "Play/StaffSpeech.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace ain;
using namespace ain::play;
int main(){
    World w;w.floors[1].z=levelRise;w.begin("voice",1);
    w.quad(origin+V{-50,-50,0},origin+V{50,-50,0},origin+V{50,50,0},origin+V{-50,50,0},1.);
    indexSpace(w);
    for(int hz:{30,60,90,120}){
        for(int i=0;i<10;i++){
            xr::StaffSpeech voice;Session s;
            s.mode=Entry::Field;s.page=Page::Hidden;s.equipped=Tool::Spell;s.magic=2;
            bool grip=true,enabled=false;
            auto step=[&](int edge=0){
                Command c;c.physical=true;c.gripped=grip;c.hasRay=true;
                c.muzzle={.23,.52,1.4};c.rayOrigin=s.head();c.ray=unit(V{2.13,12.4,4.2}-s.head());
                int actual=voice.apply(s,c,enabled);
                assert(edge==actual);
                s.advance(w,c,1./hz);
                return c;
            };
            step();assert(!voice.running);
            enabled=true;grip=false;step();assert(!voice.running);
            grip=true;step(1);assert(voice.running&&!voice.ready);
            voice.receive(1);assert(!voice.holding);
            voice.receive(5);voice.receive(2);assert(!step().release);
            voice.receive(1);voice.receive(10+i);
            auto cmd=step();assert(cmd.press&&cmd.choose==i&&!cmd.release);
            for(int k=0;k<hz*3;k++){assert(!step().release);}
            assert(s.magic==i && (i==8?!s.attack.drawing&&!s.stopped:s.attack.casting));
            assert(s.sim.bolts.empty() && !s.sim.weather.active);
            if(i==4){for(auto& e:s.events)assert(e.cue!=Sound::Rumble);}
            voice.receive(2);assert(step().release);
            for(int k=0;k<hz*2;k++)assert(!step().release);
            assert(s.attack.index<0 && !voice.holding);
            if(i==4){
                std::set<int> hits;
                for(auto& e:s.events)if(e.cue==Sound::Rumble&&e.id>=0&&e.id<3)hits.insert(e.id);
                assert(hits.size()==3);
            }
            grip=false;step(-1);assert(!voice.running);
            voice.receive(1);voice.receive(2);assert(!step().release);
        }
        for(int which=0;which<6;which++){
            Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.equipped=Tool::Spell;s.magic=4;
            xr::StaffSpeech v;Command c;c.physical=c.gripped=true;
            assert(v.apply(s,c,true)==1);
            v.receive(5);v.receive(1);
            if(which==0)v.receive(2); // whole utterance in a single callback
            int releases=0;
            for(int k=0;k<hz*3;k++){
                Command d;d.physical=d.gripped=true;
                if(k==hz/2){
                    if(which==1)v.receive(3);
                    if(which==2)v.receive(4);
                    if(which==3)d.gripped=false;
                    if(which==4)d.order=Order::Back;
                    if(which==5)d.cancel=true;
                }
                v.apply(s,d,true);s.advance(w,d,1./hz);
                if(d.release){assert(k>=hz*1.65-1.);++releases;}
            }
            assert(releases==(which==0?1:0));
            if(which==2){
                Command retry;retry.physical=retry.gripped=true;
                assert(v.failed && v.apply(s,retry,true)==0);
                retry.gripped=false;v.apply(s,retry,false);
                retry.gripped=true;assert(v.apply(s,retry,true)==1);
            }
        }
    }
    std::cout<<"PASS local speech: all 10 names, explicit release, cancellation, no speech without consent and grip, 30/60/90/120 Hz\n";
}
