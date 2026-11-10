"""include/ps1ops.h on the PC side: the four-field and computed-pair macros (user ruling 2026-11-10) must leave a record's
bytes exactly as the PS1 word or halfword store would (little-endian, the low half in the low field), evaluate the value
once, and touch no byte outside their fields. A small host program, built with the PC build's compiler and
-DVERSION_PC, prints the bytes; the PS1 side is tests/test_ps1_macro_identity.py. Synthetic C only, no game data."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
CC = shutil.which("gcc")
pytestmark = pytest.mark.skipif(CC is None, reason="needs the host gcc")

PROGRAM = r"""
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"

typedef struct { u8 guard0; u8 pad[3]; u8 b0, b1, b2, b3; u8 guard1[4]; } Quad;
typedef struct { u8 guard0[4]; s16 h; s8 b2; u8 b3; u8 guard1[4]; } Hbb;
typedef struct { u8 guard0[4]; s8 b0; u8 b1; u16 h; u8 guard1[4]; } Bbh;
typedef struct { u8 guard0[4]; s16 lo; s16 hi; u8 guard1[4]; } Pw;
typedef struct { u8 guard0[2]; u8 lo; u8 hi; u8 guard1[4]; } Ph;

static int calls;
static s32 next(void) { calls++; return (s32)0xFEDC8765; }

static void dump(const char *name, const void *p, size_t n) {
    const u8 *b = p;
    size_t i;
    printf("%s", name);
    for (i = 0; i < n; i++)
        printf(" %02x", b[i]);
    printf("\n");
}

int main(void) {
    Quad q; Hbb h; Bbh bh; Pw w; Ph ph;
    memset(&q, 0xAA, sizeof q); memset(&h, 0xAA, sizeof h); memset(&bh, 0xAA, sizeof bh);
    memset(&w, 0xAA, sizeof w); memset(&ph, 0xAA, sizeof ph);
    PS1_SET_BYTE_QUAD(q.b0, q.b1, q.b2, q.b3, 0x80, 0x81, 0x82, 0x2A);
    dump("quad", &q.b0, 4);
    PS1_SET_HALF_BYTE_BYTE(h.h, h.b2, h.b3, 0x1000, -1, 7);
    dump("hbb", &h.h, 4);
    PS1_SET_BYTE_BYTE_HALF(bh.b0, bh.b1, bh.h, -2, 2, 0x8001);
    dump("bbh", &bh.b0, 4);
    PS1_SET_HALF_PAIR_WORD(w.lo, w.hi, next());
    dump("word", &w.lo, 4);
    PS1_SET_BYTE_PAIR_HALF(ph.lo, ph.hi, next());
    dump("half", &ph.lo, 2);
    printf("calls %d\n", calls);
    dump("guards", q.guard1, 4); dump("guards", h.guard1, 4); dump("guards", bh.guard1, 4);
    dump("guards", w.guard1, 4); dump("guards", ph.guard1, 4);
    dump("guards", w.guard0, 4); dump("guards", ph.guard0, 2);
    return 0;
}
"""


def test_pc_expansions_store_the_ps1_bytes(tmp_path):
    src = tmp_path / "t.c"
    src.write_text(PROGRAM)
    exe = tmp_path / "t"
    r = subprocess.run([CC, "-m64", "-std=gnu99", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert out[:6] == [
        "quad 80 81 82 2a",          # the bytes of the PS1 word 0x2A828180
        "hbb 00 10 ff 07",           # 0x07FF1000
        "bbh fe 02 01 80",           # 0x800102FE
        "word 65 87 dc fe",          # 0xFEDC8765, low half in lo
        "half 65 87",                # the low halfword of the value
        "calls 2",                   # each computed value evaluated once
    ]
    assert all(line.split()[1:] == ["aa"] * (len(line.split()) - 1) for line in out[6:]), out[6:]
