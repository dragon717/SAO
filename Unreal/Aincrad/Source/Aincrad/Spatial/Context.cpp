#include "Architecture.h"
#include "Geography.h"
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
void terrain(World& w){
    w.begin("F01.Terrain",1);
    // Transverse sections share exact rims with the walking strip. Narrow
    // cuts near the road, larger faces outside and no duplicate road floor.
    constexpr double deltas[]={0,3.42,5.87,6.22,9.,14,21,33,46,61,80,107,142,185,235,312,390,489,
        596,710,827,950,1090,1270,1440,1660,1890,2140,2470,2800,3170,3520,3900,4300,4640,4890};
    auto side=[&](double y,int direction){
        std::vector<V> points;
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
    for(int sign:{-1,1}){
        auto a=side(route[0].y,sign);
        auto section=[&](double y){
            auto b=side(y,sign);
            for(int k=0;k<int(a.size())-1;k++){
                double value=k<2?.55:k==2?.39:.396+.018*std::cos(y*.168+k*1.06);
                if(sign>0)w.quad(a[k],a[k+1],b[k+1],b[k],value);
                else w.quad(a[k+1],a[k],b[k],b[k+1],value);
            }
            a=b;
        };
        for(size_t i=1;i<sizeof(route)/sizeof(route[0]);i++){
            double y=route[i-1].y,dy=route[i].y-y;
            int n=int(std::ceil(dy/16.));
            for(int k=1;k<=n;k++)section(y+dy*k/n);
        }
    }
    w.begin("F01.Lake",1);
    V water{1040,-2488,3.};
    for(int i=0;i<112;i++){
        double a=turn*i/112,b=turn*(i+1)/112;
        auto shore=[&](double t){
            double r=1.+.075*std::cos(t*5)+.035*std::cos(t*13);
            return water+V{r*813.*std::cos(t),r*528.*std::sin(t),0};
        };
        V p=shore(a),q=shore(b);
        w.tri(water,p,q,.28);
        w.quad(p-up*3,q-up*3,q,p,.38);
    }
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
    course(w,island+up*26.41,6.62,7.68,.955,16);

    course(w,island,11.9,25.,.55,12);
    course(w,island+up*24.,13.2,2.41,.39,12);
    for(int k=0;k<8;k++)column(w,island+up*26.4+spoke(pi*k/4)*9.6,1.27,9.5);
    pinnacle(w,island+up*35.7,14.,21.04);
    // Reduced crowns for the distant forest. Everything in this part
    // casts the same silhouette when approached from a different side.
    w.begin("F01.FirWood",1);
    for(int i=1;i<3720;i++){
        double y=-4260+8760*noise1(i*71),dir=noise1(i*151)>.579?1:-1;
        double bank=std::sqrt(4821.*4821.-y*y)-std::abs(axis(y));
        double x=axis(y)+dir*(42.+bank*std::pow(noise1(74*i+17),1.9));
        if((x>axis(y)&&x<600&&y>-2870&&y<-2170)||lakeShape(x,y)<1.08||std::hypot(x,y)>4816||std::abs(x-axis(y))<44.)continue;
        if(std::hypot(x+92.,y+4336.)<53.)continue;
        if(x>0 && y<740 && noise1(i)<.6)continue;
        if(std::abs(x)<359 && y>4170)continue;
        if(std::abs(x)<740 && y>4420)continue;
        V p=hill(x,y);
        double h=10+13*noise1(i*311);
        auto& part=w.parts.back();
        const auto first=part.tris.size();
        w.cylinder(p-up*6,1.01,.76,6+h*.52,5,.28,i);
        w.cylinder(p+up*(h*.30),h*.318,.05,h*.88,6,.23+.118*noise1(i*17),i);
        part.plant(first,p,h*1.18,i,1);
    }
    w.begin("F01.HighRoad",1);
    for(int k=0;k<670;k++){
        double y=-4330+8900*noise1(k*45+51),sign=k%2==0?1.:-1.;
        double x=axis(y)+sign*(11+noise1(k*673+56)*27);
        if((sign>0 && y>-2745 && y<-2260) || lakeShape(x,y)<1.09 || (y>3890 && y<4580))continue;
        if(std::hypot(x+92.,y+4336.)<52.)continue;
        V p=hill(x,y);
        if(k%4==0){
            double h=7.38+6.07*noise1(k*127);
            tree(w,p-up*1.4,h,2.91+noise1(k*91),k,k%5!=0);
        }else{
            double r=1.13+noise1(k*47)*3.61;
            w.cylinder(p-up*2.16,r,r*.65,2.46+.57*r,7,.418+noise1(k*11)*.16,k);
        }
    }
    for(int i=0;i<62;i++){
        double y=-4220+141.13*i;
        for(int sign:{-1,1}){
            V p=hill(axis(y)+sign*7.98,y);
            w.cylinder(p-up*.75,.54,.36,2.05,7,.54);
            course(w,p+up*1.30,.51,.21,.37,8);
            if(i%7==1)w.cylinder(p+up*1.51,.31,.015,1.45,7,.65);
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
    for(int sign:{-1,1})for(int i=0;i<36;i++){
        double x=255.+2.01*i;
        V p{x,y+sign*(5.4+5.24*noise1(i*11+sign)),.07};
        double width=.77+noise1(i*101)*1.69;
        double r=width*(.61+.27*noise1(i*58));
        double h=2.12+.91*noise1(i*9)+.52*r;
        w.cylinder(p,width,r,h,9,.372+.17*noise1(i*131),i*5.);
        w.cylinder(p+up*h,r,r*.24,.12+.33*width,9,.417,i*5.);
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
}
void buildContext(World& w){
    town(w);market(w);watercourt(w);terrain(w);lakeshore(w);valley(w);
    edgeGuard(w,w.floors[0]);edgeGuard(w,w.floors[1]);
}
} // namespace ain
