// Shared by the UE fallback and the isolated Mac input rehearsal.
void UpdateSurface(UTexture2D* Image,const std::vector<uint8_t>& Pixels){
    const int W=Image->GetSizeX(),H=Image->GetSizeY();
    if(Pixels.size()!=size_t(W*H*4))return;
    auto* Bytes=static_cast<uint8*>(FMemory::Malloc(Pixels.size()));
    FMemory::Memcpy(Bytes,Pixels.data(),Pixels.size());
    auto* Rect=new FUpdateTextureRegion2D(0,0,0,0,W,H);
    Image->UpdateTextureRegions(0,1,Rect,W*4,4,Bytes,
        [](uint8* Data,const FUpdateTextureRegion2D* Regions){FMemory::Free(Data);delete Regions;});
}

void InitPane(AActor* Parent,UMaterialInterface* Material,FSpatialPane& Pane,int W,int H){
    auto* GlassMaterial=UMaterialInstanceDynamic::Create(Material,Parent);
    Pane.Pixels=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
    Pane.Pixels->SRGB=true;Pane.Pixels->NeverStream=true;Pane.Pixels->Filter=TF_Bilinear;
    Pane.Pixels->UpdateResource();
    GlassMaterial->SetTextureParameterValue(TEXT("Panel"),Pane.Pixels);
    Pane.Mesh=FieldMesh(Parent,GlassMaterial,false);
    Pane.Mesh->SetTranslucentSortPriority(12);
    Pane.Mesh->SetVisibility(false);
}
void Surface(FSpatialPane& Pane,const field::Pose& Plane,double Radius,double Width,double Height,bool compact=false){
    // A single static curved strip. Moving a panel only updates the component
    // transform, never replaces its render resource for a head rotation.
    if(std::abs(Pane.Radius-Radius)>.001 || compact!=Pane.Compact){
        Pane.Compact=compact;
        Pane.Radius=Radius;
        FProcMeshSection Shape;
        constexpr int Slices=48;
        for(int i=0;i<=Slices;i++){
            double u=i/double(Slices);
            if(compact)u=.29+u*.42;
            double a=Width*(u-.5);
            for(int j=0;j<2;j++){
                FProcMeshVertex Vertex;
                double v=compact?.70+j*.29:double(j);
                Vertex.Position=FieldCM(field::arc::point(a,(.5-v)*Height,Radius));
                Vertex.Normal=-FieldCM(field::heading(a/Radius)).GetSafeNormal();
                Vertex.Tangent=FProcMeshTangent(FieldCM(field::heading(a/Radius+ain::pi/2)).GetSafeNormal(),false);
                Vertex.Color=FColor::White;Vertex.UV0=FVector2D(u,v);
                Shape.SectionLocalBox+=Vertex.Position;Shape.ProcVertexBuffer.Add(Vertex);
            }
            if(i>0){
                uint32 start=uint32(2*(i-1));
                for(unsigned k:{0u,3u,2u,0u,1u,3u})Shape.ProcIndexBuffer.Add(start+k);
            }
        }
        Complete(Pane.Mesh,Shape);
    }
    const auto rotation=FRotationMatrix::MakeFromXY(FieldCM(Plane.r.y),FieldCM(Plane.r.x)).ToQuat();
    Pane.Mesh->SetWorldLocationAndRotation(FieldCM(Plane.p),rotation);
    Pane.Mesh->SetVisibility(true);
}
void PlaceEnemyMeter(FSpatialPane& pane,const field::Boar& boar,ain::V eye){
    const auto meter=field::xr::EnemyMeter::read(boar,eye);
    if(meter.scale<.001){pane.Mesh->SetVisibility(false);return;}
    pane.Mesh->SetWorldScale3D(FVector(meter.scale));
    Surface(pane,meter.pose,-meter.radius,meter.span,meter.height);
}
// All tiles share one material and one draw call. Camera or player movement
// updates only the component transform, including while dragging the book.
void MenuGlass(FSpatialPane& Pane,const field::Interface& UI,uint64 Key){
    if(Pane.GeometryKey!=Key){
        FProcMeshSection Shape;
        Shape.ProcVertexBuffer.Reserve(UI.count*310);
        Shape.ProcIndexBuffer.Reserve(UI.count*1716);
        auto add=[&](const field::glass::Vertex& v){
            FProcMeshVertex vert;
            vert.Position=FieldCM(v.p);vert.Normal=FieldCM(v.normal).GetSafeNormal();
            vert.Tangent=FProcMeshTangent(FieldCM(ain::cross(field::Z,v.normal)).GetSafeNormal(),false);
            vert.Color=FColor::White;vert.UV0=FVector2D(v.u,v.v);
            Shape.SectionLocalBox+=vert.Position;
            return Shape.ProcVertexBuffer.Add(vert);
        };
        auto triangle=[&](int a,int b,int c){
            Shape.ProcIndexBuffer.Add(a);Shape.ProcIndexBuffer.Add(b);Shape.ProcIndexBuffer.Add(c);
        };
        for(int i=0;i<UI.count;i++){
            const auto& ink=UI.panels[i];
            if(field::ArmWindows::inner(ink.id))continue;
            auto vertex=[&](const field::glass::Vertex& v){return add(field::glass::assembled(UI,ink,v));};
            if(field::ArmWindows::shell(ink.id))field::glass::buildPanel(UI,ink,vertex,triangle);
            else field::glass::build(ink,UI.display(ink),vertex,triangle,UI.settings.thickness,UI.settings.response);
        }
        Complete(Pane.Mesh,Shape);
        Pane.GeometryKey=Key;Pane.Radius=0.;
    }
    const auto& plane=UI.plane;
    const auto rotation=FRotationMatrix::MakeFromXY(FieldCM(plane.r.y),FieldCM(plane.r.x)).ToQuat();
    Pane.Mesh->SetWorldLocationAndRotation(FieldCM(plane.p),rotation);
    Pane.Mesh->SetVisibility(true);
}
