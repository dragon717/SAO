#include "Play/Avatar.h"
#include "Load.h"
#include <iostream>
using namespace ain;
using namespace ain::play;
int main(){
 if(!setup())return 1;
 auto& asset=avatar::source();
 auto a=avatar::expressions(asset,0,0),b=avatar::expressions(asset,19.874,0),c=avatar::expressions(asset,8.433,1);
 if(a[8]>.04||a[9]>.04||b[8]<.98||b[9]<.98||c[43]<.35||c[44]<.35)return 2;
 double peak=0;int shapes[52]{};
 for(auto d:asset.deltas){
   shapes[d.key]++;
   if(d.key==8 || d.key==9)peak=std::max(peak,length(V{d.x,d.y,d.z}));
 }
 int active=0;for(auto n:shapes)active+=n>0;
 std::cout<<active<<" active morphs | blink "<<b[8]<<" / "<<b[9]<<" | lid delta "<<peak*1000<<" mm | smile "<<c[43]<<" / "<<c[44]<<"\n";
 for(double speed:{0.,1.4,3.8}){
   Model first,second;
   avatar::draw(first,{},0,0,0,0,Tool::Palm,right,0,0,speed);
   avatar::draw(second,{},0,0,0,0,Tool::Palm,right,.24,0,speed);
   V diff=first.w.parts.back().tris[6000].a-second.w.parts.back().tris[6000].a;
   std::cout<<speed<<" m/s sample shift "<<length(diff)*1000<<" mm\n";
   if(length(diff)<1e-5)return 3;
 }
 return peak>.002?0:4;
}
