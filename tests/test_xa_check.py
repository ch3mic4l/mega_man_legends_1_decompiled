"""Pure-Python parts of tools/pc/xa_check.py (M6 exit test 4). No game data: synthetic sectors, XML and program output; the C program is
replaced by a function that writes the PCM the reference itself produces (or a damaged copy)."""
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import xa_check  # noqa: E402
import xa_ref  # noqa: E402
from test_xa_ref import MONO8, make_image, raw_sector, sound_group  # noqa: E402


def test_xml_lba_reads_the_offs_of_the_named_file():
    xml = ('<file name="XA1811E.XA" source="a" type="mixed" offs="52019"/>\n'
           '<file name="XA1812E.XA" source="b" type="mixed" date="1" offs="52979"/>\n')
    assert xa_check.xml_lba(xml, "XA1812E.XA") == 52979
    with pytest.raises(cd_check.SetupError):
        xa_check.xml_lba(xml, "NOPE.XA")


def test_sectors_of_an_extracted_mixed_file():
    assert xa_check.sectors_of(2336 * 672) == 672
    for bad in (0, 2336 * 3 + 1, -1):
        with pytest.raises(cd_check.SetupError):
            xa_check.sectors_of(bad)


def pcm(*v):
    return struct.pack(f"<{len(v)}h", *v)


def test_compare_equal_and_the_first_difference():
    assert xa_check.compare(pcm(1, 2, 3), pcm(1, 2, 3))["match"]
    r = xa_check.compare(pcm(1, 2, 3, 4), pcm(1, 9, 3, 7))
    assert not r["match"] and r["first"] == 1 and r["values"] == (2, 9) and r["differing"] == 2
    assert "first at sample 1: reference 2, C 9; 2 differing samples" in xa_check.describe_diff(r)


def test_compare_counts_a_length_difference_as_a_difference():
    r = xa_check.compare(pcm(1, 2, 3), pcm(1, 2))
    assert not r["match"] and r["first"] == 2 and r["values"] == (3, None) and r["differing"] == 1
    r = xa_check.compare(pcm(1), pcm(1, 2, 3))
    assert not r["match"] and r["first"] == 1 and r["values"] == (None, 2) and r["differing"] == 2
    assert not xa_check.compare(b"\x01\x00\x02", pcm(1))["match"]          # a stray odd byte


def test_parse_stream_lines():
    line = ("stream file=1 channel=12 sectors=9 frames=36288 bytes=72576 channels=1 rate=18900 formats=1 resets=0 reserved=0 "
            "sha1=" + "ab" * 20)
    got = xa_check.parse_stream_lines("noise\n" + line + "\npc-xacheck: PASS (1 streams)\n")
    assert got == {(1, 12): {"sectors": 9, "frames": 36288, "bytes": 72576, "channels": 1, "rate": 18900, "formats": 1, "resets": 0,
                             "reserved": 0, "sha1": "ab" * 20}}
    assert xa_check.parse_stream_lines("stream file=1 channel=2 sectors=x\n") == {}


def test_image_label_is_a_safe_directory_name():
    assert xa_check.image_label(ROOT / "disks/us/MML.cue") == "disks-us-MML"
    assert xa_check.image_label("/elsewhere/a b/c.cue") == "elsewhere-a-b-c"


def loud(g):
    return sound_group([0x18] * 4, 0x40404040)


@pytest.fixture
def image(tmp_path):
    secs = [raw_sector(file=1, channel=c, coding=MONO8, group=loud) for c in (3, 5, 3, 5, 3)]
    img = xa_ref.Image(make_image(tmp_path, secs))
    yield img
    img.close()


def test_the_wrong_filter_changes_the_reference_and_is_undone(image):
    before = xa_check.reference(image, 0, 5, 1, 3)
    with xa_check.wrong_filter():
        assert xa_check.reference(image, 0, 5, 1, 3) != before
    assert xa_check.reference(image, 0, 5, 1, 3) == before and xa_ref.POS == (0, 60, 115, 98)


def test_a_wrong_filter_leaves_a_stream_without_filter_1_unchanged_but_the_history_reset_does_not(image):
    base = xa_check.reference(image, 0, 5, 1, 3)
    assert xa_check.reference(image, 0, 5, 1, 3, reset_every_sector=True) != base
    assert len(xa_check.reference(image, 0, 5, 1, 3, reset_every_sector=True)) == len(base)


def fake_program(damage=None, fail=False):
    """A stand-in for pc_xacheck: writes the reference's own PCM per stream (optionally damaged) and prints its summary lines."""
    def run(program, argv, log, label):
        a = dict(zip(argv[::2], argv[1::2]))
        out, cue, lba, count = Path(a["--out"]), a["--cue"], int(a["--lba"]), int(a["--count"])
        streams = [argv[i + 1] for i, v in enumerate(argv) if v == "--stream"]
        img = xa_ref.Image(cue)
        lines = []
        for s in streams:
            f, c = (int(x) for x in s.split(":"))
            data = xa_ref.decode_stream(img, lba, count, f, c)[0]
            if damage:
                data = damage(data)
            (out / f"f{f:02x}c{c:02x}.pcm").write_bytes(data)
            import hashlib
            n = xa_ref.inventory(img, lba, count)[0][(f, c)]["sectors"]
            lines.append(f"stream file={f} channel={c} sectors={n} frames={len(data) // 2} bytes={len(data)} channels=1 rate=37800 "
                         f"formats=1 resets=0 reserved=0 sha1={hashlib.sha1(data).hexdigest()}")
        img.close()
        last = "pc-xacheck: FAIL (x)" if fail else f"pc-xacheck: PASS ({len(streams)} streams)"
        return (1 if fail else 0), "\n".join(lines + [last]) + "\n"
    return run


@pytest.fixture
def scratch():
    """A fresh directory per test under ROOT/build/pc (the wav files must land under build/). One fixed shared directory let
    two xdist workers delete each other's files (mergetests run -n 8 --dist loadgroup)."""
    parent = ROOT / "build" / "pc"
    parent.mkdir(parents=True, exist_ok=True)
    d = Path(tempfile.mkdtemp(prefix="xa-pytest-", dir=parent))
    yield d
    shutil.rmtree(d, ignore_errors=True)


def run_check(monkeypatch, image, scratch, program, capsys):
    monkeypatch.setattr(xa_check, "run_program", program)
    cue = Path(image.path).with_suffix(".cue")
    wavs = []
    with cd_check.open_log(scratch / "x.log") as log:
        failures, summary = xa_check.check_image(cue, 0, 5, Path("unused"), scratch, log, wavs)
    return failures, summary, wavs, capsys.readouterr().out


def test_check_image_passes_when_the_program_agrees(monkeypatch, image, scratch, capsys):
    failures, summary, wavs, out = run_check(monkeypatch, image, scratch, fake_program(), capsys)
    assert failures == [] and summary["streams"] == 2 and summary["samples"] == 5 * 2016      # channel 3 has 3 sectors, channel 5 has 2
    assert out.count("MATCH ") == 2 and "negative" in out and "2 of 2 streams compare unequal" in out
    assert len(wavs) == 2 and all(w.is_file() and ROOT / "build" in w.parents for w in wavs)


def test_check_image_names_the_first_differing_sample(monkeypatch, image, scratch, capsys):
    def damage(data):
        a = bytearray(data)
        a[2 * 100] ^= 1                                  # sample 100 differs by one bit
        return bytes(a)
    failures, _, wavs, out = run_check(monkeypatch, image, scratch, fake_program(damage), capsys)
    assert len(failures) == 2 and wavs == [] and "DIFF " in out and "first at sample 100" in failures[0]
    assert "1 differing samples" in failures[0]


def test_check_image_fails_on_a_truncated_stream_and_on_a_failing_program(monkeypatch, image, scratch, capsys):
    failures, *_ = run_check(monkeypatch, image, scratch, fake_program(lambda d: d[:-4]), capsys)
    assert failures and "differing samples" in failures[0]
    failures, summary, *_ = run_check(monkeypatch, image, scratch, fake_program(fail=True), capsys)
    assert failures and "pc_xacheck exit 1" in failures[0] and summary == {}


def test_a_stale_file_from_an_earlier_run_is_removed(tmp_path_factory, scratch):
    d = scratch / "a"
    (d / "wav").mkdir(parents=True)
    (d / "f01c03.pcm").write_bytes(b"old")
    (d / "wav" / "f01c03.wav").write_bytes(b"old")
    (d / "keep.txt").write_text("x")
    xa_check.clean_dir(d)
    assert not (d / "f01c03.pcm").exists() and not (d / "wav" / "f01c03.wav").exists() and (d / "keep.txt").exists()


def test_clean_dir_refuses_a_symlink(scratch):
    d = scratch / "b"
    d.mkdir()
    (scratch / "target").mkdir()
    (d / "wav").symlink_to(scratch / "target")
    with pytest.raises(cd_check.SetupError):
        xa_check.clean_dir(d)


def test_an_output_outside_build_is_a_setup_error(tmp_path, capsys):
    assert xa_check.main(["--out", str(tmp_path / "x")]) == 2
    assert "setup error" in capsys.readouterr().out


# ---- the CLI's per-image preflight on a scratch tree, the program and ninja mocked (tests/test_cd_check.py's FakeTree for cd_check) ----

class XaTree:
    """A scratch ROOT with every input `xa_check.check` reads and two images (the config's `disks/us/MML.cue`, the rebuilt
    `build/us/MML.cue`); `check_image` and `subprocess.run` are recorded, never run."""

    def __init__(self, tmp_path, monkeypatch):
        self.root = tmp_path / "repo"
        self.checked, self.subprocesses = [], []
        for d in ("config", "extract/us/disc/CDDATA/XA", "build/pc", "build/us", "disks/us"):
            (self.root / d).mkdir(parents=True)
        (self.root / "config/disc.us.yaml").write_text("cue: disks/us/MML.cue\n")
        (self.root / "extract/us/disc.xml").write_text('<file name="XA1812E.XA" source="b" type="mixed" offs="52979"/>\n')
        (self.root / "extract/us/disc/CDDATA/XA/XA1812E.XA").write_bytes(bytes(2336 * 4))
        (self.root / "disks/us/MML.cue").write_text("x")
        (self.root / "build/us/MML.cue").write_text("x")
        (self.root / "build/pc/pc_xacheck").write_text("")
        monkeypatch.setattr(xa_check, "ROOT", self.root)
        monkeypatch.setattr(cd_check, "ROOT", self.root)
        monkeypatch.setattr(xa_check, "check_image", self.check_image)
        monkeypatch.setattr(xa_check.subprocess, "run", lambda cmd, **kw: self.subprocesses.append(cmd))
        self.out = self.root / "build/pc/xa"
        self.first = self.out / "disks-us-MML"
        self.second = self.out / "build-us-MML"

    def check_image(self, cue, lba, count, program, out_root, log, wavs):
        self.checked.append(Path(cue).relative_to(self.root).as_posix())
        return [], {"streams": 1, "samples": 2}


def test_an_unusable_output_of_the_second_image_fails_before_the_first_image_is_touched(tmp_path, monkeypatch, capsys):
    """The preflight judges every image's directories before the first mkdir, subprocess or program run: the second image's directory
    being a symbolic link is exit 2 with nothing made for the first image (no log, no directory), not a half-finished run."""
    tree = XaTree(tmp_path, monkeypatch)
    outside = tmp_path / "outside"
    outside.mkdir()
    tree.second.parent.mkdir(parents=True)
    tree.second.symlink_to(outside)
    assert xa_check.main(["--no-build"]) == 2
    out = capsys.readouterr().out
    assert out.startswith("pc-xa: setup error:") and "symbolic link" in out and "build-us-MML" in out, out
    assert tree.checked == [] and tree.subprocesses == []             # no program, no ninja
    assert not tree.first.exists() and not (tree.out / "xacheck.log").exists()
    assert list(outside.iterdir()) == []


@pytest.mark.parametrize("bad", ["wav-link", "stale-link", "dir-is-file"])
def test_each_kind_of_unusable_output_of_the_second_image_is_refused_up_front(tmp_path, monkeypatch, capsys, bad):
    tree = XaTree(tmp_path, monkeypatch)
    outside = tmp_path / "outside"
    outside.mkdir()
    (outside / "keep.pcm").write_text("keep me")
    tree.second.mkdir(parents=True)
    if bad == "wav-link":                                              # the wav directory one level below
        (tree.second / "wav").symlink_to(outside)
    elif bad == "stale-link":                                          # a generated name in the directory that is a link
        (tree.second / "f01c00.pcm").symlink_to(outside / "keep.pcm")
    else:                                                              # a file where the directory goes
        tree.second.rmdir()
        tree.second.write_text("x")
    assert xa_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-xa: setup error:")
    assert tree.checked == [] and tree.subprocesses == []
    assert not tree.first.exists() and not (tree.out / "xacheck.log").exists()
    assert (outside / "keep.pcm").read_text() == "keep me"


def test_without_a_bad_path_both_images_are_checked_in_order(tmp_path, monkeypatch, capsys):
    """The control for the two tests above: the same tree with usable paths runs the images, first the config's, then the rebuilt one."""
    tree = XaTree(tmp_path, monkeypatch)
    assert xa_check.main(["--no-build"]) == 0
    out = capsys.readouterr().out
    assert tree.checked == ["disks/us/MML.cue", "build/us/MML.cue"], out
    assert out.splitlines()[-1].startswith("pc-xa: PASS (2 image(s)") and (tree.out / "xacheck.log").is_file()


def test_the_preflight_of_the_log_still_comes_first(tmp_path, monkeypatch, capsys):
    tree = XaTree(tmp_path, monkeypatch)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me")
    tree.out.mkdir(parents=True)
    (tree.out / "xacheck.log").symlink_to(sentinel)
    assert xa_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-xa: setup error:")
    assert tree.checked == [] and sentinel.read_text() == "keep me"


# ---- pc_xacheck's own confinement (the built program, when present; the synthetic image holds no game data) ----------------------

PROGRAM = ROOT / "build" / "pc" / "pc_xacheck"


@pytest.fixture
def scratch_dir():
    """A scratch directory under ROOT/build/pc, on the checkout's filesystem (a hard link to a file in it works), removed after."""
    made = []

    def make(prefix):
        d = Path(tempfile.mkdtemp(prefix=f"{prefix}-", dir=ROOT / "build" / "pc"))
        made.append(d)
        return d

    yield make
    for d in made:
        shutil.rmtree(d, ignore_errors=True)


@pytest.fixture
def xacheck(tmp_path, scratch_dir):
    if not PROGRAM.is_file():
        pytest.skip("build/pc/pc_xacheck is not built (make pc-xa)")
    cue = make_image(tmp_path, [raw_sector(coding=MONO8, group=lambda g: sound_group([0x08] * 4, 0x01010101))])
    work = scratch_dir("xacheck-test")

    def run(out, cwd=ROOT, program=PROGRAM):
        r = subprocess.run([str(program), "--cue", str(cue), "--lba", "0", "--count", "1", "--out", str(out),
                                          "--stream", "1:0"], cwd=cwd, capture_output=True, text=True, timeout=60)
        return r.returncode, r.stdout + r.stderr

    return run, work, tmp_path


def test_pc_xacheck_writes_under_build(xacheck):
    run, work, _tmp = xacheck
    code, out = run(work)
    assert code == 0 and "pc-xacheck: PASS" in out, out
    assert (work / "f01c00.pcm").stat().st_size == 2016 * 2
    code, out = run(work.relative_to(ROOT))                                  # relative: to the repository root
    assert code == 0, out
    assert run(work / ".." / work.name / ".")[0] == 0


def test_pc_xacheck_refuses_a_directory_outside_build(xacheck):
    run, work, tmp = xacheck
    outside = tmp / "out"
    outside.mkdir()
    for d in (outside, ROOT, ROOT / "build" / "..", work / ".." / ".." / "..", "/", "build/../tests"):
        code, out = run(d)
        assert code == 2, (d, out)
    assert list(outside.iterdir()) == [] and not list(ROOT.glob("f01c00.pcm"))
    assert run(work / "missing")[0] == 2                                     # a directory that does not exist


def test_pc_xacheck_is_bound_to_the_repository_not_the_cwd(xacheck):
    run, work, tmp = xacheck
    foreign = tmp / "foreign"                                                # another tree (outside the checkout) with its own plain build/
    (foreign / "build" / "out").mkdir(parents=True)
    for d in (foreign / "build" / "out", foreign / "build", Path("build") / "nonexistent-r3"):
        code, out = run(d, cwd=foreign)
        assert code == 2, (d, out)                                           # a foreign absolute build/, or a relative name (the repository's build/ has no such directory)
    assert "not under" in out or "not an existing" in out
    assert list((foreign / "build" / "out").iterdir()) == [] and list(foreign.glob("**/*.pcm")) == []
    # the same program from a foreign cwd writes where the repository says (an absolute, or a relative-to-the-root name)
    assert run(work, cwd=foreign)[0] == 0 and (work / "f01c00.pcm").is_file()
    assert run(work.relative_to(ROOT), cwd=tmp)[0] == 0


def build_variant(root, scratch_dir):
    """pc_xacheck compiled and linked with the same commands as build/pc/build.ninja but another PC_REPO_ROOT."""
    cmds = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_xacheck"], cwd=ROOT,
                          capture_output=True, text=True, check=True).stdout.splitlines()
    cc = [c for c in cmds if " -c src/pc/xacheck/xacheck.c " in c][0]
    link = [c for c in cmds if " -o build/pc/pc_xacheck " in c][0]
    work = scratch_dir("xacheck-variant")
    obj, exe = work / "xacheck.o", work / "pc_xacheck"
    words = shlex.split(cc)
    words = [f'-DPC_REPO_ROOT="{root}"' if w.startswith("-DPC_REPO_ROOT=") else w for w in words]
    words[words.index("-o") + 1] = str(obj)
    words[words.index("-MF") + 1] = str(work / "xacheck.d")
    subprocess.run(words, cwd=ROOT, check=True)
    lw = shlex.split(link)
    lw[lw.index("-o") + 1] = str(exe)
    lw[lw.index("build/pc/obj/src/pc/xacheck/xacheck.o")] = str(obj)
    subprocess.run(lw, cwd=ROOT, check=True)
    return exe


def test_pc_xacheck_refuses_a_symlinked_build_directory(xacheck, scratch_dir):
    run, _work, _tmp = xacheck
    for target in (".", "docs"):
        root = scratch_dir("xacheck-root").resolve()
        (root / "docs").mkdir()
        if target == ".":
            (root / "build").symlink_to(root)
        else:
            (root / "build").symlink_to(root / "docs")
        exe = build_variant(root, scratch_dir)
        for d in (root / "build", root / "docs", root, "build"):
            code, out = run(d, program=exe)
            assert code == 2, (target, d, out)
        assert list(root.glob("**/*.pcm")) == [], target
    # the same program with a plain build/ works, so the refusals above are the link's
    root = scratch_dir("xacheck-root").resolve()
    (root / "build").mkdir()
    exe = build_variant(root, scratch_dir)
    assert run(root / "build", program=exe)[0] == 0 and (root / "build" / "f01c00.pcm").is_file()


def test_pc_xacheck_never_follows_or_truncates_a_link(xacheck, scratch_dir):
    run, work, tmp = xacheck
    keep = scratch_dir("xacheck-victim")                 # the victim and the output directory: one filesystem, so the hard link works
    victim = keep / "victim"
    victim.write_bytes(b"precious")
    (work / "f01c00.pcm").symlink_to(victim)
    assert run(work)[0] == 1 and victim.read_bytes() == b"precious"         # the output file is a link
    (work / "f01c00.pcm").unlink()
    (work / "f01c00.pcm").symlink_to(keep / "created")
    assert run(work)[0] == 1 and not (keep / "created").exists()            # a dangling one
    (work / "f01c00.pcm").unlink()
    (work / "f01c00.pcm").hardlink_to(victim)
    assert run(work)[0] == 1 and victim.read_bytes() == b"precious"         # a second hard link
    (work / "f01c00.pcm").unlink()
    link_dir = scratch_dir("xacheck-link")
    link_dir.rmdir()
    link_dir.symlink_to(tmp)
    try:
        assert run(link_dir)[0] == 2 and list(tmp.glob("*.pcm")) == []      # the directory is a link out of build/
        sub = work / "sub"
        sub.symlink_to(tmp)
        assert run(sub)[0] == 2 and list(tmp.glob("*.pcm")) == []           # a link below build/
    finally:
        link_dir.unlink()
        link_dir.mkdir()
