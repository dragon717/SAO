#pragma once
#include "Interface.h"
#include "CurvedGlass.h"
namespace ain::play::glass {
// Texture coordinates belong to a stationary artwork atlas. The vertices, not
// the lettering in the atlas, travel between the crystal and the open menu.
inline V point(double x,double y,double lift,double radius=arc::menuRadius,double density=Interface::ppm){
    const double u=(x-800.)/density;
    return arc::point(u,(450.-y)/density,radius)-heading(u/radius)*lift;
}
inline double depth(const Pane& p,double response=1.){
    return p.lift+.0035+response*(p.hot*.005-p.press*.007);
}
struct Vertex {
    V p,normal;
    double u,v;
};
// Convert once from the window's own tangent frame into the shared draw.
inline Vertex assembled(const Interface& ui,const Pane& ink,Vertex v){
    const auto l=ArmWindows::layer(ink.id);
    if(l!=ArmWindows::Book){
        const auto& face=ui.frame(l);
        v.p=ui.plane.local(face.at(v.p));
        v.normal=ui.plane.r.local(face.r.world(v.normal));
    }
    v.u=ui.inkX(ink.id,v.u*1600.)/1600.;
    return v;
}
#include "SliderSurface.inl"
// A single continuous front from the outer bevel to all of the printed
// fields. The slider crown rises out of this surface, never a second tile.
template<class Add,class Triangle>
void buildPanel(const Interface& ui,const Pane& base,Add add,Triangle tri){
    std::vector<double> xs,ys;
    auto axis=[](std::vector<double>& axisValues,double span,int slices){
        for(int j=0;j<=slices;j++)axisValues.push_back(span*(j/double(slices)-.5));
        for(double e:{.65,2.,4.,7.})for(double sign:{-1.,1.})axisValues.push_back(sign*(span*.5-e));
    };
    axis(xs,base.w,40);axis(ys,base.h,base.id==57 || base.id==58?20:5);
    std::array<const Pane*,5> rails{};int tracks=0;
    for(int n=0;n<ui.count;n++){
        const auto& p=ui.panels[n];
        if(!ArmWindows::houses(base.id,p.id) || p.rail.half<=0.)continue;
        if(tracks>=int(rails.size()))break;
        rails[tracks++]=&p;
        for(int j=-4;j<=4;j++){
            xs.push_back(p.x-base.x+p.rail.x+j*.30*(p.rail.radius+p.rail.flat));
            ys.push_back(p.y-base.y+p.rail.y+j*.30*p.rail.radius);
        }
    }
    auto sort=[](std::vector<double>& v){
        std::sort(v.begin(),v.end());
        v.erase(std::unique(v.begin(),v.end(),[](double a,double b){return std::abs(a-b)<.01;}),v.end());
    };
    sort(xs);sort(ys);
    std::vector<int> prev(xs.size()),row(xs.size());
    bool first=true;
    for(double v:ys){
        for(size_t i=0;i<xs.size();i++){
            const double u=xs[i],x=base.x+u,y=base.y+v;
            const double a=std::abs(u)-base.w*.5+base.radius,b=std::abs(v)-base.h*.5+base.radius;
            const double inside=base.radius-std::hypot(std::max(0.,a),std::max(0.,b))-std::min(0.,std::max(a,b));
            double z=depth(base,ui.settings.response)+ui.settings.thickness*(-.003+.0066*smooth(inside/7.));
            for(int n=0;n<tracks;n++){
                auto p=rails[n];z+=p->rail.rise(x-p->x,y-p->y)*ui.settings.thickness;
            }
            row[i]=add(Vertex{point(x,y,z,base.cylinder,base.density()),-heading((x-800.)/(base.density()*base.cylinder)),x/1600.,y/900.});
            if(!first && i>0){
                tri(prev[i-1],prev[i],row[i]);tri(prev[i-1],row[i],row[i-1]);
            }
        }
        prev.swap(row);first=false;
    }
}
template<class Add,class Triangle>
void build(const Pane& ink,const Pane& tile,Add add,Triangle tri,double thickness=1.,double response=1.){
    auto vertex=[&](double x,double y,double z,double u,double v){
        return add(Vertex{point(x,y,z,tile.cylinder,tile.density()),-heading((x-800.)/(tile.density()*tile.cylinder)),u/1600.,v/900.});
    };
    if(ink.id==5){
        // Eight facets meet at a real ridge. The crystal remains the same
        // object while the rest of the controls separate and gather.
        const double cx=tile.x,cy=tile.y,z=depth(tile,response);
        auto facet=[&](double x,double y,double h){
            return vertex(cx+x,cy+y,z+h,ink.x+x,ink.y+y);
        };
        int top=facet(0,-30,.003),foot=facet(0,30,.003);
        int mid[4]={facet(-18,-6,.001),facet(-4,1,.015),facet(18,-6,.001),facet(5,-10,-.009)};
        for(int n=0;n<4;n++){
            tri(top,mid[n],mid[(n+1)%4]);
            tri(foot,mid[(n+1)%4],mid[n]);
        }
        return;
    }
    if(tile.opacity<.014 || tile.w<1. || tile.h<1.)return;
    if(ink.rail.half>0.){buildRail(ink,tile,add,tri,thickness,response);return;}
    const double centre=depth(tile,response);
    const int middle=vertex(tile.x,tile.y,centre+.0036*thickness,ink.x,ink.y);
    constexpr int arcSteps=6,sideSteps=5,points=4*(arcSteps+sideSteps);
    int prior[points]{},row[points]{};
    // Inset in artwork pixels, crown height in metres. The last two rings
    // turn under the face and form a visible 6 mm wall at oblique angles.
    const double scale=std::min(tile.w/ink.w,tile.h/ink.h);
    struct Ring {double factor,inset,altitude,uvInset;};
    constexpr Ring rings[]={{.34,5.,.00326,5.},{.68,5.,.00206,5.},{1.,5.,0,5.},
        {1.,2.1,-.00078,2.1},{1.,.42,-.00225,.82},{1.,.42,-.0048,3.35},{1.,1.9,-.0061,1.65}};
    bool first=true;
    for(auto ring:rings){
        auto boundary=[](const Pane& p,double inset,int corner,double f){
            const double sx=corner==0 || corner==3?1.:-1.;
            const double sy=corner<2?1.:-1.;
            double r=std::min(p.radius,std::min(p.w,p.h)*.5);
            double a=(corner+f)*pi*.5,edge=std::max(0.,r-inset);
            return V{sx*(p.w*.5-r)+edge*std::cos(a),sy*(p.h*.5-r)+edge*std::sin(a),0};
        };
        int index=0;
        for(int k=0;k<4;k++){
            auto emit=[&](V q,V uv){
                row[index++]=vertex(tile.x+q.x*ring.factor,tile.y+q.y*ring.factor,
                    centre+ring.altitude*scale*thickness,ink.x+uv.x*ring.factor,ink.y+uv.y*ring.factor);
            };
            for(int i=0;i<arcSteps;i++){
                const double f=i/double(arcSteps);
                emit(boundary(tile,ring.inset*scale,k,f),boundary(ink,ring.uvInset,k,f));
            }
            for(int i=0;i<sideSteps;i++){
                const double f=i/double(sideSteps);
                auto edge=[&](const Pane& p,double inset){
                    return boundary(p,inset,k,1.)*(1.-f)+boundary(p,inset,(k+1)%4,0.)*f;
                };
                emit(edge(tile,ring.inset*scale),edge(ink,ring.uvInset));
            }
        }
        for(int k=0;k<points;k++){
            int j=(k+1)%points;
            if(first)tri(middle,row[k],row[j]);
            else{tri(prior[k],row[k],row[j]);tri(prior[k],row[j],prior[j]);}
        }
        std::copy_n(row,points,prior);first=false;
    }
}
}
