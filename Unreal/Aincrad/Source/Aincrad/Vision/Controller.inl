        if(P.type!=4 || P.id<1 || P.id>2)continue;
        int j=int(P.id-1);
        V.ControllerSeen[j]=now;
        if(P.phase==4){
            V.ControllerReady[j]=false;
            L.Pad[j]={};L.Trigger[j]=L.Button[j]=L.Back[j]=false;L.Stick[j][0]=L.Stick[j][1]=0;
            if(j==S.dominant)C.cancel=true;
            continue;
        }
        auto& H=L.Pad[j];H.valid=H.controller=true;
        ain::V grip=fromTracking(ar(values+28)),ray=field::turn(-ar(values+8),L.Turn);
        ain::V origin=fromTracking(ar(values+12));
        ain::V forward=field::turn(-ar(values+24),L.Turn);
        ain::V palmUp=field::turn(ar(values+20),L.Turn);
        H.grasp={grip,{ain::unit(ain::cross(forward,palmUp)),forward,palmUp}};
        H.tip=origin;H.bladeEnd=grip+ray*.951;H.held=values[33]>.43f;
        L.Stick[j][0]=values[38];L.Stick[j][1]=values[39];
        const bool trig=values[32]>(L.Trigger[j]?.29f:.57f);
        const bool a=std::max(values[34],values[36])>.5f;
        const bool b=std::max(values[35],values[37])>.5f;
        int target=UI.selectRay(origin,ray);
        if(target>=0)UI.changeFocus(target,S.elapsed);
        if(!trig&&!a&&!b&&!H.held && std::hypot(L.Stick[j][0],L.Stick[j][1])<=.18)V.ControllerReady[j]=true;
        if(P.phase!=1 && !L.Neutral && V.ControllerReady[j]){
            if(b && !L.Back[j])C.order=field::Order::Back;
            if(a && !L.Button[j]){
                if(j!=S.dominant && S.mode==field::Entry::Field && S.sim.boar.active() && S.page==field::Page::Hidden)
                    K.lockAt(S,origin,ray,true);
                else
                if(S.mode==field::Entry::Idle || S.mode==field::Entry::Paused)submit(3,field::InputType::Controller);
                else if(S.kept.fruit.hand>=0)C.bite=true;
                else if(target>=0)submit(target,field::InputType::Controller);
                else C.interact=true;
            }
            if(trig && !L.Trigger[j] && target>=0)submit(target,field::InputType::Controller);
            else if(trig && !L.Trigger[j] && S.page==field::Page::Hidden && S.treasureRay(origin,ray))
                C.treasurePick=S.treasureRay(origin,ray);
            else if(j==S.dominant && S.page==field::Page::Hidden){
                X.source=field::xr::Source::Controller;C.hasRay=true;C.ray=ray;C.rayOrigin=origin;
                C.press|=trig&&!L.Trigger[j];C.release|=!trig&&L.Trigger[j];
            }
        }
        L.Trigger[j]=trig;L.Button[j]=a;L.Back[j]=b;
    }
    bool busy=false;
    for(int j=0;j<2;j++){
        if(L.Pad[j].valid && now-V.ControllerSeen[j]>.23){
            L.Pad[j]={};V.ControllerReady[j]=false;L.Stick[j][0]=L.Stick[j][1]=0;
            L.Trigger[j]=L.Button[j]=L.Back[j]=false;
            if(j==S.dominant)C.cancel=true;
        }
        if(L.Pad[j].valid){
            X.visible[j]=false;
            L.Hands[j].reset();

            C.palms[j]=L.Pad[j];
            auto& pad=C.palms[j];
            if(j!=S.dominant && moveHand(j,{},V.ControllerReady[j],false,&pad)){
                // supportItems still needs the actual grip signal for shield retention
                if(!K.shield && !K.second.owned() && !K.shieldArmed && C.grabbing!=field::Species::Fruit)pad.held=false;
                continue;
            }
            if(S.page==field::Page::Satchel)V.Bag.aim(S,UI,pad.tip,ain::unit(pad.bladeEnd-pad.grasp.p));
            if(!L.Neutral && V.ControllerReady[j] && V.Bag.process(S,UI,j,pad,pad.held&&!S.hand[j].held,!pad.held&&S.hand[j].held)){
                X.consumed=true;
                if(S.kept.fruit.hand!=j)pad={};
            }
            busy|=L.Trigger[j]||L.Button[j]||L.Pad[j].held;
            if(j!=S.dominant && V.ControllerReady[j] && !L.Neutral){C.drive=std::abs(L.Stick[j][1])>.18?L.Stick[j][1]:0.;C.strafe=std::abs(L.Stick[j][0])>.18?L.Stick[j][0]:0.;}
            continue;
        }
