#!/bin/zsh
# Keep UBT in charge of every UE object and library. Replace only its stock
# SwiftUI app object in a private response file just before Xcode signs.
set -euo pipefail
here="${0:A:h}"
root="${here:h:h:h}"
cfg="${UE_TARGET_CONFIG:-Development}"
engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9/Engine}"
target="${UE_UBT_BINARY_SUBPATH:?}"
tmp="${TARGET_TEMP_DIR:?}/SAO-$cfg"
rsp="$root/Intermediate/Build/VisionOS/arm64/Aincrad/$cfg/$target.rsp"
exe="${CONFIGURATION_BUILD_DIR:?}/${EXECUTABLE_PATH:?}"
if [[ ! -s "$rsp" ]]; then
  print -u2 "error: 找不到 UE 链接参数，请重新生成 $cfg 目标。$rsp"
  exit 4
fi
mkdir -p "$tmp"
cd "$root"
flags=(-DDEBUG -Xcc -DUE_BUILD_SHIPPING=0 -g)
[[ "$cfg" == Shipping ]] && flags=(-Xcc -DUE_BUILD_SHIPPING=1 -g)
hover=()
if [[ "${SAO_SYSTEM_HOVER:-NO}" == YES ]]; then
  [[ "$cfg" == Development ]] || { print -u2 "SAO hover requires Development"; exit 4; }
  hover=(-D SAO_SYSTEM_HOVER "$here/Hover/Hover.swift")
fi
xcrun --sdk xros swiftc -swift-version 5 -parse-as-library -whole-module-optimization \
  -target "arm64-apple-xros${XROS_DEPLOYMENT_TARGET:-26.0}" -O -module-name LaunchSwift \
  -Xcc -DPLATFORM_VISIONOS=1 -Xcc "-I$engine/Source/Runtime/ApplicationCore/Public" \
  -import-objc-header "$here/Bridge.h" "${flags[@]}" -emit-object \
  "${hover[@]}" "$here/Startup.swift" "$here/RoleSelection.swift" "$here/Wardrobe.swift" "$here/SAOApp.swift" -o "$tmp/SAO.swift.o"
# Reject a changed engine layout rather than silently shipping its sample app.
python3 - "$rsp" "$tmp" "${XROS_DEPLOYMENT_TARGET:-26.0}" <<'PY'
import pathlib, re, sys
rsp, directory, version = sys.argv[1:]
p=pathlib.Path(directory)
s=pathlib.Path(rsp).read_text(encoding="utf-8")
def one(source, replacement):
    global s
    s,n = re.subn(source,lambda _: replacement,s,flags=re.MULTILINE)
    if n != 1: raise SystemExit(f"error: UE 链接入口已变化，请检查 {source}（匹配到 {n} 项）")
one(r'^"[^"\n]+/Launch/Launch\.swift\.o"$',f'"{p}/SAO.swift.o"')
one(r'^-target arm64-apple-xros[0-9.]+$',f'-target arm64-apple-xros{version}')
one(r'^-o "[^"\n]+"$', f'-o "{p}/Aincrad"')
if "/GameLaunch.mm.o" not in s: raise SystemExit('error: 缺少游戏线程启动桥')
(p/'Launch.rsp').write_text(s,encoding="utf-8")
PY
if [[ "${SAO_SYSTEM_HOVER:-NO}" == YES ]]; then
  (cd "$tmp" && bash "$here/Hover/build.sh" "$engine" "$root")
fi
cd "$engine/Source"
# Resolve both prebuilt UE callers in this executable only.
xcrun --sdk xros clang++ -target "arm64-apple-xros${XROS_DEPLOYMENT_TARGET:-26.0}" \
  -std=c++20 -fobjc-arc -c "$here/Drawable.mm" -o "$tmp/Drawable.o"
xcrun --sdk xros clang++ "@$tmp/Launch.rsp" "$tmp/Drawable.o" -framework RealityKit \
  -Wl,-alias,_SAOQueryDrawable,_cp_frame_query_drawable \
  -Wl,-alias,_SAOSampleHands,_ar_hand_tracking_provider_get_latest_anchors
# A later UBT build can rewrite project .o files while the headset still has
# this executable. Snapshot symbols now, before a subsequent build can do so.
if [[ "${DEPLOYMENT_POSTPROCESSING:-NO}" != YES ]]; then
  dsym="${DWARF_DSYM_FOLDER_PATH:-$CONFIGURATION_BUILD_DIR}/${DWARF_DSYM_FILE_NAME:-$target.app.dSYM}"
  xcrun dsymutil --num-threads 3 "$tmp/Aincrad" -o "$dsym"
  [[ "$(xcrun dwarfdump --uuid "$dsym" | awk 'NR==1{print $2}')" == "$(xcrun dwarfdump --uuid "$tmp/Aincrad" | awk 'NR==1{print $2}')" ]] || { print -u2 "error: SAO 调试符号与程序不匹配";exit 5; }
  xcrun strip -S -no_code_signature_warning "$tmp/Aincrad"
fi
ditto "$tmp/Aincrad" "$exe"
chmod +x "$exe"
print "SAO | native startup | $cfg | $(xcrun dwarfdump --uuid "$exe" | awk 'NR==1{print $2}')"
