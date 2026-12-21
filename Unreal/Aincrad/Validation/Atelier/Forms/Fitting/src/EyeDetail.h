#pragma once
// Trace the authored opacity contours in UV space. New rim vertices carry
// the same blendshape deltas as the underlying lashes, even during a blink.
namespace rehearsal {
using EyeShapes=std::array<std::vector<FaceDelta>,4>;
struct EyeDetail {
    Geometry& g;
    EyeShapes* curves;
    std::map<int,Mask> masks;
    using Delta=std::array<V,4>;
    std::map<unsigned,Delta> movements;
    struct Facet {V a,b,c;};
    std::vector<Facet> eyelid;
    double surfaceY(V p)const{
        double y=.036;
        for(const auto& f:eyelid){
            if(p.x<std::min({f.a.x,f.b.x,f.c.x}) || p.x>std::max({f.a.x,f.b.x,f.c.x}))continue;
            V ab=f.b-f.a,ac=f.c-f.a,ap=p-f.a;
            double d=ab.x*ac.z-ab.z*ac.x;
            if(std::abs(d)<1.e-13)continue;
            double u=(ap.x*ac.z-ap.z*ac.x)/d,v=(ab.x*ap.z-ab.z*ap.x)/d;
            if(u>=-.0001 && v>=-.0001 && u+v<=1.0001)y=std::max(y,f.a.y+u*ab.y+v*ac.y);
        }
        return y;
    }
    struct Sample {
        V p,n;
        double u,v;
        Delta d{};
        Sample mixWith(const Sample& to,double t)const{
            Sample s{mix(p,to.p,t),mix(n,to.n,t),u+(to.u-u)*t,v+(to.v-v)*t};
            for(int k=0;k<4;++k)s.d[k]=mix(d[k],to.d[k],t);
            return s;
        }
    };
    Sample point(unsigned id){
        auto& v=g.points[id];return {rgbpos(v),normal(v),v.u,v.v,movements[id]};
    }
    unsigned vertex(const Sample& s,int part,unsigned rgb,double gloss=.59){
        unsigned id=unsigned(g.points.size());V n=safe(s.n,Y);
        g.points.push_back({float(s.p.x),float(s.p.y),float(s.p.z),.6f,float(n.x),float(n.y),float(n.z),
            float(gloss),float(s.u),float(s.v),float(part),float(rgb)});
        if(curves)for(int k=0;k<4;++k)if(dot(s.d[k],s.d[k])>1.e-14)(*curves)[k].push_back({id,s.d[k]});
        return id;
    }
    double alpha(const Sample& s,int part){
        const Mask& m=masks.at(part);
        const double x=s.u*m.width-.5,y=s.v*m.height-.5;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const double u=x-i,v=y-j;
        auto a=[&](int l,int h){
            return double(m.value((i+l+.5)/m.width,(j+h+.5)/m.height,0));
        };
        return (a(0,0)*(1.-u)+a(1,0)*u)*(1.-v)+(a(0,1)*(1.-u)+a(1,1)*u)*v-104.;
    }
    void cut(const Sample& a,const Sample& b,const Sample& c,int part,int level=0){
        std::array<Sample,3> edge{a,b,c};
        double value[3]={alpha(a,part),alpha(b,part),alpha(c,part)};
        const bool inside=std::min({value[0],value[1],value[2]})>=0;
        const double span=std::max({length(b.p-a.p),length(c.p-b.p),length(a.p-c.p)});
        if(!inside && span>.00039 && level<5){
            auto ab=a.mixWith(b,.5),bc=b.mixWith(c,.5),ca=c.mixWith(a,.5);
            if(level>=2 && std::max({value[0],value[1],value[2],alpha(ab,part),alpha(bc,part),alpha(ca,part),
                    alpha(ab.mixWith(c,1./3.),part)})<0)return;
            cut(a,ab,ca,part,level+1);cut(ab,b,bc,part,level+1);
            cut(ca,bc,c,part,level+1);cut(ab,bc,ca,part,level+1);return;
        }
        unsigned loop[5];int n=0;
        const unsigned color=part==101?(female?0x763e29:0x221e23):(female?0x371f21:0x11131c);
        auto emit=[&](Sample s){
            if(part!=101){
                // Lift the lash line towards the outside of the rounded lid.
                // The original painted strips lie inside it at the canthi.
                s.p=s.p+unit(V{s.p.x*14.,1.,0.})*.00018;
                if(curves){
                    V rest=s.p+s.d[0];
                    double u=clamp((std::abs(rest.x)-.0135)/.043);
                    double thickness=clamp((s.v-.18)/.49)-.5;
                    rest.z=(female?1.3901:1.4402)+.0012*square(2.*u-1.)+.0037*std::pow(u,5.)
                        +thickness*(.00035+.00168*std::sin(pi*u));
                    rest.y=surfaceY(rest)+.00055;
                    s.d[0]=rest-s.p;
                }
            }
            loop[n++]=vertex(s,180+part%100,color);
        };
        for(int k=0;k<3;++k){
            int j=(k+1)%3;
            if(value[k]>=0)emit(edge[k]);
            if((value[k]>=0)!=(value[j]>=0))emit(edge[k].mixWith(edge[j],value[k]/(value[k]-value[j])));
        }
        for(int k=2;k<n;++k)g.indices.insert(g.indices.end(),{loop[0],loop[k-1],loop[k]});
    }
    bool female;
    static unsigned tint(unsigned a,unsigned b,double u){
        unsigned result=0;
        for(int n:{0,8,16}){
            double aa=(a>>n)&255u,bb=(b>>n)&255u;
            result|=unsigned(std::round(aa+(bb-aa)*clamp(u)))<<n;
        }
        return result;
    }
    // UVs on the two original eye surfaces preserve the projected aperture,
    // lid occlusion, curvature and parallax. No head-locked sprites.
    void iris(const vector<unsigned>& triangles,int side){
        if(triangles.empty())return;
        auto at=[&](double x,double y){
            const double u=.497+.155*x,v=.493+.207*y;
            double best=-1.e6;Sample result{};
            for(size_t i=0;i<triangles.size();i+=3){
                auto& a=g.points[triangles[i]];auto& b=g.points[triangles[i+1]];auto& c=g.points[triangles[i+2]];
                double d=(b.u-a.u)*(c.v-a.v)-(c.u-a.u)*(b.v-a.v);
                if(std::abs(d)<1.e-10)continue;
                double b1=((u-a.u)*(c.v-a.v)-(v-a.v)*(c.u-a.u))/d;
                double b2=((b.u-a.u)*(v-a.v)-(b.v-a.v)*(u-a.u))/d,b0=1.-b1-b2;
                const double inner=std::min({b0,b1,b2});
                if(inner<=best)continue;
                best=inner;
                result.p=rgbpos(a)*b0+rgbpos(b)*b1+rgbpos(c)*b2;
                result.n=normal(a)*b0+normal(b)*b1+normal(c)*b2;
                result.u=x;result.v=y;
                if(inner>=-.00001)break;
            }
            result.p.y+=.00031+.00060*std::max(.0,1.-x*x-y*y);
            return result;
        };
        auto color=[&](double r,double ang){
            const auto root=female?0x412127u:0x151c30u;
            const auto amber=female?0xffb75eu:0x87bad9u;
            if(r<.397)return unsigned(female?0x1e101bu:0x080d19u);
            const double fibre=.044*std::sin(21*ang+1.1*r)+.036*std::cos(35*ang-r);
            double light=clamp(.49-.40*std::sin(ang)+fibre+.09*std::sin(3.*ang));
            auto hue=tint(root,amber,light);
            if(r<.51)hue=tint(hue,female?0xffbb69:0xafd7ef,.22*(.55-.45*std::sin(ang)));
            if(r>.665 && r<.85)hue=tint(hue,female?0xffd575:0xabe4ff,.32*std::pow(std::max(0.,-std::sin(ang+.19)),5.));
            if(r>.86)hue=tint(hue,female?0x241323:0x10131f,(r-.86)/.105);
            return hue;
        };
        constexpr int count=72;
        unsigned prior[count]{},ring[count]{};
        int k=0;
        for(double radius:{.0,.312,.393,.414,.49,.61,.755,.86,.925,.97,1.}){
            for(int j=0;j<count;++j){
                const double ang=j*2*ain::pi/count;
                ring[j]=vertex(at(radius*std::cos(ang),radius*std::sin(ang)),190+side,color(radius,ang),.26);
            }
            if(k++)for(int j=0;j<count;++j){
                int q=(j+1)%count;
                if(k>2)g.indices.insert(g.indices.end(),{prior[j],ring[j],prior[q]});
                g.indices.insert(g.indices.end(),{prior[q],ring[j],ring[q]});
            }
            std::copy_n(ring,count,prior);
        }
        auto catchLight=[&](double x,double y,double rx,double ry,unsigned color0){
            unsigned center=0,previous=0;
            for(int i=-1;i<=24;++i){
                double angle=2.*ain::pi*i/24.;
                Sample s=i<0?at(x,y):at(x+rx*std::cos(angle),y+ry*std::sin(angle));
                s.p.y+=.00041;
                auto v=vertex(s,192+side,color0,.19);
                if(i<0)center=v;
                if(i>0)g.indices.insert(g.indices.end(),{center,previous,v});
                previous=v;
            }
        };
        catchLight(-.312,.297,.189,.139,0xfffcf2);
        catchLight(.398,-.398,.081,.069,0xf0fbff);
        catchLight(-.114,.47,.046,.041,0xd5f2ff);
    }
    EyeDetail(Geometry& geometry,bool lady,EyeShapes* shapes=nullptr):g(geometry),curves(shapes),female(lady){
        if(curves)for(int k=0;k<4;++k)for(const auto& delta:(*curves)[k])movements[delta.id][k]=delta.d;
        for(int k:{101,104,105,106})ok(masks[k].load(k),"eye detail mask");
        vector<unsigned> source;source.swap(g.indices);g.indices.reserve(source.size()+36000);
        vector<unsigned> irisIds[2];
        if(curves){
            auto closed=[&](unsigned id){return rgbpos(g.points[id])+movements[id][0];};
            for(size_t i=0;i<source.size();i+=3){
                if(int(g.points[source[i]].m)!=100)continue;
                Facet f{closed(source[i]),closed(source[i+1]),closed(source[i+2])};
                if(f.a.y>.015 && std::abs(f.a.z-(lady?1.39:1.44))<.042)eyelid.push_back(f);
            }
        }
        for(size_t i=0;i<source.size();i+=3){
            auto a=source[i],b=source[i+1],c=source[i+2];
            int m=int(g.points[a].m+.5f);
            if(m==101 || (m>=104&&m<=106))cut(point(a),point(b),point(c),m);
            else if(m==108 || m==109)irisIds[m-108].insert(irisIds[m-108].end(),{a,b,c});
            else{
                if(m==103 || m==110)for(auto id:{a,b,c})g.points[id].extra=float(m==103?0x7a3b3c:0x4a202c);
                if(m==107)for(auto id:{a,b,c}){g.points[id].extra=float(0xe5e4e4);g.points[id].pad=.29f;}
                g.indices.insert(g.indices.end(),{a,b,c});
            }
        }
        iris(irisIds[0],0);iris(irisIds[1],1);
        if(curves)for(double signX:{-1.,1.}){
            unsigned previous=0;
            for(int step=0;step<=64;++step){
                double t=step/64.;
                const double halfWidth=.00012+.00085*std::pow(std::sin(pi*t),.7);
                unsigned first=unsigned(g.points.size());
                for(double k:{-1.,1.}){
                    double z=(lady?1.3901:1.4402)+.0012*square(2.*t-1.)+.0037*std::pow(t,5.);
                    V q{signX*(.0135+.043*t),0,z+halfWidth*k};
                    q.y=surfaceY(q)+.0012;
                    Sample s{q,unit(V{q.x*13,1.,0}),t,k};
                    s.p.y-=.009;s.d[0].y=.009;
                    vertex(s,187,lady?0x371f21:0x11131c);
                }
                if(step)g.indices.insert(g.indices.end(),{previous,previous+1,first,first,previous+1,first+1});
                previous=first;
            }
        }
    }
};
}
