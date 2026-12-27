// Included in FieldPawn.cpp after the shared procedural mesh helpers.
// Characters keep smooth normals and UVs, independent from the environment.
struct FResidentScene {
    using Mesh=ain::people::Mesh;
    using Person=ain::people::Person;
    struct Figure {
        UProceduralMeshComponent* Meshes[ain::people::PartCount]{};
        UProceduralMeshComponent* Article=nullptr;
        double Next=-1;
        bool Visible=false;
        Person State;
        int Variant=-1;
        void Hide(){
            if(!Visible)return;
            for(auto* Part:Meshes)if(Part)Part->SetVisibility(false);
            if(Article)Article->SetVisibility(false);
            Visible=false;
        }
    };
    ain::people::Cast Cast;
    ain::people::Traveler Player;
    int LoadedRole=-1;
    ain::people::town::FaceBase Profiles[2];
    bool Requested[2]{};
    template<class T>static bool Asset(const char* name,T& asset){
#if AINCRAD_VISIONOS
        std::vector<uint8_t> data;
        return field::readCharacter(name,data) && asset.load(data.data(),data.size());
#else
        TArray<uint8> data;
        FString file=FPaths::Combine(FPaths::ProjectDir(),TEXT("Art/People"),FString(UTF8_TO_TCHAR(name))+TEXT(".bin"));
        return FFileHelper::LoadFileToArray(data,*file) && asset.load(data.GetData(),data.Num());
#endif
    }
    const ain::people::town::FaceBase& Profile(int role){
        if(!Requested[role]){
            Requested[role]=true;
            auto& face=Profiles[role];
            if(LoadedRole==role)face.take(Player);
            else Asset(role?"Traveler1":"Traveler0",face);
        }
        return Profiles[role];
    }
    bool OpenPlayer(int role){
        if(LoadedRole==role)return true;
        if(role<0 || role>1)return false;
        const char* name=role?"Traveler1":"Traveler0";
        const bool loaded=Asset(name,Player);
        LoadedRole=(loaded && int(Player.info.role)==role)?role:-1;
        UE_LOG(LogTemp,Display,TEXT("SAO_PLAYER loaded=%d vertices=%d motions=%d"),LoadedRole,
            int(Player.points.size()),LoadedRole<0?0:int(Player.bank.clips()));
        return LoadedRole==role;
    }
    TStrongObjectPtr<UMaterialInterface> Materials[4];
    AActor* Scene=nullptr;
    TStrongObjectPtr<UMaterialInterface> Finish;
    std::array<Figure,9> Figures;
    bool Open(AActor* Actor){
        Scene=Actor;
        Finish.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/Landscape/M_Land.M_Land")));
        auto read=[](const char* name,auto& asset){return FResidentScene::Asset(name,asset);};
        if(!Cast.load(read))return false;
        int i=0;
        for(const TCHAR* name:{TEXT("M_Cloth"),TEXT("M_Ada"),TEXT("M_Cornea"),TEXT("M_Groom")}){
            FString file=FString::Printf(TEXT("/Game/Runtime/People/%s.%s"),name,name);
            auto* mat=LoadObject<UMaterialInterface>(nullptr,*file);
            if(!mat)return false;
            Materials[i++].Reset(mat);
        }
        return true;
    }
    static void Upload(UProceduralMeshComponent* Target,const Mesh& Body){
        if(Body.vertices.empty() || Body.indices.empty()){Target->SetVisibility(false);return;}
        FProcMeshSection section;section.bEnableCollision=false;
        auto& verts=section.ProcVertexBuffer;auto& tris=section.ProcIndexBuffer;
        verts.Reserve(int(Body.vertices.size()));tris.Reserve(int(Body.indices.size()));
        for(auto& v:Body.vertices){
            FProcMeshVertex a;
            a.Position=FieldCM(v.position);a.Normal=FieldCM(v.normal).GetSafeNormal();
            FColor rgb{uint8(v.color>>16),uint8(v.color>>8),uint8(v.color),255};
            a.Color=FLinearColor::FromSRGBColor(rgb).ToFColor(false);
            a.UV0=FVector2D(v.u,v.v);a.UV1=FVector2D(double(v.rough),double(v.metal));
            a.Tangent=FProcMeshTangent(FVector::ZeroVector,false);
            section.SectionLocalBox+=a.Position;verts.Add(a);
        }
        for(size_t i=0;i+2<Body.indices.size();i+=3){
            const auto x=Body.indices[i],y=Body.indices[i+1],z=Body.indices[i+2];
            auto& a=verts[x];auto& b=verts[y];auto& c=verts[z];
            auto ab=b.Position-a.Position,ac=c.Position-a.Position;
            auto n=FVector::CrossProduct(ac,ab);
            if(n.SizeSquared()<1.e-16)continue;
            bool reverse=FVector::DotProduct(n,a.Normal+b.Normal+c.Normal)<0.;
            tris.Add(x);tris.Add(reverse?z:y);tris.Add(reverse?y:z);
            auto s=b.UV0-a.UV0,t=c.UV0-a.UV0;
            double det=s.X*t.Y-s.Y*t.X;
            const auto dir=FMath::Abs(det)>1.e-13?((ab*t.Y-ac*s.Y)*(det<0?-1.:1.)).GetSafeNormal():ab.GetSafeNormal();
            for(auto* v:{&a,&b,&c}){
                v->Tangent.TangentX+=dir;
                v->Tangent.bFlipTangentY=reverse?(det<0):(det>0);
            }
        }
        for(auto& v:verts){
            auto& d=v.Tangent.TangentX;
            d=(d-v.Normal*FVector::DotProduct(v.Normal,d)).GetSafeNormal();
            if(d.IsNearlyZero()){
                d=FVector::CrossProduct(FMath::Abs(v.Normal.Z)>.95?FVector::ForwardVector:FVector::UpVector,v.Normal).GetSafeNormal();
            }
        }
        Complete(Target,section);Target->SetVisibility(true);
    }
    void Show(int index,int variant){
        auto& f=Figures[index];
        for(int i=0;i<ain::people::PartCount;++i){
            auto*& element=f.Meshes[i];
            const int slot=i==ain::people::Hands?0:(variant==1 || (variant==2 && i==ain::people::Locks))?i:0;
            if(!element)element=FieldMesh(Scene,Materials[slot].Get());
            else if(variant!=f.Variant)element->SetMaterial(0,Materials[slot].Get());
            Upload(element,f.State.parts[i]);
        }
        f.Variant=variant;f.Visible=true;
    }
    ain::people::FirstPerson Wearer;
    UProceduralMeshComponent* BodyMesh=nullptr;
    UProceduralMeshComponent* HandMesh=nullptr;
    bool BodyShown=false;
    void HidePlayer(){
        if(!BodyShown)return;
        if(BodyMesh)BodyMesh->SetVisibility(false);
        if(HandMesh)HandMesh->SetVisibility(false);
        Wearer.reset();BodyShown=false;
    }
    bool FirstView(const field::Session& s,int role,double yaw,const std::array<field::Finger,2>& palms,const field::xr::AppleGrip& fruit){
        using namespace ain::people;
        if(!s.canPlay() || !OpenPlayer(role) || !Wearer.pose(Cast,Player,s,yaw,palms,!BodyShown,&fruit)){
            HidePlayer();return false;
        }
        if(!BodyMesh)BodyMesh=FieldMesh(Scene,Materials[0].Get(),false);
        auto* skin=Materials[0].Get();
        if(!HandMesh)HandMesh=FieldMesh(Scene,skin,false);
        else if(HandMesh->GetMaterial(0)!=skin)HandMesh->SetMaterial(0,skin);
        const auto& base=Wearer.root;
        const auto rot=FRotationMatrix::MakeFromXY(FieldCM(base.r.y),FieldCM(base.r.x)).ToQuat();
        for(auto* mesh:{BodyMesh,HandMesh}){
            mesh->SetWorldLocationAndRotation(FieldCM(base.p),rot);
            mesh->SetWorldScale3D(FVector(Wearer.size));
        }
        if(Wearer.bodyChanged)Upload(BodyMesh,Wearer.player.parts[Fabric]);
        if(Wearer.handsChanged)Upload(HandMesh,Wearer.player.parts[Hands]);
        BodyShown=true;return true;
    }
    void HideAll(){HidePlayer();for(auto& f:Figures)f.Hide();}
    void Populate(const field::Session& s){
        using namespace ain::people;using ain::V;
        static_assert(town::castOrder.size()+1==std::tuple_size_v<decltype(Figures)>);
        for(int i=0;i<int(town::castOrder.size());i++){
            auto& actor=Figures[i+1];
            bool witness=i==0;
            const auto id=town::castOrder[i];
            const auto at=town::mark(s,i);
            auto to=s.head()-at;
            const double distance=length(to);
            if(s.mode!=Entry::Field || distance>24. || dot(unit(to),-s.aim())<-.24){
                actor.Hide();continue;
            }
            if(AINCRAD_VISIONOS && actor.Visible && actor.Next>s.elapsed)continue;
            auto m=i%3==1?Motion::Talk:Motion::Idle;
            int variant=town::variant(id);
            double yaw=witness?1.15:i==7?-2.433:(i%2?-1.:1.)*ain::pi*.5;
            double stamp=s.elapsed*.87+i*.621;
            if(witness && (s.kept.task==Errand::Inspect || s.kept.task==Errand::Carry)){
                const bool coming=s.kept.task==Errand::Carry;
                auto target=coming?V{-3.82,.315,0}:s.kept.salvage;
                auto delta=flat(target-at);
                if(length(delta)>.25 && s.kept.worldTime-s.kept.noticed>2.1){
                    m=coming?Motion::Carry:Motion::Walk;yaw=std::atan2(delta.x,delta.y);
                }
            }
            if(m==Motion::Idle || m==Motion::Talk){
                if(distance<4. && id!=town::Local::Smith && id!=town::Local::Scout)yaw+=std::clamp(std::remainder(std::atan2(to.x,to.y)-yaw,2*ain::pi),-.62,.62);
            }
            auto lookAt=distance<3.?s.head():at+heading(yaw)*2.4+Z*1.55;
            bool detailed=distance<(AINCRAD_VISIONOS?2.45:6.5);
            const auto& face=Profile(town::lady(id)?1:0);
            if(face.ready()){
                if(actor.Article)actor.Article->SetVisibility(false);
                town::perform(Cast,actor.State,face,id,at,yaw,stamp,s.sim.now+.44*i,m,lookAt,detailed);
            }else if(!witness && i<7 && (i%2)){
                field::Model props;
                ain::people::trade(Cast,actor.State,props,(i-1)/2,variant,at,-.5*ain::pi,s.sim.now,detailed);
                if(!actor.Article)actor.Article=FieldMesh(Scene,Finish.Get(),true);
                FProcMeshSection articles;
                for(auto& part:props.w.parts)for(auto& tri:part.tris)Triangle(articles,tri,int(tri.tone));
                Complete(actor.Article,articles);actor.Article->SetVisibility(true);
            }else{
                Cast.evaluate(actor.State,m,std::fmod(stamp/Cast.clips.duration(m),1.),at,yaw,variant,s.sim.now+.44*i,
                              detailed,Tool::Palm,1,.29,-1.,&lookAt);
            }
            Show(i+1,variant);actor.Next=s.elapsed+(distance<3.?(AINCRAD_VISIONOS?.042:.026):distance<8.?.11:.235);
        }
    }
};
