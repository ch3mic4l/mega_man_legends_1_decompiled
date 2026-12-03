#!/bin/sh
# Exactly the hand-derived GTE unit cases: no replay arguments or game loader.
set -eu
[ "$#" = 0 ] || { echo 'pc-gte-unit: arguments/replay inputs are not allowed' >&2; exit 2; }
export PATH=/usr/bin:/bin
command -v cc >/dev/null || { echo 'MJS GAP: pc-gte-unit needs standard cc' >&2; exit 2; }
out="${TMPDIR:?pc-gte-unit requires a task-local TMPDIR}/pc-gte-unit"
mkdir -p "$out"
cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv \
    -Iinclude -Isrc/pc/gte -Isrc/pc/runtime \
    src/pc/gte/gte.c src/pc/gtetest/gtetest.c src/pc/gtetest/replay.c tools/mjs/gte_ram.c \
    -o "$out/pc_gtetest"
exec "$out/pc_gtetest"
