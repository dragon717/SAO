// This is compiled only in AFieldPawn::Tracked for the visionOS target.
    auto& L=*State;auto& S=L.Game;auto& C=L.Input;auto& UI=L.UI;
    auto& V=L.Vision;auto& X=V.Controls;
    using Gesture=ain::hands::Action;
    auto& K=V.Kit;K.motion={};UI.beginInput();L.Tracking.begin();
    const double now=FPlatformTime::Seconds();
    auto pauseInput=[&](EFieldHint reason){
        V.Problem=reason;C.tracked=false;L.Neutral=true;
#if !UE_BUILD_SHIPPING
        V.LastPoll=0;
#endif
        if(V.Speech.running){field::speakSpells(false);V.Speech.stop();}
        X.cancel();UI.endMove();UI.cancelFeedback();K.clearInput();V.Bag.clear();L.PendingTap=0;
        for(int k=0;k<2;k++){
            V.Fingers[k].cancel();
            L.Tracking.cancel(k);L.Pad[k]={};L.AttackButton[k]={};V.ControllerReady[k]=false;
            L.Stick[k][0]=L.Stick[k][1]=V.ControllerSeen[k]=0;
            L.Trigger[k]=L.Button[k]=L.Back[k]=L.Latched[k]=false;
        }
        if(reason==EFieldHint::Tracking && V.MissingSince<0)V.MissingSince=now;
        if(reason==EFieldHint::Tracking)++V.Lost;
        if(reason==EFieldHint::Boundary)++V.Bounds;
        field::pollNative(L.Messages);
        if(reason!=EFieldHint::Boundary){L.Messages.clear();V.Rescue.reset();V.RescueKey=-1;}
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
    const FTransform trackingToWorld=GEngine->XRSystem->GetTrackingToWorldTransform();
    auto fromTracking=[&](ain::V pos){return base+field::turn(pos-LocalMetres(L.Initial),L.Turn);};
    auto ar=[](const float* v){return ain::V{v[0],-v[2],v[1]};};
    // A lean over the fruit tray is not a step onto the tray. Only the walking
    // capsule uses Session::permitted; the user's head must never move the feet.
    if(ain::length(field::flat(C.headOffset))>2.45 ||
       !ClearHeadPath(ain::length(field::flat(C.headOffset)),[&](double F){
        return ain::canStand(L.Base,S.player,S.player.foot+field::flat(C.headOffset)*F);
    })){
        pauseInput(EFieldHint::Boundary);
#include "Vision/BoundaryInput.inl"
    }
    if(V.Rescue.active || V.RescueKey!=-1){
        V.Rescue.reset();V.RescueKey=-1;
        V.Main.Signature=V.Main.GeometryKey=~uint64(0);L.Print.invalidate();
        UI.initialized=false;L.Neutral=true;L.PendingTap=0;
    }
    if((!V.HaveSafeFoot || ain::length(S.player.foot-V.SafeFoot)>.10) &&
       ain::canStand(L.Base,S.player,S.player.foot) && S.permitted(S.feet())){
        V.HaveSafeFoot=true;V.SafeFoot=S.player.foot;
    }
    V.Problem=EFieldHint::Clear;
    const ain::V headDirection=field::forward(C.yaw,C.pitch);
    // Follow locomotion, not the physical lean used to reach the controls.
    X.orbit.update(base,C.yaw,Dt,S.dominant==0);
    UI.bodyBearing=X.orbit.yaw;UI.haveBearing=true;
    X.source=field::xr::Source::Head;
    // visionOS owns pre-selection hover. Head direction is not gaze.
    UI.changeFocus(-1,S.elapsed);
    V.HandleOver=false;
    auto blockedHand=[&](int j){
        return L.Neutral || !S.canPlayThrough(C.order) || S.kept.fruit.hand==j ||
               V.Bag.owner==j || X.dragging(j) || UI.moving(j) || S.bodyMove!=0;
    };
    auto movePad=[&](int j,const field::Finger& pad){
        K.stick.release();K.fingers={};K.steering=false;K.rollDirection={};K.supportArm={};
        field::DragInput packet;
        packet.time=now;packet.hand=j;packet.yaw=C.yaw;
        packet.head=LocalMetres(Head);packet.forward=field::turn(headDirection,-L.Turn);
        packet.feet=S.feet();packet.target=S.sim.boar.p;packet.locked=K.locked;packet.shield=K.shield;
        packet.tracked=V.ControllerReady[j];packet.blocked=blockedHand(j);
        packet.controller=true;packet.grip=LocalMetres(L.Initial)+field::turn(pad.grasp.p-base,-L.Turn);
        packet.grab=pad.held;K.motion=K.drag.sample(packet);
        const bool caught=K.shield || K.second.owned() || K.second.returning() || K.callItem!=0;
        if(K.motion.active && !K.wasDragging && !caught && S.page==field::Page::Hidden){
            auto ray=ain::unit(pad.bladeEnd-pad.grasp.p);
            K.tether.select(S,pad.tip,ray,j);
            if(int item=K.pickWeapon(S,pad.tip,ray)){
                K.requestRecall(item,S.elapsed);K.motion={};K.drag.cancel();return true;
            }
        }
        K.tether.gesture(S,C,K.motion,j,eye,pad.grasp.p,pad.grasp.p,packet.tracked,packet.blocked,!pad.held,caught,K.locked);
        return K.motion.consume;
    };
    field::pollNative(L.Messages);
    bool submitted=false;
    auto submit=[&](int id,field::InputType source){
        if(L.Neutral || submitted || !UI.canPress(id,S.elapsed))return;
        if(id==V.DirectTarget && now-V.LastDirect<.32 && source!=field::InputType::Controller)return;
        if(id==5 && S.page==field::Page::Hidden &&
           (S.attack.casting||K.staff.hold||K.sword.swinging))return;
        submitted=true;
        if(source==field::InputType::Finger){V.LastDirect=now;V.DirectTarget=id;}
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("SAO_UI press=%d source=%d page=%d"),id,int(source),int(UI.page));
#endif
        if(id==120 && S.gmOpen){
            UI.feedback(id,S.elapsed);C.order=field::Order::Leave;return;
        }
        if((S.gmOpen || S.page==field::Page::Appearance) && UI.adjust(id)){
            UI.feedback(id,S.elapsed);X.showStatus=UI.settings.diagnostics;X.showBones=UI.settings.bones;
            X.orbit.drag=-1;X.spatialDrag=0;
            if((id==118 || (id==102 && UI.gmTab==1)) && UI.settings.guide)UI.gripGuide.reset(1-S.dominant);
            if(id<103 || id>105){field::saveSpatialSettings(UI.settings);V.StoredSettings=UI.settingsRevision; }
            S.emit(field::Sound::Touch,eye,.32);return;
        }
        if(id==98 && S.canPlay() && S.page==field::Page::Appearance){
            UI.feedback(id,S.elapsed);X.showStatus=!X.showStatus;
            UI.settings.diagnostics=X.showStatus;field::saveSpatialSettings(UI.settings);
            X.orbit.drag=-1;X.spatialDrag=0;
            S.emit(field::Sound::Touch,eye,.32);return;
        }
        if(id==96 && S.canPlay() && S.page==field::Page::Appearance){
            UI.feedback(id,S.elapsed);UI.gripGuide.reset(1-S.dominant);
            UI.settings.guide=true;field::saveSpatialSettings(UI.settings);
            K.stick.release();K.motion={};K.rollDirection={};K.steering=false;
            C.order=field::Order::Back;S.emit(field::Sound::Touch,eye,.32);
            return;
        }
        if(id==94||id==97){
            UI.feedback(id,S.elapsed);
            const auto kind=id==94?field::Tool::Sword:field::Tool::Spell;
            K.choose(kind,S.dominant,eye,headDirection,true);S.cancel();S.equipped=kind;
            C.order=field::Order::Back;V.Bag.clear();S.emit(field::Sound::Grip,eye+headDirection*.46,.43);return;
        }
        if(id==95){UI.feedback(id,S.elapsed);K.lockAt(S,eye,headDirection,true);C.order=field::Order::Back;return;}
        if(id==19 && (S.mode==field::Entry::Idle || S.mode==field::Entry::Paused)){
            UI.feedback(id,S.elapsed);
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
            if(P.phase==1 && (S.mode==field::Entry::Idle || S.mode==field::Entry::Paused)){
                C.source=field::InputType::Voice;C.order=S.mode==field::Entry::Paused?field::Order::Resume:field::Order::Enter;
            }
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
                if(UI.movingTouch==P.id)UI.endMove();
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
            int target=UI.enabledControl(region)?region:hasRay?UI.selectRay(rayOrigin,ray):UI.selectTip(finger);
            const auto handPos=deviceOK?device:(hasRay?rayOrigin+ray*UI.reach():finger);
            if(P.type==3 && !UI.settings.direct)continue;
            if(P.phase==1 && !L.Neutral && target==32 && UI.mover<0 && !X.spatialDrag){
                ain::V uv;
                const int side=int(values[15])-1;
                if((hasRay?UI.mapRay(rayOrigin,ray,uv):UI.mapPoint(finger,uv)) &&
                   UI.mapGrab(side>=0 && side<2?side:S.dominant,uv,P.id)){
                    UI.previousHand=handPos-base;L.PendingTap=0;
                }
            }
            if(P.phase==1 && !L.Neutral && (target==90 || field::ArmWindows::handle(target) || UI.slider(target)) && UI.mover<0 && !X.spatialDrag){
                const int owner=int(values[15])-1;
                const int hand=owner>=0 && owner<2?owner:S.dominant;
                if(UI.slider(target)?UI.beginSlider(hand,P.id,target):UI.beginMove(hand,handPos-base,P.id,target))L.PendingTap=0;
            }
            if(P.id!=0 && P.id==UI.movingTouch){
                V.LastTapContact=now;
                if(UI.chart.panning){
                    const auto delta=UI.windows.map.pose.r.local(handPos-base-UI.previousHand);
                    UI.previousHand=handPos-base;
                    ain::V uv;
                    if(P.phase==2 || P.phase==3){
                        bool validPoint=true;
                        if(deviceOK)uv=UI.chart.lastPlane+ain::V{delta.x*field::ArmWindows::density,-delta.z*field::ArmWindows::density,0.};
                        else validPoint=hasRay?UI.mapRay(rayOrigin,ray,uv):UI.mapPoint(finger,uv);
                        if(!validPoint || !UI.chart.pan(uv))UI.mapRelease(true);
                        else if(P.phase==3)UI.mapRelease();
                    }
                    continue;
                }
                if(UI.sliding){
                    if(deviceOK && UI.haveSliderHand)UI.slideDevice(C,device-base);
                    else{
                        if(hasRay)UI.slideRay(C,rayOrigin,ray);else UI.slide(C,finger);
                        if(deviceOK)UI.slideDevice(C,device-base);
                    }
                }else if(P.phase==2)UI.moveTo(handPos-base);
                if(P.phase>=3)UI.endMove();
                continue;
            }
            if(P.phase==1 && !L.Neutral && !K.tether.busy() && region>=129 && region<=131 && S.page==field::Page::Hidden){
                if(int id=K.pickWeapon(S,eye,hasRay?ray:headDirection,region)){
                    K.requestRecall(id,S.elapsed);L.PendingTap=0;continue;
                }
            }
            if(hasRay && target==7)V.Bag.aim(S,UI,rayOrigin,ray,int(values[15])-1);
            bool onWindow=X.showStatus && (hasRay?X.orbit.intersects(rayOrigin,ray,hit,.028):
                X.orbit.contains(finger)||X.orbit.onHandle(finger));
            if(region==128 && X.showStatus && X.orbit.initialized){
                onWindow=true;hit=X.orbit.diagnostic.at({0,0,X.orbit.height*.448});target=-1;
            }
            if(onWindow&&X.orbit.onHandle(hit))V.HandleOver=true;
            if(P.phase==1 && !L.Neutral && !S.attack.casting && !S.attack.drawing &&
               !S.attack.cutReady && onWindow && target<0 &&
               X.orbit.beginSpatial(hit,device,deviceOK,finger,rayOrigin,ray,hasRay)){
                X.spatialDrag=P.id;X.dragHand=int(values[15])-1;L.PendingTap=0;
                S.emit(field::Sound::Touch,hit,.32);
            }
            if(X.spatialDrag==P.id){
                if(P.phase==2)X.orbit.spatialMove(device,deviceOK,finger,rayOrigin,ray,hasRay,base);
                if(P.phase>=3 || X.orbit.drag!=2){X.spatialDrag=0;X.orbit.drag=-1;}
                continue;
            }
            if(P.phase==1){L.PendingTap=P.id;L.TapTarget=target;V.TapLeft=false;V.LastTapContact=now;}
            if(P.phase==2 && L.PendingTap==P.id){
                if(target>=0 && L.TapTarget<0)L.TapTarget=target;
                if(L.TapTarget>=0 && target!=L.TapTarget && (hasRay||P.type!=1))V.TapLeft=true;
                if(target>=0 && target==L.TapTarget)V.LastTapContact=now;
            }
            if(target>=0)UI.changeFocus(target,S.elapsed);
            if(hasRay && target<0 && L.TapTarget<0 && S.page==field::Page::Hidden &&
               S.mode==field::Entry::Field && !onWindow && !UI.blocksRay(rayOrigin,ray) && ain::length(rayOrigin-eye)<1.74){
                X.selectUntil=S.elapsed+.13;X.selectDirection=ray;X.selectOrigin=rayOrigin;
                if(P.phase==1 && !L.Neutral){
                    const int pick=S.treasureRay(rayOrigin,ray);
                    if(pick){C.treasurePick=pick;L.PendingTap=0;continue;}
                    const int item=region==0?K.pickWeapon(S,rayOrigin,ray):0;
                    if(item){
                        K.requestRecall(item,S.elapsed);L.PendingTap=0;continue;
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
        const auto signal=field::readHandSignal(j);
        const bool live=tracked.bValid && tracked.TrackingStatus==ETrackingStatus::Tracked &&
            tracked.HandKeyLocations.Num()>=26 && (!signal.sampled || signal.live);
        // Weapon poses use the whole skeleton. The grip lever needs only the
        // 20 finger joints. A missing palm, wrist or forearm cannot veto it.
        bool valid=live,fingerData=live;
        ain::hands::Landmarks joints{};
        auto& bones=X.joints[j];
        ain::V localIndex{};
        if(live)for(int i=0;i<26;i++){
            const auto worldPoint=tracked.HandKeyLocations[i];
            const bool required=i>=2 && i!=6 && i!=11 && i!=16 && i!=21;
            const FVector local=worldPoint.ContainsNaN()?FVector::ZeroVector:
                trackingToWorld.InverseTransformPosition(worldPoint);
            if(local.ContainsNaN() || local.IsNearlyZero()){
                valid=false;if(required)fingerData=false;continue;
            }
            if(i==7)localIndex=LocalMetres(local);
            bones[i]=fromTracking(LocalMetres(local));
            if(ain::length(bones[i]-eye)>1.7){valid=false;if(required)fingerData=false;}
        }
        if(fingerData)joints=field::xr::HandFrame::landmarks(bones);
        if(valid)valid=field::xr::HandFrame::usable(joints,eye);
        auto& tracker=L.Tracking.trackers[j];
        if(fingerData && ain::length(localIndex-V.LastHandLocal[j])>.000012)L.LastHandChange[j]=now;
        V.LastHandLocal[j]=localIndex;
        if(!signal.sampled && now-L.LastHandChange[j]>.33 && !K.active().held())valid=fingerData=false;
        const bool holding=j==S.dominant?K.active().owned():(K.second.owned()||K.shield);
        const bool inPlay=S.canPlay();
        const bool loose=fingerData && j!=S.dominant && field::FingerGrip::read(joints,K.shield,K.stick.centredAt>=0).loose;
        const bool pointing=valid && field::xr::reaching(joints);
        const bool busyArm=j==S.dominant?(S.attack.casting || S.attack.drawing || K.active().swinging):
            (K.wasDragging || K.second.swinging || K.tether.busy() || (loose && K.steering));
        const bool canTouch=UI.settings.direct && !L.Neutral && pointing && !X.dragging(j) &&
            S.kept.fruit.hand!=j && V.Bag.owner!=j && (!inPlay || (!busyArm && !S.bodyMove && !loose));
        if(!valid)V.Fingers[j].cancel();
        const auto fingerHit=valid?V.Fingers[j].sample(UI,joints[8],now,canTouch):field::xr::FingerHit{};
        const int touch=fingerHit.focus;
        if(touch>=0){
            UI.changeFocus(touch,S.elapsed);
            if(fingerHit.captured && V.Fingers[j].owner==touch)UI.hold(touch);
        }
        bool diagnostic=X.showStatus && valid && canTouch && touch<0 && !UI.moving(j) &&
            (X.orbit.contains(joints[8]) || X.orbit.onHandle(joints[8]));
        if(diagnostic&&X.orbit.onHandle(joints[8]))V.HandleOver=true;
        // Proximity alone cannot disarm the open hand. Only an actual UI
        // capture, menu or item owner consumes the locomotion hand.
        bool walking=false;
        if(j!=S.dominant){
            K.drag.cancel();
            const bool hadCentre=K.stick.ready;
            K.stick.sensitivity=UI.settings.sensitivity;
            // A hand approaching a slot must still be able to close its
            // fingers for a pinch. Walking away from the slots stays live.
            const bool onItem=valid && !holding && S.page==field::Page::Satchel && UI.ready(7) &&
                (field::xr::Pocket::locate(UI.plane,joints[8])>=0 ||
                 field::xr::Pocket::locate(UI.plane,(joints[8]+joints[4])*.5)>=0 ||
                 (V.Bag.aimedAt(S,j) && ain::length(joints[8]-joints[4])<.045));
            const auto& apple=S.kept.fruit;
            const bool nearFruit=valid && !holding && inPlay && S.page==field::Page::Hidden &&
                !apple.stowed && (apple.hand<0 || apple.hand==j) && apple.touches(joints);
            K.bareHand(S,C,joints,signal.shield,fingerData,blockedHand(j)||touch>=0||diagnostic||onItem||nearFruit,now,Dt,eye,valid);
            if(!hadCentre && K.stick.ready && !UI.gripGuide.done)
                S.emit(field::Sound::Touch,eye,.31);
            walking=K.motion.consume;
        }
        if(valid){
            double extension=ain::length(field::flat(joints[8]-base));
            if(V.LastArmAt<=0){
                V.ReachEstimate=std::clamp(ain::length(joints[9]-joints[0])*6.18+.065,.50,.73);
                V.LastArmAt=now;
            }
            if(extension>.40 && extension<1.06 && !tracker.pinched && !K.motion.active){
                const double candidate=std::clamp(extension,.47,1.06);
                V.ReachEstimate=std::max(V.ReachEstimate,candidate);
                K.nearArc=V.ReachEstimate;
            }
        }
        const bool reserved=L.Neutral || holding || diagnostic || touch>=0 || X.dragging(j) || X.spatialDrag;
        const bool occupied=walking || diagnostic || touch>=0 || X.dragging(j) || UI.moving(j) ||
            V.Bag.owner==j || S.kept.fruit.hand==j || (j==S.dominant && S.attack.casting);
        const auto action=L.Tracking.sample(S,C,j,joints,eye,now,valid,occupied,reserved);
        X.visible[j]=L.Tracking.observed[j].valid;
        if(X.visible[j] && fingerHit.press>=0 && !X.spatialDrag){
            L.PendingTap=0;
            if(UI.slider(fingerHit.press))UI.beginSlider(j,0,fingerHit.press);
            else if(fingerHit.press==32){
                ain::V uv;
                if(UI.mapPoint(joints[8],uv))UI.mapGrab(j,uv);
            }
            else if(fingerHit.press==90 || field::ArmWindows::handle(fingerHit.press))
                UI.beginMove(j,joints[8]-base,0,fingerHit.press);
            else submit(fingerHit.press,field::InputType::Finger);
        }
        L.Latched[j]=fingerHit.captured;
        if(!tracker.reading.valid){
            if(j!=S.dominant && !K.steering){
                K.motion={};K.rollDirection={};K.stick.release();K.tether.cancel();
                C.grabbing=field::Species::None;C.pullStrength=0;
            }
            L.Latched[j]=false;
            V.Bag.process(S,UI,j,{},false,true);
            if(X.orbit.drag==j)X.orbit.drag=-1;
            if(UI.moving(j) && (!UI.movingTouch || now-V.LastTapContact>.16))UI.endMove();
            if(j==S.dominant && (S.attack.casting || S.attack.drawing || S.attack.cutReady))C.cancel=true;
            continue;
        }
        auto& H=C.palms[j];
        busy|=tracker.pinched;
        if(walking){H.held=C.grabbing==field::Species::Fruit;H.bladeEnd={};continue;}
        if(UI.moving(j)){
            if(!UI.movingTouch){
                const auto at=UI.unwrap(field::ArmWindows::layer(UI.movingID()),H.tip);
                if(UI.chart.panning){
                    if(!pointing || std::abs(at.y)>.065)UI.mapRelease();
                    else if(!UI.chart.pan({800.+at.x*field::ArmWindows::density-field::LiveMap::cx,450.-at.z*field::ArmWindows::density-field::LiveMap::cy,0}))UI.endMove();
                }else if(!pointing || std::abs(at.y)>.065)UI.endMove();
                else if(UI.sliding)UI.slide(C,H.tip);
                else UI.moveTo(H.tip-base);
            }
            L.Latched[j]=true;
            if(!holding)H={};
            continue;
        }
        if(!L.Neutral && (!holding || !inPlay) && V.Bag.process(S,UI,j,H,action==Gesture::Press,action==Gesture::Release)){
            if(S.kept.fruit.hand!=j)H={};
            if(V.Bag.owner==j||S.kept.fruit.hand==j)V.PropAt=0;
            continue;
        }
        if(!L.Neutral && diagnostic && !S.attack.casting && !S.attack.drawing && !S.attack.cutReady && touch<0 &&
           (action==Gesture::Press || X.orbit.onHandle(H.tip))) {
            if(X.orbit.onHandle(H.tip) && X.orbit.begin(j,H.tip,action==Gesture::Press?H.grasp.p:H.tip)){
                V.DragButton=action!=Gesture::Press;L.PendingTap=0;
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
            H={};continue;
        }
        if(X.dragging(j)){if(!holding)H={};continue;}
        if(action!=Gesture::None){X.action[j]=action;X.until[j]=S.elapsed+.53;}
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
    if(!UI.sliding && V.StoredSettings!=UI.settingsRevision){
        field::saveSpatialSettings(UI.settings);V.StoredSettings=UI.settingsRevision;
    }
    if(!busy)L.Neutral=false;
    if(K.selected.active && !L.Pad[S.dominant].valid){
        K.selected.apply(S,C,eye);
        if(C.worldPin)X.source=field::xr::Source::Selection;
    }
    if(!C.worldPin && X.selectUntil>=S.elapsed && S.page==field::Page::Hidden && !L.Pad[S.dominant].valid){
        C.hasRay=true;C.ray=X.selectDirection;C.rayOrigin=X.selectOrigin;
        X.source=field::xr::Source::Selection;
    }
    K.homeForward=field::heading(X.orbit.yaw);
    K.finishDrag(S,C,Dt);
    if(S.canPlayThrough(C.order)){
        const double angle=K.motion.yawDelta;
        if(std::abs(angle)>1.e-7){
            // Preserve the current eye position while rotating the world about
            // the user's head, not about the room origin or a chair leg.
            L.Initial=Head-FRotator(0,-FMath::RadiansToDegrees(angle),0).RotateVector(Head-L.Initial);
            K.stick.rotateReference(C.headOffset,angle);
            L.Turn+=angle;C.yaw+=angle;X.orbit.yaw+=angle;UI.windows.turnBy(angle);
        }
    }
    const bool inputBusy=L.Neutral || V.Bag.owner==S.dominant || X.dragging(S.dominant) || UI.moving(S.dominant) ||
        (L.Latched[S.dominant] && (K.equipped==field::Tool::Palm || !K.active().owned()));
    K.fitBlades(L.HeroVariant);
    K.update(S,C,L.Base,Dt,eye,field::forward(C.yaw,C.pitch),inputBusy);
    if(const int speech=V.Speech.apply(S,C,V.VoiceEnabled && !L.Neutral && K.staff.held()))
        field::speakSpells(speech>0);
    UI.groundSword=K.sword.grounded()?int(std::ceil(K.sword.remaining())):0;
    UI.groundStaff=K.staff.grounded()?int(std::ceil(K.staff.remaining())):0;
    UI.lockedTarget=K.locked;UI.withShield=K.shield;UI.inspection=X.showStatus;
    const int support=1-S.dominant;
    UI.controllerMove=L.Pad[support].valid;
    for(int k=0;k<2;k++){
        auto& h=k==0?X.glass.left:X.glass.right;
        h={};h.tracked=X.visible[k];h.reading=L.Tracking.trackers[k].reading;h.stable=L.Tracking.trackers[k].stable;
        h.pinched=L.Tracking.trackers[k].pinched;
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
        h.occupied=V.Bag.owner==k || S.kept.fruit.hand==k || X.dragging(k) || UI.moving(k);
        h.action=S.elapsed<X.until[k]&&!h.moving&&!h.occupied?X.action[k]:Gesture::None;
    }
    if(L.bListening && (S.elapsed>L.VoiceUntil || (S.mode!=field::Entry::Idle && S.mode!=field::Entry::Paused))){field::listenNative(false);L.bListening=false;}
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
