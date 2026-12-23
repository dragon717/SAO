// 三段梯级瀑布水幕与双股分水宽幕构建器（仅 Mac SM6 编译运行）。
// 为什么独立成 People/Waterfalls.inl：
// 1) 与 Geography.h::dreamWaterfallStages() 严格共享同一几何真值，避免 DreamLighting.inl、
//    Context.cpp 崖壁分水礁与 VineDressing.cpp 垂藤各写一套坐标造成穿模或错位；
// 2) 零文件冲突：DreamLighting.inl 仅需 #include 并调用 BuildDreamWaterfalls(...)。
#if !AINCRAD_VISIONOS

// 返回指定阶次瀑布在瀑底水潭的参考入水点，供雾团、反弹光与彩虹光晕对齐。
inline ain::V DreamWaterfallSplashPoint(int StageId) {
    for (const auto& St : ain::land::dreamWaterfallStages()) {
        if (St.stage == StageId) return St.botCenter;
    }
    return ain::V{-52.0, -2858.0, 8.20};
}

// 统一构建全部 3 段梯级瀑布弧形水幕网格：
// - Stage 1（上瀑）：高崖源头飞瀑 + 外层轻纱水帘；
// - Stage 2（中瀑双叠宽幕，L3 主景）：南北双股分水宽幕绕开中央苔藓分水礁 {-63,-2858} +
//   双股轻纱雾帘 + 顶部撞礁翻卷溢流薄帘；
// - Stage 3（下瀑跌水）：S 弯后阔面滚沫跌水 + 外层飞沫薄纱。
inline UProceduralMeshComponent* BuildDreamWaterfalls(
    AActor* Stage,
    UMaterialInterface* Mat,
    int32 SortPriority = 2) {
    if (!Stage || !Mat) return nullptr;

    FProcMeshSection Sec;
    Sec.bEnableCollision = false;

    auto WorldToUE = [](const ain::V& WorldM) {
        return FieldCM(WorldM - field::origin);
    };

    // 沿任意起点->终点向量生成抛物线弧形水幕。
    // lateralOffset/lateralSplay 用于中瀑双股绕开分水礁；vMin/vMax 支持裁剪顶部溢流薄帘；
    // plungeDepth 让水幕底缘深深扎入下游水面以下，杜绝低视角悬空底边。
    auto AddCurtain = [&](const ain::V& TopCenter, const ain::V& BotCenter,
                          double HalfW, double OutBulge, double PlungeDepth,
                          double LateralOffset, double LateralSplay,
                          double VMin, double VMax, int32 SegU, int32 SegV) {
        const ain::V dXY{BotCenter.x - TopCenter.x, BotCenter.y - TopCenter.y, 0.0};
        const double horizSpan = ain::length(dXY);
        if (horizSpan < 1e-3) return;
        const ain::V horizDir = dXY / horizSpan;
        // 逻辑坐标系 (X东, Y北, Z上) 下 cross(Z, horizDir) 指向水流左侧（向东流时为北岸 +Y）。
        const ain::V sideDir = ain::unit(ain::cross(ain::V{0.0, 0.0, 1.0}, horizDir));
        const double zBot = BotCenter.z - PlungeDepth;
        const int32 BaseVert = Sec.ProcVertexBuffer.Num();

        for (int32 j = 0; j <= SegV; ++j) {
            const double localV = double(j) / double(SegV);
            const double v = VMin + (VMax - VMin) * localV;
            const double xyFrac = std::pow(std::max(v, 0.0), 0.78);
            // 二次加速模拟重力自由落体抛物线，顶部平缓吐水、中下部疾速垂直砸落。
            const double zFrac = 0.14 * v + 0.86 * v * v;
            const double arch = OutBulge * std::sin(v * ain::pi);
            const double splay = LateralOffset + LateralSplay * std::sin(v * ain::pi);
            const ain::V spine = TopCenter + horizDir * (horizSpan * xyFrac + arch) + sideDir * splay;
            const double curZ = TopCenter.z + (zBot - TopCenter.z) * zFrac;
            const double curHW = HalfW * (0.94 + 0.15 * v);

            for (int32 i = 0; i <= SegU; ++i) {
                const double u = double(i) / double(SegU);
                const double s = u * 2.0 - 1.0;
                // 横向中腹略微外鼓，塑造丰满立体水柱感而非平板贴片。
                const double bulge = (1.0 - s * s) * 0.95 * std::sin(v * ain::pi);
                const ain::V wp = ain::V{spine.x, spine.y, curZ} + sideDir * (s * curHW) + horizDir * bulge;

                FProcMeshVertex Vtx;
                Vtx.Position = WorldToUE(wp);
                const ain::V tangV = ain::unit(
                    horizDir * (horizSpan * 0.78) +
                    ain::V{0.0, 0.0, (zBot - TopCenter.z) * (0.14 + 1.72 * v)});
                // FieldCM 交换 X/Y，逻辑 cross(tangV, sideDir) 指向水幕外表面与上方，供光照与菲涅尔正确受光。
                const ain::V nrmW = ain::unit(ain::cross(tangV, sideDir));
                Vtx.Normal = FieldCM(nrmW).GetSafeNormal();
                Vtx.Tangent = FProcMeshTangent(FieldCM(sideDir).GetSafeNormal(), false);
                Vtx.UV0 = FVector2D(u, localV);
                Vtx.Color = FColor::White;
                Sec.SectionLocalBox += Vtx.Position;
                Sec.ProcVertexBuffer.Add(Vtx);
            }
        }

        const int32 Stride = SegU + 1;
        for (int32 j = 0; j < SegV; ++j) {
            for (int32 i = 0; i < SegU; ++i) {
                const int32 a = BaseVert + j * Stride + i;
                const int32 b = a + 1;
                const int32 c = a + Stride;
                const int32 d = c + 1;
                Sec.ProcIndexBuffer.Add(a);
                Sec.ProcIndexBuffer.Add(c);
                Sec.ProcIndexBuffer.Add(b);
                Sec.ProcIndexBuffer.Add(b);
                Sec.ProcIndexBuffer.Add(c);
                Sec.ProcIndexBuffer.Add(d);
            }
        }
    };

    for (const auto& St : ain::land::dreamWaterfallStages()) {
        if (St.hasDividerReef && St.reefHalfW > 0.1) {
            // 中瀑双叠宽幕（L3 主景）：按分水礁半宽切分为南北两股 roaring 瀑布，
            // 内缘略微搭接礁石湿壁（重叠 ~0.55m 交由 M_Waterfall 噪声边缘羽化），杜绝礁侧露空气缝。
            const double innerGap = std::max(1.2, St.reefHalfW - 0.55);
            const double streamW = std::max(3.2, St.halfWidth - innerGap);
            const double streamHW = streamW * 0.5;
            const double offset = innerGap + streamHW;
            const double plunge = 3.0;

            for (double side : {1.0, -1.0}) {
                // 主体高对比拉丝水流（略微贴合礁壁两侧湿面，留出完整清晰的苔藓分水礁顶与背岩）
                AddCurtain(St.topCenter, St.botCenter, streamHW, St.outBulge, plunge,
                           side * offset, side * 0.55, 0.0, 1.0, 22, 38);
                // 外层蓬松水雾轻纱（略微前移 0.95m，承载彩虹水雾折射与立体纵深）
                AddCurtain(St.topCenter, St.botCenter, streamHW * 0.90, St.outBulge + 0.95, plunge,
                           side * offset, side * 0.72, 0.0, 1.0, 16, 24);
                // R6.5 精修：移除原跨越礁顶正中的平直水平白色桥条（在 f010/f055 显得像悬空纸板），
                // 改为紧贴分水礁两侧湿润弧面斜向溅散的碎沫薄纱（v=0.14..0.92），让礁顶苍苔与藤蔓彻底敞亮！
                AddCurtain(St.topCenter, St.botCenter, 1.65, St.outBulge + 0.55, plunge * 0.45,
                           side * (St.reefHalfW + 0.42), side * 0.95, 0.14, 0.94, 10, 18);
            }
        } else {
            const double plunge = (St.stage == 1) ? 1.8 : 1.15;
            const int32 segU = (St.stage == 1) ? 28 : 24;
            const int32 segV = (St.stage == 1) ? 30 : 20;
            // R6.5 精修：Stage 3 下瀑顶缘略向后上延 0.8m 并微埋入上游水面 0.18m，
            // 配合 M_Waterfall 强噪声羽化 topEdge，彻底消除 dream_maple_ginkgo_f168 尺子般的直角切线！
            ain::V topPt = St.topCenter;
            if (St.stage == 3) {
                const ain::V dXY = ain::unit(ain::V{St.botCenter.x - St.topCenter.x, St.botCenter.y - St.topCenter.y, 0.0});
                topPt = topPt - dXY * 1.10 + ain::V{0.0, 0.0, -0.18};
            }
            // 主水幕
            AddCurtain(topPt, St.botCenter, St.halfWidth, St.outBulge, plunge,
                       0.0, 0.0, 0.0, 1.0, segU, segV);
            // 外层轻纱水帘，增添逆光雾光与微彩虹层次
            AddCurtain(topPt, St.botCenter, St.halfWidth * 0.90, St.outBulge + 0.78, plunge,
                       0.0, 0.0, 0.0, 1.0, 18, (St.stage == 1) ? 22 : 16);
        }
    }

    auto* Mesh = FieldMesh(Stage, Mat, false);
    Mesh->SetTranslucentSortPriority(SortPriority);
    Complete(Mesh, Sec);
    return Mesh;
}

#endif // !AINCRAD_VISIONOS
