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


# --- the chains against the directory (review r2 finding 4) ---------------------------------------------------------------------------

def chain_lines(lines):
    return [i for i, ln in enumerate(lines) if ln.startswith("chain ")]


def _set_next(img, block, nxt, state=None):
    """Directory entry of `block` with another next pointer (and state), the XOR sum redone: a card the way a broken game or a power cut
    leaves it, not a healthy one."""
    f = bytearray(m.frame(img, block))
    f[8:10] = nxt.to_bytes(2, "little")
    if state is not None:
        f[0:4] = state.to_bytes(4, "little")
    f[127] = m.xor_sum(f[:127])
    m.set_frame(img, block, bytes(f))


def test_a_chain_naming_blocks_the_directory_does_not_give_is_refused():
    # the review's mutation: `blocks 2->3->4` replaced by `2->99->100`, everything else intact
    lines = record("populated")
    k = next(i for i in chain_lines(lines) if "2->3->4" in lines[i])
    mutated = lines[:k] + [lines[k].replace("2->3->4", "2->99->100")] + lines[k + 1:]
    with pytest.raises(ValueError, match="BESLES-00001OTHER.*blocks"):
        m.parse_description(mutated)


@pytest.mark.parametrize("name", [n for n in NAMES if n not in ("unformatted",)])
def test_every_mutation_of_a_chain_line_is_refused(name):
    lines = record(name)
    ks = chain_lines(lines)
    if not ks:
        pytest.skip("no chain in this image")
    for k in ks:
        ln = lines[k]
        prefix, blocks, rest = ln.split(": blocks ", 1)[0], ln.split(": blocks ", 1)[1].split(" ")[0], ln.split(": blocks ", 1)[1].split(" ", 1)[1]
        seq = blocks.split("->")
        states = ln.rsplit(" states ", 1)[1].split("/")
        variants = []
        # blocks: each replaced, one appended, the last dropped (when there is more than one), the first replaced
        for j in range(len(seq)):
            alt = seq[:]
            alt[j] = str(int(alt[j]) % 15 + 1)
            variants.append(("blocks", "->".join(alt), None))
        variants.append(("blocks", "->".join(seq + ["15"]), None))
        # states: each replaced (the first one stays 0x51 only in the first position, so a replaced first one is caught by the old check
        # or the new one, either way refused)
        for j in range(len(states)):
            alt = states[:]
            alt[j] = "0x52" if alt[j] != "0x52" else "0x53"
            variants.append(("states", None, "/".join(alt)))
        for blocks2, states2 in [(a, b) for _, a, b in variants if a or b]:
            new = ln
            if blocks2:
                new = new.replace(": blocks " + blocks, ": blocks " + blocks2)
            if states2:
                new = new.rsplit(" states ", 1)[0] + " states " + states2
            if new == ln:
                continue
            with pytest.raises(ValueError):
                m.parse_description(lines[:k] + [new] + lines[k + 1:])
        # the termination marker toggled
        toggled = ln.replace(" (chain does not end)", "") if "(chain does not end)" in ln else ln.replace(" states ", " (chain does not end) states ")
        with pytest.raises(ValueError, match="ends"):
            m.parse_description(lines[:k] + [toggled] + lines[k + 1:])
        # the name replaced
        with pytest.raises(ValueError):
            m.parse_description(lines[:k] + [ln.replace(prefix, "chain 'ELSEWHERE'", 1)] + lines[k + 1:])
    # a chain line gone, or twice, or two swapped
    with pytest.raises(ValueError):
        m.parse_description(lines[:ks[0]] + lines[ks[0] + 1:])
    with pytest.raises(ValueError):
        m.parse_description(lines[:ks[0]] + [lines[ks[0]]] + lines[ks[0]:])
    if len(ks) > 1:
        swapped = lines[:]
        swapped[ks[0]], swapped[ks[1]] = swapped[ks[1]], swapped[ks[0]]
        with pytest.raises(ValueError):
            m.parse_description(swapped)


def _broken_cards():
    """Cards whose directory is not healthy, each: (label, image, what `describe` must say about the chain of the first block of the
    broken file, whether it ends)."""
    out = []
    img = bytearray(m.image("populated"))                         # block 2->3->4; block 3 pointing back to block 2: a cycle
    _set_next(img, 3, 1)
    out.append(("cycle", img, "'BESLES-00001OTHER'", False))
    img = bytearray(m.image("populated"))                         # block 4 (the last) pointing past the card
    _set_next(img, 4, 0x20)
    out.append(("past-the-end", img, "'BESLES-00001OTHER'", False))
    img = bytearray(m.image("populated"))                         # block 2's next is block 7, a free block
    _set_next(img, 2, 6)
    out.append(("into-a-free-block", img, "'BESLES-00001OTHER'", True))
    img = bytearray(m.image("populated"))                         # a chain whose middle block is not a middle state
    _set_next(img, 3, 3, state=0x51)
    out.append(("first-state-in-the-middle", img, "'BESLES-00001OTHER'", True))
    return out


@pytest.mark.parametrize("label", [b[0] for b in _broken_cards()])
def test_a_malformed_card_is_described_faithfully_not_rejected(label):
    label, img, name, ends = next(b for b in _broken_cards() if b[0] == label)
    lines = m.describe(img) + ["changed since nothing earlier: -"]
    rec = m.parse_description(lines)                   # described as it is: no ValueError for an unhealthy card
    chain = next(c for c in rec["chains"] if c["name"] == name)
    assert chain["ends"] is ends
    # and the description is held to the directory: the healthy-looking version of the same chain is refused
    k = next(i for i in chain_lines(lines) if lines[i].startswith(f"chain {name}"))
    healthy = "chain 'BESLES-00001OTHER': blocks 2->3->4 states 0x51/0x52/0x53"
    assert lines[k] != healthy
    with pytest.raises(ValueError):
        m.parse_description(lines[:k] + [healthy] + lines[k + 1:])


def test_the_cards_chain_lines_equal_the_walk_over_the_parsed_directory():
    for name in NAMES:
        rec = m.parse_description(record(name))
        assert rec["chains"] == [dict(c) for c in m.dir_chains(rec["dirs"])]
