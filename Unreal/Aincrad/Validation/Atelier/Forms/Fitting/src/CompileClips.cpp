#include "Convert.h"
#include "CookBank.h"
#include "MappedBank.h"
#include <chrono>
using namespace rehearsal;
namespace mc=ain::motion::cook;
using mc::require;
template<class T>T readOne(std::istream& f){T x;require(f.read((char*)&x,sizeof(x)).good(),"source truncated");return x;}
static Xform source(std::istream& f){
    auto a=readOne<std::array<float,7>>(f);
    return {Q{a[6],{-a[3],a[5],a[4]}}.normalized(),{-a[0],a[2],a[1]}};
}
int main(int argc,char**argv)try{
    require(argc>2,"usage: CompileClips out.acm name ...");
    vector<mo::wire::Bone> joints;
    vector<mc::Take> list;
    size_t rawBytes=0;
    for(int n=2;n<argc;++n){
        std::string name=argv[n];std::ifstream file("clips/"+name+".bin",std::ios::binary);
        auto h=readOne<array<int,4>>(file);require(h[0]==0x36584246&&h[1]==65&&h[2]>1&&h[2]<5000&&h[3]==60,"source format");
        mc::Take clip;clip.id=n-2;clip.name=name;
        vector<Xform> f(h[1]);
        for(int j=0;j<h[1];j++){
            mo::wire::Bone b;
            b.parent=readOne<int>(file);
            auto len=readOne<int>(file);
            require(b.parent<j&&b.parent>=-1&&len>0&&len<32,"rig format");
            file.read(b.tag,len);f[j]=source(file);
            b.rest=packed(b.parent<0?f[j]:f[b.parent].inverse()*f[j]);
            if(n==2)joints.push_back(b);
            else require(joints[j].parent==b.parent&&std::string(joints[j].tag)==b.tag,"different skeleton");
        }
        for(int k=0;k<h[2];++k)for(int j=0;j<h[1];j++){
            f[j]=source(file);
            const int id=joints[j].parent;
            clip.data.push_back(packed(id<0?f[j]:f[id].inverse()*f[j]));
        }
        rawBytes+=clip.data.size()*sizeof(mo::Transform);
        list.push_back(std::move(clip));
    }
    auto bytes=mc::assemble(joints,list);mc::store(argv[1],bytes);
    bool quiet=std::getenv("FAST_ONLY")!=nullptr;
    mo::MappedBank f;require(f.open(argv[1]),"map");
    const auto& bank=f.view();int nj=int(bank.joints());
    vector<mo::Transform> o(nj);
    vector<Xform> a(nj),b(nj);
    for(unsigned c=0;c<bank.clips();++c){
        auto sample=bank.find(c);
        double wp=0,wr=0,hand=0,tip=0;
        auto&e=sample.clip;
        for(unsigned n=0;n<e.frames;++n){
           require(sample.sample(n/double(e.hz),o.data(),nj),"sample");
           for(int j=0;j<nj;j++){
               auto& joint=joints[j];int p=joint.parent;
               auto src=unpack(list[c].data[n*nj+j]),dst=unpack(o[j]);
               a[j]=p<0?src:a[p]*src;b[j]=p<0?dst:b[p]*dst;
               auto err=length(a[j].p-b[j].p)*1000;
               wp=std::max(wp,err);
               wr=std::max(wr,turnAngle(a[j].r,b[j].r)/deg);
               if(strstr(joint.tag,"Hand"))hand=std::max(hand,err);
               if(strstr(joint.tag,"Toe"))tip=std::max(tip,err);
           }
        }
        std::cout<<e.id<<" "<<e.tag<<" frames="<<e.frames<<" stride="<<e.stride<<" bytes="<<e.events-e.tracks<<" pos_mm="<<wp<<" angle_deg="<<wr<<" hand_mm="<<hand<<" toe_mm="<<tip<<'\n';
        require(wp<.6&&wr<.15,"error budget");
    }
    std::cout<<"bank="<<f.bytes()<<" uncompressed="<<rawBytes<<" bones="<<nj<<"\n";
    if(quiet)return 0;
    auto bench=[](int count,auto fn){
        std::vector<double> us;us.reserve(count);
        for(int i=0;i<count+8;i++){
            auto begin=std::chrono::steady_clock::now();fn(i);
            auto end=std::chrono::steady_clock::now();
            if(i>=8)us.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
        }
        std::sort(us.begin(),us.end());
        std::cout<<" p50_us="<<us[count/2]<<" p95_us="<<us[size_t(count*.95)]<<'\n';
    };
    std::cout<<"mmap_validate_warm";bench(160,[&](int){mo::MappedBank m;require(m.open(argv[1]),"open");});
    double probe=0;std::cout<<"lookup_two_frame_decode";
    bench(20000,[&](int i){auto s=bank.find(i%bank.clips());require(s.sample(s.duration()*std::fmod(i*.75487766,1.),o.data(),nj),"read");probe+=o[i%nj].r.w;});
    require(std::isfinite(probe),"bad probe");
    mo::Bank invalid;
    for(size_t j:{0ul,3ul,64ul,bytes.src.size()-1})require(!invalid.attach(bytes.src.data(),j),"truncation");
    auto invalidBytes=bytes.src;
    for(size_t pos:{0ul,4ul,8ul,12ul,16ul,20ul,24ul}){
        std::memset(invalidBytes.data()+pos,255,4);
        require(!invalid.attach(invalidBytes.data(),invalidBytes.size()),"negative");
        invalidBytes=bytes.src;
    }
    require(!bank.find(999999u)&&!bank.at(0).sample(NAN,o.data(),nj)&&!bank.at(0).sample(0.,o.data(),1),"query validation");
    std::cout<<"bounds and invalid-input checks passed\n";return 0;
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
