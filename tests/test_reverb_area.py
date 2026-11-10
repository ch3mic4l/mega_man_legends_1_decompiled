"""tools/pc/reverb_area.py (D9 S20) on synthetic work areas made by tools/pc/spu_reverb_ref.py: no game data."""
import importlib.util
import random
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
SPEC = importlib.util.spec_from_file_location("reverb_area", ROOT / "tools/pc/reverb_area.py")
ra = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ra)
import spu_reverb_ref as ref  # noqa: E402

MBASE = 0xFC18          # Studio Small


def area(frames, seed):
    """A Studio Small unit after `frames` frames of noise: (the work area as halfwords, buffer index, frames run)."""
    rng = random.Random(seed)
    unit = ref.Unit(2, 0x4080, 0x4080)
    for _ in range(frames):
        unit.frame(rng.randint(-0x3000, 0x3000), rng.randint(-0x3000, 0x3000))
    base = MBASE * 8
    mem = [unit.mem.get(base + 2 * i, 0) for i in range((0x80000 - base) // 2)]
    return mem, (unit.addr - base) // 2, unit.tick


def write_native(d, snaps):
    lines = []
    for vb, (mem, idx, frames) in snaps.items():
        (d / f"spuram-{vb}.bin").write_bytes(struct.pack(f"<{len(mem)}h", *mem))
        lines.append(f"snap {vb} base=0x{MBASE * 8:05x} cur=0x{MBASE * 8 + 2 * idx:05x} frame={frames} vlout=0x4080 vrout=0x4080 "
                     f"eon=0x007fff spucnt=0x0080 mbase=0x{MBASE:04x}")
    (d / "snaps.txt").write_text("\n".join(lines) + "\n")


def write_redux(d, snaps):
    lines = []
    for fr, (mem, _, _) in snaps.items():
        (d / f"spuram-{fr}.bin").write_bytes(struct.pack(f"<{len(mem)}h", *mem))
        lines.append(f"snap {fr} endx=0x0 ctrl=0xc081 stat=0x0 vlout=0x4080 vrout=0x4080 eon=0x7fff mbase=0x{MBASE:04x}")
        lines.append(f"snapram {fr} 0x{MBASE * 8:x}-0x80000 file=spuram-{fr}.bin")
    (d / "libsnd.log").write_text("\n".join(lines) + "\n")


def test_locates_the_reference_units_address_and_phase():
    pr = ra.Preset(MBASE)
    for frames in (6000, 6001):
        mem, idx, ticks = area(frames, frames)
        p, run, split = ra.locate(mem, pr)
        assert (p, split) == ((idx - 1) % pr.n, ticks % 2 == 1)
        assert 3 <= run <= 4
        row = ra.examine(mem, pr)
        assert row["apf"][0] == row["apf"][1] == 12
        assert row["iir"][0] == row["iir"][1] > 0
        assert row["same_side"] < row["iir"][1]


def test_the_old_single_floor_iir_does_not_fit(monkeypatch):
    mem, _, _ = area(6000, 3)
    pr = ra.Preset(MBASE)
    monkeypatch.setattr(ra, "iir", lambda i, d, p, viir, vwall: ra.m(i + ra.m(d, vwall) - p, viir) + p)
    row = ra.examine(mem, pr)
    assert row["iir"][0] < row["iir"][1]


def test_pass_fail_and_skip(tmp_path):
    rx, nv = tmp_path / "rx", tmp_path / "nv"
    rx.mkdir()
    nv.mkdir()
    snaps = {100 + k: area(5000 + 735 * k, k) for k in range(3)}
    write_native(nv, snaps)
    write_redux(rx, {fr + 10: v for fr, v in snaps.items()})
    args = ["--redux", str(rx), "--native", str(nv), "--offset", "10"]
    assert ra.main(args) == 0
    mem, idx, frames = snaps[101]
    mem = list(mem)
    mem[(idx - 1 + ra.Preset(MBASE).u("mLAPF1")) % len(mem)] ^= 1      # one APF cell of the newest step
    write_native(nv, {**snaps, 101: (mem, idx, frames)})
    assert ra.main(args) == 1
    assert ra.main(["--redux", str(tmp_path / "none"), "--native", str(nv)]) == 0
    assert ra.main(["--redux", str(tmp_path / "none"), "--native", str(nv), "--require"]) == 1
