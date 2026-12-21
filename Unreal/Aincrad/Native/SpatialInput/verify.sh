#!/bin/sh
set -eu
cd "$(dirname "$0")"
sh build.sh
xcrun --sdk xros clang++ -target arm64-apple-xros26.0 -c smoke.mm -o smoke.o
xcrun --sdk xros swiftc -target arm64-apple-xros26.0 smoke.o libXRInput.a -Xlinker -no_adhoc_codesign -o smoke
xcrun nm -gU smoke | grep ' _XR'
