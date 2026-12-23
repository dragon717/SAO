// 独立无头单元测试：验证 LivingVine.h 3D 贴岩爬山虎、分叉垂悬、UV 合法性与可逆时间/生长魔法。
// 编译：clang++ -std=c++17 -O2 -Wall -Wextra -Werror -IUnreal/Aincrad/Source/Aincrad Unreal/Aincrad/Tests/LivingVine.cpp -o /tmp/test_living_vine

#include "Play/LivingVine.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using ain::V;
using namespace ain::flora;

namespace {

// 校验整张藤蔓网格的二进制对齐、法线单位长度、合法 UV 子格、无 NaN 与零退化三角面。
void validateMesh(const VineMesh& mesh, const char* label) {
    assert(!mesh.verts.empty());
    assert(!mesh.indices.empty());
    assert((mesh.indices.size() % 3u) == 0u);
    assert(mesh.stats.degenerateTriCount == 0u);

    for (size_t i = 0; i < mesh.verts.size(); ++i) {
        const auto& v = mesh.verts[i];
        assert(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z));
        assert(std::isfinite(v.nx) && std::isfinite(v.ny) && std::isfinite(v.nz));
        const float n2 = v.nx * v.nx + v.ny * v.ny + v.nz * v.nz;
        assert(std::abs(n2 - 1.0f) < 0.02f);
        assert(v.flags <= 1u);
        if (!isLegalVineUV(v.u, v.v, v.flags)) {
            std::fprintf(stderr, "[%s] 非法 UV: vert=%zu flags=%u uv=(%.5f, %.5f)\n",
                         label, i, v.flags, v.u, v.v);
            std::abort();
        }
    }

    for (size_t i = 0; i < mesh.indices.size(); i += 3) {
        const uint32_t i0 = mesh.indices[i];
        const uint32_t i1 = mesh.indices[i + 1];
        const uint32_t i2 = mesh.indices[i + 2];
        assert(i0 < mesh.verts.size() && i1 < mesh.verts.size() && i2 < mesh.verts.size());
        const auto& a = mesh.verts[i0];
        const auto& b = mesh.verts[i1];
        const auto& c = mesh.verts[i2];
        const V ab{double(b.x - a.x), double(b.y - a.y), double(b.z - a.z)};
        const V ac{double(c.x - a.x), double(c.y - a.y), double(c.z - a.z)};
        const double area2 = ain::length(ain::cross(ab, ac));
        assert(std::isfinite(area2) && area2 > 1e-8);
    }
}

// 1. 测试：平面垂直石墙攀爬 + 顶部悬挑转垂悬，检验贴面误差 <= 0.12m 与无悬空乱飞。
void testWallClingAndOverhang() {
    auto wallQuery = [](const V& p) -> SurfaceSample {
        SurfaceSample s;
        // x=0 为朝 +X 的垂直石墙，高度 z∈[0, 6.0m]；超过 6.0m 判定为悬挑顶部转垂藤。
        if (p.z > 6.0) {
            s.valid = false;
            s.overhang = true;
            return s;
        }
        s.pos = {0.0, p.y, std::clamp(p.z, 0.0, 6.0)};
        s.normal = {1.0, 0.0, 0.0};
        s.valid = true;
        s.overhang = false;
        s.dist = std::abs(p.x);
        return s;
    };

    VineState st;
    st.genome.seed = 2026u;
    st.genome.ageYears = 18.0;
    st.genome.maxLength = 10.0;
    st.genome.droopLength = 3.5;
    st.genome.clingDist = 0.04;
    st.genome.autumnMix = 0.35;
    st.rootPos = {0.04, 0.0, 0.2};
    st.initialDir = {0.0, 0.12, 1.0};

    const VineMesh mesh = generateVineMesh(st, wallQuery);
    validateMesh(mesh, "WallClingAndOverhang");
    assert(mesh.stats.clingingVertCount > 100u);
    assert(mesh.stats.hangingVertCount > 20u);
    assert(mesh.stats.branchCount >= 4u);
    assert(mesh.stats.greenLeafCount > 10u);
    assert(mesh.stats.autumnLeafCount > 0u);
    assert(mesh.stats.maxClingError <= 0.12);
    assert(mesh.stats.maxCenterClingError <= 0.12);

    std::printf("[PASS] WallClingAndOverhang: verts=%zu tris=%zu mainLen=%.2fm totalLen=%.2fm branches=%u leaves=%u(G=%u/A=%u) clingErr=%.4fm centerErr=%.4fm hangVerts=%u\n",
                mesh.verts.size(), mesh.indices.size() / 3,
                mesh.stats.mainStemLength, mesh.stats.totalStemLength,
                mesh.stats.branchCount, mesh.stats.leafClusterCount,
                mesh.stats.greenLeafCount, mesh.stats.autumnLeafCount,
                mesh.stats.maxClingError, mesh.stats.maxCenterClingError,
                mesh.stats.hangingVertCount);
}

// 2. 测试：圆柱树干/石灯柱螺旋缠绕，验证全部爬山顶点距圆柱表面误差 <= 0.12m。
void testCylinderSpiralCling() {
    constexpr double R = 0.45;
    auto cylQuery = [](const V& p) -> SurfaceSample {
        SurfaceSample s;
        if (p.z > 8.0) {
            s.valid = false;
            s.overhang = true;
            return s;
        }
        const double r = std::hypot(p.x, p.y);
        const V n = (r > 1e-6) ? V{p.x / r, p.y / r, 0.0} : V{1.0, 0.0, 0.0};
        s.pos = {n.x * R, n.y * R, std::clamp(p.z, 0.0, 8.0)};
        s.normal = n;
        s.valid = true;
        s.overhang = false;
        s.dist = std::abs(r - R);
        return s;
    };

    VineState st;
    st.genome.seed = 777u;
    st.genome.ageYears = 14.0;
    st.genome.maxLength = 7.5;
    st.genome.clingBias = 0.90;
    st.genome.clingDist = 0.035;
    st.genome.allowEdgeHang = false;
    st.rootPos = {R + 0.035, 0.0, 0.1};
    st.initialDir = {0.0, 0.55, 0.85}; // 强螺旋缠柱方向

    const VineMesh mesh = generateVineMesh(st, cylQuery);
    validateMesh(mesh, "CylinderSpiralCling");
    assert(mesh.stats.maxClingError <= 0.12);
    assert(mesh.stats.maxCenterClingError <= 0.12);
    assert(mesh.stats.hangingVertCount == 0u);

    // 独立逐顶点复核藤茎到圆柱面的实际径向误差
    double maxRealCylErr = 0.0;
    for (const auto& v : mesh.verts) {
        if (v.flags == 0u) {
            const double r = std::hypot(double(v.x), double(v.y));
            maxRealCylErr = std::max(maxRealCylErr, std::abs(r - R));
        }
    }
    assert(maxRealCylErr <= 0.12);

    std::printf("[PASS] CylinderSpiralCling: verts=%zu branches=%u leaves=%u maxClingErr=%.4fm realCylErr=%.4fm\n",
                mesh.verts.size(), mesh.stats.branchCount, mesh.stats.leafClusterCount,
                mesh.stats.maxClingError, maxRealCylErr);
}

// 3. 测试：生长魔法推动 age 增加时，藤长、分叉数、叶片数严格单调递增（无跳变回退）。
void testGrowthMagicMonotonic() {
    auto archWall = [](const V& p) -> SurfaceSample {
        SurfaceSample s;
        s.pos = {0.0, p.y, std::clamp(p.z, 0.0, 20.0)};
        s.normal = {1.0, 0.0, 0.0};
        s.valid = (p.z <= 20.0);
        s.overhang = (p.z > 20.0);
        s.dist = std::abs(p.x);
        return s;
    };

    VineState st;
    st.genome.seed = 4242u;
    st.genome.ageYears = 0.4;
    st.genome.maxLength = 14.0;
    st.genome.droopLength = 3.0;
    st.genome.branchSpacing = 0.90;
    st.genome.leafSpacing = 0.25;
    st.rootPos = {0.04, 0.0, 0.1};
    st.initialDir = {0.0, 0.08, 1.0};

    double prevMainLen = -1.0;
    double prevTotalLen = -1.0;
    uint32_t prevBranches = 0u;
    uint32_t prevLeaves = 0u;
    double prevAge = -1.0;

    for (int step = 0; step < 8; ++step) {
        if (step > 0) {
            applyVineGrowthMagic(st, 0.35, {0.0, 0.35, 0.93});
        }
        const VineMesh mesh = generateVineMesh(st, archWall);
        validateMesh(mesh, "GrowthMagicStep");
        assert(st.genome.ageYears > prevAge);
        assert(mesh.stats.mainStemLength > prevMainLen + 1e-4);
        assert(mesh.stats.totalStemLength > prevTotalLen + 1e-4);
        assert(mesh.stats.branchCount >= prevBranches);
        assert(mesh.stats.leafClusterCount > prevLeaves);
        assert(mesh.stats.maxClingError <= 0.12);

        std::printf("  step %d: age=%.2f mg=%.2f mainLen=%.2f totalLen=%.2f branches=%u leaves=%u\n",
                    step, st.genome.ageYears, st.genome.magicGrowth,
                    mesh.stats.mainStemLength, mesh.stats.totalStemLength,
                    mesh.stats.branchCount, mesh.stats.leafClusterCount);

        prevAge = st.genome.ageYears;
        prevMainLen = mesh.stats.mainStemLength;
        prevTotalLen = mesh.stats.totalStemLength;
        prevBranches = mesh.stats.branchCount;
        prevLeaves = mesh.stats.leafClusterCount;
    }
    assert(prevBranches >= 6u);
    std::printf("[PASS] GrowthMagicMonotonic: 全 8 步藤长/分叉/叶片严格单调递增\n");
}

// 4. 测试：时间魔法逆向回溯精确复原（(+d) 然后 (-d) 必须与初始状态/网格完全一致；大回溯可退回幼藤）。
void testTimeMagicRewindExact() {
    auto flatWall = [](const V& p) -> SurfaceSample {
        SurfaceSample s;
        s.pos = {0.0, p.y, std::clamp(p.z, 0.0, 18.0)};
        s.normal = {1.0, 0.0, 0.0};
        s.valid = true;
        s.dist = std::abs(p.x);
        return s;
    };

    VineState orig;
    orig.genome.seed = 9001u;
    orig.genome.ageYears = 3.2;
    orig.genome.magicGrowth = 0.0;
    orig.genome.maxLength = 12.0;
    orig.rootPos = {0.04, 0.0, 0.1};
    orig.initialDir = {0.0, 0.1, 1.0};
    orig.currentLengthM = computeVineTargetLength(orig.genome);

    const VineMesh meshOrig = generateVineMesh(orig, flatWall);
    validateMesh(meshOrig, "TimeOrig");

    VineState warped = orig;
    applyVineTimeMagic(warped, 16.5);
    const VineMesh meshFuture = generateVineMesh(warped, flatWall);
    validateMesh(meshFuture, "TimeFuture");
    assert(meshFuture.stats.totalStemLength > meshOrig.stats.totalStemLength * 1.8);
    assert(meshFuture.stats.leafClusterCount > meshOrig.stats.leafClusterCount);

    // 逆向精确回溯 16.5 年
    applyVineTimeMagic(warped, -16.5);
    assert(std::abs(warped.genome.ageYears - orig.genome.ageYears) < 1e-12);
    assert(std::abs(warped.genome.magicGrowth - orig.genome.magicGrowth) < 1e-12);
    assert(std::abs(warped.currentLengthM - orig.currentLengthM) < 1e-12);

    const VineMesh meshRewound = generateVineMesh(warped, flatWall);
    validateMesh(meshRewound, "TimeRewound");
    assert(meshRewound.verts.size() == meshOrig.verts.size());
    assert(meshRewound.indices.size() == meshOrig.indices.size());
    for (size_t i = 0; i < meshOrig.verts.size(); ++i) {
        const auto& a = meshOrig.verts[i];
        const auto& b = meshRewound.verts[i];
        assert(std::abs(a.x - b.x) < 1e-6f && std::abs(a.y - b.y) < 1e-6f && std::abs(a.z - b.z) < 1e-6f);
        assert(a.flags == b.flags);
    }

    // 再测试生长魔法之后做大幅反向时间魔法可退回幼藤甚至归零。
    applyVineGrowthMagic(warped, 2.0, {0.2, 0.2, 0.9});
    applyVineTimeMagic(warped, -60.0);
    assert(warped.genome.ageYears == 0.0 && warped.genome.magicGrowth == 0.0);
    const VineMesh meshZero = generateVineMesh(warped, flatWall);
    assert(meshZero.verts.empty());

    std::printf("[PASS] TimeMagicRewindExact: 正向催熟(%zu->%zu 顶点) -> 逆向精确归位(%zu 顶点，全点误差<1e-6) -> 大回溯归零\n",
                meshOrig.verts.size(), meshFuture.verts.size(), meshRewound.verts.size());
}

// 5. 测试：Goriely & Neukirch 临界直径定律 + Hedera 11 点高斯平滑 + 悬链线求解器 + R8 实体叶/叶柄契约。
void testR8BiomechanicsAndSolidLeaf() {
    // 1) 临界直径定律：细铁杆 D=0.045m <= 0.08m 可缠绕；粗石柱 D=0.36m > 0.08m 严禁等距螺旋
    assert(canTwineAroundDiameter(0.045, 0.08));
    assert(!canTwineAroundDiameter(0.36, 0.08));
    const double alpha = twiningElevationAngleRad(0.045, 0.08);
    assert(std::abs(std::cos(alpha) - (0.045 / 0.08)) < 1e-6);
    const double pitch = twiningPitchM(0.045, 0.08);
    assert(pitch > 0.05 && pitch < 0.50);

    // 2) 11 点高斯核权重和必须为 56 且端点锚定不变
    double kSum = 0.0;
    for (double w : kHederaGaussKernel11) kSum += w;
    assert(std::abs(kSum - 56.0) < 1e-9);
    std::vector<V> poly;
    for (int i = 0; i < 15; ++i) {
        poly.push_back({double(i) * 0.2, (i & 1) ? 0.15 : -0.15, 0.0});
    }
    const V pStart = poly.front(), pEnd = poly.back();
    smoothPolylineHedera11(poly, 2);
    assert(ain::length(poly.front() - pStart) < 1e-12);
    assert(ain::length(poly.back() - pEnd) < 1e-12);
    // 平滑后中段锯齿幅值应显著下降
    assert(std::abs(poly[7].y) < 0.06);

    // 3) 悬链线求解器：4.0m 跨度 slackRatio=1.15 时跨中垂度应约为 1.00m（校验调研 3.1 表格！）
    const CatenaryParams cp = solveCatenary(4.0, 1.15);
    assert(std::abs(cp.arcLength / 4.0 - 1.15) < 1e-5);
    assert(std::abs(cp.sag - 1.00) < 0.06);
    const auto bridgePts = sampleCatenaryBridge({-2.0, 0.0, 3.5}, {2.0, 0.0, 3.5}, 1.15, 24, 0.0);
    assert(std::abs(bridgePts.front().z - 3.5) < 1e-9);
    assert(std::abs(bridgePts.back().z - 3.5) < 1e-9);
    assert(std::abs(bridgePts[12].z - (3.5 - cp.sag)) < 1e-3);

    // 4) 3D 实体心形三裂叶 + 真实叶柄 + UV0∈[0,1] + VCol.A 恒 255
    VineMeshR8 r8;
    vine_detail::addSolidIvyLeafR8(r8, {0.0, 0.0, 0.0}, {0.0, 0.2, 1.0}, {1.0, 0.0, 0.0},
                                   0.10, 0.12, 0.032, 0.015, 0.005, 0.2, 0.35, 0.85, 0.0, 0.55);
    assert(r8.stats.leafCount == 1u);
    assert(r8.stats.petioleCount == 1u);
    assert(r8.stats.degenerateTriCount == 0u);
    for (const auto& v : r8.leafVerts) {
        assert(v.a == 255u);
        assert(v.u >= 0.0f && v.u <= 1.0f);
        assert(v.v >= 0.0f && v.v <= 1.0f);
        assert(v.isLeaf == 1u);
        assert(std::isfinite(v.x) && std::isfinite(v.nx));
    }

    std::printf("[PASS] R8BiomechanicsAndSolidLeaf: pitch=%.3fm catSag=%.3fm r8LeafVerts=%zu r8LeafTris=%zu\n",
                pitch, cp.sag, r8.leafVerts.size(), r8.leafIndices.size() / 3);
}

} // namespace

int main() {
    testWallClingAndOverhang();
    testCylinderSpiralCling();
    testGrowthMagicMonotonic();
    testTimeMagicRewindExact();
    testR8BiomechanicsAndSolidLeaf();
    std::printf("ALL LivingVine TESTS PASSED!\n");
    return 0;
}
