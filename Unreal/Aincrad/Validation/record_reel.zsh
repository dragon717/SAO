#!/bin/zsh
# Capture the UE viewport on Mac. The headset never runs this offline director.
set -euo pipefail
cd "${0:A:h:h}"
# 确保非登录 shell 下可找到 Homebrew 安装的 ffmpeg / ffprobe
[[ -x /opt/homebrew/bin/ffmpeg ]] && export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
mode="${1:-stills}"
frames="${2:-16}"
width="${3:-1920}"
case "$mode" in
  ui_motion|entry_surface|portrait|face|neighbors|stills|saber|wrist|mug|roll|tether|fight|cut|meteor|storm|loot|recall|market|forge|clock|tour|route|shoreview|fire|frost|gale|bloom|vortex|tornado|time|water|ascent|bristle|biome_road|biome_cliff|biome_forest|biome_glide|dream_dawn|dream_water|dream_mountain|dream_twilight|dream_panoramic|dream_materialize|dream_godrays|dream_vine_arch|dream_river_falls|dream_maple_ginkgo|dream_magic_play|f1_bird_to_eye|f1_long_to_close|f1_closeup_360) ;;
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
        clang++ -O3 -std=c++17 -ISource/Aincrad Validation/Record.cpp Source/Aincrad/Spatial/*.cpp -o "$out/record"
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
# 为梦幻国度电影级分镜开启 UE 5.9 Mac SM6 全套次世代渲染管线：
# 使用 TSR 抗锯齿（r.AntiAliasingMethod 4 + 200% 历史超采样）取代老旧 TAA，
# 启用 Lumen 动态全局光照与反射、Virtual Shadow Maps 软阴影、高精度体积云雾与 Single Layer Water 反射；
# 保留旧镜头兼容性，同时避免修改 Config/DefaultEngine.ini 破坏 VisionOS 移动管线。
exec_cmds="r.DepthOfFieldQuality 3,r.AntiAliasingMethod 2,r.MotionBlurQuality 0,r.ScreenPercentage ${SAO_SUPERSAMPLE:-120},r.SSR.Quality 3"
if [[ "$mode" == dream_* || "$mode" == f1_* ]]; then
  # 注：实机验证证实 UE 5.9 Apple M3 Pro METAL_SM6 下：
  # 1) r.VolumetricCloud.HighQualityAerialPerspective 1 会触发 Cloud.HighQualityAPIntermediate RDG Ensure；
  # 2) 默认 Compute+VRT 云渲染路径会输出异常黑屏或空天，切换 DisableCompute=1 + VolumetricRenderTarget=0 后
  #    真实 3D 多重散射积云海与云影稳定出片。
  # 3) R7.1 升级配合 C++ 扩至 115m 体积雾视距（将 L5 巨石拱门纳入 Froxel！）：
  #    GridPixelSize=4, GridSizeZ=224 保持近中远切片锐利；HistoryWeight=0.85 抑噪兼防拖尾；
  #    LocalFogVolume.MaxDensityIntoVolumetricFog=0.035（UE 5.9 源码仅钳制 >=0 无更低硬上限）支撑树冠/拱洞雾池；
  #    实测 r.Fog.ScreenSpaceScattering 1 在 Mac SM6 下零 Ensure、零 Halo 脏晕，保持开启。
  exec_cmds="r.AntiAliasingMethod 4,r.TSR.History.ScreenPercentage 200,r.ScreenPercentage ${SAO_SUPERSAMPLE:-100},r.DynamicGlobalIlluminationMethod 1,r.ReflectionMethod 1,r.Lumen.Reflections.Allow 1,r.Shadow.Virtual.Enable 1,r.VolumetricCloud 1,r.VolumetricCloud.DisableCompute 1,r.VolumetricRenderTarget 0,r.VolumetricCloud.HighQualityAerialPerspective 0,r.VolumetricFog 1,r.VolumetricFog.GridPixelSize 4,r.VolumetricFog.GridSizeZ 224,r.VolumetricFog.HistoryWeight 0.85,r.VolumetricFog.DepthDistributionScale 32,r.VolumetricFog.HistoryMissSupersampleCount 4,r.Fog.ScreenSpaceScattering 1,r.LocalFogVolume.MaxDensityIntoVolumetricFog 0.035,r.Water.SingleLayer.Reflection 1,r.BloomQuality 5,r.DepthOfFieldQuality 3,r.SSR.Quality 3,r.MotionBlurQuality 0"
fi
typeset -a take_args review_args
quality=14
if [[ "$mode" == ui_motion ]];then
  quality=18
  if [[ "${SAO_ATLAS_TAKE:-0}" == 1 ]];then take_args+=(-SAOAtlasTake);fi
  if [[ "${SAO_ROLE:-0}" == 1 ]];then take_args+=(-SAORole=1);fi
  if [[ "${SAO_PLATE:-0}" == 1 ]];then take_args+=(-SAOPlate);fi
  if [[ "${SAO_CLEAR_HANDS:-0}" == 1 ]];then take_args+=(-SAOClearHands);fi
  exec_cmds="r.DepthOfFieldQuality 0,r.AntiAliasingMethod 1,r.MotionBlurQuality 0,r.ScreenPercentage ${SAO_SUPERSAMPLE:-125}"
  # Store short, independently playable review clips from the live pixel
  # stream. Every frame is original and the clocks agree with the master.
  mkdir -p "$out/ui_sections"
  review_args+=(-map 0:v:0 -vf 'scale=960:540:in_range=full:out_color_matrix=bt709:out_range=tv,format=yuv420p'
     -c:v libx264 -preset veryfast -crf 18 -g 180 -keyint_min 180 -sc_threshold 0
     -force_key_frames 'expr:gte(t,n_forced*6)' -f segment -segment_time 6 -segment_time_delta 0.01667 -reset_timestamps 1
     "$out/ui_sections/%02d.mp4")
  take_args+=("-SAOTakeStills" "-SAOStart=${SAO_UI_START:-0}" "-culture=zh-Hans" "-AppleLanguages" "(zh-Hans)")
fi
ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pixel_format bgra -video_size "${width}x${height}" \
    -framerate 30 -i "$stream" -vf 'scale=in_range=full:out_color_matrix=bt709:out_range=tv,format=yuv420p' \
    -c:v libx264 -crf "$quality" -preset medium -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
    -movflags +faststart "$out/$mode-partial.mp4" "${review_args[@]}" > "$out/$mode-encode.log" 2>&1 &
worker=$!
"$engine/Binaries/Mac/UnrealEditor" "$root/Aincrad.uproject" /Engine/Maps/Entry \
    -game "-SAOReel=$mode" "-SAOFrames=$frames" -SAOPipe -SAOStreamCapture -NewVisit -NoLiveCoding \
    -NoTextureStreaming -NoScreenMessages -NoSound -NoVSync -NoSplash -NoAnalytics -unattended \
    -RenderOffscreen -windowed -ForceRes "-ResX=$width" "-ResY=$height" -stdout -FullStdOutLogOutput \
    "-ExecCmds=$exec_cmds" "${take_args[@]}" \
    "-abslog=$out/$mode-engine.log" > "$log" 2>&1 &
ue_pid=$!
# 为什么加退出看门狗：R6 实拍中 dream_vine_arch 已写出 complete=1 且 ffmpeg 收齐全部帧，
# 但 UnrealEditor 在 PakFile 析构后卡死 6 分钟不退出，导致整条批量录制停摆。
# 这里只在日志确认全部帧已交付之后才给 90 秒正常退出窗口，超时再结束进程；
# 未完成的镜头绝不提前结束，避免截断成片。
grace=0
while kill -0 "$ue_pid" 2>/dev/null; do
  if grep -q "SAO_CINEMA last=$frames size=${width}x${height} complete=1" "$log" 2>/dev/null; then
    (( grace += 2 ))
    if (( grace >= 90 )); then
      print -u2 "UE 已交付全部帧但 90 秒内未退出，结束进程 $ue_pid"
      kill "$ue_pid" 2>/dev/null || true
      sleep 3
      kill -9 "$ue_pid" 2>/dev/null || true
      break
    fi
  fi
  sleep 2
done
wait "$ue_pid" 2>/dev/null || true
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
