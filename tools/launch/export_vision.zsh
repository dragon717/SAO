#!/bin/zsh
set -eu
project_dir="${0:A:h:h:h}"
mode="${1:-}"
build_dir="$project_dir/build"
output="$build_dir/visionOS"
export_mode=--export-debug
case "$mode" in
  ""|--stage-current) ;;
  --device-project) output="$build_dir/visionOS-device" ;;
  --xcode-package) export_mode=--export-release ;;
  *) print -u2 "用法：$0 [--xcode-package | --stage-current | --device-project]"; exit 2 ;;
esac
python3 "$project_dir/tools/launch/mac.py" template
mkdir -p "$build_dir"
touch "$build_dir/.gdignore"
if [[ "$mode" == "--xcode-package" ]]; then
  # Keep earlier exports intact, including any signing settings changed in Xcode.
  output="$(mktemp -d "$build_dir/SAOMeadow-Xcode-XXXXXX")"
else
  mkdir -p "$output"
fi
"$project_dir/启动游戏（平面游戏）.command" --headless --import
"$project_dir/启动游戏（平面游戏）.command" --headless "$export_mode" "Vision Pro" "$output/SAOMeadow.zip"
python3 "$project_dir/native/visionos/link_room.py" "$output/SAOMeadow"
project="$output/SAOMeadow.xcodeproj"
python3 -B "$project_dir/tools/launch/vision.py" --configure-project "$project/project.pbxproj"
if [[ "$mode" == "--xcode-package" ]]; then
  # Keep the exported PCK in Xcode's Copy Bundle Resources. This snapshot does
  # not read the batch selector or need the source checkout during a build.
  /usr/bin/ditto -c -k --keepParent "$output" "$output.zip"
  print "Xcode 工程：$project"
  print "可移植 Xcode 工程包：$output.zip"
  exit 0
fi
if [[ ! -f "$build_dir/visionOS-batches/current.json" || "$mode" == "--stage-current" ]]; then
  python3 "$project_dir/native/visionos/game_resources.py" stage "$output/SAOMeadow.pck" "本地选定批次"
fi
python3 "$project_dir/native/visionos/game_resources.py" install "$project"
if [[ "$mode" == "--device-project" ]]; then
  exit 0
fi
xcodebuild -project "$project" -scheme SAOMeadow \
  -destination 'generic/platform=visionOS' -configuration Debug \
  -derivedDataPath "$output/DerivedData" CODE_SIGNING_ALLOWED=NO build
print "Xcode 工程：$output/SAOMeadow.xcodeproj"
print "未签名真机构建：$output/DerivedData/Build/Products/Debug-xros/SAOMeadow.app"
