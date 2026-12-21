#include "../Source/AincradOptics/Private/LensRegion.h"
#include <cassert>
#include <algorithm>
#include <limits>
#include <random>
#include <cstdio>
using R=SAOOptics::FLensRegion;
int main(){
    // Device build 29: Metal validated a blit through row 2793 of 1792.
    // Reproduce the old single-axis clip and union with a visible pane.
    R texture{0,0,4096,1792},eye{0,0,2048,1792},ok{88,610,512,970};
    auto old=ok;
    R below{200,2793,596,3037};
    const int clipped=std::max(below.Top,std::min(below.Bottom,eye.Bottom));
    if(!(below.Left==below.Right && clipped==below.Top))
        old.Bottom=std::max(old.Bottom,clipped);
    assert(old.Bottom==2793 && !texture.Contains(old));
    R good;
    good.Include(eye.Crop(ok.Left,ok.Top,ok.Right,ok.Bottom));
    good.Include(eye.Crop(below.Left,below.Top,below.Right,below.Bottom));
    good.Include(eye.Crop(2793,52,3047,342));
    assert(good.Left==88&&good.Top==610&&good.Right==512&&good.Bottom==970);
    assert(!eye.Crop(0,0,0,42).HasArea() && !eye.Crop(0,0,42,0).HasArea());
    assert(!eye.Crop(2048,0,2049,1792).HasArea());
    assert(!eye.Crop(0,1792,2048,2000).HasArea());
    assert(!eye.Crop(0,0,std::numeric_limits<double>::infinity(),293).HasArea());
    assert(!eye.Crop(0,NAN,58,201).HasArea());
    assert(!eye.Crop(-1.e280,0,-.01,13).HasArea());
    assert(eye.Crop(-1.e280,-1.e280,1.e280,1.e280).Contains(eye));
    R sliver=eye.Crop(2047.95,1791.999,2204,1827);
    assert(sliver.Left==2047&&sliver.Right==2048&&sliver.Top==1791&&sliver.Bottom==1792);
    assert(eye.LensFits(1024,880,490,240,18,11,true));
    assert(!eye.LensFits(2830,730,540,210,0,0,true));
    assert(!eye.LensFits(1043,766,1800,490,0,0,true));
    assert(!eye.LensFits(477,710,282,89,211,0,true));
    assert(!eye.LensFits(312,1793,113,76,0,0,true));
    assert(!eye.LensFits(509,594,107,420,11,301,true));
    assert(!eye.LensFits(100,620,943,131,0,0,false));
    std::mt19937 g(29);
    std::uniform_real_distribution<double> p(-9301,9301),side(0,3304);
    int tested=0,visible=0;
    for(R view:{eye,R{2048,0,4096,1792},R{20,89,3840,1536},R{0,0,4,3},R{12,0,12,90}}){
        for(int n=0;n<10000;n++){
            R bounds;
            for(int i=0;i<32;i++){
                const double x=p(g),y=p(g),x1=x+side(g),y1=y+side(g);
                R item=view.Crop(x,y,x1,y1);
                const bool hit=std::min(x1,double(view.Right))>std::max(x,double(view.Left)) &&
                    std::min(y1,double(view.Bottom))>std::max(y,double(view.Top));
                assert(item.HasArea()==hit);
                if(hit){assert(texture.Contains(item)&&view.Contains(item));++visible;}
                bounds.Include(item);++tested;
                if(bounds.HasArea())assert(view.Contains(bounds)&&texture.Contains(bounds));
            }
        }
    }
    std::printf("PASS old y+h 2793 > 1792; corrected visible y+h %d. %d rectangles, %d intersections, both eyes.\n",good.Bottom,tested,visible);
}
