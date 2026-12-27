"""The judge of tools/pc/lock_shots.py on logs made up here: a miss must never count as a hit, nor a run without a lock or a shot as good. No game, no disc."""
import math
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import lock_aim  # noqa: E402
import lock_shots as hits  # noqa: E402

TARGET = "N 2148200000 9 514 1 0 0 -1000 1 0 0 -1000 100"      # object 9, straight ahead (heading 0 looks to -z), its sphere 100 wide


def row(n, **change):
    p = dict.fromkeys(lock_aim.FIELDS, 0) | dict(n=n, main=3, kind=1, on=1, target=2148200000) | change
    return "P " + " ".join(str(p[k]) for k in lock_aim.FIELDS)


def log(change=None, way=(0, 0, -100), end=("E 2 32767 0",), mark=("B 2 9 514 1",), yaw=(0, 0, 0)):
    """By hand: the lock follows object 9, a shot leaves in pass 2 with it on, and in pass 4 the game ends it at that object."""
    speed = [256 * w for w in way]         # as the game keeps it: 1/256 of the unit of the place
    ball, at = "Q 9 0 0 -1000 100 0 0 -1000 100", [(0, 0, 0), tuple(round(w * 8.9) for w in way)]
    if mark and mark[0].startswith("B 2 8"):
        mark = (ball.replace("Q 9", "Q 8"), *mark)
    passes = [[TARGET, row(0, yaw=yaw[0])], ["A 1 0", TARGET, row(1, yaw=yaw[1])],
              ["A 1 0", "J 2 0 20 %d %d %d %d %d %d" % (*at[0], *speed), ball, TARGET, row(2, yaw=yaw[2])],
              ["A 1 0", "J 2 1 20 %d %d %d %d %d %d" % (*at[1], *speed), ball, *mark, TARGET, row(3)], ["A 1 0", *end, TARGET, row(4)], [TARGET, row(5)]]
    if change:
        change(passes)
    return "\n".join(x for p in passes for x in p) + "\n"


def result(text):
    passes, locked, count = hits.table("t", hits.read(text))
    return dict(count)


def judged(text):
    hits.judge("t", *hits.table("t", hits.read(text)))


def test_a_shot_that_met_the_target_is_a_hit():
    assert result(log()) == {"HIT": 1}
    judged(log())


@pytest.mark.parametrize("change, count", [
    (dict(mark=("B 2 8 514 1",)), "other aimed"),                                          # another object took it
    (dict(mark=(), end=("O 2 7 3", "E 2 0 1")), "other aimed"),                            # a solid one
    (dict(mark=(), end=("E 2 5 0",)), "map aimed"),                                        # a wall between them
    (dict(mark=(), end=()), "range aimed"),                                                # its whole way, and nothing
    (dict(mark=(), end=(), way=(0, -60, -80)), "range WRONG pitch"),                       # the ceiling
    (dict(mark=(), end=("E 2 5 0",), way=(0, 60, -80)), "map WRONG pitch"),                # the floor
    (dict(mark=(), end=("E 2 5 0",), way=(80, 0, -60)), "map WRONG heading"),
    (dict(mark=(), end=("E 2 5 0",), way=(80, 0, -60), yaw=(0, 0, 128)), "map turning")])
def test_a_miss_is_never_a_hit(change, count):
    text = log(**change)
    assert result(text) == {count: 1}
    with pytest.raises(ValueError, match="WRONG|heading that does not go|none of 1 locked shots hit"):
        judged(text)


@pytest.mark.parametrize("change, says", [
    (lambda p: p[3].__setitem__(1, p[3][1].replace("-890", "-600")), "no sphere of that is near it"),      # said to be hit from 300 away
    (lambda p: p[3].remove("Q 9 0 0 -1000 100 0 0 -1000 100"), "no sphere of that is near it"),             # or an object that is not in the list
    (lambda p: p[3].__setitem__(1, p[3][1].replace("-890", "-790")), None)])                               # the step that reaches it still counts
def test_a_hit_must_be_near_a_sphere_of_what_it_hit(change, says):
    if says:
        with pytest.raises(ValueError, match=says):
            judged(log(change))
    else:
        judged(log(change))


def test_a_real_shot_in_the_air_is_not_near_what_it_flies_at():
    """The J, Q, B and N rows of a real run (MJS 261226-005830-efeaad, New Game, first enemy): 400 away at its launch, and three steps on, one step short of the sphere."""
    def flown(first):
        ball, target = "Q 32 2863 -90 -7098 80 2863 -90 -7098 80", "N 2148135176 32 3 1 2860 -1 -7086 1 2863 -90 -7098 80"
        launch, later = "J 0 0 24 2840 -105 -6691 2193 0 -25500", "J 0 3 24 2856 -94 -6991 1481 1106 -25557"
        met = "B 0 32 3 0"
        passes = [[target], ["A 1 0", launch, ball, *([met] if first else []), target], ["A 1 0", later, ball, met, target], ["A 1 0", "E 0 32767 0", target]]
        return "\n".join(x for n, p in enumerate(passes) for x in (*p, row(n))) + "\n"
    judged(flown(False))
    with pytest.raises(ValueError, match="pass 1: the shot in slot 0 is said to have met 0x20, and no sphere of that is near it"):
        judged(flown(True))


def climb(way, place, pitches=(0, 0, 0), sphere=None, yaw=(0, 0, 0)):
    """The shot along WAY at a target whose place is PLACE (y, z) and whose sphere is SPHERE (y, z); PITCHES, YAW: his own in the passes 0 to 2."""
    (y, z), (sy, sz) = place, sphere or place

    def change(passes):
        passes[0].insert(0, "A 1 0")        # the lock is on in all three
        for n, p in enumerate(passes):
            for i, x in enumerate(p):
                if x == TARGET:
                    p[i] = f"N 2148200000 9 514 1 0 {y} {z} 1 0 {sy} {sz} 100"
                elif x.startswith("Q"):
                    p[i] = f"Q 9 0 {sy} {sz} 100 0 {sy} {sz} 100"
                elif x.startswith("P"):
                    p[i] = row(n, g108=pitches[min(n, 2)], yaw=yaw[min(n, 2)])
    return log(change, way=way, mark=(), end=())


@pytest.mark.parametrize("text, count", [
    (climb((0, -63, -77), (-1500, -500), (-448,) * 3), "range asked"),                      # too steep for the original's lock: 0x1C0 and no more
    (climb((0, 63, -77), (1500, -500), (448,) * 3), "range asked"),
    (climb((0, 63, -77), (-1500, -500), (448,) * 3), "range WRONG pitch"),                  # as steep, and the other way
    (climb((0, -61, -79), (-1500, -500), (-430,) * 3), "range WRONG pitch"),                # nearly as steep
    (climb((0, -68, -73), (-1500, -500), (-490,) * 3), "range WRONG pitch"),                # steeper than the original goes, still short of it
    (climb((0, 0, -100), (0, -500), sphere=(-400, -500)), "range asked"),                   # its place ahead, its sphere far above
    (climb((0, -10, -99), (-700, -700), (-60, -62, -66)), "range turning"),                 # slowly, but coming round
    (climb((0, -10, -99), (-700, -700), (-60, -64, -66)), "range WRONG pitch"),             # slower than the original's least step
    (climb((0, -10, -99), (-700, -700), (-74, -70, -66)), "range WRONG pitch"),             # going away from it
    (climb((0, -10, -99), (-700, -700), (-70, -66, -66)), "range turning"),                 # the one pass in which the step turns back
    (climb((0, -10, -99), (-700, -700), (-62, -66, -66)), "range WRONG pitch"),             # it stopped short of it: no turning back
    (climb((0, -10, -99), (-700, -700), (-66, -66, -66)), "range WRONG pitch"),             # it stands for a second pass
    (climb((0, 10, -99), (700, -700), (70, 66, 66)), "range turning"), (climb((0, 10, -99), (700, -700), (62, 66, 66)), "range WRONG pitch")])
def test_a_pitch_is_excused_only_by_the_originals_own_step(text, count):
    assert result(text) == {count: 1}


@pytest.mark.parametrize("text, count", [
    (climb((13, 0, -99), (0, -500), sphere=(-400, -500)), "range asked"),                   # 85 to the side, the sphere is wider than that
    (climb((45, 0, -89), (0, -500), sphere=(-400, -500)), "range WRONG heading"),           # beside it, and he stands still
    (climb((-45, 0, -89), (0, -500), sphere=(-400, -500)), "range WRONG heading"),
    (climb((0, 0, 100), (0, -500), sphere=(-400, -500)), "range WRONG heading"),            # his back to it
    (climb((45, 0, -89), (0, -500), sphere=(-400, -500), yaw=(256, 128, 0)), "range turning"),
    (climb((45, -63, -63), (-1500, -500), (-448,) * 3), "range WRONG heading"),             # at the steepest pitch too
    (climb((45, 0, -89), (0, -500), (-6, -6, 0), sphere=(-400, -500)), "range WRONG heading")])      # the last step of the pitch is no turn of the heading
def test_a_pitch_the_original_asks_for_excuses_no_wrong_heading(text, count):
    assert result(text) == {count: 1}
    with pytest.raises(ValueError, match="WRONG|heading that does not go|none of 1 locked shots hit"):
        judged(text)


def test_a_level_shot_just_over_a_low_target_as_the_real_run_has_it():
    """9+4-pad_run, seed 5, pass 3512 (MJS 261226-052136-3f87a2): level, as the original's step ends for a target on his own floor, 1 over the top of its sphere; exactly its height off, so not `more than`."""
    ball, there = "Q 9 451 -1193 -2201 40 451 -1193 -2201 40", "N 2148200000 9 19 1 451 -1153 -2201 1 451 -1193 -2201 40"

    def run(heading, pitch=0):
        b = heading / hits.UNIT
        way = [round(25600 * w) for w in (-math.sin(b), math.sin(pitch / hits.UNIT), -math.cos(b))]

        def change(passes):
            for n, p in enumerate(passes):
                for i, x in enumerate(p):
                    if x == TARGET:
                        p[i] = there
                    elif x[0] in "QJP":
                        p[i] = (ball if x[0] == "Q" else row(n, x=863, y=-1153, z=-2015, g108=pitch) if x[0] == "P" else
                                f"J 2 {x.split()[2]} 20 {836 + (x.split()[2] == '1') * way[0] // 256} -1257 {-2043 + (x.split()[2] == '1') * way[2] // 256} " + " ".join(map(str, way)))
        return dict(hits.table("9+4-pad_run", hits.read(log(change, mark=(), end=("E 2 5 0",))))[2])
    assert run(749) == {"map asked": 1}
    assert run(749 + 200) == {"map WRONG heading": 1}
    assert run(749, -60) == {"map WRONG pitch": 1}


def test_hits_are_counted_by_place_and_by_his_moving(capsys):
    result(log())
    assert "t hits: far 1/1, same height 1/1, standing 1/1\n" in capsys.readouterr().out

    def near(passes):
        swap("-1000", "-790")(passes)
        passes[2][-1] = row(2, x=5)
    result(log(near, mark=(), end=("E 2 5 0",)))
    assert "t hits: moving 0/1, near 0/1, same height 0/1\n" in capsys.readouterr().out
    result(climb((0, -63, -77), (-1500, -500), (-448,) * 3))
    result(climb((0, 63, -77), (1500, -500), (448,) * 3))
    out = capsys.readouterr().out
    assert "far 0/1, higher 0/1, standing 0/1" in out and "far 0/1, lower 0/1, standing 0/1" in out


def test_a_solid_box_of_the_target_is_a_hit():
    assert result(log(mark=(), end=("O 2 9 514", "E 2 0 1"))) == {"HIT": 1}


@pytest.mark.parametrize("mark, end", [
    ((), ("O 2 7 3", "O 2 9 514", "E 2 0 1")),                      # another solid object came first
    (("B 2 8 514 1",), ("O 2 9 514", "E 2 32767 1"))])              # another object's sphere, a pass earlier
def test_only_the_first_contact_counts(mark, end):
    text = log(mark=mark, end=end)
    assert result(text) == {"other aimed": 1}
    with pytest.raises(ValueError, match="none of 1 locked shots hit the target"):
        judged(text)


def test_a_later_contact_does_not_take_the_hit_away():
    assert result(log(mark=(), end=("O 2 9 514", "O 2 7 3", "E 2 0 1"))) == {"HIT": 1}


OLD_ATTRIBUTION = [        # what the probe did before: each entry alone, from the state before any contact
    ("            Hit_test_queue_tail[0] = PS1_A(Hit_test_queue) + QUEUE_ENTRY * n;", "            memcpy(Hit_test_queue, Hit_test_queue + QUEUE_ENTRY * (n - 1), QUEUE_ENTRY);\n            Hit_test_queue_tail[0] = PS1_A(Hit_test_queue) + QUEUE_ENTRY;"),
    ("word(Hit_test_queue, (int)(QUEUE_ENTRY * (n - 1)))", "word(Hit_test_queue, 0)"), ("!found && n <= entries", "n <= entries")]


@pytest.mark.parametrize("edits, good", [
    ([], True), (OLD_ATTRIBUTION, False),
    ([("            Hit_target_queue_tail[0] = PS1_A(Hit_target_queue) + 4 * turn;\n            __real_Contact_run_queue();\n", "")], False)],
    ids=["as it is", "each entry alone", "without the targets before the shot"])
def test_the_probe_names_the_first_contact_of_the_games_own_queue(tmp_path, edits, good):
    """The game's Contact_run_queue on made-up queues, with two made-up contact tests that move the shot; tests/pc_hits_queue.c keeps the first contact of the real run."""
    import re
    import subprocess
    flags = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-Isrc/pc", "-Isrc/pc/gte", "-Isrc/pc/runtime", "-Itests", "-funsigned-char", "-fno-strict-aliasing", "-fwrapv",
             "-fno-inline", "-ffunction-sections", "-fdata-sections", "-fno-pie", "-O1"]

    def run(*args):
        done = subprocess.run([str(a) for a in args], cwd=ROOT, capture_output=True, text=True)
        assert done.returncode == 0, done.stderr[-3000:]
        return done.stdout
    probe = (ROOT / "tests/pc_hits_live.c").read_text()
    for old, new in edits:
        assert probe.count(old) == 1, old
        probe = probe.replace(old, new)
    (tmp_path / "probe.c").write_text(probe)
    objects = [tmp_path / name for name in ("queue.o", "game.o", "ram.o")]
    for source, obj in zip(("tests/pc_hits_queue.c", "src/main/collide_moji_hud.c", "src/pc/runtime/ps1ram.c"), objects):
        run(*flags, f'-DPROBE="{tmp_path / "probe.c"}"', "-c", source, "-o", obj)
    run("objcopy", "--weaken-symbol=Contact_move_target", "--weaken-symbol=Contact_test_object", objects[1])
    symbols = dict(re.findall(r"^(\w+) = 0x(\w+);", (ROOT / "config/symbols.us.main.txt").read_text(), re.M))
    names = set(re.findall(r" U (\w+)", run("nm", "-u", *objects)))
    at = {n: int(symbols.get(n, n[2:] if re.fullmatch(r"D_800[0-9A-F]{5}", n) else "0"), 16) for n in names}
    aliases = [f"-Wl,--defsym={n}=ps1ram+{a - 0x80000000}" for n, a in sorted(at.items()) if 0x80080000 <= a < 0x80200000]
    run(*flags, "-no-pie", "-Wl,--gc-sections", "-Wl,--wrap=Contact_run_queue", *objects, *aliases, "-o", tmp_path / "queue")
    done = subprocess.run([tmp_path / "queue"], capture_output=True, text=True)
    print(done.stdout[-600:])
    assert done.returncode == (0 if good else 1), done.stderr
    assert ("0 wrong" in done.stdout) == good


def test_one_shot_into_the_ceiling_among_hits_is_refused():
    good, bad = hits.read(log()), hits.read(log(mark=(), end=(), way=(0, -60, -80)))
    later = [(k, {**v, "n": v["n"] + 6} if k == "P" else v) for k, v in bad]
    passes, locked, count = hits.table("t", good + later)
    assert dict(count) == {"HIT": 1, "range WRONG pitch": 1}
    with pytest.raises(ValueError, match="1 of 2 shots with the lock button held left with a pitch"):
        hits.judge("t", passes, locked, count)


def swap(old, new):
    return lambda passes: [p.__setitem__(i, x.replace(old, new)) for p in passes for i, x in enumerate(p)]


@pytest.mark.parametrize("text, says", [
    (log(swap("A 1 0", "A 0 0")), "the lock never followed a target"),
    (log(lambda p: [q.__setitem__(slice(None), [x for x in q if x[0] not in "JQBE"]) for q in p]), "no shot left with the lock on"),
    (log(lambda p: p[2].remove("A 1 0")), "no shot left with the lock on"),                 # fired in the one pass without it
    (log(mark=("U 2",)), "no object explains"),
    (log(mark=()), "an object the log does not name"),                                      # the game says a sphere, no row says whose
    (log(mark=(), end=("E 2 0 1",)), "an object the log does not name"),
    (log(lambda p: p[2].remove(p[2][1])), "without its launch")])
def test_a_run_that_proves_nothing_is_refused(text, says):
    with pytest.raises(ValueError, match=says):
        judged(text)


def test_a_shot_still_in_the_air_at_the_end_is_not_counted():
    def cut(passes):
        del passes[4:]
    with pytest.raises(ValueError, match="no shot left with the lock on"):
        judged(log(cut))


@pytest.mark.parametrize("spoil, says", [
    (lambda t: t.replace("B 2 9 514 1", "B 2 9 514"), "unparsed"), (lambda t: t[:-1], "ends inside a line"),
    (lambda t: "\n".join(x for x in t.split("\n") if not x.startswith("P 2 ")), "missing passes")])
def test_a_damaged_log_is_refused(spoil, says):
    with pytest.raises(ValueError, match=says):
        hits.read(spoil(log()))


def test_the_target_is_the_one_the_stance_followed_not_the_next_one():
    """The game picks anew after the shot has left: object 8 is the target from then on, the shot was at 9."""
    def change(passes):
        for p in passes[2:]:
            p[p.index(TARGET)] = TARGET.replace(" 9 ", " 8 ")
    assert result(log(change)) == {"HIT": 1}
    assert result(log(change, mark=("B 2 8 514 1",))) == {"other aimed": 1}


def own(pitch, way, held=512, lock=False):
    """The same shot out of a stance that stood at the player's own pitch: the lock comes in the pass the shot leaves in, or not at all."""
    def change(passes):
        passes[1][0] = f"A 0 {pitch}"
        passes[2][0] = f"A {int(lock)} {pitch}"
        passes[2][-1] = row(2, held=held)
        for p in passes[3:5]:
            p[0] = "A 0 0"
    return log(change, way=way, mark=(), end=())


UP, NEAR = (0, -60, -80), (0, -2, -99)


@pytest.mark.parametrize("text, count", [
    (own(-419, UP), "nolock range WRONG pitch"), (own(-419, UP, 768), "nolock range WRONG pitch"),     # R2 alone and with L2, a target there, no lock
    (own(-13, NEAR), "nolock range aimed"), (own(0, (30, 0, -95)), "nolock range level"),
    (own(-419, UP, lock=True), "range WRONG pitch"),                                                    # the lock sets out from his own pitch
    (own(0, UP, lock=True), "range turning")])                                                          # it set out level
def test_the_players_own_pitch_with_the_lock_button_held(text, count):
    assert result(text) == {count: 1}
    with pytest.raises(ValueError, match="1 of 1 shots with the lock button held left with a pitch" if "WRONG" in count else "no shot left with the lock on|none of 1|never followed"):
        judged(text)


def test_only_a_mouse_shot_along_the_crosshair_is_the_players_own():
    def count(name, cross, lock=False):
        text = own(-419, UP, lock=lock).replace(row(2, held=512), row(2, held=512, cpitch=cross))
        return dict(hits.table(name, hits.read(text))[2])
    assert count("0+4-mouse_look", -419) == {"nolock range crosshair": 1}
    assert count("0+4-pad_look", -419) == {"nolock range WRONG pitch": 1}            # a controller has no crosshair
    assert count("0+4-mouse_look", -400) == {"nolock range WRONG pitch": 1}          # not where the crosshair is
    assert count("0+4-mouse_look", -419, True) == {"range WRONG pitch": 1}           # the lock is on: the crosshair excuses nothing


def test_only_the_originals_lock_may_set_out_from_a_steered_pitch():
    def count(name, held, lock=True):
        return dict(hits.table(name, hits.read(own(-419, UP, lock=lock).replace(row(1), row(1, held=held))))[2])
    up, down = 0x8210, 0x8240            # R2, the shot's button and the direction, as the log of 6+10-original_run has them (passes 6166 to 6169)
    assert count("6+10-original_run", up) == count("6+10-original_run", down) == {"range turning": 1}
    assert count("6+10-pad_run", up) == {"range WRONG pitch": 1}                         # 2.0's lock sets out level
    assert count("6+10-original_run", 0x8220) == count("6+10-original_run", 0x8280) == {"range WRONG pitch": 1}  # right or left steers no pitch
    assert count("6+10-original_run", 0x8200) == count("6+10-original_run", 0xD200) == {"range WRONG pitch": 1}     # nor do the other buttons
    assert count("6+10-original_run", up, lock=False) == {"nolock range WRONG pitch": 1}  # a target there and no lock
    # come to rest beside the target: steered or not, it is wrong
    still = log(lambda p: (p.insert(1, ["A 0 -419", TARGET, row(1, held=up)]), [p[k].__setitem__(-1, row(k)) for k in range(2, 7)]), way=UP, mark=(), end=())
    assert dict(hits.table("6+10-original_run", hits.read(still))[2]) == {"range WRONG pitch": 1}


def test_the_originals_steered_lock_as_the_real_run_has_it():
    """6+10-original_run, passes 6165 to 6170 (MJS 261226-015514-1b2281): Up in the hold, the pitch grows, a target comes, the shot leaves in the lock's first pass."""
    there = "N 2148135176 32 35 2 -2441 -1152 -3904 1 -2450 -1519 -3913 128"
    ball = "Q 32 -2450 -1519 -3913 128 -2450 -1519 -3913 128"
    him = dict(stage=6, x=-3135, y=-1, z=-4641)
    way = [round(256 * 100 * w) for w in (math.cos(112 / hits.UNIT) * -math.sin(2639 / hits.UNIT), math.sin(112 / hits.UNIT), math.cos(112 / hits.UNIT) * -math.cos(2639 / hits.UNIT))]
    shot = "J 2 {} 20 -3116 -105 -4608 " + " ".join(map(str, way))

    def run(name, held):
        lines = [row(6165, held=0x210, yaw=2638, **him)]
        for n, pitch in zip(range(6166, 6170), (26, 54, 84, 116)):
            lines += [f"A 0 {pitch}", *([there] if n == 6169 else []), row(n, held=held, g108=pitch, yaw=2638, **him)]
        lines += ["A 1 112", shot.format(0), ball, there, row(6170, held=held, g108=112, yaw=2540, **him)]
        lines += ["A 1 104", "E 2 5 0", ball, there, row(6171, held=held, g108=104, yaw=2540, **him)]
        return dict(hits.table(name, hits.read("\n".join(lines) + "\n"))[2])
    assert run("6+10-original_run", 0x8210) == {"map turning": 1}
    assert run("6+10-original_run", 0x8200) == run("6+10-pad_run", 0x8210) == {"map WRONG pitch": 1}


def test_the_originals_next_lock_as_the_real_run_has_it():
    """14+6-original, passes 1928 to 1939 (MJS 261226-033531-302ee4): the target up in the air dies in the hold, the pitch stays, and the next lock, at one on the ground, comes round from it."""
    high, low = "N 2148139016 36 62 1 -6000 -1500 -2400 1 -6000 -1500 -2400 80", "N 2148136136 33 55 1 -6021 -1 -2482 1 -6025 -145 -2480 80"
    ball, gone = "Q 33 -6025 -145 -2480 80 -6025 -145 -2480 80", "N" + " 0" * 12
    a, b = -336 / hits.UNIT, 3328 / hits.UNIT
    way = [round(25600 * w) for w in (math.cos(a) * -math.sin(b), math.sin(a), math.cos(a) * -math.cos(b))]
    shot = "J 2 {} 20 -6345 -105 -2274 " + " ".join(map(str, way))

    def run(name, lost=((0, -448), (0, -448)), rest=False):
        steps = [(1, -448, high), (1, -448, high), (1, -448, gone), *((*x, gone) for x in lost[:-1]), (*lost[-1], low),
                 *((1, y, low) for y in (-444, -436, -424, -408, -388, -364, -336, -336))]
        if rest:
            steps[-3:] = [(1, -336, low)] * 3
        lines = []
        for k, (on, pitch, there) in enumerate(steps):
            last, end = k == len(steps) - 2, k == len(steps) - 1
            lines += [*([] if on is None else [f"A {on} {pitch}"]), *([shot.format(0), ball] if last else ["E 2 5 0"] if end else []), there,
                      row(1928 + k, held=0x8200, g108=pitch, yaw=3412 if rest else 2560 + 128 * k, stage=14, x=-6383, y=-1, z=-2274)]
        return dict(hits.table(name, hits.read("\n".join(lines) + "\n"))[2])
    assert run("14+6-original") == {"map turning": 1}
    assert run("14+6-pad") == run("14+6-mouse") == {"map WRONG pitch": 1}                       # 2.0's lock sets out level
    assert run("14+6-original", ((0, -448), (0, -440))) == {"map WRONG pitch": 1}               # the pitch moved without up or down
    assert run("14+6-original", ((0, -440), (0, -448))) == {"map WRONG pitch": 1}               # and came back: no longer the lock's
    assert run("14+6-original", ((None, -448), (0, -448))) == {"map WRONG pitch": 1}            # the button was let go in between
    assert run("14+6-original", rest=True) == {"map WRONG pitch": 1}                            # come to rest beside the target


def many(pitch, runs=5, held=512, target=False):
    """RUNS times one shot without a lock, the target's row left out."""
    out = []
    for k in range(runs):
        text = own(pitch, (0, -60, -80) if pitch else (0, 0, -100), held)
        if not target:
            text = text.replace(TARGET, "N" + " 0" * 12)
        out += [(kind, {**v, "n": v["n"] + 6 * k} if kind == "P" else v) for kind, v in hits.read(text)]
    return out


def test_without_a_target_every_shot_of_the_hold_must_be_level():
    hits.judge_alone("t", many(0))
    for log_, says in ((many(-419), "5 of 5 shots without a target left"), (many(0, 4), "only 4 shots"), (many(0, held=0), "only 0 shots"),
                       (many(0, target=True), "a target was there"), (many(0) + hits.read(log()), "a target was there")):
        with pytest.raises(ValueError, match=says):
            hits.judge_alone("t", log_)


def test_random_shots_are_hits_only_where_the_game_named_the_target():
    """600 shots in random directions; the game names the target, another object, a solid one, the map or nothing, whatever the direction: only the first is a hit."""
    import random
    rng, seen = random.Random(5), set()
    ends = {"target": dict(), "other": dict(mark=("B 2 8 514 1",)), "solid": dict(mark=(), end=("O 2 7 3", "E 2 0 1")), "map": dict(mark=(), end=("E 2 5 0",)), "range": dict(mark=(), end=())}
    for _ in range(600):
        what = rng.choice(list(ends))
        # a shot that is named with a sphere must be near one: those keep to it, the others go anywhere
        side = 6 if what in ("target", "other") else 100
        way = (rng.randint(-side, side), rng.randint(-side, side), -100)
        try:
            count = result(log(way=way, **ends[what]))
        except ValueError as exc:
            assert "no sphere of that is near it" in str(exc)
            continue
        seen.add(what)
        assert (count == {"HIT": 1}) == (what == "target") and sum(count.values()) == 1, (what, way, count)
    assert seen == set(ends)


def test_a_seed_goes_before_a_random_walk():
    import subprocess
    tool = ROOT / "tools/pc/lock_shots.py"
    for args in (["--seed"], ["--seed", "2"], ["--seed", "two", "--areas", "0/4"], ["--seed", "2", "first"], ["--seed", "2", "--fault"]):
        done = subprocess.run([sys.executable, str(tool), *args], env={"GAME_WORK": "x", "PATH": "/usr/bin:/bin"}, capture_output=True, text=True)
        assert done.returncode == 1 and "--seed N goes before" in done.stderr, args
    assert hits.roam("pad", 1) != hits.roam("pad", 2)


def test_a_raid_nobody_knows_is_refused():
    with pytest.raises(SystemExit, match="no such raid"):
        hits.raids(["downtwon"])


def test_a_shot_without_the_button_is_nobodys():
    assert result(own(-419, UP, held=0)) == {}


@pytest.mark.parametrize("how", ["pad", "mouse"])
def test_the_looks_change_no_step_of_the_walk(how):
    import re
    plain, looks = hits.roam(how, 1), hits.roam(how + "_look", 1)
    found = re.findall(r"\*look:0,(-?\d+) |\*stick:0,(-?\d+) \.\d+ \*stick:0,0 ", looks)
    assert len(found) == 45 and {int(a or b) > 0 for a, b in found} == {True, False}
    assert re.sub(r"\*look:0,-?\d+ |\*stick:0,-?\d+ \.\d+ \*stick:0,0 ", "", looks) == plain


@pytest.mark.parametrize("how", ["pad", "original"])
def test_a_run_holds_a_direction_through_every_hold(how):
    import re
    plain, run = hits.roam(how, 1), hits.roam(how + "_run", 1)
    lock = {"pad": "+2+1", "original": "+2"}[how]
    held = re.findall(r"\+((?:Up|Down|Left|Right)(?:\+(?:Left|Right))?)" + re.escape(lock) + r"(\+A)? ", run)
    assert len(held) == 90 and [d for d, fire in held if fire] == [d for d, fire in held if not fire] and len({d for d, _ in held}) == 6
    assert re.sub(r"\+(?:Up|Down|Left|Right)(?:\+(?:Left|Right))?" + re.escape(lock) + r"(?=[+ ])", lock, run) == plain


def test_a_stage_without_a_place_is_refused(monkeypatch):
    import crosshair_foes as foes
    monkeypatch.setattr(foes, "spawn_places", lambda: ["0/0", "3/0"])
    monkeypatch.setattr(foes, "make_card", lambda place: "card.mcd")
    assert len(hits.areas({0, 3})) == 2 * len(hits.HOW)
    assert len(hits.areas({"3/0"})) == len(hits.HOW)
    for asked, says in (({0, 99}, r"\[99\]"), ({0, "3/7"}, r"\['3/7'\]")):
        with pytest.raises(SystemExit, match="no spawn point of stage " + says):
            hits.areas(asked)


def test_a_place_in_a_chapter_has_a_card_of_that_chapter(monkeypatch):
    import crosshair_foes as foes
    monkeypatch.setattr(foes, "spawn_places", lambda: ["0/0", "3/0", "3/4"])
    monkeypatch.setattr(foes, "make_card", lambda place: place.replace("/", "+") + ".mcd")
    monkeypatch.setattr(hits, "at_chapter", lambda card, chapter: f"{card} in {chapter}")
    got = {n.removesuffix("-pad"): Path(args[1]).name for n, (_, args) in hits.areas({"3:2", "3/4:3", "3/4", 0}).items() if n.endswith("-pad")}
    assert got == {"0+0": "0+0.mcd", "3+0:2": "3+0.mcd in 2", "3+4:2": "3+4.mcd in 2", "3+4:3": "3+4.mcd in 3", "3+4": "3+4.mcd"}
    for asked, says in (({"3:0"}, "a chapter is a number"), ({"3:x"}, "a chapter is a number"), ({"3:"}, "a chapter is a number"), ({"9:2"}, "no spawn point of stage .'9:2'")):
        with pytest.raises(SystemExit, match=says):
            hits.areas(asked)


@pytest.mark.parametrize("asked", [{6}, {"6/15"}, {"6/15", "6/15:1"}])
def test_the_place_of_the_raids_last_scene_has_no_card_of_chapter_0(monkeypatch, asked):
    """That card stops the game in Table_lookup_entry; no save of the game is like it."""
    import crosshair_foes as foes
    monkeypatch.setattr(foes, "spawn_places", lambda: ["6/14", "6/15"])
    monkeypatch.setattr(foes, "make_card", lambda place: place.replace("/", "+") + ".mcd")
    monkeypatch.setattr(hits, "at_chapter", lambda card, chapter: f"{card} in {chapter}")
    got = {n: Path(args[1]).name for n, (_, args) in hits.areas(asked).items() if n.startswith("6+15")}
    assert len(got) == len(hits.HOW) and set(got.values()) == {"6+15.mcd in 1"}


def test_a_chapter_that_is_not_set_is_no_card(tmp_path, monkeypatch):
    """story_card.py itself refuses the card; an earlier card of that name must not stand in for it."""
    monkeypatch.setattr(hits, "ROOT", tmp_path)
    (tmp_path / "tools").symlink_to(ROOT / "tools")
    cards = tmp_path / "build/pc/cards"
    cards.mkdir(parents=True)
    (cards / "a.mcd").write_bytes(b"no card")
    (cards / "a-chapter2.mcd").write_bytes(b"an earlier one")
    with pytest.raises(ValueError, match="(?s)a-chapter2.mcd not made: .*story-card: "):
        hits.at_chapter("a.mcd", "2")
    assert not (cards / "a-chapter2.mcd").exists()


def test_a_game_that_fails_or_leaves_no_log_is_no_run(tmp_path):
    game = tmp_path / "game"
    case = ("- .1", [])
    for text, error in (("exit 3", ValueError), ("exit 0", FileNotFoundError), ('printf "A 1" > "$LIVE_LOG"', ValueError)):
        game.write_text(f"#!/bin/sh\n{text}\n")
        game.chmod(0o755)
        (tmp_path / "x.log").write_text(log())          # one of an earlier run: never read again
        with pytest.raises(error):
            hits.play(game, tmp_path, "x", case)


class Ran:
    """A finished run of the pool: its log, or what it raised."""
    def __init__(self, what):
        self.what = what

    def result(self):
        if isinstance(self.what, Exception):
            raise self.what
        return hits.read(self.what)


NO_LOCK = log(swap("A 1 0", "A 0 0"))
NO_SHOT = log(lambda p: [q.__setitem__(slice(None), [x for x in q if x[0] not in "JQBE"]) for q in p])


@pytest.mark.parametrize("survey", [False, True])
@pytest.mark.parametrize("what, says", [
    (NO_LOCK, "never followed a target"), (NO_SHOT, "no shot left with the lock on"), (ValueError("exit 3"), "FAIL exit 3"), (FileNotFoundError("no log"), "FAIL no log"),
    (hits.subprocess.TimeoutExpired("game", 1500), "timed out")])
def test_one_bad_run_among_good_ones_is_an_error(what, says, survey, capsys):
    assert hits.report(["a", "b"], {"a": Ran(log()), "b": Ran(log())}, survey) is False
    assert hits.report(["a", "b", "c"], {"a": Ran(log()), "b": Ran(what), "c": Ran(log())}, survey) is True
    out = capsys.readouterr().out
    assert says in out and "b PASS" not in out.split("a: ")[-1]


def failing(folder, name, text="exit 1"):
    tool = folder / name
    tool.write_text(f"#!/bin/sh\n{text}\n")
    tool.chmod(0o755)
    return tool


def test_a_build_that_fails_is_no_game(tmp_path, monkeypatch):
    failing(tmp_path, "ninja")
    monkeypatch.setenv("PATH", f"{tmp_path}:/usr/bin:/bin")
    with pytest.raises(RuntimeError, match="does not build"):
        hits.join.make("t")


def test_a_card_that_is_not_saved_is_no_card(tmp_path, monkeypatch):
    import crosshair_foes as foes
    monkeypatch.setattr(foes.base, "BUILD", tmp_path)
    (tmp_path / "cards").mkdir()
    saved = 'echo "pc_game: saved x result 0"'
    for text, good in ((saved, True), (saved + "; exit 1", False), ('echo "pc_game: saved x result 1"', False), ("true", False)):
        monkeypatch.setattr(foes.base, "GAME", [str(failing(tmp_path, "game", text))])
        if good:
            assert foes.make_card("0@1,0,0,0,0") == "foes0@1,0,0,0,0.mcd"
        else:
            with pytest.raises(ValueError, match="not saved"):
                foes.make_card("0@1,0,0,0,0")


def test_a_release_checker_that_fails_makes_no_card(tmp_path, monkeypatch):
    monkeypatch.chdir(ROOT)
    sys.path.insert(0, str(ROOT / "tests"))
    import scheme_game
    monkeypatch.setattr(scheme_game.sys, "executable", str(failing(tmp_path, "python")))
    with pytest.raises(hits.subprocess.CalledProcessError):
        scheme_game.chain_cards(tmp_path, "card-attack")
