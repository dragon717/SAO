#include "Play/Plants.h"
#include "Play/Draw.h"
#include "Spatial/Finish.h"
#include <map>
#include <fstream>
#include <cstdio>
using namespace ain;
using namespace ain::play;
using namespace ain::play::region_file;
namespace {
using Key=std::array<int,5>;
struct Batch {std::vector<Paint> mesh;std::vector<Facet> physics;};
std::map<Key,Batch> bins;
Point point(V p){return {float(p.x),float(p.y),float(p.z)};}
Key key(Kind k,V pos,double size){
    return {int(k),int(std::floor(pos.x/size)),int(std::floor(pos.y/size)),int(std::floor(pos.z/size)),int(size)};
}
void add(const Tri& t,Kind kind,int shade,double metres){
    V p=(t.a+t.b+t.c)/3.;
    bins[key(kind,p,metres)].mesh.push_back({point(t.a-origin),point(t.b-origin),point(t.c-origin),float(t.tone),shade});
}
plants::Placements placements;
std::vector<unsigned char> replacements(const Part& part,V offset,bool enabled){
    if(!enabled || part.plants.empty())return {};
    std::vector<unsigned char> skip(part.tris.size());
    size_t previous=0,clump=0;
    for(const auto& r:part.plants){
        if(r.first<previous || r.first>=r.end || r.end>skip.size())throw std::runtime_error("Invalid plant span");
        previous=r.end;
        std::fill(skip.begin()+r.first,skip.begin()+r.end,1);
        V p=r.position-offset;
        // One textured clump replaces several single blades. Keep more along the near path.
        if(r.species==2 && clump++%(length(p)<9.?2:5))continue;
        placements.items.push_back({p,r.height,r.yaw,r.species});
    }
    return skip;
}
void collect(bool replace){
    World w;build(w);
    for(auto ref:w.faces){
        const Tri& t=w.parts[ref.part].tris[ref.index];
        double span=std::max({length(t.a-t.b),length(t.b-t.c),length(t.a-t.c)});
        double size=span>700.?20000.:span>42.?256.:span>9.?96.:12.;
        bins[key(Solid,(t.a+t.b+t.c)/3.,size)].physics.push_back({t.a,t.b,t.c});
    }
    for(const auto& part:w.parts){
        auto& n=part.name;
        if((part.floor!=1 && part.floor!=2) || n.find("Basal.")==0 || n.find("Shell.")==0)continue;
        auto skip=replacements(part,origin,replace);
        for(size_t j=0;j<part.tris.size();j++){
            if(!skip.empty() && skip[j])continue;
            const auto& t=part.tris[j];
            V p=(t.a+t.b+t.c)/3.;
            int shade=int(finishOf(part,t));
            if(n=="F01.Terrain" && inPond(p-origin))shade=5;
            double area=length(cross(t.b-t.a,t.c-t.a))*.5;
            if(n=="F01.Plate" || n=="F02.Plate"){
                // Keep the upper stair opening, rim and walking side. Omit the
                // ceiling from below as in FieldPawn's open-sky composition.
                if(n=="F02.Plate" && cross(t.b-t.a,t.c-t.a).z<0)continue;
                bins[{Slab,part.floor,0,0}].mesh.push_back({point(t.a-origin),point(t.b-origin),point(t.c-origin),float(t.tone),shade});
            }else if(n=="F01.Terrain" || n=="F01.Lake" || n=="F01.Ascension" || n=="F02.StairLanding")
                add(t,Ground,shade,n=="F01.Ascension"?16.:256.);
            else if(area>16.)add(t,Skyline,shade,1024.);
            else if(area>.32)add(t,Structure,shade,48.);
            else add(t,Detail,shade,12.);
        }
    }
    Model g;scenery(g);
    for(auto& part:g.w.parts){
        auto skip=replacements(part,{},replace);
        int i=0;
        size_t runEnd=0,runStart=0;
        for(size_t j=0;j<part.tris.size();j++){
            if(!skip.empty() && skip[j])continue;
            auto t=part.tris[j];
            if(j==runEnd){
                runStart=j;
                do {++runEnd;} while(runEnd<part.tris.size() && part.tris[runEnd].tone==t.tone);
            }
            bool grass=part.name=="NorthFields.Bracken";
            if(!replace && grass && ((i++/9)%3!=0) && t.a.y>8.)continue;
            bool leaf=part.name=="NorthFields.Windbreak" && runEnd-runStart==3;
            t.a=t.a+origin;t.b=t.b+origin;t.c=t.c+origin;
            add(t,grass?Grass:leaf?Leaves:Detail,int(t.tone),grass?2.:leaf?6.:16.);
        }
    }
}
template<class T> void append(std::ofstream& out,std::vector<RegionPage>& pages,Kind k,const std::vector<T>& src){
    for(size_t start=0;start<src.size();start+=capacity){
        RegionPage p;p.kind=k;p.offset=uint64_t(out.tellp());
        p.count=uint32_t(std::min<size_t>(capacity,src.size()-start));
        for(size_t j=start;j<start+p.count;j++){
            auto f=src[j];
            for(auto a:{f.a,f.b,f.c}){
                if constexpr(std::is_same_v<T,Paint>)p.box.extend(a.vec()+origin);
                else p.box.extend(a);
            }
        }
        p.checksum=digest(src.data()+start,sizeof(T)*p.count);
        out.write(reinterpret_cast<const char*>(src.data()+start),sizeof(T)*p.count);
        pages.push_back(p);
    }
}
}
int main(int argc,char** argv){
    if(argc!=2 && argc!=3)return 2;
    if(argc==3 && std::string(argv[1])==argv[2])return 2;
    collect(argc==3);
    if(argc==3){
        plants::PlantHeader ph;
        ph.count=uint32_t(placements.items.size());
        size_t bytes=ph.count*sizeof(plants::Placement);
        ph.checksum=digest(placements.items.data(),bytes);
        std::ofstream plantsOut(argv[2],std::ios::binary);
        plantsOut.exceptions(std::ios::badbit|std::ios::failbit);
        plantsOut.write(reinterpret_cast<const char*>(&ph),sizeof(ph));
        plantsOut.write(reinterpret_cast<const char*>(placements.items.data()),bytes);
        plantsOut.close();
        printf("%u plants\n",ph.count);
    }
    // Merge sparse neighbouring bins. Keep dense pages spatially narrow.
    std::map<Key,Batch> packed;
    for(auto& entry:bins){
        auto id=entry.first;
        auto& source=entry.second;
        if(source.mesh.size()+source.physics.size()<80 && id[4]>0 && id[4]<=96){
            for(int j=1;j<4;j++)id[j]=int(std::floor(id[j]/4.));
            id[4]*=-4;
        }
        auto& dest=packed[id];
        dest.mesh.insert(dest.mesh.end(),source.mesh.begin(),source.mesh.end());
        dest.physics.insert(dest.physics.end(),source.physics.begin(),source.physics.end());
    }
    bins.swap(packed);packed.clear();
    Header h;
    for(auto& entry:bins){
        size_t n=entry.second.physics.size()+entry.second.mesh.size();
        h.count+=uint32_t((n+capacity-1)/capacity);
    }
    std::ofstream out(argv[1],std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.seekp(sizeof(h)+sizeof(RegionPage)*h.count);
    std::vector<RegionPage> pages;
    for(auto& entry:bins){
        auto k=Kind(entry.first[0]);
        append(out,pages,k,entry.second.physics);
        append(out,pages,k,entry.second.mesh);
    }
    if(pages.size()!=h.count)return 3;
    h.bytes=uint64_t(out.tellp());
    h.checksum=digest(pages.data(),sizeof(RegionPage)*h.count);
    out.seekp(0);
    out.write(reinterpret_cast<const char*>(&h),sizeof(h));
    out.write(reinterpret_cast<const char*>(pages.data()),sizeof(RegionPage)*h.count);
    out.close();
    printf("%u pages, %llu bytes\n",h.count,(unsigned long long)h.bytes);
}
