#pragma once
#include "Play/WorldDrag.h"
#include "Play/WeaponDraw.h"
namespace ain::play::xr {
// Select exactly once at the rising edge. A captured prop is never
// reinterpreted as locomotion after a head turn or a lost sample.
struct WorldGrip {
    Hit palm{},selected{},latched{};
    double lastPalm=-10,lastSelect=-10,started=-1;
    int hand=-1;
    bool clutch=false,selectedAnchored=false;
    V selectedHand{},openHand{};
    V start{},direction=Y;
    bool busy()const{return clutch && latched.kind!=Species::None;}
    static bool movable(const Session& s,const Hit& h){
        if(!(h.distance>.15 && h.distance<=15.))return false;
        if(h.kind==Species::Boar)return !s.defeated() && s.sim.boar.phase!=Phase::Down;
        if(h.kind==Species::Fruit)return s.kept.fruit.hand<0 && !s.kept.fruit.stowed;
        if(h.kind==Species::Splint)return h.id>=0 && h.id<int(s.sim.logs.size());
        if(h.kind==Species::Wood||h.kind==Species::Ruin)
            return h.id>=0&&h.id<int(s.sim.blocks.size())&&s.sim.blocks[h.id].free;
        return false;
    }
    void select(const Session& s,V from,V ray,int chirality){
        if(chirality!=1-s.dominant || s.page!=Page::Hidden || s.mode!=Entry::Field ||
           length(from-s.head())>1.74 || !(length(ray)>.9))return;
        // An explicit selection of empty space or a fixed structure also
        // carries intent. It wins over objects incidentally behind the palm.
        selected=s.trace(from,ray,15.);lastSelect=s.elapsed;selectedAnchored=false;
    }
    void cancel(){*this=WorldGrip{};}
    void gesture(Session& s,Command& c,DragOutput& out,int j,V eye,V wrist,V front,
                 bool tracked,bool blocked,bool open,bool occupied,bool targeting){
        if(blocked || j!=1-s.dominant || s.mode!=Entry::Field || s.page!=Page::Hidden || occupied || s.stopped){
            cancel();return;
        }
        if(!tracked){
            if(!out.consume)cancel();
            return;
        }
        // The indirect selection is an explicit event, not a live eye ray.
        // Moving the open hand to a new target cancels that pending selection.
        if(lastSelect>=0){
            if(!selectedAnchored){selectedHand=wrist-eye;selectedAnchored=true;}
            const V shift=(wrist-eye)-selectedHand;
            const V axis=unit(selected.at-eye);
            if(s.elapsed-lastSelect>.78 || length(shift-axis*dot(shift,axis))>.107)lastSelect=-10;
        }
        if(open && (!out.active || out.pushing)){
            palm={};lastPalm=-10;
            V aim=unit(front-eye);
            if(dot(aim,s.aim())>.26){
                auto hit=s.trace(eye,aim,15.);
                if(movable(s,hit)){palm=hit;lastPalm=s.elapsed;openHand=wrist-eye;}
            }
        }
        // Extending an open hand to grasp something may momentarily look
        // like a push. Only the closed edge can own an object or the world.
        if(out.pushing){
            clutch=false;latched={};
            if(out.pushReach<=.115 && (lastSelect>=0?movable(s,selected):lastPalm>=0))out.delta={};
            return;
        }
        if(!out.active){
            if(!out.consume || open){clutch=false;latched={};}
            return;
        }
        if(!clutch){
            clutch=true;started=s.elapsed;start=wrist;hand=j;direction=heading(c.yaw);
            // Recheck visibility from the current head, including blockers
            // that appeared while the fingers were closing.
            auto visible=[&](const Hit& candidate){
                if(!movable(s,candidate))return false;
                V point=candidate.at;
                if(candidate.kind==Species::Boar)point=s.sim.boar.p+Z*.68;
                if(candidate.kind==Species::Fruit)point=s.kept.fruit.pose.p;
                const auto now=s.trace(eye,point-eye,15.);
                return now.kind==candidate.kind && now.id==candidate.id && movable(s,now);
            };
            if(lastSelect>=0){
                if(visible(selected))latched=selected;
            }else if(s.elapsed-lastPalm<.32 && length(wrist-eye-openHand)<.095 && visible(palm))latched=palm;
            lastSelect=lastPalm=-10;
            if(busy())s.emit(Sound::Grip,latched.at,.34,-12);
        }
        if(!busy())return;
        out.delta={};out.yawDelta=0;
        if(!movable(s,latched))return;
        const double pull=dot(start-wrist,direction);
        // A closed hand creates attraction. Pulling back ramps it up sooner.
        double amount=std::max(smooth((pull-.009)/.13),smooth((s.elapsed-started-.09)/.23));
        if(targeting && pull<-.058)amount=0;
        c.grabbing=latched.kind;c.grabIndex=latched.id;c.pullStrength=amount;c.pullPoint=front;
    }
    V centre(const Session& s)const{
        if(latched.kind==Species::Boar)return s.sim.boar.p+Z*.71;
        if(latched.kind==Species::Fruit)return s.kept.fruit.pose.p;
        if(latched.kind==Species::Splint && latched.id>=0 && latched.id<int(s.sim.logs.size()))return s.sim.logs[latched.id].p;
        if((latched.kind==Species::Wood||latched.kind==Species::Ruin) && latched.id>=0 && latched.id<int(s.sim.blocks.size()))
            return s.sim.blocks[latched.id].position;
        return latched.at;
    }
    void draw(Model& g,const Session& s,const Command& c)const{
        if(!busy() || !movable(s,latched) || c.grabbing==Species::None || !(c.pullStrength>=0.))return;
        V end=centre(s),handPoint=c.pullPoint;
        V axis=unit(end-handPoint),u=unit(cross(axis,Z));
        if(length(u)<.5)u=X;
        V v=unit(cross(axis,u));
        const double len=length(end-handPoint),force=.33+.67*c.pullStrength;
        if(len<.19 || len>17.)return;
        auto path=[&](double t,double angle){
            double radius=(.032+.155*t*t)*(.38+.62*force);
            return handPoint+(end-handPoint)*t+(u*std::sin(angle)+v*std::cos(angle))*radius-Z*(.23*std::sin(pi*t)*(1-force));
        };
        for(int i=0;i<33;i++){
            double t=std::fmod(i*.61803+s.elapsed*(.61+.12*noise(i)),1.);t=1.-t*.95;
            double angle=i*2.39996+t*7.+s.elapsed*.82;
            V a=path(t,angle),b=path(std::max(.02,t-.052),angle-.22);
            g.line(a,b,.0014,.0051*force,shade(i%5?dye::Ice:dye::Gold,.86),4);
        }
        for(double angle:{0.,pi})for(int i=0;i<19;i++){
            auto point=[&](double t){return path(t,t*6.3+angle+s.elapsed*2.3);};
            double t=.045+.945*i/19.;
            const double wave=std::max(0.,1.-std::abs(t+(s.elapsed-started)*2.73-1.)*4.8);
            double width=(.0026+.0044*t+.0041*wave)*(.75+.25*force);
            g.line(point(t),point(t+.05),width,width*.98,shade(wave>.32?dye::Flare:dye::Glacier,.86),5);
        }
    }
};
} // namespace ain::play::xr
