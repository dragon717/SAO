#pragma once
#include "Relax.h"
#include "People/Performance.h"
namespace ain::wear {
// The arm pattern is an open tapered sheet. Its first and last column
// share a closed underarm seam. Each end stays in the sewn cuff or armhole.
struct Sleeve {
    static constexpr int width=13,height=10,count=width*height;
    Pattern paper;
    Relax relax;
    std::vector<V> xyz;
    std::array<V,count> last{},goal{},normal{},previousGoal{};
    bool ready=false;
    double allowance=0,restLength=0,peakMotion=0,seamGap=0;
    int fore=0;
    bool slim=false;
    static constexpr int at(int i,int j){return j*width+i;}
    double radius(double v)const{
        double r=fore?.045-.017*v+.005*std::sin(pi*v):.058-.014*v+.006*std::sin(pi*v);
        return (slim?.921:1.)*r;
    }
    void cut(double span,bool lady,int lower,double easeMM){
        restLength=span;slim=lady;fore=lower;
        allowance=easeMM/1000.;xyz.resize(count);
        paper.vertices.clear();paper.links.clear();paper.seams=0;paper.anchors=0;
        auto connect=[&](unsigned a,unsigned b,EdgeKind k){
            const auto& p=paper.vertices[a];const auto& q=paper.vertices[b];
            auto l=k==EdgeKind::Stitch?0.:std::hypot(p.x-q.x,p.y-q.y);
            paper.links.push_back({a,b,l,k});
            if(k==EdgeKind::Stitch)paper.seams++;
        };
        for(int j=0;j<height;++j)for(int i=0;i<width;i++){
            auto k=at(i,j);double u=i/double(width-1),v=j/double(height-1);
            double circumference=(radius(v)+allowance*std::sin(pi*v))*2.*pi;
            double len=span*(fore?1.024:1.127)+allowance*.886;
            paper.vertices.push_back({(u-.5)*circumference,v*len,{},{},u,v,fore,0,j&&j<height-1?1.:0.});
            if(!j||j==height-1)++paper.anchors;
            if(i)connect(k-1,k,EdgeKind::Weft);
            if(j)connect(k-width,k,EdgeKind::Warp);
            if(i&&j){
                connect(k-1-width,k,EdgeKind::Bias);
                connect(k-width,k-1,EdgeKind::Bias);
            }
            if(j>1)connect(k-2*width,k,EdgeKind::Bend);
            if(i==width-1)connect(k,k+1-width,EdgeKind::Stitch);
        }
        reset();
    }
    void reset(){relax.reset(paper);ready=false;peakMotion=seamGap=0;}
    void step(V a,V b,V reference,double stepSeconds,V wind,double wet,bool learnt){
        V axis=unit(b-a);
        auto run=unit(reference-axis*dot(reference,axis));
        if(length(run)<.1)run=unit(cross(axis,std::abs(axis.z)<.89?play::Z:play::X));
        V crosswise=cross(axis,run);
        double change=1.-std::exp(-stepSeconds*16.);
        for(int i=0;i<count;i++){
            auto& p=paper.vertices[i];
            double t=p.v,q=pi*2*p.u;
            auto base=a+(b-a)*(fore?-.037+1.011*t:-.088+1.123*t);
            V dir=run*std::sin(q)+crosswise*std::cos(q);
            if(ready&&dot(normal[i],dir)<-.36)last[i]=xyz[i];
            normal[i]=dir;
            double f=std::sin(pi*t);
            goal[i]=base+dir*(radius(t)+allowance*f*(.57+.23*std::cos(2.*q+3.9*t)));
            if(!ready||!p.mobile){xyz[i]=last[i]=goal[i];continue;}
            V prior=xyz[i],follow=goal[i]-previousGoal[i];
            V inertial=bounded(prior-last[i],.015)*(.794-.036*wet);
            V drag=(wind*(.77/(1.+wet))-play::Z*9.81)*(stepSeconds*stepSeconds);
            xyz[i]=prior+inertial+follow*.729+(goal[i]-prior)*(.47*change)+drag;
            last[i]=prior+follow*.729;
        }
        if(learnt)relax.apply(paper,xyz,.00072);
        for(int iteration=0;iteration<4;iteration++){
            for(const auto& e:paper.links){
                auto w=paper.vertices[e.a].mobile,t=paper.vertices[e.b].mobile;
                if(w+t==0.)continue;
                V d=xyz[e.a]-xyz[e.b];double m=length(d);
                if(m<.00000001)continue;
                double force=e.type==EdgeKind::Stitch?1.:e.type==EdgeKind::Warp?.816:e.type==EdgeKind::Weft?.653:.204;
                V q=d*((1.-e.natural/m)*force/(w+t));
                xyz[e.a]=xyz[e.a]-q*w;xyz[e.b]=xyz[e.b]+q*t;
            }
            for(int j=1;j<height-1;j++)for(int i=0;i<width;i++){
                auto k=at(i,j);V n=normal[k];V v=bounded(xyz[k]-goal[k],.005+allowance*.83);
                v=v+n*std::max(0.,-dot(v,n)-.0025);
                xyz[k]=goal[k]+v;
            }
            for(int j=1;j<height-1;j++){
                int i=at(0,j),k=at(width-1,j);
                xyz[k]=xyz[i]=(xyz[k]+xyz[i])*.5;
            }
        }
        for(int j=1;j<height-1;j++){
            seamGap=std::max(seamGap,length(xyz[at(0,j)]-xyz[at(width-1,j)]));
            for(int i=0;i<width;i++)peakMotion=std::max(peakMotion,length(xyz[at(i,j)]-goal[at(i,j)]));
        }
        previousGoal=goal;ready=true;
    }
    V offset(double u,double v)const{
        if(!ready)return {};
        double x=clip(u)*(width-1),y=clip(v)*(height-1);
        int i=std::min(width-2,int(x)),j=std::min(height-2,int(y));
        auto pos=[&](int z){
            auto k=at(i,z);
            return (xyz[k]-goal[k])*(1.-(x-i))+(xyz[k+1]-goal[k+1])*(x-i);
        };
        return pos(j)*(1.-(y-j))+pos(j+1)*(y-j);
    }
};
}
