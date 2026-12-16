#!/bin/zsh
set -eu
size=1920x1080
if [[ "${1:-}" == "--qhd" ]]; then
  size=2560x1440
  shift
fi
exec "${0:A:h}/启动游戏（平面游戏）.command" --rendering-driver metal --rendering-method mobile --resolution "$size" "$@"
