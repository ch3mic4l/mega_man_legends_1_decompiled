#!/usr/bin/env python3
"""D9 S20: the reverb work area, native (pc_game --spu-snaps) against recording R3 (Redux save states), docs/sound-d9-reverb.md,
"Work area: native against R3".

R3's snapshots hold the work area (7E0C0h..7FFFFh for Studio Small) but not the buffer address, and Redux's SPU time at a
snapshot is not its vblank's (consecutive vblanks advance the address by other amounts than the 367.5 steps a vblank holds), so
the comparison never aligns by vblank arithmetic. Each snapshot is read on its own:

1. Locate. The two all-pass writes of a step depend on work-area reads only, not on the input: for each of the 4,000 buffer
   positions, recompute the APF1/APF2 writes of both sides from the snapshot's cells. Only the newest few steps can match (in
   Studio Small every APF source cell is overwritten four steps later), so the newest position is the end of the one run of
   positions whose 4 cells all match. A position after it with 2 cells (one side) is a snapshot taken between the left and
   the right half of a pair.
2. Exactness. On the newest 3 steps: the 12 APF cells, and per side the IIR pair: the SAME and DIFF writes share the step's
   input, so an input that gives both written values must exist (a brute-force search around it). The DIFF write reads the
   other side's dDIFF (psx-spx). These depend on the core's rounding, so they test it bit for bit.
3. Level. The RMS of the whole area (signed 16-bit), native against Redux at the same game moment (Redux frame - OFFSET =
   native vblank, OFFSET measured on the jingle's start, docs/pc-port.md "Game-over jingle"). Judged over all pairs (their
   power), within LEVEL_DB; per pair only reported, as a snapshot's SPU time is not its vblank's.
4. Native self-check: the located position equals the buffer address pc_game wrote, and the L/R phase its frame parity. Where
   the area is quiet (before the jingle's first key on) several positions fit; the recorded one must be among them.

  reverb_area.py [--redux DIR] [--native DIR] [--offset N] [--require]

Reads build/pc/libsnd-reverb (R3) and build/pc/reverb-native (pc_game) by default. Absent data is a SKIP (exit 0); with
--require it is a FAIL (exit 1). Last line `reverb-area: PASS|FAIL|SKIP (...)`. Exit 0 pass/skip, 1 a failed check, 2 a setup
error. Figures only; the snapshots stay under build/.
"""
import argparse
import math
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import spu_reverb_ref as ref  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
RAM_BYTES = 0x80000
NEWEST_STEPS = 3
LEVEL_DB = 1.0          # the area's power over all pairs, native against Redux (the ruled RMS tolerance of the audio, 2026-11-10)


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def sat(x):
    return max(-0x8000, min(0x7FFF, x))


def m(a, b):
    return (a * b) >> 15


class Preset:
    """The registers of the type whose work area starts at mBASE (psx-spx's examples), in halfword units."""

    def __init__(self, mbase):
        size = RAM_BYTES - mbase * 8
        found = [t for t, (_, sz, _) in ref.EXAMPLES.items() if sz == size]
        if not found:
            raise ValueError(f"mBASE {mbase:#06x}: no known reverb type has a {size:#x}-byte work area")
        _, _, words = ref.EXAMPLES[found[0]]
        self.type = found[0]
        self.r = dict(zip(ref.NAMES, (int(w, 16) for w in words.split())))
        self.n = size // 2

    def u(self, name):
        return self.r[name] * 4

    def v(self, name):
        return s16(self.r[name])


def iir(inp, wall_src, prev, viir, vwall):
    """The core's IIR write before saturation (src/pc/spu/reverb.c, iir: the [R] rounding)."""
    return m(inp + m(wall_src, vwall), viir) + m(prev, 0x8000 - viir)


def apf_cells(mem, pr, p):
    """How many of the 4 APF writes (L APF1, L APF2, R APF1, R APF2) at position p the snapshot's cells reproduce."""
    n = pr.n
    g = lambda off: mem[(p + off) % n]  # noqa: E731
    hits = 0
    for sd in "LR":
        c = [g(pr.u(f"m{sd}COMB{k}")) for k in (1, 2, 3, 4)]
        a1 = g(pr.u(f"m{sd}APF1") - pr.u("dAPF1"))
        a2 = g(pr.u(f"m{sd}APF2") - pr.u("dAPF2"))
        out = sum(m(pr.v(f"vCOMB{k}"), c[k - 1]) for k in (1, 2, 3, 4))
        va1, va2 = pr.v("vAPF1"), pr.v("vAPF2")
        out -= m(va1, a1)
        hits += sat(out) == g(pr.u(f"m{sd}APF1"))
        out = m(out, va1) + a1
        out -= m(va2, a2)
        hits += sat(out) == g(pr.u(f"m{sd}APF2"))
    return hits


def side_apf(mem, pr, p, sd):
    """The 2 APF writes of one side at p (0..2)."""
    n = pr.n
    g = lambda off: mem[(p + off) % n]  # noqa: E731
    c = [g(pr.u(f"m{sd}COMB{k}")) for k in (1, 2, 3, 4)]
    a1 = g(pr.u(f"m{sd}APF1") - pr.u("dAPF1"))
    a2 = g(pr.u(f"m{sd}APF2") - pr.u("dAPF2"))
    out = sum(m(pr.v(f"vCOMB{k}"), c[k - 1]) for k in (1, 2, 3, 4)) - m(pr.v("vAPF1"), a1)
    hits = sat(out) == g(pr.u(f"m{sd}APF1"))
    out = m(out, pr.v("vAPF1")) + a1 - m(pr.v("vAPF2"), a2)
    return hits + (sat(out) == g(pr.u(f"m{sd}APF2")))


def iir_pair(mem, pr, p, sd, cross=True):
    """True when one input gives both the SAME and the DIFF write of side sd at p; None when a write is saturated."""
    n = pr.n
    other = "R" if sd == "L" else "L"
    g = lambda off: mem[(p + off) % n]  # noqa: E731
    viir, vwall = pr.v("vIIR"), pr.v("vWALL")
    ws, ps, ds = g(pr.u(f"m{sd}SAME")), g(pr.u(f"m{sd}SAME") - 1), g(pr.u(f"d{sd}SAME"))
    wd, pd, dd = g(pr.u(f"m{sd}DIFF")), g(pr.u(f"m{sd}DIFF") - 1), g(pr.u(f"d{other if cross else sd}DIFF"))
    if ws in (-0x8000, 0x7FFF) or wd in (-0x8000, 0x7FFF) or viir <= 0:
        return None
    # the input that gives the SAME write lies near (ws - prev*(1 - vIIR)) / vIIR - [d]*vWALL; search a window around it
    guess = (ws - m(ps, 0x8000 - viir)) * 0x8000 // viir - m(ds, vwall)
    return any(sat(iir(i, ds, ps, viir, vwall)) == ws and sat(iir(i, dd, pd, viir, vwall)) == wd
               for i in range(guess - 8, guess + 9))


def locate(mem, pr):
    """(newest full position, its run length, split: the next position has one side done), or the list of every run's end
    when there is not exactly one (a quiet area: small values fit at many positions)."""
    full = [apf_cells(mem, pr, p) for p in range(pr.n)]
    ends = [p for p in range(pr.n) if full[p] == 4 and full[(p + 1) % pr.n] != 4]
    if len(ends) != 1:
        return ends
    p = ends[0]
    run = 0
    while run < pr.n and full[(p - run) % pr.n] == 4:
        run += 1
    nxt = (p + 1) % pr.n
    split = full[nxt] == 2 and side_apf(mem, pr, nxt, "L") == 2
    return p, run, split


def read_area(path, pr):
    data = path.read_bytes()
    if len(data) != pr.n * 2:
        raise ValueError(f"{path}: {len(data)} bytes, the work area is {pr.n * 2}")
    return list(struct.unpack(f"<{pr.n}h", data))


def rms(mem):
    return math.sqrt(sum(x * x for x in mem) / len(mem))


def load_redux(d):
    """{frame: (mbase, path)} from libsnd.log's snap/snapram lines."""
    log = d / "libsnd.log"
    if not log.is_file():
        return None
    mb, files = {}, {}
    snap = re.compile(r"snap (\d+) .*mbase=(0x[0-9a-f]+)$")
    snapram = re.compile(r"snapram (\d+) (0x[0-9a-f]+)-(0x[0-9a-f]+) file=(spuram-\d+\.bin)$")
    with log.open() as f:
        for line in f:
            if line.startswith("snap ") and (k := snap.match(line.rstrip())):
                mb[int(k[1])] = int(k[2], 16)
            elif line.startswith("snapram ") and (k := snapram.match(line.rstrip())):
                files[int(k[1])] = (int(k[2], 16), d / k[4])
    out = {}
    for fr, (lo, path) in files.items():
        if fr in mb and lo == mb[fr] * 8:
            out[fr] = (mb[fr], path)
    return out


def load_native(d):
    """{vblank: (mbase, path, cur, frame)} from snaps.txt."""
    idx = d / "snaps.txt"
    if not idx.is_file():
        return None
    out = {}
    pat = re.compile(r"snap (\d+) base=(0x[0-9a-f]+) cur=(0x[0-9a-f]+) frame=(\d+) .*mbase=(0x[0-9a-f]+)$")
    for line in idx.read_text().splitlines():
        k = pat.match(line)
        if k:
            out[int(k[1])] = (int(k[5], 16), d / f"spuram-{k[1]}.bin", int(k[3], 16), int(k[4]))
    return out


def examine(mem, pr):
    """The figures of one snapshot: position, run, split, APF cells exact/checked, IIR pairs fitting/checked, same-side fits."""
    loc = locate(mem, pr)
    if isinstance(loc, list):
        return {"located": False, "ends": loc, "rms": rms(mem)}
    p, run, split = loc
    apf_ok = apf_n = iir_ok = iir_n = same_side = 0
    for s in range(NEWEST_STEPS):
        q = (p - s) % pr.n
        apf_ok += apf_cells(mem, pr, q)
        apf_n += 4
        for sd in "LR":
            fit = iir_pair(mem, pr, q, sd)
            if fit is not None:
                iir_ok += fit
                iir_n += 1
                same_side += bool(iir_pair(mem, pr, q, sd, cross=False))
    return {"located": True, "pos": p, "run": run, "split": split, "apf": (apf_ok, apf_n), "iir": (iir_ok, iir_n),
            "same_side": same_side, "rms": rms(mem)}


def summarize(name, rows, ambiguous_ok=False):
    """Print one side's figures; True when every snapshot is located (or, natively, ambiguous only where the area is quiet and
    the recorded position is among the fits: checked by the caller) and every checked cell is exact."""
    located = [r for r in rows.values() if r["located"]]
    apf = [sum(r["apf"][i] for r in located) for i in (0, 1)]
    iirs = [sum(r["iir"][i] for r in located) for i in (0, 1)]
    same = sum(r["same_side"] for r in located)
    split = sum(r["split"] for r in located)
    print(f"{name}: {len(rows)} snapshots, {len(located)} located (runs {sorted({r['run'] for r in located})}, "
          f"{split} between L and R); APF cells {apf[0]}/{apf[1]} exact; IIR pairs {iirs[0]}/{iirs[1]} fit "
          f"(same-side DIFF read {same}/{iirs[1]})")
    return (ambiguous_ok or len(located) == len(rows)) and apf[0] == apf[1] and iirs[0] == iirs[1]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--redux", type=Path, default=ROOT / "build/pc/libsnd-reverb")
    ap.add_argument("--native", type=Path, default=ROOT / "build/pc/reverb-native")
    ap.add_argument("--offset", type=int, default=1210, help="Redux frame - native vblank at the same game moment")
    ap.add_argument("--require", action="store_true", help="absent data fails instead of skipping")
    a = ap.parse_args(argv)
    try:
        redux = load_redux(a.redux)
        native = load_native(a.native)
    except OSError as e:
        print(f"reverb-area: setup error: {e}")
        return 2
    missing = [n for n, v in (("R3 (" + str(a.redux) + ")", redux), ("native (" + str(a.native) + ")", native)) if not v]
    if missing:
        word = "FAIL" if a.require else "SKIP"
        print(f"reverb-area: {word} (no snapshots: {', '.join(missing)}; R3: the m7-sndphase1 command, docs/sound-d9-reverb.md; "
              f"native: pc_game --spu-snaps)")
        return 1 if a.require else 0
    ok = True
    try:
        rx = {fr: examine(read_area(path, Preset(mb)), Preset(mb)) for fr, (mb, path) in sorted(redux.items())}
        nv = {}
        for vb, (mb, path, cur, frame) in sorted(native.items()):
            pr = Preset(mb)
            row = examine(read_area(path, pr), pr)
            idx = (cur - mb * 8) // 2
            # frame odd: the left half at cur is done; even: the last pair is at cur - 1 (the address moved after its right half)
            row["recorded"] = ((idx - 1) % pr.n, frame % 2 == 1)
            nv[vb] = row
    except ValueError as e:
        print(f"reverb-area: setup error: {e}")
        return 2
    ok &= summarize("R3", rx)
    ok &= summarize("native", nv, ambiguous_ok=True)
    located = [vb for vb, r in nv.items() if r["located"]]
    agree = [vb for vb in located if (nv[vb]["pos"], nv[vb]["split"]) == nv[vb]["recorded"]]
    amb = [vb for vb, r in nv.items() if not r["located"]]
    amb_in = [vb for vb in amb if nv[vb]["recorded"][0] in nv[vb]["ends"]]
    print(f"native: located position and L/R phase equal pc_game's buffer address and frame parity in {len(agree)}/{len(located)}; "
          f"{len(amb)} ambiguous (vblanks {min(amb) if amb else '-'}..{max(amb) if amb else '-'}, a quiet area; the recorded "
          f"position among the fits in {len(amb_in)}/{len(amb)})")
    ok &= len(agree) == len(located) and len(amb_in) == len(amb)
    steps = sorted({(nv[v]["pos"] - nv[v - 1]["pos"]) % Preset(native[v][0]).n for v in nv if v - 1 in nv and nv[v]["located"]
                    and nv[v - 1]["located"]})
    rsteps = {}
    for fr in rx:
        if fr - 1 in rx and rx[fr]["located"] and rx[fr - 1]["located"]:
            d = (rx[fr]["pos"] - rx[fr - 1]["pos"]) % Preset(redux[fr][0]).n
            rsteps[d] = rsteps.get(d, 0) + 1
    print(f"position step per vblank: native {steps}; R3 (mod the area) {dict(sorted(rsteps.items()))}")
    pairs = [(fr, fr - a.offset) for fr in rx if fr - a.offset in nv]
    if pairs:
        diffs = [20 * math.log10(nv[v]["rms"] / rx[fr]["rms"]) for fr, v in pairs]
        power = 10 * math.log10(sum(nv[v]["rms"] ** 2 for _, v in pairs) / sum(rx[fr]["rms"] ** 2 for fr, _ in pairs))
        print(f"level (area RMS, native - R3, offset {a.offset}): {len(pairs)} pairs; over all of them {power:+.2f} dB (judged, "
              f"+-{LEVEL_DB:g} dB); per pair {min(diffs):+.2f}..{max(diffs):+.2f} dB, {sum(abs(d) <= 3 for d in diffs)}/{len(pairs)} "
              f"within +-3 dB (reported only: a snapshot's SPU time is not its vblank's)")
        ok &= abs(power) <= LEVEL_DB
    else:
        print(f"level: no R3 frame has a native vblank at offset {a.offset}")
        ok = False
    print(f"reverb-area: {'PASS' if ok else 'FAIL'} ({len(rx)} R3 and {len(nv)} native snapshots, {len(pairs)} level pairs)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
