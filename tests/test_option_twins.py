"""tools/pc/option_twins.py (`optionpairs.py --twins`): the same run several times, compared pass by pass and picture by picture (m7-fin20c1a)."""
import re
import struct
import sys
from pathlib import Path
from types import SimpleNamespace
import zlib

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import option_twins as ot  # noqa: E402
import optionpairs as op  # noqa: E402

W, H = 4, 3
PLAIN = bytes(range(W * H * 4))


def one(n, **off):
    return {"pass": str(n), "vblank": str(2 * n), "cd": "1", "since": str(n), "ram": "aa", "pictures": "p0", **off}


class Runs:
    """Recorded runs in place of the game: `made` {(row number, k): (passes, end hash, findings)}, with their watched pictures and memory in files."""

    def __init__(self, folder, made, watch=None, moment=None):
        self.keep, self.work, self.watch, self.bytes, self.asked = folder / "out", folder, watch, moment, []
        self.made, self.folder, self.pool = made, folder, SimpleNamespace(shutdown=lambda: None)

    def start(self, row, name, again=False):
        self.asked.append((row["r"], again or 1))

    def get(self, row, name, again=False):
        assert (row["r"], again or 1) in self.asked
        passes, end, found = self.made[row["r"], again or 1]
        return {"passes": passes, "end": {"hash": end}, "found": found, "record": self.folder / f"{row['r']}-{again or 1}.rec"}


SAME = ([one(1), one(2), one(3)], "e0", [])


def twins(tmp_path, capsys, made, **more):
    runs = Runs(tmp_path, made, **more)
    code = ot.compare(runs, [{"r": r} for r in sorted({r for r, _ in made})], ["route"], max(k for _, k in made))
    return code, capsys.readouterr().out


def test_twins_that_are_the_same_pass(tmp_path, capsys):
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME, (2, 1): SAME, (2, 2): SAME})
    assert code == 0 and "state: 1 outcomes in 4 runs: 1.1=A 1.2=A 2.1=A 2.2=A" in out and "2.2=A (A: e0)" in out and "twins: PASS: 2 rows, 2 runs of each on 1 routes, 0 findings" in out


@pytest.mark.parametrize("fault,says", [
    ("state", "state B (1.2) against A (1.1): first pass 2 (vblank 4, cd:1+2): ram aa -> bb; the state differs at passes 2-2"),
    ("pictures", "pictures B (1.2) against A (1.1): first pass 3 (vblank 6, cd:1+3): pictures p0 -> p1"),
    ("short", "state B (1.2) against A (1.1): first 3 passes and 2"), ("finding", "1.2: exit status 3"), ("no record", "1.2: GAP: the run has no record")])
def test_one_twin_that_differs_is_found(tmp_path, capsys, fault, says):
    bad = {"state": ([one(1), one(2, ram="bb"), one(3)], "e0", []), "pictures": ([one(1), one(2), one(3, pictures="p1")], "e1", []),
           "short": (SAME[0][:2], "e0", []), "finding": (*SAME[:2], ["exit status 3"]), "no record": (None, None, [])}[fault]
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): bad, (1, 3): SAME})
    assert code == 1 and says in out and "twins: FAIL" in out, out


def test_two_rows_that_differ_from_each_other_only_are_no_finding(tmp_path, capsys):
    """The question is whether ONE row has several outcomes; what an option changes is optionpairs.py's own judgement."""
    other = ([one(1), one(2, ram="bb"), one(3)], "e1", [])
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME, (2, 1): other, (2, 2): other})
    assert code == 0 and "state: 2 outcomes in 4 runs: 1.1=A 1.2=A 2.1=B 2.2=B" in out


def pictures(folder, stem, lines, raw):
    (folder / f"{stem}.rec.watch").write_text("".join(f"{n} 1 {W} {H} {h}\n" for n, h in lines))
    for n, data in raw.items():
        (folder / f"{stem}.rec.{n}.rgba").write_bytes(data)


def test_watched_pictures_are_compared_one_by_one_and_pixel_by_pixel(tmp_path, capsys):
    off = bytearray(PLAIN)
    off[(1 * W + 2) * 4] += 3       # x 2 y 1, red
    off[(2 * W + 1) * 4 + 1] += 1   # x 1 y 2, green
    pictures(tmp_path, "1-1", [(5, "0" * 16), (6, "1" * 16)], {6: PLAIN})
    pictures(tmp_path, "1-2", [(5, "0" * 16), (6, "2" * 16)], {6: bytes(off)})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-6:6-6")
    assert code == 1 and "pictures 5-6 of 2 runs: 1 are not the same in all of them: 6" in out, out
    assert f"picture 6: B against A: 2 of {W * H} pixels, a channel by 3 at most, in x 1..2 y 1..2" in out, out
    data = (tmp_path / "out/route-6-B.png").read_bytes()
    assert struct.unpack(">II", data[16:24]) == (W, H)
    idat = data[data.index(b"IDAT") + 4:data.index(b"IEND") - 8]
    assert zlib.decompress(idat) == b"".join(b"\0" + off[y * W * 4:(y + 1) * W * 4] for y in range(H))
    assert sorted(p.name for p in (tmp_path / "out").iterdir()) == ["route-6-A.png", "route-6-B.png"]


@pytest.mark.parametrize("second,says", [
    (None, "1.2: the watched pictures cannot be read"), ([(5, "0" * 16)], "1.2: 1 of the pictures 5-6 were not seen, first 6"),
    ([(5, "0" * 16), (5, "0" * 16), (6, "1" * 16)], "one twice"), ([(5, "xyz"), (6, "1" * 16)], "not a line of a watched picture")])
def test_a_watched_picture_that_is_missing_or_unreadable_is_a_gap(tmp_path, capsys, second, says):
    pictures(tmp_path, "1-1", [(5, "0" * 16), (6, "1" * 16)], {6: PLAIN})
    if second is not None:
        pictures(tmp_path, "1-2", second, {6: PLAIN})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-6:6-6")
    assert code == 1 and "GAP" in out and says in out, out


def test_disjoint_second_watch_range_is_compared_and_cannot_pass_unseen(tmp_path, capsys):
    """Planted fault: picture 9 differs in the second range while picture 5 agrees in the first (--watch 5-5:9-9)."""
    off = bytearray(PLAIN)
    off[0] ^= 1
    pictures(tmp_path, "1-1", [(5, "0" * 16), (9, "1" * 16)], {9: PLAIN})
    pictures(tmp_path, "1-2", [(5, "0" * 16), (9, "2" * 16)], {9: bytes(off)})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-5:9-9")
    assert code == 1 and "pictures 5-5 and 9-9 of 2 runs: 1 are not the same in all of them: 9" in out, out
    assert f"picture 9: B against A: 1 of {W * H} pixels, a channel by 1 at most, in x 0..0 y 0..0" in out, out


def test_disjoint_second_watch_range_passes_when_both_ranges_agree(tmp_path, capsys):
    pictures(tmp_path, "1-1", [(5, "0" * 16), (9, "1" * 16)], {9: PLAIN})
    pictures(tmp_path, "1-2", [(5, "0" * 16), (9, "1" * 16)], {9: PLAIN})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-5:9-9")
    assert code == 0 and "pictures 5-5 and 9-9 of 2 runs: 0 are not the same in all of them" in out, out


def test_overlapping_watch_ranges_compare_union_and_flag_raw_only_tail(tmp_path, capsys):
    """Overlapping ranges 5-7:6-8: 5-7 agree, 8 (only in second range) differs."""
    off = bytearray(PLAIN)
    off[4] ^= 2
    pictures(tmp_path, "1-1", [(5, "0" * 16), (6, "1" * 16), (7, "2" * 16), (8, "3" * 16)], {6: PLAIN, 7: PLAIN, 8: PLAIN})
    pictures(tmp_path, "1-2", [(5, "0" * 16), (6, "1" * 16), (7, "2" * 16), (8, "4" * 16)], {6: PLAIN, 7: PLAIN, 8: bytes(off)})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-7:6-8")
    assert code == 1 and "pictures 5-7 and 6-8 of 2 runs: 1 are not the same in all of them: 8" in out, out
    assert f"picture 8: B against A: 1 of {W * H} pixels, a channel by 2 at most, in x 1..1 y 0..0" in out, out


def test_missing_picture_in_second_watch_range_is_a_gap(tmp_path, capsys):
    """Planted fault: picture 9 omitted from 1.2's .watch under --watch 5-5:9-9."""
    pictures(tmp_path, "1-1", [(5, "0" * 16), (9, "1" * 16)], {9: PLAIN})
    pictures(tmp_path, "1-2", [(5, "0" * 16)], {})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-5:9-9")
    assert code == 1 and "GAP: 1.2: 1 of the pictures 5-5 and 9-9 were not seen, first 9" in out, out


@pytest.mark.parametrize("fault,says", [
    ("missing_raw", "GAP: 1.2: raw picture 9 cannot be read"),
    ("truncated_raw", f"GAP: 1.2: raw picture 9 has {len(PLAIN) - 1} bytes, want {len(PLAIN)}"),
    ("pixel_only_diff", f"picture 9: B against A: 1 of {W * H} pixels"),
])
def test_raw_picture_faults_in_second_range_are_refused(tmp_path, capsys, fault, says):
    """Planted faults in .9.rgba while .watch hashes agree on both sides."""
    pictures(tmp_path, "1-1", [(5, "0" * 16), (9, "1" * 16)], {9: PLAIN})
    raw2 = {}
    if fault == "truncated_raw":
        raw2 = {9: PLAIN[:-1]}
    elif fault == "pixel_only_diff":
        off = bytearray(PLAIN)
        off[0] ^= 1
        raw2 = {9: bytes(off)}
    pictures(tmp_path, "1-2", [(5, "0" * 16), (9, "1" * 16)], raw2)
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-5:9-9")
    assert code == 1 and says in out, out


def test_zero_dimension_watch_line_and_single_run_are_refused(tmp_path, capsys):
    (tmp_path / "1-1.rec.watch").write_text(f"5 1 0 {H} {'0' * 16}\n")
    pictures(tmp_path, "1-2", [(5, "0" * 16)], {5: PLAIN})
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, watch="5-5:5-5")
    assert code == 1 and "GAP: 1.1: the watched pictures cannot be read" in out, out
    code2 = ot.watch("route", [("1.1", tmp_path / "1-2.rec")], 5, 5, tmp_path / "out", 5, 5)
    assert code2 == 1 and "need at least 2 runs" in capsys.readouterr().out


def test_the_bytes_of_the_memory_that_differ_are_named(tmp_path, capsys):
    other = ([one(1), one(2, ram="bb"), one(3)], "e0", [])
    (tmp_path / "1-1.rec.ram").write_bytes(bytes(64))
    (tmp_path / "1-2.rec.ram").write_bytes(bytes(17) + b"\x07" + bytes(46))
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): other}, moment="cd:1+2")
    assert code == 1 and "memory of B (1.2) against A (1.1): 1 bytes differ: 0x80000011 00 -> 07" in out, out
    (tmp_path / "1-2.rec.ram").unlink()
    code, out = twins(tmp_path, capsys, {(1, 1): SAME, (1, 2): SAME}, moment="cd:1+2")
    assert code == 1 and "GAP: 1.2: no memory at that moment" in out, out


@pytest.mark.parametrize("args", [["--twins", "1", "--only", ""], ["--twins", "2"], ["--until", "5"], ["--watch", "1-2:1-2"], ["--bytes", "cd:1+2"],
                                  ["--twins", "2", "--only", "", "--watch", "1-2"], ["--twins", "2", "--only", "", "--watch", "6-5:5-5"],
                                  ["--twins", "2", "--only", "", "--watch", "5-6:6-5"], ["--twins", "2", "--only", "", "--bytes", "12"]])
def test_a_question_that_is_none_is_refused(capsys, args):
    assert op.main(args) == 2 and re.search(r"setup error: --(twins|watch|bytes): (want|FROM must not exceed TO)", capsys.readouterr().err)
