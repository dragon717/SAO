#pragma once
#include "Skin.h"
namespace rehearsal {
struct Ellipsoid{
    V center,size;
    Q pose;
    double constrain(V& p,double shell)const{
        V v=pose.inverse()(p-center),d=size+V{shell,shell,shell};
        double length2=square(v.x/d.x)+square(v.y/d.y)+square(v.z/d.z);
        if(length2>=1.)return 0.;
        V shift=length2<1.e-10?V{0,-d.y,0}:v*(1./std::sqrt(length2)-1.);
        p=p+pose(shift);return length(shift);
    }
};
struct Barriers{
    array<Ellipsoid,4> trunk;
    vector<Capsule> bones;
    void clothing(const Frame& f,int layer){
        if(layer<0)return;
        const double bulge=layer==2?.052:layer==1?.028:.012;
        trunk[2].size=trunk[2].size+V{bulge,.011+bulge,.015};
        trunk[3].size=trunk[3].size+V{bulge,bulge,.016};
        for(int j:{0,1}){
            auto& a=f.arms[j].chain;
            auto centre=a.a+f.chest.r.z()*.012;
            bones.push_back({centre,a.a+(a.m-a.a)*.226,.057+bulge});
            bones.push_back({a.a,a.m,.052+bulge*.182});
        }
        if(layer==2)bones.push_back({f.nape-f.chest.r.z()*.113-f.chest.r.y()*.127,
            f.nape-f.chest.r.z()*.159-f.chest.r.y()*.126,.061});
    }
    Barriers(const Frame& f,const Rest& r){
        trunk={Ellipsoid{f.root(r.hip+V{0,-.017,0}),{.154,.118,.153},f.root.r},
               Ellipsoid{f.abdomen(r.waist+V{0,-.006,-.042}),{.127,.104,.152},f.abdomen.r},
               Ellipsoid{f.chest(r.chest+V{0,.015,.043}),{.123,.107,.159},f.chest.r},
               Ellipsoid{f.chest(r.neck+V{0,-.001,-.056}),{.162,.081,.087},f.chest.r}};
        const auto add=[&](V a,V b,double radius){bones.push_back({a,b,radius});};
        add(f.nape-Z*.015,f.skull+f.head.r.z()*.023,.043);
        for(int j:{0,1}){
            auto& a=f.arms[j].chain;const auto& l=f.legs[j].chain;
            add(f.nape-f.chest.r.z()*.047,a.a,.053);
            add(a.a,a.m,.044);add(a.m,a.b,.035);
            add(a.b,f.arms[j].hand.at(.083,0,.005),.039);
            add(l.a,l.m,.072);add(l.m,l.b,.049);
            add(l.b,f.legs[j].foot(r.side[j].toe),.051);
        }
    }
    // If normals from two intersecting capsules oppose each other, an
    // alternating projection can remain trapped in the seam. Sweep along
    // several outward directions and choose the nearest valid exit.
    V escape(V a,V prefer,V side,double gap)const{
        V q=a;double d=outward(q,gap,2);
        if(d<.00002)return q;
        V test=q;
        if(outward(test,gap)<.00003)return q;
        V best=q;double cost=1.e6;
        for(V dir:{prefer,unit(prefer+side),unit(prefer-side),side,-side,Z,-Z,-prefer}){
            V candidate=a;
            for(int step=0;step<38;++step){
                V proxy=candidate;
                double inside=outward(proxy,gap);
                if(inside<.00001){
                    double c=length(candidate-a)+.016*(1.-dot(dir,prefer));
                    if(c<cost){best=candidate;cost=c;}
                    break;
                }
                candidate=candidate+dir*std::max(.0017,inside*.82);
                if(candidate.z<.005||length(candidate-a)>cost)break;
            }
        }
        return best;
    }
    double outward(V& p,double shell,int passes=1)const{
        double deepest=0.;
        for(int it=0;it<passes;++it){
            double shift=0;
            for(auto& e:trunk)shift=std::max(shift,e.constrain(p,shell));
            for(const auto& c:bones){
                double r=c.r+shell;
                if(p.z>std::max(c.a.z,c.b.z)+r||p.z<std::min(c.a.z,c.b.z)-r)continue;
                V off=p-nearest(c.a,c.b,p);
                double d2=dot(off,off);
                if(d2>=r*r)continue;
                double correction=r-std::sqrt(d2);
                p=p+safe(off,-Y)*correction;
                shift=std::max(shift,correction);
            }
            if(p.z<.005+shell){shift=std::max(shift,.005+shell-p.z);p.z=.005+shell;}
            deepest=std::max(deepest,shift);
            if(shift<.00002)break;
        }
        return deepest;
    }
};
// Amplitude and velocity live on local guide curves. The displayed vertices
// retain the authored asymmetric tufts, masks, and braids.
struct Locks{
    static constexpr int rows=22,back=11,fan=4,total=back+fan*2;
    static constexpr double start=1.385,dz=.0295;
    struct Anchor{int id=0,next=0,k=0;double u=0,v=0,w=0;uint32_t vertex=0;};
    struct Guide{
        array<V,rows> rest{},target{},at{},velocity{},correction{};
        array<double,rows> span{};
    };
    const BodyAsset& body;
    array<Guide,total> curves;
    vector<Anchor> free;
    vector<V> work;
    vector<array<unsigned,2>> edges;
    bool ready=false;
    int garment=-1;
    double peakPush=0,peakAfter=0,peakSpeed=0,maxRelative=0;
    int longGroups=0;
    explicit Locks(const BodyAsset& model):body(model){
        if(!model.rest.female)return;
        const auto& g=model.raw;
        vector<uint32_t> link(g.points.size());std::iota(link.begin(),link.end(),0u);
        auto root=[&](unsigned id){
            while(link[id]!=id){link[id]=link[link[id]];id=link[id];}return id;
        };
        for(size_t j=0;j<g.indices.size();j+=3){
            auto a=g.indices[j];if(a<body.hairBegin)continue;
            for(int k=1;k<3;k++)link[root(g.indices[j+k])]=root(a);
        }
        struct Bundle{V sum{};double low=9;int count=0;};
        std::map<uint32_t,Bundle> table;
        for(uint32_t i=body.hairBegin;i<g.points.size();i++){
            auto& b=table[root(i)];b.low=std::min(b.low,double(g.points[i].z));
        }
        for(uint32_t i=body.hairBegin;i<g.points.size();i++){
            auto& b=table[root(i)];V v=rgbpos(g.points[i]);
            if(v.z<b.low+.128){b.sum=b.sum+v;++b.count;}
        }
        for(auto& t:table)if(t.second.low<1.28)++longGroups;
        for(unsigned id=body.hairBegin;id<g.points.size();id++){
            const auto& bundle=table[root(id)];
            const V p=rgbpos(g.points[id]);
            if(bundle.low>1.354||p.z>=start)continue;
            const V bot=bundle.sum/bundle.count;
            bool behind=bot.y<-.022;
            int side=bot.x>0?1:0;
            double x=behind?clamp(.5+.5*p.x/.194)*(back-1):
                back+side*fan+clamp((std::abs(bot.x)*.45+std::abs(p.x)*.55-.052)/.125)*(fan-1);
            unsigned lo=unsigned(x),stop=behind?back-1:unsigned(back+side*fan+fan-1);
            double y=clamp((start-p.z)/dz,0.,double(rows-1)-1.e-6);
            free.push_back({int(lo),int(std::min(lo+1,stop)),int(y),x-lo,y-int(y),ramp(start,start-.095,p.z),id});
        }
        for(int i=0;i<total;i++)for(int k=0;k<rows;++k){
            auto& g0=curves[i];
            double z=start-k*dz,t=clamp((start-z)/.55);
            if(i<back){
                double f=double(i)/(back-1)*2.-1.;
                g0.rest[k]={f*(.100+.10*ramp(0.,.57,t)),-.099-.071*t+.038*f*f,z};
            }else{
                double v=double((i-back)%fan)/(fan-1),side=(i-back)/fan?1.:-1.;
                g0.rest[k]={side*(.068+.037*v+.057*v*ramp(0.,.28,t)),.068+.045*t-.026*v,z};
            }
            if(k>0)g0.span[k]=length(g0.rest[k]-g0.rest[k-1]);
        }
        work.resize(free.size());
        vector<int> index(g.points.size(),-1);
        for(unsigned i=0;i<free.size();++i)index[free[i].vertex]=int(i);
        for(size_t j=0;j<g.indices.size();j+=3){
            for(int k=0;k<3;k++){
                int a=index[g.indices[j+k]],b=index[g.indices[j+(k+1)%3]];
                if(a>=0&&b>=0&&a!=b)edges.push_back({unsigned(a),unsigned(b)});
            }
        }
    }
    V anchor(const Frame& p,V rest)const{
        double w=ramp(start,start-.204,rest.z);
        return mix(p.head(rest),p.chest(rest),w);
    }
    void reset(){ready=false;}
    void update(const Frame& f,Geometry& mesh,double dt,bool record=false){
        if(!body.rest.female)return;
        Barriers b(f,body.rest);b.clothing(f,garment);
        const double tick=clamp(dt*60.,.1,2.5);
        for(int i=0;i<total;i++){
            auto& g=curves[i];
            auto previous=g.at;
            g.target[0]=f.head(g.rest[0]);g.at[0]=g.target[0];
            for(int k=1;k<rows;++k){
                double t=double(k)/(rows-1);
                V v=g.rest[k]-g.rest[k-1];
                Q r=mix(f.head.r,f.chest.r,ramp(.0,.32,t));
                V tangent=r(v);
                double slope=ramp(.035,.91,-f.chest.r.y().z);
                double drop=i<back?.48+.527*slope:1.29+1.6*slope;
                V goal=safe(tangent-Z*(g.span[k]*drop*ramp(.015,.55,t)),-Z)*g.span[k];
                g.target[k]=g.target[k-1]+goal;
                // A back curtain is kept on the dorsal side even in a deep forward bend.
                V q=anchor(f,g.rest[k]);
                g.target[k]=mix(g.target[k],q,i<back?.042:.031);
                if(i<back){
                    double push=std::max(0.,dot(g.target[k]-q,f.chest.r.y())+.003-.113*ramp(.123,.83,t));
                    g.target[k]=g.target[k]-f.chest.r.y()*push;
                }else{
                    double push=std::max(0.,dot(q-g.target[k],f.chest.r.y())+.004);
                    g.target[k]=g.target[k]+f.chest.r.y()*push;
                }
                if(!ready)g.at[k]=g.target[k];
                else{
                    double stiffness=mix(.53,.153,t);
                    V d=g.velocity[k]*std::pow(.795,tick)*dt+(g.target[k]-previous[k])*std::min(.84,stiffness*tick);
                    g.at[k]=previous[k]+d;
                }
                b.outward(g.at[k],.012,1);
            }
            for(int it=0;it<6;it++){
                for(int k=1;k<rows;++k){
                    V d=g.at[k]-g.at[k-1];double len=length(d);
                    if(len>.000001){
                        V correction=d*((len-g.span[k])/len);
                        double a=k==1?1.:.68;
                        g.at[k]=g.at[k]-a*correction;
                        if(k!=1)g.at[k-1]=g.at[k-1]+(1.-a)*correction;
                    }
                    if(k<rows-1&&it%2==1)g.at[k]=mix(g.at[k],(g.at[k+1]+g.at[k-1])*.5,.25);
                    b.outward(g.at[k],.011);
                }
            }
            for(int k=0;k<rows;k++){
                V base=anchor(f,g.rest[k]);
                double reach=.014+(i<back?.235:.317)*double(k)/rows;
                V delta=clampLength(g.at[k]-base,reach);
                g.at[k]=base+delta;
                g.velocity[k]=ready?clampLength((g.at[k]-previous[k])/dt,2.55):V{};
                g.correction[k]=delta;
            }
        }
        for(unsigned i=0;i<free.size();++i){
            const auto& c=free[i];
            auto take=[&](int idx){auto& g=curves[idx];return mix(g.correction[c.k],g.correction[c.k+1],c.v);};
            V p=anchor(f,rgbpos(body.raw.points[c.vertex]))+mix(take(c.id),take(c.next),c.u)*c.w;
            if(garment>=0&&c.id<back){
                V offset=f.chest.r.inverse()(p-f.nape);
                double down=-offset.z;
                double d=garment==2?.196:garment==1?.153:.129;
                double range=ramp(.008,.12,down)*ramp(.554,.333,down);
                double depth=(d-.043*std::min(1.,square(offset.x/.18)))*range;
                double move=std::max(0.,offset.y+depth)*c.w;
                p=p-f.chest.r.y()*move;
            }
            work[i]=p;
            V fixed=p;
            double correction=b.outward(fixed,.005,3);
            if(record)peakPush=std::max(peakPush,correction);
            work[i]=mix(p,fixed,c.w);
        }
        // Keep neighboring leaf tips joined. Preserve the authored rest distances.
        for(int loop=0;loop<3;loop++){
            for(auto ab:edges){
                auto a=ab[0],q=ab[1];const auto& i=free[a];const auto& j=free[q];
                V d=work[q]-work[a];double l=length(d),l0=length(rgbpos(body.raw.points[i.vertex])-rgbpos(body.raw.points[j.vertex]));
                if(l>l0*1.1+.00048){
                    V shift=d*((l-l0*1.055)/l*.38);
                    work[q]=work[q]-shift*j.w;work[a]=work[a]+shift*i.w;
                }
            }
            for(unsigned i=0;i<free.size();++i){
                const auto& c=free[i];V q=work[i];b.outward(q,.003,loop==2?4:1);
                work[i]=mix(work[i],q,c.w);
            }
        }
        for(unsigned i=0;i<free.size();++i){
            auto& c=free[i];auto& out=mesh.points[c.vertex];V q=work[i];
            if(c.w>.985){
                V ref=c.id<back?-f.chest.r.y():f.chest.r.y();
                V side=f.chest.r.x()*(body.raw.points[c.vertex].x>0?1.:-1.);
                work[i]=b.escape(work[i],ref,side,.0015);
                q=work[i];
                if(record)peakAfter=std::max(peakAfter,b.outward(q,0.));
            }
            position(out,work[i]);
            if(c.w>.001)setNormal(out,mix(f.head.r,f.chest.r,ramp(1.385,1.181,body.raw.points[c.vertex].z))(normal(body.raw.points[c.vertex])));
        }
        // A compressed tuft can touch the floor even when the skull is clear.
        for(unsigned i=unsigned(body.hairBegin);i<mesh.points.size();++i){
            auto& vertex=mesh.points[i];vertex.z=std::max(.0015f,vertex.z);
        }
        ready=true;
    }
};
}
