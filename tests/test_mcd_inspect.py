"""tools/pc/mcd_inspect.py: the card images built from a formula (what the libcard probe's variants start with) and the structural read-back
of an image. No game data, no card bytes: every image is made here from the formulas."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import mcd_inspect as m  # noqa: E402

NAMES = sorted(m.IMAGES)


@pytest.mark.parametrize("name", NAMES)
def test_every_image_is_128_kib_and_deterministic(name):
    a, b = m.image(name), m.image(name)
    assert len(a) == m.SIZE == 131072 and a == b


def test_xor_sum_and_the_header_frame():
    assert m.xor_sum(bytes([1, 2, 4])) == 7 and m.xor_sum(b"") == 0
    f = m.header_frame()
    assert f[:2] == b"MC" and len(f) == m.FRAME and m.xor_sum(f[:127]) == f[127]


def test_formatted_layout_follows_psx_spx():
    d = m.build_formatted()
    assert d[:2] == b"MC"
    assert m.frame(d, 63) == m.frame(d, 0)                                 # the write-test frame equals the header
    for n in range(1, 16):
        f = m.frame(d, n)
        assert f[0] == 0xA0 and f[8:10] == b"\xff\xff"
        assert m.xor_sum(f[:127]) == f[127]
    assert all(set(m.frame(d, n)) == {0xFF} for n in range(36, 63))       # replacement list and the unused frames


def test_images_differ_where_they_should():
    f, p = m.image("formatted"), m.image("populated")
    assert m.changed_frames(f, p)[0][0] == 1                                 # the directory entries come first
    bad = m.changed_frames(p, m.image("badhdr"))
    assert bad and bad[0][0] == 0
    assert m.changed_frames(p, m.image("baddir")) == [(1, 1)]
    assert m.changed_frames(f, m.image("dirty"))[0][0] >= 64                 # only the data blocks
    assert m.changed_frames(p, p) == []


def test_describe_populated_and_the_bad_sums():
    text = "\n".join(m.describe(m.image("populated")))
    assert "header: magic=MC rest=zero sum=ok" in text
    assert "chain 'BESLES-00001OTHER': blocks 2->3->4 states 0x51/0x52/0x53" in text
    assert "dir 6: state=0xa1(deleted-first)" in text and "blocks: 5 used, 10 free, 0 other" in text
    assert "sum=BAD" in "\n".join(m.describe(m.image("baddir")))
    assert "header: magic=MC rest=zero sum=BAD" in "\n".join(m.describe(m.image("badhdr")))
    assert "blocks: 15 used, 0 free, 0 other" in "\n".join(m.describe(m.image("full")))
    assert "tail c3x8192" in "\n".join(m.describe(m.image("dirty")))
    assert "15 other" in "\n".join(m.describe(m.image("unformatted")))


def test_describe_prints_no_card_content():
    """Only structure: names the formula gives, states, sizes, hashes; no run of data bytes is printed."""
    for name in NAMES:
        text = "\n".join(m.describe(m.image(name)))
        assert "\\x" not in text and "bytearray" not in text and len(text) < 6000


def test_frames_text():
    assert m.frames_text([]) == "none"
    assert m.frames_text([(1, 1), (64, 127)]) == "65 frames: 1 (block 0); 64-127 (block 1)"
    assert m.frames_text([(60, 70)]) == "11 frames: 60-70 (blocks 0-1)"


def test_cli_build_inspect_diff_and_the_path_rule(tmp_path, capsys):
    out = ROOT / "build" / "mcd_inspect_test" / "pop.mcd"
    try:
        assert m.cli(["build", "populated", str(out.relative_to(ROOT))]) == 0
        assert out.read_bytes() == m.image("populated")
        assert m.cli(["inspect", str(out)]) == 0
        assert "BASLUS-00603-DASH00" in capsys.readouterr().out
        other = tmp_path / "f.mcd"
        other.write_bytes(m.image("formatted"))
        assert m.cli(["diff", str(out), str(other)]) == 0
        assert "frames" in capsys.readouterr().out
        assert m.cli(["build", "populated", str(tmp_path / "x.mcd")]) == 2          # outside build/: setup error
        assert not (tmp_path / "x.mcd").exists()
    finally:
        out.unlink(missing_ok=True)
        try:
            out.parent.rmdir()
        except OSError:
            pass
