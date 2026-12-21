#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <utility>
namespace renhands {
struct V { float x=0,y=0,z=0;
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(float k)const{return {x*k,y*k,z*k};}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return std::sqrt(dot(a,a));}
inline V unit(V a){return a*(1/std::max(1e-9f,len(a)));}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V rotate(V v,V axis,float angle){float c=std::cos(angle);return v*c+cross(axis,v)*std::sin(angle)+axis*(dot(axis,v)*(1-c));}
struct Frame{
 V x,y,z;
 V apply(V v)const{return x*v.x+y*v.y+z*v.z;}
 V local(V v)const{return {dot(x,v),dot(y,v),dot(z,v)};}
 Frame swing(V from,V to)const{
  V a=unit(from),b=unit(to),n=cross(a,b);float s=len(n),c=dot(a,b);
  if(s<1e-6f && c>=0)return *this;
  n=s<1e-6f?unit(cross(a,std::abs(dot(a,x))<.9f?x:y)):unit(n);
  float angle=std::atan2(s,c);return {rotate(x,n,angle),rotate(y,n,angle),rotate(z,n,angle)};
 }
};
using Joints=std::array<V,21>;
enum class Pose{Open,Sword,Pinch,Staff};
struct Vertex{V position,normal;float u,v;};
struct Rig{
 struct Weight{uint32_t id;float w;};
 struct Source{Vertex v;uint32_t start,count;};
 Joints rest{};V restElbow{};bool left=false;
 std::vector<Source> src;std::vector<Weight> weights;std::vector<uint32_t> indices;
 bool load(const void* bytes,size_t size){
  static_assert(sizeof(V)==12 && sizeof(Vertex)==32 && sizeof(Weight)==8,"unexpected ABI");
  if(!bytes||size<280)return false;
  auto p=static_cast<const unsigned char*>(bytes);
  auto take=[&](void* dst,size_t n){if(n>size)return false;std::memcpy(dst,p,n);p+=n;size-=n;return true;};
  Rig r;uint32_t h[4];if(!take(h,sizeof h)||h[0]!=0x31484e52||h[1]>1||!h[2]||h[2]>30000||!h[3]||h[3]>180000||h[3]%3)return false;
  r.left=h[1]!=0;if(!take(r.rest.data(),252)||!take(&r.restElbow,12))return false;
  r.src.resize(h[2]);r.indices.resize(h[3]);
  for(auto& a:r.src){
   if(!take(&a.v,32)||!take(&a.count,4)||!a.count||a.count>21)return false;
   a.start=uint32_t(r.weights.size());float sum=0;
   for(uint32_t j=0;j<a.count;++j){Weight w;if(!take(&w,8)||w.id>=20||!(w.w>=0&&w.w<=1))return false;r.weights.push_back(w);sum+=w.w;}
   if(!(std::abs(sum-1)<.001f))return false;
  }
  if(!take(r.indices.data(),h[3]*4)||size)return false;
  for(auto i:r.indices)if(i>=r.src.size())return false;
  *this=std::move(r);return true;
 }
 Frame axes(V forward,V normal)const{
  V y=unit(forward),x=unit(cross(y,normal));float sign=left?1.f:-1.f;
  return {x*sign,y,cross(x,y)};
 }
 Frame palm(const Joints& j)const{return axes(j[9]-j[0],cross(j[5]-j[17],j[9]-j[0])*(left?1.f:-1.f));}
 Joints script(Pose pose,V wrist,V forward,V palmNormal,float amount=1)const{
  Frame b=palm(rest),t=axes(forward,palmNormal);Joints j{};
  for(int i=0;i<21;i++)j[i]=wrist+t.apply(b.local(rest[i]-rest[0]));
  float a=pose==Pose::Open?0.f:std::clamp(amount,0.f,1.f);
  for(int f=1;f<=4;++f){
   int k=1+4*f;float spread=(1.7f-f)*.09f;
   for(int q=0;q<3;++q){
    float base=.045f+q*.09f,goal=base;
    if(pose==Pose::Sword||pose==Pose::Staff)goal=(q==0?1.12f:q==1?2.65f:3.82f)+(f-2)*.055f-(pose==Pose::Staff?.16f:0.f);
    if(pose==Pose::Pinch)goal=(q==0?.43f:q==1?1.32f:2.12f)*(f==1?1.f:.36f+.09f*f);
    float angle=base+(goal-base)*a;
    V direction=unit({spread*(1-a*.8f),std::cos(angle),std::sin(angle)});
    j[k+q+1]=j[k+q]+t.apply(direction)*len(rest[k+q+1]-rest[k+q]);
   }
  }
  const V open[]={{.7f,.71f,.18f},{.52f,.83f,.2f},{.4f,.87f,.27f}};
  const V grip[]={{.32f,.75f,.57f},{-.58f,.58f,.55f},{-.91f,.38f,-.1f}};
  for(int q=0;q<3;++q){
   V dir=pose==Pose::Open?open[q]:mix(open[q],grip[q],a);
   j[q+2]=j[q+1]+t.apply(unit(dir))*len(rest[q+2]-rest[q+1]);
  }
  if(pose==Pose::Pinch){
   V target=mix(j[4],j[8]-t.y*.009f+t.z*.008f,a);
   for(int pass=0;pass<10;++pass){
    j[4]=target;
    for(int i=3;i>=2;--i)j[i]=j[i+1]+unit(j[i]-j[i+1])*len(rest[i]-rest[i+1]);
    for(int i=2;i<=4;++i)j[i]=j[i-1]+unit(j[i]-j[i-1])*len(rest[i]-rest[i-1]);
   }
  }
  return j;
 }
 bool skin(const Joints& j,V elbow,std::vector<Vertex>& out,float wristRoll=0)const{
  if(!std::isfinite(wristRoll)||src.empty()||!(len(j[0]-elbow)>.025f))return false;
  for(int i=1;i<21;++i){float l=len(j[i]-j[i%4==1?0:i-1]);if(!(l>.001f&&l<.32f))return false;}
  Frame b=palm(rest),p=palm(j);if(!(len(p.x)>.99f))return false;
  V stretch[20]{},along[20]{},normalStretch[20]{};Frame rot[20];rot[0]={p.apply(b.local({1,0,0})),p.apply(b.local({0,1,0})),p.apply(b.local({0,0,1}))};
  V origin[20]{};V dest[20]{};origin[0]=rest[0];dest[0]=j[0];
  for(int k=1;k<21;k+=4){
   Frame parent=rot[0];
   if(k>1){int m=k-1;parent=parent.swing(parent.apply(rest[k]-rest[0]),j[k]-j[0]);rot[m]=parent;origin[m]=rest[k];dest[m]=j[k];}
   for(int i=k;i<k+3;++i){
    V from=rest[i+1]-rest[i],to=j[i+1]-j[i];
    float ratio=len(to)/len(from);
    along[i]=unit(from);stretch[i]=unit(to)*(ratio-1);normalStretch[i]=unit(to)*(1/ratio-1);
    parent=parent.swing(parent.apply(from),to);rot[i]=parent;origin[i]=rest[i];dest[i]=j[i];
   }
  }
  V arm=unit(restElbow-rest[0]),axis=unit(elbow-j[0]);Frame lower=rot[0].swing(rot[0].apply(arm),axis);
  out.resize(src.size());
  for(size_t i=0;i<src.size();++i){
   const auto& a=src[i];V v=a.v.position,n=a.v.normal,pos{},norm{};
   for(uint32_t k=a.start;k<a.start+a.count;++k){
    auto w=weights[k];auto id=w.id;
    V delta=v-origin[id];
    pos=pos+(dest[id]+rot[id].apply(delta)+stretch[id]*dot(delta,along[id]))*w.w;
    norm=norm+(rot[id].apply(n)+normalStretch[id]*dot(n,along[id]))*w.w;
   }
   float d=dot(v-rest[0],arm),t=std::clamp((d+.016f)/.068f,0.f,1.f);t=t*t*(3-2*t);
   if(t>0){
    float progress=std::clamp(d/len(elbow-j[0]),0.f,1.f);
    float unwind=wristRoll*progress*progress*(3-2*progress);
    V offset=lower.apply(v-rest[0]),dir=lower.apply(n);
    if(unwind!=0){offset=rotate(offset,axis,unwind);dir=rotate(dir,axis,unwind);}
    pos=mix(pos,j[0]+offset,t);norm=mix(norm,dir,t);
   }
   out[i]={pos,unit(norm),a.v.u,a.v.v};
  }
  return true;
 }
};
}
