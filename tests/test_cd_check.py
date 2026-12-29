"""Pure-Python parts of tools/pc/cd_check.py (M6 exit test 3). No game data: synthetic EXE, XML and nm output."""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import psxexe  # noqa: E402


def make_exe(t_addr=0x80010000, text=b"\x01" * 0x40):
    return psxexe.pack(text, load_addr=t_addr, entry=t_addr)


def test_expected_lba_reads_the_offs_of_the_named_file():
    xml = ('<file name="SLUS_006.03" source="x" type="data" offs="23"/>\n'
           '<file name="ROCK_NEO.EXE" source="disc/ROCK_NEO.EXE" type="data" date="1" offs="172"/>\n')
    assert cd_check.expected_lba(xml) == 172
    assert cd_check.expected_lba(xml, "SLUS_006.03") == 23
    with pytest.raises(cd_check.SetupError):
        cd_check.expected_lba(xml, "NOPE.EXE")


def test_expected_sha1_needs_a_forty_digit_hash():
    ok = {"files": {"ROCK_NEO.EXE": "A" * 40}}
    assert cd_check.expected_sha1(ok) == "a" * 40
    for bad in ({}, {"files": {}}, {"files": {"ROCK_NEO.EXE": "abc"}}, {"files": {"ROCK_NEO.EXE": "g" * 40}}):
        with pytest.raises(cd_check.SetupError):
            cd_check.expected_sha1(bad)


def test_parse_nm_takes_the_wanted_symbols_and_names_a_missing_one():
    out = "80082cd0 D Cd_file_table\n80087670 d Cd_dispatch_routines\n80010000 T other\nnot a line\n"
    assert cd_check.parse_nm(out, ("Cd_file_table", "Cd_dispatch_routines")) == {"Cd_file_table": 0x80082CD0, "Cd_dispatch_routines": 0x80087670}
    with pytest.raises(cd_check.SetupError, match="Missing_sym"):
        cd_check.parse_nm(out, ("Cd_file_table", "Missing_sym"))


def test_symbol_bytes_come_from_the_text_segment_at_the_header_address():
    text = bytes(range(1, 0x41))
    exe = make_exe(text=text)
    assert cd_check.symbol_bytes(exe, 0x80010000, 8) == text[:8]
    assert cd_check.symbol_bytes(exe, 0x80010010, 16) == text[0x10:0x20]
    with pytest.raises(cd_check.SetupError, match="not inside"):
        cd_check.symbol_bytes(exe, 0x8000FFF0, 8)
    with pytest.raises(cd_check.SetupError, match="not inside"):
        cd_check.symbol_bytes(exe, 0x80010000 + 0x800 - 4, 8)     # runs off the segment's end (pack pads the text to a sector)
    zero = make_exe(text=b"\x00" * 0x40)
    with pytest.raises(cd_check.SetupError, match="all zero"):
        cd_check.symbol_bytes(zero, 0x80010000, 8)


def test_program_args():
    argv = cd_check.program_args(Path("/x/a.cue"), 172, "ab" * 20, [("S1", 0x80082CD0, b"\x01\xff"), ("S2", 0x80087670, b"\x10")])
    assert argv == ["--cue", "/x/a.cue", "--name", "ROCK_NEO.EXE", "--lba", "172", "--sha1", "ab" * 20,
                    "--sym", "S1=0x80082cd0:01ff", "--sym", "S2=0x80087670:10"]


def test_last_line_skips_blank_lines():
    assert cd_check.last_line("a\nb\n\n  \n") == "b"
    assert cd_check.last_line("") == ""


def test_under_build_refuses_outside_and_symlinks(tmp_path):
    (tmp_path / "build" / "pc").mkdir(parents=True)
    assert cd_check.under_build("build/pc/cd", tmp_path) == (tmp_path / "build/pc/cd").resolve()
    with pytest.raises(cd_check.SetupError, match="not under"):
        cd_check.under_build("elsewhere/cd", tmp_path)
    with pytest.raises(cd_check.SetupError, match="not under"):
        cd_check.under_build("build/../x", tmp_path)
    outside = tmp_path / "outside"
    outside.mkdir()
    (tmp_path / "build" / "link").symlink_to(outside)
    with pytest.raises(cd_check.SetupError):
        cd_check.under_build("build/link/cd", tmp_path)


def test_missing_inputs_are_exit_2_with_one_line(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(cd_check, "ROOT", tmp_path)
    (tmp_path / "build").mkdir()
    rc = cd_check.main(["--out", "build/pc/cd", "--no-build"])
    assert rc == 2
    assert capsys.readouterr().out.startswith("pc-cd: setup error:")


# ---- the CLI end to end on a scratch tree, the program and ninja mocked ----

SHA_LINE = "pc-cdcheck: PASS (13 checks; ROCK_NEO.EXE at LBA 172, 2176 bytes, SHA-1 matches; text segment 128 bytes loaded at ps1ram+0x10000; 2 symbols read through syms.ld)"


class FakeTree:
    """A scratch ROOT with every input the wrapper reads, synthetic; `subprocess.run` is replaced by `self.run`.
    `program_script(argv)` stands for pc_cdcheck: (exit code, last stdout line), or raises."""

    def __init__(self, tmp_path, monkeypatch, program_script=None, with_pc_outputs=False):
        self.root = tmp_path / "repo"
        self.calls = []
        exe = make_exe(text=bytes(range(1, 0x41)) * 2)
        self.sha1 = hashlib.sha1(exe).hexdigest()
        self.program_script = program_script or self.passing_program
        (self.root / "config").mkdir(parents=True)
        (self.root / "extract/us/disc").mkdir(parents=True)
        (self.root / "build/us").mkdir(parents=True)
        (self.root / "build/pc").mkdir(parents=True)
        (self.root / "disks/us").mkdir(parents=True)
        (self.root / "config/disc.us.yaml").write_text(f"cue: disks/us/MML.cue\nfiles:\n  ROCK_NEO.EXE: {self.sha1}\n")
        (self.root / "extract/us/disc.xml").write_text('<file name="ROCK_NEO.EXE" offs="172"/>\n')
        (self.root / "extract/us/disc/ROCK_NEO.EXE").write_bytes(exe)
        (self.root / "build/us/main.elf").write_bytes(b"x")
        (self.root / "disks/us/MML.cue").write_text("x")
        if with_pc_outputs:
            self.build()
        monkeypatch.setattr(cd_check, "ROOT", self.root)
        monkeypatch.setattr(cd_check.subprocess, "run", self.run)

    def build(self):
        (self.root / "build/pc/syms.ld").write_text("")
        prog = self.root / "build/pc/pc_cdcheck"
        prog.write_text("")
        prog.chmod(0o755)

    def passing_program(self, argv):
        """The real run passes; a wrong LBA or a wrong SHA-1 (the two negative runs) fails, as the real program does."""
        if argv[argv.index("--lba") + 1] != "172" or argv[argv.index("--sha1") + 1] != self.sha1:
            return 1, "pc-cdcheck: FAIL (1 of 8 checks failed)"
        return 0, SHA_LINE

    def run(self, cmd, **kw):
        self.calls.append(cmd)
        if cmd[0] == "mipsel-linux-gnu-nm":
            return subprocess.CompletedProcess(cmd, 0, "80010000 D Cd_file_table\n80010010 d Cd_dispatch_routines\n", "")
        if "ninja" in cmd:
            self.build()
            return subprocess.CompletedProcess(cmd, 0)
        code, line = self.program_script(cmd[3:])
        return subprocess.CompletedProcess(cmd, code, line + "\n", "")

    def ran_program(self):
        return any(c[:2] == ["nice", "-n"] and c[3:4] == ["--cue"] for c in self.calls)


def make_tree(tmp_path, monkeypatch, **kw):
    return FakeTree(tmp_path, monkeypatch, **kw)


def test_first_run_without_pc_outputs_builds_them_and_passes(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch)
    assert not (tree.root / "build/pc/syms.ld").exists() and not (tree.root / "build/pc/pc_cdcheck").exists()
    rc = cd_check.main([])
    out = capsys.readouterr().out
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("pc-cd: PASS (1 image(s)")
    assert "build/us/MML.cue not built, not checked" in out.splitlines()[-1]
    assert any("ninja" in c for c in tree.calls)       # the build ran before anything needed its outputs
    assert (tree.root / "build/pc/cd/cdcheck.log").is_file()


def test_no_build_without_the_generated_files_is_exit_2(tmp_path, monkeypatch, capsys):
    make_tree(tmp_path, monkeypatch)
    assert cd_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-cd: setup error:")


def test_a_symlinked_log_is_refused_and_its_target_untouched(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    sentinel = tmp_path / "outside.txt"
    sentinel.write_text("keep me")
    (tree.root / "build/pc/cd").mkdir()
    (tree.root / "build/pc/cd/cdcheck.log").symlink_to(sentinel)
    assert cd_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-cd: setup error:")
    assert sentinel.read_text() == "keep me"
    assert not tree.ran_program()


def test_a_dangling_symlinked_log_is_refused_and_not_created(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    target = tmp_path / "does-not-exist-yet.txt"
    (tree.root / "build/pc/cd").mkdir()
    (tree.root / "build/pc/cd/cdcheck.log").symlink_to(target)
    assert cd_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-cd: setup error:")
    assert not target.exists()


def test_a_hard_linked_log_is_refused_and_untouched(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    sentinel = tmp_path / "repo" / "build" / "sentinel.txt"
    sentinel.write_text("keep me")
    (tree.root / "build/pc/cd").mkdir()
    os.link(sentinel, tree.root / "build/pc/cd/cdcheck.log")
    assert cd_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-cd: setup error:")
    assert sentinel.read_text() == "keep me"


def test_an_existing_plain_log_is_emptied_and_rewritten(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    (tree.root / "build/pc/cd").mkdir()
    (tree.root / "build/pc/cd/cdcheck.log").write_text("old run " * 100)
    assert cd_check.main(["--no-build"]) == 0
    log = (tree.root / "build/pc/cd/cdcheck.log").read_text()
    assert "old run" not in log and "== wrong LBA: exit 1" in log
    capsys.readouterr()


def test_a_program_that_raises_oserror_is_a_setup_error_line(tmp_path, monkeypatch, capsys):
    def boom(argv):
        raise PermissionError(13, "Permission denied")

    make_tree(tmp_path, monkeypatch, with_pc_outputs=True, program_script=boom)
    assert cd_check.main(["--no-build"]) == 2
    out = capsys.readouterr().out.splitlines()
    assert out[-1].startswith("pc-cd: setup error:") and "Permission denied" in out[-1]


def test_a_program_timeout_is_a_failure_with_the_summary_line(tmp_path, monkeypatch, capsys):
    def hang(argv):
        raise subprocess.TimeoutExpired("pc_cdcheck", 600)

    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True, program_script=hang)
    assert cd_check.main(["--no-build"]) == 1
    out = capsys.readouterr().out.splitlines()
    assert out[-1].startswith("pc-cd: FAIL (") and "timed out" in out[-1]
    assert "timed out" in (tree.root / "build/pc/cd/cdcheck.log").read_text()


def test_a_program_exit_2_is_propagated_as_a_setup_error(tmp_path, monkeypatch, capsys):
    make_tree(tmp_path, monkeypatch, with_pc_outputs=True,
              program_script=lambda argv: (2, "pc-cdcheck: FAIL (cannot open the image)"))
    assert cd_check.main(["--no-build"]) == 2
    out = capsys.readouterr().out.splitlines()
    assert out[-1].startswith("pc-cd: setup error:") and "cannot open the image" in out[-1]


def test_a_negative_run_that_exits_2_is_a_setup_error_too(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)

    def script(argv):
        if argv[argv.index("--lba") + 1] != "172":
            return 2, "pc-cdcheck: FAIL (usage)"
        return tree.passing_program(argv)

    tree.program_script = script
    assert cd_check.main(["--no-build"]) == 2
    assert capsys.readouterr().out.splitlines()[-1].startswith("pc-cd: setup error:")


def test_an_absolute_cue_outside_the_repository_is_labelled_not_a_crash(tmp_path, monkeypatch, capsys):
    make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    outside = tmp_path / "elsewhere" / "disc.cue"
    outside.parent.mkdir()
    outside.write_text("x")
    assert cd_check.main(["--no-build", "--cue", str(outside)]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith(f"{outside}: ") and out[-1].startswith("pc-cd: PASS")


def test_label_of(tmp_path):
    assert cd_check.label_of(cd_check.ROOT / "build/us/MML.cue") == "build/us/MML.cue"
    assert cd_check.label_of(tmp_path / "x.cue") == str(tmp_path / "x.cue")


def _tree_in(tree, name, syms=True):
    d = tree.root / "build" / name
    d.mkdir(parents=True)
    if syms:
        (d / "syms.ld").write_text("")
    prog = d / "pc_cdcheck"
    prog.write_text("")
    prog.chmod(0o755)


def test_a_sanitizer_tree_without_the_normal_trees_syms_ld_passes(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch)                     # build/pc exists but is empty: no syms.ld, no program
    _tree_in(tree, "pc-san")
    assert not (tree.root / "build/pc/syms.ld").exists()
    rc = cd_check.main(["--no-build", "--program", "build/pc-san/pc_cdcheck", "--out", "build/pc-san/cd"])
    out = capsys.readouterr().out
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("pc-cd: PASS")


def test_the_programs_own_trees_syms_ld_is_the_one_that_counts(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)   # the normal tree is complete
    _tree_in(tree, "pc-san", syms=False)
    assert cd_check.main(["--no-build", "--program", "build/pc-san/pc_cdcheck", "--out", "build/pc-san/cd"]) == 2
    out = capsys.readouterr().out
    assert "build/pc-san/syms.ld is missing" in out and not tree.ran_program()


def test_the_build_step_uses_the_programs_own_ninja_file(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch)
    _tree_in(tree, "pc-san")
    assert cd_check.main(["--program", "build/pc-san/pc_cdcheck", "--out", "build/pc-san/cd"]) == 0
    ninja = [c for c in tree.calls if "ninja" in c][0]
    assert ninja[ninja.index("-f") + 1] == "build/pc-san/build.ninja"
    capsys.readouterr()


@pytest.mark.parametrize("fault", ["short", "double", "truncated", "exit", "lba", "hash", "cue", "nm", "ninja"])
def test_guard_rejects_bad_run(tmp_path, monkeypatch, capsys, fault):
    tree = make_tree(tmp_path, monkeypatch)

    def program(argv):
        code, line = tree.passing_program(argv)
        if code == 0:
            line = {"short": line.replace("13 checks", "12 checks"), "double": line + "\n" + line,
                    "truncated": line[:-1]}.get(fault, line)
            if fault == "exit":
                code = 1
        elif fault == ("lba" if argv[argv.index("--lba") + 1] != "172" else "hash"):
            code = 0
        return code, line

    def run(cmd, **kwargs):
        if (fault == "nm" and cmd[0] == cd_check.NM) or (fault == "ninja" and "ninja" in cmd):
            return subprocess.CompletedProcess(cmd, 1, "", "failed")
        return tree.run(cmd, **kwargs)

    tree.program_script = program
    monkeypatch.setattr(cd_check.subprocess, "run", run)
    args = ["--cue", "disks/us/MML.cue"] * 2 if fault == "cue" else []
    assert cd_check.main(args) == (2 if fault in ("nm", "ninja") else 1)
    out = capsys.readouterr().out
    assert "PASS" not in out
    print(fault, out.splitlines()[-1])


def test_pass_line_names_missing_rebuilt_image_only_when_skipped(tmp_path, monkeypatch, capsys):
    tree = make_tree(tmp_path, monkeypatch, with_pc_outputs=True)
    assert cd_check.main(["--no-build"]) == 0
    missing_line = capsys.readouterr().out.splitlines()[-1]
    assert missing_line.startswith("pc-cd: PASS (1 image(s),")
    assert "build/us/MML.cue not built, not checked" in missing_line

    assert cd_check.main(["--no-build", "--cue", "disks/us/MML.cue"]) == 0
    explicit_line = capsys.readouterr().out.splitlines()[-1]
    assert explicit_line.startswith("pc-cd: PASS (1 image(s),")
    assert "not built, not checked" not in explicit_line

    (tree.root / "build/us/MML.cue").write_text("FILE \"MML.bin\" BINARY\n")
    assert cd_check.main(["--no-build"]) == 0
    both_line = capsys.readouterr().out.splitlines()[-1]
    assert both_line.startswith("pc-cd: PASS (2 image(s),")
    assert "not built, not checked" not in both_line
