// The installed 5.9 game uses SwiftUI. UIKit does not instantiate UE's
// IOSSceneDelegate for this WindowGroup. Perform its engine startup once,
// without replacing SwiftUI's window or starting a second game thread.
#if AINCRAD_VISIONOS
#import "IOS/IOSAppDelegate.h"
#import <CompositorServices/CompositorServices.h>
#include "Play/PlayerLook.h"
#include <atomic>
namespace ain::play {
static std::atomic<int> playerLookAtEntry{-1};
int entranceLook(){return playerLookAtEntry.load(std::memory_order_acquire);}
}
extern bool GShowSplashScreen;
extern void KickoffWithCompositingLayer(CP_OBJECT_cp_layer_renderer* Layer);

extern "C" bool SAOStartEngine(void) {
    IOSAppDelegate* host=[IOSAppDelegate GetDelegate];
    if(!host || !NSThread.isMainThread) return false;
    static bool requested=false;
    if(requested || host.bHasStarted || host.bEngineInit) return true;
    requested=true;
    [host CacheScreenProperties];
    FAppEntry::PreInit(host, UIApplication.sharedApplication);
    GShowSplashScreen=false;
    // IOSAppDelegate::init has parsed both the bundle and process arguments.
    [host NoUrlCommandLine];
    [host StartGameThread];
    NSLog(@"[SAO] launch.gameThread requested commandLineReady=%d", int(host.bCommandLineReady));
    return true;
}

extern "C" void SAOAttachLayer(CP_OBJECT_cp_layer_renderer* layer) {
    static dispatch_once_t attached;
    if(!layer)return;
    dispatch_once(&attached, ^{
        // UE starts before the user sees the settings sheet. Latch the final
        // selection at the compositor hand-off, never at application launch.
        NSUserDefaults* defaults=[NSUserDefaults standardUserDefaults];
        NSInteger choice=[defaults boolForKey:@"SAODeveloperMode"]?[defaults integerForKey:@"SAOPlayerLook"]:0;
        if(choice<0 || choice>5)choice=0;
        ain::play::playerLookAtEntry.store(int(choice),std::memory_order_release);
        NSLog(@"[SAO] launch.attach first compositor look=%ld",(long)choice);
        KickoffWithCompositingLayer(layer);
    });
}

extern "C" void SAOSceneChanged(int phase) {
    IOSAppDelegate* host=[IOSAppDelegate GetDelegate];
    if(!host || !host.bEngineInit || !NSThread.isMainThread) return;
    static int state=0;
    if(state==phase)return;
    if(state==0 && phase!=0)[host handleWillResignActive];
    if(phase==2)[host handleDidEnterBackground];
    if(state==2 && phase!=2)[host handleWillEnterForeground];
    if(phase==0)[host handleDidBecomeActive];
    state=phase;
}
#endif
