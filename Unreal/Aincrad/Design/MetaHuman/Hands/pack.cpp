// Offline packer for mesh.py's fixed JSON schema, trusted local input.
#include "RenHands.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
using namespace renhands;
struct Reader {
 const char* p;
 void check(bool ok)const{if(!ok){std::cerr<<"Unexpected source data near "<<std::string(p,0,std::min<size_t>(24,std::strlen(p)))<<"\n";std::exit(1);}}
 void space(){while(*p && *p<=' ')++p;}
 bool eat(char c){space();if(*p!=c)return false;++p;return true;}
 void need(char c){check(eat(c));}
 void field(const char* key){p=std::strstr(p,key);if(!p)std::exit(1);p+=std::strlen(key);need(':');need('[');}
 std::string name(){need('"');auto start=p;while(*p && *p!='"')++p;check(*p=='"');return std::string(start,p++);}
 float number(){space();char* end=nullptr;float x=std::strtof(p,&end);check(end!=p&&std::isfinite(x));p=end;return x;}
 V xyz(){float x=number();need(',');float y=number();need(',');return {x,y,number()};}
};
struct Input{Vertex v;std::vector<Rig::Weight> weights;};
int main(){
 std::ifstream src("../RenHands.json");std::string text((std::istreambuf_iterator<char>(src)),{});Reader r{text.c_str()};
 std::vector<std::string> names;std::map<std::string,V> bones;
 r.field("\"bones\"");
 do{
  r.need('[');auto n=r.name();r.need(',');r.number();r.need(',');r.need('[');
  for(int i=0;i<4;++i){r.number();r.need(',');}
  bones[n]=r.xyz()*.01f;names.push_back(n);r.need(',');r.xyz();r.need(']');r.need(']');
 }while(r.eat(','));
 std::vector<Input> verts;r.field("\"vertices\"");
 do{
  r.need('[');Input v;v.v.position=r.xyz()*.01f;r.need(',');v.v.normal=r.xyz();r.need(',');v.v.u=r.number()-1;r.need(',');v.v.v=r.number();r.need(',');r.need('[');
  do{r.need('[');uint32_t k=uint32_t(r.number());r.check(k<names.size());r.need(',');v.weights.push_back({k,r.number()});r.need(']');}while(r.eat(','));
  r.need(']');r.need(']');verts.push_back(std::move(v));
 }while(r.eat(','));
 std::vector<uint32_t> ids;r.field("\"triangles\"");
 do{r.need('[');r.number();for(int k=0;k<3;++k){r.need(',');uint32_t id=uint32_t(r.number());r.check(id<verts.size());ids.push_back(id);}r.need(']');}while(r.eat(','));
 std::array<std::string,5> digits={"thumb","index","middle","ring","pinky"};
 for(uint32_t left=0;left<=1;++left){
  std::string suffix=left?"_l":"_r";Joints j{};j[0]=bones.at("hand"+suffix);
  for(uint32_t f=0;f<5;++f){
   uint32_t k=1+4*f;
   for(uint32_t i=0;i<3;++i)j[k+i]=bones.at(digits[f]+"_0"+std::to_string(i+1)+suffix);
   V axis=unit(j[k+2]-j[k+1]);float best=0;
   for(auto& v:verts)for(auto w:v.weights){
    const auto& n=names[w.id];
    if(w.w<=.15f||n.find(digits[f]+"_03")!=0||n.substr(n.size()-2)!=suffix)continue;
    float t=dot(v.v.position-j[k+2],axis);if(t>best){best=t;j[k+3]=v.v.position;}
   }
   r.check(best>.01f);
  }
  std::vector<int> map(verts.size(),-1);uint32_t count=0;
  for(size_t i=0;i<verts.size();++i)if((verts[i].v.position.x>0)==bool(left))map[i]=int(count++);
  std::vector<uint32_t> indices;
  for(auto id:ids)if(map[id]>=0)indices.push_back(uint32_t(map[id]));
  std::ofstream out(left?"RenLeft.bin":"RenRight.bin",std::ios::binary);
  auto write=[&](const auto& a){out.write(reinterpret_cast<const char*>(&a),sizeof a);};
  write(0x31484e52u);write(left);write(count);write(uint32_t(indices.size()));write(j);write(bones.at("lowerarm"+suffix));
  for(size_t i=0;i<verts.size();++i)if(map[i]>=0){
   const auto& v=verts[i];write(v.v);std::map<uint32_t,float> weights;
   for(auto w:v.weights){
    const auto& n=names[w.id];uint32_t id=0;
    for(uint32_t f=0;f<5;++f)if(n.find(digits[f]+"_")==0){
     auto part=n.substr(digits[f].size()+1);id=4*f+(part.find("metacarpal")==0?0u:uint32_t(std::atoi(part.c_str())));break;
    }
    weights[id]+=w.w;
   }
   write(uint32_t(weights.size()));for(auto w:weights){write(w.first);write(std::min(1.f,w.second));}
  }
  for(auto i:indices)write(i);
  if(!out)return 1;
 }
}
