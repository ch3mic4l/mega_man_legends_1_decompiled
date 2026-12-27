"""The judge of tools/pc/turn_aim.py on logs made up here: what it must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import lock_aim as lock
import turn_aim as turn

FIRST, LAST = 5, 12        # the quick turn: eight steps of -0x80, from an offset of 0x400 to none


def play(new, looks=None, change=None, passes=60, lock_at=(), raw=False):
    """By hand: he stands at 100, steps left (the game adds 0x400), turns back over eight passes to 100 again, less what the offset takes; `looks`: pass -> look."""
    out, yaw = [], 100
    for n in range(passes):
        look = (looks or {}).get(n, 0) if new else 0
        before, yaw = yaw, yaw + look & 0xFFF
        lines = ["H 0", f"Y {look} {before} {yaw}"]
        off = 0
        if n == FIRST - 1:
            yaw, off = yaw + 0x400 & 0xFFF, 0x400
        elif FIRST <= n <= LAST:
            yaw, off = yaw - 0x80 & 0xFFF, 0x400 - 0x80 * (n - FIRST + 1)
        if n in lock_at:
            lines.append("A 1 0")
            yaw = 900
        row = dict.fromkeys(lock.FIELDS, 0) | dict(n=n, main=3, kind=1, on=int(new), yaw=yaw, cyaw=yaw, off=off, act=5 if FIRST <= n <= LAST else 0, vx=0, vz=-4096)
        lines.append(row)
        out.append(lines)
    # the view stands behind him
    for lines in out:
        import math
        a = lines[-1]["yaw"] * math.tau / 4096
        lines[-1] |= dict(vx=round(-4096 * math.sin(a)), vz=round(-4096 * math.cos(a)))
    if change:
        change(out)
    text = "\n".join(x if isinstance(x, str) else "P " + " ".join(str(x[k]) for k in lock.FIELDS) for lines in out for x in lines) + "\n"
    return lock.read(text) if raw else turn.passes(lock.read(text))


def test_the_same_turn_passes_and_is_counted():
    found = turn.same_turns("x", play(True), play(False))
    assert found == {"raw": 0, "cut": 0, "turns": [(FIRST, LAST, "left", 1124, 100)], "looks": 0, "in_turn": 0, "locked": 0}


def test_looks_before_in_and_after_the_turn_stay():
    found = turn.same_turns("x", play(True, {2: 50, 7: -300, 20: 4000}), play(False))
    assert (found["looks"], found["in_turn"]) == (3, 1)


def from_pass(first, **change):
    def spoil(out):
        for lines in out[first:]:
            if "yaw" in change:       # a heading that is kept: the hook of the next pass sees it too
                shift = change["yaw"]
                look, before, after = map(int, lines[1].split()[1:])
                lines[1] = f"Y {look} {before + (shift if lines is not out[first] else 0) & 0xFFF} {after + (shift if lines is not out[first] else 0) & 0xFFF}"
                lines[-1] |= {k: lines[-1][k] + shift & 0xFFF for k in ("yaw", "cyaw")}
            else:
                lines[-1] |= change
    return spoil


@pytest.mark.parametrize("change, says", [
    (from_pass(LAST + 1, yaw=0x400), r"pass 13 .*heading 1124, the original's 100"),       # back to where he was before the turn
    (from_pass(20, x=1), "pass 20 .*x 1, the original's 0"), (from_pass(20, off=4), "off 4"), (from_pass(20, act=1), "act 1"),
    (from_pass(20, campitch=3), "campitch 3"), (from_pass(20, vx=4096, vz=0), "vx 4096")])
def test_a_run_unlike_the_original_is_refused(change, says):
    with pytest.raises(ValueError, match=says):
        turn.same_turns("x", play(True, change=change), play(False))


def test_a_look_that_is_lost_or_taken_back_is_refused():
    looks = {7: 200}

    def lost(out):      # the hook leaves the look out of his heading
        out[7][1] = out[7][1].replace("Y 200", "Y 0")
    mine = play(True, looks, lambda out: None)
    assert turn.same_turns("x", mine, play(False))
    with pytest.raises(ValueError, match="pass 7: the look is 0, the heading went"):
        play(True, looks, lost)
    with pytest.raises(ValueError, match="heading .* and looks of 200"):
        turn.same_turns("x", play(True, looks, from_pass(30, yaw=-200)), play(False))


def test_the_view_must_come_to_rest_behind_him():
    def beside(out):
        for lines in out[40:]:
            lines[-1] |= dict(vx=0, vz=4096)
    with pytest.raises(ValueError, match="at rest the view is"):
        turn.same_turns("x", play(True, {2: 50}, beside), play(False))


@pytest.mark.parametrize("line, says", [
    ("Y 0 100 90", "the look is 0, the heading went from 100 to 90"), ("Y 0 100 4196", "went from 100 to 4196"),       # rewritten without a look, one direction or not
    ("Y 5 100 104", "the look is 5"), ("Y 0 90 90", "heading 100 became 90 before the pad was read")])
def test_the_hook_changes_the_heading_by_the_look_alone(line, says):
    def change(out):
        out[2][1] = line
    with pytest.raises(ValueError, match=says):
        play(True, change=change)


def test_the_crosshair_has_his_heading():
    def change(out):
        out[2][-1]["cyaw"] = 99
    with pytest.raises(ValueError, match="crosshair's heading is 99, his 100"):
        play(True, change=change)


def test_the_lock_sets_the_heading_and_must_be_the_originals():
    held = range(20, 25)
    turn.same_turns("x", play(True, lock_at=held), play(False, lock_at=held))
    turn.same_turns("x", play(True, {2: 50, 30: 7}, lock_at=held), play(False, lock_at=held))
    with pytest.raises(ValueError, match="locked True, the original False"):
        turn.same_turns("x", play(True, lock_at=held), play(False))
    with pytest.raises(ValueError, match="pass 40 .*and looks of 57"):      # the looks count anew from the lock's last pass
        turn.same_turns("x", play(True, {2: 50, 30: 57}, from_pass(40, yaw=-57), lock_at=held), play(False, lock_at=held))


def test_a_run_that_shows_nothing_is_refused():
    with pytest.raises(ValueError, match="60 against 59"):
        turn.same_turns("x", play(True), play(False, passes=59))
    for mine, original in [(play(False), play(False)), (play(True, passes=30), play(False, passes=30))]:
        with pytest.raises(ValueError, match="proves nothing"):
            turn.same_turns("x", mine, original)
    with pytest.raises(ValueError, match="2.0 is on in the original"):
        turn.same_turns("x", play(True), play(True))
    turned = {"raw": 0, "cut": 0, "turns": [], "looks": 0, "in_turn": 0, "locked": 0}
    p = dict(act=0, on=1, placed=False, scene=0, main=3, pad=0)
    for name in turn.NEED:
        assert not turn.NEED[name](turned, [p])


def walk(way=None, later=0, far=40, off=0xC00, last=0x380):
    """A quick turn to the right from 0, `last` its last pass's heading and 0x400 the next one's, 70 passes of rest, then 10 with Up along `way` (none: ahead)."""
    import math
    yaw, x, z, rows = 0, 0, 0, []
    for n in range(100):
        act = 5 if 5 <= n <= 12 else 1 if 85 <= n < 95 else 0
        yaw = last if n == 12 else 0x400 if n > 12 else 0
        if n >= 60:
            yaw = 0x400 + later
        if act == 1:
            a = (yaw if way is None else way) * math.tau / 4096
            x, z = x - round(far * math.sin(a)), z - round(far * math.cos(a))
        rows.append(dict(n=n, act=act, yaw=yaw, off=off if n >= 4 else 0, x=x, z=z, pad=turn.UP if act == 1 else 0))
    return rows


def test_he_must_walk_where_the_turn_left_him_looking():
    assert turn.walks(walk()) == [(0, 0x400, 0x400, 0x400, 360)] and turn.ahead("x", walk()) == 1
    assert turn.walks(walk()[:80]) == [None] and turn.ahead("x", walk()[:80]) == 0      # no walk; compare() wants twelve
    assert turn.ahead("x", walk(far=3)) == 1        # 27 units: a wall ended it, the way still shows; 18 (below) are none
    assert turn.walks(walk(off=0)) == [None]        # no side the turn has
    for wrong in (walk(way=0), walk(way=0xC00), walk(later=0x100), walk(later=0xC00), walk(later=-0x80), walk(far=2), walk(off=0x400), walk(off=0x800)):
        with pytest.raises(ValueError, match="turned from 0, asked for"):
            turn.ahead("x", wrong)


def test_the_turns_button_on_the_mouse_is_a_key_in_the_original():
    text = turn.walking("mouse")
    new, old = turn.script(text, True, False).split(), turn.script(text, False, False).split()
    assert len(new) == len(old) and new.count("*mb:4:1") == new.count("*mb:4:0") == turn.WALKS == sum(w.endswith("+X") for w in old)


def test_the_stick_holds_the_way_through_the_turn_and_is_let_go():
    words = turn.walking("stick").split()
    assert sum(w.startswith("*left:") for w in words) == 6 * turn.WALKS and words.count("*left:0,0") == 3 * turn.WALKS
    assert words.count("+X") == words.count("-") == turn.WALKS


def test_he_is_let_go_before_each_walk():
    for by in ("keys", "mouse", "stick"):
        words = turn.walking(by).split()
        assert words.count("*pin") == words.count("*pin:0") == turn.WALKS and words.index("*pin:0") > words.index("*pin"), by


def test_a_turn_cut_off_and_a_heading_below_0_are_counted():
    def spoil(out):
        for lines in out[8:20]:        # the pad is taken from him in the turn
            lines[:] = lines[-1:]
            lines[0] |= out[7][-1] | {"n": lines[0]["n"]}
    rows = play(True, change=spoil, passes=20) + play(True)[20:]
    assert turn.away(rows) == [(7, 20, 740, 100, True)]
    assert turn.away(play(True)) == []

    def below(out):
        out[2][1] = "Y 0 -3996 -3996"
    assert [p["n"] for p in play(True, change=below) if p["raw"]] == [2]


def test_the_two_schemes_press_the_same_but_for_the_lock_button_and_the_keys():
    text = "+Left .3 +Left+X .2 +LOCK .4 +LOCK+1 .2 - *scheme"
    assert turn.script(text, False, True) == "+Left .3 +Left+X .2 +2 .4 +2+1 .2 - *scheme:0"
    assert turn.script(text, True, True) == "+Left .3 +Left+X .2 +2 .4 +2+1 .2 - *scheme:1"
    assert turn.script(text, True, False) == "+A .3 +A+Left_Shift .2 +2+Q .4 +2+Q .2 - *scheme:1"
    assert [turn.script("menu~Return play~Z,Up", *how) for how in ((True, False), (True, True), (False, False))] == [
        "menu~Return play~Space,W", "menu~Return play~Z,Up", "menu~Return play~Z,Up"]


def test_every_script_fits_the_player():
    for text in [case[0] for case in turn.CASES.values()] + [turn.dice_case(n)[0] for n in range(20)]:
        for new in (True, False):
            words = turn.script(text, new, "*pad" in text).split()
            assert len(words) < 1200 and all(word.count("+") <= 4 and len(word) < 64 for word in words)


def test_the_lock_let_go_in_a_turn_is_counted():
    rows = [dict(act=a, pad=p) for a, p in [(0, 0x200), (0, 0), (5, 0x300), (5, 0), (5, 0x200), (0, 0)]]
    assert turn.let_go(rows) == 1


@pytest.fixture
def played(tmp_path, monkeypatch):
    """turn_aim.py as its callers start it, with a program made up here in the game's place: its exit status and the log it leaves."""
    def go(body, *args):
        game = tmp_path / "game"
        game.write_text("#!/bin/sh\n" + body + "\n")
        game.chmod(0o755)
        monkeypatch.setenv("GAME_WORK", "x")
        monkeypatch.setattr(turn, "ROOT", tmp_path)
        monkeypatch.setattr(turn.join, "build", lambda *a: game)
        monkeypatch.setattr(turn, "CASES", {"quick_pad": ("*pad", [], True, True)})
        return turn.main(list(args))
    return go


@pytest.mark.parametrize("body, says", [("exit 3", "exit 3"), ('echo "P 1" > "$LIVE_LOG"', "unparsed"), ('printf "H 0" > "$LIVE_LOG"', "ends inside a line"),
                                        ('echo "H 0" > "$LIVE_LOG"', "no pass")])
def test_a_game_that_fails_or_leaves_half_a_log_is_a_failure(played, capsys, body, says):
    assert played(body, "quick_pad") == 1
    assert "quick_pad FAIL" in (said := capsys.readouterr().out) and says in said


def test_no_log_and_an_unknown_case_stop_the_tool(played):
    with pytest.raises(FileNotFoundError):
        played("exit 0", "quick_pad")
    with pytest.raises(KeyError):
        played("exit 0", "quick")
    with pytest.raises(SystemExit):
        played("exit 0")


def test_a_program_that_does_not_build_stops_the_faults(monkeypatch):
    monkeypatch.setattr(turn.join.subprocess, "run", lambda *a, **k: turn.join.subprocess.CompletedProcess(a, 1, "no", ""))
    with pytest.raises(RuntimeError, match="does not build"):
        turn.join.make("x")


def test_every_fault_has_its_site():
    source = (ROOT / lock.AIM).read_text()
    for name, (case, edits) in turn.FAULTS.items():
        assert case in turn.CASES, name
        for site, _ in edits:
            assert source.count(site) == 1, name


def test_fight_rejects_missing_pairs_and_wrong_shots(played, capsys, monkeypatch):
    monkeypatch.setattr(lock, "DEATH", [])
    monkeypatch.setattr(turn.join, "route", lambda *args: [])
    assert played("exit 3", "--fight", "173") == 1
    failures = capsys.readouterr().out.splitlines()
    assert sum("exit 3" in line for line in failures) == 58
    with pytest.raises(ValueError, match="incomplete turns"):
        turn.check_fight("empty", 1, (True,), play(True, raw=True), play(False, raw=True))
    with pytest.raises(ValueError, match="shot record"):
        turn.check_fight("wrong", 1, (True,), play(True, raw=True) + [("T", (0,129,0,0,0,0,1,0,0))],
                         play(False, raw=True) + [("T", (0,129,0,0,0,0,-1,0,0))])


def test_fight_settings():
    p = ("P", {"n": 11000})
    good = [[p, ("O", [11001] + [value] * 8)] for value in (1, 0)]
    turn.fight_options("keys", 0, False, *good)
    for side, (_, o) in enumerate(good):
        faults = [[p], [p, o, o], [o, p], [("P", {"n": 10999}), o]]
        for column in range(9):
            row = o[1].copy()
            row[column] ^= 1
            faults.append([p, ("O", row)])
        for fault in faults:
            logs = good.copy()
            logs[side] = fault
            with pytest.raises(ValueError, match="wrong fight settings|settings out of order"):
                turn.fight_options("keys", 0, False, *logs)


def test_buster_transition():
    logs = [[("P", dict(n=11006+i, act=act, fire=128 if new or not i else 0))
             for i, act in enumerate((0, 2, 2))] for new in (True, False)]
    assert turn.buster_transition("keys", *logs) == logs[1]
    for log in logs:
        for _, p in log:
            for key in ("n", "act", "fire"):
                p[key] ^= 1
                with pytest.raises(ValueError, match="wrong buster transition"):
                    turn.buster_transition("keys", *logs)
                p[key] ^= 1


def test_boss_shoulder_and_look_scripts():
    for direction in (-1, 1):
        for pad, both, button in [(True, False, "+2"), (True, True, "+2+1"), (False, False, "*right:1")]:
            words = turn.encounter(9950, pad, True, direction, both=both).split()
            assert button in words
            if pad:
                assert button + "+A" in words
            moves = [i for i, word in enumerate(words) if word.endswith(f",{direction * (16000 if pad else 30)}")]
            first, middle, last = moves
            assert first < words.index(button) < middle < words.index("-" if pad else "*right:0") < last
            assert turn.encounter(9950, pad, False, direction, both=both).split().count("+2") == 2


def test_level_only_after_loss():
    held = dict(held=512, act=14, own=0, read=True, target=0)
    old = [dict(held, n=i, locked=i in (0, 3), g108=-239) for i in range(5)]
    new = [dict(p, g108=p["g108"] if p["locked"] else 0) for p in old]
    for log in (old, new):
        log[2]["target"] = log[3]["target"] = 42
    assert turn.level_after_loss(new, old) == [1, 2]
    for side in (new, old):
        for i, change in [(0, dict(target=42)), (0, dict(locked=False)), (1, dict(locked=True)),
                          (1, dict(held=0)), (1, dict(read=False)), (1, dict(act=0)), (1, dict(g108=-1))]:
            with pytest.MonkeyPatch.context() as patch:
                for key, value in change.items():
                    patch.setitem(side[i], key, value)
                assert 1 not in turn.level_after_loss(new, old)
    with pytest.raises(ValueError):
        turn.level_after_loss(new, old[:-1])
    with pytest.raises(ValueError, match="misaligned"):
        turn.level_after_loss(new, old[::-1])
