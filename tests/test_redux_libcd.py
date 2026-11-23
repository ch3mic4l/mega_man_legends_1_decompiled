"""tools/pc/redux_libcd.py without Redux: the probe's log format and its parser, what is read out of it (commands, interrupts,
callbacks, volume stores), the plan handed to the Lua probe, the printed description, the case list, and the rule that the tool's
outputs stay under build/. The stub is assembled when the MIPS binutils are there. No game data: the log below is synthetic."""
import os
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_libcd as rc  # noqa: E402
import smoke  # noqa: E402
import libcd_sweep as sw  # noqa: E402

needs_mips = pytest.mark.skipif(shutil.which("mipsel-linux-gnu-as") is None or shutil.which("mipsel-linux-gnu-ld") is None,
                                reason="needs the MIPS binutils")

ARGS = "00000009,00000000,801c0200,00000000"

# a Pause: the command, INT3 at +3746 cycles, INT2 at +7003 later, the sync callback, the return, a volume store and a take
LOG = f"""\
case init
step CdInit fn=80070000 args=00000000,00000000,00000000,00000000 repeat=1 gap=0 delay=1000
call 1 t=1000
ret 1 00000001 cycles=4130286 at=4131286
case demo
step Pause fn=80070010 args={ARGS} repeat=1 gap=0 delay=2500
call 1 t=10000
pw 0 idx=1 01 pc=80070100 t=10050
pw 2 idx=0 00 pc=80070104 t=10060
pw 1 idx=0 09 pc=80070108 t=10070
pr 3 idx=1 e3 pc=8007010c t=13816
pr 1 idx=1 02 pc=80070110 t=13830
pw 3 idx=1 07 pc=80070114 t=13840
pr 3 idx=1 e2 pc=8007010c t=20819
pr 1 idx=1 02 pc=80070110 t=20830
pw 3 idx=1 07 pc=80070114 t=20840
pw 2 idx=2 80 pc=80070118 t=20850
pw 3 idx=3 20 pc=8007011c t=20860
cbsync 2 02000000000000 t=20900
cbready 1 22000000000000 t=21000
take 1 words=3 t=21100 found=0@24/12 touched=12
take-hdr 1 00:02:22 mode=2 sub=1,2,100,1
st0 4
mem result 801c0200 02a5a5a5
ret 1 00000001 cycles=11000 at=21000
idle t=30000
done
"""


def steps():
    return rc.parse_log(LOG)


def test_parse_log_steps_and_events():
    init, pause = steps()
    assert [(s.case, s.tag) for s in (init, pause)] == [("init", "CdInit"), ("demo", "Pause")]
    assert init.calls == [(1000, 1, 4130286, 4131286)] and init.t0 == 1000 and init.events == []
    assert pause.fn == 0x80070010 and pause.args == [9, 0, 0x801C0200, 0] and pause.delay == 2500
    assert pause.calls == [(10000, 1, 11000, 21000)]
    assert pause.events[0] == ("pw", 10050, (0, 1, 0x01, 0x80070100))
    assert pause.events[-1][0] == "take-hdr"
    assert pause.st0 == 4 and pause.idle_t == 30000
    assert pause.mem["result"] == (0x801C0200, bytes([0x02, 0xA5, 0xA5, 0xA5]))
    take = [p for k, t, p in pause.events if k == "take"][0]
    assert take["words"] == 3 and take["delta"] == 0 and take["off"] == 24 and take["length"] == 12 and take["touched"] == 12
    hdr = [p for k, t, p in pause.events if k == "take-hdr"][0]
    assert hdr["msf"] == (0, 2, 0x22) and hdr["mode"] == 2 and hdr["sub"] == (1, 2, 100, 1)


def test_callback_calls_and_ends_parse_and_must_pair():
    log = (f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\ncall 1 t=1\nccsync 801e0100 t=2\nccall ready fn=80070040 cmd=09 t=3\n"
           "cret 00000001 cycles=3100 t=4\ncbend ready t=5\ncbend sync t=6\nret 1 00000001 cycles=9 at=7\nidle t=8\ndone\n")
    (s,) = rc.parse_log(log)
    assert [k for k, _, _ in s.events] == ["ccsync", "ccall", "cret", "cbend", "cbend"]
    assert s.events[1][2] == dict(kind="ready", fn=0x80070040, cmd=9) and s.events[2][2] == dict(value=1, cycles=3100)
    assert rc.callback_calls(s)
    for bad in ("ccall ready fn=zz cmd=09 t=3", "cret 1 t=4", "cbend other t=5", "ccsync 12 t=2"):
        with pytest.raises(ValueError):
            rc.parse_log(f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\ncall 1 t=1\n{bad}\n")
    for bad in ("call 1 t=1\ncall 1 t=2\n", "call 1 t=1\nidle t=9\n", "ret 1 00000001 cycles=9 at=7\n"):
        with pytest.raises(ValueError):
            rc.parse_log(f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\n{bad}")


def test_unknown_values_parse_as_none():
    log = (f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\ncall 1 t=1\npr 3 idx=? ? pc=80070000 t=2\n"
           "cbsync 2 -------------- t=3\ntake 2 words=1 t=4 found=none touched=0\n")
    (s,) = rc.parse_log(log)
    assert s.events[0] == ("pr", 2, (3, None, None, 0x80070000))
    assert s.events[1] == ("cbsync", 3, (2, b""))
    assert [p for k, t, p in s.events if k == "take"][0]["delta"] is None


@pytest.mark.parametrize("line", [
    "bogus line",
    "step S fn=zz args=0 repeat=1 gap=0 delay=0",
    "call x t=1",
    "pw 9 idx=0 00 pc=80070000 t=1",
    "ret 1 00000001 cycles=1 at=2",          # a return with no call before it
    "mem result 801c0200 0",                 # odd number of hex digits
    "st0 4",                                 # outside a step
])
def test_parse_log_refuses_what_it_does_not_know(line):
    with pytest.raises(ValueError):
        rc.parse_log("case c\n" + line + "\n")


def test_commands_interrupts_callbacks_volumes():
    pause = steps()[1]
    assert rc.commands(pause) == [(10070, 0x09, [0x00])]
    assert rc.interrupts(pause) == [(13816, 3, [2]), (20819, 2, [2])]
    assert rc.callbacks(pause) == [(20900, "sync", 2, bytes.fromhex("02000000000000")), (21000, "ready", 1, bytes.fromhex("22000000000000"))]
    assert rc.volume_writes(pause) == [(20850, 0x1802, 2, 0x80), (20860, 0x1803, 3, 0x20)]


def test_brief_and_describe_print_facts_in_ticks():
    pause = steps()[1]
    line = rc.brief(pause)
    assert line.startswith("demo/Pause: cmd 09[00]")
    assert "INT3@1.0(02)" in line and "INT2@2.9(02)" in line        # (13816 - 10070) / 3763.2 = 1.0; (20819 - 10070) / 3763.2 = 2.9
    assert "cbsync(2)@" in line and "ret=0x1 in 2.9t" in line and "vol 2.2=80 3.3=20" in line
    assert "takes x1" in line and "hdr 00:02:22/1,2,64,01" in line
    cyc = rc.brief(pause, unit=1)
    assert "INT3@3746.0c" not in cyc and "INT3@3746.0(02)" in cyc and "ret=0x1 in 11000.0c" in cyc
    full = rc.describe(pause)
    assert "command 09 params 00" in full and "INT2 response 02" in full and "volume store 0x1802 idx=2 80" in full
    raw = rc.describe(pause, True)
    assert "pw 0x1801 idx=0 09" in raw and "command 09" not in raw


def test_a_run_of_interrupts_is_summarised():
    events = "".join(f"pr 3 idx=1 e1 pc=80070000 t={1000 + 100 * i}\npr 1 idx=1 22 pc=80070004 t={1001 + 100 * i}\n"
                     f"pw 3 idx=1 07 pc=80070008 t={1002 + 100 * i}\n" for i in range(8))
    (s,) = rc.parse_log(f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\ncall 1 t=1\n{events}ret 1 00000001 cycles=5 at=6\n")
    assert len(rc.interrupts(s)) == 8
    assert "INT1: 8 in all, mean period 100 cycles" in rc.describe(s)
    assert "INT1x8" in rc.brief(s)


def test_msf_and_bcd():
    assert rc.bcd(59) == 0x59 and rc.bcd(7) == 0x07
    assert rc.msf(0) == bytes([0x00, 0x02, 0x00])             # LBA 0 is absolute time 00:02:00
    assert rc.msf(172) == bytes([0x00, 0x04, 0x22])           # + 150 sectors: 322 = 4 s 22 frames
    assert rc.msf(5000) == bytes([0x01, 0x08, 0x50])
    assert rc.W(800) == 100 and rc.W(1) == 1


def test_the_outputs_stay_under_build(tmp_path, monkeypatch):
    monkeypatch.setattr(rc, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    assert rc.under_build(tmp_path / "build" / "pc" / "libcd", "--out") == (tmp_path / "build" / "pc" / "libcd").resolve()
    for bad in (tmp_path / "build", tmp_path / "elsewhere", tmp_path / "build" / ".." / "x"):
        with pytest.raises(rc.SetupError):
            rc.under_build(bad, "--out")


def test_cue_bin(tmp_path):
    (tmp_path / "d.bin").write_bytes(b"x")
    (tmp_path / "d.cue").write_text('FILE "d.bin" BINARY\n  TRACK 01 MODE2/2352\n')
    assert rc.cue_bin(tmp_path / "d.cue") == (tmp_path / "d.bin").resolve()
    (tmp_path / "e.cue").write_text("nothing\n")
    with pytest.raises(rc.SetupError):
        rc.cue_bin(tmp_path / "e.cue")
    (tmp_path / "f.cue").write_text('FILE "gone.bin" BINARY\n')
    with pytest.raises(rc.SetupError):
        rc.cue_bin(tmp_path / "f.cue")


def test_plan_lua_carries_the_steps():
    st = rc.ctl("c", "Setloc-1", rc.SETLOC, [0, 2, 0x22], delay=800)
    st["fn"], st["args"] = 0x80070000, [rc.SETLOC, rc.PARAM, rc.RES]
    take = rc.call("c", "take on", "CdReadyCallback", "cb_ready_entry", take=(rc.RING, 3, True, 512), window=(10, 20), hdr=True, fill=[(rc.RING, 16)])
    take["fn"], take["args"] = 0x80070010, [0x801E0000]
    syms = {s: 0x801E0000 + 4 * i for i, s in enumerate(rc.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    text = rc.plan_lua(Path("/x/stub.bin"), syms, 0x80011C90, 0x80070020, Path("/x/probe.log"), Path("/x/disc.bin"), [st, take])
    assert text.startswith("return {") and 'stub = "/x/stub.bin"' in text and f"hook = {0x80011C90}" in text and 'image = "/x/disc.bin"' in text
    assert 'tag = "Setloc-1"' in text and "delay = 800" in text and 'hex = "000222"' in text
    assert 'tag = "takeon"' in text and f"take = {{dst = {rc.RING}, words = 3, advance = true, words2 = 512}}" in text
    assert "window = {10, 20}" in text and "hdr = true" in text and f"fill = {{{{addr = {rc.RING}, len = 16}}}}" in text
    nothing = rc.call("c", "n", "CdSync", take=False, window=False)
    nothing["fn"] = 1
    assert "take = false" in rc.plan_lua(Path("s"), syms, 1, 2, Path("l"), Path("i"), [nothing]) and "window = false" in rc.plan_lua(Path("s"), syms, 1, 2, Path("l"), Path("i"), [nothing])


LIBRARY_CALLS = {"ResetGraph", "CdSyncCallback", "CdReadyCallback", "CdInit", "CdReset", "CdControl", "CdControlB", "CdSync", "CdMix",
                 "CdStatus", "CdLastCom", "CdMode", "CdLastPos", "ctl_ports"}


def test_every_case_names_a_library_function_and_tags_are_unique_per_case():
    steps_ = rc.make_steps()
    assert steps_[0]["case"] == "init" and {s["case"] for s in steps_} == {"init", "ctrl", *rc.CASES}
    seen = set()
    for s in steps_:
        assert s["fn"] in LIBRARY_CALLS, s
        key = (s["case"], s["tag"])
        assert key not in seen, key
        seen.add(key)
        assert s["tag"] == "".join(s["tag"].split()) and "(" not in s["tag"]
    for name in ("ack", "seek", "seekthr", "read", "pause", "resume", "stall", "setloc", "readpos", "getlocp", "lib", "reset", "resetstate", "mix", "xa", "cbctl", "resbuf"):
        assert name in rc.CASES
    # the two sub-cases the record leans on
    assert any(s["tag"] == "CdMix-80-00-80-00" for s in rc.CASES["mix"]())
    assert sum(1 for s in rc.CASES["seekthr"]() if s["tag"].startswith("wait-") is False) > 20


@needs_mips
def test_the_stub_assembles_and_exports_its_symbols(tmp_path):
    flat, syms = rc.build_stub(tmp_path)
    assert flat.is_file() and flat.stat().st_size > 0
    for name in (*rc.STUB_SYMBOLS, "load"):
        assert name in syms
    assert syms["load"] == 0x801E0000 and syms["_start"] >= syms["load"]


# --- the runner and the CLI, with Redux mocked (smoke.run_group) ---------------------------------------------------------

ONLY = ["--only", "mix"]      # the init steps and the three CdMix steps: nine steps


ADDR = {}     # filled by the world fixture: name -> address, the way the runner resolves a step's function and arguments


def step_text(st, drop=(), extra=""):
    """The log a probe that saw everything the step's `expect` asks for would write (the values are made up: validate() never
    judges values). `drop` names pieces to leave out (negative tests): ret, idle, st0, calls, ports, ccret, ints, cbsync..."""
    ex = st.get("expect") or {}
    n = max(st.get("repeat", 1), 1)
    fn = ADDR[st["fn"]] if isinstance(st["fn"], str) else st["fn"]
    args = [(ADDR[a] if isinstance(a, str) else a) & 0xFFFFFFFF for a in st.get("args", ())]
    args = (args + [0] * 4)[:4]
    out = [f"case {st['case']}", f"step {st['tag']} fn={fn:08x} args={','.join(f'{a:08x}' for a in args)} repeat={n} gap={st.get('gap', 0)} delay={st.get('delay', 0)}"]
    t = [1000]

    def at():
        t[0] += 10
        return t[0]

    cmds = list(ex.get("commands", [])) + [c for c in ex.get("has_commands", []) if c not in ex.get("commands", [])]
    stores = list((ex.get("ports") or {}).get("index_stores", []))
    for c in cmds:
        out.append(f"pw 1 idx=0 {c:02x} pc=80070100 t={at()}")
    for v in stores:
        out.append(f"pw 0 idx=0 {v:02x} pc=80070104 t={at()}")
    if ex.get("ports"):
        for _ in range(ex["ports"]["loads1"]):
            out.append(f"pr 1 idx=1 02 pc=80070110 t={at()}")
        for _ in range(ex["ports"]["loads3"]):
            out.append(f"pr 3 idx=1 e3 pc=8007010c t={at()}")
    for _ in range(ex.get("params", 0)):
        out.append(f"pw 2 idx=0 00 pc=80070104 t={at()}")
    if not any(ln.startswith("pw") for ln in out):
        out.append(f"pw 0 idx=0 01 pc=80070104 t={at()}")
    if not any(ln.startswith("pr") for ln in out):
        out.append(f"pr 3 idx=0 01 pc=8007010c t={at()}")
    for k in range((ex.get("ints", 0) - ex.get("int5", 0)) if "ints" not in drop else 0):
        nbytes = 8 if ex.get("resp8") and k == 0 else 1
        out += [f"pr 3 idx=1 e3 pc=8007010c t={at()}"] + [f"pr 1 idx=1 02 pc=80070110 t={at()}"] * nbytes + [f"pw 3 idx=1 07 pc=80070114 t={at()}"]
    for _ in range(ex.get("int5", 0)):
        out += [f"pr 3 idx=1 e5 pc=8007010c t={at()}", f"pr 1 idx=1 23 pc=80070110 t={at()}", f"pw 3 idx=1 07 pc=80070114 t={at()}"]
    for _ in range(max(ex.get("int2", 0), ex.get("pair_int2", 0))):
        out += [f"pr 3 idx=1 e2 pc=8007010c t={at()}", f"pr 1 idx=1 02 pc=80070110 t={at()}", f"pw 3 idx=1 07 pc=80070114 t={at()}"]
    for _ in range(ex.get("int1", 0)):
        out += [f"pr 3 idx=1 e1 pc=8007010c t={at()}", f"pr 1 idx=1 22 pc=80070110 t={at()}", f"pw 3 idx=1 07 pc=80070114 t={at()}"]
    for _ in range(max(ex.get("cbsync", 0), ex.get("pair_cbsync", 0)) if "cbsync" not in drop else 0):
        out.append(f"cbsync 2 02000000000000 t={at()}")
        out.append(f"cbend sync t={at()}")
    for k in range(ex.get("cbready", 0)):
        intr = 5 if ex.get("ready5") and k >= ex["cbready"] - ex["ready5"] else 1
        out.append(f"cbready {intr} 22000000000000 t={at()}")
        out.append(f"cbend ready t={at()}")
    for k in range(max(ex.get("takes", 0), ex.get("located", 0))):
        out.append(f"take {k + 1} words=3 t={at()} found=0@24/12 touched=12")
    for k in range(ex.get("hdrs", 0)):
        out.append(f"take-hdr {k + 1} 00:02:22 mode=2 sub=1,2,100,1")
    for port, idx in [(2, 2), (3, 2), (1, 3), (2, 3), (3, 3)][:ex.get("vol", 0)]:
        out.append(f"pw {port} idx={idx} 80 pc=80070118 t={at()}")
    for _ in range(ex.get("cc_sync", 0)):
        out.append(f"ccsync 801e0100 t={at()}")
    for _ in range(ex.get("cc_calls", 0)):
        out.append(f"ccall ready fn=80070000 cmd=09 t={at()}")
        if "ccret" not in drop:
            out.append(f"cret 00000001 cycles=3000 t={at()}")
    out.append(extra) if extra else None
    for tag, addr, length in st.get("look", ()):
        out.append(f"mem {tag} {addr:08x} {'a5' * length}")
    for _ in range(n if "calls" not in drop else 0):
        out.append(f"call 1 t={at()}")
        if "ret" not in drop:
            out.append(f"ret 1 00000001 cycles=10 at={at()}")
    if "st0" not in drop:
        out.append(f"st0 {(ex.get('ports') or {}).get('status_reads', 0)}")
    if "idle" not in drop:
        out.append(f"idle t={at()}")
    return "\n".join(out) + "\n"


def good_log(plan, **kw):
    """The log for a whole plan, plus one of each event kind the run as a whole must show."""
    body = "".join(step_text(st, **kw) for st in plan)
    return body + "done\n"


class Fake:
    """smoke.run_group replaced: writes the probe's log and result file the way the Lua side would, returns a smoke.Run."""

    def __init__(self, log_text=None, result=None, returncode=0, timed_out=False, exception=None, raises=None, edit=None, cases=("mix",),
                 bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios_lines = list(bios_lines)
        self.cases = cases
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception, self.raises, self.edit = timed_out, exception, raises, edit
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, timeout, env))
        if self.raises:
            raise self.raises
        plan = [s for s in rc.make_steps() if s["case"] in ("init", "ctrl", *self.cases)]
        text = self.log_text if self.log_text is not None else good_log(plan)
        if self.edit:
            text = self.edit(text)
        result = self.result if self.result is not None else f"PASS steps={len(plan)}"
        Path(env["MML_LIBCD_PLAN"]).with_name("probe.log").write_text(text)
        if result != "none":
            Path(env["MML_LIBCD_RESULT"]).write_text(result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    """A scratch build/ tree with the built EXEs and ELFs the runner wants, a disc image, a fake Redux binary and a stub that needs no
    assembler."""
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("ROCK_NEO.EXE", "main.elf", "SLUS_006.03", "logo.elf", "MML.bin"):
        (build / "us" / name).write_bytes(b"x")
    (build / "us" / "MML.cue").write_text('FILE "MML.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    monkeypatch.setattr(rc, "BUILD", build)
    monkeypatch.setattr(rc, "DEFAULT_OUT", build / "pc" / "libcd")
    monkeypatch.setattr(rc, "SCRATCH_PARENT", build / "pc" / "libcd-work")
    monkeypatch.setattr(rc, "DEFAULT_CUE", build / "us" / "MML.cue")
    monkeypatch.setattr(rc, "EXES", {"main": (build / "us" / "ROCK_NEO.EXE", build / "us" / "main.elf", "Game_run_frame_loop"),
                                      "logo": (build / "us" / "SLUS_006.03", build / "us" / "logo.elf", "Logo_main")})
    names = {s["fn"] for s in rc.make_steps()} | {"Game_run_frame_loop", "Logo_main", "CdGetSector"}
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 4 * i, 4, "func") for i, n in enumerate(sorted(names))])
    syms = {s: 0x801E0000 + 4 * i for i, s in enumerate(rc.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    ADDR.clear()
    ADDR.update({n: 0x80070000 + 4 * i for i, n in enumerate(sorted(names))})
    ADDR.update(syms)
    monkeypatch.setattr(rc, "build_stub", lambda work: (work / "stub.bin", syms))
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux)


def run_main(world, capsys, fake, *extra, only=ONLY):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        code = rc.main(["--redux", str(world["redux"]), *only, *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return code, cap.out, cap.err


def test_a_clean_run_exits_0_and_keeps_the_log(world, capsys):
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    n_steps = len([x for x in rc.make_steps() if x["case"] in ("init", "ctrl", "mix")])
    assert code == 0 and "== main: PASS" in out and err == ""
    assert out.count("\n") >= 1 + n_steps    # the result line and at least one line per step
    assert (world["build"] / "pc" / "libcd" / "main.log").read_text().startswith("case init")
    assert list((world["build"] / "pc" / "libcd-work").glob("mml-libcd-*")) == []
    (cmd, timeout, env), = fake.calls
    assert cmd[:3] == ["nice", "-n", "10"] and "-iso" in cmd and "-exe" in cmd and "-interpreter" in cmd and timeout == 900.0
    assert cmd[cmd.index("-iso") + 1] == str(world["build"] / "us" / "MML.cue")


def test_only_selects_whole_case_names_and_keeps_init(world, capsys):
    code, out, err = run_main(world, capsys, Fake(), "--list")
    assert code == 0 and out.splitlines()[0] == "init: ResetGraph0" and all(l.split(":")[0] in ("init", "ctrl", "mix") for l in out.splitlines())
    code, out, err = run_main(world, capsys, Fake(), "--list", only=["--only", "ack"])
    assert {l.split(":")[0] for l in out.splitlines()} == {"init", "ctrl", "ack"}        # the controls are always there; no substring matches
    code, out, err = run_main(world, capsys, Fake(), "--list", only=["--only", "nosuchcase"])
    assert code == 2 and "nosuchcase" in err


def test_a_relative_redux_path_reaches_the_runner_absolute(world, capsys, monkeypatch):
    monkeypatch.chdir(world["redux"].parent)
    fake = Fake()
    monkeypatch.setattr(smoke, "run_group", fake)
    code = rc.main(["--redux", world["redux"].name, *ONLY])
    cap = capsys.readouterr()
    assert code == 0, cap.out + cap.err
    (cmd, _, _), = fake.calls
    exe = cmd[cmd.index("-no-ui") - 1]
    assert os.path.isabs(exe) and exe == str(world["redux"])


def test_a_missing_redux_or_an_outside_out_is_a_setup_error(world, capsys, tmp_path):
    assert rc.main(["--redux", str(tmp_path / "nope"), *ONLY]) == 2
    assert "setup error" in capsys.readouterr().err
    assert rc.main(["--redux", str(world["redux"]), "--out", str(tmp_path / "outside"), *ONLY]) == 2
    assert "not under" in capsys.readouterr().err
    assert not (tmp_path / "outside").exists()


def test_the_bios_reaches_the_retained_record_and_the_result_line(world, capsys):
    code, out, err = run_main(world, capsys, Fake())
    assert code == 0 and "BIOS SCPH-7001 (US) (502224b6))" in out, out + err
    assert (world["build"] / "pc" / "libcd" / "main.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
    assert not (world["build"] / "pc" / "libcd" / "main.log").read_text().startswith("bios")     # the strictly parsed log is untouched


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    code, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert code == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert (world["build"] / "pc" / "libcd" / "main.bios").read_text() == "bios ?\n"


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
    code, out, err = run_main(world, capsys, Sequence(Fake(), Fake(bios_lines=OTHER)), "--exe", "main", "--exe", "logo")
    assert code == 1 and "the runs loaded different BIOSes" in err and "OpenBIOS" in err and "SCPH-7001 (US) (502224b6)" in err
    d = world["build"] / "pc" / "libcd"
    assert (d / "main.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n" and (d / "logo.bios").read_text() == "bios OpenBIOS\n"
    assert (d / "main.log").is_file() and (d / "logo.log").is_file()


def test_two_exes_with_one_unknown_bios_are_not_a_mismatch(world, capsys):
    code, out, err = run_main(world, capsys, Sequence(Fake(), Fake(bios_lines=())), "--exe", "main", "--exe", "logo")
    assert code == 0 and "different BIOSes" not in err and "BIOS unknown" in out
    code, out, err = run_main(world, capsys, Sequence(Fake(bios_lines=()), Fake(bios_lines=())), "--exe", "main", "--exe", "logo")
    assert code == 0 and err == ""


def test_a_symlink_where_the_bios_record_goes_is_a_setup_error(world, capsys, tmp_path):
    out_dir = world["build"] / "pc" / "libcd"
    out_dir.mkdir(parents=True)
    (out_dir / "main.bios").symlink_to(tmp_path / "elsewhere")
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "BIOS record" in err and fake.calls == [] and not (tmp_path / "elsewhere").exists()


def test_a_missing_exe_is_a_setup_error(world, capsys):
    (world["build"] / "us" / "ROCK_NEO.EXE").unlink()
    code, out, err = run_main(world, capsys, Fake())
    assert code == 2 and "ROCK_NEO.EXE is missing" in err


def run_edit(world, capsys, edit, cases=("mix",), **kw):
    only = [x for c in cases for x in ("--only", c)]
    return run_main(world, capsys, Fake(edit=edit, cases=cases, **kw), only=only)


def drop_lines(prefix, step_tag, nth=None):
    """edit: remove the lines starting with `prefix` from the part of the log that belongs to step `step_tag`."""
    def edit(text):
        out, inside = [], False
        for ln in text.splitlines():
            if ln.startswith("step "):
                inside = ln.split()[1] == step_tag
            if inside and ln.startswith(prefix):
                continue
            out.append(ln)
        return "\n".join(out) + "\n"
    return edit


def test_a_probe_that_logged_too_few_steps_fails(world, capsys):
    code, out, err = run_main(world, capsys, Fake(edit=lambda t: t[:t.index("case ctrl")] + "done\n"))
    assert code == 1 and "steps logged" in out + err


def test_pass_needs_the_final_marker_and_the_step_count(world, capsys):
    code, out, err = run_edit(world, capsys, lambda t: t.replace("done\n", ""))
    assert code == 1 and "no final `done` marker" in out + err
    code, out, err = run_edit(world, capsys, lambda t: t, result="PASS steps=3")
    assert code == 1 and "does not say PASS steps=" in out + err
    code, out, err = run_edit(world, capsys, lambda t: t, result="none")
    assert code == 1


def test_pass_needs_each_steps_identity(world, capsys):
    code, out, err = run_edit(world, capsys, lambda t: t.replace("step CdInit ", "step CdWhat ", 1))
    assert code == 1 and "identity" in out + err
    code, out, err = run_edit(world, capsys, lambda t: t.replace("args=00000000,00000000,00000000,00000000", "args=00000001,00000000,00000000,00000000", 1))
    assert code == 1 and "identity" in out + err


def test_pass_needs_every_call_to_return_and_the_step_to_finish(world, capsys):
    code, out, err = run_edit(world, capsys, drop_lines("ret ", "CdInit"))
    assert code == 1 and "does not parse" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("idle", "CdInit"))
    assert code == 1 and "no idle line" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("st0", "CdInit"))
    assert code == 1 and "status-port read count" in out + err
    code, out, err = run_edit(world, capsys, lambda t: drop_lines("ret ", "CdInit")(drop_lines("call ", "CdInit")(t)))
    assert code == 1 and "calls logged" in out + err


def test_pass_needs_the_controller_observations_and_the_callbacks(world, capsys):
    code, out, err = run_edit(world, capsys, drop_lines("pw 1", "CdInit"))
    assert code == 1 and "expected" in out + err and "commands" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("pw 3", "CdInit"))
    assert code == 1 and "interrupts seen" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("cbsync", "SeekP-control"))
    assert code == 1 and "sync callbacks seen" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("cbready", "ReadS-control"))
    assert code == 1 and "ready callbacks seen" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("take ", "ReadS-control"))
    assert code == 1 and "data takes seen" in out + err


def test_the_independent_controls_must_show(world, capsys):
    """ctrl runs with every selection: the port counts the instrumentation must see, whatever the library does."""
    code, out, err = run_edit(world, capsys, lambda t: t.replace("st0 5", "st0 4", 1))
    assert code == 1 and "status-port reads seen" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("pw 0", "ctl_ports"))
    assert code == 1 and "port stores" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("pr 3", "ctl_ports"))
    assert code == 1 and "loads of port 3" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("take ", "ReadS-control"))
    assert code == 1


def drop_matching(prefix, step_tag=None):
    """edit: remove the lines that start with `prefix` (in one step, or everywhere)."""
    def edit(text):
        out, inside = [], step_tag is None
        for ln in text.splitlines():
            if ln.startswith("step ") and step_tag is not None:
                inside = ln.split()[1] == step_tag
            if inside and ln.startswith(prefix):
                continue
            out.append(ln)
        return "\n".join(out) + "\n"
    return edit


def test_second_responses_response_bytes_and_callback_ends_are_evidence(world, capsys):
    """The cases that measure a command's second response, its response bytes and the order of callbacks must have the observations
    (presence, never values): INT2 flag reads, response FIFO byte reads, every callback's end. One omission at a time, in the control
    that depends on it and everywhere."""
    code, out, err = run_edit(world, capsys, lambda t: t)
    assert code == 0, out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 3 idx=1 e2", "SeekP-control"))
    assert code == 1 and "INT2 seen" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 3 idx=1 e2"))
    assert code == 1 and "INT2 seen" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 1 idx=1", "SeekP-control"))
    assert code == 1 and "without a response byte" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 1 idx=1"))
    assert code == 1 and "without a response byte" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("cbend", "SeekP-control"))
    assert code == 1 and "without an end" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("cbend"))
    assert code == 1 and "without an end" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("cbend", "ReadS-control"))
    assert code == 1 and "without an end" in out + err
    # the same in the cases that measure it: the second response and the callbacks of a Pause called from a callback
    tag = "ReadS-Pause-in-ready-CdControl-skip2-sync"
    code, out, err = run_edit(world, capsys, lambda t: t, cases=("cbctl",))
    assert code == 0, out + err
    code, out, err = run_edit(world, capsys, drop_matching("cbend", tag), cases=("cbctl",))
    assert code == 1 and "without an end" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 1 idx=1"), cases=("cbctl", "resbuf"))
    assert code == 1 and "without a response byte" in out + err
    code, out, err = run_edit(world, capsys, drop_matching("pr 3 idx=1 e2", "Pause-after-second"), cases=("resbuf",))
    assert code == 1 and "INT2 seen" in out + err


def edit_steps(case, tags, keep=None, transform=None):
    """edit: in the steps `tags` of case `case` only (the controls and every other step stay intact), drop the lines `keep(line)` rejects
    and/or rewrite the others with `transform(line)`."""
    def edit(text):
        out, cur, inside = [], None, False
        for ln in text.splitlines():
            if ln.startswith("case "):
                cur = ln.split()[1]
            if ln.startswith("step "):
                inside = cur == case and ln.split()[1] in tags
            if inside and not ln.startswith(("case ", "step ")):
                if keep is not None and not keep(ln):
                    continue
                if transform is not None:
                    ln = transform(ln)
            out.append(ln)
        return "\n".join(out) + "\n"
    return edit


def move_int2(case, src, dst):
    """edit: the INT2 of step `src` (flag read, response byte, acknowledge) happens in step `dst` instead (a near seek answers at once, a far one
    in the wait for it)."""
    def edit(text):
        lines, group, cur, inside, out = text.splitlines(), [], None, False, []
        for i, ln in enumerate(lines):
            if ln.startswith("case "):
                cur = ln.split()[1]
            if ln.startswith("step "):
                inside = cur == case and ln.split()[1] == src
            if inside and ln.startswith("pr 3 idx=1 e2"):
                group = lines[i:i + 3]
        assert group, "no INT2 in the source step"
        cur = None
        for ln in lines:
            if ln.startswith("case "):
                cur = ln.split()[1]
            if ln.startswith("step "):
                inside_src = cur == case and ln.split()[1] == src
                inside_dst = cur == case and ln.split()[1] == dst
            elif ln in group and inside_src:
                continue
            out.append(ln)
            if ln.startswith("step ") and inside_dst:
                out += group
        return "\n".join(out) + "\n"
    return edit


def compose(*edits):
    def edit(text):
        for e in edits:
            text = e(text)
        return text
    return edit


# (case, the command step, the CdSync(0) that waits for it)
PAIRS = [("seek", "to-base", "wait-base"), ("seek", "1000-to-1000", "wait-1000-to-1000"), ("seekthr", "base-10+", "wait-base-10+"),
         ("seekthr", "10+", "wait-10+"), ("ack", "SeekP-0", "wait-SeekP-0"), ("ack", "Init", "wait-Init"), ("ack", "Init-again", "wait-Init-again"),
         ("resetstate", "SeekP-5000-CdReset0", "wait-CdReset0")]


@pytest.mark.parametrize("case,first,wait", PAIRS)
def test_a_seek_or_init_and_its_wait_must_show_the_second_response_with_its_bytes(world, capsys, case, first, wait):
    """The measurements of SeekP's latency (Q3) and Init's (Q4) rest on the second response (INT2) and its response bytes, which may come in
    the command's step (a near seek) or in the wait for it (a far one). Presence only: one omission at a time, in the measurement steps, with
    the independent controls (ctrl) left intact."""
    code, out, err = run_edit(world, capsys, lambda t: t, cases=(case,))
    assert code == 0, out + err
    # the second response in the wait instead of the command's step: still evidence
    code, out, err = run_edit(world, capsys, move_int2(case, first, wait), cases=(case,))
    assert code == 0, out + err
    # no INT2 flag read in either step of the pair
    code, out, err = run_edit(world, capsys, edit_steps(case, {first, wait}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e2")), cases=(case,))
    assert code == 1 and "INT2 seen across the command and its wait" in out + err
    # it came, but no response byte was read through port 1 in the step it came in (the wait, or the command's step)
    edit = compose(move_int2(case, first, wait), edit_steps(case, {wait}, keep=lambda ln: not ln.startswith("pr 1 idx=1")))
    code, out, err = run_edit(world, capsys, edit, cases=(case,))
    assert code == 1 and "without a response byte" in out + err
    code, out, err = run_edit(world, capsys, edit_steps(case, {first}, keep=lambda ln: not ln.startswith("pr 1 idx=1")), cases=(case,))
    assert code == 1 and "without a response byte" in out + err
    # the controls alone do not make up for it
    code, out, err = run_edit(world, capsys, edit_steps(case, {first, wait}, keep=lambda ln: not ln.startswith(("pr 3 idx=1 e2", "pr 1 idx=1"))),
                              cases=(case,))
    assert code == 1


def test_every_seek_and_wait_pair_of_the_measurement_cases_is_marked():
    """The pairs are found, not listed: every SeekP/Init followed by the CdSync(0) that waits for it, in every case."""
    plan = rc.make_steps()
    assert any((s.get("expect") or {}).get("pair_int2") for s in plan)
    for a, b in zip(plan, plan[1:]):
        ea, eb = a.get("expect") or {}, b.get("expect") or {}
        if ea.get("pair_int2"):
            assert eb.get("pair") == ea["pair"] and b["fn"] == "CdSync" and b["args"][0] == 0 and a["case"] == b["case"]
    # no pair is lost: the seek and seekthr cases are made of nothing else
    for case in ("seek", "seekthr"):
        steps_ = [s for s in plan if s["case"] == case]
        assert [bool((s.get("expect") or {}).get("pair")) for s in steps_] == [True] * len(steps_)


# the other measurement steps whose facts the doc draws on; each omission is one the controls cannot make up for
OBSERVATIONS = [
    # (cases, step edit, what the message says)
    (("reset",), edit_steps("reset", {"CdReset-0"}, keep=lambda ln: not ln.startswith("pw 1 idx=0 0c")), "commands"),
    (("reset",), edit_steps("reset", {"CdReset-1"}, keep=lambda ln: not ln.startswith(("pw 2 idx=2", "pw 3 idx=2", "pw 1 idx=3", "pw 2 idx=3", "pw 3 idx=3"))),
     "volume register stores"),
    (("resetstate",), edit_steps("resetstate", {"CdInit"}, keep=lambda ln: not ln.startswith(("pw 3 idx=3", "pw 2 idx=3"))), "volume register stores"),
    (("resetstate",), edit_steps("resetstate", {"ReadS-no-Setloc-CdInit"}, transform=lambda ln: ln.replace("found=0@24/12", "found=none")),
     "located in the image"),
    (("resetstate",), edit_steps("resetstate", {"ReadS-no-Setloc-CdInit"}, keep=lambda ln: not ln.startswith("take-hdr")), "sector headers"),
    (("mix",), edit_steps("mix", {"CdMix-80-00-80-00"}, keep=lambda ln: not ln.startswith("pw 3 idx=3")), "volume register stores"),
    (("fresh",), edit_steps("fresh", {"ReadS-no-Setloc"}, keep=lambda ln: not ln.startswith("take ")), "data takes"),
    (("fresh",), edit_steps("fresh", {"ReadS-no-Setloc"}, keep=lambda ln: not ln.startswith("cbready")), "ready callbacks"),
    (("fresh",), edit_steps("fresh", {"GetlocP-fresh"}, keep=lambda ln: not ln.startswith("pr 1 idx=1")), "response byte"),
    (("resume",), edit_steps("resume", {"ReadS-resume"}, keep=lambda ln: not ln.startswith("take ")), "data takes"),
    (("resume",), edit_steps("resume", {"ReadS-next"}, transform=lambda ln: ln.replace("found=0@24/12", "found=none")), "located in the image"),
    (("resume",), edit_steps("resume", {"ReadS-after-SeekP"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e1")), "INT1"),
    (("stall",), edit_steps("stall", {"ReadS-resume-a0"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e1")), "INT1"),
    (("xa",), edit_steps("xa", {"ReadS-a0"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e1")), "INT1"),
    (("xa",), edit_steps("xa", {"ReadS-e8-f1c0"}, keep=lambda ln: not ln.startswith("cbready")), "ready callbacks"),
    (("ack",), edit_steps("ack", {"Getstat-0", "Pause-idle-0"}, keep=lambda ln: not ln.startswith("cbsync")), "sync callbacks"),
    (("ack",), edit_steps("ack", {"Pause-reading"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e2")), "INT2"),
    (("lib",), edit_steps("lib", {"CdControlB-Getstat"}, keep=lambda ln: not ln.startswith("cbsync")), "sync callbacks"),
    (("lib",), edit_steps("lib", {"CdSync0-busy"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e2")), "INT2"),
    (("lib",), edit_steps("lib", {"CdControlB-SeekP"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e2")), "INT2"),
    (("getlocp",), edit_steps("getlocp", {"GetlocP-after-seek"}, keep=lambda ln: not ln.startswith("pr 1 idx=1")), "response byte"),
    (("cbctl",), edit_steps("cbctl", {"ReadS-GetlocP-in-ready"}, keep=lambda ln: not ln.startswith("ccsync")), "CdSync calls from a callback"),
    (("cbctl",), edit_steps("cbctl", {"SeekP-far-CdControl-Pause"}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e2")), "INT2"),
    (("cbctl",), edit_steps("cbctl", {"ReadS-resume-CdControl-skip2"}, transform=lambda ln: ln.replace("found=0@24/12", "found=none")),
     "located in the image"),
]


@pytest.mark.parametrize("cases,edit,message", OBSERVATIONS, ids=[f"{c[0]}-{i}" for i, (c, _, _) in enumerate(OBSERVATIONS)])
def test_each_measurement_case_needs_the_observation_its_facts_rest_on(world, capsys, cases, edit, message):
    """The audit of every measurement case (docs/pc-cd.md, "Measured record", "What a PASS needs"): one planned observation removed from
    the measuring steps, with the controls (ctrl) intact, is a FAIL."""
    code, out, err = run_edit(world, capsys, lambda t: t, cases=cases)
    assert code == 0, out + err
    code, out, err = run_edit(world, capsys, edit, cases=cases)
    assert code == 1 and message in out + err, out + err


# (case, step, memory tag): every step that planned to look at memory
LOOKS = [("resbuf", "Pause-first", "result"), ("resbuf", "Pause-after-second", "result"), ("resbuf", "SeekP-first", "result"),
         ("resbuf", "SeekP-after-second", "result"), ("cbctl", "ReadS-Pause-in-ready-CdControl-skip2-sync", "cbresult"),
         ("cbctl", "SeekP-far-CdControlB-Pause", "cbresult"), ("ack", "Getstat-0", "result"), ("seek", "wait-base", "result")]


@pytest.mark.parametrize("case,step,tag", LOOKS)
def test_every_planned_look_must_be_in_the_log_whole(world, capsys, case, step, tag):
    """The result-buffer facts (Q13: did the second response overwrite the caller's buffer?) rest on the snapshots: a missing one, a
    truncated one or one at another address is a FAIL; the bytes are never judged."""
    code, out, err = run_edit(world, capsys, lambda t: t, cases=(case,))
    assert code == 0, out + err
    code, out, err = run_edit(world, capsys, edit_steps(case, {step}, keep=lambda ln: not ln.startswith(f"mem {tag} ")), cases=(case,))
    assert code == 1 and f"the planned look at {tag!r}" in out + err and "is not in the log" in out + err
    for cut in (2, 4):          # one byte short, two bytes short
        code, out, err = run_edit(world, capsys,
                                  edit_steps(case, {step}, transform=lambda ln: ln[:-cut] if ln.startswith(f"mem {tag} ") else ln), cases=(case,))
        assert code == 1 and f"the look at {tag!r} is" in out + err
    code, out, err = run_edit(world, capsys,
                              edit_steps(case, {step}, transform=lambda ln: ln.replace(" 801c", " 801d", 1) if ln.startswith(f"mem {tag} ") else ln),
                              cases=(case,))
    assert code == 1 and f"the look at {tag!r} is" in out + err
    code, out, err = run_edit(world, capsys, edit_steps(case, {step}, transform=lambda ln: ln.replace("a5a5", "0000") if ln.startswith(f"mem {tag} ") else ln),
                              cases=(case,))
    assert code == 0, out + err                    # bytes are never judged


def test_every_look_of_the_plan_is_covered_by_a_name_and_an_address():
    """A look is (tag, address, length) and names a snapshot per step: no step looks twice at the same tag."""
    for st in rc.make_steps():
        tags = [t for t, _, _ in st["look"]]
        assert len(tags) == len(set(tags)), st["tag"]


def test_the_response_fifo_control_must_be_seen(world, capsys):
    code, out, err = run_edit(world, capsys, drop_matching("pr 1 idx=1", "ctl_ports"))
    assert code == 1 and "loads of the response FIFO" in out + err


def test_callback_pairing_is_last_in_first_out():
    def step(*events):
        log = f"case c\nstep S fn=80070000 args={ARGS} repeat=1 gap=0 delay=0\ncall 1 t=1\n"
        t = 10
        for e in events:
            t += 1
            log += (f"{e} 2 02000000000000 t={t}\n" if e in ("cbsync", "cbready") else f"{e} t={t}\n")
        return rc.parse_log(log + "ret 1 00000001 cycles=1 at=99\nidle t=100\n")[0]
    assert rc.callback_pairing(step()) == []
    assert rc.callback_pairing(step("cbready", "cbsync", "cbend sync", "cbend ready")) == []          # nested, in order
    assert rc.callback_pairing(step("cbready", "cbsync", "cbend ready", "cbend sync"))                  # crossed
    assert rc.callback_pairing(step("cbsync")) and rc.callback_pairing(step("cbend sync"))              # no end / no entry
    assert rc.callback_pairing(step("cbsync", "cbend ready"))                                           # the wrong kind


def test_a_selection_needs_the_callbacks_it_uses_installed_first(world, capsys, monkeypatch):
    """The library drops its callbacks at CdInit and CdReset: a plan must not rely on what an earlier case left. Every selection of the
    real plan is clean; a control that did not install its own would fail --only reset (the case ends in CdInit)."""
    steps_ = rc.make_steps()
    assert rc.plan_problems(steps_) == []
    for name in rc.CASES:
        sel = [s for s in steps_ if s["case"] in rc.ALWAYS or s["case"] == name]
        assert rc.plan_problems(sel) == [], name
    # a plan, resolved the way the runner does it (fn is an address, the name stays in fname): the same answer
    res = [dict(s, fname=s["fn"], fn=0x80070000) for s in steps_]
    assert rc.plan_problems(res) == []
    cut = [s for s in steps_ if not (s["case"] == "ctrl" and s["fn"] in ("CdSyncCallback", "CdReadyCallback"))]
    bad = rc.plan_problems([s for s in cut if s["case"] in rc.ALWAYS or s["case"] == "reset"])
    assert any("sync callback" in b and "SeekP-control" in b for b in bad) and any("ready callback" in b for b in bad)
    # and through the CLI: the selection that ends in CdInit works, a control without its own installs is refused before Redux starts
    fake = Fake(cases=("reset",))
    code, out, err = run_main(world, capsys, fake, only=["--only", "reset"])
    assert code == 0, out + err
    old = rc.case_ctrl
    monkeypatch.setattr(rc, "case_ctrl", lambda: [s for s in old() if s["fn"] not in ("CdSyncCallback", "CdReadyCallback")])
    fake = Fake(cases=("reset",))
    code, out, err = run_main(world, capsys, fake, only=["--only", "reset"])
    assert code == 2 and "need a callback" in err and fake.calls == []


def test_a_callback_call_needs_its_return(world, capsys):
    code, out, err = run_edit(world, capsys, drop_lines("cret", "ReadS-Pause-in-ready-CdControl-skip2-sync"), cases=("cbctl",))
    assert code == 1 and "callback calls but" in out + err
    code, out, err = run_edit(world, capsys, drop_lines("ccall", "ReadS-Pause-in-ready-CdControl-skip2-sync"), cases=("cbctl",))
    assert code == 1
    code, out, err = run_edit(world, capsys, lambda t: t, cases=("cbctl",))
    assert code == 0, out + err


def test_a_complete_log_passes_and_a_failed_one_keeps_the_log(world, capsys):
    code, out, err = run_edit(world, capsys, lambda t: t)
    assert code == 0 and "== main: PASS" in out
    code, out, err = run_edit(world, capsys, lambda t: t.replace("done\n", ""))
    assert code == 1 and (world["build"] / "pc" / "libcd" / "main.log").is_file()


def test_a_symlinked_or_hard_linked_output_is_refused_before_redux_starts(world, capsys, tmp_path):
    out_dir = world["build"] / "pc" / "libcd"
    out_dir.mkdir(parents=True)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    log = out_dir / "main.log"
    log.symlink_to(sentinel)
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "symbolic link" in err and fake.calls == [] and sentinel.read_text() == "keep me\n"
    log.unlink()
    os.link(sentinel, log)
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "hard links" in err and fake.calls == [] and sentinel.read_text() == "keep me\n"
    log.unlink()
    log.mkdir()
    code, out, err = run_main(world, capsys, Fake())
    assert code == 2 and "not a plain file" in err
    log.rmdir()
    # a link that appears after the check (between it and the write) is not followed either
    with pytest.raises(rc.SetupError):
        log.symlink_to(sentinel)
        rc.write_output_file(log, "overwritten\n")
    assert sentinel.read_text() == "keep me\n"
    log.unlink()
    os.link(sentinel, log)
    with pytest.raises(rc.SetupError):
        rc.write_output_file(log, "overwritten\n")
    assert sentinel.read_text() == "keep me\n"


def test_a_symlinked_out_directory_leaving_build_is_refused(world, capsys, tmp_path):
    outside = tmp_path / "elsewhere"
    outside.mkdir()
    (world["build"] / "pc").mkdir()
    (world["build"] / "pc" / "libcd").symlink_to(outside)
    code, out, err = run_main(world, capsys, Fake())
    assert code == 2 and "not under" in err and list(outside.iterdir()) == []


def test_a_failed_run_is_exit_1_and_keeps_its_log(world, capsys):
    code, out, err = run_main(world, capsys, Fake(result="FAIL case mix step CdMix-11-22-33-44: boom", returncode=1))
    assert code == 1 and "boom" in out + err
    assert (world["build"] / "pc" / "libcd" / "main.log").is_file()
    code, out, err = run_main(world, capsys, Fake(exception="Exception: Reserved Instruction"))
    assert code == 1 and "CPU exception" in out + err


def test_a_timeout_is_exit_1(world, capsys):
    code, out, err = run_main(world, capsys, Fake(timed_out=True, result=None, returncode=-9), "--timeout", "5")
    assert code == 1 and "timeout of 5 s" in out + err


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    code, out, err = run_main(world, capsys, Fake(raises=smoke.Terminated(15)))
    assert code == 143 and "signal 15" in err
    assert list((world["build"] / "pc" / "libcd-work").glob("mml-libcd-*")) == []


# --- r5: Q9's sector identification, Q12's complete callback pairs, and the mechanical deletion sweep ---------------------------

def nth_pair_removed(case, tags, kind, n):
    """edit: in the steps `tags` of `case`, remove the n-th (0-based) whole callback pair of `kind` ('sync'|'ready'): its entry line and
    its `cbend`, nothing else."""
    def edit(text):
        out, cur, inside, buf = [], None, False, []
        def flush():
            nonlocal buf
            pairs = sw.callback_pairs(buf, kind)
            drop = set(pairs[n]) if len(pairs) > n else set()
            out.extend(ln for i, ln in enumerate(buf) if i not in drop)
            buf = []
        for ln in text.splitlines():
            if ln.startswith(("case ", "step ")):
                flush()
                if ln.startswith("case "):
                    cur = ln.split()[1]
                else:
                    inside = cur == case and ln.split()[1] in tags
                out.append(ln)
            elif inside:
                buf.append(ln)
            else:
                out.append(ln)
        flush()
        return "\n".join(out) + "\n"
    return edit


SEEKP_FAR = ["SeekP-far-CdControl-Getstat", "SeekP-far-CdControl-Pause", "SeekP-far-CdControlB-Getstat", "SeekP-far-CdControlB-Pause"]


@pytest.mark.parametrize("tag", SEEKP_FAR)
def test_the_sync_callback_measurements_need_the_outer_and_the_commanded_callback(world, capsys, tag):
    """Q12: a sync callback that issues a command. The step shows the outer SeekP's sync callback and the commanded operation's: removing a
    whole pair (entry and end) of either leaves one, which is a FAIL; removing only an entry or only an end is the pairing check's."""
    code, out, err = run_edit(world, capsys, lambda t: t, cases=("cbctl",))
    assert code == 0, out + err
    for n in (0, 1):
        code, out, err = run_edit(world, capsys, nth_pair_removed("cbctl", {tag}, "sync", n), cases=("cbctl",))
        assert code == 1 and "1 sync callbacks seen, 2 expected" in out + err, out + err
    code, out, err = run_edit(world, capsys, edit_steps("cbctl", {tag}, keep=lambda ln: not ln.startswith("cbsync")), cases=("cbctl",))
    assert code == 1
    code, out, err = run_edit(world, capsys, edit_steps("cbctl", {tag}, keep=lambda ln: not ln.startswith("cbend")), cases=("cbctl",))
    assert code == 1


@pytest.mark.parametrize("tag", ["ReadS-Pause-in-ready-CdControl-skip2-sync", "ReadS-Pause-in-ready-CdControlB-skip0", "ReadS-GetlocP-in-ready"])
def test_a_command_from_a_ready_callback_needs_its_own_sync_callback_too(world, capsys, tag):
    code, out, err = run_edit(world, capsys, nth_pair_removed("cbctl", {tag}, "sync", 1), cases=("cbctl",))
    assert code == 1 and "sync callbacks seen, 2 expected" in out + err


def xa_edit(tag, **kw):
    return edit_steps("xa", {tag}, **kw)


def test_xa_needs_the_sector_identification_where_q9_relies_on_it(world, capsys):
    """Q9 tells delivered audio+real-time sectors from data sectors: a whole-sector take (Setmode bit 5) by its header and its place in the
    image, a payload-only take by where its bytes lie, or stated `ambiguous`; `none` is no identification."""
    code, out, err = run_edit(world, capsys, lambda t: t, cases=("xa",))
    assert code == 0, out + err
    for tag in ("ReadS-e8-f1c0", "ReadS-e0", "ReadS-a8-f1c0", "ReadS-28-f1c0"):          # bit 5 set: header and location
        code, out, err = run_edit(world, capsys, xa_edit(tag, keep=lambda ln: not ln.startswith("take-hdr")), cases=("xa",))
        assert code == 1 and "sector headers read" in out + err, tag
        code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=none")), cases=("xa",))
        assert code == 1 and "no sector identification" in out + err and "located in the image" in out + err, tag
        code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=ambiguous")), cases=("xa",))
        assert code == 1 and "located in the image" in out + err, tag                   # ambiguous is not enough with the header on
    for tag in ("ReadS-88-f1c0", "ReadS-80"):                  # bit 5 clear, bit 6 clear: payload only, the data sectors must be placed
        code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=none")), cases=("xa",))
        assert code == 1 and "no sector identification" in out + err, tag
        code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=ambiguous")), cases=("xa",))
        assert code == 1 and "located in the image" in out + err, tag
    # bit 6 set, payload only (0xC8): every sector may be ambiguous, which is stated and accepted; none is not
    tag = "ReadS-c8-f1c0"
    code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=ambiguous")), cases=("xa",))
    assert code == 0, out + err
    code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=none")), cases=("xa",))
    assert code == 1 and "no sector identification" in out + err
    code, out, err = run_edit(world, capsys, xa_edit(tag, transform=lambda ln: ln.replace("found=0@24/12", "found=outside-ram")), cases=("xa",))
    assert code == 1 and "no sector identification" in out + err
    # the modes that deliver nothing at 1x with bit 6 stay unconstrained
    code, out, err = run_edit(world, capsys, xa_edit("ReadS-68-f1c0", keep=lambda ln: not ln.startswith(("take", "cbready"))), cases=("xa",))
    assert code == 0, out + err


def test_every_xa_read_that_delivers_names_its_identification():
    steps_ = {s["tag"]: (s.get("expect") or {}) for s in rc.case_xa()}
    for tag, ex in steps_.items():
        if tag.startswith("ReadS-"):
            md = int(tag.split("-")[1], 16)
            if not md & 0x40 or md & 0x80:                      # a mode that delivers
                assert ex.get("ident") and ex.get("takes"), tag
                assert bool(ex.get("hdrs")) == bool(md & 0x20), tag
                assert bool(ex.get("located")) == bool(md & 0x20 or not md & 0x40), tag
            else:
                assert not ex.get("takes"), tag


def test_parameters_callback_results_and_data_are_evidence_too(world, capsys):
    code, out, err = run_edit(world, capsys, edit_steps("setloc", {"Setloc-0-000222"}, keep=lambda ln: not ln.startswith("pw 2 idx=0")), cases=("setloc",))
    assert code == 1 and "parameter bytes with a recovered value written" in out + err
    code, out, err = run_edit(world, capsys, edit_steps("ack", {"Getstat-0"}, transform=lambda ln: sw.re.sub(r"^(cbsync \d+) \S+", r"\1 --------------", ln)),
                              cases=("ack",))
    assert code == 1 and "without their result bytes" in out + err
    code, out, err = run_edit(world, capsys, edit_steps("resume", {"ReadS-1"}, transform=lambda ln: ln.replace("touched=12", "touched=0")), cases=("resume",))
    assert code == 1 and "touched no byte" in out + err
    # a read that had time to deliver shows its INT1 and ready callback where the state is the measurement
    for case, tag in (("pause", "ReadS-a0-1"), ("pause", "ReadS-20-2"), ("getlocp", "ReadS"), ("ack", "ReadN"), ("ack", "ReadS")):
        code, out, err = run_edit(world, capsys, edit_steps(case, {tag}, keep=lambda ln: not ln.startswith("pr 3 idx=1 e1")), cases=(case,))
        assert code == 1 and "INT1" in out + err, (case, tag)
    # and not where the read had not: 300,000 cycles at 2x, 700,000 at 1x
    for tag in ("ReadS-a0-0", "ReadS-20-0", "ReadS-20-1"):
        assert not (next(s for s in rc.case_pause() if s["tag"] == tag).get("expect") or {}).get("int1"), tag


# --- the deletion sweep ----------------------------------------------------------------------------------------------------

@pytest.fixture
def mock_log(world):
    plan = rc.make_steps()
    return plan, good_log(plan)


def test_the_mock_log_of_the_whole_plan_validates(world, mock_log):
    plan, text = mock_log
    logs = rc.parse_log(text)
    assert rc.validate(sw.resolve(plan, logs), logs, text, f"PASS steps={len(plan)}") == []


@pytest.mark.parametrize("per_step", [False, True], ids=["per-case", "per-step"])
def test_deleting_any_kind_of_observation_from_a_measuring_step_fails_unless_listed(world, mock_log, per_step):
    """For every case and every kind of observation line the log has (commands, parameters, volume stores, INT1/2/3/5 flag reads, response
    bytes, interrupt acknowledges, callback pairs as whole pairs and the last pair of two, callback calls and returns, takes, their `found`,
    `touched` and header, memory looks, calls and returns, status counts, callbacks' result bytes), remove all of that kind from the case's
    measuring steps (the `ctrl` controls untouched) and run `validate`: it must fail, unless (case, kind, step) is in `libcd_sweep.ALLOW`
    (each row with its reason; the doc's audit table has the same rows)."""
    plan, text = mock_log
    gaps = sw.sweep(plan, text, per_step=per_step)
    assert sw.unexpected(gaps) == []


@pytest.mark.skipif(not os.environ.get("MML_LIBCD_REAL_LOG"), reason="set MML_LIBCD_REAL_LOG to a retained probe log (build/pc/libcd/main.log)")
def test_no_allow_list_alternative_is_stale_on_a_real_probe_log():
    """Every alternative of every row (a case, a kind, a step) covers a deletion of the retained capture that passes (both modes)."""
    plan = rc.make_steps()
    text = Path(os.environ["MML_LIBCD_REAL_LOG"]).read_text()
    assert sw.stale(sw.sweep(plan, text) + sw.sweep(plan, text, per_step=True)) == []


def test_the_sweep_does_find_a_requirement_that_is_missing(world, monkeypatch):
    """The sweep is not vacuous: plans with the Q9/Q12 requirements taken out are reported."""
    plan = rc.make_steps()
    weak = []
    for st in plan:
        ex = dict(st.get("expect") or {})
        if st["case"] == "xa":
            for k in ("located", "ident", "hdrs"):
                ex.pop(k, None)
        if st["case"] == "cbctl" and st["tag"].startswith("SeekP-far"):
            ex["cbsync"] = 1
        weak.append(dict(st, expect=ex))
    # the log a probe that saw everything, as the full plan would ask for it, then judged against the weakened plan
    strong_log = good_log(plan)
    text = strong_log
    gaps = sw.unexpected(sw.sweep(weak, text, per_step=True))
    kinds = {(c, k) for c, k, _ in gaps}
    assert ("xa", "found") in kinds and ("xa", "take-hdr") in kinds
    assert ("cbctl", "cbsync-last-pair") in kinds
    assert sw.unexpected(sw.sweep(plan, text, per_step=True)) == []
    monkeypatch.setattr(sw, "ALLOW", [])
    assert sw.unexpected(sw.sweep(plan, text))               # with nothing allowed, the bookkeeping kinds alone are reported


def test_sweep_kinds_cover_every_line_type_of_the_log(world, mock_log):
    plan, text = mock_log
    present = set()
    for _, _, lines in sw.blocks(text):
        present |= sw.present_kinds(lines)
    assert {"command", "parameter", "volume-store", "interrupt-ack", "int1-flag", "int2-flag", "int3-flag", "response-byte", "cbsync-pair",
            "cbready-pair", "cbsync-last-pair", "callback-call", "ccsync", "take", "take-hdr", "found", "touched", "cb-result", "mem",
            "call-return", "st0", "idle", "index-store"} <= present
    for line in text.splitlines():              # no line of the format escapes the classifier
        sw.line_kinds(line)


# --- r6: unrecovered values, Init's completion callback, the formatters, and the sweep's own rows ------------------------------------

def blank(case, tags, base, field="value"):
    """edit: the port lines of kind `base` (libcd_sweep's line kinds) of the steps `tags` of `case` with their `field` unrecovered (`?`)."""
    def tr(ln):
        return sw.blank_port_field(ln, field) if ln.startswith(("pw ", "pr ")) and sw.line_kinds(ln) == base else ln
    return edit_steps(case, tags, transform=tr)


@pytest.mark.parametrize("case,tag,base,message", [
    ("mix", "CdMix-11-22-33-44", "volume-store", "volume register stores with a recovered byte"),
    ("mix", "CdMix-FF-FF-FF-FF", "volume-store", "volume register stores with a recovered byte"),
    ("setloc", "Setloc-0-000222", "parameter", "parameter bytes with a recovered value"),
    ("ack", "Setfilter-0", "parameter", "parameter bytes with a recovered value"),
    ("setloc", "Setloc-0-000222", "command", "commands"),
    ("setloc", "Setloc-0-000222", "response-byte", "without a response byte"),
])
def test_a_port_store_or_load_whose_value_the_probe_could_not_recover_is_no_evidence(world, capsys, case, tag, base, message):
    """An unrecovered byte (`?`) is not an observation: the volume and parameter stores, the command and the response bytes count only with
    their byte recovered (the value itself is never judged), and the rejected capture still prints its diagnostic."""
    code, out, err = run_edit(world, capsys, blank(case, {tag}, base), cases=(case,))
    assert code == 1 and message in out + err and "Traceback" not in out + err


def test_a_register_index_the_probe_could_not_tell_is_no_evidence_either(world, capsys):
    code, out, err = run_edit(world, capsys, blank("mix", {"CdMix-11-22-33-44"}, "volume-store", "idx"), cases=("mix",))
    assert code == 1 and "volume register stores" in out + err


def test_the_sweep_finds_a_volume_check_that_counts_unrecovered_bytes(world, mock_log, monkeypatch):
    """Not vacuous: with `validate` counting a volume store whose byte is `?` (the r5 behaviour), the field sweep reports the volume bytes of
    `init`, `mix`, `reset` and `resetstate`, and the parameter bytes."""
    plan, text = mock_log
    real = rc.volume_writes
    monkeypatch.setattr(rc, "volume_writes", lambda st: [(t, p, i, 0 if v is None else v) for t, p, i, v in real(st)])
    gaps = sw.unexpected(sw.sweep(plan, text, only_kinds={"value:volume-store"}))
    assert {c for c, k, _ in gaps if k == "value:volume-store"} >= {"init", "mix", "reset", "resetstate"}


@pytest.mark.parametrize("tags", [{"Init", "wait-Init"}, {"Init-again", "wait-Init-again"}], ids=["Init", "Init-again"])
def test_an_init_and_its_wait_must_show_the_sync_callback_it_ends_with(world, capsys, tags):
    """Q6: Init's sync callback comes at its last response, in the command's step or the wait's. Both steps of the pair lose every
    callback entry with its end: a FAIL (the interrupt number and the time are not judged)."""
    code, out, err = run_edit(world, capsys, edit_steps("ack", tags, keep=lambda ln: not ln.startswith(("cbsync", "cbend sync"))), cases=("ack",))
    assert code == 1 and "sync callbacks seen across the command and its wait" in out + err
    # an entry whose end is missing is the pairing check's
    code, out, err = run_edit(world, capsys, edit_steps("ack", tags, keep=lambda ln: not ln.startswith("cbend sync")), cases=("ack",))
    assert code == 1 and "without an end" in out + err


@pytest.mark.parametrize("k", [0, 1, 2])
def test_ack_s_seekp_and_its_wait_show_the_sync_callback_too(world, capsys, k):
    code, out, err = run_edit(world, capsys, edit_steps("ack", {f"SeekP-{k}", f"wait-SeekP-{k}"}, keep=lambda ln: not ln.startswith(("cbsync", "cbend sync"))),
                              cases=("ack",))
    assert code == 1 and "sync callbacks seen across the command and its wait" in out + err


def test_every_init_pair_and_the_ack_seekp_pairs_expect_a_sync_callback():
    plan = rc.make_steps()
    marked = {(s["case"], s["tag"]) for s in plan if (s.get("expect") or {}).get("pair_cbsync")}
    assert {("ack", t) for t in ("Init", "Init-again", "SeekP-0", "SeekP-1", "SeekP-2")} <= marked
    assert not [m for m in marked if m[0] != "ack"]


@pytest.mark.parametrize("tag", ["ReadN", "ReadS", "Pause-reading", "Pause-reading2"])
def test_ack_s_reads_and_pauses_show_their_sync_callback(world, capsys, tag):
    """Q1/Q6 state the sync callback for every command, the reads' at their INT3 and the Pause's at its INT2: required in `ack`."""
    code, out, err = run_edit(world, capsys, edit_steps("ack", {tag}, keep=lambda ln: not ln.startswith(("cbsync", "cbend sync"))), cases=("ack",))
    assert code == 1 and "sync callbacks seen" in out + err


@pytest.mark.parametrize("what", ["int5", "ready5", "ident"])
def test_the_read_with_no_setloc_needs_the_int5_the_ready_callback_with_intr_5_and_the_sector_identification(world, capsys, what):
    """Q8's `fresh` outcome: INT3, the INT1 with its sector, then INT5 and the ready callback called with interrupt 5."""
    def edit(text):
        out, cur, inside = [], None, False
        for ln in text.splitlines():
            if ln.startswith("case "):
                cur = ln.split()[1]
            if ln.startswith("step "):
                inside = cur == "fresh" and ln.split()[1] == "ReadS-no-Setloc"
            if inside and what == "int5" and ln.startswith("pr 3 idx=1 e5"):
                ln = ln.replace(" e5 ", " e1 ")
            if inside and what == "ready5" and ln.startswith("cbready 5"):
                ln = ln.replace("cbready 5", "cbready 1")
            if inside and what == "ident" and ln.startswith("take "):
                ln = sw.re.sub(r" found=\S+", " found=none", ln)
            out.append(ln)
        return "\n".join(out) + "\n"
    code, out, err = run_edit(world, capsys, edit, cases=("fresh",))
    assert code == 1, out + err
    assert {"int5": "INT5 seen", "ready5": "ready callbacks with interrupt 5", "ident": "no sector identification"}[what] in out + err


def blank_everything(text, field):
    """`text` with the `field` of every port line unrecovered."""
    return "\n".join(sw.blank_port_field(ln, field) if ln.startswith(("pw ", "pr ")) else ln for ln in text.splitlines()) + "\n"


@pytest.mark.parametrize("kind", sw.BLANK_KINDS + sw.FIELD_KINDS + ("callback-call", "cbsync-pair", "cbready-pair"))
def test_every_formatter_prints_a_capture_with_unrecovered_values_without_a_traceback(world, mock_log, kind):
    """`brief`, `describe` (plain and raw) and the printing loop of `main` accept whatever the log can hold: every kind of field blanked on
    every step of the whole mock log (the unrecovered volume byte was a TypeError)."""
    plan, text = mock_log
    steps_ = rc.parse_log(text)
    blocks_ = sw.blocks(text)
    blanked = []
    for (case, tag, lines) in blocks_:
        blanked.append(sw.remove_kind(lines, kind) if kind in sw.present_kinds(lines) else lines)
    logs = rc.parse_log(sw.join([[c, t, ls] for (c, t, _), ls in zip(blocks_, blanked)]))
    assert len(logs) == len(steps_)
    anchor = None
    for st in logs:
        for line in (rc.brief(st, anchor), rc.brief(st, anchor, 1), rc.describe(st), rc.describe(st, True)):
            assert isinstance(line, str) and "Traceback" not in line
        if rc.commands(st):
            anchor = rc.commands(st)[0][0]


def test_a_capture_with_every_value_unrecovered_is_rejected_and_printed(world, capsys):
    for field in ("value", "idx"):
        code, out, err = run_edit(world, capsys, lambda t, f=field: blank_everything(t, f), cases=("mix",))
        assert code == 1 and "incomplete" in out + err and "Traceback" not in out + err


@pytest.mark.parametrize("line", [
    "cbsync ? 0200000000000000 t=1",                 # a callback's interrupt number
    "cbready 1 0200000000000000 t=?",                 # a time
    "mem result 801c0200 a5?5",                       # a memory byte
    "mem result ? a5a5",                              # a memory address
    "take ? words=3 t=1 found=none touched=0",        # a take's count
    "take 1 words=? t=1 found=none touched=0",
    "take 1 words=3 t=1 found=none touched=?",
    "take-hdr 1 ?:02:22 mode=2 sub=1,2,100,1",        # a header field
    "take-hdr 1 00:02:22 mode=? sub=1,2,100,1",
    "ret 1 ???????? cycles=1 at=2",                   # a return value
    "ccall ready fn=80070000 cmd=?? t=1",
    "cret ???????? cycles=1 t=2",
    "ccsync ???????? t=1",
])
def test_the_log_formats_have_no_unrecovered_form_but_port_values_and_callback_results(line):
    """Only a port line's register index and byte (`?`) and a callback's result bytes (`-`) can be unrecovered in the format; a `?` anywhere
    else is a malformed log (the parser refuses it), so the field sweep has nothing more to blank."""
    with pytest.raises(ValueError):
        rc.parse_log("case c\nstep S fn=80070010 args=00000000,00000000,00000000,00000000 repeat=1 gap=0 delay=0\ncall 1 t=1\n" + line + "\n")


def test_stale_finds_an_alternative_no_deletion_needs(monkeypatch):
    """`stale` (run on the real capture's gaps, where the incidental observations are) names a row's alternative that covers nothing."""
    monkeypatch.setattr(sw, "ALLOW", [("a|b", "k1|k2", "s.*|t", "why")])
    gaps = [("a", "k1", ["s1", "s2"]), ("a", "k2", ["s3"])]
    assert sw.stale(gaps) == [(0, "cases", "b"), (0, "steps", "t")]
    assert sw.stale(gaps + [("b", "k1", ["t"])]) == []


DOC = ROOT / "docs" / "pc-cd.md"  # the CD layer section moved out of pc-port.md (ef55c51)


def test_the_docs_audit_table_has_the_sweeps_allow_list():
    """The table of "Deletions the plan does not require" in docs/pc-cd.md and `libcd_sweep.ALLOW` are the same rows."""
    lines = DOC.read_text().splitlines()
    for row in sw.doc_rows():
        assert row in lines, row
    start = next(i for i, ln in enumerate(lines) if ln.startswith("| Cases | Kind | Steps | Why a removal may pass |"))
    rows = []
    for ln in lines[start + 2:]:
        if not ln.startswith("|"):
            break
        rows.append(ln)
    assert rows == sw.doc_rows()
    for _, kind_rx, _, reason in sw.ALLOW:
        assert reason.strip() and kind_rx


@pytest.mark.skipif(not os.environ.get("MML_LIBCD_REAL_LOG"), reason="set MML_LIBCD_REAL_LOG to a retained probe log (build/pc/libcd/main.log)")
@pytest.mark.parametrize("per_step", [False, True], ids=["per-case", "per-step"])
def test_the_sweep_on_a_real_probe_log(per_step):
    plan = rc.make_steps()
    text = Path(os.environ["MML_LIBCD_REAL_LOG"]).read_text()
    gaps = sw.sweep(plan, text, per_step=per_step)
    assert sw.unexpected(gaps) == []


@pytest.mark.skipif(not os.environ.get("MML_LIBCD_REAL_LOG"), reason="set MML_LIBCD_REAL_LOG to a retained probe log (build/pc/libcd/main.log)")
def test_no_allow_list_alternative_is_stale_on_a_real_probe_log():
    """Every alternative of every row (a case, a kind, a step) covers a deletion of the retained capture that passes (both modes)."""
    plan = rc.make_steps()
    text = Path(os.environ["MML_LIBCD_REAL_LOG"]).read_text()
    assert sw.stale(sw.sweep(plan, text) + sw.sweep(plan, text, per_step=True)) == []


def _sidecar_dir(world):
    return world["build"] / "pc" / "libcd"


def test_the_bios_record_is_refused_as_a_hard_link_or_a_directory_before_anything_runs(world, capsys, tmp_path):
    out_dir = _sidecar_dir(world)
    out_dir.mkdir(parents=True)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    rec = out_dir / "main.bios"
    os.link(sentinel, rec)
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "hard links" in err and fake.calls == [] and sentinel.read_text() == "keep me\n"
    rec.unlink()
    rec.mkdir()                                               # not a plain file
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and ("not a plain file" in err or "is a directory" in err) and fake.calls == []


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

    code, out, err = run_main(world, capsys, swapping)
    assert code == 2 and "symbolic link" in err and "Traceback" not in err, err
    assert sentinel.read_text() == "keep me\n"


def test_the_hook_names_the_runner_selects_are_names_the_symbols_files_give():
    """The production hook table (not the test fixture's): the LOGO hook is the symbol the LOGO symbols file puts at the crt0 call target, and the
    main hook the symbol main's file puts at its address (Game_run_frame_loop since m7-mainname13 r1), so a rename of either breaks here before it breaks a probe run."""
    import re
    def named(path):
        return {m[1]: int(m[2], 16) for m in re.finditer(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", (ROOT / path).read_text(), re.M)}
    logo, main = named("config/symbols.us.logo.txt"), named("config/symbols.us.main.txt")
    assert rc.EXES["logo"][2] == "Logo_main" and logo["Logo_main"] == 0x800107E8
    assert rc.EXES["main"][2] == "Game_run_frame_loop" and "Game_run_frame_loop" not in logo
    assert main["Game_run_frame_loop"] == 0x80011C90 and [n for n, v in main.items() if v == 0x80011C90] == ["Game_run_frame_loop"]
