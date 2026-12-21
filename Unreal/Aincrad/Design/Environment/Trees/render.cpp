#include <algorithm>
#include <cmath>
using namespace std;
extern "C" void draw(int n,int w,unsigned char* out,float*depth,int size,unsigned char* tex,float* verts,int* indices){
 for(int i=0;i<n;i++){
 auto a=verts+indices[3*i]*6,b=verts+indices[3*i+1]*6,c=verts+indices[3*i+2]*6;
 float x=b[0]-a[0],y=b[1]-a[1],u=c[0]-a[0],v=c[1]-a[1],d=x*v-y*u;
 if(abs(d)<1e-6f) continue;
 for(int j=max(0,(int)min({a[1],b[1],c[1]}));j<=min(w-1,(int)max({a[1],b[1],c[1]}));j++)
 for(int k=max(0,(int)min({a[0],b[0],c[0]}));k<=min(w-1,(int)max({a[0],b[0],c[0]}));k++){
 float dx=k+.5f-a[0],dy=j+.5f-a[1],s=(dx*v-dy*u)/d,t=(dy*x-dx*y)/d;
 if(s<0||t<0||s+t>1)continue;
 auto f=[&](int l){return a[l]*(1-s-t)+b[l]*s+c[l]*t;};
 int l=j*w+k;if(depth[l]>=f(2))continue;
 auto uv=[&](int q){return int(floor(f(q)*size))&(size-1);};
 auto src=tex+4*(uv(4)*size+uv(3));if(src[3]<110)continue;
 depth[l]=f(2);for(int h=0;h<3;h++)out[l*4+h]=min(255.f,src[h]*f(5));out[l*4+3]=255;
 }
 }
}
