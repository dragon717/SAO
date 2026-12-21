#!/bin/sh
set -eu
cd "$(dirname "$0")"
{ sed -n '/^\/\/ BEGIN StaffGrammar/,/^\/\/ END StaffGrammar/p' XRInput.swift; cat cases.txt; } | xcrun swift -
