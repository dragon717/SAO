#include "Studio.h"
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <memory>
namespace proof {
using Path=std::filesystem::path;
struct Shot {
 char mode;
 std::string category;
 const char* file;
};
static std::string character(char c){return c=='a'?"亚丝娜":"桐人";}
static std::string name(char c){return c=='a'?"ASUNA":"KIRITO";}
static const std::array<Shot,3> views{{
    {'h',"头部与发型","01-头部四视图.png"},
    {'b',"独立素体","02-素体四视图.png"},
    {'d',"去除发型","03-无发素体四视图.png"}
}};
static Camera cameraFor(char who,char mode,double yaw){
    auto cam=view(who,mode,yaw);
    if(mode=='h'){
       bool k=who=='k';cam.center=k?V{0,.006,1.481}:V{0,.020,1.428};
       cam.span=k?.317:.318;
    }
    if(mode=='d'||mode=='b')cam.span=who=='k'?1.784:1.728;
    const double r=yaw*pi/180.;
    cam.eye=cam.center+V{std::sin(r),-std::cos(r),0}*2.7;
    cam.shadowSpan=cam.span*.86;cam.backdrop=.228;cam.light=-.508;
    return cam;
}
static std::string angle(int yaw){
    return yaw==0?"正面":yaw==40?"斜侧":yaw==90?"侧面":"背面";
}
static void still(const Path& to,const Shot& shot,int w,int ss){
    int h=int(std::round(w*(shot.mode=='h'?.935:1.054)));
    int border=w*.064, gap=std::max(4,w/67), title=w*.147, bar=w*.059;
    int width=4*w+2*border+3*gap,height=2*h+2*title+bar+2*border;
    Image sheet(width,height),tile(w,h);
    std::fill(sheet.pixels.begin(),sheet.pixels.end(),28);
    Geometry models[]={get('a',shot.mode),get('k',shot.mode)};
    Renderer r(w,h,ss,2048);
    for(int row=0;row<2;++row){
        char id=row?'k':'a';
        int y=border+row*(h+title+bar);
        double baseline=y+title*.55;
        sheet.type(character(id),border,baseline,w*.064,.952,.45,false,true);
        sheet.type(name(id),border+(row?.184:.247)*w,baseline-1,w*.034,.687,2.2,false,true);
        sheet.type(shot.category,width-border-.397*w,baseline,w*.042,.852,.4,true);
        sheet.type("C++   /   METAL",width-border-w*.144,baseline,w*.025,.575,1.0,true);
        int col=0;
        for(int a:{0,40,90,180}){
           auto c=cameraFor(id,shot.mode,double(a));
           r.paint(models[row],c,tile);
           tile.type(angle(a),w*.041,w*.071,w*.0335,.84,.5);
           sheet.insert(tile,border+(w+gap)*col++,y+title);
        }
    }
    sheet.png((to/shot.file).string());
}
static void garment(const Path& to,int w,int ss){
    int h=int(1.07*w),m=w*.064,g=w*.013,t=w*.118;
    Image frame(2*m+4*w+3*g,h+t+2*m),tile(w,h);
    std::fill(frame.pixels.begin(),frame.pixels.end(),28);
    frame.type("亚丝娜",m,m+t*.54,w*.059,.95,.3,false,true);
    frame.type("独立服装   /   分件检查",m+w*.257,m+t*.54,w*.036,.77,1.0);
    const char* groups[]={"Top","Skirt","Boots","Rings"};
    const char* names[]={"上衣","裙子","靴子","戒指"};
    Renderer r(w,h,ss,2048);
    for(int j=0;j<4;++j){
        auto p=open_asset("Asuna-Outfit",groups[j]);
        V lo{99,99,99},hi{-99,-99,-99};
        for(auto a:p.points){
            lo.x=std::min(lo.x,double(a.x));lo.y=std::min(lo.y,double(a.y));lo.z=std::min(lo.z,double(a.z));
            hi.x=std::max(hi.x,double(a.x));hi.y=std::max(hi.y,double(a.y));hi.z=std::max(hi.z,double(a.z));
        }
        auto c=view('a','b',0);
        c.center=(hi+lo)*.5;
        c.span=std::max({(hi.x-lo.x)*h/w,(hi.z-lo.z),(hi.y-lo.y)})*1.32;
        c.shadowSpan=c.span*.941;c.radius=c.span*.058;
        c.eye=c.center+(j==3?V{1.,-.45,.75}:V{j==0?.25:.65,-1.,.25});
        if(j==3){
           for(auto& a:p.points){
               auto q=(V{a.x,a.y,a.z}-c.center)*21.;
               a.x=q.x;a.y=q.y;a.z=q.z;
           }
           c.eye=c.eye-c.center;c.center={};c.span*=21;c.radius*=21;c.shadowSpan*=21;
        }
        r.paint(p,c,tile);
        tile.type(names[j],.05*w,.093*w,.038*w,.885,.1);
        frame.insert(tile,m+j*(w+g),m+t);
    }
    frame.png((to/"04-独立服装.png").string());
}
static double easeTurn(double t){
    const double ramp=.064;
    t=std::clamp(t,0.,1.);
    if(t<ramp)return t*t/(2*ramp*(1.-ramp));
    if(t>1.-ramp)return 1.-easeTurn(1.-t);
    return (t-ramp*.5)/(1.-ramp);
}
static void motion(int ss,int count){
    constexpr int w=904,h=904;
    Image film(1920,1080),tile(w,h);
    Geometry models[]={get('a','b'),get('k','b')};
    Renderer r(w,h,ss,2048);
    for(int block=0;block<2;++block){
        char mode=block?'b':'h';
        Image labels(1920,1080);
        std::fill(labels.pixels.begin(),labels.pixels.end(),28);
        for(int col=0;col<2;++col){
            char id=col?'k':'a';int x=44+col*928;
            labels.type(character(id),x,83,39,.95,.45,false,true);
            labels.type(name(id),x+(col?111:153),82,19,.7,2.2,false,true);
            labels.type(views[block].category,x+w-178,82,23,.855,.3,true);
        }
        for(int i=0;i<count;++i){
            double t=easeTurn((double(i)-6.)/(count-13.0));double yaw=360.*t;
            film.pixels=labels.pixels;
            for(int col=0;col<2;++col){
                int x=44+col*928;
                auto c=cameraFor(col?'k':'a',mode,yaw);
                r.paint(models[col],c,tile);
                film.insert(tile,x,123);
                char digits[24];snprintf(digits,sizeof digits,"%03d°",int(std::round(yaw)));
                film.type(digits,x+w-41,82,23,.71,.6,true);
                for(int y=1047;y<1050;++y){
                    auto first=film.pixels.begin()+film.width*y+x;
                    std::fill_n(first,w,58);std::fill_n(first,int(w*t),177);
                }
            }
            if(fwrite(film.pixels.data(),1,film.pixels.size(),stdout)!=film.pixels.size())throw std::runtime_error("encoding stopped");
            if(i%60==0)std::cerr<<"frame "<<(block*count+i)<<" / "<<2*count<<"\n";
        }
    }
}
}
int main(int argc,char**argv)try{
    if(argc!=4)throw std::runtime_error("Show [folder | -] size supersampling");
    int w=std::stoi(argv[2]),ss=std::stoi(argv[3]);
    std::string dir=argv[1];
    if(dir=="-")proof::motion(ss,w);
    else{
        std::filesystem::create_directories(dir);
        const int page=std::getenv("ONLY_PAGE")?std::atoi(std::getenv("ONLY_PAGE")):0;
        for(int i=0;i<3;++i)if(page==0||page==i+1)proof::still(dir,proof::views[i],w,ss);
        if(page==0||page==4)proof::garment(dir,w,ss);
    }
    return 0;
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 4;}
