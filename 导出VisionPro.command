#!/bin/zsh
set -eu
project_dir="${0:A:h}"
output="$project_dir/build/visionOS"
mkdir -p "$output"
touch "$project_dir/build/.gdignore"
"$project_dir/启动游戏.command" --headless --import
"$project_dir/启动游戏.command" --headless --export-debug "Vision Pro" "$output/SAOMeadow.zip"
python3 "$project_dir/native/visionos/link_room.py" "$output/SAOMeadow"
xcodebuild -project "$output/SAOMeadow.xcodeproj" -scheme SAOMeadow \
  -destination 'generic/platform=visionOS' -configuration Debug \
  -derivedDataPath "$output/DerivedData" CODE_SIGNING_ALLOWED=NO build
print "Xcode 工程：$output/SAOMeadow.xcodeproj"
print "未签名真机构建：$output/DerivedData/Build/Products/Debug-xros/SAOMeadow.app"
