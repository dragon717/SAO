#!/bin/zsh
set -eu
project_dir="${0:A:h}"
output="$project_dir/build/visionOS"
if [[ "${1:-}" == "--device-project" ]]; then
  output="$project_dir/build/visionOS-device"
fi
python3 "$project_dir/tools/launch/mac.py" template
mkdir -p "$output"
touch "$project_dir/build/.gdignore"
"$project_dir/启动游戏.command" --headless --import
"$project_dir/启动游戏.command" --headless --export-debug "Vision Pro" "$output/SAOMeadow.zip"
if [[ ! -f "$project_dir/build/visionOS-batches/current.json" || "${1:-}" == "--stage-current" ]]; then
  python3 "$project_dir/native/visionos/game_resources.py" stage "$output/SAOMeadow.pck" "本地选定批次"
fi
python3 "$project_dir/native/visionos/link_room.py" "$output/SAOMeadow"
python3 "$project_dir/native/visionos/game_resources.py" install "$output/SAOMeadow.xcodeproj"
python3 -B "$project_dir/tools/launch/vision.py" --configure-project "$output/SAOMeadow.xcodeproj/project.pbxproj"
if [[ "${1:-}" == "--device-project" ]]; then
  exit 0
fi
xcodebuild -project "$output/SAOMeadow.xcodeproj" -scheme SAOMeadow \
  -destination 'generic/platform=visionOS' -configuration Debug \
  -derivedDataPath "$output/DerivedData" CODE_SIGNING_ALLOWED=NO build
print "Xcode 工程：$output/SAOMeadow.xcodeproj"
print "未签名真机构建：$output/DerivedData/Build/Products/Debug-xros/SAOMeadow.app"
