"""The PC side of the boot-rung RAM comparison: the C writer's files (src/pc/runtime/ramhash.c, written by `pc_cdtest`'s exetest.c into
build/pc/cdtest-work/) against the Python reference (tools/pc/redux_ramhash.py's FNV-1a and the comparer's reader), and the runner
`tools/pc/ramhash_run.py`. Needs `make pc` for the C files (those tests are skipped without them); no game data."""
import json
import os
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import game_run  # noqa: E402
import ramhash_compare as rc  # noqa: E402
import ramhash_run  # noqa: E402
import redux_ramhash as rr  # noqa: E402

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its tests share build/pc/ramhash-test-run and the pc_game outputs in build/pc/cdtest-work (a test asserts no `.pcout-*` is left there), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("pc_ramhash_work")

WORK = ROOT / "build" / "pc" / "cdtest-work"
SAMPLE, PARTIAL = WORK / "ramhash-sample.json", WORK / "ramhash-partial.json"
needs_c = pytest.mark.skipif(not (SAMPLE.is_file() and PARTIAL.is_file()), reason="run `make pc-test` first (pc_cdtest writes the files)")
MASK_SAMPLE, MASK_FILE = WORK / "ramhash-mask-sample.json", WORK / "ramhash-mask-sample.mask"
MASK_LINES = WORK / "ramhash-mask-sample.lines.json"
needs_mask = pytest.mark.skipif(not (MASK_SAMPLE.is_file() and MASK_FILE.is_file()), reason="run `make pc-test` first (pc_cdtest writes the files)")
WINDOW_PAGE = (0x80100000 - rr.RAM_BASE) // rr.PAGE_SIZE


@pytest.fixture(autouse=True)
def ranges_only_default(tmp_path_factory, monkeypatch):
    """The synthetic files here were hashed without word masks and there is no ELF: the comparer's default list is the shipped one's
    `ranges:` alone (the word masks have their own tests below and in tests/test_ramhash_mask.py)."""
    f = tmp_path_factory.mktemp("excl") / "ranges.yaml"
    shipped = yaml.safe_load((ROOT / "config" / "pc_ram_excluded.yaml").read_text())
    f.write_text(yaml.safe_dump({"version": shipped["version"], "ranges": shipped["ranges"]}))
    monkeypatch.setattr(rc, "EXCLUDED_FILE", f)


def formula_ram(window_word=None):
    """The RAM image exetest.c fills: word g = (g + 1) * 0x9E3779B1 mod 2^32, little endian; the window word replaced when given."""
    words = [((g + 1) * 0x9E3779B1) & 0xFFFFFFFF for g in range(rr.RAM_SIZE // 4)]
    if window_word is not None:
        words[(0x80100000 - rr.RAM_BASE) // 4] = window_word
    import struct
    return struct.pack(f"<{len(words)}I", *words)


@needs_c
def test_the_sample_file_holds_the_python_references_page_hashes():
    doc = json.loads(SAMPLE.read_text())
    assert doc["side"] == "pc" and doc["pc"]["complete"] is True and doc["selection"] == {"max_checkpoints": None, "margin": 1}
    assert doc["hash"]["definition"] == rr.HASH_DEFINITION                       # the same text, so the comparer accepts it
    before, after = rr.page_hashes(formula_ram()), rr.page_hashes(formula_ram(0x14))
    assert before != after and [i for i in range(rr.PAGES) if before[i] != after[i]] == [WINDOW_PAGE]
    cps = doc["checkpoints"]
    assert [(c["n"], c["kind"], c["frame"], c["window"], c["stage"], c["state"]) for c in cps] == [
        (0, "main", 0, "0x80010160", 0, "PC"), (1, "cd_finish", 11, "0x80010160", -1, "PC"),
        (2, "cd_finish", 22, "0x00000014", 1, "PC"), (3, "cd_finish", 33, "0x00000014", 1, "PC")]
    assert cps[0]["pages"] == before and cps[1]["pages"] == before and cps[2]["pages"] == after and cps[3]["pages"] == after


@needs_c
def test_the_comparer_reads_the_c_files_and_the_partial_one_is_valid_json():
    full, part = rc.load_hashes(SAMPLE), rc.load_hashes(PARTIAL)
    assert sorted(full["checkpoints"]) == [0, 1, 2, 3] and sorted(part["checkpoints"]) == [0, 1]
    assert full["side"] == part["side"] == "pc"
    doc = json.loads(PARTIAL.read_text())               # what a run that aborted after checkpoint 1 leaves
    assert doc["pc"]["complete"] is False and len(doc["checkpoints"]) == 2
    assert part["checkpoints"][1]["pages"] == full["checkpoints"][1]["pages"]


@needs_c
def test_compare_the_sample_with_itself_and_with_a_changed_page(tmp_path, capsys):
    other = json.loads(SAMPLE.read_text())
    assert rc.main([str(SAMPLE), str(SAMPLE)]) == 0
    other["checkpoints"][1]["pages"][0xA0] = "deadbeef"
    p = tmp_path / "other.json"
    p.write_text(json.dumps(other))
    assert rc.main([str(SAMPLE), str(p)]) == 1
    # the partial file against the full one: only the common checkpoints with --common, an error without
    assert rc.main([str(SAMPLE), str(PARTIAL), "--common"]) == 0
    assert rc.main([str(SAMPLE), str(PARTIAL)]) != 0


LINES = WORK / "ramhash-sample.lines.json"
needs_lines = pytest.mark.skipif(not LINES.is_file(), reason="run `make pc-test` first (pc_cdtest writes the lines sample)")


def line_hashes_ref(ram):
    """Per 64-byte line, the Python reference's hash (a function of the formula RAM), as 64 x 8 hex digits per page."""
    import struct
    out = []
    for p in range(rr.PAGES):
        out.append("".join(f"{rr.fnv1a_words(ram[p * 4096 + 64 * i:p * 4096 + 64 * i + 64]):08x}" for i in range(64)))
    return out


@needs_c
@needs_lines
def test_the_lines_sample_holds_the_python_references_line_hashes():
    doc = json.loads(LINES.read_text())
    assert doc["schema"] == 1 and doc["kind"] == "lines" and doc["side"] == "pc"
    assert doc["hash"]["definition"] == rr.LINES_DEFINITION and doc["hash"]["line_size"] == 64 and doc["hash"]["lines_per_page"] == 64
    before, after = line_hashes_ref(formula_ram()), line_hashes_ref(formula_ram(0x14))
    changed = [i for i in range(rr.PAGES) if before[i] != after[i]]
    assert changed == [WINDOW_PAGE] and [i for i in range(64) if before[WINDOW_PAGE][i * 8:i * 8 + 8] != after[WINDOW_PAGE][i * 8:i * 8 + 8]] == [0]
    cps = doc["checkpoints"]
    assert [c["n"] for c in cps] == [0, 1, 2, 3]
    assert cps[0]["pages"] == before and cps[1]["pages"] == before and cps[2]["pages"] == after and cps[3]["pages"] == after


@needs_c
@needs_lines
def test_the_comparer_narrows_the_sample_to_the_window_words_line(tmp_path, capsys):
    """The page files of the sample with checkpoint 2's window page changed against the unchanged: one differing line, 0x80100000."""
    full = json.loads(SAMPLE.read_text())
    other = json.loads(SAMPLE.read_text())
    other["checkpoints"][2]["pages"][WINDOW_PAGE] = "deadbeef"
    lines_other = json.loads(LINES.read_text())
    pg = lines_other["checkpoints"][2]["pages"][WINDOW_PAGE]
    lines_other["checkpoints"][2]["pages"][WINDOW_PAGE] = "cafef00d" + pg[8:]
    paths = {}
    for name, d in (("a.json", full), ("b.json", other), ("la.json", json.loads(LINES.read_text())), ("lb.json", lines_other)):
        paths[name] = tmp_path / name
        paths[name].write_text(json.dumps(d))
    assert rc.main([str(paths["a.json"]), str(paths["b.json"]), "--lines-redux", str(paths["la.json"]), "--lines-pc", str(paths["lb.json"]),
                    "--elf", str(tmp_path / "none.elf")]) == 1
    out = capsys.readouterr().out
    assert "1 differing line in 1 range of 1 differing page" in out and "0x80100000-0x8010003F (1 line)" in out


# --- the runner ---------------------------------------------------------------------------------------------------------------------

def test_exe_sha1_comes_from_the_disc_config(tmp_path):
    assert len(game_run.exe_sha1()) == 40
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "disc.us.yaml").write_text("files:\n  ROCK_NEO.EXE: " + "AB" * 20 + "\n")
    assert game_run.exe_sha1(tmp_path) == "ab" * 20                        # lowercased
    (tmp_path / "config" / "disc.us.yaml").write_text("files:\n  ROCK_NEO.EXE: nothex\n")
    with pytest.raises(game_run.SetupError, match="40 hex"):
        game_run.exe_sha1(tmp_path)
    (tmp_path / "config" / "disc.us.yaml").write_text("files: {}\n")
    with pytest.raises(game_run.SetupError, match="no SHA-1"):
        game_run.exe_sha1(tmp_path)


def test_disc_args_pass_the_image_and_the_sha_or_skip(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "disc.us.yaml").write_text("files:\n  ROCK_NEO.EXE: " + "cd" * 20 + "\n")
    with pytest.raises(game_run.SetupError, match="^skipped: the disc image"):
        game_run.disc_args("disks/us/MML.cue", [], tmp_path)
    (tmp_path / "disks" / "us").mkdir(parents=True)
    (tmp_path / "disks" / "us" / "MML.cue").write_text("")
    assert game_run.disc_args("disks/us/MML.cue", [], tmp_path) == ["--cue", str(tmp_path / "disks/us/MML.cue"), "--exe-sha1", "cd" * 20]
    # an explicit --cue / --exe-sha1 of the caller is not repeated
    assert game_run.disc_args("x", ["--cue", "y"], tmp_path) == ["--exe-sha1", "cd" * 20]
    assert game_run.disc_args("x", ["--cue", "y", "--exe-sha1", "z"], tmp_path) == []
    assert game_run.disc_args("disks/us/MML.cue", ["--exe-sha1", "z"], tmp_path) == ["--cue", str(tmp_path / "disks/us/MML.cue")]


def test_a_setup_error_of_the_program_is_not_a_stop():
    ok, msg = game_run.classify(2, "pc_game: setup error: cannot open the image: no such file\n")
    assert not ok and msg == "pc-game: setup error: cannot open the image: no such file"
    ok, msg = game_run.classify(2, "something else entirely\n")
    assert not ok and "setup error" not in msg


def fake_program(tmp_path, body):
    p = tmp_path / "prog.sh"
    p.write_text("#!/bin/sh\n" + body)
    p.chmod(0o755)
    return p


def test_ramhash_run_refuses_a_missing_program_and_a_missing_redux_file(tmp_path, capsys):
    assert ramhash_run.main(["--program", "build/pc/does-not-exist"]) == 2
    assert "not found" in capsys.readouterr().err
    out = ROOT / "build" / "pc" / "ramhash-test-missing"
    out.mkdir(parents=True, exist_ok=True)
    try:
        assert ramhash_run.main(["--out", "build/pc/ramhash-test-missing", "--program", str(fake_program(tmp_path, "exit 0\n"))]) == 2
        assert "redux_ramhash.py" in capsys.readouterr().err
    finally:
        for f in out.iterdir():
            f.unlink()
        out.rmdir()


def test_ramhash_run_refuses_an_output_outside_build(tmp_path, capsys):
    assert ramhash_run.main(["--out", str(tmp_path), "--program", str(fake_program(tmp_path, "exit 0\n"))]) == 2
    assert "build" in capsys.readouterr().err


@pytest.fixture
def run_dir():
    out = ROOT / "build" / "pc" / "ramhash-test-run"
    out.mkdir(parents=True, exist_ok=True)
    yield out
    for f in out.iterdir():
        f.unlink()
    out.rmdir()


def redux_like(path, n, bios=None):
    d = json.loads(SAMPLE.read_text())
    d["side"] = "redux"
    if bios is not None:
        d["redux"] = {"commit": "abc1234", "bios": bios}
    d["checkpoints"] = d["checkpoints"][:n]
    path.write_text(json.dumps(d))


@needs_c
def test_ramhash_run_outcomes(tmp_path, run_dir, capsys, monkeypatch):
    # a stand-in `pc_game` writes the first two checkpoints of the sample and stops like a closure stub; the disc is skipped away
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra, root=ROOT: [])
    redux_like(run_dir / "redux.json", 4)
    argv = ["--out", "build/pc/ramhash-test-run"]
    stop = 'echo "pc_missing_lib: SsInit (0x8006B594, a Psy-Q library function with no HLE)" >&2\nkill -ABRT $$\n'
    prog = fake_program(tmp_path, f'f=""; while [ $# -gt 0 ]; do [ "$1" = --ramhash ] && f="$2"; shift; done\ncp {PARTIAL} "$f"\n{stop}')
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 0
    out = capsys.readouterr().out
    assert "pc-ramhash: PC reached 2 of 4 checkpoints (stopped at pc_missing_lib: SsInit" in out and "pc-ramhash: PASS (" in out
    assert "Redux's hashes: BIOS unknown (not recorded in the file))" in out.splitlines()[-1]      # a file from before the field
    # the BIOS the Redux file was recorded on is in the PASS line
    redux_like(run_dir / "redux.json", 4, "SCPH-7001 (US) (502224b6)")
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 0
    assert "Redux's hashes: BIOS SCPH-7001 (US) (502224b6))" in capsys.readouterr().out.splitlines()[-1]
    # the same, but a page differs in what the PC wrote
    d = json.loads(PARTIAL.read_text())
    d["checkpoints"][0]["pages"][0xA0] = "00000001"
    bad = tmp_path / "bad.json"
    bad.write_text(json.dumps(d))
    prog = fake_program(tmp_path, f'f=""; while [ $# -gt 0 ]; do [ "$1" = --ramhash ] && f="$2"; shift; done\ncp {bad} "$f"\n{stop}')
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 1
    assert "pc-ramhash: FAIL (a checkpoint both sides reached differs)" in capsys.readouterr().out
    # an abort that is not a stub is a failure even when the checkpoints match
    prog = fake_program(tmp_path, f'f=""; while [ $# -gt 0 ]; do [ "$1" = --ramhash ] && f="$2"; shift; done\ncp {PARTIAL} "$f"\nkill -SEGV $$\n')
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 1
    assert "FAIL (the PC run failed" in capsys.readouterr().out
    # no result file: died before checkpoint 0; and a stale pc.json is removed first
    (run_dir / "pc.json").write_text("stale")
    prog = fake_program(tmp_path, "exit 0\n")
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 1
    assert "wrote no result file" in capsys.readouterr().out and not (run_dir / "pc.json").exists()
    # the program's own setup error is exit 2
    prog = fake_program(tmp_path, 'echo "pc_game: setup error: no image" >&2\nexit 2\n')
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 2
    # a hang is caught by the timeout
    prog = fake_program(tmp_path, "exec sleep 60\n")
    assert ramhash_run.main([*argv, "--program", str(prog), "--timeout", "0.5"]) == 1
    assert "no exit within 0.5 s: hang" in capsys.readouterr().out


@needs_c
@needs_lines
def test_ramhash_run_line_mode(tmp_path, run_dir, capsys, monkeypatch):
    """With redux.lines.json present the runner passes --ramlines and the comparer narrows; without it a note says pages only."""
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra, root=ROOT: [])
    redux_like(run_dir / "redux.json", 4)
    argv = ["--out", "build/pc/ramhash-test-run"]
    d = json.loads(PARTIAL.read_text())
    d["checkpoints"][1]["pages"][0xA0] = "00000001"
    bad = tmp_path / "bad.json"
    bad.write_text(json.dumps(d))
    lines = json.loads(LINES.read_text())
    lines["side"] = "redux"
    lines["checkpoints"] = lines["checkpoints"][:4]                  # the same checkpoints as redux.json (redux_like keeps 4)
    (run_dir / "redux.lines.json").write_text(json.dumps(lines))
    pcl = json.loads(LINES.read_text())
    pcl["checkpoints"] = pcl["checkpoints"][:2]                      # and as the stand-in's pc.json (PARTIAL holds 2)
    g = pcl["checkpoints"][1]["pages"][0xA0]
    pcl["checkpoints"][1]["pages"][0xA0] = g[:8 * 5] + "ffffffff" + g[8 * 6:]
    badl = tmp_path / "badl.json"
    badl.write_text(json.dumps(pcl))
    body = (f'f=""; l=""; while [ $# -gt 0 ]; do [ "$1" = --ramhash ] && f="$2"; [ "$1" = --ramlines ] && l="$2"; shift; done\n'
            f'cp {bad} "$f"\n[ -n "$l" ] && cp {badl} "$l"\necho "pc_missing_lib: SsInit (0x8006B594, x)" >&2\nkill -ABRT $$\n')
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 1
    out = capsys.readouterr().out
    assert "1 differing line in 1 range of 1 differing page" in out and "0x800A0140-0x800A017F (1 line)" in out
    assert (run_dir / "lines.txt").is_file() and "checkpoint 1" in (run_dir / "lines.txt").read_text()
    (run_dir / "redux.lines.json").unlink()
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 1
    out = capsys.readouterr().out
    assert "pages only, no line narrowing" in out and "differing line" not in out and not (run_dir / "lines.txt").exists()


def line_mode_setup(tmp_path, run_dir, monkeypatch, redux_line_cps=4):
    """redux.json (4 checkpoints) and redux.lines.json (`redux_line_cps`) in the run directory; returns the stand-in program's body
    writing PARTIAL (2 checkpoints) and, when `$MML_TEST_LINES` is not `none`, the two-checkpoint line file."""
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra, root=ROOT: [])
    redux_like(run_dir / "redux.json", 4)
    lines = json.loads(LINES.read_text())
    lines["side"] = "redux"
    cps = lines["checkpoints"]
    while len(cps) < redux_line_cps:                                 # more than the sample has: copies with the next numbers
        cps.append({**cps[-1], "n": len(cps)})
    lines["checkpoints"] = cps[:redux_line_cps]
    (run_dir / "redux.lines.json").write_text(json.dumps(lines))
    pcl = json.loads(LINES.read_text())
    pcl["checkpoints"] = pcl["checkpoints"][:2]
    good = tmp_path / "pcl.json"
    good.write_text(json.dumps(pcl))
    return (f'f=""; l=""; while [ $# -gt 0 ]; do [ "$1" = --ramhash ] && f="$2"; [ "$1" = --ramlines ] && l="$2"; shift; done\n'
            f'cp {PARTIAL} "$f"\n[ -n "$l" ] && [ "$MML_TEST_LINES" != none ] && cp {good} "$l"\n'
            f'echo "pc_missing_lib: SsInit (0x8006B594, x)" >&2\nkill -ABRT $$\n')


@needs_c
@needs_lines
def test_line_mode_without_a_pc_lines_file_is_a_setup_error_not_a_fallback(tmp_path, run_dir, capsys, monkeypatch):
    body = line_mode_setup(tmp_path, run_dir, monkeypatch)
    argv = ["--out", "build/pc/ramhash-test-run"]
    monkeypatch.setenv("MML_TEST_LINES", "none")
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 2
    cap = capsys.readouterr()
    assert "line mode is on" in cap.err and "pc.lines.json" in cap.err and "PASS" not in cap.out
    monkeypatch.setenv("MML_TEST_LINES", "yes")
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 0      # with it, the same run passes
    assert "pc-ramhash: PASS" in capsys.readouterr().out


@needs_c
@needs_lines
def test_line_mode_with_a_line_file_that_does_not_cover_its_page_file_is_exit_2(tmp_path, run_dir, capsys, monkeypatch):
    argv = ["--out", "build/pc/ramhash-test-run"]
    monkeypatch.setenv("MML_TEST_LINES", "yes")
    # Redux's line file stops at checkpoint 2 while redux.json has 4 (a stale or truncated file)
    body = line_mode_setup(tmp_path, run_dir, monkeypatch, redux_line_cps=3)
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 2
    err = capsys.readouterr().err
    assert "redux.json" in err and "no line hashes for checkpoint(s) [3]" in err
    # and one with an extra checkpoint
    body = line_mode_setup(tmp_path, run_dir, monkeypatch, redux_line_cps=5)
    assert ramhash_run.main([*argv, "--program", str(fake_program(tmp_path, body))]) == 2
    assert "line hashes for checkpoint(s) [4] the page file does not have" in capsys.readouterr().err


@needs_c
@needs_lines
@pytest.mark.parametrize("name", ["lines.txt", "pc.lines.json", "pc.json"])
def test_the_runner_refuses_a_hard_linked_output_before_starting_the_program(tmp_path, run_dir, capsys, monkeypatch, name):
    body = line_mode_setup(tmp_path, run_dir, monkeypatch)
    # the second name must be on the output directory's file system (tmp_path may be another mount: EXDEV), so the source lies next to it
    precious = run_dir.parent / "ramhash-test-precious.txt"
    precious.write_text("keep me\n")
    try:
        os.link(precious, run_dir / name)
        marker = tmp_path / "ran"
        prog = fake_program(tmp_path, f"touch {marker}\n{body}")
        assert ramhash_run.main(["--out", "build/pc/ramhash-test-run", "--program", str(prog)]) == 2
        assert "hard links" in capsys.readouterr().err and not marker.exists() and precious.read_text() == "keep me\n"
    finally:
        precious.unlink(missing_ok=True)


# --- start-up errors of the real program, on the synthetic images pc_cdtest's exetest.c writes ------------------------------------------

PROGRAM = ROOT / "build" / "pc" / "pc_game"
needs_game = pytest.mark.skipif(not (PROGRAM.is_file() and (WORK / "short-file.cue").is_file() and (WORK / "exe.cue").is_file()),
                                reason="run `make pc-test` first (pc_game and the synthetic images)")
# image -> what the setup-error line names: a whole-sector truncation (in the EXE, in the root directory, in the volume descriptor), an
# extent past the end of a whole-length image, a negative extent
BAD_DISCS = {
    "short-file": "ROCK_NEO.EXE: sectors 20..25 lie outside the image (25 sectors)",
    "short-root": "the root directory: sectors 17..17 lie outside the image (17 sectors)",
    "short-pvd": "the primary volume descriptor: sectors 16..16 lie outside the image (16 sectors)",
    "pasteof": "sectors 98..103 lie outside the image (100 sectors)",
    "negative": "sectors -16..-11 lie outside the image",
}


def run_game(*args):
    import subprocess
    return subprocess.run([str(PROGRAM), "--no-card1", *args], capture_output=True, text=True, timeout=30, env={"MML_PC_MISSING": "abort"})


@needs_game
@pytest.mark.parametrize("stem", sorted(BAD_DISCS))
def test_the_program_reports_a_bad_disc_as_a_setup_error(stem):
    p = run_game("--cue", str(WORK / f"{stem}.cue"))
    assert p.returncode == 2, (p.returncode, p.stderr)                   # not an abort (-6): the drive model's fatal was not reached
    assert p.stderr.startswith("pc_game: setup error: ROCK_NEO.EXE: ") and BAD_DISCS[stem] in p.stderr, p.stderr
    assert "ps1:" not in p.stderr


@needs_game
@pytest.mark.parametrize("stem", sorted(BAD_DISCS))
def test_the_runner_classifies_a_bad_disc_as_exit_2_not_1(stem, capsys):
    log = "build/pc/cdtest-work/game_run-test.log"
    assert game_run.main(["--program", "build/pc/pc_game", "--log", log, "--", "--cue", str(WORK / f"{stem}.cue")]) == 2
    out = capsys.readouterr().out
    assert out.startswith("pc-game: setup error: ROCK_NEO.EXE: ") and BAD_DISCS[stem] in out and "FAIL" not in out


@needs_game
def test_a_setup_error_comes_before_any_game_code_and_a_wrong_sha_is_one_too():
    p = run_game("--cue", str(WORK / "exe.cue"), "--exe-sha1", "0" * 40)
    assert p.returncode == 2 and "another SHA-1" in p.stderr


@needs_game
def test_an_unusable_ramhash_output_is_a_setup_error_before_main_runs():
    # the review's repro: a 256-character base name; the image is the synthetic one that loads (no SHA check), so the open is what fails
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(WORK / ("a" * 256 + ".json")))
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: --ramhash/--ramlines: ") and "too long" in p.stderr, (p.returncode, p.stderr)
    assert "ps1:" not in p.stderr
    # a result that is a link is refused (nothing is followed)
    link = WORK / "pg-res-link.json"
    link.unlink(missing_ok=True)
    link.symlink_to("pg-target")
    try:
        p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(link))
    finally:
        link.unlink()
    assert p.returncode == 2 and "setup error: --ramhash/--ramlines: exists and is not a plain file" in p.stderr, (p.returncode, p.stderr)
    assert not (WORK / "pg-target").exists()
    # outside build/
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", "/tmp/x.json")
    assert p.returncode == 2 and "not under" in p.stderr


@needs_game
@pytest.mark.parametrize("kind", ["symlink", "hardlink", "plain"])
def test_an_existing_file_tmp_is_no_longer_touched(kind):
    """The writers used to publish through the fixed FILE.tmp (probe, truncating open, rename): a link there made the open fail, a plain file
    was truncated and renamed away. The temporaries are uniquely named now (outpath.h): FILE.tmp is nobody's, the run starts (no setup
    error), writes its result, and the file that was at FILE.tmp is exactly as it was."""
    out, tmp, other, target = WORK / "pg-ft.json", WORK / "pg-ft.json.tmp", WORK / "pg-ft.other", WORK / "pg-target"
    for f in (out, tmp, other, target):
        f.unlink(missing_ok=True)
    try:
        if kind == "symlink":
            tmp.symlink_to("pg-target")
        elif kind == "hardlink":
            other.write_text("not ours\n")
            os.link(other, tmp)
        else:
            tmp.write_text("not ours\n")
        p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(out))
        assert "setup error" not in p.stderr, (p.returncode, p.stderr)
        assert json.loads(out.read_text())["checkpoints"]            # the run got to checkpoint 0 and wrote it
        assert tmp.is_symlink() == (kind == "symlink") and not target.exists()
        if kind != "symlink":
            assert tmp.read_text() == "not ours\n"
        if kind == "hardlink":
            assert os.stat(tmp).st_nlink == 2
        assert not list(WORK.glob(".pcout-*"))
    finally:
        for f in (out, tmp, other, target):
            f.unlink(missing_ok=True)


@needs_game
def test_a_reserved_temporary_name_is_not_a_result():
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(WORK / ".pcout-abcdef"))
    assert p.returncode == 2 and "setup error: --ramhash/--ramlines: names starting with" in p.stderr, (p.returncode, p.stderr)
    assert not (WORK / ".pcout-abcdef").exists()


@needs_game
def test_ramlines_needs_ramhash_and_an_usable_path():
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramlines", str(WORK / "x.lines.json"))
    assert p.returncode == 2 and "--ramlines needs --ramhash" in p.stderr
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(WORK / "pg-l.json"), "--ramlines", "/tmp/x.lines.json")
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: --ramhash/--ramlines: ") and "not under" in p.stderr, p.stderr
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(WORK / "pg-l.json"), "--ramlines", str(WORK / "pg-l.json"))
    assert p.returncode == 2 and "is the page-hash file" in p.stderr, p.stderr


@needs_game
@pytest.mark.parametrize("spelling", ["same", "dotted"])
def test_two_results_that_are_one_file_are_refused_and_survive(spelling):
    """--ramhash X --ramlines X (or the directory spelled with a "."): one writer would replace the other's file at every checkpoint.
    Refused before any file is touched (exit 2); the file that exists survives byte for byte, and nothing is created next to it."""
    x = WORK / "pg-col.json"
    lines = x if spelling == "same" else f"{WORK}/./pg-col.json"
    x.unlink(missing_ok=True)
    try:
        x.write_text("an earlier result\n")
        p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", str(x), "--ramlines", str(lines))
        assert p.returncode == 2 and "setup error: --ramhash/--ramlines: " in p.stderr and "is the page-hash file" in p.stderr, (p.returncode, p.stderr)
        assert x.read_text() == "an earlier result\n"
        assert sorted(f.name for f in WORK.glob("pg-col.json*")) == [x.name] and not list(WORK.glob(".pcout-*"))
    finally:
        x.unlink(missing_ok=True)


@needs_game
def test_a_write_failure_at_checkpoint_0_is_a_setup_error():
    """The open succeeds (an empty probe file is no write), checkpoint 0's ~6 KB do not: the file size limit makes the write fail with
    EFBIG (SIGXFSZ ignored). Before any game code runs, so the program ends with the setup-error line and exit 2, not an abort."""
    import resource
    import signal
    import subprocess

    def limits():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (1000, 1000))
    out = WORK / "pg-limit.json"
    out.unlink(missing_ok=True)
    p = subprocess.run([str(PROGRAM), "--no-card1", "--cue", str(WORK / "exe.cue"), "--ramhash", str(out)], capture_output=True, text=True, timeout=30,
                       preexec_fn=limits, env={"MML_PC_MISSING": "abort"})
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: --ramhash: writing "), (p.returncode, p.stderr)
    assert not out.exists() and not (WORK / "pg-limit.json.tmp").exists() and not list(WORK.glob(".pcout-*"))


# --- one run's outputs are validated together: a --dump-frame destination can never be a RAM output ---------------------------------------

AV_NAMES = ("page result", "lines result")


def av_paths():
    """the two names pc_game's RAM writers publish for --ramhash pg-av.json --ramlines pg-av.lines.json, in AV_NAMES' order"""
    return [WORK / "pg-av.json", WORK / "pg-av.lines.json"]


def av_clean():
    for f in WORK.glob("pg-av*"):
        f.unlink()
    for f in WORK.glob(".pcout-*"):
        f.unlink()


def run_game_nocore(*args):
    import resource
    import subprocess

    def limits():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    return subprocess.run([str(PROGRAM), "--no-card1", *args], capture_output=True, text=True, timeout=60, preexec_fn=limits, env={"MML_PC_MISSING": "abort"})


@needs_game
@pytest.mark.parametrize("spelling", ["as-written", "dotted"])
@pytest.mark.parametrize("which", range(2), ids=AV_NAMES)
@pytest.mark.parametrize("order", ["dump-last", "dump-first"])
def test_a_dump_that_is_a_ram_output_is_refused_before_anything_is_touched(which, spelling, order):
    """The review's repro: `--ramhash X --dump-frame 1 X` (and, with the old fixed temporary, X.tmp) was accepted, the RAM writer then
    truncated and renamed the PNG away. Now every destination of the run is resolved and compared first: exit 2, the file that was
    there is unchanged, and nothing else is created."""
    av_clean()
    paths = av_paths()
    dest = paths[which] if spelling == "as-written" else Path(f"{WORK}/../{WORK.name}/./{paths[which].name}")
    try:
        paths[which].write_text("a file that must survive\n")
        ram = ["--ramhash", str(paths[0]), "--ramlines", str(paths[1])]
        dump = ["--dump-frame", "1", str(dest)]
        p = run_game_nocore("--cue", str(WORK / "exe.cue"), *(ram + dump if order == "dump-last" else dump + ram))
        assert p.returncode == 2, (p.returncode, p.stderr)
        assert p.stderr.startswith("pc_game: setup error: the picture: --dump-frame 1: ") and "RAM hash" in p.stderr, p.stderr
        assert "dumped vblank" not in p.stdout and "ps1:" not in p.stderr
        assert paths[which].read_text() == "a file that must survive\n"
        assert sorted(f.name for f in WORK.glob("pg-av*")) == [paths[which].name]
        assert not list(WORK.glob(".pcout-*"))
    finally:
        av_clean()


def long_dest(total, suffix=".json"):
    """A destination whose absolute path is `total` characters wherever the checkout lives (the review's case: 254), and what the test owns
    of it: `(dest, owned)`. The base name is at most 120 characters (within the RAM writer's limit, NAME_MAX less the 4 of the temporary
    file's suffix, whatever the length of WORK) and the rest of the length goes into a directory under WORK (`r4-long-dir-<pid>-a...a`),
    so the same three lengths are tested in a checkout with a short path and one with a long one. Both carry this process's id: nothing
    is shared with another run. The directory is reserved with a plain `mkdir` (an existing entry of that name, a symlink included, is an
    error, never reused); when there is no directory (a very long checkout path) `dest` and its `.tmp` must not exist. `owned` is the one
    thing `drop_long_dest` may remove: the directory, or the destination's two files."""
    pid = os.getpid()
    stem = f"r4-long-{pid}-"
    dir_stem = f"r4-long-dir-{pid}-"
    name_len = max(len(stem) + len(suffix) + 1, min(120, total - len(str(WORK)) - 3))
    dir_len = total - len(str(WORK)) - 2 - name_len
    if dir_len < len(dir_stem) + 1:                          # a very long checkout path: the name takes the rest
        name_len, dir_len = total - len(str(WORK)) - 1, 0
    name = stem + "a" * (name_len - len(stem) - len(suffix)) + suffix
    if dir_len:
        where = WORK / (dir_stem + "a" * (dir_len - len(dir_stem)))
        where.mkdir()                                        # FileExistsError: refused, nothing reused
        owned = [where]
    else:
        where = WORK
        owned = [where / name, where / (name + ".tmp")]
        for f in owned:
            assert not os.path.lexists(f), f"{f} exists: not ours"
    dest = where / name
    assert len(str(dest)) == total and len(name) <= 251
    return dest, owned


def drop_long_dest(owned):
    """Removes what `long_dest` reserved and nothing else: its directory (made by it, so everything in it is the test's) or its two files."""
    import shutil
    for f in owned:
        if f.is_dir() and not f.is_symlink():
            shutil.rmtree(f)
        else:
            f.unlink(missing_ok=True)


@needs_game
@pytest.mark.parametrize("total", [200, 254, 290])
@pytest.mark.parametrize("case", ["dump-is-ram-result", "dump-twice", "ram-collide"])
def test_a_long_destination_keeps_the_reason_of_its_refusal(total, case):
    """P2 of the r3 review: the messages put the path first, so a long valid destination pushed the reason out of the buffer (the output
    ended after the path). Reason first, path last: exit 2, a recognisable reason in stderr, nothing created, a file that was there
    unchanged."""
    dest, owned = long_dest(total)
    # WORK's own entries and every entry of the destination's directory, temporary names included
    stray = lambda: (sorted(f.name for f in WORK.glob("r4-long-*")) + sorted(f.name for f in WORK.glob(".pcout-*"))
                     + sorted(f.name for f in dest.parent.iterdir()))
    keep = dest
    args = {
        "dump-is-ram-result": ["--ramhash", str(dest), "--dump-frame", "1", str(dest)],
        "dump-twice": ["--dump-frame", "1", str(dest), "--dump-frame", "2", str(dest)],
        "ram-collide": ["--ramhash", str(dest), "--ramlines", str(dest)],
    }[case]
    reason = {"dump-is-ram-result": "RAM hash", "dump-twice": "destination is the one of dump 1",
              "ram-collide": "is the page-hash file"}[case]
    try:
        keep.write_text("a file that must survive\n")
        before = stray()
        p = run_game_nocore("--cue", str(WORK / "exe.cue"), *args)
        assert p.returncode == 2, (p.returncode, p.stderr)
        assert p.stderr.startswith("pc_game: setup error: ") and reason in p.stderr, p.stderr
        assert "dumped vblank" not in p.stdout and "ps1:" not in p.stderr
        assert keep.read_text() == "a file that must survive\n"
        assert stray() == before
    finally:
        drop_long_dest(owned)


@needs_game
def test_a_dump_that_is_a_ram_output_is_refused_with_nothing_there_before():
    for name in (0,):
        av_clean()
        paths = av_paths()
        p = run_game_nocore("--cue", str(WORK / "exe.cue"), "--ramhash", str(paths[0]), "--dump-frame", "1", str(paths[name]))
        assert p.returncode == 2 and "RAM hash" in p.stderr, (p.returncode, p.stderr)
        assert not list(WORK.glob("pg-av*")) and not list(WORK.glob(".pcout-*"))
    # without --ramlines the lines names are not the run's: an ordinary destination
    p = run_game_nocore("--cue", str(WORK / "exe.cue"), "--ramhash", str(av_paths()[0]), "--dump-frame", "1", str(av_paths()[1]))
    try:
        assert "RAM hash" not in p.stderr and (WORK / "pg-av.lines.json").is_file()
        assert (WORK / "pg-av.lines.json").read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
    finally:
        av_clean()


@needs_game
def test_a_run_with_all_three_outputs_and_no_collision_writes_them_all():
    av_clean()
    paths = av_paths()
    dump = WORK / "pg-av.dump.png"
    try:
        # next to the RAM names but not one of them (a name like the old fixed temporary is an ordinary destination now)
        dump2 = WORK / "pg-av.json.tmp"
        p = run_game_nocore("--cue", str(WORK / "exe.cue"), "--ramhash", str(paths[0]), "--ramlines", str(paths[1]), "--dump-frame", "1",
                            str(dump), "--dump-frame", "1", str(dump2))
        # the synthetic image has no real game behind main: the run ends in an abort after the vblank, as run_game's other tests accept
        assert p.returncode != 2 and "setup error" not in p.stderr, (p.returncode, p.stderr)
        assert "dumped vblank 1" in p.stdout, p.stdout
        page = json.loads(paths[0].read_text())
        lines = json.loads(paths[1].read_text())
        assert page["checkpoints"] and lines["kind"] == "lines"
        for d in (dump, dump2):
            assert d.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
        assert not list(WORK.glob(".pcout-*"))
    finally:
        av_clean()


# --- the word masks (docs/pc-port/word-masks.md, "Word masks") ------------------------------------------------------------------------------

import ramhash_mask as rm  # noqa: E402

MASK_ENTRIES = [
    {"lo": 0x80001000, "hi": 0x80001007, "class": "kernel", "reason": "r"},
    {"lo": 0x80002010, "hi": 0x80002013, "keep": 0xFFFF, "class": "loader-leftover", "reason": "r", "when_window": 0x14},
    {"lo": 0x80003FFC, "hi": 0x80003FFF, "class": "kernel", "reason": "r"},
]


@needs_c
@needs_mask
def test_the_c_mask_file_is_the_python_text_and_the_masked_hashes_are_the_references():
    """pc_cdtest's mask file is byte for byte what ramhash_mask.py writes for the same entries (so the SHA-1 is the same), and its writer's
    page hashes at a checkpoint with the window word 0 and one with 0x14 equal ramhash_mask.Resolved.apply on the formula RAM."""
    res = rm.resolve(rm.parse_words(MASK_ENTRIES))
    assert MASK_FILE.read_text() == res.mask_text()
    doc = json.loads(MASK_SAMPLE.read_text())
    assert doc["mask"] == {"sha1": res.sha1, "runs": len(res.runs), "words": res.words}
    ram = formula_ram()
    cps = doc["checkpoints"]
    assert [c["n"] for c in cps] == [0, 1]
    for c, window in zip(cps, (0, 0x14)):
        out, masked, viol = res.apply(ram, window)
        assert (c["masked"], c["guard_violations"]) == (masked, viol)
        assert c["pages"] == rr.page_hashes(bytes(out))
    assert (cps[0]["masked"], cps[1]["masked"], cps[1]["guard_violations"]) == (3, 4, 1)
    # the ownership record the C test gave it: two checkpoints, nothing owned; the identity is the record's, and every checkpoint says so
    assert doc["owned"] == {"sha1": rm.owned_sha1([[], []])} and [c["owned_words"] for c in cps] == [0, 0]
    assert cps[0]["pages"] != rr.page_hashes(ram)                               # the masked pages differ from the unmasked ones
    # an unmasked sample says so
    assert json.loads(SAMPLE.read_text())["mask"] is None and all(c["masked"] == 0 for c in json.loads(SAMPLE.read_text())["checkpoints"])


@needs_c
@needs_mask
def test_the_c_lines_file_of_a_masked_run_carries_the_page_files_counts_and_the_line_hashes_of_the_masked_ram():
    """The lines file the C writer wrote beside the masked page file: the same mask and ownership identity, per checkpoint the three
    counts of the page file's checkpoint (the comparer requires them), and line hashes of the masked image."""
    res = rm.resolve(rm.parse_words(MASK_ENTRIES))
    page, lines = json.loads(MASK_SAMPLE.read_text()), json.loads(MASK_LINES.read_text())
    assert lines["mask"] == page["mask"] and lines["owned"] == page["owned"]
    assert [c["n"] for c in lines["checkpoints"]] == [0, 1]
    for lc, pc, window in zip(lines["checkpoints"], page["checkpoints"], (0, 0x14)):
        assert {k: lc[k] for k in ("masked", "guard_violations", "owned_words")} == {k: pc[k] for k in ("masked", "guard_violations", "owned_words")}
        out, _, _ = res.apply(formula_ram(), window)
        assert lc["pages"] == line_hashes_ref(out)
    # and the comparer accepts the pair, reading the counts
    loaded = rc.load_lines(MASK_LINES)
    assert [(loaded[n]["masked"], loaded[n]["violations"], loaded[n]["owned_words"]) for n in (0, 1)] == [(3, 0, 0), (4, 1, 0)]


@needs_c
@needs_mask
def test_the_comparer_accepts_the_c_masked_file_against_the_same_list_and_refuses_the_unmasked_one(tmp_path, capsys):
    y = tmp_path / "w.yaml"
    y.write_text(yaml.safe_dump({"version": 1, "ranges": [], "words": MASK_ENTRIES}))
    # a Redux-side file of the same checkpoints: the C sample with the owned runs a Redux file carries (nothing owned)
    redux = json.loads(MASK_SAMPLE.read_text())
    redux["side"] = "redux"
    for c in redux["checkpoints"]:
        c["owned"] = []
    redux_file = tmp_path / "redux.json"
    redux_file.write_text(json.dumps(redux))
    base = [str(redux_file), str(MASK_SAMPLE), "--excluded", str(y), "--elf", str(tmp_path / "none.elf"), "--objects", str(tmp_path / "none")]
    assert rc.main(base) == 1                                      # checkpoint 1: the guarded word holds the formula's value, a violation
    out = capsys.readouterr().out
    assert "checkpoint 0 main: MATCH" in out and "words masked: kernel 3" in out and "no longer hold the loader's leftover" in out
    assert rc.main([str(MASK_SAMPLE), str(SAMPLE), *base[2:]]) == 2
    assert "hashed with no mask" in capsys.readouterr().err
    # evidence required: a Redux file without its owned runs, or without the ownership identity, is exit 2
    for drop in ("runs", "identity"):
        d = json.loads(redux_file.read_text())
        if drop == "runs":
            del d["checkpoints"][1]["owned"]
        else:
            d["owned"] = None
        (tmp_path / "r2.json").write_text(json.dumps(d))
        assert rc.main([str(tmp_path / "r2.json"), *base[1:]]) == 2
        capsys.readouterr()
    # an owned word on the Redux side that the PC file does not know of is a setup error (the files do not belong together), never a MATCH
    d = json.loads(redux_file.read_text())
    d["checkpoints"][1]["owned"] = [[0x80002010, 1]]
    d["checkpoints"][1]["owned_words"] = 1
    d["checkpoints"][1]["masked"] -= 1
    d["owned"] = {"sha1": rm.owned_sha1([[], [(0x80002010, 1)]])}
    (tmp_path / "r3.json").write_text(json.dumps(d))
    assert rc.main([str(tmp_path / "r3.json"), *base[1:]]) == 2
    assert "ownership record" in capsys.readouterr().err
    # a C file with a field removed (per checkpoint, the three required fields of a masked file)
    for field in ("masked", "guard_violations", "owned_words"):
        d = json.loads(MASK_SAMPLE.read_text())
        del d["checkpoints"][1][field]
        (tmp_path / "c2.json").write_text(json.dumps(d))
        assert rc.main([base[0], str(tmp_path / "c2.json"), *base[2:]]) == 2
        capsys.readouterr()


# --- the runner and the mask --------------------------------------------------------------------------------------------------

@needs_c
@needs_mask
def test_ramhash_run_hands_the_recorded_mask_to_the_program_and_refuses_a_mismatch(tmp_path, run_dir, capsys, monkeypatch):
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra, root=ROOT: [])
    redux_like(run_dir / "redux.json", 2)
    d = json.loads((run_dir / "redux.json").read_text())
    d["mask"] = json.loads(MASK_SAMPLE.read_text())["mask"]
    d["owned"] = {"sha1": rm.owned_sha1([[], []])}
    (run_dir / "redux.json").write_text(json.dumps(d))
    argv = ["--out", "build/pc/ramhash-test-run"]
    prog = fake_program(tmp_path, 'echo "$@" > ' + str(tmp_path / "args.txt") + "\nexit 0\n")
    # no rammask.txt next to redux.json: the run cannot be compared, exit 2 before the program starts
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 2
    assert "rammask.txt" in capsys.readouterr().err and not (tmp_path / "args.txt").exists()
    # a file of another SHA-1
    (run_dir / "rammask.txt").write_text(rm.resolve(rm.parse_words(MASK_ENTRIES[:1])).mask_text())
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 2
    assert "rammask.txt" in capsys.readouterr().err and not (tmp_path / "args.txt").exists()
    # the matching mask but no ownership record: the mask has a guarded run, exit 2 before the program starts
    (run_dir / "rammask.txt").write_text(MASK_FILE.read_text())
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 2
    assert "ramowned.txt" in capsys.readouterr().err and not (tmp_path / "args.txt").exists()
    # a record of another identity
    mask_sha = json.loads(MASK_SAMPLE.read_text())["mask"]["sha1"]
    (run_dir / "ramowned.txt").write_text(rm.owned_text(mask_sha, [[], [(0x80002010, 1)]]))
    assert ramhash_run.main([*argv, "--program", str(prog)]) == 2
    assert "ramowned.txt" in capsys.readouterr().err and not (tmp_path / "args.txt").exists()
    # the matching files: the program gets --rammask and --ramowned
    (run_dir / "ramowned.txt").write_text(rm.owned_text(mask_sha, [[], []]))
    ramhash_run.main([*argv, "--program", str(prog)])
    capsys.readouterr()
    args = (tmp_path / "args.txt").read_text()
    assert "--rammask" in args and "rammask.txt" in args and "--ramowned" in args and "ramowned.txt" in args
    # redux.json without a mask: no --rammask
    d["mask"] = None
    d["owned"] = None
    (run_dir / "redux.json").write_text(json.dumps(d))
    (tmp_path / "args.txt").unlink()
    ramhash_run.main([*argv, "--program", str(prog)])
    capsys.readouterr()
    assert "--rammask" not in (tmp_path / "args.txt").read_text() and "--ramowned" not in (tmp_path / "args.txt").read_text()


@needs_game
def test_pc_game_refuses_a_bad_rammask_before_main_runs():
    bad = WORK / "pg-bad.mask"
    bad.write_text("rammask 1\nsha1 " + "0" * 40 + "\nruns 1 words 1\nrun 0x80001000 1 0x00000000 * 0\nend\n")
    out = str(WORK / "pg-mask-out.json")
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", out, "--rammask", str(bad))
    assert p.returncode == 2 and "--rammask" in p.stderr and "SHA-1" in p.stderr, (p.returncode, p.stderr)
    assert "ps1:" not in p.stderr
    p = run_game("--cue", str(WORK / "exe.cue"), "--rammask", str(MASK_FILE))
    assert p.returncode == 2 and "--rammask" in p.stderr and "--ramhash" in p.stderr, (p.returncode, p.stderr)
    p = run_game("--cue", str(WORK / "exe.cue"), "--ramhash", out, "--rammask", str(WORK / "no-such.mask"))
    assert p.returncode == 2 and "--rammask" in p.stderr
    bad.unlink()
