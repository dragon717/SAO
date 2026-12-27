#pragma once
#include "GlassStatus.h"
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>

namespace ain::display::glass {
inline int language(){
    static int code=[]{
        NSString* lang=[NSBundle preferredLocalizationsFromArray:@[@"en",@"zh-Hans",@"zh-Hant"]
            forPreferences:NSLocale.preferredLanguages].firstObject;
        return [lang isEqual:@"zh-Hant"]?2:([lang isEqual:@"zh-Hans"]?1:0);
    }();
    return code;
}
struct Ink {
    CGContextRef c;
    int lang;
    NSString* tr(NSString* en,NSString* cn,NSString* tw)const{return lang==0?en:lang==1?cn:tw;}
    void box(double x,double y,double w,double h,double r,double alpha=1,int rgb=0xffffff){
        if(w<=0||h<=0)return;
        r=std::min(r,std::min(w,h)*.5);
        auto path=CGPathCreateWithRoundedRect(CGRectMake(x,y,w,h),r,r,nullptr);
        CGContextAddPath(c,path); CGPathRelease(path);
        CGContextSetRGBFillColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,alpha);
        CGContextFillPath(c);
    }
    void text(NSString* s,double x,double y,double size,double limit,bool bold=false,double align=0,double opacity=1,bool dark=false){
        auto font=CTFontCreateUIFontForLanguage(bold?kCTFontUIFontEmphasizedSystem:kCTFontUIFontSystem,size,nullptr);
        auto color=CGColorCreateGenericRGBCompat(opacity,dark);
        NSDictionary* attrs=@{(__bridge id)kCTFontAttributeName:(__bridge id)font,
                              (__bridge id)kCTForegroundColorAttributeName:(__bridge id)color};
        NSAttributedString* a=[[NSAttributedString alloc] initWithString:s attributes:attrs];
        auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
        double width=CTLineGetTypographicBounds(line,nullptr,nullptr,nullptr);
        double scale=std::min(1.,limit/std::max(1.,width));
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,x-width*scale*align,y+size*.345*scale);
        CGContextScaleCTM(c,scale,-scale);
        CGContextSetTextMatrix(c,CGAffineTransformIdentity);
        CGContextSetTextPosition(c,0,0);
        CTLineDraw(line,c);
        CGContextRestoreGState(c);
        CFRelease(line); CGColorRelease(color); CFRelease(font);
    }
    static CGColorRef CGColorCreateGenericRGBCompat(double opacity,bool dark){
        auto space=CGColorSpaceCreateDeviceRGB();
        CGFloat v=dark?.08:1;
        CGFloat components[]={v,v,v,opacity};
        auto result=CGColorCreate(space,components);
        CGColorSpaceRelease(space);
        return result;
    }
    void shell(double w,double h){
        auto path=CGPathCreateWithRoundedRect(CGRectMake(3,3,w-6,h-6),36,36,nullptr);
        CGContextSaveGState(c);
        CGContextAddPath(c,path); CGContextClip(c);
        CGFloat stops[]={0,.045,.32,.88,1};
        CGFloat colors[]={.47,.47,.47,.54, .235,.235,.235,.48, .105,.105,.105,.45,
                          .066,.066,.066,.45, .19,.19,.19,.51};
        auto space=CGColorSpaceCreateDeviceRGB();
        auto grad=CGGradientCreateWithColorComponents(space,colors,stops,5);
        CGContextDrawLinearGradient(c,grad,CGPointMake(0,2),CGPointMake(0,h-2),0);
        CGGradientRelease(grad); CGColorSpaceRelease(space);
        CGContextRestoreGState(c);
        CGPathRelease(path);
        // The hand pane owns one handle. Drawing the shell grip as well
        // made the neutral bar show through as a second coloured edge.
        if(w!=GestureGlassWidth||h!=GestureGlassHeight)box(w*.5-69,14,138,8,4,.85);
    }
    NSString* shape(hands::Shape value){
        switch(value){
            case hands::Shape::Palm:return tr(@"Open palm",@"张掌",@"張掌");
            case hands::Shape::Point:return tr(@"Point",@"单指",@"單指");
            case hands::Shape::Two:return tr(@"Two fingers",@"双指",@"雙指");
            case hands::Shape::Fist:return tr(@"Fist",@"握拳",@"握拳");
            default:return tr(@"Idle",@"静止",@"靜止");
        }
    }
    NSString* output(const GlassHand& hand){
        if(hand.moving)return tr(@"Moving",@"推拉移动",@"推拉移動");
        if(hand.weapon==3 && hand.casting)return tr(@"Draw back to cast",@"回拉发射",@"回拉發射");
        if(hand.weapon==4)return tr(@"Grip retained",@"失追保握",@"失追保握");
        if(hand.weapon==7)return tr(@"Sheathed",@"已收剑",@"已收劍");
        if(hand.weapon==8)return tr(@"Calling",@"召回中",@"召回中");
        if(hand.weapon==9)return tr(@"Shield held",@"已握盾",@"已握盾");
        if(hand.weapon==10)return tr(@"Pulling target",@"牵引目标",@"牽引目標");
        if(hand.weapon==11)return tr(@"Swing to cut",@"挥动切割",@"揮動切割");
        if(hand.weapon==3 && hand.staff)return hand.upright?tr(@"Push ahead",@"向前轻推",@"向前輕推"):tr(@"Thumb up",@"虎口朝上",@"虎口朝上");
        if(hand.weapon==3)return tr(@"Sword held",@"已握剑",@"已握劍");
        if(hand.weapon==1)return tr(@"Reach for grip",@"靠近握柄",@"靠近握柄");
        if(hand.weapon==2)return tr(@"Close hand",@"合指握住",@"合指握住");
        if(hand.weapon==5)return tr(@"Falling",@"下落中",@"落下中");
        if(hand.weapon==6)return tr(@"On ground",@"地面可捡",@"地面可撿");
        switch(hand.action){
            case hands::Action::MenuDown:return tr(@"Open menu",@"打开菜单",@"開啟選單");
            case hands::Action::ToolsUp:return tr(@"Open tools",@"打开工具",@"開啟工具");
            case hands::Action::Close:return tr(@"Close",@"关闭",@"關閉");
            case hands::Action::Press:return tr(@"Press",@"按下",@"按下");
            case hands::Action::Release:return tr(@"Release",@"松开",@"鬆開");
            case hands::Action::Cancel:return tr(@"Cancel",@"取消",@"取消");
            default:break;
        }
        if(hand.casting)return tr(@"Casting",@"施法中",@"施法中");
        if(hand.moving)return tr(@"Moving",@"移动中",@"移動中");
        if(hand.occupied)return tr(@"Occupied",@"占用中",@"佔用中");
        if(hand.pinched)return tr(@"Pinching",@"捏合中",@"捏合中");
        return @"—";
    }
    void hand(const GlassHand& handData,bool left,bool dominant){
        double x=left?36:480;
        bool tracked=handData.tracked;
        bool valid=tracked&&handData.reading.valid;
        text(left?tr(@"Left hand",@"左手",@"左手"):tr(@"Right hand",@"右手",@"右手"),x,64,30,140,true);
        if(dominant){
            box(x+155,47,102,35,17,.14);
            text(tr(@"Dominant",@"惯用手",@"慣用手"),x+206,64,18,88,true,.5);
        }
        box(x+273,59,11,11,6,1,tracked?0x9ef5db:0xbdbdbd);
        text(tracked?tr(@"Tracked",@"跟踪中",@"追蹤中"):tr(@"Lost",@"未跟踪",@"未追蹤"),x+380,64,21,90,false,1,.92);
        box(x,99,380,1,0,.31);
        text(tr(@"Prediction",@"模型预测",@"模型預測"),x,135,23,120,false,0,.8);
        // Reading::shape already applies the classifier threshold. Show the raw winner here.
        const auto& scores=handData.reading.probabilities;
        auto winner=std::max_element(scores.begin(),scores.end());
        text(valid?shape(static_cast<hands::Shape>(winner-scores.begin())):@"—",x+380,135,29,229,true,1);
        double p=valid?*winner:0;
        p=std::isfinite(p)?std::clamp(p,0.,1.):0;
        box(x,177,286,7,3.5,.18);
        box(x,177,286*p,7,3.5,.94);
        text(valid?[NSString stringWithFormat:@"%.0f%%",100*p]:@"—",x+380,180,24,85,true,1);
        text(tr(@"Stable",@"稳定识别",@"穩定辨識"),x,234,23,118,false,0,.8);
        text(valid?shape(handData.stable):@"—",x+380,234,29,233,true,1);
        box(x-9,271,398,59,19,.105);
        text(tr(@"Output",@"触发结果",@"觸發結果"),x+10,300,23,118,false,0,.86);
        text(output(handData),x+370,300,29,225,true,1);
    }
    void gestures(const GlassStatus& s){
        shell(GestureGlassWidth,GestureGlassHeight);
        const double scale=s.dragging?1.14:s.hovered?1.09:1.;
        const double handle=186.*scale,thickness=13.*scale;
        box(448.-handle*.5,22.5-thickness*.5,handle,thickness,thickness*.5,.91,0xf6f6f6);
        box(447,74,2,236,1,.19);
        hand(s.left,true,s.leftDominant);
        hand(s.right,false,!s.leftDominant);
        if(s.stage>0){
            double fill=std::clamp(s.charge*.01,0.,1.);
            text(s.stage>=3?tr(@"Ready",@"满蓄待发",@"滿蓄待發"):tr(@"Charge",@"蓄力",@"蓄力"),34,370,22,134,true);
            box(179,364,547,12,6,.20);
            box(179,364,547*fill,12,6,.95,s.stage==3?0xffce66:0x89eaff);
            text([NSString stringWithFormat:@"%d%%",s.charge],856,370,23,112,true,1);
        }else{
            NSString* msg=s.voice==2?tr(@"Chinese voice unavailable · Gestures active",@"中文语音不可用 · 可用手势",@"中文語音無法使用 · 可用手勢"):
                (s.voice==1?tr(@"Listening · Name a spell, then say 发射",@"正在听 · 念法术名，再说「发射」",@"正在聽 · 念法術名，再說「發射」"):
                 tr(@"Push or pull to walk · Drag sideways to turn",@"副手虚握，推拉移动 · 横拉转向",@"副手虛握，推拉移動 · 橫拉轉向"));
            text(msg,448,370,22,811,false,.5,.92);
        }
    }
    void path(std::initializer_list<CGPoint> pts,bool close=true){
        CGContextBeginPath(c);
        CGContextAddLines(c,pts.begin(),pts.size());
        if(close)CGContextClosePath(c);
    }
    void badge(int bit,double x,double y){
        constexpr int hues[]={0x98f7cb,0xe2bcff,0xffe18b,0xb8c8ec,0xff9964,0x82cfff,0xa8f6ff,0xff8088};
        int color=hues[bit];
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,x,y);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineCap(c,kCGLineCapRound);
        CGContextSetRGBStrokeColor(c,(color>>16)/255.,((color>>8)&255)/255.,(color&255)/255.,1);
        CGContextSetRGBFillColor(c,.065,.095,.125,.92);
        CGContextSetLineWidth(c,2);
        path({{-24,-14},{-14,-24},{14,-24},{24,-14},{24,14},{14,24},{-14,24},{-24,14}});
        CGContextDrawPath(c,kCGPathFillStroke);
        CGContextSetLineWidth(c,3.2);
        auto line=[&](std::initializer_list<CGPoint> pts){path(pts,false);CGContextStrokePath(c);};
        switch(bit){
            case 0:
                line({{0,-15},{13,-10},{11,6},{0,15},{-11,6},{-13,-10},{0,-15}});
                line({{0,-9},{0,8}});break;
            case 1:
                CGContextStrokeEllipseInRect(c,CGRectMake(-14,-14,28,28));
                line({{-4,-6},{-4,6}});line({{4,-6},{4,6}});break;
            case 2:
                line({{5,-16},{-11,2},{-2,2},{-6,16},{11,-3},{2,-3},{5,-16}});break;
            case 3:
                line({{-11,-14},{11,-14},{10,-8},{-10,8},{-11,14},{11,14},{10,8},{-10,-8},{-11,-14}});
                line({{-4,10},{4,10}});break;
            case 4:
                line({{-4,14},{-11,9},{-13,1},{-9,-7},{-6,-2},{0,-16},{10,-5},{13,4},{10,11},{4,14},{3,7},{0,3},{-4,14}});break;
            case 5:
                CGContextMoveToPoint(c,0,-16);
                CGContextAddCurveToPoint(c,38,25,-38,25,0,-16);
                CGContextStrokePath(c);
                line({{-7,4},{-5,8},{-2,9}});break;
            case 6:
                for(int i=0;i<6;++i){
                    line({{0,0},{0,-15}});line({{-4,-11},{0,-7},{4,-11}});
                    CGContextRotateCTM(c,pi/3);
                }break;
            default:
                line({{-14,-13},{-4,-7},{0,-16},{5,-5},{15,-9},{8,2},{15,10},{4,8},{0,16},{-5,6},{-15,10},{-9,0},{-14,-13}});
                break;
        }
        CGContextRestoreGState(c);
    }
    void playerLife(const GlassStatus& s,NSString* name){
        if(s.maxHP<=0)return;
        const int hp=std::clamp(s.hp,0,s.maxHP);
        const double fraction=double(hp)/s.maxHP;
        auto polygon=[&](std::initializer_list<CGPoint> points,int rgb,double alpha){
            path(points);
            CGContextSetRGBFillColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,alpha);
            CGContextFillPath(c);
        };
        // A narrow folded rim, with the upper and lower tabs supporting text.
        polygon({{8,81},{24,49},{218,49},{235,79},{757,79},{739,113},{722,113},
                 {709,144},{475,144},{456,114},{26,114}},0x101c25,.78);
        polygon({{11,82},{756,82},{740,111},{26,111}},0xc8e4e9,.87);
        polygon({{15,84},{752,84},{738,109},{28,109}},0x101f27,.98);
        CGContextSaveGState(c);
        path({{22,88},{745,88},{735,105},{31,105}});CGContextClip(c);
        box(22,88,723*fraction,17,0,.98,fraction<=.20?0xff544b:0x88eaa5);
        box(22,88,723*fraction,3,0,.51);
        CGContextRestoreGState(c);
        text(name,37,65,21,168,true);
        polygon({{27,46},{107,46},{102,49},{25,49}},0xe8c588,.91);
        polygon({{717,124},{723,116},{736,116},{729,124}},0xe8c588,.92);
        NSString* hpText=[NSString stringWithFormat:@"%d / %d",hp,s.maxHP];
        text(hpText,601,128,22,122,true,1);
        box(620,116,1.5,23,0,.43);
        text([NSString stringWithFormat:@"Lv. %d",s.characterLevel],695,128,20,64,true,1);
        for(int bit=0;bit<8;bit++)if(s.effects&(1u<<bit)){
            CGContextSaveGState(c);
            CGContextTranslateCTM(c,255+bit*39,58);
            CGContextScaleCTM(c,.60,.60);badge(bit,0,0);
            CGContextRestoreGState(c);
        }
    }
    void health(const GlassStatus& s){
        NSString* nickname=s.enemy?tr(@"Wild boar",@"山野猪",@"山野豬"):
            [[NSUserDefaults standardUserDefaults] stringForKey:@"SAOCharacterName"];
        if(!nickname.length)nickname=@"木鸟";
        if(!s.enemy){playerLife(s,nickname);return;}
        for(int dx=-2;dx<=2;dx+=2)for(int dy=-2;dy<=2;dy+=2)
            if(dx||dy)text(nickname,384+dx,130+dy,23,244,true,.5,1,true);
        text(nickname,384,130,23,244,true,.5);
        if(s.targeted){
            path({{376,88},{392,88},{384,101}});
            CGContextSetRGBFillColor(c,1.,.31,.17,1);CGContextFillPath(c);
        }
        for(int bit=0;bit<8;++bit)if(s.effects&(1u<<bit)){
            badge(bit,44+59*(bit%4),119-59*(bit/4));
        }
        if(s.maxHP<=0)return;
        int hp=std::clamp(s.hp,0,s.maxHP);
        double fraction=double(hp)/s.maxHP;
        path({{6,161},{762,161},{748,187},{6,187},{15,174}});
        CGContextSetRGBFillColor(c,.105,.145,.18,.96);
        CGContextSetRGBStrokeColor(c,.63,.69,.73,.95);
        CGContextSetLineWidth(c,1.5);
        CGContextDrawPath(c,kCGPathFillStroke);
        CGContextSaveGState(c);
        path({{16,166},{753,166},{744,182},{16,182},{22,174}});
        CGContextClip(c);
        box(16,166,737*fraction,16,0,1,fraction<=.2?0xf86e57:fraction<.5?0xffcd51:0xa1ed9e);
        box(16,166,737*fraction,3,0,.56);
        CGContextRestoreGState(c);
        if(hp<s.maxHP){
            NSString* value=[NSString stringWithFormat:@"%d / %d",hp,s.maxHP];
            for(int dx=-2;dx<=2;dx+=2)for(int dy=-2;dy<=2;dy+=2)
                if(dx||dy)text(value,751+dx,134+dy,31,342,true,1,1,true);
            text(value,751,134,31,342,true,1);
        }
    }
};
inline void render(const GlassStatus& data,std::vector<uint8_t>& bytes,bool gestures,int lang){
    @autoreleasepool {
        int w=gestures?GestureGlassWidth:HealthGlassWidth,h=gestures?GestureGlassHeight:HealthGlassHeight;
        bytes.assign(w*h*4,0);
        auto space=CGColorSpaceCreateDeviceRGB();
        auto c=CGBitmapContextCreate(bytes.data(),w,h,8,w*4,space,
            uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst));
        CGColorSpaceRelease(space);
        if(!c)return;
        CGContextTranslateCTM(c,0,h); CGContextScaleCTM(c,1,-1);
        if(!gestures)CGContextScaleCTM(c,2,2);
        Ink ink{c,lang};
        if(gestures)ink.gestures(data);else ink.health(data);
        CGContextRelease(c);
        for(size_t i=0;i<bytes.size();i+=4){
            int a=bytes[i+3];
            if(a&&a<255)for(int j=0;j<3;++j)bytes[i+j]=uint8_t(std::min(255,(bytes[i+j]*255+a/2)/a));
        }
    }
}
}
namespace ain::display {
inline void drawGestureGlass(const GlassStatus& data,std::vector<uint8_t>& bytes){
    glass::render(data,bytes,true,glass::language());
}
inline void drawHealthGlass(const GlassStatus& data,std::vector<uint8_t>& bytes){
    glass::render(data,bytes,false,glass::language());
}
}
