#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
src="$PWD/Source/Aincrad"
tests="$PWD/Tests/Avatar"
out="$PWD/LocalProof/Avatar"
mkdir -p "$out"
cd Art/Avatar
for target in Avatar Expressions Perform;do
  clang++ -std=c++17 -O3 -Wl,-dead_strip -Wall -Wextra -Werror -I"$src" "$tests/$target.cpp" "$src/Play/Draw.cpp" "$src/Spatial/Space.cpp" -o "$out/$target"
  if [[ "$target" == Perform ]]; then
      "$out/$target" | python3.13 -c "import sys; from PIL import Image; Image.frombytes('RGB',(1280,1024),sys.stdin.buffer.read()).save(sys.argv[1])" "$out/performance.png"
  else "$out/$target"; fi
done
