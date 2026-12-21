#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#include "SatchelSnapshot.h"
#include <algorithm>
#include <initializer_list>
namespace ain::display {
namespace satchel {
struct Brush {
    CGContextRef c;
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
        CGContextRestoreGState(c);CFRelease(line);CFRelease(f);
    }
};
}
inline void satchelInk(CGContextRef c,int apples,int stones,int col,int hover=-1,int pressed=-1,
                       int pulling=-1,double pull=0,double opacity=1,const ain::play::Apple* apple=nullptr){
    if(!c||opacity<=0)return;
    static NSString* const lang=[NSBundle preferredLocalizationsFromArray:@[@"en",@"zh-Hans",@"zh-Hant"]
        forPreferences:[NSLocale preferredLanguages]].firstObject;
    bool tc=[lang isEqualToString:@"zh-Hant"],en=![lang hasPrefix:@"zh"];
    NSString* names[]={en?@"Apple":tc?@"蘋果":@"苹果",en?@"Windstone":tc?@"風紋石":@"风纹石",en?@"Col":@"珂爾"};
    if(!en&&!tc)names[2]=@"珂尔";
    int counts[]={apples,stones,col};
    satchel::Brush b{c};
    auto matrix=CGContextGetTextMatrix(c);
    CGContextSaveGState(c);CGContextSetLineJoin(c,kCGLineJoinRound);CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetAlpha(c,std::clamp(opacity,0.,1.));CGContextBeginTransparencyLayer(c,nullptr);
    b.tile(646,300,536,285,34,0x1a1a1c,.23,.72);
    auto rim=CGPathCreateWithRoundedRect(CGRectMake(648,302,532,281),32,32,nullptr);
    CGContextAddPath(c,rim);CGPathRelease(rim);b.wash(300,405,0xffffff,0x888888,.16);
    b.label(en?@"Satchel":@"背包",914,333,24,tc);
    for(int side:{-1,1}){
        double x=914+side*75;
        b.path({{x,333},{x+side*149,333}});b.stroke(1,0xffffff,.5);
        b.shape({{x-4,333},{x,329},{x+4,333},{x,337}},0xffffff,.92);
    }
    for(int i=0;i<3;i++){
        double x=752+162*i;bool empty=counts[i]<=0,hot=!empty&&(hover==i||pressed==i);
        b.tile(x-75,365,150,158,21,0xffffff,hot?.23:.086,hot?.98:.4);
        CGContextSaveGState(c);CGContextTranslateCTM(c,x,441);
        double scale=pressed==i?.94:hot?1.075:1;
        CGContextScaleCTM(c,scale,scale);
        CGContextSetAlpha(c,empty?.23:pulling==i?1-std::clamp(pull,0.,1.):1);
        CGContextBeginTransparencyLayer(c,nullptr);
        if(auto image=snapshot::copyImage(i,apple)){
            CGContextScaleCTM(c,1,-1);
            CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
            auto space=CGColorSpaceCreateDeviceGray();
            const CGFloat rgba[]={0,.42};
            auto shadow=CGColorCreate(space,rgba);CGColorSpaceRelease(space);
            CGContextSetShadowWithColor(c,{0,3},5,shadow);CGColorRelease(shadow);
            CGContextDrawImage(c,CGRectMake(-53,-49,106,106),image);CGImageRelease(image);
        }
        CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
        NSString* n=empty?(en?@"Empty":@"空"):[NSString stringWithFormat:@"%d",counts[i]];
        double w=std::max(31.,n.length*8.8+14.);
        b.tile(x+64-w,374,w,23,11,0x141418,.42,.38);
        b.label(n,x+64-w/2,385,14,tc);b.label(names[i],x,500,18,tc);
    }
    NSString* hint=en?@"Pinch and pull toward you":tc?@"捏住物品，向自己拉近":@"捏住物品，向自己拉近";
    if(pulling>=0)hint=en?@"Keep pulling":tc?@"繼續拉近":@"继续拉近";
    b.label(hint,914,553,16,tc);
    CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);CGContextSetTextMatrix(c,matrix);
}
}
