#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#include "SatchelSnapshot.h"
#include "Interface.h"
#include <algorithm>
#include <initializer_list>
namespace ain::display {
// The same shaped line, baseline and transform produce a feathered glyph
// footprint. No rectangular text bounds or button-sized blur mask.
inline void typeMask(CGContextRef canvas,CGContextRef mask,CTLineRef line,double x,double y){
    if(!mask)return;
    CGContextSaveGState(mask);
    CGContextConcatCTM(mask,CGContextGetCTM(canvas));
    CGContextSetTextMatrix(mask,CGAffineTransformMakeScale(1,-1));
    CGContextSetTextPosition(mask,x,y);
    CGContextSetGrayFillColor(mask,1.,1.);CGContextSetGrayStrokeColor(mask,1.,1.);
    CGContextSetTextDrawingMode(mask,kCGTextFillStroke);
    // A stroked silhouette costs one text pass. Feather it when sampling on
    // Metal instead of allocating a blurred Core Graphics shadow per line.
    CGContextSetLineWidth(mask,4.5);CGContextSetLineJoin(mask,kCGLineJoinRound);
    CTLineDraw(line,mask);
    CGContextRestoreGState(mask);
}
namespace satchel {
struct Brush {
    CGContextRef c,mask=nullptr;
    void color(unsigned v,double a=1){
        CGContextSetRGBFillColor(c,(v>>16)/255.,((v>>8)&255)/255.,(v&255)/255.,a);
    }
    void tile(double x,double y,double w,double h,double r,unsigned v,double a,double edge){
        auto p=CGPathCreateWithRoundedRect(CGRectMake(x,y,w,h),r,r,nullptr);
        color(v,a);CGContextAddPath(c,p);CGContextFillPath(c);
        (void)edge;
        CGPathRelease(p);
    }
    void path(std::initializer_list<CGPoint> pts){
        CGContextBeginPath(c);CGContextAddLines(c,pts.begin(),pts.size());
    }
    void shape(std::initializer_list<CGPoint> pts,unsigned v,double a=1){
        path(pts);color(v,a);CGContextFillPath(c);
    }
    void stroke(double w,unsigned v,double a=1){
        CGContextSetLineWidth(c,w);
        CGContextSetRGBStrokeColor(c,(v>>16)/255.,((v>>8)&255)/255.,(v&255)/255.,a);
        CGContextStrokePath(c);
    }
    void wash(double top,double bottom,unsigned a,unsigned b,double alpha=1){
        CGContextSaveGState(c);CGContextClip(c);
        CGFloat stops[8];int j=0;
        for(auto v:{a,b}){for(int k:{16,8,0})stops[j++]=((v>>k)&255)/255.;stops[j++]=alpha;}
        auto s=CGColorSpaceCreateDeviceRGB();
        auto g=CGGradientCreateWithColorComponents(s,stops,nullptr,2);
        CGContextDrawLinearGradient(c,g,{0,top},{0,bottom},kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);
        CGGradientRelease(g);CGColorSpaceRelease(s);CGContextRestoreGState(c);
    }
    void label(NSString* text,double x,double y,double size,bool tc){
        auto f=CTFontCreateWithName(tc?CFSTR("PingFangTC-Semibold"):CFSTR("PingFangSC-Semibold"),size,nullptr);
        NSDictionary* attrs=@{(__bridge NSString*)kCTFontAttributeName:(__bridge id)f,
                              (__bridge NSString*)kCTForegroundColorFromContextAttributeName:@YES};
        auto s=[[NSAttributedString alloc] initWithString:text attributes:attrs];
        auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)s);
        CGFloat up=0,down=0;double w=CTLineGetTypographicBounds(line,&up,&down,nullptr);
        CGContextSaveGState(c);CGContextSetTextMatrix(c,CGAffineTransformMakeScale(1,-1));
        auto gray=CGColorSpaceCreateDeviceGray();const CGFloat components[]={0,.94};auto shadow=CGColorCreate(gray,components);CGColorSpaceRelease(gray);
        CGContextSetShadowWithColor(c,{0,1},3,shadow);CGColorRelease(shadow);
        color(0xffffff);CGContextSetTextPosition(c,x-w/2,y+.48*(up-down));CTLineDraw(line,c);
        typeMask(c,mask,line,x-w/2,y+.48*(up-down));
        CGContextRestoreGState(c);CFRelease(line);CFRelease(f);
    }
};
}
inline void satchelInk(CGContextRef c,const ain::play::Interface& ui,double opacity,
                       const ain::play::Apple& apple,CGContextRef mask=nullptr,int slot=-1){
    if(!c||opacity<=0)return;
    static NSString* const lang=[NSBundle preferredLocalizationsFromArray:@[@"en",@"zh-Hans",@"zh-Hant"]
        forPreferences:[NSLocale preferredLanguages]].firstObject;
    bool tc=[lang isEqualToString:@"zh-Hant"],en=![lang hasPrefix:@"zh"];
    NSString* names[]={en?@"Apple":tc?@"蘋果":@"苹果",en?@"Windstone":tc?@"風紋石":@"风纹石",en?@"Col":@"珂爾"};
    if(!en&&!tc)names[2]=@"珂尔";
    const auto& counts=ui.pocketCounts;
    satchel::Brush b{c,mask};
    auto matrix=CGContextGetTextMatrix(c);
    CGContextSaveGState(c);CGContextSetLineJoin(c,kCGLineJoinRound);CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetAlpha(c,std::clamp(opacity,0.,1.));
    const bool fading=opacity<.9999;
    if(fading)CGContextBeginTransparencyLayerWithRect(c,CGRectMake(646,300,536,285),nullptr);
    if(slot<0)b.label(en?@"Satchel":@"背包",914,333,24,tc);
    if(slot<0)for(int side:{-1,1}){
        double x=914+side*75;
        b.path({{x,333},{x+side*149,333}});b.stroke(1,0xffffff,.5);
        b.shape({{x-4,333},{x,329},{x+4,333},{x,337}},0xffffff,.92);
    }
    for(int i=0;i<3;i++){
        if(slot>=0 && slot!=i)continue;
        double x=752+162*i;bool empty=counts[i]<=0;
        const double focus=!empty && ui.pocketHover==i?ui.pocketFocus:0.;
        b.tile(x-74,365,148,158,27,0x0e2332,.22,.0);
        b.tile(x-74,365,148,158,27,0xe5faff,.08,.0);
        if(focus>0.)b.tile(x-74,365,148,158,27,0xffd581,.17*focus,.0);
        // A thumbnail and its mesh never share a visible frame. Their poses
        // meet at the same projected size. The recess remains in the slot.
        const bool carried=ui.pocketCarried==i;
        const bool lifted=ui.pocketObject==i || carried;
        if(lifted || focus>0.){
            b.color(0x10202e,.16*(lifted?1.:focus));
            CGContextFillEllipseInRect(c,CGRectMake(x-30,468,60,9));
        }
        if(!empty && !lifted)if(auto image=snapshot::copyImage(i,&apple)){
            CGContextSaveGState(c);CGContextTranslateCTM(c,x,441);CGContextScaleCTM(c,1,-1);
            CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
            auto space=CGColorSpaceCreateDeviceGray();
            const CGFloat rgba[]={0,.42};
            auto shadow=CGColorCreate(space,rgba);CGColorSpaceRelease(space);
            CGContextSetShadowWithColor(c,{0,3},5,shadow);CGColorRelease(shadow);
            CGContextDrawImage(c,CGRectMake(-53,-49,106,106),image);CGImageRelease(image);
            CGContextRestoreGState(c);
        }
        // Two short jaws close only on a real reservation. A green pair
        // marks an accepted return target. Neither cue obscures the item.
        if(ui.pocketMark==i && ui.pocketGrip>0.){
            const double f=ui.pocketGrip;
            for(int side:{-1,1}){
                const double q=x+side*(67.-12.*f);
                auto brackets=[&](){b.path({{q-side*5.,421},{q,426},{q,447},{q-side*5.,452}});};
                brackets();b.stroke(5.,0x111b27,.74*f);
                brackets();b.stroke(2.8,ui.canStow?0xa1ffdb:0xffdf90,f);
            }
        }
        NSString* n=empty?(carried?(en?@"Held":@"手持"):(en?@"Empty":@"空")):[NSString stringWithFormat:@"%d",counts[i]];
        double w=std::max(31.,n.length*(en?8.8:empty?15.:8.8)+14.);
        b.tile(x-64,374,w,23,11,0x141418,.58,.38);
        b.label(n,x-64+w/2,385,14,tc);b.label(names[i],x,500,18,tc);
    }
    NSString* hint=en?@"Pinch and pull toward you":tc?@"捏住物品，向自己拉近":@"捏住物品，向自己拉近";
    if(ui.pocketPull>=0)hint=en?@"Keep pulling":tc?@"繼續拉近":@"继续拉近";
    else if(ui.canStow)hint=en?@"Release to put it back":tc?@"鬆手即可放回":@"松手即可放回";
    else if(ui.pocketCarried>=0)hint=en?@"Release over the slot to put it back":tc?@"移到原位，鬆手放回":@"移到原位，松手放回";
    if(slot<0 || slot==3)b.label(hint,914,553,16,tc);
    if(fading)CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);CGContextSetTextMatrix(c,matrix);
}
}
