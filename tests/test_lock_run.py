"""The judges of tools/pc/lock_run.py on logs made up here: what each must accept, and each fault it must refuse. Needs neither the game nor the disc."""
import math
from pathlib import Path
import re
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import lock_aim  # noqa: E402
import lock_run as run  # noqa: E402

R2, UP, DOWN, LEFT, RIGHT = lock_aim.R2, run.UP, run.DOWN, run.LEFT, run.RIGHT
UNIT = 4096 / math.tau
ROUND = (UP, LEFT, DOWN, RIGHT, UP | LEFT, UP | RIGHT, DOWN | LEFT)
STEP = {UP: (0, -32), DOWN: (0, 32), LEFT: (-32, 0), RIGHT: (32, 0)}


def play(count=300, lock=R2, change=None, target=7):
    """By hand: he runs in each of seven directions in turn, the lock's stance a pass after each 40, and the view is behind him. Rows as dicts first, so a test can spoil one."""
    rows, x, z = [], 0, 0
    for n in range(count):
        stand = n % 40 == 39
        held = lock if stand else lock | ROUND[n // 40 % len(ROUND)]
        for bit, (dx, dz) in STEP.items():
            if held & bit:
                x, z = x + dx, z + dz
        p = dict.fromkeys(lock_aim.FIELDS, 0) | dict(n=n, main=3, kind=1, on=1, held=held, act=(run.STANCE if lock else 0) if stand else 1 if n // 40 % len(ROUND) == 2 else 2, x=x, z=z, yaw=n % 4096, cyaw=n % 4096,
                                                     target=target if lock else 0, tx=x - round(600 * math.sin(n / UNIT)), tz=z - round(600 * math.cos(n / UNIT)))
        c = dict.fromkeys(run.CAMERA, 0) | dict(state=3, distance=900, ticks=-1, hx=x, hz=z, heading=(n + 2048) % 4096, x=x, z=z, fx=x * 65536, fz=z * 65536, anim=9 if stand else 4, frame=n % 24, yaw=n % 4096)
        rows.append({"L": [n, n % 4096], "C": c, "P": p})
    if change:
        change(rows)
    return rows


def text(rows):
    out = []
    for r in rows:
        if r["P"]["held"] & R2 and r["P"]["target"]:
            out.append("A 1 0")
        out += ["H 0"] * r.get("H", 0) + ["L %d %d" % tuple(r["L"])]
        out += ["C " + " ".join(str(r["C"][k]) for k in run.CAMERA)] if r["C"] else []
        out += ["P " + " ".join(str(r["P"][k]) for k in lock_aim.FIELDS)]
    return "\n".join(out) + "\n"


def log(**how):
    return run.read(text(play(**how)))


def put(n, part, **values):
    return lambda rows: rows[n][part].update(values)


def test_the_same_steps_are_accepted():
    said = run.same_steps("t", log(), log(lock=0))
    assert said.startswith("t PASS: 300 passes the same, 293 of them moving with the lock button held in 7 directions (") and "), 39 walking, 300 with a target" in said
    one, two = re.search(r"\((\S+) units a pass, (\S+) without it\)", said).groups()
    # by hand: four of the seven directions step 32, three step 32 on both axes; the very first pass has no step to measure
    assert one == two and 32 < float(one) < 32 * math.sqrt(2)


@pytest.mark.parametrize("side", ["lock", "free"])
@pytest.mark.parametrize("change, says", [
    (put(50, "P", x=1), "pass 50: with the lock"), (put(50, "C", fx=1), "pass 50: with the lock"), (put(50, "P", act=1), "pass 50: with the lock"),
    (put(50, "C", frame=99), "pass 50: with the lock"), (put(50, "P", held=UP), "pass 50: the presses differ"), (lambda rows: rows.pop(), "are not the same ones"), (lambda rows: rows.pop(50), "missing passes")])
def test_another_step_is_refused(side, change, says):
    with pytest.raises(ValueError, match=says):
        run.same_steps("t", log(change=change if side == "lock" else None), log(lock=0, change=change if side == "free" else None))


def test_the_picture_of_the_stance_may_be_another_one_than_standing():
    run.same_steps("t", log(change=put(39, "C", anim=77, frame=3)), log(lock=0))


def test_two_runs_with_the_button_or_with_few_steps_prove_nothing():
    with pytest.raises(ValueError, match="held at pass 0 of the run without it"):
        run.same_steps("t", log(), log())
    with pytest.raises(ValueError, match="too few"):
        run.same_steps("t", log(count=100), log(count=100, lock=0))
    def running(rows):
        for row in rows:
            row["P"]["act"] = row["P"]["act"] and max(2, row["P"]["act"])
    with pytest.raises(ValueError, match="0 walking: too few"):
        run.same_steps("t", log(change=running), log(lock=0, change=running))
    with pytest.raises(ValueError, match="0 passes moving with the lock held"):
        run.same_steps("t", log(lock=0), log(lock=0))


def rooted(passes):
    def change(rows):
        for r in rows[50:50 + passes]:
            r["P"]["act"] = run.STANCE
    return change


def test_a_fight():
    assert "0 against something" in run.not_stuck("t", log())
    run.not_stuck("t", log(change=rooted(run.ROOT_PASSES)))
    for how, says in [(dict(change=rooted(run.ROOT_PASSES + 1)), "a direction held for 4 passes with the lock and he stands"), (dict(count=150), "too few to say anything"),
                      (dict(target=0), "0 with a target"), (dict(change=put(50, "C", fx=10 ** 8)), "a step of")]:
        with pytest.raises(ValueError, match=says):
            run.not_stuck("t", log(**how))

    def stays(rows):
        for r in rows[-60:]:
            r["C"].update(fx=0, fz=0)
    with pytest.raises(ValueError, match="a step of|at the end he moves 0 units"):
        run.not_stuck("t", log(change=stays))


def test_after_a_quick_turn_he_stands_until_the_direction_is_pressed_anew():
    def turned(way=LEFT, after=LEFT, act=0, turn=5):
        def change(rows):
            for n, r in enumerate(rows[50:70]):
                r["P"].update(act=turn if n < 8 else act, held=R2 | (way if n < 8 else after))
        return change
    assert "12 standing after a quick turn" in run.not_stuck("t", log(change=turned()))
    # another direction, two at once, the stance, and no quick turn before it: each is a fault as ever
    for how in (dict(after=RIGHT), dict(way=LEFT | UP, after=LEFT | UP), dict(act=run.STANCE), dict(turn=2)):
        with pytest.raises(ValueError, match="a direction held for 4 passes with the lock and he stands"):
            run.not_stuck("t", log(change=turned(**how)))


def test_left_and_right_together_step_on_the_spot():
    def both(act, held=LEFT | RIGHT, **place):
        def change(rows):
            lock = rows[0]["P"]["held"] & R2
            for n, r in enumerate(rows[39:40]):
                r["P"].update(act=act, held=held | lock, **place)
        return change
    run.same_steps("t", log(change=both(run.STANCE)), log(lock=0, change=both(6)))
    for one, two in [(both(run.STANCE), both(2)), (both(run.STANCE, LEFT), both(6, LEFT)), (both(run.STANCE), both(6, x=1)), (both(run.STANCE, LEFT | RIGHT | UP), both(6, LEFT | RIGHT | UP))]:
        with pytest.raises(ValueError, match="pass 39: with the lock"):
            run.same_steps("t", log(change=one), log(lock=0, change=two))


def menu_out_of(rows, at=100, count=20, **how):
    """START is up for some passes; the game reads no pad for him there and the camera's step does not run."""
    for r in rows[at:at + count]:
        r["P"].update(main=4, **how)
        r["C"] = None


def situation(change, spoil=None, walk=40):
    """A locked play with CHANGE in it; the button is up in the last WALK passes."""
    def both(rows):
        for r in rows[-walk:] if walk else []:
            r["P"].update(held=r["P"]["held"] & ~R2, act=2)
            r["C"]["state"] = 0
        change(rows)
        if spoil:
            spoil(rows)
    return run.read(text([{**r, "H": r["P"]["main"] == 3} for r in play(change=both)]))


def test_a_situation_out_of_a_locked_run():
    assert run.through("start", situation(lambda rows: (menu_out_of(rows), menu_out_of(rows, 150)))).startswith("start PASS: 2 of 2 times out of a run in the lock")
    twice = lambda rows: (menu_out_of(rows), menu_out_of(rows, 150))  # noqa: E731

    def stood(rows):
        for r in rows[90:100]:
            r["P"]["act"] = run.STANCE

    def view_stays(rows):
        for r in rows[-20:]:
            r["C"]["state"] = 3

    def no_more(rows):
        for r in rows[170:]:
            r["P"]["act"] = run.STANCE if r["P"]["held"] & R2 else 2

    def stays(rows):
        for r in rows[-40:]:
            r["C"].update(fx=0, fz=0)
    for change, spoil, says in [(menu_out_of, None, "it began 1 times, 1 of them"), (lambda rows: None, None, "it began 0 times"), (twice, stood, "it began 2 times, 1 of them"),
                                (twice, view_stays, "the button is up and the lock's view stays"), (twice, no_more, "after it he runs locked on in 0 passes only"), (twice, stays, "at the end he walks 0 units")]:
        with pytest.raises(ValueError, match=says):
            run.through("start", situation(change, spoil))


def test_a_special_weapon_stops_him():
    def fires(still):
        def change(rows):
            for r in rows[41:61]:
                r["P"]["fire"] = 0x40
                if still:
                    r["C"].update(fx=rows[41]["C"]["fx"], fz=rows[41]["C"]["fz"])
        return change
    stands, lunges = situation(fires(True)), situation(fires(False))
    assert run.planted("t", stands, stands) == "16 passes of the weapon stood, 0 units the most it pushes him"
    assert "32 units the most" in run.planted("t", lunges, lunges)      # the weapon itself moves him so far
    with pytest.raises(ValueError, match="he moves 32 units in pass 5 of the weapon's action"):
        run.planted("t", lunges, stands)
    with pytest.raises(ValueError, match="0 passes of the weapon with"):
        run.planted("t", situation(lambda rows: None), stands)
    with pytest.raises(ValueError, match="nothing to compare with"):
        run.planted("t", stands, situation(lambda rows: None))


def test_the_kick_stops_him():
    def kicks(still, bit=0x80):
        def change(rows):
            for r in rows[41:61]:
                r["P"]["fire"] = bit
                if still:
                    r["C"].update(fx=rows[41]["C"]["fx"], fz=rows[41]["C"]["fz"])
        return change
    stands = situation(kicks(True))
    assert run.planted("t", stands, stands, 0x80).startswith("16 passes of the weapon stood, 0 units")
    with pytest.raises(ValueError, match="he moves 32 units in pass 5"):
        run.planted("t", situation(kicks(False)), stands, 0x80)
    with pytest.raises(ValueError, match="0 passes of the weapon with"):       # a special weapon is no kick
        run.planted("t", situation(kicks(True, 0x40)), stands, 0x80)
    assert "*unarmed" in run.kick() and "+A" in run.kick() and "+Right" not in run.kick("")


def test_he_does_not_run_in_the_picture_of_standing():
    for judge in (run.not_stuck, lambda name, rows: run.slides(name, run.every(rows))):
        judge("t", log())
        judge("t", log(change=lambda rows: (rows[50]["P"].update(act=run.STANCE), rows[50]["C"].update(anim=0))))       # he stands
        with pytest.raises(ValueError, match="pass 50: he runs in the picture of standing"):
            judge("t", log(change=put(50, "C", anim=0)))
    with pytest.raises(ValueError, match="pass 130: he runs in the picture of standing"):
        run.through("start", situation(lambda rows: (menu_out_of(rows), menu_out_of(rows, 150), rows[130]["C"].update(anim=0))))
    # what the game does without the lock in the same pass is its own, and no other pass is
    slid = situation(lambda rows: (menu_out_of(rows), menu_out_of(rows, 150), rows[130]["C"].update(anim=0)))
    run.through("start", slid, {130})
    with pytest.raises(ValueError, match="pass 130: he runs in the picture of standing"):
        run.through("start", slid, {129, 131})


def test_a_play_two_faults_share_runs_once(monkeypatch, tmp_path):
    """Two at once wrote one log: "the log ends inside a line" (MJS 270101-171835-4f925a)."""
    played = []
    fault = ((run.RUN, "", ""), "--through", "weapon2", "refused")
    monkeypatch.setattr(run, "FAULTS", {"one": fault, "two": fault})
    monkeypatch.setattr(run, "program", lambda folder: folder.name)
    monkeypatch.setattr(run, "work", lambda mode, names, here, pool, game: played.append((mode, *names, here)) or {names[0]: pool.submit(str)})
    with run.ThreadPoolExecutor(1) as pool, pytest.raises(SystemExit, match="sites in"):       # the empty text has more than one site: it stops after the good plays
        run.faults(tmp_path, pool)
    assert played == [("--through", "weapon2", tmp_path / "none" / "--through-weapon2")]


def test_left_with_right_is_no_direction():
    assert not run.asked(LEFT | RIGHT) and run.asked(LEFT | RIGHT | UP) and run.asked(LEFT) and not run.asked(R2)


def flip(rows, n=50, by=40):
    """He and the view look BY further for one pass, and the target is there."""
    r = rows[n]
    yaw = r["P"]["yaw"] + by
    r["P"].update(yaw=yaw, cyaw=yaw, tx=r["P"]["x"] - round(600 * math.sin(yaw / UNIT)), tz=r["P"]["z"] - round(600 * math.cos(yaw / UNIT)))
    r["C"]["heading"] = (yaw + 2048) % 4096


def jump(rows, far=0):
    """Passes 60 to 69 are a jump: its own heading, no lock in it; the view goes with him, or stays FAR behind in pass 65."""
    for r in rows[60:70]:
        r["P"].update(act=7, cyaw=1)
    rows[65]["C"]["hx"] += far


def test_the_view_stays_on_him_in_a_jump():
    assert run.steady("t", log(change=jump)).endswith(", 10 in a jump") and run.steady("t", log()).endswith(", 0 in a jump")
    with pytest.raises(ValueError, match="pass 65: the view is at"):
        run.steady("t", log(change=lambda rows: jump(rows, 9)))
    with pytest.raises(ValueError, match="10 in a jump: too few"):
        run.steady("t", log(change=jump), 11)


def test_the_crosshair_is_level_in_the_pass_a_jump_ends_in():
    def aimed(rows, **landing):
        jump(rows)
        for r in rows:
            r["P"].update(g108=-131, cpitch=-131)
        rows[70]["P"].update({"cpitch": 0, **landing})
    run.steady("t", log(change=aimed))
    for n, change in [(71, lambda rows: (aimed(rows), rows[71]["P"].update(cpitch=0))), (70, lambda rows: aimed(rows, cyaw=3)), (70, lambda rows: aimed(rows, cpitch=-5)),
                      (70, lambda rows: rows[70]["P"].update(g108=-131))]:       # no jump before it
        with pytest.raises(ValueError, match=f"pass {n}: the crosshair is at"):
            run.steady("t", log(change=change))


def test_a_side_step_on_the_spot_is_let_end():
    words = " ".join(run.walk(seed, False) for seed in range(1, 30)).split()
    at = [i for i, w in enumerate(words) if w.startswith("+Left+Right+X")]
    assert len(at) > 20 and all(words[i + 2:i + 5] == ["*left:0,0", "-", ".2"] for i in at)


def test_a_steady_view():
    assert "turned the other way 0 times" in run.steady("t", log())
    assert "turned the other way 2 times" in run.steady("t", log(change=lambda rows: flip(rows, 40, 30)))      # the keys are others since pass 39: there and back

    def bend(rows):     # the same turn back as a refused one below, but in that pass his step is another one: a wall
        for r in rows[51:]:
            for part, keys in (("P", ("x", "tx")), ("C", ("hx", "x"))):
                for k in keys:
                    r[part][k] += 20
            r["C"]["fx"] += 20 * 65536
        flip(rows)
    assert "turned the other way 2 times" in run.steady("t", log(change=bend))
    for how, says in [(dict(change=put(50, "C", distance=901)), "the view's distance goes from 900 to 901"), (dict(count=100), "too few"), (dict(lock=0), "0 passes in the lock"),
                      (dict(change=flip), "two passes on end"),
                      (dict(change=put(50, "P", tx=10 ** 5)), "beside his heading and he turns"), (dict(change=put(50, "C", hx=10 ** 5)), "the view is at"), (dict(change=put(50, "C", heading=1)), "the view is at"),
                      (dict(change=put(50, "P", cpitch=1)), "the crosshair is at 1, 50 and the lock at 0, 50"), (dict(change=put(50, "P", cyaw=1)), "the crosshair is at 0, 1")]:
        with pytest.raises(ValueError, match=says):
            run.steady("t", log(**how))


@pytest.mark.parametrize("spoil, says", [
    (lambda t: "", "no pass|ends inside"), (lambda t: t[:-9], "ends inside"), (lambda t: t.replace("\nC ", "\nC x ", 1), "unparsed"), (lambda t: "\n".join(x for x in t.split("\n") if not x.startswith("C")), "has no C row"),
    (lambda t: t.replace("\nP 3 ", "\n" + t.split("\n")[2] + "\nP 3 ", 1).replace("L 3 3", "L 3 3\nL 3 3"), "two L rows|missing|unparsed|two C rows")])
def test_a_damaged_log_is_refused(spoil, says):
    with pytest.raises(ValueError, match=says):
        run.passes(run.read(spoil(text(play()))), "t")


def test_the_walk_without_the_lock_differs_in_the_button_alone():
    for seed in range(1, 8):
        a, b = run.walk(seed, True).split(), run.walk(seed, False).split()
        assert len(a) == len(b) and a != b
        assert all(x == y or [k for k in x.strip("+").split("+") if k != "2"] == [k for k in y.strip("+-").split("+") if k] for x, y in zip(a, b))
        assert not any("2" in x.split("+") for x in b)


def test_the_memory_of_every_pass():
    line = "twin {} 0123456789abcdef 0123456789abcdef 00000000 0123456789abcdef 0123456789abcdef\n"
    assert [n for n, *_ in run.memory("".join(line.format(n) for n in (1, 2, 3)))] == [1, 2, 3]
    assert run.memory("") == []
    for wrong in ((1, 3), (1, 1, 2)):
        with pytest.raises(ValueError, match="missing or there twice"):
            run.memory("".join(line.format(n) for n in wrong))


def test_the_same_play_under_each_setting():
    line = "twin {} 0123456789abcdef {:016x} 00000000 0123456789abcdef 0123456789abcdef\n"
    played = run.read(text([{**r, "H": True} for r in play(count=1200)]))

    def sides(spoil=None, where="crosshair", log=played):
        out = {}
        for n, (name, options) in enumerate(run.SETTINGS.items()):      # the picture is another one under each
            lines = [line.format(i, n) for i in range(1200)]
            said = ["pc_game: renderer=vulkan (a card)\n"] if options["graphics.renderer"] == "high" else []
            out[name] = (log, "".join(said + (spoil(lines) if spoil and name == where else lines)))
        return out
    assert run.same_play("t", sides()).startswith("t PASS: 1200 passes with the same memory under player, crosshair, original")
    for how, says in [(dict(spoil=lambda t: [*t[:700], t[700].replace("0123", "0124", 1), *t[701:]]), "under player and crosshair differs from pass 700"), (dict(spoil=lambda t: t[:-1], where="original"), "player and original differs from pass 1199"),
                      (dict(spoil=lambda t: t[:5] + t[6:]), "missing or there twice"), (dict(spoil=lambda t: []), "0 passes"), (dict(spoil=lambda t: [*t, "Vulkan stopped\n"]), "not drawn by the High"),
                      (dict(spoil=lambda t: [*t, "pc_game: renderer=vulkan (a card)\n"], where="original"), "not drawn by the Original"), (dict(log=log(lock=0)), "0 of them running locked on")]:
        with pytest.raises(ValueError, match=says):
            run.same_play("t", sides(**how))
    with pytest.raises(ValueError, match="played under"):
        run.same_play("t", {k: v for k, v in sides().items() if k != "original"})


def test_a_setting_that_was_not_drawn_on_the_card_is_refused(monkeypatch, tmp_path):
    asked, screens, saved = [], [], []

    def played(game, here, name, case, **more):
        screens.append((more["SDL_VIDEO_DRIVER"], more.get("DISPLAY")))
        here.mkdir(parents=True, exist_ok=True)
        (here / f"{name}.out").write_text(f"said by {here.name}")
        return []

    def judged(text, args, what):
        asked.append((text, args))
        return "not on the card: a CPU driver" if "crosshair" in text else None
    monkeypatch.setattr(run, "places", lambda: saved.append(1) or {"first": ("", []), "second": ("", [])})
    monkeypatch.setattr(run, "play", played)
    monkeypatch.setattr(run.gpu_run, "check_run", judged)
    with pytest.raises(ValueError, match="first crosshair: not on the card"):
        run.settings(None, tmp_path, "first", ("", []))
    assert [text for text, _ in asked] == ["said by player", "said by crosshair"] and all(run.gpu_run.asks_vulkan(args) for _, args in asked)
    assert all(args[0] == "--window" and "game.pause_background=off" in args for _, args in asked)
    assert set(screens) == {("offscreen", None)}
    # in a card run the window is on the hidden screen: on "offscreen" the card's driver never ends (MJS 270101-154514-66f269, 1500 s)
    monkeypatch.setenv(run.gpu_run.CARD, "a card")
    monkeypatch.setenv(run.gpu_run.SCREEN, ":7")
    screens.clear()
    with run.ThreadPoolExecutor(2) as pool:
        for plays in run.work("--settings", [], tmp_path, pool, "the game").values():
            with pytest.raises(ValueError, match="not on the card"):
                plays.result()
    assert set(screens) == {("x11", ":7")} and saved == [1]     # the cards are saved once, not by every play at the same time


def test_the_pictures_press_file_is_one_frame_rate_play_takes(monkeypatch, tmp_path):
    """An absolute path was refused there (MJS 270101-174255-db93f4)."""
    import redux_frame
    row, called = {"n": 0, "held": run.lock_aim.R2, "target": 1, "act": next(iter(run.GROUND))}, []
    monkeypatch.setattr(run, "ROOT", tmp_path)
    monkeypatch.setattr(redux_frame, "ROOT", tmp_path)
    monkeypatch.setattr(run, "program", lambda here: "the game")
    monkeypatch.setattr(run, "play", lambda *how: [])
    monkeypatch.setattr(run, "passes", lambda log, name: [{**row, "n": n} for n in range(1500, 1750)])
    monkeypatch.setattr(run.subprocess, "run", lambda words, **how: called.append(words) or run.subprocess.CompletedProcess(words, 0))
    assert run.pictures(tmp_path / "build/pc/x", []) == 0
    words = called[0]
    assert redux_frame.repo_file(words[words.index("--press-file") + 1], "here", "--press-file")
    monkeypatch.setattr(run.subprocess, "run", lambda words, **how: run.subprocess.CompletedProcess(words, 1))
    assert run.pictures(tmp_path / "build/pc/x", []) == 1       # what the comparison of the pictures says is what this says
    with pytest.raises(redux_frame.SetupError, match="not a path relative"):
        redux_frame.repo_file(str(tmp_path / "build/pc/x/lock_run.press"), "here", "--press-file")


@pytest.mark.parametrize("case", [("", [], "2.0"), ("", [])])
def test_a_game_that_ends_with_an_error_is_refused(tmp_path, case):
    """The same log twice: after exit 3 it is not even read, after exit 0 its reader has its say."""
    game = tmp_path / "game"
    for status, says in ((3, "exit 3"), (0, "ends inside a line")):
        game.write_text(f"#!/bin/sh\n: > \"$LIVE_LOG\"\nexit {status}\n")
        game.chmod(0o755)
        with pytest.raises(ValueError, match=says):
            run.play(game, tmp_path, "t", case)


def test_no_game_outside_a_job(monkeypatch):
    monkeypatch.delenv("GAME_WORK", raising=False)
    for words in ([], ["--steps"], ["--base"], ["staged"]):
        with pytest.raises(SystemExit, match="lock_run.py --survey"):
            run.main(words)
    with pytest.raises(SystemExit, match="disposable MJS"):
        run.main(["--view"])


def test_where_a_whole_run_of_base_ends():
    """In the real game's run that ended at twin line 5063 the last P row was 5061 (MJS 270101-144838-ed2d2a); a run cut a pass short is refused."""
    import compare_guard
    log = [("P", {"n": n}) for n in (5059, 5060, 5061)]
    rows = [(n, "a", "b") for n in range(1, 5064)]
    side = lambda data: compare_guard.Side("base", data, given="a fixed list", end=(data[-1][0], run.passes_end(log)))  # noqa: E731
    compare_guard.Guard("t", "passes").whole(side(rows))
    for wrong in (rows[:-1], [*rows, (5064, "a", "b")]):
        with pytest.raises(compare_guard.Refused, match="ended at"):
            compare_guard.Guard("t", "passes").whole(side(wrong))


def test_the_first_pass_that_differs():
    rows = [(n, 1, 1) for n in range(5, 9)]
    assert run.differs(rows, list(rows)) is None
    assert run.differs(rows, [*rows[:2], (7, 1, 2), rows[3]]) == 7
    assert run.differs(rows, rows[:3]) == 8 and run.differs(rows[:3], rows) == 8


def test_each_fault_has_its_one_place_and_a_check_that_plays():
    modes = {"--fight": None, "--view": None, "--steps": None, "--through": run.SITUATIONS, "--base": run.unchanged(1)}
    for what, ((file, old, new), mode, name, says) in run.FAULTS.items():
        assert (ROOT / file).read_text().count(old) == 1 and old != new and says, what
        assert mode in modes and (modes[mode] is None or name in modes[mode]), what
