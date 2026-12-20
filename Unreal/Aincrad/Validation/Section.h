#pragma once
#include "Views.h"

namespace tour {
// Intersect the exact, transformed solids with the YZ cutting plane. The
// interior is the nonzero winding of their edges, not a drawing of the
// expected storeys. Only survey shots call this, never a walking camera.
inline void section(const World& w,const Shot& s,int width,int height,unsigned char* rgba){
    if(s.orthoWidth<=0) return;
    struct Edge {double y;int wind;};
    double pixel=s.orthoWidth/width, x=s.exclude+1.e-7;
    auto row=[&](V v){return height*.5-(v.z-s.aim.z)/pixel;};
    auto col=[&](V v){return width*.5+(v.y-s.aim.y)/pixel;};
    auto middle=[](double y){return int(std::ceil(y-.5));};
    std::vector<std::vector<Edge>> rows(height);
    for(const auto& part:w.parts){
        bool plate=part.name.find(".Plate")!=std::string::npos;
        if(!plate && part.name!="Rock.Hanging" && part.name!="F01.Labyrinth" &&
            part.name!="Basal.Drum" && part.name!="F100.Citadel" && part.name!="F01.Ascension" &&
            part.name!="F01.Dais" && part.name!="F01.StairWalls" && part.name!="F01.Palace" &&
            part.name.find("Girdle")==std::string::npos) continue;
        V shift{};
        int low=height,high=0;
        for(const auto& t:part.tris){
            if(std::min({t.a.x,t.b.x,t.c.x})>x || std::max({t.a.x,t.b.x,t.c.x})<=x) continue;
            V p=shift+t.a,q=shift+t.b,r=shift+t.c;
            V pts[3];
            int n=0;
            auto add=[&](V a,V b){
                if((a.x<=x)!=(b.x<=x)) pts[n++]=a+(b-a)*((x-a.x)/(b.x-a.x));
            };
            add(p,q);add(q,r);add(r,p);
            if(n!=2) continue;
            double u=row(pts[0]),v=row(pts[1]),a=col(pts[0]),b=col(pts[1]);
            if(std::abs(u-v)<1.e-9) continue;
            int first=std::max(0,middle(std::min(u,v))),last=std::min(height,middle(std::max(u,v)));
            low=std::min(low,first); high=std::max(high,last);
            int sign=cross(q-p,r-p).y>0?1:-1;
            for(int j=first;j<last;j++) rows[j].push_back({a+(b-a)*(j+.5-u)/(v-u),sign});
        }
        for(int j=low;j<high;j++){
            auto& line=rows[j];
            std::sort(line.begin(),line.end(),[](Edge a,Edge b){return a.y<b.y;});
            int winding=0;
            double prev=0.;
            for(auto e:line){
                if(winding){
                    for(int k=std::max(0,middle(prev));k<std::min(width,middle(e.y));k++){
                        auto* px=rgba+(j*width+k)*4;
                        bool active=plate&&part.floor<=2;
                        px[0]=active?141:44;px[1]=active?86:57;px[2]=active?47:70;
                        if(part.name=="F01.Ascension"){px[0]=211;px[1]=132;px[2]=53;}
                    }
                }
                winding+=e.wind;
                prev=e.y;
            }
            line.clear();
        }
    }
}
} // namespace tour
