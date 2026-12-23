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


def build(tmp_path, keys):
    exe = tmp_path / "elements"
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", INTERP, "-I", ROOT / "include",
                    keys, ROOT / "tests/interp_elements.c", "-o", exe], check=True)
    return subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def test_elements(tmp_path):
    result = build(tmp_path, INTERP / "keys.c")
    assert result.returncode == 0 and result.stdout == "elements ok\n", result.stderr


@pytest.mark.parametrize("name", list(elements.PLANTS))
def test_planted_fault(tmp_path, name):
    """Each wrong join the real-game audit plants also fails the synthetic test."""
    keys = tmp_path / "keys.c"
    keys.write_text(elements.plant((INTERP / "keys.c").read_text(), name))
    result = build(tmp_path, keys)
    print(result.stderr)
    assert result.returncode != 0 and "Assertion" in result.stderr


def test_plant_anchor():
    with pytest.raises(ValueError):
        elements.plant("no anchor here", "queue_shifted")
    assert set(elements.PLANTS) == {"shadows_swapped", "queue_shifted", "queue_record_shifted", "slot_rejoined"}


# file -> hook -> lines expected. From the game's code, not from the store: nine indirect calls in the pool walks,
# two allocators, three shadow writers, one loop per queue drawer (the sprite drawer has two source arms), four handlers.
HOOKS = {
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
    # Both allocators and nobody else in main append to the effect queue; the overlays' two inline appends are known
    # (N11) and get no key (reason no_record).
    writers = []
    for folder in ("main", "ovl"):
        for path in sorted((ROOT / "src" / folder).rglob("*.c")):
            text = path.read_text()
            if re.search(r"Effect_sprite_queue_count = \w+ \+ 1;", text):
                writers.append(str(path.relative_to(ROOT)))
    assert writers == ["src/main/model_tables.c", "src/ovl/st00/ruin_objects.c",
                       "src/ovl/st09/tile_triggers_and_shootables.c"]
    shadow = [str(p.relative_to(ROOT)) for folder in ("main", "ovl") for p in sorted((ROOT / "src" / folder).rglob("*.c"))
              if re.search(r"Shadow_queue_count\)? = ", p.read_text())]
    assert shadow == ["src/main/shadow.c"]


def test_observer_fits(tmp_path, monkeypatch):
    """The observer's own anchors still fit the committed game C (no game needed)."""
    import runpy
    instrument = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))["instrument"]
    (tmp_path / "src/main").mkdir(parents=True)
    names = ("game_states.c", "model_tables.c", "shadow.c", "world_draw.c")
    for name in names:
        shutil.copy(ROOT / "src/main" / name, tmp_path / "src/main" / name)
    monkeypatch.chdir(tmp_path)
    elements.observe(instrument)
    counts = {name: len(re.findall(r"^\s*audit_\w+\(", (tmp_path / "src/main" / name).read_text(), re.M)) for name in names}
    assert counts == {"game_states.c": 18, "model_tables.c": 5, "shadow.c": 4, "world_draw.c": 7}
    broken = tmp_path / "src/main/game_states.c"
    broken.write_text((ROOT / "src/main/game_states.c").read_text().replace("PS1_FN(ObjCallR,", "PS1_FN(Other,"))
    with pytest.raises(ValueError):
        elements.observe(instrument)


def capture(pairs, joined=None, failures=0, shadow=None):
    """An audit's output with `pairs` (pass, move) shadow joins of kind 00/00 and nothing else."""
    lines = [f"pair9 shadow 00/00 {i} {tick} 0 0 0 0 {step} 0 0 16 0 0 16 0 0" for i, (tick, step) in enumerate(pairs, 1)]
    n = len(pairs) if joined is None else joined
    for site in elements.SITES:
        drawn = n + 3 if site == "shadow" else 0
        row = shadow if site == "shadow" and shadow else (
            f"site9 {site} drawn={drawn} joined={n if site == 'shadow' else 0} new={1 if site == 'shadow' else 0} cut=0 "
            f"no_step_owner={1 if site == 'shadow' else 0}/{1 if site == 'shadow' else 0} no_record={1 if site == 'shadow' else 0}/"
            f"{1 if site == 'shadow' else 0} unknown_owner=0/0 full=0/0")
        lines.append(row)
    lines.append(f"N9 frames=9 pairs={len(pairs)} retakes=1 shadow_pairs=1 queue_keyed=1 queue_pairs=1 queue_most=2 failures={failures}")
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
    }
    for what, output in bad.items():
        with pytest.raises(ValueError):
            elements.require(output, "test", measure=False)
        print("red:", what)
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
    out, err = b"N9 frames=9 pairs=1 retakes=1 shadow_pairs=1 queue_keyed=1 queue_pairs=1 queue_most=2 failures=3\n", b"N9 mismatch pass=4 line=7\n"
    elements.require_plant("x", 2, out, err)
    for code, stdout, stderr in ((0, out, err), (2, out, b""), (2, b"", err), (-6, out, err),
                                 (2, out.replace(b"failures=3", b"failures=0"), err)):
        with pytest.raises(ValueError):
            elements.require_plant("x", code, stdout, stderr)
    full = {"retakes": 1, "shadow_pairs": 1, "queue_keyed": 1, "queue_pairs": 0}
    elements.require_scenes("death", full)
    elements.require_scenes("kattelox", full)
    # Each route answers for its own plants' scenes, and only for those.
    for route, field, red in (("death", "retakes", True), ("death", "shadow_pairs", True), ("death", "queue_keyed", False),
                              ("kattelox", "queue_keyed", True), ("kattelox", "retakes", False)):
        try:
            elements.require_scenes(route, {**full, field: 0})
            assert not red, (route, field)
        except ValueError:
            assert red, (route, field)
    with pytest.raises(ValueError):
        elements.require_scenes("elsewhere", full)
    # A route that holds two queue elements in one pass makes the synthetic-only plant a game plant: red until moved.
    for route in ("death", "kattelox"):
        with pytest.raises(ValueError):
            elements.require_scenes(route, {**full, "queue_pairs": 1})
    assert set(elements.PLANT_SCENES) | set(elements.SYNTHETIC_ONLY) == set(elements.PLANTS)
    assert not set(elements.PLANT_SCENES) & set(elements.SYNTHETIC_ONLY)


def test_limits_cover_both_routes():
    assert set(elements.LIMITS) == {"kattelox", "death"}
    for route, table in elements.LIMITS.items():
        assert table, route
        for (site, kind), limit in table.items():
            assert site in elements.SITES and re.fullmatch(r"[0-9a-f]{2}/[0-9a-f]{2}", kind) and limit >= 0
    for (route, site, kind, tick, step), (count, cause, text) in elements.REVIEWED.items():
        assert step > elements.LIMITS[route][site, kind] and count >= 1 and cause in ("ground", "placed", "unknown") and text
