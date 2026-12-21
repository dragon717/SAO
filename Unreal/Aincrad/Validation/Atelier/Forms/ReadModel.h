#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include <filesystem>
#include <set>
#include <fstream>
#include <memory>
#include <zlib.h>
static void ok(bool cond,const char*msg){if(!cond)throw std::runtime_error(msg);}
static cgltf_accessor* attribute(const cgltf_primitive& p,cgltf_attribute_type type){
    for(size_t j=0;j<p.attributes_count;++j)if(p.attributes[j].type==type)return p.attributes[j].data;
    return nullptr;
}
static int tag(const cgltf_data* doc,cgltf_extras e,const char* key){
    string values(doc->json+e.start_offset,e.end_offset-e.start_offset);
    size_t pos=values.find(key);ok(pos!=string::npos,"tag");
    return std::stoi(values.substr(values.find(':',pos)+1));
}
static void embedded(const cgltf_material* mat,int part,int slot){
    const auto* tex=mat->pbr_metallic_roughness.base_color_texture.texture;
    if(!tex)return;
    auto v=tex->image->buffer_view;ok(v&&v->size>58,"png");
    auto bytes=cgltf_buffer_view_data(v);
    auto be32=[&](int j){return (unsigned(bytes[j])<<24)|(unsigned(bytes[j+1])<<16)|(unsigned(bytes[j+2])<<8)|bytes[j+3];};
    unsigned w=be32(16),h=be32(20),bytesN=be32(33);
    ok(w<=1024&&h<=1024&&w*h>0&&bytesN+57==v->size&&bytes[25]==6,"texture layout");
    uLongf n=(4*w+1)*h;
    std::vector<unsigned char> pixel(n);
    ok(uncompress(pixel.data(),&n,bytes+41,bytesN)==Z_OK,"png decode");
    std::vector<unsigned char> atlas;atlas.reserve(size_t(w)*h*2);
    for(unsigned y=0;y<h;y++){
        const unsigned char* row=pixel.data()+(h-1-y)*(w*4+1);
        ok(row[0]==0,"filter");
        for(unsigned x=0;x<w;x++){
            float s=row[1+x*4]/255.f;
            float g=std::sqrt(std::pow((s+.055f)/1.055f,2.4f));
            float l=std::clamp((g-.114f)/.46f,0.f,1.f);
            atlas.push_back(row[1+x*4+3]);
            atlas.push_back(uint8_t(std::round(255*l*l)));
        }
    }
    std::ofstream os("geom/mask-"+std::to_string(part)+"-"+std::to_string(slot)+".rg",std::ios::binary);
    os.write((char*)&w,4);os.write((char*)&h,4);os.write((char*)atlas.data(),atlas.size());ok(bool(os),"write cache");
}
static Geometry open_asset(const std::string& tagname, const string& filter = {}) {
    char ch=tagname[0]=='A'?'a':'k';
    bool rigged=true;
    std::string actual="../glb/"+tagname+".glb";
    bool complete=tagname=="Asuna"||tagname=="Kirito";
    bool expressions=complete||tagname.find("-Head")!=string::npos;
    bool skipmesh=false;
    const char* path=actual.c_str();
    cgltf_options opt={};cgltf_data* d=nullptr;
    ok(cgltf_parse_file(&opt,path,&d)==cgltf_result_success,"parse");
    std::unique_ptr<cgltf_data,decltype(&cgltf_free)> cleanup(d,cgltf_free);
    ok(cgltf_load_buffers(&opt,d,path)==cgltf_result_success,"load");
    ok(cgltf_validate(d)==cgltf_result_success,"cgltf_validate");ok(d->animations_count==0,"animation count");
    Geometry g;std::set<unsigned> inUse;
    std::set<std::string> morph;
    double maxError=0.;
    if(rigged){
       ok(d->skins_count==1&&d->skins->joints_count>0,"joint count");
       auto& skin=*d->skins;
       for(size_t j=0;j<skin.joints_count;j++){
           float m[16],rev[16];
           cgltf_node_transform_world(skin.joints[j],m);
           ok(cgltf_accessor_read_float(skin.inverse_bind_matrices,j,rev,16),"inverse bind");
           for(int r=0;r<4;r++)for(int c=0;c<4;c++){
              double value=0.;
              for(int t=0;t<4;t++)value+=m[t*4+r]*rev[c*4+t];
              maxError=std::max(maxError,std::abs(value-(r==c?1.:0.)));
           }
       }
       ok(maxError<.00005,"inverse bind error");
    }
    for(size_t j=0;j<d->meshes_count;j++){
        auto& mesh=d->meshes[j];
        string name=mesh.name;
        skipmesh=(!filter.empty()&&filter.find(name)==string::npos);
        if(complete)ok(name=="Head"||name=="Hair"||name=="Body","unexpected garment or overlay in actor");
        for(size_t z=0;z<mesh.primitives_count;++z){
            auto& p=mesh.primitives[z];
            ok(p.type==cgltf_primitive_type_triangles&&p.indices&&p.material,"primitive");
            auto pos=attribute(p,cgltf_attribute_type_position);
            auto ang=attribute(p,cgltf_attribute_type_normal);
            auto tex=attribute(p,cgltf_attribute_type_texcoord);
            auto joints=attribute(p,cgltf_attribute_type_joints);
            auto weights=attribute(p,cgltf_attribute_type_weights);
            ok(pos&&ang&&pos->count==ang->count,"vertex channels");
            int part=rigged?tag(d,p.material->extras,"sourcePart"):-1;
            int slot=rigged?tag(d,p.material->extras,"sourceSlot"):0;
            if(rigged)embedded(p.material,part,slot);
            uint32_t base=uint32_t(g.points.size());
            for(size_t b=0;b<pos->count;b++){
                float xyz[3]={},n[3]={},st[2]={},w[4]={};unsigned joint[4]={};
                ok(cgltf_accessor_read_float(pos,b,xyz,3)&&cgltf_accessor_read_float(ang,b,n,3),"vertex");
                float l=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
                ok(std::isfinite(xyz[0]+xyz[1]+xyz[2])&&std::abs(l-1.f)<.0002f,"normal");
                if(rigged){
                    ok(weights&&joints&&(!tex||cgltf_accessor_read_float(tex,b,st,2))&&cgltf_accessor_read_float(weights,b,w,4)&&cgltf_accessor_read_uint(joints,b,joint,4),"rig attributes");
                    float sum=0;for(int s=0;s<4;s++){ok(joint[s]<d->skins->joints_count&&w[s]>=0,"range");sum+=w[s];if(w[s]>0)inUse.insert(joint[s]);}
                    ok(std::abs(sum-1)<1.e-5,"weight sum");
                }
                float v=std::sqrt(p.material->pbr_metallic_roughness.base_color_factor[0]);
                float scale=1.f; if(skipmesh)continue;
                g.points.push_back({xyz[0]*scale,-xyz[2]*scale,xyz[1]*scale,v,n[0],-n[2],n[1],0,st[0],1-st[1],float((part+1)*100+slot),0});
            }
            for(size_t b=0;b<p.indices->count;++b){
                size_t index=cgltf_accessor_read_index(p.indices,b);ok(index<pos->count,"triangle");
                if(!skipmesh)g.indices.push_back(uint32_t(index)+base);
            }
            ok(p.targets_count==mesh.target_names_count,"targets");
            for(size_t b=0;b<p.targets_count;++b){
               auto a=p.targets[b].attributes[0].data;
               ok(a->count==pos->count,"shape");
               std::vector<float> delta(3*a->count,0.f);
               ok(delta.size()==cgltf_accessor_unpack_floats(a,delta.data(),delta.size()),"delta");
               bool active=false;
               for(float f:delta){ok(std::isfinite(f),"shape value");if(std::abs(f)>.0000001f)active=true;}
               if(active)morph.insert(mesh.target_names[b]);
            }
        }
    }
    ok(inUse.size()>0&&morph.size()==(expressions?118:0),"weight or shape count");
    if(complete)ok(d->meshes_count==3&&inUse.size()==(ch=='a'?321:152),"body isolation or weighted joints");
    ok(!g.indices.empty()&&g.indices.size()%3==0,"triangles");
    std::cerr<<"PASS "<<path<<" v="<<g.points.size()<<" t="<<g.indices.size()/3<<" joints="<<d->skins->joints_count<<" weighted="<<inUse.size()<<" morphs="<<morph.size()<<" bind_err="<<maxError<<std::endl;
    return g;
}
