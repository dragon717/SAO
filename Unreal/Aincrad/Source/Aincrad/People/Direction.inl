// Member functions of FSAOReel. Only this offline camera owns authored cuts.
// They never change the orientation of a headset on the player.
bool IsGameplay()const{
    return SpellTake(Scene)!=ain::visit::Action::Recall || Scene==TEXT("roll") || Scene==TEXT("tether") || Scene==TEXT("fight") ||
        Scene==TEXT("cut") || Scene==TEXT("meteor") || Scene==TEXT("storm") ||
        Scene==TEXT("loot") || Scene==TEXT("recall")||Scene==TEXT("forge")||
        Scene==TEXT("mug") || Scene==TEXT("stills") || Scene==TEXT("market")||
        Scene==TEXT("saber")||Scene==TEXT("wrist")||Scene==TEXT("clock")||Scene==TEXT("ascent")||Scene==TEXT("bristle");
}
ain::visit::Action SpellTake(const FString& id)const{
    using A=ain::visit::Action;
    if(id==TEXT("fire"))return A::Fire;
    if(id==TEXT("frost"))return A::Frost;
    if(id==TEXT("gale"))return A::Gale;
    if(id==TEXT("bloom"))return A::Bloom;
    if(id==TEXT("vortex"))return A::Vortex;
    if(id==TEXT("tornado"))return A::Tornado;
    if(id==TEXT("time"))return A::Time;
    if(id==TEXT("water"))return A::Water;
    return A::Recall;
}
void Shoot(FFieldRuntime& L,field::Model& live,ain::V& eye,ain::V& target,double& fov,int frame){
    using namespace ain::play;
    using ain::V;
    using A=ain::visit::Action;
    using Move=ain::people::Motion;
    auto& people=*L.People;
    auto& s=L.Game;
    const bool probe=Scene==TEXT("stills");
    FString shot=Scene;
    int n=frame;
    if(probe){
        static const TCHAR* slots[]={TEXT("mug"),TEXT("saber"),TEXT("wrist"),TEXT("roll"),TEXT("roll"),
            TEXT("tether"),TEXT("fight"),TEXT("fight"),TEXT("meteor"),TEXT("meteor"),TEXT("cut"),
            TEXT("loot"),TEXT("recall"),TEXT("market"),TEXT("forge"),TEXT("clock")};
        static const int marks[]={32,16,23,36,45,26,67,115,78,96,31,51,27,68,39,16};
        int id=frame%16;shot=slots[id];n=marks[id];
        if(LastStudy!=id){
            people.HideAll();Play={};s=Session{};s.mode=Entry::Field;s.page=Page::Hidden;
            LastStudy=id;LastSound=0;
        }
    }
    const double t=n/30.;
    auto& hero=people.Figures[0];
    // Offline first-person shots retain the upper arm as it crosses the
    // lower edge of the lens. The headset renders the user's physical arm.
    auto sleeve=[&](V wrist,int hand){
        const V forward=unit(flat(target-eye));
        const V side=cross(forward,Z)*(hand?1.:-1.);
        const V shoulder=eye+side*.204-forward*.115-Z*.246;
        const V reach=wrist-shoulder;
        const double span=length(reach);
        const V axis=unit(reach),pole=side*.59-Z;
        const V out=unit(pole-axis*dot(pole,axis));
        const double depth=std::clamp(span*.5+.012,.04,span*.64);
        const double bend=std::sqrt(std::max(.001,.317*.317-depth*depth));
        const V elbow=shoulder+axis*depth+out*bend;
        const V back=unit(elbow-wrist);
        const V u=unit(cross(back,std::abs(back.z)>.9?Y:Z)),v=cross(back,u);
        const double cuff=shade(dye::Leather,.46),seam=shade(dye::Leather,.31);
        const double edge=shade(dye::Brass,.47),blue=shade(dye::Deep,.67),iron=shade(dye::Iron,.59);
        const double end=length(elbow-wrist);
        live.line(elbow,shoulder,.067,.086,blue,20);
        live.ball(elbow,{.072,.073,.075},blue,17,9);
        turnedFitting(live,wrist,u,v,24,{
            {.026,.037,seam},{.033,.045,edge},{.036,.048,cuff},{.046,.048,edge},
            {.049,.047,seam},{.052,.046,cuff},{.122,.056,cuff},{.178,.06,seam},
            {.181,.062,edge},{.185,.062,cuff},{.193,.062,edge},{.196,.061,iron},
            {.215,.064,blue},{std::max(.218,end),.067,0}});
        for(int i=0;i<8;i++){
            V d=u*std::cos(i*ain::pi/4)+v*std::sin(i*ain::pi/4);
            live.line(wrist+back*.056+d*.047,wrist+back*.175+d*.06,.00125,.0018,seam,5);
            live.ball(wrist+back*.185+d*.061,{.0028,.0028,.0028},edge,6,4);
        }
        return elbow;
    };
    auto showGrip=[&](const Weapon& w,bool reached){
        const V front=unit(cross(w.axis,w.across));
        const V normal=-w.across;
        const V originPoint=reached?w.center:s.head()+V{.223,.47,-.37};
        auto& rig=people.Cast.arms[1];using Source=ain::people::Cast;
        auto fingers=rig.script(w.tool==Tool::Sword?renhands::Pose::Sword:renhands::Pose::Staff,
            Source::source(originPoint),Source::source(front),Source::source(normal),reached?.99f:float(.17+.63*smooth((n-16.)/9.)));
        Finger actual;actual.valid=actual.hasJoints=true;
        for(int i=0;i<21;i++)actual.joints[i]=Source::game(fingers[i]);
        Weapon::Contact grip;
        if(!Weapon::palm(actual,1,grip))return;
        V delta=originPoint-grip.p;
        for(auto& pt:fingers)pt=pt+Source::source(delta);
        const V wrist=Source::game(fingers[0]);
        const V elbow=sleeve(wrist,1);
        hero.State.clear();
        people.Cast.palmMesh(hero.State.parts[ain::people::Hands],1,fingers,elbow);
        people.Show(0,0);
    };
    if(shot==TEXT("bristle")){
        // A quiet grazing beat before the fight, using the live animal rig.
        s.elapsed=s.sim.now=t+8.82;
        auto at=s.sim.boar.p;
        double angle=1.16-.469*smooth(t/3.3);
        eye=at+V{2.39*std::sin(angle),-2.39*std::cos(angle),.684+.073*smooth(t/3.2)};
        target=at+V{0.,-.238,.58};fov=56.;
        objects(live,s);boar(live,s);return;
    }
    if(shot==TEXT("ascent")){
        const double u=smooth(t/6.44);
        const V ring=V{0,ain::stairEnd+22.,ain::levelRise+4.14}-origin;
        eye=ring+V{3.49-6.27*u,-13.86+5.63*u,-2.31+1.53*u};
        target=ring+Z*(.73-.31*u);fov=66.-10.*u;
        s.elapsed=s.sim.now=t;
        s.player.foot=V{eye.x+origin.x,eye.y+origin.y,ain::levelRise};
        s.player.eyeZ=eye.z+origin.z;
        return;
    }
    if(shot==TEXT("market")||shot==TEXT("forge")||shot==TEXT("clock")){
        const bool smith=shot==TEXT("forge");
        const bool clock=shot==TEXT("clock");
        const V marker=(clock?V{.12,-4847.6,1.65}:smith?V{72.1,-4754.,1.33}:V{72.94,-4789.,1.28})-origin;
        const double u=smooth(t/5.);
        eye=clock?marker+V{.32*u,6.02*u,.26*u}:marker+V{-3.18+.86*u,-1.33+2.01*u,.19};
        target=clock?marker+V{.12,42.,6.-2.8*u}:marker+V{0.,0.,.0};
        if(shot==TEXT("market")){
            eye={70.64-origin.x,-4787.61-origin.y-.32*t,1.74-origin.z};
            target={72.62-origin.x,-4789.-origin.y,1.41-origin.z};
        }
        if(smith){
            eye={69.92-origin.x,-4754.85-origin.y+.25*t,1.65-origin.z};
            target={71.88-origin.x,-4754.-origin.y,1.26-origin.z};
        }
        fov=clock?76.:smith?55.:56.;
        if(smith){eye.y+=.035;target.z+=.118;fov=61.;}
        s.elapsed=s.sim.now=t;
        s.player.foot=eye+origin-Z*1.65;s.player.eyeZ=eye.z+origin.z;
        V dir=target-eye;s.player.yaw=std::atan2(dir.x,dir.y);s.player.pitch=std::atan2(dir.z,ain::length(flat(dir)));
        people.Populate(s);
        return;
    }
    if(shot==TEXT("mug")||shot==TEXT("saber")||shot==TEXT("wrist")){
        s.elapsed=s.sim.now=t;
        V foot{1.61,1.59,0.};
        const bool facial=shot==TEXT("mug"),hilt=shot==TEXT("wrist");
        const double phase=facial?std::fmod(t/2.5,1.):hilt?std::fmod(t/1.61,1.):sat(t/1.84);
        const V focus=foot+V{-.13,-2.,1.64};
        people.Cast.evaluate(hero.State,facial?Move::Idle:hilt?Move::Ready:Move::Slash,phase,
            foot,ain::pi,0,t+18.42,true,facial?Tool::Palm:Tool::Sword,1,.09,-1.,&focus);
        people.Show(0,0);
        const auto& pose=hero.State.pose;
        drawWeapon(live,hero.State.prop);
        if(facial){
            auto a=-.61+.92*smooth(t/4.4);
            eye=foot+V{std::sin(a)*1.54,-std::cos(a)*1.54,1.61};
            target=pose.eyes-Z*.093;fov=39.;
        }else if(hilt){
            target=hero.State.prop.center+hero.State.prop.axis*.076;
            eye=target+V{-.72,-.31+.18*t,.123};
            fov=47.;
        }else{
            eye=foot+V{2.36-1.47*t,-3.26,1.12};
            target=pose.hip+Z*.22;fov=60.;
        }
        objects(live,s);boar(live,s);
        return;
    }
    A kind=shot==TEXT("roll")?A::Roll:shot==TEXT("tether")?A::Pull:shot==TEXT("fight")?A::Skirmish:
        shot==TEXT("cut")?A::Cut:shot==TEXT("meteor")?A::Meteor:shot==TEXT("storm")?A::Storm:
        shot==TEXT("loot")?A::Loot:SpellTake(shot);
    Play.to(s,L.Base,kind,n);
    auto& pig=s.sim.boar;
    const V animal=pig.p+Z*.66;
    eye=s.head();target=animal;
    fov=72.;
    if(kind==A::Roll){
        const V base=s.feet();
        const double q=sat((t-27./30.)/1.18);
        const double along=smooth((t-.15)/2.89);
        target=base+Z*(.91-.36*std::sin(q*ain::pi));
        eye=V{5.43-1.31*along,-.83+1.97*along,1.09};
        fov=55.;
        Move move=q>0&&q<1?Move::Roll:Move::Ready;
        if(move==Move::Roll)people.Cast.evaluateRoll(hero.State,q,base,0.,0.,0,s.sim.now,true,Tool::Sword,1);
        else people.Cast.evaluate(hero.State,move,0.,base,0.,0,s.sim.now,true,Tool::Sword);
        people.Show(0,0);drawWeapon(live,hero.State.prop);
    }else if(kind==A::Pull||kind==A::Skirmish){
        const double approach=smooth((t-.25)/.93);
        const double hit1=smooth((t-2.067)/.16)*(1.-smooth((t-2.231)/.126));
        const double hit2=smooth((t-2.667)/.16)*(1.-smooth((t-2.831)/.126));
        const double attack=hit1+hit2;
        const double prize=kind==A::Skirmish?smooth((t-4.61)/1.14):0.;
        const double nearFace=smooth((2.36-length(flat(pig.p-s.feet())))/1.21);
        eye=s.head()+V{.088,-.071,-.027};
        V look=animal+pig.facing*(.331*nearFace)-Z*(.057*nearFace);
        // A punch moves the head of the animal relative to a steady lens.
        // Looking directly at the displaced centre would erase the recoil.
        const double stable=smooth((n-33.)/11.)*(1.-smooth((n-108.)/21.));
        look=look*(1-stable)+(s.feet()+V{.045,.89,.632})*stable;
        target=look*(1-prize)+(s.kept.chest.p+Z*.49)*prize;
        fov=81.+7.*nearFace-28.*prize;

        if(kind==A::Skirmish&&t>3.12&&t<4.9){
            const double u=smooth((t-3.51)/.36);
            auto& w=Play.held;w.tool=Tool::Sword;w.state=Weapon::State::Gripped;
            double recovery=smooth((t-3.91)/.73),lower=smooth((t-4.34)/.49);
            w.center=eye+V{.29-.52*u+.43*recovery,.47-.26*lower,-.143-.294*u-.16*recovery-.61*lower};
            w.axis=unit(V{.57-1.16*u+.91*recovery,.78-.31*lower,.72-1.22*u+.36*recovery});
            const auto across=V{-.78,0,-.62};
            w.across=unit(across-w.axis*dot(w.axis,across));
            drawWeapon(live,w);
            showGrip(w,true);
        }
        if(kind==A::Pull||n<94){
            int j=(kind==A::Pull || n<60)?0:1;
            const double leave=kind==A::Skirmish?smooth((n-51.)/9.):0.;
            const double arrive=1.-smooth((n-60.)/5.);
            const double retract=smooth((n-87.)/7.);
            const V point=j?s.head()+V{.259-.214*attack+.058*hit2,.219+.218*attack-.12*retract,
                -.429-.249*attack-.31*arrive-.44*retract}:
                s.head()+V{-.245,.61-.177*approach-.13*leave,-.161-.258*approach-.44*leave};
            auto& h=people.Cast.arms[j];using Source=ain::people::Cast;
            const V f=j?unit(Y-Z*.68):unit(Y-Z*.23);
            auto marks=h.script(renhands::Pose::Sword,Source::source(point),Source::source(f),Source::source(j?-X:X),
                float(j?.93:smooth((t-.33)/.27)));
            hero.State.clear();
            V elbow=sleeve(point,j);
            people.Cast.palmMesh(hero.State.parts[ain::people::Hands],j,marks,elbow);
            people.Show(0,0);
            if(!j && n<60){
                auto link=Play.input;
                link.pullPoint=Source::game((marks[5]+marks[17])*.5f);
                Play.tether.draw(live,s,link);
            }
        }else if(t<=3.12 || t>=4.9)hero.Hide();
    }else if(ain::visit::spellFor(kind)>=0){
        constexpr int hue[]={dye::Orange,dye::Ice,dye::Dew,dye::Green,dye::Heat,dye::Indigo,dye::Glacier,dye::Gold,dye::Flare,dye::Blue};
        eye=s.head();target=Play.viewAt;fov=Play.lens;
        showGrip(Play.held,true);
        drawWeapon(live,Play.held,hue[s.magic],ChargeState::read(s).fill);
    }else if(kind==A::Recall){
        target=s.head()+V{.014,.93,-.882+.39*smooth((n-24.)/27.)};fov=83.;
        drawWeapon(live,Play.held);
        if(Play.held.held())showGrip(Play.held,true);
        else{
            Weapon targetHand;targetHand.axis=Z;targetHand.across=X;targetHand.tool=Tool::Sword;
            showGrip(targetHand,false);
        }
    }else if(kind==A::Loot){
        V centre=s.kept.chest.p;
        eye=centre+V{.34-.13*smooth(t/3.5),-1.29+.19*smooth(t/3.),1.38};
        target=centre+Z*.541;fov=53.;
    }else{
        double arc=smooth((t-1.)/1.53)*(1.-smooth((t-2.65)/.83));
        eye=V{-2.71,1.,1.65};
        target=V{.62,11.4,2.07};
        if(kind==A::Meteor)target=V{2.1,12.,3.46+5.95*arc};
        if(kind==A::Storm){eye={.02,.57,1.58};target=V{.2,13.,6.41+5.06*std::sin(4.*smooth(t/34.))};}
        fov=kind==A::Meteor?88.:77.;
        const V forward=unit(target-eye),side=unit(cross(forward,Z)),up=unit(cross(side,forward));
        auto& staff=Play.held;staff.tool=Tool::Spell;staff.state=Weapon::State::Gripped;staff.clock=t;
        const double slash=kind==A::Cut?smooth((n-26.)/9.):0.;
        const double windup=kind==A::Meteor?smooth((t-.34)/1.46)*(1.-smooth((t-2.41)/.24)):0.;
        const double release=kind==A::Meteor?smooth((t-2.44)/.23)*(1.-smooth((t-2.75)/.69)):0.;
        double kick=0;
        for(auto it=s.events.rbegin();it!=s.events.rend();++it){
            double dt=s.elapsed-it->time;
            if(dt>1.)break;
            if(it->cue==Sound::Thunder && it->element==Element::Water)
                kick+=.42*std::sin(sat(dt/.34)*ain::pi)*std::exp(-dt*1.7);
            if(it->cue==Sound::Rumble && it->element==Element::Meteor)
                kick+=std::sin(sat(dt/.46)*ain::pi)*std::exp(-dt*1.9)*(it->pos.z<1.05?1.:.56);
        }
        const double settle=kind==A::Storm?smooth((t-3.)/4.)*(1.-smooth((t-53.4)/3.8)):0.;
        const double rest=smooth((t-1.15)/.94)*slash;
        const double breath=.006*std::sin(t*2.57);
        staff.center=eye+forward*(.69-.057*windup+.09*release-.044*kick)+side*(.345-.62*slash+.49*rest)
                         -up*(.31+.052*arc+.13*slash-.091*windup+.035*release+.142*kick+breath+.196*settle);
        staff.axis=unit(up+forward*(.53-.37*windup+.98*release+.53*kick)-side*(.32+slash-.77*rest+.18*windup));
        staff.across=unit(cross(forward,staff.axis));
        showGrip(staff,true);
        drawWeapon(live,staff,kind==A::Meteor?dye::Orange:dye::Ice,ChargeState::read(s).fill);
    }
    objects(live,s);boar(live,s);
    drawArts(live,s);drawWeather(live,s);
}
