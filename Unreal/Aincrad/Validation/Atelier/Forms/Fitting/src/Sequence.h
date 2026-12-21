#pragma once
#include "BodyRig.h"
#include "Motions60.h"
#include "Kit.h"
#include "Locks.h"
namespace rehearsal {
struct Take{
    const char* title;
    int frames;
    double angle;
    double cameraSpan;
    const char* action;
};
inline const array<Take,61> score{{
    {"待机呼吸",204,18,1.92,"重心换侧"}, {"交谈",222,28,1.93,"开掌示意"}, {"警戒预备",159,29,2.32,"进步架剑"},
    {"步行",198,61,1.94,"脚跟到前掌"}, {"搬运",216,40,2.02,"托箱前行"}, {"慢跑",180,62,2.04,"轻落脚"},
    {"冲刺",170,69,2.15,"摆臂加速"}, {"挥剑",126,24,2.48,"反手平切"}, {"格挡",144,20,2.43,"双手迎击"},
    {"前滚",194,59,2.03,"团身卸力"}, {"受击回稳",157,37,2.08,"退步吸收"}, {"俯身拾取",198,55,1.99,"捡起晶石"},
    {"挥剑",145,24,2.56,"斜斩收锋"}, {"流金回旋",326,39,2.89,"双手旋转连斩"}, {"穿星",169,57,2.71,"弓步直刺"},
    {"天幕坠光",248,42,3.14,"腾空下劈"}, {"赤月震地",302,60,3.02,"双手蓄势砸地"}, {"绯弧",149,23,2.69,"横跨斜切"},
    {"月潮",183,32,2.80,"去回两式"}, {"霜华",225,51,2.73,"四次连刺"}, {"雷闪",143,32,2.73,"一步拔斩"},
    {"流火",154,31,2.48,"推掌放火"}, {"霜凝",160,31,2.57,"向地冻结"}, {"风压",161,34,2.64,"横向压风"},
    {"繁花",189,22,2.51,"掌心上托"}, {"炎爆",182,42,2.86,"举杖引爆"}, {"奇点",192,22,2.54,"收拢引力"},
    {"龙卷",188,32,2.76,"绕杖起风"}, {"时溯",186,25,2.54,"逆转轨迹"}, {"雷闪",126,26,2.63,"法杖切出"},
    {"凝水",166,39,2.53,"双臂汇流"}, {"双臂上举",188,18,2.50,"肩胛连动"}, {"抱臂",189,24,1.92,"前臂交叠"},
    {"深蹲起身",225,52,1.97,"脚掌着地"}, {"单膝跪地",232,52,2.04,"后膝触地"}, {"低头回正",163,54,1.90,"颈部跟随"},
    {"伸手空抓",166,39,1.98,"伸指合握"}, {"抓握牵引",186,-42,2.27,"拉近目标"}, {"肩侧拔剑",202,46,2.81,"右手取剑"},
    {"背后收剑",204,45,2.81,"右肩归鞘"}, {"低姿突刺",160,62,2.79,"下沉进步"}, {"反向回收",154,55,2.70,"退步回剑"},
    {"举盾防御",183,-29,2.18,"左臂抵挡"}, {"徒手出拳",132,38,2.18,"转胯出拳"}, {"拿取苹果",170,32,2.04,"托起苹果"},
    {"双手交接",178,16,1.96,"右手交左手"}, {"咬苹果",192,39,1.97,"举至嘴边"}, {"背包取物",210,35,2.05,"开袋取出晶石"},
    {"丢弃武器",172,45,2.30,"松指落地"}, {"隔空召回",187,48,2.35,"回旋入掌"}, {"转身",186,30,2.03,"换脚转向"},
    {"急停",181,63,2.32,"减速回稳"}, {"左翻滚",208,-24,2.19,"左肩先行"}, {"右翻滚",177,24,2.19,"右肩先行"},
    {"后翻滚",217,63,2.10,"后背卸力"}, {"左手拔剑",202,-46,2.81,"左手取剑"}, {"左手格挡",150,-24,2.50,"左侧拦截"},
    {"左手突刺",169,-57,2.71,"左脚进步"}, {"左手收剑",204,-45,2.81,"左肩归鞘"}, {"转头观察",222,2,1.90,"左右环视"},
    {"暴雨施法",236,32,2.96,"聚云降雨"}
}};
inline int section(int id){return id<=12?0:id<=21?1:id<=31?2:id<=38?3:id<=50?4:5;}
inline const char* groupTitle(int id){
    constexpr const char* names[]={"基础动作","九式剑技","十种法术","体态与手势","道具交互","移动与换手"};
    return names[section(id)];
}
inline bool rollTake(int id){return id==10||id==53||id==54||id==55;}
enum class Thing:uint8_t{None, Sword, LongBlade, Staff, Shield, Apple, Crystal, Box, Pouch, Target, Plinth, Bracket};
struct Prop {
    Thing kind=Thing::None;
    int held=-1;
    ToolFrame t=world({});
    double size=1,param=0;
    double length=0;
};
struct Scene{
    Frame rig{};
    Prop props[4]{};
    double phase=0,time=0;
    int id=0;
    V track{};
    double yaw=0;
    double wave=0,hit=0;
    double fall=0;
    void use(Thing kind,int slot,int hand,double size=1.,double value=0.){
        const auto& h=rig.arms[hand].hand;props[slot]={kind,hand,tool(h),size,value,0};
    }
};
inline void equip(ArmAim& a,Item item,double amount=1.,double match=-1.){
    a.fingers.item=item;a.fingers.amount=amount;a.fingers.match=match<0.?amount:match;
    switch(item){
        case Item::Blade:a.fingers.slant=.212;a.fingers.radius=.0113;break;
        case Item::GreatSword:a.fingers.slant=.151;a.fingers.radius=.0123;break;
        case Item::Staff:a.fingers.slant=.14;a.fingers.radius=.0118;break;
        case Item::Shield:a.fingers.slant=.045;a.fingers.radius=.011;break;
        case Item::Apple:a.fingers.slant=0.;a.fingers.radius=.037;break;
        case Item::Gem:a.fingers.slant=0.;a.fingers.radius=.025;break;
        case Item::Fist:a.fingers.match=0.;break;
        default:break;
    }
}
inline void place(ArmAim& a,const Xform& chest,V wrist,V pole,double amount){
    a.world=amount;a.worldWrist=wrist;a.worldPole=chest.r(pole);
}
inline void stance(Intent& c,double weight,int lead=1,double spacing=.162){
    double k=sign(lead);
    for(int j:{0,1}){
        int e=sign(j);
        c.feet[j].center={e*.143,e*k*spacing,0};
        c.feet[j].yaw=j==lead?.053*k:-.42*k;
    }
    c.travel={k*.018,.006,-.070*weight};
    c.pelvis=Q::orient(-.21*k,-.048*weight);
    c.chest=Q::orient(-.32*k,-.119*weight);
    c.head=Q::orient(.063*k,-.041*weight);
    c.arms[1-lead].goal={-.24*k,.56,-.53};
    c.arms[lead].goal={-.08*k,.75,-.34};
    c.arms[lead].pole={.56*k,-.63,-1.};
}
inline void face(Intent& c,double t,int id){
    c.face.close=.94*hump(.673,.733,.75,.854,t);
    if(id>=8&&id<=31)c.face.focus=.45;
}
inline void idle(Intent& c,double u,int id){
    double a=std::sin(twopi*u),b=std::sin(twopi*u-.92),breath=.5-.5*std::cos(twopi*u);
    c.travel={.022*b,.006*a,-.016+(id==1?.012:.005)*breath};
    c.pelvis=Q::orient(.049*b,-.009,.034*b);
    c.chest=Q::orient(-.048*b,.003+(id==1?.084:.03)*breath,-.036*b);
    c.head=Q::orient((id==1?.069:.13)*std::sin(twopi*u-.41),-.037+.032*a,-.029*b);
    for(int j:{0,1}){
        double k=sign(j);auto& h=c.arms[j];h.goal={k*(.205+.015*b),.123+.04*k*a,-.954+.01*breath};
        h.pole={k*.49,-1.,-.28};h.twist=.19+.05*b;h.ulnar=.106;h.flex=.066;
        h.raise=(id==1?.014:.005)*breath;h.protract=id==1?-.011*breath:0.;h.fingers.amount=.19+.025*a;
    }
    if(id==2){
        auto& a0=c.arms[1];auto& a1=c.arms[0];
        double lift=hump(.036,.29,.68,.965,u),reply=hump(.31,.6,.76,.98,u);
        c.travel.x+=.023*reply;
        c.head=Q::orient(-.25+.087*a,-.05-.127*std::sin(4*pi*u)*lift,-.058*reply);
        c.chest=Q::orient(-.174*lift,-.055*reply);
        a0.goal=curve(u,{{0,a0.goal},{.22,{.18,.675,-.396}},{.42,{.013,.844,-.206}},{.59,{-.139,.545,.062}},{.78,{.155,.66,-.404}},{1,a0.goal}});
        a1.goal=mix(a1.goal,{-.29,.514,-.35},reply);
        a0.twist=.19+.93*lift;a1.twist=.17+.96*reply;
        a0.fingers.amount=.17-.12*lift;a1.fingers.amount=.18-.14*reply;
        a0.fingers.spread=.84*lift;a1.fingers.spread=.78*reply;
        c.face.talk=.42*lift*(.32+.68*square(std::sin(7*pi*u)))*(.65+.35*std::sin(17*pi*u));
        c.face.smile=.17*hump(.32,.62,.78,.96,u);
    }
}
inline void gait(Intent& c,double u,int id){
    bool sprint=id==7,jog=id==6,carry=id==5;
    double cycles=sprint?4.:jog?4.:3.,L=sprint?2.04:jog?1.435:carry?.842:1.01;
    double duty=sprint?.31:jog?.392:carry?.663:.61;
    double phase=cycles*(sprint?(.868*u+.132*u*u):u),hips=.029*std::cos(twopi*(phase-.27)),lean=sprint?.537-.118*ramp(.025,.446,u):jog?.242:carry?.204:.08;
    double swing=std::cos(twopi*(phase-.005))*.94;
    double depth=sprint?.063:jog?.064:carry?.07:.025;
    double cycleTick=2.*(phase-.5*duty);
    c.travel={hips*(sprint?.297:carry?.65:1.),phase*L,-depth+(sprint?-.043:jog?-.035:carry?.025:.016)*std::cos(twopi*cycleTick)};
    c.pelvis=Q::orient(-.135*swing,-lean*.26,.035*std::sin(twopi*phase));
    c.chest=Q::orient((sprint?.246:jog?.19:carry?.043:.117)*swing,-lean-.017*std::cos(twopi*cycleTick),-.022*swing);
    c.head=Q::orient(.024*swing,-.026-lean*.115);
    for(int j:{0,1}){
        double k=sign(j);
        const double b=phase+j*.5,f=b-std::floor(b),a=clamp((f-duty)/(1.-duty));
        FootAim& foot=c.feet[j];
        double flight=std::sin(pi*a);
        double arc=(sprint?.375:jog?.209:carry?.044:.054)*std::pow(std::max(0.,flight),1.27);
        if(sprint)arc+=.125*bell(a,.684,.172)*flight;
        double advance=smooth(a);
        if(jog||sprint)advance=std::pow(a,1.4)*(1.0+.5*(1-a))*smooth(.05+.95*a);
        if(sprint)advance+=.071*flight*bell(a,.64,.26);
        foot.center={k*(carry?.113:.083)+k*.032*flight,(std::floor(b)-.5*j+.49*duty+advance)*L,arc};
        foot.yaw=k*(sprint?.041:.096);
        foot.pitch=f<duty?mix(.17,0.,ramp(0.,.164,f))-(jog?.65:sprint?.81:.49)*ramp(duty-.191,duty,f):
            curve1(a,{{0.,sprint?-.81:jog?-.65:-.49},{.24,sprint?-1.12:jog?-.94:-.61},{.73,.035},{.89,.298},{1.,.17}});
        foot.held=f<=duty;foot.open=.043;
        auto& arm=c.arms[j];
        double front=k*std::cos(twopi*(phase-.023));
        const double a0=lean+(sprint?1.021:jog?.67:.384)*front-(sprint?.223:jog?.116:.122);
        const double a1=a0+(sprint?1.477:jog?1.335:.424)+(sprint?.183:jog?.122:.126)*k*std::sin(twopi*phase);
        const double side=k*(.155-(jog||sprint?.213:.079)*front);
        arm.goal={side,.509*std::sin(a0)+.482*std::sin(a1),-.509*std::cos(a0)-.482*std::cos(a1)};
        arm.pole={k*.29,-std::cos(a0),-std::sin(a0)};
        arm.twist=.118+.13*front;arm.ulnar=.087;arm.fingers.amount=sprint?.908:jog?.682:.272;
        if(carry){
            double settle=std::cos(twopi*cycleTick-.818);
            arm.raise=-.009-.008*settle;arm.protract=.008*settle;
            arm.goal={k*.105,.664+.035*settle,-.476+.049*settle};
            c.head=Q::orient(.048*swing,-.181-.085*std::sin(twopi*u));
            c.chest=Q::orient(.058*swing,-.199-.049*std::cos(twopi*cycleTick-.167),-.031*swing);
            arm.pole={k*.64,-.953,-.57};arm.twist=.052;arm.ulnar=.046;arm.fingers={.89,1.,0.,0.,Item::Crate,0.,.0104};
        }
    }
}
inline void exercise(Intent& c,double u,int id){
    idle(c,u,id);
    double s=hump(.074,.455,.623,.966,u);
    if(id==32){
        for(int j:{0,1}){
            double k=sign(j);
            auto& a=c.arms[j];double ang=mix(.16,3.00,s);
            a.goal={k*.968*std::sin(ang),.09+.15*std::sin(s*pi),-.955*std::cos(ang)};
            a.pole={k*(.4+.22*std::sin(ang)),-.764,-.58*std::sin(ang)};
            a.twist=.18+.52*s;a.ulnar=.079;a.flex=.03;
            a.fingers.amount=.19-.153*s;a.fingers.spread=.74*s;
        }
        c.chest=Q::orient(0,.071*s);c.head=Q::orient(.027,-.012+.18*s);
    }else if(id==33){
        for(int j:{0,1}){
            double k=sign(j);
            auto& a=c.arms[j];double t=j?hump(.09,.48,.75,.94,u):hump(.025,.36,.8,.985,u);
            double y=j?.306:.294;
            a.goal=curve(t,{{0,a.goal},{.36,{k*.272,.621,-.502}},{.67,{-k*.164,.642,-.231}},{1.,{-k*(j?.497:.434),y,j?-.159:-.358}}});
            a.pole=mix(V{k*.55,-.82,-.53},V{k*.337,.55,-1.1},ramp(.08,.79,t));a.protract=.023*t;
            a.twist=.20-.376*t;a.flex=.242*t;a.fingers.amount=.23+.108*t;
            a.shaft=Z;a.aim=.62*t;
        }
        c.chest=Q::orient(.08*s,-.017*s);c.head=Q::orient(-.06,.057*s);
    }else if(id==34){
        c.travel={0,-.227*s,-.011-.478*s};
        c.chest=Q::orient(0,-.014-.779*s);c.head=Q::orient(0,-.039-.128*s);c.pelvis=Q::orient(0,-.366*s);
        double reach=hump(.039,.37,.709,.98,u);
        for(int j:{0,1}){
            auto& a=c.arms[j];double k=sign(j);
            c.feet[j].center={k*.151,0.,0.};c.feet[j].yaw=k*.254;c.feet[j].open=.047;
            double liftAngle=mix(.125,2.346,reach);
            a.goal={k*.132,.948*std::sin(liftAngle),-.948*std::cos(liftAngle)};
            a.twist=.18-1.2*reach;a.fingers.amount=.18-.073*reach;
            a.pole={k*.51,-std::cos(liftAngle),-std::sin(liftAngle)};
        }
    }else if(id==35){
        const double step=hump(.035,.29,.748,.978,u),low=hump(.164,.505,.637,.90,u);
        c.travel={.011*step,.053*low,-.011-.412*low-.051*step};
        c.chest=Q::orient(-.082*low,-.175*low);c.pelvis=Q::orient(.039*low,-.021);
        c.head=Q::orient(.09*low,-.289*low);
        c.feet[0].center={-.099,-.487*step,.081*std::sin(pi*step)};
        c.feet[0].pitch=-1.185*step;c.feet[0].held=step<.00001;
        c.kneel=low;c.feet[1].center={.117,.225,0};c.feet[1].open=-.022;
        for(int j:{0,1}){
            double k=sign(j);auto& a=c.arms[j];
            a.goal=mix(V{k*.161,.192,-.929},j?V{.12,.596,-.534}:V{-.338,.541,-.494},low);
            a.pole={k*.77,-.71,-.57};a.twist=-.27;
        }
    }else if(id==36){
        c.head=Q::orient(-.056*s,-.034-.755*s,-.027*s);
        c.chest=Q::orient(0,-.116*s);c.pelvis=Q::orient(0,-.018*s);
    }else if(id==60){
        double yaw=curve1(u,{{0,0},{.276,-1.056},{.379,-.991},{.677,1.125},{.762,1.029},{1.,0}});
        c.head=Q::orient(yaw,-.021-.05*std::sin(4*pi*u),-.043*yaw);
        c.chest=Q::orient(yaw*.234,-.011);c.pelvis=Q::orient(yaw*.047);
    }
}
}
