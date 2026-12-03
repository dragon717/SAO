"""Index SAO source assets, embedded animation clips and local review candidates."""
import hashlib
import json
import os
import re
import shutil
import struct
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DATA = Path(os.environ.get("SAO_GM_DATA", ROOT / ".asset-gm")).resolve()
CANDIDATES = DATA / "candidates"
MUSIC = {".wav", ".ogg", ".mp3"}
IMAGE = {".png", ".jpg", ".jpeg", ".webp", ".svg"}
HERO = "art/characters/field_swordsman.glb"
NAMES = {
    "field_swordsman": "原野剑士", "face_shadow": "脸部阴影贴图", "humanoid_map": "人形骨骼映射",
    "windward-scenery": "风见原野 · 静态布景", "meadow-surfaces": "原野地表与石材",
    "meadow-layout": "原野建筑布局", "aincrad-title": "艾恩葛朗特标题画",
    "menu-marks": "浮空菜单图标", "system-emblems": "系统徽记", "field": "应用图标 · 原野",
    "blade": "应用图标 · 剑", "ring": "应用图标 · 环", "NotoSansCJKsc-Regular": "思源黑体 · 简体中文",
}
SHADERS = {
    "arena_stone": "竞技场石材", "building": "建筑表面", "canopy": "树冠", "cloud_sea": "云海",
    "contact_shadow": "接触阴影", "face": "角色面部", "flame": "火焰",
    "grass": "草叶", "liquid_canvas": "屏幕玻璃", "liquid_field": "玻璃共用函数",
    "liquid_passthrough": "透视玻璃", "liquid_spatial": "空间玻璃", "living_spell": "动态法术",
    "meadow": "原野地面", "plate": "金属护甲", "sky": "天空",
    "sorcery_dust": "陨星尾尘", "spatial_ui_ink": "空间菜单文字",
    "vision_sky_depth": "头显天空深度", "vortex": "旋风", "water": "水面",
}
CLIPS = {"Idle": "待机", "Walk": "行走", "Invoke": "咏唱", "Sword": "挥剑"}


def godot_binary():
    base = (Path(os.environ.get("LOCALAPPDATA", ".")) / "SAO/Godot/4.8-rc1" if os.name == "nt"
            else Path.home() / "Library/Application Support/SAO/Godot/4.8-rc1")
    install = Path(os.environ.get("SAO_GODOT_DIR", base))
    for file in [os.environ.get("GODOT_BIN"), install / "Godot.app/Contents/MacOS/Godot",
                 *sorted(install.glob("Godot_v4.8-rc1*.exe")), shutil.which("godot4"), shutil.which("godot")]:
        if file and Path(file).is_file():
            return str(file)
    return None


@lru_cache(maxsize=512)
def fingerprint(path, mtime, ctime, size):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()[:16]


def revision(path):
    stat = path.stat()
    return fingerprint(path, stat.st_mtime_ns, stat.st_ctime_ns, stat.st_size)


def embedded_clips(file):
    with file.open("rb") as stream:
        header = stream.read(20)
        if len(header) != 20 or header[:4] != b"glTF" or header[16:] != b"JSON":
            return []
        size = struct.unpack_from("<I", header, 12)[0]
        if size > 8 * 1024 * 1024:
            return []
        try:
            data = json.loads(stream.read(size))
            return [(i, clip.get("name") or "动作 %d" % (i + 1),
                     max((float(data["accessors"][s["input"]]["max"][0]) for s in clip["samplers"]), default=0))
                    for i, clip in enumerate(data.get("animations", []))]
        except (ValueError, KeyError, TypeError, IndexError):
            return []


def source_path(asset):
    if asset["role"] == "候选稿":
        return CANDIDATES / asset["path"].split("candidates/", 1)[1]
    return ROOT / asset["path"]


def current_revision(asset):
    path = source_path(asset)
    if 'dependencies' not in asset:
        return revision(path)
    inputs = [revision(path)] + [revision(ROOT / dep) for dep in asset['dependencies']]
    return hashlib.sha256('|'.join(inputs).encode('ascii')).hexdigest()[:16]


def discover():
    rows = {}
    references = {}
    reference_files = [ROOT / "project.godot", ROOT / "export_presets.cfg"]
    for folder in ("scripts", "scenes", "shaders"):
        reference_files.extend((ROOT / folder).rglob("*"))
    for file in reference_files:
        if file.is_file() and file.suffix in {".gd", ".cfg", ".godot", ".tscn", ".gdshader", ".gdshaderinc"}:
            relative = file.relative_to(ROOT).as_posix()
            for path in set(re.findall(r'res://([^"\s]+)', file.read_text(encoding="utf-8"))):
                references.setdefault(path, []).append(relative)

    def add_file(file, key, group, role="项目资源", **details):
        ext = file.suffix.lower()
        if ext in IMAGE:
            kind = "image"
        elif ext in MUSIC:
            kind = "audio"
        elif ext in {".mp4", ".webm"}:
            kind = "video"
        elif ext == ".glb":
            kind = "model"
        elif ext == ".scn" and key == "art/world/windward-scenery.scn":
            kind = "scene"
        elif ext in {".otf", ".ttf"}:
            kind = "font"
        elif ext in {".gdshader", ".gdshaderinc", ".tres", ".json", ".tscn"}:
            kind = "text"
        else:
            return
        path = details.pop("path", key)
        asset = dict(id=key, path=path, name=NAMES.get(file.stem, file.stem), family=group,
                     kind=kind, role=role, revision=revision(file), uses=sorted(references.get(key, [])),
                     source="SAO 工程", license="未登记单独授权")
        asset.update(details)
        asset["group"] = group
        rows[key] = asset
        if kind == "model":
            for idx, name, duration in embedded_clips(file):
                clip_key = "%s#clip/%d" % (key, idx)
                rows[clip_key] = dict(asset, id=clip_key, name=CLIPS.get(name, name), group="motion",
                                      kind="motion", family=asset["name"], original=name, model=key,
                                      clip=idx, duration=duration)

    folders = {"characters": "art", "ui": "ui", "world": "world", "visionos": "ui", "effects": "art", "fonts": "ui"}
    for folder in ("art", "shaders", "scenes", "docs"):
        for file in sorted((ROOT / folder).rglob("*")):
            if not file.is_file() or ROOT not in file.resolve().parents or file.is_symlink():
                continue
            key = file.relative_to(ROOT).as_posix()
            if folder == "docs" and file.suffix.lower() not in IMAGE:
                continue
            group = folders.get(file.parent.name, "shader" if folder == "shaders" else "reference" if folder == "docs" else "world")
            extra = {}
            if group == 'shader':
                extra.update(name=SHADERS.get(file.stem,file.stem))
            elif key == HERO:
                extra["source"] = "tools/art/forge_swordsman.py"
            elif key.endswith("windward-scenery.scn"):
                extra.update(source="tools/art/bake_meadow.gd", reference="docs/风见原野实机.png")
            elif file.suffix.lower() in {".otf", ".ttf"} and (file.parent / "OFL.txt").exists():
                extra.update(source=file.stem, license="SIL Open Font License 1.1 · art/fonts/OFL.txt")
            if key.startswith(("art/effects/small_magic/", "shaders/small_magic/")) or key == "shaders/flame.gdshader":
                group = "shader" if folder == "shaders" else "ui" if file.stem == "medallions" else "art"
                extra.update(source="Small Magic v2.2.1 · Patch",
                             license="Patch MIT · art/effects/small_magic/LICENSE.txt")
                if file.stem in {"runes", "medallions", "staff"}:
                    extra["name"] = {"runes": "原版符文", "medallions": "九法术徽章", "staff": "元素杖"}[file.stem]
            add_file(file, key, group, "实机参考" if folder == "docs" else "项目资源", **extra)
    audio_path = "scripts/gameplay/audio.gd"
    arts_path = "scripts/gameplay/arts.gd"
    names = re.findall(r'^\s*\["([^"]+)","[A-Z]+"', (ROOT / arts_path).read_text(encoding="utf-8"), re.M)
    for slot, name in enumerate(names):
        key = "spell-audio/%d" % slot
        rows[key] = dict(id=key, name=name + " · 施法音效", path=audio_path, kind="audio", group="sound",
                         family="运行时合成", role="项目资源", source=audio_path, license="未登记单独授权",
                         revision=revision(ROOT / audio_path), slot=slot, uses=references.get(audio_path, []))
    for kind, name in (('sword','单手剑'), ('staff','元素杖'), ('potion','血瓶'), ('map','回廊记忆球')):
        path = 'scripts/gameplay/' + ('avatar.gd' if kind in ('sword','staff') else 'field_gear.gd')
        key = 'equipment/' + kind
        asset = dict(id=key, name=name, path=path, kind='model', group='art', family='随身装备',
                     role='项目资源', source=path, license='未登记单独授权', uses=references.get(path, []),
                     dependencies=['scripts/world/art.gd'])
        asset['revision'] = current_revision(asset)
        rows[key] = asset
    for meta in sorted(CANDIDATES.glob("*/card.json")):
        data = json.loads(meta.read_text(encoding="utf-8"))
        file = meta.parent / data["file"]
        if file.is_file() and CANDIDATES in file.resolve().parents:
            add_file(file, "candidate/" + meta.parent.name, data["group"], "候选稿",
                     path=".asset-gm/candidates/" + meta.parent.name + "/" + file.name,
                     source=data["source"], license=data["license"], target=data["target"], name=file.stem)
    featured = ["art/ui/aincrad-title.png", HERO, "equipment/sword", "art/ui/menu-marks.png", "docs/浮空菜单实机.png",
                "art/effects/small_magic/runes.png", "art/world/meadow-surfaces.png"]
    return dict(sorted(rows.items(), key=lambda item: (
        featured.index(item[0]) if item[0] in featured else len(featured), item[1]["group"], item[0])))
