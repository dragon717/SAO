#!/bin/zsh
set -eu
project_dir="${0:A:h:h:h}"
engine_dir="${SAO_GODOT_DIR:-$HOME/Library/Application Support/SAO/Godot/4.8-rc1}"
engine="$engine_dir/Godot.app/Contents/MacOS/Godot"
stage="$project_dir/build/Android/project"
vendor="${SAO_XR_VENDORS_ZIP:-$HOME/Library/Caches/SAO-Godot/android/vendors}"
mkdir -p "$stage" "$project_dir/build/Android"/{meta,pico}
touch "$project_dir/build/.gdignore"
if [[ ! -f "$vendor" ]]; then
  mkdir -p "${vendor:h}"
  curl -fL --retry 3 --continue-at - 'https://github.com/GodotVR/godot_openxr_vendors/releases/download/5.2.0-stable/godotopenxrvendorsaddon.zip' -o "$vendor.part"
  mv "$vendor.part" "$vendor"
fi
expected_vendor=2a3958fff0de2dbdc4f1a036b5e4cfcea12ae7e45f8deebf4b45e5e9718c4e35
actual_vendor=$(shasum -a 256 "$vendor" | cut -d' ' -f1)
[[ "$actual_vendor" == "$expected_vendor" ]] || { print -u2 "OpenXR Vendors 压缩包校验失败"; exit 1; }
cd "$project_dir"
for section in art scenes shaders scripts; do
  mkdir -p "$stage/$section"
  rsync -a --delete "$section/" "$stage/$section/"
done
cp project.godot export_presets.cfg "$stage/"
mkdir -p "$stage/addons"
unzip -qo "$vendor" 'asset/addons/*' -d "$project_dir/build/Android/vendor"
rsync -a "$project_dir/build/Android/vendor/asset/addons/" "$stage/addons/"
export JAVA_HOME="${SAO_JDK:-$engine_dir/editor_data/java-sdk-17}"
export ANDROID_HOME="${SAO_ANDROID_SDK:-$engine_dir/editor_data/android-sdk}"
export GRADLE_USER_HOME="${SAO_GRADLE_CACHE:-$HOME/Library/Caches/SAO-Godot/gradle}"
# The installation directory is kept for compatibility with existing
# launchers. A symlink may point at a later template than its basename.
version="$("$engine" --version | head -n 1 | cut -d. -f1-3)"
template_dir="$engine_dir/editor_data/export_templates/$version"
if [[ ! -f "$template_dir/android_source.zip" || ! -f "$template_dir/version.txt" ]]; then
  print -u2 "没有与 Godot $version 配套的 Android 源码模板。"
  exit 1
fi
template_version="$(cat "$template_dir/version.txt" | tr -d '[:space:]')"
if [[ "$template_version" != "$version" ]]; then
  print -u2 "Android 模板为 $template_version，当前 Godot 为 $version。"
  exit 1
fi
template="$template_dir/android_source.zip"
android="$stage/android"
if [[ ! -x "$android/build/gradlew" ]]; then
  mkdir -p "$android/build"
  ditto -x -k "$template" "$android/build"
  touch "$android/build/.gdignore"
  print -r -- "$template_version" > "$android/.build_version"
fi
# The data library must use the same installed Build Tools as the application module.
sdk_config="$android/build/dataLib/build.gradle"
if ! grep -q 'buildToolsVersion' "$sdk_config"; then
  sed -i '' '/compileSdk = versions.compileSdk/a\
    buildToolsVersion versions.buildTools
' "$sdk_config"
fi
"$engine" --headless --path "$stage" --import
if (( $# == 0 )); then set -- "Meta Quest" Pico; fi
for target in "$@"; do
  case "$target" in
    "Meta Quest") device=meta ;;
    Pico) device=pico ;;
    *) print -u2 "支持的目标为 Meta Quest 和 Pico"; exit 2 ;;
  esac
  "$engine" --headless --path "$stage" --export-debug "$target" "$project_dir/build/Android/$device/SAOMeadow.apk"
done
