#pragma once
#include "Render.h"
#include <iostream>
#include <fstream>
#include <array>
#include <cmath>
#include <string>
using namespace ain;
using namespace ain::studio;
using std::string;
#include "ReadModel.h"
inline Camera view(char who,char mode,double yaw,double pitch=0){
    Camera c;
    bool man=who=='k';
    bool all=mode=='b'||mode=='d'||mode=='o';
    if(all){
        c.center=man?V{0,.01,.81}:V{0,.02,.784};
        c.span=man?1.758:1.702;
    }else{
        c.center=man?V{0,.006,1.479}:V{0,.017,1.427};
        c.span=man?.326:.317;
        if(mode=='p'){c.span=.29;c.center.z-=.016;}
        if(mode=='s'){c.span=.343;c.center.z-=.016;}
    }
    c.light=-.465;
    double r=yaw*pi/180.,e=pitch*pi/180.;
    c.eye=c.center+V{std::sin(r)*std::cos(e),-std::cos(r)*std::cos(e),std::sin(e)}*2.5;
    c.floor=0;c.shadowSpan=c.span*.88;c.radius=c.span*(all?.045:.067);c.backdrop=.237;
    return c;
}
inline Geometry get(char who,char mode) {
    string asset=who=='a'?"Asuna":"Kirito";
    if(mode=='o')return open_asset("Asuna-Outfit");
    if(mode=='s')return open_asset(asset,"Head");
    if(mode=='d')return open_asset(asset,"Body Head");
    if(mode=='f')return open_asset(asset,"Head Hair");
    return open_asset(asset);
}
