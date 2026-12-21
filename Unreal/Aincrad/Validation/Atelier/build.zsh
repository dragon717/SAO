#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h:h}"
studio=Validation/Atelier
work=LocalProof/Atelier
mkdir -p "$work"
stand="$1"
src=Source/Aincrad
flags=(-std=c++17 -O3 -fno-fast-math -Wall -Wextra -Werror -Wshadow -I"$src" -I"$studio" -I"$src/Play")
for unit in "$studio/Render.mm" "$src/Play/Draw.cpp" "$src/Spatial/Space.cpp";do
    obj="$work/${unit:t:r}.o"
    if [[ ! -e "$obj" || "$unit" -nt "$obj" || "$studio/Render.h" -nt "$obj" || "$src/People/Performance.h" -nt "$obj" || "$src/Play/Play.h" -nt "$obj" ]];then
        extra=()
        if [[ "$unit" == *.mm ]];then extra=(-fobjc-arc);fi
        clang++ "${flags[@]}" "${extra[@]}" -c "$unit" -o "$obj"
    fi
done
clang++ "${flags[@]}" "$studio/$stand.cpp" "$work/Render.o" "$work/Draw.o" "$work/Space.o" -Wl,-dead_strip -framework Foundation -framework Metal -framework CoreText -framework CoreGraphics -framework ImageIO -o "$work/$stand"
