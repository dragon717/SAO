#!/bin/zsh
# Single permanent Xcode target. User-owned signing choices live outside UE's
# Intermediate and DerivedData. Content staging is separately invalidated.
set -euo pipefail
root="${0:A:h:h:h}"
engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9/Engine}"
cfg="${UE_TARGET_CONFIG:-Development}"
if [[ ! -f "$root/Aincrad.uproject" || ! -f "$engine/Binaries/VisionOS/UnrealGame.target" ]];then
  print -u2 'error: The project or the UE 5.9 visionOS platform is missing.'
  exit 1
fi
cd "$root"
dest="${CONFIGURATION_BUILD_DIR:?}/${CONTENTS_FOLDER_PATH:?}"
exe="${CONFIGURATION_BUILD_DIR:?}/${EXECUTABLE_PATH:?}"
stage="$root/Saved/StagedBuilds/VisionOS"
export UBT_NO_POST_DEPLOY=true UE_BUILD_FROM_XCODE=1
unset TARGETNAME
if [[ "${SAO_USE_STAGED:-0}" != 1 ]];then
  catalog="$root/Content/Localization/Game/Game.locmeta"
  if [[ ! -s "$catalog" || -n "$(find "$root/Apple/VisionPro/Resources" -type f -name '*.strings' -newer "$catalog" -print -quit 2>/dev/null)" ]];then
    python3 "$root/Editor/localize.py"
    # UE preserves unchanged files. Refresh the stamp when only text changed.
    touch "$catalog"
  fi
  if [[ ! -f Native/SpatialInput/libXRInput.a || Native/SpatialInput/XRInput.swift -nt Native/SpatialInput/libXRInput.a ]];then
    sh Native/SpatialInput/build.sh
  fi
  "$engine/Build/BatchFiles/Mac/Build.sh" Aincrad VisionOS "$cfg" -SkipDeploy -Project="$root/Aincrad.uproject" -WaitMutex -MaxParallelActions=4
  if [[ ! -d "$stage/cookeddata" || ! -f "$stage/.sao-cooked-$cfg" ||
      ! -s "$stage/Manifest_UFSFiles_VisionOS.txt" ]] ||
      ! grep -qi 'Aincrad/Content/Localization/Game/zh-Hans/Game.locres' "$stage/Manifest_UFSFiles_VisionOS.txt" ||
      [[ -n "$(find "$root/Config" "$root/Content" "$root/Shaders" "$root/Aincrad.uproject" -newer "$stage/.sao-cooked-$cfg" -print -quit 2>/dev/null)" ]];then
    "$engine/Build/BatchFiles/Mac/Build.sh" AincradEditor Mac Development -Project="$root/Aincrad.uproject" -WaitMutex -MaxParallelActions=4
    # The cooker invokes a separate ValidatePlatforms UBT process. It needs
    # the same lock policy as the editor build or another target makes xros
    # disappear from the platform list during a cook.
    UBT_EXTRA_ARGS="${UBT_EXTRA_ARGS:-} -WaitMutex" "$engine/Build/BatchFiles/RunUAT.sh" -WaitForUATMutex BuildCookRun -project="$root/Aincrad.uproject" -target=Aincrad -unattended -nop4 -platform=VisionOS -clientconfig="$cfg" -skipbuildeditor -nocompileeditor -cook -map=/Engine/Maps/Entry -stage -pak -iostore -skippackage -NoCodeSign -xcodebuildoptions=CODE_SIGNING_ALLOWED=NO -utf8output
    [[ -d "$stage/cookeddata" ]] && touch "$stage/.sao-cooked-$cfg"
  fi
fi
bin="$root/Binaries/VisionOS/${UE_UBT_BINARY_SUBPATH:?}"
if [[ ! -s "$bin" || ! -d "$stage/cookeddata" || -z "$(find "$stage/cookeddata" -type f -print -quit)" ]];then
   print -u2 'error: Cooked content or arm64 executable missing. Rebuild the SAO scheme.'
   exit 2
fi
if [[ "$dest" != *.app || "$exe" != "$dest/"* ]];then print -u2 'error: Invalid app bundle layout.';exit 3;fi
mkdir -p "$dest/cookeddata"
/bin/zsh "$root/Apple/VisionPro/regions.zsh" "$dest"
ditto "$root/Art/Map/Floor1.heights" "$dest/Floor1.heights"
ditto "$root/Art/Avatar/FieldSwordsman.bin" "$dest/FieldSwordsman.bin"
mkdir -p "$dest/People" "$dest/Showroom"
for model in Look{0..5}; do
  /usr/bin/ditto "$root/Art/Showroom/$model.usdz" "$dest/Showroom/$model.usdz"
done
# The signed output is incremental. Drop retired packaged character files
# when their source disappears, keeping the independent plant cache intact.
models=(Grove Motion Traveler0Left Traveler0Right Traveler1Left Traveler1Right AdaFace AdaHair SmithHair Traveler0 Traveler1)
for previous in "$dest"/People/*.bin(N);do
  [[ "${previous:t}" == Plants.bin || -f "$root/Art/People/${previous:t}" ]] || /bin/rm -f "$previous"
done
for model in "${models[@]}";do
  ditto "$root/Art/People/$model.bin" "$dest/People/$model.bin"
done
/bin/zsh "$root/Apple/VisionPro/Launch/link.zsh"
for locale in en zh-Hans zh-Hant; do
  folder="$root/Apple/VisionPro/Resources/$locale.lproj"
  for name in Localizable InfoPlist HUD;do
    /usr/bin/plutil -lint "$folder/$name.strings" >/dev/null
  done
  /usr/bin/ditto "$folder" "$dest/$locale.lproj"
  outfit="$root/Apple/VisionPro/Launch/Fitting/$locale.lproj/Outfits.strings"
  /usr/bin/plutil -lint "$outfit" >/dev/null
  /usr/bin/ditto "$outfit" "$dest/$locale.lproj/Outfits.strings"
done
rsync -a --delete "$stage/cookeddata/" "$dest/cookeddata/"
# UE's default Metal queue opts out of retaining command resources. Layer
# textures and procedural buffers can be replaced while GPU work is pending.
# Apply the lifetime policy to the signed copy only, never to the UAT stage.
[[ -s "$stage/uecommandline.txt" ]] || { print -u2 "error: 找不到 UE 启动参数"; exit 6; }
# visionOS 27 / UE 5.9: the default XR mode 2 allocates a 4x depth
# swapchain while the first color pass uses a single sample. Match both,
# with storage for passes that must preserve attachments for the compositor.
opts=(-metalretainrefs -ForceDPCVars=r.Mobile.XRMSAAMode=0,r.MSAACount=1,r.Mobile.AntiAliasing=1,rhi.Metal.DisableIOSMemoryless=1)
[[ "$cfg" != Shipping ]] && opts+=(-metalgpudebug)
printf '%s %s\n' "$(tr -d '\r\n' < "$stage/uecommandline.txt")" "${(j: :)opts}" > "$dest/uecommandline.txt"
if [[ -d "$root/Intermediate/IOS/UPLBuild" ]];then rsync -a "$root/Intermediate/IOS/UPLBuild/" "$dest/";fi
# Keep the display code in the signed bundle. Xcode resolves this build's
# version before UBT writes Versions.xcconfig for the next invocation.
if [[ "$cfg" != Shipping ]];then
  revision="${CURRENT_PROJECT_VERSION##*.}"
  [[ "$revision" == <-> ]] || { print -u2 "error: 无效的构建号 $CURRENT_PROJECT_VERSION";exit 7; }
  printf '%03d%s' "$revision" "$(TZ=Asia/Shanghai /bin/date +%y%m%d%H%M)" > "$dest/SAOBuild.txt"
else
  rm -f -- "$dest/SAOBuild.txt"
fi
print "SAO | UE 5.9 | $cfg | visionOS | bundled $(du -sh "$dest/cookeddata" | awk '{print $1}')"
