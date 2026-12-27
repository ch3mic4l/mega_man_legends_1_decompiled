"""tools/pc/velocity_play.py's own verdicts (m7-motionvec20afix1): the parts that decide without the game. The game's side is the
MJS game-data job of tools/pc/velocity_play.sh (docs/commands/pc.md); the lines below have the form its runs print."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tools")]

import redux_frame as rf  # noqa: E402
import velocity_play as vp  # noqa: E402


def test_a_group_that_claims_the_comparison_needs_a_judged_pass():
    assert "INCONCLUSIVE" in vp.group_verdict(True, 0, 800)
    assert vp.group_verdict(True, 1, 800) == ""
    assert vp.group_verdict(False, 0, 800) == ""        # not claimed: printed as `not compared`, never as judged


def test_every_group_says_whether_it_claims_the_comparison_and_names_files_that_exist():
    assert set(vp.COMPARED) == set(vp.GROUPS) and all(v in (True, False) for v in vp.COMPARED.values())
    for label, (source, card, press, more) in vp.GROUPS.items():
        moments = [m for m in rf.load_moments(ROOT / source) if m.get("card") == card and m["name"] in more.get("only", [m["name"]])]
        assert moments, label
        assert press is None or (ROOT / press).is_file(), label
        assert set(more) <= {"sits", "only", "args", "weapons", "probe"}, label
        assert set(vp.FIRED.get(label, {})) <= set(vp.windows_of(label, moments)) and (not vp.FIRED.get(label) or more.get("probe")), label
        if "only" in more:
            assert set(more["only"]) == {m["name"] for m in moments}, label
        windows = vp.windows_of(label, moments)
        assert bool(windows) == bool(more.get("sits") or label in vp.WINDOWS), label
        for name, w in windows.items():
            assert w["first"] <= w["last"], (label, name)


def test_a_window_without_its_moment_is_refused(monkeypatch):
    monkeypatch.setitem(vp.WINDOWS, "special", {"no-such-moment": (1, 2, {})})
    source, card, _, _ = vp.GROUPS["special"]
    moments = [m for m in rf.load_moments(ROOT / source) if m.get("card") == card]
    with pytest.raises(ValueError, match="has no moment"):
        vp.windows_of("special", moments)


def weapon_log(at, handler=None, give=None, skip=None, late=0):
    lines = []
    for slot, base in at.items():
        first = base + vp.W_WAIT + 7 * slot + (late if slot == 3 else 0)       # the probe waits for the old weapon's shots: no fixed pass
        lines.append(f"weapon: pass={first} give={slot if give is None or slot != 3 else give} energy=200")
        if slot != skip:
            lines.append(f"weapon: pass={first + 22} handler={handler if handler and slot == 3 else vp.HANDLERS[slot][1]} slot={slot} phase=0 lock=0")
            lines.append(f"weapon: pass={first + 23} shot={128 + slot}")
    return "\n".join(lines) + "\n"


def test_the_weapons_plan_and_verdict():
    plan, presses, at = vp.weapon_plan(sorted(vp.HANDLERS))
    assert sorted(at) == [0, *range(2, 14)] and plan.startswith(f"{vp.W_START - 10} alive {vp.W_START} weapon:0 ")
    assert all(p["button"].endswith("TRIANGLE") or p["button"] == "R2" for p in presses) and len(presses) == 6 * 13
    assert len(set(vp.WRAPS)) == 5 and {h for _, h in vp.HANDLERS.values()} == set(vp.WRAPS[1:])
    assert vp.W_STRETCH == 800 and [at[s] for s in (0, 2, 13)] == [5700, 6500, 5700 + 12 * 800]      # written out, not from the plan
    for base in at.values():
        mine = [int(p["spec"].removeprefix("pass:")) + p["hold"] for p in presses if base <= int(p["spec"].removeprefix("pass:")) < base + 800]
        assert len(mine) == 6 and min(int(p["spec"].removeprefix("pass:")) for p in presses if int(p["spec"].removeprefix("pass:")) >= base) == base + 420 + 80
        assert max(mine) + 80 <= base + 800
    with pytest.raises(ValueError, match=r"weapon 0: R2 is let go at pass 240 of 300 passes of play: fewer than 80 passes of rest"):
        vp.weapon_plan(sorted(vp.HANDLERS), 300)     # the presses of MJS 261225-203711-40883a, which stopped BASE's game
    lines = vp.judge_weapons(weapon_log(at), at)
    assert len(lines) == 13 and lines[1].startswith("weapon  2 Machine Buster: in his hand from pass ")
    with pytest.raises(ValueError, match=r"weapon 3 \(Powered Buster\): entered Weapon_step_special_attack with slot 3"):
        vp.judge_weapons(weapon_log(at, handler=vp.W_ATTACK), at)
    with pytest.raises(ValueError, match=r"weapon 3 \(Powered Buster\): not in his hand"):
        vp.judge_weapons(weapon_log(at, give=4), at)
    vp.judge_weapons(weapon_log(at, late=420 - 60 - 21), at)        # given at the last change pass: the presses still meet it
    with pytest.raises(ValueError, match=r"weapon 3 \(Powered Buster\): not in his hand in the passes 7360\.\.7720"):
        vp.judge_weapons(weapon_log(at, late=420 - 60 - 20), at)    # one pass later: the first press could meet an empty hand
    with pytest.raises(ValueError, match=r"weapon 3 \(Powered Buster\): not in his hand"):
        vp.judge_weapons(weapon_log(at).replace("give=3 energy=200\n", "give=3 energy=200\nweapon: pass=7500 give=3 energy=200\n"), at)
    with pytest.raises(ValueError, match=r"weapon 9 \(Blade Arm\): no handler was entered"):
        vp.judge_weapons(weapon_log(at, skip=9), at)


def test_the_off_cost_checks_refuse_an_allocation_a_draw_and_a_wrong_switch():
    row = lambda bytes_, image, draws: (2.5, bytes_, image, draws, "P6 time ...")   # noqa: E731
    got = {"BASE": [row(1000, 0, 0)] * 2, "off": [row(1000, 0, 0)] * 2, "on": [row(1900, 1, 7)] * 2}
    vp.judge_time(2, got)
    with pytest.raises(ValueError, match="2x: with the switch off the renderer allocates 5096 bytes, BASE 1000"):
        vp.judge_time(2, {**got, "off": [row(5096, 0, 0)]})
    with pytest.raises(ValueError, match="off: the picture's state is not the switch's"):
        vp.judge_time(2, {**got, "off": [row(1000, 0, 1)]})
    with pytest.raises(ValueError, match="off: the picture's state is not the switch's"):
        vp.judge_time(2, {**got, "off": [row(1900, 1, 7)]})
    with pytest.raises(ValueError, match="on: the picture's state is not the switch's"):
        vp.judge_time(2, {**got, "on": [row(1000, 0, 0)]})


def test_the_film_line_counts_the_24_bit_passes_and_refuses_a_run_that_differs_from_base():
    base = "P6 1 2\nP6 2 2\nP6 depth24 2\nP6 3 2\nP6 depth24 3\n"
    rows = {1: (0, 4, [4, 0, 0, 0, 0, 0, 0], 0.0), 2: (0, 4, [3, 0, 0, 1, 0, 0, 0], 0.0), 3: (0, 4, [4, 0, 0, 0, 0, 0, 0], 0.0)}
    assert vp.film_passes(base) == [2, 3] and vp.film_passes("P6 1 2\nP6 share 1 stage 0 blank\n") == []
    line = vp.judge_film("g", "on-2x", base, base, 2, rows)
    assert line.startswith("film    g on-2x: 2 of 3 passes show a 24-bit display") and "(first 2, last 3): none 87.5% " in line and "cut 12.5%" in line
    assert vp.judge_film("g", "off-2x", "P6 1 2\n", "P6 1 2\n", 0).startswith("film    g off-2x: 0 of 1 passes")
    with pytest.raises(ValueError, match=r"g on-2x: the passes with a 24-bit display are not BASE's \(first 3\)"):
        vp.judge_film("g", "on-2x", base, base.replace("P6 depth24 3\n", ""), 2, rows)


def test_a_window_in_which_the_route_fires_needs_its_handler_its_slot_and_a_shot():
    # the form of the probe's lines (tests/velocity_weapons_probe.c); the window and slot are the group `special`'s
    first, last, _ = vp.WINDOWS["special"]["special-weapon"]
    slot, handler = vp.FIRED["special"]["special-weapon"]
    assert (first, last, slot, handler) == (5936, 6420, 8, "Weapon_step_special_attack")
    text = ("weapon: pass=5800 handler=Weapon_step_special_recoil slot=3 phase=0 lock=0\n"       # before the window: not read
            "weapon: pass=5937 handler=Weapon_step_special_attack slot=8 phase=0 lock=1\nweapon: pass=5938 shot=136\n"
            "weapon: pass=5938 handler=Weapon_step_special_attack slot=8 phase=1 lock=0\nweapon: pass=6421 shot=131\n")
    line = vp.judge_fired(text, "special-weapon", first, last, slot, handler)
    assert line.startswith("fired   special-weapon: slot 8 (Active Buster): Weapon_step_special_attack entered in 2 of the passes 5936..6420")
    assert "1 calls with a target locked; 1 shots came to life (first at pass 5938), types [136]" in line
    with pytest.raises(ValueError, match="no handler of a special weapon was entered in the passes 5936..6420"):
        vp.judge_fired(text.replace("pass=5937 handler", "pass=5935 handler").replace("pass=5938 handler", "pass=6421 handler"), "special-weapon", first, last, slot, handler)
    with pytest.raises(ValueError, match="entered Weapon_step_special_attack with slot 8 at pass 5937, expected Weapon_step_special_attack with slot 9"):
        vp.judge_fired(text, "special-weapon", first, last, 9, handler)
    with pytest.raises(ValueError, match="entered Weapon_step_special_recoil with slot 8 at pass 5938"):
        vp.judge_fired(text.replace("pass=5938 handler=Weapon_step_special_attack", "pass=5938 handler=Weapon_step_special_recoil"), "special-weapon", first, last, slot, handler)
    with pytest.raises(ValueError, match="no shot of a special weapon came to life in the passes 5936..6420"):
        vp.judge_fired(text.replace("pass=5938 shot", "pass=5935 shot"), "special-weapon", first, last, slot, handler)


def test_the_window_runs_events_are_scheme_1_0s_keys_at_the_helpers_passes(monkeypatch):
    """The group `window` starts tests/steady_window_game.py's events() and game(): the keys must be those of the settings game()
    writes (tools/pc/original.py: scheme 1.0). The expected names are written out here, not taken from the helper's table (that
    table became one per scheme in mml1-2.0 and events() raised KeyError START: MJS 261225-221631-5661ef)."""
    import original
    import steady_window_game as swg
    monkeypatch.chdir(ROOT)
    assert "controls.scheme=1.0\n" in original.CONFIG
    got = swg.events()
    keys = {name for _, kind, name, _ in got if kind == "key"}
    assert {"Return", "Up"} <= keys <= {"Return", "Z", "X", "Up"}, keys
    assert [(at, down) for at, kind, name, down in got if kind == "key" and name == "Return" and at >= swg.PAUSE] == [
        (swg.PAUSE, 1), (swg.PAUSE + 6, 0), (swg.RESUME, 1), (swg.RESUME + 6, 0)]
    assert [(at, name) for at, kind, name, _ in got if kind == "focus"] == [(swg.LOST, "lost"), (swg.BACK, "gained")]
    assert not [e for e in swg.events(lose_focus=False) if e[1] == "focus"]
    assert (swg.WALK, "key", "Up", 1) in got and got == sorted(got)



def test_the_window_runs_sound_is_refused_when_missing_short_or_another(tmp_path):
    """Files of the size a window run's sound has (961 passes); the comparison is by length and SHA-256 of the whole file."""
    a, b = tmp_path / "a.wav", tmp_path / "b.wav"
    a.write_bytes(bytes(2835884))
    b.write_bytes(bytes(2835883) + b"\1")
    one, other = vp.sound_of(a), vp.sound_of(b)
    assert one[0] == other[0] == 2835884 and one != other and vp.sound_of(tmp_path / "none.wav") is None
    assert vp.window_sound(one, one) == "sound   window on: 2835884 bytes, sample for sample the sound of the run without the picture"
    with pytest.raises(ValueError, match="the sound is not the run's without it"):
        vp.window_sound(one, other)             # the same length, one sample another
    for missing in ((None, one), (one, None), (None, None)):
        with pytest.raises(ValueError, match="no sound file to compare"):
            vp.window_sound(*missing)
    short = (99999, "0" * 64)
    with pytest.raises(ValueError, match="has only 99999 bytes"):
        vp.window_sound(short, short)           # two empty runs agree: no evidence


def _dump(folder, k, w, h, colour, vectors, veil):
    import struct
    raw = struct.pack("<6I", k, 1, w, h, 0, 0) + struct.pack(f"<{w*h}H", *colour) + struct.pack(f"<{4*w*h}f", *vectors) + bytes(veil)
    (folder / f"v{k}.bin").write_bytes(raw)


def test_the_colour_comparison_leaves_out_what_lies_under_a_semi_transparent_box_and_still_refuses_beside_it(tmp_path, monkeypatch):
    """The dumps have the form tests/vk_velocity_capture.h writes (header, colour, four floats a pixel, the veil's byte a pixel).
    Pass 2 is pass 1 moved three pixels: every pixel's place in the pass before is three to the right."""
    monkeypatch.setattr(vp, "PC", tmp_path)
    w, h = 40, 20
    stripe = lambda x: (x * 7 % 32) | (x * 3 % 32) << 5 | (x * 11 % 32) << 10     # noqa: E731
    before = [stripe(x) for _ in range(h) for x in range(w)]
    now = [stripe(x + 3) for _ in range(h) for x in range(w)]
    vectors = [3.0, 0.0, 0.0, 1.0] * (w * h)
    clear = [0] * (w * h)

    def verdicts(veil_now, veil_before):
        _dump(tmp_path, 1, w, h, before, vectors, veil_before)
        _dump(tmp_path, 2, w, h, now, vectors, veil_now)
        right, wrong = vp.back(1, 2), vp.back(1, 2, -1.0)
        return right, vp.back_verdict(1, right[0], right[1]), vp.back_verdict(1, wrong[0], wrong[1])

    # no veil: the columns 3..33 have all five tried places inside; the vector fits, the reversed one is refused
    right, said, reversed_ = verdicts(clear, clear)
    assert right[0::2] == (31 * h, 9 * h, 0) and right[3] == 0 and right[1][1] == 0 and said == "" and "times" in reversed_
    # the whole pass under a box: nothing is tried, and the pass says nothing (it does not count as judged)
    right, said, reversed_ = verdicts([1] * (w * h), clear)
    assert (right[0], right[3]) == (0, 31 * h) and said is None and reversed_ is None
    # one column of this pass under a box: only that column is left out; beside it the reversed vectors are still refused
    right, said, reversed_ = verdicts([int(x == 10) for _ in range(h) for x in range(w)], clear)
    assert (right[0], right[3]) == (30 * h, h) and said == "" and "times" in reversed_
    # the right half of the pass before under a box: a pixel is left out when any tried place lies there (x+6 >= 20), the rest refuses
    right, said, reversed_ = verdicts(clear, [int(x >= 20) for _ in range(h) for x in range(w)])
    assert (right[0], right[3]) == (11 * h, 20 * h) and said == "" and "times" in reversed_
    # a dump without the veil's bytes, and one with another value in them
    _dump(tmp_path, 2, w, h, now, vectors, [])
    with pytest.raises(ValueError, match="pass 2: short capture"):
        vp.back(1, 2)
    _dump(tmp_path, 2, w, h, now, vectors, [2] + clear[1:])
    with pytest.raises(ValueError, match="pass 2: the veil holds another value than 0 and 1"):
        vp.back(1, 2)


def test_a_share_gap_names_the_first_pass_without_a_line():
    text = "P6 share 1 stage 0 pixels 2 : 1 1 0 0 0 0 0 longest 0.000\nP6 share 3 stage 0 blank\n"
    with pytest.raises(ValueError, match=r"share gap: 1 \+ 1 blank of 3 passes \(first without a line: 2\)"):
        vp.share_rows(text, 1, 2)


def test_the_colour_comparison_leaves_out_a_place_where_both_passes_show_no_record_and_still_refuses_beside_it(tmp_path, monkeypatch):
    """As above: pass 2 is pass 1 moved three pixels. A tried place is left out only when it is class no-record (2) in the pass
    before AND in this pass (the status display stands there). No-record in one of the two passes only (a polygon of the scene whose
    corner the recorder lost: the boss's body in the boss room's pass 5214), class none, and every other class are tried."""
    monkeypatch.setattr(vp, "PC", tmp_path)
    w, h = 40, 20
    stripe = lambda x: (x * 7 % 32) | (x * 3 % 32) << 5 | (x * 11 % 32) << 10     # noqa: E731
    before = [stripe(x) for _ in range(h) for x in range(w)]
    now = [stripe(x + 3) for _ in range(h) for x in range(w)]
    clear = [0] * (w * h)

    def floats(classes):
        return [f for x in classes for f in ((3.0, 0.0, 0.0, 1.0) if x == 1 else (0.0, 0.0, 0.0, float(x)))]

    def verdicts(classes_before, classes_now):
        _dump(tmp_path, 1, w, h, before, floats(classes_before), clear)
        _dump(tmp_path, 2, w, h, now, floats(classes_now), clear)
        right, wrong = vp.back(1, 2), vp.back(1, 2, -1.0)
        return right, vp.back_verdict(1, right[0], right[1]), vp.back_verdict(1, wrong[0], wrong[1])

    known = [1] * (w * h)
    column = lambda c: [c if x == 20 else 1 for _ in range(h) for x in range(w)]     # noqa: E731
    # column 20 is no-record in both passes (the status display): it has no vector itself, and the four pixels beside it with a tried
    # place on it (x-3, x+2 for the half, x+3, x+6 = 20) are left out and counted apart from the veil's; the rest still refuses
    right, said, reversed_ = verdicts(column(2), column(2))
    assert (right[0], right[2], right[3], right[4]) == (26 * h, 9 * h, 0, 4 * h) and said == "" and "times" in reversed_
    # no-record in the pass before only (a surface of the scene drawn without a record there), or in this pass only: nothing is left out
    right, said, reversed_ = verdicts(column(2), known)
    assert (right[0], right[4]) == (31 * h, 0) and said == "" and "times" in reversed_
    right, said, reversed_ = verdicts(known, column(2))
    assert (right[0], right[4]) == (30 * h, 0) and said == "" and "times" in reversed_
    # the whole pass before no-record and this pass known: all of it is tried, and the reversed vectors are refused on all of it
    right, said, reversed_ = verdicts([2] * (w * h), known)
    assert (right[0], right[4]) == (31 * h, 0) and said == "" and "times" in reversed_
    for other in (0, 3, 4, 5, 6):
        # the other classes, in both passes at column 20 (none: nothing drawn; a cut, a new object, a jump, unresolved): never left out
        right, said, reversed_ = verdicts(column(other), column(other))
        assert (right[0], right[4]) == (30 * h, 0) and said == "" and "times" in reversed_, other


def test_the_save_route_claims_no_comparison_and_every_other_group_does():
    assert [g for g, claimed in vp.COMPARED.items() if not claimed] == ["save"]
