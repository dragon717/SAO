#!/bin/zsh
# Offline macOS packer. xros never builds the complete source model.
set -euo pipefail
root="${0:A:h:h:h}"
cd "$root"
folder="$root/LocalProof/Stream"
src="$root/Source/Aincrad"
mkdir -p "$folder"
pack="$folder/Field.regions"
flora="$folder/Plants.bin"
sources=("$src"/Spatial/*.{cpp,h} "$src"/Play/{Draw,Meadow,Play}.cpp "$src"/Play/{Regions,Draw,Play,Plants}.h "$root/Validation/RegionsTool.cpp" "$0")
rebuild=0
for f in "${sources[@]}";do if [[ ! -s "$pack" || ! -s "$flora" || "$f" -nt "$pack" ]];then rebuild=1;break;fi;done
if (( rebuild ));then
  export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
  unset XROS_DEPLOYMENT_TARGET IPHONEOS_DEPLOYMENT_TARGET
  program="$folder/RegionsTool-$$"
  trap 'rm -f "$program" "$pack.$$.tmp" "$flora.$$.tmp"' EXIT
  xcrun --sdk macosx clang++ -std=c++17 -O2 -arch arm64 -isysroot "$SDKROOT" \
      -I"$src" -I"$src/Play" Validation/RegionsTool.cpp \
      "$src"/Spatial/*.cpp "$src"/Play/{Draw,Meadow,Play}.cpp \
      -Wl,-dead_strip -o "$program"
  "$program" "$pack.$$.tmp" "$flora.$$.tmp"
  [[ -s "$pack.$$.tmp" && -s "$flora.$$.tmp" ]]
  mv -f "$flora.$$.tmp" "$flora"
  mv -f "$pack.$$.tmp" "$pack"
fi
if [[ -n "${1:-}" ]];then
  [[ -d "$1" && "$1" == *.app ]] || exit 2
  ditto "$pack" "$1/Field.regions"
  mkdir -p "$1/People"
  ditto "$flora" "$1/People/Plants.bin"
fi
