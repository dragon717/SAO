#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <zlib.h>
using Byte=unsigned char;
using Bytes=std::vector<Byte>;
static void u32(Bytes& b,uint32_t a){
 for(int i=24;i>=0;i-=8)b.push_back((a>>i)&255);
}
static void chunk(Bytes& b,const char* name,const Bytes& data){
 u32(b,data.size());size_t start=b.size();
 b.insert(b.end(),name,name+4);b.insert(b.end(),data.begin(),data.end());
 u32(b,crc32(0,b.data()+start,4+data.size()));
}
static void pack(const std::filesystem::path& p){
 unsigned w,h;std::ifstream f(p,std::ios::binary);
 f.read((char*)&w,4);f.read((char*)&h,4);
 if(!f||w!=h||!w||w>8192)throw std::runtime_error("bad mask");
 Bytes src(size_t(w)*h*2);
 if(!f.read((char*)src.data(),src.size()))throw std::runtime_error("incomplete");
 const auto id=p.stem().string();
 const bool iris=id=="mask-0-8"||id=="mask-0-9";
 const int r=w<=1024?1:w/1024;
 const unsigned W=w/r,H=h/r;
 Bytes pixels;pixels.reserve((4*W+1)*H);
 for(unsigned y=0;y<H;y++){
  pixels.push_back(0);
  for(unsigned x=0;x<W;x++){
   float a=0,l=0;
   for(int j=0;j<r;++j)for(int i=0;i<r;++i){
    size_t offset=((size_t(h-1-y*r-j))*w+x*r+i)*2;
    a+=src[offset];l+=src[offset+1];
   }
   float g=iris?(.114f+.46f*std::sqrt(l/(255.f*r*r))):1.f;
   uint8_t c=(uint8_t)std::round(255.f*(1.055f*std::pow(g*g,1.f/2.4f)-.055f));
   pixels.insert(pixels.end(),{c,c,c,uint8_t(std::round(a/(r*r)))});
  }
 }
 Bytes ihdr;u32(ihdr,W);u32(ihdr,H);ihdr.insert(ihdr.end(),{8,6,0,0,0});
 uLongf count=compressBound(pixels.size());Bytes compressed(count);
 if(compress2(compressed.data(),&count,pixels.data(),pixels.size(),7)!=Z_OK)throw std::runtime_error("compression");
 compressed.resize(count);
 Bytes png{137,80,78,71,13,10,26,10};
 chunk(png,"IHDR",ihdr);chunk(png,"IDAT",compressed);chunk(png,"IEND",{});
 std::ofstream out("geom/"+id+".png",std::ios::binary);out.write((char*)png.data(),png.size());
 if(!out)throw std::runtime_error("write");
}
int main(){for(auto entry:std::filesystem::directory_iterator("geom"))if(entry.path().extension()==".rg")pack(entry.path());}
