#!/usr/bin/env bash
# Copyright 2026 MetalSharp
# SPDX-License-Identifier: AGPL-3.0-only
#
# tests/graphics/behind.sh: a game that fills the screen keeps its picture while another program is in front, though it gives the screen back and
# minimizes its window then, see behind.c: what would be seen is the window's own background. By a picture of the window as the Mac shows it.
# As tests/display/run.sh, an ordinary window stands for the Mac's full screen.
set -uo pipefail
cd "$(dirname "$0")/../.."
out=${OUT:-$PWD/build/tests/behind}
rm -rf "${out:?}" && mkdir -p "$out"
mast=${MAST:-$PWD/build/mast.framework/Helpers/mast}
export MAST_CONTAINERS="$out/containers" MAST_TRANSLATIONS="$out/translations" MAST_CACHES="$out/caches" MAST_LOGS=none MAST_CHOICES=none MAST_FULL_SCREEN=window
x86_64-w64-mingw32-gcc -O2 -Wall tests/graphics/behind.c -o "$out/behind.exe" -ld3d11 -ldxgi -ldxguid -luser32 -lgdi32 || exit 1
bad=0
engines=(Mullion DXVK)
if [ -d "$HOME/Library/Application Support/Mast/D3DMetal" ] || [ -n "${MAST_D3DMETAL:-}" ]; then engines+=(D3DMetal); fi
for engine in "${engines[@]}"; do
  o=$out/$engine; mkdir "$o"
  printf 'window Behind\nwait 2000\nscreen %s\naway\nwait 1500\nscreen %s\nback\nwait 2000\nscreen %s\n' "$o/front.png" "$o/behind.png" "$o/again.png" > "$o/script"
  why=
  MAST_BRIDGES=$engine MAST_INPUT_SCRIPT="$o/script" perl -e 'alarm 60; exec @ARGV' "$mast" run "$out/behind.exe" > "$o/log.txt" 2>&1 || why=$(grep -a "FAILED\|^went" "$o/log.txt" || echo "it didn't end well")
  for picture in front behind again; do python3 tests/display/pixels.py "$o/$picture.png" .1,.3=00ff00 .5,.5=00ff00 .75,.7=00ff00 > "$o/$picture.txt" || why="$why $(tail -1 "$o/$picture.txt")"; done 2> "$o/pixels.txt"
  why="$why$(tr '\n' ' ' < "$o/pixels.txt")"
  if [ -z "$why" ]; then echo "$engine: ok"; else echo "$engine: FAILED: $why"; bad=1; fi
done
[ $bad = 0 ] && echo "behind: passed" || { echo "behind: failed"; exit 1; }
