#pragma once
// Local metres. Advect flecks, never draw the boundary of the air volume.
inline void gatherWind(Model& g,V p,V n,double t,double power){
    V u=normal(n),v=cross(n,u);
    for(int i=0;i<34;i++){
        double b=wrap(t*(1.6+.8*noise(i+65))+noise(i+21));
        double a=i*2.4+b*(1.4+2.6*b),r=.026+(.20+.13*power)*(1-b)*(1-b);
        V d=u*std::cos(a)+v*std::sin(a);
        V c=p+n*(.035+.23*(1-b))+d*r;
        double w=(.002+.004*noise(i+34))*std::sin(pi*b)*smooth(t*5);
        grain(g,c,unit(cross(n,d)*r*5-d*.25-n*.23)*(w*3),w,i%4?Chalk:Leaf,.64);
    }
}
inline void gustFront(Model& g,V p,V n,double r,double t){
    V u=normal(n),v=cross(n,u);
    for(int i=0;i<64;i++){
        double b=wrap(t*2.7+noise(i+17)),a=i*2.4+.7*b;
        V d=u*std::cos(a)+v*std::sin(a);
        double h=(.25+.72*noise(i+91))*(1-.5*b);
        V c=p+(d*h-n*(.16+h*h*.41+1.53*b*b))*r;
        double w=(.009+.024*noise(i+98))*std::sin(pi*b)*std::sqrt(r);
        if(c.z>w*4)grain(g,c,unit(n+d*.38+cross(n,d)*.22)*(w*3.6),w,i%5?Chalk:Leaf,.46+.4*noise(i+71));
    }
}
inline void groundGust(Model& g,V p,V axis,double age){
    V side=cross(Z,axis);
    // Airborne contact sheds flecks at the strike before the downwash arrives.
    if(age>=0&&age<.32)gustFront(g,p+axis*(age*8),axis,(.64+age*3)*smooth((.32-age)/.17),age);
    if(p.z>3)return;
    double contact=age-std::max(0.,p.z-.12)/14.;
    for(int i=0;i<156;i++){
        bool rock=i<26,leaf=i>=26&&i<58;
        double k=noise(i+81),s=2*noise(i+161)-1,x=1.85*noise(i+451);
        double t=contact-x*.076-.033*k;
        double life=std::min((rock?.46:leaf?.76:.57)+.17*noise(i+247),.96-age+t);
        if(t<=0||t>=life)continue;
        double f=t/life,fade=smooth(t*32)*smooth((life-t)*6);
        double drag=rock?3.6:leaf?1.65:2.8;
        double travel=(1-std::exp(-drag*t))/drag;
        V c=flat(p)+axis*(x+travel*(6+7*k))+side*s*(.35+.35*x+travel*4);
        if(rock){
            double flight=.22+.23*k,dt=t-flight;
            double h=dt<0?t*(flight-t):std::max(0.,dt*(flight*.34-dt));
            double w=(.018+.036*noise(i+304))*fade;
            drift(g,c+Z*(w+4.905*h),unit(axis+side*std::sin(i+t*27)+Z*std::cos(i+t*27))*w*1.45,w,i%3?Stone:Dirt);
        }else if(leaf){
            double a=i+t*(14+12*k);
            c=c+side*(.24*std::sin(a*.52)*f)+Z*(.07+std::sin(pi*f)*(.48+1.15*k+.14*std::cos(a)));
            double w=(.025+.031*noise(i+306))*fade;
            grain(g,c,(axis*std::cos(a)+side*std::sin(a)+Z*.48)*(w*1.9),w,i%4?Leaf:Bark,.48+.29*std::sin(a));
        }else{
            double h=(.08+.55*k*k)*std::sin(pi*f);
            double w=(.011+.044*noise(i+312))*fade;
            grain(g,c+Z*(.04+h),unit(axis+side*s*.5+Z*(.41-f))*(w*1.92),w,i%3?Dirt:Chalk,.43+.31*k);
        }
    }
}
