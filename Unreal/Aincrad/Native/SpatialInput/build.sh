#!/bin/sh
set -eu
cd "$(dirname "$0")"
xcrun --sdk xros swiftc -target arm64-apple-xros1.0 -swift-version 5 -parse-as-library -O -emit-object XRInput.swift -o XRInput.o
xcrun --sdk xros libtool -static XRInput.o -o libXRInput.a
