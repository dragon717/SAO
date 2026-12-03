#!/bin/zsh
cd -- "${0:A:h}" || exit 1
export PYTHONUTF8=1
exec python3 tools/asset_gm/launch.py
