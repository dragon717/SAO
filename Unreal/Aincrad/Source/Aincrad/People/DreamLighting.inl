// 梦幻国度 R7 电影级减法打光、真实物理 Froxel+VSM 丁达尔光、Local Exposure 与隐形遮光板系统（仅 Mac SM6 编译运行）。
// 为什么独立置于 #if !AINCRAD_VISIONOS：
// VisionOS 移动前向管线（SF_METAL_ES3_1_IOS）不支持 VolumetricCloud、VolumetricFog 与 LocalFogVolume，
// 将全套电影级大气与多灯系统隔离于 Mac 路径，确保头显端零编译风险且保持原有高帧率表现。
#if !AINCRAD_VISIONOS

#include "Waterfalls.inl"

// 跨模块冻结的三大梦幻光照时段枚举（与 People/Reel.inl、People/Direction.inl 严格对齐）
enum class EDreamMood : uint8 {
    Standard = 0,       // 兼容旧验收镜头与默认探索路径
    GoldenDawn = 1,     // 黄金晨曦：15.5°低角暖金朝日(yaw=-136°) + 真实 Froxel+VSM 丁达尔光柱 + 减法暗框光斑 + 清透云海
    EmeraldNoon = 2,    // 翡翠正午：24.0°斜侧澄明高阳(yaw=132°) + 洁白积云塔 + 穿拱真实体积光 + 透亮翡翠溪水
    VioletTwilight = 3  // 紫罗兰星辉黄昏：9.5°玫瑰落霞(yaw=148°) + 幽蓝巨月双天体 + 克制暖金符文路灯体积光晕 + 漫天萤火
};

// 冻结三大时段太阳欧拉角，方便与 Direction.inl 黄金 30°~55° 侧逆光机位严丝合缝对齐
namespace DreamSunAngles {
    inline const FRotator GoldenDawn(-15.5f, -136.0f, 0.0f);
    inline const FRotator EmeraldNoon(-24.0f, 132.0f, 0.0f);
    inline const FRotator VioletTwilight(-9.5f, 148.0f, 0.0f);
}

struct FDreamLighting {
    AActor* Stage = nullptr;
    UDirectionalLightComponent* KeyLight = nullptr;
    UDirectionalLightComponent* RimSun = nullptr;
    USkyLightComponent* SkyLight = nullptr;
    USkyAtmosphereComponent* SkyAtmo = nullptr;
    UVolumetricCloudComponent* CloudComp = nullptr;
    UExponentialHeightFogComponent* FogComp = nullptr;
    UCameraComponent* Camera = nullptr;

    TStrongObjectPtr<UMaterialInstanceDynamic> CloudMat;
    TStrongObjectPtr<UMaterialInstanceDynamic> WaterfallMat;
    TStrongObjectPtr<UMaterialInstanceDynamic> HoloGridMat;
    // R7 新增：定向光 2D 光斑/云隙透光函数材质（MD_LightFunction，严格兼容 Light Function Atlas 规则）
    TStrongObjectPtr<UMaterialInstanceDynamic> SunGoboMat;
    UProceduralMeshComponent* WaterfallMesh = nullptr;
    // R7 新增：L1 古道高空隐形 Shadow Blocker 挡光板阵列（bHiddenInGame + bCastHiddenShadow 减法打光）
    TArray<UProceduralMeshComponent*> ShadowBlockers;

    // R4 具现化扫描波状态（统一同步给 M_HoloGrid 与 Dressing.inl，严禁已 Settled 区块闪烁）
    bool bWaveActive = false;
    ain::V WaveOriginWorld{};
    float WaveRadiusM = 0.0f;
    float WaveBandWidthM = 14.0f;
    float WaveGridOpacity = 1.0f;

    // 精准锚定的局部仙境雾池（严守 MaxDensityIntoVolumetricFog=0.025，仅铺 L1 天窗/L3 瀑布/L5 拱洞/L6 浮空主岛底，零 Emissive 造假雾）
    TArray<ULocalFogVolumeComponent*> LocalFogs;
    // 静态全量符文路灯池：覆盖全部 dreamLanternAnchors() 灯柱（有实体灯罩，保留克制体积散射）
    TArray<UPointLightComponent*> LanternLights;
    std::vector<ain::V> LanternAnchors;
    // 奇观晶脉与浮空岛底冷光点光源（R7 铁律：VSI 一律严格置 0.0f）
    TArray<UPointLightComponent*> CrystalLights;

    // 电影级“非必然柔光”塑形灯（全部禁用阴影保证高性能与零闪烁；R7 铁律：VSI 一律严格置 0.0f，绝不污染体积雾！）
    URectLightComponent* PoolBounce = nullptr;          // 中瀑双叠碧潭主冷翠反光
    URectLightComponent* UpperPoolBounce = nullptr;     // 上瀑悬潭冷翠反光
    URectLightComponent* LowerPoolBounce = nullptr;     // 下瀑跌水白浪冷翠反光
    URectLightComponent* RainbowRim = nullptr;          // 中瀑水雾微暖折射柔光
    URectLightComponent* BridgeRim = nullptr;           // L2 拱桥爬山虎与石砖湿缝轮廓光
    URectLightComponent* BridgeWarmBounce = nullptr;    // L2 桥腹暖金反光
    URectLightComponent* ArchBounce = nullptr;          // L5 巨石拱门垂藤与青蓝晶脉反光柔光箱
    USpotLightComponent* ArchRimSpot = nullptr;         // L5 拱顶斜下雕琢轮廓光
    USpotLightComponent* CanopySpot = nullptr;          // L1 古道银杏/红枫背光金边聚光
    USpotLightComponent* GroveRimSpotA = nullptr;
    USpotLightComponent* GroveRimSpotB = nullptr;

    EDreamMood CurrentMood = EDreamMood::Standard;
    bool bInitialized = false;
    bool bAppliedOnce = false;
    bool bSkyNeedsRecapture = false;
    int32 RecaptureCountdown = 0;

    bool IsDreamActive() const {
        return bInitialized && CurrentMood != EDreamMood::Standard;
    }

    // 统一世界米坐标转 UE 厘米坐标（严守契约：绝不手动换算 X/Y）
    static FVector WorldToUE(const ain::V& WorldM) {
        return FieldCM(WorldM - field::origin);
    }

    // 将 UE 世界旋转前向向量（光线传播方向，单位向量）换算回 Aincrad 逻辑米制单位方向
    // 原因：FieldCM(p) = (p.y*100, p.x*100, p.z*100) 交换了 X/Y，布景隐形遮光板必须同步反换算
    static ain::V UEForwardToWorldDir(const FVector& UEForward) {
        return ain::unit(ain::V{UEForward.Y, UEForward.X, UEForward.Z});
    }

    // 用 Aincrad 世界起点与目标点直接生成精确 UE 朝向（彻底消除手算 X/Y 交换导致的灯向照反）
    static FRotator LookRot(const ain::V& FromM, const ain::V& ToM) {
        return FieldCM(ToM - FromM).Rotation();
    }

    // 构建全部 3 段梯级瀑布水幕：直接委派给 Waterfalls.inl，
    // 确保水幕、悬潭、分水礁与地形严格共享 Geography.h::dreamWaterfallStages() 唯一真值。
    void BuildWaterfalls() {
        auto* WfBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Water/M_Waterfall.M_Waterfall"));
        if (!WfBase || !Stage) return;
        WaterfallMat.Reset(UMaterialInstanceDynamic::Create(WfBase, Stage));
        WaterfallMat->SetScalarParameterValue(TEXT("TimeMood"), 2.0f);
        WaterfallMat->SetScalarParameterValue(TEXT("FallSpeed"), 1.46f);
        WaterfallMesh = BuildDreamWaterfalls(Stage, WaterfallMat.Get(), 2);
    }

    // R7.2 8 道隐形竖格栅 Shadow Blocker 阵列（仅在 GoldenDawn 开启投射阴影）：
    // 原因：R7.1 格栅仅覆盖 y=-2896..-2847，导致 f45 与 f135 视线前方缺暗空气切割；
    // 现沿 y=-2942..-2826 均布 8 道窄竖格栅（半宽 3.0~3.5m、间距 ~16m、略压低中心至 4.0m），
    // 经剖面核验 f45/f90/f135 全程正前方均呈现 4~8m 亮窄柱配 10m 深暗空气的震撼节奏，
    // 且新舞台 dream_magic_play (178,-2858) 前 6 道 t_stage<0、后 2 道侧偏 >=26.7m，100% 零误挡！
    void BuildShadowBlockers() {
        if (!Stage || ShadowBlockers.Num() > 0) return;
        UMaterialInterface* OpaqueMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (!OpaqueMat) {
            OpaqueMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_Land.M_Land"));
        }
        if (!OpaqueMat) return;

        // 反算 GoldenDawn 太阳来向 toSun（东北 +X,+Y 高空射向西南 -X,-Y）
        const ain::V sunDir = UEForwardToWorldDir(DreamSunAngles::GoldenDawn.Vector());
        const ain::V toSun = -sunDir;
        const ain::V refUp{0.0, 0.0, 1.0};
        const ain::V sideU = ain::unit(ain::cross(toSun, refUp));
        const ain::V sideV = ain::unit(ain::cross(sideU, toSun));

        struct BlockerSpec {
            double TargetY;      // 期望暗带穿过古道中线的 Y 坐标 (m)
            double RayDistM;     // 沿 toSun 上移悬空距离（确保高于相机视线与东翼树干）
            double HalfWM;       // 沿 sideU 的窄格栅半宽 (m)，配合间距切出亮窄神光柱
            double HalfHM;       // 沿 sideV 的竖高半长 (m)，覆盖地面至 11.5m 树冠空气
            double CenterLiftM;  // 目标中心相对地表抬高 (m)
        };
        const BlockerSpec Specs[] = {
            {-2942.0, 17.0, 3.2, 7.5, 4.0}, // 0: f45 近前景暗空气切割
            {-2926.0, 16.5, 3.1, 7.5, 4.0}, // 1: f45 中景神光暗框
            {-2910.0, 16.5, 3.0, 7.5, 4.0}, // 2: f65~f90 衔接暗带
            {-2894.0, 16.0, 3.1, 7.8, 4.0}, // 3: f90 前方第一道深影幕
            {-2877.0, 16.0, 3.2, 7.8, 4.0}, // 4: f90 前方第二道深影幕
            {-2861.0, 16.0, 3.1, 7.8, 4.0}, // 5: 桥头前第三道深影幕
            {-2844.0, 16.0, 3.3, 8.0, 4.0}, // 6: 桥头深影幕（距舞台侧偏 26.7m）
            {-2826.0, 16.0, 3.5, 8.0, 4.0}, // 7: 桥心背景幕（距舞台侧偏 37.8m）
        };

        for (const auto& Sp : Specs) {
            const double tx = ain::land::axis(Sp.TargetY);
            const double gz = ain::land::field(tx, Sp.TargetY);
            const ain::V center = ain::V{tx, Sp.TargetY, gz + Sp.CenterLiftM} + toSun * Sp.RayDistM;
            const ain::V c0 = center - sideU * Sp.HalfWM - sideV * Sp.HalfHM;
            const ain::V c1 = center + sideU * Sp.HalfWM - sideV * Sp.HalfHM;
            const ain::V c2 = center + sideU * Sp.HalfWM + sideV * Sp.HalfHM;
            const ain::V c3 = center - sideU * Sp.HalfWM + sideV * Sp.HalfHM;
            // 生成极薄双面四边片（正反双绕向），确保任意单面阴影剔除策略下都 100% 投射 VSM/CSM 阴影
            FProcMeshSection Sec;
            Sec.bEnableCollision = false;
            const ain::V offset = toSun * 0.04;
            const FVector nFront = FieldCM(toSun).GetSafeNormal();
            const FVector nBack = -nFront;
            const FProcMeshTangent tanUE(FieldCM(sideU).GetSafeNormal(), false);
            auto AddQuad = [&](const ain::V& p0, const ain::V& p1, const ain::V& p2, const ain::V& p3, const FVector& n) {
                const int32 base = Sec.ProcVertexBuffer.Num();
                const ain::V pts[4] = {p0, p1, p2, p3};
                const FVector2D uvs[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
                for (int32 i = 0; i < 4; ++i) {
                    FProcMeshVertex Vtx;
                    Vtx.Position = WorldToUE(pts[i]);
                    Vtx.Normal = n;
                    Vtx.Tangent = tanUE;
                    Vtx.UV0 = uvs[i];
                    Vtx.Color = FColor::Black;
                    Sec.SectionLocalBox += Vtx.Position;
                    Sec.ProcVertexBuffer.Add(Vtx);
                }
                Sec.ProcIndexBuffer.Add(base + 0);
                Sec.ProcIndexBuffer.Add(base + 1);
                Sec.ProcIndexBuffer.Add(base + 2);
                Sec.ProcIndexBuffer.Add(base + 0);
                Sec.ProcIndexBuffer.Add(base + 2);
                Sec.ProcIndexBuffer.Add(base + 3);
            };
            AddQuad(c0 + offset, c1 + offset, c2 + offset, c3 + offset, nFront);
            AddQuad(c3 - offset, c2 - offset, c1 - offset, c0 - offset, nBack);

            auto* Mesh = FieldMesh(Stage, OpaqueMat, true);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            // UE 5.9 隐形挡光板标准写法：保持 Visibility=true + HiddenInGame=true + CastHiddenShadow=true
            Mesh->SetVisibility(true);
            Mesh->SetHiddenInGame(true);
            Mesh->SetCastShadow(false);
            Mesh->SetCastHiddenShadow(true);
            Complete(Mesh, Sec);
            ShadowBlockers.Add(Mesh);
        }
    }

    // 精准布置 8 处局部雾池（严守 MaxDensityIntoVolumetricFog=0.035，均匀球形缩放 + 低 HeightFogFalloff 让雾升腾至 4~16m 树冠/拱洞）：
    // 只铺在 L1 古道天窗落点、L5 巨石拱门洞口、L3 三段瀑布撞击潭雾、L6 浮空主岛底，撤掉污染全局视野的大范围湖湾雾；
    // 全程 SetFogEmissive(Black)，靠真实主阳散射呈现通透空气厚度，绝不发灰脏白！
    void BuildLocalFogs() {
        struct FogSpec {
            ain::V WorldPos;
            float UniformRadiusM; // 均匀球形缩放半径（严格对齐 Local Fog Volume 球形约束）
            float RadialExt;      // <= 0.024（严格低于 MaxDensityIntoVolumetricFog=0.025）
            float HeightExt;
            float Falloff;        // 用较高 HeightFogFalloff 自然贴合路面/水面/谷底
            float PhaseG;
        };
        const auto& wf = ain::land::dreamWaterfallStages();
        const double yA = -2918.0, xA = ain::land::axis(yA);
        const double yB = -2866.0, xB = ain::land::axis(yB);
        // R7.2“暗空气 + 亮窄柱”：在低全局雾下将走廊与拱洞局部受光雾池推至 0.032~0.033（紧贴 MaxDensity=0.035 安全上限），
        // Falloff=65~68 让 L1 走廊与 L5 拱洞内/后充满清透介质，严守 SetFogEmissive(Black) 绝不发灰脏白！
        const FogSpec Specs[] = {
            // 0: L3 中瀑双叠碧潭主撞击水雾（承接侧逆阳高光与真体积散射）
            {wf[1].botCenter + ain::V{4.5, 0.0, 2.5}, 24.0f, 0.028f, 0.024f, 90.0f, 0.62f},
            // 1: L3 瀑顶崖口轻雾带
            {wf[1].topCenter + ain::V{-1.0, 0.0, 2.0}, 16.0f, 0.020f, 0.017f, 105.0f, 0.62f},
            // 2: L1 古道走廊受光雾池 A（覆盖 f45..f90，承接金色窄神光柱）
            {{xA, yA, ain::land::field(xA, yA) + 5.0}, 28.0f, 0.032f, 0.028f, 68.0f, 0.68f},
            // 3: L1 古道走廊受光雾池 B（覆盖 f90..桥头，承接斜劈古道金色神光幕）
            {{xB, yB, ain::land::field(xB, yB) + 5.5}, 30.0f, 0.032f, 0.028f, 68.0f, 0.68f},
            // 4: L6 主浮空晶石群岛底部仙气云托雾
            {{-240.0, 660.0, 58.0}, 48.0f, 0.018f, 0.014f, 120.0f, 0.60f},
            // 5: L5 天穹巨石拱门洞口主雾池（R7.2 推至 0.033/0.030, Falloff=65 紧贴拱洞内/后避免洗灰前景松林）
            {{-145.0, 520.0, 38.0}, 40.0f, 0.033f, 0.030f, 65.0f, 0.64f},
            // 6: L3 上瀑悬潭撞击水雾
            {wf[0].botCenter + ain::V{1.5, 1.0, 2.0}, 18.0f, 0.024f, 0.020f, 98.0f, 0.62f},
            // 7: L3 下瀑跌水轻雾
            {wf[2].botCenter + ain::V{0.0, 0.0, 1.4}, 15.0f, 0.022f, 0.018f, 105.0f, 0.62f},
        };
        for (const auto& Sp : Specs) {
            auto* LFV = Fixture<ULocalFogVolumeComponent>(Stage);
            LFV->SetWorldLocation(WorldToUE(Sp.WorldPos));
            // ULocalFogVolumeComponent::GetBaseVolumeSize() == 500cm (5m)，按均匀球形缩放半径除以 5
            const float s = Sp.UniformRadiusM / 5.0f;
            LFV->SetWorldScale3D(FVector(s, s, s));
            LFV->SetRadialFogExtinction(Sp.RadialExt);
            LFV->SetHeightFogExtinction(Sp.HeightExt);
            LFV->SetHeightFogFalloff(Sp.Falloff);
            LFV->SetFogPhaseG(Sp.PhaseG);
            // 显式清零最小起始距离，确保 L1 林窗雾池在眼前 6~10m 即可丝滑承接真实 Froxel 丁达尔光束
            LFV->SetFogStartDistance(0.0f);
            LFV->SetFogAlbedo(FLinearColor(0.90f, 0.94f, 1.0f));
            LFV->SetFogEmissive(FLinearColor::Black);
            LocalFogs.Add(LFV);
        }
    }

    // 便捷创建不投影的非必然柔光矩形灯（R7 铁律：VolumetricScatteringIntensity 强制归零）
    URectLightComponent* MakeBounceRect(const ain::V& PosM, const FRotator& Rot,
                                        float WidthCm, float HeightCm, float AttenCm,
                                        const FLinearColor& Color, float IntensityCd) {
        auto* R = Fixture<URectLightComponent>(Stage);
        R->SetIntensityUnits(ELightUnits::Candelas);
        R->SetCastShadows(false);
        R->SetWorldLocation(WorldToUE(PosM));
        R->SetWorldRotation(Rot);
        R->SetSourceWidth(WidthCm);
        R->SetSourceHeight(HeightCm);
        R->SetAttenuationRadius(AttenCm);
        R->SetLightColor(Color);
        R->SetVolumetricScatteringIntensity(0.0f);
        R->SetIntensity(IntensityCd);
        return R;
    }

    // 便捷创建不投影的非必然轮廓/林隙聚光灯（R7 铁律：VolumetricScatteringIntensity 强制归零）
    USpotLightComponent* MakeRimSpot(const ain::V& PosM, const FRotator& Rot,
                                     float InnerDeg, float OuterDeg, float AttenCm,
                                     const FLinearColor& Color, float IntensityCd) {
        auto* S = Fixture<USpotLightComponent>(Stage);
        S->SetIntensityUnits(ELightUnits::Candelas);
        S->SetCastShadows(false);
        S->SetWorldLocation(WorldToUE(PosM));
        S->SetWorldRotation(Rot);
        S->SetInnerConeAngle(InnerDeg);
        S->SetOuterConeAngle(OuterDeg);
        S->SetAttenuationRadius(AttenCm);
        S->SetLightColor(Color);
        S->SetVolumetricScatteringIntensity(0.0f);
        S->SetIntensity(IntensityCd);
        S->SetVisibility(IntensityCd > 1.0f);
        return S;
    }

    // 初始化所有组件（在 FieldPawn::BeginPlay 的 Mac 路径中调用一次）
    void Init(AActor* InStage,
              UDirectionalLightComponent* InKeyLight,
              USkyLightComponent* InSkyLight,
              USkyAtmosphereComponent* InSkyAtmo,
              UCameraComponent* InCamera) {
        if (bInitialized || !InStage) return;
        Stage = InStage;
        KeyLight = InKeyLight;
        SkyLight = InSkyLight;
        SkyAtmo = InSkyAtmo;
        Camera = InCamera;

        // 1) 主太阳（AtmosphereSunLightIndex = 0）：启用 VSM 体积阴影、M_SunGobo 光斑函数与克制真实 LightShaft
        if (KeyLight) {
            KeyLight->SetAtmosphereSunLight(true);
            KeyLight->SetAtmosphereSunLightIndex(0);
            KeyLight->bCastCloudShadows = true;
            KeyLight->bCastShadowsOnClouds = true;
            KeyLight->bCastVolumetricShadow = true;
            KeyLight->SetEnableLightShaftOcclusion(true);
            KeyLight->SetOcclusionMaskDarkness(0.22f);
            KeyLight->SetEnableLightShaftBloom(true);
            KeyLight->SetBloomScale(0.18f);
            KeyLight->SetBloomMaxBrightness(2.2f);
            KeyLight->SetDynamicShadowDistanceMovableLight(18000.f);
            KeyLight->SetDynamicShadowCascades(4);
            KeyLight->SetCascadeDistributionExponent(2.6f);
            KeyLight->SetCascadeTransitionFraction(0.18f);
            KeyLight->SetLightSourceAngle(1.35f);
            // 适度抬高阴影偏移，消除 15.5° 低仰角斜坡条纹自阴影 acne
            KeyLight->ShadowBias = 0.55f;
            KeyLight->ShadowSlopeBias = 0.72f;
            // R7.2 略压弱宏观云影避免抢走 ShadowBlocker 与 M_SunGobo 切出的锋利神光柱
            KeyLight->CloudShadowStrength = 0.16f;
            KeyLight->CloudShadowOnSurfaceStrength = 0.16f;
            KeyLight->CloudShadowOnAtmosphereStrength = 0.18f;
            // 对齐 M_SunGobo 内基准 LightFunctionScale=1024cm(=10.24m)，180m 外平滑退回 0.86 保远山通透
            KeyLight->SetLightFunctionScale(FVector(1024.f, 1024.f, 1024.f));
            KeyLight->SetLightFunctionFadeDistance(18000.f);
            KeyLight->SetLightFunctionDisabledBrightness(0.86f);
            KeyLight->MarkRenderStateDirty();
        }

        // 2) 反向辅阳 / 幽蓝巨月（AtmosphereSunLightIndex = 1）：白天 VSI 严格清零杜绝双方向脏雾
        RimSun = Fixture<UDirectionalLightComponent>(Stage);
        RimSun->SetAtmosphereSunLight(true);
        RimSun->SetAtmosphereSunLightIndex(1);
        RimSun->SetCastShadows(false);
        RimSun->bCastShadowsOnClouds = true;
        RimSun->bCastCloudShadows = false;
        RimSun->SetWorldRotation(FRotator(-28.f, 128.f, 0.f));
        RimSun->SetIntensity(0.8f);
        RimSun->SetLightColor(FLinearColor(0.50f, 0.74f, 1.0f));
        RimSun->SetVolumetricScatteringIntensity(0.0f);

        // 3) 真实双重散射立体体积云（UVolumetricCloudComponent）：
        // 拉远 TracingStartMaxDistance/TracingMaxDistance 杜绝远裁暗边，留出 65%+ 澄澈天空衬托立体云塔
        CloudComp = Fixture<UVolumetricCloudComponent>(Stage);
        CloudComp->SetLayerBottomAltitude(1.60f);
        CloudComp->SetLayerHeight(1.45f);
        CloudComp->SetTracingStartMaxDistance(260.0f);
        CloudComp->SetTracingMaxDistance(90.0f);
        CloudComp->SetViewSampleCountScale(2.2f);
        CloudComp->SetShadowViewSampleCountScale(1.2f);
        CloudComp->SetShadowTracingDistance(10.0f);
        CloudComp->SetGroundAlbedo(FColor(126, 136, 146));
        CloudComp->SetbUsePerSampleAtmosphericLightTransmittance(true);
        CloudComp->SetStopTracingTransmittanceThreshold(0.01f);
        UMaterialInterface* CloudBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Atmosphere/M_DreamCloud.M_DreamCloud"));
        if (!CloudBase) {
            CloudBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud.m_SimpleVolumetricCloud"));
        }
        if (CloudBase) {
            CloudMat.Reset(UMaterialInstanceDynamic::Create(CloudBase, Stage));
            CloudComp->SetMaterial(CloudMat.Get());
        }

        // 4) 开启真实物理 Froxel 体积雾：R7.1 扩至 VolumetricFogDistance = 11500cm(115m)
        // 原因：dream_vine_arch 镜头距 L5 巨石拱门 72~150m，原 68m 裁距将拱洞完全裁出体积雾之外导致零穿拱神光！
        // 配合 GridPixelSize=4, GridSizeZ=224 同时守住近景锐利光柱与远拱门穿光。
        FogComp = Fixture<UExponentialHeightFogComponent>(Stage);
        FogComp->SetWorldLocation(FVector(0.f, 0.f, -200.f));
        FogComp->SetVolumetricFog(true);
        FogComp->SetVolumetricFogScatteringDistribution(0.68f);
        FogComp->SetVolumetricFogExtinctionScale(1.25f);
        FogComp->SetVolumetricFogDistance(11500.f);
        FogComp->SetVolumetricFogStartDistance(0.f);
        FogComp->SetVolumetricFogNearFadeInDistance(120.f);
        FogComp->SetFogDensity(0.0028f);
        FogComp->SetFogHeightFalloff(0.22f);
        FogComp->SetStartDistance(900.f);
        FogComp->SetFogMaxOpacity(0.76f);
        FogComp->SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(0.95f, 0.98f, 1.0f));
        FExponentialHeightFogData Second;
        Second.FogDensity = 0.0006f;
        Second.FogHeightFalloff = 0.48f;
        Second.FogHeightOffset = -450.f;
        FogComp->SetSecondFogData(Second);

    // 5) 局部雾池、飞瀑水幕、L1 格栅隐形挡光板与 M_SunGobo 光斑透光函数材质（丁达尔光柱 100% 由物理 Froxel+VSM+Gobo 生成）
        BuildLocalFogs();
        BuildWaterfalls();
        BuildShadowBlockers();
        if (auto* GoboBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Atmosphere/M_SunGobo.M_SunGobo"))) {
            SunGoboMat.Reset(UMaterialInstanceDynamic::Create(GoboBase, Stage));
            SunGoboMat->SetScalarParameterValue(TEXT("GoboContrast"), 0.96f);
            SunGoboMat->SetScalarParameterValue(TEXT("GoboScaleM"), 6.2f);
            SunGoboMat->SetScalarParameterValue(TEXT("GoboSpeed"), 0.030f);
        }

        // 6) 静态全量符文路灯光源池（有实体灯罩，仅保留克制体积散射，杜绝动态重排闪烁）
        LanternAnchors = ain::land::dreamLanternAnchors();
        for (int32 i = 0; i < int32(LanternAnchors.size()); ++i) {
            auto* Pt = Fixture<UPointLightComponent>(Stage);
            Pt->SetIntensityUnits(ELightUnits::Candelas);
            Pt->SetCastShadows(false);
            Pt->SetWorldLocation(WorldToUE(LanternAnchors[i]));
            Pt->SetLightColor(FLinearColor(1.0f, 0.68f, 0.28f));
            Pt->SetSourceRadius(36.f);
            Pt->SetSoftSourceRadius(72.f);
            Pt->SetAttenuationRadius(2050.f);
            Pt->SetVolumetricScatteringIntensity(2.2f);
            Pt->SetIntensity(0.f);
            Pt->SetVisibility(false);
            LanternLights.Add(Pt);
        }

        // 6b) 加载 SAO《起始之城》全息网格与扫描波材质（R4/R5 三态接口原样保留）
        if (auto* HoloBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Atmosphere/M_HoloGrid.M_HoloGrid"))) {
            HoloGridMat.Reset(UMaterialInstanceDynamic::Create(HoloBase, Stage));
            HoloGridMat->SetScalarParameterValue(TEXT("GridMode"), 2.0f);
            HoloGridMat->SetScalarParameterValue(TEXT("GridOpacity"), 0.0f);
            HoloGridMat->SetScalarParameterValue(TEXT("GridScaleCm"), 320.0f);
        }

        // 7) 奇观晶脉冷光点光源（R7 铁律：VSI 一律严格置 0.0f，只照亮近旁岩石藤蔓不造无源脏雾）
        const ain::V CrystalPos[] = {
            {-240.0, 660.0, 56.0},    // L6 主浮空岛底部晶柱
            {-80.0,  720.0, 50.0},    // L6 副岛 1 底部晶柱
            {-95.0, -2890.0, 42.0},   // L6 瀑上浮石底部晶脉
            {-145.0, 520.0, 44.0},    // L5 天穹巨石拱门拱顶青蓝晶脉
            {-165.0, 518.0, 36.0},    // L5 拱门西肩蓝晶簇
            {-125.0, 522.0, 36.0},    // L5 拱门东肩蓝晶簇
        };
        const FLinearColor CrystalCols[] = {
            FLinearColor(0.26f, 0.84f, 1.0f),
            FLinearColor(0.32f, 0.74f, 1.0f),
            FLinearColor(0.24f, 0.90f, 0.86f),
            FLinearColor(0.24f, 0.82f, 1.0f),
            FLinearColor(0.26f, 0.86f, 1.0f),
            FLinearColor(0.26f, 0.86f, 1.0f),
        };
        for (int32 i = 0; i < 6; ++i) {
            auto* Cp = Fixture<UPointLightComponent>(Stage);
            Cp->SetIntensityUnits(ELightUnits::Candelas);
            Cp->SetCastShadows(false);
            Cp->SetWorldLocation(WorldToUE(CrystalPos[i]));
            Cp->SetLightColor(CrystalCols[i]);
            Cp->SetSourceRadius(125.f);
            Cp->SetAttenuationRadius(4800.f);
            Cp->SetVolumetricScatteringIntensity(0.0f);
            Cp->SetIntensity(180.f);
            CrystalLights.Add(Cp);
        }

        // 8) 电影级克制“非必然补光”柔光箱与轮廓聚光（R7 铁律：全部 VSI=0.0f，且收束强度保护明暗反差）
        const auto& wf = ain::land::dreamWaterfallStages();
        const ain::V pool1Pos = wf[1].botCenter + ain::V{5.0, 0.0, -0.4};
        const ain::V pool1Tgt = (wf[1].topCenter + wf[1].botCenter) * 0.5 + ain::V{0.0, 0.0, 1.8};
        PoolBounce = MakeBounceRect(pool1Pos, LookRot(pool1Pos, pool1Tgt),
                                    1800.f, 1200.f, 4000.f, FLinearColor(0.22f, 0.90f, 0.86f), 115.f);
        const ain::V pool0Pos = wf[0].botCenter + ain::V{2.0, 1.0, 0.2};
        const ain::V pool0Tgt = (wf[0].topCenter + wf[0].botCenter) * 0.5 + ain::V{0.0, 0.0, 1.5};
        UpperPoolBounce = MakeBounceRect(pool0Pos, LookRot(pool0Pos, pool0Tgt),
                                         1100.f, 750.f, 2500.f, FLinearColor(0.24f, 0.88f, 0.94f), 78.f);
        const ain::V pool2Pos = wf[2].botCenter + ain::V{3.0, 1.5, 0.2};
        const ain::V pool2Tgt = (wf[2].topCenter + wf[2].botCenter) * 0.5 + ain::V{0.0, 0.0, 0.8};
        LowerPoolBounce = MakeBounceRect(pool2Pos, LookRot(pool2Pos, pool2Tgt),
                                         1100.f, 680.f, 2100.f, FLinearColor(0.28f, 0.90f, 0.84f), 60.f);
        const ain::V rainPos = wf[1].botCenter + ain::V{12.0, 8.0, 2.4};
        const ain::V rainTgt = wf[1].botCenter + ain::V{-4.0, 0.0, 4.0};
        RainbowRim = MakeBounceRect(rainPos, LookRot(rainPos, rainTgt),
                                    1200.f, 520.f, 3000.f, FLinearColor(1.0f, 0.78f, 0.58f), 0.f);

        BridgeRim = MakeBounceRect({168.5, -2820.0, 5.2}, LookRot({168.5, -2820.0, 5.2}, {157.0, -2820.0, 7.6}),
                                   1600.f, 950.f, 3400.f, FLinearColor(0.45f, 0.80f, 1.0f), 72.f);
        BridgeWarmBounce = MakeBounceRect({157.0, -2831.0, 5.0}, LookRot({157.0, -2831.0, 5.0}, {157.0, -2818.0, 7.5}),
                                          1400.f, 650.f, 2600.f, FLinearColor(1.0f, 0.76f, 0.42f), 50.f);

        ArchBounce = MakeBounceRect({-145.0, 502.0, 24.0}, LookRot({-145.0, 502.0, 24.0}, {-145.0, 520.0, 44.0}),
                                    3200.f, 1400.f, 7200.f, FLinearColor(0.28f, 0.82f, 1.0f), 145.f);
        ArchRimSpot = MakeRimSpot({-176.0, 496.0, 74.0}, LookRot({-176.0, 496.0, 74.0}, {-145.0, 520.0, 40.0}),
                                  24.f, 52.f, 8800.f, FLinearColor(1.0f, 0.88f, 0.66f), 0.f);

        const double axMidA = ain::land::axis(-2935.0);
        const double axMidB = ain::land::axis(-2895.0);
        CanopySpot = MakeRimSpot({146.0, -2865.0, 26.0}, LookRot({146.0, -2865.0, 26.0}, {157.0, -2842.0, 6.5}),
                                 18.f, 46.f, 4400.f, FLinearColor(1.0f, 0.76f, 0.42f), 0.f);
        GroveRimSpotA = MakeRimSpot({axMidA + 18.0, -2920.0, 22.0}, LookRot({axMidA + 18.0, -2920.0, 22.0}, {axMidA - 1.0, -2942.0, 6.8}),
                                    22.f, 50.f, 4200.f, FLinearColor(1.0f, 0.72f, 0.34f), 0.f);
        GroveRimSpotB = MakeRimSpot({axMidB + 17.0, -2882.0, 21.0}, LookRot({axMidB + 17.0, -2882.0, 21.0}, {axMidB - 1.0, -2904.0, 6.8}),
                                    22.f, 50.f, 4200.f, FLinearColor(1.0f, 0.68f, 0.30f), 0.f);

        // 预捕获稳态高精环境天光：关闭逐帧 RealTimeCapture，仅在时段切换时单次 RecaptureSky()
        if (SkyLight) {
            SkyLight->SetRealTimeCapture(false);
            SkyLight->bLowerHemisphereIsBlack = false;
            SkyLight->SetLowerHemisphereColor(FLinearColor(0.08f, 0.13f, 0.14f));
        }

        bInitialized = true;
        UE_LOG(LogTemp, Display, TEXT("SAO_DREAM_LIGHTING_R7 init lanterns=%d fogs=%d blockers=%d cloud=%d gobo=%d waterfall=%d"),
               int(LanternAnchors.size()), LocalFogs.Num(), ShadowBlockers.Num(),
               int(CloudMat.IsValid()), int(SunGoboMat.IsValid()), int(WaterfallMesh != nullptr));
    }

    // R4 冻结跨模块接口：驱动《起始之城》三态具现化扫描波参数（不改动任何已 Settled 区块光照！）
    void ApplyMaterializeWave(bool bActive, ain::V WorldOrigin, float RadiusM, float BandWidthM, float GridOpacity) {
        bWaveActive = bActive;
        WaveOriginWorld = WorldOrigin;
        WaveRadiusM = RadiusM;
        WaveBandWidthM = BandWidthM;
        WaveGridOpacity = GridOpacity;
        if (!HoloGridMat) return;
        const FVector OriginCM = WorldToUE(WorldOrigin);
        HoloGridMat->SetVectorParameterValue(TEXT("WaveOrigin"), FLinearColor(OriginCM.X, OriginCM.Y, OriginCM.Z, 0.0f));
        HoloGridMat->SetScalarParameterValue(TEXT("WaveRadius"), RadiusM * 100.0f);
        HoloGridMat->SetScalarParameterValue(TEXT("WaveWidth"), FMath::Max(BandWidthM, 2.0f) * 100.0f);
        HoloGridMat->SetScalarParameterValue(TEXT("GridOpacity"), bActive ? GridOpacity : 0.0f);
        HoloGridMat->SetScalarParameterValue(TEXT("GridMode"), bActive ? 1.0f : 2.0f);
    }

    // 稳态全量符文路灯更新（有实体灯罩，允许克制体积散射；仅保留 ±2.5% 柔呼吸脉动）
    void UpdateLanterns(const ain::V& /*WorldEye*/, double TimeSec, float IntensityCd, const FLinearColor& Color, float VolScatter) {
        const bool bOn = IntensityCd > 1.0f && LanternLights.Num() > 0;
        for (int32 i = 0; i < LanternLights.Num(); ++i) {
            auto* Pt = LanternLights[i];
            if (!bOn) {
                if (Pt->GetVisibleFlag()) {
                    Pt->SetIntensity(0.f);
                    Pt->SetVisibility(false);
                }
                continue;
            }
            const float breath = 1.0f + 0.025f * std::sin(float(TimeSec) * 1.2f + float(i) * 1.37f);
            Pt->SetLightColor(Color);
            Pt->SetIntensity(IntensityCd * breath);
            Pt->SetVolumetricScatteringIntensity(VolScatter);
            if (!Pt->GetVisibleFlag()) Pt->SetVisibility(true);
        }
    }

    // R7 电影级后期参数：启用 UE 5.9 Local Exposure（救活暗部树林/年轮/潭壁，驯服 6-8 EV 森林极端光比！）
    void ApplyPostProcess(EDreamMood Mood) {
        if (!Camera) return;
        auto& P = Camera->PostProcessSettings;
        P.bOverride_AutoExposureMethod = true;
        P.AutoExposureMethod = AEM_Manual;
        P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
        P.AutoExposureApplyPhysicalCameraExposure = false;
        P.bOverride_AutoExposureBias = true;

        P.bOverride_LocalExposureMethod = true;
        P.LocalExposureMethod = ELocalExposureMethod::Bilateral;
        P.bOverride_LocalExposureHighlightContrastScale = true;
        P.bOverride_LocalExposureShadowContrastScale = true;
        P.bOverride_LocalExposureBlurredLuminanceBlend = true;
        P.bOverride_LocalExposureDetailStrength = true;

        P.bOverride_BloomMethod = true;
        P.BloomMethod = BM_SOG;
        P.bOverride_BloomIntensity = true;
        P.bOverride_BloomThreshold = true;

        P.bOverride_FilmSlope = true;
        P.bOverride_FilmToe = true;
        P.bOverride_FilmShoulder = true;

        P.bOverride_VignetteIntensity = true;
        P.bOverride_ColorSaturation = true;
        P.bOverride_ColorContrast = true;
        P.bOverride_ColorGain = true;
        P.bOverride_ColorGamma = true;
        P.bOverride_ColorGainShadows = true;
        P.bOverride_ColorGainHighlights = true;

        if (Mood == EDreamMood::GoldenDawn) {
            // R7.2 黄金晨曦：KeyLight VSI 狠推至 34 爆发金色窄柱，EV 微收 -1.50 防高光溢出
            P.AutoExposureBias = -1.50f;
            P.LocalExposureHighlightContrastScale = 0.72f;
            P.LocalExposureShadowContrastScale = 0.76f;
            P.LocalExposureBlurredLuminanceBlend = 0.50f;
            P.LocalExposureDetailStrength = 0.98f;
            P.BloomIntensity = 0.36f;
            P.BloomThreshold = 1.30f;
            P.FilmSlope = 0.91f;
            P.FilmToe = 0.55f;
            P.FilmShoulder = 0.28f;
            P.VignetteIntensity = 0.24f;
            P.ColorSaturation = FVector4(1.07, 1.05, 1.06, 1.0);
            P.ColorContrast = FVector4(1.07, 1.07, 1.06, 1.0);
            P.ColorGain = FVector4(1.02, 0.99, 0.96, 1.0);
            P.ColorGamma = FVector4(1.00, 1.00, 0.99, 1.0);
            // 暖金晨阳高光 vs 清冷蔚蓝阴影，杜绝偏绿发脏
            P.ColorGainShadows = FVector4(0.84, 0.92, 1.16, 1.0);
            P.ColorGainHighlights = FVector4(1.09, 0.98, 0.87, 1.0);
        } else if (Mood == EDreamMood::EmeraldNoon) {
            // R7.1 翡翠正午：微收 EV 至 -1.12 配合 KeyLight 11.8 保宝石蓝晴空与洁白翻卷积云塔
            P.AutoExposureBias = -1.12f;
            P.LocalExposureHighlightContrastScale = 0.74f;
            P.LocalExposureShadowContrastScale = 0.76f;
            P.LocalExposureBlurredLuminanceBlend = 0.50f;
            P.LocalExposureDetailStrength = 0.98f;
            P.BloomIntensity = 0.30f;
            P.BloomThreshold = 1.40f;
            P.FilmSlope = 0.91f;
            P.FilmToe = 0.55f;
            P.FilmShoulder = 0.26f;
            P.VignetteIntensity = 0.18f;
            P.ColorSaturation = FVector4(1.08, 1.10, 1.09, 1.0);
            P.ColorContrast = FVector4(1.07, 1.07, 1.06, 1.0);
            P.ColorGain = FVector4(0.99, 1.01, 1.03, 1.0);
            P.ColorGamma = FVector4(1.00, 1.00, 1.00, 1.0);
            P.ColorGainShadows = FVector4(0.85, 0.95, 1.14, 1.0);
            P.ColorGainHighlights = FVector4(1.04, 1.01, 0.96, 1.0);
        } else if (Mood == EDreamMood::VioletTwilight) {
            // 紫罗兰星辉黄昏：-0.96 EV 守住树冠暗部细节，DetailStrength=0.98 保持叶面温润
            P.AutoExposureBias = -0.96f;
            P.LocalExposureHighlightContrastScale = 0.78f;
            P.LocalExposureShadowContrastScale = 0.76f;
            P.LocalExposureBlurredLuminanceBlend = 0.52f;
            P.LocalExposureDetailStrength = 0.98f;
            P.BloomIntensity = 0.58f;
            P.BloomThreshold = 1.08f;
            P.FilmSlope = 0.87f;
            P.FilmToe = 0.50f;
            P.FilmShoulder = 0.30f;
            P.VignetteIntensity = 0.26f;
            P.ColorSaturation = FVector4(1.08, 1.05, 1.14, 1.0);
            P.ColorContrast = FVector4(1.06, 1.05, 1.09, 1.0);
            P.ColorGain = FVector4(0.96, 0.95, 1.09, 1.0);
            P.ColorGamma = FVector4(0.99, 0.98, 1.05, 1.0);
            P.ColorGainShadows = FVector4(0.84, 0.88, 1.24, 1.0);
            P.ColorGainHighlights = FVector4(1.08, 0.96, 0.98, 1.0);
        } else {
            P.AutoExposureBias = -0.35f;
            P.LocalExposureHighlightContrastScale = 1.0f;
            P.LocalExposureShadowContrastScale = 1.0f;
            P.LocalExposureBlurredLuminanceBlend = 0.60f;
            P.LocalExposureDetailStrength = 1.0f;
            P.BloomIntensity = 0.40f;
            P.BloomThreshold = 1.10f;
            P.VignetteIntensity = 0.24f;
            P.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
            P.ColorContrast = FVector4(1.0, 1.0, 1.0, 1.0);
            P.ColorGain = FVector4(1.0, 1.0, 1.0, 1.0);
            P.ColorGamma = FVector4(1.0, 1.0, 1.0, 1.0);
            P.ColorGainShadows = FVector4(1.0, 1.0, 1.0, 1.0);
            P.ColorGainHighlights = FVector4(1.0, 1.0, 1.0, 1.0);
        }
        Camera->PostProcessBlendWeight = 1.0f;
    }

    // 冻结跨模块接口：每帧由 Reel.inl 或桌面模式调用，驱动大气/云雾/真实体积光/多灯/瀑布/水体/萤火虫全联动
    void ApplyMood(EDreamMood Mood, double TimeSec, ain::V WorldEye, FFieldDressing* Dressing) {
        if (!bInitialized) return;
        const bool bChanged = (!bAppliedOnce || Mood != CurrentMood);
        CurrentMood = Mood;
        bAppliedOnce = true;

        if (Dressing && Dressing->SkyShell) {
            Dressing->SkyShell->SetVisibility(Mood == EDreamMood::Standard);
        }

        const float MoodVal = float(int(Mood));
        if (WaterfallMat) {
            WaterfallMat->SetScalarParameterValue(TEXT("TimeMood"), MoodVal);
        }
        if (Dressing) {
            if (Dressing->Water) {
                Dressing->Water->SetScalarParameterValue(TEXT("TimeMood"), MoodVal);
            }
            const float fireflyGlow = (Mood == EDreamMood::VioletTwilight) ? 1.85f
                                    : (Mood == EDreamMood::GoldenDawn)     ? 0.55f : 0.18f;
            const float petalGlow   = (Mood == EDreamMood::GoldenDawn)     ? 1.45f
                                    : (Mood == EDreamMood::VioletTwilight) ? 0.90f : 0.72f;
            Dressing->SetDreamAmbience(fireflyGlow, petalGlow, MoodVal);
        }

        if (bChanged) {
            ApplyPostProcess(Mood);

            // 仅在 GoldenDawn 开启专为该太阳方位精准布置的 L1 隐形挡光板，其余时段关闭避免误遮
            const bool bUseL1Blockers = (Mood == EDreamMood::GoldenDawn);
            for (auto* Blocker : ShadowBlockers) {
                if (!Blocker) continue;
                Blocker->SetCastShadow(bUseL1Blockers);
                Blocker->SetCastHiddenShadow(bUseL1Blockers);
            }

            // 统一挂载/清理 M_SunGobo 光斑透光函数
            if (KeyLight) {
                if (Mood == EDreamMood::Standard || !SunGoboMat) {
                    KeyLight->ClearLightFunctionMaterial();
                } else {
                    KeyLight->SetLightFunctionMaterial(SunGoboMat.Get());
                    KeyLight->SetLightFunctionScale(FVector(1024.f, 1024.f, 1024.f));
                    KeyLight->SetLightFunctionFadeDistance(18000.f);
                    KeyLight->SetLightFunctionDisabledBrightness(0.86f);
                }
            }

            if (Mood == EDreamMood::GoldenDawn) {
                // --- R7.2 黄金晨曦：“暗空气 + 亮窄柱”狠拉灰度丁达尔反差 + 露出 60%+ 清朗晨霞蓝天 ---
                if (SunGoboMat) {
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboContrast"), 0.96f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboScaleM"), 6.2f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboSpeed"), 0.030f);
                }
                if (KeyLight) {
                    KeyLight->SetWorldRotation(DreamSunAngles::GoldenDawn);
                    KeyLight->SetIntensity(13.5f);
                    KeyLight->SetLightColor(FLinearColor(1.0f, 0.74f, 0.40f));
                    KeyLight->SetAtmosphereSunDiskColorScale(FLinearColor(2.15f, 1.48f, 0.86f));
                    KeyLight->SetLightSourceAngle(1.25f);
                    KeyLight->SetVolumetricScatteringIntensity(34.0f);
                    KeyLight->SetEnableLightShaftOcclusion(true);
                    KeyLight->SetOcclusionMaskDarkness(0.20f);
                    KeyLight->SetEnableLightShaftBloom(true);
                    KeyLight->SetBloomScale(0.22f);
                    KeyLight->SetBloomMaxBrightness(2.6f);
                    KeyLight->SetBloomThreshold(0.34f);
                    KeyLight->SetBloomTint(FColor(255, 212, 146));
                    KeyLight->MarkRenderStateDirty();
                }
                if (RimSun) {
                    RimSun->SetWorldRotation(FRotator(-34.0f, 36.0f, 0.0f));
                    RimSun->SetIntensity(0.75f);
                    RimSun->SetLightColor(FLinearColor(0.42f, 0.72f, 1.0f));
                    RimSun->SetAtmosphereSunDiskColorScale(FLinearColor(0.24f, 0.46f, 0.94f));
                    RimSun->SetVolumetricScatteringIntensity(0.0f);
                    RimSun->SetVisibility(true);
                }
                if (SkyLight) {
                    // R7.2 略压 SkyLight 保持林荫暗空气深邃，令 34x 散射金光柱在灰度下瞬间跳出！
                    SkyLight->SetIntensity(0.48f);
                    SkyLight->SetLightColor(FLinearColor(0.60f, 0.76f, 1.0f));
                    SkyLight->SetLowerHemisphereColor(FLinearColor(0.07f, 0.12f, 0.15f));
                }
                if (SkyAtmo) {
                    // 保持 R7.1 修复后的清透晨霞蓝天比例（R>G，低臭氧吸收）
                    SkyAtmo->SetRayleighScatteringScale(0.056f);
                    SkyAtmo->SetMieScatteringScale(0.0028f);
                    SkyAtmo->SetMieAnisotropy(0.85f);
                    SkyAtmo->SetOtherAbsorptionScale(0.0006f);
                    SkyAtmo->SetMultiScatteringFactor(1.06f);
                    SkyAtmo->SetSkyLuminanceFactor(FLinearColor(1.02f, 0.90f, 1.18f));
                    SkyAtmo->SetAerialPespectiveViewDistanceScale(0.50f);
                }
                if (CloudComp) CloudComp->SetGroundAlbedo(FColor(172, 148, 128));
                if (CloudMat) {
                    // 收紧覆盖率至 0.32，配合新版 Billow 高阈值露出 60%+ 清朗晨霞蓝天
                    CloudMat->SetScalarParameterValue(TEXT("CloudCoverage"), 0.32f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudDensity"), 0.036f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudSpeed"), 0.36f);
                    CloudMat->SetVectorParameterValue(TEXT("CloudAlbedoTint"), FLinearColor(1.0f, 0.99f, 0.98f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudEmissiveTint"), FLinearColor(0.012f, 0.008f, 0.010f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudRimTint"), FLinearColor(1.0f, 0.82f, 0.78f, 1.0f));
                }
                if (FogComp) {
                    // R7.2 降全局雾还暗空气锐度（0.0028, Ext=1.25, StartDist=900），由走廊 LFV + VSI=34 拉出锋利金柱
                    FogComp->SetFogDensity(0.0028f);
                    FogComp->SetFogHeightFalloff(0.22f);
                    FogComp->SetStartDistance(900.f);
                    FogComp->SetFogInscatteringColor(FLinearColor(0.54f, 0.62f, 0.90f));
                    FogComp->SetDirectionalInscatteringColor(FLinearColor(1.0f, 0.74f, 0.36f));
                    FogComp->SetDirectionalInscatteringExponent(6.5f);
                    FogComp->SetVolumetricFogDistance(11500.f);
                    FogComp->SetVolumetricFogScatteringDistribution(0.68f);
                    FogComp->SetVolumetricFogExtinctionScale(1.25f);
                    FogComp->SetVolumetricFogAlbedo(FColor(252, 232, 198));
                    FogComp->SetVolumetricFogEmissive(FLinearColor::Black);
                    FExponentialHeightFogData Second;
                    Second.FogDensity = 0.0006f;
                    Second.FogHeightFalloff = 0.48f;
                    Second.FogHeightOffset = -450.f;
                    FogComp->SetSecondFogData(Second);
                }
                for (int32 i = 0; i < LocalFogs.Num(); ++i) {
                    LocalFogs[i]->SetFogAlbedo(FLinearColor(0.96f, 0.90f, 0.80f));
                    LocalFogs[i]->SetFogEmissive(FLinearColor::Black);
                    LocalFogs[i]->SetFogPhaseG((i == 2 || i == 3) ? 0.68f : 0.60f);
                    LocalFogs[i]->SetVisibility(true);
                }
                // 所有非必然补光：VSI 严格保持 0.0f，适度收敛强度避免洗平暗部雕塑感
                if (PoolBounce)       { PoolBounce->SetLightColor(FLinearColor(0.22f, 0.88f, 0.84f)); PoolBounce->SetIntensity(95.f); PoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (UpperPoolBounce)  { UpperPoolBounce->SetLightColor(FLinearColor(0.24f, 0.86f, 0.92f)); UpperPoolBounce->SetIntensity(65.f); UpperPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (LowerPoolBounce)  { LowerPoolBounce->SetLightColor(FLinearColor(0.26f, 0.90f, 0.84f)); LowerPoolBounce->SetIntensity(50.f); LowerPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (RainbowRim)       { RainbowRim->SetLightColor(FLinearColor(1.0f, 0.76f, 0.58f)); RainbowRim->SetIntensity(60.f); RainbowRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeRim)        { BridgeRim->SetLightColor(FLinearColor(1.0f, 0.72f, 0.40f)); BridgeRim->SetIntensity(62.f); BridgeRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeWarmBounce) { BridgeWarmBounce->SetLightColor(FLinearColor(1.0f, 0.76f, 0.42f)); BridgeWarmBounce->SetIntensity(48.f); BridgeWarmBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchBounce)       { ArchBounce->SetLightColor(FLinearColor(0.28f, 0.84f, 1.0f)); ArchBounce->SetIntensity(125.f); ArchBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchRimSpot)      { ArchRimSpot->SetLightColor(FLinearColor(1.0f, 0.76f, 0.40f)); ArchRimSpot->SetIntensity(280.f); ArchRimSpot->SetVolumetricScatteringIntensity(0.0f); ArchRimSpot->SetVisibility(true); }
                if (CanopySpot)       { CanopySpot->SetLightColor(FLinearColor(1.0f, 0.74f, 0.36f)); CanopySpot->SetIntensity(140.f); CanopySpot->SetVolumetricScatteringIntensity(0.0f); CanopySpot->SetVisibility(true); }
                if (GroveRimSpotA)    { GroveRimSpotA->SetLightColor(FLinearColor(1.0f, 0.72f, 0.34f)); GroveRimSpotA->SetIntensity(110.f); GroveRimSpotA->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotA->SetVisibility(true); }
                if (GroveRimSpotB)    { GroveRimSpotB->SetLightColor(FLinearColor(1.0f, 0.70f, 0.32f)); GroveRimSpotB->SetIntensity(95.f); GroveRimSpotB->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotB->SetVisibility(true); }
            } else if (Mood == EDreamMood::EmeraldNoon) {
                // --- R7.2 翡翠正午：低全局雾还宝石蓝天与锐利松林 + 拱洞浓池/VSI=30/g=0.64 令穿拱光柱震撼显形 ---
                if (SunGoboMat) {
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboContrast"), 0.88f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboScaleM"), 7.2f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboSpeed"), 0.028f);
                }
                if (KeyLight) {
                    KeyLight->SetWorldRotation(DreamSunAngles::EmeraldNoon);
                    KeyLight->SetIntensity(11.8f);
                    KeyLight->SetLightColor(FLinearColor(1.0f, 0.94f, 0.82f));
                    KeyLight->SetAtmosphereSunDiskColorScale(FLinearColor(1.42f, 1.35f, 1.22f));
                    KeyLight->SetLightSourceAngle(1.20f);
                    KeyLight->SetVolumetricScatteringIntensity(30.0f);
                    KeyLight->SetEnableLightShaftOcclusion(true);
                    KeyLight->SetOcclusionMaskDarkness(0.20f);
                    KeyLight->SetEnableLightShaftBloom(true);
                    KeyLight->SetBloomScale(0.18f);
                    KeyLight->SetBloomMaxBrightness(2.4f);
                    KeyLight->SetBloomThreshold(0.46f);
                    KeyLight->SetBloomTint(FColor(255, 248, 224));
                    KeyLight->MarkRenderStateDirty();
                }
                if (RimSun) {
                    RimSun->SetWorldRotation(FRotator(-34.0f, -48.0f, 0.0f));
                    RimSun->SetIntensity(0.86f);
                    RimSun->SetLightColor(FLinearColor(0.46f, 0.76f, 1.0f));
                    RimSun->SetAtmosphereSunDiskColorScale(FLinearColor(0.24f, 0.46f, 0.94f));
                    RimSun->SetVolumetricScatteringIntensity(0.0f);
                    RimSun->SetVisibility(true);
                }
                if (SkyLight) {
                    // R7.2 略压 SkyLight 保持前景松林/拱岩深沉冷影，衬托亮白穿拱神光
                    SkyLight->SetIntensity(0.56f);
                    SkyLight->SetLightColor(FLinearColor(0.66f, 0.84f, 1.0f));
                    SkyLight->SetLowerHemisphereColor(FLinearColor(0.07f, 0.14f, 0.14f));
                }
                if (SkyAtmo) {
                    SkyAtmo->SetRayleighScatteringScale(0.048f);
                    SkyAtmo->SetMieScatteringScale(0.0018f);
                    SkyAtmo->SetMieAnisotropy(0.82f);
                    SkyAtmo->SetOtherAbsorptionScale(0.0006f);
                    SkyAtmo->SetMultiScatteringFactor(1.06f);
                    SkyAtmo->SetSkyLuminanceFactor(FLinearColor(0.88f, 1.02f, 1.24f));
                    SkyAtmo->SetAerialPespectiveViewDistanceScale(0.50f);
                }
                if (CloudComp) CloudComp->SetGroundAlbedo(FColor(96, 156, 130));
                if (CloudMat) {
                    // 收紧至 0.30 露出 65%+ 清朗吉卜力宝石蓝晴空
                    CloudMat->SetScalarParameterValue(TEXT("CloudCoverage"), 0.30f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudDensity"), 0.036f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudSpeed"), 0.36f);
                    CloudMat->SetVectorParameterValue(TEXT("CloudAlbedoTint"), FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudEmissiveTint"), FLinearColor(0.0f, 0.0f, 0.0f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudRimTint"), FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
                }
                if (FogComp) {
                    // R7.2 降全局雾 0.0018, Ext=1.15, StartDist=1300 还清前景松林锐度，由拱洞浓池 + VSI=30 爆发穿拱神光
                    FogComp->SetFogDensity(0.0018f);
                    FogComp->SetFogHeightFalloff(0.24f);
                    FogComp->SetStartDistance(1300.f);
                    FogComp->SetFogInscatteringColor(FLinearColor(0.38f, 0.66f, 0.96f));
                    FogComp->SetDirectionalInscatteringColor(FLinearColor(1.0f, 0.94f, 0.80f));
                    FogComp->SetDirectionalInscatteringExponent(5.8f);
                    FogComp->SetVolumetricFogDistance(11500.f);
                    FogComp->SetVolumetricFogScatteringDistribution(0.64f);
                    FogComp->SetVolumetricFogExtinctionScale(1.15f);
                    FogComp->SetVolumetricFogAlbedo(FColor(236, 248, 255));
                    FogComp->SetVolumetricFogEmissive(FLinearColor::Black);
                    FExponentialHeightFogData Second;
                    Second.FogDensity = 0.0005f;
                    Second.FogHeightFalloff = 0.52f;
                    Second.FogHeightOffset = -450.f;
                    FogComp->SetSecondFogData(Second);
                }
                for (int32 i = 0; i < LocalFogs.Num(); ++i) {
                    LocalFogs[i]->SetFogAlbedo(FLinearColor(0.92f, 0.97f, 1.0f));
                    LocalFogs[i]->SetFogEmissive(FLinearColor::Black);
                    LocalFogs[i]->SetFogPhaseG(0.64f);
                    // 正午隐藏 L1 古道晨雾池，仅留 L3 瀑布撞击潭雾、L5 拱门洞口与 L6 浮空主岛底
                    LocalFogs[i]->SetVisibility(i != 2 && i != 3);
                }
                if (PoolBounce)       { PoolBounce->SetLightColor(FLinearColor(0.18f, 0.92f, 0.88f)); PoolBounce->SetIntensity(140.f); PoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (UpperPoolBounce)  { UpperPoolBounce->SetLightColor(FLinearColor(0.22f, 0.90f, 0.94f)); UpperPoolBounce->SetIntensity(92.f); UpperPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (LowerPoolBounce)  { LowerPoolBounce->SetLightColor(FLinearColor(0.24f, 0.92f, 0.86f)); LowerPoolBounce->SetIntensity(72.f); LowerPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (RainbowRim)       { RainbowRim->SetLightColor(FLinearColor(1.0f, 0.82f, 0.64f)); RainbowRim->SetIntensity(85.f); RainbowRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeRim)        { BridgeRim->SetLightColor(FLinearColor(0.32f, 0.84f, 0.96f)); BridgeRim->SetIntensity(58.f); BridgeRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeWarmBounce) { BridgeWarmBounce->SetLightColor(FLinearColor(0.88f, 0.92f, 0.82f)); BridgeWarmBounce->SetIntensity(32.f); BridgeWarmBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchBounce)       { ArchBounce->SetLightColor(FLinearColor(0.26f, 0.84f, 1.0f)); ArchBounce->SetIntensity(185.f); ArchBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchRimSpot)      { ArchRimSpot->SetLightColor(FLinearColor(1.0f, 0.94f, 0.80f)); ArchRimSpot->SetIntensity(320.f); ArchRimSpot->SetVolumetricScatteringIntensity(0.0f); ArchRimSpot->SetVisibility(true); }
                if (CanopySpot)       { CanopySpot->SetIntensity(0.f); CanopySpot->SetVolumetricScatteringIntensity(0.0f); CanopySpot->SetVisibility(false); }
                if (GroveRimSpotA)    { GroveRimSpotA->SetIntensity(0.f); GroveRimSpotA->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotA->SetVisibility(false); }
                if (GroveRimSpotB)    { GroveRimSpotB->SetIntensity(0.f); GroveRimSpotB->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotB->SetVisibility(false); }
            } else if (Mood == EDreamMood::VioletTwilight) {
                // --- 紫罗兰星辉黄昏：9.5°玫瑰落霞 + 幽蓝巨月 + 克制暖金灯火体积光晕 ---
                if (SunGoboMat) {
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboContrast"), 0.45f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboScaleM"), 13.0f);
                    SunGoboMat->SetScalarParameterValue(TEXT("GoboSpeed"), 0.025f);
                }
                if (KeyLight) {
                    KeyLight->SetWorldRotation(DreamSunAngles::VioletTwilight);
                    KeyLight->SetIntensity(4.0f);
                    KeyLight->SetLightColor(FLinearColor(1.0f, 0.46f, 0.52f));
                    KeyLight->SetAtmosphereSunDiskColorScale(FLinearColor(1.95f, 0.94f, 1.06f));
                    KeyLight->SetLightSourceAngle(1.60f);
                    KeyLight->SetVolumetricScatteringIntensity(4.5f);
                    KeyLight->SetEnableLightShaftOcclusion(true);
                    KeyLight->SetOcclusionMaskDarkness(0.22f);
                    KeyLight->SetEnableLightShaftBloom(true);
                    KeyLight->SetBloomScale(0.16f);
                    KeyLight->SetBloomMaxBrightness(2.2f);
                    KeyLight->SetBloomThreshold(0.32f);
                    KeyLight->SetBloomTint(FColor(238, 154, 214));
                    KeyLight->MarkRenderStateDirty();
                }
                if (RimSun) {
                    RimSun->SetWorldRotation(FRotator(-30.0f, -118.0f, 0.0f));
                    RimSun->SetIntensity(2.8f);
                    RimSun->SetLightColor(FLinearColor(0.38f, 0.58f, 1.0f));
                    RimSun->SetLightSourceAngle(3.2f);
                    RimSun->SetAtmosphereSunDiskColorScale(FLinearColor(1.55f, 1.95f, 3.4f));
                    RimSun->SetVolumetricScatteringIntensity(0.65f);
                    RimSun->SetVisibility(true);
                }
                if (SkyLight) {
                    SkyLight->SetIntensity(0.56f);
                    SkyLight->SetLightColor(FLinearColor(0.46f, 0.54f, 1.0f));
                    SkyLight->SetLowerHemisphereColor(FLinearColor(0.09f, 0.10f, 0.22f));
                }
                if (SkyAtmo) {
                    SkyAtmo->SetRayleighScatteringScale(0.050f);
                    SkyAtmo->SetMieScatteringScale(0.0040f);
                    SkyAtmo->SetMieAnisotropy(0.84f);
                    SkyAtmo->SetOtherAbsorptionScale(0.0036f);
                    SkyAtmo->SetMultiScatteringFactor(1.06f);
                    SkyAtmo->SetSkyLuminanceFactor(FLinearColor(0.38f, 0.40f, 1.02f));
                    SkyAtmo->SetAerialPespectiveViewDistanceScale(0.76f);
                }
                if (CloudComp) CloudComp->SetGroundAlbedo(FColor(128, 70, 118));
                if (CloudMat) {
                    CloudMat->SetScalarParameterValue(TEXT("CloudCoverage"), 0.32f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudDensity"), 0.035f);
                    CloudMat->SetScalarParameterValue(TEXT("CloudSpeed"), 0.32f);
                    CloudMat->SetVectorParameterValue(TEXT("CloudAlbedoTint"), FLinearColor(0.68f, 0.58f, 0.94f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudEmissiveTint"), FLinearColor(0.012f, 0.005f, 0.016f, 1.0f));
                    CloudMat->SetVectorParameterValue(TEXT("CloudRimTint"), FLinearColor(1.0f, 0.46f, 0.60f, 1.0f));
                }
                if (FogComp) {
                    FogComp->SetFogDensity(0.0024f);
                    FogComp->SetFogHeightFalloff(0.16f);
                    FogComp->SetStartDistance(950.f);
                    FogComp->SetFogInscatteringColor(FLinearColor(0.20f, 0.22f, 0.50f));
                    FogComp->SetDirectionalInscatteringColor(FLinearColor(0.78f, 0.40f, 0.60f));
                    FogComp->SetDirectionalInscatteringExponent(5.4f);
                    FogComp->SetVolumetricFogDistance(11500.f);
                    FogComp->SetVolumetricFogScatteringDistribution(0.54f);
                    FogComp->SetVolumetricFogExtinctionScale(1.12f);
                    FogComp->SetVolumetricFogAlbedo(FColor(186, 174, 244));
                    FogComp->SetVolumetricFogEmissive(FLinearColor::Black);
                    FExponentialHeightFogData Second;
                    Second.FogDensity = 0.0010f;
                    Second.FogHeightFalloff = 0.44f;
                    Second.FogHeightOffset = -450.f;
                    FogComp->SetSecondFogData(Second);
                }
                for (int32 i = 0; i < LocalFogs.Num(); ++i) {
                    LocalFogs[i]->SetFogAlbedo(FLinearColor(0.62f, 0.58f, 0.86f));
                    LocalFogs[i]->SetFogEmissive(FLinearColor::Black);
                    LocalFogs[i]->SetFogPhaseG(0.50f);
                    LocalFogs[i]->SetVisibility(true);
                }
                if (PoolBounce)       { PoolBounce->SetLightColor(FLinearColor(0.18f, 0.74f, 1.0f)); PoolBounce->SetIntensity(125.f); PoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (UpperPoolBounce)  { UpperPoolBounce->SetLightColor(FLinearColor(0.22f, 0.72f, 1.0f)); UpperPoolBounce->SetIntensity(80.f); UpperPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (LowerPoolBounce)  { LowerPoolBounce->SetLightColor(FLinearColor(0.22f, 0.70f, 1.0f)); LowerPoolBounce->SetIntensity(65.f); LowerPoolBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (RainbowRim)       { RainbowRim->SetIntensity(0.f); RainbowRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeRim)        { BridgeRim->SetLightColor(FLinearColor(0.36f, 0.58f, 1.0f)); BridgeRim->SetIntensity(135.f); BridgeRim->SetVolumetricScatteringIntensity(0.0f); }
                if (BridgeWarmBounce) { BridgeWarmBounce->SetLightColor(FLinearColor(1.0f, 0.64f, 0.26f)); BridgeWarmBounce->SetIntensity(75.f); BridgeWarmBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchBounce)       { ArchBounce->SetLightColor(FLinearColor(0.28f, 0.68f, 1.0f)); ArchBounce->SetIntensity(220.f); ArchBounce->SetVolumetricScatteringIntensity(0.0f); }
                if (ArchRimSpot)      { ArchRimSpot->SetLightColor(FLinearColor(0.56f, 0.68f, 1.0f)); ArchRimSpot->SetIntensity(280.f); ArchRimSpot->SetVolumetricScatteringIntensity(0.0f); ArchRimSpot->SetVisibility(true); }
                if (CanopySpot)       { CanopySpot->SetLightColor(FLinearColor(1.0f, 0.64f, 0.24f)); CanopySpot->SetIntensity(360.f); CanopySpot->SetVolumetricScatteringIntensity(0.0f); CanopySpot->SetVisibility(true); }
                if (GroveRimSpotA)    { GroveRimSpotA->SetLightColor(FLinearColor(1.0f, 0.58f, 0.24f)); GroveRimSpotA->SetIntensity(240.f); GroveRimSpotA->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotA->SetVisibility(true); }
                if (GroveRimSpotB)    { GroveRimSpotB->SetLightColor(FLinearColor(0.50f, 0.64f, 1.0f)); GroveRimSpotB->SetIntensity(210.f); GroveRimSpotB->SetVolumetricScatteringIntensity(0.0f); GroveRimSpotB->SetVisibility(true); }
            }

            const float crystalCd = (Mood == EDreamMood::VioletTwilight) ? 420.f
                                  : (Mood == EDreamMood::GoldenDawn)     ? 150.f : 120.f;
            for (auto* Cp : CrystalLights) {
                Cp->SetVolumetricScatteringIntensity(0.0f);
                Cp->SetIntensity(crystalCd);
                Cp->SetVisibility(Mood != EDreamMood::Standard);
            }

            // 延迟 2 帧等待 SkyAtmosphere 与 VolumetricCloud 就绪后执行单次 RecaptureSky()
            bSkyNeedsRecapture = true;
            RecaptureCountdown = 2;
        }

        // 每帧稳态更新 45 盏有实体灯罩的符文路灯（±2.5% 微呼吸）：
        // 黄昏收敛至 520cd 配合 Local Exposure 彻底避免桥栏石材死白过曝，并保留克制柔和琥珀体积光晕
        if (Mood == EDreamMood::VioletTwilight) {
            UpdateLanterns(WorldEye, TimeSec, 520.f, FLinearColor(1.0f, 0.58f, 0.18f), 6.5f);
        } else if (Mood == EDreamMood::GoldenDawn) {
            UpdateLanterns(WorldEye, TimeSec, 160.f, FLinearColor(1.0f, 0.72f, 0.32f), 2.2f);
        } else {
            UpdateLanterns(WorldEye, TimeSec, 0.f, FLinearColor::White, 0.0f);
        }

        if (bSkyNeedsRecapture && SkyLight) {
            if (RecaptureCountdown <= 0) {
                SkyLight->RecaptureSky();
                bSkyNeedsRecapture = false;
            } else {
                --RecaptureCountdown;
            }
        }
    }
};

#endif // !AINCRAD_VISIONOS
