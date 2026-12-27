#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#include "InkPlan.h"
#include "SkillInk.h"
#include "../Spatial/Geography.h"
#if SAO_SPATIAL_UI
#include "SatchelInk.h"
#endif
namespace ain::display {
struct InkMap {
    // Apple resolves per-app and system preferences, including regional variants.
    // The standalone Metal inspector has no app bundle. It can use the same
    // resource tree when launched from the project or via AINCRAD_LOCALIZATION_DIR.
    NSDictionary<NSString*,NSString*>* labels=nil;
#if AINCRAD_VISIONOS && (!defined(UE_BUILD_SHIPPING) || !UE_BUILD_SHIPPING)
    NSString* buildDigits=nil;
#endif
    bool traditional=false;
    bool english=false;
    void loadLabels(){
        NSString* file=nil;
#if AINCRAD_VISIONOS && (!defined(UE_BUILD_SHIPPING) || !UE_BUILD_SHIPPING)
        NSURL* stamp=[[NSBundle mainBundle] URLForResource:@"SAOBuild" withExtension:@"txt"];
        if(stamp)buildDigits=[NSString stringWithContentsOfURL:stamp encoding:NSUTF8StringEncoding error:nil];
#endif
#if SAO_SPATIAL_UI
        file=[[NSBundle mainBundle] pathForResource:@"HUD" ofType:@"strings"];
        NSString* language=[NSBundle preferredLocalizationsFromArray:@[@"en",@"zh-Hans",@"zh-Hant"]
            forPreferences:NSLocale.preferredLanguages].firstObject;
        traditional=[language isEqualToString:@"zh-Hant"];english=[language isEqualToString:@"en"];
        if(!file){
            NSString* base=[NSProcessInfo processInfo].environment[@"AINCRAD_LOCALIZATION_DIR"];
            if(base)file=[base stringByAppendingPathComponent:[language stringByAppendingString:@".lproj/HUD.strings"]];
        }
#else
        NSArray* supported=@[@"en",@"zh-Hans",@"zh-Hant"];
        NSString* language=[NSBundle preferredLocalizationsFromArray:supported
            forPreferences:[NSLocale preferredLanguages]].firstObject ?: @"en";
        traditional=[language isEqualToString:@"zh-Hant"];
        NSString* base=[NSProcessInfo processInfo].environment[@"AINCRAD_LOCALIZATION_DIR"];
        if(!base)base=@"Apple/VisionPro/Resources";
        file=[base stringByAppendingPathComponent:[language stringByAppendingString:@".lproj/HUD.strings"]];
#endif
        if(file){
            NSData* data=[NSData dataWithContentsOfFile:file];
            if(data)labels=[NSPropertyListSerialization propertyListWithData:data options:NSPropertyListImmutable format:nullptr error:nil];
        }
    }
    NSString* label(NSString* original)const{
        return [labels objectForKey:original] ?: original;
    }
    int width=1920,height=1080;
    ain::play::InkArea area{};
    bool loaded=false;
    std::vector<uint8_t> rgba;
    CGContextRef c=nullptr;
    std::vector<uint8_t> letters;
    CGContextRef mask=nullptr;
    InkMap()=default;
    InkMap(const InkMap&)=delete;
    InkMap& operator=(const InkMap&)=delete;
    ~InkMap(){if(c)CGContextRelease(c);if(mask)CGContextRelease(mask);}
    static double hue(double h,double step){
        double value=h+step;value-=std::floor(value);
        return ain::play::sat(std::abs(6.*value-3.)-1.);
    }
    void prepare(int w,int h,bool collectLetters=false,ain::play::InkArea clip={}){
        if(!loaded){loadLabels();loaded=true;}
        area=clip.whole()?ain::play::InkArea{0,0,w,h}:clip;
        if(c && w==width && h==height && collectLetters==bool(mask))return;
        width=w;height=h;
        if(c)CGContextRelease(c);
        if(mask){CGContextRelease(mask);mask=nullptr;}
        letters.clear();
        if(collectLetters){
            letters.resize(width*height);
            auto gray=CGColorSpaceCreateDeviceGray();
            mask=CGBitmapContextCreate(letters.data(),width,height,8,width,gray,kCGImageAlphaNone);
            CGColorSpaceRelease(gray);
        }
        rgba.resize(width*height*4);
        auto space=CGColorSpaceCreateDeviceRGB();
        c=CGBitmapContextCreate(rgba.data(),width,height,8,width*4,space,
            static_cast<uint32_t>(kCGImageAlphaPremultipliedLast)|static_cast<uint32_t>(kCGBitmapByteOrder32Big));
        CGColorSpaceRelease(space);
        CGContextTranslateCTM(c,0,height);CGContextScaleCTM(c,w/1600.,-h/900.);
    }
    void text(NSString* str,double x,double y,double size,bool center=true,bool bold=false,double alpha=1.,double kern=0.){
        str=label(str);
        CFStringRef fontName=traditional?
            (bold?CFSTR("PingFangTC-Semibold"):CFSTR("PingFangTC-Medium")):
            (bold?CFSTR("PingFangSC-Semibold"):CFSTR("PingFangSC-Medium"));
        CTFontRef font=CTFontCreateWithName(fontName,size,nullptr);
        if(!font)return;
        NSDictionary* props=@{(__bridge NSString*)kCTFontAttributeName:(__bridge id)font,
            (__bridge NSString*)kCTForegroundColorFromContextAttributeName:@YES,
            (__bridge NSString*)kCTKernAttributeName:@(kern)};
        auto a=[[NSAttributedString alloc] initWithString:str attributes:props];
        CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
        CGFloat asc=0,desc=0;
        double w=CTLineGetTypographicBounds(line,&asc,&desc,nullptr);
        CGContextSaveGState(c);CGContextSetTextMatrix(c,CGAffineTransformMakeScale(1,-1));
        auto space=CGColorSpaceCreateDeviceRGB();const CGFloat values[]={0.,0.,0.,.94};CGColorRef shadow=CGColorCreate(space,values);CGColorSpaceRelease(space);
        CGContextSetShadowWithColor(c,CGSizeMake(0,1),3.5,shadow);CGColorRelease(shadow);
        CGContextSetTextPosition(c,center?x-w*.5:x,y+(asc-desc)*.48);
        CGContextSetRGBFillColor(c,.982,.992,1.,alpha);
        CTLineDraw(line,c);
#if SAO_SPATIAL_UI
        typeMask(c,mask,line,center?x-w*.5:x,y+(asc-desc)*.48);
#endif
        CGContextRestoreGState(c);CFRelease(font);CFRelease(line);
    }
    void stroke(double x1,double y1,double x2,double y2,double w){
        CGContextSetLineWidth(c,w);CGContextBeginPath(c);CGContextMoveToPoint(c,x1,y1);
        CGContextAddLineToPoint(c,x2,y2);CGContextStrokePath(c);
    }
    void circle(double x,double y,double r,double w){
        CGContextSetLineWidth(c,w);CGContextStrokeEllipseInRect(c,CGRectMake(x-r,y-r,2*r,2*r));
    }
    void emblem(double x,double y,double r,int rays,double a=0){
        circle(x,y,r,1.18);
        for(int j=0;j<rays;j++){
            double t=j*2*ain::pi/rays+a;
            double px=x+std::sin(t)*r*.843,py=y-std::cos(t)*r*.843;
            stroke(x-std::cos(t)*r*.17,y-std::sin(t)*r*.17,px,py,1.52);
            stroke(x+std::cos(t)*r*.17,y+std::sin(t)*r*.17,px,py,1.52);
        }
    }
    void inkLine(int rgb,double a=1){
        CGContextSetRGBStrokeColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void railFace(const ain::play::Rail& rail){
        const double r=rail.half,y=rail.y;
        if(!mask){
            inkLine(0x192633,.62);stroke(-r,y,r,y,9.);
            inkLine(0xc5cbd3,.73);stroke(-r,y,r,y,7.);
            inkLine(0x168bff);stroke(-r,y,rail.x,y,7.);
            const double w=rail.flat+rail.radius;
            auto path=CGPathCreateWithRoundedRect(CGRectMake(rail.x-w,y-rail.radius,2*w,2*rail.radius),
                rail.radius,rail.radius,nullptr);
            CGContextAddPath(c,path);CGPathRelease(path);
            CGContextSetRGBFillColor(c,1,1,1,.95);CGContextFillPath(c);
        }
    }
#include "MapInk.inl"
#if SAO_SPATIAL_UI
#include "FieldInk.inl"
#endif
    void tabIcon(int id,double t){
        CGContextSaveGState(c);
        auto space=CGColorSpaceCreateDeviceGray();const CGFloat rgbaShadow[]={0.,.84};
        auto shadow=CGColorCreate(space,rgbaShadow);CGColorSpaceRelease(space);
        CGContextSetShadowWithColor(c,{0,1},2.4,shadow);CGColorRelease(shadow);
        CGContextBeginTransparencyLayerWithRect(c,CGRectMake(-27,-27,54,54),nullptr);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        auto gold=[&](){CGContextSetRGBStrokeColor(c,1.,.84,.53,t);};
        if(id==10){
            // A single reversible gesture winds the star and counter-rotates
            // the five strokes of the seal. The outer crystal never turns.
            const double open=std::sin(ain::pi*t),ring=19.+3.4*open+1.25*t;
            const double turn=2.96*t+.22*open,orbit=-1.49*t;
            inkLine(0xdbf4ff,.90-.27*t);circle(0,0,ring,1.15);
            for(int j=0;j<5;j++){
                const double a=-ain::pi*.5+j*.4*ain::pi+orbit;
                inkLine(j==0?0xffce78:0x99e8ff,(j==0?.92:.23)+.55*t*(j==0?.14:1.));
                CGContextSetLineWidth(c,1.6+.85*t);
                CGContextBeginPath(c);CGContextAddArc(c,0,0,ring,a-.4,a+.19+.12*t,0);CGContextStrokePath(c);
                const double x=std::cos(a),y=std::sin(a);
                inkLine(0xffdb94,.22+.78*t);
                stroke(x*(ring-3.),y*(ring-3.),x*(ring+1.7),y*(ring+1.7),1.7);
            }
            auto tip=[&](int index){
                const double a=turn+index*.4*ain::pi-ain::pi*.5;
                const double r=15.9+1.65*t-2.1*open;
                return CGPointMake(r*std::cos(a),r*std::sin(a));
            };
            CGContextBeginPath(c);auto first=tip(0);CGContextMoveToPoint(c,first.x,first.y);
            for(int j=1;j<5;j++){auto p=tip(j*2);CGContextAddLineToPoint(c,p.x,p.y);}
            CGContextClosePath(c);inkLine(0xf0fbff,.98);
            CGContextSetLineWidth(c,1.8+.25*t);CGContextStrokePath(c);
            const double spark=1.7+2.4*t+1.55*open;
            CGContextSaveGState(c);CGContextRotateCTM(c,-turn*.41);
            CGContextBeginPath(c);
            for(int i=0;i<8;i++){
                const double a=i*ain::pi*.25,r=i%2?spark*.36:spark;
                if(!i)CGContextMoveToPoint(c,r,0.);else CGContextAddLineToPoint(c,r*std::cos(a),r*std::sin(a));
            }
            CGContextClosePath(c);CGContextSetRGBFillColor(c,1.,.83,.49,.72+.28*t);
            CGContextFillPath(c);CGContextRestoreGState(c);
        }else if(id==11){
            for(int side:{-1,1}){
                CGContextSaveGState(c);
                CGContextScaleCTM(c,side,1);
                CGContextTranslateCTM(c,-8,10);
                CGContextRotateCTM(c,.21*t);
                stroke(-5,6,0,0,3);
                stroke(-5,-4,5,4,2.3);
                stroke(0,0,18,-23,3.2);
                stroke(18,-23,21,-29,1.7);
                gold();stroke(14,-18,18,-23,2.2);
                CGContextRestoreGState(c);
            }
        }else{
            // Keep the base grounded and lift only the handle and flap.
            stroke(-14,-1-5*t,-14,12,2);stroke(14,-1-5*t,14,12,2);
            stroke(-14,12,-10,16,2);stroke(14,12,10,16,2);stroke(-10,16,10,16,2);
            CGContextTranslateCTM(c,0,-5*t);
            stroke(-6,-10,-4,-15,2);stroke(-4,-15,4,-15,2);stroke(4,-15,6,-10,2);
            stroke(-15,-10,15,-10,2);stroke(-15,-10,-14,-1,2);stroke(15,-10,14,-1,2);
            stroke(-14,-1,0,3,2);stroke(14,-1,0,3,2);
            CGContextSetRGBStrokeColor(c,.08,.14,.19,.75);stroke(0,1,0,5,6.8);
            CGContextSetRGBStrokeColor(c,1.,.987-.19*t,1.-.62*t,1.);stroke(0,1,0,5,4.6);
            if(t>0.){CGContextSetRGBFillColor(c,.38,.22,.06,t);CGContextFillEllipseInRect(c,CGRectMake(-1.,1.9,2.,2.));}
        }
        CGContextEndTransparencyLayer(c);
        CGContextRestoreGState(c);
    }
    void exportMask(std::vector<uint8_t>& dest)const{
        if(area.glyphOnly){dest.clear();return;}
        dest.resize(area.w*area.h);
        for(int y=0;y<area.h;y++)
            std::copy_n(letters.data()+(area.y+y)*width+area.x,area.w,dest.data()+area.w*y);
    }
    void exportBGRA(std::vector<uint8_t>& dest)const{
        dest.resize(area.w*area.h*4);
        for(int y=0;y<area.h;y++){
            const auto* src=rgba.data()+4*((area.y+y)*width+area.x);
            auto* out=dest.data()+4*area.w*y;
            for(int n=0;n<area.w*4;n+=4){
                const int alpha=src[n+3];
                out[n+3]=alpha;
                if(!alpha){out[n]=out[n+1]=out[n+2]=0;continue;}
                for(int j=0;j<3;j++)out[n+j]=uint8_t(std::min(255,(255*src[n+2-j])/alpha));
            }
        }
    }
    void typeset(const ain::play::Interface& ui,const ain::play::Session& s,bool includeBackground){
        // Keep the device origin fixed for text hinting and gradient dithering.
        // Clear, paint and export only this cell, even on a shared canvas.
        for(int y=area.y;y<area.y+area.h;y++){
            std::fill_n(rgba.data()+4*(y*width+area.x),4*area.w,0);
            if(mask)std::fill_n(letters.data()+y*width+area.x,area.w,0);
        }
        CGContextSaveGState(c);
        if(mask)CGContextSaveGState(mask);
        auto choice=s.kept.glass;
        CGContextSetLineCap(c,kCGLineCapRound);
#if SAO_SPATIAL_UI
        const bool inField=s.arrival.enabled || (s.mode==ain::play::Entry::Field && ui.page!=ain::play::Page::Start && ui.page!=ain::play::Page::Hold);
#endif
        // Keep Core Graphics' device clip identical for full and partial
        // prints. Only the requested rectangle is cleared and exported.
        CGContextScaleCTM(c,1600./ui.windows.width(),1.);
        double shift=0.;
        for(int k=0;k<ui.count;k++){
            auto b=ui.panels[k];int i=b.id;
            const double next=ui.windows.shift(ain::play::ArmWindows::layer(i));
            CGContextTranslateCTM(c,next-shift,0.);
            shift=next;
            double x=b.x,y=b.y;
            using ArmWindow=ain::play::ArmWindows;
            const bool utility=ArmWindow::layer(i)!=ArmWindow::Book;
            if(!area.whole() && (area.slot>=0?i!=7:k!=area.cell)){
                if(!utility || area.slot>=0 || !ArmWindow::houses(i,ui.panels[area.cell].id))continue;
            }
            if(utility){
                utilityFace(b,ui);
                if(ArmWindow::shell(i))continue;
            }
#if SAO_SPATIAL_UI
            if(inField && i!=5){
                const double t=ui.display(b).opacity;
                b.opacity=ain::play::smooth(t/.74);
            }
            // The final-pass mesh owns visibility. Baking the same fade into
            // a slower atlas caused the opening edge to lead its contents.
            if(mask && inField)b.opacity=1.;
            if(inField && !utility && includeBackground && b.opacity>.01)fieldRow(b,ui,s);
            if(inField && (i==90 || i==5))continue;
            if(i==7){
                satchelInk(c,ui,b.opacity,s.kept.fruit,mask,area.slot);
                continue;
            }
            if(!inField)
#endif
            if(!utility && includeBackground && b.opacity>.01){
                CGRect rect=CGRectMake(x-b.w*.5,y-b.h*.5,b.w,b.h);
                auto shape=CGPathCreateWithRoundedRect(rect,b.radius,b.radius,nullptr);
                CGContextSaveGState(c);
                CGContextSetAlpha(c,b.opacity);
                double shade=choice.mode==ain::play::GlassMode::Tint?choice.strength:0.;
                double r=.115+shade*.57*hue(choice.hue,0),green=.126+shade*.57*hue(choice.hue,2./3),blue=.137+shade*.57*hue(choice.hue,1./3);
#if SAO_SPATIAL_UI
                CGContextSetRGBFillColor(c,r,green,blue,.34+.09*b.press);
#else
                CGContextSetRGBFillColor(c,r,green,blue,.72+.12*b.press);
#endif
                CGContextAddPath(c,shape);CGContextFillPath(c);
#if !SAO_SPATIAL_UI
                CGContextSetRGBStrokeColor(c,1,1,1,.71+b.hot*.26);
                CGContextSetLineWidth(c,1.8+2.1*b.hot);
                CGContextAddPath(c,shape);CGContextStrokePath(c);
#endif
                CGContextAddPath(c,shape);CGContextClip(c);
                auto space=CGColorSpaceCreateDeviceRGB();
                const CGFloat stops[]={0,.086,.26,.62,.89,1.};
                const CGFloat colors[]={1,1,1,.38, 1,1,1,.127, 1,1,1,.03, 0,0,0,.05,1,1,1,.06,1,1,1,.42};
                auto gradient=CGGradientCreateWithColorComponents(space,colors,stops,6);
                CGContextDrawLinearGradient(c,gradient,CGPointMake(x,y-b.h*.5),CGPointMake(x,y+b.h*.5),0);
                CGGradientRelease(gradient);CGColorSpaceRelease(space);CGPathRelease(shape);CGContextRestoreGState(c);
            }
            if(b.opacity<.45)continue;
            CGContextSaveGState(c);
            CGContextSetAlpha(c,ain::play::smooth((b.opacity-.45)/.55));
            CGContextSetRGBStrokeColor(c,.96,.987,1.,.95);
            CGContextTranslateCTM(c,x,y);
            if(surveyFace(b,ui,s)){CGContextRestoreGState(c);continue;}
#if !SAO_SPATIAL_UI
            if(!utility && b.hot>.06){
                CGContextSetRGBStrokeColor(c,1.,1.,1.,.9);
                CGContextSetLineWidth(c,1.45);
                auto shape=CGPathCreateWithRoundedRect(CGRectMake(-b.w*.5+5,-b.h*.5+5,b.w-10,b.h-10),b.radius-5,b.radius-5,nullptr);
                CGContextAddPath(c,shape);CGContextStrokePath(c);CGPathRelease(shape);
            }
#else
            if(inField && ain::play::Interface::slider(i)){
                sliderFace(b,ui);CGContextRestoreGState(c);continue;
            }
            if(i==86 || i==127){
                if(i==127)text(english?@"Get unstuck":traditional?@"脫離假死":@"脱离假死",0,0,24,true,true);
                else{
                    text(ui.boundaryFailed?(english?@"Move back to safe ground":traditional?@"請返回可站立區域":@"请返回可站立区域"):
                          (english?@"Boundary · Return to the grid":traditional?@"已到邊界，請回到網格內":@"已到边界，请回到网格内"),0,-12,23,true,true);
                    text(english?@"Drag this panel or reset your position":traditional?@"可拖動提示，或在安全位置重新定位":@"可拖动提示，或在安全位置重新定位",0,19,16,true,false,.88);
                }
                CGContextRestoreGState(c);continue;
            }
            if(inField && i==87){
                text(english?@"Preparing the field…":traditional?@"正在載入周圍場景…":@"正在载入周围场景…",0,0,19);
                CGContextRestoreGState(c);continue;
            }
            if(inField && (i>=100 || i==85)){gmRow(i,ui);CGContextRestoreGState(c);continue;}
            if(inField && (i==88 || i==89 || i==96 || i==98 ||
               (ui.page==ain::play::Page::Hidden && i>=20 && i<49))){
                const bool en=english,tc=traditional;
                if(i==88){
                    gripPrompt(ui.gripGuide,s.dominant==ain::play::right);
                }else if(i==89){
                    NSString* name=[[NSUserDefaults standardUserDefaults] stringForKey:@"SAOCharacterName"];
                    if(!name.length)name=@"木鸟";
                    if(name.length>10)name=[[name substringWithRange:[name rangeOfComposedCharacterSequencesForRange:NSMakeRange(0,9)]] stringByAppendingString:@"…"];
                    text(name,-202,-5,22,false,true);
                    NSString* tool=s.equipped==ain::play::Tool::Palm?(en?@"Unarmed":@"空手"):
                        s.equipped==ain::play::Tool::Sword?(en?@"Sword":tc?@"單手劍":@"单手剑"):(en?@"Staff":@"法杖");
                    if(ui.withShield)tool=[tool stringByAppendingString:en?@"   /   Shield":@"   /   盾"];
                    text(tool,66,-5,17,true,false,.89);
                    text([NSString stringWithFormat:@"Lv. %d",s.characterLevel],181,-5,16,true,true);
                }else if(i==96){
                    text(en?@"Reset stick":tc?@"重設操作柄":@"重设操作柄",0,0,18,true,true);
                }else if(i==98){
                    text(ui.inspection?(en?@"Hide data":tc?@"隱藏手勢診斷":@"隐藏手势诊断"):
                        (en?@"Hand data":tc?@"手勢診斷":@"手势诊断"),0,0,18,true,false);
                }else{
                    auto& skill=i>=40?ain::play::art(i-40):ain::play::spell(i-20);
                    SkillInk::mark(c,i,-56,0,15.5,0);
                    text([NSString stringWithUTF8String:skill.name],13,0,16,true,true);
                }
                CGContextRestoreGState(c);continue;
            }
            if(i>=94&&i<=97){
                bool en=english,tc=traditional;
                if(i==95){
                    text(ui.lockedTarget?(en?@"Unlock":tc?@"解除鎖定":@"解除锁定"):(en?@"Lock on":tc?@"鎖定目標":@"锁定目标"),0,0,18,true,true);

                }else{
                    const bool sword=i==94;
                    int time=sword?ui.groundSword:ui.groundStaff;
                    auto icon=snapshot::copyImage(sword?3:4,nullptr);
                    if(icon){
                        CGContextSaveGState(c);CGContextSetAlpha(c,time>0?.50:.95);
                        CGContextTranslateCTM(c,-73,0);CGContextScaleCTM(c,1,-1);
                        CGContextDrawImage(c,CGRectMake(-23,-23,46,46),icon);
                        CGContextRestoreGState(c);CGImageRelease(icon);
                    }
                    NSString* name=sword?(en?@"Sword":tc?@"長劍":@"长剑"):(en?@"Staff":@"法杖");
                    text(name,-40,-10,16,false,true);
                    NSString* verb=time>0?[NSString stringWithFormat:en?@"Recall · %ds":@"召回 · %d s",time]:(en?@"Retrieve":@"取出");
                    text(verb,-40,10,14,false,false,.84);
                }
                CGContextRestoreGState(c);continue;
            }
#endif
            if(i==1){
                emblem(0,0,32,4);circle(0,0,24,.9);
                stroke(0,-35,0,35,1.11);
            }else if(i==2){
                text(@"SUPER  AGENT  ONLINE",0,-24,13,true,false,.92,3.7);
                text(s.mode==ain::play::Entry::Paused?@"要回到起始之层吗？":@"是否进入 SAO 的世界？",0,11,34,true,true,1.,1.1);
            }else if(i==3){
                text(s.mode==ain::play::Entry::Paused?@"继续":@"Link Start",-13,0,28,true,true);
                stroke(93,-8,102,0,2.35);stroke(93,8,102,0,2.35);
#if AINCRAD_VISIONOS && (!defined(UE_BUILD_SHIPPING) || !UE_BUILD_SHIPPING)
                if(buildDigits.length && b.w>260.)text(buildDigits,-108,23,11,false,false,.40,.22);
#endif
            }else if(i==4){
                emblem(-141,0,19,4);
                text(@"起始之层",-105,-10,17,false,true);
                text(@"北门原野",4,-10,15,false,false,.86);
                text([NSString stringWithFormat:@"%d",int(s.sim.health)],135,-10,17,true,true);
                CGContextSetRGBStrokeColor(c,1,1,1,.26);stroke(-104,14,143,14,5);
                CGContextSetRGBStrokeColor(c,.47,1,.76,.98);stroke(-104,14,-104+247*s.sim.health*.01,14,5);
            }else if(i==5){
                int index=s.equipped==ain::play::Tool::Spell?s.magic:s.technique;
                auto& skill=s.equipped==ain::play::Tool::Spell?ain::play::spell(index):ain::play::art(index);
                if(s.equipped==ain::play::Tool::Palm)emblem(-92,0,16,4);
                else SkillInk::mark(c,(s.equipped==ain::play::Tool::Spell?20:40)+index,-92,0,18,0);
                text(s.equipped==ain::play::Tool::Palm?@"空手":[NSString stringWithUTF8String:skill.name],-56,0,21,false,true);
                text(s.equipped==ain::play::Tool::Spell?@"法术":@"行动",71,0,15,true,false,.87);
            }else if(i==6){
                text(ui.page==ain::play::Page::Spells?@"术式手册":@"剑技手册",-225,0,23,false,true);
                text(ui.page==ain::play::Page::Spells?@"十种法术":@"九式",191,0,15,true,false,.86);
            }else if(i==7){
                text(@"随身物品",-171,-60,22,false,true);
                text([NSString stringWithFormat:label(@"风纹石  ×  %d                 珂尔  ×  %d"),s.kept.ore,s.kept.coins],-170,3,18,false);
                text([NSString stringWithFormat:label(@"苹果  ·  已咬 %d 口"),s.kept.fruit.bites],-170,53,17,false);
            }else if(i==8||i==9)text(i==8?(s.kept.chest.opened<0?@"打开宝箱":@"全部收进背包"):@"张开接手的手指，再捏合",0,0,19);
            else if(i>=10 && i<14){
                if(i<13)tabIcon(i,ain::play::smooth(ui.tabPhase[i-10]));
                if(i==13){stroke(-11,-11,11,11,2.4);stroke(-11,11,11,-11,2.4);}
            }else if(i==19){
                text(@"开启启动口令识别",0,0,16);
            }else if(i>=14 && i<=18){
                NSArray* names=@[@"开始山猪试炼",@"腾出双手",@"切换惯用手",@"玻璃外观",@"暂离原野"];
                NSString* title=names[i-14];
                if(i==14 && ui.revive){
                    NSString* tag=[NSBundle mainBundle].preferredLocalizations.firstObject;
                    title=[tag hasPrefix:@"en"]?@"Recover here":[tag isEqualToString:@"zh-Hant"]?@"原地復甦 · 恢復移動":@"原地复苏 · 恢复移动";
                }
#if SAO_SPATIAL_UI
                if(i==17)title=english?@"Settings":traditional?@"設定":@"设置";
                text(title,-187,0,20,false,true);
                stroke(177,-6,183,0,1.9);stroke(177,6,183,0,1.9);
#else
                text(title,-105,0,20,false,true);
                stroke(107,-6,113,0,1.9);stroke(107,6,113,0,1.9);
#endif
            }else if(i==60){
#if SAO_SPATIAL_UI
                text(@"设置",-209,0,23,false,true);
                text(english?@"Movement and glass":traditional?@"移動與玻璃":@"移动与玻璃",english?128:165,0,16,true,false,.86);
#else
                text(@"玻璃外观",-207,0,23,false,true);
                text(@"设置",178,0,16,true,false,.84);
#endif
            }else if(i>=61&&i<=63){
                NSArray* modes=@[@"透明",@"跟随环境",@"自选颜色"];
                text(modes[i-61],0,0,20,true,false);
            }else if(i==64){
                NSArray* details=@[@"无色玻璃",@"随背景明暗调整",@"自选色调"];
                text(details[int(choice.mode)],-205,-13,22,false,true);
                text(@"轻触下方色板可切换颜色",-205,19,15,false,false,.81);
                emblem(178,0,27,5);
            }else if(i>=65 && i<=72){
                double hr=(i-65)/8.;
                CGContextSetRGBFillColor(c,.96*(.39+.61*hue(hr,0.)),.96*(.39+.61*hue(hr,2./3)),.96*(.39+.61*hue(hr,1./3)),1.);
                CGContextFillEllipseInRect(c,CGRectMake(-16,-16,32,32));
                if(ui.swatch==i){
                    circle(0,0,20,1.92);
                    const double f=1.-std::pow(1.-ui.swatchMark,3.);
                    CGContextSetRGBStrokeColor(c,.06,.115,.16,.94);
                    const double shortLeg=std::min(1.,f*3.);
                    stroke(-7.,0.,-7.+5.*shortLeg,5.*shortLeg,3.25);
                    if(f>1./3.)stroke(-2.,5.,-2.+9.5*(1.5*f-.5),5.-10.*(1.5*f-.5),3.25);
                }
            }else if(i==73 || i==75 || i==77 || i==78){
                stroke(-9.,0,9.,0,2.1);if(i==75 || i==78)stroke(0,-9,0,9,2.1);
#if !SAO_SPATIAL_UI
            }else if(i==74){
                text(@"色彩浓度",-b.rail.half,-12,16,false);
                text([NSString stringWithFormat:@"%d%%",int(100*choice.amount()+.5)],b.rail.half-23,-12,16,true,true);
                railFace(b.rail);
#endif
            }else if(i>=20){
                auto& act=i>=40?ain::play::art(i-40):ain::play::spell(i-20);
                SkillInk::mark(c,i,-86,0,19,ui.detail(b));
                if(mask && !area.whole()){CGContextRestoreGState(c);continue;}
                text([NSString stringWithUTF8String:act.name],-53,-8,19,false,true);
                text([NSString stringWithUTF8String:act.rune],-52,13,10,false,false,.82,1.19);
                text([NSString stringWithFormat:@"%02d",i%20+1],89,0,15,true,false,.78);
            }
            CGContextRestoreGState(c);
        }
        if(mask)CGContextRestoreGState(mask);
        CGContextRestoreGState(c);
    }
};
} // namespace ain::display
