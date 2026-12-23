#pragma once
#include "Proportion.h"
namespace study {
// The eyebrow and lid rim are separate grey meshes. No face texture,
// fixed smile or pose is needed to preserve their profile in side view.
struct Linework {
    Geometry& g;
    const Paired& actor;
    V eyes;
    struct Patch{V a,b,c;};
    vector<Patch> skin;
    Linework(Geometry& dest,const Paired& active):g(dest),actor(active),eyes(active.center){
        for(const auto& face:actor.head.faces)if(face.material==0){
            auto a=actor.head.points[face.a].position-eyes;
            if(a.y<-.036||a.z<-.08||a.z>.066)continue;
            skin.push_back({a,actor.head.points[face.b].position-eyes,actor.head.points[face.c].position-eyes});
        }
    }
    double depth(double x,double z,double fallback=.006)const{
        double value=-1.;
        for(const auto& t:skin){
            if(x<std::min({t.a.x,t.b.x,t.c.x})||x>std::max({t.a.x,t.b.x,t.c.x})||
               z<std::min({t.a.z,t.b.z,t.c.z})||z>std::max({t.a.z,t.b.z,t.c.z}))continue;
            const auto b=t.b-t.a,c=t.c-t.a;
            double d=b.x*c.z-c.x*b.z;
            if(std::abs(d)<1.e-13)continue;
            double u=((x-t.a.x)*c.z-(z-t.a.z)*c.x)/d,v=(b.x*(z-t.a.z)-b.z*(x-t.a.x))/d;
            if(u>=-.0001&&v>=-.0001&&u+v<=1.0001)value=std::max(value,t.a.y+u*b.y+v*c.y);
        }
        return value<-.09?fallback:value;
    }
    void stroke(V p,V q,V d0,V d1,double size,double tone,int count=26){
        auto start=I(g.points.size());
        for(int i=0;i<=count;++i){
            double t=double(i)/count,h=1.-t;
            V on=p*(h*h*h)+q*(t*t*t)+d0*(3*t*h*h)+d1*(3*t*t*h);
            double width=size*(.026+.974*std::pow(std::sin(pi*t),.48)*(.86+.39*(1.-t)));
            for(int j=0;j<3;j++){
                double z=on.z+(j-1)*width;
                V place=V{on.x,depth(on.x,z)+on.y+(j==1?.00038:0.),z}+eyes;
                g.points.push_back({float(place.x),float(place.y),float(place.z),float(tone+.021*(j==1)),0,1.f,float((j-1)*.21),0});
                if(i&&j){
                    unsigned a=start+3*i+j;
                    g.indices.insert(g.indices.end(),{a-4,a-3,a,a-4,a,a-1});
                }
            }
        }
    }
void lashes(){
        // Intersect the front skin and eyeball surfaces in an orthographic
        // grid. The finished rims are real 3D triangles on the upper lid.
        constexpr int width=580,height=150;
        constexpr double step=.00022;
        auto idx=[](int x,int y){return y*width+x;};
        vector<double> front(width*height,-.12),orb(width*height,-.12);
        for(auto f:actor.head.faces){
            if(f.material!=0 && f.material!=3 && f.material!=4)continue;
            auto& field=f.material?orb:front;
            V a=actor.head.points[f.a].position-eyes,b=actor.head.points[f.b].position-eyes,c=actor.head.points[f.c].position-eyes;
            if(a.y<-.025||std::abs(a.z)>.045)continue;
            auto x0=[&](double v){return int(std::floor(v/step))+width/2;};
            auto z0=[&](double v){return int(std::floor(v/step))+height/2;};
            int lo=std::max(0,x0(std::min({a.x,b.x,c.x}))),hi=std::min(width-1,x0(std::max({a.x,b.x,c.x}))+1);
            int low=std::max(0,z0(std::min({a.z,b.z,c.z}))),high=std::min(height-1,z0(std::max({a.z,b.z,c.z}))+1);
            b=b-a;c=c-a;double determinant=b.x*c.z-c.x*b.z;
            if(std::abs(determinant)<1.e-15)continue;
            for(int j=low;j<=high;++j)for(int i=lo;i<=hi;++i){
                double x=(i-width/2)*step-a.x,z=(j-height/2)*step-a.z;
                double u=(x*c.z-z*c.x)/determinant,v=(z*b.x-x*b.z)/determinant;
                if(u>=0.&&v>=0.&&u+v<=1.)field[idx(i,j)]=std::max(field[idx(i,j)],a.y+b.y*u+c.y*v);
            }
        }
        for(int s:{-1,1}){
            for(bool top:{false,true}){
                vector<V> positions;
                for(int i=38;i<=256;i+=2){
                    int x=width/2+i*s;
                    int eyelid=-1;
                    for(int k=0;k<height;++k){
                        int y=top?height-1-k:k;
                        if(orb[idx(x,y)]>.001 && orb[idx(x,y)]>front[idx(x,y)]+.000025){
                            eyelid=y;break;
                        }
                    }
                    if(eyelid<0)continue;
                    double y=orb[idx(x,eyelid)];
                    for(int j=1;j<=5;++j){
                        int k=eyelid+(top?j:-j);
                        if(k>=0&&k<height)y=std::max(y,front[idx(x,k)]);
                    }
                    positions.push_back(V{double(i*s)*step,y+.00049,(eyelid-height/2)*step});
                }
                if(positions.size()<10)continue;
                unsigned last=0;
                for(int k=0;k<int(positions.size());k++){
                    double t=double(k)/(positions.size()-1),sum=0;
                    V v{};
                    for(int l=-3;l<=3;l++){
                        int j=std::clamp(k+l,0,int(positions.size())-1);
                        double w=std::exp(-.24*l*l);v=v+positions[j]*w;sum+=w;
                    }
                    v=eyes+v/sum;
                    const double amount=top?(actor.number<4?.0012:.00082):.00035;
                    double extent=amount*std::pow(std::sin(t*pi),.61)*(.64+.75*t);
                    I start=I(g.points.size());
                    for(int j=0;j<3;++j){
                        V q=v+Z*((j-.54)*extent*(top?1.:-1.))+Y*(j==1?.00054:.0);
                        g.points.push_back({float(q.x),float(q.y),float(q.z),top?.216f:.445f,0,.98f,float((j-1)*.24),0});
                        I i=start+j,prev=last+j;if(k&&j)g.indices.insert(g.indices.end(),{prev-1,prev,i,prev-1,i,i-1});
                    }
                    last=start;
                    if(top&&k%3==0&&t>.43&&t<.973){
                        V end=v+V{s*.0021*t,.0018,.00152*t};
                        for(int j:{-1,1,0}){
                            V p=j?v+X*(j*.00023):end;
                            g.points.push_back({float(p.x),float(p.y),float(p.z),.255f,0,1,0,0});
                        }
                        I i=I(g.points.size());g.indices.insert(g.indices.end(),{i-3,i-2,i-1});

                    }
                }
            }
        }
    }
    void brows(){
        lashes();
        const int role=actor.number;bool female=role<4;
        const double arch[]={.0047,.0043,.0054,.0031,.0042,.0041,.0036,.0063};
        const double inner[]={.0171,.0169,.0164,.0157,.0118,.0155,.010,.0144};
        const double raise[]={-.0008,-.0022,-.0005,.0006,.0028,.0002,.0041,.0017};
        const double weight[]={.00172,.00175,.00142,.00182,.00236,.00183,.0024,.00169};
        double a=arch[role],e=inner[role]-.0027,tail=raise[role];
        const double unit0=std::clamp(std::abs(actor.pupils[0].x)/.031,.94,1.1);
        for(double side:{-1.,1.}){
            double f=unit0*side,r=.00072;
            V p{.012*f,r,e},q{.057*f,r,e+tail-.0017};
            V p1{.023*f,r,e+.32*a},q1{.046*f,r,e+tail+1.93*a};
            stroke(p,q,p1,q1,weight[role],female?.446:.384,36);
            for(int j=0;j<16;j++){
                double t=.008+j*.054;
                auto at=[&](double u){double h=1.-u;return p*(h*h*h)+q*(u*u*u)+p1*(3*u*h*h)+q1*(3*u*u*h);};
                V b=at(t),d=at(t+.106);
                b.z-=weight[role]*(.58+.36*std::cos(j));d.z+=weight[role]*1.04;
                b.y=d.y=.00112;
                stroke(b,d,b+(d-b)*.32+Z*.00027,b+(d-b)*.79+Z*.0005,.00015,.289,5);
            }
        }
    }
};
}
