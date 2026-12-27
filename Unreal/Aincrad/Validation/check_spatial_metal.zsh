#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
out="${SAO_TEST_DIR:-LocalProof/VisionTests}"
dest="${1:-$out/Metal}"
mkdir -p "$dest"
src=Source/Aincrad
native=Apple/VisionPro/Launch/Hover
xcrun --sdk macosx metal -c "$native/Handle.metal" -o "$dest/Handle.air"
xcrun --sdk macosx metallib "$dest/Handle.air" -o "$dest/Handle.metallib"
clang++ -O2 -Wall -Wextra -Werror -fobjc-arc -std=c++17 -DAINCRAD_VISIONOS=1 -I"$src" -I"$src/Play" \
    -I"$native" -ISource/AincradOptics/Public "$out"/*.o Tests/SpatialMetal.mm -o "$dest/SpatialMetal" \
    -framework Metal -framework Foundation -framework CoreGraphics -framework ImageIO -framework CoreText
export AINCRAD_LOCALIZATION_DIR="$PWD/Apple/VisionPro/Resources"
"$dest/SpatialMetal" "$dest" "${@:2}"
if [[ "${SAO_MOTION_BENCH:-0}" == 1 ]];then
  [[ -s "${2:-}" ]] || { print -u2 "Pass a game backdrop for the motion comparison"; exit 2; }
  clang++ -O2 -Wall -Wextra -Wshadow -Werror -fobjc-arc -std=c++17 -DAINCRAD_VISIONOS=1 \
      -I"$src" -I"$src/Play" -I"$native" -ISource/AincradOptics/Public "$out"/*.o \
      Tests/MotionMetal.mm -o "$dest/MotionMetal" \
      -framework Metal -framework Foundation -framework CoreGraphics -framework ImageIO -framework CoreText
  "$dest/MotionMetal" "$dest" "$2" -AppleLanguages '(zh-Hans)'
fi
