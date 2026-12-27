#!/bin/zsh
# A clean Development copy, no signing, installs, saved games or live input.
# Usage: record_spatial_ui.zsh <new output folder> [frame count] [width]
set -euo pipefail
cd "${0:A:h:h}"
engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9/Engine}"
export PATH="/opt/homebrew/bin:$PATH"
dest="${1:?Choose an unused proof directory}"
dest="${dest:A}"
frames="${2:-2160}"; width="${3:-1440}"
[[ "$frames" == <-> && "$frames" -ge 1 && "$frames" -le 10800 && "$width" == <-> &&
   "$width" -ge 640 && "$width" -le 3840 && $((width%32)) -eq 0 ]] || exit 2
[[ ! -e "$dest" ]] || { print -u2 'Choose a separate output directory';exit 2; }
for f in LocalProof/Stream/{Field.regions,Plants.bin};do [[ -s "$f" ]] || { print -u2 "Missing $f";exit 3; };done
root="$dest/Aincrad"
mkdir -p "$root/LocalProof" "$root/Apple/VisionPro"
for name in Aincrad.uproject Shaders Art Source Config Content;do cp -cR "$name" "$root/";done
cp -cR Apple/VisionPro/Resources "$root/Apple/VisionPro/"
cp -cR LocalProof/Stream "$root/LocalProof/"
mkdir -p "$root/Validation"
cp Validation/{record_reel.zsh,record_spatial_ui.zsh} "$root/Validation/"
cd "$root"
"$engine/Build/BatchFiles/Mac/Build.sh" AincradEditor Mac Development -Project="$root/Aincrad.uproject" \
    -WaitMutex -MaxParallelActions=4 -Define:SAO_UI_REHEARSAL=1 > "$dest/build.log" 2>&1 ||
    { tail -34 "$dest/build.log";exit 4; }
export AINCRAD_LOCALIZATION_DIR="$root/Apple/VisionPro/Resources"
zsh Validation/record_reel.zsh ui_motion "$frames" "$width"
cp -c LocalProof/Reel/ui_motion.mp4 "$dest/"
