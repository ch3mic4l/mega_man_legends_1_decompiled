"""The judges of tools/pc/lock_run.py on logs made up here: what each must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import lock_aim  # noqa: E402
import lock_run as run  # noqa: E402

R2, UP, DOWN, LEFT, RIGHT = lock_aim.R2, run.UP, run.DOWN, run.LEFT, run.RIGHT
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
        p = dict.fromkeys(lock_aim.FIELDS, 0) | dict(n=n, main=3, kind=1, on=1, held=held, act=(run.STANCE if lock else 0) if stand else 2, x=x, z=z, yaw=n % 4096,
                                                     target=target if lock else 0)
        c = dict.fromkeys(run.CAMERA, 0) | dict(state=3, distance=900, x=x, z=z, fx=x * 65536, fz=z * 65536, anim=9 if stand else 4, frame=n % 24, yaw=n % 4096)
        rows.append({"L": [n, n % 4096], "C": c, "P": p})
    if change:
        change(rows)
    return rows


def text(rows):
    out = []
    for r in rows:
        if r["P"]["held"] & R2 and r["P"]["target"]:
            out.append("A 1 0")
        out += ["L %d %d" % tuple(r["L"]), "C " + " ".join(str(r["C"][k]) for k in run.CAMERA), "P " + " ".join(str(r["P"][k]) for k in lock_aim.FIELDS)]
    return "\n".join(out) + "\n"


def log(**how):
    return run.read(text(play(**how)))


def put(n, part, **values):
    return lambda rows: rows[n][part].update(values)


def test_the_same_steps_are_accepted():
    assert run.same_steps("t", log(), log(lock=0)).startswith("t PASS: 300 passes the same, 293 of them moving with the lock button held in 7 directions, 300 with a target")


@pytest.mark.parametrize("side", ["lock", "free"])
@pytest.mark.parametrize("change, says", [
    (put(50, "P", x=1), "pass 50: with the lock"), (put(50, "C", fx=1), "pass 50: with the lock"), (put(50, "P", act=1), "pass 50: with the lock"),
    (put(50, "C", frame=99), "pass 50: with the lock"), (lambda rows: rows.pop(), "are not the same ones"), (lambda rows: rows.pop(50), "missing passes")])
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


def test_left_with_right_is_no_direction():
    assert not run.asked(LEFT | RIGHT) and run.asked(LEFT | RIGHT | UP) and run.asked(LEFT) and not run.asked(R2)


def test_a_steady_view():
    assert "turned back by 8 or less 0 times" in run.steady("t", log())
    for how, says in [(dict(change=put(50, "C", distance=901)), "the view's distance goes from 900 to 901"), (dict(count=100), "too few"), (dict(lock=0), "0 passes in the lock"),
                      (dict(change=put(50, "P", yaw=90)), "two passes on end")]:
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


def test_no_game_outside_a_job(monkeypatch):
    monkeypatch.delenv("GAME_WORK", raising=False)
    for words in ([], ["--steps"], ["--base"], ["staged"]):
        with pytest.raises(SystemExit, match="lock_run.py --survey"):
            run.main(words)
    with pytest.raises(SystemExit, match="disposable MJS"):
        run.main(["--view"])
