#!/bin/zsh
set -eu
cd "${0:A:h}"
if [[ ! -f Apple/VisionPro/Local.xcconfig ]];then
    python3 Apple/VisionPro/select_team.py || print "请在 Xcode 的 Signing & Capabilities 面板中选择 Team。"
fi
open -a Xcode "$PWD/SAO.xcworkspace"
