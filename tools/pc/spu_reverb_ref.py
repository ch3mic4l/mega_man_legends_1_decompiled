#!/usr/bin/env python3
"""A second reading of psx-spx's SPU reverb for pc_sputest's vectors (D9 S14, docs/sound-d9-reverb.md).

Written from the psx-spx text ("SPU Reverb Registers", "SPU Reverb Formula", "Reverb Buffer Resampling", "Reverb Computation
Order", "SPU Reverb Examples"), not from src/pc/spu/reverb.c; the [A] choices psx-spx leaves open are the ones
docs/sound-d9-reverb.md lists. Its output is committed only as the small synthetic table src/pc/sputest/reverb_vectors.h.

  spu_reverb_ref.py --emit    print the header
  spu_reverb_ref.py --check   exit 0 when the committed header equals the output
"""
import argparse
import sys
from pathlib import Path

HEADER = Path(__file__).resolve().parents[2] / "src/pc/sputest/reverb_vectors.h"
FRAMES = 16384
HEAD_FRAMES = 24

# psx-spx "SPU Reverb Examples", the 32 registers from 1F801DC0h, by the library's reverb type.
EXAMPLES = {
    1: ("Room", 0x26C0, """007D 005B 6D80 54B8 BED0 0000 0000 BA80 5800 5300 04D6 0333 03F0 0227 0374 01EF
                           0334 01B5 0000 0000 0000 0000 0000 0000 0000 0000 01B4 0136 00B8 005C 8000 8000"""),
    2: ("Studio Small", 0x1F40, """0033 0025 70F0 4FA8 BCE0 4410 C0F0 9C00 5280 4EC0 03E4 031B 03A4 02AF 0372 0266
                           031C 025D 025C 018E 022F 0135 01D2 00B7 018F 00B5 00B4 0080 004C 0026 8000 8000"""),
    5: ("Hall", 0xADE0, """01A5 0139 6000 5000 4C00 B800 BC00 C000 6000 5C00 15BA 11BB 14C2 10BD 11BC 0DC1
                           11C0 0DC3 0DC0 09C1 0BC4 07C1 0A00 06CD 09C2 05C1 05C0 041A 0274 013A 8000 8000"""),
    9: ("Half Echo", 0x3C00, """0017 0013 70F0 4FA8 BCE0 4510 BEF0 8500 5F80 54C0 0371 02AF 02E5 01DF 02B0 01D7
                           0358 026A 01D6 011E 012D 00B1 011F 0059 01A0 00E3 0058 0040 0028 0014 8000 8000"""),
}
NAMES = """dAPF1 dAPF2 vIIR vCOMB1 vCOMB2 vCOMB3 vCOMB4 vWALL vAPF1 vAPF2 mLSAME mRSAME mLCOMB1 mRCOMB1 mLCOMB2 mRCOMB2
           dLSAME dRSAME mLDIFF mRDIFF mLCOMB3 mRCOMB3 mLCOMB4 mRCOMB4 dLDIFF dRDIFF mLAPF1 mRAPF1 mLAPF2 mRAPF2 vLIN vRIN""".split()
FIR = [-0x0001, 0, 0x0002, 0, -0x000A, 0, 0x0023, 0, -0x0067, 0, 0x010A, 0, -0x0268, 0, 0x0534, 0, -0x0B90, 0, 0x2806, 0x4000,
       0x2806, 0, -0x0B90, 0, 0x0534, 0, -0x0268, 0, 0x010A, 0, -0x0067, 0, 0x0023, 0, -0x000A, 0, 0x0002, 0, -0x0001]
RAM_BYTES = 0x80000

# (name, type, vLOUT, vROUT, stimulus): 0x4080 is the game's SsSetRVol(0x40) on the HLE's scale
CASES = [
    ("room_impulse_l", 1, 0x4080, 0x4080, "impulse_l"),
    ("studio_small_impulse_l", 2, 0x4080, 0x4080, "impulse_l"),
    ("studio_small_impulse_r", 2, 0x4080, 0x4080, "impulse_r"),
    ("studio_small_noise", 2, 0x7FFF, 0x7FFF, "noise"),
    ("hall_impulse_l", 5, 0x4080, 0x4080, "impulse_l"),
    ("half_echo_noise", 9, 0x7FFF, -0x8000, "noise"),
]


def sat(x):
    return max(-0x8000, min(0x7FFF, x))


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


class Unit:
    def __init__(self, mode, vlout, vrout):
        _, size, words = EXAMPLES[mode]
        values = [int(w, 16) for w in words.split()]
        self.r = dict(zip(NAMES, values))
        self.base = RAM_BYTES - size
        self.addr = self.base
        self.vlout, self.vrout = vlout, vrout
        self.mem = {}                               # byte address -> sample; absent = zero
        self.tick = 0
        self.fin = ([0] * 39, [0] * 39)             # newest first
        self.fout = ([0] * 39, [0] * 39)

    def vol(self, name):
        return s16(self.r[name])

    def at(self, ofs):
        size = RAM_BYTES - self.base
        return self.base + (self.addr - self.base + ofs) % size

    def get(self, ofs):
        return self.mem.get(self.at(ofs), 0)

    def put(self, ofs, value):
        self.mem[self.at(ofs)] = sat(value)

    def units(self, name):
        return self.r[name] * 8

    def side(self, sd, other, mixed):
        """One side's 22,050 Hz calculation, reads and writes in the listed computation order."""
        m = lambda a, b: (a * b) >> 15
        lin = m(self.vol(f"v{sd}IN"), mixed)
        wall, iir = self.vol("vWALL"), self.vol("vIIR")
        same_d = self.get(self.units(f"d{sd}SAME"))
        same_1 = self.get(self.units(f"m{sd}SAME") - 2)
        diff_d = self.get(self.units(f"d{other}DIFF"))
        # the IIR's rounding is recorded (R3, D9 S20; psx-spx gives the formula only): the two products floored apart
        self.put(self.units(f"m{sd}SAME"), m(lin + m(same_d, wall), iir) + m(same_1, 0x8000 - iir))
        diff_1 = self.get(self.units(f"m{sd}DIFF") - 2)
        c1 = self.get(self.units(f"m{sd}COMB1"))
        self.put(self.units(f"m{sd}DIFF"), m(lin + m(diff_d, wall), iir) + m(diff_1, 0x8000 - iir))
        c2 = self.get(self.units(f"m{sd}COMB2"))
        c3 = self.get(self.units(f"m{sd}COMB3"))
        c4 = self.get(self.units(f"m{sd}COMB4"))
        a1 = self.get(self.units(f"m{sd}APF1") - self.units("dAPF1"))
        a2 = self.get(self.units(f"m{sd}APF2") - self.units("dAPF2"))
        out = m(self.vol("vCOMB1"), c1) + m(self.vol("vCOMB2"), c2) + m(self.vol("vCOMB3"), c3) + m(self.vol("vCOMB4"), c4)
        va1, va2 = self.vol("vAPF1"), self.vol("vAPF2")
        out -= m(va1, a1)
        self.put(self.units(f"m{sd}APF1"), out)
        out = m(out, va1) + a1
        out -= m(va2, a2)
        self.put(self.units(f"m{sd}APF2"), out)
        out = m(out, va2) + a2
        return sat(m(out, self.vlout if sd == "L" else self.vrout))

    def frame(self, left, right):
        for i, v in enumerate((left, right)):
            self.fin[i].insert(0, sat(v))
            self.fin[i].pop()
        right_turn = self.tick % 2
        sd, other = ("R", "L") if right_turn else ("L", "R")
        mixed = sat(sum(c * x for c, x in zip(FIR, self.fin[right_turn])) >> 15)
        made = self.side(sd, other, mixed)
        self.fout[right_turn].insert(0, made)
        self.fout[right_turn].pop()
        self.fout[1 - right_turn].insert(0, 0)
        self.fout[1 - right_turn].pop()
        wet = tuple(sat(sum(c * x for c, x in zip(FIR, self.fout[i])) >> 14) for i in range(2))
        if right_turn:
            self.addr = max(self.base, (self.addr + 2) & 0x7FFFE)
        self.tick += 1
        return wet


def stimulus(kind, count):
    seed = 7
    for n in range(count):
        if kind == "impulse_l":
            yield (0x4000 if n == 0 else 0, 0)
        elif kind == "impulse_r":
            yield (0, 0x4000 if n == 1 else 0)
        else:
            seed = (seed * 1103515245 + 12345) & 0xFFFFFFFF
            yield (s16((seed >> 8) & 0xFFFF), s16((seed >> 14) & 0xFFFF))


def run(case):
    name, mode, vl, vr, kind = case
    unit = Unit(mode, vl, vr)
    digest = 0xCBF29CE484222325
    first = -1
    wet = []
    for n, (left, right) in enumerate(stimulus(kind, FRAMES)):
        pair = unit.frame(left, right)
        wet.append(pair)
        if first < 0 and pair != (0, 0):
            first = n
        for value in pair:
            for byte in (value & 0xFF, (value >> 8) & 0xFF):
                digest = ((digest ^ byte) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    start = max(first, 0)
    return name, mode, vl, vr, kind, first, wet[start:start + HEAD_FRAMES], digest


def emit():
    lines = [
        "/* Generated by tools/pc/spu_reverb_ref.py (the Python reading of psx-spx's reverb); do not edit. Synthetic stimuli only. */",
        "#define RV_FRAMES %d" % FRAMES,
        "#define RV_HEAD %d" % HEAD_FRAMES,
        "enum { RV_IMPULSE_L, RV_IMPULSE_R, RV_NOISE };",
        "typedef struct ReverbVector {",
        "    const char *name;",
        "    u32 mode;",
        "    int vol_l, vol_r, stimulus, first;",
        "    int16_t head[RV_HEAD][2];",
        "    uint64_t digest;",
        "} ReverbVector;",
        "NATIVE_ONLY(ReverbVector);",
        "static const ReverbVector reverb_vectors[] = {",
    ]
    for name, mode, vl, vr, kind, first, head, digest in map(run, CASES):
        lines.append('    { "%s", %d, %d, %d, RV_%s, %d, {' % (name, mode, vl, vr, kind.upper(), first))
        for i in range(0, len(head), 8):
            lines.append("        " + " ".join("{%d,%d}," % p for p in head[i:i + 8]))
        lines.append("    }, 0x%016XULL }," % digest)
    lines.append("};")
    return "\n".join(lines) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--emit", action="store_true")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    text = emit()
    if args.check:
        same = HEADER.exists() and HEADER.read_text() == text
        print("spu_reverb_ref: %s" % ("MATCH" if same else "DIFF: run --emit > %s" % HEADER))
        return 0 if same else 1
    sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
