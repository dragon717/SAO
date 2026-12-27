#pragma once
#include "Charge.h"
namespace ain::play::xr {
// The recognizer emits only a vocabulary ID. No microphone buffers or
// transcripts are retained by the game. Only the final "fire" edge can fire.
struct StaffSpeech {
    bool running=false,ready=false,failed=false;
    bool holding=false,primed=false,requested=false,abort=false;
    int spell=-1;
    void clear(){
        holding=primed=requested=abort=false;spell=-1;
    }
    void stop(){
        clear();running=ready=false;
    }
    void receive(uint64_t word){
        if(!running)return;
        if(word==5){ready=true;return;}
        if(word==4){failed=true;ready=false;abort=true;return;}
        if(!ready || failed)return;
        if(word==3){abort=true;holding=requested=false;return;}
        if(word==1){
            clear();holding=true;
        }else if(holding && word>=10 && word<20){
            if(int(word-10)!=spell)primed=false;
            spell=int(word-10);
        }else if(holding && word==2)requested=true;
    }
    // Returns +1 to start local speech, -1 to close it, zero on steady frames.
    int apply(const Session& s,Command& c,bool optIn){
        const bool live=optIn && s.canPlayThrough(c.order) &&
            s.equipped==Tool::Spell && c.gripped && c.physical &&
            (c.order!=Order::Back || s.page!=Page::Hidden) && c.choose<0 && c.tracked;
        if(!optIn || !c.gripped)failed=false; // retry on a fresh grip, never every frame
        if(!live || failed){
            if(primed && c.choose<0)c.cancel=true;
            const int edge=running?-1:0;
            stop();
            return edge;
        }
        if(!running){running=true;return 1;}
        if(abort || c.cancel){
            if(primed || abort)c.cancel=true;
            c.release=false;clear();return 0;
        }
        if(!holding)return 0;
        if(spell<0)spell=s.magic;
        c.source=InputType::Voice;
        c.press=c.release=false;
        if(!primed){
            if(s.cooldown>0 || (s.stopped && spell!=7 && !s.attack.cutReady))return 0;
            c.choose=spell;c.book=Tool::Spell;c.press=true;primed=true;
            return 0;
        }
        if(spell==8){
            if(!requested && !c.oneCut)return 0;
            if(!c.oneCut)c.cutAlong=cross(heading(s.player.yaw),Z)*.31-Z*.076;
            c.oneCut=true;c.release=true;clear();return 0;
        }
        if(s.attack.tool!=Tool::Spell || s.attack.index!=spell || !s.attack.casting){clear();return 0;}
        if(!requested)return 0;
        // "Meteor, fire" spoken in one breath still produces the full shower.
        // Filling the ring without a prior final command has no effect.
        if(spell==4 && s.attack.charge+1.e-6<ChargeState::span(spell))return 0;
        c.release=true;clear();return 0;
    }
};
} // namespace ain::play::xr
