#!/usr/bin/env bash
# Copyright 2026 MetalSharp
# SPDX-License-Identifier: AGPL-3.0-only
#
# tests/graphics/enlarge.sh: MetalFX makes the window's size of a smaller picture, see host/upscale.m, and what the layer then shows is that
# picture, with Metal's HUD on it. By the frames that the layer got, so it says the same while the window is behind others. Without a
# copy of Apple's Game Porting Toolkit in the usual place only Mullion is tried.
# Metal draws no HUD for a window that nobody can see, or that Stage Manager has put aside: one picture that isn't enlarged says whether it does now.
set -uo pipefail
cd "$(dirname "$0")/../.."
out=${OUT:-$PWD/build/tests/enlarge}
rm -rf "${out:?}" && mkdir -p "$out"
mast=${MAST:-$PWD/build/mast.framework/Helpers/mast}
export MAST_CONTAINERS="$out/containers" MAST_TRANSLATIONS="$out/translations" MAST_CACHES="$out/caches" MAST_LOGS=none MAST_CHOICES=none
unset MTL_HUD_ENABLED METALSHARP_METALFX MULLION_METALFX_SPATIAL_SWAPCHAIN
x86_64-w64-mingw32-gcc -O2 -Wall -static tests/graphics/enlarge.c -o "$out/enlarge.exe" -ld3d11 -ld3d12 -ldxgi -luser32 || exit 1
bad=0
look() { # NAME SMALL|LARGE [HUD]
  sips -s format bmp "$out/$1/"*.png --out "$out/$1/picture.bmp" > /dev/null 2>&1
  python3 -I - "$out/$1/picture.bmp" "${@:2}" <<'P'
import struct, sys
d = open(sys.argv[1], 'rb').read()
at, w, h, bits = struct.unpack_from('<I', d, 10)[0], *struct.unpack_from('<ii', d, 18), struct.unpack_from('<H', d, 28)[0]
row = (w * bits // 8 + 3) & ~3
def pixel(x, y):                                            # x and y from 0 to 1, red, green and blue
    x, y = int(x * w), int(y * abs(h))
    b, g, r = d[at + (y if h < 0 else h - 1 - y) * row + x * bits // 8:][:3]
    return r, g, b
large = w % 1280 == 0 and abs(h) % 720 == 0                  # twice as many on a Retina display
if (w, abs(h)) != (960, 540) and not large or large != (sys.argv[2] == 'LARGE'): sys.exit('the picture has %d x %d' % (w, abs(h)))
for x, y, want in ((.1, .3, (192, 32, 32)), (.7, .45, (32, 192, 32)), (.1, .8, (32, 32, 192)), (.9, .97, (192, 192, 192))):
    if max(abs(a - b) for a, b in zip(pixel(x, y), want)) > 12: sys.exit('at %g, %g it is %s, not %s' % (x, y, pixel(x, y), want))
hud = sum(max(abs(a - b) for a, b in zip(pixel(.78 + i / 100, .1), (32, 192, 32))) > 12 for i in range(20))
if (hud > 10) != ('HUD' in sys.argv): sys.exit("Metal's HUD is%s on it" % ('' if hud > 10 else "n't"))
P
}
one() { # NAME ENGINE API CHECKS [VARIABLE=VALUE...]
  local name=$1 engine=$2 api=$3 checks=$4 why; shift 4
  mkdir "$out/$name"
  printf 'window enlarge\nwait 1500\nframes %s\n' "$out/$name/frame" > "$out/$name/script"
  # shellcheck disable=SC2086
  if ! env "$@" MAST_BRIDGES="$engine" MAST_INPUT_SCRIPT="$out/$name/script" perl -e 'alarm 60; exec @ARGV' "$mast" run "$out/enlarge.exe" "$api" > "$out/$name/log.txt" 2>&1; then why=$(grep -a FAILED "$out/$name/log.txt" || echo "it didn't end well")
  elif why=$(look "$name" $checks 2>&1); then echo "$name: ok"; return; fi
  echo "$name: FAILED: $why"; bad=1
}
fx=METALSHARP_METALFX=1
for api in 12 11; do one Mullion-$api Mullion $api LARGE $fx; done
if [ -d "$HOME/Library/Application Support/Mast/D3DMetal" ] || [ -n "${MAST_D3DMETAL:-}" ]; then
  for api in 12 11; do
    one D3DMetal-$api-without D3DMetal $api SMALL
    one D3DMetal-$api D3DMetal $api LARGE $fx
  done
  if (one hud D3DMetal 12 "SMALL HUD" MTL_HUD_ENABLED=1) | grep -q ok; then
    for api in 12 11; do one D3DMetal-$api-hud D3DMetal $api "LARGE HUD" $fx MTL_HUD_ENABLED=1; done
  else echo "Metal's HUD isn't tried: it isn't on this window without MetalFX either"; fi
  # As the app's switch has it.
  one D3DMetal-12-switch D3DMetal 12 LARGE MULLION_METALFX_SPATIAL_SWAPCHAIN=1
else echo "no D3DMetal here: Mullion alone"; fi
[ $bad = 0 ] && echo "enlarge: passed" || { echo "enlarge: failed"; exit 1; }
