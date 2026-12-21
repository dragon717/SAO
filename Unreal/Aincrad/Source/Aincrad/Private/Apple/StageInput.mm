#include "Play/StageInput.h"
#include "Play/HudInk.h"
#include <mutex>
#if AINCRAD_VISIONOS
#include "XRInput.h"
#include "Play/GlassStatusInk.h"
#include "Play/Avatar.h"
#import "IOS/IOSAppDelegate.h"
#import <AVFAudio/AVFAudio.h>
#include <atomic>
#include <deque>
#endif

namespace ain::play {
#if AINCRAD_VISIONOS
namespace {
std::mutex Lock;
std::deque<Packet> Pending;
std::atomic<bool> PendingPoll(false);
std::atomic<bool> Running(false);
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
bool avatarReady(){
    @autoreleasepool{
        NSString* file=[[NSBundle mainBundle] pathForResource:@"FieldSwordsman" ofType:@"bin"];
        NSData* data=file?[NSData dataWithContentsOfFile:file]:nil;
        return data && avatar::load(data.bytes,data.length);
    }
}
bool voiceOptIn(){return [[NSUserDefaults standardUserDefaults] boolForKey:@"SAOSpellVoice"];}
void speakSpells(bool enabled){
    dispatch_async(dispatch_get_main_queue(),^{
        if(!enabled){XRVoice(0);return;}
        if(!Running)return;
        NSError* problem=nil;
        AVAudioSession* audio=[AVAudioSession sharedInstance];
        if(![audio setCategory:AVAudioSessionCategoryPlayAndRecord mode:AVAudioSessionModeDefault options:0 error:&problem] ||
           ![audio setActive:YES error:&problem]){
            Receive(6,4,1,nullptr);return;
        }
        XRVoice(2);
    });
}
std::FILE* regionBundle(){
    @autoreleasepool{
        NSString* path=[[NSBundle mainBundle] pathForResource:@"Field" ofType:@"regions"];
        return path?std::fopen(path.fileSystemRepresentation,"rb"):nullptr;
    }
}
void paintStatus(const ain::display::GlassStatus& status,bool handPane,std::vector<uint8_t>& dest){
    if(handPane)ain::display::drawGestureGlass(status,dest);
    else ain::display::drawHealthGlass(status,dest);
}
void beginNative(){Running=true;}
void endNative(){
    Running=false;
    dispatch_async(dispatch_get_main_queue(),^{
        XRStop();PreviousRenderer=nil;
        std::lock_guard<std::mutex> guard(Lock);
        Pending.clear();
    });
}
void listenNative(bool enabled){
    dispatch_async(dispatch_get_main_queue(),^{
        if(enabled){
            if(!Running)return;
            AVAudioSession* audio=[AVAudioSession sharedInstance];
            NSError* problem=nil;
            if(![audio setCategory:AVAudioSessionCategoryPlayAndRecord mode:AVAudioSessionModeDefault options:0 error:&problem] ||
               ![audio setActive:YES error:&problem]){
                Receive(5,0,4,nullptr);return;
            }
        }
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
void beginNative(){}
void endNative(){}
void listenNative(bool){}
void pollNative(std::vector<Packet>&){}
#endif
void paintPanel(const Interface& ui,const Session& s,int width,int height,std::vector<uint8_t>& dest){
    @autoreleasepool{
        static ain::display::InkMap map;
        if(!map.c || map.width!=width || map.height!=height)map.prepare(width,height);
        map.typeset(ui,s,true);
        dest.resize(map.rgba.size());
        const auto* pixels=map.rgba.data();
        for(size_t n=0;n<dest.size();n+=4){
            int alpha=pixels[n+3];
            dest[n+3]=alpha;
            for(int j=0;j<3;j++)dest[n+j]=alpha?uint8_t(std::min(255,(255*pixels[n+2-j])/alpha)):0;
        }
    }
}
}
