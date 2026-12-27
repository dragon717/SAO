#pragma once
#include "CoreMinimal.h"
#include "SpatialFrame.h"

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
struct FPresentation {
    SAOSurface::Snapshot Surface;
    FVector Base=FVector::ZeroVector,Right=FVector::ZeroVector,Forward=FVector::ZeroVector,Up=FVector::ZeroVector;
    FVector Foot=FVector::ZeroVector;
};
class AINCRADOPTICS_API ILayer {
public:
    virtual ~ILayer()=default;
    virtual bool CompositesGlass() const=0;
    virtual void Submit(TArray<FPane>&& Panes,FPresentation Presentation={})=0;
};
AINCRADOPTICS_API TSharedPtr<ILayer> Create();
}
