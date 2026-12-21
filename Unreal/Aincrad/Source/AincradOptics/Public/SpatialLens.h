#pragma once
#include "CoreMinimal.h"

// All geometry is expressed in UE world centimetres. None of this data
// contains eye tracking. Stereo projection comes from the renderer's views.
namespace SAOOptics {
enum class EKind : uint8 { Panel, Water, Singularity, Air, HotAir, HoverOnly };
struct FPane {
    FVector Position,HalfWidth,HalfHeight;
    EKind Kind=EKind::Panel;
    float Radius=1,Focus=0,Strength=1,Phase=0;
    uint32 Interaction=0;
};
class AINCRADOPTICS_API ILayer {
public:
    virtual ~ILayer()=default;
    virtual void Submit(TArray<FPane>&& Panes)=0;
};
AINCRADOPTICS_API TSharedPtr<ILayer> Create();
}
