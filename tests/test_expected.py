"""tools/expected.py and the objdiff side of configure.py: scratch splat configs, target paths, objdiff.json."""
import io
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

import ninja_syntax
import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402  (puts tools/ on the path)
import expected  # noqa: E402
import gen_ovl_yaml as gen  # noqa: E402
import ninja_state  # noqa: E402

OBJDIFF = ROOT / "bin" / "objdiff-cli"


def load(path):
    return yaml.safe_load((ROOT / path).read_text())


def test_scratch_config_moves_every_output_and_keeps_every_input(tmp_path):
    src = load("config/splat.us.main.yaml")
    before = yaml.safe_dump(src)
    out = ROOT / "expected" / "split" / "main"
    got = expected.scratch_config(src, ROOT, out)
    assert yaml.safe_dump(src) == before  # the original is not touched
    o, orig = got["options"], src["options"]
    for key in ("asm_path", "src_path", "ld_script_path", "undefined_funcs_auto_path", "undefined_syms_auto_path"):
        assert o[key].startswith("expected/split/main/"), key
    assert o["create_c_files"] is False and o["create_asm_dependencies"] is False
    # relative to the new yaml (which lives in `out`), base_path is the repo root again
    assert (out / o["base_path"]).resolve() == ROOT
    for key in ("target_path", "symbol_addrs_path", "gp_value", "section_order", "subalign", "compiler",
                "include_asm_macro_style", "build_path", "find_file_boundaries"):
        assert o[key] == orig[key], key
    assert got["segments"] == src["segments"] and got["sha1"] == src["sha1"]


def test_scratch_config_output_paths_resolve_against_the_original_base(tmp_path):
    # a config whose base_path is not the repo root: outputs must still land under `out`
    base = tmp_path / "proj"
    out = tmp_path / "proj" / "scratch" / "u"
    got = expected.scratch_config({"options": {"basename": "u", "base_path": "..", "asm_path": "asm"}, "segments": []},
                                  base, out)
    o = got["options"]
    assert (base / o["asm_path"]).resolve() == (out / "asm").resolve()
    assert (out / o["base_path"]).resolve() == base.resolve()
    assert (base / o["ld_script_path"]).resolve() == (out / "u.ld").resolve()


def test_asm_path_mirrors_the_c_file_below_src_path():
    assert expected.asm_path("expected/split/main", "src/main", "src/main/game.c") == Path("expected/split/main/asm/game.s")
    assert expected.asm_path("expected/split/st05", "src/ovl/st05", "src/ovl/st05/sub/text.c") == \
        Path("expected/split/st05/asm/sub/text.s")


def test_target_path_mirrors_the_build_object():
    assert expected.target_path("build/us/main/src/main/game.c.o") == "expected/us/main/src/main/game.c.o"
    assert expected.target_path("build/us/ovl/st05/src/ovl/st05/title_intro_raid_scenes.c.o") == "expected/us/ovl/st05/src/ovl/st05/title_intro_raid_scenes.c.o"
    with pytest.raises(ValueError):
        expected.target_path("asm/us/main/x.o")


def test_expected_output_is_gitignored():
    ignored = subprocess.run(["git", "check-ignore", "expected/us/main/x.o", "expected/split/main/asm/game.s", "objdiff.json"],
                             cwd=ROOT, capture_output=True, text=True)
    assert ignored.stdout.split() == ["expected/us/main/x.o", "expected/split/main/asm/game.s", "objdiff.json"]


# --- configure.py -----------------------------------------------------------------------------------

def test_unit_category_is_the_unit_or_the_overlay_kind():
    assert configure.unit_category("main", {}) == "main" and configure.unit_category("logo", {}) == "logo"
    for kind, cat in (("stage", "ovl-stage"), ("shl", "ovl-shl"), ("support", "ovl-sup")):
        assert configure.unit_category("x", {"overlay": True, "kind": kind}) == cat
    assert set(configure.OVERLAY_CATEGORY.values()) | {"main", "logo"} == set(configure.OBJDIFF_CATEGORIES)


def test_every_overlay_kind_has_a_category():
    kinds = {u["kind"] for u in load("config/overlays.us.yaml")["units"]}
    assert kinds <= set(configure.OVERLAY_CATEGORY)


def test_objdiff_config_has_one_unit_per_object_with_its_category():
    units = [{"name": "main/game", "source": "src/main/game.c", "base": "build/us/main/src/main/game.c.o",
              "target": "expected/us/main/src/main/game.c.o", "category": "main"},
             {"name": "st00/stage_entry_and_intro_cues", "source": "src/ovl/st00/stage_entry_and_intro_cues.c", "base": "build/us/ovl/st00/src/ovl/st00/stage_entry_and_intro_cues.c.o",
              "target": "expected/us/ovl/st00/src/ovl/st00/stage_entry_and_intro_cues.c.o", "category": "ovl-stage"}]
    cfg = configure.objdiff_config(units)
    assert [u["name"] for u in cfg["units"]] == ["main/game", "st00/stage_entry_and_intro_cues"]
    first = cfg["units"][0]
    assert first["target_path"] == units[0]["target"] and first["base_path"] == units[0]["base"]
    assert first["metadata"] == {"source_path": "src/main/game.c", "progress_categories": ["main"]}
    assert [c["id"] for c in cfg["progress_categories"]] == ["main", "ovl-stage"]  # only the used ones, in order
    json.dumps(cfg)


def test_build_expected_emits_a_split_edge_and_one_assemble_edge_per_c_object():
    if not (ROOT / "build" / "us" / "main.ld").exists():
        return  # splat has not run
    unit = configure.load_units("us")["main"]
    buf = io.StringIO()
    n = ninja_syntax.Writer(buf, width=10000)
    configure.write_shared_rules(n)
    configure.write_compiler_rules(n, "main", configure.unit_compiler(load("config/compilers.yaml"), "main"))
    units = configure.build_expected(n, "main", unit)
    text = buf.getvalue()
    names = [u["name"] for u in units]  # the T8 split (game.c first, game_envelope after the 12 original game_*.c) plus the files cut out later
    assert names == ["main/game"] + [f"main/{a}" for a in (
        "motion_script", "game_states", "cd_loader", "stage_sounds", "debug_text_append", "world_draw", "actor_anim", "camera", "actor_actions",
        "weapon_attacks", "stage_fx", "effect_scale_radial", "collide_moji_hud", "start_menu", "island_map_debug", "memcard_save", "game_envelope",
        "title_backdrop", "title_menu_draw", "load_stream", "scene_script", "debug_text_clear", "shadow", "model_tables", "model_jointed_unflagged", "actor_math", "pool_alloc", "pool_bearing", "nearobj_table", "nearobj_collide", "nearobj_slots", "fog_chase", "stage_choice_setup", "stage_record_level", "debug_menu_items", "request_screen_fx")]
    assert units[0]["target"] == "expected/us/main/src/main/game.c.o"
    split = next(l for l in text.splitlines() if l.startswith("build expected/split/main/.splat-stamp"))
    assert "expected/split/main/asm/game.s" in split and "expected/split/main/asm/game_envelope.s" in split
    assert "extract/us/disc/ROCK_NEO.EXE" in split and "config/symbols.us.main.txt" in split
    assert "tools/expected.py" in split and ": splat_full config/splat.us.main.yaml" in split
    assemble = next(l for l in text.splitlines() if l.startswith("build expected/us/main/src/main/game.c.o:"))
    assert "as_main expected/split/main/asm/game.s" in assemble and "expected/split/main/.splat-stamp" in assemble
    assert "pool = splat_full" in text or "pool splat_full" in text


def test_expected_is_not_part_of_all_and_the_makefile_has_the_targets():
    make = (ROOT / "Makefile").read_text()
    for target in ("expected", "report", "progress", "progress-record"):
        assert f"\n{target}:" in make
    assert "tools/progress.py --version $(VERSION) --write" in make


def test_generated_objdiff_json_covers_every_c_object_of_the_build():
    path = ROOT / "objdiff.json"
    if not (path.exists() and (ROOT / "build.ninja").exists()):
        return
    cfg = json.loads(path.read_text())
    ninja = (ROOT / "build.ninja").read_text().replace("$\n", "")
    if "build/us/ovl/st00.bin" not in ninja:
        return  # configured for a subset
    # logo x3 (main, plus main_80011940 and main_80011A64 cut out for func_80011940's own opt), main x37 (the 13 of T8 plus the files cut out later: title_backdrop, title_menu_draw, pool_alloc, pool_bearing, nearobj_table, nearobj_collide, nearobj_slots, fog_chase, start_menu, island_map_debug, debug_menu_items, request_screen_fx, stage_choice_setup, stage_record_level, shadow, model_tables, model_jointed_unflagged, actor_math, debug_text_clear, world_draw, debug_text_append), and one per C file of the 44 overlays (text.c, plus text_<vram>.c per
    # jump-table translation unit: tools/gen_ovl_yaml.py, docs/rodata.md "Overlays")
    ovl_files = {}
    for u in gen.load_units():
        y = yaml.safe_load(gen.splat_yaml_path("us", u["id"]).read_text())
        ovl_files[u["kind"]] = ovl_files.get(u["kind"], 0) + sum(1 for s in y["segments"] if isinstance(s, dict)
                                                                 for sub in s["subsegments"] if sub[1] == "c")
    assert len(cfg["units"]) == 40 + sum(ovl_files.values())
    for u in cfg["units"]:
        assert u["base_path"].replace("build/", "expected/", 1) == u["target_path"]
        assert (ROOT / u["metadata"]["source_path"]).is_file()
        assert len(u["metadata"]["progress_categories"]) == 1
        assert f"build {u['target_path']}:" in ninja
    cats = {c["id"] for c in cfg["progress_categories"]}
    assert cats == {"main", "logo", "ovl-stage", "ovl-shl", "ovl-sup"}
    by = {}
    for u in cfg["units"]:
        by.setdefault(u["metadata"]["progress_categories"][0], []).append(u)
    assert {k: len(v) for k, v in by.items()} == {"main": 37, "logo": 3, "ovl-stage": ovl_files["stage"], "ovl-shl": ovl_files["shl"],
                                                  "ovl-sup": ovl_files["support"]}


# --- the target objects are the original code --------------------------------------------------------

@pytest.mark.parametrize("error, stale, outcome", [
    (lambda progress: progress.ScanError("src/a.c: f is defined twice"), {"expected", "expected/a.o"}, "ScanError"),         # a source defect: never skipped
    (lambda progress: progress.ScanError("src/a.c: the preprocessor failed"), {"expected", "expected/a.o"}, "ScanError"),
    (lambda progress: progress.MissingFunctionsError("src/a.c: f missing", "expected/a.o"), {"expected", "expected/b.o"}, "MissingFunctionsError"),
    (lambda progress: progress.MissingFunctionsError("src/a.c: f missing", "expected/a.o"), {"expected/a.o"}, "Skipped"),
])
def test_the_unit_loop_skips_only_for_the_units_own_stale_object(monkeypatch, error, stale, outcome):
    import progress

    def measure(project, unit, **kwargs):
        raise error(progress)
    monkeypatch.setattr(progress, "measure_unit", measure)
    monkeypatch.setattr(ninja_state, "out_of_date", lambda target: target in stale)
    with pytest.raises((progress.ScanError, pytest.skip.Exception)) as caught:
        ninja_state.measure_or_skip(ROOT, {"target": "expected/a.o"})
    assert caught.type.__name__ == outcome


def test_still_asm_functions_are_identical_to_their_expected_target(tmp_path):
    """Every function that is still INCLUDE_ASM'd must match its target exactly under objdiff (the base
    with the `.NON_MATCHING` marker symbols removed, since objdiff reads those as "not matched")."""
    if not (OBJDIFF.exists() and (ROOT / "objdiff.json").exists() and shutil.which("mipsel-linux-gnu-objcopy")):
        return
    import progress
    units = progress.load_units(ROOT)
    cfg = json.loads((ROOT / "objdiff.json").read_text())
    if not all((ROOT / p).exists() for u in cfg["units"] for p in (u["target_path"], u["base_path"])):
        return  # not built
    for u in cfg["units"]:
        for key in ("target_path", "base_path"):
            dst = tmp_path / u[key]
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(ROOT / u[key], dst)
        subprocess.run(["mipsel-linux-gnu-objcopy", "--wildcard", "--strip-symbol=*.NON_MATCHING",
                        str(tmp_path / u["base_path"])], check=True)
    (tmp_path / "objdiff.json").write_text(json.dumps(cfg))
    report = tmp_path / "report.json"
    subprocess.run([str(OBJDIFF), "report", "generate", "-p", str(tmp_path), "-o", str(report)],
                   check=True, capture_output=True)
    by_name = {u["name"]: u for u in json.loads(report.read_text())["units"]}
    checked = 0
    for unit in units:
        tiers = ninja_state.measure_or_skip(ROOT, unit)
        fuzzy = {f["name"]: f.get("fuzzy_match_percent", 0) for f in by_name[unit["name"]]["functions"]}
        for name, (tier, _) in tiers.items():
            if tier != "matching":
                assert fuzzy[name] == 100, f"{unit['name']}: {name}"
                checked += 1
    assert checked > 0
