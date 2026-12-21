#include "Interface.h"
#if AINCRAD_VISIONOS
#include "CurvedGlass.h"
#endif
namespace ain::play {
void Interface::draw(const Session& s){
    if(!initialized||page!=s.page){
#if AINCRAD_VISIONOS
        // Capture once per opening. Switching tabs while leaning keeps the same glass.
        if(!initialized || page==Page::Hidden || s.page==Page::Start || s.page==Page::Hold)
            plane={s.head()+heading(s.player.yaw)*arc::menuDepth-Z*.062,axes(s.player.yaw)};
#else
        plane={s.head()+heading(s.player.yaw)*.70-Z*.062,axes(s.player.yaw)};
#endif
        initialized=true;page=s.page;opened=s.elapsed;
        highlight=down=-1;contact=false;
    }
    revive=s.defeated();
    const double dt=s.elapsed-opened;
    count=0;
    auto add=[&](int id,double x,double y,double w,double h,double radius,double opacity=1.){
        double active=highlight==id?1.:0.;
#if AINCRAD_VISIONOS
        if(!button(id))active=0;
#endif
        double press=down==id?smooth(1-std::abs(s.elapsed-pressed-.087)/.17):0.;
        double scale=1.+.052*active-.114*press;
        panels[count++]={x,y,w*scale,h*scale,radius*scale,id,opacity,active,press};
    };
    if(page==Page::Start || page==Page::Hold || (s.mode==Entry::Starting&&s.elapsed-s.entered<.38)){
        double f=page==Page::Start?smooth(dt/.51):page==Page::Hold?1.:1.-smooth((s.elapsed-s.entered)/.38);
        double y=402.+(1.-f)*6;
        add(1,800,y-111*f,99,99,49.5,f);
        add(2,800,y+7,178+428*f,115,57.5,f);
        add(3,800,y+8+117*f,104+205*f,84,42,f);
#if defined(AINCRAD_VISIONOS) && AINCRAD_VISIONOS
        if(page==Page::Start)add(19,800,y+9+205*f,248,47,23.5,f);
#endif
        return;
    }
    if(s.mode!=Entry::Field)return;
#if !defined(AINCRAD_VISIONOS) || !AINCRAD_VISIONOS
    add(4,228,76,354,72,36);
#endif
    add(5,800,820,258,70,35);
    if(page==Page::Hidden){
        if(s.chestReady() && !s.kept.chest.claimed && s.kept.chest.closing<0 && length(s.chestHandle()-s.head())<=2.03)add(8,800,715,232,59,29.5);
        if(s.kept.fruit.handoffWindow>0)add(9,800,688,345,54,27);
        return;
    }
    double f=smooth(dt/.38);
    for(int i=0;i<4;i++){
        double k=smooth((dt-.04*i)/.34);
        add(10+i,800-226*k,450+(i-1.5)*91*k,68+9*k,68+9*k,34+4.5*k,k);
    }
    if(page==Page::Actions){
#if AINCRAD_VISIONOS
        add(95,811,704,258,56,28,f);
#endif
        for(int i=0;i<5;i++){
            double k=smooth((dt-.036*i)/.295);
            add(14+i,579+228*k,450+(i-2.)*88*k,110+206*k,69,34.5,k);
        }
    }else if(page==Page::Spells || page==Page::Arts){
        bool swords=page==Page::Arts;
        int n=swords?9:10,base=swords?40:20;
        add(6,574+327*f,209,180+355*f,71,35.5,f);
        for(int i=0;i<n;i++){
            double k=smooth((dt-.032*(i%5)-.081*(i/5))/.33);
            add(base+i,574+(i/5==0?179.:438.)*k,453+((i%5)-2)*81*k,69+173*k,69,34.5,k);
        }
    }else if(page==Page::Appearance){
        add(60,574+301*f,234,152+354*f,84,42,f);
        for(int i=0;i<3;i++)add(61+i,574+(129+172*i)*f,328,64+94*f,70,35,f);
        add(64,574+301*f,439,134+372*f,113,43,f);
        for(int i=0;i<8;i++)add(65+i,574+(77+i*64)*f,551,54,54,27,f);
        add(73,574+86*f,648,67,67,33.5,f);
        add(74,574+301*f,648,130+196*f,67,33.5,f);
        add(75,574+516*f,648,67,67,33.5,f);
        for(int i=0;i<count;i++)if(panels[i].id==61+int(s.kept.glass.mode))panels[i].hot=.78;
    }else if(page==Page::Satchel){
#if AINCRAD_VISIONOS
        add(7,914,442.5,536,285,34,f);
        // The shadow is a temporary recall affordance, not an inventory slot.
        if(groundSword>0)add(94,groundStaff>0?792:914,622,214,56,28,f);
        if(groundStaff>0)add(97,groundSword>0?1038:914,622,214,56,28,f);
#else
        add(7,578+288*f,423,148+284*f,209,44,f);
#endif
    }
}
int Interface::locate(double x,double y)const{
    for(int i=count-1;i>=0;--i)if(panels[i].hit(x,y))return panels[i].id;
    return -1;
}
int Interface::selectRay(V start,V dir)const{
    V a=plane.local(start),d=plane.r.local(dir);
    if(!initialized || d.y<.016)return -1;
#if AINCRAD_VISIONOS
    V hit{};
    if(!arc::intersect(a,d,arc::menuRadius,hit))return -1;
    auto pos=arc::unwrap(hit,arc::menuRadius);
#else
    double t=-a.y/d.y;
    if(t<0||t>3.67)return -1;
    auto pos=a+d*t;
#endif
    return locate(800.+pos.x*ppm,450.-pos.z*ppm);
}
int Interface::selectTip(V tip)const{
    if(!initialized)return -1;
    V q=plane.local(tip);
#if AINCRAD_VISIONOS
    q=arc::unwrap(q,arc::menuRadius);
#endif
    if(q.y<-.017 || q.y>.038)return -1;
    return locate(800.+q.x*ppm,450.-q.z*ppm);
}
void Interface::changeFocus(int id,double now){
#if AINCRAD_VISIONOS
    highlight=button(id)?id:-1;
#else
    highlight=id;
#endif
    if(now-pressed>.24)down=-1;
}
bool Interface::accept(Command& cmd,int id,InputType type,double now){
    if(id<0 || (now-pressed<.23 && down==id))return false;
    bool visible=false;
    for(int k=0;k<count;k++)if(panels[k].id==id && panels[k].opacity>.83)visible=true;
    if(!visible)return false;
    if(id==3)cmd.order=page==Page::Hold?Order::Resume:Order::Enter;
    else if(id==5||id==4||id==13)cmd.order=Order::Back;
    else if(id==10)cmd.order=Order::Spells;
    else if(id==11)cmd.order=Order::Arts;
    else if(id==12)cmd.order=Order::Satchel;
    else if(id==14)cmd.order=revive?Order::Resume:Order::Challenge;
    else if(id==15)cmd.order=Order::Palm;
    else if(id==16)cmd.order=Order::Swap;
    else if(id==17)cmd.order=Order::Appearance;
    else if(id==18)cmd.order=Order::Leave;
    else if(id==61)cmd.order=Order::ClearGlass;
    else if(id==62)cmd.order=Order::AdaptiveGlass;
    else if(id==63)cmd.order=Order::TintGlass;
    else if(id>=65 && id<=72){cmd.order=Order::Hue;cmd.parameter=(id-65)/8.;}
    else if(id==73 || id==75){cmd.order=Order::TintStep;cmd.parameter=id==73?-.075:.075;}
    else if(id==8)cmd.order=Order::Open;
    else if(id>=20 && id<30){cmd.book=Tool::Spell;cmd.choose=id-20;}
    else if(id>=40 && id<49){cmd.book=Tool::Sword;cmd.choose=id-40;}
    else return false;
    cmd.source=type;pressed=now;down=id;return true;
}
} // namespace ain::play
