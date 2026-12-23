// Each character is built over the same scalp attachment rule. Hair accessories
// are separable, matte geometry. No hair or face texture is used by the study.
namespace study {
inline void Groom::finish(){
    // A thin, irregular row grows from the actual temple and brow line.
    // Breaking up the continuous edge makes the part readable at eye level.
    for(int k=0;k<44;++k){
        double a=-1.24+2.48*(k+.35*random())/43.,sign=a>0?1.:-1.;
        V v=shell(a,.995),q=shell(a+sign*.11,.84,1.),r=shell(a+sign*.26,.75,1.7);
        auto d=shell(a+sign*.32,.84,2.4);
        lock(v,q+Y*1.1,r+Y*1.7,d,1.15+random()*1.83,.77,.455+.107*random(),Z,sign*.35);
    }
    if(role==0 || role==2 || role==7){
        for(int i=0;i<32;++i){
            double u=(i+.51)/32.,q=u*2.-1.;
            double a=pi+1.28*q;
            V c=shell(a,.48);
            double width=role==0?106.:118.;
            double length0=role==0?125.:role==2?442.:346.;
            double fade=role==0?.4:1.;
            V e{width*q+6.*std::sin(i*3.15),-165.+70.*q*q,-31.};
            V f{q*(width+22),-190.+94.*q*q,-length0*.63};
            V d{q*(width-8.)+12.*std::sin(i*1.7),-173.+57.*q*q,-length0+(49.*random()+28.*q*q)*fade};
            if(role==0){
                e={111.*q,-175.+71.*q*q,54.};f={113.*q,-187.+107.*q*q,-92.};
                d={q*85.,-132.+89.*q*q,-96.-19.*std::sin(pi*u)-9.*random()};
            }
            if(role==7){e.x-=42.;f.x-=56.;d.x-=58.;}
            plume(c,e,f,d,13.+random()*9.,7.+4*random(),.384+.089*random(),-Y,.22*q,.09);
        }
    }
    // Face-framing layers. Their set and length differ on the two sides.
    for(double side:{-1.,1.}){
        int n=role==0?15:role==2?8:role==7?11:4;
        for(int j=0;j<n;++j){
            double t=(j+.5)/n,seed0=random()-.5;
            V a=shell(side*(.56+.88*t),.64+.192*t);
            V b{side*(68+42*t),41.-59*t,72.+17*seed0};
            V c{side*(112.-12*t),9.-82*t,-63.+12*seed0};
            V end{side*(88.+20*seed0),-9.-81*t,-96.-20.*t};
            double w=9.4,thick=4.2;
            if(role==0){
                end={side*(64.+19*t),8.-98*t,-96.-29.*std::sin(2.58*t)+seed0*19.};
                b.x+=side*7.;c.x+=side*4.;w=10.+3*random();
                if(side<0){c.y-=37.;end.z+=23.;}
            }else if(role==2||role==7){
                w=role==2?6.2:4.8;thick=2.85;
                b.x=side*(72.+36*t);c={side*(59.+34*t),24.-51*t,-68.};
                end={side*(85.+29*t),39.-68*t,-136.-163*t+23.*seed0};
                if(role==2){c.x+=side*19.;end.x-=side*17.;end.y+=39;}
            }else{
                w=1.84+2.*random();thick=1.19;
                b={side*70.,27.,74.};
                c={side*(53.+41*t),9.-16*t,-32.};
                double fall=lady?67.+41*t:31.+17*t;
                end={side*(78.+8*seed0),-7.-42*t,-fall+17*seed0};
                if(role==3){end.y-=27.;end.z+=12.;}
                if(role==6){c.y-=47;end.y-=45.;end.z+=39.;}
            }
            plume(a,b,c,end,w,thick,.416+random()*.103,{side,.27,0.},side*(.45+t));
            if(j%2==0)plume(a,b+V{0,7.,0},c+V{-side*7,5,0},end+V{side*7.,6.,17.*seed0},
                .62,.44,.51,{side,.51,0.});
        }
    }
    // Swept high ponytail and the bard's low tie. The first section of every
    // lock is rooted independently, then gathered into a common clasp.
    if(role==1||role==7){
        bool high=role==1;
        V tie=high?V{43.,-143.,96.}:V{-23.,-167.,12.};
        for(int j=0;j<29;++j){
            double t=2.*pi*j/29.,x=std::cos(t),z=std::sin(t);
            V end=high?V{161.+43*x,-260.+32*z,-178.-57*random()}:V{-133.+37*x,-215.+36*z,-312.-54*random()};
            V peak=high?V{101.+63*x,-239.,207.+35*z}:V{-89.+79*x,-244.,77.+48*z};
            V bend=high?V{209.+64*x,-263.+47*z,-49.+36*z}:V{-163.+31*x,-214.+22*z,-129.+58*z};
            V launch=skin.project(tie+V{x*8,0,z*8}).p;
            auto path=[&](double q){
                V gather=tie+V{12*x,0,12*z};
                if(q<.166)return launch+(gather-launch)*(q/.166);
                return cubic(gather,peak,bend,end,(q-.166)/.834);
            };
            ribbon(path,{x,.5,z},10.+6.*random(),6.8,.433+.09*random(),47,.025,.55,.74,10,true);
        }
        orb(tie,{24.,24.,19.},.316);
        if(high){
            for(int k:{-1,1}){
                V a{74,-150.,104.};
                plume(skin.project(a).p,{158.+k*22.,-132.,157.-k*28.},{134.,-161.,78.+k*26.},
                      {57.,-148.,93.},14.,4.,.63,Y,k*1.27);
                plume(skin.project(a).p,{114.,-135.,128.+k*17},{154.,-93.,72.*k},
                      {202.+32.*k,-129.,20.+71.*k},12.,1.75,.642,Y,.73,.61);
            }
        }
    }
    if(role==2){
        for(int j=0;j<21;++j){
            double h=2*pi*j/21.,u=std::cos(h),v=std::sin(h);
            V a=shell(pi+.8*u,.43);
            plume(a,{28.+97*u,-128.+43*v,119.+69.*v},{58.+41*v,-47.+62*u,165.+18*u},
                {13.,-107.,92.},14.,9.,.425+.07*random(),Y,.46,.14);
        }
    }
    if(role==3){
        auto spine=[](double q){
            return cubic({44,-118,-16},{147,-151,-68},{171,46,-161},{107,98,-342},q);
        };
        for(int i=0;i<3;++i){
            auto path=[&](double t){
                double phi=18.*t+i*(2*pi/3),r=21.-7*t;
                return spine(t)+V{r*std::cos(phi),r*.64*std::sin(2.*phi),4.*std::sin(phi)};
            };
            ribbon(path,Y,19.,16.,.491+.031*i,112,.67,.79,.28,14,true);
        }
        orb(spine(1.),{24.,19.,19.},.312);
    }
    finishForehead();
}
}
namespace study {
inline void Groom::finishForehead(){
    const bool boy=role==4||role==5;
    auto lockPair=[&](V a,V b,V c,V d,double width,double thick,double light,double twist){
        plume(a,b,c,d,width,thick,light,Y,twist);
        for(int j=0;j<3;++j){
            const double sign=(j-1.),t=random();
            V q=b+V{width*.42*sign,2.5+6*t,3.+6.*sign};
            V r=c+V{width*.70*sign,3.5+t*thick*2.,10.*t-4.};
            V e=d+V{(7.+t*6.)*sign,t*3.,12.*t-4.};
            plume(a,q,r,e,1.1-j*.33,.36,.49+.064*t,Y,.25*sign);
        }
    };
    if(boy){
        bool leftPart=role==4;
        for(int j=-11;j<=11;++j){
            double f=j/11.,side=j>0?1.:-1.;
            double phase=3.88*j+.7*role;
            double k=std::abs(f),wave=std::cos(phase),delta=std::sin(phase);
            V a=shell(.58*f,.476+.093*wave);
            V b{68.*f+14*delta,38.-25.*k,131.+23.*wave};
            V c{75.*f,59.-31.*k,44.+17.*delta};
            V d{83.*f,39.-54.*k*k,10.+19.*wave-29.*k*k};
            if(leftPart){
                b.x-=18.;c.x-=17+23*k;d.x+=10.*delta;
                c.z+=14*std::cos(f*7.);
                if(j==0||j==1)d.z-=19.;
                if(j<0){b.z+=11;d.x+=8.;}
            }else{
                b.x+=side*42.;b.z+=16.;c.x-=side*14.*wave;d.x+=13.*delta+3.;
                d.z+=10*std::cos(8*f)+6.;
                if(j==0||j==-1||j==5||j==-7)d.z-=12.;
            }
            if(std::abs(d.x)>24. && std::abs(d.x)<45.&&d.z<.0)d.z=13.+6*wave;
            if(k>.76){d.x+=side*17;d.y-=22.;}
            lockPair(a,b,c,d,7.1+5.*random(),3.8+2.*random(),.44+.09*random(),.66*std::sin(phase));
        }
        for(double sgn:{-1.,1.})for(int j=0;j<13;++j){
            double f=(j+.2)/13.,angle=sgn*(.85+1.54*f);
            V a=shell(angle*.855,.44),c=shell(angle,.96);
            V b=shell(angle,.74)+V{sgn*23,7,34};
            V d=c+V{sgn*(11.+19.*random()),-24.-16.*random(),-18.+26.*random()};
            plume(a,b,c+V{sgn*11.,0.,-13.},d,5.+7.*random(),3.2,.416+.11*random(),{sgn,0.,.42},sgn*.4);
        }
    }else if(role==6){
        for(int j=0;j<21;++j){
            double f=j/20.,w=std::sin(j*3.06);
            V a=shell(.49-f*.52,.721-f*.527);
            V b{23.-92.*f,58.-36.*f,135.+14.*std::sin(pi*f)};
            V c{12.-133.*f,62.-42.*f,58.+22*w};
            V d{-10.-98.*f,43.-137.*f,14.-56*f+19.*w};
            if(f>.46){c.z+=7.;d.y-=37.;d.z+=21.;}
            else {d.y+=29.*f;d.x+=11.5;}
            if(j==0){d.x=1.;d.z=-13.;}
            if(j%2==0)lockPair(a,b,c,d,9.5+2.5*w,4.6,.472+.055*random(),.55*w);
            else plume(a,b+Z*3.,c+Z*6.,d+Z*7.,1.7,.88,.54);
        }
    }else{
        for(double side:{-1.,1.}){
            int count=role==0?5:role==7?5:3;
            for(int k=0;k<count;++k){
                double f=(k+.1)/count,r=random();
                double start=role==0?-.33:role==7?-.12:role==3?.19:.039;
                V a=shell(start+side*f*.56,.74+.149*r);
                V b{side*(21.+53.*f),56.-6*f,109.+14*r};
                V c{side*(53.+16.*f),42.-7*f,8.+28*r};
                V d{side*(69.+13*f),25.-19*f,-34.-38*r};
                double width=4.6+3.5*r;
                if(role==0){
                    b.x-=19.;c.x+=side*4.-11.;b.z+=12.;
                    if(side>0){c.z-=27.*(1.-f);c.x+=26.;d.z=-73.-22*r;}
                    else {d.y-=62.;d.z+=43.;}
                }
                if(role==1||role==2||role==3){
                    c.x+=side*(15.+16.*f);width=2.+2.*random();
                    if(role==3){b.x+=31.;c.z+=16.;d.y-=50.;}
                    if(k==0 && role==1){c.x=20.*side;d.x=30.*side;d.z=21.;}
                }
                if(role==7){b.x+=side*25.;d.x=side*(33.+39.*f);d.y=32.-f*26.;d.z=12.-69.*r;}
                if(k==0&&role!=3&&role!=2){d.x=side*12.;d.y=39.;d.z=4.+11*r;width*=.58;}
                lockPair(a,b,c,d,width,.55*width,.43+.061*r,.59*side);
            }
        }
    }
    if(role==0){
        for(int i=0;i<4;++i)orb({86.+i*1.13,4.-i*.96,45.-i*4.6},{8.,5.,4.6},.766);
    }
    if(role==2){
        const V center{79.,9.,55.};
        for(int i=0;i<5;++i){
            double a=2.*pi*i/5;
            V dir{.74*std::cos(a),-.57*std::cos(a),std::sin(a)};
            auto f=[&](double t){return center+dir*(21.*t)+(Y+X)*(3.*std::sin(pi*t));};
            I first=I(g.points.size());
            for(int j=0;j<=12;++j)for(int k=0;k<=8;++k){
                double t=j/12.,u=(k-4)/4.;
                V q=f(t)+unit(cross(dir,Y+X))*(u*(.1+8.*std::sin(t*pi)))+(Y+X)*(u*u*2.);
                point(q,unit(X+Y+dir*(.5-t)),.776,t,u,0);
                connect(first,k,j,8);
            }
        }
        orb(center+(X+Y)*3,{4.,4.,4.},.60);
    }
}
}
