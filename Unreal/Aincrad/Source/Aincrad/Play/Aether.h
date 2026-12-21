#pragma once
// Included after legacySpell's mesh helpers and Lens.
namespace ain::play::legacySpell::aether {
inline void disc(Model& g,Lens lens,V eye,double t){
    V p=lens.center,n=unit(p-eye),u=normal(n),v=unit(cross(u,n));
    double r=lens.radius;
    if(r<.002)return;
    g.ball(p,{r,r,r},shade(Carbon,.035),24,14);
    Face rim{g,p,u,v,r};
    rim.arc(1.024,.022,Flare);rim.arc(1.078,.016,Indigo);
    V axis=unit(u+v*.15),tilt=unit(n-v*.25);
    // Differential rotation. Keep the near limb low across the umbra.
    for(int j=0;j<13;j++){
        double d=1.19+.17*j,phase=t*4/std::pow(d,1.5)+j*2.4;
        auto at=[&](double a,double dr){
            double q=d+dr+.048*std::sin(3*a-phase);
            return p+(axis*std::cos(a)+tilt*std::sin(a))*(q*r);
        };
        for(int i=0;i<60;i++){
            double a=phase+i*circle/60,b=a+circle/60;
            double heat=(1-j/14.)*(.77+.21*std::cos(a)+.12*std::sin(5*a-phase));
            if(heat<.11)continue;
            double w=.012+.093*heat;
            g.quad(at(a,-w),at(b,-w),at(b,w),at(a,w),shade(heat>.78?Flare:heat>.54?Glacier:Indigo,.25+heat*.75));
        }
    }
    for(int i=0;i<48;i++){
        double f=wrap(noise(i+46)+t*.51),a=i*2.4+4*f*f;
        V d=axis*std::cos(a)+tilt*std::sin(a);
        grain(g,p+d*(r*(5-3.8*f))+v*(r*(noise(i+91)-.5)*(1-f)),(tilt*std::cos(a)-axis*std::sin(a))*(r*.16),r*.026*std::sin(pi*f),Indigo);
    }
}
inline void cyclone(Model& g,V p,double t,bool fire,double fade=1){
    double down=smooth((t-1.15)/.3),grow=smooth(t/1.15);
    if(grow<.001||fade<.001)return;
    auto center=[&](double h){
        return p+Z*(16.7*h)+V{1.35*std::sin(.95*t+3*h),.83*std::cos(t+4*h),0}*h;
    };
    constexpr int N=32;
    V ring[2][N];
    // Condensation wall connects directly into the rotating cloud base.
    for(int j=0;j<=32;j++){
        double q=j/25.,h=1-std::max(0.,1-q)*down*std::sqrt(fade),out=std::max(0.,q-1)*3.57;
        double r=(.43+.4*h+3.15*h*h+2.34*h*h*h*h+out*17)*grow*fade;
        for(int i=0;i<N;i++){
            double a=i*circle/N+t*(.63+1.45*(1-h))-.64*out;
            double corr=.12*std::sin(4*a-7*h-4*t)+.064*std::cos(7*a-13*h-5*t);
            ring[j%2][i]=center(h)+radial(a)*(r*(1+corr))+Z*(out*(1.9+6*corr)+.15*std::sin(3*a-t)*h);
        }
        if(!j||(!down&&j<=25))continue;
        for(int i=0;i<N;i++){
            int k=(i+1)%N;
            double a=i*circle/N+t*(.63+1.45*(1-h))-.64*out;
            double light=.56+.24*std::sin(a)+.10*std::cos(4*a-7*h-4*t)+.08*noise(i*27+j/4);
            if(out>.84&&noise(i+52)<.32)continue;
            auto& lo=ring[1-j%2];auto& hi=ring[j%2];
            g.quad(lo[i],hi[i],hi[k],lo[k],shade(fire&&h<.72?Embers:Condensation,light));
        }
    }
    if(down<.01)return;
    // Sheared wisps travel up the wall and disintegrate into the canopy.
    for(int j=0;j<16;j++){
        auto tuft=[&](double f,double side){
            double h=1-down*fade*(1-(j+f*2.7)/19.);
            double a=j*2.4+t*(2.4-1.3*h)-f*2.75;
            double r=(.64+.4*h+3.37*h*h+2.58*std::pow(h,4)+.32*noise(71+j))*fade;
            return center(h)+radial(a)*r+Z*(side*(.048+.13*h)*std::sin(f*pi)*fade);
        };
        for(int i=0;i<14;i++){
            double a=i/14.,b=(i+1)/14.;
            g.quad(tuft(a,-1),tuft(b,-1),tuft(b,1),tuft(a,1),shade(fire?Ember:Condensation,.65+.21*noise(j)));
        }
    }
    for(int i=0;i<115;i++){
        double f=wrap(t*(.25+.21*noise(i+1))+noise(i+59)),h=(1-down*fade)+down*fade*f*f;
        double a=i*2.4+3.9*t-2*f*f,r=(1.32+5.4*std::pow(h,4)+noise(i+85)*2.1*(1-f))*fade;
        V d=radial(a),c=center(h)+d*r;
        double w=fade*std::sin(pi*f)*(.03+.076*noise(i+94));
        grain(g,c,(cross(Z,d)+Z*(.16+.7*f))*w*(i%4?1.2:5.),w,fire?Ember:i%4?Rough:Glacier);
    }
}
inline void dial(Model& g,const Session& s,bool reverse){
    double age=reverse?s.attack.charge-.32:s.elapsed;
    for(auto it=s.events.rbegin();!reverse&&it!=s.events.rend();++it)if(it->cue==Sound::Stop){age=s.elapsed-it->time;break;}
    double f=smooth(age/.38),turn=reverse?age*3.4:.22*(1-f);
    if(f<.001)return;
    V n=unit(flat(s.aim())),u=normal(n),v=unit(Z-n*.29);
    Face face{g,s.head()+n*7+Z*2.19,u,v,2.01*f};
    face.arc(1,.032,Carbon);face.arc(.69,.013,Carbon);
    face.c=face.c-n*.019;
    face.arc(1,.013,Ember);face.arc(.967,.004,Flare);face.arc(.69,.005,Ember);
    for(int i=0;i<60;i++){
        double a=i*circle/60+.06*turn;
        face.stroke(face.at(a,i%5?.898:.79),face.at(a,.95),i%5?.004:.012,i%5?Ember:Flare);
        if(!(i%5))face.arc(.737,.009,Flare,a-.09,.029,180);
    }
    for(int i=0;i<2;i++){
        double a=i?2.4+turn/12:.78+turn;
        V side=face.dir(a+pi/2)*.095*f;
        g.quad(face.at(a,-.15),face.at(a,.16)+side*1.7,face.at(a,i?.52:.88),face.at(a,.16)-side*1.7,shade(Carbon));
        face.c=face.c-n*.012;
        g.quad(face.at(a,-.135),face.at(a,.16)+side,face.at(a,i?.49:.84),face.at(a,.16)-side,shade(Flare));
    }
    face.arc(.082,.017,Ember);
    for(int i=0;i<120;i++){
        double a=i*2.4+turn*.14;
        V d=radial(a),p=s.feet()+d*(2+12*noise(i+22))+Z*(.22+4*noise(i+37));
        grain(g,p,(reverse?cross(Z,d):Z)*(.024*f*(reverse?4:1)),.012*f,Flare);
    }
}
inline void cut(Model& g,V p,V dir,V eye,double age){
    if(age<0||age>=.46||length(dir)<.001)return;
    V d=unit(dir),n=unit(eye-p),v=unit(cross(n,d));
    // Use an angular thickness cap for a cut made at arm's length.
    double scale=std::clamp(length(eye-p)*.108,.052,1.);
    double life=1-age/.46,flash=std::exp(-age*17)+.34*std::exp(-std::abs(age-.104)*64);
    for(int j=0;j<3;j++){
        auto edge=[&](double x,double sign){
            double f=1-x*x;
            double w=scale*(j==0?.156*life*life:j==1?.071*life:.029*flash);
            return p+d*(x*(1.+scale*15.))+n*(j*.009*scale)+v*(f*(sign*w-(j==0?age*.34*scale:0)));
        };
        for(int i=0;i<32;i++){
            double a=i/16.-1,b=a+.0625;
            g.quad(edge(a,-1),edge(b,-1),edge(b,1),edge(a,1),shade(j==0?Indigo:j==1?Glacier:Flare,j?1:.49*life));
        }
    }
    for(int i=0;i<17;i++){
        double x=(noise(i+53)*26-13)*scale,side=i%2?1:-1;
        V q=p+d*x;
        for(int k=1;k<=6;k++){
            double f=k/6.;
            V next=p+d*(x+scale*f*(.5+noise(i+3)*2.1))+v*(scale*side*(f*.92+.50*(noise(41*i+k)-.5))*(.5+age*3));
            dash(g,q,next,unit(cross(n,next-q)),(.038-.034*f)*life*scale,i%3?shade(Glacier):shade(Flare));
            q=next;
        }
    }
}
}
