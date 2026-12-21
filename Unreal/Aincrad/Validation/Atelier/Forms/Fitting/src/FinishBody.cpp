#include "BodyAsset.h"
#include <unordered_map>
// Only the neutral Body primitive is refined. The shared neck ring, entire
// head, skinned hair, rest skeleton and authored face channels are immutable.
namespace rehearsal {
using TriIndex=std::array<unsigned,3>;
struct SurfaceVertex {V p,n;Influence w;};
struct BodyFinish{
    vector<SurfaceVertex> verts;
    vector<TriIndex> faces;
    std::unordered_map<uint64_t,unsigned> edges;
    bool female;
    explicit BodyFinish(const BodyAsset& asset):female(asset.rest.female){
        for(unsigned i=0;i<asset.skinEnd;i++){
            auto& v=asset.raw.points[i];verts.push_back({rgbpos(v),normal(v),asset.binding[i]});
        }
        auto& T=asset.raw.indices;
        for(size_t i=0;i<T.size();i+=3)if(T[i]<asset.skinEnd)faces.push_back({T[i],T[i+1],T[i+2]});
    }
    static Influence midpoint(const Influence& a,const Influence& b){
        std::map<unsigned,double> w;
        for(auto v:{a,b})for(int i=0;i<4;++i)if(v.wt[i]>.0000001)w[v.id[i]]+=v.wt[i]*.5;
        vector<std::pair<double,unsigned>> sorted;
        for(auto [id,wt]:w)sorted.push_back({wt,id});
        std::sort(sorted.rbegin(),sorted.rend());Influence out;double sum=0.;
        unsigned count=std::min<size_t>(4,sorted.size());
        for(unsigned i=0;i<count;i++){out.id[i]=sorted[i].second;sum+=sorted[i].first;}
        for(unsigned i=0;i<count;i++)out.wt[i]=float(sorted[i].first/sum);
        return out;
    }
    double density(V p)const{
        const double x=std::abs(p.x);
        if(x<(female?.145:.151)&&p.z>(female?.994:.927)&&p.z<(female?1.233:1.305)){
            if(p.y>.015)return female?.007:.0055;
            return .010;
        }
        double scale=female?1.:1.033;
        if(std::abs(p.z-.46*scale)<.091&&x<.14)return .011;
        if(std::abs(p.z-1.255*scale)<.057&&std::abs(x-(female?.322:.385))<.074)return .0076;
        if(p.z>1.20&&x>(female?.52:.62))return .0057;
        return 9.;
    }
    unsigned split(unsigned a,unsigned b){
        auto left=verts[a],right=verts[b];
        V p=(left.p+right.p)*.5,delta=right.p-left.p;
        double d=length(delta);
        if(d<density(p))return unsigned(-1);
        uint64_t key=uint64_t(std::min(a,b))<<32|std::max(a,b);
        if(auto it=edges.find(key);it!=edges.end())return it->second;
        // A pair of endpoint tangent planes provides a curved midpoint on a
        // coarse cage without breaking the shared edge in the opposite face.
        V n=unit(left.n+right.n);
        double bulge=clamp(dot(delta,right.n-left.n)*.117,-.12*d,.12*d);
        V v=p+n*bulge;
        unsigned id=unsigned(verts.size());edges.emplace(key,id);
        verts.push_back({v,n,midpoint(left.w,right.w)});return id;
    }
    void refine(){
        for(int it=0;it<5;it++){
            edges.clear();
            vector<TriIndex> out;out.reserve(faces.size()*2);
            auto add=[&](unsigned a,unsigned b,unsigned c){out.push_back({a,b,c});};
            for(auto f:faces){
                TriIndex m;int n=0;
                for(int i=0;i<3;i++){m[i]=split(f[i],f[(i+1)%3]);if(m[i]!=unsigned(-1))++n;}
                if(!n){out.push_back(f);continue;}
                if(n==3){
                    for(int i=0;i<3;i++)add(f[i],m[i],m[(i+2)%3]);
                    add(m[0],m[1],m[2]);continue;
                }
                int k=0;while((m[k]!=unsigned(-1))!=(n==1))++k;
                unsigned a=f[k],b=f[(k+1)%3],c=f[(k+2)%3];
                if(n==1){add(a,m[k],c);add(m[k],b,c);}
                else{
                    unsigned x=m[(k+1)%3],y=m[(k+2)%3];
                    add(c,y,x);
                    if(length(verts[a].p-verts[x].p)<length(verts[b].p-verts[y].p)){
                        add(a,b,x);add(a,x,y);
                    }else{add(a,b,y);add(b,x,y);}
                }
            }
            faces.swap(out);if(edges.empty())break;
        }
    }
    static V abdomen(V p){
        const double x=std::abs(p.x),y=p.y,z=p.z;
        if(z<.871||z>1.306||x>.167)return p;
        const double overall=ramp(.89,.959,z)*ramp(1.302,1.252,z)*ramp(.165,.115,x);
        const double frontal=ramp(.002,.050,y)*overall;
        const double width=.041+.018*ramp(.961,1.16,z);
        const double flank=ramp(.045,.111,x);
        // Retain a continuous oblique line between the lower ribs and the iliac crest.
        p.x+=p.x*(.047*bell(z,1.083,.087)-.032*bell(z,.977,.061))*overall;
        p.y-=.0043*bell(z,1.07,.095)*ramp(-.006,-.052,y)*overall;
        p.y+=.003*bell(z,1.058,.064)*frontal;
        const double between=ramp(.92,.995,z)*ramp(1.188,1.13,z);
        const double navel=bell(x,0.,.011)*bell(z,1.029,.011);
        double relief=0.;
        const double bands[]={1.003,1.057,1.097,1.136};
        const double heights[]={.0048,.0066,.0079,.0072};
        for(int i=0;i<4;i++){
            double h=bands[i]-(i==0?.0044:.0092)*square(x/.067)+.0021*std::tanh(p.x/.017);
            double bulge=bell(x,width*.51,width*.435);
            double line=bell(z,h,i==0?.041:.025);
            relief+=heights[i]*bulge*line;
        }
        for(double h:{1.033,1.077,1.118,1.154}){
            double fold=h-(.005+.003*std::sin(h*80))*square(x/.062)+p.x*.051;
            relief-=.00155*bell(z,fold,.0067)*ramp(.065,.027,x)*ramp(.001,.014,x);
        }
        relief-=between*(.0016*bell(x,0.,.0052)+.00335*bell(x,width,.010));
        relief+=.003*bell(x,width+.019,.020)*bell(z,1.073,.102);
        relief-=.0019*bell(z,.953+x*.685,.0125)*ramp(.023,.063,x)*ramp(.117,.089,x);
        relief+=.0022*bell(z,.966+x*.655,.021)*ramp(.017,.067,x)*ramp(.135,.103,x);
        relief+=.0021*flank*bell(z,1.165,.068);
        relief+=.0049*bell(x,.059,.047)*bell(z,1.212-.02*x/.11,.035);
        relief-=.0019*bell(z,1.155+x*.074,.0063)*ramp(.123,.085,x)*ramp(.006,.036,x);
        p.y+=frontal*relief*(1.-.76*navel);
        p.y+=frontal*(.0022*bell(x,0.,.014)*bell(z,1.029,.006)-.0025*bell(z,1.166,.037));
        p.y-=frontal*.009*ramp(1.124,1.194,z)*ramp(1.283,1.237,z)*ramp(.133,.074,x);
        // The clavicular and sternal fans converge at the anterior axillary
        // fold. A shallow trough separates the two sides.
        const double t=clamp(x/.119);
        const double upper=1.278+.016*t-.009*bell(t,.04,.18);
        const double lower=1.163+.017*std::pow(t,2.4)+.010*bell(t,0.,.22);
        const double panel=ramp(lower-.016,lower+.035,z)*ramp(upper+.012,upper-.032,z);
        const double projection=ramp(-.009,.041,y)*ramp(.16,.115,x);
        const double border=ramp(-.006,.037,x)*ramp(.141,.089,x);
        const double mass=(.0077+.0047*bell(z,lower+.032,.036))*border*panel;
        const double channel=.00165*bell(x,0.,.008)*ramp(1.147,1.183,z)*ramp(1.286,1.235,z);
        const double fold=.00125*bell(z,lower,.0095)*ramp(.008,.041,x)*ramp(.114,.091,x);
        const double clavicle=.0031*bell(z,upper-.007,.011)*ramp(.0,.047,x);
        const double tendon=.0042*bell(z,1.195+.051*t,.021)*bell(x,.11,.037);
        p.y+=projection*(mass-channel-fold+clavicle+tendon);
        return p;
    }
    static V ribcage(V p){
        // Untextured adult fitting model; maintain a continuous smooth surface.
        double x=std::abs(p.x),z=p.z,y=p.y;
        if(z<1.05||z>1.246||x>.134)return p;
        double plane=ramp(.015,.060,y)*ramp(.131,.102,x)*ramp(1.052,1.098,z)*ramp(1.246,1.2,z);
        double load=bell(x,.052,.040)*bell(z,1.145,.046);
        p.y+=plane*(.0135*load-.0022*bell(z,1.095,.012)*bell(x,.053,.05)-.002*bell(x,0.,.015)*bell(z,1.142,.047));
        p.z-=plane*.0025*load;
        return p;
    }
    void finish(){
        refine();
        vector<V> acc(verts.size());vector<unsigned> count(verts.size());
        for(int pass=0;pass<3;pass++){
            std::fill(acc.begin(),acc.end(),V{});std::fill(count.begin(),count.end(),0);
            for(auto t:faces)for(int k=0;k<3;++k){
                unsigned i=t[k],j=t[(k+1)%3];acc[i]=acc[i]+verts[j].p;count[i]++;
            }
            for(unsigned i=0;i<verts.size();++i){
                auto& a=verts[i];if(!count[i]||density(a.p)>.012)continue;
                V d=acc[i]/count[i]-a.p;
                double amount=std::abs(a.p.x)>.29?.075:.23;
                a.p=a.p+(d*.74+a.n*(dot(a.n,d)*.26))*amount;
            }
        }
        for(auto& a:verts)a.p=female?ribcage(a.p):abdomen(a.p);
        std::fill(acc.begin(),acc.end(),V{});
        for(auto t:faces){
            V a=verts[t[0]].p,b=verts[t[1]].p,c=verts[t[2]].p;
            V n=cross(b-a,c-a);ok(length(n)>1.e-12,"collapsed rest triangle");
            for(int k=0;k<3;++k){
                V u=verts[t[(k+1)%3]].p-verts[t[k]].p,v=verts[t[(k+2)%3]].p-verts[t[k]].p;
                acc[t[k]]=acc[t[k]]+unit(n)*angle(u,v);
            }
        }
        for(unsigned i=0;i<verts.size();++i)if(density(verts[i].p)<1.||(std::abs(verts[i].p.x)<.161&&verts[i].p.z<1.274&&verts[i].p.z>.9))
            verts[i].n=safe(acc[i],verts[i].n);
    }
    void write(const string& f){
        std::ofstream out(f,std::ios::binary);
        auto send=[&](const auto& a){out.write(reinterpret_cast<const char*>(&a),sizeof(a));};
        send(uint32_t(verts.size()));send(uint32_t(faces.size()));
        for(auto v:verts){
            for(V p:{v.p,v.n}){
                send(float(-p.x));send(float(p.z));send(float(p.y));
            }
            for(auto j:v.w.id)send(uint16_t(j));
            for(auto x:v.w.wt)send(float(x));
        }
        for(auto t:faces)for(auto i:t)send(uint16_t(i));
        ok(bool(out)&&verts.size()<65535,"body export");
    }
};
}
int main(int argc,char**argv)try{
    using namespace rehearsal;ok(argc==2,"name");
    BodyAsset a(argv[1]);
    BodyFinish b(a);b.finish();
    b.write("../build/"+string(argv[1])+".body");
    std::cerr<<a.skinEnd<<" -> "<<b.verts.size()<<" points, "<<b.faces.size()<<" triangles\n";
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 2;}
