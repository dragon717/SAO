// Offline Eulerian smoke pass. Grid spacing and velocities in SI units.
// Finite-volume style split: RK2 advection, temperature, momentum from
// moving nozzles, vorticity confinement, approximate pressure projection.
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>
using namespace std;
struct V {
 float x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float a)const{return {x*a,y*a,z*a};}
 float length()const{return sqrt(x*x+y*y+z*z);}
 V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
};
struct Cell {
 V v;
 float d,T;
 Cell operator+(Cell a)const{return {v+a.v,d+a.d,T+a.T};}
 Cell operator*(float a)const{return {v*a,d*a,T*a};}
};
struct Flow {
 int nx,ny,nz,px,py,n;float h;V origin;int mode;
 vector<Cell> a,b;
 vector<float> mag,press,nxt,div;
 vector<V> curl;
 Flow(int x,int y,int z,float s,V o,int m):nx(x),ny(y),nz(z),px(y*z),py(z),n(x*y*z),h(s),origin(o),mode(m),a(n),b(n),mag(n),press(n),nxt(n),div(n),curl(n){
  for(auto &cell:a)cell.v=ambient(0);
  b=a;
 }
 V ambient(float t) const {if(mode==3)return {-1.48f,.17f*sinf(6.03f*t),.28f};if(mode==1)return {.033f,.024f,0.f};if(mode==2)return {1.15f,.47f,0};return {-3.45f-.47f*cosf(.53f*t),.56f*sinf(.47f*t)-.3f,.26f};}
 Cell sample(V p)const{
  float X=clamp(p.x,.001f,nx-1.001f),Y=clamp(p.y,.001f,ny-1.001f),Z=clamp(p.z,.001f,nz-1.001f);
  int i=int(X),j=int(Y),k=int(Z);
  X-=i;Y-=j;Z-=k;
  auto z=[&](int q){return a[q]*(1-Z)+a[q+1]*Z;};
  auto y=[&](int q){return z(q)*(1-Y)+z(q+py)*Y;};
  int q=i*px+j*py+k;
  return y(q)*(1-X)+y(q+px)*X;
 }
 void inject(V loc,float rad,V velocity,float smoke,float heat){
  V c=(loc-origin)*(1/h);int r=ceil(1.44f*rad/h);
  for(int i=max(2,int(c.x)-r);i<=min(nx-3,int(c.x)+r);++i)
  for(int j=max(2,int(c.y)-r);j<=min(ny-3,int(c.y)+r);++j)
  for(int k=max(1,int(c.z)-r);k<=min(nz-3,int(c.z)+r);++k){
    V d=V{float(i),float(j),float(k)}-c;float q=d.length()*h/rad;
    float fade=clamp((1.21f-q)*1.85f,0.f,1.f);fade=fade*fade*(3-2*fade);
    int ix=i*px+j*py+k;
    Cell&r0=a[ix];r0.v=r0.v*(1-fade)+velocity*fade;
    r0.d=max(r0.d,smoke*fade);r0.T=max(r0.T,heat*fade);
  }
 }
 #define EACH for(int i=1;i<nx-1;i++)for(int j=1;j<ny-1;j++)for(int k=1;k<nz-1;k++)
 void step(float t,float dt,const V* vents,float*out){
  float s=dt/h;
  V wind=ambient(t);
  for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
   for(int k=0;k<nz;k++){
    int ix=i*px+j*py+k;
    if(i==0||i==nx-1||j==0||j==ny-1||k==0||k==nz-1){a[ix]={wind,0,0};b[ix]=a[ix];}
   }
  }
  if(mode==0)for(int j=0;j<4;j++){
   float phase=4.55303f*t+j*1.71f;
   float pulse=.73f+.16f*cosf(phase)+.11f*sinf(phase*2.4f);
   float r=j==0?.396f:j==3?.279f:.314f;
   V v={-.21f+.47f*cosf(2*phase),.41f*sinf(phase),4.28f*pulse+1.74f};
   inject(vents[j],r,v,(j==3?.72f:1.4f)*pulse,1.74f*pulse);
  }
  if(mode==1)for(int j=0;j<15;j++){
   float phase=j*1.915f;
   float q=.63f+.22f*sin(phase+7*t)+.12f*cosf(j+11.7f*t)+.1f*cosf(17*t-.61f*j);
   V v={.123f*cosf(2.1f*phase+6.1f*t),.052f*sinf(j+3.7f*t),.39f+q*.92f};
   V p={-.403f+.058f*j,.083f*sinf(phase)+.028f*cosf(1.4f*j),.07f+.014f*cosf(.83f*j)};
   inject(p,.045f+.024f*(1+cosf(j*2.23f+t*3)),v,1.35f*q,1.65f*q);
  }
  if(mode==3 && t>=0 && t<.455f){
   float pulse=clamp(1.f-(t-.31f)*6.9f,0.f,1.f);
   inject({-.056f,.0f,.0f},.088f,{-.78f-7.46f*pulse,.3f*cosf(34*t),.43f*sinf(49*t)},pulse*1.2f,.096f*pulse);
  }
  if(mode==2 && t>=0 && t<.185f)for(int j=0;j<27;j++){
   float ff=j*.2327f,sp=.71f+.29f*cosf(ff*5.3f+1.3f);
   V v={cosf(ff)*2.8f*sp,sinf(ff)*2.8f*sp,1.6f*sp};
   inject({.85f*cosf(ff),.85f*sinf(ff),.14f},.235f,v,1.18f*sp,.09f);
  }
  float cool=expf(-dt*(mode==1?2.16f:.78f)),decay=expf(-dt*(mode==1?1.48f:(mode==2?1.25f:(mode==3?.919f:.195f))));
  float drag=1-expf(-dt*(mode==1?.65f:mode==2?1.2f:.81f));
  float heat=mode==1?8.8f:mode==2?.13f:5.32f;
  EACH{
   int ix=i*px+j*py+k;
   V p{float(i),float(j),float(k)};
   V vm=sample(p-a[ix].v*(.5f*s)).v;
   Cell q=sample(p-vm*s);
   q.d*=decay;q.T*=cool;
   q.v=q.v*(1-drag)+wind*drag;
   q.v.z+=dt*(q.T*heat-(mode==2?q.d*1.18f:0.f));
   b[ix]=q;
  }
  EACH{
   int ix=i*px+j*py+k;
   V x=b[ix+px].v-b[ix-px].v,y=b[ix+py].v-b[ix-py].v,z=b[ix+1].v-b[ix-1].v;
   V w=V{y.z-z.y,z.x-x.z,x.y-y.x}*.5f;
   mag[ix]=w.length();curl[ix]=w;
  }
  float conf=mode==1?18.f:mode==2?6.35f:mode==3?12.4f:7.22f;
  EACH{
   int q=i*px+j*py+k;
   V grad{mag[q+px]-mag[q-px],mag[q+py]-mag[q-py],mag[q+1]-mag[q-1]};
   b[q].v=b[q].v+grad.cross(curl[q])*(dt*conf/(grad.length()+.00001f));
  }
  EACH{
   int q=i*px+j*py+k;
   div[q]=.5f*(b[q+px].v.x-b[q-px].v.x+b[q+py].v.y-b[q-py].v.y+b[q+1].v.z-b[q-1].v.z);
   press[q]*=.4f;
  }
  for(int it=0;it<13;it++){
   EACH{
    int q=i*px+j*py+k;
    nxt[q]=(press[q+px]+press[q-px]+press[q+py]+press[q-py]+press[q+1]+press[q-1]-div[q])*(1.f/6.f);
   }
   press.swap(nxt);
  }
  EACH{
   int q=i*px+j*py+k;
   V g{press[q+px]-press[q-px],press[q+py]-press[q-py],press[q+1]-press[q-1]};
   Cell r=b[q];r.v=r.v-g*.5f;
   if(mode==2 && k<3)r.v.z=max(0.f,r.v.z);
   float v=r.v.length();if(v>9.f)r.v=r.v*(9.f/v);
   a[q]=r;
   float dmin=std::min({i,nx-i-1,j,ny-j-1,nz-k-1})*.112f;
   float f=min(dmin,1.f);
   float value=mode==1?r.T:r.d;
   value*=f*f*(3-2*f);if(mode==3)value*=min(1.f,i*.045f)*min(1.f,max(.0f,1.41f-t)*3.f);
   if(value<.005f)value=0.f;
   out[q]=value;
  }
 }
};
extern "C" Flow* create(int x,int y,int z,float h,float a,float b,float c,int mode){return new Flow(x,y,z,h,V{a,b,c},mode);}
extern "C" void frame(Flow*flow,float t,float dt,V *p,float*out){flow->step(t,dt,p,out);}
extern "C" void release(Flow*flow){delete flow;}

