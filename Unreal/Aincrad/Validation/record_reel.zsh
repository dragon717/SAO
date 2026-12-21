#!/bin/zsh
# Capture the UE viewport on Mac. The headset never runs this offline director.
set -euo pipefail
cd "${0:A:h:h}"
mode="${1:-stills}"
frames="${2:-16}"
width="${3:-1920}"
case "$mode" in
  portrait|face|stills|saber|wrist|mug|roll|tether|fight|cut|meteor|storm|loot|recall|market|forge|clock|tour|route|shoreview|fire|frost|gale|bloom|vortex|tornado|time|water|ascent|bristle) ;;
  *) print -u2 "未知镜头 $mode"; exit 2;;
esac
[[ "$frames" == <-> && "$width" == <-> && "$frames" -ge 1 && "$frames" -le 10800 && "$width" -ge 640 && "$width" -le 3840 ]] || exit 2
height=$((width*9/16))
(( width % 32 == 0 )) || { print -u2 "画幅宽度须为 32 的倍数";exit 2; }
engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9/Engine}"
root="$PWD"
out="$root/LocalProof/Reel"
mkdir -p "$out"
if [[ ! -s LocalProof/Stream/Field.regions || ! -s LocalProof/Stream/Plants.bin ]]; then
  zsh Apple/VisionPro/regions.zsh
fi
if [[ "$mode" == tour || "$mode" == route || "$mode" == shoreview ]];then
    trip=full;rate=10
    if [[ "$mode" == shoreview ]];then trip=shore;rate=30;fi
    if [[ ! -s "$out/$trip.csv" || -n "$(find Source/Aincrad/Spatial Validation/Routes.h Validation/Tour.h -type f -newer "$out/$trip.csv" -print -quit)" ]];then
        clang++ -O3 -std=c++17 Validation/Record.cpp Source/Aincrad/Spatial/*.cpp -o "$out/record"
        "$out/record" "$out/$trip.csv" "$rate" "$trip"
    fi
fi
stream="$out/$mode.pipe"
[[ ! -e "$stream" ]] || { print -u2 "此镜头已有输出通道 $stream";exit 2; }
mkfifo "$stream"
worker=""
function end_capture_sao(){
  if [[ -n "$worker" ]] && kill -0 "$worker" 2>/dev/null;then kill "$worker" 2>/dev/null || true;fi
  [[ ! -p "$stream" ]] || rm -f -- "$stream"
}
trap end_capture_sao EXIT
log="$out/$mode-render.log"
ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pixel_format bgra -video_size "${width}x${height}" \
    -framerate 30 -i "$stream" -vf 'scale=in_range=full:out_color_matrix=bt709:out_range=tv,format=yuv420p' \
    -c:v libx264 -crf 15 -preset fast -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
    -movflags +faststart "$out/$mode-partial.mp4" > "$out/$mode-encode.log" 2>&1 &
worker=$!
"$engine/Binaries/Mac/UnrealEditor" "$root/Aincrad.uproject" /Engine/Maps/Entry \
    -game "-SAOReel=$mode" "-SAOFrames=$frames" -SAOPipe -SAOStreamCapture -NewVisit -NoLiveCoding \
    -NoTextureStreaming -NoScreenMessages -NoSound -NoVSync -NoSplash -NoAnalytics -unattended \
    -RenderOffscreen -windowed -ForceRes "-ResX=$width" "-ResY=$height" -stdout -FullStdOutLogOutput \
    "-ExecCmds=r.DepthOfFieldQuality 3,r.AntiAliasingMethod 2,r.MotionBlurQuality 0,r.ScreenPercentage ${SAO_SUPERSAMPLE:-120},r.SSR.Quality 3" \
    "-abslog=$out/$mode-engine.log" > "$log" 2>&1
grep -q "SAO_CINEMA last=$frames size=${width}x${height} complete=1" "$log" || { tail -18 "$log";exit 3; }
if grep -Eq 'Failed to compile Material /Game/Runtime/|Fatal error:|Assertion failed:' "$log";then
    grep -E 'Failed to compile Material /Game/Runtime/|Fatal error:|Assertion failed:' "$log";exit 4
fi
wait "$worker"
worker=""
actual="$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$out/$mode-partial.mp4")"
[[ "$actual" == "$frames" ]] || { print -u2 "捕获 $actual / $frames";exit 5; }
mv -f "$out/$mode-partial.mp4" "$out/$mode.mp4"
print "PASS UE $mode  ${width}x${height}  $frames frames"
