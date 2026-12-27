#!/bin/zsh
set -euo pipefail
here="${0:A:h}"
root="${here:h:h:h:h}"
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
app="$root/Source/Aincrad"
out="$root/LocalProof/Atelier/Forms/Fitting"
scratch="$out/showroom-$(date +%Y%m%d-%H%M%S)-$$"
dest="${SAO_SHOWROOM_DEST:-$root/Art/Showroom}"
mkdir -p "$scratch"/{geom,usd} "$dest"
# Preview snapshots consume the actual runtime body and both fitted hands.
# The authoring inputs are needed only when rebuilding the body itself.
if [[ "${1:-}" == field ]];then cp -R "$out/glb" "$out/clips" "$scratch/";fi
mkdir -p "$scratch/view/geom"
cd "$scratch/view"
clang++ -std=c++17 -O3 -ffp-contract=off -Wall -Wextra -Werror -Wshadow -I"$app" -I"$app/Animation" -I"$app/Play" -I"${here:h}" -I"$here/src" \
    -isystem "$engine/Source/ThirdParty/MaterialX/Deploy/MaterialX-1.39.4/include/MaterialXRender/External/Cgltf" \
    "$here/src/FittingRoom.cpp" "$app/Play/Draw.cpp" "$app/Spatial/Space.cpp" -Wl,-dead_strip -lz -o ../FittingRoom
if [[ "${1:-}" == field ]];then
    ../FittingRoom ../field field
    for model in Traveler0 Traveler1;do
        ditto "../field/$model.bin" "$root/Art/People/$model.bin"
    done
    exit 0
fi
../FittingRoom ../usd "$root/Art/People"
cd ../usd
for name in Look{0..5}; do
    usdcat "$name.usda" -o "$name.usdc"
    usdzip "$name.usdz" "$name.usdc"
    usdchecker "$name.usdz" >"$name.check" 2>&1 || { head -24 "$name.check"; exit 1; }
done
for name in Look{0..5};do ditto "$name.usdz" "$dest/$name.usdz";done
du -sh "$dest"
