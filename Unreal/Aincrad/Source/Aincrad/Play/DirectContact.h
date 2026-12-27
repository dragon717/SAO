#pragma once
#include "GlassTiles.h"
#include "HandPose.h"

namespace ain::play::xr {
struct FingerHit {
    int focus=-1,press=-1;
    bool captured=false;
};
struct DirectContact {
    bool have=false,latched=false,blocked=false;
    int owner=-1;
    V prior{};
    ArmWindows::Layer surface=ArmWindows::Book;
    double last=-1;
    void cancel(){
        have=false;latched=false;blocked=true;owner=-1;last=-1;
    }
    FingerHit sample(const Interface& ui,V tip,double now,bool allowed){
        FingerHit out;
        if(!ui.initialized || !std::isfinite(dot(tip,tip)) || !std::isfinite(now)){
            cancel();return out;
        }
        const auto layer=latched && owner>=0?ArmWindows::layer(owner):ui.touchLayer(tip);
        const auto q=ui.unwrap(layer,tip);
        if(surface!=layer){have=false;surface=layer;}
        const double dt=now-last;
        if(have && (dt>.16 || dt<=0))cancel();
        // Hysteresis is independent of which button is now under the finger:
        // a newly opened page must not receive the tail of the original tap.
        if(q.y<-.047){latched=false;blocked=false;owner=-1;}
        if(!allowed && q.y>-.024)blocked=true;
        if(allowed && q.y>=-.057 && q.y<=.080){
            const double density=ArmWindows::pixels(layer);
            auto locate=[&](V u){return ui.locate(layer,800.+u.x*density,450.-u.z*density);};
            int target=locate(q);
            const bool forward=have && prior.y<-.012 && q.y>prior.y;
            // At low frame rates a sample can land beyond the far face.
            if(forward && q.y>-.012 && length(q-prior)<.17){
                const auto crossed=prior+(q-prior)*sat((-.012-prior.y)/(q.y-prior.y));
                const int crossedID=locate(crossed);
                if(crossedID>=0)target=crossedID;
            }
            if(Interface::control(target) && !blocked){
                out.focus=target;
                if(!latched){
                    for(int k=0;k<ui.count;k++)if(ui.panels[k].id==target){
                        auto p=ui.display(ui.panels[k]);
                        const double h=p.rail.half>0.?glass::railHeight(p,800.+q.x*density-p.x,450.-q.z*density-p.y):.0036;
                        const double face=-glass::depth(p,ui.settings.response)-h*ui.settings.thickness-.004;
                        if(q.y>=face && (q.y<.022 || forward) && (!have || prior.y<=q.y+.001)){
                            latched=true;owner=out.press=target;
                        }
                        break;
                    }
                }
            }
        }
        out.captured=latched;
        prior=q;have=true;last=now;
        return out;
    }
};
}
