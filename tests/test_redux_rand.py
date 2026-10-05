"""tools/pc/redux_rand.py, redux/rand_probe.lua, redux/rand_game_probe.lua and tools/pc/redux/rand_player.S without Redux: the plan, the
psx-spx formula model, the start-value search, the setup errors (an outside --out is exit 2 before Redux starts), the return-site scan
and static checks of the guest and the Lua files."""
import re
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_rand as rr  # noqa: E402


def ansi_sequence(seed, n):
    """The ANSI C sample generator, written out on its own (the same formula as psx-spx's BIOS rand): next*1103515245+12345, (next/65536)%32768."""
    out, x = [], seed
    for _ in range(n):
        x = (x * 1103515245 + 12345) % 2**32
        out.append((x // 65536) % 32768)
    return out


def test_step_is_the_formula_and_the_ansi_sample_for_seed_1():
    assert ansi_sequence(1, 6) == [16838, 5758, 10113, 17515, 31051, 5627]
    x, got = 1, []
    for _ in range(6):
        x, r = rr.step(x)
        got.append(r)
    assert got == [16838, 5758, 10113, 17515, 31051, 5627]


def test_the_plan_has_every_case_and_packs_as_word_pairs():
    plan = rr.make_plan()
    cases = list(dict.fromkeys(c for c, _, _ in plan))
    assert cases[0] == "boot" and "reseed" in cases and "srand-FFFFFFFF" in cases and len(cases) == 14
    assert sum(1 for c, op, _ in plan if c == "boot" and op == rr.RAND) == 64     # no srand before the first 64 calls
    data = rr.plan_bytes(plan)
    assert len(data) == 8 * len(plan)
    assert struct.unpack("<II", data[8:16]) == (plan[1][1], plan[1][2])
    delayed = rr.make_plan(1000)
    assert delayed[0] == ("boot", rr.SPIN, 1000) and delayed[1:] == plan


def test_model_follows_srand_and_skips_spin():
    plan = [("a", rr.RAND, 0), ("a", rr.SPIN, 5), ("a", rr.SRAND, 1), ("a", rr.RAND, 0), ("a", rr.RAND, 0)]
    want = rr.model(plan, 0x00AFB97F)
    assert want[0] == 0x0C90 and want[1] is None and want[2] is None and want[3:] == [16838, 5758]


def test_find_initial_state_recovers_a_state_and_ignores_bit_31():
    for x0 in (0x00AFB97F, 1, 0x12345678):
        results = ansi_sequence(x0, 20)
        found = rr.find_initial_state(results)
        assert x0 & 0x7FFFFFFF in found
        assert ansi_sequence(x0 ^ 0x80000000, 20) == results       # why only 31 bits are reported
    assert rr.find_initial_state([0x7FFF, 0, 0x7FFF, 0, 0x7FFF, 0, 0x7FFF, 0]) == []   # not a sequence of the formula


def test_return_sites_reads_jal_rand_plus_8(tmp_path, monkeypatch):
    dump = ("80010000 <f>:\n80010000:\t0c01ff94 \tjal\t8007fe50 <rand>\n80010004:\t00000000 \tnop\n"
            "80010008:\t0c01ff95 \tjal\t8007fe54 <memcpy>\n8001000c:\t0c01ff94 \tjal\t8007fe50 <rand>\n")

    class R:
        stdout = dump

    monkeypatch.setattr(rr.subprocess, "run", lambda *a, **k: R())
    assert rr.return_sites([tmp_path / "x.elf"]) == [0x80010008, 0x80010014]


def test_an_outside_out_is_a_setup_error_before_redux_starts(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(rr.smoke, "run_group", lambda *a, **k: pytest.fail("Redux must not start"))
    assert rr.main(["--out", str(tmp_path / "out"), "--redux", "/nonexistent"]) == 2
    assert "setup error" in capsys.readouterr().err
    assert rr.main(["--game", "--out", str(tmp_path / "out")]) == 2


def test_a_missing_redux_is_a_setup_error(capsys):
    assert rr.main(["--redux", str(ROOT / "build" / "no-such-redux")]) == 2
    assert "make redux" in capsys.readouterr().err


def test_the_guest_calls_the_two_bios_entries_the_way_the_game_does():
    s = (ROOT / "tools/pc/redux/rand_player.S").read_text()
    assert re.search(r"bios_rand:\s*li\s+\$t2, 0xA0\s*jr\s+\$t2\s*li\s+\$t1, 0x2F", s)
    assert re.search(r"bios_srand:\s*li\s+\$t2, 0xA0\s*jr\s+\$t2\s*li\s+\$t1, 0x30", s)
    assert "sync_point:" in s and "finished_spin:" in s


@pytest.mark.parametrize("name", ["rand_probe.lua", "rand_game_probe.lua"])
def test_lua_probes_follow_the_redux_rules(name):
    s = (ROOT / "redux" / name).read_text()
    assert "pcall" in s and "PCSX.addBreakpoint" in s
    assert re.search(r"^MML_RAND\w* = ", s, re.M)                 # listeners live in a global
    assert "return true" in s


# ---- game mode: the log's footer and returns, the fit over every result, --bios, the retained BIOS identity ----

def game_log(calls, rets=None, errors=0, footer=True, rets_footer=None):
    """A probe log: `calls` call lines, returns `rets` ({n: v0}, default: the sequence from the start value), the footer."""
    seq, x = [], rr.PC_START
    for _ in range(calls):
        x, r = rr.step(x)
        seq.append(r)
    rets = {n + 1: v for n, v in enumerate(seq)} if rets is None else rets
    lines = [f"call {n} ra=0x80010008 state=STAGE win=0x13" for n in range(1, calls + 1)]
    lines += [f"ret {n} ra=0x80010008 v0=0x{v:08x}" for n, v in rets.items()]
    if footer:
        lines.append(f"end calls={calls} rets={len(rets) if rets_footer is None else rets_footer} errors={errors}")
    return "\n".join(lines) + "\n"


def test_a_complete_game_log_parses_to_the_returns_in_order():
    seq, why = rr.parse_game_log(game_log(70))
    assert why is None and len(seq) == 70 and seq[0] == 0x0C90


@pytest.mark.parametrize("log,needle", [
    (game_log(2, rets={1: 0x0C90}, rets_footer=1).replace("end calls=2 rets=1 errors=0", "end calls=2 rets=1 errors=1"), "error"),   # the review's case
    (game_log(2, rets={1: 0x0C90}), "return"),                        # a call without its return
    (game_log(2, rets={}), "return"),                                  # no returns at all: no IndexError
    (game_log(0), "no rand() call"),
    (game_log(3, footer=False), "footer"),
    (game_log(3, errors=2), "error"),
    (game_log(3).replace("end calls=3", "end calls=4"), "call lines"),     # the footer counts a call that is not in the log
    (game_log(3) + "ret 3 ra=0x80010008 v0=0x00000001\n", "return"),      # a return twice
    (game_log(3) + "end calls=3 rets=3 errors=0\n", "footers"),
    (game_log(3, rets={1: 1, 2: 2, 4: 4}), "return"),                  # a return for a call that was never made
])
def test_an_incomplete_or_failed_game_log_is_refused(log, needle):
    seq, why = rr.parse_game_log(log)
    assert seq is None and needle in why


def test_the_fit_verifies_every_result_not_only_the_first_64():
    seq, _ = rr.parse_game_log(game_log(100))
    assert rr.fit_game(seq) == (0, None)
    bad = list(seq)
    bad[70] ^= 1                                                   # a divergence after result 64
    off, why = rr.fit_game(bad)
    assert off is None and "call 71" in why and "diverges" in why
    skip = rr.parse_game_log(game_log(100))[0][5:]                 # five draws made before the first call
    assert rr.fit_game(skip) == (5, None)
    assert rr.fit_game([1, 2, 3, 4])[0] is None                    # not the sequence at all


class FakeRun:
    exception, timed_out, returncode = None, False, 0


def game_env(tmp_path, monkeypatch, game, redux_log):
    """run_game with everything outside it mocked: the files it checks exist, `run_group` writes the probe's, smoke's and Redux's logs."""
    build = tmp_path / "build"
    for e in rr.GAME_ELFS:
        (build / "us" / e).parent.mkdir(parents=True, exist_ok=True)
        (build / "us" / e).write_text("")
    for n in ("redux", "MML.cue", "bios.bin"):
        (tmp_path / n).write_text("")
    commands = []

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        commands.append(list(cmd))
        Path(env["MML_SMOKE_RESULT"]).write_text("PASS frames=450\n")
        Path(env["MML_RAND_GAME_LOG"]).write_text(game)
        Path(log).write_text(redux_log)
        return FakeRun()

    monkeypatch.setattr(rr, "ROOT", tmp_path)
    monkeypatch.setattr(rr, "BUILD", build)
    monkeypatch.setattr(rr, "SCRATCH_PARENT", build / "pc" / "rand-work")
    monkeypatch.setattr(rr.smoke, "elf_symbols", lambda elf: [("rand", 0x8007FE50, 16, "F")])
    monkeypatch.setattr(rr.smoke, "write_syms", lambda elf, path, ranges=None: Path(path).write_text("return {}\n"))
    monkeypatch.setattr(rr, "return_sites", lambda elfs: [0x80010008])
    monkeypatch.setattr(rr.smoke, "run_group", run_group)
    monkeypatch.setattr(rr.rv, "redux_version", lambda redux: "abc1234")
    return commands


def game_args(tmp_path, *extra):
    out = tmp_path / "build" / "pc" / "rand"
    return rr.argparse.Namespace(out=str(out), redux=str(tmp_path / "redux"), cue=str(tmp_path / "MML.cue"), frames=450, game_timeout=60,
                                 grace=1.0, bios=None, **dict(extra)), out


RETAIL = "Loaded BIOS: x\nKnown BIOS detected: SCPH-7001 (US) (502224b6)\n"


def test_game_mode_forwards_bios_and_retains_the_identity(tmp_path, monkeypatch):
    cmds = game_env(tmp_path, monkeypatch, game_log(70), "Loaded BIOS: /somewhere/bios.bin\nOpenBIOS detected (11223344)\n")
    args, out = game_args(tmp_path)
    args.bios = str(tmp_path / "bios.bin")
    rc, msg = rr.run_game(args, out)
    assert rc == 0 and "OpenBIOS detected (11223344) [bios.bin]" in msg
    cmd = cmds[0]
    assert cmd[cmd.index("-bios") + 1] == str((tmp_path / "bios.bin").resolve()) and cmd.index("-bios") < cmd.index("-iso")
    kept = (out / "game.log").read_text().splitlines()
    assert kept[0] == "bios OpenBIOS detected (11223344) [bios.bin]" and kept[1] == "redux abc1234 -interpreter"


def test_game_mode_without_bios_adds_no_flag_and_names_the_default_one(tmp_path, monkeypatch):
    cmds = game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    args, out = game_args(tmp_path)
    rc, msg = rr.run_game(args, out)
    assert rc == 0 and "-bios" not in cmds[0] and "SCPH-7001 (US) (502224b6) [x]" in msg
    assert (out / "game.log").read_text().startswith("bios SCPH-7001 (US) (502224b6) [x]\n")


def test_game_mode_requested_bios_that_redux_did_not_report_fails(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), "nothing about a BIOS here\n")
    args, out = game_args(tmp_path)
    args.bios = str(tmp_path / "bios.bin")
    rc, msg = rr.run_game(args, out)
    assert rc == 1 and "does not say it loaded" in msg


def test_game_mode_a_missing_bios_file_is_a_setup_error(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    args, out = game_args(tmp_path)
    args.bios = str(tmp_path / "nope.bin")
    with pytest.raises(rr.SetupError):
        rr.run_game(args, out)


def test_game_mode_the_reviews_incomplete_log_is_a_fail_not_a_pass(tmp_path, monkeypatch):
    bad = game_log(2, rets={1: 0x0C90}).replace("end calls=2 rets=1 errors=0", "end calls=2 rets=1 errors=1")
    game_env(tmp_path, monkeypatch, bad, RETAIL)
    args, out = game_args(tmp_path)
    rc, msg = rr.run_game(args, out)
    assert rc == 1 and "error" in msg
    game_env(tmp_path, monkeypatch, game_log(2, rets={}), RETAIL)
    rc, msg = rr.run_game(args, out)
    assert rc == 1 and "return" in msg


def test_game_mode_a_late_divergence_is_a_fail(tmp_path, monkeypatch):
    seq, _ = rr.parse_game_log(game_log(100))
    rets = {n + 1: v for n, v in enumerate(seq)}
    rets[80] ^= 1
    game_env(tmp_path, monkeypatch, game_log(100, rets=rets), RETAIL)
    args, out = game_args(tmp_path)
    rc, msg = rr.run_game(args, out)
    assert rc == 1 and "call 80" in msg


def test_bios_identity_lines():
    assert rr.bios_identity("Known BIOS detected: SCPH-7001 (US) (502224b6)\n") == "SCPH-7001 (US) (502224b6)"
    assert rr.bios_identity("Loaded BIOS: /a/b/openbios.bin\nOpenBIOS detected (0a1b2c3d)\n") == "OpenBIOS detected (0a1b2c3d) [openbios.bin]"
    assert rr.bios_identity("Unknown bios loaded (deadbeef)\n") == "Unknown bios loaded (deadbeef)"
    assert rr.bios_identity("nothing\n") == "?"


# ---- --delay: the SPIN step stays in the PC plan, so the replay's line count and indexes follow the Redux plan ----

FAKE_PC = '''#!{py}
import sys
x = 0x00AFB97F
out = open(sys.argv[3], "w")
for line in open(sys.argv[2]):
    op, arg = map(int, line.split())
    r = 0
    if op == 0:
        x = (x * 0x41C64E6D + 0x3039) & 0xFFFFFFFF
        r = (x >> 16) & 0x7FFF
    elif op == 1:
        x = arg
    out.write(f"{{r}}\\n")
'''


def fake_pc(tmp_path):
    p = tmp_path / "fake_pc"
    p.write_text(FAKE_PC.format(py=sys.executable))
    p.chmod(0o755)
    return p


def no_redux(monkeypatch):
    monkeypatch.setattr(rr.smoke, "run_group", lambda *a, **k: pytest.fail("Redux must not start"))
    monkeypatch.setattr(rr, "return_sites", lambda elfs: pytest.fail("nothing may run before the preflight"))


@pytest.mark.parametrize("kind", ["symlink", "directory", "hardlink"])
def test_game_mode_an_unusable_game_log_fails_before_redux(tmp_path, monkeypatch, kind):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    no_redux(monkeypatch)
    args, out = game_args(tmp_path)
    out.mkdir(parents=True)
    target = tmp_path / "elsewhere"
    target.write_text("keep")
    if kind == "symlink":
        (out / "game.log").symlink_to(target)
    elif kind == "directory":
        (out / "game.log").mkdir()
    else:
        (out / "game.log").hardlink_to(target)
    with pytest.raises(rr.SetupError, match="game.log"):
        rr.run_game(args, out)
    assert target.read_text() == "keep" and not (tmp_path / "build" / "pc" / "rand-work").exists()


def test_game_mode_an_unusable_scratch_parent_fails_before_redux(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    no_redux(monkeypatch)
    args, out = game_args(tmp_path)
    (tmp_path / "build" / "pc").mkdir(parents=True)
    (tmp_path / "build" / "pc" / "rand-work").symlink_to(tmp_path)
    with pytest.raises(rr.SetupError, match="scratch"):
        rr.run_game(args, out)
    assert not out.exists()


def test_game_mode_keeps_redux_stdout_in_a_fixed_file(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    args, out = game_args(tmp_path)
    rc, msg = rr.run_game(args, out)
    assert rc == 0 and (out / "game-redux.log").read_text() == RETAIL
    assert (out / "game.log").read_text().startswith("bios ")
    assert not any(p.name.startswith("mml-randgame-") for p in (tmp_path / "build" / "pc" / "rand-work").iterdir())     # only the mkdtemp child went


def redux_results(plan):
    return [0 if r is None else r for r in rr.model(plan, rr.PC_START)]


def test_replay_of_a_delayed_plan_passes(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(rr, "BUILD", tmp_path / "build")
    out = tmp_path / "build" / "pc" / "rand"
    out.mkdir(parents=True)
    plan = rr.make_plan(1000)
    assert len(plan) == len(rr.make_plan()) + 1
    assert rr.replay(fake_pc(tmp_path), plan, redux_results(plan), out) == 0
    assert "MATCH pc (521 rand results equal)" in capsys.readouterr().out
    assert len((out / "pc.plan").read_text().splitlines()) == len(plan)          # the SPIN line went in
    res = redux_results(plan)
    res[100] ^= 1
    assert rr.replay(fake_pc(tmp_path), plan, res, out) == 1                     # and a real difference still fails


def test_replay_with_the_real_pc_program_and_a_delay(tmp_path, monkeypatch, capsys):
    program = ROOT / "build" / "pc" / "pc_threadtest"
    if not program.is_file():
        pytest.skip("pc_threadtest not built")
    monkeypatch.setattr(rr, "BUILD", tmp_path / "build")
    out = tmp_path / "build" / "pc" / "rand"
    out.mkdir(parents=True)
    plan = rr.make_plan(1000)
    assert rr.replay(program, plan, redux_results(plan), out) == 0


def test_main_with_delay_and_bios_end_to_end(tmp_path, monkeypatch, capsys):
    build = tmp_path / "build"
    monkeypatch.setattr(rr, "BUILD", build)
    monkeypatch.setattr(rr, "SCRATCH_PARENT", build / "pc" / "rand-work")
    (tmp_path / "redux").write_text("")
    (tmp_path / "bios.bin").write_text("")
    seen = []

    def run_redux(redux, plan, work, timeout, log, grace=5.0, bios=None):
        seen.append((len(plan), bios))
        return True, "PASS", redux_results(plan), "Retail (aabbccdd)"

    monkeypatch.setattr(rr, "run_redux", run_redux)
    monkeypatch.setattr(rr.rv, "redux_version", lambda redux: "abc1234")
    out = build / "pc" / "rand"
    rc = rr.main(["--out", str(out), "--redux", str(tmp_path / "redux"), "--runs", "2", "--delay", "1000", "--bios", str(tmp_path / "bios.bin"),
                  "--replay", str(fake_pc(tmp_path))])
    text = capsys.readouterr().out
    assert rc == 0 and "pc-rand: PASS" in text and "MATCH pc (521 rand results equal)" in text
    assert seen == [(537, str(tmp_path / "bios.bin"))] * 2
    assert "bios Retail (aabbccdd)" in (out / "redux.rand").read_text().splitlines()
    # a requested BIOS Redux does not report is a FAIL
    monkeypatch.setattr(rr, "run_redux", lambda *a, **k: (True, "PASS", redux_results(rr.make_plan()), "?"))
    assert rr.main(["--out", str(out), "--redux", str(tmp_path / "redux"), "--bios", str(tmp_path / "bios.bin"), "--replay", "/none"]) == 1


def game_checked(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    no_redux(monkeypatch)
    args, out = game_args(tmp_path)
    args.bios = str(tmp_path / "bios.bin")
    return args, out


GAME_FIXED = ["game.log", "game-redux.log"]
PLAIN_FIXED = ["redux.rand", "redux.log", "pc.plan", "pc.result"]


@pytest.mark.parametrize("field", ["redux", "cue", "bios"])
@pytest.mark.parametrize("name", GAME_FIXED)
def test_game_mode_an_input_equal_to_a_fixed_output_is_refused(tmp_path, monkeypatch, field, name):
    args, out = game_checked(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / name).write_text("keep")
    setattr(args, field, str(out / name))
    with pytest.raises(rr.SetupError, match="output directory"):
        rr.run_game(args, out)
    assert (out / name).read_text() == "keep" and not (tmp_path / "build" / "pc" / "rand-work").exists()


@pytest.mark.parametrize("field", ["redux", "cue", "bios"])
def test_game_mode_an_outside_symlink_into_out_is_refused_and_the_target_untouched(tmp_path, monkeypatch, field, capsys):
    args, out = game_checked(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / "game-redux.log").write_text("keep")
    link = tmp_path / "link"                                     # outside build/: the input's own spelling is fine, where it points is not
    link.symlink_to(out / "game-redux.log")
    setattr(args, field, str(link))
    with pytest.raises(rr.SetupError, match="resolves to"):
        rr.run_game(args, out)
    assert (out / "game-redux.log").read_text() == "keep" and not (tmp_path / "build" / "pc" / "rand-work").exists()
    argv = ["--game", "--out", str(out), "--redux", args.redux, "--cue", args.cue, "--bios", args.bios]
    assert rr.main(argv) == 2 and "setup error" in capsys.readouterr().err
    assert (out / "game-redux.log").read_text() == "keep"


def test_game_mode_an_input_in_the_scratch_directory_or_a_link_to_it_is_refused(tmp_path, monkeypatch):
    args, out = game_checked(tmp_path, monkeypatch)
    work = tmp_path / "build" / "pc" / "rand-work" / "mml-randgame-x"
    work.mkdir(parents=True)
    (work / "cue").write_text("keep")
    args.cue = str(work / "cue")
    with pytest.raises(rr.SetupError, match="scratch directory"):
        rr.run_game(args, out)
    link = tmp_path / "cuelink"
    link.symlink_to(work / "cue")
    args.cue = str(link)
    with pytest.raises(rr.SetupError, match="scratch directory"):
        rr.run_game(args, out)
    assert (work / "cue").read_text() == "keep" and not out.exists()


def test_game_mode_an_input_hard_linked_to_an_output_is_refused(tmp_path, monkeypatch):
    args, out = game_checked(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / "game.log").write_text("keep")
    twin = tmp_path / "twin.cue"
    twin.hardlink_to(out / "game.log")                           # a second name: the output file's own preflight refuses it too
    args.cue = str(twin)
    with pytest.raises(rr.SetupError):
        rr.run_game(args, out)
    assert (out / "game.log").read_text() == "keep"


def test_game_mode_inputs_elsewhere_under_build_are_accepted(tmp_path, monkeypatch):
    game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    args, out = game_args(tmp_path)
    for n in ("cue", "redux"):
        f = tmp_path / "build" / "pc" / f"{n}.in"
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text("")
        setattr(args, n, str(f))
    rc, _ = rr.run_game(args, out)
    assert rc == 0 and (out / "game-redux.log").read_text() == RETAIL


def plain_env(tmp_path, monkeypatch, log_text="redux stdout\n"):
    build = tmp_path / "build"
    monkeypatch.setattr(rr, "BUILD", build)
    monkeypatch.setattr(rr, "SCRATCH_PARENT", build / "pc" / "rand-work")
    (tmp_path / "redux").write_text("")
    monkeypatch.setattr(rr.rv, "redux_version", lambda redux: "abc1234")
    started = []

    def run_redux(redux, plan, work, timeout, log, grace=5.0, bios=None):
        started.append(work)
        Path(log).write_text(log_text)
        return True, "PASS", redux_results(plan), "Retail (aabbccdd)"

    monkeypatch.setattr(rr, "run_redux", run_redux)
    return build / "pc" / "rand", started


def test_plain_mode_keeps_redux_stdout_in_a_fixed_file(tmp_path, monkeypatch, capsys):
    out, started = plain_env(tmp_path, monkeypatch)
    rc = rr.main(["--out", str(out), "--redux", str(tmp_path / "redux"), "--runs", "1", "--replay", str(fake_pc(tmp_path))])
    assert rc == 0 and (out / "redux.log").read_text() == "redux stdout\n" and (out / "redux.rand").is_file()
    assert started and not any(p.exists() for p in started)      # only the mkdtemp children went
    with pytest.raises(SystemExit):
        rr.main(["--log", str(out / "x.log")])


@pytest.mark.parametrize("field", ["--redux", "--replay", "--bios"])
@pytest.mark.parametrize("name", PLAIN_FIXED)
def test_plain_mode_an_input_equal_to_a_fixed_output_is_refused(tmp_path, monkeypatch, capsys, field, name):
    out, started = plain_env(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / name).write_text("keep")
    argv = ["--out", str(out), "--redux", str(tmp_path / "redux"), "--replay", str(fake_pc(tmp_path))]
    if field == "--bios":
        argv += ["--bios", str(out / name)]
    else:
        argv[argv.index(field) + 1] = str(out / name)
    assert rr.main(argv) == 2 and "setup error" in capsys.readouterr().err
    assert (out / name).read_text() == "keep" and not started and not (tmp_path / "build" / "pc" / "rand-work").exists()


@pytest.mark.parametrize("field", ["--redux", "--replay", "--bios"])
def test_plain_mode_an_outside_symlink_into_out_is_refused_and_the_target_untouched(tmp_path, monkeypatch, capsys, field):
    out, started = plain_env(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / "redux.log").write_text("keep")
    link = tmp_path / "link"
    link.symlink_to(out / "redux.log")
    argv = ["--out", str(out), "--redux", str(tmp_path / "redux"), "--replay", str(fake_pc(tmp_path))]
    if field == "--bios":
        argv += ["--bios", str(link)]
    else:
        argv[argv.index(field) + 1] = str(link)
    assert rr.main(argv) == 2 and "setup error" in capsys.readouterr().err
    assert (out / "redux.log").read_text() == "keep" and not started and not (tmp_path / "build" / "pc" / "rand-work").exists()


def test_plain_mode_an_input_in_the_scratch_directory_is_refused(tmp_path, monkeypatch, capsys):
    out, started = plain_env(tmp_path, monkeypatch)
    work = tmp_path / "build" / "pc" / "rand-work" / "mml-rand-x"
    work.mkdir(parents=True)
    (work / "prog").write_text("keep")
    assert rr.main(["--out", str(out), "--redux", str(tmp_path / "redux"), "--replay", str(work / "prog")]) == 2
    assert (work / "prog").read_text() == "keep" and not started and not out.exists()


def test_plain_mode_an_unusable_fixed_output_fails_before_redux(tmp_path, monkeypatch, capsys):
    out, started = plain_env(tmp_path, monkeypatch)
    out.mkdir(parents=True)
    (out / "redux.log").mkdir()
    assert rr.main(["--out", str(out), "--redux", str(tmp_path / "redux"), "--replay", str(fake_pc(tmp_path))]) == 2
    assert not started


def test_plain_mode_inputs_elsewhere_under_build_are_accepted(tmp_path, monkeypatch, capsys):
    out, started = plain_env(tmp_path, monkeypatch)
    prog = tmp_path / "build" / "pc" / "prog"
    prog.parent.mkdir(parents=True)
    prog.write_text(FAKE_PC.format(py=sys.executable))
    prog.chmod(0o755)
    redux = tmp_path / "build" / "pc" / "redux"
    redux.write_text("")
    rc = rr.main(["--out", str(out), "--redux", str(redux), "--runs", "1", "--replay", str(prog)])
    assert rc == 0 and started and (out / "redux.log").is_file()


def relative_redux_plain(tmp_path, monkeypatch):
    """Plain mode with the real run_redux: only the guest build and the process start are mocked; the cwd is tmp_path so `bin/redux` is relative."""
    build = tmp_path / "build"
    monkeypatch.setattr(rr, "BUILD", build)
    monkeypatch.setattr(rr, "SCRATCH_PARENT", build / "pc" / "rand-work")
    (tmp_path / "bin").mkdir()
    (tmp_path / "bin" / "redux").write_text("")
    monkeypatch.setattr(rr.rv, "redux_version", lambda redux: "abc1234")
    monkeypatch.setattr(rr.rv, "build_guest", lambda work, *a: (work / "g.exe", {}))
    seen = []

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        seen.append((list(cmd), Path(cwd)))
        Path(env["MML_RAND_STATUS"]).write_text("PASS\n")
        Path(env["MML_RAND_RESULT"]).write_bytes(b"".join(struct.pack("<I", r or 0) for r in rr.model(rr.make_plan(), rr.PC_START)))
        Path(log).write_text("OpenBIOS detected (11223344)\n")
        return FakeRun()

    monkeypatch.setattr(rr.smoke, "run_group", run_group)
    monkeypatch.chdir(tmp_path)
    return build / "pc" / "rand", seen


def test_plain_mode_a_relative_redux_is_absolute_in_the_child_command(tmp_path, monkeypatch, capsys):
    out, seen = relative_redux_plain(tmp_path, monkeypatch)
    rr.main(["--out", str(out), "--redux", "bin/redux", "--runs", "1", "--replay", "/none"])
    assert seen
    cmd, cwd = seen[0]
    assert cmd[3] == str(tmp_path / "bin" / "redux") and Path(cmd[3]).is_file()      # nice -n 10 REDUX ...
    assert cwd != tmp_path and cwd.is_relative_to(tmp_path / "build" / "pc" / "rand-work")


def test_game_mode_a_relative_redux_is_absolute_in_the_child_command(tmp_path, monkeypatch, capsys):
    cmds = game_env(tmp_path, monkeypatch, game_log(70), RETAIL)
    monkeypatch.chdir(tmp_path)
    rc = rr.main(["--game", "--out", str(tmp_path / "build" / "pc" / "rand"), "--redux", "redux", "--cue", "MML.cue"])
    assert rc == 0 and cmds
    cmd = cmds[0]
    assert cmd[3] == str(tmp_path / "redux") and Path(cmd[3]).is_file()
    assert Path(cmd[cmd.index("-iso") + 1]).is_absolute()
