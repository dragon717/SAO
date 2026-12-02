#!/bin/zsh
set -eu
project_dir="${0:A:h}"
engine_dir="${SAO_GODOT_DIR:-$HOME/Library/Application Support/SAO/Godot/4.8-rc1}"
engine="$engine_dir/Godot.app/Contents/MacOS/Godot"
if [[ ! -x "$engine" ]]; then
  print -u2 "找不到 SAO 专用 Godot 4.8 RC1：$engine。安装路径见 README.md。"
  exit 1
fi
# Import the authored rig on a fresh checkout before launching the runtime.
rig="$project_dir/art/characters/field_swordsman.glb"
imported=("$project_dir"/.godot/imported/field_swordsman.glb-*.scn(N))
if [[ "${1:-}" != "--version" && "${*:-}" != *"--import"* && "${*:-}" != *"--editor"* ]]; then
  if (( ${#imported} == 0 )) || [[ "$rig" -nt "$imported[1]" ]]; then
    "$engine" --headless --path "$project_dir" --import
  fi
fi
exec "$engine" --path "$project_dir" "$@"
