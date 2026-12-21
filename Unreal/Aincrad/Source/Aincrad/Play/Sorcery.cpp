#include "Storm.h"
#include "Draw.h"
#include "LegacySpell.h"
#include "BladeBrush.h"
namespace ain::play {
namespace {
using namespace dye;
constexpr double tau=2*pi;
void spray(Model& g,V origin0,V normal,int tone,double t,double mass,int n){
    for(int i=0;i<n;i++){
        double phase=noise(i*137+31);
        double life=.364+1.04*noise(i*211+44);
        double age=t-phase*.13;
        if(age<0 || age>=life)continue;
        V dir=radial(i*2.399963);
        V velocity=(dir*(1.26+noise(i*113+17)*4.35)+normal*(2.34+phase*4.48))*mass;
        V p=origin0+velocity*age-Z*(4.905*age*age);
        if(p.z<.01)continue;
        V d=unit(velocity-Z*(9.81*age));
        double size=(.019+.08*noise(14*i))*mass*(1.-age/life);
        V side=unit(cross(d,Y))*size;
        g.tri(p+side,p+d*size*4.,p-side,shade(i%6==0?Flare:tone,.71));
    }
}
void flame(Model& g,V p,double h,double t,int seed){
    for(int i=0;i<8;i++){
        double f=t*5.17+seed*.647+i*7.35;
        V d=radial(i*2.39996+t*.61+seed),v=cross(d,Z);
        V base=p+d*(h*(.062+.198*noise(i*17+seed)))+Z*.01;
        double h1=h*(.57+.31*std::sin(f)+.147*std::sin(f*1.7));
        V side=v*(.116*h);
        V upper=base+Z*h1+X*(h1*.18)+d*(h*.155*std::sin(f*1.32));
        V mid=(upper+base)*.5-d*h*.11;
        int red=i%3==0?Ember:Heat;
        g.quad(base-side,base+side,mid+side*.86,mid-side*.86,shade(red,.71));
        g.tri(mid-side*.86,mid+side*.86,upper,shade(Heat,.53));
        if(i%4==0){
            V a=upper+Z*(h*.47*(.47+.47*std::cos(f)));
            g.tri(a-side*.11,a+side*.16,a+Z*h*.11,shade(Ember,.79));
        }
    }
}
void crystal(Model& g,V p,double height,double t,int seed){
    V tilt=radial(seed*2.123);
    double r=height*.19;
    V summit=p+Z*height+tilt*(r*1.62);
    for(int j=0;j<6;j++){
        V a=radial(j*tau/6+t*.0+seed),b=radial((j+1)*tau/6+seed);
        V root=p+a*r,other=p+b*r;
        V neck=summit*.726+p*.274;
        g.quad(root,other,neck+b*r*.61,neck+a*r*.61,shade(Rime,.51+.27*noise(seed+j)));
        g.tri(neck+a*r*.61,neck+b*r*.61,summit,shade(Rime,.81));
    }
}
}
void drawGround(Model& g,const Session& s,int first,int end,GroundPass pass){
    using namespace dye;
    const double time=s.sim.now;
    for(int j=first;j<end;j++){
        const auto& tile=s.sim.ground[j];
        const bool scorch=tile.type==Surface::Char || tile.type==Surface::Flame;
        if(pass==GroundPass::Flowers && tile.type!=Surface::Bloom)continue;
        if(pass==GroundPass::Scorch && !scorch)continue;
        if(pass==GroundPass::Animated && (tile.type==Surface::Bloom || tile.type==Surface::Char))continue;
        if(tile.type==Surface::Sand || tile.type==Surface::Turf || tile.type==Surface::Pond)continue;
        V p{(j%Sim::width-Sim::extent)*Sim::patch,4+(j/Sim::width-Sim::extent)*Sim::patch,.025+noise(j)*.007};
        if(tile.type==Surface::Wet){
            storm::wetPatch(g,s,p,j,tile.until);continue;
        }
        if(tile.type==Surface::Bloom){
            // Both the basal leaves and stalks must stay fixed between row uploads.
            p.z=-.014;
            p=p+radial(j*2.4)*(.125*noise(j+31));
            for(int i=0;i<7;i++){
                V d=radial(j*2.4+i*2.4),side=cross(d,Z);
                V tip=p+d*(.14+.19*noise(j*13+i))+Z*(.064+.12*noise(i+j));
                V mid=(p+tip)*.5+Z*.061;
                g.quad(p,mid+side*.048,tip,mid-side*.048,shade(i%2?Leaf:Herb,.31+.15*noise(j+i)));
            }
        }else if(tile.type==Surface::Frost){
            // Overlapping six-sided plates break up the grid along the shore.
            auto edge=[&](int i){
                double a=j*2.4+i*pi/3;
                return p+radial(a)*(.49+.095*noise(7*j+i%6));
            };
            for(int i=0;i<6;i++){
                V a=edge(i),b=edge(i+1);
                g.tri(p,a,b,shade(Rime,.41+.14*noise(j*27+i)));
                g.quad(a,b,b-Z*.037,a-Z*.037,shade(Rime,.43));
            }
        }else{
            if(pass!=GroundPass::Animated && !inPond(p)){
                // Scorch marks lie on exposed ground. Wet patches are built
                // by the continuous shoreline contour above.
                auto edge=[&](int n){
                    int k=n%11;
                    double r=.206+noise(53*j+k)*.15;
                    return p+radial(tau*k/11.+.281*j)*r;
                };
                for(int i=0;i<11;i++){
                    auto a=edge(i),b=edge(i+1);
                    g.tri(p,a,b,shade(Carbon,.21+.188*noise(17*j+i)));
                    g.line(p+(a-p)*.48,a,.009,.002,shade(Ash,.4),3);
                }
            }
        }
        if(pass==GroundPass::Scorch)continue;
        if(tile.type==Surface::Flame){
            double life=smooth((tile.until-time)/1.71);
            if(!g.volumetric)flame(g,p,(.39+.81*noise(j))*life,time,j);
        }else if(tile.type==Surface::Frost && !inPond(p) && noise(53*j+81)>.39){
            double t=smooth((24.-tile.until+time)*5.);
            crystal(g,p,(.15+.68*noise(13*j))*t,time,j);
        }else if(tile.type==Surface::Bloom){
            for(int i=0;i<(noise(j+123)<.23?1:2);i++){
                unsigned seed=unsigned(j)*19u+unsigned(i)*7u+5u;
                double a=2.4*j+i*pi+1.2*noise(seed);
                V c=p+radial(a)*(.036+.108*noise(seed+1));
                legacySpell::floret(g,c,.22+.30*noise(seed+2),1.23,a,true,seed);
            }
        }
    }
}
void drawArts(Model& g,const Session& s,GroundPass pass){
    using namespace dye;
    g.begin("Weave");
    double time=s.sim.now;
    drawBladeBrush(g,s);
    legacySpell::cast(g,s);
    if(s.attack.drawing&&s.attack.tool==Tool::Sword){
        const auto& a=s.attack;
        V p=a.origin+a.firstRay*2.71,q=a.origin+a.current*2.71;
        g.line(p,q,.0041,shade(Flare,.82));g.line(p,q,.0099,shade(Gold,.56));
    }
    for(const auto& bolt:s.sim.bolts)legacySpell::flight(g,bolt,time,s.head());
    drawGround(g,s,0,Sim::width*Sim::width,pass);
    legacySpell::Brush brush;
    int blasts=0;
    for(auto it=s.events.rbegin();it!=s.events.rend();++it){
        const auto& event=*it;
        double age=s.elapsed-event.time;
        if(age>10)break;
        if(age<0)continue;
        brush.touch(event,age);
        if(legacySpell::novaEvent(event)&&++blasts>6)continue;
        if(legacySpell::impact(g,event,age,&s)||age>2.81)continue;
        V p=event.pos;
        if(event.cue==Sound::Rumble || event.cue==Sound::Ignition){
            double size=event.cue==Sound::Rumble?1.54:.79;
            spray(g,p,Z,Ember,age,size,144);
            if(age<.68){
                double f=1.-std::pow(1.-age/.68,3.);
                V base=flat(p)+Z*.119;
                g.band(base,X,Y,size*(.28+3.12*f),.171*(1-f),shade(Flare,.91),64);
                g.band(base+Z*.054,X,Y,size*(.46+3.36*f),.31*(1-f),shade(Heat,.77),64);
                for(int i=0;i<9;i++)flame(g,p+radial(i*2.4)*size*f,size*(1.17+noise(i))*std::sin(f*pi),time,i);
            }
        }else if(event.cue==Sound::Ice || event.cue==Sound::Splash){
            if(age<1.12){
                g.band(flat(p)+Z*.066,X,Y,.27+age*1.82,.057*(1-age*.84),shade(Foam),48);
                if(event.id>=100 || int(event.serial)%3==0)spray(g,p,Z,Glacier,age,.71,38);
            }
        }else if(event.cue==Sound::Arc && event.element==Element::Cleave && age<.31){
            g.line(p-event.dir*16,p+event.dir*16,.092*(1-age/.31),shade(Flare,.86));
            spray(g,p,Z,Flare,age,1.1,63);
        }else if(event.cue==Sound::Stone||event.cue==Sound::Split||event.cue==Sound::Timber){
            spray(g,p,Z,event.cue==Sound::Stone?Rough:Grain,age,.48,11);
        }else if(event.cue==Sound::Hit)spray(g,p,length(event.dir)>.01?event.dir:Z,Flare,age,.21,13);
    }
    brush.draw(g,s.sim);
}
void drawWeather(Model& g,const Session& s){storm::draw(g,s);}
} // namespace ain::play
