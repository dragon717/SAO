#pragma once
#include "Play.h"
namespace ain::play {
// Two short directional excursions with a real return to centre. A held stick,
// slow walk, axial twist or second excursion in a different direction can't fire.
struct WristRoll {
    V first{};
    double began=-1,peak=-1,returned=-1;
    bool down=false;
    void cancel(){*this={};}
    bool sample(V bend,double now){
        const double angle=length(bend);
        if(angle<.093){
            if(down){
                if(peak>=0 && now-peak<=.235 && now-began<=.33)returned=now;
                else cancel();
            }
            down=false;began=peak=-1;
            if(returned>=0 && now-returned>.26)cancel();
            return false;
        }
        if(began<0)began=now;
        if(down){
            if(peak>=0 && dot(unit(bend),first)<.76)peak=-1;
            return false;
        }
        if(angle<.245)return false;
        down=true;
        if(now-began>.155){returned=peak=-1;return false;}
        const V dir=unit(bend);
        const bool match=returned>=0 && now-returned<=.26 && now-returned>=.022 && dot(dir,first)>.89;
        returned=-1;peak=match?-1:now;first=dir;
        return match;
    }
};
}
