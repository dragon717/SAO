// 实机可破坏世界（树/土/山体）与年轮生长/时间/生长魔法动态渲染层 + 8s 交互大片导演。
// 之所以采用独立的两路 UProceduralMeshComponent（TreeVineMesh 挂 M_RealTree、RingsCraterMesh 挂 M_Field），
// 是为了彻底隔离开已 SETTLED 的静态区块，绝不引发闪烁或重建风暴；所有状态直接源自 Session::sim，
// 按下 8 键时溯即可逐帧丝滑倒放断树接桩、年轮回退、藤蔓收回、土坑合拢与碎岩归位。
// 注意：本文件在 FieldPawn.cpp 的匿名 namespace 内被 #include，因此 LivingVine.h 须在 FieldPawn.cpp 顶部包含。

struct FMagicPlayShow {
    UProceduralMeshComponent* TreeVineMesh = nullptr;    // 活树/树桩树皮/倒落树冠/攀爬爬山虎（M_RealTree）
    UProceduralMeshComponent* RingsCraterMesh = nullptr; // 偏心同心年轮断面/焦土弹坑/碎岩刚体/魔法光环（M_Field）
    TStrongObjectPtr<UMaterialInterface> FallbackRealTreeMat;
    TStrongObjectPtr<UMaterialInterface> FallbackFieldMat;
    bool bAtlas4x2 = true;
    bool bShowcaseActive = false;
    bool bStageReady = false;
    bool bChopped = false;
    bool bBlasted = false;
    bool bBloomDone = false;
    double LastTime = -1.0;
    double LastPushTime = 0.0;
    double LastBloomTick = -1.0;
    double LastGrowTick = -1.0;
    double LastVfxTime = 0.0;
    double CleaveFlash = 0.0;
    double BlastFlash = 0.0;
    double GrowPulse = 0.0;
    double RewindPulse = 0.0;
    ain::V StageCenterLocal{};
    ain::V TreeALocal{};   // 待砍断露出清晰 36 轮年轮的主角大树
    ain::V TreeBLocal{};   // 幼苗 -> 参天红枫古木
    ain::V TreeCLocal{};   // 幼苗 -> 参天鎏金银杏古木
    ain::V RockRLocal{};   // 待藤蔓攀爬 -> 炎爆碎裂的巨石岩柱
    // 导演用完整历史帧缓存（与 Session::history 同构），保证 6.0..8.0s 时溯丝滑完整倒放至第 0 帧。
    std::vector<ain::play::Sim> ShowcaseHistory;
    ain::play::Sim InitialSim{};
    bool bInitialCaptured = false;
    size_t LastTreeHash = 0;

    // 自动检测当前磁盘/资源内的 T_RealCanopy 是否已升级为 4x2 (4096x2048)，防止过渡期采样错位。
    static bool DetectAtlas4x2(UMaterialInterface* RealMat) {
        if (!RealMat) return true;
        TArray<UTexture*> Used;
        RealMat->GetUsedTextures(Used, EMaterialQualityLevel::Num, true, GMaxRHIFeatureLevel, true);
        for (UTexture* Tex : Used) {
            if (!Tex) continue;
            if (auto* Tex2D = Cast<UTexture2D>(Tex)) {
                const int32 W = Tex2D->GetSizeX();
                const int32 H = Tex2D->GetSizeY();
                if (W > 0 && H > 0 && Tex2D->GetName().Contains(TEXT("Canopy"))) {
                    return W > H; // 4096x2048 为 4x2；旧版 2048x2048 为 2x2
                }
            }
        }
        return true;
    }

    void Init(AActor* Owner, UMaterialInterface* RealTreeMat, UMaterialInterface* FieldMat) {
        if (!Owner) return;
        if (!RealTreeMat && !FallbackRealTreeMat.IsValid()) {
            FallbackRealTreeMat.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/Landscape/M_RealTree.M_RealTree")));
        }
        if (!FieldMat && !FallbackFieldMat.IsValid()) {
            FallbackFieldMat.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Runtime/M_Field.M_Field")));
        }
        UMaterialInterface* RM = RealTreeMat ? RealTreeMat : FallbackRealTreeMat.Get();
        UMaterialInterface* FM = FieldMat ? FieldMat : FallbackFieldMat.Get();
        bAtlas4x2 = DetectAtlas4x2(RM);
        if (!TreeVineMesh) {
            TreeVineMesh = FieldMesh(Owner, RM, true);
            TreeVineMesh->SetVisibility(false);
        } else if (RM) {
            TreeVineMesh->SetMaterial(0, RM);
        }
        if (!RingsCraterMesh) {
            RingsCraterMesh = FieldMesh(Owner, FM, true);
            RingsCraterMesh->SetVisibility(false);
        } else if (FM) {
            RingsCraterMesh->SetMaterial(0, FM);
        }
    }

    // 为 @vine-master 的 LivingVine.h 构造宿主树干/有机不规则岩石表面贴合查询回调（同坐标系，零硬编码 origin）。
    static ain::flora::SurfaceQuery MakeHostSurfaceQuery(const ain::destruct::GrowthVine& gv) {
        const ain::V center = gv.rootPos;
        const double r = std::max(0.18, gv.hostRadius);
        const double h = std::max(1.2, gv.climbHeight);
        const bool isRock = (gv.hostTreeId == 0);
        const uint32_t seed = uint32_t(gv.seed);
        return [center, r, h, isRock, seed](const ain::V& p) -> ain::flora::SurfaceSample {
            ain::flora::SurfaceSample s;
            const double dz = p.z - center.z;
            if (dz > h + 0.15) {
                s.valid = true;
                s.overhang = true;
                const ain::V d = ain::unit(ain::V{p.x - center.x, p.y - center.y, 0.0});
                s.normal = ain::length(d) > 0.1 ? d : ain::V{1.0, 0.0, 0.0};
                s.pos = ain::V{center.x + s.normal.x * r * 0.72, center.y + s.normal.y * r * 0.72, center.z + h};
                s.dist = ain::length(p - s.pos);
                return s;
            }
            const ain::V rad{p.x - center.x, p.y - center.y, 0.0};
            const double dLen = ain::length(rad);
            const ain::V n = dLen > 1e-4 ? (rad / dLen) : ain::V{1.0, 0.0, 0.0};
            const double uH = std::clamp(dz / h, 0.0, 1.0);
            // 若是巨石宿主则匹配 rockSculptRadius 球面隆起，避免藤蔓绕着看不见的长方体悬空。
            double localR = r * (1.0 - 0.16 * uH);
            if (isRock) {
                const ain::V sDir = ain::unit(ain::V{n.x, n.y, (uH - 0.42) * 1.45});
                const double dome = std::sqrt(std::max(0.20, 1.0 - std::pow((uH - 0.40) * 1.45, 2.0)));
                localR = r * dome * ain::destruct::rockSculptRadius(sDir, 0.0, seed);
            }
            s.pos = ain::V{center.x + n.x * localR, center.y + n.y * localR, std::clamp(p.z, center.z - 0.1, center.z + h)};
            s.normal = n;
            s.valid = true;
            s.overhang = false;
            s.dist = std::abs(dLen - localR);
            return s;
        };
    }

    // 布置 dream_magic_play 实机演示舞台（R7 阳光直照草坪治本迁址）：
    // 旧舞台 (176, -2912) 沿 GoldenDawn toSun=(+0.669,+0.693,+0.267) 15.5° 低角射线方向被 6~7 棵高大乔木完全遮死，
    // 导致年轮发闷、巨石与幼苗陷在死黑树影里。经 Plants.bin + Geography.h 联合射线扫描，迁至开阔向东临谷的 (178, -2858)
    // （坡度 0.070、半径 10.6m 内零乔木、舞台全 5 点沿 15.5° 朝阳 140m 内 0 棵乔木遮挡，且仍居 Reel.inl detailR=460m 精装圈内）。
    void ResetShowcaseStage(ain::play::Session& s) {
        s.sim.trees.clear();
        s.sim.craters.clear();
        s.sim.rocks.clear();
        s.sim.debris.clear();
        s.sim.vines.clear();
        s.sim.nextMagicId = 1;
        s.history.clear();
        ShowcaseHistory.clear();

        auto groundAt = [](double wx, double wy) -> ain::V {
            return ain::V{wx, wy, ain::land::field(wx, wy)} - ain::play::origin;
        };
        // R7 零挡光晨曦草坪：避开全部 L1 ShadowBlocker（均在 y<=-2912, x<=160）与东北方向高树墙。
        const double sx = 178.0, sy = -2858.0;
        StageCenterLocal = groundAt(sx, sy);
        TreeALocal = groundAt(sx - 4.4, sy + 0.8);   // 左前方主角古树（单独朝左后外侧倒落不碰 B/C）
        TreeBLocal = groundAt(sx + 0.2, sy + 2.8);   // 中景红枫幼苗（暴长至 ~56yr）
        TreeCLocal = groundAt(sx - 2.6, sy + 6.4);   // 左后方银杏幼苗（暴长至 ~50yr）
        RockRLocal = groundAt(sx + 4.8, sy + 0.8);   // 右侧独立嶙峋苔藓巨石

        // 主角古树 A（34 岁阔叶）：雷闪砍断后露出完整圆整、温润蜂蜜金棕的 34 轮偏心同心年轮。
        {
            ain::flora::LivingTreeState tA;
            tA.treeId = s.sim.nextMagicId++;
            tA.genome = ain::flora::makeGenome(20261223ULL, ain::flora::TreeSpecies::Broadleaf, 34.0);
            tA.genome.chaosOrder = 0.22;
            tA.rootPos = TreeALocal;
            s.sim.trees.push_back(tA);
        }
        // 红枫幼苗 B（1.8 岁 -> 暴长至 ~56 岁参天红枫）。
        {
            ain::flora::LivingTreeState tB;
            tB.treeId = s.sim.nextMagicId++;
            tB.genome = ain::flora::makeGenome(880123ULL, ain::flora::TreeSpecies::Maple, 1.8);
            tB.rootPos = TreeBLocal;
            s.sim.trees.push_back(tB);
        }
        // 银杏幼苗 C（2.2 岁 -> 暴长至 ~50 岁参天鎏金银杏）。
        {
            ain::flora::LivingTreeState tC;
            tC.treeId = s.sim.nextMagicId++;
            tC.genome = ain::flora::makeGenome(990456ULL, ain::flora::TreeSpecies::Ginkgo, 2.2);
            tC.rootPos = TreeCLocal;
            s.sim.trees.push_back(tC);
        }
        // 可破坏嶙峋苔藓巨石 R：先缠绕秋绯/翠绿爬山虎，再被炎爆炸裂剥落 9 块多面玄武岩碎石。
        {
            ain::destruct::RockCluster rk;
            rk.rockId = s.sim.nextMagicId++;
            rk.center = RockRLocal;
            rk.halfSize = {1.55, 1.38, 1.92};
            rk.yaw = 0.42;
            rk.seed = 4049u;
            s.sim.rocks.push_back(rk);
        }
        // 预先登记宿主藤蔓（初始 growth=0 隐身，2.0s 施放生长魔法后肉眼可见地蜿蜒破土攀爬！）。
        {
            ain::destruct::GrowthVine vR;
            vR.vineId = s.sim.nextMagicId++;
            vR.rootPos = RockRLocal;
            vR.hostRadius = 1.48;
            vR.climbHeight = 3.2;
            vR.growth = 0.0;
            vR.autumn = true; // 巨石配秋绯爬山虎红绿撞色
            vR.seed = 4049u;  // 与 RockCluster 同步 seed 以精确贴合岩面起伏
            s.sim.vines.push_back(vR);

            ain::destruct::GrowthVine vB;
            vB.vineId = s.sim.nextMagicId++;
            vB.rootPos = TreeBLocal;
            vB.hostTreeId = 2;
            vB.hostRadius = 0.20;
            vB.climbHeight = 4.8;
            vB.growth = 0.0;
            vB.autumn = false; // 红枫树干配翠绿爬山虎
            vB.seed = 5002ULL;
            s.sim.vines.push_back(vB);
        }

        s.history.push_back({s.sim});
        InitialSim = s.sim;
        bInitialCaptured = true;
        ShowcaseHistory.push_back(s.sim);
        bStageReady = true;
        bChopped = bBloomDone = bBlasted = false;
        LastTime = -1.0;
        LastPushTime = 0.0;
        LastBloomTick = LastGrowTick = -1.0;
        CleaveFlash = BlastFlash = GrowPulse = RewindPulse = 0.0;
    }

    // 驱动第 8 支 1080p 分镜 dream_magic_play（240 帧 / 8.0s）的实机互动闭环。
    // 调用签名严格与 Direction.inl / Reel.inl 的 Shoot() 衔接。
    bool StepMagicShowcase(ain::play::Session& s, double t, double dur,
                           ain::V& outEye, ain::V& outTarget, double& outFov) {
        using namespace ain::play;
        bShowcaseActive = true;
        if (!bStageReady || t < LastTime - 0.5) {
            ResetShowcaseStage(s);
        }
        // Reel.inl 首帧前 Warmup=72 会反复以同一 t=0 调用，直接跳过物理推进与历史压栈，
        // 避免 ShowcaseHistory 头部堆积重复快照造成 6..8s 时溯末尾空停。
        const bool bSameFrame = (LastTime >= 0.0 && std::abs(t - LastTime) <= 1e-5);
        const double dt = (LastTime < 0.0) ? (1.0 / 30.0) : std::clamp(t - LastTime, 1.0 / 240.0, 0.1);
        if (!bSameFrame) {
            LastTime = t;
            LastVfxTime = t;
            s.elapsed = s.sim.now = t;

            // 衰减视觉光效脉冲。
            CleaveFlash = std::max(0.0, CleaveFlash - dt * 2.6);
            BlastFlash = std::max(0.0, BlastFlash - dt * 1.45);
            GrowPulse = std::max(0.0, GrowPulse - dt * 0.75);
            RewindPulse = std::max(0.0, RewindPulse - dt * 0.8);

            if (t < 6.0) {
                // 阶段 1 (0..2.0s)：精确只砍断主角古树 A，向左侧空地独立倾倒，不误砍 B/C 幼苗！
                if (t >= 0.44 && !bChopped) {
                    bChopped = true;
                    if (!s.sim.trees.empty()) {
                        // 断面法线微朝东北迎向 GoldenDawn 朝阳 (+0.669,+0.693,+0.267)，让 34 轮偏心年轮凹凸木纹吃满斜射金光。
                        ain::flora::chopTree(s.sim.trees[0], 1.12,
                                             ain::V{0.14, 0.12, 1.0},
                                             ain::V{-0.88, 0.47, 0.0});
                        s.emit(Sound::Timber, TreeALocal + Z * 1.12, 0.95, 1, Element::Cleave);
                    }
                    CleaveFlash = 1.0;
                }
                // 阶段 2 (2.0..4.2s)：生长魔法催生大片爬山虎沿巨石 R/树干蜿蜒攀爬 + 时间魔法暴长参天古木！
                if (t >= 2.0 && t <= 4.15) {
                    if (LastBloomTick < 0.0 || t - LastBloomTick >= 0.06) {
                        LastBloomTick = t;
                        // 仅催生 B/C 与巨石上的爬山虎，不再往舞台中央额外挤入随机幼苗。
                        for (auto& v : s.sim.vines) {
                            v.growth = ain::flora::clampTree(v.growth + 0.055, 0.0, 1.0);
                            v.ageYears = ain::flora::clampTree(v.ageYears + 0.8, 0.5, 120.0);
                        }
                        for (size_t i = 1; i < s.sim.trees.size(); ++i) {
                            ain::flora::applyGrowthMagic(s.sim.trees[i], 0.95, ain::V{0.05, 0.0, 1.0}, 0.08);
                        }
                        bBloomDone = true;
                        GrowPulse = 1.0;
                    }
                    if (t >= 2.55 && (LastGrowTick < 0.0 || t - LastGrowTick >= 0.05)) {
                        LastGrowTick = t;
                        // 适度催熟红枫至 ~56yr、银杏至 ~50yr，保留丰茂华盖又不让树干粗到遮满镜头。
                        for (size_t i = 1; i < s.sim.trees.size(); ++i) {
                            ain::flora::applyTimeMagic(s.sim.trees[i], 1.55);
                        }
                        GrowPulse = 1.0;
                    }
                }
                // 阶段 3 (4.2..6.0s)：炎爆陨星砸中巨石 R 与地面，炸出深炭焦土弹坑与 9 块多面玄武岩碎石！
                if (t >= 4.46 && !bBlasted) {
                    bBlasted = true;
                    ain::destruct::carveCraterAndRock(s.sim.craters, s.sim.rocks, s.sim.debris, s.sim.trees,
                        RockRLocal + ain::V{-0.75, -0.55, 0.0}, 2.9, 1.08, t, false);
                    s.emit(Sound::Rumble, RockRLocal + Z * 0.5, 0.98, 4, Element::Meteor);
                    BlastFlash = 1.0;
                }
                // 推进真实物理（倾倒树冠重力加速砸地、碎岩弹跳滚进弹坑底部）。
                s.stepWorldMagic(dt);
                // 严格按递增时间戳压栈，杜绝重复快照拉慢时溯收尾节奏。
                if (t > LastPushTime + 1e-4) {
                    LastPushTime = t;
                    ShowcaseHistory.push_back(s.sim);
                    if (s.history.size() >= 112) s.history.pop_front();
                    s.history.push_back({s.sim});
                }
            } else {
                // 阶段 4 (6.0..8.0s)：触发真实 8 键时溯逻辑，将全部破坏与生长 100% 倒放回初态！
                const double rw = std::clamp((t - 6.0) / std::max(0.5, dur - 6.05), 0.0, 1.0);
                // 古铜金时溯光环只在 6.0..7.65s 柔和显现并淡出，绝不在终帧躺地面穿帮。
                RewindPulse = (rw < 0.85) ? std::sin(std::clamp(rw / 0.85, 0.0, 1.0) * ain::pi) : 0.0;
                if (!ShowcaseHistory.empty()) {
                    const double eased = ain::play::smooth(rw);
                    const size_t idx = size_t(std::lround((1.0 - eased) * double(ShowcaseHistory.size() - 1)));
                    s.sim = ShowcaseHistory[std::min(idx, ShowcaseHistory.size() - 1)];
                    if (rw >= 0.99 && bInitialCaptured) s.sim = InitialSim;
                }
            }
        }

        // R7 电影运镜轨迹：全部转至舞台东偏南清晰受光雕刻侧（彻底避开正南背光剪影位与南侧 (186.9,-2867.2) 矮枫树），
        // 正面迎拍巨石东侧 (+X) 攀爬的秋绯爬山虎、受光红枫/银杏幼苗与斜迎晨曦的 34 轮偏心年轮断面，
        // 经 Plants.bin 240 帧扫描实测 worstClear=3.80m、maxLos=0（全程零撞树、零视线遮挡）。
        auto lerpV = [](ain::V a, ain::V b, double k) { return a * (1.0 - k) + b * k; };
        if (t < 2.0) {
            // 0..2.0s：从 TreeA 东偏南清晰受光侧拍雷闪斜切与向左后方空地倾倒，再柔和俯推至 1.70m 特写受光 34 轮年轮（太阳右前 ~87° 擦光雕刻凹凸！）。
            const double u = smooth(t / 1.9);
            const ain::V eyeStart = TreeALocal + ain::V{4.2, -4.6, 2.55};
            const ain::V eyeClose = TreeALocal + ain::V{1.15, -1.25, 2.38};
            outEye = lerpV(eyeStart, eyeClose, smooth((t - 0.38) / 1.20));
            const ain::V tgtStart = TreeALocal + ain::V{-0.3, 0.0, 2.25};
            const ain::V tgtClose = TreeALocal + ain::V{0.0, 0.0, 1.12};
            outTarget = lerpV(tgtStart, tgtClose, smooth((t - 0.30) / 1.05));
            outFov = 54.0 - 14.0 * u;
        } else if (t < 4.2) {
            // 2.0..4.2s：平滑外拉至东偏南开阔受光位，正面看清巨石东坡秋绯爬山虎攀援与受光红枫/银杏幼苗暴长参天华盖。
            const double u = smooth((t - 2.0) / 2.1);
            outEye = lerpV(TreeALocal + ain::V{1.15, -1.25, 2.38}, StageCenterLocal + ain::V{12.2, -2.4, 4.9}, u);
            outTarget = lerpV(TreeALocal + ain::V{0.0, 0.0, 1.12}, StageCenterLocal + ain::V{0.4, 1.4, 2.8}, u);
            outFov = 40.0 + 20.0 * u;
        } else if (t < 6.0) {
            // 4.2..6.0s：微移北转聚焦炎爆陨星炸裂受光巨石 R、深炭焦土弹坑与 9 块多面玄武岩碎石的清晰明暗交界。
            const double u = smooth((t - 4.2) / 1.7);
            outEye = lerpV(StageCenterLocal + ain::V{12.2, -2.4, 4.9}, StageCenterLocal + ain::V{11.4, -0.4, 4.1}, u);
            outTarget = lerpV(StageCenterLocal + ain::V{0.4, 1.4, 2.8}, RockRLocal + ain::V{-0.3, -0.1, 0.85}, u);
            outFov = 60.0 - 6.0 * u;
        } else {
            // 6.0..8.0s：在阳光通透的全景受光位舒展回拉，完整见证 8 键时溯倒流回初态（碎岩倒飞、弹坑合拢、藤蔓收回、古木复幼苗、断树接桩）。
            const double u = smooth((t - 6.0) / 1.9);
            outEye = lerpV(StageCenterLocal + ain::V{11.4, -0.4, 4.1}, StageCenterLocal + ain::V{11.4, -2.6, 5.4}, u);
            outTarget = lerpV(RockRLocal + ain::V{-0.3, -0.1, 0.85}, StageCenterLocal + ain::V{-0.2, 1.2, 2.5}, u);
            outFov = 54.0 + 6.0 * u;
        }

        // 同步玩家足底与视角朝向供 Regions/Dressing 流送锚定舞台。
        const ain::V worldEye = outEye + ain::play::origin;
        s.player.foot = ain::V{worldEye.x, worldEye.y, ain::land::field(worldEye.x, worldEye.y)};
        s.player.eyeZ = worldEye.z;
        const ain::V dir = outTarget - outEye;
        s.player.yaw = std::atan2(dir.x, dir.y);
        s.player.pitch = std::atan2(dir.z, std::max(1e-4, ain::length(flat(dir))));
        return true;
    }

    // 上传 M_RealTree 顶点流（树皮/立体叶簇/爬山虎藤蔓，严格线性透传 VertexColor.A 模式字节）。
    static void AppendRealTreePart(FProcMeshSection& Sec, const ain::flora::TreeMeshPart& Part) {
        if (Part.empty()) return;
        const int32 Base = Sec.ProcVertexBuffer.Num();
        Sec.ProcVertexBuffer.Reserve(Base + int32(Part.verts.size()));
        Sec.ProcIndexBuffer.Reserve(Sec.ProcIndexBuffer.Num() + int32(Part.indices.size()));
        for (const auto& v : Part.verts) {
            FProcMeshVertex pv;
            pv.Position = FieldCM({v.x, v.y, v.z});
            pv.Normal = FieldCM({v.nx, v.ny, v.nz}).GetSafeNormal();
            const FColor srgb{uint8(v.rgba >> 16), uint8(v.rgba >> 8), uint8(v.rgba), 255};
            pv.Color = FLinearColor::FromSRGBColor(srgb).ToFColor(false);
            pv.Color.A = uint8(v.rgba >> 24);
            pv.UV0 = FVector2D(v.u, v.v);
            pv.UV1 = FVector2D(double(v.windW), double(v.windPhase));
            const FVector ref = FMath::Abs(pv.Normal.Z) > 0.92f ? FVector::ForwardVector : FVector::UpVector;
            pv.Tangent = FProcMeshTangent(FVector::CrossProduct(ref, pv.Normal).GetSafeNormal(), false);
            Sec.SectionLocalBox += pv.Position;
            Sec.ProcVertexBuffer.Add(pv);
        }
        for (uint32_t k : Part.indices) Sec.ProcIndexBuffer.Add(Base + int32(k));
    }

    // 将 LivingVine.h 输出的 36B VineMesh 转为 M_RealTree 兼容顶点流。
    static void AppendLivingVineMesh(FProcMeshSection& Sec, const ain::flora::VineMesh& VM, bool bAutumn, double growth01) {
        if (VM.verts.empty() || VM.indices.empty()) return;
        const int32 Base = Sec.ProcVertexBuffer.Num();
        Sec.ProcVertexBuffer.Reserve(Base + int32(VM.verts.size()));
        Sec.ProcIndexBuffer.Reserve(Sec.ProcIndexBuffer.Num() + int32(VM.indices.size()));
        const FColor barkCol = FLinearColor::FromSRGBColor(FColor(145, 118, 86, 255)).ToFColor(false);
        // 对齐 #94 M_RealTree warmAtlas/爬山虎高光门控：中性柔和 VCol 最大化保留 (2,1)/(3,1) 图集原色层次。
        const FColor greenCol = FLinearColor::FromSRGBColor(FColor(218, 238, 210, 255)).ToFColor(false);
        const FColor autumnCol = FLinearColor::FromSRGBColor(FColor(242, 232, 218, 255)).ToFColor(false);
        for (size_t i = 0; i < VM.verts.size(); ++i) {
            const auto& v = VM.verts[i];
            FProcMeshVertex pv;
            pv.Position = FieldCM({v.x, v.y, v.z});
            pv.Normal = FieldCM({v.nx, v.ny, v.nz}).GetSafeNormal();
            if (v.flags == 0u) {
                pv.Color = barkCol;
                pv.Color.A = 0; // 树皮通道
                pv.UV1 = FVector2D(0.0, 0.0);
            } else {
                // 依据 UV 子格自动区分翠绿 (2,1) 与秋绯 (3,1) 爬山虎叶簇。
                const bool useAutumn = (v.u >= 0.74f) || (bAutumn && v.u >= 0.50f);
                pv.Color = useAutumn ? autumnCol : greenCol;
                pv.Color.A = useAutumn ? 192 : 64;
                pv.UV1 = FVector2D(0.28 * std::clamp(growth01, 0.1, 1.0), 3.0 + double(i % 7) * 0.13);
            }
            pv.UV0 = FVector2D(v.u, v.v);
            const FVector ref = FMath::Abs(pv.Normal.Z) > 0.92f ? FVector::ForwardVector : FVector::UpVector;
            pv.Tangent = FProcMeshTangent(FVector::CrossProduct(ref, pv.Normal).GetSafeNormal(), false);
            Sec.SectionLocalBox += pv.Position;
            Sec.ProcVertexBuffer.Add(pv);
        }
        for (uint32_t k : VM.indices) Sec.ProcIndexBuffer.Add(Base + int32(k));
    }

    // 上传 M_Field 顶点流（偏心同心年轮断面/焦土弹坑/碎岩与岩柱/魔法光环，完整保留线性 RGB 与自发光 A）。
    static void AppendFieldPart(FProcMeshSection& Sec, const ain::flora::TreeMeshPart& Part) {
        if (Part.empty()) return;
        const int32 Base = Sec.ProcVertexBuffer.Num();
        Sec.ProcVertexBuffer.Reserve(Base + int32(Part.verts.size()));
        Sec.ProcIndexBuffer.Reserve(Sec.ProcIndexBuffer.Num() + int32(Part.indices.size()));
        for (const auto& v : Part.verts) {
            FProcMeshVertex pv;
            pv.Position = FieldCM({v.x, v.y, v.z});
            pv.Normal = FieldCM({v.nx, v.ny, v.nz}).GetSafeNormal();
            pv.Color = FColor{uint8(v.rgba >> 16), uint8(v.rgba >> 8), uint8(v.rgba), uint8(v.rgba >> 24)};
            pv.UV0 = FVector2D(v.u, v.v);
            const FVector ref = FMath::Abs(pv.Normal.Z) > 0.92f ? FVector::ForwardVector : FVector::UpVector;
            pv.Tangent = FProcMeshTangent(FVector::CrossProduct(ref, pv.Normal).GetSafeNormal(), false);
            Sec.SectionLocalBox += pv.Position;
            Sec.ProcVertexBuffer.Add(pv);
        }
        for (uint32_t k : Part.indices) Sec.ProcIndexBuffer.Add(Base + int32(k));
    }

    // 生成雷闪弧光、生长翠绿光环、炎爆火浪环与时溯金色光环（均走 M_Field 自发光通道）。
    static void EmitGlowRing(ain::flora::TreeMeshPart& out, ain::V center, double rInner, double rOuter,
                             float cr, float cg, float cb, uint8_t alphaGlow, int segs = 40) {
        const uint32_t col = ain::flora::packSRGB(cr, cg, cb, alphaGlow);
        const uint32_t base = uint32_t(out.verts.size());
        for (int i = 0; i <= segs; ++i) {
            const double ang = 2.0 * ain::pi * double(i) / double(segs);
            const double c = std::cos(ang), s = std::sin(ang);
            out.verts.push_back({float(center.x + c * rInner), float(center.y + s * rInner), float(center.z),
                                 0.f, 0.f, 1.f, 0.5f, 0.5f, 2u, col, 0.f, 0.f});
            out.verts.push_back({float(center.x + c * rOuter), float(center.y + s * rOuter), float(center.z),
                                 0.f, 0.f, 1.f, 0.5f, 0.5f, 2u, col, 0.f, 0.f});
        }
        for (int i = 0; i < segs; ++i) {
            const uint32_t a = base + uint32_t(i * 2);
            out.indices.push_back(a); out.indices.push_back(a + 1); out.indices.push_back(a + 3);
            out.indices.push_back(a); out.indices.push_back(a + 3); out.indices.push_back(a + 2);
        }
    }

    void Sync(const ain::play::Session& s, UMaterialInterface* RealTreeMat, UMaterialInterface* FieldMat) {
        if (!TreeVineMesh || !RingsCraterMesh) return;
        const auto& sim = s.sim;
        const bool anyContent = !sim.trees.empty() || !sim.craters.empty() || !sim.rocks.empty()
                             || !sim.debris.empty() || !sim.vines.empty()
                             || CleaveFlash > 0.01 || BlastFlash > 0.01 || GrowPulse > 0.01 || RewindPulse > 0.01;
        if (!anyContent) {
            TreeVineMesh->SetVisibility(false);
            RingsCraterMesh->SetVisibility(false);
            return;
        }
        if (RealTreeMat) {
            bAtlas4x2 = DetectAtlas4x2(RealTreeMat);
            TreeVineMesh->SetMaterial(0, RealTreeMat);
        }
        if (FieldMat) RingsCraterMesh->SetMaterial(0, FieldMat);

        FProcMeshSection RealSec;
        FProcMeshSection FieldSec;
        ain::flora::TreeMeshPart FieldBuf;

        // 1. 动态活树 / 树桩树皮 / 偏心同心年轮断面 / 倒落树冠。
        for (const auto& tr : sim.trees) {
            const ain::flora::TreeMesh tm = ain::flora::generateLivingTreeMesh(tr, bAtlas4x2);
            AppendRealTreePart(RealSec, tm.barkLeaf);
            AppendRealTreePart(RealSec, tm.felledBarkLeaf);
            AppendFieldPart(FieldSec, tm.stumpCap);
            AppendFieldPart(FieldSec, tm.felledCap);
        }

        // 2. 攀爬爬山虎藤蔓（直接复用 @vine-master 的 LivingVine.h 贴岩/抱干/分叉算法！）。
        for (const auto& gv : sim.vines) {
            if (gv.growth <= 0.02) continue;
            ain::flora::VineState vs;
            vs.vineId = gv.vineId;
            vs.rootPos = gv.rootPos + ain::V{gv.hostRadius + 0.02, 0.0, 0.05};
            vs.initialDir = ain::V{0.35, 0.85, 0.90};
            vs.lightBias = ain::V{0.0, 0.0, 1.0};
            vs.genome.seed = gv.seed;
            vs.genome.ageYears = std::max(0.5, gv.ageYears);
            vs.genome.magicGrowth = gv.growth * 14.0;
            vs.genome.maxLength = std::max(3.2, gv.climbHeight * 1.45);
            vs.genome.stemRadius = 0.042;
            vs.genome.leafScale = 1.25;
            vs.genome.autumnMix = gv.autumn ? 0.72 : 0.12;
            vs.genome.clingDist = 0.045;
            vs.genome.stepSize = 0.26;
            vs.genome.maxBranchDepth = 2;
            vs.genome.maxTotalBranches = 16;
            vs.currentLengthM = vs.genome.maxLength * std::clamp(gv.growth, 0.05, 1.0);
            const auto query = MakeHostSurfaceQuery(gv);
            const ain::flora::VineMesh vm = ain::flora::generateVineMesh(vs, query);
            if (!vm.verts.empty() && !vm.indices.empty()) {
                AppendLivingVineMesh(RealSec, vm, gv.autumn, gv.growth);
            } else {
                // 若某帧角度刚好脱离查询容差，无缝兜底保证藤蔓画面连续可见。
                ain::flora::TreeMeshPart fb;
                ain::destruct::buildFallbackVineMesh(gv, fb, bAtlas4x2);
                AppendRealTreePart(RealSec, fb);
            }
        }

        // 3. 焦土弹坑补丁：精确采样 Geography.h 真实地表高度，保证在平缓坡地上 100% 严丝合缝咬合泥土。
        for (const auto& c : sim.craters) {
            ain::destruct::buildSoilCraterPatchMesh(c, FieldBuf, [](double lx, double ly) {
                return ain::land::field(lx + ain::play::origin.x, ly + ain::play::origin.y) - ain::play::origin.z;
            });
        }

        // 4. 可破坏嶙峋苔藓巨石（深冷青灰玄武岩 + 朝天翠苔 + 爆裂冷蓝灰新鲜断层）。
        for (const auto& rk : sim.rocks) {
            ain::destruct::buildRockBoxMesh(FieldBuf, rk.center + ain::V{0.0, 0.0, rk.halfSize.z * 0.56},
                                            rk.halfSize, {0.0, 0.0, rk.yaw},
                                            0.088f, 0.095f, 0.098f, 0.175f, 0.205f, 0.235f, rk.damage, rk.seed);
        }

        // 5. 翻滚多面体玄武岩碎岩刚体。
        for (const auto& d : sim.debris) {
            ain::destruct::buildRockBoxMesh(FieldBuf, d.pos, d.half, d.angle,
                                            d.r, d.g, d.b, d.cutR, d.cutG, d.cutB, 0.45, d.seed);
        }

        // 6. 极度克制柔和的四阶段微光能量丝环（严禁白色粗塑料呼啦圈常驻草地）：
        //    因 M_Field 自发光 = RGB * (A*4)，故 alpha 严控在 6..26 区间并仅在瞬态爆发期闪烁。
        if (CleaveFlash > 0.35) {
            const float f = float((CleaveFlash - 0.35) / 0.65);
            EmitGlowRing(FieldBuf, TreeALocal + ain::V{0.0, 0.0, 1.15}, 0.52, 0.62 + (1.0 - f) * 1.4,
                         0.95f, 0.80f, 0.35f, uint8_t(f * 26));
        }
        if (GrowPulse > 0.45) {
            const float f = float((GrowPulse - 0.45) / 0.55);
            EmitGlowRing(FieldBuf, TreeBLocal + ain::V{0.0, 0.0, 0.18}, 0.72 + (1.0 - f) * 1.6,
                         0.80 + (1.0 - f) * 1.6, 0.18f, 0.68f, 0.32f, uint8_t(f * 14));
        }
        if (BlastFlash > 0.25) {
            const float f = float((BlastFlash - 0.25) / 0.75);
            EmitGlowRing(FieldBuf, RockRLocal + ain::V{-0.55, -0.35, 0.25}, 0.8 + (1.0 - f) * 2.8,
                         0.94 + (1.0 - f) * 2.8, 0.92f, 0.32f, 0.06f, uint8_t(f * 28));
        }
        if (RewindPulse > 0.04) {
            EmitGlowRing(FieldBuf, StageCenterLocal + ain::V{-0.2, 2.0, 0.22}, 5.8, 5.88,
                         0.78f, 0.56f, 0.16f, uint8_t(RewindPulse * 20), 64);
            EmitGlowRing(FieldBuf, StageCenterLocal + ain::V{-0.2, 2.0, 0.22}, 3.4, 3.45,
                         0.28f, 0.68f, 0.86f, uint8_t(RewindPulse * 14), 48);
        }

        AppendFieldPart(FieldSec, FieldBuf);

        if (RealSec.ProcIndexBuffer.Num() > 0) {
            Complete(TreeVineMesh, RealSec);
            TreeVineMesh->SetVisibility(true);
        } else {
            TreeVineMesh->SetVisibility(false);
        }
        if (FieldSec.ProcIndexBuffer.Num() > 0) {
            Complete(RingsCraterMesh, FieldSec);
            RingsCraterMesh->SetVisibility(true);
        } else {
            RingsCraterMesh->SetVisibility(false);
        }
    }
};
