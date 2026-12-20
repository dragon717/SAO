#pragma once
#include "../Source/Aincrad/Spatial/Geography.h"
#include "Tour.h"
namespace tour {
inline void Record::record(const std::string& name){
    if(fps<10 || fps>240)throw std::runtime_error("input rate must be between 10 and 240 Hz");
    const auto original=spawn();
    const double yaw=original.yaw*180/ain::pi,pitch=original.pitch*180/ain::pi;
    auto home=[&](){ move(original.foot.x,original.foot.y,yaw,pitch,1.2); };
    auto ladder=[&](int side){
        move(0,4681,0,12);
        move(0,4703,0,25);
        for(int j=0;j<flights;j++){
            double x=j==flights-1?0:side*1.22;
            double y=stairStart+(run+landingLength)*j;
            move(x,y+run,0,24.5,0,false,3.07);
            if(j<flights-1) move(x,y+run+landingLength,0,21.);
        }
        move(0,4941,0,12);
        move(4*side,4949,-37*side,19.);
        move(5*side,4956,-114*side,18.);
        move(0,4962,-176*side,13.);
        move(-5*side,4956,-234*side,17.);
        move(-4*side,4949,-303*side,22.);
        move(0,4943,-182*side,7.3);
        move(0,4931,180,-24);
        for(int j=flights-1;j>=0;j--){
            double y=stairStart+(run+landingLength)*j;
            move(-side*.91,y,180,-25,0,false,3.05);
            if(j>0) move(-side*.91,y-landingLength,180,-20.3);
        }
        move(0,4685,180,3.4);
        move(0,4650,180,2.);
    };
    auto out=[&](){
        move(-4,-4811,8,9);
        move(-4,-4800,78,14);
        move(-5,-4793,135,11);
        move(3,-4793,133,23);
        move(14,-4793,225,26);
        move(18,-4800,274,16);
        move(40,-4800,90,6,6.0);
        move(54,-4800,84,5);
    };
    if(name=="shore"){
        V start{197,-2510,land::field(197,-2510)};
        p={start,pi/2.,.025,start.z+eyeHeight};
        frames.clear();frames.push_back({p,{}});
        move(start.x,start.y,90,1.43,1.3);
        move(246,-2510,89,3.86);
        move(295,-2510,90,-.51);
        move(343,-2510,81,3.72);
        move(363.91,-2509.82,82.7,4.8,0,false,2.26);
        move(363.91,-2509.82,33,2.,2.64);
        move(363.91,-2509.82,-89,-5,4.49);
        move(316,-2510,-91,2.37);
        move(245,-2510,-90,.9);
        move(start.x,start.y,-90,2.);
        move(start.x,start.y,90,1.43,3.68);
        return;
    }
    if(name=="welcome"){
        // A restrained, prerecorded desktop look-around. Never applied to XR.
        move(original.foot.x,original.foot.y,yaw,pitch,.87);
        move(original.foot.x,original.foot.y,-5.1,5.9,1.91);
        move(original.foot.x,original.foot.y,4.8,3.02,1.90);
        move(original.foot.x,original.foot.y,3.3,-7.5,1.47);
        move(original.foot.x,original.foot.y,-2.6,14.1,1.92);
        move(original.foot.x,original.foot.y,.65,2.95,2.08);
        move(.28,-4842,2.2,4.33,0,false,1.72);
        move(-1.16,-4833,10.9,9.42,0,false,2.13);
        move(-3.63,-4813,6.6,6.38,0,false,2.36);
        move(-3.94,-4802.1,57.38,16.34,0,false,1.99);
        move(-2.39,-4796.6,128.82,24.76,0,false,1.68);
        move(2.47,-4796.06,200.62,13.72,0,false,1.57);
        move(3.89,-4795.36,123.16,62.1,0,false,1.22);
        move(3.89,-4795.36,117.71,52.6,1.83);
        move(2.12,-4788.33,10.47,12.26,0,false,1.96);
        move(.01,-4781.29,0,12.46,0,false,1.89);
        move(0,-4781.29,0,12.46,2.77);
        return;
    }
    if(name=="stand"){home();return;}
    if(name=="north" || name=="north_alt"){
        p={{0,4650,0},0,.39,1.65};
        frames.clear();frames.push_back({p,{}});
        move(0,4650,0,26,1.5);
        ladder(name=="north"?1:-1);
        move(0,4650,0,.39*180/ain::pi,4.4);
        return;
    }
    if(name=="full" || name=="market"){
        out(); move(66,-4800,0,6);
        move(66,-4663,0,8);
        if(name=="full"){
            move(66,-4589,0,2);
            move(0,-4589,-41,2);
            move(0,-4499,0,4);
            auto followRoad=[&](V a){
                V v=a-p.foot;
                move(a.x,a.y,std::atan2(v.x,v.y)*180/ain::pi,2.);
            };
            for(auto a:land::route)followRoad(a);
            move(0,4650,0,22);
            ladder(1);
            for(int i=int(sizeof(land::route)/sizeof(land::route[0]))-1;i>=0;i--)followRoad(land::route[i]);
            move(0,-4589,180,1);
            move(66,-4589,123,6);
            move(66,-4663,180,6);
        }else move(66,-4663,180,9,4.6);
        move(66,-4800,182,3);
        move(53,-4800,274,5);
        move(37,-4800,270,4);
        move(12,-4813,310,10);
        move(.12,-4839,yaw,pitch);
        home();return;
    }
    if(name!="south" && name!="south_alt")throw std::runtime_error("route is south, north, full, market, shore, welcome, stand or *_alt");
    double side=name=="south"?1.:-1.;
    home();
    move(.12,-4832,0,6);
    move(-3.2,-4810,24,13);
    move(-5.2,-4800,78,15);
    move(-3.3,-4793,138,18);
    move(3.4,-4792,139,25);
    move(12,-4792,204,32);
    move(15,-4799,270,21);
    move(10,-4785,192,9);
    move(6,-4779,313,10);
    move(0,-4771,0,14);
        move(0,-4761,0,16.5);
    move(0,-4750,0,17);
    move(0,-4721,0,24);
    move(0,-4702,0,9);
    move(0,-4681,0,10);
    move(side*5.2,-4672,-13*side,22);
    move(side*11.40,-4668,-64*side,19);
    move(side*11.40,-4648,-134*side,12);
    move(0,-4647,-179*side,9);
    move(-side*11.40,-4648,-226*side,13);
    move(-side*11.4,-4668,-274*side,17);
    move(-side*5.8,-4676,-311*side,21);
    move(0,-4681,-185*side,3,4.1);
    move(0,-4703,180,6);
    move(0,-4750,180,2);
    move(0,-4761,180,3);
    move(-10,-4784,149,7.4);
    move(-13,-4804,80,11.4);
    move(-5,-4825,10,6);
    home();
    home();
}
} // namespace tour
