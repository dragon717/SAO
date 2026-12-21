#!/bin/zsh
set -euo pipefail
base="${0:A:h}"
root="${base:h:h:h}"
work="$root/LocalProof/Grove"
mkdir -p "$work"
cd "$work"
python3.13 "$base/fetch.py" "$@"
clang++ -O3 -std=c++17 -dynamiclib "$base/render.cpp" -o render.dylib
python3.13 "$base/bake.py"
cmp Grove.bin "$root/Art/People/Grove.bin"
cmp Grove.png "$root/Editor/Landscape/T_Grove.png"
print "PASS Grove mesh and texture match"
