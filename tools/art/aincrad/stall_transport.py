"""Trace local sky visibility and one diffuse bounce against the game mesh, in Godot metres.
Run in Blender's Python for the triangle BVH. The result contains no camera or direct light.
"""
from pathlib import Path
import json
import math
import os
import sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).parent))
from static_cells import read_piece

GAME = Path(os.environ.get("AINCRAD_WORK", Path(__file__).resolve().parents[3] / "build/sky100")) / "game"
LOW = np.array([61.375, 0., 335.375])
SIZE = (48, 24, 36)
STEP = .125
SAMPLES = 96
REACH = 8.


def geometry():
    pieces = json.loads((GAME / "forum.json").read_text(encoding="utf-8"))["pieces"]
    buf = np.memmap(GAME / "forum.meshbin", np.uint8, mode="r")
    maps = np.memmap(GAME / "maps.rgba", np.uint8, mode="r").reshape(-1, 2, 512, 512, 4)
    # Linear diffuse reflectance, filtered for a probe's footprint. Exclude specular energy.
    rgb = maps[:, 0, ::8, ::8, :3].astype('f') / 255
    avg = np.where(rgb <= .04045, rgb / 12.92, ((rgb + .055) / 1.055) ** 2.4).mean((1, 2))
    vertices, triangles, colours = [], [], []
    count = 0
    for part in pieces:
        if part["tag"] not in ("highstreet", "market", "produce", "plaza", "district"):
            continue
        if part["name"].startswith(("Hemp ·", "Woad", "Dark standard", "Gate ·")):
            continue  # moving fabric casts live shadows only
        xyz, _, _, mr, tint, faces = read_piece(buf, part)
        for pose in part["instances"]:
            p = xyz @ np.reshape(pose[:9], (3, 3)) + pose[9:12]
            lo, hi = LOW - REACH, LOW + STEP * np.array(SIZE) + REACH
            if (p.min(0) > hi).any() or (p.max(0) < lo).any():
                continue
            bounds = p[faces]
            ids = faces[((bounds.min(1) < hi) & (bounds.max(1) > lo)).all(1)]
            if not len(ids):
                continue
            diffuse = 2 * (tint[:, :3].astype('f') / 255) ** 2 * avg[tint[:, 3]]
            diffuse *= 1 - np.clip(mr[:, :1], 0, 1)
            colours.append(np.clip(diffuse[ids].mean(1), 0, .93))
            vertices.append(p)
            triangles.append(ids + count)
            count += len(p)
    if not triangles:
        raise ValueError("Empty market geometry")
    print("Static triangles", sum(map(len, triangles)), flush=True)
    return (BVHTree.FromPolygons(np.vstack(vertices).tolist(), np.vstack(triangles).tolist(),
                                 all_triangles=True), np.vstack(colours).tolist())


def sphere(i):
    y = 2 * (i + .5) / SAMPLES - 1
    r, phi = math.sqrt(1 - y*y), i * 2.399963229728653
    return Vector((r * math.cos(phi), y, r * math.sin(phi)))


def trace():
    tree, reflectance = geometry()
    # Uniform directions for the isotropic probe. Normalizing n + uniform sphere
    # samples the cosine-weighted hemisphere at the first diffuse surface.
    rays = [sphere(i) for i in range(SAMPLES)]
    rng = np.random.default_rng(631)
    result = np.zeros((*SIZE[::-1], 4), dtype='f')
    for z, y, x in np.ndindex(result.shape[:3]):
        origin = Vector(LOW + STEP * (np.array([x, y, z]) + .5))
        r = g = b = sky = 0.
        offset = int(rng.integers(SAMPLES))
        for i, direction in enumerate(rays):
            hit, normal, face, _ = tree.ray_cast(origin, direction, REACH)
            if face is None:
                if direction.y > 0:
                    sky += 2.
                continue
            if normal.dot(direction) > 0:
                normal.negate()
            outgoing = normal + rays[(i * 37 + offset) % SAMPLES]
            if outgoing.y <= 0:
                continue
            outgoing.normalize()
            if tree.ray_cast(hit + normal * .001, outgoing, REACH)[2] is None:
                cr, cg, cb = reflectance[face]
                r += cr
                g += cg
                b += cb
        result[z, y, x] = (r, g, b, sky)
    result /= SAMPLES
    if not np.isfinite(result).all() or np.ptp(result[..., 3]) < .1 or result[..., :3].max() <= 0:
        raise ValueError("Invalid transport volume")
    # Square root encoding preserves faint reflected light in the linear 8-bit texture.
    result[..., :3] = np.sqrt(result[..., :3])
    output = GAME / "stall.rgba"
    output.with_suffix('.tmp').write_bytes(np.rint(result * 255).clip(0, 255).astype('u1').tobytes())
    output.with_suffix('.tmp').replace(output)
    print("Stall volume", SIZE, "samples", SAMPLES, "range", result.min((0,1,2)), result.max((0,1,2)))


if __name__ == "__main__":
    trace()
