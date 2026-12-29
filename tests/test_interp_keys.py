"""Synthetic N8 boundaries and the success paths of the actual pool allocators."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def test_keys(tmp_path):
    interp = ROOT / "src/pc/features/interp"
    exe = tmp_path / "keys"
    objects = []
    for unit in ("pool_alloc", "pool_bearing"):
        objects.append(tmp_path / (unit+".o"))
        subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-I", ROOT / "include",
                        "-I", ROOT / "src/pc/runtime", "-ffunction-sections", "-c",
                        ROOT / "src/main" / (unit+".c"), "-o", objects[-1]], check=True)
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", interp,
                    "-I", ROOT / "include", interp / "keys.c", ROOT / "tests/interp_keys.c",
                    "-Wl,--gc-sections", *objects, "-o", exe], check=True)
    subprocess.run([exe], check=True)


def test_allocations():
    bodies = {}
    for folder in ("main", "ovl"):
        for path in (ROOT / "src" / folder).rglob("*.c"):
            for name, body in re.findall(r"^u8 \*Pool_take_(\w+)\([^)]*\) \{(.*?)^\}",
                                         path.read_text(), re.M | re.S):
                assert name not in bodies
                bodies[name] = body
    expected = dict(class20_actor="0", class40_actor="0", class60_actor="0x88",
                    child_effect_slot="0x88", small_effect="0x14", classC0_object="0",
                    classE0_object="0x14", classE0_object_at="0x14")
    assert bodies.keys() == expected.keys()
    for name, body in bodies.items():
        var = "rec" if name.endswith("_at") else "slot"
        assert body.count("PC_HOOK(key_take") == 1
        assert re.search(rf"PC_HOOK\(key_take, {var}, {expected[name]}\);\s+return {var};", body)
        assert body.count("return ") == (3 if var == "rec" else 2)


def test_missing_evidence(tmp_path):
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    path = tmp_path / "capture"
    end = b"end pass=2 errors=0 midpass=0 reason=end_pass stage=3\n"
    a, b = b"S pass=1 stage=0\n", b"S pass=2 stage=3\n"
    for bad in (a+b, a+end, b+end, a+a+b+end, a+b+end+end, a+b+end.replace(b"errors=0", b"errors=1")):
        path.write_bytes(bad)
        with pytest.raises(ValueError):
            check["states"](path, 2)
    path.write_bytes(a+b+end)
    rows = check["states"](path, 2)
    for other in ([a], [a, a], [a, b, b]):
        with pytest.raises(ValueError):
            check["compare"](rows, other)
    with pytest.raises(ValueError):
        check["instrument"](path, [("missing", "", 1)])
    with pytest.raises(ValueError):
        check["route"]([b"stage=0 area=3 flag606=0"])
    summary = b"N8 frames=26659 failures=0\n"
    for bad in (b"", summary * 2, summary.replace(b"failures=0", b"failures=1")):
        with pytest.raises(ValueError):
            check["require_audit"](bad)


# Account for every occupancy reference, including the two spellings of bank
# zero. Unknown reads fail too, so a new pointer escape needs review.
WORD = r"Pool_\w+_in_use\w*"
REF = WORD + r"(?:\[(?:0|i|bank_index)\])?"
READS = [
    rf"extern [su]32 (?:\w+(?:\[\])?, )*{WORD}(?:\[\])?(?:, \w+(?:\[\])?)*;",
    r'extern s32 Pool_class80_in_use_word __asm__\("Pool_class80_in_use"\);',
    rf"(?:u32 )?(?!{WORD})\w+ &?= {REF};",
    r"Pool_class(?:C0|E0)_pending = pending_bits & Pool_class(?:C0|E0)_in_use;",
    re.escape("if ((Pool_class20_in_use & ((1U << 31) >> slot_index)) && (slot->f2 != 0x13)"),
    rf"work_b = \({REF} \^ \w+\) & \w+;",
    r"if \(\(s32\)\(Pool_classE0_in_use << slot_index\) >= 0\) \{",
    re.escape("*pending = pending_bits & *(s32 *)((u8 *)Pool_class80_in_use + bank_offset);"),
]


def writes(source):
    name = None
    for line in re.sub(r"/\*.*?\*/|//[^\n]*", " ", source.replace("\\\n", ""), flags=re.S).splitlines():
        if m := re.match(r"^\w+ \*?(\w+)\([^;]*\) \{", line):
            name = m[1]
        if line.startswith("}"):
            name = None
        line = line.strip()
        if not re.search(WORD, line):
            continue
        if any(re.fullmatch(rule, line) for rule in READS):
            continue
        if line.startswith("if (") and not re.search(WORD, re.sub(REF + r" [!=]= 0", "0", line)):
            continue
        yield name, line


def test_occupancy():
    from collections import Counter
    expected = Counter()
    pools = ["class20", "class40", "class60", "child_effect", "class80", "classC0", "classE0"]
    for i, pool in enumerate(pools):
        word = f"Pool_{pool}_in_use"
        suffix = ["class20_actor", "class40_actor", "class60_actor", "child_effect_slot",
                  "small_effect", "classC0_object", "classE0_object"][i]
        path = "main/pool_alloc.c" if i < 4 else "main/pool_bearing.c"
        lhs = word + ("[bank_index]" if i == 4 else "")
        for variant in (["", "_at"] if i == 6 else [""]):
            expected[path, "Pool_take_"+suffix+variant, lhs+" |= (1u << 31) >> slot_index;"] += 1
        expected["main/actor_math.c", "Pool_reset_actor_pools", word+"[0] = 0;"] += 1
        pending = ["3c0", "5a4", "32x10c", "16x10c", "48_bank0", "24", "50"][i]
        for bank in (["[0]", "_word"] if i == 4 else ["", ""]):
            expected["main/pool_bearing.c", "Pool_flush_pending_frees",
                     word+bank+" &= ~pending_"+pending+";"] += 1
    expected["main/pool_bearing.c", "Pool_flush_pending_frees",
             "Pool_class80_in_use_high &= ~pending_48_bank1;"] = 2
    expected["main/actor_math.c", "Pool_reset_actor_pools", "Pool_class80_in_use_high[0] = 0;"] = 1
    expected["main/actor_math.c", "Stage_spawn_entry_list",
             "Pool_player_in_use |= (1u << 31) >> entry->h2.b[1];"] = 1
    expected["main/actor_math.c", "Pool_apply_flags", "Pool_player_in_use &= ~((1u << 31) >> i);"] = 1
    expected["main/actor_actions.c", "Actor_stage_reset", "Pool_player_in_use[0] = 1u << 31;"] = 1
    intro = "ovl/st00/stage_entry_and_intro_cues.c"
    expected[intro, "Stg_entry_setup", "Pool_player_in_use = 1u << 31;"] = 1
    actual = Counter()
    calls = Counter()
    for folder in ("main", "ovl"):
        for file in (ROOT/"src"/folder).rglob("*.c"):
            source = file.read_text()
            path = file.relative_to(ROOT/"src").as_posix()
            if "_in_use" in source or "\\\n" in source:
                actual.update((path, name, statement) for name, statement in writes(source))
            calls.update(re.findall(r"\b(?:Actor|Player)_stage_reset\s*\(", source))
    assert actual == expected, (actual-expected, expected-actual)
    # The player flag in Actor_stage_reset is covered by Game_init_state's
    # full reset. Reject additional callers as well as missing hooks.
    assert calls == {"Actor_stage_reset(": 3, "Player_stage_reset(": 3}
    game = (ROOT/"src/main/game_states.c").read_text()
    assert re.search(r"Pool_reset_actor_pools\(1\);[\s\S]*?Player_stage_reset\(restore_mode\);", game)
    actor = (ROOT/"src/main/actor_math.c").read_text()
    for hook in ("key_reset, with_players, Player_work", "key_take, player, 0", "key_free, player"):
        assert actor.count("PC_HOOK("+hook+");") == 1
    assert "PC_HOOK(key_take, pl, 0);" in (ROOT/"src"/intro).read_text()
    assert (ROOT/"src/main/pool_bearing.c").read_text().count("PC_HOOK(key_free,") == 7


def test_unlisted_writes():
    for expr in ("Pool_class20_in_use = 1;", "Pool_class80_in_use[1]++;",
                 "++Pool_class60_in_use;", "f(&Pool_player_in_use);",
                 "Pool_class20_in_use = Pool_class40_in_use;",
                 "Pool_player_in_use /* hidden */\n |= 1;"):
        assert list(writes("void unexpected(void) {\n"+expr+"\n}"))


def test_control():
    import runpy
    import pytest
    control = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["control"]
    other = b"PC_HOOK(other);\n"
    assert control(other+b"  PC_HOOK(key_cut);\n") == other
    for bad in (other, b"if (x) PC_HOOK(key_cut);\n", b"PC_HOOK(key_cut); f();"):
        with pytest.raises(ValueError):
            control(bad)


def test_movement(monkeypatch):
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    values = [0, 1, 0, -6000, 0, 0, -12000, 0, 0, -6000, 0, 0, -6000, 0]
    assert check["movement"](values) == (0, 0, True, 0)
    values[7] = 1302
    values[-1] = 651
    assert check["movement"](values) == (651, 651, True, 0)
    assert check["p95"]({0: 18, 33: 1, 651: 1}) == 33
    summary = (b"kind 40/05 2/2 pairs=1 changed=0\n"
               b"retake pass=2 last=1 slot=81 kind=80 site=4 spawn=7 gen=8\n"
               b"miss new=1 cut=0 area=0 load=0 absent=0 model=0 kind=0 draw=0 total=1 retakes=1 consecutive=1\n"
               b"N8 frames=2 samples=2 matches=1 no_previous=1 failures=0\n")
    line = b"pair 40/05 1 2 40 0 0 7 7 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
    monkeypatch.setitem(check["require_audit"].__globals__, "LIMITS", {"40/05": (32, 128)})
    monkeypatch.setitem(check["require_audit"].__globals__, "REVIEWED", {})
    check["require_audit"](line + summary)
    for bad in (summary, line*2+summary, line, line+b"pair bad\n"+summary,
                line+summary.replace(b"slot=81", b"slot=00"),
                line+summary.replace(b"absent=0", b"absent=1"),
                line+summary.replace(b"retakes=1", b"retakes=2"),
                line+summary.replace(b"pairs=1", b"pairs=0")):
        with pytest.raises(ValueError) as error:
            check["require_audit"](bad)
        print(error.value)


def test_placement():
    import runpy
    classify = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["classify"]
    for shift in (0, 1):
        for delta, expected in ((32, "ordinary"), (33, "moving"), (192, "moving"),
                                (193, "snap"), (651, "snap"), (786, "snap")):
            raw = delta << shift
            assert classify(raw / (1 << shift), delta, 32, 32) == expected
    assert classify(4, 4, 0, 0) == "snap"
    assert classify(1, 0, 0, 0) == "articulation"
    assert classify(0, 786, 32, 32) == "snap"


def test_refill(tmp_path):
    import runpy
    guard = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["root_guard"]
    source = tmp_path / "observer.c"
    source.write_text('#include "keys.c"\n' + guard() +
                      '#define N8_AUDIT\n#define N8_REFILL\n#include "interp_keys.c"\n')
    exe = tmp_path / "observer"
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                    "-I", ROOT/"include", "-I", ROOT/"tests",
                    "-I", ROOT/"src/pc/features/interp", source, "-o", exe], check=True)
    for args, status in (([], 0), (["refill"], 2)):
        result = subprocess.run([exe, *args], stdout=subprocess.PIPE, text=True)
        print(result.stdout)
        assert result.returncode == status
        assert f"refill matches=1 failures={int(bool(args))}" in result.stdout


def capture(kind, speed, faults):
    # Forty ordinary joins and one or more replacements, same spawn on
    # both sides. Each tuple gives pass, part Z, root Z and current scale.
    rows = [(i, speed, speed, 0) for i in range(1, 41)] + faults
    pairs = "".join(f"pair {kind} {i} {tick} 40 0 0 7 7 0 {scale} 0 0 0 0 0 {part << scale} "
                    f"0 0 0 0 0 {root}\n"
                    for i, (tick, part, root, scale) in enumerate(rows, 1))
    n = len(rows)
    return (pairs + f"kind {kind} {n+1}/{n+1} pairs={n} changed=0\n"
            "retake pass=2 last=1 slot=81 kind=80 site=4 spawn=7 gen=8\n"
            "miss new=1 cut=0 area=0 load=0 absent=0 model=0 kind=0 draw=0 total=1 retakes=1 consecutive=1\n"
            f"N8 frames=26659 samples={n+1} matches={n} no_previous=1 failures=0\n").encode()


def test_wrong_join():
    import runpy
    import pytest
    audit = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["require_audit"]
    for kind, speed in [("40/05", 32), ("40/08", 1), ("20/1d", 31),
                        ("40/02", 16), ("20/0a", 160), ("00/00", 36)]:
        for root, reason in [(786, "unexpected displacement"), (0, "relative displacement")]:
            with pytest.raises(ValueError, match=reason) as error:
                audit(capture(kind, speed, [(15617, 786, root, 1)]))
            print(error.value)
    with pytest.raises(ValueError, match="unreviewed kind") as error:
        audit(capture("40/ff", 0, [(15617, 1, 1, 0)]))
    print(error.value)
    with pytest.raises(ValueError, match="wrong spawn join"):
        audit(capture("40/05", 32, []).replace(b" 7 7 ", b" 7 8 ", 1))


def test_reviewed_rows(monkeypatch):
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    audit = check["require_audit"]
    # Isolate one real rule at a time. Preserve its actual limits and count.
    for kind, speed, tick, delta, scale, n in [
            ("40/05", 32, 16190, 651, 1, 18), ("40/05", 32, 18858, 264, 0, 18),
            ("40/05", 32, 21197, 270, 0, 18), ("20/0a", 160, 18198, 1633, 0, 2),
            ("20/0a", 160, 20658, 636, 0, 2),
            ("00/00", 36, 22272, 4584, 0, 18), ("40/06", 0, 21861, 44, 0, 18),
            ("20/1f", 0, 1378, 4, 0, 1), ("20/1f", 0, 1379, 4, 0, 2)]:
        event = kind, tick, delta, bool(scale)
        monkeypatch.setitem(audit.__globals__, "LIMITS", {kind: check["LIMITS"][kind]})
        monkeypatch.setitem(audit.__globals__, "REVIEWED", {event: check["REVIEWED"][event]})
        good = [(tick, delta, delta, scale)] * n
        assert audit(capture(kind, speed, good))[event] == n
        for bad in ([], good[:-1], good * 2, [(tick-1, delta, delta, scale)],
                    [(tick, delta+1, delta+1, scale)], [(tick, delta, delta, 1-scale)]):
            with pytest.raises(ValueError, match="snap count|unexpected displacement") as error:
                audit(capture(kind, speed, bad))
            print(error.value)


def test_motion_edges(monkeypatch):
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    audit = check["require_audit"]
    monkeypatch.setitem(audit.__globals__, "REVIEWED", {})
    for kind, (speed, limit) in check["LIMITS"].items():
        monkeypatch.setitem(audit.__globals__, "LIMITS", {kind: (speed, limit)})
        edge = min(6*speed, 256)
        for scale in (0, 1):
            # Opposite directions catch subtraction of lengths instead of vectors.
            audit(capture(kind, speed, [(42, edge-limit, edge, scale)]))
            for part, root, reason in [(edge-limit-1, edge, "relative displacement"),
                                       (edge+1, edge+1, "unexpected displacement")]:
                with pytest.raises(ValueError, match=reason) as error:
                    audit(capture(kind, speed, [(42, part, root, scale)]))
                print(error.value)


def test_store_notes(capsys):
    """The causes of the listed snaps: the named store must have run on that pass, and no other candidate."""
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    notes, passes = check["notes"], (18198, 20658, 22272)
    good = (b"note pass=20478 opening_flight_scene.c:711\nnote pass=20658 opening_flight_scene.c:778\n"
            b"note pass=22272 area_spawns_and_forest_scenes.c:970\nnote pass=22441 area_spawns_and_forest_scenes.c:1005\n")
    notes(good, passes)
    out = capsys.readouterr().out
    assert "store-at 22272 ['area_spawns_and_forest_scenes.c:970']" in out and "store-at 18198 []" in out
    assert "store opening_flight_scene.c:750 runs 0" in out
    for what, bad in {
            "the named store ran on another pass": good.replace(b"pass=22272", b"pass=22270"),
            "another candidate ran there too": good + b"note pass=22271 area_spawns_and_forest_scenes.c:1097\n",
            "a store at the pass listed as unknown": good + b"note pass=18198 opening_flight_scene.c:750\n",
            "a label nobody planted": good + b"note pass=5 elsewhere.c:1\n",
            "no notes at all": b""}.items():
        with pytest.raises(ValueError):
            notes(bad, passes)
        print("red:", what)
    with pytest.raises(ValueError):
        notes(good, (18198, 20658))


def scene_fixture(tmp_path):
    """One entry as the manifest states it, a run's output and state log that meet it, and the two helpers' module."""
    import runpy
    import sys
    from types import SimpleNamespace
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import release_check as rc
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    entry = {"id": "paused", "frames": 20, "_presses": [object(), object()],
             "checks": [{"pass": 10, "facts": {"gmode": 4, "hp": 80}}, {"pass": 20, "facts": {"gmode": 3, "x": [5, 9]}}]}
    text = ("pc_game: press 1 pass:2 START down at pass=2\npc_game: press 1 pass:2 START up at pass=4\n"
            "pc_game: press 2 pass:12 START down at pass=12\npc_game: frames 20 reached\n")
    trace = tmp_path / "scene.jev"
    trace.write_text("".join(f"S pass={n} cd=1 gmode={4 if 2 < n < 13 else 3} hp=80 x=7\n" for n in range(1, 21)) +
                     "end pass=20 errors=0 midpass=0 reason=run_ended gmode=3\n")
    args = SimpleNamespace(program=tmp_path / "pc_game")
    return rc, check, entry, text, trace, args


def test_scene_outcome_is_the_release_checks_own(tmp_path, monkeypatch):
    """The last entry of a scene: every way a run can fail to do what the manifest states is refused, with twins
    that would be equal all the same (the reviewed fault: four failed saves printed ok). The expected side is the
    entry (written here by hand), never the run."""
    import pytest
    rc, check, entry, text, trace, args = scene_fixture(tmp_path)
    outcome = check["outcome"]
    assert outcome(rc, entry, args, {}, text, 0, trace) is True
    good = trace.read_text()
    never_paused = good.replace("gmode=4", "gmode=3")
    for what, kind, value, reason in [
            ("the START screen never opened (the planted failure of the scene start)", "trace", never_paused, "pass 10: gmode=3, expected 4"),
            ("the last fact's pass was never logged (the trace one pass short)", "trace",
             good.replace("S pass=20 ", "T pass=20 "), "pass 20: missing state probe"),
            ("a fact outside its range", "trace", good.replace("x=7", "x=10"), "x=10, expected"),
            ("no state log at all", "trace", None, "pass 10: missing state probe"),
            ("the run ended before its frames", "text", text.replace("frames 20 reached", "frames 19 reached"), "pass bound was not reached"),
            ("a press never went down", "text", text.replace("press 2 pass:12 START down", "press 2 pass:12 START up"), "1/2 presses went down"),
            ("the program failed", "code", 1, "process exit 1"),
            ("the program was killed", "code", -6, "process exit -6")]:
        trace.write_text(good)
        run, code = text, 0
        if kind == "trace" and value is None:
            trace.unlink()
        elif kind == "trace":
            trace.write_text(value)
        elif kind == "text":
            run = value
        else:
            code = value
        with pytest.raises(ValueError) as error:
            outcome(rc, entry, args, {}, run, code, trace)
        assert error.value.args[0][1] == "paused" and reason in error.value.args[0][2], (what, error.value)
        print("red:", what, "->", error.value.args[0][2])
    trace.write_text(good)

    # The save: the entry states two files. A card that was never written, the copied card left with its one file (the
    # second save kept from happening), a file whose seal is wrong, an unreadable card: each refused by card_error.
    # (The entry plays on from an earlier card, as support-save2 does: the file judged is the one the run writes.)
    saved = {**entry, "id": "saved", "start": "first", "card": {"files": 2}}
    card = tmp_path / "saved-2.0.mcd"
    cards = {"saved": tmp_path / "saved.mcd"}
    files = []
    monkeypatch.setattr(rc.savesum_check, "check_card", lambda data: list(files))
    one, two = ("BASLUS-00603-DASH00", []), ("BASLUS-00603-DASH01", [])
    for what, there, rows, reason in [
            ("the card was never written", False, [one, two], "2.0 card saved-2.0.mcd was not written"),
            ("only the first file: the second save did not happen", True, [one], "card entries ['BASLUS-00603-DASH00'], expected"),
            ("a third file", True, [one, two, ("BASLUS-00603-DASH02", [])], "card entries"),
            ("the second file's seal is wrong", True, [one, ("BASLUS-00603-DASH01", [3])], "invalid save seal")]:
        files[:] = rows
        card.unlink(missing_ok=True)
        if there:
            card.write_bytes(b"card")
        with pytest.raises(ValueError) as error:
            outcome(rc, saved, args, cards, text, 0, trace)
        assert reason in error.value.args[0][2], (what, error.value)
        print("red:", what, "->", error.value.args[0][2])
    files[:] = [one, two]
    assert outcome(rc, saved, args, cards, text, 0, trace) is True
    monkeypatch.undo()
    card.write_bytes(b"not a card image")                   # the real reader: a card of the wrong size is an error, not a pass
    with pytest.raises(ValueError, match="131,072"):
        outcome(rc, saved, args, cards, text, 0, trace)

    # A played-on card (the scene save; found by running it): the program writes the 2.0 sibling of the copy it is
    # given, never the copy. The judged file is the sibling: the copy with both files beside a sibling with one (or
    # none) is refused, and only the sibling's two files pass. A sibling of an earlier run is removed before a run.
    played = {**saved, "id": "played", "start": "saved"}
    made = {**entry, "id": "made", "card": {"generate": True, "at": 19, "files": 1}}
    copy, sibling = tmp_path / "scene-played.mcd", tmp_path / "scene-played-2.0.mcd"
    cards = {"saved": card, "played": copy}
    assert check["card_written"](played, cards) == sibling and check["card_written"](made, {"made": card}) == card
    assert check["card_written"](entry, {}) is None
    real = rc.savesum_check.check_card
    monkeypatch.setattr(rc.savesum_check, "check_card", lambda data: [one, two] if data == b"two" else [one])
    copy.write_bytes(b"two")
    with pytest.raises(ValueError, match="2.0 card scene-played-2.0.mcd was not written"):
        outcome(rc, played, args, cards, text, 0, trace)
    sibling.write_bytes(b"one")
    with pytest.raises(ValueError) as error:
        outcome(rc, played, args, cards, text, 0, trace)
    assert "card entries ['BASLUS-00603-DASH00'], expected" in error.value.args[0][2]
    print("red: the copy holds two files, the card the run wrote one ->", error.value.args[0][2])
    copy.write_bytes(b"one")
    sibling.write_bytes(b"two")
    assert outcome(rc, played, args, cards, text, 0, trace) is True
    lock = tmp_path / "scene-played-2.0.mcd.lock"
    lock.write_bytes(b"")
    assert check["card_fresh"](played, cards) == sibling and not sibling.exists() and not lock.exists() and copy.exists()
    with pytest.raises(ValueError, match="2.0 card scene-played-2.0.mcd was not written"):       # after the removal an unsaved run cannot pass
        outcome(rc, played, args, cards, text, 0, trace)
    assert check["card_fresh"](entry, {}) is None
    for what, bad, where in [("a card entry from a new game that does not make its card", {**played, "start": "new_game"}, cards),
                             ("a source that is a 2.0 name already", played, {"played": sibling})]:
        with pytest.raises(ValueError, match="neither makes it nor starts from one"):
            check["card_written"](bad, where)
        print("red:", what)
    monkeypatch.setattr(rc.savesum_check, "check_card", real)

    # An entry that makes its card: the save line is its end, not the frame line.
    with pytest.raises(ValueError, match="save did not succeed"):
        outcome(rc, made, args, {"made": card}, text, 0, trace)


def test_scene_states_what_it_judged(tmp_path):
    """The scene's line: what the entry states, or that it states nothing (then never `ok`); the trace of a leg that
    ends by itself; the accepted end lines (closed list: one `end` line, no error, reason run_ended)."""
    import pytest
    rc, check, entry, text, trace, args = scene_fixture(tmp_path)
    stated, scene_states, states = check["stated"], check["scene_states"], check["states"]
    assert stated(entry) == "4 facts at passes [10, 20]"
    assert stated({**entry, "card": {"files": 2}}) == "4 facts at passes [10, 20]; card files 2"
    assert stated({"id": "card only", "card": {"files": 1}}) == "card files 1"
    assert stated({"id": "windows only", "windows": [19]}) is None and stated({"id": "nothing", "checks": []}) is None
    good = trace.read_text()
    # a run bound by 19 frames holds 20 lines (the top of pass 20 is logged before the bound ends the run)
    assert len(scene_states(trace, 19, 20)) == 20 and len(scene_states(trace, 22, 18)) == 20
    for what, frames, least, body in [
            ("fewer passes than the least", 21, 21, good),
            ("more passes than the entry's frames and one", 18, 10, good),
            ("ended by an end pass, not by itself", 20, 20, good.replace("reason=run_ended", "reason=end_pass")),
            ("ended by an abort", 20, 20, good.replace("reason=run_ended", "reason=abort")),
            ("an error counted", 20, 20, good.replace("errors=0", "errors=1")),
            ("ended inside a pass", 20, 20, good.replace("midpass=0", "midpass=1")),
            ("no end line", 20, 20, good.rsplit("end pass", 1)[0]),
            ("two end lines", 20, 20, good + "end pass=20 errors=0 midpass=0 reason=run_ended gmode=3\n"),
            ("the end line names another pass", 20, 20, good.replace("end pass=20", "end pass=21")),
            ("a pass missing", 20, 10, good.replace("S pass=7 cd=1 gmode=4 hp=80 x=7\n", "")),
            ("passes out of order", 20, 20, good.replace("S pass=7 ", "S pass=0 ").replace("S pass=8 ", "S pass=7 ").replace("S pass=0 ", "S pass=8 ")),
            ("no pass at all", 20, 0, "end pass=0 errors=0 midpass=0 reason=run_ended gmode=3\n")]:
        trace.write_text(body)
        with pytest.raises(ValueError):
            scene_states(trace, frames, least)
        print("red:", what)
    trace.unlink()
    with pytest.raises(OSError):
        scene_states(trace, 20, 20)
    # the other callers' form is as it was: a stated count and the end pass's own reason
    trace.write_text(good.replace("reason=run_ended", "reason=end_pass"))
    assert len(states(trace, 20)) == 20
    with pytest.raises(ValueError):
        states(trace, 19)


def test_scene_plants_are_real_presses():
    """The planted failures name scenes of the list, and leave out no more presses than their entries have after the
    press that starts the game (the manifest is the source of the counts, not the table)."""
    import runpy
    import sys
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import release_check as rc
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    doc, _ = rc.load(charged=True)
    entries = {e["id"]: e for e in doc["milestones"]}
    assert set(check["SCENE_PLANTS"]) == {"start", "save"}
    for name, (drop, reason) in check["SCENE_PLANTS"].items():
        entry = entries[check["SCENES"][name][0]]
        assert 0 < drop < len(entry["_presses"]) and reason
    for name, scene in check["SCENES"].items():
        entry = entries[scene[0]]
        assert check["stated"](entry), name                 # every scene of the list states an outcome today
        least = scene[2] if len(scene) > 2 else entry["frames"] + 1
        assert max(c["pass"] for c in entry["checks"]) <= entry["frames"] and least <= entry["frames"] + 1


def test_the_ten_largest_kinds_must_move_in_their_scenes():
    """require_models on the observer's own line format (`capture` below it all prints the same `pair` line as tests/interp_keys.c)."""
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    judge, scenes = check["require_models"], check["SCENE_MODELS"]
    rows = check["game_limits"]()
    assert sum(map(len, scenes.values())) == 10 and set(scenes) <= set(check["SCENES"])
    assert {k for kinds in scenes.values() for k in kinds} <= set(rows)

    def pair(kind, x, part=0, spawn="7 7"):
        return f"pair {kind} 1 50 41 0 0 {spawn} 0 0 0 0 0 {x + part} 0 0 0 0 0 {x} 0 0\n".encode()
    root, part, _ = rows["40/12"]
    good = pair("40/12", root, part) + pair("40/12", 0) + pair("20/00", 9999)
    judge("airship", good, rows)
    for output, why in [(b"", "not there"), (pair("40/12", 0), "does not move"), (good + pair("20/00", 1, spawn="7 8"), "another model"),
                        (pair("40/12", root + 1), "does not move"), (pair("40/12", 0, part + 1), "does not move"),
                        (good + pair("40/12", root + 1), "does not move")]:
        with pytest.raises(ValueError, match=why):
            judge("airship", output, rows)
    with pytest.raises(ValueError, match="no row"):
        judge("airship", good, {k: v for k, v in rows.items() if k != "40/12"})
    judge("attack", b"", rows)          # a scene that names no kind
    # the lake's e0/2f and 80/10 never leave their place: joined is enough for them, for the other three it is not; every wrong kind is named
    assert [k for k in scenes["lake"] if rows[k][:2] == (1, 1)] == ["e0/2f", "80/10"]
    moving = b"".join(pair(k, 1) for k in ("60/12", "40/0b", "40/17"))
    still = pair("e0/2f", 0) + pair("80/10", 0)
    judge("lake", moving + still, rows)
    for output, kinds in [(moving + pair("80/10", 0), ["e0/2f"]), (moving + still + pair("e0/2f", 2), ["e0/2f"]),
                          (moving + still + pair("80/10", 0, 2), ["80/10"]), (still, ["60/12", "40/0b", "40/17"]),
                          (still + b"".join(pair(k, 0) for k in ("60/12", "40/0b", "40/17")), ["60/12", "40/0b", "40/17"])]:
        with pytest.raises(ValueError) as refused:
            judge("lake", output, rows)
        assert [w[2] for w in refused.value.args[0]] == kinds
    with pytest.raises(ValueError, match="is not read"):
        check["game_limits"]("static const unsigned limits[][5] = {{0x4012,1,2,3}, {0x4013,1,A,3}};")
