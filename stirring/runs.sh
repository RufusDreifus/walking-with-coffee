#!/usr/bin/env bash
# Run from the directory containing src. Avoid reusing a case folder.
set -euo pipefail
top=${DATADIR:-"runs/$(date +%Y%m%d-%H%M%S)-$$"}
mkdir -p "$top"
echo "Writing calculations to $top"
if [ ! -x bin/Coffee ]; then bash build.sh; fi
simulate_stirred_case() {
  local id=$1 rot=$2 init=$3 width=$4 rate=$5 length=$6 pre=${7:-0} track=${8:-21} visc=${9:-.0004} remove=${10:--1}
  if ! [[ "$id" =~ ^[a-zA-Z0-9_-]+$ ]]; then echo "Invalid case name" >&2; exit 1; fi
  if [ -e "$top/$id" ]; then echo "Existing $top/$id. Use a fresh DATADIR." >&2; exit 1; fi
  echo "Case $id   $(date)"
  env RESULT="$top/$id" STIR="$rot" PHASE="$init" BORE="$width" RATE="$rate" LAST="$length" PRE="$pre" TRACK="$track" TAU="$visc" REMOVE="$remove" HORIZ=6 VERT=9 PACE=1.8 NU=1e-6 LEVEL=73 EXTRA=2 RATIO=2 ./bin/Coffee >"$top/$id.log" 2>&1 || { tail "$top/$id.log" >&2; exit 1; }
  test "$(wc -l < "$top/$id/measurements.csv")" -eq "$((length+2))"
  tail -1 "$top/$id/measurements.csv"
}
mode=${1:-all}
if [ "$mode" = smoke ]; then simulate_stirred_case smoke 2 0 36 6000 3 .02; exit; fi
if [ "$mode" != film ] && [ "$mode" != all ]; then
  if [ "$#" -lt 6 ]; then echo "Use bash runs.sh smoke|film|all or see README.md" >&2;exit 2;fi
  simulate_stirred_case "$@"
  exit
fi
# Case name, revolutions/s, initial phase [rad], cells across bore, steps/s,
# last sample [centiseconds], optional pre-time [s], orbit [mm], relaxation [s], off time [s].
simulate_stirred_case control 0 0 48 8000 106
simulate_stirred_case stirred 2 0 48 8000 106
simulate_stirred_case headstart 2 0 48 8000 106 1
simulate_stirred_case removed 2 0 48 8000 106 1 21 .0004 1
if [ "$mode" = film ]; then
  python3 study.py "$top" --film
else
  simulate_stirred_case rested 0 0 48 8000 106 1
  simulate_stirred_case first90 2 1.570796327 48 8000 101
  simulate_stirred_case early90 2 1.570796327 48 8000 101 1
  simulate_stirred_case plain_coarse 0 0 36 6000 106
  simulate_stirred_case probe 2 0 36 6000 120
  simulate_stirred_case quarter 2 1.570796327 36 6000 101
  simulate_stirred_case opposite 2 3.141592654 36 6000 105
  simulate_stirred_case threequarter 2 4.71238898 36 6000 101
  simulate_stirred_case pre 2 0 36 6000 110 1
  simulate_stirred_case prequarter 2 1.570796327 36 6000 101 1
  simulate_stirred_case prehalf 2 3.141592654 36 6000 101 1
  simulate_stirred_case prethreequarter 2 4.71238898 36 6000 101 1
  simulate_stirred_case spinonly 2 0 36 6000 105 1 21 .0004 1
  python3 study.py "$top"
fi
echo "Render using CASES=\"$top\" bash movie.sh"
