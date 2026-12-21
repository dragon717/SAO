#!/bin/zsh
# Deterministic desktop cross-check. No Unreal install or private assets required.
set -eu
set -o pipefail
cd "${0:A:h:h}"
mode="${1:-check}"
out="${2:-$PWD/LocalProof}"
out="${out:A}"
mkdir -p "$out"/{bin,trace,checks,stills,film}
src=Source/Aincrad/Spatial
flags=(-std=c++17 -O3 -Wall -Wextra -Werror -ISource/Aincrad)
objects=()
for f in "$src"/*.cpp Source/Aincrad/Play/*.cpp; do
    obj="$out/bin/${f:t:r}.o"
    rebuild=0
    for h in "$src"/*.h Source/Aincrad/Play/*.h "$f"; do
        if [[ ! -e "$obj" || "$h" -nt "$obj" ]]; then rebuild=1; fi
    done
    if (( rebuild )); then clang++ "${flags[@]}" -c "$f" -o "$obj"; fi
    objects+=("$obj")
done
build_binary(){
    local target="$1" main="$2"
    shift 2
    clang++ "${flags[@]}" "${objects[@]}" "$main" "$@" -o "$out/bin/$target"
}
run_checks(){
    build_binary record Validation/Record.cpp
    build_binary inspect Validation/inspect.cpp
    build_binary spatial Tests/Spatial.cpp
    build_binary recovery Tests/Recovery.cpp
    "$out/bin/recovery" && echo "Input recovery passed"
    "$out/bin/spatial" | tee "$out/checks/spatial.txt"
    for route in stand welcome shore south south_alt market north north_alt full; do
        local kind="${route/_alt/}" fps=30
        if [[ "$kind" == market ]];then kind=south;fi
        if [[ "$kind" == full ]];then fps=10;fi
        local csv="$out/trace/$route.csv"
        "$out/bin/record" "$csv" "$fps" "$route"
        "$out/bin/inspect" "$csv" "$kind" | tee "$out/checks/$route.txt"
    done
}
if [[ "$mode" == check || "$mode" == all ]]; then
    run_checks
    if [[ "$mode" == check ]];then exit 0;fi
fi
build_binary proof Validation/Proof.mm -fobjc-arc -framework Foundation -framework Metal -framework QuartzCore -framework CoreText -framework AppKit -framework MetalKit -framework ImageIO -framework CoreGraphics
proof="$out/bin/proof"
capture_still(){
    local key="$1" x="$2" y="$3" name="$4"
    "$proof" "$x" "$y" 6144 40 "$key" |
        ffmpeg -v error -y -f rawvideo -pixel_format rgba -video_size "${x}x${y}" -i pipe:0 -vf 'scale=iw/2:ih/2:flags=lanczos,format=rgb24' -frames:v 1 "$out/stills/$name.png"
}
capture_movie(){
    local name="$1"
    shift
    local width=${PROOF_WIDTH:-1920}
    local height=$((width*9/16))
    local screen="${width}x${height}"
    "$proof" "$width" "$height" 5120 24 "$@" |
        ffmpeg -loglevel error -y -f rawvideo -pixel_format rgba -video_size "$screen" -framerate 30 -i pipe:0 \
               -vf 'scale=out_color_matrix=bt709,format=yuv420p' -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
               -c:v libx264 -threads 6 -preset fast -crf 16 -movflags +faststart "$out/film/$name.mp4"
}
if [[ "$mode" == all || "$mode" == stills ]];then
    for name in whole under angle rear outer inside city shore wharf bank birds start back iron stone market north maze stair landing high cross well;do
        capture_still "$name" 3840 2160 "$name"
    done
    capture_still cut 3600 4800 cut
fi
if [[ "$mode" == all || "$mode" == movie ]];then
    capture_movie flight flight 840
    capture_movie arrive arrive 345
    for route in south north;do
        capture_movie "$route" trace "$out/trace/$route.csv"
    done
    # A sampled overview only. All input states remain in full.csv.
    capture_movie traverse trace "$out/trace/full.csv" 0 999999 24
elif [[ "$mode" != stills && "$mode" != build ]];then
    echo "usage: zsh Validation/run.zsh check|build|stills|movie|all [outputDirectory]" >&2
    exit 2
fi
