#pragma once
#include "Play.h"

namespace ain::play::xr {
// The input pose is the intention. The resolved pose supports the same
// physical apple. Never feed a contact correction back into pinch detection.
struct AppleGrip {
    const Apple& shape;
    Pose pose{};
    double scale=1.;
    int owner=-1;
    bool present=false;

    explicit AppleGrip(const Apple& a):shape(a),pose(a.pose),owner(a.hand),present(!a.stowed){}
    void lifting(Pose lift,double size,int side){
        pose=lift;scale=size;owner=side;present=size>.001;
    }
    bool nearby(const Finger& hand)const{
        if(!present || !hand.valid || !hand.hasJoints || hand.controller)return false;
        return length(hand.joints[9]-pose.p)<.255 || length(hand.tip-pose.p)<.135;
    }
    // A 49.95 mm sphere displaced 4 mm toward the crown encloses every
    // peel vertex, including the five lobes. Bites only remove material.
    static constexpr double envelope=.04995,crown=.004;
    V centreOfSkin()const{return pose.at(Z*(crown*scale));}
    // Project the actual skinned triangles, including finger webs, outside
    // the fruit. A tangent plane clears the entire face, not just its corners.
    // Corrections remain radial, so later neighbours preserve previous planes.
    template<class Mesh>void clearSkin(Mesh& m,size_t first,size_t begin,V centre,double actorSize,V fallback)const{
        const double r=(envelope*scale+.00009)/actorSize;
        const double r2=r*r;
        for(size_t i=first;i<m.vertices.size();++i){
            auto& p=m.vertices[i].position;
            V d=p-centre;
            const double sq=dot(d,d);
            if(sq<r2)p=centre+(sq>1.e-12?d/std::sqrt(sq):fallback)*r;
        }
        for(size_t i=begin;i+2<m.indices.size();i+=3){
            auto& v0=m.vertices[m.indices[i]].position;
            auto& v1=m.vertices[m.indices[i+1]].position;
            auto& v2=m.vertices[m.indices[i+2]].position;
            const V a=v0-centre,b=v1-centre,c=v2-centre;
            const V avg=a+b+c;
            const double sq=dot(avg,avg);
            const double h=std::min({dot(a,avg),dot(b,avg),dot(c,avg)});
            if(h>=0. && h*h>=r2*sq)continue;
            const V n=sq>1.e-12?avg/std::sqrt(sq):fallback;
            auto lift=[&](V& p,V v){
                const double d=dot(v,n);
                if(d<r){
                    if(d>.67*r)p=centre+v*(r/d);
                    else p=p+n*(r-d);
                }
            };
            lift(v0,a);lift(v1,b);lift(v2,c);
        }
    }
    V outside(V point,double clearance,V fallback)const{
        const V centre=centreOfSkin(),v=point-centre;
        const double radius=envelope*scale+clearance;
        const double d=length(v);
        return d>=radius?point:centre+(d>1.e-6?v/d:fallback)*radius;
    }
    // Each digit follows a cross-section of the fruit in its own lane.
    // Preserve the measured link lengths. The thumb opposes the other four
    // instead of touching the index through the middle of a solid object.
    void solve(Finger& hand,int side)const{
        if(!nearby(hand))return;
        const auto raw=hand.joints;
        auto& j=hand.joints;
        const V forward=unit(raw[9]-raw[0]);
        const V across=unit(raw[5]-raw[17]-forward*dot(raw[5]-raw[17],forward));
        if(length(across)<.9)return;
        const V palm=unit(cross(across,forward))*(side?1.:-1.);
        const double distance=length(shape.inPalm(hand,pose.r).p-pose.p);
        const V shell=centreOfSkin();
        const double wrap=side==owner?smooth((.117-distance)/.105)*smooth((scale-.39)/.57):0.;
        for(int f=0;f<5;f++){
            const int base=1+f*4;
            const V plane=f==0?forward:across;
            const V toward=f==0?across:forward;
            const double lane=dot(raw[base]-shell,plane);
            const V centre=shell+plane*lane;
            j[base]=outside(j[base],.007,-palm);
            const V radial=unit(j[base]-centre);
            const double sign=dot(cross(plane,radial),toward)<0.?-1.:1.;
            for(int k=0;k<3;k++){
                const int n=base+k;
                const V original=raw[n+1]-raw[n];
                const double len=length(original);
                if(!(len>.0005))continue;
                const double pad=(f==0?.0097:.0085)-.00055*k;
                const double radius=envelope*scale+pad;
                const V from=j[n]-centre;
                const double d=length(from);
                const V out=d>.00001?from/d:-palm;
                const V tangent=unit(cross(plane,out))*sign;
                const double r2=std::max(0.,radius*radius-lane*lane);
                const double lift=std::clamp((r2-d*d-len*len)/std::max(.0001,2.*d),-.87*len,.88*len);
                const V arc=out*lift+tangent*std::sqrt(std::max(0.,len*len-lift*lift));
                V step=unit(original*(1.-wrap)+arc*wrap);
                if(length(step)<.9)step=unit(original);
                // A free finger encountering the surface keeps sliding on it.
                const V arm=j[n]-shell;
                const double a=length(arm);
                if(a>.0005 && length(arm+step*len)<radius){
                    const V normal=arm/a;
                    V slide=unit(step-normal*dot(step,normal));
                    if(length(slide)<.9)slide=unit(tangent-normal*dot(tangent,normal));
                    const double h=std::clamp((radius*radius-a*a-len*len)/(2.*a*len),-1.,1.);
                    step=normal*h+slide*std::sqrt(std::max(0.,1.-h*h));
                }
                j[n+1]=j[n]+step*len;
            }
        }
        hand.tip=j[8];hand.grasp.p=(j[4]+j[8])*.5;
    }
};
} // namespace ain::play::xr
