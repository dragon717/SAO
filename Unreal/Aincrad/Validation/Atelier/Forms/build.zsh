#!/bin/zsh
set -euo pipefail
export LANG=en_US.UTF-8 LC_ALL=en_US.UTF-8 PYTHONDONTWRITEBYTECODE=1
here="${0:A:h}"
project="${here:h:h:h}"
root="${FORMS_WORK:-$project/LocalProof/Atelier/Forms}"
sourceFile="${1:-$HOME/Downloads/Asuna-Robotic-Head/kk_Asuna/asuna.blend}"
exe="${BLENDER_BIN:-/Applications/Blender.app/Contents/MacOS/Blender}"
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
headers="$engine/Engine/Source/ThirdParty/MaterialX/Deploy/MaterialX-1.39.4/include/MaterialXRender/External/Cgltf"
test -x "$exe" && test -f "$sourceFile" && test -f "$headers/cgltf.h" || { print -u2 '找不到 Blender、角色源文件或 UE 随附的 cgltf.h';exit 2; }
sourceFile="${sourceFile:A}"
mkdir -p "$root"
batch=$(mktemp -d "$root/review.XXXXXXXX")
cd "$batch"
print "Working directory  $PWD"
mkdir -p home/logs geom neutral/readback/{geom,frames} neutral/glb
export BLENDER_USER_RESOURCES="$PWD/home" BLENDER_USER_CONFIG="$PWD/home/config"
export BLENDER_USER_SCRIPTS="$PWD/home/scripts" BLENDER_USER_EXTENSIONS="$PWD/home/extensions"
export BLENDER_USER_DATAFILES="$PWD/home/datafiles"
opts=(--background --factory-startup --disable-autoexec --offline-mode -noaudio -t 4)
shasum -a 256 "$sourceFile" > source.sha256
"$exe" "${opts[@]}" "$sourceFile" --python-exit-code 7 --python "$here/read_author.py" > home/logs/import.log 2>&1 || { tail -20 home/logs/import.log;exit 1; }
python3 "$here/source_input.py"
flags=(-std=c++17 -O3 -fno-fast-math -Wall -Wextra -Wshadow -Werror)
clang++ "${flags[@]}" "$here/Forms.cpp" -o neutral/forms
clang++ "${flags[@]}" "$here/Outfit.cpp" -o neutral/outfit
clang++ "${flags[@]}" "$here/ShortHair.cpp" -o neutral/hair
clang++ "${flags[@]}" "$here/PackMask.cpp" -lz -o neutral/pack
neutral/forms neutral/raw.bin neutral
neutral/hair > neutral/hair.obj
neutral/pack
python3 "$here/assemble.py" |tee neutral/models.log
python3 "$here/validate.py" |tee neutral/surfaces.log
cp "$here/Proof.metal" neutral/readback/
flags+=(-I"$project/Source/Aincrad" -I"$project/Source/Aincrad/Play" -isystem "$headers")
clang++ "${flags[@]}" -fobjc-arc -c "$here/Render.mm" -o neutral/Render.o
for unit in Check Show;do
    clang++ "${flags[@]}" "$here/$unit.cpp" neutral/Render.o -Wl,-dead_strip -framework Foundation -framework Metal -framework CoreText -framework CoreGraphics -framework ImageIO -lz -o "neutral/readback/$unit"
done
(cd neutral/readback;./Check 2>&1) |tee neutral/readback.log
for f in neutral/glb/*.glb;do
    tag="${f:t:r}"
    log="$PWD/home/logs/reopen-$tag.log"
    "$exe" "${opts[@]}" --python-exit-code 7 --python "$here/reopen.py" -- "$tag" > "$log" 2>&1 || { tail -15 "$log";exit 1; }
    grep '^PASS ' "$log"
done |tee neutral/blender.log
test "$(grep -c '^PASS ' neutral/blender.log)" = 9
shasum -a 256 -c source.sha256
(
    cd neutral/readback
    for page in 1 2 3 4;do
        ONLY_PAGE=$page ./Show proof 674 2
    done
)
if [[ "${NO_MOVIE:-0}" == 0 ]];then zsh "$here/turntable.zsh" 300 2;fi
print "Verified models and images in $batch/neutral/"
