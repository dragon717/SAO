// Included inside the blocked-head path. Gameplay is paused but the boundary
// panel continues receiving spatial selection, finger contact and controller input.
auto& rescue=V.Rescue;
rescue.open(eye,C.yaw,now,UI.settings);
auto& panel=rescue.ui;
for(const auto& p:L.Messages){
    const auto* values=p.values.data();
    if(p.type>=1 && p.type<=3){
        if(p.phase==4){rescue.end(p.id);continue;}
        const bool ray=p.type==1 && values[9]>.5;
        const ain::V direction=ain::unit(field::turn(ar(values+6),L.Turn));
        const auto origin=fromTracking(ar(values+3));
        const auto tip=fromTracking(ar(values));
        const auto device=fromTracking(ar(values+10));
        const int area=int(values[14]);
        const int id=panel.enabledControl(area)?area:
            ray?panel.selectRay(origin,direction):panel.selectTip(tip);
        const auto at=p.type==1 && values[13]>.5 && ain::length(device-eye)<1.72?device:
            ray?origin+direction*panel.reach():tip;
        if(p.phase==1)rescue.begin(p.id,id,at,now);
        if(p.phase==2){
            if(rescue.contact==127 && id!=127 && (ray || p.type!=1))rescue.end(p.id);
            else rescue.drag(p.id,at);
        }
        if(p.phase==3)rescue.finish(p.id,id<0 && p.type==1 && !ray?rescue.contact:id);
    }else if(p.type==4 && p.id>=1 && p.id<=2){
        const int side=int(p.id-1);
        const auto token=(1ull<<61)+p.id;
        if(p.phase==4){rescue.end(token);rescue.triggers[side]=false;continue;}
        auto origin=fromTracking(ar(values+12));
        auto direction=ain::unit(field::turn(-ar(values+8),L.Turn));
        const int id=panel.selectRay(origin,direction);
        const auto at=origin+direction*panel.reach();
        const bool down=values[32]>(rescue.triggers[side]?.29f:.57f) || values[34]>.5f;
        if(down && !rescue.triggers[side])rescue.begin(token,id,at,now);
        else if(down)rescue.drag(token,at);
        else if(rescue.triggers[side])rescue.finish(token,id);
        rescue.triggers[side]=down;
    }
}
L.Messages.clear();
for(int j=0;j<2;j++){
    FXRHandTrackingState hand;
    UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,
        j?EControllerHand::Right:EControllerHand::Left,hand);
    const auto signal=field::readHandSignal(j);
    bool valid=hand.bValid && hand.TrackingStatus==ETrackingStatus::Tracked && hand.HandKeyLocations.Num()>10 &&
        (!signal.sampled || signal.live);
    ain::V tip{};
    if(valid){
        FVector local=trackingToWorld.InverseTransformPosition(hand.HandKeyLocations[10]);
        valid=!local.ContainsNaN() && !local.IsNearlyZero();
        if(valid)tip=fromTracking(LocalMetres(local));
    }
    rescue.tip(j,tip,now,valid && ain::length(tip-eye)<1.7);
}
rescue.style();
if(rescue.recover(S,L.Base,V.SafeFoot,V.HaveSafeFoot)){
    // Keep the current real head direction. Rebase only the room translation.
    L.Initial=Head;L.Neutral=true;L.HasPose=true;UI.initialized=false;
    C={};C.look=true;C.yaw=FMath::DegreesToRadians(Rot.Yaw)+L.Turn;
    C.pitch=FMath::DegreesToRadians(Rot.Pitch);
    X.orbit.initialized=false;V.Problem=EFieldHint::Clear;V.RescueKey=-1;
    V.Main.Signature=V.Main.GeometryKey=~uint64(0);L.Print.invalidate();
    S.emit(field::Sound::Restore,S.head(),.4);
    UE_LOG(LogTemp,Display,TEXT("SAO_BOUNDARY recovered=1"));
}
return;
