#include "Costume.h"
#include "Solved.h"
#include <filesystem>
#include <map>
#include <sstream>
using namespace rehearsal;
namespace {
struct Bytes{
    std::vector<uint8_t> data;
    void align(){while(data.size()%4)data.push_back(0);}
    template<class T>void put(T item){
        auto src=reinterpret_cast<const uint8_t*>(&item);data.insert(data.end(),src,src+sizeof(item));
    }
};
static string arrayText(const vector<string>& items){
    std::ostringstream s;s<<'[';
    for(size_t i=0;i<items.size();i++)s<<(i?",":"")<<items[i];
    return s.str()+"]";
}
static string vec(V p){
    std::ostringstream out;out<<std::setprecision(12)<<'['<<p.x<<','<<p.y<<','<<p.z<<']';return out.str();
}
static V gltf(V p){return {-p.x,p.z,p.y};}
static V linear(uint32_t rgb){
    auto value=[](unsigned k){double x=(k&255u)/255.;return x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4);};
    return {value(rgb>>16),value(rgb>>8),value(rgb)};
}
struct File{
    vector<string> views,attrs,nodes,meshes,mats,ids;
    Bytes buffer;
    size_t triangles=0;
    void layer(const Mesh& mesh,const string& label){
        if(mesh.indices.empty())return;
        auto& raw=mesh.vertices;
        std::map<int,std::vector<unsigned>> groups;
        for(size_t i=0;i<mesh.indices.size();i+=3){
            int a=mesh.indices[i],b=mesh.indices[i+1],c=mesh.indices[i+2];
            const auto& p=raw.at(a);
            V n=cross(raw.at(b).position-p.position,raw.at(c).position-p.position);
            if(dot(n,n)<1.e-20)continue;
            if(dot(n,p.normal)<0)std::swap(b,c);
            int material=p.metal>.5f?2:p.rough<.712?1:0;
            auto& g=groups[material];
            g.push_back(a);g.push_back(b);g.push_back(c);
        }
        auto accessor=[&](int count,int components,const char* type,int component,const string& range){
            size_t size=size_t(count)*components*4;
            auto id=views.size();
            views.push_back("{\"buffer\":0,\"byteOffset\":"+std::to_string(buffer.data.size()-size)+
                ",\"byteLength\":"+std::to_string(size)+",\"target\":"+(component==5126?"34962":"34963")+"}");
            attrs.push_back("{\"bufferView\":"+std::to_string(id)+",\"componentType\":"+std::to_string(component)+
                ",\"count\":"+std::to_string(count)+",\"type\":\""+type+"\""+range+"}");
            return std::to_string(id);
        };
        auto stream=[&](V p){buffer.put(float(p.x));buffer.put(float(p.y));buffer.put(float(p.z));};
        vector<string> sub;
        for(auto& group:groups){
            // Group by finish while retaining the original per-vertex colour.
            std::vector<unsigned> valid;std::vector<int> map(raw.size(),-1);
            auto& keys=group.second;
            for(auto id:keys)if(map[id]<0){map[id]=int(valid.size());valid.push_back(id);}
            V lo{1.e8,1.e8,1.e8},hi=-lo;
            for(auto id:valid){
                auto p=gltf(raw[id].position);
                lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
                stream(p);
            }
            auto p=accessor(valid.size(),3,"VEC3",5126,",\"min\":"+vec(lo)+",\"max\":"+vec(hi));
            for(auto id:valid)stream(gltf(safe(raw[id].normal,Z)));
            auto n=accessor(valid.size(),3,"VEC3",5126,"");
            for(auto id:valid)stream(linear(raw[id].color));
            auto col=accessor(valid.size(),3,"VEC3",5126,"");
            for(auto id:valid){buffer.put(float(raw[id].u));buffer.put(float(raw[id].v));}
            auto uv=accessor(valid.size(),2,"VEC2",5126,"");
            for(auto id:keys)buffer.put(uint32_t(map[id]));
            auto ix=accessor(keys.size(),1,"SCALAR",5125,"");
            sub.push_back("{\"attributes\":{\"POSITION\":"+p+",\"NORMAL\":"+n+",\"COLOR_0\":"+col+
                ",\"TEXCOORD_0\":"+uv+"},\"indices\":"+ix+",\"material\":"+std::to_string(group.first)+"}");
            triangles+=keys.size()/3;
        }
        auto tag=std::to_string(meshes.size());
        meshes.push_back("{\"name\":\""+label+"\",\"primitives\":"+arrayText(sub)+"}");
        nodes.push_back("{\"name\":\""+label+"\",\"mesh\":"+tag+"}");
        ids.push_back(tag);
    }
    void write(const string& file){
        auto mat=[&](string name,double metal,double rough){
            mats.push_back("{\"name\":\""+name+"\",\"doubleSided\":true,\"pbrMetallicRoughness\":{\"metallicFactor\":"+
                 std::to_string(metal)+",\"roughnessFactor\":"+std::to_string(rough)+"}}");
        };
        mat("Woven textile",0,.86);mat("Leather trim",.014,.545);mat("Formed metal",.766,.286);
        buffer.align();
        string json="{\"asset\":{\"version\":\"2.0\",\"generator\":\"Aincrad C++ Fitting\"},\"scene\":0,\"scenes\":[{\"nodes\":"+arrayText(ids)+
            "}],\"nodes\":"+arrayText(nodes)+",\"materials\":"+arrayText(mats)+",\"meshes\":"+arrayText(meshes)+
            ",\"accessors\":"+arrayText(attrs)+",\"bufferViews\":"+arrayText(views)+",\"buffers\":[{\"byteLength\":"+
            std::to_string(buffer.data.size())+"}]}";
        while(json.size()%4)json+=' ';
        std::ofstream dst(file,std::ios::binary);
        auto integer=[&](uint32_t k){dst.write((const char*)&k,4);};
        integer(0x46546c67);integer(2);integer(28+json.size()+buffer.data.size());
        integer(json.size());integer(0x4e4f534a);dst<<json;
        integer(buffer.data.size());integer(0x004e4942);dst.write((const char*)buffer.data.data(),buffer.data.size());dst.close();
        ok(bool(dst),"cannot write GLB");
        cgltf_options options{};cgltf_data* data=nullptr;
        ok(cgltf_parse_file(&options,file.c_str(),&data)==cgltf_result_success,"GLB parse");
        ok(cgltf_load_buffers(&options,data,file.c_str())==cgltf_result_success,"GLB buffers");
        ok(cgltf_validate(data)==cgltf_result_success,"GLB structure");
        ok(data->meshes_count==nodes.size(),"layer count");
        uint64_t count=0;
        for(unsigned i=0;i<data->meshes_count;i++){
            auto& part=data->meshes[i];
            for(unsigned j=0;j<part.primitives_count;j++){
                auto& sub=part.primitives[j];count+=sub.indices->count/3;
                for(unsigned a=0;a<sub.attributes_count;a++){
                    auto v=sub.attributes[a].data;
                    float p[4]{};
                    for(size_t b=0;b<v->count;b++){
                        ok(cgltf_accessor_read_float(v,b,p,4),"mesh accessor");
                        for(auto q:p)ok(std::isfinite(q),"not finite");
                    }
                }
            }
        }
        cgltf_free(data);
        ok(count==triangles,"GLB indices");
        std::cout<<file<<" triangles="<<count<<" layers="<<nodes.size()<<" bytes="<<std::filesystem::file_size(file)<<"\n";
    }
};
}
int main(int argc,char**argv)try{
    if(argc!=2)return 1;
    string path=argv[1];std::filesystem::create_directories(path);
    for(bool lady:{false,true})for(int tier=0;tier<3;tier++){
        Clad actor(lady,Layer(tier));auto& g=actor.suit;
        auto& mesh=actor.actor.asset;Playback reader(mesh.rest);Scene scene;
        for(int tick=0;tick<=19;tick++){
            scene=reader.read(1,double(tick)/(score[0].frames-1));actor.simulate(scene);
        }
        auto& geo=actor.actor.skin.result;
        auto offset=geo.points.size();actor.show(scene);
        Mesh knit;std::vector<int> map(mesh.skinEnd,-1);
        for(auto& q:g.knit){
            auto& p=geo.points[offset+q.index];
            map[q.index]=knit.add({rgbpos(p),normal(p),p.u,p.v,q.rgb,.85f,0});
        }
        auto& ids=mesh.raw.indices;
        for(size_t i=0;i<ids.size();i+=3){
            auto a=ids[i],b=ids[i+1],c=ids[i+2];
            if(a>=map.size()||b>=map.size()||c>=map.size())continue;
            if(map[a]>=0&&map[b]>=0&&map[c]>=0)knit.tri(map[a],map[b],map[c]);
        }
        File file;file.layer(knit,"Knit base");file.layer(g.coat,"Coat and boots");
        file.layer(g.guard,tier==1?"Quilted guards":"Plate and padding");
        file.write(path+"/"+(lady?"亚丝娜":"桐人")+"-"+(tier==0?"便装":tier==1?"软甲":"硬甲")+".glb");
    }
}catch(std::exception&e){std::cerr<<"garment export "<<e.what()<<"\n";return 1;}
