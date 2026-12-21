#include <cmath>
#include <algorithm>
extern "C" void draw(double* p,int* f,int n,unsigned char* img,int w,float* z){
 for(int i=0;i<n;i++,f+=3){
 double *a=p+8*f[0],*b=p+8*f[1],*c=p+8*f[2];
 double u=b[0]-a[0],v=b[1]-a[1],r=c[0]-a[0],s=c[1]-a[1],d=u*s-v*r;
 if(fabs(d)<1e-7)continue;
 for(int y=std::max(0,int(std::min({a[1],b[1],c[1]})));y<=std::min(double(w-1),std::max({a[1],b[1],c[1]}));y++)
 for(int x=std::max(0,int(std::min({a[0],b[0],c[0]})));x<=std::min(double(w-1),std::max({a[0],b[0],c[0]}));x++){
 double l=((x-a[0])*s-(y-a[1])*r)/d,m=((y-a[1])*u-(x-a[0])*v)/d,h=1-l-m;
 if(l<0||m<0||h<0)continue;
 int j=y*w+x;double t=h*a[2]+l*b[2]+m*c[2];if(t<=z[j])continue;
 double U=h*a[6]+l*b[6]+m*c[6],V=h*a[7]+l*b[7]+m*c[7],gain=1.;
 if(U>.32 && U<.56){
  double x=(U-.375)*8;
  double e=.027+.012*sin(x*313)+.015*sin(x*1287)+.012*sin(x*4219);
  double r=std::clamp((fabs(x-.5)-.15)/.085,0.,1.);if(V<e*(.67-.67*r*r*(3-2*r)))continue;
 }else if(U>.09 && U<.28){
  double x=(U-.125)*8;
  double p=x*89+sin(V*86+x*14)*.52;
  if(fabs(2*x-1)>.67+.22*sin(p*1.67)+.11*cos(p*2.31))continue;
  gain=.98+.12*sin(p)+.073*sin(p*1.61);
 }else if(U>.56 && U<.79){gain=.94;}
 z[j]=t;
 for(int k=0;k<3;k++)img[3*j+k]=std::clamp(gain*(h*a[k+3]+l*b[k+3]+m*c[k+3]),0.,255.);
 }}}
