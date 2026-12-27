#pragma once
#include "Goldsmith.h"
namespace ain::play::smith {
struct Blade:Bench {
    using Bench::Bench;
    bool ice()const{return hand.form==BladeForm::Glacial;}
    bool rose()const{return hand.form==BladeForm::Rose;}
    // Every ridge tapers until it meets the single tip used for blade sweeps.
    struct Section {double height,wide,deep;};
    template<size_t N>void profile(const Section (&stations)[N],bool covered){
        constexpr double side[]={1.,.77,.28,.17,.07,0.,-.07,-.17,-.28,-.77,-1.};
        constexpr double lift[]={0.,.78,.89,.68,.84,1.,.84,.68,.89,.78,0.};
        for(int sign:{1,-1}){
            auto edge=[&](int k,int j){
                auto v=stations[k];
                double z=lift[j];
                if(covered)z=j==0||j==10?.37:j==1||j==9?.85:1.;
                if(rose() && !covered)z=1.-std::abs(side[j]);
                return V{side[j]*v.wide,z*v.deep*sign,v.height};
            };
            for(int k=0;k<int(N)-1;++k)for(int j=0;j<10;++j){
                int stripe=std::min(j,9-j);
                double metal[]={silver,steel,dark,blue,cold};
                if(ice()){
                    metal[0]=silver;metal[1]=shade(Inlay,.74);metal[2]=shade(Pond,.89);metal[3]=glass;metal[4]=turquoise;
                }
                if(rose()){
                    metal[0]=silver;metal[1]=j<5?cold:silver;metal[2]=cold;metal[3]=ivory;metal[4]=silver;
                }
                if(covered){
                    double base=rose()?ivory:ice()?blue:dark;
                    metal[0]=ice()?cold:rose()?gold:steel;metal[1]=base;metal[2]=base;metal[3]=base;
                    metal[4]=ice()?turquoise:rose()?blood:cold;
                }
                V v0=edge(k,j),v1=edge(k,j+1),v2=edge(k+1,j+1),v3=edge(k+1,j);
                if(sign<0){std::swap(v0,v1);std::swap(v2,v3);}
                if(stations[k+1].wide==0.)facet(v0,v1,v3,metal[stripe]);
                else plate(v0,v1,v2,v3,metal[stripe]);
            }
            if(covered)for(int k=0;k<int(N)-1;++k)for(int j:{0,10}){
                V p=edge(k,j),q=edge(k+1,j);
                if(sign==1)plate(p,q,{q.x,-q.y,q.z},{p.x,-p.y,p.z},old);
            }
        }
    }
    void sheath(){
        double w=rose()?.017:ice()?.0365:.039;
        const Section sections[]={{.108,w,.012},{.208,w*.993,.012},{.464,w*.86,.011},
                                  {.856,w*.635,.009},{.974,w*.403,.008},{1.026,.001,.001}};
        profile(sections,true);
        double mount=ice()?silver:gold;
        for(int j:{0,1,2,3}){
            const double offsets[]={.128,.212,.456,.958},ratio[]={1.12,1.08,1.,.528};
            const double a=offsets[j],r=w*ratio[j];
            mill(Z*a,X,Y*(.014/r),12,{{-.013,r*.84,old},{-.011,r,mount},{-.007,r,dark},
               {.006,r,dark},{.008,r,mount},{.011,r,mount},{.014,r*.87,0}});
        }
        for(int s:{-1,1}){
            for(int d:{1,-1}){
                V q{0,.0127*s,.155};
                facet(q,{w*.38*d,.0126*s,.16},{0,.0126*s,.198},mount);
                facet({0,.0111*s,.501},{w*.36*d,.011*s,.473},{0,.011*s,.562},mount);
            }
            gem({0,.0129*s,.161},X*.007,Z*.012,Y*(s*.004),rose()?fire:ice()?turquoise:blue,silver);
        }
        mill(Z*.967,X,Y*.56,10,{{0,.013,mount},{.013,.014,mount},{.049,.004,old},{.061,0.,0}});
    }
    void night(){
        binding(-.009,.096,.015,10,shade(Carbon,.28),shade(DarkWrap,.43),shade(Slate,.56));
        for(double z:{-.111,.083})collar(z,.02,.009,cold);
        mill({},X,Y*.81,8,{{-.172,0.,cold},{-.162,.018,cold},{-.146,.024,steel},
             {-.138,.023,cold},{-.120,.018,dark},{-.113,.016,0.}});
        for(double d:{-1.,1.}){
            // A notched crescent and open return leave a sliver of sky in
            // the guard. Dark steel and a continuous polished cutting bevel.
            arc({0,0,.111},{.056*d,0,.108},{.081*d,0,.121},{.119*d,0,.169},.021,.0022,dark,cold);
            arc({.018*d,0,.115},{.066*d,0,.082},{.09*d,0,.119},{.105*d,0,.151},.008,.002,steel,silver);
            arc({.021*d,0,.127},{.052*d,0,.137},{.072*d,0,.17},{.064*d,0,.192},.011,.0006,steel,cold);
            for(double s:{1.,-1.}){
                auto face=[&](double x,double depth,double z){return V{x*d,s*depth,z};};
                auto p=face(0,.018,.082),q=face(.046,.011,.116),r=face(0,.010,.235);
                V peak=face(.019,.021,.132);
                facet(p,q,peak,cold);facet(q,r,peak,dark);facet(r,p,peak,steel);
                facet(face(.011,.019,.106),face(.031,.016,.135),face(.010,.014,.177),silver);
                arc(face(.024,.014,.119),face(.053,.012,.114),face(.087,.009,.134),face(.112,.003,.161),
                    .0027,.00055,cold,silver,8);
            }
        }
        for(double s:{1.,-1.}){
            gem({0,.021*s,.129},X*.019,Z*.032,Y*(s*.007),cold,silver);
            gem({0,.027*s,.129},X*.014,Z*.025,Y*(s*.0077),blue,turquoise);
            gem({0,.034*s,.129},X*.004,Z*.013,Y*(s*.0021),shade(Quartz,.71),glass);
            for(double k:{-1.,1.}){
                wire({.026*k,s*.016,.122},{.012*k,s*.015,.185},.00125,old);
                gem({.032*k,s*.015,.127},X*.0029,Z*.0041,Y*s*.0023,old,lit,6);
            }
            gem({0,.02*s,-.144},X*.009,Z*.014,Y*(s*.003),steel,silver);
            // Fine north mark, inlaid flush with the central fuller.
            wire({0.,s*.008,.223},{0.,s*.0077,.301},.0011,silver);
            for(double d:{-1.,1.})
                facet({0.,s*.0082,.239},{d*.014,s*.0075,.252},{0.,s*.0081,.248},silver);
        }
        if(hand.onBack())return sheath();
        constexpr Section blade[]={{.104,.022,.008},{.165,.034,.0079},{.199,.034,.0078},
            {.221,.028,.0077},{.241,.032,.0076},{.53,.026,.0061},{.839,.021,.0046},
            {.934,.0182,.0035},{.992,.006,.0022},{1.0126,0.,0.}};
        profile(blade,false);
    }
    void glacial(){
        binding(-.009,.095,.0145,11,shade(Deep,.4),shade(Pond,.514),shade(Inlay,.42));
        for(double z:{-.105,.08})collar(z,.019,.008,silver);
        for(double k:{-1.,1.}){
            arc({.008*k,0,-.104},{.033*k,0,-.124},{.028*k,0,-.15},{0,0,-.173},
                .009,.002,cold,silver,9);
            // Twin crystal prongs grow from a silver saddle. Concave inner
            // edges turn back toward the shoulder of the narrow leaf blade.
            V a{.012*k,0,.105},b{.122*k,0,.061},c{.083*k,0,.141},d{.064*k,0,.19};
            arc(a,{.047*k,0,.11},{.072*k,0,.069},b,.014,.001,cold,glass);
            arc(a,{.043*k,0,.143},{.031*k,0,.173},d,.012,.001,blue,silver);
            for(double s:{1.,-1.}){
                V mid{.062*k,.018*s,.115};
                facet(a,b,mid,turquoise);facet(b,c,mid,blue);facet(c,d,mid,glass);facet(a,mid,d,cold);
                arc(c,{.065*k,.018*s,.099},{.046*k,.021*s,.109},a,.003,.005,cold,silver,9);
                facet({.084*k,.012*s,.101},{.112*k,.002*s,.075},{.069*k,.015*s,.109},glass);
                facet({0,.010*s,.201},{.011*k,.009*s,.229},{0,.0087*s,.271},blue);
                facet({.011*k,.009*s,.229},{.019*k,.006*s,.232},{0,.0087*s,.271},cold);
                facet({0,.010*s,.201},{.011*k,.009*s,.229},{0,.0103*s,.236},glass);
            }
        }
        gem({0.,0.,-.136},X*.016,Z*.027,Y*.015,turquoise,silver);
        for(double s:{1.,-1.}){
            gem({0,s*.012,.119},X*.028,Z*.042,Y*(s*.013),blue,silver);
            gem({0,s*.027,.118},X*.015,Z*.027,Y*(s*.006),glass,turquoise);
        }
        if(hand.onBack())return sheath();
        constexpr Section blade[]={{.104,.017,.010},{.171,.018,.009},{.212,.037,.009},
            {.235,.032,.0083},{.285,.021,.0078},{.475,.017,.0074},{.728,.018,.0057},
            {.813,.019,.0046},{.88,.015,.0035},{.954,.009,.0031},{1.0126,0.,0.}};
        profile(blade,false);
    }
    void rapier(){
        binding(-.009,.093,.0134,11,shade(Silver,.57),shade(Chalk,.9),old);
        for(double z:{-.104,.077})collar(z,.016,.006,gold);
        mill({},X,Y,12,{{-.166,0.,gold},{-.157,.009,blood},{-.134,.018,gold},
            {-.126,.016,ivory},{-.117,.014,old},{-.106,.014,0}});
        gem({0,0,-.152},X*.012,Z*.017,Y*.012,blood,fire);
        for(double s:{1.,-1.}){
            arc({0,0,.109},{.045*s,0,.115},{.067*s,0,.085},{.112*s,0,.125},.011,.0025,ivory,gold,18);
            arc({.022*s,0,.092},{.089*s,0,.065},{.102*s,0,.064},{.112*s,0,.125},.005,.0028,gold,ivory,16);
            arc({0,0,.121},{.042*s,0,.129},{.069*s,0,.133},{.074*s,0,.182},.009,.001,ivory,silver);
            for(double k:{-1.,1.}){
                // Pierced bell guard with four translucent-looking leaves.
                V base{.004*s,k*.004,.136},mid{.037*s,k*.029,.111},tip{.068*s,k*.022,.079};
                arc(base,{.044*s,.017*k,.143},mid,tip,.005,.001,silver,gold,14);
                arc(base,{.007*s,.054*k,.12},{.038*s,.058*k,.103},tip,.005,.0023,cold,ivory,14);
                V vein{.032*s,.046*k,.10};
                facet(base,vein,mid,ivory);facet(mid,vein,tip,cold);
                wire(base,vein,.0017,gold);
            }
            gem({0,.042*s,.11},X*.016,Z*.026,Y*(s*.009),gold,ivory);
            gem({0,.050*s,.11},X*.011,Z*.018,Y*(s*.006),blood,fire);
        }
        arc({.06,0,.09},{.118,-.018,.038},{.100,-.014,-.112},{.008,0,-.127},.006,.0052,silver,gold,24,.94);
        arc({.063,0,.082},{.099,.015,.027},{.066,.016,-.060},{.09,-.010,-.038},.0036,.0021,gold,silver,17,.86);
        mill({},X,Y,10,{{.105,.018,silver},{.137,.019,gold},{.151,.012,cold},{.213,.007,0}});
        if(hand.onBack())return sheath();
        constexpr Section blade[]={{.104,.013,.006},{.178,.011,.0051},{.232,.009,.0044},
            {.70,.006,.0033},{.91,.0047,.0021},{1.0126,0.,0.}};
        profile(blade,false);
    }
    void forge(){
        if(rose())rapier();
        else if(ice())glacial();
        else night();
    }
    void temper(double q){
        if(!(q>.001) || !hand.held())return;
        const double t=sat(q),rise=smooth(t/.77),y=rose()?.0075:.0101;
        double z=.166+.814*rise;
        for(double s:{1.,-1.}){
            V glint{0,s*y,z};
            wire({0,s*y,.161},glint,.0017,shade(ice()?Ice:rose()?Pink:Gold,.51+.36*t));
            double scale=.35+.65*rise;
            for(double d:{1.,-1.}){
                V l=glint+X*(d*.047*scale),r=glint+Z*(d*.087*scale);
                facet(glint-Z*.004,glint+Z*.004,l,shade(Flare,.89));
                facet(glint-X*.003,glint+X*.003,r,shade(Lamp,.84));
            }
        }
    }
};
}
