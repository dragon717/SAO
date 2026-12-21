#include "Director.h"
#include <fstream>
using namespace rehearsal;
namespace {
struct Transport {
    int width,height,paneW,paneH,top,leftEdge,gap;
    double scale;
    explicit Transport(bool proof):width(proof?1280:1920),height(proof?720:1080),
        paneW(proof?608:912),paneH(proof?570:855),top(proof?80:120),leftEdge(proof?30:45),
        gap(proof?4:6),scale(height/1080.){}
};
inline string timecode(int tick){
    return digits(tick/3600)+"′"+digits(tick/60%60)+"″"+digits(tick%60);
}
void fixedTitle(const Transport& t,Plate& plate,int n){
    auto& clip=score[n-1];double r=t.scale;
    plate.rectangle(0,0,t.width,t.height,0x10171e);
    plate.type(digits(n),50*r,78*r,44*r,0xd1aa6c,2*r,false,true);
    plate.rectangle(int(128*r),int(43*r),std::max(1,int(2*r)),int(36*r),0xae8f5b);
    plate.type(clip.title,r*160,r*79,r*38,0xefe8da,1.4*r,false,true);
    plate.type(clip.action,r*534,r*76,r*24,0xafc3d0,.74*r);
    plate.type(groupTitle(n),r*1523,r*76,r*23,0xb8c7d4,r*.57);
    plate.type("60   /   "+std::to_string(clip.frames)+" F",r*1749,r*75,r*18,0x8197a8,r*.29);
    for(int c:{0,1}){
        int x=t.leftEdge+(t.paneW+t.gap)*c;
        plate.type(c?"亚丝娜":"桐人",x+6*r,1033*r,26*r,0xefe8dc,.6*r,false,true);
        plate.type(c?"ASUNA":"KIRITO",x+135*r,1032*r,17*r,0x8ca4b9,2*r);
    }
}
void playTake(Duo& cast,Workshop& gpu,Transport t,int id,int ticks){
    auto n=score.at(id-1).frames;
    cast.reset();
    auto l=cast.camera(id,t.paneW/double(t.paneH));
    Plate film(t.width,t.height),frame(t.paneW,t.paneH);
    fixedTitle(t,film,id);
    int boundary=0;
    double minGap=1.e6;
    for(int k=0;k<n;k++){
        if(ticks&&k%ticks!=0&&k!=n-1)continue;
        double u=double(k)/(n-1);
        if(ticks)cast.reset();
        for(int c=0;c<2;++c){
            auto& actor=cast.performer(c);
            auto pose=cast.bank(c).read(id,u);
            auto camera=l.frame(pose);
            actor.simulate(pose);
            auto& geometry=actor.show(pose);
            Marks(geometry).apply(pose);
            // Perform a screen-space bound test on referenced, deformed points.
            // Do not count masked interior skin vertices as an out-of-shot.
            double hx=l.span*.5*frame.width/frame.height,hy=l.span*.5;
            double gap=5.;
            for(auto index:geometry.indices){
                auto pt=rgbpos(geometry.points[index])-camera.center;
                double d=std::min(hx-std::abs(dot(pt,l.right)),hy-std::abs(dot(pt,l.up)));
                gap=std::min(gap,d);
            }
            minGap=std::min(minGap,gap);
            if(gap<0.)++boundary;
            if(!ticks){
                gpu.paint(geometry,camera,frame);
                film.insert(frame,t.leftEdge+(t.paneW+t.gap)*c,t.top);
            }
        }
        if(ticks)continue;
        double r=t.scale;
        film.rectangle(int(1670*r),int(997*r),int(205*r),int(51*r),0x10171e);
        film.type(timecode(k),r*1697,r*1031,r*22,0xb9c5ce,r*1.7);
        int pad=t.leftEdge,barSize=t.width-pad*2;
        film.rectangle(pad,t.height-10,barSize,3,0x2e424e);
        film.rectangle(pad,t.height-10,int(barSize*u),3,0xd0ad77);
        if(std::getenv("TAKE_STILL")&&k==n/2)film.png("../frames/action"+digits(id)+".png");
        ok(fwrite(film.pixels.data(),1,film.pixels.size(),stdout)==film.pixels.size(),"stopped pipe");
    }
    std::cerr<<"CHAPTER "<<id<<" frames="<<n<<" margin_mm="<<minGap*1000<<" outside="<<boundary<<std::endl;
}
}
int main(int argc,char**argv)try{
    Duo cast;
    bool proof=std::getenv("SMALL")!=nullptr;
    int step=std::getenv("FRAME_AUDIT")?std::atoi(std::getenv("FRAME_AUDIT")):0;
    Transport t(proof);
    Workshop gpu(t.paneW,t.paneH,step||proof?1:2,proof?1536:2048);
    int firstKey=argc>1?atoi(argv[1]):1,lastKey=argc>2?atoi(argv[2]):61;
    ok(firstKey>=1&&lastKey<=61&&lastKey>=firstKey,"range");
    std::set<int> choices;
    if(auto arguments=std::getenv("PICKS")){
        std::istringstream pick(arguments);int value=0;
        while(pick>>value)choices.insert(value);
    }
    int elapsed=0;
    for(int id=firstKey;id<=lastKey;++id){
        if(!choices.empty()&&!choices.count(id))continue;
        std::cerr<<"Start "<<id<<" at "<<elapsed/60.<<" "<<score[id-1].title<<"\n";
        playTake(cast,gpu,t,id,step);elapsed+=score[id-1].frames;
    }
    std::cerr<<"TOTAL "<<elapsed<<" frames\n";
}catch(std::exception&e){std::cerr<<"motion test "<<e.what()<<"\n";return 1;}
