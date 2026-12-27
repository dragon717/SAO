// 梦幻国度确定性三态渲染管线（R4 零闪烁架构）：
// WIREFRAME（SAO 起始之城全息线框占位） -> MATERIALIZING（青白/鎏金扫描波前展开） -> SETTLED（永久稳态，严禁修修补补！）
struct FFieldDressing {
    using Place = ain::plants::Placement;
    enum class ESectionState : uint8 {
        Unloaded = 0,
        Wireframe = 1,
        Materializing = 2,
        Settled = 3
    };
    struct Patch {
        ain::V centre{};
        double radius = 0;
        int kind = 0, detail = 0;
        ESectionState state = ESectionState::Unloaded;
        std::vector<Place> instances;
        UProceduralMeshComponent* mesh = nullptr;
    };
    // 单个 64m 确定性空间区块记录（每个子区块独立持有 Solid/Water/Holo 组件，彻底规避 UE 5.9 多 Section>=3 材质槽回退 WorldGridMaterial！）
    struct FSectorRecord {
        TWeakObjectPtr<UProceduralMeshComponent> MainComp;
        TWeakObjectPtr<UProceduralMeshComponent> SectorComp;
        TWeakObjectPtr<UProceduralMeshComponent> HoloComp;
        int32 SolidSection = -1;
        int32 WaterSection = -1;
        int32 HoloSection = -1;
        ain::V CenterLocal{};
        double RadiusM = 32.0;
        ESectionState State = ESectionState::Settled;
    };
    struct FPageHoloHost {
        TWeakObjectPtr<UProceduralMeshComponent> MainComp;
        TArray<TWeakObjectPtr<UProceduralMeshComponent>> Children;
    };
    struct FUpperPlateRef {
        TWeakObjectPtr<UProceduralMeshComponent> Comp;
        int32 Section = 0;
    };
    struct FVinePart {
        UProceduralMeshComponent* mesh = nullptr;
        ain::V center{};
        double radius = 0.0;
        ESectionState state = ESectionState::Unloaded;
    };
    ain::plants::Placements Sites;
    ain::plants::Grove Grove;
    ain::plants::RealTreeLibrary RealTrees;
    ain::plants::VineLibrary Vines;
    bool HasRealTrees = false;
    bool HasVines = false;
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
    // R8 Phase 2：7 个树种各自使用 1 对共享 HISM（Trunk/Leaves），彻底告别 UProceduralMeshComponent 深拷贝与 Swap 雪崩；
    // 仅在 Mac 非 Shipping 下启用，VisionOS 与 Shipping 保持原有 RealTrees.bin / Grove.bin 回退路径。
    struct FR8TreePair {
        UHierarchicalInstancedStaticMeshComponent* Trunk = nullptr;
        UHierarchicalInstancedStaticMeshComponent* Leaves = nullptr;
        double BoundsHeightM = 1.0;
        int32 InstanceCount = 0;
        bool bDirty = false;
        const TCHAR* Name = TEXT("");
    };
    static constexpr int32 kR8SpeciesCount = 7;
    FR8TreePair R8Trees[kR8SpeciesCount];
    bool HasR8Trees = false;
    int32 R8TotalInstances = 0;

    static int32 R8SlotForSpecies(int species) {
        using namespace ain::plants;
        switch (species) {
            case Broadleaf:       return 0;
            case SakuraTree:      return 1;
            case GoldenTree:      return 2;
            case Conifer:         return 3;
            case UnderstoryShrub: return 4;
            case GinkgoTree:      return 5;
            case MapleTree:       return 6;
            default:              return -1;
        }
    }

    bool UseR8HISM(int species) const {
        const int32 slot = R8SlotForSpecies(species);
        return HasR8Trees && slot >= 0 && R8Trees[slot].Trunk && R8Trees[slot].Leaves;
    }

    // 批量提交脏 HISM，避免逐棵 AddInstance 触发重复构建 BVH
    void FlushR8Trees() {
        for (int32 i = 0; i < kR8SpeciesCount; ++i) {
            auto& p = R8Trees[i];
            if (!p.bDirty) continue;
            if (p.Trunk) p.Trunk->MarkRenderStateDirty();
            if (p.Leaves) p.Leaves->MarkRenderStateDirty();
            p.bDirty = false;
        }
    }

    void InitR8Trees(AActor* Owner) {
        if (!Owner) return;
        struct FR8Spec {
            const TCHAR* Name;
            const TCHAR* TrunkMesh;
            const TCHAR* LeavesMesh;
            const TCHAR* BarkMat;
            const TCHAR* LeafMat;
            double HeightM;
        };
        // meshBoundsHeightM 与 Art/People/RealTrees_R8/R8_HeroTrees_meta.json 严格一致，用于按 site.height 精确归一化缩放
        static const FR8Spec kSpecs[kR8SpeciesCount] = {
            {TEXT("Broadleaf"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Broadleaf_Trunk.SM_R8_Broadleaf_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Broadleaf_Leaves.SM_R8_Broadleaf_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_BroadleafBark.MI_R8_BroadleafBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_BroadleafLeaf.MI_R8_BroadleafLeaf"),
             6.2959},
            {TEXT("Sakura"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Sakura_Trunk.SM_R8_Sakura_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Sakura_Leaves.SM_R8_Sakura_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_SakuraBark.MI_R8_SakuraBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_SakuraLeaf.MI_R8_SakuraLeaf"),
             5.3296},
            {TEXT("Golden"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Golden_Trunk.SM_R8_Golden_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Golden_Leaves.SM_R8_Golden_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_GoldenBark.MI_R8_GoldenBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_GoldenLeaf.MI_R8_GoldenLeaf"),
             7.1912},
            {TEXT("Conifer"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Conifer_Trunk.SM_R8_Conifer_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Conifer_Leaves.SM_R8_Conifer_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_ConiferBark.MI_R8_ConiferBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_ConiferLeaf.MI_R8_ConiferLeaf"),
             8.5192},
            {TEXT("Shrub"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Shrub_Trunk.SM_R8_Shrub_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Shrub_Leaves.SM_R8_Shrub_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_ShrubBark.MI_R8_ShrubBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_ShrubLeaf.MI_R8_ShrubLeaf"),
             1.4906},
            {TEXT("Ginkgo"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Ginkgo_Trunk.SM_R8_Ginkgo_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Ginkgo_Leaves.SM_R8_Ginkgo_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_GinkgoBark.MI_R8_GinkgoBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_GinkgoLeaf.MI_R8_GinkgoLeaf"),
             7.1354},
            {TEXT("Maple"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Maple_Trunk.SM_R8_Maple_Trunk"),
             TEXT("/Game/Runtime/FoliageR8/SM_R8_Maple_Leaves.SM_R8_Maple_Leaves"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_MapleBark.MI_R8_MapleBark"),
             TEXT("/Game/Runtime/FoliageR8/MI_R8_MapleLeaf.MI_R8_MapleLeaf"),
             5.3478},
        };
        auto MakeHISM = [&](const TCHAR* MeshPath, const TCHAR* MatPath) -> UHierarchicalInstancedStaticMeshComponent* {
            auto* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
            auto* Mat = LoadObject<UMaterialInterface>(nullptr, MatPath);
            if (!Mesh) {
                UE_LOG(LogTemp, Warning, TEXT("SAO_R8_HISM_MISSING mesh=%s"), MeshPath);
                return nullptr;
            }
            auto* Comp = Fixture<UHierarchicalInstancedStaticMeshComponent>(Owner);
            Comp->SetStaticMesh(Mesh);
            Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Comp->SetCanEverAffectNavigation(false);
            Comp->SetCastShadow(true);
            Comp->bCastDynamicShadow = true;
            Comp->SetCullDistances(0, 0);
            Comp->NumCustomDataFloats = 1;
            if (Mat) Comp->SetMaterial(0, Mat);
            return Comp;
        };
        int32 ReadyPairs = 0;
        for (int32 i = 0; i < kR8SpeciesCount; ++i) {
            auto& slot = R8Trees[i];
            slot.Name = kSpecs[i].Name;
            slot.BoundsHeightM = kSpecs[i].HeightM;
            slot.Trunk = MakeHISM(kSpecs[i].TrunkMesh, kSpecs[i].BarkMat);
            slot.Leaves = MakeHISM(kSpecs[i].LeavesMesh, kSpecs[i].LeafMat);
            if (slot.Trunk && slot.Leaves) ++ReadyPairs;
        }
        HasR8Trees = (ReadyPairs == kR8SpeciesCount);
        UE_LOG(LogTemp, Display, TEXT("SAO_R8_HISM_INIT readyPairs=%d/%d active=%d"), ReadyPairs, kR8SpeciesCount, HasR8Trees ? 1 : 0);
    }
#endif
    std::vector<Patch> Patches;
    TArray<FVinePart> VineParts;
    struct Request { Patch* part; double distance; int detail; };
    std::vector<Request> Pending;
    UPointLightComponent* Stall = nullptr;
    int Lantern = -1;
    bool HasClouds = false;
    TStrongObjectPtr<UMaterialInterface> Ground;
    // 动态材质实例：M_Grove、M_RealTree（真 3D 树木/灌木）、M_DreamWater/M_ShallowWater、M_Day、M_Facet、M_Firefly、M_HoloGrid
    TStrongObjectPtr<UMaterialInstanceDynamic> Leaf, RealLeaf, Water, Sky, Facet, Firefly, HoloGrid;
    UProceduralMeshComponent* Mist = nullptr;
    bool WetVisible = false;
    UProceduralMeshComponent* SkyShell = nullptr;
    TArray<FUpperPlateRef> UpperPlates;
    TArray<UProceduralMeshComponent*> FireflyClouds;
    TArray<FSectorRecord> Sectors;
    TArray<FPageHoloHost> HoloHosts;
    bool Above = false;
    // R4 统一扫描波前状态（驱动所有 64m 区块与植被 Patch 同步具现化）
    bool bWaveActive = false;
    bool bFreezeSettled = false;
    ain::V WaveOriginLocal{};
    float WaveRadiusM = 1e6f;
    float WaveWidthM = 28.0f;
    float WaveGridOpacity = 1.0f;
    AActor* Scene = nullptr;
    FFlameVolumes Flame;

    // 专用于挂载 M_Grove 的植被网格上传器（完整透传 VertexColor.A 高 8 位线性模式字节）
    static void UploadFoliage(UProceduralMeshComponent* Target, const ain::people::Mesh& Body) {
        if (Body.vertices.empty() || Body.indices.empty()) { Target->SetVisibility(false); return; }
        FProcMeshSection section;
        section.bEnableCollision = false;
        auto& verts = section.ProcVertexBuffer;
        auto& tris = section.ProcIndexBuffer;
        verts.Reserve(int(Body.vertices.size()));
        tris.Reserve(int(Body.indices.size()));
        for (const auto& v : Body.vertices) {
            FProcMeshVertex a;
            a.Position = FieldCM(v.position);
            a.Normal = FieldCM(v.normal).GetSafeNormal();
            FColor rgb{uint8(v.color >> 16), uint8(v.color >> 8), uint8(v.color), 255};
            a.Color = FLinearColor::FromSRGBColor(rgb).ToFColor(false);
            a.Color.A = uint8(v.color >> 24);
            a.UV0 = FVector2D(v.u, v.v);
            a.UV1 = FVector2D(double(v.rough), double(v.metal));
            a.Tangent = FProcMeshTangent(FVector::ZeroVector, false);
            section.SectionLocalBox += a.Position;
            verts.Add(a);
        }
        for (size_t i = 0; i + 2 < Body.indices.size(); i += 3) {
            const auto x = Body.indices[i], y = Body.indices[i + 1], z = Body.indices[i + 2];
            auto& a = verts[x];
            auto& b = verts[y];
            auto& c = verts[z];
            auto ab = b.Position - a.Position, ac = c.Position - a.Position;
            auto n = FVector::CrossProduct(ac, ab);
            if (n.SizeSquared() < 1.e-16) continue;
            bool reverse = FVector::DotProduct(n, a.Normal + b.Normal + c.Normal) < 0.;
            tris.Add(x);
            tris.Add(reverse ? z : y);
            tris.Add(reverse ? y : z);
            auto s = b.UV0 - a.UV0, t = c.UV0 - a.UV0;
            double det = s.X * t.Y - s.Y * t.X;
            const auto dir = FMath::Abs(det) > 1.e-13 ? ((ab * t.Y - ac * s.Y) * (det < 0 ? -1. : 1.)).GetSafeNormal() : ab.GetSafeNormal();
            for (auto* v : {&a, &b, &c}) {
                v->Tangent.TangentX += dir;
                v->Tangent.bFlipTangentY = reverse ? (det < 0) : (det > 0);
            }
        }
        for (auto& v : verts) {
            auto& d = v.Tangent.TangentX;
            d = (d - v.Normal * FVector::DotProduct(v.Normal, d)).GetSafeNormal();
            if (d.IsNearlyZero()) {
                d = FVector::CrossProduct(FMath::Abs(v.Normal.Z) > .95 ? FVector::ForwardVector : FVector::UpVector, v.Normal).GetSafeNormal();
            }
        }
        Complete(Target, section);
        Target->SetVisibility(true);
    }

    // 专用于挂载 M_Land 的不透明苔石（ForestRock）网格上传器（严格清零 Alpha 杜绝触发自发光）
    static void UploadOpaque(UProceduralMeshComponent* Target, const ain::people::Mesh& Body) {
        if (Body.vertices.empty() || Body.indices.empty()) { Target->SetVisibility(false); return; }
        FProcMeshSection section;
        section.bEnableCollision = false;
        auto& verts = section.ProcVertexBuffer;
        auto& tris = section.ProcIndexBuffer;
        verts.Reserve(int(Body.vertices.size()));
        tris.Reserve(int(Body.indices.size()));
        for (const auto& v : Body.vertices) {
            FProcMeshVertex a;
            a.Position = FieldCM(v.position);
            a.Normal = FieldCM(v.normal).GetSafeNormal();
            FColor rgb{uint8(v.color >> 16), uint8(v.color >> 8), uint8(v.color), 255};
            a.Color = FLinearColor::FromSRGBColor(rgb).ToFColor(false);
            a.Color.A = 0;
            a.UV0 = FVector2D(v.u, v.v);
            a.UV1 = FVector2D(double(v.rough), double(v.metal));
            a.Tangent = FProcMeshTangent(FVector::ZeroVector, false);
            section.SectionLocalBox += a.Position;
            verts.Add(a);
        }
        for (size_t i = 0; i + 2 < Body.indices.size(); i += 3) {
            const auto x = Body.indices[i], y = Body.indices[i + 1], z = Body.indices[i + 2];
            auto& a = verts[x];
            auto& b = verts[y];
            auto& c = verts[z];
            auto ab = b.Position - a.Position, ac = c.Position - a.Position;
            auto n = FVector::CrossProduct(ac, ab);
            if (n.SizeSquared() < 1.e-16) continue;
            bool reverse = FVector::DotProduct(n, a.Normal + b.Normal + c.Normal) < 0.;
            tris.Add(x);
            tris.Add(reverse ? z : y);
            tris.Add(reverse ? y : z);
            auto s = b.UV0 - a.UV0, t = c.UV0 - a.UV0;
            double det = s.X * t.Y - s.Y * t.X;
            const auto dir = FMath::Abs(det) > 1.e-13 ? ((ab * t.Y - ac * s.Y) * (det < 0 ? -1. : 1.)).GetSafeNormal() : ab.GetSafeNormal();
            for (auto* v : {&a, &b, &c}) {
                v->Tangent.TangentX += dir;
                v->Tangent.bFlipTangentY = reverse ? (det < 0) : (det > 0);
            }
        }
        for (auto& v : verts) {
            auto& d = v.Tangent.TangentX;
            d = (d - v.Normal * FVector::DotProduct(v.Normal, d)).GetSafeNormal();
            if (d.IsNearlyZero()) {
                d = FVector::CrossProduct(FMath::Abs(v.Normal.Z) > .95 ? FVector::ForwardVector : FVector::UpVector, v.Normal).GetSafeNormal();
            }
        }
        Complete(Target, section);
        Target->SetVisibility(true);
    }

    // 供 DreamLighting.inl 联动控制：显隐旧 2D 天空壳，释放真实 SkyAtmosphere 与 VolumetricCloud
    void SetSkyShellVisible(bool bVisible) {
        if (SkyShell) SkyShell->SetVisibility(bVisible);
    }

    // 仅当 RealTrees.bin 与 M_RealTree 同时就绪时，把 5 类乔木与灌木整体切至真 3D 管线；否则安全回退旧 Grove.bin
    bool UseRealTree(int species) const {
        return HasRealTrees && RealLeaf.IsValid() && ain::plants::RealTreeLibrary::handlesSpecies(species);
    }

    // 供 DreamLighting.inl 联动控制：同步驱动萤火、落樱、荧光蕈与水体情绪
    void SetDreamAmbience(float FireflyGlow, float PetalGlow, float TimeMood) {
        if (Firefly) {
            Firefly->SetScalarParameterValue(TEXT("FireflyGlow"), FireflyGlow);
            Firefly->SetScalarParameterValue(TEXT("PetalGlow"), PetalGlow);
        }
        const float twilight = (TimeMood > 2.5f) ? 1.0f : FMath::Clamp(FireflyGlow * 0.25f, 0.08f, 0.45f);
        if (Leaf) {
            Leaf->SetScalarParameterValue(TEXT("TwilightGlow"), twilight);
            Leaf->SetScalarParameterValue(TEXT("TimeMood"), TimeMood);
        }
        // 与 M_Grove 同步刷新真 3D 树木材质参数，保证黄昏与正午全场景植被光影节奏一致
        if (RealLeaf) {
            RealLeaf->SetScalarParameterValue(TEXT("TwilightGlow"), twilight);
            RealLeaf->SetScalarParameterValue(TEXT("TimeMood"), TimeMood);
        }
        if (Water) {
            Water->SetScalarParameterValue(TEXT("TimeMood"), TimeMood);
        }
    }

    // 开拍前沿世界坐标航点预加载植被，并固定已生成的地块。
    void PreloadAllAndLock(const std::vector<ain::V>& Waypoints, double MarginM = 115.0) {
        if (Waypoints.empty()) return;
        if (Waypoints.size() == 1) {
            PreloadCorridor(Waypoints[0], Waypoints[0], MarginM);
            return;
        }
        for (size_t i = 0; i + 1 < Waypoints.size(); ++i) {
            PreloadCorridor(Waypoints[i], Waypoints[i + 1], MarginM);
        }
        bFreezeSettled = true;
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
        FlushR8Trees();
        if (HasR8Trees) {
            UE_LOG(LogTemp, Display, TEXT("SAO_R8_HISM_STATS total=%d Broadleaf=%d Sakura=%d Golden=%d Conifer=%d Shrub=%d Ginkgo=%d Maple=%d"),
                   R8TotalInstances,
                   R8Trees[0].InstanceCount, R8Trees[1].InstanceCount, R8Trees[2].InstanceCount,
                   R8Trees[3].InstanceCount, R8Trees[4].InstanceCount, R8Trees[5].InstanceCount,
                   R8Trees[6].InstanceCount);
        }
#endif
    }

    bool EntryActive = false;
    void EntryWave(const field::EntryReveal& entry,bool active){
        EntryActive=active;
        if(HoloGrid){
            HoloGrid->SetScalarParameterValue(TEXT("FootEntry"),active?1.f:0.f);
            HoloGrid->SetScalarParameterValue(TEXT("GridScaleCm"),active?72.f:320.f);
        }
        SetMaterializeWave(active,entry.atFoot,float(entry.radius()),float(entry.width()),active?.81f:0.f);
    }

    // 辅助：依据当前扫描波前裁决单个 64m 区块的精确三态显隐
    void ApplyWaveToSector(FSectorRecord& sec) {
        auto* main = sec.SectorComp.IsValid() ? sec.SectorComp.Get() : sec.MainComp.Get();
        auto* holo = sec.HoloComp.Get();
        if (!main) return;
        if (!bWaveActive) {
            if (sec.SolidSection >= 0) main->SetMeshSectionVisible(sec.SolidSection, true);
            if (sec.WaterSection >= 0) main->SetMeshSectionVisible(sec.WaterSection, true);
            main->SetVisibility(true);
            if (holo) {
                if (sec.HoloSection >= 0) holo->SetMeshSectionVisible(sec.HoloSection, false);
                holo->SetVisibility(false);
            }
            sec.State = ESectionState::Settled;
            return;
        }
        // 按区块包围球半径 sec.RadiusM 做保守三态裁决（根治 #56 扫描波峰后方出现 25m 天蓝虚空断层）：
        // 只要波前边缘触及该块，立刻提前打开 Solid/Water 并保持 Holo 覆盖，由 M_HoloGrid 逐像素无缝揭幕！
        auto delta = sec.CenterLocal - WaveOriginLocal;
        // M_HoloGrid gives height a 0.32 weight. Preserve opaque depth ahead
        // of the crest so Compositor Services can cut on the actual surface.
        if(EntryActive)delta.z *= .32;
        const double distM = ain::length(delta);
        const double guard = double(WaveWidthM);
        if (distM + sec.RadiusM < double(WaveRadiusM) - guard) {
            // 整块已完全位于波后：永久稳态实景显示，全息线框彻底退场
            if (sec.SolidSection >= 0) main->SetMeshSectionVisible(sec.SolidSection, true);
            if (sec.WaterSection >= 0) main->SetMeshSectionVisible(sec.WaterSection, true);
            main->SetVisibility(true);
            if (holo) {
                if (sec.HoloSection >= 0) holo->SetMeshSectionVisible(sec.HoloSection, false);
                holo->SetVisibility(false);
            }
            sec.State = ESectionState::Settled;
        } else if (distM - sec.RadiusM > double(WaveRadiusM) + guard) {
            if(EntryActive){
                main->SetVisibility(true);
                if(holo)holo->SetVisibility(false);
                sec.State=ESectionState::Wireframe;
                return;
            }
            // 整块尚未触及波前：隐藏实景，呈现清晰统一的《起始之城》青蓝全息线框占位
            if (sec.SolidSection >= 0) main->SetMeshSectionVisible(sec.SolidSection, false);
            if (sec.WaterSection >= 0) main->SetMeshSectionVisible(sec.WaterSection, false);
            main->SetVisibility(false);
            if (holo) {
                if (sec.HoloSection >= 0) holo->SetMeshSectionVisible(sec.HoloSection, true);
                holo->SetVisibility(true);
            }
            sec.State = ESectionState::Wireframe;
        } else {
            // 波前正在扫过该块：Solid/Water 与 Holo 同时启用，杜绝近角透明后露出虚空破洞！
            if (sec.SolidSection >= 0) main->SetMeshSectionVisible(sec.SolidSection, true);
            if (sec.WaterSection >= 0) main->SetMeshSectionVisible(sec.WaterSection, true);
            main->SetVisibility(true);
            if (holo) {
                if (sec.HoloSection >= 0) holo->SetMeshSectionVisible(sec.HoloSection, true);
                holo->SetVisibility(true);
            }
            sec.State = ESectionState::Materializing;
        }
    }

    // 辅助：依据同一波前裁决单个植被 Patch 的三态显隐（绝不重建网格！）
    void ApplyWaveToPatch(Patch& p) {
        if (!p.mesh) return;
        if (!bWaveActive) {
            p.mesh->SetVisibility(true);
            p.state = ESectionState::Settled;
            return;
        }
        const double distM = ain::length(p.centre - WaveOriginLocal);
        if (distM <= double(WaveRadiusM)) {
            p.mesh->SetVisibility(true);
            p.state = ESectionState::Settled;
        } else {
            p.mesh->SetVisibility(false);
            p.state = ESectionState::Wireframe;
        }
    }

    // 辅助：将 5 组地标 3D 爬山虎/悬垂藤帘严格注册进《起始之城》三态波前裁决；
    // 未扫到的地标藤蔓保持隐身绝不提前悬空漏在全息线框外，扫波到达后随地标永久 SETTLED 锁死。
    void ApplyWaveToVine(FVinePart& vp) {
        if (!vp.mesh) return;
        if (!bWaveActive) {
            vp.mesh->SetVisibility(true);
            vp.state = ESectionState::Settled;
            return;
        }
        const double distM = ain::length(vp.center - WaveOriginLocal);
        if (distM <= double(WaveRadiusM)) {
            vp.mesh->SetVisibility(true);
            vp.state = ESectionState::Settled;
        } else {
            vp.mesh->SetVisibility(false);
            vp.state = ESectionState::Wireframe;
        }
    }

    // R4 核心接口：统一驱动《起始之城》全息线框与一次性具现化扫描波前
    void SetMaterializeWave(bool bActive, ain::V WorldOrigin, float RadiusM, float BandWidthM, float GridOpacity = 1.0f) {
        bWaveActive = bActive;
        WaveOriginLocal = WorldOrigin - ain::play::origin;
        WaveRadiusM = RadiusM;
        WaveWidthM = FMath::Max(BandWidthM, EntryActive ? .06f : 2.0f);
        WaveGridOpacity = FMath::Clamp(GridOpacity, 0.0f, 1.0f);

        if (HoloGrid) {
            const FVector originCM = FieldCM(WaveOriginLocal);
            HoloGrid->SetVectorParameterValue(TEXT("WaveOrigin"), FLinearColor(originCM.X, originCM.Y, originCM.Z, 0.f));
            HoloGrid->SetScalarParameterValue(TEXT("WaveRadius"), bActive ? RadiusM * 100.f : 1.0e7f);
            HoloGrid->SetScalarParameterValue(TEXT("WaveWidth"), WaveWidthM * 100.f);
            HoloGrid->SetScalarParameterValue(TEXT("GridMode"), bActive ? 1.0f : 2.0f);
            HoloGrid->SetScalarParameterValue(TEXT("GridOpacity"), bActive ? WaveGridOpacity : 0.0f);
        }
        UpdateMaterializeStates();
    }

    // 同步清理已卸载页面的全息宿主，并按波前更新全图区块与植被显隐
    void UpdateMaterializeStates() {
        for (int32 i = HoloHosts.Num() - 1; i >= 0; --i) {
            if (!HoloHosts[i].MainComp.IsValid()) {
                for (auto& ch : HoloHosts[i].Children) {
                    if (auto* c = ch.Get()) c->DestroyComponent();
                }
                HoloHosts.RemoveAtSwap(i);
            }
        }
        for (int32 i = Sectors.Num() - 1; i >= 0; --i) {
            if (!Sectors[i].MainComp.IsValid()) {
                Sectors.RemoveAtSwap(i);
                continue;
            }
            ApplyWaveToSector(Sectors[i]);
        }
        for (Patch& p : Patches) {
            if (p.mesh) ApplyWaveToPatch(p);
        }
        for (FVinePart& vp : VineParts) {
            if (vp.mesh) ApplyWaveToVine(vp);
        }
    }

    // 按 Vines.bin 中每个地标 Part 构建独立 UProceduralMeshComponent 挂 M_RealTree，
    // 复用同一张 T_RealCanopy (4x2) 图集与零闪烁三态波前裁决，避免新增材质采样器。
    void BuildVines() {
        if (!HasVines || !RealLeaf.IsValid() || !Scene) return;
        VineParts.Empty();
        for (size_t pi = 0; pi < Vines.parts.size(); ++pi) {
            const auto& part = Vines.parts[pi];
            if (part.verts.empty() || part.indices.empty()) continue;
            ain::people::Mesh geo;
            Vines.buildPartMesh(pi, geo);
            if (geo.vertices.empty() || geo.indices.empty()) continue;
            auto* comp = FieldMesh(Scene, RealLeaf.Get(), true);
            UploadFoliage(comp, geo);
            FVinePart vp;
            vp.mesh = comp;
            vp.center = part.center;
            vp.radius = part.radius;
            ApplyWaveToVine(vp);
            VineParts.Add(vp);
        }
    }

    // 在 L1~L7 梦幻地标上空构建纯 GPU 顶点动画的 3D 萤火虫、落樱花瓣与森林灵尘云团
    void BuildFireflyClouds() {
        if (!Firefly || !Scene) return;
        auto hash01 = [](uint32_t s) -> double {
            s = (s ^ 61u) ^ (s >> 16);
            s *= 9u;
            s = s ^ (s >> 4);
            s *= 0x27d4eb2du;
            s = s ^ (s >> 15);
            return double(s & 0xFFFFFFu) / double(0x1000000u);
        };

        struct CloudBuilder {
            FProcMeshSection section;
            void addParticle(ain::V worldPos, float sizeCM, float phaseRad, float kind, float driftCM, FLinearColor col) {
                const FVector center = FieldCM(worldPos - ain::play::origin);
                const FColor vc = col.ToFColor(false);
                const uint32_t base = uint32_t(section.ProcVertexBuffer.Num());
                const FVector2D uvs[4] = {{0., 0.}, {1., 0.}, {1., 1.}, {0., 1.}};
                for (int i = 0; i < 4; ++i) {
                    FProcMeshVertex v;
                    v.Position = center;
                    v.Normal = FVector::UpVector;
                    v.Tangent = FProcMeshTangent(FVector::ForwardVector, false);
                    v.Color = vc;
                    v.UV0 = uvs[i];
                    v.UV1 = FVector2D(sizeCM, phaseRad);
                    v.UV2 = FVector2D(kind, driftCM);
                    section.ProcVertexBuffer.Add(v);
                }
                section.ProcIndexBuffer.Add(base + 0);
                section.ProcIndexBuffer.Add(base + 1);
                section.ProcIndexBuffer.Add(base + 2);
                section.ProcIndexBuffer.Add(base + 0);
                section.ProcIndexBuffer.Add(base + 2);
                section.ProcIndexBuffer.Add(base + 3);
                const FVector pad(650., 650., 650.);
                section.SectionLocalBox += (center - pad);
                section.SectionLocalBox += (center + pad);
            }
            UProceduralMeshComponent* commit(AActor* owner, UMaterialInterface* mat) {
                if (section.ProcIndexBuffer.IsEmpty()) return nullptr;
                section.bEnableCollision = false;
                auto* comp = FieldMesh(owner, mat, false);
                comp->SetTranslucentSortPriority(4);
                Complete(comp, section);
                return comp;
            }
        };

        uint32_t seed = 91001u;
        auto next01 = [&]() { return hash01(seed++); };

        // 云团 1：L1 樱金古道拱廊 & L7 星辉萤火秘境（y ∈ [-3170, -2790]）
        {
            CloudBuilder cb;
            for (int i = 0; i < 420; ++i) {
                const double y = -3165.0 + next01() * 375.0;
                const double lat = (next01() - 0.5) * 34.0;
                const double x = ain::land::axis(y) + lat;
                const double gz = ain::land::field(x, y);
                const double rKind = next01();
                const float phase = float(next01() * 6.2831853);
                if (rKind < 0.46) {
                    const double z = gz + 1.0 + next01() * 6.8;
                    const bool cyan = next01() > 0.70;
                    const FLinearColor col = cyan ? FLinearColor(0.32f, 0.90f, 1.0f, 1.f)
                                                  : FLinearColor(1.0f, 0.80f, 0.28f, 1.f);
                    cb.addParticle({x, y, z}, 6.0f + float(next01() * 5.8), phase, 0.0f,
                                   140.f + float(next01() * 155.0), col);
                } else if (rKind < 0.84) {
                    const double z = gz + 5.8 + next01() * 5.2;
                    const bool pearl = next01() > 0.65;
                    const FLinearColor col = pearl ? FLinearColor(1.0f, 0.88f, 0.94f, 1.f)
                                                   : FLinearColor(1.0f, 0.60f, 0.80f, 1.f);
                    cb.addParticle({x, y, z}, 5.5f + float(next01() * 4.2), phase, 1.0f,
                                   220.f + float(next01() * 130.0), col);
                } else {
                    const double z = gz + 2.0 + next01() * 9.5;
                    cb.addParticle({x, y, z}, 4.5f + float(next01() * 3.8), phase, 2.0f,
                                   170.f + float(next01() * 130.0), FLinearColor(1.0f, 0.90f, 0.56f, 1.f));
                }
            }
            if (auto* c = cb.commit(Scene, Firefly.Get())) FireflyClouds.Add(c);
        }

        // 云团 2：L2 星落青石拱桥、L3 星落大瀑布碧潭与 L4 翡翠花海湖湾
        {
            CloudBuilder cb;
            for (int i = 0; i < 420; ++i) {
                const bool lakeBay = (i >= 220);
                double x, y, gz;
                if (!lakeBay) {
                    x = -78.0 + next01() * 298.0;
                    y = -2905.0 + next01() * 125.0;
                    const auto rq = ain::land::riverQuery(x, y);
                    const double fg = ain::land::field(x, y);
                    gz = (rq.dist < rq.halfWidth + 2.0) ? std::max(fg, rq.waterZ) : fg;
                } else {
                    x = 200.0 + next01() * 220.0;
                    y = -2815.0 + next01() * 230.0;
                    gz = std::max(ain::land::field(x, y), 3.0);
                }
                const double rKind = next01();
                const float phase = float(next01() * 6.2831853);
                if (rKind < 0.42) {
                    const double z = gz + 0.9 + next01() * 5.8;
                    const bool aqua = next01() > 0.58;
                    const FLinearColor col = aqua ? FLinearColor(0.35f, 0.96f, 0.88f, 1.f)
                                                  : FLinearColor(1.0f, 0.82f, 0.34f, 1.f);
                    cb.addParticle({x, y, z}, 6.0f + float(next01() * 5.5), phase, 0.0f,
                                   145.f + float(next01() * 150.0), col);
                } else if (rKind < 0.72) {
                    const double z = gz + 4.8 + next01() * 6.5;
                    cb.addParticle({x, y, z}, 5.5f + float(next01() * 4.2), phase, 1.0f,
                                   230.f + float(next01() * 130.0), FLinearColor(1.0f, 0.68f, 0.85f, 1.f));
                } else {
                    const double z = gz + 1.5 + next01() * 10.0;
                    const FLinearColor col = (!lakeBay && x < -10.0)
                        ? FLinearColor(0.70f, 0.96f, 1.0f, 1.f)
                        : FLinearColor(1.0f, 0.92f, 0.62f, 1.f);
                    cb.addParticle({x, y, z}, 4.8f + float(next01() * 4.2), phase, 2.0f,
                                   180.f + float(next01() * 150.0), col);
                }
            }
            if (auto* c = cb.commit(Scene, Firefly.Get())) FireflyClouds.Add(c);
        }

        // 云团 3：L5 天穹巨石拱门与 L6 浮空晶石群岛奇观
        {
            CloudBuilder cb;
            const ain::V anchors[] = {
                {-145.0, 520.0, 44.0},
                {-240.0, 660.0, 74.0},
                { -80.0, 720.0, 64.0},
                {-190.0, 410.0, 58.0},
                { -95.0, -2890.0, 52.0}
            };
            for (int a = 0; a < 5; ++a) {
                const ain::V c = anchors[a];
                const int n = (a == 0 || a == 1) ? 72 : 44;
                for (int i = 0; i < n; ++i) {
                    const double ang = next01() * 6.2831853;
                    const double rad = 6.0 + next01() * (a == 0 ? 46.0 : 32.0);
                    const double dz = (next01() - 0.35) * 20.0;
                    const ain::V pos{c.x + std::cos(ang) * rad, c.y + std::sin(ang) * rad, std::min(85.0, c.z + dz)};
                    const float phase = float(next01() * 6.2831853);
                    const double rKind = next01();
                    if (rKind < 0.35) {
                        cb.addParticle(pos, 6.5f + float(next01() * 4.8), phase, 1.0f,
                                       250.f + float(next01() * 150.0), FLinearColor(1.0f, 0.72f, 0.88f, 1.f));
                    } else {
                        const bool crystal = next01() > 0.45;
                        const FLinearColor col = crystal ? FLinearColor(0.42f, 0.90f, 1.0f, 1.f)
                                                         : FLinearColor(1.0f, 0.88f, 0.48f, 1.f);
                        cb.addParticle(pos, 7.5f + float(next01() * 6.5), phase, 2.0f,
                                       210.f + float(next01() * 170.0), col);
                    }
                }
            }
            if (auto* c = cb.commit(Scene, Firefly.Get())) FireflyClouds.Add(c);
        }
    }

    // 构建指定植被 Patch 网格（统一按传入 detail 一次性锁定，严禁二次切换重建）
    void BuildPatchOnce(Patch& p, int detail) {
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
        // R8 Phase 2：7 个树种直接写入对应共享 HISM，避免 UProceduralMeshComponent 纸片深拷贝
        if (UseR8HISM(p.kind)) {
            if (p.detail > 0) return;
            const int32 slot = R8SlotForSpecies(p.kind);
            auto& pair = R8Trees[slot];
            for (const auto& site : p.instances) {
                if (!(site.height > 0.0)) continue;
                const float scale = float(std::max(0.05, site.height / pair.BoundsHeightM));
                const float yawDeg = float(FMath::RadiansToDegrees(site.yaw));
                const FTransform xform(FRotator(0.f, yawDeg, 0.f), FieldCM(site.position), FVector(scale));
                // 基于坐标与元数据生成确定性 [0.15, 0.85] 个体色相偏移供材质读取
                const double h = std::sin(site.position.x * 12.9898 + site.position.y * 78.233 + double(site.meta) * 0.37) * 43758.5453;
                const float tint = float(0.15 + 0.70 * (h - std::floor(h)));
                const int32 idxT = pair.Trunk->AddInstance(xform);
                const int32 idxL = pair.Leaves->AddInstance(xform);
                pair.Trunk->SetCustomDataValue(idxT, 0, tint, false);
                pair.Leaves->SetCustomDataValue(idxL, 0, tint, false);
                pair.InstanceCount++;
                R8TotalInstances++;
                pair.bDirty = true;
            }
            p.detail = detail;
            p.state = ESectionState::Settled;
            return;
        }
#endif
        const bool isOpaque = (p.kind == ain::plants::ForestRock);
        const bool useReal = UseRealTree(p.kind);
        const bool castShadow = (p.kind != ain::plants::MeadowGrass &&
                                 p.kind != ain::plants::Wildflower &&
                                 p.kind != ain::plants::WaterLily &&
                                 p.kind != ain::plants::GlowFlora);
        ain::people::Mesh geometry;
        for (const auto& site : p.instances) {
            if (isOpaque) {
                Grove.addOpaque(geometry, site.species, site.position, site.height, site.yaw, detail == 2, site.meta);
            } else if (useReal) {
                // RealTrees.bin 就绪时 5 类乔木与灌木一律走真 3D 骨架 + M_RealTree，绝不再混入旧 4 分体树
                RealTrees.addRealTree(geometry, site.species, site.position, site.height, site.yaw, detail == 2, site.meta);
            } else {
                Grove.add(geometry, site.species, site.position, site.height, site.yaw, detail == 2, site.meta);
            }
        }
        UMaterialInterface* mat = isOpaque ? Ground.Get() : (useReal ? RealLeaf.Get() : Leaf.Get());
        if (!p.mesh) p.mesh = FieldMesh(Scene, mat, castShadow);
        if (isOpaque) UploadOpaque(p.mesh, geometry);
        else UploadFoliage(p.mesh, geometry);
        p.detail = detail;
        ApplyWaveToPatch(p);
    }

    // 预构建给定世界线段/走廊上的全部植被并锁死为稳态（供 dream_* 录屏零 Pop-in 调用）
    void PreloadCorridor(ain::V WorldA, ain::V WorldB, double MarginM = 110.0) {
        using namespace ain::plants;
        const ain::V a = WorldA - ain::play::origin;
        const ain::V b = WorldB - ain::play::origin;
        const ain::V ab = b - a;
        const double lenSq = ain::dot(ab, ab);
        for (Patch& p : Patches) {
            if (p.detail > 0) continue;
            const double t = lenSq > 1e-4 ? std::clamp(ain::dot(p.centre - a, ab) / lenSq, 0.0, 1.0) : 0.0;
            const ain::V closest = a + ab * t;
            const double d = ain::length(p.centre - closest) - p.radius;
            double maxR = MarginM;
            double det2R = 72.0;
            switch (p.kind) {
                // 新版真 3D 逐叶 LOD0 单株约 9,054~13,824 三角面（1.1~2.2 万顶点），UProceduralMeshComponent
                // 为无实例化深拷贝；按 45m/26m 收紧 LOD0 半径既保证近中景主角树 100% 为真 3D 独立叶片，
                // 又避免 160m 走廊爆出千万级三角面击穿 18GB 统一内存与 VSM 非 Nanite 标记队列。
                case SakuraTree:
                case GoldenTree:
                case GinkgoTree:
                case MapleTree: maxR = FMath::Max(MarginM, 2050.0); det2R = 45.0; break;
                case Broadleaf:
                case Conifer: maxR = FMath::Max(MarginM, 1950.0); det2R = 45.0; break;
                case UnderstoryShrub: maxR = FMath::Max(MarginM, 420.0); det2R = 26.0; break;
                case WetlandReed: maxR = FMath::Max(MarginM, 260.0); det2R = 95.0; break;
                case WaterLily: maxR = FMath::Max(MarginM, 220.0); det2R = 105.0; break;
                case ForestRock: maxR = FMath::Max(MarginM, 260.0); det2R = 85.0; break;
                case GlowFlora: maxR = FMath::Max(MarginM, 175.0); det2R = 90.0; break;
                case Wildflower: maxR = FMath::Max(MarginM, 170.0); det2R = 80.0; break;
                case MeadowGrass:
                default: maxR = FMath::Max(MarginM, 140.0); det2R = 68.0; break;
            }
            if (d <= maxR) {
                BuildPatchOnce(p, d < det2R ? 2 : 1);
            }
        }
        bFreezeSettled = true;
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
        FlushR8Trees();
#endif
    }

    bool Open(AActor* Owner) {
        Scene = Owner;
        Flame.Open(Owner);
        Ground.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_Land.M_Land")));
        auto* leafMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_Grove.M_Grove"));
#if !AINCRAD_VISIONOS
        auto* wet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Water/M_DreamWater.M_DreamWater"));
        if (!wet) wet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/M_ShallowWater.M_ShallowWater"));
#else
        auto* wet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/M_ShallowWater.M_ShallowWater"));
#endif
        if (!Ground || !leafMat || !wet) return false;
        Leaf.Reset(UMaterialInstanceDynamic::Create(leafMat, Owner));
        Leaf->SetScalarParameterValue(TEXT("WindStrength"), 1.0f);
        Leaf->SetVectorParameterValue(TEXT("WindDir"), FLinearColor(0.82f, 0.57f, 0.f, 0.f));
        Leaf->SetScalarParameterValue(TEXT("TwilightGlow"), 0.25f);
        Leaf->SetScalarParameterValue(TEXT("TimeMood"), 1.0f);
        // 加载真 3D 树木主材质（VisionOS 未打包该资产时允许置空并自动回退至 M_Grove）
        if (auto* realTreeMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_RealTree.M_RealTree"))) {
            RealLeaf.Reset(UMaterialInstanceDynamic::Create(realTreeMat, Owner));
            RealLeaf->SetScalarParameterValue(TEXT("WindStrength"), 1.0f);
            RealLeaf->SetVectorParameterValue(TEXT("WindDir"), FLinearColor(0.82f, 0.57f, 0.f, 0.f));
            RealLeaf->SetScalarParameterValue(TEXT("TwilightGlow"), 0.25f);
            RealLeaf->SetScalarParameterValue(TEXT("TimeMood"), 1.0f);
        }
        Water.Reset(UMaterialInstanceDynamic::Create(wet, Owner));
        if (auto* holoMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Atmosphere/M_HoloGrid.M_HoloGrid"))) {
            HoloGrid.Reset(UMaterialInstanceDynamic::Create(holoMat, Owner));
            HoloGrid->SetScalarParameterValue(TEXT("GridMode"), 2.0f);
            HoloGrid->SetScalarParameterValue(TEXT("WaveRadius"), 1.0e7f);
            HoloGrid->SetScalarParameterValue(TEXT("WaveWidth"), 2800.f);
            HoloGrid->SetScalarParameterValue(TEXT("GridOpacity"), 0.0f);
        }
        if (auto* ffMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_Firefly.M_Firefly"))) {
            Firefly.Reset(UMaterialInstanceDynamic::Create(ffMat, Owner));
            Firefly->SetScalarParameterValue(TEXT("FireflyGlow"), 1.0f);
            Firefly->SetScalarParameterValue(TEXT("PetalGlow"), 1.4f);
            Firefly->SetVectorParameterValue(TEXT("WindDir"), FLinearColor(0.82f, 0.57f, 0.f, 0.f));
            BuildFireflyClouds();
        }
        if (auto* layer = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Magic/M_Facet.M_Facet"))) {
            Facet.Reset(UMaterialInstanceDynamic::Create(layer, Owner));
            Mist = FieldMesh(Scene, Facet.Get(), false);
            Mist->SetVisibility(false);
            Mist->SetTranslucentSortPriority(1);
        }
        auto* clear = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_Day.M_Day"));
        if (clear) {
            Sky.Reset(UMaterialInstanceDynamic::Create(clear, Owner));
#if !AINCRAD_VISIONOS
            field::Model geo;
            geo.ball({}, {3420., 3420., 3420.}, field::shade(field::dye::Blue), 36, 20);
            FProcMeshSection dome;
            for (auto& part : geo.w.parts) for (auto& t : part.tris) Triangle(dome, t, field::dye::Blue);
            SkyShell = FieldMesh(Scene, Sky.Get(), false);
            Complete(SkyShell, dome);
            SkyShell->SetVisibility(false);
#endif
        }
        auto read = [](const char* name, auto& object) {
#if AINCRAD_VISIONOS
            std::vector<uint8_t> bytes;
            return field::readCharacter(name, bytes) && object.load(bytes.data(), bytes.size());
#else
            bool streamAsset = (FCStringAnsi::Strcmp(name, "Plants") == 0) ||
                               (FCStringAnsi::Strcmp(name, "Vines") == 0);
            const auto file = FPaths::Combine(FPaths::ProjectDir(), streamAsset ? TEXT("LocalProof/Stream") : TEXT("Art/People"),
                                              FString(UTF8_TO_TCHAR(name)) + TEXT(".bin"));
            TArray<uint8> bytes;
            return FFileHelper::LoadFileToArray(bytes, *file) && object.load(bytes.GetData(), bytes.Num());
#endif
        };
        if (!read("Grove", Grove) || !read("Plants", Sites)) return false;
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
        InitR8Trees(Owner);
#endif
        // 优先加载真 3D 树木骨架 RealTrees.bin；若在 VisionOS 未打包或文件缺失则自动回退 Grove.bin
        HasRealTrees = read("RealTrees", RealTrees);
        if (!HasRealTrees || !RealLeaf.IsValid()) {
            UE_LOG(LogTemp, Warning, TEXT("SAO_GROVE RealTrees fallback active (bin=%d mat=%d)"),
                   HasRealTrees ? 1 : 0, RealLeaf.IsValid() ? 1 : 0);
        }
        // 可选加载 3D 贴岩爬山虎/垂藤 Vines.bin（缺失时仅提示警告，绝不阻断场景运行）
        HasVines = read("Vines", Vines);
        if (HasVines && RealLeaf.IsValid()) {
            BuildVines();
        } else {
            UE_LOG(LogTemp, Warning, TEXT("SAO_GROVE Vines skipped (bin=%d mat=%d)"),
                   HasVines ? 1 : 0, RealLeaf.IsValid() ? 1 : 0);
        }

        // 清洗 Grove.bin 树干（Part 0/2）内部的共面反向重复三角形，根治树干棋盘花脸
        for (int partIdx : {0, 2}) {
            auto& part = Grove.parts[partIdx];
            auto isBarkVert = [](const ain::plants::Grove::Point& q) {
                return q.u >= 0.49f && q.u <= 0.76f && q.v >= 0.74f;
            };
            auto quantKey = [&](uint32_t ia, uint32_t ib, uint32_t ic) {
                auto q1 = [&](uint32_t idx) {
                    const auto& p = part.points[idx];
                    return FIntVector(FMath::RoundToInt(p.x * 10000.f),
                                      FMath::RoundToInt(p.y * 10000.f),
                                      FMath::RoundToInt(p.z * 10000.f));
                };
                FIntVector ks[3] = {q1(ia), q1(ib), q1(ic)};
                auto lessVec = [](const FIntVector& a, const FIntVector& b) {
                    if (a.X != b.X) return a.X < b.X;
                    if (a.Y != b.Y) return a.Y < b.Y;
                    return a.Z < b.Z;
                };
                if (lessVec(ks[1], ks[0])) std::swap(ks[0], ks[1]);
                if (lessVec(ks[2], ks[1])) std::swap(ks[1], ks[2]);
                if (lessVec(ks[1], ks[0])) std::swap(ks[0], ks[1]);
                return FString::Printf(TEXT("%d_%d_%d|%d_%d_%d|%d_%d_%d"),
                                       ks[0].X, ks[0].Y, ks[0].Z,
                                       ks[1].X, ks[1].Y, ks[1].Z,
                                       ks[2].X, ks[2].Y, ks[2].Z);
            };
            TMap<FString, TPair<size_t, double>> bestBark;
            std::vector<uint32_t> cleaned;
            cleaned.reserve(part.faces.size());
            for (size_t f = 0; f + 2 < part.faces.size(); f += 3) {
                const uint32_t ia = part.faces[f], ib = part.faces[f + 1], ic = part.faces[f + 2];
                const auto& a = part.points[ia];
                const auto& b = part.points[ib];
                const auto& c = part.points[ic];
                if (isBarkVert(a) && isBarkVert(b) && isBarkVert(c)) {
                    const ain::V ab{b.x - a.x, b.y - a.y, b.z - a.z};
                    const ain::V ac{c.x - a.x, c.y - a.y, c.z - a.z};
                    const ain::V ng = ain::unit(ain::cross(ab, ac));
                    const ain::V nr = ain::unit(ain::V{a.nx + b.nx + c.nx, a.ny + b.ny + c.ny, a.nz + b.nz + c.nz});
                    const double score = ain::dot(ng, nr);
                    const FString key = quantKey(ia, ib, ic);
                    auto* existing = bestBark.Find(key);
                    if (!existing) {
                        bestBark.Add(key, TPair<size_t, double>(cleaned.size(), score));
                        cleaned.push_back(ia);
                        cleaned.push_back(ib);
                        cleaned.push_back(ic);
                    } else if (score > existing->Value) {
                        const size_t pos = existing->Key;
                        cleaned[pos + 0] = ia;
                        cleaned[pos + 1] = ib;
                        cleaned[pos + 2] = ic;
                        existing->Value = score;
                    }
                } else {
                    cleaned.push_back(ia);
                    cleaned.push_back(ib);
                    cleaned.push_back(ic);
                }
            }
            part.faces.swap(cleaned);
        }
        Stall = Fixture<UPointLightComponent>(Scene);
        Stall->SetLightColor(FLinearColor(1.f, .685f, .436f));
        Stall->SetCastShadows(false);
        Stall->SetSourceRadius(36.f);
        Stall->SetIntensity(1450.f);
        Stall->SetAttenuationRadius(416.f);
        Stall->SetVisibility(false);

        auto cellSize = [](int species) -> double {
            using namespace ain::plants;
            switch (species) {
                case MeadowGrass: return 10.0;
                case Wildflower: return 11.0;
                case GlowFlora: return 12.0;
                case WetlandReed: return 12.5;
                case WaterLily: return 14.0;
                case UnderstoryShrub: return 16.0;
                case ForestRock: return 20.0;
                case SakuraTree:
                case GoldenTree:
                case GinkgoTree:
                case MapleTree: return 42.0;
                default: return 48.0;
            }
        };
        TMap<FIntVector, int> grid;
        for (auto& site : Sites.items) {
            const double cell = cellSize(site.species);
            const FIntVector key(FMath::FloorToInt(site.position.x / cell),
                                 FMath::FloorToInt(site.position.y / cell),
                                 site.species);
            auto* loc = grid.Find(key);
            if (!loc) {
                grid.Add(key, int(Patches.size()));
                Patches.emplace_back();
                auto& p = Patches.back();
                p.kind = site.species;
                p.centre = {(key.X + .5) * cell, (key.Y + .5) * cell, site.position.z};
                p.radius = cell * .7072;
            }
            auto& bucket = Patches[grid.FindChecked(key)];
            bucket.instances.push_back(site);
            bucket.centre.z += (site.position.z - bucket.centre.z) / double(bucket.instances.size());
        }
        UE_LOG(LogTemp, Display, TEXT("SAO_GROVE instances=%d patches=%d fireflyClouds=%d holoReady=%d realTrees=%d realLeaf=%d realParts=%u vines=%d vineParts=%d"),
               int(Sites.items.size()), int(Patches.size()), FireflyClouds.Num(), HoloGrid ? 1 : 0,
               HasRealTrees ? 1 : 0, RealLeaf.IsValid() ? 1 : 0, RealTrees.loadedPartCount,
               HasVines ? 1 : 0, VineParts.Num());
        return true;
    }

    // 辅助：将源三角形截面按 64m 确定性网格拆分为独立子截面（同时生成外扩 2.5cm 的全息线框截面），
    // 让远端未加载区呈整齐划一的《起始之城》64m 区块线框，扫描波前推进时零整页瞬变！
    static void AppendTriToSection(FProcMeshSection& dst, const FProcMeshVertex& v0,
                                   const FProcMeshVertex& v1, const FProcMeshVertex& v2, float holoOffsetCM = 0.f) {
        const uint32_t base = uint32_t(dst.ProcVertexBuffer.Num());
        for (const FProcMeshVertex* src : {&v0, &v1, &v2}) {
            FProcMeshVertex out = *src;
            if (holoOffsetCM != 0.f) {
                out.Position += out.Normal * holoOffsetCM;
            }
            dst.SectionLocalBox += out.Position;
            dst.ProcVertexBuffer.Add(out);
        }
        dst.ProcIndexBuffer.Add(base + 0);
        dst.ProcIndexBuffer.Add(base + 1);
        dst.ProcIndexBuffer.Add(base + 2);
    }

    UProceduralMeshComponent* Page(bool shadow, const std::vector<field::RegionTri>& faces) {
        auto* component = FieldMesh(Scene, Ground.Get(), shadow);
        FProcMeshSection solid, water, plate;
        TArray<uint8> solidSmooth;
        solid.ProcVertexBuffer.Reserve(int(faces.size()) * 3);
        solid.ProcIndexBuffer.Reserve(int(faces.size()) * 3);
        solidSmooth.Reserve(int(faces.size()) * 3);
        for (const auto& f : faces) {
            bool wet = f.shade == field::dye::Pond;
            const auto& t = f.tri;
            const bool ceiling = std::min({t.a.z, t.b.z, t.c.z}) > 89. &&
                (f.shade == int(ain::Finish::Vault) || f.shade == int(ain::Finish::Hull) ||
                 (f.shade == int(ain::Finish::Limestone) && std::abs(t.a.z + field::origin.z - ain::levelRise) < .006 &&
                  std::abs(t.b.z - t.a.z) + std::abs(t.c.z - t.a.z) < .005));
            const int32 prevVerts = solid.ProcVertexBuffer.Num();
            Triangle(ceiling ? plate : wet ? water : solid, f.tri, f.shade);
            if (!ceiling && !wet) {
                const bool isNatural = (f.shade == int(ain::Finish::Bedrock) ||
                                        f.shade == int(ain::Finish::Meadow) ||
                                        f.shade == int(ain::Finish::Road) ||
                                        f.shade == int(ain::Finish::FieldStone) ||
                                        f.shade == int(ain::Finish::Spring));
                const int32 added = solid.ProcVertexBuffer.Num() - prevVerts;
                for (int32 k = 0; k < added; ++k) solidSmooth.Add(isNatural ? 1 : 0);
            }
        }
        // 第一步：在整页切分前执行自然地貌、崖岩、巨石拱门与浮空岛的共享顶点平滑法线焊接，
        // 确保后续拆分成 64m 区块后边界法线依旧 100% C1 连续无缝！
        if (!solid.ProcIndexBuffer.IsEmpty()) {
            auto& verts = solid.ProcVertexBuffer;
            const auto& idxs = solid.ProcIndexBuffer;
            TMap<FIntVector, TArray<int32>> buckets;
            for (int32 vi = 0; vi < verts.Num(); ++vi) {
                if (!solidSmooth[vi]) continue;
                const FVector& p = verts[vi].Position;
                const FIntVector key(FMath::RoundToInt(p.X * 0.5),
                                     FMath::RoundToInt(p.Y * 0.5),
                                     FMath::RoundToInt(p.Z * 0.5));
                buckets.FindOrAdd(key).Add(vi);
            }
            if (buckets.Num() > 0) {
                TArray<FVector> origNormals;
                origNormals.SetNumUninitialized(verts.Num());
                for (int32 vi = 0; vi < verts.Num(); ++vi) origNormals[vi] = verts[vi].Normal;
                TArray<double> vertWeight;
                vertWeight.Init(1.0, verts.Num());
                for (int32 t = 0; t + 2 < idxs.Num(); t += 3) {
                    const uint32 i0 = idxs[t], i1 = idxs[t + 1], i2 = idxs[t + 2];
                    const double area = FVector::CrossProduct(verts[i1].Position - verts[i0].Position,
                                                              verts[i2].Position - verts[i0].Position).Size();
                    const double w = FMath::Max(1.0, area * 1e-3);
                    vertWeight[i0] = w; vertWeight[i1] = w; vertWeight[i2] = w;
                }
                for (const auto& pair : buckets) {
                    const TArray<int32>& list = pair.Value;
                    if (list.Num() < 2) continue;
                    for (int32 vi : list) {
                        const FVector& baseN = origNormals[vi];
                        FVector acc = baseN * vertWeight[vi];
                        for (int32 vj : list) {
                            if (vj == vi) continue;
                            if (FVector::DotProduct(baseN, origNormals[vj]) > 0.22) {
                                acc += origNormals[vj] * vertWeight[vj];
                            }
                        }
                        const FVector smoothN = acc.GetSafeNormal();
                        if (!smoothN.IsNearlyZero()) {
                            verts[vi].Normal = smoothN;
                            FVector tx = verts[vi].Tangent.TangentX;
                            tx = (tx - smoothN * FVector::DotProduct(smoothN, tx)).GetSafeNormal();
                            if (!tx.IsNearlyZero()) verts[vi].Tangent.TangentX = tx;
                        }
                    }
                }
            }
        }

        // 第二步：保留二层封顶板（若非空则挂在主 component 槽位 0，记录真实索引）
        if (!plate.ProcIndexBuffer.IsEmpty()) {
            plate.bEnableCollision = false;
            component->SetProcMeshSection(0, plate);
            component->SetMaterial(0, Ground.Get());
            component->SetMeshSectionVisible(0, Above);
            UpperPlates.Add({component, 0});
        }

        // 第三步：小页直接用 slot 0/1；大跨度页（>72m）按 64m 网格拆为独立子组件，
        // 为什么改为每个 64m 子区块独立组件（Solid 恒占 slot 0、Water 恒占 slot 1、Holo 恒占 slot 0）：
        // R4 实测发现 UProceduralMeshComponent 跳过空槽 0..2 从 section 3 开始塞截面会导致 UE 5.9
        // 回退绑定默认灰格子 WorldGridMaterial！改为独立子组件恒用 slot 0/1 彻底根治该引擎坑。
        const FBox pageBounds = solid.SectionLocalBox + water.SectionLocalBox;
        const bool wantSplit = HoloGrid.IsValid() && pageBounds.IsValid &&
                               (pageBounds.GetSize().X > 7200.0 || pageBounds.GetSize().Y > 7200.0);

        FPageHoloHost host;
        host.MainComp = component;

        if (!wantSplit) {
            int32 solidSec = -1, waterSec = -1, holoSec = -1;
            UProceduralMeshComponent* targetComp = plate.ProcIndexBuffer.IsEmpty() ? component : nullptr;
            if (!targetComp && (!solid.ProcIndexBuffer.IsEmpty() || !water.ProcIndexBuffer.IsEmpty())) {
                targetComp = FieldMesh(Scene, Ground.Get(), shadow);
                host.Children.Add(targetComp);
            }
            if (!solid.ProcIndexBuffer.IsEmpty() && targetComp) {
                solidSec = 0;
                solid.bEnableCollision = false;
                targetComp->SetProcMeshSection(0, solid);
                targetComp->SetMaterial(0, Ground.Get());
            }
            if (!water.ProcIndexBuffer.IsEmpty() && targetComp) {
                waterSec = solidSec >= 0 ? 1 : 0;
                water.bEnableCollision = false;
                targetComp->SetProcMeshSection(waterSec, water);
                targetComp->SetMaterial(waterSec, Water.Get());
            }
            UProceduralMeshComponent* holoComp = nullptr;
            if (HoloGrid.IsValid() && (!solid.ProcIndexBuffer.IsEmpty() || !water.ProcIndexBuffer.IsEmpty())) {
                FProcMeshSection holoBuf;
                holoBuf.bEnableCollision = false;
                if (!solid.ProcIndexBuffer.IsEmpty()) {
                    const auto& sv = solid.ProcVertexBuffer;
                    const auto& si = solid.ProcIndexBuffer;
                    for (int32 t = 0; t + 2 < si.Num(); t += 3) {
                        AppendTriToSection(holoBuf, sv[si[t]], sv[si[t + 1]], sv[si[t + 2]], 0.5f);
                    }
                }
                if (!water.ProcIndexBuffer.IsEmpty()) {
                    const auto& wv = water.ProcVertexBuffer;
                    const auto& wi = water.ProcIndexBuffer;
                    for (int32 t = 0; t + 2 < wi.Num(); t += 3) {
                        AppendTriToSection(holoBuf, wv[wi[t]], wv[wi[t + 1]], wv[wi[t + 2]], 0.8f);
                    }
                }
                if (!holoBuf.ProcIndexBuffer.IsEmpty()) {
                    holoComp = FieldMesh(Scene, HoloGrid.Get(), false);
                    holoComp->SetTranslucentSortPriority(2);
                    holoComp->SetProcMeshSection(0, holoBuf);
                    holoComp->SetMaterial(0, HoloGrid.Get());
                    holoComp->SetVisibility(bWaveActive);
                    holoSec = 0;
                    host.Children.Add(holoComp);
                }
            }
            if (host.Children.Num() > 0) HoloHosts.Add(host);
            if (pageBounds.IsValid && (solidSec >= 0 || waterSec >= 0) && targetComp) {
                FSectorRecord rec;
                rec.MainComp = component;
                rec.SectorComp = targetComp;
                rec.HoloComp = holoComp;
                rec.SolidSection = solidSec;
                rec.WaterSection = waterSec;
                rec.HoloSection = holoSec;
                rec.CenterLocal = LocalMetres(pageBounds.GetCenter());
                rec.RadiusM = pageBounds.GetExtent().Size() * 0.01;
                ApplyWaveToSector(rec);
                Sectors.Add(rec);
            }
            return component;
        }

        // 大跨度地形/水体页：按 64m（6400cm）网格切分为独立稳态子组件（slot 0=Ground, slot 1=Water）
        struct CellBuf {
            FProcMeshSection Solid, Water, Holo;
            FBox Box{EForceInit::ForceInit};
        };
        TMap<FIntPoint, CellBuf> cells;
        constexpr double cellCM = 6400.0;
        auto scatter = [&](const FProcMeshSection& src, bool isWater) {
            const auto& sv = src.ProcVertexBuffer;
            const auto& si = src.ProcIndexBuffer;
            for (int32 t = 0; t + 2 < si.Num(); t += 3) {
                const auto& v0 = sv[si[t]];
                const auto& v1 = sv[si[t + 1]];
                const auto& v2 = sv[si[t + 2]];
                const FVector c = (v0.Position + v1.Position + v2.Position) / 3.0;
                const FIntPoint key(FMath::FloorToInt(c.X / cellCM), FMath::FloorToInt(c.Y / cellCM));
                CellBuf& cb = cells.FindOrAdd(key);
                AppendTriToSection(isWater ? cb.Water : cb.Solid, v0, v1, v2, 0.f);
                if (HoloGrid.IsValid()) AppendTriToSection(cb.Holo, v0, v1, v2, isWater ? 0.8f : 0.5f);
                cb.Box += v0.Position;
                cb.Box += v1.Position;
                cb.Box += v2.Position;
            }
        };
        if (!solid.ProcIndexBuffer.IsEmpty()) scatter(solid, false);
        if (!water.ProcIndexBuffer.IsEmpty()) scatter(water, true);

        for (auto& pair : cells) {
            CellBuf& cb = pair.Value;
            auto* secComp = FieldMesh(Scene, Ground.Get(), shadow);
            host.Children.Add(secComp);
            FSectorRecord rec;
            rec.MainComp = component;
            rec.SectorComp = secComp;
            if (!cb.Solid.ProcIndexBuffer.IsEmpty()) {
                rec.SolidSection = 0;
                cb.Solid.bEnableCollision = false;
                secComp->SetProcMeshSection(0, cb.Solid);
                secComp->SetMaterial(0, Ground.Get());
            }
            if (!cb.Water.ProcIndexBuffer.IsEmpty()) {
                rec.WaterSection = rec.SolidSection >= 0 ? 1 : 0;
                cb.Water.bEnableCollision = false;
                secComp->SetProcMeshSection(rec.WaterSection, cb.Water);
                secComp->SetMaterial(rec.WaterSection, Water.Get());
            }
            if (HoloGrid.IsValid() && !cb.Holo.ProcIndexBuffer.IsEmpty()) {
                auto* holoComp = FieldMesh(Scene, HoloGrid.Get(), false);
                holoComp->SetTranslucentSortPriority(2);
                cb.Holo.bEnableCollision = false;
                holoComp->SetProcMeshSection(0, cb.Holo);
                holoComp->SetMaterial(0, HoloGrid.Get());
                holoComp->SetVisibility(bWaveActive);
                rec.HoloComp = holoComp;
                rec.HoloSection = 0;
                host.Children.Add(holoComp);
            }
            rec.CenterLocal = LocalMetres(cb.Box.GetCenter());
            rec.RadiusM = cb.Box.GetExtent().Size() * 0.01;
            ApplyWaveToSector(rec);
            Sectors.Add(rec);
        }
        if (host.Children.Num() > 0) HoloHosts.Add(host);
        return component;
    }

    void HideMist() {
        if (!Mist || !WetVisible) return;
        Mist->SetVisibility(false);
        Mist->ClearAllMeshSections();
        WetVisible = false;
    }

    void Display(UProceduralMeshComponent* body, const field::Model& model, const field::Session& state) {
        using namespace field::dye;
        FProcMeshSection solid, thin;
        for (const auto& part : model.w.parts)
            for (const auto& t : part.tris) {
                const int id = int(t.tone);
                Triangle(Mist && id >= Rime && id <= Condensation ? thin : solid, t, id);
            }
        body->SetVisibility(!solid.ProcIndexBuffer.IsEmpty());
        if (!solid.ProcIndexBuffer.IsEmpty()) Complete(body, solid);
        if (thin.ProcIndexBuffer.IsEmpty()) { HideMist(); return; }
        Facet->SetScalarParameterValue(TEXT("ClockSec"), float(std::fmod(state.sim.now, 800.)));
        Facet->SetScalarParameterValue(TEXT("Weather"), float(state.sim.weather.shade()));
        Complete(Mist, thin);
        Mist->SetVisibility(true);
        WetVisible = true;
    }

    void WeatherSky(const field::Session& s, ain::V eye) {
        if (!Sky) return;
        const auto& w = s.sim.weather;
        if (w.active && w.t < 55.) {
            const auto phase = field::storm::sample(w, eye);
            const auto offset = eye - field::storm::cloudCentre(s);
            Sky->SetVectorParameterValue(TEXT("LocalEye"), FLinearColor(offset.x, offset.y, offset.z));
            Sky->SetVectorParameterValue(TEXT("Weather"), FLinearColor(phase.cloud, phase.rain, phase.flash));
            Sky->SetScalarParameterValue(TEXT("PhaseSec"), float(w.t));
            HasClouds = true;
        } else if (HasClouds) {
            Sky->SetVectorParameterValue(TEXT("Weather"), FLinearColor::Black);
            HasClouds = false;
        }
    }

    void Tick(const field::Session& s, ain::V eye, bool film) {
        using namespace ain::play;
        using namespace ain::plants;
        if (Sky) Sky->SetScalarParameterValue(TEXT("TimeSec"), float(std::fmod(s.elapsed, 1200.)));
        if (SkyShell) SkyShell->SetWorldLocation(FieldCM(eye));
        if (film) WeatherSky(s, eye);

        // 驱动 M_Grove、M_RealTree 与 M_Firefly 同步舒缓风场（大幅降低波动频率防视频闪烁）
        const float stormShade = float(s.sim.weather.shade());
        const float gustMod = 1.08f + 0.10f * std::sin(float(s.elapsed) * 0.36f);
        const float dirSwing = 0.10f * std::sin(float(s.elapsed) * 0.14f);
        const float wx = 0.82f * std::cos(dirSwing) - 0.57f * std::sin(dirSwing);
        const float wy = 0.82f * std::sin(dirSwing) + 0.57f * std::cos(dirSwing);
        const float windStrength = (1.0f + 1.50f * stormShade) * gustMod;
        const FLinearColor windDirVec(wx, wy, 0.f, 0.f);
        if (Leaf) {
            Leaf->SetScalarParameterValue(TEXT("WindStrength"), windStrength);
            Leaf->SetVectorParameterValue(TEXT("WindDir"), windDirVec);
        }
        if (RealLeaf) {
            RealLeaf->SetScalarParameterValue(TEXT("WindStrength"), windStrength);
            RealLeaf->SetVectorParameterValue(TEXT("WindDir"), windDirVec);
        }
        if (Firefly) {
            Firefly->SetVectorParameterValue(TEXT("WindDir"), windDirVec);
        }

        const ain::V shops[] = {{71.86, -4788.41, 2.08}, {71.14, -4754.84, 1.46}, {71.97, -4770.91, 2.02}};
        int nearest = -1;
        double best = 8.8;
        for (int k = 0; k < 3; k++) {
            double d = ain::length(eye + origin - shops[k]);
            if (d < best) { nearest = k; best = d; }
        }
        if (nearest != Lantern) {
            Lantern = nearest;
            if (nearest >= 0) {
                Stall->SetWorldLocation(FieldCM(shops[nearest] - origin));
                Stall->SetIntensity(nearest == 1 ? 714.f : 6400.f);
                Stall->SetLightColor(nearest == 1 ? FLinearColor(1.f, .538f, .24f) : FLinearColor(1.f, .832f, .721f));
            }
            Stall->SetVisibility(nearest >= 0);
        }
        if (UpperPlates.Num() > 256) UpperPlates.RemoveAllSwap([](const auto& item) { return !item.Comp.IsValid(); });
        const bool upper = eye.z + origin.z > ain::levelRise - 6.;
        if (Above != upper) {
            Above = upper;
            for (auto& ref : UpperPlates)
                if (auto* component = ref.Comp.Get()) component->SetMeshSectionVisible(ref.Section, upper);
        }
        for (auto it = s.events.rbegin(); it != s.events.rend(); ++it) {
            if (s.elapsed - it->time > 3.2) break;
            if (it->cue == Sound::Splash) {
                const auto p = FieldCM(it->pos);
                Water->SetVectorParameterValue(TEXT("Ripple"), FLinearColor(p.X, p.Y, s.elapsed - it->time, sat(it->level)));
                break;
            }
        }
        Water->SetVectorParameterValue(TEXT("Weather"), FLinearColor(float(s.sim.weather.shade()), 0, 0, 0));

        // 同步清理已卸载页面的全息宿主与 64m 子区块，确保无内存泄漏
        for (int32 i = HoloHosts.Num() - 1; i >= 0; --i) {
            if (!HoloHosts[i].MainComp.IsValid()) {
                for (auto& ch : HoloHosts[i].Children) {
                    if (auto* c = ch.Get()) c->DestroyComponent();
                }
                HoloHosts.RemoveAtSwap(i);
            }
        }
        for (int32 i = Sectors.Num() - 1; i >= 0; --i) {
            if (!Sectors[i].MainComp.IsValid()) Sectors.RemoveAtSwap(i);
        }

        // R4 铁律：彻底消灭 detail 1 <-> 2 视野内原地销毁重建与闪烁！
        // 任何 Patch 一旦首次构建完成（p.detail > 0），严禁在视野内切换细节或重调 UploadFoliage！
        Pending.clear();
        for (Patch& p : Patches) {
            const double d = ain::length(p.centre - eye) - p.radius;
            double far = 0.0, nearRadius = 0.0;
            bool alwaysDetailed = false;
            switch (p.kind) {
                case SakuraTree:
                case GoldenTree:
                case GinkgoTree:
                case MapleTree:
                    far = film ? 2150. : 740.;
                    nearRadius = film ? 45. : 44.;
                    break;
                case Broadleaf:
                case Conifer:
                    far = film ? 2050. : 700.;
                    nearRadius = film ? 45. : 44.;
                    break;
                case UnderstoryShrub:
                    far = film ? 460. : 165.;
                    nearRadius = film ? 26. : 24.;
                    break;
                case WetlandReed:
                    far = film ? 280. : 90.;
                    nearRadius = film ? 100. : 30.;
                    break;
                case WaterLily:
                    far = film ? 240. : 62.;
                    nearRadius = film ? 110. : 30.;
                    break;
                case GlowFlora:
                    far = film ? 180. : 48.;
                    nearRadius = film ? 90. : 26.;
                    break;
                case ForestRock:
                    far = film ? 280. : 96.;
                    nearRadius = film ? 85. : 32.;
                    break;
                case Wildflower:
                    far = film ? 195. : 38.;
                    nearRadius = film ? 85. : 20.;
                    break;
                case MeadowGrass:
                default:
                    far = film ? 155. : 30.;
                    nearRadius = film ? 68. : 18.;
                    alwaysDetailed = (d < nearRadius);
                    break;
            }
            if (p.detail > 0) {
                // 已加载稳态保护：录屏或扫描波激活期间绝不卸载；交互漫游仅在 2.6x 远端彻底卸载
                if (!film && !bWaveActive && !bFreezeSettled && d > far * 2.6) {
                    if (p.mesh) { p.mesh->DestroyComponent(); p.mesh = nullptr; }
                    p.detail = 0;
                    p.state = ESectionState::Unloaded;
                } else if (bWaveActive && p.mesh) {
                    ApplyWaveToPatch(p);
                }
                continue;
            }
            if (d > far) continue;
            const int detail = (alwaysDetailed || d < nearRadius) ? 2 : 1;
            Pending.push_back({&p, d, detail});
        }
        if (bWaveActive) {
            for (FVinePart& vp : VineParts) {
                if (vp.mesh) ApplyWaveToVine(vp);
            }
        }
        if (!film && Pending.size() > 2) {
            std::partial_sort(Pending.begin(), Pending.begin() + 2, Pending.end(),
                [](const Request& a, const Request& b) { return a.distance < b.distance; });
            Pending.resize(2);
        }
        for (const auto& request : Pending) {
            BuildPatchOnce(*request.part, request.detail);
        }
#if !AINCRAD_VISIONOS && PLATFORM_MAC && !UE_BUILD_SHIPPING
        FlushR8Trees();
#endif
    }
};
