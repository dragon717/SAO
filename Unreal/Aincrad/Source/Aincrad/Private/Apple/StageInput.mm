#include "Play/StageInput.h"
#include "Play/HudInk.h"
#include <mutex>
#if SAO_SPATIAL_UI
#include "Play/GlassStatusInk.h"
#endif
#if AINCRAD_VISIONOS
#include "XRInput.h"
#include "Play/Avatar.h"
#include "Play/Plants.h"
#import "IOS/IOSAppDelegate.h"
#include <atomic>
#include <deque>
#elif PLATFORM_MAC
#import <AppKit/NSWorkspace.h>
#import <AppKit/NSAccessibility.h>
#endif

namespace ain::play {
#if AINCRAD_VISIONOS
namespace {
std::mutex Lock;
std::deque<Packet> Pending;
std::atomic<bool> PendingPoll(false);
std::atomic<bool> Running(false),ReduceMotion(false);
id MotionObserver=nil;
__weak id PreviousRenderer;
void Receive(int32_t type,uint64_t identity,int32_t phase,const float* values){
    Packet p{type,identity,phase,{}};
    if(values)std::copy_n(values,type==4?40:16,p.values.begin());
    std::lock_guard<std::mutex> guard(Lock);
    if(Pending.size()>=128)Pending.pop_front();
    Pending.emplace_back(p);
}
}
void paintHint(int index,std::vector<uint8_t>& dest){
    @autoreleasepool {
        using namespace ain::display;
        dest.assign(880*124*4,0);
        auto space=CGColorSpaceCreateDeviceRGB();
        auto canvas=CGBitmapContextCreate(dest.data(),880,124,8,880*4,space,
            uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
        CGColorSpaceRelease(space);
        if(!canvas)return;
        CGContextTranslateCTM(canvas,0,124);CGContextScaleCTM(canvas,1,-1);
        glass::Ink ink{canvas,glass::language()};
        NSString* label=nil;
        if(index==4)label=ink.tr(@"Loading interrupted · Retrying",@"场景读取中断，正在重试",@"場景讀取中斷，正在重試");
        else if(index==3)label=ink.tr(@"Boundary · Return to the grid",@"已到边界，请回到网格内",@"已到邊界，請回到網格內");
        else if(index==2)label=ink.tr(@"Tracking paused · Hold still briefly",@"追踪暂时中断，请稍候",@"追蹤暫時中斷，請稍候");
        else label=ink.tr(@"Preparing the surrounding area…",@"正在加载周围场景…",@"正在載入周圍場景…");
        ink.shell(880,124);ink.text(label,440,62,36,796,true,.5);CGContextRelease(canvas);
        for(size_t i=0;i<dest.size();i+=4){
            int a=dest[i+3];
            if(a>0&&a<255)for(int k=0;k<3;k++)dest[i+k]=uint8_t(std::min(255,(dest[i+k]*255+a/2)/a));
        }
    }
}
bool readCharacter(const char* name,std::vector<uint8_t>& bytes){
    @autoreleasepool{
        NSString* file=[[NSBundle mainBundle] pathForResource:[NSString stringWithUTF8String:name]
                                      ofType:@"bin" inDirectory:@"People"];
        NSData* data=file?[NSData dataWithContentsOfFile:file options:NSDataReadingMappedIfSafe error:nil]:nil;
        if(!data || data.length>16*1024*1024 || data.length<4)return false;
        auto first=static_cast<const uint8_t*>(data.bytes);
        bytes.assign(first,first+data.length);return true;
    }
}
// Plants.bin is a checksummed array of world placements, not a character.
// Let its format bound the count and size before allocating any instances.
bool readPlantSites(ain::plants::Placements& sites){
    @autoreleasepool{
        NSString* file=[[NSBundle mainBundle] pathForResource:@"Plants" ofType:@"bin" inDirectory:@"People"];
        NSData* data=file?[NSData dataWithContentsOfFile:file options:NSDataReadingMappedIfSafe error:nil]:nil;
        return data && sites.load(data.bytes,data.length);
    }
}
void playerHandsVisible(bool visible){
    dispatch_async(dispatch_get_main_queue(),^{
        [NSNotificationCenter.defaultCenter postNotificationName:@"SAOAvatarHands" object:@(visible)];
    });
}
bool avatarReady(){
    @autoreleasepool{
        NSString* file=[[NSBundle mainBundle] pathForResource:@"FieldSwordsman" ofType:@"bin"];
        NSData* data=file?[NSData dataWithContentsOfFile:file]:nil;
        return data && avatar::load(data.bytes,data.length);
    }
}
bool voiceOptIn(){return [[NSUserDefaults standardUserDefaults] boolForKey:@"SAOSpellVoice"];}
SpatialSettings loadSpatialSettings(bool development){
    auto* d=[NSUserDefaults standardUserDefaults];
    SpatialSettings p;
    auto number=[&](NSString* key,double v){return [d objectForKey:key]?[d doubleForKey:key]:v;};
    auto flag=[&](NSString* key,bool v){return [d objectForKey:key]?bool([d boolForKey:key]):v;};
    p.sensitivity=number(@"SAOGripSensitivity",p.sensitivity);
    p.blur=number(@"SAOTextBlur",p.blur);p.blurMix=number(@"SAOTextBlurMix",p.blurMix);
    p.refraction=number(@"SAORefraction",p.refraction);p.thickness=number(@"SAOCrown",p.thickness);
    p.response=number(@"SAOFeedback",p.response);p.reach=number(@"SAOReach",p.reach);
    p.duration=number(@"SAORevealTime",p.duration);
    p.bones=flag(@"SAOBones",development || [d boolForKey:@"SAODeveloperMode"]);
    p.diagnostics=flag(@"SAODiagnostics",false);p.direct=flag(@"SAODirect",true);
    p.reduceMotion=flag(@"SAOReduceMotion",false);
    p.contacts=flag(@"SAOItemContacts",false);
    p.guide=flag(@"SAOGuide",true);p.clamp();
    return p;
}
void saveSpatialSettings(const SpatialSettings& p){
    auto* d=[NSUserDefaults standardUserDefaults];
    [d setDouble:p.sensitivity forKey:@"SAOGripSensitivity"];
    [d setDouble:p.blur forKey:@"SAOTextBlur"];[d setDouble:p.blurMix forKey:@"SAOTextBlurMix"];
    [d setDouble:p.refraction forKey:@"SAORefraction"];[d setDouble:p.thickness forKey:@"SAOCrown"];
    [d setDouble:p.response forKey:@"SAOFeedback"];[d setDouble:p.reach forKey:@"SAOReach"];
    [d setDouble:p.duration forKey:@"SAORevealTime"];
    [d setBool:p.reduceMotion forKey:@"SAOReduceMotion"];
    [d setBool:p.contacts forKey:@"SAOItemContacts"];
    [d setBool:p.bones forKey:@"SAOBones"];[d setBool:p.diagnostics forKey:@"SAODiagnostics"];
    [d setBool:p.guide forKey:@"SAOGuide"];[d setBool:p.direct forKey:@"SAODirect"];
}
void speakSpells(bool enabled){
    dispatch_async(dispatch_get_main_queue(),^{
        if(!enabled){XRVoice(0);return;}
        if(!Running)return;
        XRVoice(2);
    });
}
std::FILE* regionBundle(){
    @autoreleasepool{
        NSString* path=[[NSBundle mainBundle] pathForResource:@"Field" ofType:@"regions"];
        return path?std::fopen(path.fileSystemRepresentation,"rb"):nullptr;
    }
}
#endif
#if SAO_SPATIAL_UI
void paintStatus(const ain::display::GlassStatus& status,bool handPane,std::vector<uint8_t>& dest){
    if(handPane)ain::display::drawGestureGlass(status,dest);
    else ain::display::drawHealthGlass(status,dest);
}
#endif
#if AINCRAD_VISIONOS
bool systemReducesMotion(){return ReduceMotion.load();}
void beginNative(){
    Running=true;
    dispatch_async(dispatch_get_main_queue(),^{
        ReduceMotion=UIAccessibilityIsReduceMotionEnabled();
        if(!MotionObserver)MotionObserver=[[NSNotificationCenter defaultCenter]
            addObserverForName:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil
            queue:[NSOperationQueue mainQueue] usingBlock:^(NSNotification*){
                ReduceMotion=UIAccessibilityIsReduceMotionEnabled();
            }];
    });
}
void endNative(){
    Running=false;
    dispatch_async(dispatch_get_main_queue(),^{
        if(MotionObserver)[[NSNotificationCenter defaultCenter] removeObserver:MotionObserver];
        MotionObserver=nil;
        XRStop();PreviousRenderer=nil;
        std::lock_guard<std::mutex> guard(Lock);
        Pending.clear();
    });
}
void listenNative(bool enabled){
    dispatch_async(dispatch_get_main_queue(),^{
        if(enabled && !Running)return;
        XRVoice(enabled?1:0);
    });
}
void pollNative(std::vector<Packet>& messages){
    if(!Running)return;
    if(!PendingPoll.exchange(true))dispatch_async(dispatch_get_main_queue(),^{
        if(Running){
            id renderer=[IOSAppDelegate GetDelegate].SwiftLayer;
            if(renderer!=PreviousRenderer){
                XRStop();PreviousRenderer=renderer;
                if(renderer)XRStart((__bridge void*)renderer,Receive);
            }
            if(renderer)XRPoll();
        }
        PendingPoll=false;
    });
    std::lock_guard<std::mutex> guard(Lock);
    messages.assign(Pending.begin(),Pending.end());
    Pending.clear();
}
#else
bool systemReducesMotion(){
#if PLATFORM_MAC
    return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
#else
    return false;
#endif
}
void beginNative(){}
void endNative(){}
void listenNative(bool){}
void pollNative(std::vector<Packet>&){}
#endif
void paintPanel(const Interface& ui,const Session& s,int width,int height,std::vector<uint8_t>& dest,std::vector<uint8_t>* letters,InkArea area){
    @autoreleasepool{
        static ain::display::InkMap map;
        map.prepare(width,height,letters!=nullptr,area);
        map.typeset(ui,s,true);
        if(letters)map.exportMask(*letters);
        map.exportBGRA(dest);
    }
}
}
