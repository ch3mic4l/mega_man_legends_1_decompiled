"""tools/pc/frame_rate_weapons.py on made runs: the row of each weapon, and each fault it exists for. The tool on the game is an MJS job
(docs/commands/pc.md)."""
from pathlib import Path
from types import SimpleNamespace
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/pc")]
import configure_pc  # noqa: E402
import frame_rate_weapons as frw  # noqa: E402

SLOTS = sorted(frw.HANDLERS)


def text(at, change=lambda weapon, line: line):
    out = []
    for weapon, base in at.items():
        lines = [f"weapon: pass={base + 60} give={weapon} energy=200"]
        for part, first, last in frw.parts(weapon)[1]:
            lines += [f"weapon: pass={base + p} handler={frw.HANDLERS[weapon][1]} slot={weapon} phase=2 lock={int(part == 'lock')}" for p in range(first, first + 12)]
        lines.append(f"weapon: pass={base + 85} shot={128 + weapon}")
        out += [new for line in lines if (new := change(weapon, line)) is not None]
    return "\n".join(out)


def runs(at, change=lambda weapon, line: line, blend=True, only=None, switches=None):
    passes = range(frw.START, max(base + frw.play(w) for w, base in at.items()))
    switches = frw.schedule(at, text(at), 1) if switches is None else switches
    on = {n: sum(p <= n for p in switches) % 2 == 1 for n in passes}
    rows = {mode: [SimpleNamespace(b=n, kind="blend", took=1) for n in passes if blend and mode != "30" and (mode == "60" or on[n])] for mode in ("30", "60", "switched")}
    walks = [(n, 2 * n, "ok", 1, 1, on[n]) for n in passes]
    return {mode: (SimpleNamespace(text=text(at, change if only in (None, mode) else lambda w, line: line)), rows[mode], walks) for mode in rows}


@pytest.mark.parametrize("foes", ["staged", "real"])
def test_every_slot_of_the_equip_menu_has_a_row(foes):
    words, presses, at, end = frw.plan(SLOTS, foes, 1)
    assert SLOTS == [0, *range(2, 14)] and sorted(at) == SLOTS
    assert sorted(int(w) for w in re.findall(r"weapon:(\d+)", words)) == SLOTS and ("foe:none" in words) == (foes == "staged")
    assert {p["button"] for p in presses} >= {"TRIANGLE", "R2", "R2+TRIANGLE"} and frw.plan(SLOTS, foes, 1) == (words, presses, at, end) != frw.plan(SLOTS, foes, 2)
    # nothing is pressed while the last weapon's shots end and the next one's program is read
    asked = {int(w): int(p) for p, w in re.findall(r"(\d+) weapon:(\d+)", words)}
    pressed = [int(p["spec"][5:]) for p in presses]
    assert all(not [p for p in pressed if asked[w] <= p < at[w] + 80] and at[w] - asked[w] == frw.CHANGE for w in SLOTS)
    # every press lies in its weapon's own stretch and in the part it is counted for; the mine waits for the old ones, no other does
    assert [w for w in SLOTS if frw.play(w) != frw.PLAY] == [11] and end == max(at[w] + frw.play(w) for w in SLOTS)
    for p in pressed:
        w = max((w for w in SLOTS if at[w] <= p), key=at.get)
        assert any(first <= p - at[w] <= last for _, first, last in frw.parts(w)[1])
    problems, rows = frw.judge(at, runs(at), foes)
    assert problems == [] and len(rows) == 13 and all("tap 12, held 12, lock 12" in r for r in rows)


def test_the_handlers_are_the_games_table():
    """Fourteen entries at 0x8008A08C by slot; the program's own table of native functions says the same addresses (build/pc/closure/r4_main.c)."""
    order = [frw.ATTACK, frw.ATTACK, frw.ATTACK, frw.RECOIL, frw.SUSTAINED, frw.ATTACK, frw.ATTACK, frw.SUSTAINED, frw.ATTACK, frw.LUNGE, frw.ATTACK,
             frw.ATTACK, frw.SUSTAINED, frw.SUSTAINED]
    assert {n: h for n, (_, h) in frw.HANDLERS.items()} == {n: h for n, h in enumerate(order) if n != 1}
    probe = (ROOT / "tests/pc_weapon_give.c").read_text()
    assert all(f"HANDLER({h})" in probe for h in set(order)) and set(order) <= set(frw.WRAPS)


def swap(weapon, old, new):
    return lambda w, line: line.replace(old, new) if w == weapon else line


def drop(weapon, test):
    return lambda w, line: None if w == weapon and test(line) else line


@pytest.mark.parametrize("change,said", [
    (swap(9, "slot=9", "slot=2"), "weapon 9 Blade Arm: in his hand: [9], the handlers saw slot [2]"),
    (swap(9, "give=9", "give=2"), "weapon 9 Blade Arm: in his hand: [2]"),
    (swap(9, frw.LUNGE, frw.ATTACK), "not Weapon_step_special_lunge"),
    (drop(4, lambda line: "handler" in line), "weapon 4 Drill Arm: the handler was not entered: tap"),
    (drop(4, lambda line: "lock=1" in line), "weapon 4 Drill Arm: the handler was not entered: lock"),
    (swap(4, "lock=1", "lock=0"), "never entered with a target locked"),
    (drop(11, lambda line: "lock=1" in line), "weapon 11 Splash Mine: the handler was not entered: lock"),
    (swap(13, "shot=141", "shot=130"), "weapon 13 Shining Laser: no shot of its own, only [130]"),
])
def test_each_fault_is_named(change, said):
    _, _, at, _ = frw.plan(SLOTS, "staged", 1)
    problems, rows = frw.judge(at, runs(at, change), "staged")
    print(problems)
    assert any(said in p for p in problems), problems
    assert sum(r.endswith(": WRONG") for r in rows) == 1


def test_runs_that_part_and_a_run_without_pictures_in_between():
    _, _, at, _ = frw.plan(SLOTS, "staged", 1)
    assert frw.judge(at, runs(at, swap(5, "phase=2", "phase=3"), only="switched"), "staged")[0] == ["switched: other handler calls than at 30"]
    assert len([p for p in frw.judge(at, runs(at, blend=False), "staged")[0] if "only 0 pictures in between while it ran" in p]) == 13


@pytest.mark.parametrize("foes", ["staged", "real"])
def test_the_rate_changes_inside_every_weapons_play(foes):
    for seed in range(40):
        _, _, at, _ = frw.plan(SLOTS, foes, seed)
        calls = text(at) if foes == "staged" else text(at).replace("lock=1", "lock=0")
        switches = frw.schedule(at, calls, seed)
        assert switches == sorted(set(switches)) and len(switches) == 13 * frw.SWITCHES <= 64        # the program takes 64
        for weapon, base in at.items():
            assert [part for p in switches for part, first, last in frw.parts(weapon)[1] if base + first <= p <= base + last][1] == "lock"
        change = (lambda w, line: line) if foes == "staged" else lambda w, line: line.replace("lock=1", "lock=0")
        problems, rows = frw.judge(at, runs(at, change, switches=switches), foes)
        assert problems == [] and all("switched at " in r and "at 30 and" in r for r in rows)


@pytest.mark.parametrize("at_once", ["play", "lock"])
@pytest.mark.parametrize("missed", SLOTS)
def test_a_schedule_that_misses_one_weapon_is_red(missed, at_once):
    """The other twelve switch as they must: only the one whose play, or lock-on, stays at one rate is named."""
    _, _, at, _ = frw.plan(SLOTS, "staged", 4)
    base, own = at[missed], {part: (first, last) for part, first, last in frw.parts(missed)[1]}
    first, last = (0, frw.play(missed)) if at_once == "play" else own["lock"]
    switches = [p for p in frw.schedule(at, text(at), 4) if not base + first <= p <= base + last]
    problems, rows = frw.judge(at, runs(at, switches=switches), "staged")
    print(problems)
    name = f"weapon {missed} {frw.HANDLERS[missed][0]}: the switched run "
    assert problems and all(p.startswith(name) for p in problems) and any("he had a target locked" in p for p in problems)
    assert any("never changed the rate while the handler ran" in p for p in problems) == (at_once == "play")
    assert sum(r.endswith(": WRONG") for r in rows) == 1


def test_a_run_that_never_enters_a_weapons_handler_gives_no_schedule():
    _, _, at, _ = frw.plan(SLOTS, "staged", 1)
    with pytest.raises(frw.sp.Problem, match="weapon 9: its handler was entered 0 times in lock"):
        frw.schedule(at, text(at, drop(9, lambda line: "lock=1" in line)), 1)


def test_the_second_drawing_has_one_line_for_each_pass():
    line = "drawn: pass={} live=" + "{}" * 40 + " between={}"
    say = lambda n, mid, live="a": line.format(n, *live * 40, mid)      # noqa: E731
    lines = [say(3, "-"), say(4, "b" * 40), say(5, "split")]
    read = lambda rows, first=3, last=5: frw.drawn(SimpleNamespace(text="\n".join(rows)), None, first, last, 2)       # noqa: E731
    assert read(lines) == {3: ("a" * 40, None), 4: ("a" * 40, "b" * 40), 5: ("a" * 40, frw.frp.SPLIT)}
    for rows, first, last, said in (
            (lines, 3, 6, "pass None where pass 6"), (lines, 2, 5, "pass 3 where pass 2"), (lines[1:], 3, 5, "pass 4 where pass 3"),
            ([*lines[:2], say(4, "c" * 40, "d"), lines[2]], 3, 5, "pass 4 where pass 5"),          # a second line of pass 4, with other pictures
            ([*lines, lines[2]], 3, 5, "pass 5 where pass None"), ([lines[0], lines[2], lines[1]], 3, 5, "pass 5 where pass 4"),
            ([*lines[:2], lines[1][:-1], lines[2]], 3, 5, "a line nobody can read")):
        with pytest.raises(ValueError, match=said):
            read(rows, first, last)


def test_the_windows_colours_are_the_shaders_rule():
    """Five bits c are stored as c / 31 and shown as (c << 3) | (c >> 2): four of the 32 differ, so a hash of the stored ones is never the window's."""
    import frame_rate_play as frp
    shader = (ROOT / "src/pc/gpu/vk/shaders/present_vram.frag").read_text()
    assert "* 31.0 + 0.5" in shader and "(c << 3) | (c >> 2)" in shader
    stored = [round(c * 255 / 31) for c in range(32)]
    assert [frp.WINDOW_CHANNEL[v] for v in stored] == [c << 3 | c >> 2 for c in range(32)] and sum(frp.WINDOW_CHANNEL[v] != v for v in stored) == 4


def test_the_program_part_compiles_from_another_folder(tmp_path):
    """build_game copies it out of tests/ and compiles it with src/pc/game/frontend.c's flags: a header named from its own folder is not found there."""
    (tmp_path / "probe.c").write_text((ROOT / "tests/pc_weapon_give.c").read_text())
    p = subprocess.run(["gcc", *configure_pc.PC_FLAGS, *configure_pc.OWN_WARN, *configure_pc.PC_SRC_INCLUDES, "-Isrc/pc/game", "-fsyntax-only",
                        str(tmp_path / "probe.c")], cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert p.returncode == 0, p.stderr
