#pragma once
#include "Studio.h"
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <map>
#include <utility>
#include <numeric>
#include <memory>
#include <functional>
#include <set>

namespace rehearsal {
using namespace ain::play;
using std::vector;
using std::array;
constexpr double deg=pi/180.,twopi=2*pi;
inline double square(double v){return v*v;}
inline double clamp(double x,double a=0.,double b=1.){return std::clamp(x,a,b);}
inline V mix(V a,V b,double t){return a+(b-a)*t;}
inline double mix(double a,double b,double t){return a+(b-a)*t;}
inline double ramp(double a,double b,double x){return smooth((x-a)/(b-a));}
inline double hump(double a,double b,double c,double d,double t){return ramp(a,b,t)-ramp(c,d,t);}
inline double bell(double x,double c,double radius){return std::exp(-square((x-c)/radius));}
inline int sign(int side){return side?1:-1;}
inline V reject(V x,V axis){return x-axis*dot(x,axis);}
inline V safe(V x,V fallback){return dot(x,x)>1.e-14?unit(x):fallback;}
inline V orthogonal(V v){return unit(cross(v,std::abs(v.z)>.85?Y:Z));}
inline double angle(V a,V b){return std::atan2(length(cross(a,b)),dot(a,b));}
inline V nearest(V a,V b,V p){V ab=b-a;return a+ab*clamp(dot(p-a,ab)/std::max(1.e-12,dot(ab,ab)));}
inline V rgbpos(const Geometry::Point& p){return {p.x,p.y,p.z};}
inline V normal(const Geometry::Point& p){return {p.nx,p.ny,p.nz};}
inline void position(Geometry::Point& p,V v){p.x=v.x;p.y=v.y;p.z=v.z;}
inline void setNormal(Geometry::Point& p,V n){p.nx=n.x;p.ny=n.y;p.nz=n.z;}
struct Q{
    double w=1;V v{};
    Q operator*(double t)const{return {w*t,v*t};}
    Q operator+(Q b)const{return {w+b.w,v+b.v};}
    Q operator-()const{return {-w,-v};}
    Q operator*(Q b)const{return {w*b.w-dot(v,b.v),b.v*w+v*b.w+cross(v,b.v)};}
    Q inverse()const{return {w,-v};}
    double scalar(Q q)const{return w*q.w+dot(v,q.v);}
    Q normalized()const{double n=scalar(*this);return n>1.e-16?(*this)*(1./std::sqrt(n)):Q{};}
    V operator()(V p)const{V c=cross(v,p)*2;return p+c*w+cross(v,c);}
    V x()const{return (*this)(X);}
    V y()const{return (*this)(Y);}
    V z()const{return (*this)(Z);}
    static Q about(V axis,double a){return {std::cos(a*.5),unit(axis)*std::sin(a*.5)};}
    static Q swing(V a,V b){
        a=unit(a);b=unit(b);
        if(dot(a,b)<-.999999)return about(orthogonal(a),pi);
        return Q{1+dot(a,b),cross(a,b)}.normalized();
    }
    static Q basis(V x,V y,V z){
        // Convert column axes without losing precision near half turns.
        double tr=x.x+y.y+z.z;
        Q a;
        if(tr>0)a={1.+tr,{y.z-z.y,z.x-x.z,x.y-y.x}};
        else if(x.x>y.y&&x.x>z.z)a={y.z-z.y,{1.+x.x-y.y-z.z,y.x+x.y,z.x+x.z}};
        else if(y.y>z.z)a={z.x-x.z,{y.x+x.y,1.-x.x+y.y-z.z,z.y+y.z}};
        else a={x.y-y.x,{z.x+x.z,z.y+y.z,1.-x.x-y.y+z.z}};
        return a.normalized();
    }
    static Q fwd(V forward,V up){
        V y=unit(forward);V x=safe(cross(y,up),orthogonal(y));return basis(x,y,cross(x,y));
    }
    static Q orient(double yaw,double pitch=0,double bank=0){
        return about(Z,-yaw)*about(X,pitch)*about(Y,-bank);
    }
};
inline Q mix(Q a,Q b,double t){if(a.scalar(b)<0)b=-b;return (a*(1-t)+b*t).normalized();}
inline double turnAngle(Q a,Q b){return 2.*std::acos(clamp(std::abs(a.scalar(b))));}
struct Xform{
    Q r{};V p{};
    V operator()(V v)const{return p+r(v);}
    V local(V v)const{return r.inverse()(v-p);}
    Xform operator*(const Xform& b)const{return {r*b.r,(*this)(b.p)};}
    static Xform anchor(V rest,V posed,Q rotation){return {rotation,posed-rotation(rest)};}
    Xform inverse()const{return {r.inverse(),r.inverse()(-p)};}
};
inline Xform blendAt(const Xform& a,const Xform& b,V rest,double t){
    return Xform::anchor(rest,mix(a(rest),b(rest),t),mix(a.r,b.r,t));
}
// Rigid transforms blended as dual quaternions, with the same hemisphere chosen
// for real and dual parts. No stretch is introduced by normalisation.
struct DQ{
    Q r{},d{0,{}};
    DQ()=default;
    explicit DQ(const Xform& xf):r(xf.r),d((Q{0,xf.p}*r)*.5){}
    Xform value()const{
        double n=r.scalar(r);
        if(!(n>.00001))throw std::runtime_error("zero skin rotation");
        return {r*(1/std::sqrt(n)),(d*r.inverse()).v*(2./n)};
    }
};
struct Influence {unsigned id[4]{};float wt[4]{};};
inline Xform deformAt(const Influence& link,const vector<DQ>& dq){
    const DQ& base=dq[link.id[0]];
    DQ v; v.r=base.r*link.wt[0];v.d=base.d*link.wt[0];
    for(int j=1;j<4&&link.wt[j]>0;j++){
        auto& a=dq[link.id[j]];
        const double w=a.r.scalar(base.r)<0?-link.wt[j]:link.wt[j];
        v.r=v.r+a.r*w;v.d=v.d+a.d*w;
    }
    return v.value();
}
struct Two {
    V a{},m{},b{};
    double flexion()const{return angle(m-a,b-m);}
};
inline Two solve(V a,V target,double upper,double lower,V pole,double minAngle,double maxAngle){
    const auto reach=[&](double q){return std::sqrt(std::max(0.,upper*upper+lower*lower+2*upper*lower*std::cos(q)));};
    V axis=safe(target-a,Y);
    double d=clamp(length(target-a),reach(maxAngle),reach(minAngle));
    double x=(upper*upper-lower*lower+d*d)/(2*d);
    auto e=safe(reject(pole,axis),orthogonal(axis));
    return {a,a+axis*x+e*std::sqrt(std::max(0.,upper*upper-x*x)),a+axis*d};
}
struct Capsule {V a,b;double r;};
inline double distanceTo(V p,const Capsule& c){return length(p-nearest(c.a,c.b,p))-c.r;}
inline double closestDistance(const Capsule& a,const Capsule& b){
    V x=a.b-a.a,y=b.b-b.a,d=a.a-b.a;
    double xx=dot(x,x),xy=dot(x,y),yy=dot(y,y),xd=dot(x,d),yd=dot(y,d);
    if(xx<1.e-12)return distanceTo(a.a,b)-a.r;
    if(yy<1.e-12)return distanceTo(b.a,a)-b.r;
    double det=xx*yy-xy*xy;
    double u=det>1.e-13?clamp((xy*yd-yy*xd)/det):0.;
    double v=clamp((yd+u*xy)/yy);
    u=clamp((xy*v-xd)/xx);
    return length(d+x*u-y*v)-a.r-b.r;
}
struct Key{
    double t;V p;
};
inline V curve(double t,std::initializer_list<Key> keys){
    auto b=keys.begin(),end=keys.end();
    if(t<=b->t)return b->p;
    if(t>=(end-1)->t)return (end-1)->p;
    auto k=b;
    while(k+1<end&&t>(k+1)->t)++k;
    double dt=k[1].t-k[0].t,u=clamp((t-k->t)/dt);
    auto slope=[&](const Key* i){
        if(i==b||i+1==end)return V{};
        V l=(i->p-i[-1].p)/(i->t-i[-1].t),r=(i[1].p-i->p)/(i[1].t-i->t);
        auto component=[](double p,double q){return p*q<=0.?0.:2.*p*q/(p+q);};
        return V{component(l.x,r.x),component(l.y,r.y),component(l.z,r.z)};
    };
    return mix(k->p,k[1].p,smooth(u))+(slope(k)*(1-u)-slope(k+1)*u)*(dt*u*(1.-u));
}
inline double curve1(double t,std::initializer_list<std::pair<double,double>> keys){
    auto k=keys.begin(),e=keys.end();if(t<=k->first)return k->second;
    for(;k+1<e;++k)if(t<=k[1].first)return mix(k->second,k[1].second,ramp(k->first,k[1].first,t));
    return (e-1)->second;
}
} // namespace rehearsal
