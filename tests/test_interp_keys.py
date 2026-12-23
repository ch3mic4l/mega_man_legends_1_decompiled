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
