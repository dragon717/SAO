#pragma once
#include "Draw.h"
#include "CurvedGlass.h"
namespace ain::play {
// Openwork frame. The lid is articulated along the same cylindrical hinge
// as the menu, so its trim stays concentric with the tray while opening.
inline void satchelCase(Model& g,Pose plane,double progress){
    const double angle=smooth(progress)*1.99;
    const double silver=shade(dye::Silver,.84),glass=shade(dye::Glass,.83);
    const double pearl=shade(dye::Cloud,.86),gold=shade(dye::Gold,.78);
    auto pos=[&](double x,double y,double front,bool lid=false){
        double offset=(y-300.)/1428.;
        double z=150./1428.-offset*(lid?std::cos(angle):1.);
        double depth=front+(lid?offset*std::sin(angle):0.);
        auto q=arc::point((x-800.)/1428.,z,.70);
        q.y-=depth;
        return plane.at(q);
    };
    auto rail=[&](double x1,double y1,double x2,double y2,double depth,
                  double width,double tone,bool lid=false){
        int n=std::max(1,int(std::ceil(std::abs(x2-x1)/40.)));
        V a=pos(x1,y1,depth,lid);
        for(int i=1;i<=n;i++){
            double f=i/double(n);
            V b=pos(x1+(x2-x1)*f,y1+(y2-y1)*f,depth,lid);
            g.line(a,b,width,width,tone,5);a=b;
        }
    };
    auto frame=[&](double inset,double depth,double radius,double tone,bool lid){
        double l=649+inset,r=1179-inset,t=300+inset,b=584-inset;
        for(double x:{l,r})rail(x,t+13,x,b-13,depth,radius,tone,lid);
        for(double y:{t,b})rail(l+13,y,r-13,y,depth,radius,tone,lid);
        for(int i:{-1,1})for(int j:{-1,1}){
            double x=i<0?l:r,y=j<0?t:b;
            rail(x,y-13*j,x-13*i,y,depth,radius,tone,lid);
        }
    };
    frame(0,-.009,.0021,glass,false);
    frame(0,.002,.00145,silver,false);
    for(double x:{649.,1179.})for(double y:{313.,571.})
        g.line(pos(x,y,-.009),pos(x,y,.002),.0022,.0022,gold,6);
    for(double x:{671.,833.,995.,1157.}){
        rail(x,378,x,510,-.003,.0015,glass);
        rail(x,378,x,510,.001,.00065,pearl);
        for(double y:{378.,510.})
            g.line(pos(x,y,-.003),pos(x,y,.001),.0015,.0015,silver,5);
    }
    for(double x:{734.,1094.})rail(x-17,300,x+17,300,.004,.004,gold);
    frame(0,.005,.002,silver,true);
    frame(6,.005,.00085,gold,true);
    // A split ribbon and a small wax stud sit on the outer lip.
    for(double x:{907.,921.})rail(x,563,x,585,.006,.00145,gold,true);
    g.ball(pos(914,578,.007,true),{.008,.004,.008},shade(dye::Red,.72),10,5,plane.r);
    g.ball(pos(914,578,.010,true),{.004,.0018,.004},gold,8,4,plane.r);
}
}
