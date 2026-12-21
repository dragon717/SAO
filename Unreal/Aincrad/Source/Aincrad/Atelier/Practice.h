#pragma once
#include "People/Outfit.h"
#include <array>
#include <unordered_map>
namespace ain::atelier {
namespace training {
using namespace ain::people;
using namespace ain::people::tailoring;
using Ring=std::array<int,16>;
struct Cage {
 struct Face{int v[4];uint32_t color;};
 std::vector<V> verts;
 std::vector<Face> faces;
 int add(V x){verts.push_back(x);return int(verts.size()-1);}
 void join(const Ring& low,const Ring& high,uint32_t color=0xc8c8c8,bool holes=false){
  for(int i=0;i<16;i++){
   if(holes&&((i+2)%8<4))continue;
   int j=(i+1)%16;
   faces.push_back({{low[i],low[j],high[j],high[i]},color});
  }
 }
 void refine(){
  int n=int(verts.size());
  std::vector<V> points=verts,sum(n),border(n);
  std::vector<int> degree(n),ends(n);
  std::unordered_map<uint64_t,int> edges;
  std::vector<Face> next;
  next.reserve(4*faces.size());
  for(auto f:faces){
   V c{};for(int a:f.v)c=c+verts[a]*.25;
   int center=int(points.size());points.push_back(c);
   int mid[4];
   for(int i=0;i<4;i++){
    int a=f.v[i],b=f.v[(i+1)%4];
    uint64_t key=(uint64_t(std::min(a,b))<<32)|uint32_t(std::max(a,b));
    auto pair=edges.emplace(key,int(points.size()));
    int m=mid[i]=pair.first->second;
    if(pair.second)points.push_back((verts[a]+verts[b]+c)*.25);
    else {points[m]=points[m]+c*.25;edges.erase(pair.first);}
    sum[a]=sum[a]+c+verts[a]+verts[b];degree[a]++;
   }
   for(int i=0;i<4;i++)next.push_back({{f.v[i],mid[i],center,mid[(i+3)%4]},f.color});
  }
  for(auto e:edges){
   int a=int(e.first>>32),b=int(uint32_t(e.first));
   points[e.second]=(verts[a]+verts[b])*.5;
   ends[a]++;ends[b]++;border[a]=border[a]+verts[b];border[b]=border[b]+verts[a];
  }
  for(int i=0;i<n;i++){
   double d=degree[i];
   if(ends[i])points[i]=verts[i]*.75+border[i]*.125;
   else if(d)points[i]=verts[i]*(1-3/d)+sum[i]*(1/(d*d));
  }
  verts.swap(points);faces.swap(next);
 }
 void emit(Mesh& out,bool fine){
  refine();
  // Fair the high-curvature saddle and sleeve roots, preserving wrists and hems.
  std::vector<V> sums(verts.size());
  std::vector<int> counts(verts.size());
  for(int pass=0;pass<3;pass++){
   std::fill(sums.begin(),sums.end(),V{});
   std::fill(counts.begin(),counts.end(),0);
   for(auto f:faces)for(int j=0;j<4;j++){
    int a=f.v[j],b=f.v[(j+1)%4];
    counts[a]++;sums[a]=sums[a]+verts[b];
   }
   for(size_t i=0;i<verts.size();i++)if(counts[i]>=3){
    V d=sums[i]*(1./counts[i])-verts[i];
    verts[i]=verts[i]+d*(.48*smooth((length(d)-.002)/.009));
   }
  }
  if(fine)refine();
  std::vector<V> norms(verts.size());std::vector<uint32_t> id(verts.size(),~0u);
  for(auto f:faces){
   auto q=f.v;V n=cross(verts[q[2]]-verts[q[0]],verts[q[3]]-verts[q[1]]);
   for(int i:f.v)norms[i]=norms[i]+n;
  }
  for(auto f:faces){
   uint32_t q[4];
   for(int j=0;j<4;j++){
    int i=f.v[j];
    if(id[i]==~0u)id[i]=out.add({verts[i],unit(norms[i]*1e6),0,0,f.color});
    q[j]=id[i];
   }
   out.quad(q[0],q[1],q[2],q[3]);
  }
 }
};
inline Basis carry(Basis b,V z){
 z=unit(z);V axis=cross(b.z,z);
 V x=b.x+cross(axis,b.x)+cross(axis,cross(axis,b.x))*(1/std::max(.00001,1+dot(b.z,z)));
 return orient(z,x);
}
inline void make(Mesh& out,const BodyPose& p,bool lady,bool fine){
 Cage g;double s=p.scale;Basis P=p.pelvis,C=p.chest;
 constexpr uint32_t seam=0xacacac,cloth=0xc8c8c8;
 struct Section{double h,w,f,d,r,y;};
 const Section profile[]={
 {0,186,187,131,128,-8},{.043,178,180,119,116,-7},{.102,148,146,102,97,-3},
 {.154,133,118,94,86,0},{.2,134,119,96,87,-2},{.25,148,132,103,96,-4},
 {.312,166,146,113,106,-6},{.356,177,156,119,115,-7},
 {.39,183,164,124,121,-10},{.436,185,165,120,114,-13},
 {.485,188,169,109,99,-17},{.545,184,166,89,82,-19},
 {.566,134,118,69,65,-12},{.578,68,60,61,56,-7},
 {.586,64,56,59,54,-6},{.614,61,54,57,51,-6},{.620,61,54,57,51,-6},
 {.622,55,49,51,46,-6},{.643,49,45,47,43,-6}};
 Ring body[19]{};
 for(int j=0;j<19;j++){
  auto a=profile[j];double h=a.h,t=smooth((h-.08)/.32);
  V center=h<.161?between(p.hip,p.waist,h/.161):h<.365?between(p.waist,p.ribs,(h-.161)/.204):h<.571?between(p.ribs,p.neck,(h-.365)/.206):between(p.neck,p.head,(h-.571)/.078);
  for(int i=0;i<16;i++){
   double x=cos(i*pi/8),y=sin(i*pi/8),w=lady?a.f:a.w,d=lady?a.r:a.d;
   double back=std::max(0.,-y),side=x*x;
   double relief=exp(-pow((h-.435)/.088,2))*side*(y<0?27:14);
   double drop=smooth((h-.49)/.068)*(1-smooth((h-.562)/.026))*side;
   V offset{x*w,y*(d+relief+side*12)+a.y-11*back*side*exp(-pow(h/.09,2)),-8*drop};
   body[j][i]=g.add(center+between(P.world(offset),C.world(offset),t)*(.001*s));
  }
  if(j)g.join(body[j-1],body[j],j==16?seam:j==2?0xbdbdbd:cloth,j>=8&&j<=11);
 }
 int bridge[9];bridge[0]=body[0][4];bridge[8]=body[0][12];
 for(int i=1;i<8;i++){
  double a=i*pi/8;
  bridge[i]=g.add(p.hip+P.world({0,.113*cos(a)-.011,-.114*sin(a)})*s);
 }
 for(int k=0;k<2;k++){
  double sign=k?1:-1;
  for(int arm=0;arm<2;arm++){
   Ring prev{};
   int base=k?0:8;
   for(int i=0;i<16;i++){
    int j=(i-base+16)%16;
    if(!arm)prev[i]=(j<=4||j>=12)?body[0][i]:bridge[k?j-4:12-j];
    else{
     int col=j<=2?j:j<=6?2:j<=10?8-j:j<=14?-2:j-16;
     int row=j<=2?11:j<=6?13-j:j<=10?7:j<=14?j-3:11;
     prev[i]=body[row][(base+col+16)%16];
    }
   }
   V root=arm?p.shoulder[k]:p.thigh[k],joint=arm?p.elbow[k]:p.knee[k],end=arm?p.wrist[k]:p.ankle[k];
   V z=unit(root-joint),lower=unit(joint-end);
   Basis upper=carry(arm?C:P,z);
   struct Slice{double t,w,d,shift,bias;};
   const Slice sleeve[]={{.02,62,74,0,-4},{.15,68,73,0,-2},{.30,60,63,0,0},{.43,52,58,0,2},{.61,49,57,0,4},{.8,42,48,0,1},{.92,41,43,0,-2},{1,42,43,0,-4},{1.09,43,45,0,-2},{1.23,47,49,1,1},{1.39,44,45,2,2},{1.62,36,36,1,2},{1.84,30,29,0,0},{1.87,31,30,0,0},{1.89,32,31,0,0},{2.01,31,27,0,0},{2.025,30,26,0,0},{2.025,24,20,0,0}};
   const Slice pants[]={{.235,91,99,-28,-6},{.31,91,104,-23,-1},{.39,86,96,-9,4},{.54,78,86,-6,6},{.72,66,74,-3,6},{.84,60,65,-2,4},{.93,57,60,0,3},{1,57,60,0,3},{1.07,53,55,0,0},{1.17,54,60,0,-5},{1.31,61,69,1,-11},{1.43,59,65,1,-12},{1.58,49,52,1,-9},{1.76,36,40,0,-5},{1.88,34,38,0,-2},{1.91,36,40,0,-2},{2,38,41,0,0},{2.06,37,41,0,0}};
   for(auto a:arm?sleeve:pants){
    Ring ring{};double t=a.t,bend=smooth((t-.69)/.62);
    V bis=unit(z+lower);
    V axis=bend<.5?unit(between(z,bis,bend*2)):unit(between(bis,lower,2*bend-1));
    Basis b=carry(upper,axis);
    V center=t<=1?between(root,joint,t):between(joint,end,t-1);
    double hang=smooth((dot(z,C.z)+.22)/1.1);
    if(arm&&t<.42)center=between(root,joint,t+.18*(1-hang)*(1-smooth(t/.42)));
    for(int i=0;i<16;i++){
     double x=cos(i*pi/8),y=sin(i*pi/8),mul=lady?(arm?.846:.95):1;
     double delta=arm?sign*x*39*hang*(1-smooth(t/.37)):0;

     double shape=arm?0:5*y*y*std::max(y,0.)*exp(-pow((t-1)/.11,2));
     V v=b.world({(a.w*x+a.shift*sign)*mul,(a.d*y+a.bias+shape)*mul,delta});
     V inside=unit(z-lower);
     double compression=smooth((.34-std::abs(t-1))/.32)*smooth((.72-dot(z,lower))/1.45);
     v=v-inside*(std::max(0.,dot(v,inside))*.44*compression);
     ring[i]=g.add(center+v*(.001*s));
    }
    g.join(ring,prev,(t==1.89||t==1.91||t==2.025)?seam:cloth);
    prev=ring;
   }
  }
 }
 g.emit(out,fine);
 Cutter cutter{out,p,0,fine,s};
 for(int k=0;k<2;k++){
 V A=p.ankle[k];Basis calf=orient(p.knee[k]-A,P.x);
 int L=fine?40:20;Finish boot{0xbababa},binding{0xa9a9a9},coat{0xcacaca};
 auto panel=[&](int n,int m,Finish mat,auto fn,bool wrap=true,double=0){cutter.cut(n,m,mat,fn,wrap);};
        Basis foot;foot.y=unit(p.toe[k]-A+calf.z*(.076*s));foot.x=unit(cross(foot.y,calf.z));foot.z=cross(foot.x,foot.y);
        auto shoe=[&](double u,double v,double lift){
            double b=sin(2*pi*u),r=1-.12*v*v-.86*pow(v,5);
            return A+foot.world({(.054+.006*b-.005*cos(5*b)+lift)*cos(2*pi*u)*r,.056+(.134+lift)*b*r-.056*pow(v,3),-.067+.125*v*(.84-.47*b)})*s;
        };
        panel(L,12,boot,[&](double u,double v){return shoe(u,v,0);});
        panel(L,3,binding,[&](double u,double v){return shoe(u,0,.003*(1-v))-foot.z*(.022*(1-v)*s);});
        panel(L,1,binding,[&](double u,double v){return between(A+foot.world({0,.056,-.089})*s,shoe(u,0,.003)-foot.z*(.022*s),.001+.999*v);});
        panel(14,8,coat,[&](double u,double v){
            return shoe(.17+.16*u,.17+.46*v,.0015);
        },false,.003);
        for(int row=0;row<4;row++){
         panel(12,2,binding,[&](double u,double v){
          return shoe(.185+.13*u,.29+.112*row+.027*v+.024*(u-.5),.004);
         },false);
        }
        panel(L,4,boot,[&](double u,double v){
         double a=2*pi*u;
         return A+foot.world({(.048-.005*v)*cos(a),(.064-.014*v)*sin(a)-.003,-.033+.067*v-.009*sin(a)})*s;
        });
        panel(L,3,binding,[&](double u,double v){
         double a=2*pi*u;
         return A+foot.world({(.043-.012*v)*cos(a),(.05-.019*v)*sin(a)-.003,.034-.009*sin(a)-.006*v})*s;
        });
 }
}
}
inline void practice(people::Mesh& out,const people::BodyPose& p,int sex,bool fine){
 training::make(out,p,sex!=0,fine);
}
}
