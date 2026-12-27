""""Steady models" (src/pc/features/steady_models.c; docs/design-2.0/steady-models.md; renderer-plan.md, row P3) on synthetic
input: tests/pc_steady.c, one case per run (no game data, no window).

An ordinary build runs the cases without a picture (corner, option, off) and their mutants. `make pc-vk-steady-test` builds the
runtime with MML_VK=1 and runs everything on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one); it sets MML_VK_TEST=1. The
game's own runs (the corners' path, the polygons per stage, the cracks, the twins, the cost) are tools/pc/steady_check.py's."""
import os
import re
from pathlib import Path
import shlex
import subprocess
import sys
import types

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import gpu_run  # noqa: E402
import steady_check as sc  # noqa: E402

LIB = ROOT / "build/pc/libpcrt.a"
STEADY = ROOT / "src/pc/features/steady_models.c"
SELECT = ROOT / "src/pc/gpu/gpu_select.c"
GPU = ROOT / "src/pc/gpu/vk/gpu_vk.c"
TABLE = ROOT / "src/pc/features/options/option_table.c"
RECORD = ROOT / "src/pc/features/precise/record.c"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"
SCALES = (2, 3, 4, 8)

pytestmark = pytest.mark.skipif(not LIB.exists() and not WITH_VULKAN, reason="the built PC runtime library is required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-steady-test")

# The mutations: one place of a source each (the text must be there exactly once), and the case that must fail on it (a draw case
# whose own pixels agree: the comparison of the runs must fail instead).
# (source, old, new, case, needs Vulkan)
MUTANTS = {
    "the half pixel is not taken off": (
        STEADY, "    out->x = (float)(x - HALF_PIXEL);", "    out->x = (float)x;", ("corner",), False),
    "the exact place is the GTE's own, never the ideal division": (
        STEADY, "        if (!overflow && fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {", "        if (0) {", ("corner",), False),
    "the division is used at the GTE's near limit": (
        STEADY, "        if (!overflow && fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {",
        "        if (fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {", ("corner",), False),
    "the division is used for a view x the GTE clipped": (
        STEADY, "        if (!overflow && fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {",
        "        if (!overflow && fabs(ir2) <= 32767.0) {", ("corner",), False),
    "the division is used for a view y the GTE clipped": (
        STEADY, "        if (!overflow && fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {",
        "        if (!overflow && fabs(ir1) <= 32767.0) {", ("corner",), False),
    "the division is used beyond the 16 bits of a depth": (
        STEADY, "    if (v->h != 0 && depth >= 1.0 && depth < 65536.0) {", "    if (v->h != 0 && depth >= 1.0) {", ("corner",), False),
    "the range of a word around its record is one pixel too wide below": (
        STEADY, "#define WORD_BELOW 1.0", "#define WORD_BELOW 2.0", ("corner",), False),
    "a saturated corner is given a place": (
        STEADY, "        return PC_STEADY_SATURATED;\n    }\n    return pc_steady_place", "    }\n    return pc_steady_place", ("corner",), False),
    "the range of a word around its record is one pixel too wide": (
        STEADY, "#define WORD_ABOVE 2.0", "#define WORD_ABOVE 3.0", ("corner",), False),
    "H is not put into the record": (
        RECORD, "    v->h = (uint16_t)ctrl[26];", "    v->h = 0;", ("draw", "on"), True),
    "the y of the exact place is the whole pixel's": (
        STEADY, "    out->y = (float)(y - HALF_PIXEL);", "    out->y = (float)floor(y);", ("draw", "on"), True),
    "the option on with the original renderer switches the lookup on": (
        STEADY, "    int can = gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() * gpu_select_shrink() > 1;", "    int can = 1;", ("off",), False),
    "at scale 1 the lookup runs": (
        STEADY, "    int can = gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() * gpu_select_shrink() > 1;",
        "    int can = gpu_select_mode() == GPU_SELECT_VULKAN;", ("off",), True),
    "switched off, the lookup this feature switched on stays on": (
        STEADY, "        (void)pc_precise_lookup_use(PC_PRECISE_STEADY, 0);", "", ("off",), True),
    "switched off, a lookup somebody else switched on goes off": (
        STEADY, "        (void)pc_precise_lookup_use(PC_PRECISE_STEADY, 0);", "        (void)pc_precise_lookup_enable(0);", ("off",), True),
    "the text layers' end takes the lookup from the pictures in between": (
        STEADY, "    if (!layers) (void)pc_precise_lookup_use(PC_PRECISE_LAYERS, 0);", "    if (!layers && !g.active) (void)pc_precise_lookup_enable(0);",
        ("owners", "3"), True),
    "the text layers never give the lookup back": (
        STEADY, "    if (!layers) (void)pc_precise_lookup_use(PC_PRECISE_LAYERS, 0);", "", ("owners", "3"), True),
    "the text layers ask for no lookup": (
        STEADY, "    if (layers) (void)pc_precise_lookup_use(PC_PRECISE_LAYERS, 1);", "", ("owners", "3"), True),
    "the row is not greyed with the original renderer": (
        TABLE, "        TOGGLE, .needs = NEEDS_RENDERER, .built = 1},\n    [PC_OPT_SCALING]", "        TOGGLE, .built = 1},\n    [PC_OPT_SCALING]", ("option",), False),
    "the row is not greyed at scale 1": (
        STEADY, '        return "Needs a resolution above the original";', "        return NULL;", ("option",), True),
    "the feature reads the stored value, not the one in force": (
        STEADY, "    return g.forced >= 0 ? g.forced : pc_option(PC_OPT_STEADY_MODELS);",
        "    return g.forced >= 0 ? g.forced : pc_option_stored(PC_OPT_STEADY_MODELS);", ("option",), False),
    "a polygon with a saturated corner is drawn with the places of the others": (
        STEADY, "        if (how[i] == PC_STEADY_SATURATED) {\n            result = PC_STEADY_CLIPPED;\n        }",
        "        if (how[i] == PC_STEADY_SATURATED) {\n            out[i].x = (float)(s16)words[1u + i * stride]; out[i].y = (float)(s16)(words[1u + i * stride] >> 16);"
        " out[i].depth = 1.0f;\n        }", ("draw", "on"), True),
    "--steady-measure draws the exact places": (
        STEADY, "    return result == PC_STEADY_EXACT && !g.measure;", "    return result == PC_STEADY_EXACT;", ("draw", "measure"), True),
    "the places given for one polygon are used for the next one": (
        GPU, "            exec_polygon(words + i);\n            g.exact_n = 0;", "            exec_polygon(words + i);", ("draw", "on"), True),
    "the drawing offset is not added to the exact places": (
        GPU, "            exact[i].x = g.exact[i].x + (float)g.off_x;", "            exact[i].x = g.exact[i].x;", ("draw", "on"), True),
    "a polygon with a wrapped corner is drawn at its exact places": (
        GPU, "            have_exact = 0;     /* a corner that wrapped: the whole polygon stays whole-pixel */\n", "", ("draw", "on"), True),
    "the box of the pixels a polygon may touch is the whole-pixel corners'": (
        GPU, "    if (t->exact != NULL) {     /* the pixels the pass at scale may touch", "    if (0) {     /* the pixels the pass at scale may touch",
        ("draw", "on"), True),
}

# A mutant that may die of a signal in place of a FAIL line: the GTE's division is then asked for a depth beyond its 16 bits and
# reads outside its table (src/pc/gte: the caller's range is its contract).
DIES = {"the division is used beyond the 16 bits of a depth"}

# A mutant whose FAIL line is named: without it any failure of the run would pass for the mutant's (the blended strip's check
# was once never reached, and this mutant "failed" at a count).
SAYS = {"the box of the pixels a polygon may touch is the whole-pixel corners'": "steady: FAIL: the blended strip at scale",
        "the text layers' end takes the lookup from the pictures in between": "steady: FAIL: pass ",
        "the text layers never give the lookup back": "steady: FAIL: pass ",
        "the text layers ask for no lookup": "steady: FAIL: pass "}


def sdk_include():
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import vk_sdk
    return Path(vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)) / "include"


def build(out, sources=(), fixture="tests/pc_steady.c"):
    vk = ["-DMML_VK", "-isystem", str(sdk_include()), "-Ibuild/pc/vk"] if WITH_VULKAN else []
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", *vk, "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                           "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk", "-Isrc/pc/gte", "-Isrc/pc/features",
                           "-Isrc/pc/features/precise", "-Isrc/pc/features/options", fixture, *map(str, sources), str(LIB), "-lm",
                           "-o", str(out)], cwd=ROOT, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("steady") / "pc_steady"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def run(program, *case, check=True):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    p = subprocess.run([str(program), *map(str, case)], env=env, capture_output=True, text=True, timeout=1500)
    for device in dict.fromkeys(re.findall(r"^drawing device: (.+)$", p.stderr, re.M)):
        gpu_run.check_device(device, "steady " + " ".join(map(str, case)))      # in a card run: the card
    if check:
        assert p.returncode == 0 and f"steady: PASS {case[0]}" in p.stdout and "FAIL" not in p.stdout, p.stdout + p.stderr
    if case[:1] == ("draw",) or "renderer=" in p.stderr:
        gpu_run.check_program(p.stderr, f"steady {' '.join(map(str, case))}")
    return p


@pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-steady-test")
def test_a_run_on_another_device_is_refused(program, tmp_path, monkeypatch):
    """The planted fault of run(): the same good run, with another card asked for."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.CARD, "no such card")
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    with pytest.raises(gpu_run.CardError, match="not no such card"):
        run(program, "option")
    code, line = gpu_run.verdict(ledger, 0)
    assert code == 1 and "1 runs judged, 1 not on the card" in line


def silenced(out, program):
    """PROGRAM itself behind a filter that takes each line naming a renderer or a device out of its stderr."""
    out.write_text(f"""#!/bin/bash
{{ {shlex.quote(str(program))} "$@" 2>&1 >&3 | sed -E '/renderer=|^drawing device: /d' >&2; exit "${{PIPESTATUS[0]}}"; }} 3>&1
""")
    out.chmod(0o755)
    return out


@vulkan
def test_a_drawing_run_that_names_no_device_is_refused(program, tmp_path, monkeypatch):
    """The planted fault of run()'s last check: the same good drawing with the renderer's line suppressed."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    monkeypatch.setenv(gpu_run.CARD, "any card")
    quiet = silenced(tmp_path / "quiet", program)
    with pytest.raises(gpu_run.CardError, match="steady draw on 2: no device that can be read"):
        run(quiet, "draw", "on", 2)
    assert "1 runs judged, 1 not on the card" in gpu_run.verdict(ledger, 0)[1]
    monkeypatch.delenv(gpu_run.CARD)
    assert run(quiet, "draw", "on", 2).returncode == 0                          # the run itself is good: only its name is missing


DRAW = re.compile(r"^steady: draw (\w+) at (\d+)x: native ([0-9A-F]{8}), 2D cells ([0-9A-F]{8}), 3D cells ([0-9A-F]{8}), (\d+) pixels decided "
                  r"in 16 cells$", re.M)


def draw(program, mode, scale):
    """(native picture, 2D cells at scale, 3D cells at scale): the hashes one run prints; the run checked its own pixels."""
    p = run(program, "draw", mode, scale)
    m = DRAW.findall(p.stdout)
    assert len(m) == 1 and m[0][0] == mode and int(m[0][1]) == scale, p.stdout
    # a run that decided next to nothing is a failure: 16 cells of 64 x 64 native pixels, most of them far from an edge
    assert int(m[0][5]) > 16 * 64 * 64 * scale * scale * 0.9, p.stdout
    return m[0][2:5], p.stdout


def compare_runs(program, scale):
    """What the runs of one scale must have in common, and where they must differ. Returns the faults found (empty: none)."""
    (off, _), (on, text), (measure, _) = draw(program, "off", scale), draw(program, "on", scale), draw(program, "measure", scale)
    faults = []
    if not off[0] == on[0] == measure[0]:
        faults.append(f"{scale}x: the native picture differs: off {off[0]}, on {on[0]}, measure {measure[0]}")
    if not off[1] == on[1] == measure[1]:
        faults.append(f"{scale}x: the 2D cells differ: off {off[1]}, on {on[1]}, measure {measure[1]}")
    if off[2] != measure[2]:
        faults.append(f"{scale}x: --steady-measure drew something else than off")
    if (off[2] == on[2]) != (scale == 1):
        faults.append(f"{scale}x: the 3D cells of on and off are {'equal' if off[2] == on[2] else 'different'}")
    return faults, text


def test_a_corners_exact_place_the_fallbacks_and_the_saturated_corner(program):
    run(program, "corner")


def test_the_row_is_off_by_default_and_greyed_with_its_reason_where_it_does_nothing(program):
    run(program, "option")


def test_off_and_where_it_does_nothing_no_lookup_no_record_no_count(program):
    p = run(program, "off")
    assert "steady:" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("seed", [3, 58, 4711])
def test_the_lookup_stays_with_every_user_that_wants_it(program, seed):
    print(run(program, "owners", seed).stdout)


@vulkan
@pytest.mark.parametrize("seed", [771, 9193])
def test_kept_ring(program, seed):
    p = run(program, "ring", seed)
    assert f"seed {seed} 12 passes equal" in p.stdout, p.stdout
    print(p.stdout)


@vulkan
@pytest.mark.parametrize("mode", ["off", "on"])
@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("shrink", [1, 2])
def test_kept_picture(program, mode, scale, shrink):
    p = run(program, "draw", mode, scale, shrink)
    assert f"kept: {mode} {scale * shrink}x shrink {shrink} " in p.stdout, p.stdout
    print(next(line for line in p.stdout.splitlines() if line.startswith("kept:")))


@vulkan
@pytest.mark.parametrize("fault,old,new,says", [
    ("frozen", "            blend(copy, e->record, e->exact ? at : NULL);", "", "after[20 * scale]"),
    ("missed transfer", "    replay_writes();\n    if (between.next", "    between.next = between.count;\n    if (between.next", "!after[0]"),
    ("private pixels", "int ok_read = gpu_vk_picture_pixels(out, 0);",
     "int ok_read = gpu_vk_picture_pixels(out, 0); out[0] ^= 1;", "!after[0]"),
    ("wait", "    between.active = 0;", "    submit_wait(); between.active = 0;", "start_stats.submits"),
    ("split end", "which ? split_start[0] : upload_pending()", "which ? split_start[0] : 0", "c.unsure =="),
    ("split start", "motion_only || split_start[which]", "motion_only", "c.unsure =="),
    ("stale shrink", "list_scale != vkback_scale() || list_shrink != vkback_shrink())) {",
     "list_scale != vkback_scale())) {", "state == FRAMELIST_PARTIAL"),
    ("stale scale", "list_scale != vkback_scale() || list_shrink != vkback_shrink())) {",
     "list_shrink != vkback_shrink())) {", "state == FRAMELIST_PARTIAL"),
    ("steady switch", "    gpu_select_reset_history();\n    g.active = on;", "    g.active = on;", "state == FRAMELIST_PARTIAL"),
    ("wrong corner", "memcpy(e->record, record, sizeof(record));",
     "memcpy(e->record, record, sizeof(record)); if (e->record[0] == 1) e->record[0] = record[1];", "differing 1"),
    ("lost record", "memcpy(e->record, record, sizeof(record));",
     "memcpy(e->record, record, sizeof(record)); if (e->record[0] == 1) e->record[0] = 0;", "differing 1 lost 1"),
    ("native restore", "if (scale > 1) ok = vkback_picture_pixels(live_picture, 1) && ok;", "", "!memcmp(before, after, bytes)"),
    ("low bit", "ok = vkback_picture_pixels(replayed, 0);", "ok = vkback_picture_pixels(replayed, 0); replayed[pixels - 1] ^= 1;", "differing 1"),
    ("skip", "if (entry) gpu_soft_set_unseen(entry->unseen);", "", "!c.differing"),
    ("ring", "if (scale > 1) ok = vkback_picture_pixels(live_picture, 1) && ok;",
     "if (scale > 1) { live_picture[0] ^= 1; ok = vkback_picture_pixels(live_picture, 1) && ok; }", "first differing pass 1"),
])
def test_kept_fault(tmp_path, fault, old, new, says):
    path = GPU if fault in ("private pixels", "wait", "missed transfer") else STEADY if fault == "steady switch" else SELECT
    source = path.read_text()
    assert source.count(old) == 1
    mutant = tmp_path / path.name
    mutant.write_text(source.replace(old, new))
    out = tmp_path / "kept"
    p = build(out, [mutant])
    assert p.returncode == 0, p.stderr
    p = run(out, "ring", 771, check=False) if fault in ("ring", "skip") else run(out, "draw", "on", 4, 1, check=False)
    print(fault, p.stdout.splitlines()[-2:])
    assert p.returncode == 1 and says in p.stdout and "steady: FAIL" in p.stdout, p.stdout + p.stderr


@vulkan
@pytest.mark.parametrize("scale", SCALES)
def test_recorded_polygons_are_drawn_at_their_exact_corners_and_nothing_else_moves(program, scale):
    faults, text = compare_runs(program, scale)
    assert not faults, faults
    assert re.search(r"^steady: all stages: polygons 25, exact 17, no record 6, some corners 1, expired 0, clipped 1; corners of exact polygons: "
                     r"ideal 59, the GTE's own 0; passes on: 2, switched 1 times$", text, re.M), text
    assert "steady: renderer: polygons drawn exactly 16, kept whole-pixel for a wrapped corner 1, places refused 0" in text, text


@vulkan
def test_at_scale_1_the_option_changes_nothing(program):
    faults, text = compare_runs(program, 1)
    assert not faults, faults
    assert "steady: no polygon was asked about (passes on: 0, switched 0 times)" in text, text


@vulkan
def test_the_native_picture_is_the_same_at_every_scale(program):
    """The picture textures and reads use is the original's whatever the scale and the option."""
    seen = {draw(program, mode, scale)[0][0] for scale in (1,) + SCALES for mode in ("off", "on")}
    assert len(seen) == 1, seen


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_mutant_fails(name, tmp_path):
    source, old, new, case, needs_vulkan = MUTANTS[name]
    if needs_vulkan and not WITH_VULKAN:
        pytest.skip("run by make pc-vk-steady-test")
    text = source.read_text()
    assert text.count(old) == 1, name
    (tmp_path / source.name).write_text(text.replace(old, new))
    out = tmp_path / "pc_steady_mutant"
    p = build(out, [tmp_path / source.name])        # its objects come before the library's
    assert p.returncode == 0, p.stderr
    p = run(out, *case, check=False)
    if p.returncode == 0 and case[0] == "draw":     # the run's own pixels agree: then the comparison of the runs must not
        faults, _ = compare_runs(out, int(case[2]) if len(case) > 2 else 4)
        assert faults, name + "\n" + p.stdout
        return
    if p.returncode < 0 and name in DIES:           # named here only: any other mutant that dies of a signal is a finding
        assert "PASS" not in p.stdout, name + "\n" + p.stdout
        return
    assert p.returncode == 1 and SAYS.get(name, "steady: FAIL") in p.stdout and "PASS" not in p.stdout, name + "\n" + p.stdout + p.stderr


@vulkan
def test_the_trace_accounts_for_its_window(program, tmp_path):
    """tests/pc_steady.c, case_trace: 1, 2, 0, 3, 1, 1 polygons in six passes, the window the passes 2..4. The numbers asserted
    here are that plan's, written out; the file is read by the game tool's own reader."""
    p = run(program, "trace", tmp_path / "t", "closed")
    polys, begun, closing = sc.parse_window((tmp_path / "t").read_text())
    assert begun == [(2, 7, 1), (3, 7, 1), (4, 7, 1)] and closing == (3, 5)
    assert [(q["pass"], q["result"]) for q in polys] == [(2, 0), (2, 0), (4, 1), (4, 0), (4, 0)]    # the fourth shape of the run (the first of pass 4) has no record
    assert "steady: trace window 2..4: closed; 3 passes (2..4), 5 polygons asked about, 5 by the lookup's own count\n" in p.stderr
    assert "could not be written" not in p.stderr
    assert sc.judge_window(polys, begun, closing, 2, 4, p.stderr) == []
    # the same file held against another window is not that window
    assert sc.judge_window(polys, begun, closing, 2, 5, p.stderr) and sc.judge_window(polys, begun, closing, 3, 4, p.stderr)


@vulkan
def test_a_run_that_ends_inside_the_window_has_no_whole_trace(program, tmp_path):
    p = run(program, "trace", tmp_path / "t", "open")
    polys, begun, closing = sc.parse_window((tmp_path / "t").read_text())
    assert len(polys) == 5 and len(begun) == 3 and closing is None
    assert "steady: trace window 2..4: NOT CLOSED (the run ended before a pass behind it); 3 passes, 5 polygons asked about\n" in p.stderr
    got = sc.judge_window(polys, begun, closing, 2, 4, p.stderr)
    assert any("no closing line" in g for g in got) and any("NOT CLOSED" in g for g in got), got


@vulkan
def test_a_trace_that_could_not_be_written_is_said_and_refused(program):
    p = run(program, "trace", "/dev/full", "closed")
    assert "steady: the trace could not be written whole\n" in p.stderr
    assert "could not be written whole" in sc.judge_window([], [], None, 2, 4, p.stderr)[0]
    assert "could not be written whole" in sc.judge_feature_lines(types.SimpleNamespace(name="run", text=p.stderr), "on")[0]


# The trace's account, broken once at each of its places: the reader must name the fault (the text it must print).
TRACE_MUTANTS = {
    "a polygon's line is written and not counted": (
        "        g.win_polygons++;\n", "", "the program asked about 0 polygons in the window and the trace has 5"),
    "the closing line is not written": (
        '        fprintf(g.trace, "E %u %llu\\n", g.win_passes, (unsigned long long)g.win_polygons);\n', "", "no closing line"),
    "the lookup's count begins before the window": (
        "        g.win_lookup = pc_precise_lookup_stats()->calls;\n", "        g.win_lookup = 0;\n", "the lookup counted 6 polygons in the window and the trace has 5"),
    "a pass of the window gets no line": (
        "    if (pass < g.trace_first || pass > g.trace_last) {\n", "    if (pass < g.trace_first || pass > g.trace_last || pass == 3) {\n",
        "no line for 1 of the window's 3 passes (the first: pass 3)"),
    "the closing line counts a pass too many": (
        "    g.win_passes++;\n", "    g.win_passes += 2;\n", "the trace's closing line counts 6 passes and 5 polygons"),
}


@vulkan
@pytest.mark.parametrize("name", sorted(TRACE_MUTANTS))
def test_a_mutant_of_the_traces_account_is_named_by_the_reader(name, tmp_path):
    old, new, says = TRACE_MUTANTS[name]
    text = STEADY.read_text()
    assert text.count(old) == 1, name
    (tmp_path / STEADY.name).write_text(text.replace(old, new))
    out = tmp_path / "pc_steady_mutant"
    p = build(out, [tmp_path / STEADY.name])
    assert p.returncode == 0, p.stderr
    p = run(out, "trace", tmp_path / "t", "closed")
    try:
        got = sc.judge_window(*sc.parse_window((tmp_path / "t").read_text()), 2, 4, p.stderr)
    except sc.Problem as e:
        got = [str(e)]
    assert any(says in g for g in got), (name, got)


def test_the_mutations_are_places_of_the_sources():
    for name, (source, old, new, case, _) in MUTANTS.items():
        assert source.read_text().count(old) == 1 and old != new and case, name
    assert set(DIES) | set(SAYS) <= set(MUTANTS)


def test_every_case_of_the_program_is_run_here():
    """A case added to tests/pc_steady.c and not run by this file would be a check nobody makes."""
    usage = re.search(r'usage: pc_steady ([^\\]+?)   \(owners, draw', (ROOT / "tests/pc_steady.c").read_text()).group(1)
    cases = {part.split()[0] for part in usage.split(" | ")}
    here = Path(__file__).read_text()
    assert cases == {"corner", "off", "option", "owners", "draw", "ring", "trace"}
    for case in cases:
        assert f'"{case}"' in here, case
