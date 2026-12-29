#!/usr/bin/env python3
"""The GTE test vectors of the comparison with PCSX-Redux (docs/pc-port/gte.md, "GTE", "Measured against PCSX-Redux").

A vector is a stream of operations, each `(insn, value)`: one MIPS instruction word of the kinds MTC2 / CTC2 / MFC2 / CFC2 /
LWC2 / SWC2 / COP2 command (always with $t0 as the source register of a write, $t1 as the destination of a read, $a1 as the
base of LWC2 / SWC2, offset 0) and the 32-bit value the operation works with (the source of MTC2 / CTC2, the word LWC2 loads, the
initial word SWC2 overwrites; ignored by reads and commands). The guest (tools/pc/redux/gte_player.S) executes the instruction on
PCSX-Redux's GTE and stores one result word per operation (MFC2 / CFC2: the register; SWC2: the word stored; anything else 0);
`src/pc/gtetest/replay.c` does the same through `pc_gte_*`. Both are one flat stream of 8-byte operations and 4-byte results, so the
two sides can be compared word for word.

A standard vector is  prelude | load | pre-read | script | post-read:
  prelude   the AVSZ3 trick that puts the state's OTZ in place by a command (OTZ is also writable by MTC2, measured, but the trick
            keeps the command path covered): SZ1 = SZ2 = 0, SZ3 = OTZ, ZSF3 = 1000h, AVSZ3. Every vector is thereby independent of
            the one before it;
  load      every writable register from the state, through MTC2 (data 0..14, 16..27, 30: not SXYP, IRGB, ORGB, LZCR) and CTC2
            (control 0..31, FLAG last);
  pre-read  all 64 registers (MFC2 0..31, CFC2 0..31): what the load really produced (a mismatch here is a mismatch of the access
            path, not of the command);
  script    what the vector is about: usually one command word, or register accesses; only what each operation returns is compared
            (a read: its register; a write: 0; a command: the number of exceptions it raised), there is no full snapshot between
            the script's operations;
  post-read all 64 registers again.
No game data: the states are generated from the seed (random.Random seeded by a string, stable across runs and Python versions).

    gte_vectors.py [--seed N] [--count N] [--only SUBSTR ...] [--info]      print the plan (and, with --info, vector counts)
"""
import argparse
import hashlib
import random
import struct
import sys
from collections import namedtuple

DEFAULT_SEED = 1
DEFAULT_COUNT = 60000

DATA_NAMES = ["VXY0", "VZ0", "VXY1", "VZ1", "VXY2", "VZ2", "RGBC", "OTZ", "IR0", "IR1", "IR2", "IR3", "SXY0", "SXY1", "SXY2", "SXYP",
              "SZ0", "SZ1", "SZ2", "SZ3", "RGB0", "RGB1", "RGB2", "RES1", "MAC0", "MAC1", "MAC2", "MAC3", "IRGB", "ORGB", "LZCS", "LZCR"]
CTRL_NAMES = ["RT11RT12", "RT13RT21", "RT22RT23", "RT31RT32", "RT33", "TRX", "TRY", "TRZ", "L11L12", "L13L21", "L22L23", "L31L32", "L33",
              "RBK", "GBK", "BBK", "LR1LR2", "LR3LG1", "LG2LG3", "LB1LB2", "LB3", "RFC", "GFC", "BFC", "OFX", "OFY", "H", "DQA", "DQB",
              "ZSF3", "ZSF4", "FLAG"]
REG_NAMES = DATA_NAMES + CTRL_NAMES                 # index 0..63 as MFC2 (0..31) and CFC2 (32..63) return them
R = {n: i for i, n in enumerate(DATA_NAMES)}
C = {n: i for i, n in enumerate(CTRL_NAMES)}

COMMANDS = {0x01: "RTPS", 0x06: "NCLIP", 0x0C: "OP", 0x10: "DPCS", 0x11: "INTPL", 0x12: "MVMVA", 0x13: "NCDS", 0x14: "CDP",
            0x16: "NCDT", 0x1B: "NCCS", 0x1C: "CC", 0x1E: "NCS", 0x20: "NCT", 0x28: "SQR", 0x29: "DCPL", 0x2A: "DPCT", 0x2D: "AVSZ3",
            0x2E: "AVSZ4", 0x30: "RTPT", 0x3D: "GPF", 0x3E: "GPL", 0x3F: "NCCT"}
OPS = {name: op for op, name in COMMANDS.items()}
UNNAMED = [op for op in range(64) if op not in COMMANDS]          # 42 numbers, 00h among them
FAMILIES = sorted(COMMANDS.values()) + ["UNNAMED", "REGS", "CHAIN", "POWERON"]

# the command words the built game's asm uses (counted from the asm of the local build; numbers only): the bits 24..20 hold
# the macro's fake command number, so a word may start 4Bh
GAME_WORDS = [0x4A180001, 0x4B400006, 0x4B70000C, 0x4B78000C, 0x4A780010, 0x4A980011, 0x4A480012, 0x4A486012, 0x4A4A6412, 0x4A4DA412,
              0x4A41E012, 0x4A49E012, 0x4AE80413, 0x4B280414, 0x4AF80416, 0x4B08041B, 0x4B38041C, 0x4AC8041E, 0x4AD80420, 0x4AA00428,
              0x4AA80428, 0x4A680029, 0x4AF8002A, 0x4B58002D, 0x4B68002E, 0x4A280030, 0x4B90003D, 0x4B18043F]

# --- instruction words ------------------------------------------------------------------------------------------------

T0, T1, A1 = 8, 9, 5            # $t0 (write source), $t1 (read destination), $a1 (LWC2 / SWC2 base)
M32 = 0xFFFFFFFF


def mtc2(n): return 0x48000000 | 4 << 21 | T0 << 16 | n << 11
def ctc2(n): return 0x48000000 | 6 << 21 | T0 << 16 | n << 11
def mfc2(n): return 0x48000000 | 0 << 21 | T1 << 16 | n << 11
def cfc2(n): return 0x48000000 | 2 << 21 | T1 << 16 | n << 11
def lwc2(n): return 0xC8000000 | A1 << 21 | n << 16
def swc2(n): return 0xE8000000 | A1 << 21 | n << 16
def cop2(word): return 0x4A000000 | (word & 0x1FFFFFF)


def command_word(op, sf=0, lm=0, mx=0, v=0, cv=0):
    """The 25 command bits (bits 0..24 of the COP2 word, bit 25 set separately by `cop2`)."""
    return op | lm << 10 | cv << 13 | v << 15 | mx << 17 | sf << 19


def decode(insn):
    """(kind, register number) of an operation's instruction word: kind 'mtc2' 'ctc2' 'mfc2' 'cfc2' 'lwc2' 'swc2' 'cmd'
    (register = the command number, bits 0..5); ValueError for any other word."""
    opc = insn >> 26
    if opc == 0x12:
        if insn & (1 << 25):
            return "cmd", insn & 63
        rs = (insn >> 21) & 31
        kind = {0: "mfc2", 2: "cfc2", 4: "mtc2", 6: "ctc2"}.get(rs)
        if kind is None:
            raise ValueError(f"COP2 move with rs={rs}: 0x{insn:08x}")
        return kind, (insn >> 11) & 31
    if opc in (0x32, 0x3A):
        return ("lwc2" if opc == 0x32 else "swc2"), (insn >> 16) & 31
    raise ValueError(f"not a COP2-side instruction: 0x{insn:08x}")


def reg_name(kind, n):
    """Display name of the register an operation touches ('IR1', 'FLAG'), or 'cmd' for a command (its result is the number of
    exceptions it raised)."""
    if kind == "cmd":
        return "cmd"
    return (CTRL_NAMES if kind in ("ctc2", "cfc2") else DATA_NAMES)[n]


def is_read(insn):
    return decode(insn)[0] in ("mfc2", "cfc2", "swc2")


def pack_ops(ops):
    return b"".join(struct.pack("<II", i, v & M32) for i, v in ops)


def unpack_ops(data):
    n = len(data) // 8
    flat = struct.unpack(f"<{2 * n}I", data[:8 * n])
    return [(flat[2 * k], flat[2 * k + 1]) for k in range(n)]


# --- a state, and its sampling ------------------------------------------------------------------------------------------

DATA_KIND = ["pair", "s16", "pair", "s16", "pair", "s16", "rgb", "u16", "s16", "s16", "s16", "s16", "pair", "pair", "pair", None,
             "u16", "u16", "u16", "u16", "rgb", "rgb", "rgb", "s32", "s32", "s32", "s32", "s32", None, None, "s32", None]
CTRL_KIND = ["pair", "pair", "pair", "pair", "s16", "s32", "s32", "s32", "pair", "pair", "pair", "pair", "s16", "s32", "s32", "s32",
             "pair", "pair", "pair", "pair", "s16", "s32", "s32", "s32", "s32", "s32", "u16", "s16", "s32", "s16", "s16", "flag"]
TYP_BITS = {"s16": 13, "u16": 15, "s32": 20}
LOG_BITS = {"s16": 15, "u16": 16, "s32": 31}
EDGE = {"s16": [0, 1, -1, 0x7FFF, -0x8000, 0x1000, -0x1000, 0xFFF, 0x4000, -0x4000, 0x7FFE, -0x7FFF, 2, -2, 0x800],
        "u16": [0, 1, 2, 0x7FFF, 0x8000, 0xFFFF, 0xFFFE, 0x1000, 0x2000, 0x0FFF, 0x4000, 0x8001],
        "s32": [0, 1, -1, 0x7FFFFFFF, -0x80000000, 0x7FFF, -0x8000, 0xFFFF, -0x10000, 0x10000, 0x7FFFFFF, -0x8000000, 0xFFFFFF,
                0x1000, -0x1000, 0x7FFFFFFE, -0x7FFFFFFF, 0x80000, -0x80000, 0x100000, 0x7FF00000, 2, -2]}
PROFILES = {"typ": (("typ", .70), ("log", .20), ("edge", .10)),
            "log": (("log", .70), ("edge", .15), ("typ", .15)),
            "edge": (("edge", .70), ("log", .15), ("typ", .15)),
            "tiny": (("tiny", 1.0),)}
PROFILE_WEIGHTS = (("typ", .45), ("log", .25), ("edge", .20), ("tiny", .10))


def wchoice(rng, table):
    x = rng.random()
    for item, w in table:
        x -= w
        if x < 0:
            return item
    return table[-1][0]


def mag_s(rng, bits):
    """A signed value of log-uniform magnitude below 2**bits."""
    b = rng.randint(0, bits)
    m = rng.randrange(1 << b) if b else 0
    return -m if rng.random() < .5 else m


def sample(rng, kind, mode):
    """One value of `kind` in the canonical form a register holds (16-bit signed sign-extended, unsigned zero-extended, a pair as
    two halves, rgb as four bytes, 32-bit as is)."""
    if kind == "pair":
        return (sample(rng, "s16", mode) & 0xFFFF) | (sample(rng, "s16", mode) & 0xFFFF) << 16
    if kind == "rgb":
        if mode == "edge":
            return rng.choice([0, 0xFF, 0x80, 0x7F, 1]) | rng.choice([0, 0xFF, 0x80, 1]) << 8 | rng.choice([0, 0xFF, 0x80, 1]) << 16 | \
                rng.choice([0, 0xFF, 0x20, 0x34]) << 24
        if mode == "tiny":
            return rng.randrange(0x4) | rng.randrange(0x4) << 8 | rng.randrange(0x4) << 16 | rng.randrange(256) << 24
        return rng.getrandbits(32)
    if kind == "flag":
        return 0 if rng.random() < .8 else rng.getrandbits(32)
    if mode == "tiny":
        v = rng.randint(-40, 40)
        if kind == "u16":
            v = abs(v)
    elif mode == "typ":
        v = mag_s(rng, TYP_BITS[kind]) if kind != "u16" else rng.randrange(1 << rng.randint(0, TYP_BITS[kind] + 1))
    elif mode == "log":
        v = mag_s(rng, LOG_BITS[kind]) if kind != "u16" else rng.randrange(1 << rng.randint(0, LOG_BITS[kind]))
    else:
        v = rng.choice(EDGE[kind])
    if kind == "s16":
        v = max(-0x8000, min(0x7FFF, v))
        return v & M32
    if kind == "u16":
        return v & 0xFFFF
    return v & M32


class State:
    """The 64 registers a vector loads: data[n] (cop2r n) and ctrl[n] (control register n), as u32."""

    def __init__(self, data=None, ctrl=None):
        self.data = list(data) if data else [0] * 32
        self.ctrl = list(ctrl) if ctrl else [0] * 32


def sample_state(rng, profile=None):
    """A random state: every register drawn from the profile's mix of typical, log-uniform, edge and tiny values; a few percent of
    the registers also get a dirty upper half (a write the canonical form would not produce)."""
    profile = profile or wchoice(rng, PROFILE_WEIGHTS)
    mix = PROFILES[profile]
    st = State()
    for regs, kinds in ((st.data, DATA_KIND), (st.ctrl, CTRL_KIND)):
        for n, kind in enumerate(kinds):
            if kind is None:
                continue
            v = sample(rng, kind, wchoice(rng, mix))
            if kind in ("s16", "u16") and rng.random() < .03:
                v ^= rng.getrandbits(16) << 16
            regs[n] = v
    return st


# --- op streams ------------------------------------------------------------------------------------------------------------

LOAD_DATA = [n for n in range(32) if DATA_KIND[n] is not None]          # 0..14, 16..27, 30 (28 registers)
AVSZ3 = cop2(command_word(0x2D))


def prelude_ops(st):
    return [(mtc2(R["SZ1"]), 0), (mtc2(R["SZ2"]), 0), (mtc2(R["SZ3"]), st.data[R["OTZ"]] & 0xFFFF), (ctc2(C["ZSF3"]), 0x1000),
            (AVSZ3, 0)]


def load_ops(st):
    ops = [(mtc2(n), st.data[n]) for n in LOAD_DATA]
    ops += [(ctc2(n), st.ctrl[n]) for n in range(32)]
    return ops


def read_all_ops():
    return [(mfc2(n), 0) for n in range(32)] + [(cfc2(n), 0) for n in range(32)]


Vector = namedtuple("Vector", "family desc ops segs")
# segs: (n_prelude + n_load, n_pre, n_script, n_post): the segment lengths of `ops`; (0, 0, n, 0) for the power-on vector


def std_vector(family, desc, st, script, pre=True):
    head = prelude_ops(st) + load_ops(st)
    pre_ops = read_all_ops() if pre else []
    post = read_all_ops()
    return Vector(family, desc, head + pre_ops + script + post, (len(head), len(pre_ops), len(script), len(post)))


def segment_of(vec, k):
    """'load', 'pre', 'op' or 'post' for operation k of the vector."""
    a, b, c, _ = vec.segs
    if k < a:
        return "load"
    if k < a + b:
        return "pre"
    if k < a + b + c:
        return "op"
    return "post"


def cmd_family(word):
    op = word & 63
    return COMMANDS.get(op) or "UNNAMED"


# --- aiming ------------------------------------------------------------------------------------------------------------------

INTERESTING = [0, 1, -1, 0x7FFF, 0x8000, -0x8000, -0x8001, 0xFFFF, 0x10000, 0xFF, 0x100, 0x7FFFFFFF, -0x80000000, 0xFFF, 0x1000,
               0x800, 0x7FFE, 0x7FFFFFFE, 0x80000001 - (1 << 32), 0x40000000, -0x40000000, 0x3FFFFFFF]


def pick_total(rng, sf):
    """A 44-bit total near an interesting edge of the shifted result, or near the 44-bit limit itself."""
    if rng.random() < .65:
        t = rng.choice(INTERESTING) * (1 << 12 * sf)
        return t + (rng.randrange(4096) if sf else 0)
    return rng.choice([1 << 43, -(1 << 43)]) + rng.randint(-5000, 5000)


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s32(v):
    v &= M32
    return v - (1 << 32) if v & 0x80000000 else v


def matrix_rows(st, base):
    """The 3x3 matrix at control register `base` as rows of signed 16-bit values."""
    w = []
    for k in range(5):
        x = st.ctrl[base + k]
        w += [s16(x), s16(x >> 16)]
    return [w[0:3], w[3:6], w[6:9]]


def vertex(st, v):
    return [s16(st.data[2 * v]), s16(st.data[2 * v] >> 16), s16(st.data[2 * v + 1])]


def aim_translation(rng, st, base, row, dot, sf):
    """Set translation register `base + row` so that its contribution plus `dot` gives an interesting total."""
    t = pick_total(rng, sf)
    reg = (t - dot) // 4096
    reg = max(-(1 << 31), min((1 << 31) - 1, reg))
    st.ctrl[base + row] = reg & M32


def aim_rtp(rng, st, sf, vi):
    """RTPS: put the vertex's MAC3 at an interesting depth and H near the division's overflow edge."""
    rows = matrix_rows(st, 0)
    vec = vertex(st, vi)
    dot = sum(rows[2][c] * vec[c] for c in range(3))
    z = rng.choice([0, 1, 2, 3, 0x100, 0x1000, 0x7FFF, 0xFFFF, 0x10000, -1, rng.randrange(0x10000), rng.randrange(1, 0x400)])
    st.ctrl[C["TRZ"]] = (z - (dot >> 12)) & M32          # MAC3 >> 12 (sf 0) and MAC3 (sf 1) are both TRZ + (dot >> 12)
    h = rng.choice([0, 1, 2 * z - 1, 2 * z, 2 * z + 1, z, z + 1, 2 * z + 2, 0xFFFF, 0x8000, rng.randrange(0x10000), 0x1000, 0x155])
    st.ctrl[C["H"]] = h & 0xFFFF
    if rng.random() < .5:
        aim_translation(rng, st, C["TRX"], 0, sum(rows[0][c] * vec[c] for c in range(3)), sf)
    if rng.random() < .5:
        aim_translation(rng, st, C["TRX"], 1, sum(rows[1][c] * vec[c] for c in range(3)), sf)


# --- the plan ----------------------------------------------------------------------------------------------------------------

def vrng(seed, plan, i):
    return random.Random(f"gte/{seed}/{plan}/{i}")


def variant(rng, op):
    sf, lm = rng.choice([(0, 0), (1, 0), (0, 1), (1, 1)])
    return command_word(op, sf, lm)


def cmd_vector(rng, word, family=None, desc=None, aim=True, profile=None, st=None):
    st = st or sample_state(rng, profile)
    fam = family or cmd_family(word)
    sf = (word >> 19) & 1
    op = word & 63
    if aim and rng.random() < .5:
        if op in (0x01, 0x30):
            aim_rtp(rng, st, sf, 0)
        elif op == 0x12:
            mx, v, cv = (word >> 17) & 3, (word >> 15) & 3, (word >> 13) & 3
            if mx < 3 and cv < 3:
                rows = matrix_rows(st, (0, 8, 16)[mx])
                vec = vertex(st, v) if v < 3 else [s16(st.data[R["IR1"] + c]) for c in range(3)]
                r = rng.randrange(3)
                aim_translation(rng, st, (C["TRX"], C["RBK"], C["RFC"])[cv], r, sum(rows[r][c] * vec[c] for c in range(3)), sf)
    if st.ctrl[C["FLAG"]] == 0 and rng.random() < .05:
        st.ctrl[C["FLAG"]] = rng.getrandbits(32)
    return std_vector(fam, desc or f"cmd 0x{cop2(word):08X}", st, [(cop2(word), 0)])


def plan_cmd(seed, i):
    rng = vrng(seed, "cmd", i)
    ops = [op for op in sorted(COMMANDS) if op != 0x12]
    op = ops[i % len(ops)]
    return cmd_vector(rng, variant(rng, op))


def plan_mvmva(seed, i):
    rng = vrng(seed, "mvmva", i)
    k = i % 256
    word = command_word(0x12, k >> 7 & 1, k & 1, k >> 5 & 3, k >> 3 & 3, k >> 1 & 3)
    return cmd_vector(rng, word)


def plan_game(seed, i):
    rng = vrng(seed, "game", i)
    word = GAME_WORDS[i % len(GAME_WORDS)]
    return cmd_vector(rng, word & 0x1FFFFFF, desc=f"game word 0x{word:08X}")


def plan_fields(seed, i):
    """Command words with the bits a command should ignore set: fake command number (24..20), the zero bits (12, 11, 9..6), and the
    mx / v / cv fields on a command that has no use for them."""
    rng = vrng(seed, "fields", i)
    ops = [op for op in sorted(COMMANDS) if op != 0x12]
    op = ops[i % len(ops)]
    word = variant(rng, op)
    which = (i // len(ops)) % 3
    if which == 0:
        word |= rng.randrange(1, 32) << 20
    elif which == 1:
        word |= rng.randrange(1, 4) << 17 | rng.randrange(4) << 15 | rng.randrange(4) << 13
    else:
        word |= rng.randrange(1, 4) << 11 | rng.randrange(1, 16) << 6
    return cmd_vector(rng, word, aim=False, desc=f"cmd 0x{cop2(word):08X} (ignored bits set)")


def plan_unnamed(seed, i):
    rng = vrng(seed, "unnamed", i)
    op = UNNAMED[i % len(UNNAMED)]
    st = sample_state(rng)
    if rng.random() < .7:
        st.ctrl[C["FLAG"]] = rng.getrandbits(32)
    return cmd_vector(rng, variant(rng, op), st=st)


def cmd_ops(word):
    return [(cop2(word), 0)]


def edge_vector(rng, i):
    """Targeted states for the [A] assumptions and the saturation edges of one command (round robin over `i`)."""
    kind = i % 12
    sf, lm = rng.choice([(0, 0), (1, 0), (0, 1), (1, 1)])
    st = sample_state(rng, "edge")
    if kind == 0:                       # [A1]: a partial sum leaves the 44-bit range, the total does not
        row = rng.randrange(3)
        word = command_word(0x12, sf, lm, 0, 0, 0)
        neg = rng.random() < .5
        st.ctrl[C["TRX"] + row] = (-0x80000000 if neg else 0x7FFFFFFF) & M32
        big, small = (-0x8000, 0x7FFF) if neg else (0x7FFF, -0x8000)
        m = [0] * 9
        first, second = rng.sample(range(3), 2)
        m[row * 3 + first], m[row * 3 + second] = big, small
        for k in range(5):
            st.ctrl[k] = (m[2 * k] & 0xFFFF) | ((m[2 * k + 1] & 0xFFFF) << 16 if 2 * k + 1 < 9 else 0)
        st.data[R["VXY0"]] = 0x7FFF7FFF
        st.data[R["VZ0"]] = 0x7FFF
        desc = "partial 44-bit overflow, MVMVA"
    elif kind == 1:                     # [A1] the same through RTPS
        word = command_word(0x01, sf, lm)
        st.ctrl[C["TRX"] + rng.randrange(3)] = rng.choice([0x7FFFFFFF, -0x80000000]) & M32
        for k in range(5):
            st.ctrl[k] = rng.choice([0x7FFF7FFF, 0x80008000, 0x7FFF8000, 0x80007FFF]) if rng.random() < .8 else st.ctrl[k]
        st.data[0] = 0x7FFF7FFF
        st.data[1] = rng.choice([0x7FFF, 0x8000]) & 0xFFFF
        desc = "partial 44-bit overflow, RTPS"
    elif kind in (2, 3):                # [A2] [A4]: MAC0 total beyond 32 bits (small SZ3 gives n = 1FFFFh)
        word = command_word(0x01 if kind == 2 else 0x30, sf, lm)
        aim_rtp(rng, st, sf, 0)
        st.ctrl[C["H"]] = rng.choice([0xFFFF, 0x8000, 0x4000])
        st.ctrl[C["OFX"]] = rng.choice([0x7FFFFFFF, -0x80000000, 0x7FFF0000, 0]) & M32
        st.ctrl[C["OFY"]] = rng.choice([0x7FFFFFFF, -0x80000000, 0x7FFF0000, 0]) & M32
        st.ctrl[C["DQA"]] = rng.choice([0x7FFF, -0x8000, 0x100]) & 0xFFFF
        st.ctrl[C["DQB"]] = rng.choice([0x7FFFFFFF, -0x80000000, 0x7FFF0000, 0]) & M32
        for k in range(5):
            st.ctrl[k] = rng.choice([0x7FFF7FFF, 0x00007FFF, 0x10001000]) if k < 5 else st.ctrl[k]
        desc = "MAC0 beyond 32 bits"
    elif kind in (4, 5):                # [A4]: MAC0 of AVSZ / NCLIP beyond 32 bits
        word = command_word(rng.choice([0x2D, 0x2E]), sf, lm) if kind == 4 else command_word(0x06, sf, lm)
        st.ctrl[C["ZSF3"]] = st.ctrl[C["ZSF4"]] = rng.choice([0x7FFF, -0x8000 & 0xFFFF, 0x1000, 0x5555])
        for n in range(R["SZ0"], R["SZ3"] + 1):
            st.data[n] = rng.choice([0xFFFF, 0x8000, 0x7FFF, 0])
        for n in (R["SXY0"], R["SXY1"], R["SXY2"]):
            st.data[n] = rng.choice([0x7FFF7FFF, 0x80008000, 0x7FFF8000, 0x80007FFF, 0x00007FFF, 0x7FFF0000])
        desc = "MAC0 of AVSZ / NCLIP"
    elif kind in (6, 7):                # [A9]: GPL / GPF with sf = 1 near 44 bits
        word = command_word(0x3E if kind == 6 else 0x3D, sf, lm)
        for n in range(R["MAC1"], R["MAC3"] + 1):
            st.data[n] = rng.choice([0x7FFFFFFF, -0x80000000, 0x7FFFFFF0, 0x7FFFF000, -0x7FFFFFFF, 0x40000000, 0x7FFFF800]) & M32
        for n in range(R["IR0"], R["IR3"] + 1):
            st.data[n] = rng.choice([0x1000, 0x7FFF, -0x8000, 0xFFF, -1, 0, 0x1001]) & M32
        desc = "GPL / GPF near the 44-bit edge"
    elif kind in (8, 9):                # [A3]: tiny values (floor vs truncation of the colour / IR / SXY shifts)
        word = variant(rng, rng.choice([0x1E, 0x13, 0x1B, 0x14, 0x1C, 0x10, 0x29, 0x2A, 0x3D, 0x3E, 0x16, 0x20, 0x3F, 0x11]))
        st = sample_state(rng, "tiny")
        desc = "tiny values"
    elif kind == 10:                    # MVMVA with the garbage matrix and the bugged far colour, edge values
        word = command_word(0x12, sf, lm, 3, rng.randrange(4), rng.choice([0, 2]))
        desc = "MVMVA mx=3 / cv=2 edge"
    else:                               # RTPS / RTPT with an interesting depth, lm and sf
        word = command_word(rng.choice([0x01, 0x30]), sf, lm)
        aim_rtp(rng, st, sf, 0)
        desc = "RTP aimed depth"
    return std_vector(cmd_family(word), f"cmd 0x{cop2(word):08X} ({desc})", st, cmd_ops(word))


def plan_edge(seed, i):
    return edge_vector(vrng(seed, "edge", i), i)


def plan_chain(seed, i):
    rng = vrng(seed, "chain", i)
    n = rng.randint(2, 4)
    words = [variant(rng, rng.choice(sorted(COMMANDS))) for _ in range(n)]
    st = sample_state(rng)
    ops = []
    for w in words:
        ops.append((cop2(w), 0))
        if rng.random() < .3:
            k = rng.choice(LOAD_DATA)
            ops.append((mtc2(k), sample(rng, DATA_KIND[k], "typ")))
    return std_vector("CHAIN", "chain " + " ".join(f"0x{cop2(w):08X}" for w in words), st, ops)


# register accesses -----------------------------------------------------------------------------------------------------------

def raw32(rng):
    r = rng.random()
    if r < .35:
        return rng.getrandbits(32)
    if r < .7:
        return rng.choice([0, 1, M32, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFF8000, 0x00018000, 0x12345678,
                           0xFFFF0000, 0x0000FFFF, 0x80008000, 0x7FFF7FFF])
    return mag_s(rng, rng.randint(0, 31)) & M32


def regs_vector(seed, i):
    rng = vrng(seed, "regs", i)
    kind = i % 14
    st = sample_state(rng)
    script = []
    if kind == 0:                       # MTC2 / MFC2 round trip, every data register
        n = (i // 14) % 32
        for v in (raw32(rng), raw32(rng)):
            script += [(mtc2(n), v), (mfc2(n), 0)]
        desc = f"MTC2/MFC2 round trip, {DATA_NAMES[n]}"
    elif kind == 1:                     # CTC2 / CFC2 round trip, every control register
        n = (i // 14) % 32
        for v in (raw32(rng), raw32(rng)):
            script += [(ctc2(n), v), (cfc2(n), 0)]
        desc = f"CTC2/CFC2 round trip, {CTRL_NAMES[n]}"
    elif kind == 2:                     # LWC2 then MFC2, every data register
        n = (i // 14) % 32
        v = raw32(rng)
        script = [(lwc2(n), v), (mfc2(n), 0), (swc2(n), 0)]
        desc = f"LWC2/MFC2/SWC2, {DATA_NAMES[n]}"
    elif kind == 3:                     # MTC2 then SWC2, every data register
        n = (i // 14) % 32
        script = [(mtc2(n), raw32(rng)), (swc2(n), 0), (swc2(n), 0)]
        desc = f"MTC2/SWC2, {DATA_NAMES[n]}"
    elif kind == 4:                     # SXYP pushes (MTC2 and LWC2)
        for _ in range(rng.randint(1, 5)):
            script += [(mtc2(15) if rng.random() < .5 else lwc2(15), raw32(rng)), (mfc2(15), 0)]
        script += [(mfc2(12), 0), (mfc2(13), 0), (mfc2(14), 0), (mtc2(14), raw32(rng)), (mfc2(15), 0)]
        desc = "SXYP FIFO"
    elif kind == 5:                     # IRGB writes, ORGB reads
        for _ in range(3):
            script += [(mtc2(28), raw32(rng)), (mfc2(28), 0), (mfc2(29), 0), (mfc2(9), 0), (mfc2(10), 0), (mfc2(11), 0)]
        desc = "IRGB/ORGB"
    elif kind == 6:                     # ORGB from IR values (the conversion's edges)
        for _ in range(3):
            for n in (9, 10, 11):
                script.append((mtc2(n), rng.choice([0, 0x7F, 0x80, 0xFF, 0xF80, 0xF7F, 0xF81, 0x7F80, 0x7FFF, -1, -0x8000, -0x80, 0x1000,
                                                    rng.randrange(0x10000), 0x2000, 0x3F80]) & M32))
            script += [(mfc2(29), 0), (mfc2(28), 0)]
        desc = "ORGB conversion"
    elif kind == 7:                     # LZCS / LZCR
        for _ in range(4):
            k = rng.randrange(32)
            v = rng.choice([1 << k, (1 << k) - 1, M32 ^ (1 << k), (M32 << k) & M32, rng.getrandbits(32), (1 << k) | rng.getrandbits(k + 1)])
            script += [(mtc2(30) if rng.random() < .7 else lwc2(30), v & M32), (mfc2(31), 0), (mfc2(30), 0)]
        desc = "LZCS/LZCR"
    elif kind == 8:                     # FLAG writes
        for _ in range(3):
            script += [(ctc2(31), raw32(rng)), (cfc2(31), 0)]
        desc = "FLAG write mask"
    elif kind == 9:                     # writes to registers that are read-only or were doubtful: OTZ, ORGB, LZCR, and MFC2 of SXYP / IRGB
        for n in (7, 29, 31):
            script += [(mtc2(n), raw32(rng)), (mfc2(n), 0)]
        script += [(lwc2(7), raw32(rng)), (mfc2(7), 0), (mfc2(15), 0), (mfc2(28), 0)]
        desc = "writes to OTZ, ORGB, LZCR"
    elif kind == 10:                    # 16-bit registers written with a dirty upper half
        for n in (1, 3, 5, 8, 9, 10, 11, 16, 17, 18, 19):
            script += [(mtc2(n), rng.getrandbits(32)), (mfc2(n), 0)]
        desc = "16-bit data registers, dirty writes"
    elif kind == 11:                    # control registers that are 16-bit: H, DQA, ZSF3, ZSF4, RT33, L33, LB3
        for n in (4, 12, 20, 26, 27, 29, 30):
            script += [(ctc2(n), rng.getrandbits(32)), (cfc2(n), 0)]
        desc = "16-bit control registers, dirty writes"
    elif kind == 12:                    # RGB FIFO and SZ / SXY by MTC2 followed by commands that shift them
        word = command_word(rng.choice([0x1E, 0x10, 0x01, 0x2D]), rng.randrange(2), rng.randrange(2))
        script = [(mtc2(20), raw32(rng)), (mtc2(21), raw32(rng)), (mtc2(22), raw32(rng)), (cop2(word), 0), (mfc2(20), 0), (mfc2(22), 0)]
        desc = "RGB FIFO after a command"
    else:                               # MFC2 / CFC2 right after MTC2 of a different register, MTC2 to RES1 and MACn
        for n in (23, 24, 25, 26, 27):
            script += [(mtc2(n), raw32(rng)), (mfc2(n), 0)]
        desc = "RES1 / MAC writes"
    return std_vector("REGS", desc, st, script)


def poweron_vector():
    """The very first vector of a run: read everything before anything was written (the power-on state, [A6])."""
    ops = read_all_ops()
    return Vector("POWERON", "all registers before any write", ops, (0, 0, 0, len(ops)))


# the plan: (name, weight, maker). `count` vectors in total, each plan getting its share of it (at least 1 when selected).
PLANS = [("cmd", .52, plan_cmd), ("mvmva", .17, plan_mvmva), ("game", .05, plan_game), ("fields", .02, plan_fields),
         ("unnamed", .03, plan_unnamed), ("edge", .06, plan_edge), ("regs", .12, regs_vector), ("chain", .03, plan_chain)]


def plan_counts(count):
    counts = [max(1, round(count * w)) for _, w, _ in PLANS]
    counts[0] += count - sum(counts)            # the rounding difference goes to the largest plan
    return {name: n for (name, _, _), n in zip(PLANS, counts)}


def generate(seed=DEFAULT_SEED, count=DEFAULT_COUNT, only=()):
    """The vectors, lazily, in plan order: first the power-on vector, then each plan's. `only`: substrings; a vector is kept when
    its family contains one of them (the vectors are generated either way, so the others keep their numbers' meaning)."""
    if not only or any(o in "POWERON" for o in only):
        yield poweron_vector()
    for (name, _, maker), n in zip(PLANS, plan_counts(count).values()):
        for i in range(n):
            v = maker(seed, i)
            if not only or any(o in v.family for o in only):
                yield v


def vectors(seed=DEFAULT_SEED, count=DEFAULT_COUNT, only=()):
    return list(generate(seed, count, only))


def stream_sha1(vecs):
    h = hashlib.sha1()
    for v in vecs:
        h.update(pack_ops(v.ops))
    return h.hexdigest()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--seed", type=int, default=DEFAULT_SEED)
    ap.add_argument("--count", type=int, default=DEFAULT_COUNT)
    ap.add_argument("--only", action="append", default=[])
    args = ap.parse_args(argv)
    vecs = vectors(args.seed, args.count, args.only)
    fam = {}
    for v in vecs:
        fam[v.family] = fam.get(v.family, 0) + 1
    ops = sum(len(v.ops) for v in vecs)
    print(f"gte_vectors: seed {args.seed}, {len(vecs)} vectors, {ops} operations, sha1 {stream_sha1(vecs)}")
    for f in sorted(fam):
        print(f"  {f}: {fam[f]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
