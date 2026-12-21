#include <tuple>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>
#include <string>

namespace forms {
using std::size_t;
using std::vector;
using Id=uint32_t;
using Face=std::array<Id,3>;
struct V {
 double x=0.,y=0.,z=0.;
 V operator+(V a)const{return{x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return{x-a.x,y-a.y,z-a.z};}
 V operator*(double b)const{return{x*b,y*b,z*b};}
 V operator/(double b)const{return *this*(1./b);}
};
static double length(V p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
static V unit(V p){return p/std::max(1.e-14,length(p));}
static inline double sq(double v){return v*v;}
static inline double mix(double a,double b,double t){return a+(b-a)*t;}
static inline V mix(V a,V b,double t){return a+(b-a)*t;}
static double step(double a,double b,double x){
 double u=std::clamp((x-a)/(b-a),0.,1.);return u*u*(3.-2.*u);
}
static double bell(double x,double c,double r){return std::exp(-sq((x-c)/r));}
template<class T> vector<T> fetch(std::istream& file,size_t n){
 if(n>12000000)throw std::runtime_error("unexpected size");
 vector<T> v(n);if(!file.read((char*)v.data(),sizeof(T)*n))throw std::runtime_error("truncated data");return v;
}
struct F3 {float x,y,z;};
static vector<V> read3(std::istream& file, size_t n){
 auto v=fetch<F3>(file,n);vector<V> result;result.reserve(n);
 for(auto p:v)result.push_back({p.x,p.y,p.z});
 return result;
}
static void save(const std::filesystem::path& path,const vector<V>& pts){
 std::ofstream out(path,std::ios::binary);
 for(auto p:pts){
  if(!std::isfinite(p.x+p.y+p.z))throw std::runtime_error("invalid vertex");
  F3 v={float(p.x),float(p.y),float(p.z)};
  out.write((char*)&v,sizeof(v));
 }
 if(!out)throw std::runtime_error("cannot write output");
}
// Use the connected, unmasked surface. Keep its joint weights and strip all detail maps.
struct Input {
 vector<V> pos,rest,delta;
 vector<Id> slots,rim,seam;
 vector<Face> tris;
 vector<vector<Id>> links;
 vector<bool> skin;
 explicit Input(const std::string& file){
   std::ifstream in(file,std::ios::binary);
   auto dims=fetch<Id>(in,6);
   if(dims[2]<8||dims[3]<8||dims[0]<1000)throw std::runtime_error("unexpected template");
   pos=read3(in,dims[0]);tris=fetch<Face>(in,dims[1]);slots=fetch<Id>(in,dims[1]);
   rim=fetch<Id>(in,dims[2]);seam=fetch<Id>(in,dims[3]);rest=read3(in,dims[4]);
   delta=read3(in,size_t(dims[0])*dims[5]);
   links.resize(pos.size());skin.resize(pos.size());
   for(size_t t=0;t<tris.size();++t)if(slots[t]==11){
      auto f=tris[t];for(int j=0;j<3;++j){
        Id a=f[j],b=f[(j+1)%3];skin.at(a)=true;
        links.at(a).push_back(b);links.at(b).push_back(a);
      }
   }
   for(auto& e:links){std::sort(e.begin(),e.end());e.erase(std::unique(e.begin(),e.end()),e.end());}
 }
};
static void fair(const Input& d,vector<V>& points,const vector<double>& weights,int count){
 vector<Id> active;
 for(Id i=0;i<weights.size();++i)if(weights[i]>0.&&d.skin[i])active.push_back(i);
 vector<V> next(points);
 for(int pass=0;pass<count;++pass){
    for(auto i:active){
       V p;
       for(auto j:d.links[i])p=p+points[j];
       next[i]=mix(points[i],p/double(d.links[i].size()),weights[i]*.76);
    }
    for(auto i:active)points[i]=next[i];
 }
}
static vector<V> studyModel(const Input& d){
 vector<V> p=d.pos;
 vector<double> w(p.size(),0.);
 for(size_t j=0;j<p.size();++j)if(d.skin[j]){
    V q=p[j];const double x=std::abs(q.x);
    const double low=step(1.,.68,std::sqrt(sq(x/.056)+sq((q.z-.823)/.082)+sq((q.y-.024)/.10)));
    const double high=step(1.,.54,std::sqrt(sq((x-.058)/.038)+sq((q.z-1.153)/.037)))*step(-.069,-.085,q.y);
    w[j]=std::max(low,high);
 }
 fair(d,p,w,250);
 return p;
}
#include "Surface.h"
#include "Retopology.h"
static V feature(V p){
 const double x=std::abs(p.x),z=p.z,side=p.x<0?-1.:1.;
 double lock=step(1.346,1.38,z);
 double front=step(-.012,-.041,p.y);
 double cheek=bell(z,1.373,.032)*front;
 double taper=bell(z,1.342,.021)*front;
 double orbit=step(.006,.018,x)*step(.068,.051,x)*step(1.369,1.387,z)*step(1.457,1.438,z)*front;
 double eye=1.4038;
 double outer=std::clamp((x-.034)/.021,-1.,1.);
 double brow=step(1.409,1.432,z);
 p.x*=1.+(.017*bell(z,1.423,.071)-.059*cheek+.033*taper)*step(1.317,1.365,z);
 p.x+=side*.0012*orbit;
 p.z+=orbit*(-.32*(z-eye)+.00234*outer-.0006*brow+.0019);
 p.z-=.00035*front*bell(z,1.331,.020);
 p.x-=side*.00345*bell(z,1.355,.022)*step(.021,.043,x)*step(.007,-.026,p.y);
 p.y+=front*(.0064*bell(z,1.377,.012)*bell(x,0.,.013)+.0017*bell(z,1.35,.011)*bell(x,0.,.022)+.0014*bell(x,.037,.017)*cheek);
 p.y-=.0019*orbit*(1.0-.10*brow);
 p.y+=.001*lock*step(.01,.055,p.y);
 // Reduce projection of the lip ridge and make the chin flow into the jaw.
 const double centre=front*bell(x,0.,.016);
 p.y+=centre*(.00133*bell(z,1.3575,.0041)+.00115*bell(z,1.366,.004)-.00076*bell(z,1.342,.007)-.00065*bell(z,1.334,.009));
 p.z-=.00033*front*bell(z,1.353,.009);
 p.y-=.00037*centre*bell(z,1.377,.007);
 p.z+=.044;
 return p;
}
static V trunk(V p){
 const double x=std::abs(p.x),z=p.z;
 const double arm=step(.115,.181,x)*step(1.12,1.205,z);
 const double t=step(.781,.961,z);
 const double base=1.-.122*bell(z,.871,.145)+.025*bell(z,.355,.18);
 double girth=1.+.188*bell(z,1.053,.119)+.189*bell(z,1.218,.107);
 double neck=step(1.254,1.32,z)*step(.094,.048,x);
 double width=mix(mix(base,girth,t),1.134,arm);
 width=mix(width,1.095,neck);
 p.x*=width;
 double armLine=.031-.011*bell(x,.115,.14);
 p.y=mix(.025+(p.y-.025)*(1.-.112*bell(z,.91,.135)),armLine+(p.y-armLine)*(1.11+.106*bell(x,.213,.08)),arm);
 double chest=step(1.013,1.119,z)*step(1.254,1.191,z)*step(.126,.095,x)*step(-.014,-.041,p.y);
 double contour=-.064-.0055*bell(z,1.156,.045)+.031*sq(x/.11);
 contour+=.0034*bell(x,0.,.011);
 p.y=mix(p.y,contour,chest);
 p.y+=.003*bell(z,1.179,.05)*step(.015,.058,p.y);
 p.y=mix(p.y,.016+(p.y-.016)*1.093,neck);
 p.z+=.044*std::clamp(z/1.291,0.,1.);
 p.z+=arm*(z-1.255)*(.074+.103*bell(x,.204,.072));
 // A shared neck boundary is transformed identically on both sides.
 return p;
}
static void polish(const Input& d, vector<V>& pts){
    vector<vector<Id>> links(pts.size());
    for(size_t j=0;j<d.tris.size();++j)if(!d.slots[j]){
        const auto& tri=d.tris[j];
        for(int k=0;k<3;++k)links[tri[k]].push_back(tri[(k+1)%3]);
    }
    for(int pass=0;pass<4;++pass){
       vector<V> before=pts;
       for(size_t i=0;i<pts.size();i++)if(!links[i].empty()){
          auto q=d.pos[i];double w=step(-.041,-.057,q.y)*step(.021,.006,std::abs(q.x))
                                 *step(1.358,1.369,q.z)*step(1.415,1.395,q.z);
          V s;for(auto id:links[i])s=s+before[id];
          pts[i]=mix(before[i],s/double(links[i].size()),.49*w);
       }
    }
}
static V male(V p){
 if(p.z>=1.372)return feature(p);
 if(p.z<=1.29)return trunk(p);
 double face=std::max(step(1.322,1.365,p.z),step(-.009,-.051,p.y));
 return mix(trunk(p),feature(p),face);
}
static V athletic(V p,V base){
 double x=std::abs(base.x),z=base.z,s=base.x<0?-1.:1.;
 if(z>1.32)return p;
 double arm=step(.1,.16,x)*step(1.108,1.205,z);
 double shoulder=step(.055,.158,x)*step(1.13,1.226,z);
 double waist=.114*bell(z,1.05,.119)-.096*bell(z,.842,.142);
 p.x+=p.x*waist*(1.-arm);
 p.x+=s*(.016*shoulder+.018*step(.24,.525,x)*arm);
 p.y+=(-.016*bell(z,.904,.135)+.007*bell(z,1.064,.083))*step(.025,.115,base.y);
 p.y+=.004*bell(z,.887,.144)*step(.0,-.054,base.y);
 p.z+=.004*shoulder*bell(x,.155,.058);
 if(arm>.0){
  double elbow=bell(x,.318,.027),wrist=bell(x,.508,.027);
  double upper=bell(x,.224,.068),lower=bell(x,.376,.048);
  double relief=.114*upper+.13*lower-.04*elbow-.07*wrist;
  p.y+=(base.y-.03)*relief*arm;
  p.y+=.003*arm*elbow*step(.029,.046,base.y);
  p.z+=(base.z-1.255)*relief*arm;
  p.z+=.003*arm*lower*step(1.246,1.271,base.z);
 }
 double knee=bell(z,.454,.029);
 p.y-=.0033*knee*step(.028,.002,base.y);
 p.x+=s*(x-.071)*(.063*bell(z,.386,.068)-.032*bell(z,.451,.023));
 return p;
}
static void closeScalp(const Input& in,const vector<V>& pts,const std::filesystem::path& dest,bool man){
 const int rings=16;
 const V center={0.,.006,1.438};
 const V radius={.077,man?.084:.090,.093};
 const V pole=unit({0.,.79,.66});
 vector<V> vertices;
 vector<Face> tris;
 Id N=Id(in.rim.size()),first=Id(pts.size());
 for(int pass=1;pass<rings;pass++){
   double s=double(pass)/rings;
   for(Id k=0;k<N;++k){
     V p=in.pos[in.rim[k]];
     V q=p-center;
     V a={q.x/radius.x,q.y/radius.y,q.z/radius.z};
     V b=unit(mix(unit(a),pole,s));
     b=b*mix(length(a),1.,step(0.,.45,s));
     V r=center+V{b.x*radius.x,b.y*radius.y,b.z*radius.z};
     vertices.push_back(man?male(r):r);
   }
 }
 V last=center+V{0.,pole.y*radius.y,pole.z*radius.z};
 vertices.push_back(man?male(last):last);
 for(int j=0;j<rings-1;++j)for(Id i=0;i<N;++i){
    Id next=(i+1)%N;Id a=j==0?in.rim[i]:first+(j-1)*N+i;
    Id b=j==0?in.rim[next]:first+(j-1)*N+next;
    Id c=first+j*N+i,d=first+j*N+next;
    tris.push_back({b,a,c});tris.push_back({b,c,d});
 }
 Id base=first+(rings-2)*N;
 for(Id i=0;i<N;++i)tris.push_back({base+(i+1)%N,base+i,base+N});
 save(dest/"cap.xyz",vertices);
 std::ofstream out(dest/"cap.tri",std::ios::binary);out.write((char*)tris.data(),tris.size()*sizeof(Face));
 if(!out)throw std::runtime_error("cap write");
}

// Work in the sagittal plane. The jaw angle is carried through the neck ring,
// while the brow, teeth and interior oral volume stay in their original frame.
static V refineProfile(V p){
 const double x=std::abs(p.x),h=p.z-.044,y=p.y;
 if(h<=1.26)return p;
 const double anterior=step(-.020,-.054,y)*step(1.283,1.318,h);
 const double chin=step(1.373,1.331,h)*anterior;
 const double edge=std::clamp((y+.053)/.05,0.,1.);
 const double lift=.0157*std::pow(edge,1.12)*step(.043,.004,y);
 const double low=step(1.269,1.326,h)*step(1.389,1.33,h);
 p.z+=lift*low*step(.066,.035,x);
 p.z+=.0013*bell(x,.039,.026)*bell(h,1.354,.024)*step(.05,-.006,y);
 p.z+=.0041*step(1.352,1.324,h)*step(.013,-.032,y)*step(1.29,1.322,h);
 p.y-=.00415*chin;
 p.y-=.00237*bell(h,1.3568,.0124)*bell(x,0.,.028)*anterior;
 p.y-=.00024*bell(h,1.3574,.0034)*bell(x,0.,.018)*anterior;
 // Preserve the projected bridge through the smoothing pass. Flare across the tip;
 // approach the radix gradually instead of translating the whole mid-face.
 const double bridge=.00162*bell(h,1.389,.0133);
 const double tip=.00719*bell(h,1.3787,h<1.3787?.0132:.0104);
 const double base=.00222*bell(h,1.366,.0091);
 p.y-=anterior*((bridge+tip)*bell(x,0.,.0129)+base*bell(x,0.,.017));
 p.y+=anterior*bell(x,0.,.021)*(.0011*bell(h,1.355,.007)+.0015*bell(h,1.368,.006)-.00048*bell(h,1.378,.0053));
 // Carry the mental pad forward on the jaw line, with only a short turn to the lip.
 const double plane=bell(x,0.,.022)*anterior;
 const double rh=p.z-.044;
 p.y-=plane*(.00032*bell(rh,1.334,.0063)+.00182*bell(rh,1.345,.0059)-.00065*bell(rh,1.351,.0026));
 p.z+=plane*(.00109*bell(rh,1.330,.0074)-.00162*bell(rh,1.333,.0049)*step(-.051,-.061,p.y));
 const double edgeLine=bell(x,.039,.028)*bell(h,1.35,.026);
 p.z+=edgeLine*(.0023*bell(y,.002,.011)-.0014*bell(y,-.015,.014));
 p.x*=1.-.021*bell(h,1.336,.014)*anterior;
 p.x*=1.-.017*bell(h,1.37,.032)*step(.025,-.028,y);
 return p;
}

static void run(const Input& d,bool man,const std::filesystem::path& root){
 auto dest=root/(man?"Kirito":"Asuna");
 std::filesystem::create_directories(dest);
 vector<V> pos=studyModel(d),joints=d.rest,delta=d.delta;
 if(man){
   for(auto& p:pos)p=male(p);
   for(auto& p:joints)p=male(p);
   polish(d,pos);
   vector<double> w(pos.size());
   for(size_t i=0;i<pos.size();++i){
      V p=d.pos[i];
      w[i]=step(1.035,1.10,p.z)*step(1.245,1.21,p.z)*step(.132,.093,std::abs(p.x))*step(.006,-.024,p.y);
   }
   fair(d,pos,w,24);
   for(size_t t=0;t<delta.size();++t)if(length(delta[t])>1.e-10){
        auto q=d.pos[t%d.pos.size()];delta[t]=male(q+delta[t])-male(q);
   }
 }
 smoothSurface(d,pos,man);
 if(man){
   for(size_t i=0;i<pos.size();++i)pos[i]=athletic(pos[i],d.pos[i]);
   for(size_t i=0;i<joints.size();++i)joints[i]=athletic(joints[i],d.rest[i]);
 }
 // The source uses layered eye materials. Place these layers at different depths
 // in the exchange mesh, independent of any viewer-specific draw-order convention.
 vector<double> layer(pos.size(),0.);
 for(size_t i=0;i<d.slots.size();++i){
    Id id=d.slots[i];
    if(id==7||id==8||id==9)for(auto j:d.tris[i])layer[j]=id==7?.00022:-.00116;
 }
 for(size_t i=0;i<pos.size();i++)pos[i].y+=layer[i];
 if(man){
     for(auto& v:pos)v=refineProfile(v);
     for(auto& v:joints)v=refineProfile(v);
     for(size_t j=0;j<delta.size();++j)if(length(delta[j])>1.e-10){
        V q=male(d.pos[j%d.pos.size()]);
        delta[j]=refineProfile(q+delta[j])-refineProfile(q);
     }
 }
 Reduction reduction(d);reduction.apply(pos,dest/"remap.bin");
 save(dest/"body.xyz",pos);save(dest/"rest.xyz",joints);save(dest/"delta.xyz",delta);
 closeScalp(d,pos,dest,man);
 std::cout<<dest<<" body "<<pos.size()<<" morph "<<delta.size()/pos.size()<<" rear rim "<<d.rim.size()<<'\n';
}
}
int main(int argc,char**args)try{
 if(argc!=3)throw std::runtime_error("forms input.bin output-folder");
 forms::Input d(args[1]);
 for(bool male:{false,true})forms::run(d,male,args[2]);
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
