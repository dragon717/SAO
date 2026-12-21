#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
clang++ -O3 -ffast-math -std=c++17 bake.cpp -o bake
./bake flame & pid=$!
./bake burst
wait "$pid"
python3.13 preview.py
