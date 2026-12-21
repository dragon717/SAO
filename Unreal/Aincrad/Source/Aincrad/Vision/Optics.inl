// Camera-space effects are submitted as world primitives. Only the view
// extension projects them, against each eye's final late-updated matrices.
void PublishOptics(FFieldRuntime& L){
    using namespace ain::play;
    using Kind=SAOOptics::EKind;
    auto& V=L.Vision;auto& S=L.Game;auto& UI=L.UI;
    if(!V.Optics)return;
    TArray<SAOOptics::FPane> shapes;
    const double now=S.elapsed;
    const auto& C=V.Controls;
    auto panel=[&](const Pose& pose,double radius,double x,double y,double w,double h,double corner,double lift,uint32 control){
        // Use both ends of the arc, not the diameter of a flat chord.
        auto position=[&](double u,double v){return pose.at(arc::point(u,v,radius));};
        ain::V centre=position(x,y);
        auto travel=centre-S.head();
        double d=length(travel);
        if(d<.32 || d>1.75 || dot(unit(travel),S.aim())<.51)return;
        // Passive refraction stays subtle. Magnification decays to zero
        // beyond the actual target; a side glance cannot magnify other UI.
        lift*=smooth((dot(unit(travel),S.aim())-.59)/.27);
        ain::V across=(position(x+w*.5,y)-position(x-w*.5,y))*.5;
        ain::V up=pose.r.z*(h*.5);
        SAOOptics::FPane item;
        item.Kind=Kind::Panel;item.Interaction=control;item.Position=FieldCM(centre);
        item.HalfWidth=FieldCM(across);item.HalfHeight=FieldCM(up);
        item.Radius=float(sat(corner/std::min(w*.5,h*.5)));item.Focus=float(lift);
        item.Strength=1.f;item.Phase=float(std::fmod(now,600.));
        shapes.Add(item);
    };
    auto radialEffect=[&](Kind kind,ain::V center,double extent,double strength){
        if(!(extent>.002)||ain::length(center-S.head())<.12)return;
        auto to=ain::unit(center-S.head());
        auto axis=ain::unit(cross(to,Z));
        if(length(axis)<.5)axis=X;
        SAOOptics::FPane item;
        item.Kind=kind;item.Position=FieldCM(center);
        item.HalfWidth=FieldCM(axis*extent);item.HalfHeight=FieldCM(unit(cross(axis,to))*extent);
        item.Strength=float(strength);item.Phase=float(std::fmod(now,600.));
        shapes.Add(item);
    };
    if(S.mode==Entry::Field){
        if(S.attack.casting && S.attack.tool==Tool::Spell){
            if(S.attack.index==5){
                auto hole=legacySpell::horizon(S.attack);
                radialEffect(Kind::Singularity,hole.center,hole.radius*1.5,1.);
            }else if(S.attack.index==9){
                auto ball=legacySpell::waterHeld(S.attack);
                radialEffect(Kind::Water,ball.center,ball.radius,1.);
            }
        }
        for(const auto& b:S.sim.bolts)if(b.element==Element::Water){
            auto ball=legacySpell::waterShot(b);
            radialEffect(Kind::Water,ball.center,ball.radius,1.);
        }
        int count=0;
        for(auto it=S.events.rbegin();it!=S.events.rend()&&count<3;++it){
            double age=now-it->time;
            if(age>1.04)break;
            if(it->cue==Sound::Ignition||(it->cue==Sound::Rumble && it->element==Element::Meteor)){
                double scale=it->cue==Sound::Ignition?1.12:2.03;
                radialEffect(Kind::HotAir,it->pos+Z*(age*.94),scale*(.23+smooth(age*2.61)),1.-smooth(age/1.04));
                count++;
            }
        }
        const auto& kit=V.Kit;
        if(kit.streak>=2 && !kit.bodyVisible){
            auto a=kit.trail[0],b=kit.trail[kit.streak-1];
            auto mid=(a+b)*.5,axis=unit(a-b),normal=unit(cross(axis,mid-S.head()));
            double span=length(a-b);
            if(span>.008 && length(normal)>.5){
                SAOOptics::FPane item;
                item.Position=FieldCM(mid);item.Kind=Kind::Air;
                item.HalfWidth=FieldCM(axis*(span*.5+.055));
                item.HalfHeight=FieldCM(normal*std::clamp(.048+.22*span,.05,.18));
                item.Strength=float(std::clamp(L.Input.sweepSpeed/5.,.18,1.));
                item.Phase=float(std::fmod(now,600.));shapes.Add(item);
            }
        }
    }
    if(!V.Kit.bodyVisible){
        if(S.mode==Entry::Field && S.page==Page::Hidden){
            // The weapon gets a tracking region, never a magnifying lens.
            // Match actual visible length and reject occluded handles.
            auto drop=[&](const Weapon& w,uint32 id){
                if(!w.grounded() || !V.Kit.clearPath(S,S.head(),w.center))return;
                const auto end=w.tip();
                const auto butt=w.center-w.axis*(w.tool==Tool::Sword?.16:.52);
                const auto middle=(end+butt)*.5;
                auto normal=unit(cross(w.axis,middle-S.head()));
                if(length(normal)<.98)return;
                SAOOptics::FPane item;
                item.Kind=Kind::HoverOnly;item.Interaction=id;
                item.Position=FieldCM(middle);item.HalfWidth=FieldCM((end-butt)*.5);
                item.HalfHeight=FieldCM(normal*.078);item.Radius=.93f;
                shapes.Add(item);
            };
            drop(V.Kit.sword,129);drop(V.Kit.staff,130);drop(V.Kit.second,131);
        }
        if(V.Hands.Mesh->IsVisible() && C.showStatus && C.orbit.initialized){
            const auto& o=C.orbit;
            // Never project a lens or tracking area for the read-only glass.
            panel(o.diagnostic,o.range,0,o.height*.448,.092,.018,.009,V.HandleLift,128);
        }
        if(UI.count>0 && V.Main.Mesh->IsVisible())for(int k=0;k<UI.count;k++){
            auto b=UI.panels[k];if(b.opacity<.84 || !field::Interface::button(b.id))continue;
            double dx=(b.x-800.)/Interface::ppm,dy=(450.-b.y)/Interface::ppm;
            panel(UI.plane,arc::menuRadius,dx,dy,b.w/Interface::ppm,b.h/Interface::ppm,
                b.radius/Interface::ppm,V.Lifts[b.id],uint32(b.id));
        }
    }
    V.Optics->Submit(MoveTemp(shapes));
}
