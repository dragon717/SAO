#include "Storm.h"
#include "Draw.h"
#include "LegacySpell.h"
#include "BladeBrush.h"
namespace ain::play {
void Session::stepWorldMagic(double dt){
    if(!std::isfinite(dt) || dt<=0.)return;
    // 1. 监听长蓄力发射的三颗陨星撞击瞬间（因不改动 Clock.cpp/Matter.cpp，在此处以飞行剩余时间触发弹坑与碎岩）。
    for(const auto& bolt:sim.bolts){
        if(bolt.element!=Element::Meteor)continue;
        if(bolt.age+dt+1.e-8<bolt.delay+bolt.duration)continue;
        // 去重：若同落点 0.25m 内 0.15s 刚生成过弹坑则跳过，避免 90Hz 子步重复炸坑。
        bool dup=false;
        for(const auto& c:sim.craters){
            if(std::abs(sim.now-c.createdAt)<.15 && length(flat(c.center-bolt.end))<.25){dup=true;break;}
        }
        if(!dup){
            const V hit=flat(bolt.end)+Z*bolt.end.z;
            destruct::carveCraterAndRock(sim.craters,sim.rocks,sim.debris,sim.trees,
                hit,2.4+1.1*bolt.power,.65+.55*bolt.power,sim.now,true);
        }
    }
    // 2. 推进活树倾倒刚体、震颤与生长脉冲衰减。
    for(auto& tr:sim.trees){
        const double beforeImpact=tr.fallImpact;
        flora::stepLivingTree(tr,dt);
        if(beforeImpact<.05 && tr.fallImpact>=.25){
            // 树冠重重砸地扬尘并触发木头闷响事件。
            emit(Sound::Timber,tr.rootPos+tr.fallDir*std::max(1.5,flora::treeHeightOf(tr.genome)*.5),
                std::clamp(tr.fallImpact,.35,1.0),int(tr.treeId),Element::Physical);
        }
    }
    // 3. 推进碎岩刚体与实时含 SoilCrater 凹坑地表碰撞。
    if(!sim.debris.empty()){
        // 以弹坑/岩块附近地表基准 Z 为参考（无坑时回退 0），保证高海拔地区演示也可准确落地弹坑底部。
        auto refGround=[this](double x,double y){
            double bestZ=0., bestD=1.e9;
            for(const auto& c:sim.craters){
                const double d=std::hypot(x-c.center.x,y-c.center.y);
                if(d<bestD){bestD=d;bestZ=c.center.z;}
            }
            for(const auto& rk:sim.rocks){
                const double d=std::hypot(x-rk.center.x,y-rk.center.y);
                if(d<bestD){bestD=d;bestZ=rk.center.z;}
            }
            return bestZ;
        };
        destruct::stepRockDebris(sim.debris,dt,sim.craters,refGround);
    }
}
bool Session::applyTimeGrowAt(V center,double radius,double deltaYears){
    bool touched=false;
    for(auto& tr:sim.trees){
        if(length(flat(tr.rootPos-center))>radius)continue;
        const bool wasSevered=tr.severed;
        flora::applyTimeMagic(tr,deltaYears);
        if(wasSevered && !tr.severed){
            emit(Sound::Restore,tr.rootPos+Z*1.2,.62,int(tr.treeId),Element::Time);
        }
        touched=true;
    }
    for(auto& v:sim.vines){
        if(length(flat(v.rootPos-center))>radius)continue;
        v.ageYears=flora::clampTree(v.ageYears+deltaYears*.4,.5,120.);
        v.growth=flora::clampTree(v.growth+deltaYears*.025,0.,1.);
        touched=true;
    }
    if(touched && deltaYears>0.)emit(Sound::Flower,center,.55,-1,Element::Time);
    return touched;
}
bool Session::applyBloomGrowthAt(V center,double radius,V lightBias,double dt){
    bool any=false;
    // 1. 先催生范围内所有已存在活树与绑定爬山虎藤蔓。
    for(auto& tr:sim.trees){
        if(length(flat(tr.rootPos-center))>radius)continue;
        flora::applyGrowthMagic(tr,1.0,lightBias,dt);
        any=true;
        for(auto& v:sim.vines){
            if(v.hostTreeId==tr.treeId){
                v.growth=flora::clampTree(v.growth+dt*.58,0.,1.);
                v.ageYears=flora::clampTree(v.ageYears+dt*6.,.5,120.);
                v.hostRadius=std::max(.12,flora::trunkBaseRadius(tr.genome)*.96);
            }
        }
    }
    // 2. 推动范围内已萌发的藤蔓攀爬，若岩石尚无藤蔓则自动缠绕新爬山虎。
    for(auto& v:sim.vines){
        if(length(flat(v.rootPos-center))<=radius){
            v.growth=flora::clampTree(v.growth+dt*.58,0.,1.);
            v.ageYears=flora::clampTree(v.ageYears+dt*6.,.5,120.);
            any=true;
        }
    }
    for(const auto& rk:sim.rocks){
        if(length(flat(rk.center-center))>radius)continue;
        bool hasVine=false;
        for(const auto& v:sim.vines)if(length(flat(v.rootPos-rk.center))<1.2){hasVine=true;break;}
        if(!hasVine && sim.vines.size()<destruct::kMaxGrowthVines){
            destruct::GrowthVine gv;
            gv.vineId=sim.nextMagicId++;
            gv.rootPos=rk.center;
            gv.hostRadius=std::max(.45,std::max(rk.halfSize.x,rk.halfSize.y)*.86);
            gv.climbHeight=std::max(2.6,rk.halfSize.z*1.95);
            gv.growth=.18;
            gv.autumn=(gv.vineId%2)==0;
            gv.seed=1700ULL+uint64_t(gv.vineId)*97ULL;
            sim.vines.push_back(gv);
            any=true;
        }
    }
    // 3. 若落点附近较空旷且未进入池塘/保护区，则萌发 1 株新幼苗并附着嫩绿爬山虎藤蔓。
    bool tooClose=false;
    for(const auto& tr:sim.trees){
        if(length(flat(tr.rootPos-center))<2.4){tooClose=true;break;}
    }
    if(!tooClose && sim.trees.size()<destruct::kMaxLivingTrees &&
       !inPond(center) && !destruct::isProtectedLocalAnchor(center)){
        flora::LivingTreeState st;
        st.treeId=sim.nextMagicId++;
        const uint8_t speciesPool[]={
            uint8_t(flora::TreeSpecies::Ginkgo),
            uint8_t(flora::TreeSpecies::Maple),
            uint8_t(flora::TreeSpecies::Sakura),
            uint8_t(flora::TreeSpecies::Broadleaf)
        };
        st.genome=flora::makeGenome(777ULL+uint64_t(st.treeId)*131ULL,
            flora::TreeSpecies(speciesPool[st.treeId%4]),1.8);
        st.genome.lightBias=length(lightBias)>.05?unit(lightBias):Z;
        st.rootPos=center;
        st.vineProgress=.15;
        st.growthPulse=1.0;
        sim.trees.push_back(st);
        if(sim.vines.size()<destruct::kMaxGrowthVines){
            destruct::GrowthVine gv;
            gv.vineId=sim.nextMagicId++;
            gv.rootPos=center;
            gv.hostTreeId=st.treeId;
            gv.hostRadius=std::max(.16,flora::trunkBaseRadius(st.genome));
            gv.climbHeight=std::max(3.6,flora::treeHeightOf(st.genome)*.72);
            gv.growth=.18;
            gv.autumn=(st.treeId%2)==0;
            gv.seed=2300ULL+uint64_t(st.treeId)*67ULL;
            sim.vines.push_back(gv);
        }
        any=true;
    }
    return any;
}
int Session::cleaveTreesAndRocks(V start,V r0,V r1){
    int affected=0;
    for(auto& tr:sim.trees){
        double cutH=0.;V cutN=Z,pushDir=X;
        if(flora::wedgeHitsTree(tr,start,r0,r1,cutH,cutN,pushDir)){
            if(flora::chopTree(tr,cutH,cutN,pushDir)){
                emit(Sound::Timber,tr.rootPos+Z*cutH,.92,int(tr.treeId),Element::Cleave,pushDir);
                ++affected;
            }
        }
    }
    const V axis=unit(cross(r0,r1));
    if(length(axis)>.9){
        const V middle=unit(r0+r1);
        for(auto& rk:sim.rocks){
            const V disp=rk.center+Z*rk.halfSize.z*.5-start;
            const double d=std::abs(dot(disp,axis));
            const double span=std::max({rk.halfSize.x,rk.halfSize.y,rk.halfSize.z});
            if(d<span*1.15 && length(disp)<36. && dot(r0+r1,disp)>0.){
                rk.sliced=true;
                rk.sliceNormal=axis.z<0.?-axis:axis;
                rk.damage=std::clamp(rk.damage+.45,0.,1.);
                destruct::spawnRockDebris(sim.debris,rk.center+Z*rk.halfSize.z*.6,
                    unit(middle+axis*.6),8,1.0,false,rk.seed+uint32_t(sim.debris.size()+1));
                emit(Sound::Stone,rk.center+Z*rk.halfSize.z*.5,.85,int(rk.rockId),Element::Cleave,axis);
                ++affected;
            }
        }
    }
    return affected;
}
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
