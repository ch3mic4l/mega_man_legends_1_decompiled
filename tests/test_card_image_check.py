"""tools/pc/card_image_check.py (`make pc-card-image`, docs/pc-card.md "T6: images across"): the card changes of the negative controls, the HLE's output parser, the
judges on synthetic facts (every wrong listing, size, hash and ERROR event is a problem), the confined output, and, when build/pc/pc_cardtest and the retained
`xout`/`xin*` captures exist, the real tool (PASS, and the six negative controls fail). Redux is never run. No card bytes: names, sizes and hashes only.
Run with `--basetemp` outside the repository."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import card_image_check as ci  # noqa: E402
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


HLE_TEXT = """card-image read
slot 1 present
slot 2 none
slot 1 ready ret=1
slot 1 listed 2
slot 1 file BASLUS-00603-DASH00 size 8192
slot 1 file BASLUS-00603-STL00 size 16384
slot 1 read DASH00 n=7936 ret=7936 fnv=0000ABCD
slot 1 read STL00 n=16384 ret=16384 fnv=00001234
events error=0
done
"""


def test_parse_hle():
    r = ci.parse_hle(HLE_TEXT)
    assert r["slots"] == {1: "present", 2: "none"} and r["done"] and r["error"] == 0 and r["ready"] == {1: 1}
    assert r["listed"][1] == [("BASLUS-00603-DASH00", 8192), ("BASLUS-00603-STL00", 16384)]
    assert r["reads"][(1, "STL00")] == (16384, 16384, 0x1234)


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


def facts(**kw):
    f = {"listed": {1: [("BASLUS-00603-DASH00", 8192), ("BASLUS-00603-STL00", 16384)]}, "reads": {(1, 0): (7936, 0xABCD), (1, 1): (16384, 0x1234)},
         "opens": [2, 2], "errors": 0, "cards": {}, "read_rets": []}
    f.update(kw)
    return f


def test_redux_problems_good_and_every_defect():
    assert ci.redux_problems(facts(), want_for(), "t") == []
    assert any("ERROR event" in p for p in ci.redux_problems(facts(errors=1), want_for(), "t"))
    assert any("listing" in p for p in ci.redux_problems(facts(listed={1: []}), want_for(), "t"))
    assert any("read of slot 1 file BASLUS-00603-STL00" in p for p in ci.redux_problems(facts(reads={(1, 0): (7936, 0xABCD)}), want_for(), "t"))
    assert any("open for reading failed" in p for p in ci.redux_problems(facts(opens=[2, -1]), want_for(), "t"))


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
def test_the_real_tool_passes_with_six_failing_controls(capsys):
    assert ci.main(["--no-build"]) == 0
    out = capsys.readouterr().out
    assert out.strip().splitlines()[-1].startswith("pc-card-image: PASS")
    assert out.count("FAILS as it must") == 6 and "PASSES (it must fail)" not in out
