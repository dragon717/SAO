// Subdivide the parent glass along the rail and around the moving crown.
// The entire front is one welded sheet. Even at the extremes of a curved
// capsule, the track, fill and raised thumb use the same UV and triangle IDs.
inline double railHeight(const Pane& ink,double u,double v){
    if(ArmWindows::inner(ink.id))return .0036+ink.rail.rise(u,v);
    const double r=ink.h*.5;
    const double radial=std::hypot(std::max(0.,std::abs(u)-ink.w*.5+r),v);
    const double crown=.0036*(1.-sat(radial/r)*sat(radial/r));
    const double lip=.00225*(1.-smooth((r-radial)/4.5));
    return crown-lip+ink.rail.rise(u,v);
}
template<class Add,class Triangle>
void buildRail(const Pane& ink,const Pane& tile,Add add,Triangle tri,double thickness,double response){
    const double sx=tile.w/ink.w,sy=tile.h/ink.h;
    const double centre=ArmWindows::inner(tile.id)?tile.lift+.0035:depth(tile,response),scale=std::min(sx,sy);
    auto vertex=[&](double u,double v,bool back=false){
        const double x=tile.x+u*sx,y=tile.y+v*sy;
        const double h=back?-.0061:railHeight(ink,u,v);
        const double z=centre+h*scale*thickness;
        return add(Vertex{point(x,y,z,tile.cylinder,tile.density()),-heading((x-800.)/(tile.density()*tile.cylinder)),
                          (ink.x+u)/1600.,(ink.y+v)/900.});
    };
    const double r=ink.h*.5-.45;
    const auto& rail=ink.rail;
    constexpr int nx=33,ny=25;
    double ys[ny]{};
    for(int k=0;k<14;k++)ys[k]=-r*std::cos(pi*k/13.);
    ys[14]=0.;
    for(int k=0;k<10;k++)ys[15+k]=std::clamp(rail.y+rail.radius*(k-5)*.25,-r,r);
    std::sort(ys,ys+ny);
    int prev[nx]{},row[nx]{};
    const int origin=vertex(0.,0.);
    int lastL=-1,lastR=-1,backL=-1,backR=-1;
    auto join=[&](int a,int b,int c,int d){tri(a,b,c);tri(a,c,d);};
    for(int i=0;i<ny;i++){
        const double y=ys[i];
        const double limit=ink.w*.5-ink.h*.5+std::sqrt(std::max(0.,r*r-y*y));
        double xs[nx]{};
        for(int k=0;k<17;k++)xs[k]=limit*((k-8)/8.);
        xs[17]=-limit+2.;xs[18]=limit-2.;
        for(int k=0;k<14;k++)xs[19+k]=std::clamp(rail.x+(k-7)*(rail.flat+rail.radius)/6.,-limit,limit);
        std::sort(xs,xs+nx);
        for(int j=0;j<nx;j++){
            row[j]=(xs[j]==0 && y==0)?origin:vertex(xs[j],y);
            if(i && j)join(prev[j-1],prev[j],row[j],row[j-1]);
        }
        int leftBack=vertex(-limit,y,true),rightBack=vertex(limit,y,true);
        if(i){
            join(lastL,row[0],leftBack,backL);
            join(lastR,backR,rightBack,row[nx-1]);
        }
        if(!i || i==ny-1){
            int previous=leftBack;
            for(int j=1;j<nx;j++){
                int next=j==nx-1?rightBack:vertex(xs[j],y,true);
                if(i)join(row[j-1],row[j],next,previous);
                else join(row[j],row[j-1],previous,next);
                previous=next;
            }
        }
        lastL=row[0];lastR=row[nx-1];backL=leftBack;backR=rightBack;
        std::copy_n(row,nx,prev);
    }
}
