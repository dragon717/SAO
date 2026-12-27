#include "Hands.h"
#include "PoseWeights.h"

namespace ain::hands {
namespace {
template<size_t N,size_t M>
std::array<float,M> layer(const std::array<float,N>& input,const int8_t (&weights)[M*N],
                         const float (&scale)[M],const float (&bias)[M],bool activate){
    std::array<float,M> y{};
    for(size_t j=0;j<M;++j){
        float total=0;
        for(size_t k=0;k<N;++k)total+=weights[j*N+k]*input[k];
        total=total*scale[j]+bias[j];
        y[j]=activate?std::tanh(total):total;
    }
    return y;
}
}
Reading classify(const Landmarks& points){
    using namespace trained;
    Reading result;
    for(V p:points) if(!std::isfinite(dot(p,p)))return result;
    const auto& wrist=points[0];
    double palm=length(points[9]-wrist);
    if(palm<.025 || palm>.186)return result;
    std::array<float,27> x{};
    for(int finger=0;finger<5;finger++){
        const V* chain=&points[1+4*finger];
        V prev=wrist,dir{};
        double total=0;
        for(int i=0;i<4;i++){
            const V delta=chain[i]-prev;
            const double d=length(delta);
            if(d<.00015 || d>.21)return result;
            total+=d;
            if(i)x[finger+i*5]=float(dot(dir,delta)/d);
            dir=delta/d;prev=chain[i];
        }
        x[finger]=float(length(chain[3]-wrist)/total);
        if(finger>=1)x[19+finger]=float(length(chain[3]-points[4])/palm);
        if(finger>=2)x[22+finger]=float(length(chain[3]-points[4*finger])/palm);
    }
    auto a=layer(x,weights0,scale0,bias0,true);
    auto b=layer(a,weights1,scale1,bias1,true);
    auto y=layer(b,weights2,scale2,bias2,false);
    size_t best=0;
    for(size_t i=1;i<y.size();i++)if(y[i]>y[best])best=i;
    float sum=0;
    for(size_t i=0;i<y.size();i++){
        result.probabilities[i]=std::exp(y[i]-y[best]);
        sum+=result.probabilities[i];
    }
    for(float& value:result.probabilities)value/=sum;
    if(result.probabilities[best]>=.83f)result.shape=Shape(best);
    result.palm=palm;
    result.gap=length(points[4]-points[8]);
    result.valid=true;
    return result;
}
Action Tracker::reset(){
    const bool cancel=pinched;
    *this=Tracker{};
    return cancel?Action::Cancel:Action::None;
}
Action Tracker::sample(const Landmarks& points,double time,bool tracked,bool occupied,V east,V up){
    if(!tracked || !std::isfinite(time))return reset();
    if(last>=0 && (time<last || time-last>.145))return reset();
    if(last>=0 && time==last)return Action::None;
    Reading next=classify(points);
    if(!next.valid)return reset();
    const bool initial=last<0;
    double dt=initial?0.:time-last;
    if(!initial && length(points[0]-wrist)>.075+dt*8.5)return reset();
    last=time;
    V newPin=(points[4]+points[8])*.5;
    velocity=initial?V{}:(newPin-pin)/dt;
    reading=next;
    wrist=points[0];tip=points[8];pin=newPin;
    if(proposed!=reading.shape){
        proposed=reading.shape;proposedAt=time;
    }else if(time-proposedAt>=.065)stable=proposed;
    // Short palms can close with a small residual gap between the distal
    // joints. Keep a shared 1.5 mm tolerance, the separate open threshold
    // and the dwell time for both hands and both input adapters.
    const double closed=std::clamp(next.palm*.27+.0015,.016,.026);
    const double clear=std::clamp(next.palm*.48,.029,.046);
    if(next.gap>=clear){
        closeAt=-1;
        if(openAt<0)openAt=time;
        if(time-openAt>=.028){
            armed=true;
            if(pinched){pinched=false;started=-1;return Action::Release;}
        }
    }else if(next.gap<=closed){
        openAt=-1;
        if(closeAt<0)closeAt=time;
        if(armed && time-closeAt>=.025){
            pinched=true;armed=false;started=-1;
            return Action::Press;
        }
    }else openAt=closeAt=-1;
    if(occupied || pinched || !armed || time<refractory ||
       (stable!=Shape::Palm && stable!=Shape::Two && stable!=Shape::Point)){
        started=-1;return Action::None;
    }
    if(started<0 || time-started>.49){start=wrist;started=time;return Action::None;}
    V shift=wrist-start;
    double dx=dot(shift,east),dy=dot(shift,up);
    double distance=stable==Shape::Two?.083:.142;
    if(time-started<.064)return Action::None;
    Action intent=Action::None;
    if(std::abs(dy)>distance && std::abs(dx)<.77*std::abs(dy))intent=dy>0?Action::ToolsUp:Action::MenuDown;
    else if(dx<-.156 && std::abs(dy)<.068)intent=Action::Close;
    if(intent!=Action::None){started=-1;refractory=time+.53;}
    return intent;
}
} // namespace ain::hands
