"""2.0 "Drops last longer" (src/pc/features/long_drops.c): the game's own drop handlers run with the option off and on.

tests/long_drops.c reports; the expected numbers are here, from the brief and the reading of the original (a drop lies 0x96 = 150
passes and blinks 0x1E + (rand() & 7) = 30 to 37): none is taken from the feature's code. Each check has a planted fault that
must turn it red (the mutants below).
"""
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-funsigned-char", "-fno-strict-aliasing", "-fwrapv",
         "-fno-inline", "-ffunction-sections", "-fdata-sections", "-O1"]
FEATURE = "src/pc/features/long_drops.c"
WAIT, BLINK = 150, range(30, 38)      # the original's
ORIGINAL_END = WAIT + min(BLINK)      # passes after coming to rest from which the original can have freed a drop (the shortest blink)
SEEDS = tuple(range(1, 13))

# name: (text of the feature to replace, replacement, the check that must fail)
MUTANTS = {
    "blink not doubled": ("if (drops_on() && rec[TIMER] <= BLINK_MOST) rec[TIMER] *= 2;", ";", "life"),
    "the byte overflowing (the start value doubled)": (
        "    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;\n",
        "    if (in_pool(rec)) phase[slot_of(rec)] = LONG_BLINK;\n    if (drops_on()) rec[TIMER] = (u8)(REST * 2);\n", "life"),
    "the option leaking into a developer run": ("    return pc_option(PC_OPT_LONG_DROPS);\n", "    return 1;\n", "life"),
    "the second wait one pass short": ("    rec[TIMER] = REST + 1; /* the step that follows leaves REST */", "    rec[TIMER] = REST;", "life"),
    "a slot's state kept from the drop before": ("    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;\n", "    (void)rec;\n", "reuse"),
    "a drop gives way before its original time is over": ("phase[slot] == SECOND && rec[TIMER] <= REST - BLINK_LEAST)", "phase[slot] == SECOND)", "full"),
    "a drop is kept past the original's shortest time (a slot the original had free)": ("rec[TIMER] <= REST - BLINK_LEAST)", "rec[TIMER] <= REST - BLINK_MOST)", "full"),
    "the newest drop gives way first": ("(best < 0 || left < least)", "(best < 0 || left > least)", "full"),
    "a drop that gave way leaves its record's head": ("    memset(rec + 2, 0, 0x12);\n", "", "full"),
    "the second wait calls rand()": ("    rec[TIMER] = REST + 1; /* the step that follows leaves REST */",
                                     "    rec[TIMER] = REST + 1; psyq_rand();", "life"),
    "the first wait already differs": ("rec[TIMER] != 1 ||", "rec[TIMER] != 100 ||", "twin"),
}


@pytest.fixture(scope="module")
def game_objects(tmp_path_factory):
    """The two game files as the PC build compiles them, hook lines and all."""
    folder = tmp_path_factory.mktemp("game")
    objects = []
    for unit in ("stage_fx", "pool_bearing"):
        obj = folder / f"{unit}.o"
        subprocess.run([*FLAGS, "-c", f"src/main/{unit}.c", "-o", obj], cwd=ROOT, check=True)
        objects.append(obj)
    return objects


def build(tmp_path, name, feature_text, objects):
    folder = tmp_path / name
    folder.mkdir()
    feature = folder / "long_drops.c"
    feature.write_text("int psyq_rand(void);\n" + feature_text)
    exe = folder / "drops"
    subprocess.run([*FLAGS, "-Isrc/pc/features", "-Wl,--gc-sections", "tests/long_drops.c", feature, "src/pc/features/options/option_table.c",
                    *objects, "-o", exe], cwd=ROOT, check=True)
    return exe


def run(exe, *args):
    out = subprocess.run([exe, *map(str, args)], check=True, capture_output=True, text=True).stdout.splitlines()
    assert out and out[0] == f"option {int(args[0] == 'on')}", out[:1]
    assert not [line for line in out if line.startswith("BROKEN")], out
    return out[1:]


def rows(lines, pattern):
    found = [m.groupdict() for m in map(re.compile(pattern).fullmatch, lines) if m]
    return [{k: int(v) if re.fullmatch(r"-?\d+", v) else v for k, v in row.items()} for row in found]


LIFE = r"(?P<label>.+) wait (?P<wait>\d+) blink (?P<blink>\d+) countdown (?P<countdown>\d+) flips (?P<flips>\d+) rand (?P<rand>\d+)"


def check_life(exe):
    """Every kind and size lies and blinks the original time with the option off, twice that with it on; the blink's rhythm (one
    flip a pass), the countdown rand() gave and the number of rand() calls are the same."""
    off, on = (rows(run(exe, mode, "life"), LIFE) for mode in ("off", "on"))
    assert [row["label"] for row in off] == [f"kind {kind} size {size}" for kind in (0, 1) for size in range(5)] == [row["label"] for row in on]
    assert len({row["countdown"] for row in off}) > 1, "one blink length only: the countdowns prove nothing"
    for a, b in zip(off, on):
        assert a["wait"] == WAIT and a["countdown"] in BLINK and a["blink"] == a["countdown"] == a["flips"], a
        assert b["wait"] == 2 * WAIT and b["countdown"] == a["countdown"] and b["blink"] == 2 * a["countdown"] == b["flips"], (a, b)
        assert a["rand"] == b["rand"], (a, b)
    return f"life: {len(off)} kinds and sizes, off {WAIT} + countdown, on {2 * WAIT} + 2 x countdown"


def check_switch(exe):
    off, on = (rows(run(exe, mode, "switch"), LIFE) for mode in ("off", "on"))
    assert [row["label"] for row in off] == ["switched at 100", "switched at 200"] == [row["label"] for row in on]
    # off, then on during the first wait: the long time. On, then off during the first wait: the original time.
    assert off[0]["wait"] == 2 * WAIT and off[0]["blink"] == 2 * off[0]["countdown"], off[0]
    assert on[0]["wait"] == WAIT and on[0]["blink"] == on[0]["countdown"], on[0]
    # off until the drop is gone: the original time. On, then off in the second wait: that wait ends as begun, the blink is the original's.
    assert off[1]["wait"] == WAIT and off[1]["blink"] == off[1]["countdown"], off[1]
    assert on[1]["wait"] == 2 * WAIT and on[1]["blink"] == on[1]["countdown"], on[1]
    assert all(row["countdown"] in BLINK for row in off + on)
    return "switch: the option switched during a drop's life"


def check_reuse(exe):
    """A drop taken in its second wait leaves nothing behind for the next drop of its slot."""
    for mode, factor in (("off", 1), ("on", 2)):
        out = run(exe, mode, "reuse")
        second = rows(out, LIFE)
        assert len(second) == 1 and second[0]["label"] == "second", out
        assert second[0]["wait"] == factor * WAIT and second[0]["blink"] == factor * second[0]["countdown"], (mode, second)
        if mode == "on":
            assert "first lying 200 state 2" in out and "first taken 1" in out, out   # it was lying past the original time, and was taken
        else:
            assert "first taken 0" in out, out
    return "reuse: the slot of a taken drop"


PASS = r"pass (?P<number>\d+) digest (?P<digest>[0-9a-f]{8}) drops (?P<drops>\d+) lying (?P<lying>\d+) blinking (?P<blinking>\d+) rand (?P<rand>\d+) taken (?P<taken>\d+)"


def check_twin(exe):
    """The definition: with the same input, all pool memory, the rand() count, the sounds and the pick-ups are the same with the option
    on as with it off on every pass before the first pass in which a drop's original wait ends; that pass differs."""
    firsts, taken, none_ended = [], 0, []
    for seed in SEEDS:
        off, on = (rows(run(exe, mode, "twin", seed), PASS) for mode in ("off", "on"))
        assert len(off) == len(on) == 1200 and [row["number"] for row in off] == list(range(1, 1201))
        ends = [row["number"] for row in off if row["blinking"]]
        if not ends:     # the player took every drop before its wait ended: the two runs must then be the same to the end
            assert [(a["digest"], a["rand"], a["taken"]) for a in off] == [(b["digest"], b["rand"], b["taken"]) for b in on], f"seed {seed}: no wait ended, yet on differs from off"
            none_ended.append(seed)
            continue
        differs = [a["number"] for a, b in zip(off, on) if (a["digest"], a["rand"], a["taken"]) != (b["digest"], b["rand"], b["taken"])]
        assert differs and differs[0] == ends[0] > WAIT, f"seed {seed}: first differing pass {differs[:1]}, the first wait ends at {ends[0]}"
        taken += max(row["taken"] for row in off)
        firsts.append(ends[0])
    assert taken > 0, "no drop was ever taken by the player"
    assert len(firsts) >= 8, f"a wait ended with only {len(firsts)} of {len(SEEDS)} seeds: too little compared"
    return f"twin: {len(firsts)} seeds the same until the first wait's end (passes {firsts}); seeds {none_ended}: no wait ended, the same to the end"


DROP = r"drop slot (?P<slot>\d+) state (?P<state>\d+) countdown (?P<countdown>\d+) age (?P<age>-?\d+)"
TAKE = r"take (?P<n>\d+) slot (?P<slot>\d+) was (?P<was>\w+) age (?P<age>-?\d+) clean (?P<clean>\d) kept (?P<kept>\d)"


def check_full(exe):
    """A full pool. Off: a take gets nothing, as in the original. On: the drops whose original time is over (lying or blinking more
    than 150 + 30 passes after they came to rest: the original's shortest time) give way, the blinking ones first and then the longest lying, and no other record
    is touched; when none is left a take gets nothing."""
    gave = younger = 0
    for seed in SEEDS:
        for mode in ("off", "on"):
            out = run(exe, mode, "full", seed)
            drops, takes = rows(out, DROP), rows(out, TAKE)
            assert drops and out[-1] == f"take {len(takes)} none", out[-3:]
            due = {d["slot"]: d for d in drops if d["state"] in (2, 3) and d["age"] >= ORIGINAL_END}
            if mode == "off":
                assert not takes, (seed, takes)
                continue
            assert {t["slot"] for t in takes} == set(due) and len(takes) == len(due), (seed, takes, due)
            assert all(t["was"] == "drop" and t["clean"] == 1 and t["kept"] == 1 for t in takes), takes
            states = [due[t["slot"]]["state"] for t in takes]
            assert states == sorted(states, reverse=True), f"seed {seed}: a lying drop gave way before a blinking one"
            lying = [t["age"] for t in takes if due[t["slot"]]["state"] == 2]
            assert lying == sorted(lying, reverse=True), f"seed {seed}: not the longest lying first: {lying}"
            younger += len([d for d in drops if d["state"] in (2, 3) and WAIT <= d["age"] < ORIGINAL_END])
            gave += len(takes)
    assert gave > 20 and younger > 0, f"{gave} gave way; {younger} drops between the wait's end and the original end stayed"
    return f"full: {len(SEEDS)} seeds, {gave} drops past their original time gave way, no other"


CHECKS = {"life": check_life, "switch": check_switch, "reuse": check_reuse, "twin": check_twin, "full": check_full}


def test_long_drops(tmp_path, game_objects):
    exe = build(tmp_path, "normal", (ROOT / FEATURE).read_text(), game_objects)
    for name, check in CHECKS.items():
        print(check(exe))


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_planted_fault(tmp_path, game_objects, name):
    old, new, check = MUTANTS[name]
    text = (ROOT / FEATURE).read_text()
    assert text.count(old) == 1, f"the feature no longer has the text this fault replaces: {old!r}"
    exe = build(tmp_path, "mutant", text.replace(old, new), game_objects)
    with pytest.raises(AssertionError) as caught:
        CHECKS[check](exe)
    print(f"planted fault: {name}: {check} failed: {str(caught.value).splitlines()[0][:200]}")


# --- tools/pc/drop_trace.py ---

def trace(*passes, closing="end passes 400 high 9 at 3 full 0 gave 0"):
    return "".join(f"pass {n} vb {2 * n + n // 50} use 9 full 0 gave {gave} mode 2.1 scene 0 drops {len(items)}: {' '.join(items)}\n" for n, gave, items in passes) + (closing + "\n" if closing else "")


def a_life(wait, blink, countdown, start=10):
    """Slot 4, kind 0, size 1: two passes falling, `wait` passes lying, `blink` passes blinking from `countdown`, one pass freed."""
    samples = ["4:0:1:1:255:1", "4:0:1:1:254:1"] + [f"4:0:1:2:{(wait - k - 1) % 150 + 1}:1" for k in range(wait)]
    samples += [f"4:0:1:3:{countdown if k == 0 else blink - k}:{k % 2}" for k in range(blink)] + ["4:0:1:4:0:0"]
    return [(start + k, 0, [sample]) for k, sample in enumerate(samples)]


def reader(tmp_path, text, *args):
    path = tmp_path / "trace.txt"
    path.write_text(text)
    return subprocess.run([sys.executable, ROOT / "tools/pc/drop_trace.py", path, *args], capture_output=True, text=True)


def test_drop_trace(tmp_path):
    off = ["--expect-wait", "150", "--expect-blink", "30-37"]
    on = ["--expect-wait", "300", "--expect-blink", "60-74:twice"]
    good = reader(tmp_path, trace(*a_life(150, 33, 33)), *off)
    assert good.returncode == 0 and "wait 150 blink 33 still 0 end timeout vblanks 369" in good.stdout, good.stdout     # passes 12 to 195: 2 x 183 + 3
    assert "pool high 9 of 64 at pass 3" in good.stdout and "1 drops ran out their time unheld: 369 vblanks, 2.016 to 2.016" in good.stdout, good.stdout
    assert reader(tmp_path, trace(*a_life(300, 66, 33)), *on).returncode == 0
    # START open for 40 passes while the drop lies: the same sample again and again is not time
    held = a_life(150, 30, 30)
    held = held[:50] + [(held[50][0] + k, 0, held[49][2]) for k in range(40)] + [(n + 40, g, i) for n, g, i in held[50:]]
    still = reader(tmp_path, trace(*held), *off)
    assert still.returncode == 0 and "wait 150 blink 30 still 40 end timeout vblanks" in still.stdout and "unheld" not in still.stdout, still.stdout
    # a drop that falls with the same bytes for 5 passes has not stood still: only a lying or blinking drop can
    falling = a_life(150, 30, 30)
    falling = [(k, 0, falling[0][2]) for k in range(5, 10)] + falling
    fell = reader(tmp_path, trace(*falling), *off)
    assert fell.returncode == 0 and "drop slot 4 from 5 rest 12 kind 0 size 1 wait 150 blink 30 still 0 end timeout" in fell.stdout, fell.stdout
    # the option switched while the program ran (pc_game --drop-switch): the line is read and reported
    switched = reader(tmp_path, "switch 5 on\n" + trace(*a_life(300, 66, 33)), *on)
    assert switched.returncode == 0 and "the option was switched on at pass 5" in switched.stdout, switched.stdout
    assert "switched" not in good.stdout
    # the planted faults: each wrong trace is refused, by name
    wrong = {
        "the old wait with the option on": (trace(*a_life(150, 66, 33)), on, "lay 150"),
        "the blink not doubled": (trace(*a_life(300, 33, 33)), on, "blinked 33"),
        "a blink that is not the game's countdown": (trace(*a_life(150, 34, 33)), off, "blinked 34 (countdown 33"),
        "the long wait with the option off": (trace(*a_life(300, 33, 33)), off, "lay 300"),
        "no closing line": (trace(*a_life(150, 33, 33), closing=None), off, "no closing line"),
        "a line that does not parse": (trace(*a_life(150, 33, 33)).replace("pass 20 vb", "pass 20 vbs"), off, "unparsed"),
        "a switch line that is no switch": ("switch 5 maybe\n" + trace(*a_life(150, 33, 33)), off, "unparsed"),
        "a switch before a pass already written": (trace(*a_life(150, 33, 33)).replace("pass 21 vb", "switch 20 on\npass 21 vb"), off, "a switch at pass 20 after the line of pass 20"),
        "a pass twice": (trace(*a_life(150, 33, 33)).replace("pass 21 ", "pass 20 "), off, "pass 20 after pass 20"),
        "fewer items than announced": (trace(*a_life(150, 33, 33)).replace("drops 1: 4:0:1:2:140:1", "drops 2: 4:0:1:2:140:1"), off, "2 drops announced"),
        "nothing to judge": (trace((10, 0, ["4:0:1:1:255:1"]), (11, 0, ["4:0:1:5:255:1"])), off, "nothing to judge"),
    }
    for name, (text, args, said) in wrong.items():
        got = reader(tmp_path, text, *args)
        assert got.returncode == 1 and said in got.stdout and "drop_trace: FAIL" in got.stdout, (name, got.stdout[-400:])
        print(f"planted fault: {name}: drop_trace.py said: {[line for line in got.stdout.splitlines() if 'FAIL' in line][0][:160]}")
    # how a drop ended
    taken = a_life(150, 30, 30)[:60] + [(70, 0, ["4:0:1:5:100:1"]), (71, 0, ["9:1:2:1:255:1"])]
    gave = a_life(300, 60, 30)[:250] + [(260, 1, ["9:1:2:1:255:1"])]
    cut = a_life(150, 30, 30)[:40] + [(50, 0, ["9:1:2:1:255:1"])]
    for text, word in ((taken, "end taken"), (gave, "end gave"), (cut, "end cut")):
        got = reader(tmp_path, trace(*text))
        assert got.returncode == 0 and word in got.stdout and "kind 1 size 2 wait 0 blink 0 still 0 end cut" in got.stdout, (word, got.stdout)
    # the pass a drop went in: the pass of the line that no longer has it, or, when no line was written for a while (the pool
    # held no drop: an area change emptied it), the first pass without a line and not the pass of the next spray
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import drop_trace
    for later, gone in ((50, 50), (90, 50)):
        path = tmp_path / f"gone{later}.txt"
        path.write_text(trace(*a_life(150, 30, 30)[:40], (later, 0, ["9:1:2:1:255:1"])))
        first = drop_trace.read(path)[0][0]
        assert (first["slot"], first["end"], first["gone"]) == (4, "cut", gone), (later, first)


# --- tests/long_drops_game.py survey (the judge of the traces of every recorded route) ---

def test_survey_judges(tmp_path):
    def survey(mode, *texts):
        folder = tmp_path / f"s{len(list(tmp_path.iterdir()))}"
        folder.mkdir()
        for k, text in enumerate(texts):
            (folder / f"route{k}.press.{k}.droptrace").write_text(text)
        return subprocess.run([sys.executable, "tests/long_drops_game.py", "survey", folder, mode], cwd=ROOT, capture_output=True, text=True)

    def full_from(text, number):
        """From pass `number` on a take has found the pool full and got nothing."""
        return "".join(re.sub(r" full 0 ", " full 1 ", line) if line.startswith("pass ") and int(line.split()[1]) >= number else line
                       for line in text.splitlines(True)).replace("high 9 at 3 full 0", "high 9 at 3 full 1")

    closing = "end passes 600 high 9 at 3 full 0 gave 0"
    cut = lambda life, count: life[:count]      # noqa: E731  the record is gone after `count` samples, in no ending state (no line follows)
    short, long = trace(*a_life(150, 33, 33, start=110), closing=closing), trace(*a_life(300, 66, 33, start=110), closing=closing)
    in_scene = lambda text: text.replace(" scene 0 ", " scene 1 ")      # noqa: E731
    good = {
        "off": survey("off", short),
        "on": survey("on", long),
        "scene": survey("scene", "switch 100 on\n" + in_scene(long), short),
        # a drop whose original wait ended before the switch keeps the original's time
        # the scene ends with the pool emptied while the drop is in its second wait (what the recorded routes hold)
        "scene, cut in the second wait": survey("scene", "switch 100 on\n" + in_scene(trace(*cut(a_life(300, 66, 33, start=110), 192), closing=closing)), short),
        "scene, a drop from before the switch": survey("scene", in_scene(long).replace("pass 300 vb", "switch 300 on\npass 300 vb"), short),
        # the pool full while the drop is still within its original time: nothing had to give way
        "on, full within the original time": survey("on", full_from(long, 150)),
        # the pool full in the pass that ends the drop's first wait (the sample of pass 261 has its countdown at 1, that of 262 at 150
        # again): its original time is not over (the real game's probe was refused for such a pass: MJS 261224-132802-943949)
        "on, full in the pass that ends the first wait": survey("on", full_from(long, 262)),
    }
    assert "1 traces switched the option on at a scene; 1 drops with the long time lay while a scene ran: 366 of their passes counted down, 0 stood still" in good["scene"].stdout, good["scene"].stdout
    assert "takes that got nothing in 1 passes" in good["on, full within the original time"].stdout
    assert "takes that got nothing in 1 passes" in good["on, full in the pass that ends the first wait"].stdout
    assert "1 drops with the long time lay while a scene ran: 190 of their passes counted down, 0 stood still; 0 of them ran out the doubled time, 1 were ended by something else after lying [190] passes" in good["scene, cut in the second wait"].stdout, good["scene, cut in the second wait"].stdout
    for name, got in good.items():
        if name == "scene, a drop from before the switch":
            # its drop lay 300, so with a switch after its first wait's end (pass 261) the survey must refuse it: the planted fault of the switch rule
            assert got.returncode == 1 and "expected 150 and 1 x the countdown" in got.stdout, (name, got.stdout[-600:])
            print(f"planted fault: the long time for a drop whose wait ended before the switch: {[line for line in got.stdout.splitlines() if 'FAIL' in line][0][:200]}")
            continue
        assert got.returncode == 0 and "OK survey" in got.stdout, (name, got.stdout[-600:], got.stderr[-300:])
    wrong = {
        "the long time with the option off": (survey("off", long), "lay 300"),
        "the original's time with the option on": (survey("on", short), "lay 150"),
        "the original's time after the switch at a scene": (survey("scene", "switch 100 on\n" + in_scene(short)), "expected 300"),
        "blinking after 150 passes after the switch, then cut": (survey("scene", "switch 100 on\n" + in_scene(trace(*cut(a_life(150, 33, 33, start=110), 162), closing=closing)), "switch 100 on\n" + in_scene(long)), "began to blink after 150 passes"),
        "after the switch only drops cut within the original time": (survey("scene", "switch 100 on\n" + in_scene(trace(*cut(a_life(300, 66, 33, start=110), 102), closing=closing))), "nothing proven"),
        "no trace switched at a scene": (survey("scene", in_scene(short)), "nothing proven"),
        "a switch in a survey without them": (survey("on", "switch 100 on\n" + long), "in a survey without them"),
        "a take got nothing while a drop past its original time stayed": (survey("on", full_from(long, 300)), "takes got nothing while the drops of slots [4] were past their original time"),
        "a trace without its closing line": (survey("off", short, trace(*a_life(150, 33, 33), closing=None)), "no closing line"),
        "no trace at all": (survey("off"), "no trace in"),
    }
    for name, (got, said) in wrong.items():
        assert got.returncode == 1 and said in got.stdout and "FAIL survey" in got.stdout, (name, got.stdout[-600:], got.stderr[-300:])
        print(f"planted fault: {name}: the survey said: {[line for line in got.stdout.splitlines() if 'FAIL' in line][0][:200]}")


# --- tools/pc/pass_rate.py ---

def probe(rate_of, passes=range(1000, 2500, 5), stage=3):
    """A probe log whose pass P ends rate_of(P) vblanks after the one before; a press line and a state line every 5 passes."""
    lines, frame, last = ["jev 1 mode=replay"], 5000, passes[0]
    for n in passes:
        frame += sum(rate_of(k) for k in range(last, n))
        last = n
        lines.append(f"press {n} pass:{n} R2+SQUARE down pass={n} cd=9 since=4 frame={frame}")
        lines.append(f"S pass={n} cd=9 stage={stage} win=1 x=0 y=0 z=0 yaw=0 hp={100 - (n > 1800) * 7} gmode=1 mode=1 rand_calls=3")
    return "\n".join(lines) + "\n"


def rate(tmp_path, text, *args):
    path = tmp_path / "probe.log"
    path.write_text(text)
    return subprocess.run([sys.executable, ROOT / "tools/pc/pass_rate.py", path, *args], capture_output=True, text=True)


def test_pass_rate(tmp_path):
    # 2 vblanks a pass, but 3 in passes 1720-1899 (one window of 180 from pass 1000: the fifth)
    got = rate(tmp_path, probe(lambda n: 3 if 1720 <= n < 1900 else 2))
    assert got.returncode == 0, got.stdout + got.stderr
    assert "8 windows of 180 passes timed, 0 untimed" in got.stdout and "least 2.000, median 2.000" in got.stdout, got.stdout
    assert "most 3.000; windows over 2.02: 1, over 2.1: 1, over 2.25: 1, over 2.5: 1" in got.stdout, got.stdout
    assert "passes 1720-1900 stage 3 life lost 7: 540 vblanks, 3.000 a pass; a drop's 180 passes take 9.00 s there (6.00 s at 2 a pass)" in got.stdout
    assert "the 1 windows in which life was lost: least 3.000" in got.stdout, got.stdout
    even = rate(tmp_path, probe(lambda n: 2))
    assert even.returncode == 0 and "2.0000 vblanks a pass over all" in even.stdout and "windows over 2.02: 0" in even.stdout, even.stdout
    # a window without press lines near its ends is not timed, not guessed
    sparse = rate(tmp_path, probe(lambda n: 2, passes=[*range(1000, 1400, 5), *range(1900, 2500, 5)]))
    assert sparse.returncode == 0 and "5 windows of 180 passes timed, 3 untimed" in sparse.stdout, sparse.stdout
    for name, text, said in (("no press lines", "S pass=4 cd=0 stage=0 win=1 x=0 hp=0 gmode=0\n", "nothing to time"),
                             ("the frame count going back", probe(lambda n: 2).replace("pass=1500 cd=9 since=4 frame=6000", "pass=1500 cd=9 since=4 frame=5900"), "goes back"),
                             ("a log shorter than one window", probe(lambda n: 2, passes=range(1000, 1100, 5)), "no window")):
        got = rate(tmp_path, text)
        assert got.returncode == 1 and "pass_rate: FAIL" in got.stdout and said in got.stdout, (name, got.stdout)
