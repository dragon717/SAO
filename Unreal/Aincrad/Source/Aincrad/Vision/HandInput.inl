// This is compiled only in AFieldPawn::Tracked for the visionOS target.
    auto& L=*State;auto& S=L.Game;auto& C=L.Input;auto& UI=L.UI;
    auto& V=L.Vision;auto& X=V.Controls;
    using Gesture=ain::hands::Action;
    auto& K=V.Kit;K.motion={};
    const double now=FPlatformTime::Seconds();
    auto pauseInput=[&](EFieldHint reason){
        V.Problem=reason;C.tracked=false;L.Neutral=true;
#if !UE_BUILD_SHIPPING
        V.LastPoll=0;
#endif
        if(V.Speech.running){field::speakSpells(false);V.Speech.stop();}
        X.cancel();K.clearInput();V.Bag.clear();L.PendingTap=0;
        for(int k=0;k<2;k++){
            L.Hands[k].reset();L.Pad[k]={};V.ControllerReady[k]=false;
            L.Stick[k][0]=L.Stick[k][1]=V.ControllerSeen[k]=0;
            L.Trigger[k]=L.Button[k]=L.Back[k]=L.Latched[k]=false;
        }
        if(reason==EFieldHint::Tracking && V.MissingSince<0)V.MissingSince=now;
        if(reason==EFieldHint::Tracking)++V.Lost;
        if(reason==EFieldHint::Boundary)++V.Bounds;
        field::pollNative(L.Messages);L.Messages.clear();
    };
    if(!V.HaveDisk || V.Problem==EFieldHint::ReadFailure){
        if(now<V.NextAttempt){pauseInput(EFieldHint::ReadFailure);return;}
        V.NextAttempt=now+1.25;
        if(!V.HaveDisk){
            if(V.Source){std::fclose(V.Source);V.Source=nullptr;}
            V.Stream=field::Regions{};
            V.HaveDisk=V.open();
        }
    }
    V.HaveFloor=V.HaveDisk && V.Stream.collision(L.Base,S.player.foot);
    if(!V.HaveFloor){pauseInput(EFieldHint::ReadFailure);return;}
    if(!GEngine || !GEngine->XRSystem.IsValid() || !GEngine->XRSystem->HasValidTrackingPosition() ||
       !GEngine->XRSystem->IsTracking(IXRTrackingSystem::HMDDeviceId)){
        pauseInput(EFieldHint::Tracking);return;
    }
    FRotator Rot;FVector Head;
    UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(Rot,Head);
    if(Head.ContainsNaN() || Rot.ContainsNaN()){pauseInput(EFieldHint::Tracking);return;}
    if(V.MissingSince>=0){
        // An origin reset is distinct from a continuous physical lean. Never
        // keep a multi-metre jump, or repeatedly teleport while out of bounds.
        auto jump=field::turn(LocalMetres(Head-L.Initial),L.Turn);
        if(now-V.MissingSince>.4 || ain::length(jump-S.headOffset)>.29 ||
           !ain::canStand(L.Base,S.player,S.player.foot+field::flat(jump))){
            V.RestoreFacing=true;L.HasPose=false;X.orbit.initialized=false;
        }
        V.MissingSince=-1;
    }
    if(!L.HasPose){
        if(V.RestoreFacing){
            L.Turn=S.player.yaw-FMath::DegreesToRadians(Rot.Yaw);
            V.RestoreFacing=false;
        }
        L.Initial=Head;L.HasPose=true;UI.initialized=false;L.Neutral=true;
    }
    C.look=true;C.yaw=FMath::DegreesToRadians(Rot.Yaw)+L.Turn;
    C.pitch=FMath::DegreesToRadians(Rot.Pitch);
    C.headOffset=field::turn(LocalMetres(Head-L.Initial),L.Turn);
    const auto base=S.feet()+field::Z*(S.player.eyeZ-S.player.foot.z);
    const ain::V eye=base+C.headOffset;
    // A lean over the fruit tray is not a step onto the tray. Only the walking
    // capsule uses Session::permitted; the user's head must never move the feet.
    if(ain::length(field::flat(C.headOffset))>2.45 ||
       !ClearHeadPath(ain::length(field::flat(C.headOffset)),[&](double F){
        return ain::canStand(L.Base,S.player,S.player.foot+field::flat(C.headOffset)*F);
    })){
        pauseInput(EFieldHint::Boundary);return;
    }
    V.Problem=EFieldHint::Clear;
    const ain::V headDirection=field::forward(C.yaw,C.pitch);
    const FTransform trackingToWorld=GEngine->XRSystem->GetTrackingToWorldTransform();
    auto fromTracking=[&](ain::V pos){return base+field::turn(pos-LocalMetres(L.Initial),L.Turn);};
    auto ar=[](const float* v){return ain::V{v[0],-v[2],v[1]};};
    // Follow locomotion, not the physical lean used to reach the controls.
    X.orbit.update(base,C.yaw,Dt,S.dominant==0);X.consumed=false;
    X.source=field::xr::Source::Head;
    // visionOS owns pre-selection hover. Head direction is not gaze.
    UI.changeFocus(-1,S.elapsed);
    V.HandleOver=false;
    if(S.page!=field::Page::Satchel || S.elapsed-V.Bag.hoverAt>.3)V.Bag.hover=-1;
    auto moveHand=[&](int j,const ain::hands::Landmarks& points,bool ok,bool blocked,const field::Finger* controller){
        field::DragInput packet;
        packet.time=now;packet.hand=j;packet.yaw=C.yaw;
        packet.head=LocalMetres(Head);packet.forward=field::turn(headDirection,-L.Turn);
        packet.feet=S.feet();packet.target=S.sim.boar.p;packet.locked=K.locked;packet.shield=K.shield;
        packet.tracked=ok;
        packet.blocked=blocked||L.Neutral||S.mode!=field::Entry::Field||S.page==field::Page::Hold||S.page==field::Page::Start||
            S.kept.fruit.hand==j||V.Bag.owner==j||X.orbit.drag>=0||X.spatialDrag!=0||S.bodyMove!=0;
        auto localPoint=[&](ain::V p){return LocalMetres(L.Initial)+field::turn(p-base,-L.Turn);};
        if(controller){
            packet.controller=true;packet.grip=localPoint(controller->grasp.p);packet.grab=controller->held;
        }else if(ok)for(int i=0;i<21;i++)packet.points[i]=localPoint(points[i]);
        // Never count grabs or lateral travel as a roll. A separate wrist
        // gesture must cross two twist peaks separated by a return stroke.
        if(!controller){
            const bool ready=!packet.blocked && !K.wasDragging && !S.stopped &&
                !S.attack.casting && S.attack.index<0 && S.cooldown<=0;
            K.rollPending=K.wrist.sample(packet.points,now,j,ok,ready);
        }else K.wrist.cancel();
        K.motion=K.drag.sample(packet);
        const auto wrist=controller?controller->grasp.p:points[0];
        const auto at=controller?controller->grasp.p:(points[5]+points[17])*.5;
        const bool spread=controller?!controller->held:ok && ain::length(points[8]-points[5])>.048 &&
             ain::length(points[12]-points[9])>.049 && ain::length(points[16]-points[13])>.042;
        const bool caught=K.shield || K.second.owned() || K.second.returning() || K.callItem!=0;
        if(ok && K.motion.active && !K.wasDragging && !caught && !K.motion.pushing && S.page==field::Page::Hidden){
            const auto pickFrom=controller?controller->tip:eye;
            const auto pickRay=controller?ain::unit(controller->bladeEnd-controller->grasp.p):ain::unit(at-eye);
            if(controller)K.tether.select(S,pickFrom,pickRay,j);
            // Preserve a recent indirect pinch, even if the user's resting
            // wrist happens to line up with a different item on the floor.
            int item=(!controller && K.tether.lastSelect>=0 && S.elapsed-K.tether.lastSelect<.78)?
                0:K.pickWeapon(S,pickFrom,pickRay);
            if(item){K.requestRecall(item,S.elapsed);K.motion={};K.drag.cancel();return true;}
        }
        K.tether.gesture(S,C,K.motion,j,eye,wrist,at,ok,packet.blocked,spread,caught,K.locked);
        return K.motion.consume;
    };
    field::pollNative(L.Messages);
    auto submit=[&](int id,field::InputType source){
        if(L.Neutral)return;
        if(id==5 && S.page==field::Page::Hidden &&
           (K.wasDragging||S.attack.casting||K.staff.hold||K.sword.swinging))return;
        if(id==94||id==97){
            const auto kind=id==94?field::Tool::Sword:field::Tool::Spell;
            K.choose(kind,S.dominant,eye,headDirection,true);S.cancel();S.equipped=kind;
            C.order=field::Order::Back;V.Bag.clear();S.emit(field::Sound::Grip,eye+headDirection*.46,.43);return;
        }
        if(id==95){K.lockAt(S,eye,headDirection,true);C.order=field::Order::Back;return;}
        if(id==19 && S.mode==field::Entry::Idle){
            if(!L.bListening){L.bListening=true;L.VoiceUntil=S.elapsed+13.;field::listenNative(true);}
            return;
        }
        if(!L.Neutral && C.order==field::Order::None)UI.accept(C,id,source,S.elapsed);
    };
    for(const auto& P:L.Messages){
        auto values=P.values.data();
        if(P.type==6){
            if(P.phase==1)V.Speech.receive(P.id);
            continue;
        }
        if(P.type==5){
            L.bListening=false;
            if(P.phase==1 && S.mode==field::Entry::Idle){C.source=field::InputType::Voice;C.order=field::Order::Enter;}
            continue;
        }
        if(P.type>=1 && P.type<=3){
            const bool hasRay=P.type==1 && values[9]>.5;
            const ain::V finger=fromTracking(ar(values));
            const ain::V device=fromTracking(ar(values+10));
            const bool deviceOK=P.type==1 && values[13]>.5 && ain::length(device-eye)<1.72;
            const ain::V rayOrigin=fromTracking(ar(values+3));
            const ain::V ray=ain::unit(field::turn(ar(values+6),L.Turn));
            if(P.phase==4){
                if(L.PendingTap==P.id)L.PendingTap=0;
                if(X.spatialDrag==P.id){X.spatialDrag=0;X.orbit.drag=-1;}
                if(X.systemTap==P.id){if(!K.active().owned())C.cancel=true;X.systemTap=0;}
                continue;
            }
            ain::V hit=finger;
            const int region=int(values[14]);
#if !UE_BUILD_SHIPPING
            if(P.phase==1 && region>0){
                UE_LOG(LogTemp,Display,TEXT("SAO_SELECT system=1 control=%d"),region);
            }
#endif
            int target=UI.enabledButton(region)?region:hasRay?UI.selectRay(rayOrigin,ray):UI.selectTip(finger);
            if(P.phase==1 && !L.Neutral && !K.tether.busy() && region>=129 && region<=131 && S.page==field::Page::Hidden){
                if(int id=K.pickWeapon(S,eye,hasRay?ray:headDirection,region)){
                    K.requestRecall(id,S.elapsed);L.PendingTap=0;X.consumed=true;continue;
                }
            }
            if(hasRay && target==7)V.Bag.aim(S,UI,rayOrigin,ray);
            bool onWindow=X.showStatus && (hasRay?X.orbit.intersects(rayOrigin,ray,hit,.028):
                X.orbit.contains(finger)||X.orbit.onHandle(finger));
            if(region==128 && X.showStatus && X.orbit.initialized){
                onWindow=true;hit=X.orbit.diagnostic.at({0,0,X.orbit.height*.448});target=-1;
            }
            if(onWindow&&X.orbit.onHandle(hit))V.HandleOver=true;
            if(P.phase==1 && !L.Neutral && !K.wasDragging && !S.attack.casting && !S.attack.drawing &&
               !S.attack.cutReady && onWindow && (target<0 || S.page==field::Page::Hidden) &&
               X.orbit.beginSpatial(hit,device,deviceOK,finger,rayOrigin,ray,hasRay)){
                X.spatialDrag=P.id;L.PendingTap=0;K.drag.cancel();K.motion={};
                S.emit(field::Sound::Touch,hit,.32);
            }
            if(X.spatialDrag==P.id){
                if(P.phase==2)X.orbit.spatialMove(device,deviceOK,finger,rayOrigin,ray,hasRay,base);
                if(P.phase>=3 || X.orbit.drag!=2){X.spatialDrag=0;X.orbit.drag=-1;}
                X.consumed=true;continue;
            }
            if(P.phase==1){L.PendingTap=P.id;L.TapTarget=target;V.TapLeft=false;V.LastTapContact=now;}
            if(P.phase==2 && L.PendingTap==P.id){
                if(target>=0 && L.TapTarget<0)L.TapTarget=target;
                if(L.TapTarget>=0 && target!=L.TapTarget && (hasRay||P.type!=1))V.TapLeft=true;
                if(target>=0 && target==L.TapTarget)V.LastTapContact=now;
            }
            if(target>=0)UI.changeFocus(target,S.elapsed);
            if(hasRay && target<0 && L.TapTarget<0 && S.page==field::Page::Hidden &&
               S.mode==field::Entry::Field && !onWindow && ain::length(rayOrigin-eye)<1.74){
                X.selectUntil=S.elapsed+.13;X.selectDirection=ray;X.selectOrigin=rayOrigin;
                if(P.phase==1 && !L.Neutral){
                    const int pick=S.treasureRay(rayOrigin,ray);
                    if(pick){C.treasurePick=pick;L.PendingTap=0;X.consumed=true;continue;}
                    const int item=region==0?K.pickWeapon(S,rayOrigin,ray):0;
                    if(item){
                        K.requestRecall(item,S.elapsed);L.PendingTap=0;X.consumed=true;continue;
                    }
                    X.systemTap=P.id;
                    K.selected.select(S,rayOrigin,ray);
                    K.tether.select(S,rayOrigin,ray,int(values[15])-1);
                    if(K.selected.kind!=field::Species::Boar)K.locked=false;
                    else if(!K.locked)K.lockAt(S,rayOrigin,ray);
                }
                if(P.phase>=3)X.systemTap=0;
            }
            if(P.phase==3 && P.id==L.PendingTap){
                if(!V.TapLeft && L.TapTarget>=0 && (target==L.TapTarget || (P.type==1&&!hasRay&&now-V.LastTapContact<.13)))submit(L.TapTarget,P.type==1?field::InputType::SpatialTap:field::InputType::Finger);
                L.PendingTap=0;
            }
            continue;
        }
#include "Vision/Controller.inl"
        FXRHandTrackingState tracked;
        UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,
                    j==0?EControllerHand::Left:EControllerHand::Right,tracked);
        constexpr int indices[]={1,2,3,4,5,7,8,9,10,12,13,14,15,17,18,19,20,22,23,24,25};
        bool valid=tracked.bValid && tracked.TrackingStatus==ETrackingStatus::Tracked && tracked.HandKeyLocations.Num()>=26;
        ain::hands::Landmarks joints{};
        auto& bones=X.joints[j];
        ain::V localWrist{};
        if(valid)for(int i=0;i<26;i++){
            // OpenXRHandTracking::GetAllKeypointStates has ALREADY applied
            // TrackingToWorld. Undo it exactly once, just for the UE hand API.
            FVector worldPoint=tracked.HandKeyLocations[i];
            if(worldPoint.ContainsNaN()){valid=false;break;}
            FVector local=trackingToWorld.InverseTransformPosition(worldPoint);
            if(local.ContainsNaN() || local.IsNearlyZero()){valid=false;break;}
            if(i==1)localWrist=LocalMetres(local);
            bones[i]=fromTracking(LocalMetres(local));
            if(ain::length(bones[i]-eye)>1.7){valid=false;break;}
        }
        if(valid){
            for(int i=0;i<21;i++)joints[i]=bones[indices[i]];
            valid=field::xr::validJoints(joints,eye);
        }
        auto& tracker=L.Hands[j];
        if(valid && (ain::length(localWrist-V.LastHandLocal[j])>.000012 ||
                     ain::length(joints[8]-joints[0]-(tracker.tip-tracker.wrist))>.000018))L.LastHandChange[j]=now;
        V.LastHandLocal[j]=localWrist;
        if(now-L.LastHandChange[j]>.33 && !K.wasDragging && !K.active().held())valid=false;
        const bool holding=j==S.dominant?K.active().owned():(K.second.owned()||K.shield);
        const bool inPlay=S.mode==field::Entry::Field && S.page==field::Page::Hidden;
        const bool pointing=valid && ain::length(joints[8]-joints[5])>.044 &&
            (ain::length(joints[12]-joints[9])<.054 || ain::length(joints[16]-joints[13])<.046);
        // A finger brushing a HUD while grasping or walking is not a button.
        const bool canTouch=!inPlay || (!holding && pointing && !K.wasDragging);
        const int touch=valid&&canTouch?UI.selectTip(joints[8]):-1;
        bool diagnostic=X.showStatus && valid && canTouch &&
            (X.orbit.contains(joints[8]) || X.orbit.onHandle(joints[8]));
        if(diagnostic&&X.orbit.onHandle(joints[8]))V.HandleOver=true;
        // Proximity alone cannot disarm the open hand. Only an actual UI
        // capture, menu or item owner consumes the locomotion hand.
        bool walking=j!=S.dominant && moveHand(j,joints,valid,V.Bag.owner==j,nullptr);
        if(valid){
            double extension=ain::length(joints[8]-eye);
            if(V.LastArmAt<=0){
                V.ReachEstimate=std::clamp(ain::length(joints[9]-joints[0])*6.18+.065,.50,.73);
                V.LastArmAt=now;
            }
            if(extension>.40 && extension<1.06 && !tracker.pinched && !K.motion.active){
                const double candidate=std::clamp(extension-.033,.47,.80);
                V.ReachEstimate=std::max(V.ReachEstimate,candidate);
                K.nearArc=std::clamp(V.ReachEstimate,.47,.82);
            }
        }
        auto action=tracker.sample(joints,now,valid,walking||diagnostic||X.orbit.drag>=0||V.Bag.owner>=0||
                         S.kept.fruit.hand>=0||S.attack.casting,field::heading(C.yaw+ain::pi/2),field::Z);
        X.visible[j]=tracker.reading.valid;
        if(!tracker.reading.valid){
            L.Latched[j]=false;
            V.Bag.process(S,UI,j,{},false,true);
            if(X.orbit.drag==j)X.orbit.drag=-1;
            if(j==S.dominant && (S.attack.casting || S.attack.drawing || S.attack.cutReady))C.cancel=true;
            continue;
        }
        auto& H=C.palms[j];
        H.valid=true;H.hasJoints=true;H.joints=joints;H.held=tracker.pinched;H.grasp.p=tracker.pin;H.tip=tracker.tip;
        ain::V fy=ain::unit(joints[9]-joints[0]),fx=ain::unit(joints[5]-joints[17])*(j==0?1.:-1.);
        ain::V fz=ain::unit(ain::cross(fx,fy));
        H.grasp.r={ain::unit(ain::cross(fy,fz)),fy,fz};
        H.bladeEnd=H.grasp.p+H.grasp.r.y*.94;
        busy|=tracker.pinched;
        if(walking){H.held=C.grabbing==field::Species::Fruit;H.bladeEnd={};continue;}
        if(S.kept.fruit.hand==j && field::Weapon::hooks(H)>=2)H.held=true;
        if(!L.Neutral && (!holding || !inPlay) && V.Bag.process(S,UI,j,H,action==Gesture::Press,action==Gesture::Release)){
            X.consumed=true;
            if(S.kept.fruit.hand!=j)H={};
            if(V.Bag.owner==j||S.kept.fruit.hand==j)V.PropAt=0;
            continue;
        }
        if(!L.Neutral && diagnostic && !S.attack.casting && !S.attack.drawing && !S.attack.cutReady && touch<0 &&
           (action==Gesture::Press || X.orbit.onHandle(H.tip))) {
            if(X.orbit.onHandle(H.tip) && X.orbit.begin(j,H.tip,action==Gesture::Press?H.grasp.p:H.tip)){
                V.DragButton=action!=Gesture::Press;L.PendingTap=0;K.drag.cancel();K.motion={};
                S.emit(field::Sound::Touch,H.tip,.31);
            }
        }
        if(X.orbit.drag==j){
            if(V.DragButton){
                if(!X.orbit.followFinger(j,H.tip,base))V.DragButton=false;
            }else{
                X.orbit.move(j,H.grasp.p,base);
                if(!tracker.pinched)X.orbit.drag=-1;
            }
            X.consumed=true;
            H={};continue;
        }
        if(X.spatialDrag || X.orbit.drag>=0){if(!holding)H={};continue;}
        if(action!=Gesture::None){X.action[j]=action;X.until[j]=S.elapsed+.53;}
        if(touch>=0 && !L.Latched[j])submit(touch,field::InputType::Finger);
        L.Latched[j]=touch>=0;
        if(touch>=0)UI.changeFocus(touch,S.elapsed);
        if(L.Neutral)continue;
        if(holding && inPlay && tracker.stable!=ain::hands::Shape::Two)continue;
        if(action==Gesture::MenuDown)C.order=field::Order::Back;
        if(action==Gesture::ToolsUp)C.order=field::Order::Spells;
        if(action==Gesture::Close && S.page!=field::Page::Hidden)C.order=field::Order::Back;
        if(action==Gesture::Cancel && j==S.dominant)C.cancel=true;
        if(action==Gesture::Press && S.kept.fruit.hand>=0 && j!=S.kept.fruit.hand && S.kept.fruit.dwell>.18)C.bite=true;
        if(S.page!=field::Page::Hidden || touch>=0 || diagnostic)continue;
        if(action==Gesture::Press && !C.treasurePick)
            C.treasurePick=S.treasureTarget(H.grasp.p);
        if(j==S.dominant && tracker.stable==ain::hands::Shape::Point && !K.active().held()){
            C.hasRay=true;C.rayOrigin=H.grasp.p;C.ray=ain::unit(H.tip-joints[5]);
            X.source=field::xr::Source::Finger;
        }
    }
    if(!busy)L.Neutral=false;
    V.Bag.sync(UI,S);
    if(K.selected.active && !L.Pad[S.dominant].valid){
        K.selected.apply(S,C,eye);
        if(C.worldPin)X.source=field::xr::Source::Selection;
    }
    if(!C.worldPin && X.selectUntil>=S.elapsed && S.page==field::Page::Hidden && !L.Pad[S.dominant].valid){
        C.hasRay=true;C.ray=X.selectDirection;C.rayOrigin=X.selectOrigin;
        X.source=field::xr::Source::Selection;
    }
    K.homeForward=field::heading(X.orbit.yaw);
    if(S.mode==field::Entry::Field && S.page!=field::Page::Hidden && !X.consumed &&
       K.motion.active && (ain::length(K.motion.delta)>.0001 || std::abs(K.motion.yawDelta)>.0001) &&
       C.order==field::Order::None && C.choose<0 && V.Bag.owner<0 && !S.attack.casting){
        // A clear non-dominant movement dismisses an idle action panel. A
        // touch, pinch drag or item already captured by the panel wins.
        S.act(field::Order::Back);V.Bag.clear();L.PendingTap=0;
    }
    K.finishDrag(S,C,Dt);
    if(!X.consumed && S.page==field::Page::Hidden && C.order==field::Order::None){
        const double angle=K.motion.yawDelta;
        if(std::abs(angle)>1.e-7){
            // Preserve the current eye position while rotating the world about
            // the user's head, not about the room origin or a chair leg.
            L.Initial=Head-FRotator(0,-FMath::RadiansToDegrees(angle),0).RotateVector(Head-L.Initial);
            L.Turn+=angle;C.yaw+=angle;X.orbit.yaw+=angle;
        }
    }else C.bodyStep={};
    const bool activeTool=K.active().owned() && S.mode==field::Entry::Field && S.page==field::Page::Hidden;
    const bool inputBusy=L.Neutral || V.Bag.owner==S.dominant || X.orbit.drag==S.dominant ||
        (!activeTool && (X.consumed || X.orbit.drag>=0 || V.Bag.owner>=0));
    K.fitBlades(L.HeroVariant);
    K.update(S,C,L.Base,Dt,eye,field::forward(C.yaw,C.pitch),inputBusy);
    if(const int speech=V.Speech.apply(S,C,V.VoiceEnabled && !L.Neutral && K.staff.held()))
        field::speakSpells(speech>0);
    UI.groundSword=K.sword.grounded()?int(std::ceil(K.sword.remaining())):0;
    UI.groundStaff=K.staff.grounded()?int(std::ceil(K.staff.remaining())):0;
    UI.lockedTarget=K.locked;UI.withShield=K.shield;
    for(int k=0;k<2;k++){
        auto& h=k==0?X.glass.left:X.glass.right;
        h={};h.tracked=X.visible[k];h.reading=L.Hands[k].reading;h.stable=L.Hands[k].stable;
        h.pinched=L.Hands[k].pinched;
        if(k==S.dominant && K.equipped!=field::Tool::Palm){
            h.weapon=int(K.active().state);h.staff=K.equipped==field::Tool::Spell;h.upright=K.active().upright();
        }
        if(k!=S.dominant){
            if(K.tether.busy())h.weapon=10;
            else if(K.shield)h.weapon=9;
            else if(K.shieldFalling)h.weapon=5;
            else if(K.shieldDropped)h.weapon=6;
            else if(K.second.owned())h.weapon=int(K.second.state);
        }
        if(k==S.dominant && K.equipped!=field::Tool::Palm && K.active().held() &&
            (K.equipped==field::Tool::Sword?S.technique==8:S.magic==8))h.weapon=11;
        h.moving=K.motion.active && !K.tether.busy() && k!=S.dominant;h.casting=S.attack.casting&&k==S.dominant;
        h.occupied=V.Bag.owner==k || S.kept.fruit.hand==k || X.orbit.drag==k || X.spatialDrag!=0;
        h.action=S.elapsed<X.until[k]&&!h.moving&&!h.occupied?X.action[k]:Gesture::None;
    }
    if(L.bListening && (S.elapsed>L.VoiceUntil || S.mode!=field::Entry::Idle)){field::listenNative(false);L.bListening=false;}
    if(PC->WasInputKeyJustPressed(EKeys::Enter))C.order=field::Order::Enter;
    for(int i=0;i<128;i++){
        double& lift=V.Lifts[i];
        lift=field::sat(lift+Dt*(UI.highlight==i?6.3:-4.9));
    }
    V.HandleLift=field::sat(V.HandleLift+Dt*((V.HandleOver||X.orbit.drag>=0)?6.3:-4.9));
    const double inputMs=(FPlatformTime::Seconds()-now)*1000;
    V.ControlMs+=inputMs;
#if !UE_BUILD_SHIPPING
    ++V.InputSamples;
    V.PeakInputMs=FMath::Max(V.PeakInputMs,inputMs);
    V.OverBudget+=inputMs>=5.;
    if(V.LastPoll>0){
        const double interval=(now-V.LastPoll)*1000;
        V.PollSum+=interval;
        V.MaxPoll=FMath::Max(V.MaxPoll,interval);
        ++V.PollIntervals;
    }
    V.LastPoll=now;
#endif
