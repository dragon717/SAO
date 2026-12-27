#pragma once
struct FSpatialPane {
    UProceduralMeshComponent* Mesh=nullptr;
    UTexture2D* Pixels=nullptr;
    double Radius=0,Next=0;
    bool Compact=false;
    uint64 Signature=~uint64(0),GeometryKey=~uint64(0);
};
