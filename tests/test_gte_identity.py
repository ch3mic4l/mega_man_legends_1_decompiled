"""The PS1 forms of include/gte.h (docs/pc-port/gte.md, "GTE"; docs/PLAN.md section 2.6): every macro, compiled through the
project's real PS1 pipeline (`configure.cc_stages`: cpp, cc1 2.7.2, maspsx, as) at each distinct compiler setting
(main -G32, overlays and LOGO -G0), must produce exactly the instruction word(s) it names and nothing else; the
`M2CTX` / `PERMUTER` forms must contain no asm and parse in m2c's pycparser; the PC form must compile under host gcc.

Each macro goes in its own function `f_<name>` (a `void f(u32 x)` or `u32 f(void)`), so a function is `[the macro's
words] + jr $31 + nop`; the words are compared as 32-bit numbers read from `objdump -d`. Expected words:
  * the 22 commands and their MVMVA / SQR / OP / GPF / GPL variants: the 25-bit immediates psx-spx lists
    ("GTE Opcode Summary", "GTE ... Calculation Commands", `COP2 0180001h` ...) or, for the shorthands, the words
    include/gte_macros.inc's comments give (`0x4A486012` ...), all with the COP2 prefix 0x4A000000;
  * MTC2 / MFC2 / CTC2 / CFC2 / LWC2 (both forms) / SWC2: the MIPS coprocessor-move and load/store encodings with the operand
    registers cc1 chose for a one-parameter function ($4 in, $2 out), decoded field by field.
gte_mfc2 / gte_cfc2 carry a nop; the `_nd` forms do not.

The snippets are synthetic C written for this test; no game code, assembly or bytes. Nothing is written outside the
pytest tmp_path."""
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import gprobe  # noqa: E402

OBJDUMP = "mipsel-linux-gnu-objdump"
NEED_TOOLCHAIN = pytest.mark.skipif(
    not all((ROOT / p).exists() for p in ("bin/gcc-2.7.2-psx/cc1", "tools/maspsx/maspsx.py", ".venv/bin/python"))
    or any(shutil.which(f"mipsel-linux-gnu-{t}") is None for t in ("cpp", "as", "objdump")),
    reason="needs cc1 (make tools), the maspsx submodule, the venv and the mipsel binutils")

NEED_CPP = pytest.mark.skipif(shutil.which(configure.CPP) is None, reason="needs the build cpp (configure.CPP)")

COP2_PREFIX = 0x4A000000
JR_RA, NOP = 0x03E00008, 0x00000000

# psx-spx "GTE Opcode Summary" and the command chapters: the 25-bit immediate of each command (sf = 1 where the
# chapter's example has it; SQR / OP / GPF / GPL: base + sf * 80000h)
PSX_SPX = {
    "rtps": 0x0180001, "rtpt": 0x0280030, "dpcl": 0x0680029, "dcpl": 0x0680029, "dpcs": 0x0780010, "dpct": 0x0F8002A,
    "intpl": 0x0980011, "ncs": 0x0C8041E, "nct": 0x0D80420, "ncds": 0x0E80413, "ncdt": 0x0F80416, "nccs": 0x108041B,
    "ncct": 0x118043F, "cdp": 0x1280414, "cc": 0x138041C, "nclip": 0x1400006, "avsz3": 0x158002D, "avsz4": 0x168002E,
}
PSX_SPX_SF = {"sqr": 0x0A00428, "op": 0x170000C, "gpf": 0x190003D, "gpl": 0x1A0003E}      # + sf * 0x80000
MVMVA_BASE = 0x0400012


def inc_words():
    """{name: full word} from include/gte_macros.inc's comments: `/*  NAME  clk|-  0x4A...  text */`."""
    out = {}
    for m in re.finditer(r"/\*\s+(\w+)\s+(?:-|\d+)\s+0x([0-9A-Fa-f]{8})\b", (ROOT / "include/gte_macros.inc").read_text()):
        out[m[1].lower()] = int(m[2], 16)       # the parametric ones (0x4A4nnn12) have no 8 hex digits: not matched
    return out


def expected_commands():
    """[(macro call, word)]: every command macro of include/gte.h with the word it must produce."""
    rows = []
    for name, imm in PSX_SPX.items():
        rows.append((f"gte_{name}()", COP2_PREFIX | imm))
    for name, base in PSX_SPX_SF.items():
        for sf in (0, 1):
            rows.append((f"gte_{name}({sf})", COP2_PREFIX | base | (sf << 19)))
    for sf in (0, 1):
        for mx in range(4):
            for v in range(4):
                for cv in range(4):
                    for lm in (0, 1):
                        imm = MVMVA_BASE | (sf << 19) | (mx << 17) | (v << 15) | (cv << 13) | (lm << 10)
                        rows.append((f"gte_mvmva({sf}, {mx}, {v}, {cv}, {lm})", COP2_PREFIX | imm))
    # the shorthands and the 12/0 forms, from include/gte_macros.inc's own comments
    for name, word in inc_words().items():
        if name in ("mvmva", "sqr", "op", "gpf", "gpl") or name in PSX_SPX:
            continue
        rows.append((f"gte_{name}()", word))
    rows.append(("gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0))", COP2_PREFIX | 0x0180001))
    rows.append(("gte_cmd(0x1FFFFFF)", COP2_PREFIX | 0x1FFFFFF))
    return rows


def c_source(commands):
    lines = ['#include "common.h"', '#include "gte.h"']
    for i, (call, _) in enumerate(commands):
        lines.append(f"void f_c{i}(void) {{ {call}; }}")
    lines += [
        "void f_mtc2(u32 x) { gte_mtc2(12, x); }",
        "void f_mtc2_31(u32 x) { gte_mtc2(31, x); }",
        "void f_ctc2(u32 x) { gte_ctc2(5, x); }",
        "void f_ctc2_31(u32 x) { gte_ctc2(31, x); }",
        "u32 f_mfc2(void) { return gte_mfc2(25); }",
        "u32 f_cfc2(void) { return gte_cfc2(31); }",
        "u32 f_mfc2_nd(void) { return gte_mfc2_nd(14); }",
        "u32 f_cfc2_nd(void) { return gte_cfc2_nd(0); }",
        "void f_lwc2(u32 *p) { gte_lwc2(0, p, 4); }",
        "void f_lwc2_neg(u32 *p) { gte_lwc2(23, p, -8); }",
        "void f_lwc2_m(u32 *p) { gte_lwc2_m(0, p, 4); }",
        "void f_lwc2_m_neg(u32 *p) { gte_lwc2_m(23, p, -8); }",
        # gte_lwc2_m: a store to the loaded word stays before it ("m" input), and a value read before it is kept in a register
        # (no memory clobber); gte_lwc2 reads it again
        "void f_lwc2_m_store(u32 *p, u32 x) { p[1] = x; gte_lwc2_m(0, p, 4); }",
        "u32 f_lwc2_m_keep(u32 *p, u32 *q) { u32 a = *q; gte_lwc2_m(0, p, 4); return a + *q; }",
        "u32 f_lwc2_keep(u32 *p, u32 *q) { u32 a = *q; gte_lwc2(0, p, 4); return a + *q; }",
        "void f_swc2(u32 *p) { gte_swc2(14, p, 8); }",
        "void f_swc2_0(u32 *p) { gte_swc2(31, p, 0); }",
        # a use of the result in the very next instruction must not be able to read the stale register
        "void f_use(u32 *p) { u32 a = gte_cfc2(31); p[0] = a + 3; p[1] = a; }",
        # nothing but the instructions around a sequence changes (the compiler does not reorder or drop asm volatile)
        "void f_wait(u32 *p) { gte_lwc2(1, p, 4); gte_ld_wait(); gte_rtps(); }",
        "void f_seq(u32 *p) { gte_lwc2(0, p, 0); gte_lwc2(1, p, 4); gte_rtps(); gte_swc2(14, p, 8); }",
        # the matrix loads: a fixed sequence through $12..$14 off one base register
        "void f_ctc2_rt(u32 *p) { gte_ctc2_rt(p); }",
        "void f_ctc2_tr(u32 *p) { gte_ctc2_tr(p); }",
        "void f_ctc2_rt_tr(u32 *p) { gte_ctc2_rt(p); gte_ctc2_tr(p); }",
        "void f_ctc2_tv(u32 *p) { gte_ctc2_tv(p); }",
        # the matrix column moves and the depth store: fixed sequences through $12..$14 off one base register
        "void f_mtc2_ircol(u16 *p) { gte_mtc2_ircol(p); }",
        "void f_mfc2_ircol(u16 *p) { gte_mfc2_ircol(p); }",
        "void f_mfc2_sz3q(s32 *p) { gte_mfc2_sz3q(p); }",
        "void f_swc2_mac(s32 *p) { gte_swc2_mac(p); }",
        "void f_ldv0(s32 *p) { gte_ldv0(p); }",
        "void f_swc2_sxy3(s32 *a, s32 *b, s32 *c) { gte_swc2_sxy3(a, b, c); }",
        # the multi-register moves: the values in the argument registers $4..$7, the moves in the macro's order
        "void f_mtc2_sxy3(u32 a, u32 b, u32 c) { gte_mtc2_sxy3(a, b, c); }",
        "void f_mtc2_sz3(u32 a, u32 b, u32 c) { gte_mtc2_sz3(a, b, c); }",
        "void f_mtc2_sz4(u32 a, u32 b, u32 c, u32 d) { gte_mtc2_sz4(a, b, c, d); }",
        # the one-statement vector load, point and depth stores, and the commands with their load delay
        "void f_ldv3p(s32 *a, s32 *b, s32 *c) { gte_ldv3p(a, b, c); }",
        "void f_swc2_sxy3_at(u32 *p) { gte_swc2_sxy3_at(p, 8, 20, 32); }",
        "void f_swc2_sz3(s32 *a, s32 *b, s32 *c) { gte_swc2_sz3(a, b, c); }",
        "void f_rtpt_wait(void) { gte_rtpt_wait(); }",
        "void f_nclip_wait(void) { gte_nclip_wait(); }",
        "void f_avsz3_wait(void) { gte_avsz3_wait(); }",
    ]
    return "\n".join(lines) + "\n"


def settings():
    """[(label, comp, g)] of the distinct compiler settings (the same rule as tests/test_ps1_macro_identity.py)."""
    compilers = configure.load_yaml("config/compilers.yaml")
    found = [("main -G32", configure.unit_compiler(compilers, "main")),
             ("overlays -G0", configure.unit_compiler(compilers, "overlays")),
             ("LOGO -G0", configure.unit_compiler(compilers, "logo"))]
    out = {}
    for label, comp in found:
        out.setdefault(repr(configure.cc_stages(comp, comp["g"])), ([], comp, comp["g"]))[0].append(label)
    return [(" = ".join(labels), comp, g) for labels, comp, g in out.values()]


def disassemble(obj):
    """{function: [word, ...]} from objdump -d."""
    text = subprocess.run([OBJDUMP, "-d", "-z", "-M", "no-aliases,reg-names=numeric", str(obj)], capture_output=True,
                          text=True, check=True).stdout
    funcs, cur = {}, None
    for line in text.splitlines():
        m = re.match(r"^[0-9a-f]{8} <(\w+)>:", line)
        if m:
            cur = funcs.setdefault(m[1], [])
            continue
        m = re.match(r"^\s+[0-9a-f]+:\s+([0-9a-f]{8})\s", line)
        if m and cur is not None:
            cur.append(int(m[1], 16))
    return funcs


def cop_move(rs, rt, rd):
    return 0x48000000 | (rs << 21) | (rt << 16) | (rd << 11)


def mem(op, base, rt, imm):
    return (op << 26) | (base << 21) | (rt << 16) | (imm & 0xFFFF)


MFC2, CFC2, MTC2, CTC2 = 0, 2, 4, 6
LWC2, SWC2 = 0x32, 0x3A
LW, SW = 0x23, 0x2B
LHU, SH = 0x25, 0x29


# gte_ctc2_rt / gte_ctc2_tr: the base register is cc1's choice for the one parameter ($4); the temporaries are $12..$14
RT_WORDS = [mem(LW, 4, 12, 0), mem(LW, 4, 13, 4), cop_move(CTC2, 12, 0), cop_move(CTC2, 13, 1), mem(LW, 4, 12, 8),
            mem(LW, 4, 13, 12), mem(LW, 4, 14, 16), cop_move(CTC2, 12, 2), cop_move(CTC2, 13, 3), cop_move(CTC2, 14, 4)]
TR_WORDS = [mem(LW, 4, 12, 20), mem(LW, 4, 13, 24), cop_move(CTC2, 12, 5), mem(LW, 4, 14, 28), cop_move(CTC2, 13, 6),
            cop_move(CTC2, 14, 7)]
# gte_ctc2_tv: the translation from a vector of its own (offsets 0, 4, 8), three loads then the three moves
TV_WORDS = [mem(LW, 4, 12, 0), mem(LW, 4, 13, 4), mem(LW, 4, 14, 8), cop_move(CTC2, 12, 5), cop_move(CTC2, 13, 6),
            cop_move(CTC2, 14, 7)]

# gte_mtc2_ircol / gte_mfc2_ircol: a column of halfwords (offsets 0, 6, 12) to and from IR1..IR3; gte_mfc2_sz3q: SZ3 >> 2 to a word
IRCOL_LD_WORDS = [mem(LHU, 4, 12, 0), mem(LHU, 4, 13, 6), mem(LHU, 4, 14, 12), cop_move(MTC2, 12, 9), cop_move(MTC2, 13, 10),
                  cop_move(MTC2, 14, 11)]
IRCOL_ST_WORDS = [cop_move(MFC2, 12, 9), cop_move(MFC2, 13, 10), cop_move(MFC2, 14, 11), mem(SH, 4, 12, 0), mem(SH, 4, 13, 6),
                  mem(SH, 4, 14, 12)]
SZ3Q_WORDS = [cop_move(MFC2, 12, 19), NOP, (12 << 16) | (12 << 11) | (2 << 6) | 3, mem(SW, 4, 12, 0)]  # sra $12, $12, 2


def expected_functions(commands):
    exp = {f"f_c{i}": [word, JR_RA, NOP] for i, (_, word) in enumerate(commands)}
    exp.update({
        "f_mtc2": [cop_move(MTC2, 4, 12), JR_RA, NOP],
        "f_mtc2_31": [cop_move(MTC2, 4, 31), JR_RA, NOP],
        "f_ctc2": [cop_move(CTC2, 4, 5), JR_RA, NOP],
        "f_ctc2_31": [cop_move(CTC2, 4, 31), JR_RA, NOP],
        "f_mfc2": [cop_move(MFC2, 2, 25), NOP, JR_RA, NOP],
        "f_cfc2": [cop_move(CFC2, 2, 31), NOP, JR_RA, NOP],
        "f_mfc2_nd": [cop_move(MFC2, 2, 14), JR_RA, NOP],
        "f_cfc2_nd": [cop_move(CFC2, 2, 0), JR_RA, NOP],
        "f_lwc2": [mem(LWC2, 4, 0, 4), JR_RA, NOP],
        "f_lwc2_neg": [mem(LWC2, 4, 23, -8), JR_RA, NOP],
        "f_lwc2_m": [mem(LWC2, 4, 0, 4), JR_RA, NOP],
        "f_lwc2_m_neg": [mem(LWC2, 4, 23, -8), JR_RA, NOP],
        "f_lwc2_m_store": [mem(SW, 4, 5, 4), mem(LWC2, 4, 0, 4), JR_RA, NOP],
        "f_lwc2_m_keep": [mem(LW, 5, 2, 0), mem(LWC2, 4, 0, 4), JR_RA, 0x00021040],              # sll $2, $2, 1: a + a
        "f_lwc2_keep": [mem(LW, 5, 3, 0), mem(LWC2, 4, 0, 4), mem(LW, 5, 2, 0), JR_RA, 0x00621021],  # addu $2, $3, $2
        "f_swc2": [mem(SWC2, 4, 14, 8), JR_RA, NOP],
        "f_swc2_0": [mem(SWC2, 4, 31, 0), JR_RA, NOP],
        "f_wait": [mem(LWC2, 4, 1, 4), NOP, NOP, COP2_PREFIX | 0x0180001, JR_RA, NOP],
        "f_seq": [mem(LWC2, 4, 0, 0), mem(LWC2, 4, 1, 4), COP2_PREFIX | 0x0180001, mem(SWC2, 4, 14, 8), JR_RA, NOP],
        "f_ctc2_rt": RT_WORDS + [JR_RA, NOP],
        "f_ctc2_tr": TR_WORDS + [JR_RA, NOP],
        "f_ctc2_rt_tr": RT_WORDS + TR_WORDS + [JR_RA, NOP],
        "f_ctc2_tv": TV_WORDS + [JR_RA, NOP],
        "f_mtc2_ircol": IRCOL_LD_WORDS + [JR_RA, NOP],
        "f_mfc2_ircol": IRCOL_ST_WORDS + [JR_RA, NOP],
        "f_mfc2_sz3q": SZ3Q_WORDS + [JR_RA, NOP],
        "f_swc2_mac": [mem(SWC2, 4, 25, 0), mem(SWC2, 4, 26, 4), mem(SWC2, 4, 27, 8), JR_RA, NOP],
        "f_ldv0": [mem(LWC2, 4, 0, 0), mem(LWC2, 4, 1, 4), JR_RA, NOP],
        "f_swc2_sxy3": [mem(SWC2, 4, 12, 0), mem(SWC2, 5, 13, 0), mem(SWC2, 6, 14, 0), JR_RA, NOP],
        "f_mtc2_sxy3": [cop_move(MTC2, 4, 12), cop_move(MTC2, 6, 14), cop_move(MTC2, 5, 13), JR_RA, NOP],
        "f_mtc2_sz3": [cop_move(MTC2, 4, 17), cop_move(MTC2, 5, 18), cop_move(MTC2, 6, 19), JR_RA, NOP],
        "f_mtc2_sz4": [cop_move(MTC2, 4, 16), cop_move(MTC2, 5, 17), cop_move(MTC2, 6, 18), cop_move(MTC2, 7, 19), JR_RA, NOP],
        "f_ldv3p": [mem(LWC2, 4, 0, 0), mem(LWC2, 4, 1, 4), mem(LWC2, 5, 2, 0), mem(LWC2, 5, 3, 4), mem(LWC2, 6, 4, 0),
                    mem(LWC2, 6, 5, 4), JR_RA, NOP],
        "f_swc2_sxy3_at": [mem(SWC2, 4, 12, 8), mem(SWC2, 4, 13, 20), mem(SWC2, 4, 14, 32), JR_RA, NOP],
        "f_swc2_sz3": [mem(SWC2, 4, 17, 0), mem(SWC2, 5, 18, 0), mem(SWC2, 6, 19, 0), JR_RA, NOP],
    })
    exp.update({f"f_{c}_wait": [NOP, NOP, COP2_PREFIX | PSX_SPX[c], JR_RA, NOP] for c in ("rtpt", "nclip", "avsz3")})
    return exp


def compile_all(tmp_path, comp, g, commands):
    src = tmp_path / "gte_all.c"
    src.write_text(c_source(commands))
    obj = tmp_path / "gte_all.o"
    gprobe.compile_c(ROOT, src, comp, g, obj)
    return disassemble(obj)


COMMANDS = expected_commands()


def test_the_expected_words_are_consistent():
    """The tables the test builds its expectations from agree with each other: the shorthands' words decode to the
    MVMVA fields their `mvmva(...)` spelling in include/gte_macros.inc names, and the 25-bit prefix is COP2's."""
    words = inc_words()
    assert words["rtv0"] == 0x4A486012 and words["ll"] == 0x4A4A6412 and words["lc"] == 0x4A4DA412
    for name, word in words.items():
        assert word >> 25 == 0x25, name                       # 0100101b: "COP2 imm25"
    assert len(COMMANDS) > 300
    assert COP2_PREFIX | PSX_SPX["rtps"] == 0x4A180001
    assert PSX_SPX["dpcl"] == PSX_SPX["dcpl"]


@NEED_TOOLCHAIN
@pytest.mark.parametrize("label,comp,g", settings(), ids=[s[0] for s in settings()])
def test_every_macro_emits_exactly_the_named_words(tmp_path, label, comp, g):
    got = compile_all(tmp_path, comp, g, COMMANDS)
    want = expected_functions(COMMANDS)
    bad = []
    for name, words in want.items():
        if got.get(name) != words:
            bad.append(f"{name}: got {[hex(w) for w in got.get(name, [])]}, want {[hex(w) for w in words]}")
    assert not bad, f"{label}:\n" + "\n".join(bad[:10])
    # the use-after-load function: the nop must sit between the CFC2 and the first use of its register
    use = got["f_use"]
    assert use[0] & 0xFFE0FFFF == cop_move(CFC2, 0, 31) and use[1] == NOP, [hex(w) for w in use]


@NEED_TOOLCHAIN
def test_the_comparison_notices_a_wrong_word(tmp_path):
    """Control: a macro compared with a different word is reported (the test would not pass vacuously)."""
    label, comp, g = settings()[0]
    rows = [("gte_rtps()", COP2_PREFIX | 0x0280030)]
    got = compile_all(tmp_path, comp, g, rows)
    assert got["f_c0"] != expected_functions(rows)["f_c0"]


def preprocess(flags, text):
    return subprocess.run([configure.CPP, "-undef", "-nostdinc", "-Iinclude", "-P", *flags, "-"], input=text,
                          capture_output=True, text=True, check=True, cwd=ROOT).stdout


SNIPPET = ('#include "common.h"\n#include "gte.h"\n'
           "u32 f(u32 *p, u32 x) { gte_mtc2(12, x); gte_ctc2(31, x); gte_lwc2(0, p, 4); gte_lwc2_m(1, p, 8); gte_swc2(14, p, 8); gte_ctc2_rt(p); gte_ctc2_tr(p); gte_ctc2_tv(p);\n"
           "    gte_mtc2_ircol((u16 *)p); gte_mfc2_ircol((u16 *)p); gte_mfc2_sz3q((s32 *)p); gte_swc2_mac((s32 *)p); gte_ldv0((s32 *)p);\n"
           "    gte_swc2_sxy3((s32 *)p, (s32 *)p + 1, (s32 *)p + 2);\n"
           "    gte_mtc2_sxy3(x, p[1], p[2]); gte_mtc2_sz3(x, p[3], p[4]); gte_mtc2_sz4(x, p[1], p[2], p[3]);\n"
           "    gte_ldv3p(p, p + 2, p + 4); gte_swc2_sxy3_at(p, 8, 20, 32); gte_swc2_sz3(p, p + 1, p + 2); gte_cmd_wait(0x0180001); gte_nclip_wait();\n"
           "    gte_ld_wait(); gte_rtps(); gte_mvmva(1, 0, 0, 3, 0); gte_sqr(1); gte_cmd(GTE_IMM(1, 1, 1, 0, 0, 0, 0));\n"
           "    return gte_mfc2(25) + gte_cfc2(31) + gte_mfc2_nd(1) + gte_cfc2_nd(2); }\n")


@NEED_CPP
@pytest.mark.parametrize("define", ["M2CTX", "PERMUTER"])
def test_the_m2c_and_permuter_forms_have_no_asm_and_parse(define):
    text = preprocess([f"-D{define}", "-DVERSION_US"], SNIPPET)
    assert "asm" not in text and "cop2" not in text
    assert "gte_cmd_(" in text and "gte_mtc2_(" in text
    m2c_pycparser = pytest.importorskip("m2c_pycparser.c_parser")
    m2c_pycparser.CParser().parse(text, filename=f"{define}.c")


@NEED_CPP
def test_the_ps1_form_is_asm_and_the_pc_form_is_calls():
    ps1 = preprocess(["-DVERSION_US"], SNIPPET)
    assert "asm" in ps1 and "pc_gte" not in ps1
    pc = preprocess(["-DVERSION_PC"], SNIPPET)
    assert "asm" not in pc and "pc_gte_cmd" in pc


@pytest.mark.skipif(shutil.which("gcc") is None, reason="needs host gcc")
def test_the_pc_form_compiles_under_host_gcc(tmp_path):
    src = tmp_path / "pc_form.c"
    src.write_text(SNIPPET)
    r = subprocess.run(["gcc", "-m64", "-fsyntax-only", "-DVERSION_PC", "-funsigned-char", "-Wall", "-Wextra", "-Werror",
                        "-Iinclude", str(src)], capture_output=True, text=True, cwd=ROOT)
    assert r.returncode == 0, r.stderr
