#!/bin/zsh
# Run from the source checkout. First build the disposable project with
# record_spatial_ui.zsh, then supply its Aincrad folder and a new log path.
set -euo pipefail
root="${1:?Path to the Mac rehearsal project}"
root="${root:A}"
dest="${2:?New directory for timings}"
dest="${dest:A}"
engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9/Engine}"
[[ -s "$root/Aincrad.uproject" && -s "$root/Source/Aincrad/People/MenuTake.inl" &&
    -s "$root/Binaries/Mac/libUnrealEditor-Aincrad.dylib" && ! -e "$dest" ]] || exit 2
out="$root/LocalProof/Reel"
mkdir -p "$dest"
export AINCRAD_LOCALIZATION_DIR="$root/Apple/VisionPro/Resources"
"$engine/Binaries/Mac/UnrealEditor" "$root/Aincrad.uproject" /Engine/Maps/Entry \
  -game -SAOReel=ui_motion -SAOFrames=2160 -SAOUIFrameTimes -SAOStreamCapture -NewVisit \
  -NoLiveCoding -NoTextureStreaming -NoScreenMessages -NoSound -NoVSync -NoSplash -NoAnalytics -unattended \
  -RenderOffscreen -windowed -ForceRes -ResX=1440 -ResY=810 -stdout -FullStdOutLogOutput -culture=zh-Hans \
  "-ExecCmds=r.DepthOfFieldQuality 0,r.AntiAliasingMethod 1,r.MotionBlurQuality 0,r.ScreenPercentage 125" \
  "-abslog=$dest/engine.log" > "$dest/render.log" 2>&1
grep -q "SAO_CINEMA last=2160 size=0x0 complete=1" "$dest/render.log"
cp "$out/ui_motion-frames.csv" "$dest/ui.csv"
python3 - "$dest/ui.csv" <<'PY'
import csv, statistics, sys
with open(sys.argv[1],encoding='utf-8') as f:
    rows=list(csv.DictReader(f))
assert len(rows)==2160 and all(int(row['frame'])==i for i,row in enumerate(rows))
for field in ('game_ms','render_ms','rhi_ms','gpu_ms','menu_ms'):
    data=sorted(float(row[field]) for row in rows)
    print(f"{field} mean {statistics.mean(data):.3f}  p95 {data[int(.95*len(data))]:.3f}  nonzero {sum(bool(x) for x in data)}")
for field in ('full','patches','uploads_bytes','status_uploads','meshes'):
    print(field,sum(int(row[field]) for row in rows))
PY
