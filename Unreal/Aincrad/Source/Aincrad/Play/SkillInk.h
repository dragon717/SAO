#pragma once
#include "Play.h"
#import <CoreGraphics/CoreGraphics.h>
#include <initializer_list>

namespace ain::display {
// Hand-drawn on a 44-unit square. The silver edge catches light even on
// dark red or violet skills. All poses live within the same 48-unit cell.
struct SkillInk {
    CGContextRef c;
    uint32_t rgb;
    void dye(double ice=0.){
        auto tone=[&](int k){return .94*(ice+(1.-ice)*(((rgb>>k)&255)/255.));};
        CGContextSetRGBFillColor(c,tone(16),tone(8),tone(0),1.);
        CGContextSetRGBStrokeColor(c,tone(16),tone(8),tone(0),1.);
    }
    void start(double x,double y){CGContextBeginPath(c);CGContextMoveToPoint(c,x,y);}
    void to(double x,double y){CGContextAddLineToPoint(c,x,y);}
    void curve(double ax,double ay,double bx,double by,double x,double y){CGContextAddCurveToPoint(c,ax,ay,bx,by,x,y);}
    void fill(){CGContextFillPath(c);}
    void trace(double w=2.35){CGContextSetLineWidth(c,w);CGContextStrokePath(c);}
    void poly(std::initializer_list<CGPoint> pts,double w=0.){
        CGContextBeginPath(c);CGContextAddLines(c,pts.begin(),pts.size());
        if(w>0.)trace(w);else fill();
    }
    void dot(double x,double y,double r){CGContextFillEllipseInRect(c,CGRectMake(x-r,y-r,r*2,r*2));}
    void star(double x,double y,double r){
        poly({{x,y-r},{x+r*.25,y-r*.23},{x+r*.82,y},{x+r*.24,y+r*.24},
              {x,y+r},{x-r*.24,y+r*.24},{x-r*.82,y},{x-r*.24,y-r*.23}});
    }
    void blade(){
        poly({{-10,6},{9,-13},{18,-17},{14,-8},{-5,11}});
        dye(.91);poly({{-8,8},{18,-17},{14,-8},{-5,11}});
        poly({{-15,2},{-8,9},{-2,15}},2.85);
        poly({{-10,10},{-17,17}},3.75);
    }
    void draw(int id,double t){
        dye(.18);
        switch(id){
        case 20: // A falling coal, with the longer flame turned back into the wind.
            start(-9,16);curve(-20,9,-17,-4,-5,-13);curve(-8,-6,-6,-3,-4,-2);
            curve(3,-6,6,-15,7,-21);curve(18,-10,9,-5,12,-1);
            to(17,-6);curve(19,5,13,17,5,18);curve(9,9,1,4,1,1);curve(-2,8,-10,9,-9,16);fill();
            dye(.65);start(-12,9);curve(-15,2,-12,-2,-10,-5);curve(-10,1,-7,2,-12,9);fill();
            dye(.95);start(-5,15);curve(-6,11,-1,10,1,6-4*t);curve(2,11,6,12,3,17);
            curve(1,20,-4,19,-5,15);fill();
            break;
        case 21:
            for(int j=0;j<6;++j){
                poly({{0,-20},{0,-7},{5.6,-3.2}},2.5);
                poly({{-4.3,-15},{0,-11.5},{4.3,-15}},2.25);
                CGContextRotateCTM(c,ain::pi/3.);
            }
            dye(1.);dot(0,0,2.8);break;
        case 22:
            start(-16,-7);to(1,-7);curve(11,-8,8,-21,-1,-15);trace(3.);
            start(-21,0);to(11+3*t,0);curve(22+2*t,0,20+2*t,-12,14+3*t,-10);trace(3.5);
            dye(.81);start(-11,7);to(5,7);curve(14,7,12,20,4,15);trace(2.9);
            break;
        case 23:
            for(int j=0;j<5;++j){
                start(0,-6);curve(-4,-7,-9,-15,-2,-18-2*t);to(0,-16-2*t);to(2,-18-2*t);
                curve(9,-15,4,-7,0,-6);fill();
                dye(.69);poly({{0,-6},{0,-16-2*t},{3.4,-12.-t}});
                dye(.18);CGContextRotateCTM(c,.4*ain::pi);
            }
            dye(.88);dot(0,0,3.7);
            for(int a:{-1,1}){
                start(a*2,18);curve(a*4,11,a*11,10,a*17,11);curve(a*12,17,a*8,19,a*2,18);fill();
            }
            break;
        case 24:
            poly({{-19,-15},{-4,-9},{-2,-19},{4,-9},{16,-16},{10,-4},{21,-3},{10,3},{16,16},{3,10},
                {0,21},{-5,9},{-17,15},{-10,4},{-21,-1},{-8,-4},{-19,-15}},2.3);
            dye(.88);poly({{-7,-11},{3,-4},{6,2},{1,7},{-5,3},{-3,-2}});
            break;
        case 25:
            CGContextSetRGBFillColor(c,.057,.034,.124,1.);dot(0,0,7.2);
            for(int j=0;j<3;j++){
                dye(.22);start(-19,1);curve(-17,-14,-1,-16,5,-7);
                curve(-4,-12,-13,-9,-19,1);fill();
                dye(.76);star(-13+5*t,6-3*t,3.4-.9*t);
                CGContextRotateCTM(c,2.*ain::pi/3.);
            }
            dye(.83);CGContextAddArc(c,0,0,6.35,-1.68,2.71,0);trace(1.8);break;
        case 26:
            start(-20,-12);curve(-9,-20,21,-20,18,-12);curve(16,-7,-8,-7,-11,-11);trace(3.1);
            start(-18,-6);curve(-10,2,14,-2,17,-5);trace(3.1);
            dye(.66);start(12,2);curve(7,7,-2,8,-9,5);trace(3.2);
            start(6,10);curve(3,11,-5,12,-4,19);trace(3.1);break;
        case 27:{
            CGContextAddArc(c,0,0,16.,-2.26,3.24,0);trace(2.9);
            poly({{-18,-5},{-14,-18},{-6,-6}});
            dye(.97);dot(0,0,2.8);
            double a=.94+.74*t;
            poly({{0,-10},{0,0},{11*std::sin(a),11*std::cos(a)}},2.7);break;
        }
        case 28:
            poly({{3,-19},{-14,4},{-3,4},{-9,21},{16,-5},{4,-5},{12,-19}});
            dye(.94);poly({{3,-19},{-14,4},{-3,4},{-9,21},{2,-1},{-6,-1}});
            poly({{-18,-2},{-12,-11}},2.55);poly({{10,12},{17,4}},2.55);break;
        case 29:
            start(0,-20);curve(-3,-13,-13,-4,-12,2);curve(-11,17,11,17,12,2);
            curve(13,-4,3,-13,0,-20);trace(2.65);
            dye(.87);start(-7,2-4*t);curve(-2,5-4*t,3,-2-4*t,7,1-4*t);curve(7,10,-6,10,-7,2-4*t);fill();
            start(-18,10);curve(-19,20,18,20,18,10);trace(2.35);break;
        case 40:
            start(-19,-2);curve(-17,-14,-6,-19,4,-18);curve(-10,-14,-12,-11,-19,-2);fill();
            blade();break;
        case 41:
            start(-18,-4);curve(-26,6,-9,10,7,7);curve(20,5,24,-3,14,-4);trace(2.4);
            dye(1.);dot(14-9*t,5+2*t,2.75);dye(.25);
            CGContextScaleCTM(c,.87,.94);CGContextRotateCTM(c,-.4);blade();break;
        case 42:
            poly({{-20,15},{-5,-1},{7,-6},{1,5}});
            dye(.88);poly({{-20,15},{7,-6},{1,5}});star(10,-10,11-2.6*t);
            poly({{-18,5},{-9,-3}},1.9);poly({{-7,13},{1,8}},2.15);break;
        case 43:
            for(int a:{-1,1}){
                poly({{a*13.,-13},{a*6.5,2},{a*9.,8},{a*13.,0}});
                poly({{a*5.,17},{a*17.,11}},2.26);
            }
            dye(.9);poly({{-3,-20+5*t},{3,-20+5*t},{3,1+5*t},{0,9+5*t},{-3,1+5*t}});
            dot(0,17,2.25);break;
        case 44:
            start(-16,-3);curve(-14,-25,14,-25,16,-3);curve(8,-16,-8,-16,-16,-3);fill();
            for(int a:{-1,1}){
                poly({{a*4.,2},{a*13.,6},{a*10.,9},{a*(15.+4*t),13+3*t}},2.55);
            }
            dye(.88);poly({{-3,-8},{3,-8},{3,2},{0,13},{-3,2}});break;
        case 45:
            start(-20,10);curve(-10,-9,4,-17,20,-16);curve(7,-14,-4,-4,-8,2);
            to(2,1);curve(-5,5,-13,7,-20,10);fill();
            dye(.75);start(-9,18);curve(7,10,12,-6,20,-10);curve(14,1,11,13,-9,18);fill();break;
        case 46:
            start(-7,-19);curve(-21,-16,-23,3,-9,6);curve(-16,-2,-11,-12,-7,-19);fill();
            dye(.8);star(2,-11,5);
            start(-18,13);curve(-4,9,4,-11-3*t,17,1-4*t);
            curve(5,-2-2*t,12,9,19,11);curve(4,12,7,3,4,3);curve(0,5,-4,15,-18,13);fill();
            start(-8,18);curve(1,17,2,11,12,16);trace(2.25);break;
        case 47:
            poly({{-20,1},{-13,2},{-6,14},{-13,12}});
            poly({{-13,-14},{-5,-7},{-2,10},{-9,0}});
            poly({{-3,16},{2,-11},{9,-21},{10,-9},{1,16}});
            poly({{6,12},{11,0},{20,-6},{15,5}});
            poly({{8,15},{15,9},{21,9},{16,14}});
            dye(.96);poly({{-3,16},{2,-11},{9,-21}});
            star(-1,-15,4.8);
            break;
        case 48:
            // A single draw across the lightning cleave. Leave air at
            // the junction so the two silhouettes still read at 30 px.
            poly({{-18,-18},{-9,-14},{-3,-8},{-8,-3},{-14,-9}});
            poly({{7,1},{12,6},{7,11},{3,7}});
            poly({{4,14},{15,3}},2.9);poly({{10,9},{17,16}},4.2);
            dye(.98);poly({{8,-19},{-7,2},{-3,2},{-16,19},{7,-3},{1,-3},{17,-19}});break;
        }
    }
    static void mark(CGContextRef c,int id,double x,double y,double size,double t){
        auto& a=id>=40?ain::play::art(id-40):ain::play::spell(id-20);
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,x,y);CGContextScaleCTM(c,size/20.,size/20.);
        CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
        auto space=CGColorSpaceCreateDeviceGray();const CGFloat shadow[]={0,.72};
        auto color=CGColorCreate(space,shadow);CGColorSpaceRelease(space);
        CGContextSetShadowWithColor(c,{0,1},2.35,color);CGColorRelease(color);
        CGContextBeginTransparencyLayerWithRect(c,CGRectMake(-25,-25,50,50),nullptr);
        SkillInk{c,a.rgb}.draw(id,t);
        CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
    }
};
} // namespace ain::display
