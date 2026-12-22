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


def test_movement():
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    values = [0, 1, 0, -6000, 0, 0, -12000, 0, 0, -6000, 0, 0, -6000, 0]
    assert check["movement"](values) == (0, 0, True)
    values[7] = 1302
    values[-1] = 651
    assert check["movement"](values) == (651, 651, True)
    assert check["p95"]({0: 18, 33: 1, 651: 1}) == 33
    summary = (b"kind 40/05 2/2 pairs=1 changed=0\n"
               b"retake pass=2 last=1 slot=81 kind=80 site=4 spawn=7 gen=8\n"
               b"miss new=1 cut=0 area=0 load=0 absent=0 model=0 kind=0 draw=0 total=1 retakes=1 consecutive=1\n"
               b"N8 frames=2 samples=2 matches=1 no_previous=1 failures=0\n")
    line = b"pair 40/05 1 2 40 0 0 7 7 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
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


def test_wrong_join():
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    # Different spawns 40 and 41, with 786 units between the roots and
    # between the normalized origins. Even a high kind speed cannot join them.
    wrong = b"pair 40/05 1 15617 41 0 0 40 41 0 1 0 0 0 0 0 1572 0 0 0 0 0 786\n"
    summary = b"kind 40/05 2/2 pairs=1 changed=0\nN8 frames=2 samples=2 matches=1 failures=0\n"
    with pytest.raises(ValueError, match="wrong spawn join") as error:
        check["require_audit"](wrong + summary)
    print(error.value)
    ordinary = b"".join(f"pair 40/05 {i} {i} 40 0 0 40 40 0 0 0 0 0 0 0 32 0 0 0 0 0 32\n".encode()
                        for i in range(1, 20))
    forged = wrong.replace(b" 1 15617 41 0 0 40 41 ", b" 20 15617 40 0 0 40 40 ")
    totals = (b"kind 40/05 21/21 pairs=20 changed=0\n"
              b"retake pass=2 last=1 slot=81 kind=80 site=4 spawn=7 gen=8\n"
              b"miss new=1 cut=0 area=0 load=0 absent=0 model=0 kind=0 draw=0 total=1 retakes=1 consecutive=1\n"
              b"N8 frames=21 samples=21 matches=20 no_previous=1 failures=0\n")
    with pytest.raises(ValueError, match="unexpected displacement") as error:
        check["require_audit"](ordinary + forged + totals)
    print(error.value)
