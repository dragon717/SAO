#if AINCRAD_VISIONOS
#include "Play/Forearm.h"
#import <ARKit/ARKit.h>
#import <QuartzCore/CAMediaTiming.h>
#include <dlfcn.h>
#include <mutex>

// OpenXRVisionOS maps the fingers but omits ARKit's two forearm joints.
// The project link step directs the existing provider read here. Keep the same
// anchors and sampling time, without running a second ARKit session.
namespace {
struct ArmSample {
    ain::play::HandSignal signal{};
    double stamp=-1,received=-1;
};
ArmSample latest[2];
std::mutex armLock;
ain::play::Forearm readArm(ar_hand_anchor_t anchor){
    using namespace ain;
    using namespace ain::play;
    Forearm out;
    out.sampled=true;
    if(!ar_trackable_anchor_is_tracked(anchor))return out;
    auto skeleton=ar_hand_anchor_get_hand_skeleton(anchor);
    if(!skeleton)return out;
    out.tracked=true;
    // Shield alignment requires a measured forearm. This check does not
    // participate in the five-finger movement gesture.
    for(auto name:{ar_hand_skeleton_joint_name_forearm_arm,ar_hand_skeleton_joint_name_forearm_wrist,
                   ar_hand_skeleton_joint_name_wrist,ar_hand_skeleton_joint_name_index_finger_knuckle,
                   ar_hand_skeleton_joint_name_little_finger_knuckle}){
        if(!ar_skeleton_joint_is_tracked(ar_hand_skeleton_get_joint_named(skeleton,name)))return out;
    }
    auto point=[&](ar_hand_skeleton_joint_name_t name){
        auto joint=ar_hand_skeleton_get_joint_named(skeleton,name);
        simd_float4 v=ar_skeleton_joint_get_anchor_from_joint_transform(joint).columns[3];
        return V{v.x,v.y,v.z};
    };
    auto wrist=point(ar_hand_skeleton_joint_name_wrist);
    auto palm=palmAxes(wrist,point(ar_hand_skeleton_joint_name_index_finger_knuckle),
        point(ar_hand_skeleton_joint_name_middle_finger_knuckle),
        point(ar_hand_skeleton_joint_name_ring_finger_knuckle),
        point(ar_hand_skeleton_joint_name_little_finger_knuckle));
    const V end=point(ar_hand_skeleton_joint_name_forearm_wrist);
    const V bone=end-point(ar_hand_skeleton_joint_name_forearm_arm);
    if(length(bone)>.075 && length(bone)<.48 && length(end-wrist)<.095)
        out.axis=palm.local(unit(bone));
    return out;
}
}
extern "C" bool SAOSampleHands(ar_hand_tracking_provider_t provider,ar_hand_anchor_t left,ar_hand_anchor_t right){
    using Read=decltype(&ar_hand_tracking_provider_get_latest_anchors);
    // The SDK function lives in the next image, outside our executable alias.
    static const auto read=reinterpret_cast<Read>(dlsym(RTLD_NEXT,"ar_hand_tracking_provider_get_latest_anchors"));
    bool ok=false;
    if(read)ok=read(provider,left,right);
    else if(@available(visionOS 2.0,*)){
        ok=ar_hand_tracking_provider_query_anchors_at_timestamp(provider,CACurrentMediaTime(),left,right)==ar_hand_anchor_query_status_success;
    }
    const double now=CACurrentMediaTime();
    for(int i=0;i<2;i++){
        auto anchor=i?right:left;
        const bool live=ok && anchor && ar_trackable_anchor_is_tracked(anchor);
        auto arm=live?readArm(anchor):ain::play::Forearm{};
        const double stamp=live?ar_anchor_get_timestamp(anchor):-1.;
        std::lock_guard<std::mutex> guard(armLock);
        auto& item=latest[i];
        if(stamp!=item.stamp || !live)item.received=now;
        item.signal={true,live,arm};item.stamp=stamp;
    }
    return ok;
}
ain::play::HandSignal ain::play::readHandSignal(int hand){
    std::lock_guard<std::mutex> guard(armLock);
    auto& item=latest[hand];
    auto result=item.signal;
    if(CACurrentMediaTime()-item.received>.16){result.live=false;result.shield={};}
    return result;
}
#endif
