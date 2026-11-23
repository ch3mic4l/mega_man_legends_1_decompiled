"""tools/pc/redux_libgpu.py without Redux: the probe's log format and its parser, the plan handed to the Lua probe, the
description it prints, the case list, and the rule that its outputs stay under build/. The stub is assembled when the MIPS
binutils are there."""
import os
import shutil
import sys
import tempfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_libgpu as rl  # noqa: E402

needs_mips = pytest.mark.skipif(shutil.which("mipsel-linux-gnu-as") is None or shutil.which("mipsel-linux-gnu-ld") is None,
                                reason="needs the MIPS binutils")

LOG = """\
case init
step ResetGraph0 fn=8007cb6c args=00000000,00000000,00000000,00000000,00000000,00000000
gp0 000976d0 pc=bfc03fcc
dmareg 2 chcr 00000401 pc=8007f734 t=1000
gp1 00000000 pc=8007f764
ret 00000000 cycles=84848 at=5000
case put-draw
step put-base fn=8007d6a0 args=801c0000,00000000,00000000,00000000,00000000,00000000
entry 01000401 00000000 t=6000
gp1 04000002 pc=8007f058
dmareg 2 madr 801c001c pc=8007f068 t=6700
dmareg 2 chcr 01000401 pc=8007f088 t=6720
list 2 801c001c 1 06ffffff:e3000000,e4000000
ret 801c0000 cycles=1087 at=7087
gp0 ? pc=80010000
memw 801c1000 001c1004 pc=8007d4f4
mem env 801c0000 11002200a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5
chcr ret=01000401,00000000 poll1=01000401 polls=3 reads=5,5 t=7400
idle gave_up=0
done
"""


def test_parse_log_steps_and_events():
    steps = rl.parse_log(LOG)
    assert [(s.case, s.tag) for s in steps] == [("init", "ResetGraph0"), ("put-draw", "put-base")]
    first, second = steps
    assert first.fn == 0x8007CB6C and first.args == [0, 0, 0, 0, 0, 0]
    assert first.ret == 0 and first.cycles == 84848
    assert first.events == [("in", "gp0", "000976d0", 0xBFC03FCC, None), ("in", "dmareg", "2 chcr 00000401", 0x8007F734, 1000),
                            ("in", "gp1", "00000000", 0x8007F764, None)]
    assert first.ret_at == 5000 and first.entry is None and first.chcr is None
    assert second.words("gp1") == ["04000002"]
    assert second.words("list") == ["2 801c001c 1 06ffffff:e3000000,e4000000"]
    assert second.ret == 0x801C0000 and second.cycles == 1087


def test_events_after_the_return_are_marked():
    steps = rl.parse_log(LOG)
    second = steps[1]
    assert [e[:3] for e in second.events if e[0] == "after"] == [("after", "gp0", "?"), ("after", "memw", "801c1000 001c1004")]
    assert second.words("gp0", "after") == ["?"] and second.words("gp0", "in") == []


def test_memory_dump_and_idle_line():
    second = rl.parse_log(LOG)[1]
    addr, data = second.mem["env"]
    assert addr == 0x801C0000 and data[:4] == bytes.fromhex("11002200") and len(data) == 32
    assert second.gave_up == 0


def test_controller_state_lines():
    second = rl.parse_log(LOG)[1]
    assert second.entry == (0x01000401, 0, 6000) and second.ret_at == 7087
    assert second.chcr == dict(ret2=0x01000401, ret6=0, poll1=0x01000401, polls=3, reads2=5, reads6=5, t=7400)
    assert second.dma_starts() == [6720] and second.dma_starts(6) == []


@pytest.mark.parametrize("line", [
    "step x fn=zz args=00000000,00000000,00000000,00000000,00000000,00000000",
    "gp1 04000002 pc=8007f058",                 # outside a step
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\ngp1 04000002",     # no pc
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\nret 00000000",     # no cycles
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\nmem a 801c0000 abc",
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\ndmareg 2 chcr 01000401 pc=8007f088",  # no counter
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\nentry 00000000 t=1",
    "case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\nchcr ret=00000000,00000000 polls=1",
    "bogus line",
])
def test_parse_log_refuses_what_it_does_not_know(line):
    with pytest.raises(ValueError):
        rl.parse_log(line)


def test_ret_twice_is_an_error():
    text = ("case c\nstep x fn=8007d6a0 args=00000000,00000000,00000000,00000000,00000000,00000000\n"
            "ret 00000000 cycles=1\nret 00000000 cycles=2\n")
    with pytest.raises(ValueError):
        rl.parse_log(text)


def test_describe_prints_facts_and_trims_the_filler():
    text = rl.describe(rl.parse_log(LOG)[1])
    lines = text.splitlines()
    assert lines[0] == "[put-draw] put-base: fn=8007d6a0 args=801c0000,0,0,0,0"
    assert "  in    gp1 04000002  (pc 8007f058)" in lines
    assert "  entry CHCR2 01000401 CHCR6 00000000" in lines
    assert "  in    dmareg 2 chcr 01000401  (pc 8007f088)  [+720 cycles]" in lines
    assert any(l.startswith("  after the call CHCR2 01000401 CHCR6 00000000; wait loop 3 poll(s)") and l.endswith("idle 313 cycles after the return")
               for l in lines)
    assert "  ret 801c0000 (1087 cycles)" in lines
    assert "  mem env @801c0000" in lines
    # 32 bytes of which the second row is all filler: one row of hex stays
    assert [l for l in lines if l.startswith("  +")] == ["  +000: 11 00 22 00 a5 a5 a5 a5 a5 a5 a5 a5 a5 a5 a5 a5"]


def test_trim_filler_keeps_the_first_row_and_every_row_with_a_difference():
    f = rl.FILLER
    assert rl.trim_filler(bytes([f] * 48)) == bytes([f] * 16)
    assert rl.trim_filler(bytes([1]) + bytes([f] * 47)) == bytes([1]) + bytes([f] * 15)
    assert rl.trim_filler(bytes([f] * 16 + [2] + [f] * 15 + [f] * 16)) == bytes([f] * 16 + [2] + [f] * 15)


def test_hexrows_offsets():
    assert rl.hexrows(bytes(range(20))) == ["  +000: " + " ".join(f"{b:02x}" for b in range(16)), "  +010: 10 11 12 13"]


def test_the_outputs_stay_under_build():
    with pytest.raises(rl.SetupError):
        rl.under_build("/tmp/somewhere", "--out")
    with pytest.raises(rl.SetupError):
        rl.under_build(rl.BUILD, "--out")
    assert rl.under_build(rl.BUILD / "pc" / "libgpu", "--out") == (rl.BUILD / "pc" / "libgpu").resolve()


def test_call_strips_what_the_log_cannot_carry():
    st = rl.call("c", "DrawSync(1) at once", "DrawSync", 1)
    assert st["tag"] == "DrawSync1atonce" and st["args"] == [1] and st["fn"] == "DrawSync"


def test_s16_wraps_like_a_rect_field():
    assert [rl.s16(v) for v in (0, 32767, 32768, -32769, 65535, -1)] == [0, 32767, -32768, 32767, -1, -1]
    assert len(rl.draw_env()) == 0x1C and len(rl.disp_env()) == 0x14
    assert rl.draw_env(clip=(1, 2, 3, 4))[:8] == bytes.fromhex("0100020003000400")
    assert rl.disp_env(isinter=1, isrgb24=1)[0x10:0x12] == b"\x01\x01"


def test_plan_lua_carries_the_steps():
    syms = {"load": 0x801E0000, "_start": 0x801E0040, "mailbox": 0x801E0000, "sync_point": 1, "call_point": 2, "ret_point": 3,
            "idle_point": 4, "finished_spin": 5}
    step = dict(case="c", tag="t", fn=0x8007D6A0, args=[0x801C0000], delay=7, nowait=False, pre=[(0x801C0000, b"\x01\x02")],
                look=[("env", 0x801C0000, 8), ("ind", 0x801C1000, 16, True)], watch=[0x801C1000])
    lua = rl.plan_lua("/x/stub.bin", syms, 0x80011C90, "/x/probe.log", [step])
    assert 'stub = "/x/stub.bin"' in lua and "call_point = 2" in lua and 'log = "/x/probe.log"' in lua
    assert 'hex = "0102"' in lua and "watch = {2149322752}" in lua
    assert 'tag = "ind", addr = 2149322752, len = 16, indirect = true' in lua
    assert 'tag = "env", addr = 2149318656, len = 8, indirect = false' in lua


def test_every_case_names_a_library_function_and_tags_are_unique_per_case():
    steps = rl.make_steps()
    assert steps[0]["case"] == "init"
    seen = set()
    for st in steps:
        assert st["fn"] and st["tag"] and " " not in st["tag"] and "(" not in st["tag"]
        key = (st["case"], st["tag"])
        assert key not in seen, key
        seen.add(key)
    cases = {st["case"] for st in steps}
    for needed in ("setdef-draw", "setdef-disp", "put-draw", "put-disp-w", "cleartag", "cleartag-r", "loadimage-words", "resetgraph"):
        assert needed in cases


@needs_mips
def test_the_stub_assembles_and_exports_its_symbols():
    with tempfile.TemporaryDirectory(dir=rl.BUILD if rl.BUILD.is_dir() else None) as d:
        flat, syms = rl.build_stub(Path(d))
        assert Path(flat).is_file() and Path(flat).stat().st_size > 0x40
        assert set(syms) >= set(rl.STUB_SYMBOLS)
        assert syms["_start"] == syms["load"] + 0x50 and syms["mailbox"] == syms["load"]


@needs_mips
def test_the_stubs_dma_reads_are_at_the_channel_registers():
    """The stub's I/O base is 0x1F801000; every CHCR read is base + 0xA8 (DMA2) or + 0xE8 (DMA6): 0x1F8010A8 / 0x1F8010E8. (An
    earlier version added 0x10A8 / 0x10E8 to that base and polled 0x1F8020A8 / 0x1F8020E8.)"""
    import re
    import subprocess
    with tempfile.TemporaryDirectory(dir=rl.BUILD if rl.BUILD.is_dir() else None) as d:
        rl.build_stub(Path(d))
        text = subprocess.run(["mipsel-linux-gnu-objdump", "-d", str(Path(d) / "stub.elf")], capture_output=True, text=True, check=True).stdout
    base = None
    reads = []
    for line in text.splitlines():
        m = re.search(r"\blui\s+s0,0x([0-9a-f]+)", line)
        if m:
            base = int(m.group(1), 16) << 16
        m = re.search(r"\bori\s+s0,s0,0x([0-9a-f]+)", line)
        if m:
            base |= int(m.group(1), 16)
        m = re.search(r"\blw\s+\w+,(-?\d+)\(s0\)", line)
        if m:
            reads.append(base + int(m.group(1)))
    assert base == 0x1F801000
    # entry, return and the poll loop: both channels each time
    assert sorted(reads) == [0x1F8010A8] * 3 + [0x1F8010E8] * 3


# --- the runner and the CLI, with Redux mocked (smoke.run_group) ---------------------------------------------------------

import smoke  # noqa: E402

ONLY = ["--only", "drawsync-idle"]      # the init step and the two DrawSync steps: three steps


def step_text(case, tag, polls=1, reads=None, gave_up=0, ret2=0, poll1=0):
    reads = 2 + polls if reads is None else reads
    return (f"case {case}\nstep {tag} fn=80070000 args=00000000,00000000,00000000,00000000,00000000,00000000\n"
            f"entry 00000401 00000000 t=100\nret 00000000 cycles=10 at=110\n"
            f"chcr ret={ret2:08x},00000000 poll1={poll1:08x} polls={polls} reads={reads},{reads} t=200\nidle gave_up={gave_up}\n")


class Fake:
    """smoke.run_group replaced: writes the probe's log and result file the way the Lua side would, returns a smoke.Run."""

    def __init__(self, log_text=None, result="PASS", returncode=0, timed_out=False, exception=None, raises=None,
                 bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios_lines = list(bios_lines)
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception, self.raises = timed_out, exception, raises
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, timeout))
        if self.raises:
            raise self.raises
        steps = [step_text("init", "ResetGraph0")] + [step_text("drawsync-idle", t) for t in ("DrawSync0", "DrawSync1")]
        text = self.log_text if self.log_text is not None else "".join(steps) + "done\n"
        Path(env["MML_LIBGPU_PLAN"]).with_name("probe.log").write_text(text)
        if self.result is not None:
            Path(env["MML_LIBGPU_RESULT"]).write_text(self.result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    """A scratch build/ tree with the built EXEs and ELFs the runner wants, a fake Redux binary, a stub that needs no assembler."""
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("ROCK_NEO.EXE", "main.elf", "SLUS_006.03", "logo.elf"):
        (build / "us" / name).write_bytes(b"x")
    monkeypatch.setattr(rl, "BUILD", build)
    monkeypatch.setattr(rl, "DEFAULT_OUT", build / "pc" / "libgpu")
    monkeypatch.setattr(rl, "SCRATCH_PARENT", build / "pc" / "libgpu-work")
    monkeypatch.setattr(rl, "EXES", {"main": (build / "us" / "ROCK_NEO.EXE", build / "us" / "main.elf", "Game_run_frame_loop"),
                                      "logo": (build / "us" / "SLUS_006.03", build / "us" / "logo.elf", "Logo_main")})
    names = {s["fn"] for s in rl.make_steps()} | {"Game_run_frame_loop", "Logo_main"}
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 4 * i, 4, "func") for i, n in enumerate(sorted(names))])
    syms = {s: 0x801E0000 + 4 * i for i, s in enumerate(rl.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    monkeypatch.setattr(rl, "build_stub", lambda work: (work / "stub.bin", syms))
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux)


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = rl.main(["--redux", str(world["redux"]), *ONLY, *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_a_clean_run_exits_0_and_keeps_the_log(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and "== main: PASS" in out and err == ""
    assert (world["build"] / "pc" / "libgpu" / "main.log").read_text().startswith("case init")
    assert list((world["build"] / "pc" / "libgpu-work").glob("mml-libgpu-*")) == []


def test_the_bios_reaches_the_retained_record_and_the_result_line(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and "BIOS SCPH-7001 (US) (502224b6))" in out
    assert (world["build"] / "pc" / "libgpu" / "main.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
    # the strictly parsed probe log is untouched
    assert (world["build"] / "pc" / "libgpu" / "main.log").read_text().startswith("case init")


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert (world["build"] / "pc" / "libgpu" / "main.bios").read_text() == "bios ?\n"


def test_a_relative_redux_path_reaches_the_runner_absolute(world, capsys, monkeypatch):
    """Redux runs with cwd=<scratch>: a relative --redux must be made absolute first (it was passed through unchanged)."""
    monkeypatch.chdir(world["redux"].parent)
    fake = Fake()
    monkeypatch.setattr(smoke, "run_group", fake)
    rc = rl.main(["--redux", world["redux"].name, *ONLY])
    cap = capsys.readouterr()
    assert rc == 0, cap.out + cap.err
    (cmd, _), = fake.calls
    exe = cmd[cmd.index("-no-ui") - 1]          # nice -n 10 <redux> -no-ui ...
    assert os.path.isabs(exe) and exe == str(world["redux"])


def test_a_missing_relative_redux_is_a_setup_error(world, capsys, monkeypatch):
    monkeypatch.chdir(world["redux"].parent)
    assert rl.main(["--redux", "nope/pcsx-redux", *ONLY]) == 2
    assert "no Redux binary nope/pcsx-redux" in capsys.readouterr().err


def test_an_expired_dma_wait_fails_the_run_and_names_the_case(world, capsys):
    log = step_text("init", "ResetGraph0") + step_text("drawsync-idle", "DrawSync0", gave_up=1) + "done\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=log, result="PASS steps=2"))     # even if the Lua side said PASS
    assert rc == 1
    assert "case drawsync-idle step DrawSync0: the wait for DMA 2/6 expired" in out
    assert "FAILED" in err and "case drawsync-idle step DrawSync0" in err
    assert "gave_up=1" in (world["build"] / "pc" / "libgpu" / "main.log").read_text()      # the diagnostic log stays


def test_the_lua_side_failing_the_wait_is_exit_1_with_its_log(world, capsys):
    log = step_text("init", "ResetGraph0") + step_text("drawsync-idle", "DrawSync0") + "done\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=log, result="FAIL case drawsync-idle step DrawSync1: the wait for DMA 2/6 expired", returncode=1))
    assert rc == 1 and "the wait for DMA 2/6 expired" in out
    assert (world["build"] / "pc" / "libgpu" / "main.log").is_file()


def test_nowait_steps_are_not_waits(world, capsys):
    """a step that skips the wait (polls 0, gave_up 0, two reads each) is a clean step, not a failure"""
    log = step_text("init", "ResetGraph0") + step_text("drawsync-busy", "DrawOTag-long", polls=0, poll1=0) + step_text("drawsync-idle", "DrawSync0") + "done\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=log, result="PASS steps=3"))
    assert rc == 0, out + err


def test_the_stub_polling_the_wrong_address_fails(world, capsys):
    log = step_text("init", "ResetGraph0") + step_text("drawsync-idle", "DrawSync0", polls=4, reads=2) + "done\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=log, result="PASS steps=2"))
    assert rc == 1 and "the stub made 2 / 2 CPU reads of DMA2 / DMA6 CHCR, expected 6 each" in out


def test_the_busy_control_must_show_busy_then_idle(world, capsys):
    tail = step_text("drawsync-idle", "DrawSync1")
    good = step_text("dma-duration", "DrawOTag-long", polls=329, ret2=0x01000401, poll1=0x01000401)
    log = step_text("init", "ResetGraph0") + good + tail + "done\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=log, result="PASS steps=3"))
    assert rc == 0, out + err
    for kw in (dict(polls=1, ret2=0x01000401, poll1=0x01000401), dict(polls=329, ret2=0x401, poll1=0x401), dict(polls=329, ret2=0x01000401, poll1=0x401)):
        log = step_text("init", "ResetGraph0") + step_text("dma-duration", "DrawOTag-long", **kw) + tail + "done\n"
        rc, out, err = run_main(world, capsys, Fake(log_text=log, result="PASS steps=3"))
        assert rc == 1 and "did not see DMA2 CHCR go busy and then idle" in out, kw


def test_a_probe_that_logged_too_few_steps_fails(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text=step_text("init", "ResetGraph0") + "done\n", result="PASS steps=1"))
    assert rc == 1 and "logged 1 of 3 steps" in out


def test_a_timeout_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result=None, returncode=None, timed_out=True), "--timeout", "7")
    assert rc == 1 and "wall-clock timeout of 7 s after 3 of 3 steps" in out
    assert (world["build"] / "pc" / "libgpu" / "main.log").is_file()


def test_a_cpu_exception_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result=None, returncode=None, exception="Exception: bus error  pc=80012345"))
    assert rc == 1 and "Redux reported a CPU exception: Exception: bus error" in out


def test_a_lua_failure_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL lua error: boom", returncode=1))
    assert rc == 1 and "FAIL lua error: boom" in out


def test_a_missing_result_file_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result=None, returncode=3))
    assert rc == 1 and "status 3" in out and "no result" in out


def test_each_exe_is_run_and_a_failure_in_one_is_still_exit_1(world, capsys):
    fakes = iter([Fake(), Fake(result="FAIL lua error: boom", returncode=1)])
    mp = pytest.MonkeyPatch()
    mp.setattr(smoke, "run_group", lambda *a, **k: next(fakes)(*a, **k))
    try:
        rc = rl.main(["--redux", str(world["redux"]), *ONLY, "--exe", "main", "--exe", "logo"])
    finally:
        mp.undo()
    out = capsys.readouterr().out
    assert rc == 1 and "== main: PASS" in out and "== logo: Redux stopped after 3 of 3 steps (status 1): FAIL lua error: boom" in out


def test_an_existing_file_as_out_is_a_setup_error(world, capsys):
    target = world["build"] / "pc" / "libgpu"
    target.parent.mkdir(parents=True)
    target.write_text("a file")
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(target))
    assert rc == 2 and out == "" and err.startswith("redux_libgpu: setup error: --out ") and "Traceback" not in err and err.count("\n") == 1


def test_an_out_parent_that_is_a_file_is_a_setup_error(world, capsys):
    (world["build"] / "pc").write_text("a file")
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and err.startswith("redux_libgpu: setup error: ") and "Traceback" not in err and err.count("\n") == 1


def test_a_directory_where_the_log_goes_is_a_setup_error(world, capsys):
    (world["build"] / "pc" / "libgpu" / "main.log").mkdir(parents=True)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "is a directory" in err and fake.calls == []        # refused before anything ran


class Sequence:
    """smoke.run_group replaced by one Fake per call, in order."""

    def __init__(self, *fakes):
        self.fakes = list(fakes)
        self.n = 0

    def __call__(self, *a, **kw):
        fake = self.fakes[min(self.n, len(self.fakes) - 1)]
        self.n += 1
        return fake(*a, **kw)


OTHER = ("Known BIOS detected: OpenBIOS",)


def test_two_exes_on_different_bioses_fail_and_keep_every_runs_diagnostics(world, capsys):
    rc, out, err = run_main(world, capsys, Sequence(Fake(), Fake(bios_lines=OTHER)), "--exe", "main", "--exe", "logo")
    assert rc == 1 and "the runs loaded different BIOSes" in err and "OpenBIOS" in err and "SCPH-7001 (US) (502224b6)" in err
    d = world["build"] / "pc" / "libgpu"
    assert (d / "main.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n" and (d / "logo.bios").read_text() == "bios OpenBIOS\n"
    assert (d / "main.log").is_file() and (d / "logo.log").is_file()


def test_two_exes_with_one_unknown_bios_are_not_a_mismatch(world, capsys):
    rc, out, err = run_main(world, capsys, Sequence(Fake(), Fake(bios_lines=())), "--exe", "main", "--exe", "logo")
    assert rc == 0 and "different BIOSes" not in err and "BIOS unknown" in out
    rc, out, err = run_main(world, capsys, Sequence(Fake(bios_lines=()), Fake(bios_lines=())), "--exe", "main", "--exe", "logo")
    assert rc == 0 and err == ""


def test_a_symlink_where_the_bios_record_goes_is_a_setup_error(world, capsys, tmp_path):
    out = world["build"] / "pc" / "libgpu"
    out.mkdir(parents=True)
    (out / "main.bios").symlink_to(tmp_path / "elsewhere")
    fake = Fake()
    rc, _, err = run_main(world, capsys, fake)
    assert rc == 2 and "BIOS record" in err and fake.calls == [] and not (tmp_path / "elsewhere").exists()


def test_an_unusable_scratch_directory_is_a_setup_error(world, capsys):
    scratch = world["build"] / "pc" / "libgpu-work"
    scratch.parent.mkdir(parents=True)
    scratch.write_text("a file")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "scratch directory" in err and "Traceback" not in err and fake.calls == []


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "is not under" in err


def test_a_missing_redux_binary_is_a_setup_error(world, capsys):
    world["redux"].unlink()
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "no Redux binary" in err


def test_a_missing_built_exe_is_a_setup_error(world, capsys):
    (world["build"] / "us" / "ROCK_NEO.EXE").unlink()
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "run `make` first" in err


def test_a_shared_helper_setup_error_is_exit_2(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(raises=smoke.SetupError("cannot write the log x")))
    assert rc == 2 and err == "redux_libgpu: setup error: cannot write the log x\n"


def test_a_filesystem_error_inside_the_runner_is_exit_2(world, capsys, monkeypatch):
    def broken(work):
        raise PermissionError(13, "Permission denied", str(work / "stub.o"))
    monkeypatch.setattr(rl, "build_stub", broken)
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "Permission denied" in err and "Traceback" not in err


def test_a_terminating_signal_is_128_plus_n_and_the_scratch_is_removed(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(raises=smoke.Terminated(15)))
    assert rc == 128 + 15 and "stopped by signal 15" in err
    assert list((world["build"] / "pc" / "libgpu-work").glob("mml-libgpu-*")) == []


def test_run_plan_returns_the_failure_not_a_setup_error(world, tmp_path):
    work = tmp_path / "work"
    work.mkdir()
    mp = pytest.MonkeyPatch()
    log = step_text("init", "ResetGraph0") + step_text("drawsync-idle", "DrawSync0", gave_up=1) + "done\n"
    mp.setattr(smoke, "run_group", Fake(log_text=log, result="PASS steps=2"))
    try:
        steps = [s for s in rl.make_steps() if s["case"] in ("init", "drawsync-idle")]
        ok, msg, logs, bios = rl.run_plan(str(world["redux"]), "main", steps, work, 5)
    finally:
        mp.undo()
    assert ok is False and "drawsync-idle" in msg and len(logs) == 2


def _sidecar_dir(world):
    return world["build"] / "pc" / "libgpu"


def test_the_bios_record_is_refused_as_a_hard_link_or_a_directory_before_anything_runs(world, capsys, tmp_path):
    out_dir = _sidecar_dir(world)
    out_dir.mkdir(parents=True)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    rec = out_dir / "main.bios"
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
        (out_dir / "main.bios").symlink_to(sentinel)
        return inner(cmd, cwd, env, timeout, log, **kw)

    rc, out, err = run_main(world, capsys, swapping)
    assert rc == 2 and "symbolic link" in err and "Traceback" not in err, err
    assert sentinel.read_text() == "keep me\n"


def test_the_hook_names_the_runner_selects_are_names_the_symbols_files_give():
    """The production hook table (not the test fixture's): the LOGO hook is the symbol the LOGO symbols file puts at the crt0 call target, and the
    main hook the symbol main's file puts at its address (Game_run_frame_loop since m7-mainname13 r1), so a rename of either breaks here before it breaks a probe run."""
    import re
    def named(path):
        return {m[1]: int(m[2], 16) for m in re.finditer(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", (ROOT / path).read_text(), re.M)}
    logo, main = named("config/symbols.us.logo.txt"), named("config/symbols.us.main.txt")
    assert rl.EXES["logo"][2] == "Logo_main" and logo["Logo_main"] == 0x800107E8
    assert rl.EXES["main"][2] == "Game_run_frame_loop" and "Game_run_frame_loop" not in logo
    assert main["Game_run_frame_loop"] == 0x80011C90 and [n for n, v in main.items() if v == 0x80011C90] == ["Game_run_frame_loop"]
