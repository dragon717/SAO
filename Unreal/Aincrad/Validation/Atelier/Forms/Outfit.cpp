#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
struct Point{float x,y,z;};
static float fade(float a,float b,float x){
 float u=std::clamp((x-a)/(b-a),0.f,1.f);
 return u*u*(3.f-2.f*u);
}
// A small inward dent on the source skirt crossed its intended front panel.
// Only this separate garment is fitted here. No actor vertex is read or changed.
int main(int argc,char**argv){
 if(argc!=3)return 1;
 std::ifstream in(argv[1],std::ios::binary);
 std::ofstream out(argv[2],std::ios::binary);
 Point p;uint32_t skirt;unsigned changed=0,count=0;
 while(in.read((char*)&p,sizeof(p))){
   if(!in.read((char*)&skirt,sizeof(skirt)))return 2;
   ++count;
   if(skirt&&p.y<0.f){
      const float t=fade(.078f,.031f,std::abs(p.x))*fade(.774f,.81f,p.z)*fade(.912f,.883f,p.z);
      float front=-.052f-.0135f*fade(.844f,.905f,p.z)+1.02f*p.x*p.x;
      if(t>0&&p.y>front){
         p.y+=(front-p.y)*t; ++changed;
      }
   }
   out.write((char*)&p,sizeof(p));
 }
 std::cerr<<"separate skirt vertices adjusted: "<<changed<<" of "<<count<<" outfit vertices\n";
 return (changed&&in.eof()&&out)?0:3;
}
