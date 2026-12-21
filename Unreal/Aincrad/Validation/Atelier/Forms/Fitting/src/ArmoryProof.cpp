#include "FieldPortrait.h"
using namespace studioPhoto;

namespace {
unsigned accent[]={0xdcb67d,0x96e5ec,0xffaba9,0xe4c088};
const char* style[]={"黑剑","青晶剑","细剑","星盘法杖"};
const char* role[]={"桐人  ·  主手","双剑  ·  副手","亚丝娜  ·  主手","共用  ·  施法"};
const char* phase[]={"静息","引燃","汇聚","蓄满"};
Weapon piece(int j,double angle,double time,bool sheathed=false){
    Weapon w;w.state=sheathed?Weapon::State::Sheathed:Weapon::State::Gripped;
    w.tool=j==3?Tool::Spell:Tool::Sword;w.form=BladeForm(j%3);
    w.clock=time;w.axis=Z;w.across=X*std::cos(angle)+Y*std::sin(angle);return w;
}
void object(const Model& m,Geometry& g,V shift={},double zrot=0){
    for(const auto& part:m.w.parts)for(const auto& face:part.tris){
        const int id=int(face.tone);auto tone=pigment(id);double k=(face.tone-id);
        double intensity=.14+1.23*k;
        auto channel=[&](double linear){return unsigned(255.*std::pow(sat(linear*intensity),.455)+.5);};
        auto rgb=(channel(tone.r)<<16)+(channel(tone.g)<<8)+channel(tone.b);
        if(!rgb)rgb=0x010101;
        auto roll=[&](V v){return V{v.x*std::cos(zrot)+v.z*std::sin(zrot),v.y,v.z*std::cos(zrot)-v.x*std::sin(zrot)};};
        V normal=roll(unit(cross(face.b-face.a,face.c-face.a)));
        float rough=float(.67-.38*tone.metal);
        if(id==dye::Silver||id==dye::Steel)rough=.243f;
        if(id==dye::DarkGold||id==dye::Brass||id==dye::Gold)rough=.275f;
        if(id==dye::Deep||id==dye::Inlay||id==dye::RubyCut||id==dye::Ice||id==dye::Quartz)rough=.155f;
        for(auto v:{face.a,face.b,face.c}){
            g.indices.push_back(unsigned(g.points.size()));
            Portrait::add(g,shift+roll(v),normal,rgb,rough);
            auto& sample=g.points.back();
            sample.tone=float(std::min(4.,tone.glow*intensity));
            sample.m=float(1+id);sample.u=float(v.x+.71*v.y);sample.v=float(v.z+.21*v.y);
        }
    }
}
void paint(Workshop& camera,Plate& tile,int j,double fill,double time,double angle,int mode){
    Model model;
    auto w=piece(j,angle,time);
    drawWeapon(model,w,dye::Dew,fill);
    Geometry g;
    Camera c;c.floor=-4;c.light=-.78;c.backdrop=.15;
    if(!mode){
        c.center=Z*(j==3?.05:.421);c.span=1.355;c.shadowSpan=.87;
        c.eye=c.center+V{.06,-3.,.105};object(model,g);
    }else if(mode==1){
        double twist=j==3?-.295:-.49;
        double at=j==3?.464:.061;
        c.center={std::sin(twist)*at,0,std::cos(twist)*at};
        c.span=j==3?.422:.459;c.eye=c.center+V{.30,-2.5,.43};
        c.shadowSpan=.47;object(model,g,{},twist);
    }else{
        c.center=Z*.433;c.span=.57;c.shadowSpan=.61;
        c.eye=c.center+V{.21,-2.8,.17};object(model,g);
    }
    camera.paint(g,c,tile);
}
void photos(const std::string& stem){
    constexpr int w=418,h=1300;
    Workshop camera(w,h,2,2048);Plate tile(w,h);
    Plate full(w*4,h+122);full.rectangle(0,0,full.width,full.height,0x111820);
    for(int k=0;k<4;k++){
        paint(camera,tile,k,0,1.37,.14+.10*k,0);
        full.insert(tile,k*w,0);
        full.type(style[k],k*w+w*.5,h+56,32,accent[k],2,true,true);
        full.type(role[k],k*w+w*.5,h+93,21,0xd3d1ca,1.,true);
        if(k)full.rectangle(k*w,0,1,h,0x344049);
    }
    full.png(stem+"-full.png");
    constexpr int x=820,y=618;
    Workshop close(x,y,2,2048);Plate detail(x,y),sheet(2*x,2*y);
    for(int j=0;j<4;++j){
        paint(close,detail,j,0.,1.04,j==3?.24:-.19,1);
        sheet.insert(detail,j%2*x,j/2*y);
    }
    sheet.png(stem+"-hilts.png");
    Workshop stages(492,706,2,1536);Plate a(492,706),strip(1968,772);
    strip.rectangle(0,0,strip.width,strip.height,0x0e171f);
    for(int i=0;i<4;i++){
        constexpr double q[]={0.,.153,.58,1.};
        paint(stages,a,3,q[i],.3+.46*i,.23,2);
        strip.insert(a,492*i,0);strip.type(phase[i],246+i*492,748,25,accent[1],3,true,true);
    }
    strip.png(stem+"-staff.png");
}
}
int main(int argc,char** argv){
    assert(argc>=3);
    if(std::string(argv[2])!="film"){photos(argv[2]);return 0;}
    constexpr int width=1728,height=972;
    Workshop camera(width,height,2,2048);
    Plate tile(width,height);
    for(int k=0;k<4;++k){
        const bool wand=k==3;
        const int frames=wand?300:210;
        for(int n=0;n<frames;++n){
            double t=n/60.,u=n/double(frames);
            double near=smooth((u-.24)/.23)*(wand?1.:1.-smooth((u-.694)/.2));
            double angle=wand?.21+.39*std::sin(t*1.77):1.01*std::sin(t*2.24-.51);
            double roll=wand?1.27-1.087*near:1.242-.57*near;
            double charge=wand?sat((t-2.05)/1.65)*(1.-smooth((t-4.52)/.31)):
                smooth((t-2.46)/.89)*(1.-smooth((t-3.35)/.15));
            V target{0,0,wand?.042+near*.417:.42-.381*near};
            auto weapon=piece(k,angle,t);
            weapon.release=wand && n==272;
            Model model;drawWeapon(model,weapon,dye::Dew,charge);
            Geometry g;object(model,g,{},roll);
            Camera c;c.floor=-4;c.light=-.78+.24*std::sin(t*.83);
            c.backdrop=.11;
            c.center=V{std::sin(roll),0,std::cos(roll)}*target.z;
            c.span=wand?.852-.400*near:.827-.363*near;
            c.shadowSpan=c.span;
            c.eye=c.center+V{.25*std::cos(t*1.31),-2.71,.177+.31*near};
            camera.paint(g,c,tile);
            tile.type(style[k],70,85,36,accent[k],2.,false,true);
            tile.type(role[k],72,125,21,0xd8dadf,.9);
            if(wand && t>1.36){
                int step=charge<.02?0:charge<.2?1:charge<1.?2:3;
                tile.type(t>4.52?"释放":phase[step],width-147,height-77,24,0xe5e9e8,3.,false);
            }
            if(std::fwrite(tile.pixels.data(),1,tile.pixels.size(),stdout)!=tile.pixels.size())return 1;
        }
    }
}
