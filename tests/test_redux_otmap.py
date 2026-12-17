"""tools/pc/redux_otmap.py and redux/otmap_probe.lua without Redux: the probe's log format and its parser, the page merge, the
printed description, the symbol hand-over to the Lua side, the rule that outputs stay under build/, the runner with Redux
mocked (smoke.run_group), and static checks of the Lua file and of the hook in boot_smoke.lua."""
import re
import os
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_otmap as ro  # noqa: E402
import smoke  # noqa: E402

PH = "LIVE/win=0x13/gs=1"
LOG = f"""\
otmap 1
phase {PH} frames=3
call {PH} ClearOTagR a0=0x800c0cb8 a1=0x00000008 n=3
call {PH} ClearOTagR a0=0x800a4d40 a1=0x00001000 n=3
call {PH} PutDrawEnv a0=0x800c0c5c a1=- n=3
addprim {PH} n=54 a0=0x800c0cbc..0x800a4f50 (5) a1=0x801b8000..0x801b9f00
chain {PH} tags_max=5502 ot_tags_max=4104 prims_max=886 prim_bytes_max=33708 unterminated=0 outside_ram=0
range {PH} ot 0x800a4d40-0x800a4fff tags=100
range {PH} ot 0x800a5000-0x800a5ffc tags=900
range {PH} prim 0x801b8000-0x801b8fff tags=50
range {PH} prim 0x801ba000-0x801bee1c tags=70
static {PH} 0x800977d4 words=4 n=3
static {PH} 0x80098160 words=5 n=3
slot {PH} 3 ot4096=0 prim=837 small=0 end=0 other=57
buffer {PH} mode=0 idx=1 base=0x801d8000 ot=0x800a8d40 end_min=0x801d8000 end_max=0x801dedf4 n=3
buffer {PH} mode=1 idx=0 base=0x801b8000 ot=0x800a4d40 end_min=0xffffffff end_max=0x00000000 n=1
phase LOGO/win=0x0/gs=0 frames=1
call LOGO/win=0x0/gs=0 DrawOTag a0=0x800c0d64 a1=- n=1
end errors=0 frames=4
"""
BODY = LOG.rsplit("end errors=", 1)[0]          # the same log without its final `end` line (an intermediate dump)


def test_parse_log_phases_and_lines():
    log = ro.parse_log(LOG)
    assert log["version"] == 1 and log["order"] == [PH, "LOGO/win=0x0/gs=0"]
    ph = log["phases"][PH]
    assert ph["frames"] == 3
    assert ph["calls"][0] == ("ClearOTagR", 0x800C0CB8, 8, 3)
    assert ph["calls"][2] == ("PutDrawEnv", 0x800C0C5C, None, 3)
    assert ph["addprim"] == {"n": 54, "a0lo": 0x800C0CBC, "a0hi": 0x800A4F50, "distinct": 5, "a1lo": 0x801B8000, "a1hi": 0x801B9F00}
    assert ph["chain"] == {"tags": 5502, "ot_tags": 4104, "prims": 886, "prim_bytes": 33708, "unterminated": 0, "outside": 0}
    assert ph["ranges"][3] == ("prim", 0x801BA000, 0x801BEE1C, 70)
    assert ph["statics"] == [(0x800977D4, 4, 3), (0x80098160, 5, 3)]
    assert ph["slots"] == [{"slot": 3, "ot4096": 0, "prim": 837, "small": 0, "end": 0, "other": 57}]
    assert ph["buffers"][0]["base"] == 0x801D8000 and ph["buffers"][0]["end_max"] == 0x801DEDF4 and ph["buffers"][0]["n"] == 3
    assert log["phases"]["LOGO/win=0x0/gs=0"]["calls"] == [("DrawOTag", 0x800C0D64, None, 1)]


def test_parse_log_reads_the_end_marker_and_the_error_lines():
    log = ro.parse_log(LOG)
    assert log["end"] == {"errors": 0, "frames": 4} and log["errors"] == [] and not log["after_end"]
    log = ro.parse_log(BODY + "error 1 handler error: x.lua:12: attempt to index a nil value\nend errors=2 frames=4\n")
    assert log["errors"] == ["handler error: x.lua:12: attempt to index a nil value"] and log["end"]["errors"] == 2
    assert ro.parse_log(BODY)["end"] is None
    assert ro.parse_log(LOG + "phase X/win=0x1/gs=0 frames=1\n")["after_end"]


def test_validate_log_accepts_a_finished_clean_log():
    assert ro.validate_log(ro.parse_log(LOG)) == []


@pytest.mark.parametrize("text, what", [
    ("otmap 1\n", "no `end` line"),                                                  # header only
    (BODY, "no `end` line"),                                                         # an intermediate dump, or a stale one
    ("otmap 1\nend errors=0 frames=0\n", "no LIVE observation"),                      # finished but nothing was observed
    (f"otmap 1\nphase STAGE/win=0x13/gs=1 frames=2\nchain STAGE/win=0x13/gs=1 tags_max=1 ot_tags_max=1 prims_max=0 "
     f"prim_bytes_max=0 unterminated=0 outside_ram=0\nend errors=0 frames=2\n", "no LIVE observation"),
    (f"otmap 1\nphase {PH} frames=2\nend errors=0 frames=2\n", "no LIVE observation"),   # LIVE frames but no chain
    (BODY + "error 1 handler error: boom\nend errors=1 frames=4\n", "recorded 1 error(s): handler error: boom"),
    (BODY + "end errors=3 frames=4\n", "recorded 3 error(s)"),                        # more errors than texts kept
    (BODY + "end errors=0 frames=9\n", "counts 9 drawn frame(s), the phases add up to 4"),
    (LOG + "phase X/win=0x1/gs=0 frames=1\n", "lines after the `end` line"),
])
def test_validate_log_names_every_reason_a_log_is_not_a_measurement(text, what):
    problems = ro.validate_log(ro.parse_log(text))
    assert any(what in p for p in problems), problems


def test_a_phase_without_its_phase_line_is_still_created():
    log = ro.parse_log("otmap 1\n" + f"call {PH} DrawOTag a0=0x800c0d64 a1=- n=1\n")
    assert log["phases"][PH]["frames"] == 0 and log["order"] == [PH]


@pytest.mark.parametrize("text, what", [
    ("", "no `otmap 1`"),
    ("phase X/win=0x1/gs=0 frames=1\n", "no `otmap 1`"),
    ("phase x frames=1\n", "not an otmap line"),
    ("otmap 2\n", "no `otmap 1`"),
    ("otmap 1\nbogus line\n", "line 2"),
    (f"otmap 1\ncall {PH} ClearOTag a0=800c0cb8 a1=0x00000008 n=3\n", "not an otmap line"),
    (f"otmap 1\nrange {PH} bss 0x800a4d40-0x800a4fff tags=1\n", "not an otmap line"),
])
def test_parse_log_refuses_what_it_does_not_know(text, what):
    with pytest.raises(ValueError, match=re.escape(what)):
        ro.parse_log(text)


def test_merge_pages_joins_adjacent_pages_per_kind():
    pages = [("ot", 0x800A5000, 0x800A5FFC, 900), ("ot", 0x800A4D40, 0x800A4FFF, 100), ("prim", 0x801B8000, 0x801B8FFF, 50),
             ("ot", 0x800A8000, 0x800A8100, 4), ("prim", 0x801B9000, 0x801B9010, 5)]
    assert ro.merge_pages(pages) == [("ot", 0x800A4D40, 0x800A5FFC, 2, 1000), ("ot", 0x800A8000, 0x800A8100, 1, 4),
                                      ("prim", 0x801B8000, 0x801B9010, 2, 55)]
    assert ro.merge_pages([]) == []


def test_describe_prints_facts_and_names_symbols():
    symbols = [("Main_ordering_tables", 0x800A4D40, 0x4000, "data"), ("ClearOTagR", 0x8007D534, 0x20, "func")]
    text = ro.describe(ro.parse_log(LOG), symbols)
    assert f"[{PH}] 3 frame(s) drawn" in text
    assert "ClearOTagR(0x800c0cb8, 8) x3" in text           # arguments of a Clear call are plain numbers
    assert "chain per frame (max): 5502 tags, 4104 OT entries, 886 primitives, 33708 primitive bytes" in text
    assert "<Main_ordering_tables>" in text and "<Main_ordering_tables+0x2c0>" not in text
    assert "ot   0x800a4d40 <Main_ordering_tables> - 0x800a5ffc <Main_ordering_tables+0x12bc>" in text
    assert "static primitive 0x80098160: 5 word(s) after the tag, met 3 time(s)" in text
    assert "OT slot 3: -> big OT 0, prim buffer 837" in text
    assert "base 0x801d8000" in text and "28148 bytes used at most" in text
    assert "pointer not set yet" in text                    # end_max below base: nothing was allocated yet


def test_describe_without_symbols_has_plain_addresses():
    text = ro.describe(ro.parse_log(LOG))
    assert "<" not in text.replace("<=", "")


def test_probe_syms_maps_aliases_and_reports_a_missing_symbol():
    symbols = [(e, 0x80090000 + 4 * i, 4, "data") for i, e in enumerate(ro.PROBE_SYMBOLS.values())]
    out = ro.probe_syms(symbols)
    assert set(out) == set(ro.PROBE_SYMBOLS) and out["Db_ptr"] == dict((n, a) for n, a, _, _ in symbols)["D_80098934"]
    with pytest.raises(ro.SetupError, match="Frame_prim_starts"):
        ro.probe_syms([s for s in symbols if s[0] != "Frame_prim_starts"])


def test_the_outputs_stay_under_build(tmp_path, monkeypatch):
    monkeypatch.setattr(ro, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    assert ro.under_build(tmp_path / "build" / "pc" / "otmap", "--out") == (tmp_path / "build" / "pc" / "otmap").resolve()
    for bad in (tmp_path, tmp_path / "build", tmp_path / "elsewhere", tmp_path / "build" / ".." / "x"):
        with pytest.raises(ro.SetupError, match="not under"):
            ro.under_build(bad, "--out")


# --- the runner and the CLI, with Redux mocked -------------------------------------------------------------------------------

class Fake:
    """smoke.run_group replaced: writes the probe's log and the smoke's result file the way the Lua side would."""

    def __init__(self, log_text=LOG, result="PASS state=LIVE frames=1200", returncode=0, timed_out=False, exception=None,
                 bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios_lines = list(bios_lines)
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception = timed_out, exception
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, env, timeout))
        if self.log_text is not None:
            Path(env["MML_OTMAP_LOG"]).write_text(self.log_text)
        if self.result is not None:
            Path(env["MML_SMOKE_RESULT"]).write_text(self.result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("MML.cue", "main.elf"):
        (build / "us" / name).write_bytes(b"x")
    monkeypatch.setattr(ro, "BUILD", build)
    monkeypatch.setattr(ro, "DEFAULT_OUT", build / "pc" / "otmap")
    monkeypatch.setattr(ro, "SCRATCH_PARENT", build / "pc" / "otmap-work")
    names = set(ro.PROBE_SYMBOLS.values()) | set(smoke.SMOKE_SYMBOLS) | set(smoke.SMOKE_RANGES.values())
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(sorted(names))])
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux, args=["--redux", str(redux), "--cue", str(build / "us" / "MML.cue"),
                                                 "--elf", str(build / "us" / "main.elf")])


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = ro.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_a_clean_run_exits_0_prints_the_description_and_keeps_the_log(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--frames", "900")
    assert rc == 0 and err == "" and "== otmap: smoke PASS" in out and "chain per frame (max): 5502 tags" in out
    (cmd, env, timeout), = fake.calls
    assert env["MML_SMOKE_LIVE_FRAMES"] == "900" and env["MML_SMOKE_PROBE"] == str(ro.PROBE) and timeout == 300.0
    assert "nice" in cmd and "-no-ui" in cmd and "-interpreter" in cmd
    assert (world["build"] / "pc" / "otmap" / "otmap.log").read_text() == LOG
    assert list((world["build"] / "pc" / "otmap-work").glob("mml-otmap-*")) == []          # scratch removed


def test_the_bios_reaches_the_retained_record_and_the_result_line(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and "(BIOS SCPH-7001 (US) (502224b6))" in out, err
    assert (world["build"] / "pc" / "otmap" / "otmap.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
    assert (world["build"] / "pc" / "otmap" / "otmap.log").read_text() == LOG       # the strictly parsed log is untouched


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert (world["build"] / "pc" / "otmap" / "otmap.bios").read_text() == "bios ?\n"


def test_a_failed_run_keeps_the_bios_record_too(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=timeout", returncode=1))
    assert rc == 1 and (world["build"] / "pc" / "otmap" / "otmap.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"


def test_a_bios_record_that_is_a_symlink_is_refused_and_untouched(world, capsys, tmp_path):
    outside = tmp_path / "outside.bios"
    outside.write_text("keep me")
    out_dir = world["build"] / "pc" / "otmap"
    out_dir.mkdir(parents=True)
    (out_dir / "otmap.bios").symlink_to(outside)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "the BIOS record" in err and fake.calls == [] and outside.read_text() == "keep me"


@pytest.mark.parametrize("name", ["otmap.bios", "otmap.log"])
def test_a_log_that_is_one_of_the_tools_own_outputs_is_refused_before_anything_runs(world, capsys, name):
    """--log is published after the records: it would overwrite the BIOS record (or the strictly parsed log) with Redux's stdout."""
    fake = Fake()
    out_dir = world["build"] / "pc" / "otmap"
    rc, out, err = run_main(world, capsys, fake, "--log", str(out_dir / name))
    assert rc == 2 and "is one of the files this run writes" in err and fake.calls == [] and not out_dir.exists()


def test_the_symbols_handed_to_lua_are_the_elfs(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["probe"] = Path(env["MML_OTMAP_SYMS"]).read_text()
        seen["smoke"] = Path(env["MML_SMOKE_SYMS"]).read_text()
        return Fake()(cmd, cwd, env, timeout, log=log)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0
    for name in ro.PROBE_SYMBOLS:
        assert re.search(rf"^\s*{name} = 0x[0-9A-F]{{8}},$", seen["probe"], re.M)
    assert "Main_loop_lo" in seen["smoke"]


def test_a_failed_smoke_is_exit_1_and_the_log_is_kept(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=timeout", returncode=1))
    assert rc == 1 and "did not pass" in err
    assert (world["build"] / "pc" / "otmap" / "otmap.log").read_text() == LOG


def test_a_timeout_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(timed_out=True, returncode=-9, result=None))
    assert rc == 1 and "wall-clock timeout" in err


def test_a_cpu_exception_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(exception="Exception: AdEL", result=None))
    assert rc == 1 and "CPU exception" in err


def test_a_malformed_log_is_exit_1_with_the_path(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text="otmap 1\nnonsense\n"))
    assert rc == 1 and "malformed probe log" in err and "otmap.log" in err


def test_no_log_at_all_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text=None))
    assert rc == 1 and "malformed probe log" in err


def test_a_header_only_log_is_exit_1_although_the_smoke_passed(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text="otmap 1\n"))
    assert rc == 1 and "no `end` line" in err and "no LIVE observation" in err and "otmap.log" in err


def test_a_log_without_the_final_marker_is_exit_1(world, capsys):
    """The probe was cut off, or its final dump failed and only an earlier, valid-looking snapshot is left."""
    rc, out, err = run_main(world, capsys, Fake(log_text=BODY))
    assert rc == 1 and "no `end` line" in err and "final dump was never written" in err


def test_a_handler_error_recorded_by_the_probe_is_exit_1(world, capsys):
    text = BODY + "error 1 handler error: otmap_probe.lua:99: attempt to index a nil value\nend errors=7 frames=4\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "recorded 7 error(s)" in err and "attempt to index a nil value" in err
    assert (world["build"] / "pc" / "otmap" / "otmap.log").read_text() == text            # kept as the diagnostic


def test_a_log_write_failure_recorded_by_the_probe_is_exit_1(world, capsys):
    text = BODY + "error 1 cannot open the log: Permission denied\nend errors=1 frames=4\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "cannot open the log" in err


def test_a_log_with_no_live_frame_is_exit_1(world, capsys):
    text = "otmap 1\nphase LOGO/win=0x0/gs=0 frames=1\nend errors=0 frames=1\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "no LIVE observation" in err


def test_a_failed_smoke_is_still_exit_1_with_a_clean_log(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=x", returncode=1, log_text=LOG))
    assert rc == 1 and "did not pass" in err


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "not under" in err and fake.calls == []


def test_a_log_option_outside_build_is_refused_before_anything_starts(world, capsys, tmp_path):
    fake = Fake()
    target = tmp_path / "elsewhere.txt"
    target.write_text("keep me")
    rc, out, err = run_main(world, capsys, fake, "--log", str(target))
    assert rc == 2 and "--log" in err and "not under" in err and fake.calls == []
    assert target.read_text() == "keep me"
    rc, out, err = run_main(world, capsys, fake, "--log", str(tmp_path / "new.txt"))
    assert rc == 2 and not (tmp_path / "new.txt").exists() and fake.calls == []
    assert not (world["build"] / "pc" / "otmap").exists()                      # nothing was created either


def test_a_log_option_under_build_is_written(world, capsys):
    target = world["build"] / "pc" / "redux.txt"
    target.parent.mkdir(parents=True)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(target))
    assert rc == 0 and len(fake.calls) == 1


def test_a_log_option_that_is_a_symlink_is_refused(world, capsys, tmp_path):
    outside = tmp_path / "outside.txt"
    outside.write_text("keep me")
    (world["build"] / "pc").mkdir(parents=True)
    link = world["build"] / "pc" / "redux.txt"
    link.symlink_to(outside)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(link))
    assert rc == 2 and "is a symbolic link" in err and fake.calls == [] and outside.read_text() == "keep me"


def test_a_log_option_reaching_out_through_a_directory_symlink_is_refused(world, capsys, tmp_path):
    (world["build"] / "pc").mkdir(parents=True)
    (world["build"] / "pc" / "escape").symlink_to(tmp_path)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(world["build"] / "pc" / "escape" / "r.txt"))
    assert rc == 2 and "not under" in err and fake.calls == [] and not (tmp_path / "r.txt").exists()


def test_a_final_log_that_is_a_symlink_out_of_build_is_refused_and_untouched(world, capsys, tmp_path):
    outside = tmp_path / "outside.log"
    outside.write_text("keep me")
    out_dir = world["build"] / "pc" / "otmap"
    out_dir.mkdir(parents=True)
    (out_dir / "otmap.log").symlink_to(outside)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "the final log" in err and "symbolic link" in err and fake.calls == []
    assert outside.read_text() == "keep me"


def test_a_dangling_final_log_symlink_is_refused_too(world, capsys, tmp_path):
    out_dir = world["build"] / "pc" / "otmap"
    out_dir.mkdir(parents=True)
    (out_dir / "otmap.log").symlink_to(tmp_path / "does-not-exist.log")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and not (tmp_path / "does-not-exist.log").exists()


def test_a_final_log_symlink_to_another_build_file_is_refused_as_well(world, capsys):
    """Inside build/ is not enough: the write would clobber the linked file (here the ELF)."""
    out_dir = world["build"] / "pc" / "otmap"
    out_dir.mkdir(parents=True)
    (out_dir / "otmap.log").symlink_to(world["build"] / "us" / "main.elf")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == []
    assert (world["build"] / "us" / "main.elf").read_bytes() == b"x"


def test_an_out_that_is_a_symlink_out_of_build_is_refused(world, capsys, tmp_path):
    (world["build"] / "pc").mkdir(parents=True)
    (world["build"] / "pc" / "otmap").symlink_to(tmp_path)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "not under" in err and fake.calls == [] and list(tmp_path.glob("otmap.log")) == []


def test_a_directory_where_the_log_goes_is_a_setup_error(world, capsys):
    (world["build"] / "pc" / "otmap" / "otmap.log").mkdir(parents=True)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "is a directory" in err and fake.calls == []


@pytest.mark.parametrize("missing", ["redux", "cue", "elf"])
def test_a_missing_input_is_a_setup_error(world, capsys, missing):
    if missing == "redux":
        world["redux"].unlink()
    else:
        (world["build"] / "us" / {"cue": "MML.cue", "elf": "main.elf"}[missing]).unlink()
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "setup error" in err and fake.calls == []


def test_a_symbol_missing_from_the_elf_is_a_setup_error(world, capsys, monkeypatch):
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [("Game_stage", 0x80090000, 1, "data")])
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "setup error" in err


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    def fake(cmd, cwd, env, timeout, log=None, **kw):
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 128 + 15 and "stopped by signal 15" in err
    assert list((world["build"] / "pc" / "otmap-work").glob("mml-otmap-*")) == []


# --- redux/otmap_probe.lua and the hook in redux/boot_smoke.lua (static: the real run needs Redux) -----------------------------

LUA = (ROOT / "redux" / "otmap_probe.lua").read_text()
BOOT = (ROOT / "redux" / "boot_smoke.lua").read_text()


def lua_code(text):
    return "\n".join(re.sub(r"--.*", "", ln) for ln in text.splitlines())


def test_the_probe_records_failures_for_good_and_ends_with_a_marker():
    code = lua_code(LUA)
    # handler errors and log write failures are counted, not just printed; the final dump (asked for by boot_smoke.lua's
    # finish) is the only one that writes the error lines and the end marker
    assert "note_error(" in code and code.count("nerrors") >= 3
    assert re.search(r'handler error', code) and re.search(r'cannot open the log', code) and re.search(r'cannot write the log', code)
    assert 'w("end errors=%d frames=%d' in code and "if final then" in code
    assert re.search(r'w\("static %s %s words=%d n=%d', code) and "STATIC_LIMIT" in code
    assert "not P.finished" in code and "P.finished = true" in code        # no intermediate dump after the marked one
    assert re.search(r"SMOKE\.on_finish\s*=", code) and "pcall(dump, true)" in code and "dump(false)" in code


def test_the_boot_script_calls_the_probes_final_hook_before_it_quits():
    code = lua_code(BOOT)
    m = re.search(r"local function finish\(.*?\nend", code, re.S)
    assert m and re.search(r"S\.on_finish.*pcall\(S\.on_finish\)", m.group(0)) and m.group(0).index("on_finish") < m.group(0).index("PCSX.quit")


def test_the_boot_script_loads_the_probe_only_when_asked():
    code = lua_code(BOOT)
    assert re.search(r'os\.getenv\("MML_SMOKE_PROBE"\)', code) and re.search(r"if PROBE then dofile\(PROBE\) end", code)
    assert code.count("MML_SMOKE_PROBE") == 1


def test_the_probe_takes_every_address_from_the_generated_symbols():
    code = lua_code(LUA)
    for name in ro.PROBE_SYMBOLS:
        assert f'"{name}"' in code or f"SYMS.{name}" in code, name
    # a library or data address is never a literal here: only the RAM size and masks, the scratchpad words, the overlay window
    # word, KSEG0's base and the physical bounds of the primitive window (0x1B8000..0x1F8000, the span of Buf_table's rows)
    literals = {int(m, 16) for m in re.findall(r"0x[0-9A-Fa-f]{5,8}", code)}
    allowed = {0x1FFFFF, 0x200000, 0x80000000, 0x1B8000, 0x1F8000, 0x100000, 0x1F800000, 0x1F80003C, 0x1F800070, 0x80100000, 0x00FFFFFF, 0xFFFFFFFF}
    assert literals <= allowed, sorted(hex(x) for x in literals - allowed)


def test_the_probe_is_passive_it_writes_no_memory_and_no_registers():
    code = lua_code(LUA)
    assert not re.search(r"\b(setMemory|writeMemory|PCSX\.pauseEmulator|\.pc\s*=|\.GPR\.[an]\.\w+\s*=)", code)
    assert 'io.open(' in code and 'MML_OTMAP_LOG' in code


def test_an_ambient_no_input_switch_is_not_passed_on(world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_NO_INPUT", "1")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all("MML_SMOKE_NO_INPUT" not in c[1] for c in fake.calls)


def test_a_link_in_any_component_of_an_output_path_is_refused(tmp_path, monkeypatch):
    """redux_otmap.under_build is shared by redux_otmap, redux_ramhash and redux_frame: the lexical path is checked with lstat."""
    build = tmp_path / "build"
    (build / "pc" / "real").mkdir(parents=True)
    (build / "pc" / "alias").symlink_to(build / "pc" / "real")             # inside build/
    (tmp_path / "elsewhere").mkdir()
    (build / "pc" / "out").symlink_to(tmp_path / "elsewhere")              # outside
    monkeypatch.setattr(ro, "BUILD", build)
    for bad in (build / "pc" / "alias", build / "pc" / "alias" / "x.log", build / "pc" / "out" / "x.log"):
        with pytest.raises(ro.SetupError, match="symbolic link"):
            ro.under_build(bad, "--out")
        with pytest.raises(ro.SetupError, match="symbolic link"):
            ro.checked_destination(bad, "--log")
    (tmp_path / "real-build").mkdir()
    (tmp_path / "build-link").symlink_to(tmp_path / "real-build")
    monkeypatch.setattr(ro, "BUILD", tmp_path / "build-link")
    with pytest.raises(ro.SetupError, match="symbolic link"):
        ro.under_build(tmp_path / "build-link" / "pc" / "otmap", "--out")


def test_the_otmap_runner_refuses_an_out_reached_through_a_linked_directory(world, capsys):
    (world["build"] / "pc").mkdir(parents=True)
    (world["build"] / "pc" / "real").mkdir()
    (world["build"] / "pc" / "alias").symlink_to(world["build"] / "pc" / "real")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--out", str(world["build"] / "pc" / "alias" / "otmap"))
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and list((world["build"] / "pc" / "real").iterdir()) == []


def _sidecar_dir(world):
    return world["build"] / "pc" / "otmap"


def test_the_bios_record_is_refused_as_a_hard_link_or_a_directory_before_anything_runs(world, capsys, tmp_path):
    out_dir = _sidecar_dir(world)
    out_dir.mkdir(parents=True)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    rec = out_dir / "otmap.bios"
    os.link(sentinel, rec)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "hard links" in err and fake.calls == [] and sentinel.read_text() == "keep me\n"
    rec.unlink()
    rec.mkdir()                                               # not a plain file
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and ("not a plain file" in err or "is a directory" in err) and fake.calls == []


def test_a_link_put_where_the_bios_record_goes_after_the_check_is_not_followed(world, capsys, tmp_path):
    """Between the preflight and the write (while Redux runs) the record's place becomes a link: refused, the target untouched."""
    out_dir = _sidecar_dir(world)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    inner = Fake()

    def swapping(cmd, cwd, env, timeout, log=None, **kw):
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "otmap.bios").symlink_to(sentinel)
        return inner(cmd, cwd, env, timeout, log, **kw)

    rc, out, err = run_main(world, capsys, swapping)
    assert rc == 2 and "symbolic link" in err and "Traceback" not in err, err
    assert sentinel.read_text() == "keep me\n"
