#include "Play/Interface.h"
#include <cassert>
using namespace ain::play;
int main(){
    for(int hz:{30,60,90,120}){
        Session s;
        s.mode=Entry::Field;s.page=Page::Actions;
        Interface ui;
        ui.draw(s);
        auto step=[&](int id){
            s.elapsed+=1./hz;
            ui.changeFocus(-1,s.elapsed);
            ui.changeFocus(id,s.elapsed);
            ui.draw(s);
        };
        for(int i=0;i<hz;i++)step(10);
        assert(!ui.tabsMoving() && ui.tabPhase[0]==1 && !ui.tabPhase[1] && !ui.tabPhase[2]);
        step(11);
        assert(ui.tabsMoving() && ui.tabPhase[0]>0 && ui.tabPhase[0]<1);
        auto partial=ui.tabPhase;
        step(10);
        assert(ui.tabPhase[0]>partial[0] && ui.tabPhase[1]<partial[1]);
        for(int i=0;i<hz;i++)step(12);
        assert(!ui.tabsMoving() && ui.tabKey()==32);
        for(int i=0;i<hz;i++)step(13);
        assert(!ui.tabsMoving() && !ui.tabKey());
        step(11);
        s.page=Page::Hidden;
        for(int i=0;i<hz;i++)step(-1);
        assert(!ui.tabKey());
    }
}
