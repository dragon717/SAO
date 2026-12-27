#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
out="${SAO_TEST_DIR:-LocalProof/DesktopUI}"
mkdir -p "$out"
src=Source/Aincrad
typeset -a objects flags
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -DAINCRAD_VISIONOS=0 -I"$src" -I"$src/Play")
for f in "$src"/{Play,Spatial}/*.cpp; do
  object="$out/${f:t:r}.o";objects+=("$object")
  if [[ ! -e "$object" || "$f" -nt "$object" || -n "$(find "$src" \( -name '*.h' -o -name '*.inl' \) -newer "$object" -print -quit)" ]]; then
    clang++ "${flags[@]}" -c "$f" -o "$object"
  fi
done
for name in DesktopMotion TabMotion; do
  clang++ "${flags[@]}" "${objects[@]}" "Tests/$name.cpp" -o "$out/$name"
  "$out/$name"
done
