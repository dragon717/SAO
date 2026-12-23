#!/usr/bin/env python3
"""真 3D 树木资产烘焙入口脚本（R7 升级版：保留 T_RealCanopy.png 零改动 + LOD0 真 3D 逐叶 28 Part RTR1）。

执行步骤：
1) 读取现有 Editor/Landscape/T_RealCanopy.png（4096×2048 RGBA，绝不覆盖以免破坏 Vines.bin 爬山虎 UV！）；
2) 使用 clang++ -O3 编译并运行 real_tree_core.cpp --reuse-atlas，生成：
   - Art/People/RealTrees.bin ("RTR1"，7 树种 × 2 龄变体 × 2 LOD = 28 Part，LOD0 全三维实体独立叶片/花朵/针叶束)
   - Design/Environment/RealTrees/RealTrees_meta.json
   - 软光栅 0.5m 单枝近景叶形自审图、360° 多视角转台图与壮年/古木对比板（960 宽 JPEG）
3) 对 RealTrees.bin 执行严格二进制校验（Magic/partCount=28/UV边界/单位法线/flags/樱花底枝净空 z>=0.22/LOD 面数预算）。
"""
from pathlib import Path
import math
import struct
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[2]
OUT_ATLAS = PROJECT / "Editor/Landscape/T_RealCanopy.png"
OUT_BIN = PROJECT / "Art/People/RealTrees.bin"
PREVIEW_DIR = HERE / "preview"

ATLAS_W, ATLAS_H = 4096, 2048
EXPECTED_PARTS = 28


def load_font(size: int):
    for p in (
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/Helvetica.ttc",
        "/Library/Fonts/Arial.ttf",
    ):
        if Path(p).exists():
            try:
                return ImageFont.truetype(p, size)
            except Exception:
                pass
    return ImageFont.load_default()


def verify_bin(path: Path) -> None:
    data = path.read_bytes()
    assert data[:4] == b"RTR1", f"Bad magic: {data[:4]!r}"
    (part_count,) = struct.unpack_from("<I", data, 4)
    assert part_count == EXPECTED_PARTS, f"Expected {EXPECTED_PARTS} parts, got {part_count}"
    off = 8
    total_verts = 0
    total_tris = 0
    sakura_min_leaf_z = 999.0
    for idx in range(part_count):
        vc, ic = struct.unpack_from("<II", data, off)
        off += 8
        assert vc > 0 and ic > 0 and ic % 3 == 0, f"Part {idx} bad counts {vc}/{ic}"
        bark_v = 0
        leaf_v = 0
        tri_count = ic // 3
        is_lod0 = (idx % 2 == 0)
        if is_lod0:
            assert 8500 <= tri_count <= 16500, f"Part {idx} (LOD0) tris {tri_count} outside [8500, 16500]"
        else:
            assert 650 <= tri_count <= 1900, f"Part {idx} (LOD1) tris {tri_count} outside [650, 1900]"
        for v_i in range(vc):
            x, y, z, nx, ny, nz, u, v, fl = struct.unpack_from("<8fI", data, off + v_i * 36)
            assert abs(x) < 4 and abs(y) < 4 and -0.2 < z < 1.5, f"Part {idx} pos out of bounds: {(x, y, z)}"
            nlen = math.sqrt(nx * nx + ny * ny + nz * nz)
            assert abs(nlen - 1.0) < 0.01, f"Part {idx} non-unit normal {nlen}"
            assert 0.0 <= u <= 1.0 and 0.0 <= v <= 1.0, f"Part {idx} UV out of [0,1]: {(u, v)}"
            assert fl in (0, 1), f"Part {idx} unexpected flags {fl}"
            if fl == 0:
                bark_v += 1
            else:
                leaf_v += 1
                if 4 <= idx <= 7:
                    sakura_min_leaf_z = min(sakura_min_leaf_z, z)
        off += vc * 36
        faces = struct.unpack_from(f"<{ic}I", data, off)
        off += ic * 4
        assert max(faces) < vc, f"Part {idx} face index >= {vc}"
        assert bark_v > 0 and leaf_v > 0, f"Part {idx} missing bark ({bark_v}) or leaf ({leaf_v})"
        total_verts += vc
        total_tris += tri_count
    assert off == len(data), f"Trailing bytes: {len(data) - off}"
    assert sakura_min_leaf_z >= 0.24, f"Sakura leaf dips below 0.24: {sakura_min_leaf_z:.4f}"
    print(
        f"[Verify] OK {path} ({len(data):,} bytes, {part_count} parts, "
        f"{total_verts:,} verts, {total_tris:,} tris, sakuraMinLeafZ={sakura_min_leaf_z:.4f})"
    )


def make_labeled_preview() -> None:
    PREVIEW_DIR.mkdir(parents=True, exist_ok=True)
    font = load_font(14)
    font_sm = load_font(12)

    # 1) 4×2 超高清图集缩略图（960x480 棋盘底清晰验证镂空、色彩与零黑边）
    atlas = Image.open(OUT_ATLAS).convert("RGBA")
    bg = Image.new("RGBA", (960, 480), (218, 226, 235, 255))
    draw_bg = ImageDraw.Draw(bg)
    step = 20
    for y in range(0, 480, step):
        for x in range(0, 960, step):
            if ((x // step) + (y // step)) % 2 == 0:
                draw_bg.rectangle([x, y, x + step - 1, y + step - 1], fill=(185, 198, 212, 255))
    bg.alpha_composite(atlas.resize((960, 480), Image.Resampling.LANCZOS))
    dr = ImageDraw.Draw(bg)
    labels = [
        (0, 0, "(0,0) Broadleaf"),
        (1, 0, "(1,0) Sakura"),
        (2, 0, "(2,0) Conifer"),
        (3, 0, "(3,0) Seamless Bark"),
        (0, 1, "(0,1) Ginkgo Gold"),
        (1, 1, "(1,1) Maple Crimson"),
        (2, 1, "(2,1) Green Ivy"),
        (3, 1, "(3,1) Autumn Ivy"),
    ]
    for cx, cy, txt in labels:
        lx, ly = cx * 240 + 6, cy * 240 + 6
        dr.rectangle([lx - 2, ly - 1, lx + 162, ly + 19], fill=(20, 28, 36, 200))
        dr.text((lx + 2, ly), txt, fill=(255, 255, 255, 255), font=font)
    bg.convert("RGB").save(PREVIEW_DIR / "canopy_atlas_960.jpg", quality=88)

    # 2) (3,0) 树皮 2×2 无缝平铺特写校验（960x540 中居中展示，十字中心线即为原始边界！）
    bark_cell = atlas.crop((3072, 0, 4096, 1024)).convert("RGB").resize((260, 260), Image.Resampling.LANCZOS)
    tile_img = Image.new("RGB", (960, 540), (30, 34, 40))
    ox, oy = (960 - 520) // 2, (540 - 520) // 2
    for ty in range(2):
        for tx in range(2):
            tile_img.paste(bark_cell, (ox + tx * 260, oy + ty * 260))
    td = ImageDraw.Draw(tile_img)
    td.text((14, 14), "Bark 2x2 Seamless Check\nCenter cross = tile seam", fill=(255, 240, 190), font=font)
    tile_img.save(PREVIEW_DIR / "bark_tile_check_960.jpg", quality=90)

    # 3) 7 树种 × 5 视角转台缩略图（等比缩放）
    tt_src = Image.open(HERE / "turntable_raw.ppm").convert("RGB")
    tw, th = tt_src.size
    tt_eq = tt_src.resize((960, int(round(960 * th / tw))), Image.Resampling.LANCZOS)
    dr = ImageDraw.Draw(tt_eq)
    col_names = ["Front", "Oblique 45", "Top-Down", "Upward Bark", "LOD1 Far"]
    row_names = ["Broadleaf", "Sakura", "Golden", "Conifer", "Shrub", "Ginkgo", "Maple"]
    cw = tt_eq.width // 5
    ch = tt_eq.height // 7
    for c, name in enumerate(col_names):
        dr.rectangle([c * cw + 3, 2, c * cw + 96, 18], fill=(18, 26, 36))
        dr.text((c * cw + 6, 3), name, fill=(255, 255, 255), font=font_sm)
    for r, name in enumerate(row_names):
        dr.rectangle([2, r * ch + 18, 74, r * ch + 34], fill=(18, 26, 36))
        dr.text((5, r * ch + 19), name, fill=(255, 240, 190), font=font_sm)
    tt_eq.save(PREVIEW_DIR / "turntable_trees_960.jpg", quality=88)

    # 4) 壮年 vs 古木剪影对比板（7 树种 × 2 龄）
    vr_src = Image.open(HERE / "variants_raw.ppm").convert("RGB")
    vw, vh = vr_src.size
    vr = vr_src.resize((960, int(round(960 * vh / vw))), Image.Resampling.LANCZOS)
    dr = ImageDraw.Draw(vr)
    vcw = vr.width // 7
    vch = vr.height // 2
    for c, name in enumerate(row_names):
        dr.rectangle([c * vcw + 2, 2, c * vcw + 98, 18], fill=(18, 26, 36))
        dr.text((c * vcw + 5, 3), f"{name} Y", fill=(220, 255, 220), font=font_sm)
        dr.rectangle([c * vcw + 2, vch + 2, c * vcw + 98, vch + 18], fill=(18, 26, 36))
        dr.text((c * vcw + 5, vch + 3), f"{name} E", fill=(255, 230, 180), font=font_sm)
    vr.save(PREVIEW_DIR / "turntable_variants_960.jpg", quality=88)

    # 5) R7 7 树种 0.5m 单枝近景叶形 + 1.4m 连续着生特写板
    cu_src = Image.open(HERE / "closeup_raw.ppm").convert("RGB")
    cuw, cuh = cu_src.size
    cu = cu_src.resize((960, int(round(960 * cuh / cuw))), Image.Resampling.LANCZOS)
    dr = ImageDraw.Draw(cu)
    cch = cu.height // 7
    ccw = cu.width // 2
    for r, name in enumerate(row_names):
        dr.rectangle([4, r * cch + 4, 210, r * cch + 24], fill=(18, 26, 36))
        dr.text((8, r * cch + 6), f"{name} - 0.5m Leaf Close-up", fill=(255, 240, 190), font=font_sm)
        dr.rectangle([ccw + 4, r * cch + 4, ccw + 224, r * cch + 24], fill=(18, 26, 36))
        dr.text((ccw + 8, r * cch + 6), f"{name} - Twig Continuity", fill=(210, 248, 220), font=font_sm)
    cu.save(PREVIEW_DIR / "closeup_leaves_960.jpg", quality=90)


def main() -> int:
    atlas_raw = HERE / "_atlas_4096x2048.rgba"
    exe = HERE / "_real_tree_core"
    src = HERE / "real_tree_core.cpp"

    # 直接读取现有 T_RealCanopy.png 供软光栅检验，严禁覆盖原图以免破坏 Vines.bin 爬山虎 UV
    assert OUT_ATLAS.exists(), f"Missing existing atlas: {OUT_ATLAS}"
    atlas_img = Image.open(OUT_ATLAS).convert("RGBA")
    assert atlas_img.size == (ATLAS_W, ATLAS_H), f"Unexpected atlas size: {atlas_img.size}"
    atlas_raw.write_bytes(atlas_img.tobytes())

    subprocess.run(["clang++", "-O3", "-std=c++17", "-Wall", "-Wextra", str(src), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(atlas_raw), str(OUT_BIN), str(HERE), "--reuse-atlas"], check=True)

    print(f"[Atlas] Preserved unchanged {OUT_ATLAS} ({OUT_ATLAS.stat().st_size:,} bytes, {ATLAS_W}x{ATLAS_H})")

    verify_bin(OUT_BIN)
    make_labeled_preview()

    for tmp in (atlas_raw, HERE / "turntable_raw.ppm", HERE / "variants_raw.ppm", HERE / "closeup_raw.ppm", exe):
        if tmp.exists():
            tmp.unlink()
    return 0


if __name__ == "__main__":
    sys.exit(main())
