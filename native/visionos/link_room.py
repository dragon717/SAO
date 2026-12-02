"""Add the world-sensing provider to the generated Godot visionOS template."""
from pathlib import Path
import plistlib
import sys

build = Path(sys.argv[1])
cpp = build / "dummy.cpp"
source = cpp.read_text(encoding="utf-8")
for action, hook in (("start", "initialize"), ("stop", "deinitialize")):
    signature = f"void godot_apple_embedded_plugins_{hook}() {{"
    if source.count(signature) != 1:
        raise RuntimeError(f"Missing Godot Apple plugin hook {hook}")
    source = source.replace(signature, f'extern "C" void sao_room_{action}();\n{signature}\n\tsao_room_{action}();')
cpp.write_text(source, encoding="utf-8")
swift = build / "dummy.swift"
with swift.open("a", encoding="utf-8") as generated:
    generated.write("\n" + Path(__file__).with_name("RoomPlanes.swift").read_text(encoding="utf-8"))
info = build / "SAOMeadow-Info.plist"
with info.open("rb") as stream:
    plist = plistlib.load(stream)
plist["NSWorldSensingUsageDescription"] = "在现实空间试炼中识别地板和墙面，用于碰撞和投影。"
with info.open("wb") as stream:
    plistlib.dump(plist, stream, sort_keys=False)
