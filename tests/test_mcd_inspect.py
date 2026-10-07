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


# --- `build`'s output rules (review r1 finding 1): shared preflight and confined publication, exit 2, never truncating a linked file ----

def _tree(tmp_path):
    build = tmp_path / "build"
    build.mkdir()
    return build


def test_build_writes_a_plain_file_and_replaces_one(tmp_path):
    build = _tree(tmp_path)
    out = m.build_image_file("formatted", build / "pc" / "card" / "a.mcd", build=build)
    assert out.read_bytes() == m.image("formatted")
    m.build_image_file("full", out, build=build)
    assert out.read_bytes() == m.image("full")
    assert sorted(p.name for p in out.parent.iterdir()) == ["a.mcd"]          # no temporary file left behind


def test_build_refuses_a_hard_linked_target_and_leaves_the_other_name_alone(tmp_path):
    build = _tree(tmp_path)
    other = tmp_path / "elsewhere.bin"
    other.write_bytes(b"precious")
    (build / "x").mkdir()
    import os
    os.link(other, build / "x" / "a.mcd")
    with pytest.raises(m.SetupError, match="hard link"):
        m.build_image_file("formatted", build / "x" / "a.mcd", build=build)
    assert other.read_bytes() == b"precious" and (build / "x" / "a.mcd").read_bytes() == b"precious"


def test_build_refuses_a_symlinked_target_directory_and_a_directory(tmp_path):
    build = _tree(tmp_path)
    (tmp_path / "real").mkdir()
    (build / "lnk").symlink_to(tmp_path / "real")
    with pytest.raises(m.SetupError, match="symbolic link"):
        m.build_image_file("formatted", build / "lnk" / "a.mcd", build=build)
    (build / "d").mkdir()
    with pytest.raises(m.SetupError, match="not a plain file|directory"):
        m.build_image_file("formatted", build / "d", build=build)
    assert list((tmp_path / "real").iterdir()) == []


def test_build_late_link_after_the_preflight_is_refused_by_the_publication(tmp_path, monkeypatch):
    """The file is hard-linked after the preflight (check_output_file passed on a missing name): the confined write judges it again."""
    build = _tree(tmp_path)
    other = tmp_path / "elsewhere.bin"
    other.write_bytes(b"precious")
    target = build / "late.mcd"
    real = m.buildpath.check_output_file

    def late(path, what="the log", error=m.buildpath.BuildPathError):
        real(path, what, error)
        import os
        os.link(other, target)                      # the link appears right after the check passed
    monkeypatch.setattr(m.buildpath, "check_output_file", late)
    with pytest.raises(m.SetupError, match="hard link"):
        m.build_image_file("formatted", target, build=build)
    assert other.read_bytes() == b"precious"


def test_build_outside_build_and_dotdot_are_refused(tmp_path):
    build = _tree(tmp_path)
    for bad in (tmp_path / "out.mcd", build / ".." / "out.mcd"):
        with pytest.raises(m.SetupError):
            m.build_image_file("formatted", bad, build=build)
    assert not (tmp_path / "out.mcd").exists()


def test_cli_build_exit_2_on_a_linked_target(tmp_path, monkeypatch, capsys):
    import os
    monkeypatch.setattr(m, "ROOT", tmp_path)
    build = _tree(tmp_path)
    other = tmp_path / "elsewhere.bin"
    other.write_bytes(b"precious")
    os.link(other, build / "a.mcd")
    assert m.cli(["build", "formatted", str(build / "a.mcd")]) == 2
    assert "mcd_inspect: setup error" in capsys.readouterr().err and other.read_bytes() == b"precious"
    assert m.cli(["build", "formatted", str(build / "ok.mcd")]) == 0
    assert (build / "ok.mcd").read_bytes() == m.image("formatted")


# --- the description as a structured record (review r1 finding 3) -------------------------------------------------------------------------

def record(name, change=("nothing earlier", "-")):
    return m.describe(m.image(name)) + [f"changed since {change[0]}: {change[1]}"]


@pytest.mark.parametrize("name", NAMES)
def test_every_images_description_parses_as_a_record(name):
    rec = m.parse_description(record(name))
    assert sum(d["span"][1] - d["span"][0] + 1 for d in rec["dirs"]) == 15
    assert sum(rec["blocks"]) == 15


def test_the_record_has_the_directory_counts_chains_and_changes():
    rec = m.parse_description(record("populated"))
    assert rec["blocks"] == (5, 10, 0)
    assert [(c["name"], c["blocks"]) for c in rec["chains"]] == [("'BASLUS-00603-DASH00'", [1]), ("'BESLES-00001OTHER'", [2, 3, 4]),
                                                                 ("'BASLUS-00603-DASH02'", [5])]
    frames = m.frames_text(m.changed_frames(m.image("populated"), m.image("dirty")))
    assert m.parse_description(m.describe(m.image("dirty")) + [f"changed since x:y: {frames}"])["changed"][0] == "x:y"
    assert m.parse_description(record("formatted", ("a", "none")))["changed"] == ("a", [])


@pytest.mark.parametrize("bad", ["", "header: magic=MC rest=zero sum=maybe"])
def test_a_description_without_its_first_line_is_refused(bad):
    with pytest.raises(ValueError):
        m.parse_description([bad] if bad else [])


def test_every_missing_or_inconsistent_part_is_named():
    lines = record("populated")
    for i, ln in enumerate(lines):
        with pytest.raises(ValueError):
            m.parse_description(lines[:i] + lines[i + 1:])             # any one line gone
    swapped = lines[:]
    swapped[1], swapped[2] = swapped[2], swapped[1]
    with pytest.raises(ValueError):
        m.parse_description(swapped)
    with pytest.raises(ValueError, match="blocks"):
        m.parse_description([ln.replace("5 used, 10 free", "6 used, 9 free") for ln in lines])
    with pytest.raises(ValueError, match="chain"):
        m.parse_description([ln for ln in lines if not ln.startswith("chain 'BESLES-00001OTHER'")])
    with pytest.raises(ValueError):
        m.parse_description(lines + ["one more line"])
    with pytest.raises(ValueError, match="changed since"):
        m.parse_description(record("populated", ("nothing earlier", "none")))
    with pytest.raises(ValueError, match="frame"):
        m.parse_description(record("populated", ("a", "2 frames: 1 (block 0)")))
    with pytest.raises(ValueError, match="blocks"):
        m.parse_description(record("populated", ("a", "1 frames: 1 (block 3)")))
