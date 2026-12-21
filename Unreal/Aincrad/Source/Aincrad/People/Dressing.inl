// Static paint and collision retain the same source coordinates. The heavy
// foliage is grouped separately, so walking does not rebuild nearby trees.
struct FFieldDressing {
    using Place=ain::plants::Placement;
    struct Patch {
        ain::V centre{};
        double radius=0;
        int kind=0,detail=0;
        std::vector<Place> instances;
        UProceduralMeshComponent* mesh=nullptr;
    };
    ain::plants::Placements Sites;
    ain::plants::Grove Grove;
    std::vector<Patch> Patches;
    struct Request{Patch* part;double distance;int detail;};
    std::vector<Request> Pending;
    UPointLightComponent* Stall=nullptr;
    int Lantern=-1;
    bool HasClouds=false;
    TStrongObjectPtr<UMaterialInterface> Ground,Leaf;
    TStrongObjectPtr<UMaterialInstanceDynamic> Water,Sky,Facet;
    UProceduralMeshComponent* Mist=nullptr;
    bool WetVisible=false;
    UProceduralMeshComponent* SkyShell=nullptr;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> UpperPlates;
    bool Above=false;
    AActor* Scene=nullptr;
    FFlameVolumes Flame;
    bool Open(AActor* Owner){
        Scene=Owner;Flame.Open(Owner);
        Ground.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Landscape/M_Land.M_Land")));
        Leaf.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Landscape/M_Grove.M_Grove")));
        auto* wet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/M_ShallowWater.M_ShallowWater"));
        if(!Ground||!Leaf||!wet)return false;
        Water.Reset(UMaterialInstanceDynamic::Create(wet,Owner));
        if(auto* layer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Magic/M_Facet.M_Facet"))){
            Facet.Reset(UMaterialInstanceDynamic::Create(layer,Owner));
            Mist=FieldMesh(Scene,Facet.Get(),false);
            Mist->SetVisibility(false);Mist->SetTranslucentSortPriority(1);
        }
        auto* clear=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Landscape/M_Day.M_Day"));
        if(clear){
            Sky.Reset(UMaterialInstanceDynamic::Create(clear,Owner));
#if !AINCRAD_VISIONOS
            field::Model geo;
            geo.ball({},{3420.,3420.,3420.},field::shade(field::dye::Blue),36,20);
            FProcMeshSection dome;
            for(auto& part:geo.w.parts)for(auto& t:part.tris)Triangle(dome,t,field::dye::Blue);
            SkyShell=FieldMesh(Scene,Sky.Get(),false);Complete(SkyShell,dome);
#endif
        }
        auto read=[](const char* name,auto& object){
#if AINCRAD_VISIONOS
            std::vector<uint8_t> bytes;
            return field::readCharacter(name,bytes) && object.load(bytes.data(),bytes.size());
#else
            bool sites=FCStringAnsi::Strcmp(name,"Plants")==0;
            const auto file=FPaths::Combine(FPaths::ProjectDir(),sites?TEXT("LocalProof/Stream"):TEXT("Art/People"),
                                            FString(UTF8_TO_TCHAR(name))+TEXT(".bin"));
            TArray<uint8> bytes;
            return FFileHelper::LoadFileToArray(bytes,*file) && object.load(bytes.GetData(),bytes.Num());
#endif
        };
        if(!read("Grove",Grove) || !read("Plants",Sites))return false;
        Stall=Fixture<UPointLightComponent>(Scene);
        Stall->SetLightColor(FLinearColor(1.f,.685f,.436f));Stall->SetCastShadows(false);
        Stall->SetSourceRadius(36.f);Stall->SetIntensity(1450.f);Stall->SetAttenuationRadius(416.f);
        Stall->SetVisibility(false);
        TMap<FIntVector,int> grid;
        for(auto& site:Sites.items){
            const double cell=site.species==2?3.8:(site.species==0 || site.species==3)?9.:42.;
            const FIntVector key(FMath::FloorToInt(site.position.x/cell),FMath::FloorToInt(site.position.y/cell),site.species);
            auto* loc=grid.Find(key);
            if(!loc){
                grid.Add(key,int(Patches.size()));
                Patches.emplace_back();auto& p=Patches.back();p.kind=site.species;
                p.centre={(key.X+.5)*cell,(key.Y+.5)*cell,site.position.z};p.radius=cell*.7072;
            }
            Patches[grid.FindChecked(key)].instances.push_back(site);
        }
        UE_LOG(LogTemp,Display,TEXT("SAO_GROVE instances=%d patches=%d"),int(Sites.items.size()),int(Patches.size()));
        return true;
    }
    UProceduralMeshComponent* Page(bool shadow,const std::vector<field::RegionTri>& faces){
        auto* component=FieldMesh(Scene,Ground.Get(),shadow);
        FProcMeshSection solid,water,plate;
        solid.ProcVertexBuffer.Reserve(int(faces.size())*3);solid.ProcIndexBuffer.Reserve(int(faces.size())*3);
        for(const auto& f:faces){
            bool wet=f.shade==field::dye::Pond;
            const auto& t=f.tri;
            const bool ceiling=std::min({t.a.z,t.b.z,t.c.z})>89. &&
                (f.shade==int(ain::Finish::Vault) || f.shade==int(ain::Finish::Hull) ||
                 (f.shade==int(ain::Finish::Limestone) && std::abs(t.a.z+field::origin.z-ain::levelRise)<.006 &&
                  std::abs(t.b.z-t.a.z)+std::abs(t.c.z-t.a.z)<.005));
            Triangle(ceiling?plate:wet?water:solid,f.tri,f.shade);
        }
        if(!solid.ProcIndexBuffer.IsEmpty())Complete(component,solid);
        if(!water.ProcIndexBuffer.IsEmpty()){
            component->SetMaterial(1,Water.Get());water.bEnableCollision=false;
            component->SetProcMeshSection(1,water);
        }
        if(!plate.ProcIndexBuffer.IsEmpty()){
            component->SetMaterial(2,Ground.Get());plate.bEnableCollision=false;
            component->SetProcMeshSection(2,plate);component->SetMeshSectionVisible(2,Above);
            UpperPlates.Add(component);
        }
        return component;
    }
    void HideMist(){
        if(!Mist||!WetVisible)return;
        Mist->SetVisibility(false);Mist->ClearAllMeshSections();WetVisible=false;
    }
    void Display(UProceduralMeshComponent* body,const field::Model& model,const field::Session& state){
        using namespace field::dye;
        FProcMeshSection solid,thin;
        for(const auto& part:model.w.parts)for(const auto& t:part.tris){
            const int id=int(t.tone);
            Triangle(Mist && id>=Rime && id<=Condensation ? thin:solid,t,id);
        }
        body->SetVisibility(!solid.ProcIndexBuffer.IsEmpty());
        if(!solid.ProcIndexBuffer.IsEmpty())Complete(body,solid);
        if(thin.ProcIndexBuffer.IsEmpty()){HideMist();return;}
        Facet->SetScalarParameterValue(TEXT("ClockSec"),float(std::fmod(state.sim.now,800.)));
        Facet->SetScalarParameterValue(TEXT("Weather"),float(state.sim.weather.shade()));
        Complete(Mist,thin);
        Mist->SetVisibility(true);WetVisible=true;
    }
    void WeatherSky(const field::Session& s,ain::V eye){
        if(!Sky)return;
        const auto& w=s.sim.weather;
        if(w.active && w.t<55.){
            const auto phase=field::storm::sample(w,eye);
            const auto offset=eye-field::storm::cloudCentre(s);
            Sky->SetVectorParameterValue(TEXT("LocalEye"),FLinearColor(offset.x,offset.y,offset.z));
            Sky->SetVectorParameterValue(TEXT("Weather"),FLinearColor(phase.cloud,phase.rain,phase.flash));
            Sky->SetScalarParameterValue(TEXT("PhaseSec"),float(w.t));
            HasClouds=true;
        }else if(HasClouds){
            Sky->SetVectorParameterValue(TEXT("Weather"),FLinearColor::Black);
            HasClouds=false;
        }
    }
    void Tick(const field::Session& s,ain::V eye,bool film){
        using namespace ain::play;
        if(Sky)Sky->SetScalarParameterValue(TEXT("TimeSec"),float(std::fmod(s.elapsed,1200.)));
        if(SkyShell)SkyShell->SetWorldLocation(FieldCM(eye));
        if(film)WeatherSky(s,eye);
        // One practical light can service the nearest stall. The same
        // coordinates and attenuation are used while actually visiting it.
        const ain::V shops[]={{71.83,-4787.93,2.31},{71.14,-4754.84,1.46}};
        int nearest=-1;
        for(int k=0;k<2;k++)if(ain::length(eye+origin-shops[k])<8.8)nearest=k;
        if(nearest!=Lantern){
            Lantern=nearest;
            if(nearest>=0){
                Stall->SetWorldLocation(FieldCM(shops[nearest]-origin));
                Stall->SetIntensity(nearest==0?4880.f:504.f);
                Stall->SetLightColor(nearest==0?FLinearColor(1.f,.748f,.53f):FLinearColor(1.f,.447f,.16f));
            }
            Stall->SetVisibility(nearest>=0);
        }
        if(UpperPlates.Num()>256)UpperPlates.RemoveAllSwap([](const auto& item){return !item.IsValid();});
        const bool upper=eye.z+origin.z>ain::levelRise-6.;
        if(Above!=upper){
            Above=upper;
            for(auto& section:UpperPlates)if(auto* component=section.Get())component->SetMeshSectionVisible(2,upper);
        }
        for(auto it=s.events.rbegin();it!=s.events.rend();++it){
            if(s.elapsed-it->time>3.2)break;
            if(it->cue==Sound::Splash){
                const auto p=FieldCM(it->pos);
                Water->SetVectorParameterValue(TEXT("Ripple"),FLinearColor(p.X,p.Y,s.elapsed-it->time,sat(it->level)));
                break;
            }
        }
        Water->SetVectorParameterValue(TEXT("Weather"),FLinearColor(float(s.sim.weather.shade()),0,0,0));
        Pending.clear();
        for(Patch& p:Patches){
            const double d=ain::length(p.centre-eye)-p.radius;
            const bool grass=p.kind==2;
            double far=p.kind==3?(film?320.:145.):grass?(film?27.:11.):(film?1870.:645.);
            const double nearRadius=(p.kind==0 || p.kind==3)?(film?54.:20.):(film?104.:30.);
            if(p.detail>0)far*=1.25;
            const int detail=d>far?0:(grass || d<nearRadius*(p.detail==2?1.25:1.0)?2:1);
            if(detail==p.detail)continue;
            if(!detail){
                if(p.mesh){p.mesh->DestroyComponent();p.mesh=nullptr;}
                p.detail=0;continue;
            }
            Pending.push_back({&p,d,detail});
        }
        // At spawn and after a portal, always build the closest two clusters
        // first. Preferring file order can hide the plants under the player.
        if(!film && Pending.size()>2){
            std::partial_sort(Pending.begin(),Pending.begin()+2,Pending.end(),
                [](const Request& a,const Request& b){return a.distance<b.distance;});
            Pending.resize(2);
        }
        for(const auto& request:Pending){
            Patch& p=*request.part;
            const int detail=request.detail;
            const bool grass=p.kind==2;
            ain::people::Mesh geometry;
            for(const auto& site:p.instances){
                Grove.add(geometry,site.species,site.position,site.height,site.yaw,detail==2);
                if(film && grass){
                    const double wave=std::sin(site.yaw*1.1+site.position.x*4.7+site.position.y*.73);
                    Grove.add(geometry,2,site.position+radial(wave*4.)*.098,site.height*(.7+.14*wave),site.yaw+2.38,true);
                }
            }
            if(!p.mesh)p.mesh=FieldMesh(Scene,Leaf.Get(),!grass);
            FResidentScene::Upload(p.mesh,geometry);p.detail=detail;
        }
    }
};
