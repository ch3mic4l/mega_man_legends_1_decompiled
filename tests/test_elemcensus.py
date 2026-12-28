"""tools/pc/elemcensus.py: the table of every place that queues a shadow, a sprite or a line, and its checks."""
from pathlib import Path
import re
import shutil
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import elemcensus  # noqa: E402

HEAD = "void Effect_take_sprite_primitive(void);\nvoid Shadow_queue_actor(int *r, int a, int b, int c);\n" \
       "void Shadow_queue_at_ground(int *v, int a, int b, int c);\n"


def tree(tmp_path, body, name="src/ovl/st99/thing.c"):
    for folder in ("src/main", "src/ovl/st99", "docs/design-2.0"):
        (tmp_path / folder).mkdir(parents=True, exist_ok=True)
    (tmp_path / "src/main/other.c").write_text("void Other(void) {\n}\n")
    (tmp_path / name).write_text(HEAD + body)
    return tmp_path


def run(tmp_path, body, **more):
    rows, errors, totals, asm, squares = elemcensus.census(tree(tmp_path, body, **more))
    return rows, errors


GOOD = """void Thing_step(int *rec) {
    int i;
    PC_HOOK(key_part, 0);
    p = Effect_take_sprite_primitive();
    if (rec[0]) {
        Shadow_queue_actor(rec, 1, 2, 3);
    }
    for (i = 0; i < 3; i++) {
        PC_HOOK(key_part, i);
        Shadow_queue_at_ground(rec + i, 1, 2, 3);
    }
    do {
        Shadow_queue_at_ground(rec, 4, 5, 6);
    } while (0);
}
"""


def test_rows(tmp_path):
    rows, errors = run(tmp_path, GOOD)
    assert errors == []
    got = [(r["line"], r["function"], r["writer"], r["loops"], r["conds"], r["identity"]) for r in rows]
    assert got == [(7, "Thing_step", "Effect_take_sprite_primitive", 0, 0, "declared: part 0"),
                   (9, "Thing_step", "Shadow_queue_actor", 0, 1, "the record"),
                   (13, "Thing_step", "Shadow_queue_at_ground", 1, 0, "declared: part i"),
                   (16, "Thing_step", "Shadow_queue_at_ground", 0, 0, "withheld: no declaration")]
    assert [r["first"] for r in rows] == ["", "rec", "rec + i", "rec"]
    assert elemcensus.per_pass(rows[2]) == "several (in a loop)" and elemcensus.per_pass(rows[3]) == "one a call"


# what is planted -> the E line it must print. Each body differs from GOOD in the one thing named.
FAULTS = {
    "the call under an if of its own after the declaration": (
        GOOD.replace("    p = Effect_take_sprite_primitive();", "    if (rec[1]) p = Effect_take_sprite_primitive();"), "E1"),
    "the call in a condition after the declaration": (
        GOOD.replace("    p = Effect_take_sprite_primitive();", "    p = rec[1] ? Effect_take_sprite_primitive() : 0;"), "E1"),
    "another statement between declaration and call": (
        GOOD.replace("    p = Effect_take_sprite_primitive();", "    rec[2] = 1;\n    p = Effect_take_sprite_primitive();"), "E2"),
    "a declaration before a record's shadow": (
        GOOD.replace("        Shadow_queue_actor(rec, 1, 2, 3);", "        PC_HOOK(key_part, 1);\n        Shadow_queue_actor(rec, 1, 2, 3);"), "E2"),
    "a declaration with nothing after it": (GOOD.replace("    } while (0);\n", "    } while (0);\n    PC_HOOK(key_part, 4);\n"), "E2"),
    "a literal number in a loop": (GOOD.replace("PC_HOOK(key_part, i);", "PC_HOOK(key_part, 7);"), "E3"),
    "a literal number in a goto loop": (
        GOOD.replace("    PC_HOOK(key_part, 0);", "again:\n    PC_HOOK(key_part, 0);").replace(
            "    do {", "    if (rec[3]) goto again;\n    do {"), "E3"),
    "the writer's address taken": (GOOD.replace("    do {", "    rec[4] = (int)Shadow_queue_actor;\n    do {"), "E5"),
    "the writer in a #define": ("#define QUEUE() Effect_take_sprite_primitive()\n" + GOOD, "E5"),
    "a new append to the queue": (GOOD.replace("    do {", "    Effect_sprite_queue_count = n + 1;\n    do {"), "E6"),
    "a brace that does not close": (GOOD.replace("    } while (0);\n", ""), "E7"),
    "an #if that does not close": (GOOD + "#ifdef NON_MATCHING\n", "E7"),
    "a call outside any function": (GOOD + "int x = Shadow_queue_actor;\n", "E7"),
}


@pytest.mark.parametrize("what", list(FAULTS))
def test_planted_fault(tmp_path, what):
    body, code = FAULTS[what]
    assert body != GOOD
    rows, errors = run(tmp_path, body)
    print(what, "->", errors)
    assert any(f" {code} " in e for e in errors), errors


def test_same_place_twice(tmp_path):
    """Two files of one name with a declaration on the same line are one place to the store: E4."""
    root = tree(tmp_path, GOOD)
    (root / "src/ovl/st98").mkdir()
    (root / "src/ovl/st98/thing.c").write_text(HEAD + GOOD)
    rows, errors, *_ = elemcensus.census(root)
    assert sum(" E4 " in e for e in errors) >= 2, errors
    (root / "src/ovl/st98/thing.c").write_text("\n" + HEAD + GOOD)
    assert elemcensus.census(root)[1] == []


def test_arms_and_comments(tmp_path):
    """The PC build's arm is listed, the other is counted and not listed; a name in a comment or a string is counted."""
    body = GOOD.replace("    do {", """#ifdef NON_MATCHING
    Shadow_queue_actor(rec, 7, 7, 7);
#else
    Shadow_queue_actor(rec, 8, 8, 8);
    Shadow_queue_actor(rec, 9, 9, 9);
#endif
#ifndef VERSION_PC
    Shadow_queue_at_ground(rec, 8, 8, 8);
#endif
#ifdef SOMETHING_ELSE
    Shadow_queue_at_ground(rec, 5, 5, 5);
#endif
    /* Shadow_queue_actor(rec, 0, 0, 0); */
    s = "Shadow_queue_actor(";
    do {""")
    rows, errors, totals, asm, squares = elemcensus.census(tree(tmp_path, body))
    assert errors == []
    assert [r["first"] for r in rows if r["writer"] == "Shadow_queue_actor"] == ["rec", "rec"]
    assert [(r["arm"]) for r in rows if "5, 5, 5" in (tmp_path / r["file"]).read_text().splitlines()[r["line"] - 1]] == ["either"]
    assert totals["hidden"] == 3 and totals["commented"] == 2 and totals["declared"] == 3


def test_count_check(monkeypatch):
    """E8: the rows, the prototypes, the comments and the hidden arms must add up to the names in the raw text, which
    are counted by plain search. A pattern that misses a writer loses its rows, and the count says so."""
    assert elemcensus.scan("src/ovl/st99/thing.c", HEAD + GOOD)[1] == []
    monkeypatch.setattr(elemcensus, "NAME", re.compile(r"\b(Shadow_queue_actor|Effect_take_sprite_primitive)\b"))
    rows, errors, _ = elemcensus.scan("src/ovl/st99/thing.c", HEAD + GOOD)
    assert len(rows) == 2 and any(" E8 Shadow_queue_at_ground: 3 in the text, 0 accounted for" in e for e in errors), errors
    assert elemcensus.raw_count("Shadow_queue_actor_unclamped(x); xShadow_queue_actor(); Shadow_queue_actor (r);") == {
        "Shadow_queue_actor_unclamped": 1, "Shadow_queue_actor": 1}


def twin_hidden(text):
    """The test's own count of writer names the PC build does not compile or that stand in comments (written apart from
    the tool's: line by line, the two conditions the game C uses)."""
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n") + ("@" * len(elemcensus.NAME.findall(m[0]))), text, flags=re.S)
    text = re.sub(r"//.*", lambda m: "@" * len(elemcensus.NAME.findall(m[0])), text)
    commented = text.count("@")
    hidden, stack = 0, []
    for line in text.split("\n"):
        word = line.split()
        if line.startswith("#if"):
            name = word[1] if len(word) > 1 else ""
            known = word[0] in ("#ifdef", "#ifndef") and name in ("NON_MATCHING", "VERSION_PC")
            stack.append((word[0] == "#ifdef") if known else None)
        elif line.startswith("#else") and stack:
            stack[-1] = None if stack[-1] is None else not stack[-1]
        elif line.startswith("#endif") and stack:
            stack.pop()
        elif False in stack:
            hidden += len(elemcensus.NAME.findall(line))
    return commented, hidden


def test_no_files_is_not_clean(tmp_path):
    assert any("E7" in e for e in elemcensus.census(tmp_path)[1])
    assert elemcensus.main(["--root", str(tmp_path)]) == 1


def test_stale_table(tmp_path, capsys):
    root = tree(tmp_path, GOOD)
    assert elemcensus.main(["--root", str(root)]) == 1 and "not this tree's table" in capsys.readouterr().out
    assert elemcensus.main(["--root", str(root), "--write"]) == 0
    assert elemcensus.main(["--root", str(root), "--check"]) == 0
    text = (root / elemcensus.DOC).read_text()
    assert "| ovl/st99/thing.c:13 | `Thing_step` | `at_ground` | `rec + i` | several (in a loop) | conditional | declared: part i |" in text
    # one call fewer in the tree: the committed table is stale
    (root / "src/ovl/st99/thing.c").write_text(HEAD + GOOD.replace("        Shadow_queue_actor(rec, 1, 2, 3);\n", ""))
    assert elemcensus.main(["--root", str(root)]) == 1


def test_this_tree():
    """The committed table is this tree's, with no finding; the figures the rule rests on."""
    rows, errors, totals, asm, squares = elemcensus.census(ROOT)
    assert errors == [], errors[:5]
    assert (ROOT / elemcensus.DOC).read_text() == elemcensus.render(rows, totals, asm, squares)
    declared = sorted((r["file"], r["function"], r["writer"], r["part"]) for r in rows if r["part"] is not None)
    assert declared == [("src/main/stage_fx.c", "Stage_pickup_update", "Effect_take_sprite_primitive", "0"),
                        ("src/ovl/st02/flight_motion.c", "St02_step_tumbling_arc_fx", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st05/stage_objects.c", "St05_step_attack_actor_shadow", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st05/stage_objects.c", "St05_step_attack_actor_shadow", "Shadow_queue_at_ground", "i"),
                        ("src/ovl/st05/stage_objects.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st06/charge_and_path_actors.c", "St06_step_actor_with_variant_dispatch", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st06/flyers_and_routes.c", "Stg_update_flyer", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st06/route_and_puff_fx.c", "Stg_step_jittered_quad_effect", "Effect_take_sprite_primitive", "point + (shade_index & 8) * 2"),
                        ("src/ovl/st06/timed_motion_actors.c", "St06_step_timed_motion_actor", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st0a/boss_exit.c", "St0a_update_scaled_model", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st0a/shots_and_particles.c", "St0a_woods_homing_object_obj_call", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st0a/shots_and_particles.c", "Stg_ring_rows_emit_expand", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st0a/shots_and_particles.c", "Stg_ring_rows_emit_fade", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st0a/shots_and_particles.c", "Stg_row_prims_emit", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st0a/shots_and_particles.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st0b/effects_and_shots.c", "St0b_draw_homing_trail_quads", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st0b/effects_and_shots.c", "Stg_homing_shot_draw_quads", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st0b/effects_and_shots.c", "Stg_object_step_then_fill_packet", "Effect_take_sprite_primitive", "0"),
                        ("src/ovl/st0b/effects_and_shots.c", "Stg_ring_rows_emit_expand", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st0b/effects_and_shots.c", "Stg_ring_rows_emit_fade", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st0b/effects_and_shots.c", "Stg_row_prims_emit", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st0c/turning_and_leashed_actors.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st0e/ruins_actors.c", "Stg_hoverer_run", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st10/walker_and_shots.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st11/npcs_and_shooters.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st14/boss_and_lake_group.c", "Stg_hoverer_run", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st17/part_motion_particles.c", "St17_draw_interpolated_sparks", "Effect_take_sprite_primitive", "index"),
                        ("src/ovl/st17/point_actors_shots.c", "St17_draw_sphere_quads", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st17/point_actors_shots.c", "Stg_homing_shot_draw_quads", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st17/point_actors_shots.c", "Stg_ring_rows_emit_expand", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st17/point_actors_shots.c", "Stg_ring_rows_emit_fade", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st17/point_actors_shots.c", "Stg_row_prims_emit", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st19/proximity_actor_shots.c", "Stg_homing_shot_draw_quads", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st19/proximity_actor_shots.c", "Stg_ring_rows_emit_expand", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st19/proximity_actor_shots.c", "Stg_ring_rows_emit_fade", "Effect_take_sprite_primitive", "i"),
                        ("src/ovl/st19/proximity_actor_shots.c", "Stg_row_prims_emit", "Effect_take_sprite_primitive", "count"),
                        ("src/ovl/st19/proximity_actor_shots.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st19/sparks_and_particles.c", "St19_sparks_step_draw", "Effect_take_sprite_primitive", "spark_index + (counters[2u * spark_index] >= 0x40) * 16"),
                        ("src/ovl/st1a/boss_and_shots.c", "Stg_hoverer_run", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st1a/boss_and_shots.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st1a/effects.c", "MainGate_draw_spark_quads", "Effect_take_sprite_primitive", "spark_index"),
                        ("src/ovl/st1a/effects.c", "St1a_draw_packet_row", "Effect_take_sprite_primitive", "panelIndex"),
                        ("src/ovl/st1a/foe_combat.c", "Stg_draw_radial_bands", "Effect_take_sprite_primitive", "band + slot * 24"),
                        ("src/ovl/st1a/ground_actors.c", "MainGate_step_scripted_text_actor", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st1a/quad_actors_shutters.c", "MainGate_draw_timed_red_quad", "Effect_take_sprite_primitive", "0"),
                        ("src/ovl/st1d/enemy_shots.c", "Stg_sprite_drop_step", "Shadow_queue_at_ground", "0"),
                        ("src/ovl/st1e/sprite_scroll_textures.c", "Ending_queue_fixed_shadow", "Shadow_queue_at_ground", "0")]
    assert squares == 0 and totals["appends"] == 2
    # the names the table leaves out (comments, arms the PC build does not compile), counted a second way
    commented = hidden = 0
    for path in elemcensus.files(ROOT):
        c, h = twin_hidden(path.read_text())
        commented, hidden = commented + c, hidden + h
    assert (commented, hidden) == (totals["commented"], totals["hidden"])
    assert all(r["identity"] == "the record" for r in rows if r["writer"] in elemcensus.RECORD)
    assert all(r["arm"] == "pc" for r in rows)
    # the hook lines of the tree and the declared rows are the same lines
    lines = sum(len(re.findall(r"PC_HOOK\(key_part,", p.read_text())) for p in elemcensus.files(ROOT))
    assert lines == len(declared)


def test_tool_is_listed():
    assert "tools/pc/elemcensus.py" in (ROOT / "docs/commands/pc.md").read_text()
    assert shutil.which("python3")
