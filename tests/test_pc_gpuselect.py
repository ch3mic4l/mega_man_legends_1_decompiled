"""The sink switch (src/pc/gpu/gpu_select.c) and the Renderer option (src/pc/features/renderer_opt.c): tests/pc_gpuselect.c, one
case per run, on synthetic input (no game data, no window).

`make pc-vk-select-test` builds the runtime with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU
one); it sets MML_VK_TEST=1, and then a renderer that does not start is a failure. In an ordinary build the Vulkan cases are
skipped and the ones that need none run: the default mode is the software GPU's own calls, and the Vulkan mode is refused."""
import os
import re
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "build/pc/libpcrt.a"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not LIB.exists() and not WITH_VULKAN, reason="the built PC runtime library is required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-select-test")


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("gpuselect") / "pc_gpuselect"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def build(out, sources=()):
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                           "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
                           "tests/pc_gpuselect.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)], cwd=ROOT, capture_output=True, text=True)


def run(program, *case, check=True, **extra):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    env.update(extra)
    p = subprocess.run([str(program), *case], env=env, capture_output=True, text=True, timeout=1500)
    if check:
        assert p.returncode == 0 and f"gpuselect: PASS {case[0]}" in p.stdout, p.stdout + p.stderr
    return p


# the random streams of the `streams` case: SHARDS runs of STREAMS seeds each; the `cuts` case: CUT_SHARDS runs of CUT_STREAMS
SHARDS, STREAMS = 12, 100
CUT_SHARDS, CUT_STREAMS = 4, 5
FALLBACK = "pc_game: Vulkan stopped: the device was lost (test); using the original renderer"

# The second mutation: GP1(00h)/GP1(01h) in the middle of an upload drop the pixels that had arrived (the fault of the
# m7-vksink20afix1 r1 review): up_cancel's write is taken out, and so is the same write where m7-framelist20a has its own.
CANCEL_BLOCK = "    if (up.active) {\n        env_now(env);\n        up_apply(&up, up.idx, env[5], NULL);"
CANCEL_OTHER = "        if (up.active && s.up_live) {"

# The mutation: the one line of gpu_soft.c that carries a textured polygon's own texture page into the draw mode works only while
# the software GPU draws, so in Vulkan mode the page is not carried (the fault of the m7-vksink20a r1 review).
CARRY_LINE = "g.draw_mode = (g.draw_mode & ~TPAGE_ATTR_MASK) | (tpage & TPAGE_ATTR_MASK);"


@pytest.fixture(scope="module")
def mutant(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("gpuselect-mutant")
    text = (ROOT / "src/pc/gpu/gpu_soft.c").read_text()
    assert text.count(CARRY_LINE) == 1
    (tmp / "gpu_soft.c").write_text(text.replace(CARRY_LINE, "if (!draw_off) { " + CARRY_LINE + " }"))
    p = build(tmp / "pc_gpuselect_mutant", [tmp / "gpu_soft.c"])        # its objects come before the library's
    assert p.returncode == 0, p.stderr
    return tmp / "pc_gpuselect_mutant"


@pytest.fixture(scope="module")
def cancel_mutant(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("gpuselect-cancel-mutant")
    text = (ROOT / "src/pc/gpu/gpu_select.c").read_text()
    assert text.count(CANCEL_BLOCK) == 1 and text.count(CANCEL_OTHER) <= 1
    text = text.replace(CANCEL_BLOCK, CANCEL_BLOCK.replace("if (up.active)", "if (0 && up.active)"))
    (tmp / "gpu_select.c").write_text(text.replace(CANCEL_OTHER, CANCEL_OTHER.replace("up.active", "0")))
    p = build(tmp / "pc_gpuselect_cancel_mutant", [tmp / "gpu_select.c"])
    assert p.returncode == 0, p.stderr
    return tmp / "pc_gpuselect_cancel_mutant"


# The faults of the m7-sinkmerge20a r1 review and of the code that closed them (m7-sinkmerge20afix1), one mutant of gpu_select.c
# each: (the text, what replaces it). Every one must make a case of the three below fail.
SWITCH_MUTANTS = {
    # finding 3: a drawing kind outside "the scope" was never judged
    "kind-not-judged": ("                if (row_outside(cmd, r)) {", "                if (scope == SCOPE_IN && row_outside(cmd, r)) {"),
    # finding 1: the recorder's sink handed the packets to the software GPU, past the switch
    "packets-past-the-switch": ("    select_sink(words, count, user);\n    if (after != NULL) {",
                                "    gpu_soft_sink(words, count, user);\n    if (after != NULL) {"),
    "packets-dropped": ("    select_sink(words, count, user);\n    if (after != NULL) {", "    (void)user;\n    if (after != NULL) {"),
    "hold-not-kept": ("if (mode == GPU_SELECT_VULKAN && s.soft_holds != 0) {", "if (0 && s.soft_holds != 0) {"),
    # finding 2: the button pictures were written into the software GPU's VRAM alone
    "pictures-not-on-vulkan": ("        (void)vkback_write(x, y, w, h, in);\n        s.mirror_fresh = 0;", "        s.mirror_fresh = 0;"),
    "pictures-not-on-the-shadow-copy": (
        "            (void)vkback_write(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);\n            p->box.w = 0;",
        "            p->box.w = 0;"),
    "pictures-not-in-the-journal": ("    if (s.j_big) {\n        return;\n    }\n    if (n + 1u > JOURNAL_WORDS - s.j_used) {",
                                    "    if (n != 0) {\n        return;\n    }\n    if (n + 1u > JOURNAL_WORDS - s.j_used) {"),
    "vulkan-writes-not-reported": ("    if (s.watch == NULL || s.mode != GPU_SELECT_VULKAN) {\n        return;",
                                   "    if (n != 0) {\n        return;"),
    "vulkan-upload-end-not-reported": ("if (s.watch != NULL && s.mode == GPU_SELECT_VULKAN && (env[5] & 3u) == 0) {",
                                       "if (0 && s.watch != NULL) {"),
    # ---- the faults of the m7-sinkmerge20afix1 r1 review (m7-sinkmerge20afix2) ----
    # finding 1: a textured polygon's row was judged by its share alone (a far pixel did not count) ...
    "far-not-counted": ("    row->far += far;", "    row->far += kind == KIND_TEXTURED ? 0u : far;"),
    # ... the polygon's coverage is not asked (a pixel beside it passes when its colour is a step away) ...
    "coverage-not-asked": ("        diff_near[i] = (u8)(covered[k] && near_px(buf_c[k], vk[k], tol));",
                           "        diff_near[i] = (u8)near_px(buf_c[k], vk[k], tol);"),
    # ... and what cannot be judged is called fine
    "not-judged-called-fine": ("            unjudged = differing;", "            unjudged = 0u * differing;"),
    "stray-called-carried": ("        if (was) {\n            s.stats.pixels_stray += n;", "        if (was < 0) {\n            s.stats.pixels_stray += n;"),
    # ... or is judged though it cannot be drawn again: under the recorder's hold, in a call a listener wrote in
    "held-call-judged": ("            s.soft_holds == 0) {", "            1) {"),
    "patched-call-judged": ("info->n <= MAX_POLY_WORDS && s.call_patches == 0 &&", "info->n <= MAX_POLY_WORDS && 1 &&"),
    # finding 2: a primitive whose box reaches the font page was reported as a write there, drawn there or not
    "box-called-a-write": ("            watch_exact(w, n, env, &b);",
                           "            u32 x = b.x > 960u ? b.x : 960u, y = b.y > 256u ? b.y : 256u;\n\n            if (0) {\n"
                           "                watch_exact(w, n, env, &b);\n            }\n"
                           "            s.watch(GPU_WRITE, x, y, b.x + b.w - x, b.y + b.h - y);"),
    # finding 3: in shadow mode a listener's write during a call reached the Vulkan copy when the call was over
    "patches-at-the-end": ("            b->at = gpu_soft_gp0_at();", "            b->at = ~0u;"),
}


@pytest.fixture(scope="module")
def switch_mutant(tmp_path_factory):
    built = {}

    def make(name):
        if name not in built:
            tmp = tmp_path_factory.mktemp("gpuselect-" + name)
            old, new = SWITCH_MUTANTS[name]
            text = (ROOT / "src/pc/gpu/gpu_select.c").read_text()
            assert text.count(old) == 1, name
            (tmp / "gpu_select.c").write_text(text.replace(old, new))
            p = build(tmp / "pc_gpuselect_mutant", [tmp / "gpu_select.c"])
            assert p.returncode == 0, p.stderr
            built[name] = tmp / "pc_gpuselect_mutant"
        return built[name]
    return make


def failed(p):
    return p.returncode == 1 and "gpuselect: FAIL" in p.stdout and "PASS" not in p.stdout


def vulkan_lines(p):
    return [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]


@pytest.mark.parametrize("case", ["soft", "args"])
def test_the_default_is_the_software_gpu_itself(program, case):
    p = run(program, case)
    assert "ulkan" not in p.stderr and "gpu_select:" not in p.stderr, p.stderr     # nothing started, no report at exit


@pytest.mark.skipif(WITH_VULKAN, reason="the ordinary build's answer")
def test_a_build_without_vulkan_refuses_the_mode(program):
    p = run(program, "no-vulkan")
    assert "gpu_select:" not in p.stderr, p.stderr


@vulkan
def test_the_scene_on_the_vulkan_gpu_equals_the_software_gpu(program):
    p = run(program, "vulkan")
    assert vulkan_lines(p) == [] and "pc_game: renderer=vulkan (" in p.stderr, p.stderr
    assert "gpu_select: renderer=vulkan (" in p.stderr and "dithered polygons=1, textured under a texture window=1, lines=1" in p.stderr, p.stderr
    assert "copies=2, reads=1" in p.stderr and "gpu_select: class 40h line, flat: commands=1\n" in p.stderr, p.stderr
    assert "gpu_select: class 30h triangle, Gouraud under dithering: commands=1\n" in p.stderr, p.stderr


@vulkan
def test_a_change_of_mode_between_frames_keeps_the_picture(program):
    p = run(program, "switch")
    assert vulkan_lines(p) == [], p.stderr
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout


@vulkan
def test_shadow_mode_names_the_first_difference_by_class(program):
    p = run(program, "shadow")
    assert "pc_game: renderer=original, shadowed by vulkan (" in p.stderr, p.stderr
    first = [ln for ln in p.stderr.splitlines() if "first difference" in ln]
    assert len(first) == 1 and "in frame 3: 20h (triangle, flat): 1 of " in first[0] and "first at (119, 109)" in first[0], p.stderr
    assert "vulkan=0x7C1F" in first[0], first[0]
    out = p.stdout.splitlines()
    assert out.count("gpu_select: shadow: inside the tolerance") == 1 and "gpu_select: shadow: outside the tolerance: 20h" in out, p.stdout
    row = [ln for ln in out if ln.startswith("gpu_select: class 20h triangle, flat:")][-1]
    assert " differing=1 " in row and row.endswith(" OUTSIDE"), row
    # the report at exit: the carried pixel of the frame that was not compared
    assert "carried in from frames not compared: 1 pixels" in p.stderr, p.stderr


@vulkan
def test_a_failure_while_drawing_goes_on_with_the_software_gpu(program):
    p = run(program, "fallback")
    assert vulkan_lines(p) == ["pc_game: Vulkan stopped: the device was lost (test); using the original renderer"], p.stderr
    assert "gpu_select: renderer=original frames=" in p.stderr and "fallbacks=1" in p.stderr, p.stderr


@vulkan
def test_the_state_crosses_a_change_of_mode(program):
    p = run(program, "carry")
    assert vulkan_lines(p) == ["pc_game: Vulkan stopped: the device was lost (test); using the original renderer"] * 2, p.stderr


@vulkan
@pytest.mark.parametrize("shard", range(SHARDS))
def test_random_streams_cut_at_any_word_equal_the_original_run(program, shard):
    p = run(program, "streams", str(shard * STREAMS), str(STREAMS))
    assert f"{STREAMS} streams, each changed by choice and by a forced failure: 0 differences" in p.stdout, p.stdout
    cut = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: second cut:")][0]
    n = [int(v) for v in re.findall(r" (\d+)", cut)]
    assert sum(n[:4]) == STREAMS and min(n) > 0, cut      # every kind of cut, an upload half sent and a read half done occurred
    # every comparison came before any pixel was taken from the original run, and none was taken outside a drawn box
    first = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: compared first:")][0]
    assert int(re.search(r"(\d+) comparisons", first).group(1)) >= STREAMS and first.endswith("anywhere else: 0"), first
    cancelled = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: uploads cancelled in the middle")][0]
    assert int(cancelled.rsplit(" ", 1)[1]) >= 20, cancelled


@vulkan
def test_a_cancelled_upload_keeps_the_pixels_that_arrived(program):
    p = run(program, "cancel")
    assert vulkan_lines(p) == [FALLBACK] * 16, p.stderr       # 2 words x 4 mask settings x 2 failures


@vulkan
def test_a_copy_over_its_own_source_smears_as_the_original_does(program):
    p = run(program, "overlap")
    assert vulkan_lines(p) == [], p.stderr


@vulkan
@pytest.mark.parametrize("shard", range(CUT_SHARDS))
def test_exact_streams_cut_after_every_word_equal_the_original_run(program, shard):
    p = run(program, "cuts", str(shard * CUT_STREAMS), str(CUT_STREAMS))
    out = p.stdout.splitlines()
    head = [ln for ln in out if ln.startswith("gpuselect: cuts: streams")][0]
    assert "none taken from another run: 0 differences" in head and int(re.search(r"(\d+) cuts", head).group(1)) >= 40 * CUT_STREAMS, head
    kinds = [int(v) for v in re.findall(r" (\d+)", [ln for ln in out if ln.startswith("gpuselect: cuts: inside")][0])]
    # in an upload's data, an upload half sent, a read half done; every stream cancels one upload in the middle
    assert kinds[0] > 0 and kinds[1] > 0 and kinds[2] > 0 and kinds[-2] >= CUT_STREAMS and kinds[-1] >= CUT_STREAMS, out[-3:]


@vulkan
def test_the_mutant_that_drops_a_cancelled_upload_fails_all_three(cancel_mutant):
    p = run(cancel_mutant, "cancel", check=False)
    assert p.returncode == 1 and "gpuselect: FAIL GP1(01h) in an upload" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
    p = run(cancel_mutant, "cuts", "0", str(CUT_STREAMS), check=False)
    assert p.returncode == 1 and "gpuselect: FAIL stream" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
    p = run(cancel_mutant, "streams", "0", str(STREAMS), check=False)
    assert p.returncode == 1 and "gpuselect: FAIL stream" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr


@vulkan
def test_the_mutant_that_does_not_carry_the_texture_page_fails_both(mutant):
    p = run(mutant, "carry", check=False)
    assert p.returncode == 1 and "gpuselect: FAIL line" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
    p = run(mutant, "streams", "0", str(STREAMS), check=False)
    assert p.returncode == 1 and "gpuselect: FAIL stream" in p.stdout and "first difference after op" in p.stdout, p.stdout + p.stderr
    assert "PASS" not in p.stdout, p.stdout


@vulkan
def test_no_driver_falls_back_with_one_line_and_greys_the_row(program, tmp_path):
    none = str(tmp_path / "no-driver.json")
    p = run(program, "cannot", VK_ICD_FILENAMES=none, VK_DRIVER_FILES=none)
    lines = vulkan_lines(p)
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: ") and lines[0].endswith("; using the original renderer"), p.stderr
    assert "gpuselect: greyed: This system has no supported graphics device" in p.stdout, p.stdout
    assert "gpu_select:" not in p.stderr, p.stderr


# ---- m7-sinkmerge20afix1: every listener goes through the switch, every drawing kind is judged ---------------------------------

KINDS = ("dithered polygons", "textured under a texture window", "lines")
# the runs of the `scope` case: the kind each one draws, the class row that must be named when its pixels are wrong
SCOPE_RUNS = (("line", "lines", "40h line, flat"), ("window-rectangle", KINDS[1], "64h rectangle, texture under a texture window"),
              ("dither-gouraud", KINDS[0], "30h triangle, Gouraud under dithering"),
              ("window-quad-mask", KINDS[1], "2Ch quad, flat, texture under a texture window"),
              ("window-quad-colour", KINDS[1], "2Ch quad, flat, texture under a texture window"),
              ("dither-textured-mask", KINDS[0], "24h triangle, flat, texture under dithering"),
              ("dither-textured-colour", KINDS[0], "24h triangle, flat, texture under dithering"))
VERDICTS = ("gpu_select: shadow: inside", "gpu_select: shadow: outside", "gpu_select: shadow: no verdict")


def reports(out, title):
    """The switch's report lines printed after the line `title`, up to the verdict."""
    lines = out.splitlines()
    at = lines.index(title)
    end = next(i for i in range(at, len(lines)) if lines[i].startswith(VERDICTS))
    return lines[at + 1:end + 1]


@vulkan
def test_shadow_mode_judges_lines_texture_windows_and_dithered_polygons(program):
    p = run(program, "scope")
    assert vulkan_lines(p) == [], p.stderr
    for name, kind, row in SCOPE_RUNS:
        clean = reports(p.stdout, f"gpuselect: scope {name}: clean")
        assert clean[-1] == "gpu_select: shadow: inside the tolerance", clean
        judged = [ln for ln in clean if ln.startswith(f"gpu_select: shadow: {kind}: judged in ")]
        assert len(judged) == 1 and int(judged[0].split(" judged in ")[1].split()[0]) >= 1, clean
        # a kind that did not come is said not to have come: never counted as equal
        for other in KINDS:
            if other != kind:
                assert f"gpu_select: shadow: {other}: not seen (no verdict)" in clean, clean
        title = [ln for ln in p.stdout.splitlines() if ln.startswith(f"gpuselect: scope {name}: ") and "wrong pixel" in ln]
        assert len(title) == 1, p.stdout
        wrong = reports(p.stdout, title[0])
        code = row[:3]
        assert wrong[-1] == f"gpu_select: shadow: outside the tolerance: {code}", wrong
        line = [ln for ln in wrong if ln.startswith(f"gpu_select: class {row}: ")]
        assert len(line) == 1 and line[0].endswith(" OUTSIDE"), wrong
        # one wrong pixel, and the row is outside by its far pixel, not by its share
        if not row.startswith(("40h", "64h")):
            assert " far=0 " not in line[0] and " not_judged=0 " in line[0], line[0]
    # what the comparison cannot judge is counted, printed as not judged, and the run has no verdict: never `inside`
    two = reports(p.stdout, "gpuselect: scope two-commands")
    row = [ln for ln in two if ln.startswith("gpu_select: class 2Ch quad, flat, texture under a texture window: ")]
    assert len(row) == 1 and row[0].endswith(" NOT JUDGED") and " not_judged=0 " not in row[0], two
    assert [ln for ln in two if ln.startswith("gpu_select: shadow: not judged: ") and ln.endswith(": 2Ch")], two
    assert two[-1] == "gpu_select: shadow: no verdict: pixels were not judged", two
    stray = reports(p.stdout, "gpuselect: scope stray")
    assert "gpu_select: shadow: not judged: 1 pixels differing outside every compared call" in stray, stray
    assert stray[-1] == "gpu_select: shadow: no verdict: pixels were not judged", stray
    assert not any(ln.startswith("gpu_select: shadow: inside") for ln in two + stray)
    # so are a single polygon under the recorder's hold and one in a call a listener wrote in
    for title, code in (("gpuselect: scope held", "2Ch"), ("gpuselect: scope patched", "30h")):
        part = reports(p.stdout, title)
        assert [ln for ln in part if ln.startswith("gpu_select: shadow: not judged: ") and ln.endswith(": " + code)], part
        assert part[-1] == "gpu_select: shadow: no verdict: pixels were not judged", part
        assert not any(ln.startswith("gpu_select: shadow: inside") for ln in part)
    # met only in a frame that was not compared: no verdict, and the line says so
    late = reports(p.stdout, "gpuselect: scope not-compared")
    assert "gpu_select: shadow: lines: seen in 1 commands, none in a compared call (no verdict)" in late, late
    assert [ln for ln in late if ln.startswith("gpu_select: class 40h line, flat: ")][0].endswith(" (not compared: no verdict)"), late


@vulkan
def test_the_mutant_that_does_not_judge_a_kind_fails_scope(switch_mutant):
    p = run(switch_mutant("kind-not-judged"), "scope", check=False)
    assert failed(p) and 'scope_kind("line"' in p.stdout, p.stdout + p.stderr


@vulkan
@pytest.mark.parametrize("name,line", [
    ("far-not-counted", 'scope_kind("window-quad-mask"'),
    ("coverage-not-asked", 'scope_kind("dither-gouraud"'),
    ("not-judged-called-fine", "st.pixels_unjudged >= 1"),
    ("stray-called-carried", "st.pixels_stray == 1"),
    ("held-call-judged", "st.rows_unjudged == 1 && st.pixels_unjudged >= 1"),
    ("patched-call-judged", "st.pixels_unjudged >= 1 && st.rows_unjudged == 1"),
])
def test_the_mutants_that_call_a_wrong_pixel_fine_fail_scope(switch_mutant, name, line):
    """The planted faults of the comparison (m7-sinkmerge20afix2, finding 1): each is the old behaviour, or one way of leaving a
    pixel out, and must fail at its own control."""
    p = run(switch_mutant(name), "scope", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr


@vulkan
def test_every_far_pixel_kind_fails_by_itself(switch_mutant):
    """With the far pixels left out of the verdict, all four one-pixel controls of the textured polygons would pass: the report of
    the mutant's first one says `far=1` and is not OUTSIDE (so it is the far pixel, nothing else, that fails the real run)."""
    p = run(switch_mutant("far-not-counted"), "scope", check=False)
    title = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: scope window-quad-mask: 1 wrong pixel(s)")]
    assert len(title) == 1, p.stdout
    wrong = reports(p.stdout, title[0])
    assert wrong[-1] == "gpu_select: shadow: inside the tolerance", wrong


@vulkan
def test_a_listeners_write_in_a_call_is_on_both_copies_before_the_next_command(program):
    p = run(program, "late")
    late = reports(p.stdout, "gpuselect: late")
    assert late[-1] == "gpu_select: shadow: inside the tolerance" and not any("not judged" in ln for ln in late), late


@vulkan
def test_the_mutant_that_writes_a_listeners_pixels_at_the_end_of_the_call_has_no_verdict(switch_mutant):
    p = run(switch_mutant("patches-at-the-end"), "late", check=False)
    assert failed(p) and "st.patches_late == 0" in p.stdout, p.stdout + p.stderr
    late = reports(p.stdout, "gpuselect: late")
    assert "gpu_select: shadow: not judged: 8 writes of a listener reached the Vulkan copy late" in late, late
    assert late[-1] == "gpu_select: shadow: no verdict: pixels were not judged", late


def test_a_packet_listener_hears_every_packet_and_the_hold_refuses_vulkan(program):
    p = run(program, "listener-soft")
    assert "ulkan" not in p.stderr and "gpu_select:" not in p.stderr, p.stderr


@pytest.mark.parametrize("name,line", [("packets-dropped", "the original renderer under a packet listener"), ("hold-not-kept", "recorder")])
def test_the_listener_mutants_fail_without_a_driver(switch_mutant, name, line):
    p = run(switch_mutant(name), "listener-soft", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr


@vulkan
def test_a_packet_listener_in_every_mode_across_a_change_and_a_failure(program):
    p = run(program, "listener")
    assert vulkan_lines(p) == [FALLBACK], p.stderr
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout


@vulkan
def test_the_listener_that_feeds_the_software_gpu_past_the_switch_fails(switch_mutant):
    p = run(switch_mutant("packets-past-the-switch"), "listener", check=False)
    assert failed(p) and "st.calls_compared == plain_calls" in p.stdout, p.stdout + p.stderr


def test_button_pictures_on_the_original_renderer_through_the_switch(program):
    p = run(program, "glyphs-soft")
    assert "ulkan" not in p.stderr and "gpu_select:" not in p.stderr, p.stderr


@vulkan
def test_button_pictures_in_every_mode_across_layout_renderer_and_failure(program):
    p = run(program, "glyphs")
    assert vulkan_lines(p) == [FALLBACK], p.stderr
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout


@vulkan
@pytest.mark.parametrize("name,line", [
    # shadow mode is played first and is whole under this mutant; its visit to the Vulkan renderer, where the layout changes, is not
    ("pictures-not-on-vulkan", "FAIL the first layout again: pixel "),
    ("pictures-not-on-the-shadow-copy", "FAIL a font upload and a draw from it in one call"),
    ("pictures-not-in-the-journal", "FAIL the software GPU after the failure"),
    # the triangle that draws into the font page is the first write the Vulkan renderer would not report
    ("vulkan-writes-not-reported", "FAIL after a triangle into the font page"),
    # the m7-sinkmerge20afix1 r1 review, finding 2: the triangle beside the page costs the pictures on Vulkan
    ("box-called-a-write", "FAIL after a triangle beside the font page"),
    # finding 3: the rectangle of the same call samples the font before the pictures are on the Vulkan copy
    ("patches-at-the-end", "FAIL a font upload and a draw from it in one call"),
    ("vulkan-upload-end-not-reported", "FAIL the font with the first layout's pictures"),
])
def test_the_button_picture_mutants_fail(switch_mutant, name, line):
    p = run(switch_mutant(name), "glyphs", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr
