#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace std;
constexpr int N=64,Y=64,Z=4096,L=262144;
struct V{
 float x,y,z;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float a)const{return{x*a,y*a,z*a};}
};
float len(V a){return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);}
V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float sat(float x){return clamp(x,0.f,1.f);}
float smooth(float x){x=sat(x);return x*x*(3-2*x);}
template<class T>T mix(T a,T b,float f){return a+(b-a)*f;}
V u[L],v[L],q[L],b[L],curl[L]; // velocity in cells/step; q = heat, soot, unburnt fuel
float divg[L],mag[L],p[L],w[L];
#define CELLS for(int z=1;z<63;z++)for(int y=1;y<63;y++)for(int x=1,i=z*Z+y*Y+1;x<63;x++,i++)
V sample(V *a,V r){
 float x=clamp(r.x,0.f,62.999f),y=clamp(r.y,0.f,62.999f),z=clamp(r.z,0.f,62.999f);
 int i=int(x)+Y*int(y)+Z*int(z);x-=int(x);y-=int(y);z-=int(z);
 auto line=[&](int j){return mix(a[j],a[j+1],x);};
 return mix(mix(line(i),line(i+Y),y),mix(line(i+Z),line(i+Z+Y),y),z);
}
V grad(float*a,int i){return V{a[i+1]-a[i-1],a[i+Y]-a[i-Y],a[i+Z]-a[i-Z]}*.5f;}
bool burst;
void step(int t){
 float phase=t*.09817477f;
 CELLS{
 V r{float(x),float(y),float(z)};
 V back=r-sample(u,r-u[i]*.5f);
 v[i]=sample(u,back)*.967f;
 b[i]=sample(q,back);
 }
 CELLS{
 V a=v[i+1]-v[i-1],d=v[i+Y]-v[i-Y],e=v[i+Z]-v[i-Z];
 curl[i]=V{d.z-e.y,e.x-a.z,a.y-d.x}*.5f;mag[i]=len(curl[i]);
 }
 CELLS{
 V g=grad(mag,i);
 u[i]=v[i]+cross(g*(.36f/(len(g)+.001f)),curl[i]);
 V h=b[i];
 float burn=min(h.z,.15f+.06f*sinf(x*.72f+phase*9+y*.34f));
 h={min(1.4f,h.x*(burst?.906f:.901f)+burn*.68f),min(1.f,h.y*(burst?.975f:.958f)+burn*.12f+h.x*.019f),h.z-burn};
 u[i].z+=h.x*(burst?.116f:.22f)+h.y*.035f;
 float X=x-31.5f,D=y-31.5f;
 if(!burst&&z<10){
 for(int k=0;k<7;k++){
 float a=k*2.4f+phase,rad=k?9+2*sin(phase*5+k):0;
 float dx=X-rad*cosf(a),dy=D-rad*sinf(a),dz=z-3;
 float f=expf(-.067f*(dx*dx+dy*dy)-dz*dz*.16f)*(.62f+.36f*sinf(phase*7+k*7.2f));
 h.x=max(h.x,f*1.4f);h.z=max(h.z,f*1.22f);
 u[i]=mix(u[i],V{.68f*sin(phase*5+k),.63f*cos(phase*6-k),1.9f+f*1.2f},f);
 }}
 if(burst&&t<6){
 V R{X,D,z-20.f};float r=len(R);
 float f=expf(-r*r/61.f);
 float n=.55f+.23f*sinf(.47f*x+.32f*z)+.22f*cosf(.59f*y-.37f*x)+.18f*sinf(z*.83f+y*.42f);
 h.x=max(h.x,f*(1.7f+n));h.z=max(h.z,f*(.7f+n)*1.36f);
 V turbulence{.19f*cosf(y*.42f+z*.27f)+.12f*sinf(y*.74f-z*.46f),
 .22f*sinf(z*.38f-x*.32f)+.14f*cosf(z*.56f+x*.77f),
 .2f*sinf(x*.43f+y*.38f)+.13f*cosf(x*.73f-y*.81f)};
 u[i]=u[i]+R*((.16f+.38f*n)*expf(-r*r/430.f)/(r+.5f))+turbulence*expf(-r*r/650.f)+V{0,0,.13f};
 }
 q[i]=h;
 }
 CELLS{
 divg[i]=.5f*(u[i+1].x-u[i-1].x+u[i+Y].y-u[i-Y].y+u[i+Z].z-u[i-Z].z);
 if(burst&&t<7)divg[i]-=.075f*q[i].x;
 }
 // Open boundaries, warm-started Jacobi pressure solve
 for(int k=0;k<12;k++){
 float *a=k%2?w:p,*c=k%2?p:w;
 CELLS c[i]=(a[i+1]+a[i-1]+a[i+Y]+a[i-Y]+a[i+Z]+a[i-Z]-divg[i])/6;
 }
 CELLS u[i]=u[i]-grad(p,i);
}
int main(int argc,char**argv){
 burst=argv[1][0]=='b';
 vector<V> frames(64*L);
 for(int t=burst?0:-96;t<64;t++){
 step(t);
 if(t< -16)continue;
 V *dst=frames.data()+((t+64)%64)*L;
 CELLS{
 float fade=smooth((63-z)/10.f)*smooth(min({x,y,63-x,63-y})/7.f)*smooth(z/(burst?6.f:2.f));
 if(burst)fade*=smooth((63-t)/15.f);
 V h=q[i];
 float heat=h.x;
 V out{smooth((heat-.255f)*1.85f),sat(h.y*1.9f)*(1-.85f*smooth(heat*1.6f)),sat(heat*.88f)};
 if(burst){
 // Thin cooler luminous filaments in soot near receding flame front.
 out.x+=.13f*smooth((heat-.08f)*10)*smooth((.33f-heat)*8)*smooth((h.y-.15f)*7);
 out.x=sat(out.x);
 }
 out=out*fade;
 dst[i]=!burst&&t>=48?mix(out,dst[i],smooth((t-48)/15.f)):out;
 }}
 FILE*f=fopen(burst?"burst.raw":"flame.raw","wb");
 for(int t=0;t<64;t++){
 V *src=frames.data()+t*L;
 unsigned char pixels[L*4]={};
 for(int x=0;x<64;x++)for(int y=0;y<64;y++){
 float tau=0;
 for(int z=63;z>=0;z--){
 V a=src[x+Y*y+Z*z];tau+=a.y*.09f+a.x*.025f;
 auto d=pixels+4*(z*64+x+4096*y);
 d[0]=roundf(a.x*255);d[1]=roundf(a.y*255);d[2]=roundf(a.z*255);d[3]=roundf(255*expf(-tau));
 }}
 fwrite(pixels,1,sizeof pixels,f);
 }fclose(f);
}
