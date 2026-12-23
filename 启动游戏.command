#!/bin/zsh
set -eu
project_dir="${0:A:h}"
engine_dir="${SAO_GODOT_DIR:-$HOME/Library/Application Support/SAO/Godot/4.8-rc1}"
engine="$engine_dir/Godot.app/Contents/MacOS/Godot"
if [[ "${1:-}" == "--film" || "${1:-}" == "--qhd" ]]; then
  [[ "$1" == "--film" ]] && shift
  size=1920x1080
  if [[ "${1:-}" == "--qhd" ]]; then
    size=2560x1440
    shift
  fi
  set -- --rendering-driver metal --rendering-method mobile --resolution "$size" "$@"
fi
if (( $# == 0 )); then
  exec python3 "$project_dir/tools/launch/mac.py" desktop
fi
if [[ ! -x "$engine" ]]; then
  python3 "$project_dir/tools/launch/mac.py" engine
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
