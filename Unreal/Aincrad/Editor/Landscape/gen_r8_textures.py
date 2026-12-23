"""生成 R8 实体叶片与树皮/藤茎程序化高精度贴图（纯 NumPy + 标准库 PNG 编码，零 PIL 依赖）。

产出（位于 Editor/Landscape/，随后由 build_r8_foliage_mats.py 导入至 /Game/Runtime/FoliageR8/）：
1) T_R8_LeafThickness.png (1024x1024 RGBA, 线性数据 sRGB=False)：
   - UV0 契约严格匹配 UE（PNG 第 0 行对应 v=0.0 叶柄基部，底行对应 v=1.0 叶尖，u=0.5 为中轴）；
   - R: Maple（红枫掌状五裂主/侧脉 + 有机细脉网，归一化物理厚度 0.10..1.00）；
   - G: Ginkgo（银杏放射状二分叉扇脉 + 柔和中央缺刻，归一化物理厚度 0.10..1.00）；
   - B: Ivy（常春藤/爬山虎心形三裂主/侧/网脉，归一化物理厚度 0.10..1.00）；
   - A: 三通道均值参考厚度。
2) T_R8_LeafNormal.png (2048x2048 RGB, TC_NORMALMAP, 2x2 四宫格每格完整 1024x1024)：
   - (0,0) Maple, (1,0) Ginkgo, (0,1) Ivy, (1,1) 中性法线；
   - 基于同一套厚度高度场计算柔顺的 DirectX 切线空间法线，严禁高频正弦平面条纹！
3) T_R8_BarkStem.png (1024x1024 RGBA, 无缝平铺高度/肌理)：
   - R: Maple 纵裂灰褐树皮高度, G: Ginkgo 深棱软木质树皮高度, B: VineStem 扭曲纤维老木质藤茎高度, A: 纤维微粒。
4) T_R8_BarkNormal.png (2048x2048 RGB, TC_NORMALMAP, 2x2 无缝平铺法线)：
   - (0,0) Maple, (1,0) Ginkgo, (0,1) VineStem。

运行方式：
  /Applications/Blender.app/Contents/Resources/5.3/python/bin/python3.13 gen_r8_textures.py
"""
from pathlib import Path
import struct
import zlib
import numpy as np

OUT_DIR = Path(__file__).resolve().parent


def write_png(path: Path, arr: np.ndarray) -> None:
    """用标准库 zlib/struct 写入 8-bit RGB 或 RGBA PNG（无外部依赖）。"""
    assert arr.dtype == np.uint8 and arr.ndim == 3 and arr.shape[2] in (3, 4)
    h, w, c = arr.shape
    color_type = 2 if c == 3 else 6
    # 每行前加 filter=0 字节
    raw = np.concatenate([np.zeros((h, 1), dtype=np.uint8), arr.reshape(h, w * c)], axis=1)
    compressed = zlib.compress(raw.tobytes(), level=6)

    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, color_type, 0, 0, 0)
    png_bytes = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", compressed) + chunk(b"IEND", b"")
    path.write_bytes(png_bytes)
    print(f"Wrote {path.name} ({w}x{h}x{c}, {len(png_bytes):,} bytes)")


def smoothstep(edge0: float, edge1: float, x: np.ndarray) -> np.ndarray:
    t = np.clip((x - edge0) / max(edge1 - edge0, 1e-6), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def value_noise_2d(u: np.ndarray, v: np.ndarray, freq_x: int, freq_y: int, seed: int, tile: bool = False) -> np.ndarray:
    """平滑双三次插值值噪声，支持无缝平铺（tile=True），避免正弦条纹伪影。"""
    rng = np.random.default_rng(seed)
    grid = rng.random((freq_y, freq_x), dtype=np.float32)
    x = u * freq_x
    y = v * freq_y
    ix = np.floor(x).astype(np.int32)
    iy = np.floor(y).astype(np.int32)
    fx = (x - ix).astype(np.float32)
    fy = (y - iy).astype(np.float32)
    # quintic fade 避免二阶导不连续
    sx = fx * fx * fx * (fx * (fx * 6.0 - 15.0) + 10.0)
    sy = fy * fy * fy * (fy * (fy * 6.0 - 15.0) + 10.0)
    if tile:
        x0 = ix % freq_x
        x1 = (ix + 1) % freq_x
        y0 = iy % freq_y
        y1 = (iy + 1) % freq_y
    else:
        x0 = np.clip(ix, 0, freq_x - 1)
        x1 = np.clip(ix + 1, 0, freq_x - 1)
        y0 = np.clip(iy, 0, freq_y - 1)
        y1 = np.clip(iy + 1, 0, freq_y - 1)
    v00 = grid[y0, x0]
    v10 = grid[y0, x1]
    v01 = grid[y1, x0]
    v11 = grid[y1, x1]
    return (v00 * (1.0 - sx) + v10 * sx) * (1.0 - sy) + (v01 * (1.0 - sx) + v11 * sx) * sy


def fbm_2d(u: np.ndarray, v: np.ndarray, base_fx: int, base_fy: int, octaves: int, seed: int, tile: bool = False) -> np.ndarray:
    acc = np.zeros_like(u, dtype=np.float32)
    amp = 0.5
    norm = 0.0
    for i in range(octaves):
        acc += amp * value_noise_2d(u, v, base_fx * (2 ** i), base_fy * (2 ** i), seed + i * 31, tile=tile)
        norm += amp
        amp *= 0.5
    return acc / max(norm, 1e-6)


def capsule_ridge(
    u: np.ndarray,
    v: np.ndarray,
    p0: tuple[float, float],
    p1: tuple[float, float],
    w0: float,
    w1: float,
    amp0: float,
    amp1: float,
    curve: float = 0.0,
) -> np.ndarray:
    """绘制带弧度、线性锥度与高斯剖面的叶脉脊线。"""
    vx = p1[0] - p0[0]
    vy = p1[1] - p0[1]
    seg_len2 = vx * vx + vy * vy
    if seg_len2 < 1e-8:
        return np.zeros_like(u, dtype=np.float32)
    inv_len2 = 1.0 / seg_len2
    t = np.clip(((u - p0[0]) * vx + (v - p0[1]) * vy) * inv_len2, 0.0, 1.0)
    # 沿法线方向施加二次弧度偏移
    seg_len = float(np.sqrt(seg_len2))
    nx = -vy / seg_len
    ny = vx / seg_len
    bend = 4.0 * t * (1.0 - t) * curve
    cx = p0[0] + vx * t + nx * bend
    cy = p0[1] + vy * t + ny * bend
    dist = np.sqrt((u - cx) ** 2 + (v - cy) ** 2)
    w = w0 + (w1 - w0) * t
    amp = amp0 + (amp1 - amp0) * t
    # 圆润脊线剖面：主脉截面饱满但不生硬锯齿
    return amp * np.exp(-(dist / np.maximum(w, 1e-4)) ** 2.1)


def height_to_normal(height: np.ndarray, strength: float, tile: bool = False) -> np.ndarray:
    """将高度场转为 DirectX 切线空间法线图（UE 默认绿色通道 Y-down）。"""
    if tile:
        dh_dx = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * 0.5
        dh_dy = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * 0.5
    else:
        dh_dy, dh_dx = np.gradient(height)
    nx = -dh_dx * strength
    # PNG 行号增大即 UE UV.y 增大，DirectX 切线空间下坡面法线 Y 分量取正或负需保持与凹凸一致
    ny = dh_dy * strength
    nz = np.ones_like(height, dtype=np.float32)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz + 1e-8)
    rgb = np.stack([nx * inv_len * 0.5 + 0.5, ny * inv_len * 0.5 + 0.5, nz * inv_len * 0.5 + 0.5], axis=-1)
    return np.clip(rgb * 255.0 + 0.5, 0.0, 255.0).astype(np.uint8)


def build_maple_thickness(u: np.ndarray, v: np.ndarray) -> np.ndarray:
    """红枫掌状五裂主/侧/细脉物理厚度场（0.10 嫩缘 .. 0.22 薄叶肉 .. 0.45 侧脉 .. 1.00 主脉基部）。"""
    # 基础薄叶肉 + 叶缘嫩化：距中心与基部渐薄，呈现 55%~78% 透光渐变
    dx = u - 0.5
    dy = v - 0.44
    radial = np.sqrt((dx * 1.15) ** 2 + (dy * 1.05) ** 2)
    base_lamina = 0.23 - 0.11 * smoothstep(0.18, 0.55, radial)
    # 轻微有机细胞起伏（非正弦条纹）
    organic = fbm_2d(u, v, 8, 8, 4, seed=101, tile=False)
    cell_vein = 1.0 - np.abs(fbm_2d(u, v, 18, 18, 3, seed=211, tile=False) * 2.0 - 1.0)
    lamina = base_lamina + (organic - 0.5) * 0.03 + smoothstep(0.78, 0.96, cell_vein) * 0.045

    vein = np.zeros_like(u, dtype=np.float32)
    origin = (0.5, 0.015)
    # 短粗叶柄基座
    vein = np.maximum(vein, capsule_ridge(u, v, (0.5, 0.0), (0.5, 0.11), 0.022, 0.014, 1.0, 0.88))

    # 5 条主掌脉：中央主裂、左右上侧裂、左右下侧裂
    lobes = [
        ((0.50, 0.96), 0.0125, 0.0028, 0.92, 0.26, 0.008),
        ((0.15, 0.72), 0.0105, 0.0025, 0.82, 0.24, -0.026),
        ((0.85, 0.72), 0.0105, 0.0025, 0.82, 0.24, 0.026),
        ((0.08, 0.34), 0.0082, 0.0022, 0.68, 0.20, -0.022),
        ((0.92, 0.34), 0.0082, 0.0022, 0.68, 0.20, 0.022),
    ]
    for tip, w0, w1, a0, a1, crv in lobes:
        vein = np.maximum(vein, capsule_ridge(u, v, origin, tip, w0, w1, a0, a1, curve=crv))
        # 沿每条主脉派生羽状二级侧脉
        vx, vy = tip[0] - origin[0], tip[1] - origin[1]
        vlen = float(np.sqrt(vx * vx + vy * vy))
        dx_u, dy_u = vx / vlen, vy / vlen
        px_u, py_u = -dy_u, dx_u
        for k, frac in enumerate((0.24, 0.40, 0.56, 0.72, 0.84)):
            bx = origin[0] + vx * frac
            by = origin[1] + vy * frac
            side_len = vlen * (0.26 - 0.14 * frac)
            for sgn in (-1.0, 1.0):
                ang_x = dx_u * 0.56 + px_u * sgn * 0.83
                ang_y = dy_u * 0.56 + py_u * sgn * 0.83
                ex = bx + ang_x * side_len
                ey = by + ang_y * side_len
                w_s = 0.0046 * (1.0 - 0.45 * frac)
                a_s = (0.48 - 0.16 * frac) * (0.94 if k % 2 == 0 else 0.84)
                # 负号让羽状侧脉顺着叶肉弧度自然前拱指向裂片叶尖，避免反弯
                vein = np.maximum(vein, capsule_ridge(u, v, (bx, by), (ex, ey), w_s, 0.0014, a_s, 0.14, curve=-sgn * 0.012))

    return np.clip(np.maximum(lamina, lamina * 0.65 + vein * 0.88), 0.10, 1.00)


def build_ginkgo_thickness(u: np.ndarray, v: np.ndarray) -> np.ndarray:
    """银杏放射状二分叉扇脉厚度场（极少横向网脉，突出经典扇面放射韵律）。"""
    dx = u - 0.5
    dy = np.maximum(v - 0.01, 0.001)
    r = np.sqrt(dx * dx + dy * dy)
    # 扇面基部厚、外缘薄，体现通透琥珀金叶缘
    base_lamina = 0.24 - 0.12 * smoothstep(0.16, 0.90, r)
    # 中央微缺刻轻度变薄
    cleft = np.exp(-((dx / 0.045) ** 2)) * smoothstep(0.62, 0.92, v)
    base_lamina -= cleft * 0.05
    organic = fbm_2d(u, v, 6, 6, 3, seed=307, tile=False)
    lamina = base_lamina + (organic - 0.5) * 0.025

    vein = np.zeros_like(u, dtype=np.float32)
    origin = (0.5, 0.012)
    vein = np.maximum(vein, capsule_ridge(u, v, (0.5, 0.0), (0.5, 0.10), 0.020, 0.012, 0.96, 0.82))

    # 递归二分叉扇脉（左右两半独立避开中央缺刻）
    def branch(p0: tuple[float, float], ang: float, r0: float, r1: float, depth: int, curve: float):
        nonlocal vein
        p1 = (origin[0] + float(np.sin(ang)) * r1, origin[1] + float(np.cos(ang)) * r1)
        w0 = 0.0058 * (0.72 ** depth)
        w1 = 0.0038 * (0.72 ** depth)
        a0 = 0.62 * (0.78 ** depth)
        a1 = 0.44 * (0.78 ** depth)
        vein = np.maximum(vein, capsule_ridge(u, v, p0, p1, w0, w1, a0, a1, curve=curve))
        if depth < 3:
            spread = 0.062 * (0.76 ** depth)
            next_r = r1 + (0.28 if depth == 0 else (0.24 if depth == 1 else 0.19))
            branch(p1, ang - spread, r1, next_r, depth + 1, curve * 0.55 - 0.003)
            branch(p1, ang + spread, r1, next_r, depth + 1, curve * 0.55 + 0.003)

    root_angles = (-0.78, -0.52, -0.27, -0.09, 0.09, 0.27, 0.52, 0.78)
    for ang in root_angles:
        start_pt = (origin[0] + float(np.sin(ang)) * 0.05, origin[1] + float(np.cos(ang)) * 0.05)
        branch(start_pt, ang, 0.05, 0.28, 0, float(np.sign(ang)) * 0.010)

    return np.clip(np.maximum(lamina, lamina * 0.68 + vein * 0.85), 0.10, 1.00)


def build_ivy_thickness(u: np.ndarray, v: np.ndarray) -> np.ndarray:
    """常春藤/爬山虎心形三裂主侧脉厚度场（角质层偏厚，主脉立体且带浅色叶脉网）。"""
    dx = u - 0.5
    dy = v - 0.42
    radial = np.sqrt((dx * 1.12) ** 2 + (dy * 1.06) ** 2)
    base_lamina = 0.25 - 0.12 * smoothstep(0.18, 0.56, radial)
    organic = fbm_2d(u, v, 8, 8, 4, seed=409, tile=False)
    net = 1.0 - np.abs(fbm_2d(u, v, 16, 16, 3, seed=521, tile=False) * 2.0 - 1.0)
    lamina = base_lamina + (organic - 0.5) * 0.03 + smoothstep(0.75, 0.95, net) * 0.055

    vein = np.zeros_like(u, dtype=np.float32)
    origin = (0.5, 0.03)
    vein = np.maximum(vein, capsule_ridge(u, v, (0.5, 0.0), (0.5, 0.12), 0.022, 0.015, 0.98, 0.88))

    # 主叶脉 + 两侧裂基脉 + 两对基部短下脉
    main_veins = [
        ((0.50, 0.96), 0.0130, 0.0028, 0.94, 0.28, 0.005),
        ((0.12, 0.58), 0.0105, 0.0025, 0.82, 0.24, -0.032),
        ((0.88, 0.58), 0.0105, 0.0025, 0.82, 0.24, 0.032),
        ((0.18, 0.18), 0.0072, 0.0022, 0.56, 0.18, -0.020),
        ((0.82, 0.18), 0.0072, 0.0022, 0.56, 0.18, 0.020),
    ]
    for tip, w0, w1, a0, a1, crv in main_veins:
        vein = np.maximum(vein, capsule_ridge(u, v, origin, tip, w0, w1, a0, a1, curve=crv))

    # 中央主脉两侧上扬拱形侧脉（curve 取 -sgn 让脉络自然朝叶尖上拱）
    for frac, length in ((0.28, 0.26), (0.46, 0.24), (0.64, 0.19), (0.79, 0.12)):
        by = origin[1] + (0.96 - origin[1]) * frac
        for sgn in (-1.0, 1.0):
            ex = 0.5 + sgn * length
            ey = by + length * 0.72
            vein = np.maximum(
                vein,
                capsule_ridge(u, v, (0.5, by), (ex, ey), 0.0052 * (1.0 - 0.35 * frac), 0.0016, 0.54 - 0.15 * frac, 0.15, curve=-sgn * 0.015),
            )

    return np.clip(np.maximum(lamina, lamina * 0.64 + vein * 0.88), 0.10, 1.00)


def build_bark_channels(u: np.ndarray, v: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """无缝平铺树皮/老木质藤茎高度通道：Maple 纵裂、Ginkgo 深棱软木、VineStem 螺旋纤维。"""
    # 轻微横向域扭曲让纵向沟壑自然交错不笔直
    warp_m = fbm_2d(u, v, 4, 2, 3, seed=601, tile=True) - 0.5
    u_m = (u + warp_m * 0.06) % 1.0
    ridge_m = fbm_2d(u_m, v, 14, 3, 4, seed=613, tile=True)
    fissure_m = smoothstep(0.24, 0.68, ridge_m)
    fine_m = fbm_2d(u_m, v, 48, 12, 2, seed=631, tile=True)
    maple_h = np.clip(fissure_m * 0.76 + fine_m * 0.24, 0.0, 1.0)

    warp_g = fbm_2d(u, v, 5, 2, 3, seed=701, tile=True) - 0.5
    u_g = (u + warp_g * 0.08) % 1.0
    ridge_g = fbm_2d(u_g, v, 10, 2, 4, seed=719, tile=True)
    # 银杏树皮偏深纵棱软木质感
    corky_g = np.power(np.clip(ridge_g, 0.0, 1.0), 0.82)
    fissure_g = smoothstep(0.32, 0.62, corky_g)
    fine_g = fbm_2d(u_g, v, 40, 10, 2, seed=739, tile=True)
    ginkgo_h = np.clip(fissure_g * 0.82 + fine_g * 0.18, 0.0, 1.0)

    # 老木质藤茎：轻微螺旋扭转纤维（tile-safe：v 乘整数 1.0）
    u_v = (u + v * 1.0 + (fbm_2d(u, v, 4, 4, 2, seed=809, tile=True) - 0.5) * 0.05) % 1.0
    fiber_v = fbm_2d(u_v, v, 20, 4, 4, seed=821, tile=True)
    node_ring = 0.08 * np.exp(-(((v * 4.0) % 1.0 - 0.5) / 0.09) ** 2)
    vine_h = np.clip(smoothstep(0.22, 0.78, fiber_v) * 0.84 + node_ring + fine_m * 0.10, 0.0, 1.0)

    grain = np.clip(0.5 * fine_m + 0.5 * fine_g, 0.0, 1.0)
    return maple_h, ginkgo_h, vine_h, grain


def main() -> None:
    size = 1024
    # 严格对应 UE UV 方向：PNG row=0 -> v=0.0 (叶柄基部)，row=size-1 -> v=1.0 (叶尖)
    lin = np.linspace(0.0, 1.0, size, dtype=np.float32)
    uu, vv = np.meshgrid(lin, lin)

    maple_t = build_maple_thickness(uu, vv)
    ginkgo_t = build_ginkgo_thickness(uu, vv)
    ivy_t = build_ivy_thickness(uu, vv)
    avg_t = np.clip((maple_t + ginkgo_t + ivy_t) / 3.0, 0.10, 1.00)

    thick_rgba = np.stack([maple_t, ginkgo_t, ivy_t, avg_t], axis=-1)
    thick_u8 = np.clip(thick_rgba * 255.0 + 0.5, 0.0, 255.0).astype(np.uint8)
    write_png(OUT_DIR / "T_R8_LeafThickness.png", thick_u8)

    # 2048x2048 四宫格切线空间法线（每格完整 1024x1024，零压缩失真）
    leaf_norm_atlas = np.empty((size * 2, size * 2, 3), dtype=np.uint8)
    leaf_norm_atlas[0:size, 0:size] = height_to_normal(maple_t, strength=6.5, tile=False)
    leaf_norm_atlas[0:size, size:size * 2] = height_to_normal(ginkgo_t, strength=5.8, tile=False)
    leaf_norm_atlas[size:size * 2, 0:size] = height_to_normal(ivy_t, strength=7.2, tile=False)
    leaf_norm_atlas[size:size * 2, size:size * 2] = np.array([128, 128, 255], dtype=np.uint8)
    write_png(OUT_DIR / "T_R8_LeafNormal.png", leaf_norm_atlas)

    # 无缝平铺树皮与藤茎高度/法线
    maple_h, ginkgo_h, vine_h, grain = build_bark_channels(uu, vv)
    bark_rgba = np.stack([maple_h, ginkgo_h, vine_h, grain], axis=-1)
    write_png(OUT_DIR / "T_R8_BarkStem.png", np.clip(bark_rgba * 255.0 + 0.5, 0.0, 255.0).astype(np.uint8))

    bark_norm_atlas = np.empty((size * 2, size * 2, 3), dtype=np.uint8)
    bark_norm_atlas[0:size, 0:size] = height_to_normal(maple_h, strength=10.0, tile=True)
    bark_norm_atlas[0:size, size:size * 2] = height_to_normal(ginkgo_h, strength=13.0, tile=True)
    bark_norm_atlas[size:size * 2, 0:size] = height_to_normal(vine_h, strength=9.0, tile=True)
    bark_norm_atlas[size:size * 2, size:size * 2] = np.array([128, 128, 255], dtype=np.uint8)
    write_png(OUT_DIR / "T_R8_BarkNormal.png", bark_norm_atlas)

    # 输出厚度分布自检统计，确认主脉/侧脉/叶肉/嫩缘落在合理区间
    for label, arr in (("Maple", maple_t), ("Ginkgo", ginkgo_t), ("Ivy", ivy_t)):
        p5, p50, p95, pmax = np.percentile(arr, [5, 50, 95, 100])
        print(f"Thickness[{label}]: p5={p5:.3f}, p50={p50:.3f}, p95={p95:.3f}, max={pmax:.3f}")


if __name__ == "__main__":
    main()
