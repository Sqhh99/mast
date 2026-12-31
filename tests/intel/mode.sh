#!/usr/bin/env bash
# Copyright 2026 MetalSharp
# SPDX-License-Identifier: AGPL-3.0-only
#
# tests/intel/mode.sh: how a program's real numbers are calculated stays its own through calls, see mode.c. MAST is the package's command.
set -uo pipefail
cd "$(dirname "$0")/../.."
out=${OUT:-$PWD/build/tests/intel-mode}
rm -rf "${out:?}" && mkdir -p "$out"
export MAST_CONTAINERS="$out/containers" MAST_TRANSLATIONS="$out/translations" MAST_CACHES="$out/caches" MAST_LOGS=none
bad=0
for bits in 64 32; do
  [ $bits = 64 ] && kind=x86_64 || kind=i686
  $kind-w64-mingw32-gcc -O1 -msse2 -mfpmath=sse -Wall -Wno-format -static tests/intel/mode.c -o "$out/mode$bits.exe" -ld3d12 -luser32
  "${MAST:-$PWD/build/intel/mast.framework/Helpers/mast}" run "$out/mode$bits.exe" || { echo "FAILED: the mode in $bits bits"; bad=1; }
done
[ $bad = 0 ] && echo "mode: passed"
exit $bad
