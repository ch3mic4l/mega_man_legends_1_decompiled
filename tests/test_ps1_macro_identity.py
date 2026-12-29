"""cc1 identity of the portable forms (docs/PLAN.md section 2.7, conventions C1 and C6; docs/pc-port/matching-safety.md, "Matching
safety"): on the PS1 build, `PS1_P`/`PS1_A` and the libgpu link macros must compile, through the project's real PS1
pipeline (`configure.cc_stages`: cpp, cc1, maspsx, as), to the same `.text` and relocations as the forms m2c writes
(a pointer-typed field, a plain cast, `& 0xFFFFFF` / `& 0xFF000000` link math). A later edit of include/ps1ptr.h,
include/ps1ops.h or include/psyq/libgpu.h that changes PS1 codegen fails here, in seconds, before `make check`.

Each pair is two spellings of one function (the same name and signature, `A` through the header macros, `B` as
written without them). All the A spellings go into one C file and all the B spellings into another, which are
compiled once per compiler setting (main -G32, overlays and LOGO -G0, and the loader file's own -G0 when it is not
the same settings): a handful of compiles in all. The two objects are compared per function, byte for byte, read from
the ELF files directly (`Elf`, `functions`): the bytes the symbol covers, the symbol size, the relocations in it
(offset in the function, type, symbol), the bytes no function covers, and every allocated data section (bytes or size,
relocations). Nothing is normalised and no disassembler text is compared (it is only shown in a failure message).
Controls: `CONTROL` is deliberately different and must be reported; the `test_the_comparator_*` tests assemble
small objects to prove zero padding moved between functions, a size change alone and a changed relocation symbol are
each reported.

The snippets are synthetic C written for this test; no game code, assembly or bytes. They live under tests/, outside
the scope of `make pc-check`'s literal lint (it reads `src/**/*.c` and `include/**/*.h`), which is why the open-coded
masks may appear here.

To cover a new macro: add a `Pair` to PAIRS, with the function named `f_<name>`, the same prototype on both sides and
the pre-header form as B, and every type or extern it needs inside both texts (a name used by two pairs would clash:
suffix it with the pair's name)."""
import re
import shutil
import struct
import subprocess
import sys
from collections import namedtuple
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import gprobe  # noqa: E402

OBJDUMP = "mipsel-linux-gnu-objdump"
pytestmark = pytest.mark.skipif(
    not all((ROOT / p).exists() for p in ("bin/gcc-2.7.2-psx/cc1", "tools/maspsx/maspsx.py", ".venv/bin/python"))
    or shutil.which(configure.CPP) is None  # the MIPS cpp, else the host cpp-12 (Ubuntu 26.04 has no MIPS cpp)
    or any(shutil.which(f"mipsel-linux-gnu-{t}") is None for t in ("as", "objdump")),
    reason="needs cc1 (make tools), the maspsx submodule, the venv and the mipsel binutils")

Pair = namedtuple("Pair", "name a b")

PRELUDE = '#include "common.h"\n#include "ps1ptr.h"\n#include "ps1ops.h"\n#include "psyq/libgpu.h"\n'

# --- C1: a stored address as u32 followed with PS1_P / turned back with PS1_A -------------------------------------

P_PAIRS = [
    Pair("p_field",  # a chain link stored as a u32 field
         "typedef struct { u32 next; s32 v; } NodeA;\n"
         "s32 f_p_field(NodeA *n) { return PS1_P(NodeA, n->next)->v; }\n",
         "typedef struct NodeB { struct NodeB *next; s32 v; } NodeB;\n"
         "s32 f_p_field(NodeB *n) { return n->next->v; }\n"),
    Pair("p_cast",  # an address table in data, one hop
         "extern u32 tbl_p_cast[];\n"
         "s32 f_p_cast(s32 i) { return *PS1_P(s32, tbl_p_cast[i]); }\n",
         "extern s32 *tbl_p_cast[];\n"
         "s32 f_p_cast(s32 i) { return *tbl_p_cast[i]; }\n"),
    Pair("p_walk",  # a loop that follows a chain
         "typedef struct { u32 next; s32 v; } WalkA;\n"
         "s32 f_p_walk(u32 head) {\n"
         "    s32 sum = 0;\n"
         "    while (head != 0) {\n"
         "        WalkA *n = PS1_P(WalkA, head);\n"
         "        sum += n->v;\n"
         "        head = n->next;\n"
         "    }\n"
         "    return sum;\n"
         "}\n",
         "typedef struct WalkB { struct WalkB *next; s32 v; } WalkB;\n"
         "s32 f_p_walk(u32 head) {\n"
         "    s32 sum = 0;\n"
         "    WalkB *n = (WalkB *)head;\n"
         "    while (n != 0) {\n"
         "        sum += n->v;\n"
         "        n = n->next;\n"
         "    }\n"
         "    return sum;\n"
         "}\n"),
    Pair("p_two_level",  # the loader's shape: a table of addresses of tables of addresses of records
         "extern u32 sel_p_two_level[];\n"
         "extern u32 recs_p_two_level[];\n"
         "u32 f_p_two_level(u32 id) {\n"
         "    u32 *p = PS1_P(u32, sel_p_two_level[id >> 28]);\n"
         "    u32 *r = PS1_P(u32, PS1_P(u32, recs_p_two_level[id >> 28])[(id << 4) >> 20]);\n"
         "    return p[(id << 4) >> 20] + r[(id & 0xFFFF) * 2];\n"
         "}\n",
         "extern u32 *sel_p_two_level[];\n"
         "extern u32 **recs_p_two_level[];\n"
         "u32 f_p_two_level(u32 id) {\n"
         "    u32 *p = sel_p_two_level[id >> 28];\n"
         "    u32 *r = recs_p_two_level[id >> 28][(id << 4) >> 20];\n"
         "    return p[(id << 4) >> 20] + r[(id & 0xFFFF) * 2];\n"
         "}\n"),
    Pair("p_cursor",  # a read cursor advanced in a loop, kept as an address
         "extern u32 cur_p_cursor;\n"
         "extern u8 src_p_cursor[];\n"
         "void f_p_cursor(s32 n) {\n"
         "    u8 *s = src_p_cursor;\n"
         "    for (; n != 0; n--) {\n"
         "        *PS1_P(u8, cur_p_cursor) = *s++;\n"
         "        cur_p_cursor += 1;\n"
         "    }\n"
         "}\n",
         "extern u8 *cur_p_cursor;\n"
         "extern u8 src_p_cursor[];\n"
         "void f_p_cursor(s32 n) {\n"
         "    u8 *s = src_p_cursor;\n"
         "    for (; n != 0; n--) {\n"
         "        *cur_p_cursor = *s++;\n"
         "        cur_p_cursor += 1;\n"
         "    }\n"
         "}\n"),
    Pair("fn_call",  # PS1_FN: a table of code addresses, the selected entry called (u32 entries vs pointer entries)
         "extern u32 tbl_fn_call[];\n"
         "typedef void FnCallT(s32 *);\n"
         "void f_fn_call(s32 *o, s32 k) { PS1_FN(FnCallT, tbl_fn_call[k])(o); }\n",
         "typedef void FnCallT(s32 *);\n"
         "extern FnCallT *tbl_fn_call[];\n"
         "void f_fn_call(s32 *o, s32 k) { tbl_fn_call[k](o); }\n"),
    Pair("fn_ret",  # PS1_FN returning a value, entry in a stored field
         "typedef struct { u32 fn; s32 v; } FnRetA;\n"
         "typedef s32 FnRetT(s32, s32);\n"
         "s32 f_fn_ret(FnRetA *h, s32 a) { return PS1_FN(FnRetT, h->fn)(a, h->v); }\n",
         "typedef s32 FnRetT(s32, s32);\n"
         "typedef struct { FnRetT *fn; s32 v; } FnRetB;\n"
         "s32 f_fn_ret(FnRetB *h, s32 a) { return h->fn(a, h->v); }\n"),
    Pair("a_store",  # PS1_A: the address of a table element stored into a slot
         "extern u32 slot_a_store[];\n"
         "extern s32 tab_a_store[];\n"
         "void f_a_store(s32 i) { slot_a_store[0] = PS1_A(&tab_a_store[i]); }\n",
         "extern s32 *slot_a_store[];\n"
         "extern s32 tab_a_store[];\n"
         "void f_a_store(s32 i) { slot_a_store[0] = &tab_a_store[i]; }\n"),
    Pair("a_ptr_to_u32",  # PS1_A against the plain (u32) cast
         "u32 f_a_ptr_to_u32(void *p) { return PS1_A(p); }\n",
         "u32 f_a_ptr_to_u32(void *p) { return (u32)p; }\n"),
    Pair("sllv_byte",  # PS1_SLLV (include/ps1ops.h): a bit picked by a count read from a byte field
         "typedef struct { u8 pad; u8 n; } SllvA;\n"
         "s32 f_sllv_byte(SllvA *r, s32 m) { return m & PS1_SLLV(1, r->n); }\n",
         "typedef struct { u8 pad; u8 n; } SllvB;\n"
         "s32 f_sllv_byte(SllvB *r, s32 m) { return m & (1 << r->n); }\n"),
    Pair("sllv_word",  # PS1_SLLV with a signed word on both sides
         "s32 f_sllv_word(s32 x, s32 n) { return PS1_SLLV(x, n); }\n",
         "s32 f_sllv_word(s32 x, s32 n) { return x << n; }\n"),
    Pair("srav_byte",  # PS1_SRAV: a constant shifted right by a count read from a byte field (st0e func_8010E8A0)
         "typedef struct { u8 pad; u8 n; } SravA;\n"
         "s32 f_srav_byte(SravA *r) { return PS1_SRAV(3, r->n) & 1; }\n",
         "typedef struct { u8 pad; u8 n; } SravB;\n"
         "s32 f_srav_byte(SravB *r) { return (3 >> r->n) & 1; }\n"),
    Pair("srav_extern",  # PS1_SRAV: a signed word global shifted by a byte-field count, one bit tested (func_8010E8A0)
         "typedef struct { u8 pad; u8 n; } SravC;\n"
         "extern s32 g_srav_mask;\n"
         "s32 f_srav_extern(SravC *r) { return PS1_SRAV(g_srav_mask, r->n) & 1; }\n",
         "typedef struct { u8 pad; u8 n; } SravD;\n"
         "extern s32 g_srav_mask;\n"
         "s32 f_srav_extern(SravD *r) { return (g_srav_mask >> r->n) & 1; }\n"),
    Pair("srav_word",  # PS1_SRAV with a signed word on both sides (srav)
         "s32 f_srav_word(s32 x, s32 n) { return PS1_SRAV(x, n); }\n",
         "s32 f_srav_word(s32 x, s32 n) { return x >> n; }\n"),
    Pair("sp_below",  # PS1_SP_BELOW (Stack_test_below_limit): the stack pointer compared with a limit, the asm written out
         "u32 f_sp_below(u32 limit) { return PS1_SP_BELOW(limit); }\n",
         "u32 f_sp_below(u32 limit) { u32 r; __asm__ volatile(\"sltu\\t%0,$sp,%1\" : \"=r\"(r) : \"r\"(limit)); return r; }\n"),
    Pair("break_word",  # PS1_BREAK (Cpu_break_1_6): the encoded instruction against the word `break 1, 6` assembles to
         "void f_break_word(void) { PS1_BREAK(1, 6); }\n",
         "void f_break_word(void) { __asm__ volatile(\".word 0x0001018D\"); }\n"),
    # STG_SET_SCALEZ_COLOUR (include/ovl/stgrec.h, ruling 2026-11-07) against the cast word store it replaces: a
    # constant pair folded into one word, a word from a variable z with colour 0 (Stg_near_actor_init), both variable
    Pair("scalez_const",
         '#include "ovl/stgrec.h"\n'
         "void f_scalez_const(StgRec *r) { STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210); }\n",
         '#include "ovl/stgrec.h"\n'
         "void f_scalez_const(StgRec *r) { *(u32 *)((u8 *)r + 0x15C) = 0x42100200; }\n"),
    Pair("scalez_var",
         "void f_scalez_var(StgRec *r, u32 z) { STG_SET_SCALEZ_COLOUR(r, z, 0); r->f15E = 0x4210; }\n",
         "void f_scalez_var(StgRec *r, u32 z) { *(u32 *)((u8 *)r + 0x15C) = z; r->f15E = 0x4210; }\n"),
    Pair("scalez_both",
         "void f_scalez_both(StgRec *r, u16 z, u16 c) { STG_SET_SCALEZ_COLOUR(r, z, c); }\n",
         "void f_scalez_both(StgRec *r, u16 z, u16 c) { *(u32 *)((u8 *)r + 0x15C) = z | (c << 16); }\n"),
    # The four-field and computed-pair macros (include/ps1ops.h, ruling 2026-11-10) against the cast store each replaces:
    # a constant word over four bytes (a zero and a mixed one), over a halfword and two bytes, over two bytes and a
    # halfword, a negative byte (masked to its field), and the computed pairs from a variable, an address, a field read
    # and rand() (the value evaluated once, before the store, as in the cast form).
    Pair("quad_zero",
         "typedef struct { s32 a; u8 b0, b1, b2, b3; } QuadA;\n"
         "void f_quad_zero(QuadA *r) { PS1_SET_BYTE_QUAD(r->b0, r->b1, r->b2, r->b3, 0, 0, 0, 0); }\n",
         "typedef struct { s32 a; u8 b0, b1, b2, b3; } QuadB;\n"
         "void f_quad_zero(QuadB *r) { *(u32 *)((u8 *)r + 4) = 0; }\n"),
    Pair("quad_mixed",
         "typedef struct { s32 a; u8 b0, b1, b2, b3; } QuadC;\n"
         "void f_quad_mixed(QuadC *r) { PS1_SET_BYTE_QUAD(r->b0, r->b1, r->b2, r->b3, 0x80, 0x80, 0x80, 0x2A); }\n",
         "typedef struct { s32 a; u8 b0, b1, b2, b3; } QuadD;\n"
         "void f_quad_mixed(QuadD *r) { *(u32 *)&r->b0 = 0x2A808080; }\n"),
    Pair("quad_neg",
         "typedef struct { s8 b0, b1, b2, b3; } QuadE;\n"
         "void f_quad_neg(QuadE *r) { PS1_SET_BYTE_QUAD(r->b0, r->b1, r->b2, r->b3, -1, 0, 1, 0); }\n",
         "typedef struct { s8 b0, b1, b2, b3; } QuadF;\n"
         "void f_quad_neg(QuadF *r) { *(u32 *)r = 0x000100FF; }\n"),
    Pair("half_byte_byte",
         "typedef struct { s16 h; u8 b2, b3; } HbbA;\n"
         "void f_half_byte_byte(HbbA *r) { PS1_SET_HALF_BYTE_BYTE(r->h, r->b2, r->b3, 0x1000, 0, 0); }\n",
         "typedef struct { s16 h; u8 b2, b3; } HbbB;\n"
         "void f_half_byte_byte(HbbB *r) { *(u32 *)&r->h = 0x1000; }\n"),
    Pair("byte_byte_half",
         "typedef struct { u8 b0, b1; u16 h; } BbhA;\n"
         "void f_byte_byte_half(BbhA *r) { PS1_SET_BYTE_BYTE_HALF(r->b0, r->b1, r->h, 1, 2, 0x8000); }\n",
         "typedef struct { u8 b0, b1; u16 h; } BbhB;\n"
         "void f_byte_byte_half(BbhB *r) { *(u32 *)&r->b0 = 0x80000201; }\n"),
    Pair("pair_word_var",
         "typedef struct { s32 a; s16 lo, hi; } PwA;\n"
         "void f_pair_word_var(PwA *r, s32 v) { PS1_SET_HALF_PAIR_WORD(r->lo, r->hi, v); r->a = 1; }\n",
         "typedef struct { s32 a; s16 lo, hi; } PwB;\n"
         "void f_pair_word_var(PwB *r, s32 v) { *(u32 *)((u8 *)r + 4) = v; r->a = 1; }\n"),
    Pair("pair_word_addr",
         "typedef struct { u16 lo, hi; } PwC;\n"
         "extern s32 g_pair_word_addr[4];\n"
         "void f_pair_word_addr(PwC *r, s32 i) { PS1_SET_HALF_PAIR_WORD(r->lo, r->hi, PS1_A(&g_pair_word_addr[i])); }\n",
         "typedef struct { u16 lo, hi; } PwD;\n"
         "extern s32 g_pair_word_addr[4];\n"
         "void f_pair_word_addr(PwD *r, s32 i) { *(u32 *)&r->lo = (u32)&g_pair_word_addr[i]; }\n"),
    Pair("pair_word_field",
         "typedef struct { s16 lo, hi; u32 src; } PwE;\n"
         "void f_pair_word_field(PwE *r, PwE *s) { PS1_SET_HALF_PAIR_WORD(r->lo, r->hi, s->src + 0x10000); }\n",
         "typedef struct { s16 lo, hi; u32 src; } PwF;\n"
         "void f_pair_word_field(PwF *r, PwF *s) { *(u32 *)&r->lo = s->src + 0x10000; }\n"),
    Pair("pair_half_rand",
         "typedef struct { u8 pad[2]; u8 lo, hi; } PhA;\n"
         "s32 rand(void);\n"
         "void f_pair_half_rand(PhA *r) { PS1_SET_BYTE_PAIR_HALF(r->lo, r->hi, rand()); r->pad[0] = 0; }\n",
         "typedef struct { u8 pad[2]; u8 lo, hi; } PhB;\n"
         "s32 rand(void);\n"
         "void f_pair_half_rand(PhB *r) { *(u16 *)((u8 *)r + 2) = rand(); r->pad[0] = 0; }\n"),
    Pair("half_byte_byte_word",
         "typedef struct { s32 a; u16 h; u8 b2, b3; s32 src; } HbwA;\n"
         "extern u32 g_half_byte_byte_word;\n"
         "s32 f_half_byte_byte_word(HbwA *r) { PS1_SET_HALF_BYTE_BYTE_WORD(r->h, r->b2, r->b3, r->src); return g_half_byte_byte_word; }\n",
         "typedef struct { s32 a; u16 h; u8 b2, b3; s32 src; } HbwB;\n"
         "extern u32 g_half_byte_byte_word;\n"
         "s32 f_half_byte_byte_word(HbwB *r) { ((struct { u32 w; } *)&r->h)->w = r->src; return g_half_byte_byte_word; }\n"),
    # the read twin (user ruling 2026-11-10, question 31): one lhu, masked and added as st05 func_8010BE64 does with +0x36A
    Pair("get_pair_half_mask",
         "typedef struct { u8 pad[2]; u8 lo, hi; } GhA;\n"
         "s32 f_get_pair_half_mask(GhA *r) { return (PS1_GET_BYTE_PAIR_HALF(r->lo, r->hi) & 0x3F) + 0x10; }\n",
         "typedef struct { u8 pad[2]; u8 lo, hi; } GhB;\n"
         "s32 f_get_pair_half_mask(GhB *r) { return (*(u16 *)&r->lo & 0x3F) + 0x10; }\n"),
    # two adjacent byte globals tested as one halfword (the Game_stage / D_800C1B61 form)
    Pair("get_pair_half_globals",
         "extern s8 g_ghp_lo[], g_ghp_hi[];\nvoid g_ghp_call(void);\n"
         "void f_get_pair_half_globals(void) { if (PS1_GET_BYTE_PAIR_HALF(g_ghp_lo[0], g_ghp_hi[0]) == 0xA) g_ghp_call(); }\n",
         "extern s8 g_ghp_lo[], g_ghp_hi[];\nvoid g_ghp_call(void);\n"
         "void f_get_pair_half_globals(void) { if (*(u16 *)&g_ghp_lo[0] == 0xA) g_ghp_call(); }\n"),
]

# --- C6: the libgpu link macros ----------------------------------------------------------------------------------
# Each macro is compared with two hand-written spellings (neither uses the header):
#   classic  the Psy-Q expansion, a P_TAG bitfield access: this is what the macros are, so it must always be identical
#            (it catches a cast, a parenthesis or an operand order that a macro edit changes);
#   mask     the form m2c writes for a tag word: `(w & 0xFF000000) | (v & 0xFFFFFF)`. cc1 compiles some of these to the
#            same code and others not (a byte store against a read-modify-write, the order two constants are loaded
#            in): MASK_SAME are identical and asserted so, MASK_DIFFERS are known to differ and asserted so, which
#            pins the finding in docs/pc-port.md: a decompiled function written with masks is converted to the macro
#            only when `tools/diff.py` says MATCH, never by search and replace.

def fn(ret, name, params, body):
    return f"{ret} f_{name}({params}) {{ {body} }}\n"


# (name, return type, parameters, macro body, classic body, mask body)
LINK = [
    ("getaddr", "u32", "void *p", "return getaddr(p);",
     "return (u32)(((P_TAG *)(p))->addr);",
     "return *(u32 *)p & 0xFFFFFF;"),
    ("setaddr", "void", "void *p, u32 a", "setaddr(p, a);",
     "((P_TAG *)(p))->addr = (u32)(a);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | (a & 0xFFFFFF);"),
    ("getlen", "u32", "void *p", "return getlen(p);",
     "return (u8)(((P_TAG *)(p))->len);",
     "return (u8)(*(u32 *)p >> 24);"),
    ("setlen", "void", "void *p, u32 n", "setlen(p, n);",
     "((P_TAG *)(p))->len = (u32)(n);",
     "*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (n << 24);"),
    ("getcode", "u32", "void *p", "return getcode(p);",
     "return ((u8 *)(p))[7];",
     "return *((u8 *)p + 7);"),
    ("setcode", "void", "void *p, u32 c", "setcode(p, c);",
     "((u8 *)(p))[7] = (u8)(c);",
     "*((u8 *)p + 7) = (u8)c;"),
    ("isendprim", "s32", "void *p", "return isendprim(p);",
     "return (u32)(((P_TAG *)(p))->addr) == 0xFFFFFF;",
     "return (*(u32 *)p & 0xFFFFFF) == 0xFFFFFF;"),
    ("termPrim", "void", "void *p", "termPrim(p);",
     "((P_TAG *)(p))->addr = (u32)(0xFFFFFF);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | 0xFFFFFF;"),
    ("nextPrim", "void *", "void *p", "return nextPrim(p);",
     "return (void *)((u32)(((P_TAG *)(p))->addr) | 0x80000000);",
     "return (void *)((*(u32 *)p & 0xFFFFFF) | 0x80000000);"),
    ("addPrim", "void", "void *ot, void *p", "addPrim(ot, p);",
     "((P_TAG *)(p))->addr = (u32)(((P_TAG *)(ot))->addr), ((P_TAG *)(ot))->addr = (u32)(p);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);"
     " *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p & 0xFFFFFF);"),
    ("addPrims", "void", "void *ot, void *p0, void *p1", "addPrims(ot, p0, p1);",
     "((P_TAG *)(p1))->addr = (u32)(((P_TAG *)(ot))->addr), ((P_TAG *)(ot))->addr = (u32)(p0);",
     "*(u32 *)p1 = (*(u32 *)p1 & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);"
     " *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p0 & 0xFFFFFF);"),
    ("catPrim", "void", "void *p0, void *p1", "catPrim(p0, p1);",
     "((P_TAG *)(p0))->addr = (u32)(p1);",
     "*(u32 *)p0 = (*(u32 *)p0 & 0xFF000000) | ((u32)p1 & 0xFFFFFF);"),
    # a link into an ordering table that is a member of a struct reached through an address (the shape of real code)
    ("addPrim_into_member", "void", "void *p",
     "EnvA *e = PS1_P(EnvA, env_addPrim_into_member[0]); addPrim(&e->ot, p);",
     "EnvA *e = PS1_P(EnvA, env_addPrim_into_member[0]);"
     " ((P_TAG *)(p))->addr = (u32)(((P_TAG *)(&e->ot))->addr), ((P_TAG *)(&e->ot))->addr = (u32)(p);",
     "u8 *e = (u8 *)env_addPrim_into_member[0];"
     " *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)(e + 0x78) & 0xFFFFFF);"
     " *(u32 *)(e + 0x78) = (*(u32 *)(e + 0x78) & 0xFF000000) | ((u32)p & 0xFFFFFF);"),
    # the walker's loop: follow the links to the end marker
    ("walk_ot", "s32", "void *p",
     "s32 n = 0; while (!isendprim(p)) { p = nextPrim(p); n++; } return n;",
     "s32 n = 0; while ((u32)(((P_TAG *)(p))->addr) != 0xFFFFFF)"
     " { p = (void *)((u32)(((P_TAG *)(p))->addr) | 0x80000000); n++; } return n;",
     "s32 n = 0; while ((*(u32 *)p & 0xFFFFFF) != 0xFFFFFF)"
     " { p = (void *)((*(u32 *)p & 0xFFFFFF) | 0x80000000); n++; } return n;"),
]

MEMBER_TYPES = "typedef struct { u8 pad[0x78]; P_TAG ot; } EnvA;\nextern u32 env_addPrim_into_member[];\n"


def link_pairs(which, names=None):
    col = {"classic": 4, "mask": 5}[which]
    out = []
    for row in LINK:
        if names is not None and row[0] not in names:
            continue
        pre = MEMBER_TYPES if row[0] == "addPrim_into_member" else ""
        name = f"{which}_{row[0]}"
        out.append(Pair(name, pre + fn(row[1], name, row[2], row[3]), pre + fn(row[1], name, row[2], row[col])))
    return out


# the masks that cc1 compiles to the same code as the macro, and those it does not (measured; see the header comment)
MASK_DIFFERS = {"setlen", "termPrim", "addPrim", "addPrims", "addPrim_into_member"}
CLASSIC = link_pairs("classic")
MASK_SAME = link_pairs("mask", {r[0] for r in LINK} - MASK_DIFFERS)
MASK_DIFFERENT = link_pairs("mask", MASK_DIFFERS)

# the control: addPrim against the same two steps in the other order. It must NOT compile the same.
CONTROL = Pair("control",
               "void f_control(void *ot, void *p) { addPrim(ot, p); }\n",
               "void f_control(void *ot, void *p) {\n"
               "    *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p & 0xFFFFFF);\n"
               "    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);\n"
               "}\n")


# --- the primitive initialisers and the attribute macros (docs/pc-port/matching-safety.md, "Matching safety") --------------------------
# Same scheme: each macro against the hand-written spelling a decompiled function has (struct member stores, the shifts of
# the attribute words), which must be identical (SET); and, for the initialisers that set the tag's length, the m2c mask
# form of that store, which cc1 compiles differently (a read-modify-write of the tag word), as for `setlen` above: those
# are pinned (SET_MASK_DIFFERS, filled in from the measurement).

# (name, return type, parameters, macro body, hand-written body)
SET = [
    ("setPolyF3", "void", "POLY_F3 *p", "setPolyF3(p);", "((P_TAG *)p)->len = 4; p->code = 0x20;"),
    ("setPolyF4", "void", "POLY_F4 *p", "setPolyF4(p);", "((P_TAG *)p)->len = 5; p->code = 0x28;"),
    ("setPolyFT3", "void", "POLY_FT3 *p", "setPolyFT3(p);", "((P_TAG *)p)->len = 7; p->code = 0x24;"),
    ("setPolyFT4", "void", "POLY_FT4 *p", "setPolyFT4(p);", "((P_TAG *)p)->len = 9; p->code = 0x2C;"),
    ("setPolyG3", "void", "POLY_G3 *p", "setPolyG3(p);", "((P_TAG *)p)->len = 6; p->code = 0x30;"),
    ("setPolyG4", "void", "POLY_G4 *p", "setPolyG4(p);", "((P_TAG *)p)->len = 8; p->code = 0x38;"),
    ("setPolyGT3", "void", "POLY_GT3 *p", "setPolyGT3(p);", "((P_TAG *)p)->len = 9; p->code = 0x34;"),
    ("setPolyGT4", "void", "POLY_GT4 *p", "setPolyGT4(p);", "((P_TAG *)p)->len = 12; p->code = 0x3C;"),
    ("setLineF2", "void", "LINE_F2 *p", "setLineF2(p);", "((P_TAG *)p)->len = 3; p->code = 0x40;"),
    ("setLineF3", "void", "LINE_F3 *p", "setLineF3(p);",
     "((P_TAG *)p)->len = 5; p->code = 0x48; p->pad = 0x55555555;"),
    ("setLineF4", "void", "LINE_F4 *p", "setLineF4(p);",
     "((P_TAG *)p)->len = 6; p->code = 0x4C; p->pad = 0x55555555;"),
    ("setLineG2", "void", "LINE_G2 *p", "setLineG2(p);", "((P_TAG *)p)->len = 4; p->code = 0x50;"),
    ("setLineG3", "void", "LINE_G3 *p", "setLineG3(p);",
     "((P_TAG *)p)->len = 7; p->code = 0x58; p->pad = 0x55555555;"),
    ("setLineG4", "void", "LINE_G4 *p", "setLineG4(p);",
     "((P_TAG *)p)->len = 9; p->code = 0x5C; p->pad = 0x55555555;"),
    ("setSprt", "void", "SPRT *p", "setSprt(p);", "((P_TAG *)p)->len = 4; p->code = 0x64;"),
    ("setSprt8", "void", "SPRT_8 *p", "setSprt8(p);", "((P_TAG *)p)->len = 3; p->code = 0x74;"),
    ("setSprt16", "void", "SPRT_16 *p", "setSprt16(p);", "((P_TAG *)p)->len = 3; p->code = 0x7C;"),
    ("setTile", "void", "TILE *p", "setTile(p);", "((P_TAG *)p)->len = 3; p->code = 0x60;"),
    ("setTile1", "void", "TILE_1 *p", "setTile1(p);", "((P_TAG *)p)->len = 2; p->code = 0x68;"),
    ("setTile8", "void", "TILE_8 *p", "setTile8(p);", "((P_TAG *)p)->len = 2; p->code = 0x70;"),
    ("setTile16", "void", "TILE_16 *p", "setTile16(p);", "((P_TAG *)p)->len = 2; p->code = 0x78;"),
    ("setSemiTrans", "void", "POLY_F4 *p, s32 abe", "setSemiTrans(p, abe);",
     "if (abe) { p->code |= 0x02; } else { p->code &= ~0x02; }"),
    ("setShadeTex", "void", "POLY_FT4 *p, s32 tge", "setShadeTex(p, tge);",
     "if (tge) { p->code |= 0x01; } else { p->code &= ~0x01; }"),
    ("setRGB0", "void", "POLY_G4 *p, u8 r, u8 g, u8 b", "setRGB0(p, r, g, b);", "p->r0 = r; p->g0 = g; p->b0 = b;"),
    ("setRGB1", "void", "POLY_G4 *p, u8 r, u8 g, u8 b", "setRGB1(p, r, g, b);", "p->r1 = r; p->g1 = g; p->b1 = b;"),
    ("setRGB2", "void", "POLY_G4 *p, u8 r, u8 g, u8 b", "setRGB2(p, r, g, b);", "p->r2 = r; p->g2 = g; p->b2 = b;"),
    ("setRGB3", "void", "POLY_G4 *p, u8 r, u8 g, u8 b", "setRGB3(p, r, g, b);", "p->r3 = r; p->g3 = g; p->b3 = b;"),
    ("setXY0", "void", "TILE *p, s16 x, s16 y", "setXY0(p, x, y);", "p->x0 = x; p->y0 = y;"),
    ("setXY2", "void", "LINE_F2 *p, s16 a, s16 b, s16 c, s16 d", "setXY2(p, a, b, c, d);",
     "p->x0 = a; p->y0 = b; p->x1 = c; p->y1 = d;"),
    ("setXY3", "void", "POLY_F3 *p, s16 a, s16 b, s16 c, s16 d, s16 e, s16 f", "setXY3(p, a, b, c, d, e, f);",
     "p->x0 = a; p->y0 = b; p->x1 = c; p->y1 = d; p->x2 = e; p->y2 = f;"),
    ("setXY4", "void", "POLY_FT4 *p, s16 a, s16 b, s16 c, s16 d, s16 e, s16 f, s16 g, s16 h",
     "setXY4(p, a, b, c, d, e, f, g, h);",
     "p->x0 = a; p->y0 = b; p->x1 = c; p->y1 = d; p->x2 = e; p->y2 = f; p->x3 = g; p->y3 = h;"),
    ("setUV0", "void", "SPRT *p, u8 u, u8 v", "setUV0(p, u, v);", "p->u0 = u; p->v0 = v;"),
    ("setUV3", "void", "POLY_FT3 *p, u8 a, u8 b, u8 c, u8 d, u8 e, u8 f", "setUV3(p, a, b, c, d, e, f);",
     "p->u0 = a; p->v0 = b; p->u1 = c; p->v1 = d; p->u2 = e; p->v2 = f;"),
    ("setUV4", "void", "POLY_FT4 *p, u8 a, u8 b, u8 c, u8 d, u8 e, u8 f, u8 g, u8 h",
     "setUV4(p, a, b, c, d, e, f, g, h);",
     "p->u0 = a; p->v0 = b; p->u1 = c; p->v1 = d; p->u2 = e; p->v2 = f; p->u3 = g; p->v3 = h;"),
    ("setXYWH", "void", "POLY_F4 *p, s16 x, s16 y, s16 w, s16 h", "setXYWH(p, x, y, w, h);",
     "p->x0 = x; p->y0 = y; p->x1 = x + w; p->y1 = y; p->x2 = x; p->y2 = y + h; p->x3 = x + w; p->y3 = y + h;"),
    ("setUVWH", "void", "POLY_FT4 *p, u8 u, u8 v, u8 w, u8 h", "setUVWH(p, u, v, w, h);",
     "p->u0 = u; p->v0 = v; p->u1 = u + w; p->v1 = v; p->u2 = u; p->v2 = v + h; p->u3 = u + w; p->v3 = v + h;"),
    ("setWH", "void", "TILE *p, s16 w, s16 h", "setWH(p, w, h);", "p->w = w; p->h = h;"),
    ("setRECT", "void", "RECT *r, s16 x, s16 y, s16 w, s16 h", "setRECT(r, x, y, w, h);",
     "r->x = x; r->y = y; r->w = w; r->h = h;"),
    ("getTPage", "u32", "s32 tp, s32 abr, s32 x, s32 y", "return getTPage(tp, abr, x, y);",
     "return ((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6) | ((y & 0x200) << 2);"),
    ("getClut", "u32", "s32 x, s32 y", "return getClut(x, y);", "return (y << 6) | ((x >> 4) & 0x3F);"),
    ("setTPage", "void", "POLY_FT4 *p, s32 tp, s32 abr, s32 x, s32 y", "setTPage(p, tp, abr, x, y);",
     "p->tpage = ((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6) | ((y & 0x200) << 2);"),
    ("setClut", "void", "POLY_FT4 *p, s32 x, s32 y", "setClut(p, x, y);", "p->clut = (y << 6) | ((x >> 4) & 0x3F);"),
    # the whole-word link forms (pattern T, commit 3939ad3): the tag word is the length in the top byte OR'ed with the slot's old
    # word, then the slot becomes the link alone; the hand-written spelling is the word stores the asm has
    ("PSX_LINK", "u32", "void *p", "return PSX_LINK(p);", "return (u32)p & 0xFFFFFF;"),
    ("PSX_TAG_WORD", "u32", "void *p", "return PSX_TAG_WORD(p);", "return *(u32 *)p;"),
    ("PSX_TAG_WORD_store", "void", "void *p, u32 w", "PSX_TAG_WORD(p) = w;", "*(u32 *)p = w;"),
    ("addPrimLen", "void", "void *ot, void *p, u32 n", "addPrimLen(ot, p, n);",
     "*(u32 *)p = (n << 24) | *(u32 *)ot; *(u32 *)ot = (u32)p & 0xFFFFFF;"),
    ("addPrimLen_const", "void", "void *ot, void *p", "addPrimLen(ot, p, 9);",
     "*(u32 *)p = (9 << 24) | *(u32 *)ot; *(u32 *)ot = (u32)p & 0xFFFFFF;"),
    # the FAKEMATCH(ps1-split) form of addPrimLen: the PS1 arm is the same two word stores
    ("PS1_ADD_PRIM_LEN", "void", "u32 *ot, POLY_G4 *p, u32 n", "PS1_ADD_PRIM_LEN(ot, p, n);",
     "*(u32 *)p = (n << 24) | *ot; *ot = (u32)p & 0xFFFFFF;"),
    ("PS1_ADD_PRIM_LEN_const", "void", "u32 *ot, POLY_G4 *p", "PS1_ADD_PRIM_LEN(ot, p, 8);",
     "*(u32 *)p = (8 << 24) | *ot; *ot = (u32)p & 0xFFFFFF;"),
    ("addPrimsLen", "void", "void *ot, void *p0, void *p1, u32 n", "addPrimsLen(ot, p0, p1, n);",
     "*(u32 *)p1 = (n << 24) | *(u32 *)ot; *(u32 *)ot = (u32)p0 & 0xFFFFFF;"),
    ("addPrimsLen_const", "void", "void *ot, void *p0, void *p1", "addPrimsLen(ot, p0, p1, 12);",
     "*(u32 *)p1 = (12 << 24) | *(u32 *)ot; *(u32 *)ot = (u32)p0 & 0xFFFFFF;"),
    # the whole-word setlen + catPrim (commit 3be2426): one store of p1's link with the length in the top byte
    ("catPrimLen", "void", "void *p0, void *p1, u32 n", "catPrimLen(p0, p1, n);",
     "*(u32 *)p0 = ((u32)p1 & 0xFFFFFF) | (n << 24);"),
    ("catPrimLen_const", "void", "void *p0, void *p1", "catPrimLen(p0, p1, 4);",
     "*(u32 *)p0 = ((u32)p1 & 0xFFFFFF) | (4 << 24);"),
    # setTagLen's PS1 arm (decomp 70ddaca26): both tag fields in one word store, a zero link and the length in the top byte
    ("setTagLen", "void", "void *p, u32 n", "setTagLen(p, n);", "*(u32 *)p = n << 24;"),
    ("setTagLen_const", "void", "void *p", "setTagLen(p, 9);", "*(u32 *)p = 9 << 24;"),
    # PS1_SET_TAG_WORD's PS1 arm (5bbca00912, a ps1-split macro): the whole tag word in one store through the tag member
    ("PS1_SET_TAG_WORD", "void", "POLY_G4 *p, u32 w", "PS1_SET_TAG_WORD(p->tag, w);", "*(u32 *)&p->tag = w;"),
    ("PS1_SET_TAG_WORD_const", "void", "POLY_G4 *p", "PS1_SET_TAG_WORD(p->tag, 0x08000000);",
     "*(u32 *)&p->tag = 0x08000000;"),
]

# the m2c mask form of the length store: the tag word read-modified-written, then the command byte
SET_MASK = [
    ("setPolyFT4", "void", "POLY_FT4 *p", "setPolyFT4(p);",
     "*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (9 << 24); p->code = 0x2C;"),
    ("setSprt", "void", "SPRT *p", "setSprt(p);", "*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (4 << 24); p->code = 0x64;"),
    ("setTile", "void", "TILE *p", "setTile(p);", "*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (3 << 24); p->code = 0x60;"),
]
SET_MASK_DIFFERS = {"setPolyFT4", "setSprt", "setTile"}

# setTagLen's two arms (include/psyq/libgpu.h): the PC arm is `setaddr(p, 0), setlen(p, n)`, two bitfield stores that set
# the same tag word (both fields cover all 32 bits). cc1 does not compile that spelling like the PS1 arm's one word store
# (measured 2026-11-20, m7-gatefix155: every setting differs), so the arms are a mask-different pair, pinned here: the PS1
# arm is proved by the SET rows above, and a PS1 function written with the two field stores is not a setTagLen site.
# The B side is the live VERSION_PC expansion, token for token (test_the_settaglen_pc_arm_fixture_is_the_live_pc_expansion).
TAGLEN_PC_ARM = [
    ("setTagLen", "void", "void *p, u32 n", "setTagLen(p, n);",
     "((((P_TAG *)(p))->addr = (u32)(0)), (((P_TAG *)(p))->len = (u32)(n)));"),
    ("setTagLen_const", "void", "void *p", "setTagLen(p, 9);",
     "((((P_TAG *)(p))->addr = (u32)(0)), (((P_TAG *)(p))->len = (u32)(9)));"),
    # PS1_SET_TAG_WORD's PC arm: a call of the VERSION_PC-only inline helper, whose live text the B side takes from the header
    ("PS1_SET_TAG_WORD", "void", "POLY_G4 *p, u32 w", "PS1_SET_TAG_WORD(p->tag, w);",
     "ps1_set_tag_word_(&(p->tag), (u32)(w));"),
    ("PS1_SET_TAG_WORD_const", "void", "POLY_G4 *p", "PS1_SET_TAG_WORD(p->tag, 0x08000000);",
     "ps1_set_tag_word_(&(p->tag), (u32)(0x08000000));"),
]
TAGLEN_PC_ARM_DIFFERS = {"setTagLen", "setTagLen_const", "PS1_SET_TAG_WORD", "PS1_SET_TAG_WORD_const"}
# the macro each PC-arm row proves, and the VERSION_PC-only helper text its B side needs (read from the header, not copied)
TAGLEN_PC_ARM_MACRO = {"setTagLen": "setTagLen", "setTagLen_const": "setTagLen",
                       "PS1_SET_TAG_WORD": "PS1_SET_TAG_WORD", "PS1_SET_TAG_WORD_const": "PS1_SET_TAG_WORD"}


def pc_arm_helper(name):
    """The `static inline` definition of `name` in include/psyq/libgpu.h's VERSION_PC arm, as written there."""
    m = re.search(rf"^static inline void {name}\(.*?^}}\n", (ROOT / "include" / "psyq" / "libgpu.h").read_text(), re.M | re.S)
    assert m, name
    return m.group(0)


def set_pairs(rows, prefix):
    return [Pair(f"{prefix}_{r[0]}", fn(r[1], f"{prefix}_{r[0]}", r[2], r[3]), fn(r[1], f"{prefix}_{r[0]}", r[2], r[4]))
            for r in rows]


SET_PAIRS = set_pairs(SET, "set")
SET_MASK_PAIRS = set_pairs(SET_MASK, "setmask")
TAGLEN_PC_ARM_PAIRS = set_pairs(TAGLEN_PC_ARM, "pcarm")
# the first PS1_SET_TAG_WORD row's B side carries the helper's live definition (one copy per B file; A never calls it)
TAGLEN_PC_ARM_PAIRS = [p._replace(b=pc_arm_helper("ps1_set_tag_word_") + p.b) if p.name == "pcarm_PS1_SET_TAG_WORD" else p
                       for p in TAGLEN_PC_ARM_PAIRS]

PAIRS = P_PAIRS + CLASSIC + MASK_SAME + SET_PAIRS
LOADER = "src/main/cd_loader.c"


def settings():
    """[(label, comp, g)] of the distinct compiler settings the main game, the overlays, LOGO and the loader file build
    with (`configure.unit_compiler`: a file's own -G is resolved there, never read off the unit). Settings whose
    pipeline is the same are one entry with the labels joined: compiling them twice would prove nothing."""
    compilers = configure.load_yaml("config/compilers.yaml")
    found = [("main -G32", configure.unit_compiler(compilers, "main")),
             ("overlays -G0", configure.unit_compiler(compilers, "overlays")),
             ("LOGO -G0", configure.unit_compiler(compilers, "logo")),
             ("loader file -G0", configure.unit_compiler(compilers, "main", LOADER))]
    out = {}
    for label, comp in found:
        g = comp["g"]
        key = repr(configure.cc_stages(comp, g))
        out.setdefault(key, ([], comp, g))[0].append(label)
    return [(" = ".join(labels), comp, g) for labels, comp, g in out.values()]


SETTINGS = settings()


def side(pairs, which):
    return PRELUDE + "".join(getattr(p, which) for p in pairs)


def compile_side(tmp_path, label, comp, g, pairs, which):
    src = tmp_path / f"{which}.c"
    src.write_text(side(pairs, which))
    obj = tmp_path / f"{which}.o"
    gprobe.compile_c(ROOT, src, comp, g, obj)
    return obj


class Elf:
    """The little the comparison needs of a MIPS ELF32 relocatable object (little endian, REL relocations), read directly
    from the file: section bytes, the symbol table (name, value, size, section) and the relocations per section. No
    disassembler is in the way: `objdump -d` hides zero runs as `...` and has no symbol sizes, so the identity check is
    made on the bytes, the sizes and the relocation records themselves."""

    def __init__(self, path):
        d = Path(path).read_bytes()
        assert d[:4] == b"\x7fELF" and d[4] == 1 and d[5] == 1, "not a little-endian ELF32 object"
        shoff, shentsize, shnum, shstrndx = struct.unpack_from("<I", d, 0x20)[0], *struct.unpack_from("<HHH", d, 0x2E)
        raw = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]

        def cstr(off):
            return d[off:d.index(b"\0", off)].decode()

        stroff = raw[shstrndx][4]
        self.sections = []  # (name, type, flags, bytes or None for NOBITS, size, link, info)
        for name, typ, flags, _addr, off, size, link, info, _align, _entsize in raw:
            body = None if typ == 8 else d[off:off + size]
            self.sections.append((cstr(stroff + name), typ, flags, body, size, link, info))
        self.symbols = []  # (name, value, size, type, section index)
        for _name, typ, _f, body, _size, link, _info in self.sections:
            if typ != 2:
                continue
            strtab = self.sections[link][3]
            for i in range(0, len(body), 16):
                n, value, size, info, _other, shndx = struct.unpack_from("<IIIBBH", body, i)
                nm = strtab[n:strtab.index(b"\0", n)].decode()
                self.symbols.append((nm, value, size, info & 0xF, shndx))
        self.relocs = {}  # target section name -> [(offset, type, symbol name)] in file order
        for name, typ, _f, body, _size, link, info in self.sections:
            assert typ != 4, "RELA relocations: the comparison reads REL only"
            if typ != 9:
                continue
            out = []
            for i in range(0, len(body), 8):
                off, rinfo = struct.unpack_from("<II", body, i)
                sym = self.symbols[rinfo >> 8]
                out.append((off, rinfo & 0xFF, self.sections[sym[4]][0] if sym[3] == 3 else sym[0]))
            self.relocs[self.sections[info][0]] = out

    def section(self, name):
        for i, sec in enumerate(self.sections):
            if sec[0] == name:
                return i, sec
        return None, None


def functions(obj):
    """{unit: (bytes, size, relocations)} for each function of the object's .text (an `f_*` symbol, or any symbol of type
    FUNC with a size), compared whole: the bytes the symbol covers (value + size within the section), the size the symbol
    states, and the relocations that fall in it (offset relative to the unit, type, symbol). Bytes of .text that no
    function symbol covers are a unit of their own ("<gap after f>") and keep their relocations the same way (offset
    relative to the gap), so a helper under another name is still compared; overlapping symbols are an error. Each
    allocated data section follows as ("<section> ...": bytes or size if NOBITS, relocations). Every relocation of
    .text and of the allocated sections lands in exactly one unit, asserted; the relocations of a non-allocated section
    (.pdr and the like: debug and procedure tables the PS1 link scripts discard) are not part of the code or data
    and are the only ones left out. Nothing is normalised: the assembler resolves branches inside a section, so no label
    name reaches the bytes, and a relocation's symbol is compared by name."""
    elf = Elf(obj)
    ti, text = elf.section(".text")
    out = {}
    if text is not None:
        body, relocs = text[3], elf.relocs.get(".text", [])
        funcs = sorted((v, sz, n) for n, v, sz, t, sh in elf.symbols if sh == ti and (n.startswith("f_") or (t == 2 and sz)))
        spans, pos, prev = [], 0, "<start>"  # (name, start, end): contiguous, covering the whole section
        for value, size, name in funcs:
            assert value >= pos, f"{name} overlaps the function before it"
            if value > pos:
                spans.append((f"<gap after {prev}>", pos, value))
            spans.append((name, value, value + size))
            pos, prev = value + size, name
        if pos < len(body):
            spans.append((f"<gap after {prev}>", pos, len(body)))
        assert len({n for n, _, _ in spans}) == len(spans), "two units with one name"
        assigned = 0
        for name, start, end in spans:
            rel = tuple((o - start, t, s) for o, t, s in relocs if start <= o < end)
            assert all(o - start + 4 <= end - start for o, _t, _s in relocs if start <= o < end), f"{name}: a relocation crosses its end"
            assigned += len(rel)
            out[name] = (body[start:end], end - start, rel)
        assert assigned == len(relocs), f"{len(relocs) - assigned} .text relocations in no unit"
        assert sum(len(v[0]) for v in out.values()) == len(body)
    for name, typ, flags, body, size, _link, _info in elf.sections:
        if name != ".text" and flags & 2:  # SHF_ALLOC: the data, pools and bss of the snippets
            rel = tuple(elf.relocs.get(name, []))
            assert all(0 <= o and o + 4 <= size for o, _t, _s in rel), f"{name}: a relocation outside the section"
            out[f"<section {name}>"] = (body if body is not None else b"", size, rel)
    allocated = {sec[0] for sec in elf.sections if sec[2] & 2}
    assert ".text" in allocated or text is None
    for target, rel in elf.relocs.items():
        assert target in allocated or not (elf.section(target)[1][2] & 2), f"{target}: relocations of an allocated section left out"
    return out


def listing(obj, name):
    """The readable form for a failure message only (never compared): `objdump -d -r -z` of one function, or of the whole
    object for a section or gap unit."""
    if name.startswith("<"):
        return f"({name}: see the bytes)"
    r = subprocess.run([OBJDUMP, "-d", "-r", "-z", f"--disassemble={name}", "-j", ".text", str(obj)],
                       capture_output=True, text=True, check=True)
    return "\n".join(l for l in r.stdout.splitlines() if l.strip())[:3000]


def describe(unit):
    code, size, relocs = unit
    return f"size {size}, bytes {code.hex(' ', 4)}, relocations {list(relocs)}"


def diff_objects(a, b):
    """[(unit, a, b)] of the units (functions, gaps, data sections) whose bytes, size or relocations differ, or that
    only one object has."""
    fa, fb = functions(a), functions(b)
    bad = []
    for n in sorted(set(fa) | set(fb)):
        if fa.get(n) != fb.get(n):
            bad.append((n, listing(a, n) + "\n  " + (describe(fa[n]) if n in fa else "missing"),
                        listing(b, n) + "\n  " + (describe(fb[n]) if n in fb else "missing")))
    return bad


def compare(tmp_path, label, comp, g, pairs):
    """[(unit, a, b)] of the pairs whose A and B objects differ in the bytes, size or relocations of a function (or in
    a data section)."""
    a = compile_side(tmp_path, label, comp, g, pairs, "a")
    b = compile_side(tmp_path, label, comp, g, pairs, "b")
    fa, fb = functions(a), functions(b)
    wanted = {f"f_{p.name}" for p in pairs}
    assert {n for n in fa if n.startswith("f_")} == {n for n in fb if n.startswith("f_")} == wanted, \
        "a pair lost or renamed its function"
    return diff_objects(a, b)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_portable_forms_compile_like_the_hand_written_ones(tmp_path, label, comp, g):
    """PS1_P/PS1_A against the cast and pointer-field forms, the libgpu macros against the classic expansions and (the
    ones cc1 compiles alike) the m2c mask forms: byte-identical code and relocations, per function."""
    bad = compare(tmp_path, label, comp, g, PAIRS)
    assert not bad, f"at {label}, these compile differently with the header macros:\n" + "\n".join(
        f"--- {n}\n[A, with the macros]\n{a}\n[B, hand-written]\n{b}" for n, a, b in bad)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_mask_forms_that_differ_still_differ(tmp_path, label, comp, g):
    """The finding the docs state (docs/pc-port/matching-safety.md, "Matching safety"): these m2c-shaped mask forms are not what cc1
    makes of the macro. If one becomes identical (a header or a compiler change), this fails: update the docs and move
    the pair to MASK_SAME."""
    bad = compare(tmp_path, label, comp, g, MASK_DIFFERENT)
    assert sorted(n for n, _, _ in bad if n.startswith("f_")) == sorted(f"f_mask_{n}" for n in MASK_DIFFERS)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_initialiser_mask_forms_that_differ_still_differ(tmp_path, label, comp, g):
    """The initialisers set the tag's length with the same bitfield store as `setlen`; the m2c mask form of that store is
    not what cc1 makes of it (a read-modify-write of the tag word). Pinned like MASK_DIFFERS: a change here means the
    docs (docs/pc-port/matching-safety.md, "Matching safety") are out of date."""
    bad = compare(tmp_path, label, comp, g, SET_MASK_PAIRS)
    assert sorted(n for n, _, _ in bad if n.startswith("f_")) == sorted(f"f_setmask_{n}" for n in SET_MASK_DIFFERS)


def expanded_tokens(tmp_path, body, pc):
    """The C tokens `body` becomes after the real preprocessor (configure.CPP's flags, PRELUDE first), with `-DVERSION_PC` when `pc`:
    the text between two markers, so only the body's own expansion is compared."""
    comp = configure.unit_compiler(configure.load_yaml("config/compilers.yaml"), "main")
    cpp = configure.cc_stages(comp, comp["g"])[0]
    if pc:                                                    # the PC build's version macro instead of the PS1 one (include/version.h)
        assert "-DVERSION_US" in cpp
        cpp = [f for f in cpp if f != "-DVERSION_US"] + ["-DVERSION_PC"]
    src = tmp_path / ("pc.c" if pc else "ps1.c")
    src.write_text(PRELUDE + "\nTAGLEN_MARK_A\n" + body + "\nTAGLEN_MARK_B\n")
    r = subprocess.run([*cpp, str(src)], cwd=ROOT, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    text = r.stdout.split("TAGLEN_MARK_A", 1)[1].split("TAGLEN_MARK_B", 1)[0]
    return re.findall(r"\w+|[^\w\s]", "\n".join(ln for ln in text.splitlines() if not ln.startswith("#")))


def test_the_settaglen_pc_arm_fixture_is_the_live_pc_expansion(tmp_path):
    """m7-orchharden1 (gatefix155 review #1): TAGLEN_PC_ARM's B side is spelled by hand; it must be what `setTagLen` really
    expands to under VERSION_PC (include/psyq/libgpu.h), else a changed PC arm would pass the pinned comparison unseen."""
    for row in TAGLEN_PC_ARM:
        live = expanded_tokens(tmp_path, row[3], pc=True)
        assert live == expanded_tokens(tmp_path, row[4], pc=False), (row[0], " ".join(live))
        assert live != expanded_tokens(tmp_path, row[3], pc=False), row[0]     # and the PS1 arm is another spelling


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_settaglen_pc_arm_still_differs(tmp_path, label, comp, g):
    """setTagLen's PC arm (two field stores) compiled by cc1 is not its PS1 arm (one word store): pinned like MASK_DIFFERS.
    If it becomes identical, the arms could be one definition: update the header comment and move the rows to SET. The B side
    is checked against the live PC expansion first (m7-orchharden1)."""
    test_the_settaglen_pc_arm_fixture_is_the_live_pc_expansion(tmp_path)
    bad = compare(tmp_path, label, comp, g, TAGLEN_PC_ARM_PAIRS)
    assert sorted(n for n, _, _ in bad if n.startswith("f_")) == sorted(f"f_pcarm_{n}" for n in TAGLEN_PC_ARM_DIFFERS)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_control_pair_is_reported_different(tmp_path, label, comp, g):
    """A comparator that says "same" for everything would pass the first test: this pair differs on purpose (the two
    steps of addPrim in the other order), so it must be the one and only difference found."""
    bad = compare(tmp_path, label, comp, g, [next(p for p in CLASSIC if p.name == "classic_getaddr"), CONTROL])
    assert [n for n, _, _ in bad if n.startswith("f_")] == ["f_control"], bad


# The comparator's own controls, on small hand-assembled objects (no cc1): each pair differs in exactly one way that the
# old `objdump -d` text comparison could not see or normalised away, and must be reported.

ASM_HEAD = "\t.set noreorder\n\t.text\n"


def asm_func(name, body, size=None):
    n = len([l for l in body.splitlines() if l.strip()]) * 4 if size is None else size
    return f"\t.globl {name}\n\t.type {name},@function\n{name}:\n{body}\t.size {name}, {n}\n"


def assemble(tmp_path, tag, text):
    src, obj = tmp_path / f"{tag}.s", tmp_path / f"{tag}.o"
    src.write_text(ASM_HEAD + text)
    subprocess.run(["mipsel-linux-gnu-as", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-G0", "-o", str(obj),
                    str(src)], check=True, capture_output=True)
    return obj


RET = "\tjr $ra\n\tnop\n"
ZERO = "\t.word 0\n"


def test_the_comparator_reports_zero_padding_moved_between_functions(tmp_path):
    """The case that `objdump -d` text hid: trailing zero words move from one function to the next, so the total size and
    both instruction listings (zero runs shown as `...`, offsets made relative) look alike. Per function bytes and sizes
    differ, and both functions are reported."""
    a = assemble(tmp_path, "pad_a", asm_func("f_one", RET + ZERO + ZERO) + asm_func("f_two", RET))
    b = assemble(tmp_path, "pad_b", asm_func("f_one", RET) + asm_func("f_two", ZERO + ZERO + RET))
    assert [n for n, _, _ in diff_objects(a, b)] == ["f_one", "f_two"]
    assert diff_objects(a, a) == []


def test_the_comparator_reports_a_size_change_alone(tmp_path):
    """The same bytes with a different symbol size (a `.size` that moved) are a difference."""
    a = assemble(tmp_path, "size_a", asm_func("f_one", RET + ZERO) + asm_func("f_two", RET))
    b = assemble(tmp_path, "size_b", asm_func("f_one", RET + ZERO, size=8) + asm_func("f_two", RET))
    assert [n for n, _, _ in diff_objects(a, b)] != []


def test_the_comparator_reports_a_different_relocation_symbol(tmp_path):
    """Identical code bytes (a `jal` with a zero target field) calling different symbols: only the relocation tells."""
    a = assemble(tmp_path, "rel_a", asm_func("f_one", "\tjal other_a\n\tnop\n"))
    b = assemble(tmp_path, "rel_b", asm_func("f_one", "\tjal other_b\n\tnop\n"))
    fa, fb = functions(a)["f_one"], functions(b)["f_one"]
    assert fa[0] == fb[0] and fa[1] == fb[1], "the control needs identical bytes"
    assert [n for n, _, _ in diff_objects(a, b)] == ["f_one"]


def test_the_comparator_reports_a_relocation_only_difference_in_a_helper_and_a_gap(tmp_path):
    """A relocation inside bytes no `f_*` symbol covers must not be dropped: the same bytes (`jal` with a zero target
    field) calling `other_a` against `other_b`, in a function under another name, in an untyped (gap) stretch, and in a
    trailing gap. Each is reported, and each pair is identical in bytes and sizes."""
    jal = lambda t: f"\tjal {t}\n\tnop\n"
    gap = lambda t: f"\t.globl h_gap\nh_gap:\n{jal(t)}"  # a label with no type and no size: only a gap covers it
    cases = {
        "helper": lambda t: asm_func("f_one", RET) + asm_func("h_one", jal(t)),
        "gap": lambda t: asm_func("f_one", RET) + gap(t) + asm_func("f_two", RET),
        "tail": lambda t: asm_func("f_one", RET) + gap(t),
    }
    for tag, make in cases.items():
        a, b = assemble(tmp_path, f"{tag}_a", make("other_a")), assemble(tmp_path, f"{tag}_b", make("other_b"))
        ua, ub = functions(a), functions(b)
        assert {n: u[:2] for n, u in ua.items()} == {n: u[:2] for n, u in ub.items()}, f"{tag}: the control needs identical bytes"
        bad = [n for n, _, _ in diff_objects(a, b)]
        assert len(bad) == 1, f"{tag}: {bad}"
        assert diff_objects(a, a) == []
    assert "h_one" in functions(assemble(tmp_path, "unit", cases["helper"]("other_a"))), "a named helper is a unit of its own"


def test_the_pairs_are_unique_and_cover_every_link_macro():
    for group in (P_PAIRS, CLASSIC, MASK_SAME + MASK_DIFFERENT, SET_PAIRS, SET_MASK_PAIRS, TAGLEN_PC_ARM_PAIRS):
        names = [p.name for p in group]
        assert len(names) == len(set(names))
    assert sorted(p.name.split("_", 1)[1] for p in MASK_SAME + MASK_DIFFERENT) == sorted(
        p.name.split("_", 1)[1] for p in CLASSIC)
    header = (ROOT / "include" / "psyq" / "libgpu.h").read_text()
    macros = set(re.findall(r"^#define (\w+)\(", header, re.M))
    covered = {m for m in macros if any(re.search(rf"\b{m}\(", p.a) for p in CLASSIC + SET_PAIRS)}
    assert macros - covered == set(), f"libgpu.h macros without a pair: {sorted(macros - covered)}"
    # a macro with a PS1 and a PC arm has both proved: the PS1 arm identical (SET), the PC arm pinned (TAGLEN_PC_ARM)
    assert {r[0] for r in TAGLEN_PC_ARM} <= {r[0] for r in SET}
    assert set(TAGLEN_PC_ARM_MACRO) == {r[0] for r in TAGLEN_PC_ARM}
    assert all(re.search(rf"\b{TAGLEN_PC_ARM_MACRO[p.name.split('_', 1)[1]]}\(", p.a) for p in TAGLEN_PC_ARM_PAIRS)
    p_text = " ".join(p.a for p in P_PAIRS)
    assert re.search(r"\bPS1_P\(", p_text) and re.search(r"\bPS1_A\(", p_text) and re.search(r"\bPS1_FN\(", p_text)
    assert re.search(r"\bPS1_SLLV\(", p_text) and re.search(r"\bPS1_SRAV\(", p_text)
    assert re.search(r"\bPS1_SP_BELOW\(", p_text) and re.search(r"\bPS1_BREAK\(", p_text)
    assert re.search(r"\bSTG_SET_SCALEZ_COLOUR\(", p_text)
    for m in ("BYTE_QUAD", "HALF_BYTE_BYTE", "BYTE_BYTE_HALF", "HALF_PAIR_WORD", "BYTE_PAIR_HALF", "HALF_BYTE_BYTE_WORD"):
        assert re.search(rf"\bPS1_SET_{m}\(", p_text), m
    assert re.search(r"\bPS1_GET_BYTE_PAIR_HALF\(", p_text)
