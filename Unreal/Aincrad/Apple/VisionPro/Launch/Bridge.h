#pragma once
#define SWIFT_IMPORT 1
// 5.9 includes GKGameCenterControllerDelegate in its public header.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#import "IOS/IOSAppDelegate.h"
#pragma clang diagnostic pop
#ifdef __cplusplus
extern "C" {
#endif
bool SAOStartEngine(void);
void SAOAttachLayer(CP_OBJECT_cp_layer_renderer *layer);
void XRVoice(int32_t enabled);
void SAOSceneChanged(int phase);
#ifdef __cplusplus
}
#endif
