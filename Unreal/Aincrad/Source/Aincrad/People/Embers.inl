// The material integrates a 64^3 C++ fluid simulation inside each bound.
// Its coordinates and phase are shared across both eyes, never camera sprites.
struct FFlameVolumes {
    UProceduralMeshComponent* Media=nullptr;
    UPointLightComponent* Glow=nullptr;
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    UMaterialInstanceDynamic* Debug[2]{};
    bool Study=false;
#endif
    ain::play::heat::Combustion Gas;
    bool Populated=false;
    void Open(AActor* Scene){
        auto* flame=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Magic/M_Ember.M_Ember"));
        auto* burst=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Magic/M_Eruption.M_Eruption"));
        if(!flame||!burst)return;
        Media=FieldMesh(Scene,flame,false);Media->SetMaterial(1,burst);
        Media->SetVisibility(false);Media->SetTranslucentSortPriority(2);
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
        Study=FParse::Param(FCommandLine::Get(),TEXT("SAOGasProbe"));
        if(Study)for(int i=0;i<2;i++){
            Debug[i]=Media->CreateDynamicMaterialInstance(i,i?burst:flame);
        }
#endif
        Glow=Fixture<UPointLightComponent>(Scene);
        Glow->SetLightColor(FLinearColor(1.f,.196f,.033f));Glow->SetCastShadows(false);
        Glow->SetIntensity(0.f);Glow->SetVisibility(false);
        Glow->SetSourceRadius(17.f);
    }
    bool Ready()const{return Media&&Glow;}
    void Hide(){
        if(!Ready())return;
        if(Populated){Media->ClearAllMeshSections();Populated=false;}
        Media->SetVisibility(false);Glow->SetVisibility(false);
    }
    void Draw(const field::Session& s,ain::V eye,bool film){
        if(!Ready())return;
        Gas.update(s,eye,film);
        if(Gas.cloud.empty() && Gas.light.energy<=.07){Hide();return;}
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
        if(Study && !Gas.cloud.empty()){
            const float step=float(int(s.elapsed*30.+.01)%4);
            for(auto* mat:Debug)if(mat)mat->SetScalarParameterValue(TEXT("GasProbe"),step);
            auto& first=Gas.cloud.front();
            UE_LOG(LogTemp,Display,TEXT("SAO_PLUME probe=%.0f count=%d radius=%.2f frame=%.2f gain=%.2f"),
                step,int(Gas.cloud.size()),first.radius,first.frame,first.gain);
        }
#endif
        const bool lit=Gas.light.energy>.07;
        Glow->SetVisibility(lit);
        if(lit){
            Glow->SetLightColor(Gas.light.lightning?FLinearColor(.56f,.745f,1.f):FLinearColor(1.f,.196f,.033f));
            Glow->SetWorldLocation(FieldCM(Gas.light.center));
            Glow->SetIntensity(float(Gas.light.energy));
            Glow->SetAttenuationRadius(float(100.*Gas.light.radius));
        }
        if(Gas.cloud.empty()){
            if(Populated){Media->ClearAllMeshSections();Populated=false;}
            Media->SetVisibility(false);
            return;
        }
        FProcMeshSection layers[2];
        for(const auto& jet:Gas.cloud){
            int kind=jet.burst?1:0;
            auto& batch=layers[kind];
            const ain::V vectors[]={field::X*jet.radius,field::Y*jet.radius,field::Z*jet.height};
            for(int j=0;j<3;++j)for(double sign:{-1.,1.}){
                auto origin=jet.center+vectors[j]*sign;
                auto u=vectors[(j+1)%3]*sign;
                auto v=vectors[(j+2)%3];
                auto base=uint32(batch.ProcVertexBuffer.Num());
                for(int k=0;k<4;k++){
                    FProcMeshVertex corner;
                    corner.Position=FieldCM(origin+u*((k==1||k==2)?1.:-1.)+v*(k>=2?1.:-1.));
                    corner.Normal=FieldCM(vectors[j]*sign).GetSafeNormal();
                    corner.Tangent=FProcMeshTangent(FieldCM(u).GetSafeNormal(),true);
                    corner.UV0=FVector2D(jet.center.y,jet.center.x);
                    corner.UV1=FVector2D(jet.center.z,jet.radius);
                    corner.UV2=FVector2D(jet.height,jet.frame);
                    corner.UV3=FVector2D(jet.gain,std::fmod(jet.yaw,2.*ain::pi)+(jet.dust?8.:0.));
                    corner.Color=FColor::White;
                    batch.SectionLocalBox+=corner.Position;
                    batch.ProcVertexBuffer.Add(corner);
                }
                for(uint32 k:{0u,1u,2u,0u,2u,3u})batch.ProcIndexBuffer.Add(base+k);
            }
        }
        for(int k=0;k<2;k++){
            if(layers[k].ProcIndexBuffer.Num()){
                layers[k].bEnableCollision=false;Media->SetProcMeshSection(k,layers[k]);
            }else if(Media->GetProcMeshSection(k))Media->ClearMeshSection(k);
        }
        Populated=true;Media->SetVisibility(true);
    }
};
