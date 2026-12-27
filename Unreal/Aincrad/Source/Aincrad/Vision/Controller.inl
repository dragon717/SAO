        if(P.type!=4 || P.id<1 || P.id>2)continue;
        int j=int(P.id-1);
        V.ControllerSeen[j]=now;
        if(P.phase==4){
            if(UI.moving(j))UI.endMove();
            V.Bag.process(S,UI,j,{},false,true);V.Bag.padGrip[j]=false;
            V.ControllerReady[j]=false;
            L.Pad[j]={};L.AttackButton[j]={};L.Trigger[j]=L.Button[j]=L.Back[j]=false;L.Stick[j][0]=L.Stick[j][1]=0;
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
        if(target>=0){
            UI.changeFocus(target,S.elapsed);
            if(trig || a)UI.hold(target);
        }
        if(!trig&&!a&&!b&&!H.held && std::hypot(L.Stick[j][0],L.Stick[j][1])<=.18)V.ControllerReady[j]=true;
        if(P.phase!=1 && !L.Neutral && V.ControllerReady[j]){
            if(b && !L.Back[j])C.order=field::Order::Back;
            const bool blocked=target<0 && UI.blocksRay(origin,ray);
            if(a && !L.Button[j] && !blocked){
                if(j!=S.dominant && S.canPlay() && S.sim.boar.active() && !UI.enabledControl(target))
                    K.lockAt(S,origin,ray,true);
                else
                if(S.mode==field::Entry::Idle || S.mode==field::Entry::Paused)submit(3,field::InputType::Controller);
                else if(UI.enabledButton(target))submit(target,field::InputType::Controller);
                else if(target==32){
                    ain::V uv;
                    if(UI.mapRay(origin,ray,uv) && UI.mapGrab(j,uv))UI.mapRelease();
                }else if(target<0){
                    if(S.kept.fruit.hand>=0)C.bite=true;
                    else C.interact=true;
                }
            }
            const bool press=trig&&!L.Trigger[j], release=!trig&&L.Trigger[j];
            const auto pull=origin+ray*UI.reach()-base;
            if(press && UI.slider(target))UI.beginSlider(j,0,target);
            if(press && (target==90 || field::ArmWindows::handle(target)))UI.beginMove(j,pull,0,target);
            if(press && target==32){
                ain::V uv;if(UI.mapRay(origin,ray,uv))UI.mapGrab(j,uv);
                L.AttackButton[j]={};
            }
            if(UI.moving(j) && !UI.movingTouch){
                if(UI.chart.panning){
                    ain::V uv;
                    if(!UI.mapRay(origin,ray,uv) || !UI.chart.pan(uv))UI.mapRelease(true);
                    else if(!trig)UI.mapRelease();
                }else if(!trig)UI.endMove();
                else if(UI.sliding)UI.slideRay(C,origin,ray);
                else UI.moveTo(pull);
            }
            else if(press && (blocked || target==7 || (UI.enabledControl(target) && !UI.enabledButton(target)))){L.AttackButton[j]={};}
            else if(press && UI.enabledButton(target))submit(target,field::InputType::Controller);
            else if(trig && !L.Trigger[j] && S.page==field::Page::Hidden && S.treasureRay(origin,ray))
                C.treasurePick=S.treasureRay(origin,ray);
            else if(j==S.dominant && S.canPlay()){
                X.source=field::xr::Source::Controller;C.hasRay=true;C.ray=ray;C.rayOrigin=origin;
                L.AttackButton[j].route(C,press,release,true);
            }
        }
        L.Trigger[j]=trig;L.Button[j]=a;L.Back[j]=b;
    }
    if(L.PendingTap && !V.TapLeft && UI.enabledButton(L.TapTarget))UI.hold(L.TapTarget);
    bool busy=false;
    for(int j=0;j<2;j++){
        if(L.Pad[j].valid && now-V.ControllerSeen[j]>.23){
            if(UI.moving(j))UI.endMove();
            V.Bag.process(S,UI,j,{},false,true);V.Bag.padGrip[j]=false;
            L.Pad[j]={};L.AttackButton[j]={};V.ControllerReady[j]=false;L.Stick[j][0]=L.Stick[j][1]=0;
            L.Trigger[j]=L.Button[j]=L.Back[j]=false;
            if(j==S.dominant)C.cancel=true;
        }
        if(L.Pad[j].valid){
            V.Fingers[j].cancel();L.Latched[j]=false;
            X.visible[j]=false;
            L.Tracking.cancel(j);

            C.palms[j]=L.Pad[j];
            auto& pad=C.palms[j];
            if(j!=S.dominant && V.ControllerReady[j] && !L.Neutral){C.drive=std::abs(L.Stick[j][1])>.18?L.Stick[j][1]:0.;C.strafe=std::abs(L.Stick[j][0])>.18?L.Stick[j][0]:0.;}
            if(S.page==field::Page::Satchel)V.Bag.aim(S,UI,pad.tip,ain::unit(pad.bladeEnd-pad.grasp.p),j);
            const bool down=pad.held && !V.Bag.padGrip[j],up=!pad.held && V.Bag.padGrip[j];
            V.Bag.padGrip[j]=pad.held;
            busy|=L.Trigger[j]||L.Button[j]||L.Pad[j].held;
            if(!L.Neutral && V.ControllerReady[j] && V.Bag.process(S,UI,j,pad,down,up)){
                if(S.kept.fruit.hand!=j)pad={};
                if(j!=S.dominant){K.drag.cancel();K.stick.release();K.tether.cancel();}
                continue;
            }
            C.itemBlocked[j]=!V.ControllerReady[j] || L.Neutral || UI.moving(j) ||
                (j==S.dominant?K.active().owned():K.shield || K.second.owned());
            if(UI.moving(j)){pad={};continue;}
            if(j!=S.dominant && S.page==field::Page::Hidden && !S.kept.fruit.stowed &&
               (S.kept.fruit.hand==j || (S.kept.fruit.hand<0 && !C.itemBlocked[j] && S.kept.fruit.touches(pad)))){
                K.drag.cancel();K.stick.release();K.tether.cancel();continue;
            }
            if(j!=S.dominant && movePad(j,pad)){
                // supportItems still needs the actual grip signal for shield retention
                if(!K.shield && !K.second.owned() && !K.shieldArmed && C.grabbing!=field::Species::Fruit)pad.held=false;
                continue;
            }
            continue;
        }
