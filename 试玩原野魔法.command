#!/bin/zsh
set -eu
exec python3 -B "${0:A:h}/tools/launch/mac.py" desktop --sorcery-lab
