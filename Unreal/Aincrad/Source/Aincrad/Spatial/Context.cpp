#include "Architecture.h"
#include "Climate.h"
namespace ain {
namespace {
using namespace arch;
using namespace land;
constexpr double turn=2*pi;
double noise1(int seed){return .5+.5*std::sin(seed*23.836+1.315*std::cos(seed*6.2931));}
void house(World& w,V p,double width,double depth,double h,double yaw,int seed,bool near){
    V x=spoke(yaw),y=spoke(yaw+pi/2);
    double facade=.45+.23*noise1(seed*11);
    w.box(p+up*h*.5,{width,depth,h},facade,yaw);
    roof(w,p+up*h,width+.84,depth+.82,2.42+noise1(seed*7)*2.6,yaw,.237+.15*noise1(seed*51));
    w.box(p+x*(width*.316)+y*(depth*.187)+up*(h+1.27),{.75,1.04,4.51},.44,yaw);
    // Recessed panes, lintels and half-timber frames on both axes. Distant
    // buildings use four single-sided planes per bay. Up close the joins
    // have thickness and are part of the same collision surface.
    for(int wall=0;wall<4;wall++){
        V facing=spoke(yaw+wall*pi/2.),side=spoke(yaw+(wall+1)*pi/2.);
        double span=wall%2?width:depth;
        double setback=wall%2?depth:width;
        V origin=p+facing*(setback*.5);
        auto frame=[&](double u,double v,double widthOf,double heightOf,double offset,double thickness,double value){
            V c=origin+side*u+up*v+facing*offset;
            if(near){
                w.box(c,{thickness,widthOf,heightOf},value,yaw+wall*pi/2.);
            }else{
                V du=side*(widthOf*.5),dv=up*(heightOf*.5);
                w.quad(c-du-dv,c+du-dv,c+du+dv,c-du+dv,value);
            }
        };
        if(!near){
            // The south approach, the gate road and the lanes facing the forum.
            // Keep the original footprint and sill levels on every elevation.
            bool street=(std::abs(p.x)<53 && p.y< -4500 && p.y> -4970) ||
                        (std::abs(p.x)<114 && std::abs(p.y+4800)<42);
            if(street){
                int style=int(noise1(seed*13)*2.999);
                double angle=yaw+wall*pi/2.;
                auto trim=[&](double u,double v,double breadth,double height,double reach,double tone){
                    w.box(origin+side*u+up*v+facing*(reach*.5),{reach,breadth,height},tone,angle);
                };
                auto at=[&](double u,double z,double out){return origin+side*u+up*z+facing*out;};
                trim(0,.34,span,.68,.13,.43);
                trim(0,3.41,span+.28,.23,.27,.22);
                trim(0,h-.15,span+.54,.27,.36,.214);
                for(int s:{-1,1}){
                    trim(s*(span*.5-.12),h*.5,.24,h,.17,style==1?.218:.45);
                    trim(s*.94,1.29,.18,2.58,.24,.47);
                    if(wall%2){
                        double pitch=2.42+noise1(seed*7)*2.6;
                        w.beam(at(s*(span*.5+.42),h,.45),at(0,h+pitch,.45),.19,.22,.22);
                        w.beam(at(s*span*.31,h,.45),at(0,h+pitch*.67,.45),.14,.14,.22);
                    }
                    if(style==1)trim(s*span*.147,(h+3.5)*.5,.16,h-3.5,.16,.218);
                }
                trim(0,2.54,2.26,.23,.36,.52);
                frame(0,1.21,1.59,2.42,.149,.1,.215);
                frame(0,1.19,.053,2.38,.166,.1,.173);
                for(int s:{-1,1})for(double z:{.46,1.94})
                    frame(s*.54,z,.51,.088,.17,.1,.175);
                for(int bay=-1;bay<=1;bay++){
                    double u=bay*span*.294;
                    for(double z=bay?1.69:4.76;z<h-.49;z+=z<3?3.07:2.93){
                        // A dark reveal behind a divided light and projecting drip sill.
                        frame(u,z,1.64,1.98,.055,.1,.218);
                        frame(u,z,1.36,1.72,.079,.1,.137);
                        frame(u,z+.57,1.32,.51,.084,.1,.153);
                        trim(u,z-.924,1.84,.146,.35,.52);
                        trim(u,z+.93,1.74,.15,.23,.45);
                        for(int s:{-1,1})trim(u+s*.737,z,.119,1.72,.18,.223);
                        frame(u,z,.075,1.72,.15,.1,.56);
                        frame(u,z+.27,1.36,.083,.15,.1,.56);
                        if(style==2 && bay){
                            frame(u+bay*1.075,z,.46,1.71,.128,.1,.231);
                            for(double d:{-.53,.53})frame(u+bay*1.075,z+d,.48,.085,.14,.1,.173);
                        }
                    }
                }
                if(style==1 && wall%2 && dot(facing,plaza-p)>0){
                    // The guild gallery bears on the storey beam above the door.
                    double end=span*.34;
                    trim(0,3.62,2*end+.12,.18,1.01,.224);
                    for(int k=-5;k<=5;k++){
                        double u=end*k/5;
                        w.beam(at(u,3.67,.94),at(u,4.51,.94),.075,.075,.222);
                        if(k%2)w.beam(at(u,3.05,.08),at(u,3.57,.93),.12,.12,.218);
                    }
                    w.beam(at(-end,4.5,.94),at(end,4.5,.94),.13,.105,.213);
                    for(int sign:{-1,1})w.beam(at(sign*end,4.5,0),at(sign*end,4.5,.94),.12,.11,.22);
                }else if(style!=2 && dot(facing,plaza-p)>0){
                    // Suspended trade pennant and a shallow, braced shop canopy.
                    double u=span*.294;
                    w.beam(at(-1.36,3.29,0),at(-1.36,3.29,1.47),.099,.105,.174);
                    w.beam(at(-1.36,2.77,.06),at(-1.36,3.29,.59),.074,.078,.174);
                    V a=at(-1.36,3.27,.55),b=a+facing*.83;
                    w.quad(a,b,b-up*.86,a-up*.86,.211);
                    w.tri(a-up*.86,b-up*.86,(a+b)*.5-up*1.19,.211);
                    for(int s:{-1,1}){
                        V c=(a+b)*.5-up*.54+side*(s*.012);
                        w.quad(c+up*.31,c+facing*.19,c-up*.31,c-facing*.19,.75);
                        w.beam(at(u+s*1.29,2.34,.03),at(u+s*1.29,2.66,1.21),.08,.09,.22);
                    }
                    for(int k=0;k<7;k++){
                        double l=u-1.47+k*.42;
                        V c=at(l,3.15,.04),d=at(l,2.69,1.32);
                        double tone=k%2?.68:.23;
                        w.quad(c,d,d+side*.42,c+side*.42,tone);
                        w.quad(d,d-up*.17,d+side*.42-up*.17,d+side*.42,tone);
                    }
                }
                continue;
            }
            frame(0,h-.32,span,.35,.042,.2,.211);
            frame(0,3.48,span,.17,.041,.2,.228);
            frame(0,1.23,1.72,2.46,.046,.18,.20);
            for(double z=4.76;z<h-.49;z+=2.93)for(int bay=-1;bay<=1;bay++){
                double u=bay*span*.294;
                frame(u,z,1.36,1.72,.093,.13,.117);
                frame(u,z+.17,1.36,.107,.109,.04,.614);
            }
            continue;
        }
        if(wall%2==0) continue;
        frame(0,h-.17,span+.61,.31,.10,.31,.237);
        for(int i=-1;i<=1;i++){
            double u=span*.308*i;
            frame((i-.5)*span*.304,h*.50,.166,h,.14,.17,.205);
            if(i==1)frame(1.5*span*.304,h*.50,.166,h,.14,.17,.205);
            for(double z=4.93;z<h-.64;z+=2.82){
                double c=z+(z+2.82>h-.60?.17:0.);
                frame(u,c,1.50,1.97,.093,.16,.228);
                frame(u,c,1.25,1.71,.19,.1,.132);
                frame(u,c,.069,1.7,.28,.07,.66);
                frame(u,c+.29,1.23,.081,.28,.071,.59);
                frame(u,c-.984,1.81,.158,.187,.60,.461);
                frame(u,c+.936,1.61,.14,.22,.24,.45);
                if(i==0 && z<6.){
                    frame(u,c-.76,1.98,.39,.52,.446,.252);
                    for(int j=-6;j<=6;j++){
                        V f=origin+side*(u+j*.135)+up*(c-.47+.084*std::sin(j*9.3+seed))+facing*.54;
                        w.cylinder(f-up*.12,.118,.16,.18,5,.814);
                        w.cylinder(f+up*.06,.14,.02,.136,6,.831);
                    }
                }else if(i!=0){
                    frame(u+.98*i,c,.43,1.804,.215,.087,.314);
                    for(double v:{-.54,.54})frame(u+.98*i,c+v,.44,.091,.278,.07,.201);
                }
            }
        }
        double pitch=2.42+noise1(seed*7)*2.6;
        for(int i:{-1,1}){
            V base=origin+up*h+facing*.443;
            w.beam(base+side*(i*(span*.5+.41)),base+up*pitch,.238,.241,.223);
            w.beam(base+side*(i*span*.308),base+up*(pitch*.54),.181,.182,.221);
            w.beam(origin+facing*.18+side*(i*span*.452)+up*3.52,
                   origin+facing*.18+side*(i*span*.307)+up*4.93,.16,.18,.232);
        }
        frame(0,h+pitch*.49,.206,pitch,.46,.202,.204);
        frame(0,h+pitch*.32,span*.63,.186,.46,.20,.247);
        frame(0,1.71,span*.63,1.71,.16,.27,.115);
        for(int k=-3;k<=3;k++)frame(k*span*.104,1.72,.074,1.74,.34,.086,.57);
        frame(0,2.08,span*.64,.068,.33,.095,.56);
        frame(0,.84,span*.66,.179,.26,.587,.45);
        frame(0,2.68,span*.69,.174,.28,.552,.222);
    }
    if(!near)return;
    w.box(p+up*.47,{width+.32,depth+.35,.94},.36,yaw);
    for(double level:{3.52,h-.25}) w.box(p+up*level,{width+.38,depth+.38,.25},.25,yaw);
    for(int side:{-1,1}){
        for(int k=0;k<4;k++){
            V a=p+x*(width*side*.506)+y*(depth*(k-1.5)*.24);
            w.box(a+up*(h*.51),{.19,.145,h*.97},.243,yaw);
            if(k==3)continue;
            double floor=4.41;
            do{
                V v=a+y*(depth*.12)+up*floor;
                w.box(v,{.085,1.16,1.67},.15,yaw);
                w.box(v+up*.021,{.13,.075,1.7},.65,yaw);
                w.box(v-up*.736,{.34,1.51,.14},.48,yaw);
                floor+=2.86;
            }while(floor<h-.72);
        }
        V q=p+x*(width*side*.50)+y*(depth*.21);
        w.box(q+up*1.28,{.37,1.36,2.56},.22,yaw);
        w.box(q+up*2.72,{.61,1.76,.24},.33,yaw);

        w.box(p+y*(side*depth*.512)+up*3.06,{width*.70,.52,.24},.435,yaw);
    }
}
void town(World& w){
    V center{0,-4989,0};
    w.begin("F01.SouthWall",1);
    for(int i=0;i<100;i++){
        if(i<3 || i>=97 || i==49 || i==50)continue;
        V p=center+spoke(pi*i/100)*500,q=center+spoke(pi*(i+1)/100)*500;
        w.beam(p+up*6.85,q+up*6.85,6.55,13.7,.46);
        w.beam(p+up*13.9,q+up*13.9,7.42,.59,.65);
        for(int j=0;j<5;j++)w.beam(p+(q-p)*(j/5.)+up*14.81,p+(q-p)*(j/5.+.088)+up*14.81,1.92,1.54,.54);
        if(i%5==0 && i!=45 && i!=55){
            course(w,p,8.83,18.5,.54,12);
            course(w,p+up*18.5,9.57,2.42,.42,12);
            w.cylinder(p+up*20.92,9.68,.051,9.1,12,.27);
        }
    }
    w.begin("F01.NorthGate",1);
    V gate=center+north*499.6;
    for(int s:{-1,1}){
        V c=gate+east*(s*16.);
        course(w,c,8.03,20.09,.45,16);
        course(w,c+up*20.09,8.43,1.31,.67,16);
        pinnacle(w,c+up*21.4,8.52,12.3);
        w.box(c-east*(s*6.42)+up*5.7,{4.29,9.22,11.4},.51);
        lightpost(w,c-east*(s*9.31)-north*7,5.8);
    }
    band(w,gate+up*10.5,east,7.3,12.45,6.23,0,pi,28,.47);
    for(int s:{-1,1})band(w,gate+up*10.5+north*(s*3.23),east,7.38,8.36,.62,0,pi,23,.7,.011);
    w.begin("F01.SouthTown",1);
    for(int i=-28;i<=28;i++)for(int j=0;j<27;j++){
        int key=1017*i+7001*j;
        V p=center+V{i*16.63+5.18*std::sin(j*.43)+noise1(key)*2.,27.+j*17.33+8.1*std::cos(i*.40),0};
        if(length(p)>4961||length(p-center)>467||length(p-plaza)<61||length(p-palace)<62)continue;
        if(std::abs(p.x)<12 || (std::abs(p.x)<89&&p.y>-4895&&p.y< -4562))continue;
        if(p.x>89&&p.x<297&&p.y<-4655&&p.y>-4894)continue;
        if(j%8==1 && i%2==0)continue;
        double h=6.31+7.85*noise1(key*7);
        double yaw=(i+j)%2*pi/2+.108*std::sin(key*9.);
        house(w,p,9.4+2.38*noise1(key*9),11.2+2*noise1(key*17),h,yaw,key,false);
    }
    w.begin("F01.InnerBlocks",1);
    for(int side:{-1,1}) for(int j=0;j<17;j++){
        V p{side*40.,-4871.+j*15.75,0};
        if(length(p-plaza)<61||length(p-palace)<54)continue;
        house(w,p,12.2,13.1,9.6+4.23*noise1(j*side),0,j*side,true);
        if(length(p-plaza)>75&&length(p-palace)>76 && j<14)
            house(w,p-east*(side*14.79),11,14,8.+3.5*noise1(j*9),0,j*side+5,true);
    }
}
// Open vessels share a turned profile. Only the visible inner lip and bowl
// are lined, so a row of cups costs less than a stack of closed cylinders.
void earthenware(World& w,V p,double r,double h,bool jug,double clay){
    const int n=jug?12:9;
    auto strip=[&](double z,double a,double top,double b,double tone){
        for(int i=0;i<n;i++){
            V u=spoke(turn*i/n)*r,v=spoke(turn*(i+1)/n)*r;
            w.quad(p+u*a+up*(z*h),p+v*a+up*(z*h),p+v*b+up*(top*h),p+u*b+up*(top*h),tone);
        }
    };
    double neck=jug?.49:1.;
    strip(0,.53,.55, jug?1.:.86,clay);
    strip(.55,jug?1.:.86,.9,neck,clay);
    strip(.9,neck,1,neck+.05,.803);
    strip(1,neck+.05,1,neck-.10,clay);
    strip(1,neck-.10,.45,0,.782);
    if(jug){
        V handle=p+north*(1.29*r)+up*(h*.75);
        w.beam(p+north*(r*.48)+up*(h*.91),handle,.036,.036,clay);
        w.beam(handle,p+north*(r*.95)+up*(h*.49),.036,.036,clay);
    }
}
void potter(World& w,V a,V inward){
    V rack=a+inward*.97-north*1.67+up*1.0435;
    for(int s:{-1,1})for(int e:{-1,1})
        w.box(rack+north*(1.08*s)+inward*(.28*e)+up*.524,{.06,.07,1.048},.29);
    for(int row=0;row<3;row++){
        V shelf=rack+up*(.46*row+.05);
        w.box(shelf-up*.025,{.7,2.31,.05},.41);
        for(int k=-2;k<=2;k++)
            if(row!=2||k!=1)earthenware(w,shelf+north*(k*.388),.134,.18+.17*noise1(k+row*3),row!=1,k%2?.791:.814);
    }
    for(int i=0;i<6;i++){
        V q=a+inward*(.53+.52*noise1(i))+north*(i*.52-.19)+up*1.0435;
        earthenware(w,q,.19,i%3?.265:.49,i%3==0,i%2?.791:.814);
    }
}
void greengrocer(World& w,V a,V inward){
    for(int i=-2;i<=2;i++){
        V q=a+inward*(.63+.25*noise1(i))+north*(i*1.106)+up*1.0435;
        w.box(q+up*.032,{.88,1,.064},.43);
        for(int s:{-1,1}){
            w.box(q+north*(.48*s)+up*.15,{.87,.043,.25},.39);
            w.box(q+inward*(.412*s)+up*.125,{.05,.93,.19},.34);
        }
        for(int k=0;k<15;k++){
            V c=q+inward*((k%3-1)*.235)+north*((k/3-2)*.174)+up*.071;
            double r=.082+.018*noise1(k+i*17);
            double color=i==1?.826:(i<0?.58:.73);
            w.cylinder(c,r*.57,r,r*1.25,6,color);
            w.cylinder(c+up*(r*1.25),r,r*.37,r*.82,6,color);
        }
    }
}
void market(World& w){
    w.begin("F01.Shopfronts",1);
    for(int side:{-1,1})for(int j=0;j<15;j++){
        double y=-4859.+j*17.5;
        V p{66.+side*12.65,y,0};
        if(std::abs(y+4800)<11 || std::abs(y+4684)<7)continue;
        if(side<0 && length(p-plaza)<57)continue;
        house(w,p,9.03,14.42,8.20+3.7*noise1(j*side),0,j+side,true);
        const V out=east*(-side),wall=p+out*(9.03*.5);
        V door=wall+north*(14.42*.21);
        w.box(door+out*.31+up*.068,{.64,1.76,.136},.55);
        for(int k:{-1,1})w.box(door+north*(k*.725)+out*.20+up*1.31,{.18,.125,2.61},.256);
        for(double z:{.55,2.12})w.box(door+out*.21+up*z,{.064,1.27,.098},.172);
        for(int k=-1;k<=1;k++){
            V window=wall+north*(14.42*.24*k)+up*4.41;
            if((j+k+side)%3==0){
                for(int e:{-1,1}){
                    V leaf=window+out*.16+north*(.30*e);
                    w.box(leaf,{.135,.574,1.62},.256);
                    for(double z:{-.51,.51})w.box(leaf+out*.088+up*z,{.06,.55,.073},.196);
                }
            }else w.box(window+out*.13+up*.23,{.09,1.15,.065},.44);
        }
        if(j==6 && side>0){
            V display=wall+out*.24-north*1.18+up*1.65;
            w.box(display,{.12,4.5,1.53},.122);
            for(int k=-3;k<=3;k++)w.box(display+out*.11+north*(.73*k),{.14,.083,1.57},.26);
            for(int e:{-1,1})w.box(display+out*.08+up*(e*.806),{.48,4.74,.145},.33);
            w.box(display+out*.09+up*.176,{.12,4.5,.075},.24);
            // Timber samples and a saw-horse stand on the private side of the sill.
            V horse=wall+out*1.05-north*1.26;
            w.box(horse+up*.86,{.21,2.08,.15},.28);
            for(int e:{-1,1})for(int leg:{-1,1}){
                V end=horse+north*(e*.74);
                w.beam(end+out*(leg*.40),end+up*.85,.095,.115,.27);
            }
            for(int k=0;k<3;k++)
                w.box(horse+up*(.986+.103*k)+north*(k*.13),{.36,2.71-.23*k,.10},.31+.03*k);
        }
    }
    w.begin("F01.Market",1);
    for(int side:{-1,1})for(int j=0;j<15;j++){
        double y=-4859.+j*17.5;
        V p{66.+side*12.65,y,0};
        if(std::abs(y+4800)<11 || std::abs(y+4684)<7)continue;
        if(side<0 && length(p-plaza)<57)continue;
        if(j>10)continue;
        if(side>0 && j>=4 && j<=6){
            // Shallow, walkable stone channel follows the street, independent of stall depth.
            V drain=p-east*(side*9.25);
            w.box(drain+up*.006,{.28,17.49,.012},.851);
            for(int k=-8;k<=8;k++){
                V block=drain+north*(k*17.5/17.);
                for(int e:{-1,1})w.box(block+east*(e*.20)+up*.021,{.15,1.015,.042},.874);
            }
            for(int k=-3;k<=3;k++)
                w.box(drain+north*(k*.084)+up*.023,{.30,.036,.027},.855);
        }
        if(side>0 && j==6)continue;
        if(side<0 && j%3==1)continue;
        V a=p-east*(side*(7.99+.71*noise1(j+side)));
        const V inward=east*side;
        const double reach=std::abs(p.x-a.x)-9.03*.5;
        const V head=a+up*2.71,ledger=head+inward*reach+up*(reach*.92/4.46);
        w.beam(head-north*3.4,head+north*3.4,.145,.15,.31);
        w.beam(ledger-north*3.4,ledger+north*3.4,.19,.19,.29);
        for(int k:{-1,1}){
            w.box(a+north*(3.31*k)+up*1.41,{.12,.12,2.82},.27);
            const V end=head+north*(3.31*k);
            w.beam(end,ledger+north*(3.31*k),.12,.15,.32);
            w.beam(end-up*.64,end-north*(k*.71),.096,.12,.34);
            w.beam(end-up*.64,end+inward*.79+up*.163,.096,.12,.34);
        }
        for(int k=0;k<9;k++){
            V u=a+north*(k*.76-3.42)+up*2.79,v=u+north*.76,t=east*(side*4.46)+up*.92;
            w.quad(u,v,v+t,u+t,(j%3==2||k%2==0)?.66:.43);
            w.quad(u-up*.21,v-up*.21,v,u,k%2?.36:.62);
            V b=(u+v)*.5-up*.374;
            w.tri(u-up*.209,b,v-up*.209,k%2?.39:.68);
            w.beam(u-up*.21,b,.045,.05,.650);
            w.beam(b,v-up*.21,.045,.05,.650);
        }
        // Recess the boards and keep the frame inside the counter overhang.
        w.box(a+inward*.90+up*.48,{1.60,5.78,.96},.36);
        for(double h:{.16,.84})w.box(a+inward*.051+up*h,{.108,5.78,.12},.28);
        for(int k=-2;k<=2;k++)w.box(a+inward*.036+north*(1.404*k)+up*.48,{.15,.14,.96},.31);
        w.box(a+east*(side*.84)+up*.995,{1.99,6.12,.097},.55);
        if(side>0 && j==4)potter(w,a,inward);
        else if(side>0 && j==5)greengrocer(w,a,inward);
        else for(int k=-2;k<=2;k++){
            const int lot=17*j+3*k+side;
            V q=a+inward*(.65+.48*noise1(lot))+north*(k*1.117)+up*1.0435;
            w.cylinder(q,.331,.482,.345,10,.32);
            for(int m=0;m<6;m++)
                w.cylinder(q+spoke(m*pi/3+noise1(lot))*.24+up*.319,.139,.093,
                           .13+.14*noise1(lot+m),7,.514+.17*noise1(lot*10+m));
            w.cylinder(q+up*.34,.176,.119,.15+.14*noise1(lot+7),8,.65);
        }
        if(side>0 && (j==4 || j==5))continue;
        for(int k:{-1,1})w.box(p-east*(side*5.61)+north*(k*4.5)+up*.62,{1.45,1.89,1.24},.36);
    }
    for(int j=0;j<9;j++){
        V p{66,-4779.+j*18.11,0};
        for(int side:{-1,1}){
            V at=p+east*(side*8.19);
            // The messenger cables still need posts wherever the lane opens.
            w.cylinder(at,.135,.082,7.91,8,.27);
            course(w,at+up*7.88,.161,.17,.66,10);
        }
        if(j%2==0)lightpost(w,p+east*3.83,4.04);
        if(j%3!=0)continue;
        for(int k=0;k<9;k++){
            double x=-6+k*1.5;
            V a=p+east*x+up*(5.71+1.27*std::pow(x/6,2)),
              b=p+east*(x+1.5)+up*(5.71+1.27*std::pow((x+1.5)/6,2));
            w.beam(a,b,.041,.041,.25);
            if(k==0)w.beam(a,p+V{-8.24,0,7.66},.05,.05,.246);
            if(k==8)w.beam(b,p+V{8.24,0,7.49},.05,.05,.246);
            w.tri(a,b,(a+b)*.5-up*(.68+.51*noise1(k*j+71)),k%2?.46:.65);
        }
    }
}
void watercourt(World& w){
    w.begin("F01.WaterCourt",1);
    V c{189,-4774,0};
    w.box(c+up*.053,{156,179,.106},.34);
    for(int side:{-1,1}){
        for(int j=-6;j<=6;j++){
            if(j==0)continue;
            V p=c+V{side*81.,j*14.,0};
            w.box(p+up*.377,{2.72,13.96,.754},.52);
            tree(w,p,8.4+2.3*noise1(j),1.96,j*11,true);
        }
        w.box(c+V{0,side*89.,.4},{156,1.8,.8},.48);
        for(int j=0;j<24;j++){
            V p=c+V{(j-11.5)*6.5,side*2.35,0};
            w.box(p+up*.62,{.17,.17,1.24},.29);
            w.box(p+up*1.16,{6.5,.119,.11},.33);
        }
    }
    w.box(c+up*.09,{157,5.,.18},.56);
    for(int i=-2;i<=2;i++) for(int side:{-1,1})
        course(w,c+V{i*27.,side*2.3,0},.391,1.48,.52,8);
}

V hill(double x,double y){return {x,y,field(x,y)};}

// 构建 L2 星落三孔青石拱桥（冻结坐标 {157, -2820, 7.8}，跨度 y∈[-2834, -2806]）。
// 桥面采用平滑二次抛物拱（最大坡度 ~6.9° < Walk.cpp 上限），两侧设精雕石栏、入水桥墩与迎水分水石，
// 保留在碰撞树中供玩家稳步过河，并在桥头 4 处承托符文水晶灯柱。
void buildStoneBridge(World& w){
    w.begin("F01.StoneBridge",1);
    const double cx=bridgeCenterX, cy=bridgeCenterY;
    const double halfL=bridgeHalfSpan; // 14.0m
    const double halfW=bridgeHalfW;    // 6.10m (可行走青石板桥面半宽)
    const double outerW=halfW+0.78;    // 含护栏总半宽 6.88m
    constexpr int segs=24;

    // 1) 桥面青石板主体（Pavers: tone 0.52..0.58）+ 桥端 6.2m 平滑接地引坡（斜率 < 2°），
    //    即使地形采样步长为 6.5m 也能保证零缝隙、零台阶、稳步上桥。
    constexpr double rampLen=6.2;
    auto deckSurface=[&](double y){
        if(std::abs(y-cy)<=halfL) return bridgeDeckZ(y);
        double over=std::abs(y-cy)-halfL;
        double endZ=bridgeDeckZ(cy+(y>cy?halfL:-halfL));
        double gZ=field(cx,y);
        double t=ramp(over/rampLen);
        return endZ*(1.-t)+gZ*t;
    };
    constexpr int rampExtra=8;
    for(int i=0;i<segs+rampExtra;++i){
        double y0=(cy-halfL-rampLen)+(2.*halfL+2.*rampLen)*i/(segs+rampExtra);
        double y1=(cy-halfL-rampLen)+(2.*halfL+2.*rampLen)*(i+1)/(segs+rampExtra);
        double z0=deckSurface(y0), z1=deckSurface(y1);
        // 桥面微拱（中心 +0.06m）并收敛明暗波动，使整座三孔青石拱桥呈浑然一体的典雅青石质感。
        double tone=.542+.006*std::sin(y0*.35);
        for(int k=0;k<4;++k){
            double u0=-1.+0.5*k, u1=-1.+0.5*(k+1);
            double x0=cx+u0*halfW, x1=cx+u1*halfW;
            double c0=0.05*(1.-u0*u0), c1=0.05*(1.-u1*u1);
            w.quad({x0,y0,z0+c0},{x1,y0,z0+c1},{x1,y1,z1+c1},{x0,y1,z1+c0},tone);
        }
        // 桥面下方厚石板承台（防止从河面低视角仰望看到桥底透空）
        double thick=0.68;
        w.quad({cx-outerW,y0,z0-thick},{cx-outerW,y1,z1-thick},{cx+outerW,y1,z1-thick},{cx+outerW,y0,z0-thick},.28);
    }

    // 2) 三孔石砌拱券与外侧拱脸石壁（主中拱宽 11.2m 净空越过 4.3m 水面 + 南北两侧 4.8m 副拱）。
    struct ArchSpec { double ay, radius, centerZ; };
    const ArchSpec arches[3]={
        {cy,       5.60, 1.55}, // 主中拱：拱顶腹面 z=7.15m，高于 4.3m 水面 2.85m
        {cy-9.65,  2.55, 3.05}, // 南副拱：拱顶腹面 z=5.60m
        {cy+9.65,  2.55, 3.05}  // 北副拱：拱顶腹面 z=5.60m
    };
    for(const auto& ar:arches){
        // 拱券石砌环（Limestone 拱脸镶石 + Masonry 内衬）
        band(w,{cx,ar.ay,ar.centerZ},north,ar.radius,ar.radius+0.78,outerW*2.02,0.06*pi,0.94*pi,18,.40,.008);
        // 两侧凸出装饰拱眉线脚（增强近景电影建筑雕刻感）
        for(double sx:{-1.,1.})
            band(w,{cx+sx*(outerW+0.08),ar.ay,ar.centerZ},north,ar.radius+0.08,ar.radius+0.44,0.22,0.06*pi,0.94*pi,18,.44,.01);
        // 拱腹与桥面之间的三角侧腹石砌墙（Spandrel Wall），保证桥侧实心不穿帮
        constexpr int spSteps=12;
        for(int j=0;j<spSteps;++j){
            double a0=0.06*pi+(0.88*pi)*j/spSteps;
            double a1=0.06*pi+(0.88*pi)*(j+1)/spSteps;
            double y0=ar.ay+(ar.radius+0.68)*std::cos(a0);
            double zBot0=ar.centerZ+(ar.radius+0.68)*std::sin(a0);
            double y1=ar.ay+(ar.radius+0.68)*std::cos(a1);
            double zBot1=ar.centerZ+(ar.radius+0.68)*std::sin(a1);
            double zTop0=deckSurface(y0), zTop1=deckSurface(y1);
            if(zTop0>zBot0+0.05 && zTop1>zBot1+0.05){
                w.quad({cx-outerW,y0,zBot0},{cx-outerW,y1,zBot1},{cx-outerW,y1,zTop1},{cx-outerW,y0,zTop0},.29);
                w.quad({cx+outerW,y1,zBot1},{cx+outerW,y0,zBot0},{cx+outerW,y0,zTop0},{cx+outerW,y1,zTop1},.29);
            }
        }
    }

    // 3) 深埋河床的厚重入水桥墩与迎水尖角分水石（Cutwater），底部直插 Z=0.6m 彻底杜绝浮空。
    for(double py:{cy-6.35, cy+6.35}){
        double topZ=deckSurface(py)-0.35;
        w.box({cx,py,(0.6+topZ)*.5},{outerW*2.04, 1.85, topZ-0.6},.27);
        // 东西两侧迎水/背水分水尖墩与石雕帽顶
        for(double sx:{-1.,1.}){
            V base{cx+sx*(outerW+0.02), py, 0.6};
            V tip {cx+sx*(outerW+1.85), py, 0.6};
            double capZ=5.35;
            V bL=base-north*0.92, bR=base+north*0.92;
            V tL=bL+up*(capZ-0.6), tR=bR+up*(capZ-0.6), tTip=tip+up*(capZ-0.6);
            if(sx>0){
                w.quad(bR,tip,tTip,tR,.31);
                w.quad(tip,bL,tL,tTip,.31);
                w.tri(tL,tTip,tR,.42);
            }else{
                w.quad(bL,tip,tTip,tL,.31);
                w.quad(tip,bR,tR,tTip,.31);
                w.tri(tR,tTip,tL,.42);
            }
            // 分水帽尖锥
            w.tri(tL,tTip,base+up*(capZ+0.55),.44);
            w.tri(tTip,tR,base+up*(capZ+0.55),.44);
        }
    }
    // 南北两端厚重桥台挡土墙（R3 收窄并沉降 -0.35m 贴合桥头草坡与灯柱基座，彻底消除 dream_dawn_03 两侧突出黑缝台阶）
    for(double sy:{-1.,1.}){
        double ay=cy+sy*(halfL+0.8);
        double abutTop=deckSurface(ay)-0.32;
        w.box({cx,ay,(0.6+abutTop)*.5},{outerW*1.98, 3.2, abutTop-0.6},.28);
        for(double sx:{-1.,1.}){
            double wingTop=deckSurface(ay)-0.92;
            V w0{cx+sx*(outerW-0.15), ay+sy*0.8, (0.6+wingTop)*.5};
            w.box(w0+east*(sx*0.85)+north*(sy*0.95),{2.5,1.05,std::max(1.2,wingTop-0.6)},.30,sx*sy*0.38);
        }
    }

    // 4) 雕花青石护栏、桥檐线脚、镂空栏柱与桥头 4 尊灯台基座。
    for(double sx:{-1.,1.}){
        double rx=cx+sx*(halfW+0.38);
        // 连续曲拱压顶扶手、石踏槛与外檐石线脚
        for(int i=0;i<segs;++i){
            double y0=(cy-halfL)+(2.*halfL)*i/segs;
            double y1=(cy-halfL)+(2.*halfL)*(i+1)/segs;
            double z0=bridgeDeckZ(y0), z1=bridgeDeckZ(y1);
            // 踏槛与外挑桥檐
            w.beam({rx,y0,z0+0.14},{rx,y1,z1+0.14},0.56,0.28,.41);
            w.beam({rx+sx*0.32,y0,z0-0.18},{rx+sx*0.32,y1,z1-0.18},0.34,0.26,.44);
            // 顶部圆润石扶手
            w.beam({rx,y0,z0+1.10},{rx,y1,z1+1.10},0.48,0.18,.43);
            // 中腰细石栏板
            w.beam({rx,y0,z0+0.62},{rx,y1,z1+0.62},0.16,0.52,.36);
        }
        // 等距雕花石柱 + 桥心青蓝符文徽石
        for(int p=0;p<=10;++p){
            double py=(cy-halfL)+(2.*halfL)*p/10.;
            double pz=bridgeDeckZ(py);
            bool isMainPost=(p==0 || p==5 || p==10);
            double pw=isMainPost?0.68:0.44;
            double ph=isMainPost?1.36:1.18;
            w.box({rx,py,pz+ph*.5},{pw,pw,ph},.42);
            w.box({rx,py,pz+ph+0.07},{pw+0.12,pw+0.12,0.14},.45);
            // 青铜柱顶饰环与中央符文嵌石
            if(isMainPost){
                course(w,{rx,py,pz+ph+0.14},pw*.36,0.08,.68,10);
                if(p==5) w.box({rx,py,pz+0.88},{pw+0.04,0.24,0.24},.82); // 桥心青蓝微光符文
            }
        }
        // 桥头灯柱石墩（精准对齐冻结坐标 {157±6.6, -2820±12.5}，托起桥头符文灯柱）
        for(double sy:{-12.5, 12.5}){
            double lx=cx+sx*6.6, ly=cy+sy;
            double lz=bridgeDeckZ(ly);
            w.box({lx,ly,lz-1.2},{1.32,1.32,2.8},.38);
            w.box({lx,ly,lz+0.42},{1.06,1.06,0.84},.44);
        }
    }
}

// 构建雕刻石质符文水晶灯柱（F01.RoadLanterns）：
// 严格遍历 Geography.h::dreamLanternAnchors()，确保每尊灯柱的发光晶石灯芯与 @water-atmosphere 的实灯坐标 100% 重合。
void buildRoadLanterns(World& w){
    w.begin("F01.RoadLanterns",1);
    const auto anchors=dreamLanternAnchors();
    for(const V& core:anchors){
        // 判断是否为 L2 桥头灯柱（灯芯在 Z=7.8m，落座于桥头石墩顶部 Z≈6.55m；普通古道灯柱高 3.35m 至灯芯）
        bool onBridge=(std::abs(core.y-bridgeCenterY)<15.0 && std::abs(core.x-bridgeCenterX)<10.0);
        double groundZ=onBridge?(bridgeDeckZ(core.y)+0.42):field(core.x,core.y);
        double shaftH=std::max(0.65, core.z-groundZ-0.45);
        V base{core.x, core.y, groundZ};

        // 1) 深埋八角石质阶梯基座（坡地深插 -0.75m 彻底消除浮空）
        w.cylinder(base-up*0.75, 0.44, 0.36, 0.95, 8, .36);
        course(w, base+up*0.20, 0.32, 0.16, .48, 8);

        // 2) 雕花锥形石柱身 + 中腰青蓝微光符文环（Finish::Glass）
        w.cylinder(base+up*0.36, 0.21, 0.145, shaftH, 8, .50);
        double runeZ=groundZ+0.36+shaftH*0.58;
        course(w, {core.x, core.y, runeZ}, 0.195, 0.14, .82, 8);
        course(w, {core.x, core.y, runeZ-0.06}, 0.22, 0.05, .68, 8);
        course(w, {core.x, core.y, runeZ+0.15}, 0.22, 0.05, .68, 8);

        // 3) 灯头青铜承盘与四爪锻铁弧形灯笼架
        double trayZ=core.z-0.42;
        course(w, {core.x, core.y, trayZ-0.08}, 0.30, 0.11, .68, 8);
        course(w, {core.x, core.y, trayZ+0.03}, 0.24, 0.06, .20, 8);
        for(int i=0;i<4;++i){
            double a=i*pi*0.5+pi*0.25;
            V d=spoke(a);
            V pBot{core.x+d.x*0.24, core.y+d.y*0.24, trayZ+0.05};
            V pMid{core.x+d.x*0.34, core.y+d.y*0.34, core.z};
            V pTop{core.x+d.x*0.22, core.y+d.y*0.22, core.z+0.44};
            w.beam(pBot,pMid,0.045,0.045,.20);
            w.beam(pMid,pTop,0.045,0.045,.20);
        }

        // 4) 悬浮八面菱形暖金水晶灯芯（几何中心严格对齐 core，Finish::Lumen: tone 0.94）
        V cTop=core+up*0.32, cBot=core-up*0.30;
        for(int i=0;i<8;++i){
            V d0=spoke(i*turn/8.)*0.185, d1=spoke((i+1)*turn/8.)*0.185;
            w.tri(core+d0, core+d1, cTop, .945);
            w.tri(core+d1, core+d0, cBot, .930);
        }

        // 5) 奇幻飞檐青铜帽顶与尖刹
        w.cylinder({core.x, core.y, core.z+0.42}, 0.44, 0.09, 0.32, 8, .66);
        w.cylinder({core.x, core.y, core.z+0.74}, 0.07, 0.015, 0.24, 6, .70);
    }
}

// 构建连续高细分星落溪流水面与碧潭、跌水弧面（F01.River -> Finish::Water -> M_DreamWater）。
// 水面严格高于河床 0.35~4.0m，边缘略宽于河床并嵌入岸坡防漏光破洞。
void buildRiverWater(World& w){
    w.begin("F01.River",1);
    auto emitRibbon=[&](V p0,V p1,double hw0,double hw1,double z0,double z1,bool fallSeg){
        V dir=p1-p0; dir.z=0;
        double len=length(dir);
        if(len<1e-3)return;
        V fwd=dir/len;
        V right{fwd.y,-fwd.x,0};
        int lonSteps=std::max(4, int(std::ceil(len/(fallSeg?1.8:4.2))));
        constexpr int latSteps=6; // 横向 6 分段，呈现细腻波动与岸缘贴合
        auto pt=[&](int il,int ic){
            double u=double(il)/lonSteps;
            double v=-1.+2.*double(ic)/latSteps; // [-1, 1]
            // 边缘适当外扩 1.35m 嵌入岸坡，保证水面与湿岸无缝咬合无黑缝
            double hw=(hw0+(hw1-hw0)*u)+1.35;
            double wx=p0.x+fwd.x*(len*u)+right.x*(v*hw);
            double wy=p0.y+fwd.y*(len*u)+right.y*(v*hw);
            double zt=fallSeg?ramp(u):u;
            // 跌水弧面采用抛物外凸水舌曲线，真实呈现飞瀑冲出崖口的抛物形态
            double archOut=fallSeg?(std::sin(u*pi)*2.4):0.;
            wx+=fwd.x*archOut;
            double wz=z0+(z1-z0)*zt;
            // 横向最外缘微降 0.05m 嵌入岸坡，中心微拱 0.03m 增加水体反光层次
            wz+=(1.-v*v)*0.03-(std::abs(v)>0.95?0.05:0.);
            return V{wx,wy,wz};
        };
        for(int il=0;il<lonSteps;++il){
            for(int ic=0;ic<latSteps;++ic){
                V a=pt(il,ic), b=pt(il,ic+1), c=pt(il+1,ic+1), d=pt(il+1,ic);
                // 统一法线朝上（FieldCM 交换 X/Y 后 Cross(C-A, B-A) 等价于逻辑坐标系 Cross(B-A, C-A)；
                // 旧版 w.quad(a,d,c,b) 使 1,591 个河面三角面法线朝下，导致 M_HoloGrid 沿法线外抬时
                // 被错误压到不透明河面下方 3.2cm，在 WIREFRAME 态下提前露出了实体河水！）
                w.quad(a,b,c,d,fallSeg?.34:.28);
            }
        }
    };

    // 1) 沿星落溪流全部河段生成连续河面：
    //    跳过全部 3 段梯级瀑布垂直跌水段（a.fallAfter，由 People/Waterfalls.inl + M_Waterfall 独占表现）；
    //    上游蓄水台末端紧咬各自瀑口起点，保证水面无缝衔接到弧形飞瀑水帘。
    for(int i=1;i<riverNodeCount;++i){
        const auto& a=riverNodes[i-1];
        const auto& b=riverNodes[i];
        if(a.fallAfter) continue;
        emitRibbon({a.x,a.y,0},{b.x,b.y,0},a.halfWidth,b.halfWidth,a.waterZ,b.waterZ,false);
    }

    // 2) 高山悬潭圆形静池水面（中心 {-103,-2865}, 半径 13.5m, 水面 Z=24.05m，6 环 × 36 扇区）：
    //    承接 Stage 1 上瀑飞泻并平稳引流向 Stage 2 中瀑双叠宽幕。
    auto emitPool=[&](V center,double radius,int rings,int sectors){
        auto pPt=[&](int r,int s){
            double frac=double(r)/rings;
            double ang=turn*s/sectors;
            double rad=radius*frac*(1.+0.045*std::cos(ang*3.+0.6)+0.025*std::sin(ang*5.));
            double edgeDrop=(r==rings)?-0.05:0.;
            return center+V{rad*std::cos(ang), rad*std::sin(ang), edgeDrop};
        };
        for(int s=0;s<sectors;++s){
            w.tri(center, pPt(1,s), pPt(1,s+1), .28);
            for(int r=1;r<rings;++r){
                w.quad(pPt(r,s), pPt(r+1,s), pPt(r+1,s+1), pPt(r,s+1), .28);
            }
        }
    };
    emitPool({-103.0, -2865.0, 24.05}, 13.5, 6, 36);

    // 3) 星落碧潭圆形翡翠深潭水面（中心 {-38,-2860}, 半径 21.5m, 水面 Z=8.20m，8 环 × 48 扇区高细分）：
    //    与 Geography.h 的 riverQuery 碧潭坐标严格对齐，严密贴合中瀑底缘而不掏空双侧崖基。
    emitPool({-38.0, -2860.0, 8.20}, 21.5, 8, 48);
}

// 构建极具想象力的梦幻奇观几何（F01.DreamWonders）：
// 包含 L3 星落大瀑布绝壁岩阶与晶簇、L5 天穹巨石拱门（{-145,520,48}）、
// L6 四座浮空晶石群岛（严格 Z<=84m）、以及溪岸/湖湾自然风化涉水礁石群。
void buildDreamWonders(World& w){
    w.begin("F01.DreamWonders",1);

    // 辅助 1：棱柱发光青蓝水晶簇（Finish::Glass 0.80..0.86 + 尖端 Lumen 0.92 晶核）
    auto crystalCluster=[&](V origin,V upAxis,double scale,int seed,int count=5){
        V uAxis=unit(upAxis);
        V sideA=unit(cross(std::abs(uAxis.z)<0.9?up:east, uAxis));
        V sideB=cross(uAxis, sideA);
        for(int c=0;c<count;++c){
            double ang=c*turn/count+noise1(seed*17+c)*0.8;
            double tilt=(c==0)?0.08:(0.24+0.34*noise1(seed*23+c*7));
            V dir=unit(uAxis*std::cos(tilt)+(sideA*std::cos(ang)+sideB*std::sin(ang))*std::sin(tilt));
            V dA=unit(cross(std::abs(dir.z)<0.9?up:east, dir));
            V dB=cross(dir, dA);
            double len=scale*(c==0?1.35:(0.58+0.55*noise1(seed*31+c*11)));
            double rad=scale*(c==0?0.26:(0.14+0.11*noise1(seed*41+c*13)));
            V base=origin+(sideA*std::cos(ang)+sideB*std::sin(ang))*(scale*0.18*(c>0))-dir*(len*0.22);
            V shoulder=base+dir*(len*0.76);
            V tip=base+dir*len;
            constexpr int sides=6;
            for(int s=0;s<sides;++s){
                double a0=s*turn/sides, a1=(s+1)*turn/sides;
                V o0=dA*std::cos(a0)+dB*std::sin(a0);
                V o1=dA*std::cos(a1)+dB*std::sin(a1);
                double tone=(s%2==0)?0.81:0.85;
                w.quad(base+o0*rad, base+o1*rad, shoulder+o1*(rad*0.76), shoulder+o0*(rad*0.76), tone);
                // 晶尖高能发亮点缀
                w.tri(shoulder+o0*(rad*0.76), shoulder+o1*(rad*0.76), tip, (c==0 && s<2)?0.93:0.86);
            }
        }
    };

    // 辅助 2：高细节 16 边 5 层风化阶梯峭岩（叠加水平沉积层理阶梯，圆润台地顶盖取代尖锐金字塔锥顶）
    auto cragRock=[&](V base,double rx,double ry,double h,double embed,double yaw,int seed,bool mossTop){
        constexpr int sides=16;
        V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        const double zL[5]={-embed, h*0.22, h*0.52, h*0.80, h};
        const double sL[5]={1.22, 1.12, 0.96, 0.78, 0.56};
        auto ring=[&](int n,int k){
            n=(n%sides+sides)%sides;
            double a=(n+0.14*std::sin(n*3.1+seed))*turn/sides;
            // 叠加轻微水平沉积岩阶理凹凸（偶数层内收、奇数层微凸），增强斜光下山石雕琢层次
            double strata=(k==0)?0.0:(0.055*std::sin(k*2.4+seed*0.7)+0.03*std::cos(n*2.0-k*1.3));
            double mod=0.86+0.20*noise1(seed*29+n*13+k*7)+0.06*std::cos(n*2.0+seed)+strata;
            double lx=std::cos(a)*rx*sL[k]*mod;
            double ly=std::sin(a)*ry*sL[k]*mod;
            double dz=(k==4)?(0.08*h*std::cos(a*2.+seed)):(k==0?0.:0.05*h*std::sin(n*3.7+seed+k));
            return base+ux*lx+uy*ly+up*(zL[k]+dz);
        };
        V midCenter=base+ux*(rx*0.06*std::cos(seed))+uy*(ry*0.05*std::sin(seed))+up*(h*1.06);
        for(int n=0;n<sides;++n){
            for(int k=0;k<4;++k){
                double t=(k<=1?0.23:0.32+0.06*k)+0.03*std::sin(n*3.1+seed);
                w.quad(ring(n,k),ring(n+1,k),ring(n+1,k+1),ring(n,k+1),std::clamp(t,0.18,0.52));
            }
            // 双环台地圆顶过渡，避免尖角金字塔剪影
            V r0=ring(n,4), r1=ring(n+1,4);
            V i0=midCenter*0.48+r0*0.52+up*(h*0.04);
            V i1=midCenter*0.48+r1*0.52+up*(h*0.04);
            double topTone=mossTop?0.66:0.42;
            w.quad(r0,r1,i1,i0,mossTop?0.62:0.38);
            w.tri(i0,i1,midCenter,topTone);
        }
    };

    // =========================================================================
    // 1) L3 全部 3 段梯级瀑布湿黑玄武岩绝壁、悬潭护崖、中央苔藓分水巨礁与大 S 弯礁石群
    //    严格读取 Geography.h::dreamWaterfallStages() 单一真值，绝不捅穿弧形水幕！
    // =========================================================================
    for(const auto& st:dreamWaterfallStages()){
        V dXY{st.botCenter.x-st.topCenter.x, st.botCenter.y-st.topCenter.y, 0.0};
        double hSpan=std::max(1e-3, length(dXY));
        V fwd=dXY/hSpan;
        V sideDir=unit(cross(up, fwd)); // 向东流时指向北岸 +Y
        double yaw=std::atan2(fwd.y, fwd.x);
        double dropH=st.topCenter.z-st.plungeWaterZ;

        if(st.stage==1){
            // 上瀑（{-142,-2892,37.5} -> {-118,-2874,24.2}）：高崖源头飞瀑湿岩背壁与左右峡门
            for(int iy=-2;iy<=2;++iy){
                double offS=iy*4.4;
                double backOff=(std::abs(iy)>=2)?2.8:-1.5;
                V cp=st.topCenter+fwd*backOff+sideDir*offS;
                cp.z=st.plungeWaterZ-1.5;
                double hWall=(std::abs(iy)>=2)?(dropH+4.6):(dropH+0.6);
                cragRock(cp, (std::abs(iy)>=2)?7.2:5.2, 4.8, hWall, 4.0, yaw+0.12*iy, 3010+iy*7, std::abs(iy)>=2);
            }
            for(double sgn:{-1.,1.}){
                V wing=st.topCenter+fwd*9.5+sideDir*(sgn*(st.halfWidth+8.2));
                wing.z=st.plungeWaterZ-2.0;
                cragRock(wing, 11.5, 9.2, dropH+7.5, 6.0, yaw+sgn*0.25, 3030+int(sgn>0), true);
            }
            crystalCluster(st.topCenter+fwd*6.5+sideDir*(st.halfWidth+2.8)+up*(-dropH*0.42),
                           unit(fwd*0.7-sideDir*0.4+up*0.55), 2.1, 3041, 4);
        }else if(st.stage==2){
            // 中瀑双叠宽幕（L3 主景，{-74..-52,-2858,23.2->8.2}）：背崖严格退后至 x=-73.5..-75.5 紧贴弧幕后侧，
            // 保证绝不捅穿水幕，并精准雕琢中央苔藓分水巨礁 {-63,-2858}！
            for(int iy=-2;iy<=2;++iy){
                double offS=iy*6.8;
                double backOff=(std::abs(iy)>=2)?5.5:-2.6;
                V cp=st.topCenter+fwd*backOff+sideDir*offS;
                cp.z=4.2;
                double hWall=(std::abs(iy)>=2)?23.8:18.6;
                double rxC=(std::abs(iy)>=2)?8.2:6.0;
                cragRock(cp, rxC, 6.0, hWall, 4.5, yaw+0.14*iy, 3050+iy*7, std::abs(iy)>=2);
            }
            // 中央苔藓分水巨礁（严格对齐 reefCenter={-63,-2858}, reefHalfW=2.45m, reefTopZ=17.80m）：
            // R6.5 扎根加厚修正：基底深埋至 z=0.5m（baseZ=4.2, embed=3.7，远低于 waterZ=8.2m 与潭底），
            // 水下裙脚敦实宽阔并由基礁无间隙衔接至背壁，彻底消除潭面底脚悬空影；水上宽度严格收敛不捅穿双股飞瀑！
            if(st.hasDividerReef){
                // 主分水礁（顶高 ≈ 17.6m，水下扎根至 z=0.5m）
                double reefH=st.reefTopZ-4.2;
                cragRock({st.reefCenter.x-1.2, st.reefCenter.y, 4.2}, 5.6, st.reefHalfW*0.92, reefH-0.4, 3.7, yaw, 3081, true);
                // 礁后衔接背壁段，消除礁石与玄武背崖间透光缝
                cragRock({st.reefCenter.x-6.8, st.reefCenter.y, 4.2}, 5.4, st.reefHalfW*0.88, reefH*0.90, 3.7, yaw+0.12, 3082, true);
                // 水下宽裙基礁（仅露出水面 +1.5m，宽于上部礁身形成真实河床基座扎根感）
                cragRock({st.reefCenter.x+1.2, st.reefCenter.y, 3.8}, 6.2, st.reefHalfW*1.18, 5.8, 3.2, yaw-0.08, 3084, false);
                // 礁前低矮涉水碎岩，承接分水浪花
                cragRock({st.reefCenter.x+4.8, st.reefCenter.y, 4.2}, 3.0, st.reefHalfW*0.72, 5.8, 3.2, yaw-0.18, 3083, true);
            }
            // 左右雄峻玄武岩峡门护崖，紧夹宽 22m 飞瀑两侧
            cragRock({-68.0, -2879.0, 5.8}, 14.5, 11.2, 23.5, 7.0, 0.22, 3101, true);
            cragRock({-68.0, -2837.0, 5.8}, 14.8, 11.5, 25.0, 7.0, -0.28, 3102, true);
            cragRock({-86.0, -2888.0, 18.0}, 17.0, 14.0, 21.0, 10.0, 0.55, 3103, true);
            cragRock({-88.0, -2828.0, 18.0}, 16.5, 13.8, 22.5, 10.0, -0.48, 3104, true);
            // 两侧低矮涉水岩肩压实水幕底缘
            cragRock({-55.0, -2872.0, 5.2}, 6.0, 4.8, 7.8, 4.0, 0.3, 3106, false);
            cragRock({-55.0, -2844.0, 5.2}, 6.0, 4.8, 8.2, 4.0, -0.3, 3107, false);
            // 补齐北侧峡谷层理苔岩露头
            cragRock({-48.0, -2829.0, 9.8}, 8.6, 7.0, 10.8, 6.0, 0.38, 3121, true);
            cragRock({-38.0, -2824.0, 10.6}, 7.4, 6.2, 8.6, 5.2, -0.22, 3122, true);
            cragRock({-28.0, -2821.0, 8.8},  6.2, 5.2, 6.4, 4.2, 0.65, 3123, true);
            // 崖缝与碧潭边发光青蓝晶簇
            crystalCluster({-60.0, -2871.5, 13.0}, {0.7, 0.3, 0.65}, 2.6, 3201, 5);
            crystalCluster({-59.5, -2844.5, 14.5}, {0.7, -0.3, 0.65}, 2.5, 3202, 5);
            crystalCluster({-52.0, -2877.5, 8.6},  {0.3, 0.4, 0.85}, 2.1, 3203, 4);
        }else if(st.stage==3){
            // 下瀑跌水（{66,-2844,7.5} -> {78,-2838,4.8}）：两侧护石岩阶与涉水礁，不挡 S 弯主视线
            for(double sgn:{-1.,1.}){
                V shoulder=st.topCenter+fwd*4.8+sideDir*(sgn*(st.halfWidth+3.6));
                shoulder.z=st.plungeWaterZ-1.4;
                cragRock(shoulder, 5.2, 4.2, dropH+2.6, 3.2, yaw+sgn*0.4, 3150+int(sgn>0), true);
            }
            cragRock(st.botCenter+fwd*3.5-sideDir*(st.halfWidth+2.2)-up*1.0, 4.0, 3.2, 2.8, 2.8, yaw-0.6, 3155, true);
            crystalCluster(st.topCenter+fwd*3.5+sideDir*(st.halfWidth+2.2)+up*0.2,
                           unit(fwd*0.6-sideDir*0.5+up*0.6), 1.6, 3161, 4);
        }
    }
    // 碧潭岸边与大 S 弯凹/凸岸涉水风化礁石（贴合最新 S 弯坐标，激发 Single Layer Water 绕石白沫）
    const V riverRocks[]={
        {-20., -2876., 7.6}, {-28., -2840., 7.8}, {-12., -2832., 7.4},
        { 14., -2822., 6.6}, { 40., -2896., 6.4}, { 54., -2893., 6.2},
        { 88., -2826., 4.6}, {116., -2840., 4.2}, {132., -2814., 4.1},
        {182., -2830., 3.6}, {204., -2809., 3.5}, {258., -2827., 3.0},
        {276., -2786., 2.9}, {305., -2814., 2.7}, {326., -2774., 2.7}
    };
    for(int i=0;i<int(sizeof(riverRocks)/sizeof(riverRocks[0]));++i){
        V p=riverRocks[i];
        double r=1.8+1.9*noise1(3300+i*19);
        double h=1.3+1.5*noise1(3400+i*23);
        cragRock(p, r*1.18, r*0.86, h, 2.2, i*1.37, 3500+i, i%2==0);
    }

    // =========================================================================
    // 2) L5 天穹巨石拱门（冻结坐标：拱心 {-145, 520, 48.0}，跨度 76m，净高 38m，大幅加密细分）
    // =========================================================================
    {
        const V archCenter{-145.0, 520.0, 48.0};
        const double archYaw=0.14;
        const V uDir=spoke(archYaw);
        const V vDir=spoke(archYaw+pi*0.5);
        const double halfSpan=38.0;
        const double archRise=34.0;
        constexpr int arcSegs=52;
        constexpr int secSides=20;

        auto archRingPt=[&](int i,int s){
            double u=-1.+2.*double(i)/arcSegs;
            double lat=u*halfSpan;
            double zCent=archCenter.z-archRise*(u*u*0.88+0.12*std::pow(std::abs(u),3));
            // 低频非对称有机岩体起伏 + 水平地质沉积层理阶梯，使巨拱既有雄浑雕塑体块又有真实断层质感
            double strata=0.065*std::sin(zCent*0.72+u*1.9)+0.035*std::cos(zCent*1.85-u*0.9);
            double radV=(7.8+5.6*u*u)*(1.+0.14*std::sin(u*3.6+0.5)+0.06*std::cos(u*7.1)+strata*0.65);
            double radZ=(5.6+4.0*u*u)*(1.+0.12*std::cos(u*4.2-0.4)+0.05*std::sin(u*6.8)+strata*0.45);
            double dZdU=-archRise*(1.76*u+0.36*u*std::abs(u));
            V tang=unit(uDir*halfSpan+up*dZdU);
            V nUp=unit(cross(vDir, tang));
            double ang=s*turn/secSides+0.07*std::sin(s*2.1+u*2.8);
            // 增加自然花岗断层折面微棱角，配合后续预烘焙 Horizon AO 雕刻出拱腹阴暗层次
            double ridgeFacet=0.045*std::cos(s*4.0-u*5.2);
            double facet=0.92+0.14*std::sin(s*3.0+u*4.5)+0.06*noise1(5100+i*11+s*7)+ridgeFacet;
            double cs=std::cos(ang), sn=std::sin(ang);
            double localV=cs*radV*facet;
            double localZ=sn*radZ*facet*(sn>0.2?0.90:1.06);
            return V{archCenter.x,archCenter.y,0}+uDir*lat+up*zCent+vDir*localV+nUp*localZ;
        };

        for(int i=0;i<arcSegs;++i){
            for(int s=0;s<secSides;++s){
                V a=archRingPt(i,s), b=archRingPt(i+1,s), c=archRingPt(i+1,(s+1)%secSides), d=archRingPt(i,(s+1)%secSides);
                // 连续冷岩基础色阶 [0.36, 0.48]，交由预烘焙 AO 依据拱腹朝向自然压暗至 [0.29, 0.56]
                double tone=0.41+0.05*std::sin(i*0.32+s*0.48);
                w.quad(a,b,c,d,tone);
            }
        }
        for(double su:{-1.,1.}){
            V foot=V{archCenter.x,archCenter.y,0}+uDir*(su*halfSpan);
            foot.z=field(foot.x,foot.y);
            cragRock(foot, 17.5, 15.0, 22.0, 14.0, archYaw+su*0.4, 5300+int(su>0), true);
            cragRock(foot+vDir*(su*8.5), 11.0, 9.5, 14.0, 10.0, archYaw-su*0.7, 5310+int(su>0), true);
            // 拱脚崩积阶台岩组，加宽视觉根基并与悬垂藤蔓/山石坡道稳固咬合
            cragRock(foot-vDir*(su*7.5), 12.2, 10.0, 12.5, 11.0, archYaw+su*1.1, 5320+int(su>0), true);
            cragRock(foot+uDir*(su*12.5), 10.8, 9.2, 15.0, 12.0, archYaw-su*0.3, 5330+int(su>0), true);
        }
        for(int k=-4;k<=4;++k){
            double u=k*0.17;
            double lat=u*halfSpan;
            double zCent=archCenter.z-archRise*(u*u*0.88+0.12*std::pow(std::abs(u),3));
            V pos=V{archCenter.x,archCenter.y,0}+uDir*lat+up*(zCent-2.8)+vDir*((k%2?1.:-1.)*5.8);
            crystalCluster(pos, unit(vDir*(k%2?0.8:-0.8)-up*0.45), 2.8+0.8*(4-std::abs(k))*0.25, 5400+k*29, 5);
        }
    }

    // =========================================================================
    // 3) L6 浮空晶石群岛奇观（26 边 × 4 环圆润苔藓草丘顶 + 7 层崎岖峭岩底，严格 <= 83.5m）
    // =========================================================================
    struct SkyIslandSpec { V topCenter; double radius, depth; int seed; };
    const SkyIslandSpec islands[]={
        {{-240.0,   660.0, 74.0}, 32.0, 28.0, 6100},
        {{ -80.0,   720.0, 64.0}, 20.0, 20.0, 6200},
        {{-190.0,   410.0, 58.0}, 18.0, 18.0, 6300},
        {{ -95.0, -2890.0, 52.0}, 13.0, 14.5, 6400}
    };
    // 辅助 3：浮空晶石群岛伴生悬浮碎岩（倒锥多面棱岩 + 尖锐底部尾峰，严禁使用平底埋地 cragRock，
    // 否则在空中悬浮时底部会呈现平切混凝土灰石柱/石墩穿帮，如 chk_mtn.jpg 浮空岛四周所见）。
    auto floatingShard=[&](V topCenter,double rx,double ry,double depth,double yaw,int seed,bool mossTop){
        constexpr int sides=10;
        V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        const double zL[5]={0.0, -depth*0.14, -depth*0.38, -depth*0.68, -depth*0.92};
        const double sL[5]={0.96, 1.06, 0.84, 0.48, 0.18};
        auto ring=[&](int n,int k){
            n=(n%sides+sides)%sides;
            double a=(n+0.16*std::sin(n*3.3+seed))*turn/sides;
            double mod=0.82+0.24*noise1(seed*23+n*11+k*7)+0.06*std::cos(n*2.0+seed);
            // 随深度略微倾斜偏移，打破规整竖直圆锥柱感
            double drift=depth*0.09*std::sin(seed*1.7)*(k/4.);
            double lx=std::cos(a)*rx*sL[k]*mod+drift;
            double ly=std::sin(a)*ry*sL[k]*mod-drift*0.5;
            double dz=(k==0)?(0.10*depth*noise1(seed*37+n*5)):(0.06*depth*std::sin(n*2.9+seed+k));
            return topCenter+ux*lx+uy*ly+up*(zL[k]+dz);
        };
        V crown=topCenter+ux*(rx*0.05*std::cos(seed))+uy*(ry*0.05*std::sin(seed))+up*(depth*0.16);
        V tip=topCenter+ux*(depth*0.12*std::sin(seed*1.7))-up*(depth*1.12);
        for(int n=0;n<sides;++n){
            // 顶部微拱草苔或风化青岩帽
            w.tri(crown, ring(n,0), ring(n+1,0), mossTop?0.64:0.40);
            for(int k=0;k<4;++k){
                double t=(k>=2?0.22:0.31+0.04*k)+0.03*std::sin(n*3.1+seed);
                w.quad(ring(n,k+1), ring(n+1,k+1), ring(n+1,k), ring(n,k), std::clamp(t,0.19,0.46));
            }
            // 下部倒锥收尖，彻底告别平底切面
            w.tri(tip, ring(n+1,4), ring(n,4), 0.21);
        }
    };
    for(const auto& isl:islands){
        constexpr int sides=26;
        const double zOff[7]={0.0, -isl.depth*0.09, -isl.depth*0.24, -isl.depth*0.44, -isl.depth*0.66, -isl.depth*0.85, -isl.depth};
        const double rFac[7]={1.00, 1.07, 0.96, 0.76, 0.54, 0.31, 0.12};
        auto ring=[&](int s,int lv){
            s=(s%sides+sides)%sides;
            double ang=(s+0.10*std::sin(s*2.7+isl.seed))*turn/sides;
            double mod=0.87+0.19*noise1(isl.seed+s*17+lv*31)+0.05*std::cos(s*3.0+isl.seed);
            double rr=isl.radius*rFac[lv]*mod;
            double dz=0.04*isl.depth*std::sin(s*3.7+lv*1.7+isl.seed);
            double zz=std::min(82.5, isl.topCenter.z+zOff[lv]+dz);
            return V{isl.topCenter.x+rr*std::cos(ang), isl.topCenter.y+rr*std::sin(ang)*0.90, zz};
        };
        // 4 环圆润起伏草丘岛顶（彻底取代旧版平硬 12 角饼切片！）
        constexpr int topRings=4;
        const double tFrac[topRings+1]={0.0, 0.30, 0.62, 0.86, 1.00};
        const double tDome[topRings+1]={0.14, 0.125, 0.085, 0.035, 0.0};
        auto topPt=[&](int s,int tr){
            if(tr==topRings) return ring(s,0);
            V rim=ring(s,0);
            double f=tFrac[tr];
            double hump=isl.radius*tDome[tr]+0.25*std::sin(rim.x*0.21+rim.y*0.17)*f;
            return V{isl.topCenter.x*(1.-f)+rim.x*f,
                     isl.topCenter.y*(1.-f)+rim.y*f,
                     std::min(83.5, isl.topCenter.z+hump)};
        };
        V crown{isl.topCenter.x, isl.topCenter.y, std::min(83.5, isl.topCenter.z+isl.radius*0.14)};
        for(int s=0;s<sides;++s){
            w.tri(crown, topPt(s,1), topPt(s+1,1), .66);
            for(int tr=1;tr<topRings;++tr){
                w.quad(topPt(s,tr), topPt(s,tr+1), topPt(s+1,tr+1), topPt(s+1,tr), tr==topRings-1?.62:.65);
            }
            for(int lv=0;lv<6;++lv){
                double t=(lv>=3?0.22:0.32+0.04*lv)+0.04*noise1(isl.seed+s*11+lv*7);
                w.quad(ring(s,lv+1), ring(s+1,lv+1), ring(s+1,lv), ring(s,lv), std::clamp(t,0.18,0.48));
            }
            V botTip{isl.topCenter.x, isl.topCenter.y, isl.topCenter.z-isl.depth*1.08};
            w.tri(botTip, ring(s+1,6), ring(s,6), .22);
        }
        V coreBase{isl.topCenter.x, isl.topCenter.y, isl.topCenter.z-isl.depth*0.86};
        crystalCluster(coreBase, -up, isl.radius*0.25, isl.seed+55, 6);
        for(int k=0;k<3;++k){
            double ang=k*turn/3.+isl.seed*0.7;
            V sideP=isl.topCenter+V{std::cos(ang)*isl.radius*0.68, std::sin(ang)*isl.radius*0.60, -isl.depth*0.38};
            crystalCluster(sideP, unit(V{std::cos(ang)*0.7, std::sin(ang)*0.7, -0.55}), isl.radius*0.14, isl.seed+80+k*13, 4);
        }
        for(int sat=0;sat<7;++sat){
            double ang=sat*turn/7.+isl.seed*0.37;
            double dist=isl.radius*(1.28+0.42*noise1(isl.seed+sat*19));
            double dz=-isl.depth*(0.10+0.68*noise1(isl.seed+sat*29));
            V sp{isl.topCenter.x+std::cos(ang)*dist, isl.topCenter.y+std::sin(ang)*dist,
                 std::min(82.0, isl.topCenter.z+dz)};
            double sr=1.4+isl.radius*0.075*noise1(isl.seed+sat*43);
            double sDepth=sr*(2.4+1.1*noise1(isl.seed+sat*59));
            floatingShard(sp, sr*1.05, sr*0.78, sDepth, ang, isl.seed+200+sat, sat%2==0);
            if(sat%2==0) crystalCluster(sp-up*(sDepth*0.76), -up, sr*0.58, isl.seed+300+sat, 3);
        }
    }

    // =========================================================================
    // 4) L4 翡翠花海湖湾涉水风化礁石群（{240..420, -2790..-2610}）
    // =========================================================================
    const V coveReefs[]={
        {292., -2752., 2.4}, {328., -2726., 2.3}, {358., -2764., 2.2},
        {386., -2708., 2.1}, {344., -2662., 2.4}, {310., -2632., 2.6},
        {376., -2648., 2.2}, {412., -2686., 2.1}
    };
    for(int i=0;i<int(sizeof(coveReefs)/sizeof(coveReefs[0]));++i){
        V p=coveReefs[i];
        double r=2.2+2.4*noise1(7100+i*17);
        double h=1.6+2.2*noise1(7200+i*29);
        cragRock(p, r*1.25, r*0.85, h, 2.4, i*1.12, 7300+i, i%3!=0);
    }
}

void terrain(World& w){
    w.begin("F01.Terrain",1);
    // 均衡近方形横向采样断面（46m..360m 间步长控制在 9..26m，取代旧版 20..60m 大跨度长针条带）：
    // 彻底消除狭长四边形在星落溪谷拐弯处被对角切分产生的“斑马针条”法线跳跃！
    constexpr double deltas[]={0,2.2,4.2,5.87,6.65,8.2,10.6,14.2,19.,26.,35.,46.,
        55.,65.,76.,88.,101.,115.,130.,146.,163.,181.,200.,220.,242.,266.,292.,322.,356.,
        398.,452.,520.,610.,730.,880.,1060.,1280.,1540.,1840.,2180.,2580.,3040.,3560.,4160.,4890.};
    auto side=[&](double y,int direction){
        std::vector<V> points;
        points.reserve(sizeof(deltas)/sizeof(deltas[0]));
        double border=std::sqrt(std::max(0.,4989.*4989.-y*y))-axis(y)*direction;
        for(double distance:deltas){
            double x=axis(y)+direction*(border*distance/(border+distance*1.74));
            if(distance>80.){
                double t=(distance-80)/4810.;
                x=axis(y)+direction*(80.*border/(border+139.2)+t*(border-80.*border/(border+139.2)));
            }
            V p=hill(x,y);
            if(distance>=4890.)p.z=0;
            points.push_back(p);
        }
        return points;
    };
    // 自适应最小扭曲对角剖分：选择高差更小的对角线切分四边形，杜绝山坡/溪谷出现锯齿明暗条纹。
    auto emitTerrainQuad=[&](V q0,V q1,V q2,V q3,double val){
        double d02=std::abs((q0.z+q2.z)*0.5-(q1.z+q3.z)*0.5);
        double d13=std::abs(q0.z-q2.z)-std::abs(q1.z-q3.z);
        (void)d02;
        if(d13<=0.){
            w.tri(q0,q1,q2,val); w.tri(q0,q2,q3,val);
        }else{
            w.tri(q0,q1,q3,val); w.tri(q1,q2,q3,val);
        }
    };
    for(int sign:{-1,1}){
        auto a=side(route[0].y,sign);
        auto section=[&](double y){
            auto b=side(y,sign);
            for(int k=0;k<int(a.size())-1;k++){
                const double cx=(a[k].x+a[k+1].x+b[k+1].x+b[k].x)*.25;
                const double cy=(a[k].y+a[k+1].y+b[k+1].y+b[k].y)*.25;
                const double cz=(a[k].z+a[k+1].z+b[k+1].z+b[k].z)*.25;
                double value=.42;
                const auto rq=riverQuery(cx,cy);
                const bool underBridge=(std::abs(cy-bridgeCenterY)<bridgeHalfSpan-0.8 && std::abs(cx-bridgeCenterX)<10.5);
                // R6.5 根治河岸凸岸/凹岸 90° 硬直角沙块补丁：
                // 严禁按三角格硬切 onConvexBeach (Part::Road) 或 onConcaveCut (Part::FieldStone)！
                // 仅将真正沉没在水面之下的河床与湖底设为白沙底质（供 SLW 透射焦散），
                // 陆地河岸全部统一保留平滑 Meadow，交由 M_Land 逐像素结合河道折线+FBM 噪声丝滑过渡白沙滩与湿岩根！
                const bool behindUpperWF=(cx<-118.0 && std::abs(cy+2874.0)<26.0 && cz>24.20);
                const bool behindMidWF=(cx<-52.0 && std::abs(cy+2858.0)<28.0 && cz>8.20);
                const bool behindWaterfall=behindUpperWF || behindMidWF;
                const double maxCornerZ=std::max({a[k].z,a[k+1].z,b[k+1].z,b[k].z});
                const bool inRiverBed=(!behindWaterfall && rq.dist<rq.halfWidth-1.0 && maxCornerZ<rq.waterZ-0.08 && !rq.isWaterfall);
                const bool inLakeShoal=(lakeShape(cx,cy)<0.96 && maxCornerZ<2.90);
                if(k<3 && !underBridge){
                    double ripple=.016*std::cos(cy*.095+k*1.37)+.010*std::sin(cx*.17-cy*.041);
                    value=std::clamp(.575-(k==1?.015:k==2?.024:0.)+ripple,.535,.625);
                }else if(inRiverBed || inLakeShoal){
                    double ripple=.018*std::sin(cx*.13+cy*.11);
                    value=std::clamp(.765+ripple,.725,.815);
                }else if(behindWaterfall){
                    // 上/中瀑背壁陡崖走深灰湿岩 Bedrock/FieldStone，烘托飞瀑与湿黑玄武岩
                    value=.24;
                }else{
                    // 移除旧版按列索引 k*.7 跳变的伪条纹，纯以平滑连续的生态湿度/日照过渡
                    const auto h=sampleHabitat(cx,cy);
                    double dry=1.-h.moisture01;
                    double patch=biomePatchNoise(cx,cy);
                    value=std::clamp(.415+.036*dry+.018*h.sunlight01+.016*(patch-.5),.390,.480);
                }
                if(sign>0)emitTerrainQuad(a[k],a[k+1],b[k+1],b[k],value);
                else emitTerrainQuad(a[k+1],a[k],b[k],b[k+1],value);
            }
            a=b;
        };
        for(size_t i=1;i<sizeof(route)/sizeof(route[0]);i++){
            double y0=route[i-1].y, y1=route[i].y, dy=y1-y0;
            // 在星落溪谷与中部山谷采用与横向接近的 6.5m / 8.5m 步长，兼顾河床精细度与方形网格质量
            double stepY=16.;
            if(y1>-3250. && y0<-2500.) stepY=6.5;
            else if(y1>180. && y0<920.) stepY=8.5;
            int n=std::max(1, int(std::ceil(dy/stepY)));
            for(int k=1;k<=n;k++)section(y0+dy*k/n);
        }
    }

    // 升级 F01.Lake 为 8 环 × 128 扇区同心高细分水面网格（保留精确 Z=3.0m 与既有湖岸轮廓），
    // 为 Single Layer Water 的 Gerstner 波浪 WPO 与浅滩焦散提供顺滑顶点插值。
    w.begin("F01.Lake",1);
    V water{1040,-2488,3.};
    constexpr int lakeSectors=128, lakeRings=8;
    const double ringFracs[lakeRings+1]={0.0, 0.18, 0.36, 0.54, 0.70, 0.82, 0.90, 0.96, 1.0};
    auto lakePt=[&](double t,double f){
        double r=(1.+.075*std::cos(t*5)+.035*std::cos(t*13))*f;
        return water+V{r*813.*std::cos(t),r*528.*std::sin(t),0};
    };
    for(int i=0;i<lakeSectors;i++){
        double a=turn*i/lakeSectors, b=turn*(i+1)/lakeSectors;
        w.tri(water, lakePt(a,ringFracs[1]), lakePt(b,ringFracs[1]), .28);
        for(int ri=1;ri<lakeRings;++ri){
            w.quad(lakePt(a,ringFracs[ri]), lakePt(a,ringFracs[ri+1]),
                   lakePt(b,ringFracs[ri+1]), lakePt(b,ringFracs[ri]), .28);
        }
        V p=lakePt(a,1.0), q=lakePt(b,1.0);
        w.quad(p-up*3,q-up*3,q,p,.38);
    }

    // 构建星落溪流连续高细分水面、L2 星落青石三孔拱桥、L1/L2 符文水晶灯柱与 L3/L5/L6 梦幻奇观。
    buildRiverWater(w);
    buildStoneBridge(w);
    buildRoadLanterns(w);
    buildDreamWonders(w);
    V island{674,-2503,17.};
    w.begin("F01.ShoreCliff",1);
    // Consecutive courses share the same displaced edges. The smaller
    // shoreline outcrops meet the water independently of the lighthouse.
    auto cliff=[&](V c,double width,double height,int seed){
        constexpr int slices=17;
        double lean=.21*std::cos(2.79*seed);
        auto anchor=[&](int n,int k){
            n%=slices;
            double a=(n+.19*std::sin(double(n*7+seed)))*turn/slices;
            double f=k/5.;
            double radius=width*(1.-.33*f+.133*std::sin(n*5+seed*1.7)+.071*std::sin(n*7.58+seed*1.72+k*.92));
            V v=spoke(a);
            v.y*=.74;
            return c+v*radius+V{height*lean*f,height*.071*f,height*f*(1+.09*std::cos(n*7.1+seed))};
        };
        for(int n=0;n<slices;n++){
            for(int k=0;k<5;k++){
                double tone=.382+.025*k+.091*std::sin(n*6.942+seed*7.73);
                w.quad(anchor(n,k),anchor(n+1,k),anchor(n+1,k+1),anchor(n,k+1),tone);
            }
            w.tri(anchor(n,5),anchor(n+1,5),c+up*height,.711);
            w.tri(c,anchor(n+1,0),anchor(n,0),.38);
        }
    };
    V foot{674,-2503,.09};
    cliff(foot,42.,17.,4);
    for(int i=0;i<19;i++){
        double a=i*turn/19.;
        double height=8.5+10.1*noise1(i*14);
        V q=foot+V{std::cos(a)*27.4,std::sin(a)*42.,0};
        cliff(q,18.+8.5*noise1(17*i),height,3*i+41);
        for(int j=0;j<4;j++){
            double reach=3.5+3.98*noise1(i*41+j*7);
            cliff(q+spoke(a+.25*j)*reach*(2.41+.38*j),reach,3.11+3.61*noise1(17*i+4*j),i*4+j*73);
        }
    }
    w.begin("F01.IslandTrees",1);
    for(int i=0;i<47;i++){
        double a=i*7.86,b=std::sin(i*.75);
        V q=foot+V{(20.93+4*b)*std::cos(a),34.43*std::sin(a),10.48+2.15*b};
        double h=10.91+12.31*noise1(i*159);
        if(q.x<655&&std::abs(q.y+2503)<14)h*=.45;
        tree(w,q,h,3.+1.76*noise1(i*123),i,i%4!=0);
    }
    w.begin("F01.MillIslet",1);
    course(w,island-up*3.7,13.8,5.04,.43,32);
    for(int k=0;k<16;k++){
        V d=spoke(k*turn/16),u=spoke(k*turn/16+pi/2);
        V base=island+d*11.8;
        w.cylinder(base,.828,.556,23.28,9,.51);
        for(double z:{6.,14.6,21.42}){
            V pane=island+spoke((k+.5)*turn/16)*11.91+up*z;
            w.box(pane,{.57,1.82,3.96},.145,(k+.5)*turn/16);
            w.beam(pane-u*1.21-up*2,pane+u*1.21-up*2,.86,.37,.617);
            w.beam(pane-u*.97,pane+u*.97,.71,.145,.418);
        }
        V edge=island+d*12.72+up*26.39;
        V next=island+spoke((k+1)*turn/16)*12.72+up*26.39;
        w.beam(edge,edge+up*1.53,.175,.21,.266);
        w.beam(edge+up*1.43,next+up*1.43,.183,.165,.241);
    }
    for(double z:{1.47,9.03,17.64,23.61})course(w,island+up*z,12.37,.69,.46,32);
    // R3 修复 dream_panoramic_02 湖心塔远距“断头悬空”穿帮 + R6 修复中腰白环断头错觉：
    // 原 z=28.6..32.2 的 tone=0.935 落在 Lumen 纯白发光区间，在白昼浅蓝天幕下易被误读为断头镂空；
    // 现改为暖灰石色 tone=0.62（Finish::Limestone），确保任意光照下塔身挺拔浑然一体。
    course(w,island+up*26.41,6.95,9.6,.48,8);
    course(w,island+up*28.60,7.28,3.6,.62,12);

    course(w,island,11.9,25.,.55,12);
    // 同步加粗并改为 8 边形厚实檐环（单面增大以免远距被分入 Structure 剔除，即使 >detailR 仍保持塔身浑然不断头）
    course(w,island+up*23.4,13.2,3.05,.41,8);
    for(int k=0;k<8;k++)column(w,island+up*26.4+spoke(pi*k/4)*9.6,1.27,9.5);
    pinnacle(w,island+up*35.7,14.,21.04);
    // 原旧版 F01.FirWood 随机双圆锥森林已移除，交由 BiomeFlora.cpp 按气候与递归群落规则统一生成。
    // 双轨 3D 地貌：在陡坡与山谷岩脊锚固错落叠压的棱角峭壁岩组，底部随坡度深埋山体杜绝悬空。
    w.begin("F01.CliffOutcrops",1);
    auto slab=[&](V base,double rx,double ry,double height,double slopeTan,double yaw,int seed,bool mossyCap){
        // 采用 7 边非对称板岩截面 + 错层断崖 + 倾斜棱脊顶面，避免单峰圆锥“土包”剪影。
        constexpr int sides=7;
        const double embed=std::max(4.0,std::max(rx,ry)*slopeTan*1.38+2.6);
        const V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        // 沿主崖面方向做单侧陡削倾斜，形成真实的地质断层劈裂感。
        const double shearX=height*(.18+.18*noise1(seed*19))*(seed%2?1.:-1.);
        const double shearY=height*(.10+.12*noise1(seed*23))*((seed/3)%2?1.:-1.);
        const double zLvl[4]={-embed, height*.22, height*.74, height};
        const double scaleLvl[4]={1.22, 1.05, .86, .48};
        auto ring=[&](int n,int k){
            n=(n%sides+sides)%sides;
            double a=(n+.26*std::sin(double(n*5+seed)))*turn/sides;
            // 拉大棱角起伏与水平节理错位，强化冷硬峭壁折面。
            double facet=1.+.24*std::sin(n*3.3+seed*1.9+k*1.1)+.14*std::cos(n*5.1-seed*1.2);
            double lx=std::cos(a)*rx*scaleLvl[k]*facet;
            double ly=std::sin(a)*ry*scaleLvl[k]*facet;
            // 顶层按主轴压扁为斜切岩脊，不做圆顶馒头。
            if(k==3) ly*=.46;
            double dz=k==3?(.26*height*std::cos(a-seed*.7)):(k==0?0.:.09*height*std::sin(n*3.1+seed));
            double f=k/3.;
            return base+ux*(lx+shearX*f)+uy*(ly+shearY*f)+up*(zLvl[k]+dz);
        };
        V crestA=base+ux*(shearX*1.06-rx*.28)+uy*(shearY*1.06)+up*(height*1.08);
        V crestB=base+ux*(shearX*1.06+rx*.30)+uy*(shearY*1.06)+up*(height*.96);
        for(int n=0;n<sides;++n){
            for(int k=0;k<3;++k){
                // 下层压暗为深玄武岩裂隙(Bedrock 0.24..0.31)，中上层为冷灰岩壁(FieldStone 0.34..0.52)。
                double tFace=(k==0?.265:.365+.055*k)+.055*std::sin(n*4.7+seed*2.3+k);
                tFace=std::clamp(tFace,.235,.54);
                w.quad(ring(n,k),ring(n+1,k),ring(n+1,k+1),ring(n,k+1),tFace);
            }
            // 顶面连向斜切双峰脊线，仅在极少数平缓湿坡顶面留薄苔草。
            V peak=(n<sides/2)?crestA:crestB;
            double capTone=(mossyCap && (n%4==0))?.74:std::clamp(.36+.08*std::cos(n*4.1+seed),.33,.48);
            w.tri(ring(n,3),ring(n+1,3),peak,capTone);
        }
    };
    // 组合峭壁锚点：1 块主崖板 + 2~3 块错落咬合的锐角副岩板，构造层次丰富的山体峭壁群。
    auto crag=[&](V base,double rx,double ry,double height,double slopeTan,double yaw,int seed,bool mossyCap){
        slab(base,rx*1.22,ry*.74,height,slopeTan,yaw,seed,mossyCap);
        const V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        for(int sub=0;sub<3;++sub){
            double ang=(sub-1)*.92+.28*std::sin(seed+sub*3.7);
            double distX=(sub==1?-.42:(sub==0?.52:-.12))*rx;
            double distY=(sub==2?.46:-.28)*ry;
            V sp=base+ux*distX+uy*distY;
            sp.z=field(sp.x,sp.y);
            double sRx=rx*(.48+.24*noise1(seed+sub*17));
            double sRy=ry*(.42+.20*noise1(seed+sub*29));
            double sH=height*(sub==0?.78:sub==1?.58:.44);
            slab(sp,sRx,sRy,sH,slopeTan,yaw+ang,seed*5+sub*13+7,false);
        }
    };

    // 1) 中部山谷重点崖壁区（y∈[200, 880]）：重点服务 biome_cliff 与 biome_glide 镜头，呈现立体崖壁群。
    for(int iy=0;iy<14;++iy){
        double y=220.+iy*48.+14.*std::sin(iy*2.31);
        double ax=axis(y);
        for(int sideSign:{-1,1}){
            for(int ix=0;ix<3;++ix){
                int seed=701+iy*37+ix*19+(sideSign>0?97:0);
                double offset=46.+ix*54.+22.*noise1(seed*11);
                double x=ax+sideSign*offset;
                auto h=sampleHabitat(x,y);
                if(h.slopeDeg<13.5 || h.road.dist<h.road.halfWidth+h.road.shoulderW+14.)continue;
                if(h.buildingClear<20. || h.lakeDist<20. || h.riverDist<12.)continue;
                // 避开 L5 天穹巨石拱门中心走廊，保留开阔透视框景
                if(std::hypot(x+145.,y-520.)<44.)continue;
                if(noise1(seed*5)<.28)continue;
                V p{x,y,h.height};
                double rx=6.5+8.5*noise1(seed*13);
                double ry=5.2+6.8*noise1(seed*17);
                double ch=5.4+9.8*noise1(seed*29)*(0.75+0.55*ramp((h.slopeDeg-12.)/18.));
                double yaw=std::atan2(h.normal.y,h.normal.x)+.45*(noise1(seed*31)-.5);
                crag(p,rx,ry,ch,h.slope,yaw,seed,h.moisture01>.46);
                // 伴生崩积副岩：错落锚固在主崖侧下方，打破孤立块感。
                for(int b=0;b<2;++b){
                    double ang=yaw+1.45*(b?1.:-1.)+.4*noise1(seed+b*43);
                    double dist=(rx+ry)*.52*(.85+.35*noise1(seed+b*61));
                    double bx=x+std::cos(ang)*dist, by=y+std::sin(ang)*dist;
                    auto bh=sampleHabitat(bx,by);
                    if(bh.road.dist<bh.road.halfWidth+bh.road.shoulderW+8.)continue;
                    crag({bx,by,bh.height},rx*.48,ry*.46,ch*.52,bh.slope,ang,seed*3+b+7,false);
                }
            }
        }
    }

    // 2) 全图山体陡坡崖岩露头地标（覆盖南北山麓与高山脊线）。
    for(int i=0;i<560;++i){
        double y=-3650.+7820.*noise1(i*83+19);
        if(y>200. && y<900.)continue; // 中部重点山谷已由上方密布
        int sideSign=(i%2==0)?1:-1;
        double offset=44.+460.*std::pow(noise1(i*137+7),1.45);
        double x=axis(y)+sideSign*offset;
        auto h=sampleHabitat(x,y);
        if(h.slopeDeg<18.5 || h.road.dist<h.road.halfWidth+h.road.shoulderW+16.)continue;
        if(h.lakeDist<24. || h.buildingClear<24. || h.riverDist<14.)continue;
        double rx=5.5+9.5*noise1(i*41);
        double ry=4.8+7.2*noise1(i*53);
        double ch=4.8+10.5*noise1(i*67);
        double yaw=std::atan2(h.normal.y,h.normal.x)+.6*(noise1(i*73)-.5);
        crag({x,y,h.height},rx,ry,ch,h.slope,yaw,1900+i,h.moisture01>.50);
    }

    // 路边自然风化岩块与里程石桩（移除旧版孤树与平顶蛋糕圆柱，改为低矮棱岩并严格避让所有岔路）。
    w.begin("F01.HighRoad",1);
    auto boulder=[&](V base,double r,double h,double slopeTan,double yaw,int seed){
        constexpr int sides=7;
        const double embed=std::max(.85,r*slopeTan*1.3+.55);
        const V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        auto pt=[&](int n,double z,double sr){
            n=(n%sides+sides)%sides;
            double a=n*turn/sides+.24*std::sin(n*3.7+seed);
            double wMod=.78+.38*noise1(seed*17+n*13);
            return base+ux*(std::cos(a)*r*sr*wMod)+uy*(std::sin(a)*r*sr*.76*wMod)+up*z;
        };
        V top=base+ux*(r*.16*std::cos(seed))+uy*(r*.12*std::sin(seed))+up*h;
        for(int n=0;n<sides;++n){
            double tSide=std::clamp(.42+.14*noise1(seed*11+n*5),.40,.62);
            w.quad(pt(n,-embed,1.16),pt(n+1,-embed,1.16),pt(n+1,h*.48,.86),pt(n,h*.48,.86),tSide);
            w.tri(pt(n,h*.48,.86),pt(n+1,h*.48,.86),top,std::clamp(tSide+.07,.43,.68));
        }
    };
    for(int k=0;k<460;k++){
        double y=-4330.+8750.*noise1(k*45+51), sign=k%2==0?1.:-1.;
        double x=axis(y)+sign*(12.5+noise1(k*673+56)*26.);
        if((sign>0 && y>-2745. && y<-2260.) || lakeShape(x,y)<1.09 || (y>3890. && y<4580.))continue;
        auto h=sampleHabitat(x,y);
        if(h.road.dist<h.road.halfWidth+h.road.shoulderW+2.8 || h.buildingClear<4. || h.riverDist<6.5)continue;
        double r=.75+noise1(k*47)*1.85;
        double bh=.55+r*(.42+.28*noise1(k*31));
        boulder({x,y,h.height},r,bh,h.slope,k*1.37,k+500);
        if(k%3==0){
            // 伴生小碎石块，形成路边自然崩石簇。
            double ax=x+std::cos(k*2.1)*(r*1.15+.4), ay=y+std::sin(k*2.1)*(r*1.15+.4);
            auto ah=sampleHabitat(ax,ay);
            if(ah.road.dist>ah.road.halfWidth+ah.road.shoulderW+1.5 && ah.riverDist>4.5)
                boulder({ax,ay,ah.height},r*.46,bh*.52,ah.slope,k*2.7,k+900);
        }
    }
    for(int i=0;i<62;i++){
        double y=-4220.+141.13*i;
        // 在 L1 符文灯柱古道段与 L2 拱桥区让位，避免粗糙旧里程桩与精雕符文灯柱重叠。
        if(y>-3435. && y<-2790.)continue;
        for(int sign:{-1,1}){
            double px=axis(y)+sign*8.25;
            double spH=2.5, spS=2.0;
            if(nearestSpurDist(px,y,&spH,&spS)<spH+spS+4.2)continue;
            V p=hill(px,y);
            w.cylinder(p-up*.85,.56,.42,2.15,8,.52);
            course(w,p+up*1.30,.52,.22,.43,8);
            if(i%5==1)w.cylinder(p+up*1.52,.32,.04,1.28,8,.62);
        }
    }
    w.begin("F01.Piers",1);
    for(int i=0;i<15;i++){
        double y=-3670+i*530.8, x=axis(y)+(i%2==0?1.:-1.)*(468.+216.*std::cos(i*4.67));
        if(lakeShape(x,y)<1.16)continue;
        V c{x,y,0};
        w.cylinder(c,35,22,59,12,.45);
        w.cylinder(c+up*59,22,27,23,12,.38);
        for(int j=0;j<12;j++){
            V u=spoke(j*pi/6),v=spoke((j+1)*pi/6);
            w.beam(c+u*20+up*58,c+u*86+up*98,6.6,5.84,.41);
            w.beam(c+u*86+up*98,c+v*86+up*98,7.5,4.1,.34);
        }
        for(double h:{35.,58.,77.})course(w,c+up*h,h<38.?32.:28.,1.34,.63,12);
        w.cylinder(c+up*80.,27.,84.,19.93,36,.43);
    }
    // Surviving gate pairs lead into the uplands. They leave the main
    // path traversable from either side and remain fixed when revisited.
    w.begin("F01.Wayside",1);
    for(double y:{-3510.,-1910.,-243.,1609.,2646.,3662.,4494.}){
        V p=hill(axis(y),y);
        for(int sign:{-1,1}){
            V a=p+east*(sign*8.1);
            column(w,a-up*1.76,1.21,11.76,.49);
            w.box(a+up*10.39,{3.58,3.61,.83},.57);
            if(y>0) pinnacle(w,a+up*10.80,1.17,4.38);
        }
        band(w,p+up*10.54,east,6.94,9.21,2.19,0,pi,25,.49,.005);
        band(w,p+up*10.54-north*1.18,east,7.24,7.55,.31,0,pi,29,.65);
    }
}
void lakeshore(World& w){
    // Measured from the actual four road triangles along y=-2510.
    // The boards start below the grassy crest. The top surface stays
    // above the water line and each pile extends into the bed.
    constexpr double y=-2510.,deck=3.926;
    w.begin("F01.Jetty",1);
    for(int i=0;i<364;i++){
        double x=242.+(i+.5)*.344;
        double v=.376+.146*noise1(i*13);
        w.box({x,y,deck-.067},{.344,4.21,.134},v);
        for(int s:{-1,1})if(i%3==0)
            w.box({x,y+s*1.63,deck+.0004},{.044,.044,.0009},.69);
    }
    for(int s:{-1,1}){
        double side=y+s*1.91;
        for(int j=0;j<=22;j++){
            double x=245.76+5.473*j;
            w.cylinder({x,side,.06},.206,.176,4.95,10,.257);
            for(double a:{4.19,4.75,4.91})course(w,{x,side,a},.203,.047,.64,12);
            if(j>=22)continue;
            w.box({x+5.473*.5,side,3.63},{5.48,.28,.41},.287);
            for(double h:{.52,.99}){
                auto p=[&](int k){return V{x+k*5.473/8,side,deck+h-.163*std::sin(k*pi/8.)};};
                for(int i=0;i<8;i++)w.beam(p(i),p(i+1),.048,.051,.522);
            }
        }
    }
    for(double h:{.38,1.01})w.box({366.17,y,deck+h},{.14,4.08,.121},.324);
    w.begin("F01.Lakeside",1);
    // 将旧版木栈桥两侧低面平顶圆柱土包全面重塑为多面棱角风化涉水礁石，呈现自然水岸地质层次。
    for(int sign:{-1,1})for(int i=0;i<36;i++){
        double x=255.+2.01*i;
        V p{x,y+sign*(5.4+5.24*noise1(i*11+sign)),.07};
        double width=.77+noise1(i*101)*1.69;
        double r=width*(.64+.24*noise1(i*58));
        double h=2.12+.91*noise1(i*9)+.52*r;
        constexpr int sides=9;
        double yaw=i*2.37+sign*1.1;
        V ux=spoke(yaw), uy=spoke(yaw+pi*.5);
        auto rPt=[&](int s,double z,double sr){
            s=(s%sides+sides)%sides;
            double a=(s+0.22*std::sin(s*3.9+i))*turn/sides;
            double m=0.76+0.38*noise1(i*71+s*17+sign*9);
            return p+ux*(std::cos(a)*width*sr*m)+uy*(std::sin(a)*r*sr*m)+up*z;
        };
        V ridge=p+ux*(width*.18*std::cos(i))+uy*(r*.12*std::sin(i))+up*(h+.28*width);
        for(int s=0;s<sides;++s){
            double tone=std::clamp(.36+.14*noise1(i*131+s*11),.32,.54);
            w.quad(rPt(s,-.35,1.14), rPt(s+1,-.35,1.14), rPt(s+1,h*.62,.92), rPt(s,h*.62,.92), tone);
            w.tri(rPt(s,h*.62,.92), rPt(s+1,h*.62,.92), ridge, std::clamp(tone+.06,.38,.60));
        }
    }
    w.begin("F01.Reeds",1);
    for(int side:{-1,1})for(int i=0;i<251;i++){
        V p{246.+74*noise1(i*581+79),y+side*(2.64+19.1*noise1(i*131+4)),1.70};
        if(p.x>302. && noise1(i*131)<.43)continue;
        double h=1.13+1.32*noise1(i*32+side);
        for(int j=0;j<12;j++){
            V d=spoke(i*1.72+j*2.4),u=cross(up,d);
            V a=p+d*(.44*noise1(j*24+i));
            V b=a+up*(h*.81)+d*.307;
            w.quad(a-u*.061,a+u*.061,b+u*.032,b-u*.032,.474);
            w.tri(b-u*.032,b+u*.032,b+up*(h*.29)+d*(.18+.53*noise1(j*78+i)),.57);
            if(j==0)w.cylinder(b+up*.13,.049,.035,.365,6,.722);
        }
    }
}

void valley(World& w){
    w.begin("F01.Tolbana",1);
    for(int i=0;i<68;i++){
        double y=4316+28*(i/9)+2.4*std::cos(8.1*i);
        double x=axis(y)-129+29.6*(i%9);
        if(std::abs(x-axis(y))<26)continue;
        V p=hill(x,y);
        house(w,p-up*3,11.1,12.5,10.+5*noise1(i*81),.21*std::cos(i),i,false);
    }
    for(int i=0;i<5;i++){
        V p=hill(-188+64.5*i,4531+12.*std::sin(7.56*i));
        double h=26+4.8*std::sin(i*4.05);
        w.cylinder(p-up*4,7.1,3.36,h+4,12,.50);
        w.cylinder(p+up*h,5.6,.01,6.83,12,.28);
        V axle=p+up*(h-3.48)+north*6.8;
        course(w,p+up*(h-.6),4.16,.76,.33,16);
        for(int k=0;k<10;k++){
            double angle=k*2*pi/10;
            V out=spoke(angle);
            w.box(p+out*4.72+up*(.56*h),{1.0,1.33,3.12},.142,angle);
            w.box(p+out*4.96+up*(.56*h-1.66),{.82,1.68,.29},.41,angle);
        }
        w.beam(axle-north*.6,axle+north*.76,1.95,1.95,.24);
        w.beam(axle,p+up*(h-3.48),1.71,1.71,.36);
        for(int k=0;k<4;k++){
            double a=i*3.07+pi*k/2;
            V d=east*std::cos(a)+up*std::sin(a),e=up*std::cos(a)-east*std::sin(a);
            w.beam(axle,axle+d*15,.59,.59,.227);
            w.beam(axle+d*4+e*2.7,axle+d*14+e*3.16,.201,.261,.267);
            for(int j=0;j<=6;j++){
                double r=4+j*10./6;
                V m=axle+d*r;
                w.beam(m,m+e*(2.7+.46*j/6),.15,.21,.242);
            }
            w.quad(axle+d*4,axle+d*14,axle+d*14+e*3.16,axle+d*4+e*2.7,.74);
        }
    }
    w.begin("F01.NorthPass",1);
    for(int i=0;i<46;i++){
        double y=4380.+i*6.58;
        double half=std::max(66.,280.-(y-4380)*.63);
        for(int side:{-1,1}){
            double width=29.+23*noise1(i*15);
            V p=hill(axis(y)+side*(half+width*.62),y);
            double h=12.+42*noise1(i*151+side);
            w.cylinder(p-up*18,width,width*.68,h+12,7,.39+.075*noise1(i),i*.53);
            w.cylinder(p+up*(h-6),width*.68,width*.31,8,7,.43,i*.53);
        }
    }
    for(int sign:{-1,1}){
        for(int j=0;j<13;j++){
            V p{sign*(16.+2.*std::sin(j*.8)),4601.+j*6.2,0};
            double z=field(p.x,p.y);
            w.box(p+up*(z+.39),{2.8,4.97,.81},.39);
            if(j%4==0) column(w,p+up*(z+.8),1.16,6+5.32*noise1(j),.49);
        }
    }
}
// 离线预烘焙多方向高度场 Horizon AO 与谷底/拱腹/林荫反弹 GI：
// 采用 160x160 双线性高度场缓存表加速远距天际线遮蔽采样，近距 10m 精确调用 field(x,y)。
// 将平滑连续的天光遮蔽与反弹亮度无损映射回 Tri.tone 各自所属的 Finish 安全区间内，
// 严守 tone ∈ [0,1] 且绝不跨越材质阈值或误触发 Lumen 自发光 (>=0.895 / >0.907)。
void bakeHorizonAOAndGI(World& w){
    constexpr int N=160;
    constexpr double minXY=-4960., maxXY=4960., spanXY=maxXY-minXY;
    constexpr double invStep=(N-1)/spanXY;
    std::vector<float> hGrid(N*N);
    for(int iy=0;iy<N;++iy){
        double y=minXY+spanXY*iy/(N-1);
        for(int ix=0;ix<N;++ix){
            double x=minXY+spanXY*ix/(N-1);
            hGrid[iy*N+ix]=float(field(x,y));
        }
    }
    auto sampleFast=[&](double x,double y){
        double fx=std::clamp((x-minXY)*invStep,0.,double(N-1.001));
        double fy=std::clamp((y-minXY)*invStep,0.,double(N-1.001));
        int ix=int(fx), iy=int(fy);
        double tx=fx-ix, ty=fy-iy;
        double h00=hGrid[iy*N+ix], h10=hGrid[iy*N+ix+1];
        double h01=hGrid[(iy+1)*N+ix], h11=hGrid[(iy+1)*N+ix+1];
        double h0=h00+(h10-h00)*tx;
        double h1=h01+(h11-h01)*tx;
        return h0+(h1-h0)*ty;
    };
    // 8 方向天际线遮蔽角（Horizon AO），并融合法线半球朝向与局部地形反弹 GI。
    auto horizonAO=[&](V p,V n,bool highDetail){
        const int dirs=highDetail?8:6;
        const double distsNear[4]={9.,24.,62.,145.};
        const double distsFar[3]={20.,58.,145.};
        const double* dists=highDetail?distsNear:distsFar;
        const int steps=highDetail?4:3;
        double occ=0., wSum=0.;
        for(int k=0;k<dirs;++k){
            double ang=k*turn/dirs+0.19;
            double dx=std::cos(ang), dy=std::sin(ang);
            // 仅对法线朝向可接收天光的方位赋予更高权重，强化悬崖背阴与山脊阳面的明暗 скульпт 对比
            double dirW=std::max(0.28, 0.65+0.35*(n.x*dx+n.y*dy));
            double maxSin=0.;
            for(int s=0;s<steps;++s){
                double d=dists[s];
                double hs=(s==0 && highDetail)?field(p.x+dx*d,p.y+dy*d):sampleFast(p.x+dx*d,p.y+dy*d);
                double dz=hs-p.z;
                if(dz>0.05){
                    double sinA=dz/std::hypot(dz,d);
                    // 距离越远遮蔽衰减越柔和，保留山谷远景通透空气感
                    sinA*=(s==0?1.0:(s==1?0.90:(s==2?0.78:0.65)));
                    if(sinA>maxSin) maxSin=sinA;
                }
            }
            occ+=std::pow(std::clamp(maxSin,0.,1.),0.90)*dirW;
            wSum+=dirW;
        }
        double skyVis=1.0-std::clamp(occ/std::max(1e-6,wSum),0.,1.)*0.92;
        // 朝上半球与柔和谷底反弹 GI：拉大背阴悬崖/拱腹与开阔山脊之间的天光可见度梯度
        double hemi=0.36+0.64*std::clamp(n.z*0.80+0.20,0.,1.);
        double bounceGI=0.09*(1.-hemi)*(1.-std::clamp((p.z-4.)/60.,0.,1.));
        return std::clamp(skyVis*0.68+hemi*0.32+bounceGI,0.12,1.0);
    };
    auto remap=[](double ao,double lo,double hi){
        // 实测开阔山地 Horizon AO 普遍落在 [0.56, 0.99]，收紧映射窗口以充分释放立体雕塑明暗层次
        double u=std::clamp((ao-0.56)/0.42,0.,1.);
        u=u*u*(3.-2.*u);
        return lo+(hi-lo)*u;
    };

    for(auto& part:w.parts){
        const auto& name=part.name;
        const bool isTerrain=(name=="F01.Terrain");
        const bool isWonders=(name=="F01.DreamWonders");
        const bool isCliffs=(name=="F01.CliffOutcrops");
        const bool isBridge=(name=="F01.StoneBridge");
        const bool isMill=(name=="F01.MillIslet");
        const bool isShore=(name=="F01.ShoreCliff");
        const bool isHighRoad=(name=="F01.HighRoad");
        const bool isLakeside=(name=="F01.Lakeside");
        if(!isTerrain && !isWonders && !isCliffs && !isBridge && !isMill && !isShore && !isHighRoad && !isLakeside)
            continue;
        for(auto& t:part.tris){
            V p=(t.a+t.b+t.c)/3.;
            V n=cross(t.b-t.a,t.c-t.a);
            double nLen=length(n);
            if(nLen<1e-9)continue;
            n=n/nLen;
            // 仅在重点镜头河谷、古道与山谷奇观带启用 8 方向精细采样，其余远郊走 6 方向加速
            bool hi=(p.y>-3500. && p.y<-2050.) || (p.y>150. && p.y<950.) || isBridge || isWonders || isMill;
            double ao=horizonAO(p,n,hi);
            double tn=t.tone;

            if(isTerrain){
                if(tn<.22){
                    t.tone=remap(ao,.145,.212);
                }else if(tn<.34){
                    t.tone=remap(ao,.235,.328);
                }else if(tn<.52){
                    // 保留原始生态湿度/日照微差，仅以 AO 平滑调制进 [0.352, 0.506]
                    double eco=(tn-.43)*.32;
                    t.tone=std::clamp(remap(ao,.355,.502)+eco,.350,.508);
                }else if(tn<.68){
                    // 主干道 Pavers：严格留在 [0.525, 0.668] 以兼容 Frontier.h:56 的镶边判断
                    double micro=(tn-.575)*.28;
                    t.tone=std::clamp(remap(ao,.535,.660)+micro,.525,.668);
                }else if(tn<.84){
                    // 白沙河床与浅滩：浅水明亮通透、深槽柔和暗化
                    double rqDepth=0.;
                    auto rq=riverQuery(p.x,p.y);
                    if(rq.dist<rq.halfWidth+2.) rqDepth=std::clamp(rq.waterZ-p.z,0.,3.5)/3.5;
                    else if(lakeShape(p.x,p.y)<1.02) rqDepth=std::clamp(3.0-p.z,0.,2.5)/2.5;
                    double sandVis=std::clamp(ao*(1.-.38*rqDepth),.22,1.0);
                    t.tone=remap(sandVis,.700,.828);
                }else if(tn<.895){
                    t.tone=remap(ao,.846,.886);
                }
            }else if(isWonders){
                // 绝不动 Glass [0.76,0.895) 与 Lumen >=0.895
                if(tn>=.76)continue;
                // 额外强化 L5 拱腹底部与 L6 浮空岛倒锥背光面的天光遮蔽雕塑感
                double archDist=std::hypot(p.x+145.,p.y-520.);
                if(archDist<46. && n.z<-.08) ao*=0.62+0.38*(1.-std::clamp(-n.z,0.,1.));
                if(p.z>36. && n.z<-.12) ao=std::clamp(ao*0.72+0.12,0.20,1.0);
                if(tn<.28){
                    t.tone=remap(ao,.155,.272);
                }else if(tn<.60){
                    double rockVar=(tn-.36)*.22;
                    t.tone=std::clamp(remap(ao,.292,.578)+rockVar,.288,.588);
                }else{
                    t.tone=remap(ao,.612,.742);
                }
            }else if(isCliffs){
                if(tn<.32){
                    t.tone=remap(ao,.185,.310);
                }else if(tn<=.72){
                    double rv=(tn-.44)*.18;
                    t.tone=std::clamp(remap(ao,.335,.675)+rv,.330,.695);
                }else if(tn<.895){
                    t.tone=remap(ao,.735,.865);
                }
            }else if(isBridge){
                // 绝不动 Bronze/Glass/Lumen (>=0.62)
                if(tn>=.62)continue;
                if(tn<.34){
                    // 桥墩入水处与拱腹底面柔和压暗，衬托水面焦散与暖灯倒影
                    double under=n.z<-.15?0.64:1.0;
                    double wetBase=p.z<5.0?0.78:1.0;
                    t.tone=remap(ao*under*wetBase,.175,.326);
                }else if(tn<.48){
                    t.tone=remap(ao,.352,.468);
                }else{
                    // 桥面 Pavers：护栏边角微微 AO 压暗，桥心开阔微亮
                    double edge=std::clamp(std::abs(p.x-bridgeCenterX)/bridgeHalfW,0.,1.);
                    double deckAO=std::clamp(ao*(1.-.18*edge*edge),.25,1.0);
                    t.tone=remap(deckAO,.495,.605);
                }
            }else if(isMill){
                // 严守 Finish.h:33 湖心塔分界：FogGlass<.198, Tile[.198,.33), Limestone[.33,.907], Lumen>.907
                if(tn>.907 || tn<.198)continue;
                if(tn<.33){
                    t.tone=remap(ao,.208,.318);
                }else{
                    // 中腰檐环与墙面保留柔和暖石明暗，绝不推近 .907
                    double baseTone=std::clamp(tn,.35,.72);
                    t.tone=std::clamp(baseTone*(0.76+0.28*ao),.34,.78);
                }
            }else if(isShore){
                if(tn>.69) t.tone=remap(ao,.705,.865);
                else t.tone=remap(ao,.265,.665);
            }else if(isHighRoad){
                if(tn==.28)continue;
                if(tn>.394 && tn<.895) t.tone=remap(ao,.408,.690);
                else if(tn<.24) t.tone=remap(ao,.145,.232);
            }else if(isLakeside){
                if(tn<.895) t.tone=remap(ao,.265,.640);
            }
            t.tone=std::clamp(t.tone,0.,1.);
        }
    }
}
}
void buildContext(World& w){
    town(w);market(w);watercourt(w);terrain(w);lakeshore(w);valley(w);
    edgeGuard(w,w.floors[0]);edgeGuard(w,w.floors[1]);
    bakeHorizonAOAndGI(w);
}
} // namespace ain
