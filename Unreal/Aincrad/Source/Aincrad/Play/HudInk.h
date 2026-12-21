#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#include "Interface.h"
#if AINCRAD_VISIONOS
#include "SatchelInk.h"
#endif
namespace ain::display {
struct InkMap {
    // Apple resolves per-app and system preferences, including regional variants.
    // The standalone Metal inspector has no app bundle. It can use the same
    // resource tree when launched from the project or via AINCRAD_LOCALIZATION_DIR.
    NSDictionary<NSString*,NSString*>* labels=nil;
    bool traditional=false;
    void loadLabels(){
        NSString* file=nil;
#if defined(AINCRAD_VISIONOS) && AINCRAD_VISIONOS
        file=[[NSBundle mainBundle] pathForResource:@"HUD" ofType:@"strings"];
        traditional=[[[NSBundle mainBundle] preferredLocalizations].firstObject isEqualToString:@"zh-Hant"];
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
    std::vector<uint8_t> rgba;
    CGContextRef c=nullptr;
    InkMap()=default;
    InkMap(const InkMap&)=delete;
    InkMap& operator=(const InkMap&)=delete;
    ~InkMap(){if(c)CGContextRelease(c);}
    static double hue(double h,double step){
        double value=h+step;value-=std::floor(value);
        return ain::play::sat(std::abs(6.*value-3.)-1.);
    }
    void prepare(int w,int h){
        loadLabels();
        width=w;height=h;
        if(c)CGContextRelease(c);
        rgba.resize(width*height*4);
        auto space=CGColorSpaceCreateDeviceRGB();
        c=CGBitmapContextCreate(rgba.data(),width,height,8,width*4,space,
            static_cast<uint32_t>(kCGImageAlphaPremultipliedLast)|static_cast<uint32_t>(kCGBitmapByteOrder32Big));
        CGColorSpaceRelease(space);
        CGContextTranslateCTM(c,0,height);CGContextScaleCTM(c,width/1600.,-height/900.);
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
    void typeset(const ain::play::Interface& ui,const ain::play::Session& s,bool includeBackground){
        std::fill(rgba.begin(),rgba.end(),0);
        auto choice=s.kept.glass;
        CGContextSetLineCap(c,kCGLineCapRound);
        for(int k=0;k<ui.count;k++){
            auto b=ui.panels[k];int i=b.id;
            double x=b.x,y=b.y;
#if AINCRAD_VISIONOS
            if(i==7){
                const double lift=ui.pocketPull>=0?ui.pocketProgress:(ui.pocketHover>=0?1.:0.);
                satchelInk(c,ui.pocketCounts[0],ui.pocketCounts[1],ui.pocketCounts[2],ui.pocketHover,
                    ui.pocketPull,ui.pocketPull>=0?ui.pocketPull:ui.pocketHover,
                    ui.pocketPull>=0?std::min(1.,lift*3.+.51):lift,b.opacity,&s.kept.fruit);
                continue;
            }
#endif
            if(includeBackground && b.opacity>.01){
                CGRect rect=CGRectMake(x-b.w*.5,y-b.h*.5,b.w,b.h);
                auto shape=CGPathCreateWithRoundedRect(rect,b.radius,b.radius,nullptr);
                CGContextSaveGState(c);
                CGContextSetAlpha(c,b.opacity);
                double shade=choice.mode==ain::play::GlassMode::Tint?choice.strength:0.;
                double r=.115+shade*.57*hue(choice.hue,0),green=.126+shade*.57*hue(choice.hue,2./3),blue=.137+shade*.57*hue(choice.hue,1./3);
#if AINCRAD_VISIONOS
                CGContextSetRGBFillColor(c,r,green,blue,.34+.09*b.press);
#else
                CGContextSetRGBFillColor(c,r,green,blue,.72);
#endif
                CGContextAddPath(c,shape);CGContextFillPath(c);
#if !AINCRAD_VISIONOS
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
            CGContextTranslateCTM(c,x,y);CGContextScaleCTM(c,1.+.05*b.hot-.11*b.press,1.+.05*b.hot-.11*b.press);
#if !AINCRAD_VISIONOS
            if(b.hot>.06){
                CGContextSetRGBStrokeColor(c,1.,1.,1.,.9);
                CGContextSetLineWidth(c,1.45);
                auto shape=CGPathCreateWithRoundedRect(CGRectMake(-b.w*.5+5,-b.h*.5+5,b.w-10,b.h-10),b.radius-5,b.radius-5,nullptr);
                CGContextAddPath(c,shape);CGContextStrokePath(c);CGPathRelease(shape);
            }
#else
            if(i>=94&&i<=97){
                NSString* locale=[NSBundle mainBundle].preferredLocalizations.firstObject;
                bool en=[locale isEqualToString:@"en"],tc=[locale isEqualToString:@"zh-Hant"];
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
                int rgb=skill.rgb;CGContextSetRGBStrokeColor(c,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1);
                emblem(-92,0,18,3+index%5,.6);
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
                if(i==10)emblem(0,0,19,5);
                if(i==11){stroke(-12,15,13,-15,3.7);stroke(-15,0,2,13,2.4);stroke(12,15,-13,-15,2.82);stroke(14,1,-2,13,2.1);}
                if(i==12){CGContextSetLineWidth(c,2.01);CGContextStrokeRect(c,CGRectMake(-14,-10,28,26));stroke(-8,-10,-4,-16,2);stroke(-4,-16,4,-16,2);stroke(4,-16,8,-10,2);stroke(-14,0,14,0,2);}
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
                text(title,-105,0,20,false,true);
                stroke(107,-6,113,0,1.9);stroke(107,6,113,0,1.9);
            }else if(i==60){
                text(@"玻璃外观",-207,0,25,false,true);
                text(@"设置",178,0,16,true,false,.84);
            }else if(i>=61&&i<=63){
                NSArray* modes=@[@"透明",@"跟随环境",@"自选颜色"];
                text(modes[i-61],0,0,20,true,false);
            }else if(i==64){
                NSArray* details=@[@"无色玻璃",@"随背景明暗调整",@"自选色调"];
                text(details[int(choice.mode)],-205,-13,22,false,true);
                text(@"轻触下方色板可切换颜色",-205,19,15,false,false,.81);
                emblem(178,0,27,5,s.elapsed*.24);
            }else if(i>=65 && i<=72){
                double hr=(i-65)/8.;
                CGContextSetRGBFillColor(c,.96*(.39+.61*hue(hr,0.)),.96*(.39+.61*hue(hr,2./3)),.96*(.39+.61*hue(hr,1./3)),1.);
                CGContextFillEllipseInRect(c,CGRectMake(-16,-16,32,32));
                if(int(choice.mode)==2 && std::abs(choice.hue-hr)<.01)circle(0,0,20,1.92);
            }else if(i==73 || i==75){
                stroke(-9.,0,9.,0,2.1);if(i==75)stroke(0,-9,0,9,2.1);
            }else if(i==74){
                text(@"色彩浓度",-114,0,18,false);
                text([NSString stringWithFormat:@"%d%%",int(100*choice.strength+.5)],88,0,20,true,true);
            }else if(i>=20){
                auto& act=i>=40?ain::play::art(i-40):ain::play::spell(i-20);
                auto rgb=act.rgb;
                CGContextSetRGBStrokeColor(c,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1.);
                emblem(-86,0,19,3+i%5,.314*i);
                text([NSString stringWithUTF8String:act.name],-53,-8,19,false,true);
                text([NSString stringWithUTF8String:act.rune],-52,13,10,false,false,.82,1.19);
                text([NSString stringWithFormat:@"%02d",i%20+1],89,0,15,true,false,.78);
            }
            CGContextRestoreGState(c);
        }
    }
};
} // namespace ain::display
