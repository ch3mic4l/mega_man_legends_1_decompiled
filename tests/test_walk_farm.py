"""tools/pc/walk_farm.py against the fake `ssh` and `farm` of test_functest_farm.py (no network, no farm, no game data, no build): the job script (the real generated
one runs under bash), a fake `pc_game` that reaches the frame bound, stops at a stub, crashes or hangs per (stage, seed), the verdicts, the stage cards (given,
made by a fake game_run, a failed generation), the content-addressed upload of the program and the disc image to both shares, the node, a lost job (one resubmit),
a failed job, the deadline, cleanup on every path, the ranked table and --gc."""
import importlib.util
import json
import os
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


tf = load("test_functest_farm", "tests/test_functest_farm.py")
wf = load("walk_farm", "tools/pc/walk_farm.py")

FAKE_PC_GAME = r'''#!{python}
import json, os, re, signal, sys, time
cfg = json.load(open(os.environ["FAKE_FARM"] + "/cfg.json"))
a = sys.argv[1:]
def opt(name):
    return a[a.index(name) + 1] if name in a else None
cue = opt("--cue")
if not cue or not os.path.isfile(cue) or not os.path.isfile(os.path.join(os.path.dirname(cue), "MML.bin")):
    print("pc_game: setup error: no disc image")
    sys.exit(2)
if 'FILE "MML.bin" BINARY' not in open(cue).read():
    print("pc_game: setup error: cue does not name MML.bin")
    sys.exit(2)
card, pressf, frames = opt("--card1"), opt("--press-file"), int(opt("--frames"))
if "--card1-scratch" not in a or not os.path.isfile(card) or os.environ.get("SDL_VIDEODRIVER") != "dummy" or os.environ.get("MML_PC_MISSING") != "abort":
    print("pc_game: setup error: bad card or environment")
    sys.exit(2)
stage = int(os.path.basename(card)[:-4])
seed = int(os.path.basename(pressf)[:-4])
b = cfg.get("walks", {{}}).get("s%02dx%d" % (stage, seed), "reach")
n = len(open(pressf).read().splitlines())
print("pc_game: press 1 cd:9+400 START down at pass=3819 cd=9 since=400 vblank=7643 stage=1 window=0x00000014")
print("pc_game: pad mask 0x0008 (press) at pass=3819 cd=9 since=400 vblank=7643 stage=1 window=0x00000014")
print("pc_game: press 2 pass:5600 UP down at pass=5600 cd=9 since=400 vblank=7643 stage=%d window=0x00000014" % stage)
print("pc_game: pad mask 0x0010 (press) at pass=%d cd=9 since=400 vblank=7643 stage=%d window=0x00000014" % (5600 + n, stage))
if b == "reach":
    print("pc_game: frames %d reached" % frames)
    sys.exit(0)
if b.startswith("stop:"):
    _, unit, fn, size = b.split(":")
    name = fn if unit == "main" else unit + ":" + fn
    print("pc_missing_func: %s (0x80100000, %s bytes asm)" % (name, size))
    print("  thread: 0xFF000001")
    print("  from: Game_play_state+0x1eb (nearest game function below 0x42525b)")
    sys.stdout.flush()
    os.kill(os.getpid(), signal.SIGABRT)
if b == "crash":
    os.kill(os.getpid(), signal.SIGSEGV)
if b == "hang":
    sys.exit(124)            # GNU timeout's status, from the test's own `timeout`
if b == "fatal":
    print("ps1: bad access")
    sys.stdout.flush()
    os.kill(os.getpid(), signal.SIGABRT)
if b == "short":
    print("pc_game: frames %d reached" % (frames - 1))
    sys.exit(0)
'''

FAKE_GAME_RUN = r'''#!{python}
import json, os, sys
cfg = json.load(open(os.environ["FAKE_FARM"] + "/cfg.json"))
a = sys.argv[1:]
def opt(name):
    return a[a.index(name) + 1] if name in a else None
name, log, stage = opt("--save-card"), opt("--log"), int(opt("--save-stage"))
if "--program" not in a or "--save-at" not in a or "cd:9+400" not in a:
    sys.exit(2)
open(os.environ["FAKE_FARM"] + "/gen.log", "a").write("%d %s\n" % (stage, " ".join(a)))
os.makedirs(os.path.dirname(log), exist_ok=True)
if stage in cfg.get("gen_fail", []):
    open(log, "w").write("pc_game: nothing saved\n")
    print("pc-game: FAIL (no save)")
    sys.exit(1)
open(log, "w").write("pc_game: saved slot 0 result 0\n")
open(os.path.join(cfg["cards_src"], name), "wb").write(b"CARD%d" % stage)
open(os.path.join(cfg["cards_src"], name + ".lock"), "w").write("")
print("pc-game: exited with status 0")
'''


class Env(tf.Env):
    def __init__(self, tmp, monkeypatch):
        super().__init__(tmp, monkeypatch)
        py = sys.executable
        for name, body in (("pc_game", FAKE_PC_GAME), ("game_run.py", FAKE_GAME_RUN)):
            p = self.bin / name
            p.write_text(body.replace("{python}", py).replace("{{", "{").replace("}}", "}"))
            p.chmod(0o755)
        self.game = self.work / "pc_game"
        self.game.write_bytes((self.bin / "pc_game").read_bytes())
        self.game.chmod(0o755)
        self.disc = tmp / "disc"
        self.disc.mkdir()
        (self.disc / "MML.bin").write_bytes(b"disc image bytes" * 100)
        (self.disc / "MML.cue").write_text('FILE "MML.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
        self.cards = tmp / "cards"
        self.cards.mkdir()
        self.report = tmp / "report.md"
        self.results = self.build / "pc" / "walkfarm" / "last.json"
        monkeypatch.setattr(wf, "WORK", self.build / "pc" / "walkfarm")
        monkeypatch.setattr(wf, "BUILD", self.build)
        monkeypatch.setattr(wf, "tier_lookup", lambda names: {k: (None, "asm") for k in names})
        self.cfg(cards_src=str(tmp / "cards-src"))
        (tmp / "cards-src").mkdir()

    def give_cards(self, stages):
        for st in stages:
            (self.cards / f"{st:02d}.mcd").write_bytes(b"CARD%d" % st)

    def walk_args(self, stages="1,9", seeds="1-3", *extra):
        return ["--stages", stages, "--seeds", seeds, "--binary", str(self.game), "--cue", str(self.disc / "MML.cue"), "--cards-dir", str(self.cards),
                "--out", str(self.report), "--results", str(self.results), "--ssh", str(self.bin / "ssh"), "--remote", "fake@host", "--where", "nfs",
                "--data-dir", str(self.data), "--runs-dir", str(self.runs), "--timeout", "3600", "--deadline", "3600", *extra]     # hang guards only

    def go(self, stages="1,9", seeds="1-3", *extra):
        return wf.main(self.walk_args(stages, seeds, *extra))


@pytest.fixture
def env(tmp_path, monkeypatch):
    e = Env(tmp_path, monkeypatch)
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    fake_servbot(e, monkeypatch, "exit 1")                                          # the real `servbot current` would name the task of whoever runs the tests
    return e


def left(env):
    return sorted(p.name for p in env.runs.glob("*")) if env.runs.exists() else []


def last(capsys):
    out = capsys.readouterr().out.strip().splitlines()
    return out[-1] if out else ""


def walks(env):
    return json.loads(env.results.read_text())["walks"]


def test_default_report_path_creates_hard_directory(env, monkeypatch):
    root = env.work / "checkout"
    root.mkdir()
    monkeypatch.setattr(wf, "ROOT", root)
    env.give_cards([1])
    args = env.walk_args("1", "1")
    index = args.index("--out")
    del args[index:index + 2]
    assert wf.OUT_DOC == "docs/hard/hard-m7-farmwalk1.md"
    assert wf.main(args) == 0
    assert (root / wf.OUT_DOC).is_file()


def test_reach_and_stop_are_data_and_the_table_is_ranked(env, capsys):
    env.give_cards([1, 9])
    env.cfg(walks={"s09x1": "stop:st09:func_80105870:356", "s09x2": "stop:st09:func_80105870:356", "s09x3": "stop:st09:func_801088B0:476", "s01x1": "stop:main:func_80046438:400"})
    assert env.go() == 0
    line = last(capsys)
    assert re.match(r"^walk-farm: DONE \(6 walks: 2 reached 60000 frames, 4 stopped, 0 failed; 6 job\(s\), \d+ s wall\)$", line), line
    w = walks(env)
    assert w["s01x2"]["kind"] == "reached" and w["s01x2"]["last_stage"] == 1 and w["s01x2"]["last_pass"] > 5600
    assert w["s09x1"]["kind"] == "stop" and (w["s09x1"]["unit"], w["s09x1"]["function"], w["s09x1"]["size"]) == ("st09", "func_80105870", 356)
    assert w["s01x1"]["unit"] == "main" and w["s01x1"]["function"] == "func_80046438"
    doc = env.report.read_text()
    rows = [l for l in doc.splitlines() if l.startswith("| ") and "`func_" in l]
    assert [r.split("|")[3].strip() for r in rows][:3] == ["`func_80105870`", "`func_80046438`", "`func_801088B0`"]      # 2 walks first, then by size
    assert rows[0].split("|")[2].strip() == "2" and "9: 1-2" in rows[0]
    assert "pc_missing_func: st09:func_80105870 (0x80100000, 356 bytes asm)" in doc
    assert left(env) == []                                                                  # the run folder is gone
    assert len(list((env.data / "walk").glob("pc_game-*"))) == 1 and len(list((env.data / "walk").glob("MML-*.bin"))) == 1
    assert not list((env.data / "walk").glob("*.up-*"))
    maps = env.calls("map")
    assert len(maps) == 1 and maps[0][maps[0].index("--key") + 1].startswith("mml-wk-") and maps[0][maps[0].index("-n") + 1] == "mml-wk"
    assert maps[0].count(":::") == 1 and maps[0][maps[0].index(":::") + 1:] == [f"b{i:03d}" for i in range(1, 7)]      # one job per walk
    assert "-c" in maps[0] and maps[0][maps[0].index("-c") + 1] == "1"
    assert env.st()["cancels"] == []


def test_same_walk_twice_gives_the_same_result(env):
    env.give_cards([9])
    env.cfg(walks={"s09x2": "stop:st09:func_80105870:356"})
    assert env.go("9", "1-3") == 0
    a = walks(env)
    assert env.go("9", "1-3") == 0
    b = walks(env)
    strip = lambda d: {k: {x: y for x, y in v.items() if x not in ("secs", "peak_kb")} for k, v in d.items()}      # noqa: E731
    assert strip(a) == strip(b)


@pytest.mark.parametrize("behaviour,text", [("crash", "killed by SIGSEGV"), ("fatal", "ps1: bad access"), ("short", "exited 0 without 'frames 60000 reached'")])
def test_failures_are_listed_and_exit_1(env, capsys, behaviour, text):
    env.give_cards([1])
    env.cfg(walks={"s01x2": behaviour})
    assert env.go("1", "1-3") == 1
    assert "1 failed" in last(capsys)
    v = walks(env)["s01x2"]
    assert v["kind"] == "fail" and text in v["msg"], v
    assert walks(env)["s01x1"]["kind"] == "reached"
    assert "killed" in env.report.read_text() or text in env.report.read_text()
    assert left(env) == []


def test_a_hang_is_that_walks_fail(env, capsys):
    env.give_cards([1])
    env.cfg(walks={"s01x1": "hang"})
    fake = env.bin / "timeout"                            # no real clock: the hanging walk ends with timeout's status, its sibling takes its time
    fake.write_text('#!/bin/sh\n[ "$1 $2 $3" = "-k 10 1.0" ] || [ "$1 $2 $3" = "-k 10 1" ] || exit 125\nshift 3\nexec "$@"\n')
    fake.chmod(0o755)
    assert env.go("1", "1-2", "--timeout", "1") == 1
    assert "no exit within 1 s: hang" in walks(env)["s01x1"]["msg"]
    assert walks(env)["s01x2"]["kind"] == "reached"


def test_the_disc_image_is_linked_and_the_job_gets_its_card_and_press_script(env):
    env.give_cards([1])
    assert env.go("1", "1-2") == 0          # the fake program checks the cue, MML.bin next to it, the card, the press file, the environment
    assert walks(env)["s01x1"]["kind"] == "reached"


def test_a_missing_disc_image_is_a_setup_error(env, capsys):
    env.give_cards([1])
    (env.disc / "MML.bin").unlink()
    assert env.go("1", "1") == 2
    assert "does not exist" in capsys.readouterr().err
    assert left(env) == []


def test_cue_with_two_files_is_refused(env, capsys):
    env.give_cards([1])
    (env.disc / "MML.cue").write_text('FILE "a.bin" BINARY\nFILE "b.bin" BINARY\n')
    assert env.go("1", "1") == 2
    assert "exactly one" in capsys.readouterr().err


def test_node_takes_walks_and_gets_the_program_and_the_disc(env, capsys):
    env.give_cards([1, 9])
    env.cfg(node_all=True)
    assert env.go("1,9", "1-2", "--where", "any", "--node-host", "node@box", "--node-config", str(env.node_cfg), "--node-runs-dir", str(env.node_runs),
                  "--node-data-dir", str(env.node_data)) == 0
    assert {v["node"] for v in walks(env).values()} == {"chris-box"}
    for d in (env.data, env.node_data):
        assert len(list((d / "walk").glob("pc_game-*"))) == 1 and len(list((d / "walk").glob("MML-*.bin"))) == 1
    assert not list(env.node_runs.glob("*")) and left(env) == []


def test_a_lost_job_is_resubmitted_once(env, capsys):
    env.give_cards([1])
    env.cfg(lost=["b002"])
    assert env.go("1", "1-3") == 0
    assert len(env.calls("map")) == 2
    keys = [c[c.index("--key") + 1] for c in env.calls("map")]
    assert keys[0].endswith("-a1") and keys[1].endswith("-a2")
    assert all(v["kind"] == "reached" for v in walks(env).values()) and len(walks(env)) == 3


def test_retry_ids_stay_inside_the_three_digit_namespace():
    assert wf.retry_ids(960, 39)[0] == "b961" and wf.retry_ids(960, 39)[-1] == "b999"
    assert wf.retry_ids(998, 1) == ["b999"] and wf.retry_ids(5, 0) == []
    for first, count in ((999, 1), (960, 40), (1, 999)):                                # one id past b999 is refused, never b1000
        with pytest.raises(wf.ff.FarmError, match="job id"):
            wf.retry_ids(first, count)


def test_a_retry_that_would_pass_the_last_id_is_refused_before_any_job(env, monkeypatch, capsys):
    monkeypatch.setattr(wf, "MAX_WALKS", 3)                                             # the namespace is full after 3 walks
    env.give_cards([1])
    env.cfg(lost=["b002"])
    assert env.go("1", "1-3") == 2
    assert "need a retry but only 0 job id(s) are free" in capsys.readouterr().err
    assert len(env.calls("map")) == 1 and left(env) == []


def fake_servbot(env, monkeypatch, body):
    """A `servbot` on PATH that runs `body` (shell) for `servbot current`; the run asks for the tag once."""
    sb = env.bin / "servbot"
    sb.write_text("#!/bin/sh\necho x >> \"$FAKE_FARM/servbot.calls\"\n" + body + "\n")
    sb.chmod(0o755)


def map_keys(env):
    return [c[c.index("--key") + 1] for c in env.calls("map")]


def test_the_task_tag_ends_every_key_and_a_retry_keeps_it(env, monkeypatch):
    fake_servbot(env, monkeypatch, "echo mml-walktag1")
    env.give_cards([1])
    env.cfg(lost=["b002"])
    assert env.go("1", "1-3") == 0
    keys = map_keys(env)
    assert len(keys) == 2 and keys[0].endswith("-a1@mml-walktag1") and keys[1].endswith("-a2@mml-walktag1")
    assert keys[0].split("-a1@")[0] == keys[1].split("-a2@")[0] and keys[0].startswith("mml-wk-")
    assert len((env.state / "servbot.calls").read_text().split()) == 1               # asked once per run
    assert all(v["kind"] == "reached" for v in walks(env).values()) and left(env) == []


@pytest.mark.parametrize("body", ["exit 1", "echo; exit 0", "echo 'a b'; exit 0", "echo oops; exit 1"])
def test_no_task_means_no_tag(env, monkeypatch, body):
    fake_servbot(env, monkeypatch, body)
    env.give_cards([1])
    assert env.go("1", "1-2") == 0
    keys = map_keys(env)
    assert keys and all("@" not in k and k.endswith("-a1") for k in keys)


def test_no_servbot_command_means_no_tag(tmp_path, monkeypatch):
    monkeypatch.setenv("PATH", str(tmp_path))                                       # an empty directory: no `servbot`
    assert wf.servbot_tag() == ""


def test_a_long_tag_shortens_the_runs_own_part_never_the_tag(env, monkeypatch):
    tag = "t" * 70
    fake_servbot(env, monkeypatch, f"echo {tag}")
    env.give_cards([1])
    assert env.go("1", "1-2") == 0
    keys = map_keys(env)
    assert all(len(k) <= 100 and k.endswith("-a1@" + tag) for k in keys)
    assert all(re.match(r"^mml-wk-[0-9a-f]{4,}-a1@", k) for k in keys)             # the token is cut, the prefix still starts the key
    assert left(env) == []                                                          # the records were found by the shortened prefix: cleanup worked


def test_a_tag_too_long_for_any_key_is_a_setup_error(env, monkeypatch, capsys):
    fake_servbot(env, monkeypatch, "echo " + "t" * 95)
    env.give_cards([1])
    assert env.go("1", "1-2") == 2
    assert not env.calls("map")


def test_a_job_that_failed_for_another_reason_is_an_error(env, capsys):
    env.give_cards([1])
    env.cfg(broken=["b002"])
    assert env.go("1", "1-3") == 2
    err = capsys.readouterr().err
    assert "no result and no retry for: s01x2" in err
    assert left(env) == []


def test_deadline_cancels_the_jobs_and_cleans_up(env, capsys):
    env.give_cards([1])
    env.cfg(hold=True)
    assert env.go("1", "1-2", "--deadline", "2") == 2
    assert "deadline" in capsys.readouterr().err
    assert left(env) == [] and len(env.st()["cancels"]) == 2


def test_a_cancel_that_cannot_be_confirmed_is_exit_2_and_keeps_the_folder(env, capsys):
    env.give_cards([1])
    env.cfg(hold=True, cancel_fail=True)
    assert env.go("1", "1", "--deadline", "2") == 2
    assert "jobs not confirmed cancelled" in capsys.readouterr().err
    assert len(left(env)) == 1


def test_cards_are_made_once_per_stage_and_a_failed_generation_fails_that_stages_walks(env, capsys):
    env.cfg(gen_fail=[9])
    assert env.go("1,9,18", "1-2", "--game-run", str(env.bin / "game_run.py"), "--cards-src", str(env.tmp / "cards-src")) == 1
    err = capsys.readouterr().err
    assert "stage 9: card generation" in err
    w = walks(env)
    assert w["s01x1"]["kind"] == "reached" and w["s18x2"]["kind"] == "reached"
    assert w["s09x1"]["kind"] == "fail" and "card generation" in w["s09x1"]["msg"]
    gen = (env.state / "gen.log").read_text().splitlines()
    assert sorted(int(l.split()[0]) for l in gen) == [1, 9, 18]
    assert "--save-entry 0" in [l for l in gen if l.startswith("18 ")][0] and all("--save-entry" not in l for l in gen if not l.startswith("18 "))
    assert (env.cards / "01.mcd").read_bytes() == b"CARD1" and not list((env.tmp / "cards-src").glob("*"))        # moved, lock removed
    n = len(gen)
    assert env.go("1,18", "1", "--game-run", str(env.bin / "game_run.py"), "--cards-src", str(env.tmp / "cards-src")) == 0
    assert len((env.state / "gen.log").read_text().splitlines()) == n            # the cards that exist are not made again


def test_press_scripts_are_walkgens_and_the_same_for_every_stage(env):
    env.give_cards([1, 9])
    seen = {}
    orig = wf.WalkRun.job_files

    def spy(self):
        files = orig(self)
        seen.update({k: v[0] for k, v in files.items()})
        return files
    wf.WalkRun.job_files = spy
    try:
        assert env.go("1,9", "1-2") == 0
    finally:
        wf.WalkRun.job_files = orig
    assert seen["press/2.txt"].decode() == wf.walkgen.script(2, 5600, 60000)
    assert set(seen) == {"ftjob.sh", "env.sh", "MML.cue", "press/1.txt", "press/2.txt", "cards/01.mcd", "cards/09.mcd"}
    assert b'FILE "MML.bin" BINARY' in seen["MML.cue"] and b"EXESHA=" in seen["env.sh"] and b"FRAMES=60000" in seen["env.sh"]


def test_gc_keeps_the_newest_programs_and_the_newest_disc(env, capsys):
    env.give_cards([1])
    walk = env.data / "walk"
    walk.mkdir(parents=True)
    env.runs.mkdir(parents=True)
    names = [f"pc_game-{c * 64}" for c in "abc"] + [f"MML-{c * 64}.bin" for c in "de"]
    for i, n in enumerate(names):
        p = walk / n
        p.write_text(n)
        os.utime(p, (1000 + i, 1000 + i))
    assert wf.main(["--gc", "1", "--ssh", str(env.bin / "ssh"), "--remote", "fake@host", "--where", "nfs", "--data-dir", str(env.data), "--runs-dir", str(env.runs)]) == 0
    assert sorted(p.name for p in walk.iterdir()) == [f"MML-{'e' * 64}.bin", f"pc_game-{'c' * 64}"]


def test_gc_refuses_while_a_walk_job_is_active(env, capsys):
    env.give_cards([1])
    env.cfg(hold=True)
    assert env.go("1", "1", "--deadline", "1") == 2
    env.runs.mkdir(parents=True, exist_ok=True)
    (env.state / "state.json").write_text(json.dumps({"jobs": [{"id": "j1", "key": "mml-wk-abc-a1", "active": True, "cwd": "/x"}], "calls": [], "next": 5, "waits": 0, "cancels": []}))
    assert wf.main(["--gc", "1", "--ssh", str(env.bin / "ssh"), "--remote", "fake@host", "--where", "nfs", "--data-dir", str(env.data), "--runs-dir", str(env.runs)]) == 2
    assert "refused" in capsys.readouterr().err


# ---- pure functions ---------------------------------------------------------------------------------------------------------------------------------

def test_parse_range():
    assert wf.parse_range("1-3,7,5-6", "x") == [1, 2, 3, 5, 6, 7]
    for bad in ("", "a", "3-1", "1-", "1,,2"):
        with pytest.raises(ValueError):
            wf.parse_range(bad, "x")


def test_too_many_walks_and_bad_arguments(env, capsys):
    with pytest.raises(SystemExit):
        wf.parse(["--stages", "1-30", "--seeds", "1-34"])
    with pytest.raises(SystemExit):
        wf.parse(["--frames", "100"])
    with pytest.raises(SystemExit):
        wf.parse(["--data-dir", "/farm/../x"])
    assert wf.parse(["--stages", "1-30", "--seeds", "1-33"]).seed_list[-1] == 33


def test_parse_stop_forms():
    assert wf.parse_stop("x\npc_missing_func: st09:func_80105870 (0x80105870, 356 bytes asm)\n  thread: 1\n") == \
        ("func", "st09", "func_80105870", 356, "pc_missing_func: st09:func_80105870 (0x80105870, 356 bytes asm)")
    assert wf.parse_stop("pc_missing_func: func_80046438 (0x80046438, 400 bytes asm)")[1:4] == ("main", "func_80046438", 400)
    assert wf.parse_stop("pc_missing_lib: SomeCall (no HLE)")[:4] == ("lib", "main", "SomeCall", None)
    assert wf.parse_stop("pc_game: frames 5 reached") is None


def entry(rc, out, info="last_pass=100 last_stage=3 presses_down=4", secs=1500, node="n", time="2048 1.5"):
    return {"meta": f"rc={rc} secs={secs} node={node}\n", "out": out, "info": info + "\n", "time": time + "\n"}


def test_judge_walk():
    j = wf.judge_walk
    assert j(None, 20, 60000) is None and j({"out": "x"}, 20, 60000) is None and j({"meta": "garbage", "out": ""}, 20, 60000) is None
    v = j(entry(0, "pc_game: frames 60000 reached\n"), 20, 60000)
    assert v["kind"] == "reached" and v["last_pass"] == 100 and v["last_stage"] == 3 and v["presses_down"] == 4 and v["peak_kb"] == 2048 and v["secs"] == 1.5
    assert j(entry(0, "pc_game: frames 59999 reached\n"), 20, 60000)["kind"] == "fail"
    assert j(entry(0, ""), 20, 60000)["kind"] == "fail"
    v = j(entry(134, "pc_missing_func: st09:func_80105870 (0x80105870, 356 bytes asm)\n  thread: 0xFF000001\n"), 20, 60000)
    assert v["kind"] == "stop" and v["function"] == "func_80105870" and v["size"] == 356
    assert j(entry(134, "pc_missing_func: st09:f (0x1, 4 bytes asm)\nps1: oops\n"), 20, 60000)["kind"] == "fail"
    assert "hang" in j(entry(124, ""), 20, 60000)["msg"]
    assert j(entry(139, "x"), 20, 60000)["kind"] == "fail"
    assert j(entry(0, "pc_game: frames 60000 reached\n", info=""), 20, 60000)["last_pass"] is None


def test_render_doc_ranks_by_walks_then_size():
    def stop(unit, fn, size):
        return {"kind": "stop", "unit": unit, "function": fn, "size": size, "stop_kind": "func", "line": f"pc_missing_func: {fn}", "last_pass": 9000, "msg": ""}
    reach = {"kind": "reached", "last_pass": 59000, "msg": ""}
    verdicts = {"s01x1": stop("st01", "func_b", 500), "s01x2": reach, "s02x1": stop("st02", "func_a", 900), "s02x2": stop("st02", "func_a", 900),
                "s03x1": stop("st03", "func_c", 100), "s03x2": {"kind": "fail", "msg": "pc-game: FAIL (hang)", "last_pass": None}}
    doc = wf.render_doc(verdicts, [1, 2, 3], [1, 2], 60000, {("st02", "func_a"): (900, "asm")}, {"date": "2026-10-24", "binary_sha": "ab" * 32, "commit": "c" * 40, "jobs": 6, "wall": "9"})
    rows = [l for l in doc.splitlines() if l.startswith("| ") and "`func_" in l and "pc_missing" not in l and " B |" in l]
    assert [r.split("|")[3].strip() for r in rows] == ["`func_a`", "`func_c`", "`func_b`"]
    assert "**1 reached 60,000 frames, 4 stopped, 1 failed**" in doc and "| asm |" in doc and "seed 2: pc-game: FAIL (hang)" in doc
    assert "1: 1-2" not in doc and "2: 1-2" in doc


def test_no_stop_says_so():
    doc = wf.render_doc({"s01x1": {"kind": "reached", "last_pass": 1, "msg": ""}}, [1], [1], 60000, {}, {})
    assert "No walk stopped." in doc
