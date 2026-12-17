#!/usr/bin/env bash
# Run this file from the directory containing src.
set -euo pipefail
mkdir -p obj bin
# Rebuild every translation unit so edits to the shared headers are included.
printf '%s\n' src/*.cpp | xargs -r -n1 -P"${COMPILE_JOBS:-4}" bash -c 'g++ -std=c++17 -pthread -O2 -Wno-comment -I./src/OpenCL/include -c "$0" -o "obj/$(basename "$0" .cpp).o"'
objects=()
for file in src/*.cpp; do objects+=("obj/$(basename "$file" .cpp).o"); done
g++ -pthread "${objects[@]}" -l:libOpenCL.so.1 -o bin/newCoffee
mv bin/newCoffee bin/Coffee
