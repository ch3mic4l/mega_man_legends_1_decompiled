"""N9 element keys: the synthetic store test, its planted faults, the hook lines and the audit's judgement."""
from pathlib import Path
import re
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
INTERP = ROOT / "src/pc/features/interp"
sys.path.insert(0, str(ROOT / "tests"))
import interp_elements_game as elements  # noqa: E402


def build(tmp_path, keys, *flags):
    exe = tmp_path / "elements"
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", *flags, "-I", INTERP, "-I", ROOT / "include",
                    keys, ROOT / "tests/interp_elements.c", "-o", exe], check=True)
    return subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def test_elements(tmp_path):
    result = build(tmp_path, INTERP / "keys.c")
    assert result.returncode == 0 and result.stdout.endswith("elements ok\n"), result.stderr


SWITCH = re.compile(r'^    \[PC_KEY_(\w+)\] = \{(true|false), (NULL|"[^"\n]+")\},$', re.M)


def test_kinds_withheld(tmp_path):
    """A kind carries keys only with a real-game run that shows it right: the store's switches, the observer's own
    list and the list of runs (elements.PROVEN) say the same, a kind that is off says why, and with every switch on
    (the second build) the withheld kinds' code still joins what it should."""
    source = (INTERP / "keys.c").read_text()
    table = {name.lower(): (on == "true", why) for name, on, why in SWITCH.findall(source)}
    assert set(table) == set(elements.SITES)
    for name, (on, why) in table.items():
        assert on == (name in elements.PROVEN) and (why == "NULL") == on, (name, on, why)
    observer = (ROOT / "tests/interp_elements.c").read_text()
    listed = observer[observer.index("static const unsigned char keyed9["):]
    listed = dict(re.findall(r"\[PC_KEY_(\w+)\] = ([01])", listed[:listed.index(";")]))
    assert {name.lower(): bool(int(on)) for name, on in listed.items()} == {name: on for name, (on, _) in table.items()}
    assert all(elements.PROVEN.values()) and {"line", "square"} == set(elements.SITES) - set(elements.PROVEN)
    keys = tmp_path / "keys.c"
    keys.write_text(SWITCH.sub(lambda m: f"    [PC_KEY_{m[1]}] = {{true, NULL}},", source))
    result = build(tmp_path, keys, "-DALL_KINDS")
    assert result.returncode == 0 and result.stdout.endswith("elements ok\n"), result.stderr
    # ... and the first build is red with them on, the second with them off (each build tests its own table).
    assert build(tmp_path, keys).returncode != 0
    assert build(tmp_path, INTERP / "keys.c", "-DALL_KINDS").returncode != 0


@pytest.mark.parametrize("name", list(elements.PLANTS))
def test_planted_fault(tmp_path, name):
    """Each wrong join the real-game audit plants also fails the synthetic test."""
    keys = tmp_path / "keys.c"
    keys.write_text(elements.plant((INTERP / "keys.c").read_text(), name))
    result = build(tmp_path, keys)
    print(result.stderr)
    assert result.returncode != 0 and "Assertion" in result.stderr


def test_random_order(tmp_path):
    """Random passes (8 seeds, sprites and shadows): any element may appear, go or change place between two passes and
    each still joins only itself. The random passes alone see the first review's fault."""
    line = "random order: 6400 passes, "
    result = build(tmp_path, INTERP / "keys.c", "-DORDER_RANDOM_ONLY")
    assert result.returncode == 0 and result.stdout.startswith(line), result.stderr
    print(result.stdout)
    keys = tmp_path / "keys.c"
    keys.write_text(elements.plant((INTERP / "keys.c").read_text(), "count_identity"))
    result = build(tmp_path, keys, "-DORDER_RANDOM_ONLY")
    print(result.stderr)
    assert result.returncode != 0 and "scene: Assertion" in result.stderr and line not in result.stdout


def test_plant_anchor():
    with pytest.raises(ValueError):
        elements.plant("no anchor here", "queue_shifted")
    assert set(elements.PLANTS) == {"shadows_swapped", "queue_shifted", "queue_record_shifted", "slot_rejoined",
                                    "count_identity", "many_forgotten", "record_twice_forgotten", "declaration_waits",
                                    "twice_numbered", "kind_on", "ended_owner_refused"}
    # every plant changes the store, and fits it
    source = (INTERP / "keys.c").read_text()
    for name in elements.PLANTS:
        assert elements.plant(source, name) != source, name


# file -> hook -> lines expected. From the game's code, not from the store: nine indirect calls in the pool walks,
# two allocators, three shadow writers, one loop per queue drawer (the sprite drawer has two source arms), four handlers;
# the places that tell their elements apart (key_part, one line for each row of elements.PARTS).
HOOKS = {
    "src/main/stage_fx.c": {"key_part": 1},
    "src/ovl/st02/flight_motion.c": {"key_part": 1},
    "src/ovl/st05/stage_objects.c": {"key_part": 3},
    "src/ovl/st06/charge_and_path_actors.c": {"key_part": 1},
    "src/ovl/st06/flyers_and_routes.c": {"key_part": 1},
    "src/ovl/st06/route_and_puff_fx.c": {"key_part": 1},
    "src/ovl/st06/timed_motion_actors.c": {"key_part": 1},
    "src/ovl/st0a/boss_exit.c": {"key_part": 1},
    "src/ovl/st0a/shots_and_particles.c": {"key_part": 5},
    "src/ovl/st0b/effects_and_shots.c": {"key_part": 6},
    "src/ovl/st0c/turning_and_leashed_actors.c": {"key_part": 1},
    "src/ovl/st0e/ruins_actors.c": {"key_part": 1},
    "src/ovl/st10/walker_and_shots.c": {"key_part": 1},
    "src/ovl/st11/npcs_and_shooters.c": {"key_part": 1},
    "src/ovl/st14/boss_and_lake_group.c": {"key_part": 1},
    "src/ovl/st17/part_motion_particles.c": {"key_part": 1},
    "src/ovl/st17/point_actors_shots.c": {"key_part": 5},
    "src/ovl/st19/proximity_actor_shots.c": {"key_part": 5},
    "src/ovl/st19/sparks_and_particles.c": {"key_part": 1},
    "src/ovl/st1a/boss_and_shots.c": {"key_part": 2},
    "src/ovl/st1a/effects.c": {"key_part": 2},
    "src/ovl/st1a/foe_combat.c": {"key_part": 1},
    "src/ovl/st1a/ground_actors.c": {"key_part": 1},
    "src/ovl/st1a/quad_actors_shutters.c": {"key_part": 1},
    "src/ovl/st1d/enemy_shots.c": {"key_part": 1},
    "src/ovl/st1e/sprite_scroll_textures.c": {"key_part": 1},
    "src/main/game_states.c": {"key_step": 18},
    "src/main/model_tables.c": {"key_prim": 2, "key_element": 3, "key_end": 3},
    "src/main/shadow.c": {"key_shadow": 3, "key_element": 1, "key_end": 1},
    "src/main/world_draw.c": {"key_model": 4},
}


def test_hook_lines():
    for name, expected in HOOKS.items():
        source = (ROOT / name).read_text()
        for hook, count in expected.items():
            lines = [line for line in source.splitlines() if f"PC_HOOK({hook}" in line]
            assert len(lines) == count, (name, hook, len(lines))
            for line in lines:
                assert re.fullmatch(r"\s*PC_HOOK\(key_\w+[^;]*\);(?: /\* PS1-layout \*/)?", line), line
    # Every indirect call of the eight pool walks sits between its two step lines.
    source = (ROOT / "src/main/game_states.c").read_text()
    body = source[source.index("void Actor_step_pool_20(void) {"):source.index("void Stack_switch_scratchpad(void) {")]
    calls = re.findall(r"^\s*PC_HOOK\(key_step, (\w+)\);\n\s*PS1_FN\(ObjCallR?, .*\)\(\1\);\n\s*PC_HOOK\(key_step, 0\);$", body, re.M)
    assert len(calls) == 9 and body.count("PS1_FN(") == 9
    # Both allocators and two inline tile triggers append to the effect queue.
    writers = []
    for folder in ("main", "ovl"):
        for path in sorted((ROOT / "src" / folder).rglob("*.c")):
            text = path.read_text()
            if re.search(r"Effect_sprite_queue_count = \w+ \+ 1;", text):
                writers.append(str(path.relative_to(ROOT)))
    assert writers == ["src/main/model_tables.c", "src/ovl/st00/ruin_objects.c",
                       "src/ovl/st09/tile_triggers_and_shootables.c"]
    for path in writers[1:]:
        body = (ROOT / path).read_text().split("void Stg_tile_trigger_wait(StgRec *rec) {")[1].split("\n}")[0]
        assert body.count("PC_HOOK(overlay_sprite,") == 1
        assert "Effect_sprite_queue_count = n + 1;\n        PC_HOOK(overlay_sprite, rec, n, p, 0);" in body
    shadow = [str(p.relative_to(ROOT)) for folder in ("main", "ovl") for p in sorted((ROOT / "src" / folder).rglob("*.c"))
              if re.search(r"Shadow_queue_count\)? = ", p.read_text())]
    assert shadow == ["src/main/shadow.c"]


@pytest.mark.parametrize("anchor,fault,reason", [
    ("declare_part(file, line, part);\n    Pending", "declare_part(file, line, part ^ 1);\n    Pending", "k.part == part"),
    ("if (area != place) {\n        pc_keys_cut();", "if (area != place) {", "from == 0x7fff"),
    ("pend(queue, QUEUE, index, owner, true)", "pend(queue, QUEUE, index, stepping ? stepping : owner, true)", "k.object == a"),
    ("slot->owner[2], part, 0, mesh", "slot->owner[2], 0, 0, mesh", "k->part == i"),
])
def test_overlay_plants(tmp_path, anchor, fault, reason):
    source = (INTERP / "keys.c").read_text()
    assert source.count(anchor) == 1
    keys = tmp_path / "keys.c"
    keys.write_text(source.replace(anchor, fault))
    result = build(tmp_path, keys)
    print(result.stderr)
    assert result.returncode != 0 and "Assertion" in result.stderr and reason in result.stderr


def test_overlay_projections():
    """Check the nine shade tests against every direct RTPS/RTPT in overlay C."""
    expected = {
        "st00": ["Stg_tile_trigger_update"],
        "st09": ["Stg_tile_trigger_update", "St09_obj_squash_run_E5CC", "Stg_obj_squash_run"],
        "st0e": ["Stg_obj_squash_run"],
        "st13": ["Stg_obj_squash_run"],
        "st14": ["Stg_obj_squash_run"],
        "st1a": ["Stg_obj_squash_run", "MainGate_shade_tile_companion"],
    }
    seen = {}
    for path in (ROOT / "src/ovl").rglob("*.c"):
        source = path.read_text()
        for call in re.finditer(r"\bgte_rt(?:ps|pt)\s*\(", source):
            head = source[:call.start()].rsplit("\n}", 1)[-1]
            name, = re.findall(r"^void (\w+)\([^;\n]*\) \{", head, re.M)
            seen.setdefault(path.parent.name, []).append(name)
    assert seen == {stage: [name for name in names for _ in range(3)] for stage, names in expected.items()}


def test_observer_fits(tmp_path, monkeypatch):
    """The observer's own anchors still fit the committed game C (no game needed)."""
    import runpy
    instrument = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["instrument"]
    names = ("game_states.c", "model_tables.c", "shadow.c", "world_draw.c")
    for name in [*("src/main/" + n for n in names), *elements.PARTS]:
        (tmp_path / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / name, tmp_path / name)
    monkeypatch.chdir(tmp_path)
    elements.observe(instrument)
    counts = {name: len(re.findall(r"^\s*audit_\w+\(", (tmp_path / "src/main" / name).read_text(), re.M)) for name in names}
    assert counts == {"game_states.c": 18, "model_tables.c": 5, "shadow.c": 4, "world_draw.c": 7}
    # The dropped scene's device wraps the body shadow's declaration and call, once (elements.DROP).
    assert (tmp_path / elements.DROP_FILE).read_text().count("if (!audit_drop()) {\n        PC_HOOK(key_part, 0);\n") == 1
    assert elements.DROP_FILE in elements.PARTS
    # The observer's name of a place stands directly after the store's declaration of it and before the game's call,
    # with the same number: the two are written apart (PARTS by hand), and must still say the same.
    named = 0
    for name, calls in elements.PARTS.items():
        text = (tmp_path / name).read_text()
        for call, label, part in calls:
            found = re.findall(r"PC_HOOK\(key_part, ([^;\n]+)\);\n\s*audit_part\(\"" + re.escape(label) + r"\", ([^;\n]+)\);\n\s*"
                               + re.escape(call), text)
            assert found == [(part, part)], (name, label, found)
            named += 1
        assert text.count("audit_part(") == len(calls) + 1 and text.count("PC_HOOK(key_part,") == len(calls)
    assert named == sum(count for hooks in HOOKS.values() for hook, count in hooks.items() if hook == "key_part")
    broken = tmp_path / "src/main/game_states.c"
    broken.write_text((ROOT / "src/main/game_states.c").read_text().replace("PS1_FN(ObjCallR,", "PS1_FN(Other,"))
    with pytest.raises(ValueError):
        elements.observe(instrument)


SUMMARY = ("N9 frames=9 pairs={pairs} retakes=1 ended=0 shadow_pairs=1 queue_keyed=1 queue_pairs=1 queue_most=2 shadow_stale=0 "
           "shadow_changed=0 queue_unrecorded=0 named_keyed=0 first_gone=0 many=0 wrong_pairs=0 failures={failures}")


def capture(pairs, joined=None, failures=0, shadow=None):
    """An audit's output with `pairs` (pass, move) shadow joins of kind 00/00 and nothing else."""
    lines = [f"pair9 shadow 00/00 {i} {tick} 0 0 0 0 {step} 0 0 16 0 0 16 0 0" for i, (tick, step) in enumerate(pairs, 1)]
    n = len(pairs) if joined is None else joined
    for site in elements.SITES:
        drawn = n + 3 if site == "shadow" else 0
        row = shadow if site == "shadow" and shadow else (
            f"site9 {site} drawn={drawn} joined={n if site == 'shadow' else 0} new={1 if site == 'shadow' else 0} cut=0 "
            f"no_step_owner={1 if site == 'shadow' else 0}/{1 if site == 'shadow' else 0} no_record={1 if site == 'shadow' else 0}/"
            f"{1 if site == 'shadow' else 0} unknown_owner=0/0 full=0/0 no_identity=0/0 ambiguous=0/0 kind_withheld=0/0")
        lines.append(row)
    lines.append(SUMMARY.format(pairs=len(pairs), failures=failures))
    return ("\n".join(lines) + "\n").encode()


def test_require(monkeypatch, capsys):
    monkeypatch.setitem(elements.LIMITS, "test", {("shadow", "00/00"): 40})
    good = capture([(5, 12), (6, 40)])
    totals, sites, worst = elements.require(good, "test", measure=False)
    assert worst == {("shadow", "00/00"): 40} and sites["shadow"]["joined"] == 2 and totals["retakes"] == 1
    assert "elements9 test shadow drawn 5 joined 2 new 1" in capsys.readouterr().out
    bad = {
        "a move over the limit": capture([(5, 12), (6, 41)]),
        "a failed audit": capture([(5, 12), (6, 40)], failures=1),
        "a pair line missing": capture([(5, 12), (6, 40)], joined=3),
        "no summary": good.replace(b"N9 frames", b"N9 frame"),
        "two summaries": good + good.splitlines(True)[-1],
        "a site line missing": good.replace(b"site9 line ", b"site8 line "),
        "store and observer disagree": good.replace(b"no_record=1/1", b"no_record=1/2"),
        "counts that do not add up": good.replace(b"new=1 ", b"new=2 "),
        "an unknown site": good.replace(b"pair9 shadow 00/00 1 ", b"pair9 sparkle 00/00 1 "),
        "a short pair line": good.replace(b" 16 0 0 16 0 0\npair9", b" 16 0 0 16 0\npair9"),
        "a new reason's counts disagree": good.replace(b"ambiguous=0/0", b"ambiguous=0/1", 1),
        "a wrong pair counted by a green audit": good.replace(b"wrong_pairs=0", b"wrong_pairs=1"),
    }
    for what, output in bad.items():
        assert output != good, what
        with pytest.raises(ValueError):
            elements.require(output, "test", measure=False)
        print("red:", what)
    # A scene has no table of limits: its figures are printed, and every other doubt is as red as on a route.
    assert "scene" not in elements.LIMITS
    elements.require(capture([(5, 12), (6, 41)]), "scene", measure=False)
    assert "measure9 scene shadow 00/00 pairs 2 moved 2 max 41" in capsys.readouterr().out
    for what, output in bad.items():
        if what != "a move over the limit":
            with pytest.raises(ValueError):
                elements.require(output, "scene", measure=False)
    # A kind the table lacks, and a kind of the table the run lacks.
    with pytest.raises(ValueError):
        elements.require(good.replace(b"00/00", b"00/01"), "test", measure=False)
    monkeypatch.setitem(elements.LIMITS, "test", {("shadow", "00/00"): 40, ("sprite", "80/81"): 9})
    with pytest.raises(ValueError):
        elements.require(good, "test", measure=False)
    # A listed move passes with its cause, only at its own pass and size; a listed move the run lacks is red.
    monkeypatch.setitem(elements.LIMITS, "test", {("shadow", "00/00"): 39})
    monkeypatch.setitem(elements.REVIEWED, ("test", "shadow", "00/00", 6, 40), (1, "placed", "the planted cause"))
    elements.require(good, "test", measure=False)
    assert "listed9 test shadow 00/00 6 40 1 placed: the planted cause" in capsys.readouterr().out
    # ... and only as the class it is listed as (the capture moves x: not the ground's y), and as often as listed.
    for wrong in ((1, "ground", "x"), (2, "placed", "x"), (1, "nonsense", "x"), (1, "placed", "")):
        monkeypatch.setitem(elements.REVIEWED, ("test", "shadow", "00/00", 6, 40), wrong)
        with pytest.raises(ValueError):
            elements.require(good, "test", measure=False)
    monkeypatch.setitem(elements.REVIEWED, ("test", "shadow", "00/00", 6, 40), (1, "placed", "the planted cause"))
    # The classes, on pair values: old x y z, new x y z, then the data.
    still = [0] * 6
    assert elements.fits("shadow", "ground", 40, [5, -1, 5, 45, 32767, 5] + still)
    assert not elements.fits("shadow", "ground", 40, [5, -1, 5, 46, 32767, 5] + still)   # x moved too far with it
    assert not elements.fits("shadow", "ground", 40, [5, -1, 5, 5, 39, 5] + still)       # y inside the limit: no snap
    assert not elements.fits("sprite", "ground", 40, [5, -1, 5, 5, 99, 5] + still)       # only a shadow lies on the ground
    assert elements.fits("shadow", "placed", 40, [5, 0, 5, 5, 0, 46] + still)
    assert not elements.fits("shadow", "placed", 40, [5, 0, 5, 5, 99, 45] + still)
    for other in (capture([(5, 12), (7, 40)]), capture([(5, 12), (6, 41)]), capture([(5, 12)])):
        with pytest.raises(ValueError):
            elements.require(other, "test", measure=False)
    # A line's move counts its second end too.
    assert elements.move("line", [0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 77]) == 77
    assert elements.move("sprite", [0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 77]) == 1


def test_require_plant_and_scenes():
    out, err = SUMMARY.format(pairs=1, failures=3).encode() + b"\n", b"N9 mismatch pass=4 line=7\n"
    elements.require_plant("x", 2, out, err)
    for code, stdout, stderr in ((0, out, err), (2, out, b""), (2, b"", err), (-6, out, err),
                                 (2, out.replace(b"failures=3", b"failures=0"), err)):
        with pytest.raises(ValueError):
            elements.require_plant("x", code, stdout, stderr)
    # The wrong-neighbour fault must be seen as a wrong pair, not only as a red run.
    assert elements.WRONG_PAIR == ("count_identity",) and elements.PLANT_SCENES["count_identity"][1] == "first_gone"
    wrong = b"N9 wrong pair pass=4 shadow: the key of a part 3 is the key a part 6 had a pass before\n"
    seen = out.replace(b"wrong_pairs=0", b"wrong_pairs=2")
    elements.require_plant("count_identity", 2, seen, err + wrong)
    for stdout, stderr in ((seen, err), (out, err + wrong)):
        with pytest.raises(ValueError):
            elements.require_plant("count_identity", 2, stdout, stderr)
    full = {"retakes": 1, "shadow_pairs": 1, "queue_keyed": 1, "queue_pairs": 1, "many": 0, "first_gone": 1}
    for route in {where for where, _ in elements.PLANT_SCENES.values()}:
        elements.require_scenes(route, full, full)
    # The wrong-neighbour plant's scene is the dropped one: its figure comes from the first_dropped run, never from
    # the unplanted run, and without that run the route is refused.
    landing = elements.PLANT_SCENES["count_identity"][0]
    assert elements.GREEN == {"first_dropped": (landing, "first_gone")} and set(elements.DROPS) == {"first_dropped", "count_identity"}
    elements.require_scenes(landing, {**full, "first_gone": 0}, full)
    for dropped in (None, {**full, "first_gone": 0}):
        with pytest.raises(ValueError):
            elements.require_scenes(landing, full, dropped)
    # The dropped scene with the store as it is: green only with exit 0, on its own route, failures=0, no wrong pair,
    # and the scene counted (first_gone) on named elements.
    sites = "".join(f"site9 {s} drawn=0 joined=0 new=0 cut=0 " + " ".join(f"{r}=0/0" for r in elements.REASONS) + "\n"
                    for s in elements.SITES)
    def green(code=0, route=landing, **figures):
        line = SUMMARY.format(pairs=0, failures=figures.pop("failures", 0))
        for key, value in {"first_gone": 5, "named_keyed": 9, **figures}.items():
            assert f" {key}=0" in line, key
            line = line.replace(f" {key}=0", f" {key}={value}")
        return elements.require_green("first_dropped", code, (sites + line + "\n").encode(), route)
    assert green()["first_gone"] == 5
    for bad in (dict(code=2), dict(route="attack"), dict(first_gone=0), dict(named_keyed=0), dict(wrong_pairs=1),
                dict(failures=1)):
        with pytest.raises(ValueError):
            green(**bad)
    # Each route answers for its own plants' scenes, and only for those.
    for route, field, red in (("death", "retakes", True), ("death", "shadow_pairs", True), ("death", "queue_keyed", False),
                              ("kattelox", "queue_keyed", True), ("kattelox", "retakes", False),
                              ("death", "first_gone", False),
                              ("boss", "queue_pairs", True), ("death", "queue_pairs", False)):
        try:
            elements.require_scenes(route, {**full, field: 0}, full)
            assert not red, (route, field)
        except ValueError:
            assert red, (route, field)
    # A scene without a plant answers for none; a route of the verdict run must have one.
    elements.require_scenes("elsewhere", full)
    elements.LIMITS["elsewhere"] = {}
    try:
        with pytest.raises(ValueError):
            elements.require_scenes("elsewhere", full)
    finally:
        del elements.LIMITS["elsewhere"]
    # A route that holds the scene of a synthetic-only plant makes it a game plant: red until moved.
    for route in ("death", "kattelox", "elsewhere"):
        with pytest.raises(ValueError):
            elements.require_scenes(route, {**full, "many": 1})
    assert elements.PLANT_SCENES["queue_shifted"] == ("boss", "queue_pairs") and "queue_shifted" not in elements.SYNTHETIC_ONLY
    assert set(elements.PLANT_SCENES) | set(elements.SYNTHETIC_ONLY) == set(elements.PLANTS)
    assert not set(elements.PLANT_SCENES) & set(elements.SYNTHETIC_ONLY)
    # Every plant's route exists: one of the two routes, or a scene of the game run.
    import runpy
    scenes = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["SCENES"]
    assert {where for where, _ in elements.PLANT_SCENES.values()} <= set(elements.LIMITS) | set(scenes)
    assert not set(elements.LIMITS) & set(scenes)


def test_limits_cover_both_routes():
    assert set(elements.LIMITS) == {"kattelox", "death"}
    for route, table in elements.LIMITS.items():
        assert table, route
        for (site, kind), limit in table.items():
            assert site in elements.SITES and re.fullmatch(r"[0-9a-f]{2}/[0-9a-f]{2}", kind) and limit >= 0
    for (route, site, kind, tick, step), (count, cause, text) in elements.REVIEWED.items():
        assert step > elements.LIMITS[route][site, kind] and count >= 1 and cause in ("ground", "placed", "unknown") and text
