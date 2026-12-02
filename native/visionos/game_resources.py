"""Attach Godot content generation to Xcode Run, and verify the .pck before signing."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
PHASE = "5A0A00000000000000000017"


def install(project):
    pbx = project / "project.pbxproj"
    source = pbx.read_text(encoding="utf-8")
    if PHASE in source:
        return
    # Replace only the resource copy for SAOMeadow.pck; the new phase owns its sole output.
    lines = source.splitlines(keepends=True)
    copies = [i for i, line in enumerate(lines) if line.strip().endswith("/* SAOMeadow.pck in Resources */,")]
    if len(copies) != 1 or source.count("buildPhases = (") != 1:
        raise RuntimeError("无法识别 Godot 的 Xcode 目标或资源阶段。")
    del lines[copies[0]]
    source = "".join(lines)
    command = 'set -eu\n/usr/bin/python3 "$SRCROOT/../../native/visionos/game_resources.py" build\n'
    phase = '''\t\t%s /* Pack current Godot game */ = {
\t\t\tisa = PBXShellScriptBuildPhase;
\t\t\talwaysOutOfDate = 1;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = ();
\t\t\tinputPaths = ();
\t\t\tname = "Pack current Godot game";
\t\t\toutputPaths = ("$(TARGET_BUILD_DIR)/$(UNLOCALIZED_RESOURCES_FOLDER_PATH)/SAOMeadow.pck");
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t\tshellPath = /bin/sh;
\t\t\tshellScript = %s;
\t\t};
''' % (PHASE, json.dumps(command))
    source = source.replace("/* Begin PBXSourcesBuildPhase section */",
                            "/* Begin PBXShellScriptBuildPhase section */\n" + phase +
                            "/* End PBXShellScriptBuildPhase section */\n\n/* Begin PBXSourcesBuildPhase section */")
    source = source.replace("buildPhases = (", "buildPhases = (\n\t\t\t\t" + PHASE + " /* Pack current Godot game */,")
    tmp = pbx.with_suffix(".phase-tmp")
    tmp.write_text(source, encoding="utf-8")
    tmp.replace(pbx)


def checksum(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for piece in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(piece)
    return h.hexdigest()


def atomic_copy(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False) as stream:
        temporary = Path(stream.name)
    try:
        shutil.copyfile(src, temporary)
        temporary.replace(dest)
    finally:
        if temporary.exists():
            temporary.unlink()


BATCHES = ROOT / "build/visionOS-batches"


def stage(path, label):
    BATCHES.mkdir(parents=True, exist_ok=True)
    digest = checksum(path)
    with (BATCHES / ".lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        archived = BATCHES / (digest + ".pck")
        if not archived.is_file() or checksum(archived) != digest:
            atomic_copy(path, archived)
        if checksum(archived) != digest:
            raise RuntimeError("分批资源校验失败。")
        temporary = BATCHES / "current.tmp"
        temporary.write_text(json.dumps({"label":label,"pack":digest},ensure_ascii=False),encoding="utf-8")
        temporary.replace(BATCHES / "current.json")
    print("SAO staged game SHA-256 " + digest)


def build():
    project = Path(os.environ["SRCROOT"])
    bundle = Path(os.environ["TARGET_BUILD_DIR"]) / os.environ["UNLOCALIZED_RESOURCES_FOLDER_PATH"]
    target = bundle / "SAOMeadow.pck"
    # Stage archives are immutable. A later approval affects the next build only.
    receipt = json.loads((BATCHES / "current.json").read_text(encoding="utf-8"))
    digest = receipt["pack"]
    archived = BATCHES / (digest + ".pck")
    if checksum(archived) != digest:
        raise RuntimeError("已选批次的资源包损坏，请重新导出。")
    for dest in (project / target.name, target):
        if not dest.is_file() or checksum(dest) != digest:
            atomic_copy(archived, dest)
    if checksum(target) != digest:
        raise RuntimeError("Xcode 最终应用资源哈希与选定批次不一致。")
    print("SAO bundled game SHA-256 " + digest + " (" + receipt["label"] + ")", flush=True)


if __name__ == "__main__":
    if sys.argv[1] == "install":
        install(Path(sys.argv[2]))
    elif sys.argv[1] == "stage":
        stage(Path(sys.argv[2]),sys.argv[3])
    elif sys.argv[1] == "build":
        build()
    else:
        sys.exit("Expected install, stage or build")
