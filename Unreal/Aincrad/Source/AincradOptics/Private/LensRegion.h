#pragma once
#include <cmath>

namespace SAOOptics {
// Exclusive maxima. A line is empty too: a Metal blit needs positive area
// on both axes. Clamp in double before converting near-plane projections.
struct FLensRegion {
    int Left=0,Top=0,Right=0,Bottom=0;
    bool HasArea() const {return Left<Right && Top<Bottom;}
    bool Contains(const FLensRegion& R) const {
        return HasArea() && R.HasArea() && R.Left>=Left && R.Top>=Top &&
               R.Right<=Right && R.Bottom<=Bottom;
    }
    FLensRegion Crop(double X0,double Y0,double X1,double Y1) const {
        if(!HasArea() || !(X0<X1 && Y0<Y1) ||
           !std::isfinite(X0) || !std::isfinite(Y0) || !std::isfinite(X1) || !std::isfinite(Y1) ||
           X0>=Right || Y0>=Bottom || X1<=Left || Y1<=Top)return {};
        return {X0<=Left?Left:int(std::floor(X0)),Y0<=Top?Top:int(std::floor(Y0)),
                X1>=Right?Right:int(std::ceil(X1)),Y1>=Bottom?Bottom:int(std::ceil(Y1))};
    }
    // Near grazing angles the two endpoints of a projected diameter
    // are no longer symmetric. Never turn that diameter into a screen lens.
    bool LensFits(double X,double Y,double HalfWidth,double HalfHeight,
                  double ErrorX,double ErrorY,bool Panel) const {
        if(!HasArea() || X<Left || X>=Right || Y<Top || Y>=Bottom)return false;
        const double W=Right-Left,H=Bottom-Top;
        const double span=Panel?.335:.42;
        return HalfWidth>0 && HalfHeight>0 && HalfWidth<=W*span && HalfHeight<=H*span &&
            ErrorX<=.32*HalfWidth+2. && ErrorY<=.32*HalfHeight+2.;
    }
    void Include(const FLensRegion& R){
        if(!R.HasArea())return;
        if(!HasArea()){*this=R;return;}
        if(R.Left<Left)Left=R.Left;
        if(R.Top<Top)Top=R.Top;
        if(R.Right>Right)Right=R.Right;
        if(R.Bottom>Bottom)Bottom=R.Bottom;
    }
};
} // namespace SAOOptics
