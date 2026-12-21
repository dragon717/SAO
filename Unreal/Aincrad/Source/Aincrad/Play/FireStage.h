#pragma once
// Included inside legacySpell. Phase is advected from root to tip. Both eyes
// see the same cross-sections and all motion derives from the spell clock.
inline void fireLobe(Model& g,V root,V axis,double w,double t,int seed,int steps,bool soot=false){
    if(g.volumetric||w<.0002||length(axis)<.0002)return;
    V a=unit(axis),u=normal(a),v=cross(a,u),prev[6]{};
    const double shift=seed*2.399, speed=9+5*noise(seed+37);
    for(int j=0;j<=steps;j++){
        double h=double(j)/steps,phase=9*h-t*speed+shift;
        double roll=std::sin(phase),fold=std::cos(phase*1.63+shift);
        double ang=shift+.48*roll+1.9*h;
        V n=u*std::cos(ang)+v*std::sin(ang),side=cross(a,n);
        V c=root+axis*h+(u*(roll+.39*fold)+v*std::cos(phase*.78+shift))*(w*h*.98);
        double r=w*std::sin(pi*(.12+.88*h))*(1+.28*roll+.15*fold)*(soot?1.:1.3-h);
        V ring[6];
        for(int k=0;k<6;k++){
            double q=k*circle/6;
            ring[k]=c+(n*std::cos(q)+side*((soot?.89:.49)*std::sin(q)))*(r*(1+.23*std::sin(q*3+phase)));
        }
        if(j)for(int k=0;k<6;k++){
            int l=(k+1)%6;
            double heat=1-h+.09*std::sin(phase+circle*k/6)+.07*fold;
            int tone=soot?(heat>.72?Carbon:Ash):heat>.83?Flare:heat>.55?Ember:heat>.17?Heat:Embers;
            g.quad(prev[k],prev[l],ring[l],ring[k],shade(tone,(soot?.26:.48)+.31*heat+.11*roll));
        }
        for(int k=0;k<6;k++)prev[k]=ring[k];
    }
}
inline void palmFire(Model& g,V p,double t,double f){
    double r=(.042+.032*f)*smooth(t/.16);
    if(r<.001)return;
    for(int i=0;i<19;i++){
        double b=noise(53*i+7),phase=i*2.4+t*(.48+b);
        V n=radial(phase),base=p+n*(r*.79*b)-Z*(r*.44);
        double h=(1.15+1.89*(1-b)+.45*std::sin(t*13+i))*r;
        fireLobe(g,base,Z*h+n*(r*(.47-b)),r*(.16+.17*(1-b)),t,i,17);
    }
    for(int i=0;i<41;i++){
        double h=wrap(t*(1.21+noise(i+8))+noise(61*i));
        V d=radial(i*2.4+h*2.1);
        V c=p+(Z*(h*4.7)+d*(.54+h*noise(i+98)))*r;
        double w=r*std::sin(pi*h);
        if(i%6==0)fireLobe(g,c,(Z+d*.4)*(w*.74),w*.114,t,i,5);
        else grain(g,c,(Z+d*.39)*(w*.052),w*.017,i%3?Ember:Heat);
    }
}
inline void fireWake(Model& g,V p,V back,double r,double t){
    V x=normal(back),y=cross(back,x);
    for(int i=0;i<56;i++){
        double k=noise(i+74),a=i*2.4+.32*t;
        V n=x*std::cos(a)+y*std::sin(a);
        double h=wrap(t*(.58+.55*k)+noise(i+97));
        bool smoke=i%4==0;
        double s=std::sin(pi*h);
        double d=smoke?1.3+5.7*h:-.81+4.2*h*h;
        V c=p+(back*d+n*(.55+.67*s+.28*std::sin(8*h+a)))*r;
        V curl=n*std::cos(h*5)+cross(back,n)*std::sin(9*h+a);
        fireLobe(g,c,(back*(1.3+k*1.6)+curl*.82)*(r*s),r*s*(smoke?.74:.18+.41*k),t,i,7,smoke);
    }
    for(int i=0;i<86;i++){
        double h=wrap(t*(.71+noise(i+43))+noise(i*7)),a=i*2.4+h;
        V n=x*std::cos(a)+y*std::sin(a);
        V c=p+(back*(h*7-.43)+n*(.91+h*(.5+2*noise(i+11))))*r;
        double s=r*std::sin(pi*h);
        grain(g,c,(back+n*.27)*(s*(i%4?.08:.33)),s*(i%5?.018:.037),i%3?Ember:Flare);
    }
}
inline void fireGather(Model& g,V p,V top,double r,double t,double f){
    for(int i=0;i<172;i++){
        double k=noise(37*i+11),h=wrap(t*(.29+.27*k)+noise(i+84));
        double a=i*2.4+h*(.8+1.4*k);
        V n=radial(a),u=cross(Z,n);
        V c=p+(top-p)*(h*h*.81)+n*(r*(1-h*h)*(.72+.31*k));
        double w=f*std::sin(pi*h);
        grain(g,c,(Z+u*.4-n*h)*(.15*w),.021*w,i%4?Ember:Flare);
        if(i%8==0)fireLobe(g,c,(Z+u*.68-n*h)*(.95*w),.14*w,t,i,6);
    }
}
