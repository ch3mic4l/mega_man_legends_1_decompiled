"""tools/pc/card_image_check.py (`make pc-card-image`, docs/pc-card.md "T6: images across"): the card changes of the negative controls, the HLE's output parser, the
judges on synthetic facts (every wrong listing, size, hash and ERROR event is a problem), the confined output, and, when build/pc/pc_cardtest and the retained
`xout`/`xin*` captures exist, the real tool (PASS, and the six negative controls fail). Redux is never run. No card bytes: names, sizes and hashes only.
Run with `--basetemp` outside the repository."""
import os
import shutil
import subprocess
import tempfile
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import card_image_check as ci  # noqa: E402
BLOCK = 0x2000
import mcd_inspect  # noqa: E402
import mcd_ref  # noqa: E402
from cd_check import SetupError  # noqa: E402

PROGRAM = ROOT / "build/pc/pc_cardtest"
CAPS = ROOT / "build/pc/libcard"
needs_real = pytest.mark.skipif(not PROGRAM.is_file() or not all((CAPS / f"{v}.log").is_file() for v in ("xout", "xin", "xinbadsum", "xinbadsize")),
                                reason="build/pc/pc_cardtest or the xout/xin captures are missing (redux_libcard.py --variant xout xin xinbadsum xinbadsize)")

FILES = [("DASH00", 1, 0x1F00)]


def card_with(files):
    """A formatted card holding `files` ([(name, blocks, n)]) with the formula data, built from mcd_inspect's pieces."""
    img = bytearray(mcd_inspect.build_formatted())
    first = 1
    for i, (nm, blocks, n) in enumerate(files):
        mcd_inspect.put_file(img, first, blocks, ci.TITLE + nm, 0)
        img[first * BLOCK:(first + blocks) * BLOCK] = mcd_inspect.pattern_k(0, blocks * BLOCK)      # the formula over the whole file
        first += blocks
    return bytes(img)


def test_expected_names_sizes_and_hashes():
    e = ci.expected(FILES + [("STL00", 2, 0x4000)])
    assert e[1][:3] == ("BASLUS-00603-STL00", 0x4000, 0x4000)
    e = ci.expected(FILES)
    assert [(a, b, c) for a, b, c, _h in e] == [("BASLUS-00603-DASH00", 0x2000, 0x1F00)]
    assert e[0][3] == mcd_inspect.fnv1a(mcd_inspect.pattern_k(0, 0x1F00))


def test_change_sum_flips_one_bit_of_the_checksum_byte_only():
    img = mcd_inspect.build_formatted()
    c = ci.change_sum(img, 2)
    diff = [i for i in range(len(img)) if img[i] != c[i]]
    assert diff == [2 * 128 + 127] and img[diff[0]] ^ c[diff[0]] == 1
    assert not mcd_ref.Card(c).sum_ok(2) and mcd_ref.Card(img).sum_ok(2)


def test_change_size_sets_the_size_and_keeps_the_frame_checksum_right():
    img = card_with(FILES)
    c = ci.change_size(img, 1, 0x6000)
    f = c[128:256]
    assert int.from_bytes(f[4:8], "little") == 0x6000
    assert f[127] == mcd_inspect.xor_sum(f[:127])
    assert mcd_ref.Card(c).sum_ok(1)
    assert {i // 128 for i in range(len(img)) if img[i] != c[i]} == {1}


def test_the_reference_accepts_a_good_card_and_names_each_defect():
    want = ci.expected(FILES)
    img = bytearray(card_with(FILES))
    assert ci.reference_problems(bytes(img), want)[0] == []
    # a wrong checksum
    pr, _ = ci.reference_problems(ci.change_sum(bytes(img), 1), want)
    assert any("checksum of frame 1" in p for p in pr)
    # a size the listing does not have
    pr, _ = ci.reference_problems(ci.change_size(bytes(img), 1, 0x4000), want)
    assert any("lists" in p for p in pr)
    # an unformatted card
    pr, _ = ci.reference_problems(mcd_inspect.build_unformatted(), want)
    assert pr == ["the reference: the card is not formatted"]


FILES2 = [("DASH00", 1, 0x1F00), ("DASH01", 1, 0x1F00), ("STL00", 2, 0x4000)]


def test_the_reference_shows_exactly_the_expected_defect():
    want = ci.expected(FILES2)
    good = card_with(FILES2)
    for d in (ci.Defect("sum", 1, 1), ci.Defect("size", 1, 1)):
        bad = ci.apply_defect(good, FILES2, d)
        assert ci.reference_problems(bad, want, d)[0] == []                  # exactly the defect
        assert ci.reference_problems(bad, want)[0] != []                     # and not the good card
        assert ci.reference_problems(good, want, d)[0] != []                 # the good card does not show it
    # the wrong defect: a changed size when a checksum was expected
    assert ci.reference_problems(ci.apply_defect(good, FILES2, ci.Defect("size", 1, 1)), want, ci.Defect("sum", 1, 1))[0] != []


def test_s32_reads_a_failure_sentinel_in_its_width():
    assert ci.s32(0xFFFFFFFF) == -1 and ci.s32(0xFFFFFFFE) == -2 and ci.s32(2) == 2 and ci.s32(0x1F00) == 0x1F00


HLE_TEXT = """card-image read
slot 1 present
slot 2 none
slot 1 ready ret=1
slot 1 listed 2
slot 1 file BASLUS-00603-DASH00 size 8192
slot 1 file BASLUS-00603-STL00 size 16384
slot 1 read DASH00 n=7936 open=2 ret=7936 fnv=0000ABCD
slot 1 read STL00 n=16384 open=2 ret=16384 fnv=00001234
events error=0
done
"""


def test_parse_hle():
    r = ci.parse_hle(HLE_TEXT)
    assert r["slots"] == {1: "present", 2: "none"} and r["done"] and r["error"] == 0 and r["ready"] == {1: 1}
    assert r["listed"][1] == [("BASLUS-00603-DASH00", 8192), ("BASLUS-00603-STL00", 16384)]
    assert r["reads"][(1, "STL00")] == (16384, 2, 16384, 0x1234)
    assert ci.parse_hle("slot 1 read X n=5 open=-1 ret=skipped fnv=00000000\n")["reads"][(1, "X")] == (5, -1, None, 0)
    w = ci.parse_hle("slot 1 write DASH00 blocks=1 n=7936 ret=7936\nslot 2 format ret=1\n")
    assert w["writes"][(1, "DASH00")] == (7936, 7936) and w["formats"] == {2: 1}


def want_for(h0=0xABCD, h1=0x1234):
    return {1: [("BASLUS-00603-DASH00", 8192, 7936, h0), ("BASLUS-00603-STL00", 16384, 16384, h1)]}


def test_hle_read_problems_good_and_every_defect():
    r = ci.parse_hle(HLE_TEXT)
    assert ci.hle_read_problems(r, want_for(), "t") == []
    assert any("read of STL00" in p for p in ci.hle_read_problems(r, want_for(h1=0x1235), "t"))
    assert any("listed" in p for p in ci.hle_read_problems(r, {1: want_for()[1][:1]}, "t"))
    bad = ci.parse_hle(HLE_TEXT.replace("error=0", "error=2"))
    assert any("ERROR event" in p for p in ci.hle_read_problems(bad, want_for(), "t"))
    unfinished = ci.parse_hle(HLE_TEXT.replace("done\n", ""))
    assert any("did not finish" in p for p in ci.hle_read_problems(unfinished, want_for(), "t"))
    short = ci.parse_hle(HLE_TEXT.replace("ret=7936", "ret=-1"))
    assert any("read of DASH00" in p for p in ci.hle_read_problems(short, want_for(), "t"))
    # a read that returns another length with the right bytes, a failed ready, an absent slot
    assert any("read of DASH00" in p for p in ci.hle_read_problems(ci.parse_hle(HLE_TEXT.replace("ret=7936", "ret=7935")), want_for(), "t"))
    assert any("ready returned 0" in p for p in ci.hle_read_problems(ci.parse_hle(HLE_TEXT.replace("ready ret=1", "ready ret=0")), want_for(), "t"))
    assert any("not present" in p for p in ci.hle_read_problems(ci.parse_hle(HLE_TEXT.replace("slot 1 present", "slot 1 none")), want_for(), "t"))


HLE_WRITE = """card-image write
slot 1 present
slot 2 present
slot 1 ready ret=1
slot 2 ready ret=1
slot 1 write DASH00 blocks=1 n=7936 ret=7936
slot 2 format ret=1
slot 1 listed 1
slot 1 file BASLUS-00603-DASH00 size 8192
slot 2 listed 0
events error=0
done
"""


def test_the_hle_writers_returns_are_judged():
    listing = {1: [("BASLUS-00603-DASH00", 8192)], 2: []}
    args = ([(1, "DASH00", 7936)], [2], listing)
    assert ci.hle_write_problems(ci.parse_hle(HLE_WRITE), *args, "t") == []
    assert any("write of DASH00" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE.replace("ret=7936", "ret=-1")), *args, "t"))
    assert any("write of DASH00" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE.replace("ret=7936", "ret=100")), *args, "t"))
    assert any("format returned 0" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE.replace("format ret=1", "format ret=0")), *args, "t"))
    assert any("ready returned 0" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE.replace("slot 2 ready ret=1", "slot 2 ready ret=0")), *args, "t"))
    assert any("listed" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE), [(1, "DASH00", 7936)], [2], {1: [], 2: []}, "t"))
    assert any("ERROR event" in p for p in ci.hle_write_problems(ci.parse_hle(HLE_WRITE.replace("error=0", "error=1")), *args, "t"))


def facts(**kw):
    f = {"listed": {1: [("BASLUS-00603-DASH00", 8192), ("BASLUS-00603-STL00", 16384)]}, "reads": {(1, 0): (7936, 0xABCD), (1, 1): (16384, 0x1234)},
         "read_rets": {(1, 0): 7936, (1, 1): 16384}, "open_rets": {(1, 0): 2, (1, 1): 2},
         "ready": {1: [("r1-info", 1), ("r1-load", 1)]}, "saves": {}, "formats": [], "errors": 0, "cards": {}}
    f.update(kw)
    return f


def test_redux_problems_good_and_every_defect():
    assert ci.redux_problems(facts(), want_for(), "t") == []
    assert any("ERROR event" in p for p in ci.redux_problems(facts(errors=1), want_for(), "t"))
    assert any("listing" in p for p in ci.redux_problems(facts(listed={1: []}), want_for(), "t"))
    assert any("read of slot 1 file BASLUS-00603-STL00" in p for p in ci.redux_problems(facts(reads={(1, 0): (7936, 0xABCD)}), want_for(), "t"))
    assert any("open for reading" in p for p in ci.redux_problems(facts(open_rets={(1, 0): 2, (1, 1): -1}), want_for(), "t"))


@pytest.mark.parametrize("what, kw", [
    ("every open FFFFFFFF", dict(open_rets={(1, 0): ci.s32(0xFFFFFFFF), (1, 1): ci.s32(0xFFFFFFFF)})),
    ("every read FFFFFFFF with the right hashes", dict(read_rets={(1, 0): ci.s32(0xFFFFFFFF), (1, 1): ci.s32(0xFFFFFFFF)})),
    ("a read that returns a short length", dict(read_rets={(1, 0): 7935, (1, 1): 16384})),
    ("a failed _card_info", dict(ready={1: [("r1-info", 0), ("r1-load", 1)]})),
    ("a failed _card_load", dict(ready={1: [("r1-info", 1), ("r1-load", -1)]})),
    ("no ready step at all", dict(ready={})),
    ("a missing open record", dict(open_rets={(1, 0): 2})),
])
def test_an_isolated_wrong_return_is_a_problem_with_listing_and_hashes_right(what, kw):
    assert ci.redux_problems(facts(**kw), want_for(), "t") != [], what


def test_redux_saves_returns_are_judged():
    files = {1: [("DASH00", 1, 7936)]}
    good = {(1, 0): {"miss": -1, "create": 2, "openw": 2, "write": 7936}}
    f = facts(saves=good, formats=[1])
    assert ci.redux_problems(f, want_for(), "t", saves=files) == []
    for key, v in (("miss", 2), ("create", -1), ("openw", -1), ("write", -1), ("write", 16)):
        bad = {(1, 0): {**good[(1, 0)], key: v}}
        assert ci.redux_problems(facts(saves=bad, formats=[1]), want_for(), "t", saves=files), (key, v)
    assert ci.redux_problems(facts(saves=good, formats=[0]), want_for(), "t", saves=files)
    assert ci.redux_problems(facts(saves={}, formats=[1]), want_for(), "t", saves=files)


def test_a_changed_card_after_a_read_only_run_is_a_problem():
    f = facts(cards={"xin:snap-start-1": (0, 0x1111), "xin:snap-end-1": (0, 0x2222)})
    assert any("changed the card" in p for p in ci.redux_problems(f, want_for(), "t", variant="xin"))
    f = facts(cards={"xin:snap-start-1": (0, 0x1111), "xin:snap-end-1": (0, 0x1111)})
    assert ci.redux_problems(f, want_for(), "t", variant="xin") == []


# --- the negative controls: the verdict needs a valid capture and the expected defect, in the consumer under test ---------------------

WANT2 = {1: ci.expected(FILES2)}
GOOD_IMG = None


def hle_text(files, want, drop=None, resize=None, error=0, ready=1, done=True, failed_read=None, open_damaged=False):
    """The HLE's output for a card holding `want[1]`, as text; `drop` removes an entry from the listing and fails its open (no read is made;
    `open_damaged`: the open succeeds and the read fails, the wrong defect), `resize` changes its listed size, `failed_read` fails one read
    only (open fine, read -1)."""
    lines = ["card-image read", "slot 1 present", "slot 2 none", f"slot 1 ready ret={ready}"]
    listing = [(w[0], BADSIZE_SIZE if i == resize else w[1]) for i, w in enumerate(want[1]) if i != drop]
    lines.append(f"slot 1 listed {len(listing)}")
    lines += [f"slot 1 file {nm} size {sz}" for nm, sz in listing]
    for i, (nm, _s, n, h) in enumerate(want[1]):
        short = nm[len(ci.TITLE):]
        if i == drop and not open_damaged:
            lines.append(f"slot 1 read {short} n={n} open=-1 ret=skipped fnv=00000000")
        elif i == drop or i == failed_read:
            lines.append(f"slot 1 read {short} n={n} open=2 ret=-1 fnv=00000000")
        else:
            lines.append(f"slot 1 read {short} n={n} open=2 ret={n} fnv={h:08X}")
    lines += [f"events error={error}"] + (["done"] if done else [])
    return "\n".join(lines) + "\n"


BADSIZE_SIZE = ci.BADSIZE_VALUE


def verdict(text, d, extra_validity=()):
    res = ci.parse_hle(text)
    return ci.judge_control(list(extra_validity), ci.hle_read_problems(res, WANT2, "t", d), ci.hle_read_problems(res, WANT2, "t"))


@pytest.mark.parametrize("d, kw", [(ci.Defect("sum", 1, 1), dict(drop=1)), (ci.Defect("size", 1, 1), dict(resize=1))])
def test_a_consumer_that_shows_the_defect_passes_its_control(d, kw):
    ok, text = verdict(hle_text(FILES2, WANT2, **kw), d)
    assert ok and text.startswith("FAILS as it must")


@pytest.mark.parametrize("d", [ci.Defect("sum", 1, 1), ci.Defect("size", 1, 1)])
def test_an_hle_that_accepts_the_changed_card_does_not_pass_the_control(d):
    ok, text = verdict(hle_text(FILES2, WANT2), d)                   # the good answers, as if the change were not seen
    assert not ok and ("does not show the expected defect" in text or "PASSES" in text)


def test_the_good_answers_for_both_changed_cards_pass_neither_control():
    for d in (ci.Defect("sum", 1, 1), ci.Defect("size", 1, 1)):
        res = ci.parse_hle(hle_text(FILES2, WANT2))
        assert ci.hle_read_problems(res, WANT2, "t") == []
        assert ci.hle_read_problems(res, WANT2, "t", d) != []                # not the defect's answers
        assert not ci.judge_control([], ci.hle_read_problems(res, WANT2, "t", d), [])[0]


@pytest.mark.parametrize("kw", [dict(drop=1, error=2), dict(drop=1, failed_read=0), dict(drop=1, done=False), dict(drop=1, ready=0),
                                dict(resize=1, error=1), dict(resize=1, failed_read=2)])
def test_an_unrelated_failure_does_not_pass_a_control(kw):
    d = ci.Defect("sum", 1, 1) if "drop" in kw else ci.Defect("size", 1, 1)
    ok, _ = verdict(hle_text(FILES2, WANT2, **kw), d)
    assert not ok


def test_a_successful_open_with_a_failed_read_does_not_pass_the_checksum_control():
    # the entry is missing from the listing, its open SUCCEEDS and only the read fails: the damaged entry was found, not refused
    d = ci.Defect("sum", 1, 1)
    ok, text = verdict(hle_text(FILES2, WANT2, drop=1, open_damaged=True), d)
    assert not ok and "does not show the expected defect" in text and "expected a failure (the entry is damaged)" in text
    # a read made after a failed open is as wrong as an open that succeeds
    res = ci.parse_hle(hle_text(FILES2, WANT2, drop=1).replace("open=-1 ret=skipped", "open=-1 ret=-1"))
    assert any("was made after a failed open" in p for p in ci.hle_read_problems(res, WANT2, "t", d))
    # an unaffected entry whose open fails is not a good read
    res = ci.parse_hle(hle_text(FILES2, WANT2, drop=1).replace("open=2 ret=", "open=-1 ret=", 1))
    assert any("expected a descriptor" in p for p in ci.hle_read_problems(res, WANT2, "t", d))


def test_the_wrong_defect_does_not_pass_a_control():
    # the listing lost an entry when only its size was changed
    ok, _ = verdict(hle_text(FILES2, WANT2, drop=1), ci.Defect("size", 1, 1))
    assert not ok
    ok, _ = verdict(hle_text(FILES2, WANT2, resize=1), ci.Defect("sum", 1, 1))
    assert not ok


def test_a_stale_negative_capture_is_invalid_not_a_passing_control():
    good_img = card_with(FILES2)
    bad_img = ci.apply_defect(good_img, FILES2, ci.Defect("sum", 1, 1))
    other = card_with(FILES2[:1])
    # the capture of the GOOD card substituted for a negative control: its start hash is the good image's, not the changed one's
    f = facts(cards={"xin:snap-start-1": (0, mcd_inspect.fnv1a(good_img)), "xin:snap-start-2": (1, mcd_inspect.fnv1a(other))})
    validity = ci.capture_validity(f, "xinbadsum", {1: bad_img, 2: other})
    assert len(validity) == 1 and "stale capture" in validity[0] and "slot 1" in validity[0]
    # the good facts for the changed card would satisfy a bare "anything differs" rule only through the stale hash: the verdict is INVALID
    ok, text = ci.judge_control(validity, ci.redux_problems(f, WANT2, "t", ci.Defect("sum", 1, 1)), ci.redux_problems(f, WANT2, "t"))
    assert not ok and text.startswith("INVALID")
    # a matching capture raises no validity problem
    f = facts(cards={"xin:snap-start-1": (0, mcd_inspect.fnv1a(bad_img)), "xin:snap-start-2": (1, mcd_inspect.fnv1a(other))})
    assert ci.capture_validity(f, "xinbadsum", {1: bad_img, 2: other}) == []


def test_redux_facts_of_the_defect_shape_pass_and_the_good_facts_do_not():
    gone = ci.Defect("sum", 1, 1)
    want = {1: ci.expected(FILES2)}
    shaped = facts(listed={1: [(want[1][0][0], 8192), (want[1][2][0], 16384)]},
                   reads={(1, 0): (want[1][0][2], want[1][0][3]), (1, 2): (want[1][2][2], want[1][2][3])},
                   read_rets={(1, 0): want[1][0][2], (1, 1): -1, (1, 2): want[1][2][2]}, open_rets={(1, 0): 2, (1, 1): -1, (1, 2): 2},
                   ready={1: [("r1-info", 1), ("r1-load", 1)]})
    assert ci.redux_problems(shaped, want, "t", gone) == [] and ci.redux_problems(shaped, want, "t") != []
    good = facts(listed={1: [(w[0], w[1]) for w in want[1]]}, reads={(1, i): (w[2], w[3]) for i, w in enumerate(want[1])},
                 read_rets={(1, i): w[2] for i, w in enumerate(want[1])}, open_rets={(1, i): 2 for i in range(3)})
    assert ci.redux_problems(good, want, "t") == [] and ci.redux_problems(good, want, "t", gone) != []
    # the defect shape plus an ERROR event (an unrelated failure): not the defect's shape
    assert ci.redux_problems({**shaped, "errors": 1}, want, "t", gone) != []


def test_a_missing_capture_is_a_setup_error(tmp_path):
    with pytest.raises(SetupError, match="is missing"):
        ci.load_capture(tmp_path, "xout")


def test_an_output_outside_build_is_exit_2(capsys):
    assert ci.main(["--out", "/tmp/not-under-build", "--no-build"]) == 2
    assert "setup error" in capsys.readouterr().out


def test_a_missing_program_is_exit_2(capsys):
    assert ci.main(["--program", "build/pc/no-such-program", "--out", "build/pc/card-image-test", "--no-build"]) == 2
    assert "not built" in capsys.readouterr().out


@needs_real
def test_the_real_tool_passes_with_eight_failing_controls(capsys):
    assert ci.main(["--no-build"]) == 0
    out = capsys.readouterr().out
    assert out.strip().splitlines()[-1].startswith("pc-card-image: PASS")
    assert out.count("FAILS as it must") == 8 and "PASSES (it must fail)" not in out and "INVALID" not in out


# --- the C writer's outputs (finding 5): both destinations are judged before either is replaced ----------------------------------------

def run_write(out1, out2, *specs):
    argv = [str(PROGRAM), "--card-image", "write", str(out1), str(out2), *specs]
    return subprocess.run(argv, capture_output=True, text=True, cwd=ROOT, timeout=60)


@pytest.fixture
def cdir():
    """A scratch directory under build/ (the program's confinement), removed afterwards."""
    (ROOT / "build" / "pc").mkdir(parents=True, exist_ok=True)
    d = Path(tempfile.mkdtemp(prefix="card-image-test-c-", dir=ROOT / "build" / "pc"))
    yield d
    shutil.rmtree(d, ignore_errors=True)


def sentinel(path, text=b"keep me"):
    path.write_bytes(text)
    st = path.stat()
    return (st.st_ino, st.st_mtime_ns)


def unchanged(path, before, text=b"keep me"):
    st = path.stat()
    return path.read_bytes() == text and (st.st_ino, st.st_mtime_ns) == before


@pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_cardtest is not built")
class TestWriterPreflight:
    SPEC = "1:DASH00:1:100"

    def rel(self, p):
        return str(p.relative_to(ROOT))

    def test_valid_outputs_are_written(self, cdir):
        r = run_write(self.rel(cdir / "a.mcd"), self.rel(cdir / "b.mcd"), self.SPEC)
        assert r.returncode == 0, r.stderr
        assert (cdir / "a.mcd").stat().st_size == 131072 and (cdir / "b.mcd").stat().st_size == 131072

    def test_second_outside_build_leaves_the_first_unchanged(self, cdir, tmp_path):
        a = cdir / "a.mcd"
        before = sentinel(a)
        r = run_write(self.rel(a), tmp_path / "b.mcd", self.SPEC)
        assert r.returncode == 2 and "setup error" in r.stderr
        assert unchanged(a, before) and not (tmp_path / "b.mcd").exists()

    def test_second_a_symlink_leaves_the_first_unchanged(self, cdir):
        a, target, link = cdir / "a.mcd", cdir / "t.mcd", cdir / "b.mcd"
        before = sentinel(a)
        sentinel(target, b"target")
        link.symlink_to(target)
        r = run_write(self.rel(a), self.rel(link), self.SPEC)
        assert r.returncode == 2
        assert unchanged(a, before) and target.read_bytes() == b"target"

    def test_second_hard_linked_leaves_the_first_unchanged(self, cdir):
        a, b, other = cdir / "a.mcd", cdir / "b.mcd", cdir / "c.mcd"
        before = sentinel(a)
        sentinel(b, b"two links")
        os.link(b, other)
        r = run_write(self.rel(a), self.rel(b), self.SPEC)
        assert r.returncode == 2
        assert unchanged(a, before) and b.read_bytes() == b"two links"

    def test_second_a_directory_leaves_the_first_unchanged(self, cdir):
        a, b = cdir / "a.mcd", cdir / "b.mcd"
        before = sentinel(a)
        b.mkdir()
        r = run_write(self.rel(a), self.rel(b), self.SPEC)
        assert r.returncode == 2 and unchanged(a, before)

    def test_second_in_a_linked_directory_leaves_the_first_unchanged(self, cdir):
        a = cdir / "a.mcd"
        before = sentinel(a)
        (cdir / "real").mkdir()
        (cdir / "lnk").symlink_to(cdir / "real")
        r = run_write(self.rel(a), self.rel(cdir / "lnk" / "b.mcd"), self.SPEC)
        assert r.returncode == 2 and unchanged(a, before)

    def test_second_with_a_reserved_name_leaves_the_first_unchanged(self, cdir):
        a = cdir / "a.mcd"
        before = sentinel(a)
        r = run_write(self.rel(a), self.rel(cdir / ".pcout-XXXXXX"), self.SPEC)
        assert r.returncode == 2 and unchanged(a, before)

    def test_the_same_name_twice_is_refused_and_nothing_is_replaced(self, cdir):
        a = cdir / "a.mcd"
        before = sentinel(a)
        r = run_write(self.rel(a), self.rel(a), self.SPEC)
        assert r.returncode == 2 and "same file" in r.stderr and unchanged(a, before)

    def test_the_same_file_by_another_spelling_is_refused(self, cdir):
        a = cdir / "a.mcd"
        before = sentinel(a)
        (cdir / "sub").mkdir()
        r = run_write(self.rel(a), self.rel(cdir / "sub" / ".." / "a.mcd"), self.SPEC)
        assert r.returncode == 2 and unchanged(a, before)

    def test_the_first_invalid_writes_nothing_at_the_second(self, cdir, tmp_path):
        b = cdir / "b.mcd"
        before = sentinel(b)
        r = run_write(tmp_path / "a.mcd", self.rel(b), self.SPEC)
        assert r.returncode == 2 and unchanged(b, before) and not (tmp_path / "a.mcd").exists()

    # The destinations are opened, not truncated, before either is written (the second can be unwritable for reasons the preflight does not see).
    @pytest.mark.skipif(os.geteuid() == 0, reason="root can write anywhere")
    def test_second_unwritable_file_leaves_the_first_unchanged(self, cdir):
        a, b = cdir / "a.mcd", cdir / "b.mcd"
        before = sentinel(a)
        sentinel(b, b"read only")
        b.chmod(0o444)
        r = run_write(self.rel(a), self.rel(b), self.SPEC)
        assert r.returncode == 2 and "Permission denied" in r.stderr
        assert unchanged(a, before) and b.read_bytes() == b"read only"

    @pytest.mark.skipif(os.geteuid() == 0, reason="root can write anywhere")
    def test_second_unwritable_directory_leaves_the_first_unchanged(self, cdir):
        a = cdir / "a.mcd"
        before = sentinel(a)
        (cdir / "ro").mkdir()
        (cdir / "ro").chmod(0o555)
        try:
            r = run_write(self.rel(a), self.rel(cdir / "ro" / "b.mcd"), self.SPEC)
        finally:
            (cdir / "ro").chmod(0o755)
        assert r.returncode == 2 and "Permission denied" in r.stderr
        assert unchanged(a, before) and not (cdir / "ro" / "b.mcd").exists()

    @pytest.mark.skipif(os.geteuid() == 0, reason="root can write anywhere")
    def test_a_new_first_file_is_removed_when_the_second_is_refused(self, cdir):
        b = cdir / "b.mcd"
        sentinel(b, b"read only")
        b.chmod(0o444)
        r = run_write(self.rel(cdir / "a.mcd"), self.rel(b), self.SPEC)
        assert r.returncode == 2 and not (cdir / "a.mcd").exists() and b.read_bytes() == b"read only"
