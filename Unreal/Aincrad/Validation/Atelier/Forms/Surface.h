#pragma once
// Smooth the torso in angle and height so the reference is an untextured
// fitting form even where the source mesh originally carried fine detail.
static void smoothSurface(const Input& d,vector<V>& p,bool man){
    vector<V> sheet(p.size());
    vector<double> w(p.size()),region(p.size());
    for(size_t i=0;i<p.size();i++){
        if(!d.skin[i])continue;
        const V q=d.pos[i];
        const double x=std::abs(q.x);
        double front=step(.049,-.002,q.y);
        double radius=.081+.023*step(1.068,1.154,q.z);
        double y0=-.004+.022*step(1.078,1.23,q.z);
        double u=std::atan2(q.x/radius,(y0-q.y)/.083);
        sheet[i]={u,0.,q.z};
        region[i]=step(1.042,1.098,q.z)*step(1.249,1.206,q.z)*step(.129,.108,x)*front;
        w[i]=region[i]*.98;
    }
    fair(d,sheet,w,2200);
    for(size_t i=0;i<p.size();i++){
        if(!d.skin[i])continue;
        const auto a=d.pos[i];
        V q=p[i];
        if(region[i]>0.){
            const double h=sheet[i].z, u=sheet[i].x;
            const double y0=-.004+.022*step(1.078,1.23,h);
            const double width=(.081+.021*step(1.07,1.147,h)+.004*step(1.176,1.228,h))*(man?1.169:1.);
            const double t=(man?.004:.027)*bell(h,1.152,man?.051:.043);
            const double outer=bell(u,.533,.492)+bell(u,-.533,.492);
            const double z=h+(man?.044*std::clamp(h/1.291,0.,1.):0.);
            const double depth=.070+(man?.001:.007)*step(1.054,1.115,h)-.034*step(1.170,1.241,h);
            const double y=y0-(depth+y0)*std::cos(u)-t*outer;
            q=mix(q,V{width*std::sin(u),y,z},region[i]);
        }
        // Preserve one joined surface between the legs, without any small local relief.
        double x=std::abs(a.x);
        double form=step(.066,.015,x)*step(.693,.807,a.z)*step(.961,.865,a.z);
        q.x*=1.-.28*form;
        q.z-=.014*form;
        double b=step(.008,-.028,a.y)*form*step(.787,.851,a.z);
        q.y=mix(q.y,-.045-.018*step(.845,.939,a.z)+.006*sq(x/.074),b);
        p[i]=q;
        w[i]=step(1.0,.61,std::sqrt(sq(x/.068)+sq((a.z-.826)/.089)+sq((a.y-.022)/.123)));
    }
    fair(d,p,w,18);
}
