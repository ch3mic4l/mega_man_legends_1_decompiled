#!/usr/bin/env python3
"""A second reading of psx-spx's XA conversion to 44,100 Hz: the expected values of the resampler's selftests (D9 S15).

    .venv/bin/python tools/pc/xa_zigzag_ref.py impulse   # src/pc/selftest/xa_resample_test.c, the impulse vectors
    .venv/bin/python tools/pc/xa_zigzag_ref.py sink      # src/pc/selftest/audio_sink_test.c, the four sink vectors

Source: psx-spx, CDROM format chapter, "25-point Zigzag Interpolation" (Output37800Hz, ZigZagInterpolate, the table
Table1..Table7 by Index 1..29, kept below in the document's own layout: one tuple per Index row, Table1..Table7 across).
The C resampler (src/pc/cd/xa.c) is a separate reading of the same text and is not ported from this file, nor this from it.
The choices psx-spx leaves open are the C side's [A] items (src/pc/cd/xa.h; docs/pc-port.md, "XA into the sink"):
one ring per side and mono into both, each 18,900 Hz sample given twice, "/8000h" as a floor, rings zero, p 0, sixstep 6.
Synthetic signals only, no disc. Stdlib only. Exit 0.
"""
import sys

# psx-spx: "Table1, Table2, Table3, Table4, Table5, Table6, Table7  ;Index"
TABLE = (
    (      0,       0,       0,       0, -0x0001, +0x0002, -0x0005),  # 1
    (      0,       0,       0, -0x0001, +0x0003, -0x0008, +0x0011),  # 2
    (      0,       0, -0x0001, +0x0003, -0x0008, +0x0010, -0x0023),  # 3
    (      0, -0x0002, +0x0003, -0x0008, +0x0011, -0x0023, +0x0046),  # 4
    (      0,       0, -0x0002, +0x0006, -0x0010, +0x002B, -0x0017),  # 5
    (-0x0002, +0x0003, -0x0005, +0x0005, +0x000A, +0x001A, -0x0044),  # 6
    (+0x000A, -0x0013, +0x001F, -0x001B, +0x006B, -0x00EB, +0x015B),  # 7
    (-0x0022, +0x003C, -0x004A, +0x00A6, -0x016D, +0x027B, -0x0347),  # 8
    (+0x0041, -0x004B, +0x00B3, -0x01A8, +0x0350, -0x0548, +0x080E),  # 9
    (-0x0054, +0x00A2, -0x0192, +0x0372, -0x0623, +0x0AFA, -0x1249),  # 10
    (+0x0034, -0x00E3, +0x02B1, -0x05BF, +0x0BCD, -0x16FA, +0x3C07),  # 11
    (+0x0009, +0x0132, -0x039E, +0x09B8, -0x1780, +0x53E0, +0x53E0),  # 12
    (-0x010A, -0x0043, +0x04F8, -0x11B4, +0x6794, +0x3C07, -0x16FA),  # 13
    (+0x0400, -0x0267, -0x05A6, +0x74BB, +0x234C, -0x1249, +0x0AFA),  # 14
    (-0x0A78, +0x0C9D, +0x7939, +0x0C9D, -0x0A78, +0x080E, -0x0548),  # 15
    (+0x234C, +0x74BB, -0x05A6, -0x0267, +0x0400, -0x0347, +0x027B),  # 16
    (+0x6794, -0x11B4, +0x04F8, -0x0043, -0x010A, +0x015B, -0x00EB),  # 17
    (-0x1780, +0x09B8, -0x039E, +0x0132, +0x0009, -0x0044, +0x001A),  # 18
    (+0x0BCD, -0x05BF, +0x02B1, -0x00E3, +0x0034, -0x0017, +0x002B),  # 19
    (-0x0623, +0x0372, -0x0192, +0x00A2, -0x0054, +0x0046, -0x0023),  # 20
    (+0x0350, -0x01A8, +0x00B3, -0x004B, +0x0041, -0x0023, +0x0010),  # 21
    (-0x016D, +0x00A6, -0x004A, +0x003C, -0x0022, +0x0011, -0x0008),  # 22
    (+0x006B, -0x001B, +0x001F, -0x0013, +0x000A, -0x0005, +0x0002),  # 23
    (+0x000A, +0x0005, -0x0005, +0x0003, -0x0001,       0,       0),  # 24
    (-0x0010, +0x0006, -0x0002,       0,       0,       0,       0),  # 25
    (+0x0011, -0x0008, +0x0003, -0x0002, +0x0001,       0,       0),  # 26
    (-0x0008, +0x0003, -0x0001,       0,       0,       0,       0),  # 27
    (+0x0003, -0x0001,       0,       0,       0,       0,       0),  # 28
    (-0x0001,       0,       0,       0,       0,       0,       0),  # 29
)


class Zigzag:
    """Output37800Hz / ZigZagInterpolate for one side."""

    def __init__(self):
        self.ring = [0] * 32
        self.p = 0
        self.sixstep = 6

    def push(self, sample):
        """One 37,800 Hz sample in; returns the 44,100 Hz samples it completes (none or seven)."""
        self.ring[self.p & 0x1F] = sample
        self.p += 1
        self.sixstep -= 1
        if self.sixstep != 0:
            return []
        self.sixstep = 6
        out = []
        for x in range(7):
            total = 0
            for i in range(1, 30):
                total += (self.ring[(self.p - i) & 0x1F] * TABLE[i - 1][x]) >> 15   # Python >> is a floor
            out.append(max(-0x8000, min(0x7FFF, total)))
        return out


def convert(left, right, rate):
    """Stereo lists at 37,800 or 18,900 Hz -> 44,100 Hz (left, right) pairs."""
    zl, zr = Zigzag(), Zigzag()
    times = 1 if rate == 37800 else 2
    out = []
    for a, b in zip(left, right):
        for _ in range(times):
            out.extend(zip(zl.push(a), zr.push(b)))
    return out


def impulse():
    # 37,800 Hz stereo: left 16384 at frame 0, right -8192 at frame 1, 30 frames
    n = 30
    left = [16384 if k == 0 else 0 for k in range(n)]
    right = [-8192 if k == 1 else 0 for k in range(n)]
    out = convert(left, right, 37800)
    print("impulse 37800 stereo: %d frames" % len(out))
    print("  left  " + ", ".join(str(l) for l, _ in out))
    print("  right " + ", ".join(str(r) for _, r in out))
    # 18,900 Hz mono: 16384 at frame 0, 15 frames
    n = 15
    mono = [16384 if k == 0 else 0 for k in range(n)]
    out = convert(mono, mono, 18900)
    print("impulse 18900 mono: %d frames" % len(out))
    print("  both  " + ", ".join(str(l) for l, _ in out))
    assert all(l == r for l, r in out)


def t_left(k):
    return ((7 * k + 5 * (k >> 3)) & 15) - 8


def t_right(k):
    return ((11 * k + 3 * (k >> 2) + 6) & 15) - 8


def spu(x):
    """CD volume 7FFFh, then the main level 7FFEh: psx-spx's ">> 15" products, each clamped (src/pc/spu/mix.c)."""
    a = max(-0x8000, min(0x7FFF, (x * 0x7FFF) >> 15))
    return max(-0x8000, min(0x7FFF, (a * 0x7FFE) >> 15))


def fnv(values):
    h = 0x811C9DC5
    for v in values:
        u = v & 0xFFFF
        for byte in (u & 0xFF, u >> 8):
            h = ((h ^ byte) * 0x01000193) & 0xFFFFFFFF
    return h


CD_QUEUE = 18816  # the SPU's CD queue in frames (src/pc/spu/spu.h, PC_SPU_CD_FIFO_FRAMES; 4096 until m7-sndxadrop1)


def sink():
    # one sector, range 2 (shift 10, sample = t * 1024), filter 0: stereo 2016 frames, mono 4032 samples
    drain = 3 * 735
    for rate in (37800, 18900):
        for channels in (2, 1):
            if channels == 2:
                left = [t_left(k) * 1024 for k in range(2016)]
                right = [t_right(k) * 1024 for k in range(2016)]
            else:
                left = [t_left(k) * 1024 for k in range(4032)]
                right = left
            out = convert(left, right, rate)
            # CdMix 80h,0,80h,0 at 44,100 Hz: (x * 128) >> 7 = x
            played = [(spu(l), spu(r)) for l, r in out[:min(len(out), CD_QUEUE)]][:drain]
            flat = [v for pair in played for v in pair]
            print("sink %d %s: cd_in %d, dropped %d, frames 1000..1007 %s, fnv 0x%08X over %d frames" % (
                rate, "stereo" if channels == 2 else "mono", len(out), max(0, len(out) - CD_QUEUE),
                " ".join("%d/%d" % p for p in played[1000:1008]), fnv(flat), len(played)))


def main(argv):
    if len(argv) != 2 or argv[1] not in ("impulse", "sink"):
        print(__doc__.strip().splitlines()[2].strip(), file=sys.stderr)
        return 2
    impulse() if argv[1] == "impulse" else sink()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
