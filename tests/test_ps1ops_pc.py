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
    {   /* a caller's identifier named like the old macros' temporaries, in the value argument (review P2) */
        u32 ps1_word_ = 0x12345678;
        u32 ps1_half_ = 0xBEEF;
        Pw cw; Ph ch;
        memset(&cw, 0xAA, sizeof cw); memset(&ch, 0xAA, sizeof ch);
        PS1_SET_HALF_PAIR_WORD(cw.lo, cw.hi, ps1_word_++);
        PS1_SET_BYTE_PAIR_HALF(ch.lo, ch.hi, ps1_half_++);
        dump("cword", &cw.lo, 4);
        dump("chalf", &ch.lo, 2);
        printf("after %08x %08x\n", (unsigned)ps1_word_, (unsigned)ps1_half_);
        dump("guards", cw.guard0, 4); dump("guards", cw.guard1, 4);
        dump("guards", ch.guard0, 2); dump("guards", ch.guard1, 4);
    }
    {   /* the same names, and the helpers' parameter names, as field bases; side effects in the value */
        Pw bw, bw2; Ph bh2, bh3;
        Pw *ps1_word_ = &bw;
        Ph *ps1_half_ = &bh2;
        Pw *lo = &bw2;
        Ph *hi = &bh3;
        u32 word = 0x0BADF00D, half = 0x1234;
        memset(&bw, 0xAA, sizeof bw); memset(&bw2, 0xAA, sizeof bw2);
        memset(&bh2, 0xAA, sizeof bh2); memset(&bh3, 0xAA, sizeof bh3);
        PS1_SET_HALF_PAIR_WORD(ps1_word_->lo, ps1_word_->hi, next());
        PS1_SET_BYTE_PAIR_HALF(ps1_half_->lo, ps1_half_->hi, next());
        PS1_SET_HALF_PAIR_WORD(lo->lo, lo->hi, word++);
        PS1_SET_BYTE_PAIR_HALF(hi->lo, hi->hi, half++);
        dump("bword", &bw.lo, 4);
        dump("bhalf", &bh2.lo, 2);
        dump("pword", &bw2.lo, 4);
        dump("phalf", &bh3.lo, 2);
        printf("after %08x %08x calls %d\n", (unsigned)word, (unsigned)half, calls);
        dump("guards", bw.guard0, 4); dump("guards", bw.guard1, 4);
        dump("guards", bw2.guard0, 4); dump("guards", bw2.guard1, 4);
        dump("guards", bh2.guard0, 2); dump("guards", bh2.guard1, 4);
        dump("guards", bh3.guard0, 2); dump("guards", bh3.guard1, 4);
    }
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
    r = subprocess.run([CC, "-m64", "-std=gnu17", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert [line for line in out if not line.startswith("guards")] == [
        "quad 80 81 82 2a",          # the bytes of the PS1 word 0x2A828180
        "hbb 00 10 ff 07",           # 0x07FF1000
        "bbh fe 02 01 80",           # 0x800102FE
        "word 65 87 dc fe",          # 0xFEDC8765, low half in lo
        "half 65 87",                # the low halfword of the value
        "calls 2",                   # each computed value evaluated once
        # review P2: a caller's ps1_word_ / ps1_half_ in the value argument is the caller's own, incremented once
        "cword 78 56 34 12",
        "chalf ef be",
        "after 12345679 0000bef0",
        # the same names and the helpers' parameter names (lo, hi, word, half) as field bases or values
        "bword 65 87 dc fe",
        "bhalf 65 87",
        "pword 0d f0 ad 0b",
        "phalf 34 12",
        "after 0badf00e 00001235 calls 4",
    ]
    guards = [line for line in out if line.startswith("guards")]
    assert len(guards) == 7 + 4 + 8, out
    assert all(line.split()[1:] == ["aa"] * (len(line.split()) - 1) for line in guards), guards


HBW_PROGRAM = r"""
#include <stdio.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"

typedef struct { u8 guard0[4]; u16 h; u8 b2; u8 b3; u8 guard1[4]; } Hbw;
static int calls;
static u32 next(void) { calls++; return 0xFEDC8765u; }

int main(void) {
    Hbw r, s; u32 word = 0x0BADF00D; Hbw *h0 = &s;
    int i;
    for (i = 0; i < (int)sizeof r; i++) ((u8 *)&r)[i] = ((u8 *)&s)[i] = 0xAA;
    PS1_SET_HALF_BYTE_BYTE_WORD(r.h, r.b2, r.b3, next());
    PS1_SET_HALF_BYTE_BYTE_WORD(h0->h, h0->b2, h0->b3, word++);     /* the helper's parameter names as base and value */
    for (i = 0; i < (int)sizeof r; i++) printf(" %02x", ((u8 *)&r)[i]);
    printf("\n");
    for (i = 0; i < (int)sizeof s; i++) printf(" %02x", ((u8 *)&s)[i]);
    printf("\ncalls %d word %08x\n", calls, (unsigned)word);
    return 0;
}
"""


def test_pc_half_byte_byte_word_stores_the_ps1_bytes(tmp_path):
    """PS1_SET_HALF_BYTE_BYTE_WORD (user ruling 2026-11-10, question 21): the low halfword to h0, bits 16-23 to b2, bits
    24-31 to b3 (the PS1 word's bytes), the value evaluated once, no byte outside the three fields touched."""
    src = tmp_path / "t.c"
    src.write_text(HBW_PROGRAM)
    exe = tmp_path / "t"
    r = subprocess.run([CC, "-m64", "-std=gnu17", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert out == [" aa aa aa aa 65 87 dc fe aa aa aa aa",
                   " aa aa aa aa 0d f0 ad 0b aa aa aa aa",
                   "calls 1 word 0badf00e"]


GET_PROGRAM = r"""
#include <stdio.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"

typedef struct { u8 guard0[2]; u8 lo; u8 hi; } Gh;
typedef struct { u8 guard0[2]; s8 lo; s8 hi; } Gs;
static s8 g_lo[1] = { -2 }, g_hi[1] = { 0x12 };

int main(void) {
    Gh r = { { 0xAA, 0xAA }, 0x65, 0x87 };
    Gs s = { { 0xAA, 0xAA }, -1, -128 };
    Gh *lo = &r;                                         /* a base named like the macro's parameter */
    printf("%04x %04x %04x %04x\n", (unsigned)PS1_GET_BYTE_PAIR_HALF(r.lo, r.hi), (unsigned)PS1_GET_BYTE_PAIR_HALF(s.lo, s.hi),
           (unsigned)PS1_GET_BYTE_PAIR_HALF(lo->lo, lo->hi), (unsigned)PS1_GET_BYTE_PAIR_HALF(g_lo[0], g_hi[0]));
    printf("%d %d\n", (int)sizeof(PS1_GET_BYTE_PAIR_HALF(r.lo, r.hi)), (PS1_GET_BYTE_PAIR_HALF(s.lo, s.hi) & 0x3F) + 0x10);
    return 0;
}
"""


def test_pc_get_byte_pair_half_reads_the_ps1_halfword(tmp_path):
    """PS1_GET_BYTE_PAIR_HALF (user ruling 2026-11-10, question 31): the value of the PS1's lhu over the two bytes, the low byte
    from lo (little-endian), unsigned whatever the fields' signedness, a u16."""
    src = tmp_path / "t.c"
    src.write_text(GET_PROGRAM)
    exe = tmp_path / "t"
    r = subprocess.run([CC, "-m64", "-std=gnu17", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert out == ["8765 80ff 8765 12fe", "2 79"]


MATRIX_PROGRAM = r"""
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libgte.h"
#ifdef PS1_ARM
#include "ps1arm.h"                                     /* the PS1 build's own definition (from VERSION_US), run on the host */
#endif

static int calls;
static u32 next(void) { calls++; return 0xFEDC8765u; }

static void dump(const char *name, const MATRIX *m) {
    const u8 *b = (const u8 *)m;
    int i;
    printf("%s", name);
    for (i = 0x0E; i < 0x18; i++)                       /* m[2][1], m[2][2], the padding, t[0] */
        printf(" %02x", b[i]);
    printf("\n");
}

int main(void) {
    MATRIX a, b, c, d;
    MATRIX *p = &d;
    memset(&a, 0xAA, sizeof a); memset(&b, 0xAA, sizeof b); memset(&c, 0xAA, sizeof c); memset(&d, 0xAA, sizeof d);
    a.m[2][2] = 1;
    PS1_SET_MATRIX_PAD_WORD(a, (u32)a.m[2][2] << 16);   /* a word derived from the destination (review finding 2) */
    dump("derived", &a);
    b.m[2][2] = 0x5678;
    PS1_SET_MATRIX_PAD_WORD(b, ((u32)b.m[2][2] << 16) | 0x1234);
    dump("mixed", &b);
    PS1_SET_MATRIX_PAD_WORD(c, next());                  /* a nonzero high half, evaluated once */
    dump("high", &c);
    PS1_SET_MATRIX_PAD_WORD(*p, 0x1000);                 /* the game's form: the identity's m[2][2] through a pointer */
    dump("ident", &d);
    printf("calls %d\n", calls);
    return 0;
}
"""


def ps1_arm_definition():
    """The `#define PS1_SET_MATRIX_PAD_WORD` line of the PS1 build (VERSION_US), read from the preprocessor."""
    probe = '#include "common.h"\n#include "ps1ptr.h"\n#include "ps1ops.h"\n'
    r = subprocess.run([CC, "-E", "-dM", "-DVERSION_US", "-I", str(ROOT / "include"), "-x", "c", "-"], input=probe,
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    lines = [line for line in r.stdout.splitlines() if line.startswith("#define PS1_SET_MATRIX_PAD_WORD(")]
    assert len(lines) == 1, lines
    assert "*(u32 *)&(mat).m[2][2]" in lines[0], lines[0]      # the one word store, unchanged
    return lines[0]


@pytest.mark.parametrize("arm", ["pc", "ps1"])
def test_matrix_pad_word_pc_arm_stores_the_ps1_bytes(tmp_path, arm):
    """PS1_SET_MATRIX_PAD_WORD (m7-ps1split2fix2 r1, review finding 2): the PC arm and the PS1 arm (its one word store, the
    VERSION_US definition built here for the host: both are little-endian) leave the same bytes at m[2][2] and the padding,
    with the word taken once and before either store, so a word derived from m[2][2] sees the old value; m[2][1] and t[0]
    are untouched. The PC arm before this fix printed `derived ... 00 00 00 00`, `mixed ... 34 12 34 12` and `calls 2`."""
    src = tmp_path / "t.c"
    src.write_text(MATRIX_PROGRAM)
    exe = tmp_path / "t"
    defs = []
    if arm == "ps1":
        (tmp_path / "ps1arm.h").write_text("#undef PS1_SET_MATRIX_PAD_WORD\n" + ps1_arm_definition() + "\n")
        defs = ["-DPS1_ARM", "-I", str(tmp_path)]
    r = subprocess.run([CC, "-m64", "-std=gnu17", "-Wall", "-Werror", "-fno-strict-aliasing", "-DVERSION_PC", *defs,
                        "-I", str(ROOT / "include"), "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert out == ["derived aa aa 00 00 01 00 aa aa aa aa",   # the PS1 word 0x00010000 (m[2][2] was 1)
                   "mixed aa aa 34 12 78 56 aa aa aa aa",     # 0x56781234
                   "high aa aa 65 87 dc fe aa aa aa aa",      # 0xFEDC8765
                   "ident aa aa 00 10 00 00 aa aa aa aa",     # 0x00001000
                   "calls 1"]


ROT_PROGRAM = r"""
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libgte.h"

static int calls;
static u32 next(void) { calls++; return 0xFEDC8765u; }

int main(void) {
    MATRIX a;
    const u8 *b = (const u8 *)&a;
    int i;
    memset(&a, 0xAA, sizeof a);
    PS1_SET_MATRIX_ROT_WORDS(a, 0x11112222u, 0x33334444u, 0x55556666u, 0x77778888u, next());
    for (i = 0; i < 0x18; i++)                          /* the rotation part, the padding, t[0] */
        printf("%s%02x", i ? " " : "", b[i]);
    printf("\ncalls %d\n", calls);
    return 0;
}
"""


def test_matrix_rot_words_pc_arm_stores_the_ps1_bytes(tmp_path):
    """PS1_SET_MATRIX_ROT_WORDS (m7-promo4 r1): the PC arm leaves the bytes the PS1's five little-endian word stores at +0..+0x13
    leave (the low half of each word in the lower field, word 4 over m[2][2] and the padding), evaluates each word once and leaves
    t[0] untouched."""
    src = tmp_path / "t.c"
    src.write_text(ROT_PROGRAM)
    exe = tmp_path / "t"
    r = subprocess.run([CC, "-m64", "-std=gnu17", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        "-o", str(exe), str(src)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
    assert out == ["22 22 11 11 44 44 33 33 66 66 55 55 88 88 77 77 65 87 dc fe aa aa aa aa", "calls 1"]


def test_camera_probe_one_object_and_scalar_ps1_stores(tmp_path):
    """FM8-R R2: synthetic eight-byte input, untouched residue and adjacent guards."""
    program = r'''
#include <assert.h>
#include <string.h>
#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libgte.h"
int main(void) {
    struct { u16 before; SVECTOR probe[1]; u16 after; } a;
    int x = -32768, y = 32767, z = -1;
    memset(&a, 0xAA, sizeof a);
    PS1_SET_CAMERA_PROBE(a.probe, absent_y, absent_z, x++, y--, z++);
    assert(sizeof a.probe == 8);
    assert(a.probe[0].vx == -32768 && a.probe[0].vy == 32767 && a.probe[0].vz == -1);
    assert(x == -32767 && y == 32766 && z == 0);
    assert((u16)a.probe[0].pad == 0xAAAA && a.before == 0xAAAA && a.after == 0xAAAA);
    return 0;
}
'''
    src, exe = tmp_path / "probe.c", tmp_path / "probe"
    src.write_text(program)
    r = subprocess.run([CC, "-std=gnu17", "-Wall", "-Werror", "-DVERSION_PC", "-I", str(ROOT / "include"),
                        str(src), "-o", str(exe)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    subprocess.run([str(exe)], check=True)
    src.write_text('#include "ps1ops.h"\nvoid f(void) { PS1_SET_CAMERA_PROBE(px, py, pz, x, y, z); }\n')
    r = subprocess.run([CC, "-E", "-P", "-I", str(ROOT / "include"), str(src)], capture_output=True, text=True, check=True)
    assert '(*PS1_P(s16, PS1_A(&(px))) = (x), *PS1_P(s16, PS1_A(&(py))) = (y), *PS1_P(s16, PS1_A(&(pz))) = (z))' in r.stdout
