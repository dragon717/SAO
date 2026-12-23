#pragma once
#include "Architecture.h"
#include "Climate.h"
namespace ain::frontier {
using namespace arch;
using land::axis;
inline double rand01(int i){
    unsigned a=unsigned(i)*747796405u+2891336453u;
    a=((a>>((a>>28)+4))^a)*277803737u;
    return ((a>>22)^a)/4294967296.;
}
// 将青石镶边与自然碎石条带精确裁剪到实际地形三角面上，确保贴合横坡且杜绝浮空或穿插。
inline void stripe(World& w,const Tri& t,double a,double b,double c,double width,double tone,double liftM=.014){
    struct Point { V p; double d; };
    Point p[8]={{t.a,a},{t.b,b},{t.c,c}},q[8];
    int n=3;
    for(int s:{1,-1}){
        int m=0;
        for(int i=0;i<n;i++){
            auto u=p[i],v=p[(i+1)%n];
            bool in=u.d*s<=width;
            if(in)q[m++]=u;
            if(in!=(v.d*s<=width)){
                double d=s*width;
                q[m++]={u.p+(v.p-u.p)*((d-u.d)/(v.d-u.d)),d};
            }
        }
        n=m;std::copy(q,q+m,p);
    }
    V lift=up*liftM;
    for(int j=2;j<n;j++)w.tri(p[0].p+lift,p[j-1].p+lift,p[j].p+lift,tone);
}
inline void buildVerge(World& w){
    size_t id=0;
    while(id<w.parts.size()&&w.parts[id].name!="F01.Terrain")++id;
    if(id==w.parts.size())return;
    w.begin("F01.Wainway",1);
    const auto& ground=w.parts[id].tris;
    std::array<std::vector<const Tri*>,600> bins;
    auto bin=[](double y){return std::clamp(int((y+4500)/16),0,599);};
    // 判定某点是否位于 L2 拱桥或星落溪流范围内，避免路肩、护栏、车辙或路边草侵入河道与桥身。
    auto nearBridgeOrRiver=[](double x,double y){
        if(std::abs(y-land::bridgeCenterY)<land::bridgeHalfSpan+6.5 && std::abs(x-land::bridgeCenterX)<22.) return true;
        auto rq=land::riverQuery(x,y);
        return (rq.dist-rq.halfWidth)<5.5;
    };
    for(const auto& t:ground){
        V p=(t.a+t.b+t.c)/3.;
        double x=p.x-axis(p.y);
        if(std::abs(x)>220.)continue;
        for(int i=bin(std::min({t.a.y,t.b.y,t.c.y}));i<=bin(std::max({t.a.y,t.b.y,t.c.y}));i++)bins[i].push_back(&t);
        if(p.y<-4450||p.y>3890)continue;
        if(nearBridgeOrRiver(p.x,p.y))continue;
        // 青石板古道升级：双侧采用自然青灰苔藓碎石暗边镶带（映射至 Meadow/苔绿过渡，消除土黄色直条边界），
        // 完整展示 cobblestone_floor_08 青石板主体法线与微高光。
        if(t.tone>=.52 && t.tone<.68){
            for(double edgePos:{5.52}){
                auto d=[&](V v){
                    return std::abs(v.x-axis(v.y))-edgePos
                        -.20*std::sin(.21*v.y+x/std::max(1.,std::abs(x)))
                        -.11*std::cos(.47*v.y);
                };
                double r=rand01(int(p.y/19)+int(x>0)*71);
                if(r>.28)stripe(w,t,d(t.a),d(t.b),d(t.c),.16+.08*r,.455+.032*r,.011);
            }
        }
    }

    // 精确落到实际渲染三角面的高度查询（用于贴地路肩、岔路与路缘石，避免微坡缝隙或悬空）。
    auto surfaceAt=[&](double x,double y){
        for(auto t:bins[bin(y)]){
            V u=t->b-t->a,v=t->c-t->a,r=V{x,y,0}-t->a;
            double det=cross(u,v).z;
            if(std::abs(det)<1e-12)continue;
            double a=cross(r,v).z/det,b=cross(u,r).z/det;
            if(a>=-1e-7&&b>=-1e-7&&a+b<=1.0000001)return t->a+u*a+v*b;
        }
        return V{x,y,land::field(x,y)};
    };
    auto at=[&](double y,double offset){
        return surfaceAt(axis(y)+offset,y);
    };

    // 独立非碰撞 Part：F01.RoadVerge（Finish.h 映射 >=0.48 为青石古道 Pavers，<0.48 为青灰苔藓碎石 FieldStone）。
    // 消除所有尖锐三角夹角与平涂塑料感，主/岔路自然融于草甸与花海。
    w.begin("F01.RoadVerge",1);

    // 轻量多方向高度场 Horizon AO：为岔路青石古道、路肩碎石与路缘石簇注入一致的预烘焙天光遮蔽层次，
    // 严格约束在各自 Finish.h 安全区间内（Pavers >= 0.48，FieldStone < 0.48）。
    auto vergeAO=[](V p){
        double occ=0.;
        constexpr double ds[2]={10.,34.};
        for(int k=0;k<6;++k){
            double a=k*pi/3.+0.23;
            double dx=std::cos(a), dy=std::sin(a);
            double maxS=0.;
            for(double d:ds){
                double dz=land::field(p.x+dx*d,p.y+dy*d)-p.z;
                if(dz>0.05) maxS=std::max(maxS,dz/std::hypot(dz,d));
            }
            occ+=std::clamp(maxS,0.,1.);
        }
        return std::clamp(1.0-(occ/6.)*0.72,0.35,1.0);
    };
    auto applyVergeTone=[&](double raw,double ao,bool isPaver){
        double u=std::clamp((ao-0.35)/0.65,0.,1.);
        if(isPaver) return std::clamp(0.495+0.135*u+(raw-0.562)*0.30,0.488,0.650);
        return std::clamp(0.245+0.135*u+(raw-0.305)*0.25,0.220,0.440);
    };
    // 1) 主干道两侧风化碎石与苔藓过渡路肩：在 L2 拱桥、星落溪流、栈桥口与岔路口自动平滑让位。
    for(int side:{-1,1}){
        auto edgePt=[&](double y,double lat,double lift){
            V g=surfaceAt(axis(y)+side*lat,y);
            g.z+=lift;
            return g;
        };
        for(double y=-4420.;y<3880.;y+=4.0){
            double y1=y+4.0;
            double ym=(y+y1)*.5;
            if(side>0 && y>-2540. && y<-2480.)continue;
            // 在 L2 拱桥段与河道范围平滑退让，由石拱桥台与河岸石砌衔接。
            if(std::abs(ym-land::bridgeCenterY)<land::bridgeHalfSpan+3.5)continue;
            double mx=axis(ym)+side*6.2;
            if(nearBridgeOrRiver(mx,ym))continue;
            double spH=2.5, spS=2.0;
            if(land::nearestSpurDist(mx,ym,&spH,&spS)<spH+spS+2.2)continue;
            double w0=.38*std::sin(y*.23+side*1.3)+.22*std::cos(y*.57);
            double w1=.38*std::sin(y1*.23+side*1.3)+.22*std::cos(y1*.57);
            double in0=5.48+w0*.28, in1=5.48+w1*.28;
            double out0=6.95+w0,    out1=6.95+w1;
            // 深沉冷灰青苔碎石 tone (FieldStone < 0.48)，融合预烘焙 Horizon AO，与青石板主路及鲜绿草甸自然融合。
            double shTone=applyVergeTone(.285+.030*std::cos(y*.17+side), vergeAO(edgePt(ym,(in0+out0)*.5,0.)), false);
            V a0=edgePt(y,in0,.014), a1=edgePt(y,out0,.004);
            V b0=edgePt(y1,in1,.014), b1=edgePt(y1,out1,.004);
            if(side>0)w.quad(a0,a1,b1,b0,shTone);
            else w.quad(a1,a0,b0,b1,shTone);
        }
    }

    // 2) 全部岔路（spurs[]）：主体升级为与主干道一致的风化青石古道 (Pavers)，
    //    从主干道外缘 (|x-axis(y)| >= 5.38m) 柔和圆角展宽起步，绝不斜穿主路造成尖锐夹角。
    for(int si=0;si<land::spurCount;++si){
        const auto& sp=land::spurs[si];
        double cumDist=0.;
        for(int seg=1;seg<sp.count;++seg){
            V p0=sp.pts[seg-1], p1=sp.pts[seg];
            V dir=p1-p0; dir.z=0;
            double segLen=length(dir);
            if(segLen<1e-3)continue;
            V fwd=dir/segLen;
            V right{fwd.y,-fwd.x,0};
            const double spurSide=(sp.pts[sp.count-1].x-axis(sp.pts[sp.count-1].y))>=0.?1.:-1.;
            int steps=std::max(3,int(std::ceil(segLen/2.0)));
            auto sampleRow=[&](double sPos,double lat,double lift){
                double wx=p0.x+fwd.x*sPos+right.x*lat;
                double wy=p0.y+fwd.y*sPos+right.y*lat;
                double rel=(wx-axis(wy))*spurSide;
                if(rel<5.38) wx=axis(wy)+spurSide*5.38;
                V g=surfaceAt(wx,wy);
                g.z+=lift;
                return g;
            };
            for(int st=0;st<steps;++st){
                double s0=segLen*st/steps, s1=segLen*(st+1)/steps;
                double cx0=p0.x+fwd.x*s0, cy0=p0.y+fwd.y*s0;
                double cx1=p0.x+fwd.x*s1, cy1=p0.y+fwd.y*s1;
                double rel0=(cx0-axis(cy0))*spurSide;
                double rel1=(cx1-axis(cy1))*spurSide;
                if(rel0<5.25 && rel1<5.25)continue;

                double d0=cumDist+s0, d1=cumDist+s1;
                auto flareAt=[&](double relMain){
                    double u=1.-std::clamp((relMain-5.4)/10.0,0.,1.);
                    return 1.55*u*u;
                };
                double f0=flareAt(rel0), f1=flareAt(rel1);
                double wob0=.16*std::sin(d0*.33+si*1.9), wob1=.16*std::sin(d1*.33+si*1.9);
                double hw0=sp.halfWidth+f0+wob0, hw1=sp.halfWidth+f1+wob1;
                double sh0=hw0+sp.shoulderW*.58, sh1=hw1+sp.shoulderW*.58;
                // 与 F01.Terrain 主路保持统一青石板 Pavers 色阶，并融合预烘焙 Horizon AO 防止岔路口明暗断层。
                double vAO=vergeAO(sampleRow((s0+s1)*.5,0.,0.));
                double rdTone=applyVergeTone(.562+.014*std::sin(d0*.19+si), vAO, true);
                double shTone=applyVergeTone(.315+.026*std::cos(d0*.27+si*2.3), vAO, false);

                auto emitBand=[&](double l0,double r0,double l1,double r1,double liftL,double liftR,double tone){
                    w.quad(sampleRow(s0,l0,liftL),sampleRow(s0,r0,liftR),
                           sampleRow(s1,r1,liftR),sampleRow(s1,l1,liftL),tone);
                };
                emitBand(-hw0,0.,-hw1,0.,.016,.019,rdTone);
                emitBand(0.,hw0,0.,hw1,.019,.016,rdTone+.008);
                if(rel0>6.6 && rel1>6.6){
                    emitBand(-sh0,-hw0,-sh1,-hw1,.005,.014,shTone);
                    emitBand(hw0,sh0,hw1,sh1,.014,.005,shTone);
                }
            }
            cumDist+=segLen;
        }
    }

    w.begin("F01.Supply",1);
    // 升级版自然多面风化岩石：采用 9 边非对称层理折面与斜脊顶面（深埋地面杜绝浮空），
    // 彻底替换旧版 6 边规整圆锥小土包。
    auto rock=[&](V p,double r,int seed){
        constexpr int sides=9;
        double yaw=rand01(seed*13)*2.*pi;
        V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        double h=r*(.46+.34*rand01(seed*19+3));
        double embed=std::max(.45,r*.95);
        auto ring=[&](int j,double z,double sr){
            j=(j%sides+sides)%sides;
            double a=(j+.24*std::sin(j*3.7+seed))*2.*pi/sides;
            double mod=.76+.38*rand01(seed*23+j*11);
            return p+ux*(std::cos(a)*r*sr*mod)+uy*(std::sin(a)*r*sr*.74*mod)+up*z;
        };
        V ridgeA=p+ux*(-r*.24)+uy*(r*.08)+up*(h*1.04);
        V ridgeB=p+ux*(r*.26)+uy*(-r*.06)+up*(h*.88);
        for(int j=0;j<sides;j++){
            double tSide=.700+.065*rand01(seed*29+j*17);
            V b0=ring(j,-embed,1.15), b1=ring(j+1,-embed,1.15);
            V m0=ring(j,h*.52,.92),   m1=ring(j+1,h*.52,.92);
            w.quad(b0,b1,m1,m0,tSide);
            V top=(j<sides/2)?ridgeA:ridgeB;
            w.tri(m0,m1,top,std::clamp(tSide+.03,.70,.79));
        }
    };
    // 沿途驿站棚屋、木桶与车轮；立柱独立锚入地面，自动避让岔路口、拱桥与星落溪流。
    constexpr int stops[]={-4383,-4108,-3678,-3174,-2725,-2525,-2182,-1464,-758,-381,285,926,1750,2487,3391,3782};
    for(int stop:stops){
        int side=stop%2?-1:1;
        if(stop>-2800&&stop<-2000)side=-1;
        double y=stop;
        V p=at(y,side*10.3);
        if(nearBridgeOrRiver(p.x,p.y))continue;
        double spH=2.5, spS=2.0;
        if(land::nearestSpurDist(p.x,p.y,&spH,&spS)<spH+spS+7.)continue;
        for(int s:{-1,1})for(int j:{-1,1}){
            V a=at(y+j*2.1,p.x+s*1.45-axis(y+j*2.1))-up*.34;
            V b=p+east*(s*1.45)+north*(j*2.1)+up*(2.9-s*side*.42);
            w.beam(a,b,.205,.205,.22);
            w.beam(b-up*.61,b+north*(-j*.62),.125,.15,.26);
        }
        for(int i=-4;i<=4;i++){
            V a=p+north*(i*.54)+up*2.9;
            V d=east*1.93-up*(.56*side);
            w.beam(a-d,a+d,.546,.137,i%2?(stop%3?.854:.24):.93);
        }
        for(int j:{-1,1}){
            V a=p+east*(side*1.45)+north*(j*2.1);
            w.beam(a+up*.56,a-north*(j*2.1)+up*1.98,.14,.12,.23);
        }
        for(int i=-2;i<=2-std::abs(stop%3);i++){
            V a=at(y+i*.76,p.x+side*.53-axis(y+i*.76))-up*.09;
            w.cylinder(a,.306,.369,.57,9,.248);
            w.cylinder(a+up*.57,.369,.31,.47,9,.24);
            for(double h:{.19,.82})w.cylinder(a+up*h,.35,.35,.062,9,.83);
        }
        V hub=p-east*(1.45*side)-north*2.34+up*1.07;
        w.beam(hub+north*.27,hub-north*.15,.17,.17,.22);
        band(w,hub,east,.61,.69,.112,0,2*pi,18,.24,0);
        for(int i=0;i<10;i++)w.beam(hub,hub+(east*std::cos(i*pi/5)+up*std::sin(i*pi/5))*.632,.053,.066,.23);
    }

    // 主干道两侧路缘风化岩簇、木栏杆、指路牌与路缘灌木（全部严格避让岔路口、拱桥与星落溪流，
    // 并在 L1 符文灯柱走廊 y∈[-3425,-2840] 让位给优雅的符文灯柱与樱金花海）。
    for(int side:{-1,1}){
        double y=-4410+side*19;
        for(int i=1;y<3860;i++){
            int k=i*109+side*819;
            y+=19+rand01(k)*39;
            bool lake=y>-2900&&y<-2090;
            bool lanternZone=(y>=-3430. && y<=-2835.);
            if(side>0&&std::abs(y+2510)<24)continue;
            double testX=axis(y)+side*7.2;
            if(nearBridgeOrRiver(testX,y))continue;
            double spH=2.5, spS=2.0;
            if(land::nearestSpurDist(testX,y,&spH,&spS)<spH+spS+7.5)continue;
            bool reserved=false;
            for(int stop:stops)if(y>stop-17&&y<stop+8)reserved=true;
            if(reserved)continue;
            if(rand01(k+1)<(lake||lanternZone?.88:.54)){
                for(int j=0;j<6;j++){
                    double r=.18+rand01(k+j+5)*(j<2?.78:.32);
                    V rp=at(y+rand01(k+j+36)*7,side*(6.65+r*.8+rand01(k+j+13)*2.4));
                    if(nearBridgeOrRiver(rp.x,rp.y))continue;
                    if(land::nearestSpurDist(rp.x,rp.y)<spH+spS+1.5)continue;
                    rock(rp,r,k+j);
                }
            }else if(!lanternZone){
                V last{};
                bool hasLast=false;
                for(int j=0;j<4+i%4;j++){
                    V p=at(y+j*2.38,side*(6.95+.25*rand01(k+j)));
                    if(nearBridgeOrRiver(p.x,p.y)||land::nearestSpurDist(p.x,p.y)<spH+spS+2.2){hasLast=false;continue;}
                    w.box(p+up*.48,{.149,.149,1.38},.21,k*.01);
                    if(hasLast)for(double h:{.43,.95})w.beam(last+up*h,p+up*h,.085,.128,.24);
                    last=p;hasLast=true;
                }
            }
            if(i%3==1&&!lake&&!lanternZone){
                V p=at(y-4,side*7.25);
                if(!nearBridgeOrRiver(p.x,p.y)&&land::nearestSpurDist(p.x,p.y)>=spH+spS+3.){
                    w.box(p+up*1.14,{.18,.18,2.7},.21);
                    for(int s:{1,-1}){
                        V a=p+north*(s*.132)+up*(2.03+s*.2);
                        w.box(a,{1.25,.094,.29},.25);
                        for(int face:{-1,1}){
                            V front=a+north*(face*.047);
                            w.beam(front-east*(s*.37),front+east*(s*.31),.04,.045,.93);
                            for(int j:{-1,1})w.beam(front+east*(s*.31),front+east*(s*.16)+up*(j*.081),.04,.045,.93);
                        }
                    }
                }
            }
            if(!lake&&i%4==2){
                for(int j=0;j<2+i%3;j++){
                    V p=at(y+3*j,side*(11.5+rand01(k+j)*3));
                    if(nearBridgeOrRiver(p.x,p.y)||land::nearestSpurDist(p.x,p.y)<spH+spS+1.5)continue;
                    double r=1.12+rand01(k+31+j)*.56;
                    auto& part=w.parts.back();
                    const auto first=part.tris.size();
                    w.cylinder(p-up*.46,r,r*.87,1.95,9,.61,k);
                    w.cylinder(p+up*1.49,r*.87,.17,1.12,9,.64,k);
                    w.cylinder(p+up*2.57,.09,.075,.45,6,.23);
                    uint32_t meta=land::groundTintRGB(p.x,p.y)|(5u<<24)|(3u<<28);
                    part.plant(first,p,2.32+.54*rand01(k+72+j),k*.31+j*2.4,3,meta);
                }
            }
        }
    }

    // 为全部岔路沿线点缀自然风化路缘石簇。
    for(int si=0;si<land::spurCount;++si){
        const auto& sp=land::spurs[si];
        double cumD=0.;
        for(int seg=1;seg<sp.count;++seg){
            V p0=sp.pts[seg-1], p1=sp.pts[seg];
            V dir=p1-p0; dir.z=0;
            double segLen=length(dir);
            if(segLen<1e-3)continue;
            V fwd=dir/segLen, right{fwd.y,-fwd.x,0};
            for(double s=6.;s<segLen;s+=8.5){
                double dAll=cumD+s;
                for(int side:{-1,1}){
                    int seed=9100+si*731+seg*97+int(s*11)+side*31;
                    double flare=1.55*std::pow(1.-std::clamp(dAll/12.,0.,1.),2.);
                    double lat=side*(sp.halfWidth+flare+sp.shoulderW*.55+.25+rand01(seed)*1.1);
                    double wx=p0.x+fwd.x*s+right.x*lat;
                    double wy=p0.y+fwd.y*s+right.y*lat;
                    if(std::abs(wx-axis(wy))<7.4 || nearBridgeOrRiver(wx,wy))continue;
                    V rp=surfaceAt(wx,wy);
                    double r=.22+rand01(seed+3)*.42;
                    rock(rp,r,seed);
                }
            }
            cumD+=segLen;
        }
    }

    // 路缘草甸过渡带：自然贴合青石古道边缘，避开路面、拱桥与河道并携带明快地表融合色 meta。
    w.begin("F01.FrontierGrass",1);
    for(int side:{-1,1}){
        for(int j=0;j<8050;j++){
            int k=j*37+side*971;
            double y=-4430+8290*rand01(k),d=6.35+rand01(k+1)*rand01(k+2)*6.2;
            if(j%4==0)y=-2830+690*rand01(k+3);
            if(side>0&&std::abs(y+2510)<5)continue;
            d+=.36*std::sin(y*.37+side)+.24*std::cos(y*.91);
            if(rand01(k+6)<.32)d-=.45*rand01(k+7);
            double wx=axis(y)+side*d;
            if(nearBridgeOrRiver(wx,y))continue;
            double spH=2.5, spS=2.0;
            if(land::nearestSpurDist(wx,y,&spH,&spS)<spH+.65)continue;
            V p=surfaceAt(wx,y)-up*.025;
            auto& part=w.parts.back();size_t first=part.tris.size();
            double h=(.22+.48*rand01(k+4))*std::clamp((d-5.0)*.61,.26,1.);
            V v=spoke(k)*(.38*h);
            w.tri(p-v,p+v,p+up*h,.56);
            uint32_t meta=land::groundTintRGB(wx,y)|(5u<<24)|(4u<<28);
            part.plant(first,p,h,k*.31,2,meta);
        }
    }
}
}
