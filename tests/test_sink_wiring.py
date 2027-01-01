"""The real tree after a merge: every feature of the renderer package and of 2.0 beside it is still built and still reached.

One test per feature (m7-sinkmerge20a: git merged pc_main.c without a conflict and without the census block). Each reads the
tree itself, like tests/test_aim_wiring.py, never a fixture: a line a merge drops makes its test fail. What the features do is
tested where they live (tests/test_pc_gpuselect.py, test_pc_vkpresent.py, test_vk_fbcensus.py, test_fsr_sdk.py, test_pc_flickcap.py).
"""
import os
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import configure_pc  # noqa: E402


def text(rel):
    return (ROOT / rel).read_text()


def body(src, head):
    """The text of the function whose definition line starts with `head`, up to the first line that is a lone `}`."""
    assert src.count("\n" + head) == 1, head
    start = src.index("\n" + head)
    return src[start:src.index("\n}\n", start)]


def test_the_renderer_switch_is_built_and_every_gpu_call_of_the_game_goes_through_it():
    _, runtime, *_ = configure_pc.pc_sources(ROOT)
    for rel in ("src/pc/gpu/gpu_select.c", "src/pc/gpu/vk/vk_backend.c", "src/pc/features/renderer_opt.c"):
        assert rel in runtime, rel
    main = text("src/pc/game/pc_main.c")
    assert '#include "../features/renderer_opt.h"' in main
    start = body(main, "int main(int argc, char **argv) {")
    # the switch leaves the argument list before the option loop reads it
    assert start.index("pc_renderer_opt_args(&argc, argv);") < start.index('strcmp(argv[i], "--aim-2.0") == 0')
    frontend = text("src/pc/game/frontend.c")
    assert "gpu_select_reset();\n    gpu_select_install();" in frontend
    # the picture, the frame dumps, the hash and the overlay's font are read from the renderer that draws
    assert "gpu_soft_vram" not in frontend and "gpu_soft_install" not in frontend
    assert frontend.count("gpu_select_vram()") == 3 and "gpu_select_vram_hash()" in frontend
    assert "Moji_window_gradients}, gpu_select_vram);" in body(frontend, "static void start_overlay(const PcFrontend *f) {")
    assert "PcOverlayGameFont){gpu_select_vram()," in text("src/pc/features/options/options_screen.c")
    libgpu = text("src/pc/psyq/libgpu.c")
    assert libgpu.count("gpu_select_gpuread()") == 2 and "gpu_soft_gpuread" not in libgpu


def test_a_black_picture_asks_for_no_vram():
    """The window's picture and the overlay's font: under Vulkan each look at the VRAM is a readback (skip_compare.py counts them in the game)."""
    vblank = body(text("src/pc/game/frontend.c"), "static void on_vblank(u32 vblank) {")
    window = vblank[vblank.index("static u8 rgb[PC_DISPLAY_RGB_MAX];"):]
    assert window.count("gpu_select_vram(") == 1 and "gpu_select_vram_hash" not in window and "pc_display_rgb(area.blank ? NULL : gpu_select_vram(), &area, rgb, sizeof(rgb))" in window
    assert window.index("area.blank = 1;") < window.index("gpu_select_vram()")
    assert window.index("pc_overlay_layers_hold(area.blank);") < window.index("pc_overlay_compose()")
    rgb = body(text("src/pc/gpu/display.c"), "size_t pc_display_rgb(const u16 *vram, const PcDisplayArea *a, u8 *rgb, size_t size) {")
    assert "if (a->blank) {" in rgb and rgb.index("if (a->blank) {") < rgb.index("vram + ")


def test_after_a_skip_the_picture_waits_for_new_drawing():
    """Not for a time alone: skip_compare.py --endings (over, support) shows an old picture without it. What is old: pc_gpuselect.c, `unseen`."""
    vblank = body(text("src/pc/game/frontend.c"), "static void on_vblank(u32 vblank) {")
    assert "if (f->unseen || f->blank > 0 || gpu_select_picture_old()) {" in vblank


def test_the_drawing_nobody_sees_is_one_flag_and_one_rule():
    """The flag is set by the switch alone, and both GPUs ask the same function: no second list of what is left out."""
    select, soft, vk = (text("src/pc/gpu/" + f) for f in ("gpu_select.c", "gpu_soft.c", "vk/gpu_vk.c"))
    assert "gpu_soft_set_unseen(s.unseen && s.mode != GPU_SELECT_SHADOW);" in body(select, "static void unseen_place(void) {")
    assert select.count("gpu_soft_set_unseen(") == 5 and "gpu_soft_set_unseen(0);" in body(select, "static void journal_replay(void) {")
    private = body(select, "static int draw_between(u32 which, GpuBetweenFn blend) {")
    assert private.count("gpu_soft_set_unseen(0);") == 1     # the list's own drawing; the polygons beside it:
    assert "gpu_soft_set_unseen(0);" in body(select, "static int draw_beside(u32 sent[6], const GpuBetweenPolygon *p, u32 n) {")
    assert private.index("if (e->unseen ||") < private.index("gpu_soft_set_unseen(0);") < private.index("vkback_gp0(words,") < private.index("unseen_place();")
    replay = body(select, "static void redraw_vulkan(void *user,")
    assert replay.index("if (entry) gpu_soft_set_unseen(entry->unseen);") < replay.index("vk_feed(") < replay.index("if (entry) unseen_place();")
    assert soft.count("unseen && area_x2 < 320") == 1 and "return gpu_soft_unseen_at(g.area_x2);" in body(soft, "static int draws_unseen(void) {")
    assert vk.count("gpu_soft_unseen_at(g.area_x2)") == 2 and vk.count("unseen_at(") == 2


def test_the_switch_hands_lines_dither_and_windows_to_the_vulkan_gpu_and_copies_to_itself():
    select = text("src/pc/gpu/gpu_select.c")
    assert "vk_copy(words + i, env);" in select and select.count("vkback_gp0(words + i, n);") >= 2
    # a GP1 word first ends an upload that is under way (the cancelled upload keeps its pixels), then goes to the GPUs
    gp1 = body(select, "void gpu_select_gp1(u32 word) {")
    assert gp1.index("up_cancel(word);") < gp1.index("gpu_soft_gp1(word)")
    backend = text("src/pc/gpu/vk/vk_backend.c")
    for name in ("gpu_vk_gp0(", "gpu_vk_gp1(", "gpu_vk_read_vram(", "gpu_vk_write_vram("):
        assert name in backend, name
    _, runtime, *_ = configure_pc.pc_sources(ROOT)
    for rel in ("src/pc/gpu/vk/gpu_vk.c", "src/pc/gpu/vk/lines.c", "src/pc/gpu/vk/copy.c"):     # 2.0's drawing (m7-vkprim20a)
        assert rel in runtime, rel


def test_the_software_gpu_keeps_the_draw_off_test_and_the_write_watch():
    soft = text("src/pc/gpu/gpu_soft.c")
    for head in ("static void exec_fill(const u32 *w) {", "static void exec_vram_copy(const u32 *w) {"):
        fn = body(soft, head)
        assert "if (draw_off) {\n        return;" in fn and "if (watch_write) watch_write(vram, GPU_WRITE, " in fn
        # a fill or a copy is not reported as written when the Vulkan GPU draws and this one only keeps the state
        assert fn.index("if (draw_off) {") < fn.index("watch_write(")
    # every site of either side: lane7's six write-watch calls, the switch's eight uses of the draw-off flag
    assert soft.count("watch_write(vram,") == 6 and soft.count("draw_off") == 8


def test_the_presenter_is_built_and_the_window_reaches_it():
    _, runtime, sdl, *_ = configure_pc.pc_sources(ROOT)
    assert "src/pc/gpu/vk/present.c" in runtime and "src/pc/gpu/vk/vk_device.c" in runtime
    assert "src/pc/sdl/video_vk.c" in sdl
    video = text("src/pc/sdl/video.c")
    for call in ("pc_video_vk_wanted()", "pc_video_vk_open(", "pc_video_vk_draw(", "pc_video_vk_show(", "pc_video_vk_close("):
        assert call in video, call
    assert "vkpresent_open(" in text("src/pc/sdl/video_vk.c")


def test_the_census_block_of_pc_main_is_there_and_complete():
    _, runtime, *_ = configure_pc.pc_sources(ROOT)
    assert "src/pc/gpu/fbcensus.c" in runtime
    main = text("src/pc/game/pc_main.c")
    assert '#include "fbcensus.h"' in main
    assert "static const char *fbcensus_leg;" in main and "static s32 fbcensus_stage(void) {\n    return (u8)Game_stage;" in main
    start = body(main, "int main(int argc, char **argv) {")
    assert "            fbcensus_leg = argv[i + 1];\n" in start      # the table is named after the press file
    block = start[start.index('getenv("PC_FBCENSUS_DIR")'):]
    block = block[:block.index("\n    }\n")]
    assert "static const FbCensusContext fbctx = {pc_hooks_frames_completed, fbcensus_stage};" in block
    # a headless run draws: the switch is installed, once, for the census and the flicker recorder alike (not the software GPU
    # behind its back, and not twice)
    assert block.index("fbcensus_begin_dir(") < block.index("fbcensus_active()")
    assert block.count("gpu_select_install();") == 1
    assert re.search(r"if \(frontend == NULL && \(fbcensus_active\(\) \|\| flicker_log != NULL \|\| between_draw \|\| between_trace \|\| pictures \|\|\s+steps_log != NULL \|\| pc_motion_wanted\(\)\)\) \{\s+"
                     r"gpu_select_reset\(\);\s+gpu_select_install\(\);", block)
    assert "gpu_soft_reset" not in main and "gpu_soft_install" not in main and main.count("gpu_select_reset();") == 1
    assert "fbcensus_begin_dir(fbdir, fbcensus_leg, &fbctx, err, sizeof(err)) != 0" in block
    assert 'return setup_error("PC_FBCENSUS_DIR", err);' in block
    # after the picture is started (frontend is known), before the first pass
    assert start.index("frontend = pc_frontend_start(") < start.index('getenv("PC_FBCENSUS_DIR")') < start.index("pc_jev_start(")
    census = text("src/pc/gpu/fbcensus.c")
    assert "int fbcensus_begin_dir(" in census and "gpu_soft_set_observer(observe, NULL);" in census
    # the class census (m7-shadowscope20a): its include and its one line, behind the framebuffer census's block (which installs
    # the renderer for a headless run) and before the recorders; it takes the tap, a state the software GPU keeps in every mode
    assert "src/pc/gpu/classcensus.c" in runtime and '#include "classcensus.h"' in main
    line = 'if (classcensus_begin_dir(getenv("PC_CLASSCENSUS_DIR"), fbcensus_leg, pc_hooks_frames_completed, err, sizeof(err)) != 0) {'
    assert start.count(line) == 1 and start.index("fbcensus_begin_dir(") < start.index(line) < start.index("pc_flickcap_start(")
    assert "gpu_soft_set_tap(tap, NULL);" in text("src/pc/gpu/classcensus.c")


def test_the_flicker_recorder_block_of_pc_main_is_there_beside_the_census():
    start = body(text("src/pc/game/pc_main.c"), "int main(int argc, char **argv) {")
    assert "pc_flickcap_start(f, D_80098934, flicker_first, flicker_last, err, sizeof(err)) != 0" in start
    assert "atexit(close_flicker_log);" in start
    assert start.index('getenv("PC_FBCENSUS_DIR")') < start.index("pc_flickcap_start(") < start.index("pc_jev_start(")
    # what the recorder cannot record on the Vulkan renderer is refused in one line before the window opens
    refusal = ('    if (flicker_log != NULL && gpu_select_mode() == GPU_SELECT_VULKAN) {\n'
               '        /* before the window opens: what the recorder cannot record there is refused, in one line (flickcap.h) */\n'
               '        return setup_error("--flicker-log", PC_FLICKCAP_NEEDS_ORIGINAL);\n    }\n')
    assert refusal in start
    assert start.index("pc_renderer_opt_args(&argc, argv);") < start.index(refusal) < start.index("frontend = pc_frontend_start(")
    cap = text("src/pc/features/flickcap/flickcap.c")
    begin = body(cap, "int pc_flickcap_start(FILE *f, const u32 *table, u32 first, u32 last, char *err, size_t err_size) {")
    # it takes the hold on the software GPU's pixels before anything else, and listens through the switch
    assert begin.index("gpu_select_hold_soft_pixels(1) != 0") < begin.index("calloc(")
    assert "gpu_select_set_packet_listener(packet_before, packet_after, NULL);" in begin
    end = body(cap, "int pc_flickcap_stop(void) {")
    assert "gpu_select_set_packet_listener(NULL, NULL, NULL);" in end and "(void)gpu_select_hold_soft_pixels(0);" in end


# Who touches the drawing (docs/design-2.0/renderer-plan.md, "Who touches the drawing"). The rule the list is collected by: every
# call, in the game's sources (src/pc without the two GPUs themselves and without the test programs of FOLDERS_OF_TESTS), of a
# function of the software GPU, of the Vulkan back end, of the walker's sink, or of one of the switch's listener calls. Each
# (file, function) has its number of calls and its class here; a call this table does not have fails the test, and so does a
# class that is not one of the four.
THROUGH = "through the switch"
STATE = "state the software GPU keeps in every mode"
ORIGINAL = "the original renderer's pixels: refused on Vulkan before the start"
SHARP = "a sharp picture over the cell, High resolution only: VRAM and the native picture keep the cell"
HIDES = "leaves out drawing nobody sees: original and Vulkan by one rule, shadow draws all"
SITES = {
    ("src/pc/features/fix_flicker/fix_flicker.c", "gpu_select_on_mode"): (1, THROUGH),
    ("src/pc/features/fix_flicker/fix_flicker.c", "gpu_soft_set_offset_wrap"): (1, STATE),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_offset_wrap"): (1, STATE),
    ("src/pc/features/flickcap/flickcap.c", "gpu_select_hold_soft_pixels"): (3, ORIGINAL),
    ("src/pc/features/flickcap/flickcap.c", "gpu_select_set_packet_listener"): (2, THROUGH),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_set_history"): (2, ORIGINAL),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_set_history_id"): (3, ORIGINAL),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_set_tap"): (2, STATE),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_env"): (2, STATE),
    ("src/pc/features/flickcap/flickcap.c", "gpu_soft_stats"): (2, STATE),
    ("src/pc/features/glyphs.c", "gpu_select_watch"): (1, THROUGH),
    ("src/pc/features/glyphs.c", "gpu_select_read_rect"): (3, THROUGH),
    ("src/pc/features/glyphs.c", "gpu_select_write_rect"): (1, THROUGH),
    ("src/pc/features/glyphs.c", "vkback_pictures"): (1, SHARP),
    ("src/pc/features/interp/steps.c", "gpu_soft_env"): (1, STATE),
    ("src/pc/features/interp/steps.c", "gpu_soft_set_tap"): (2, STATE),
    ("src/pc/features/interp/steps.c", "gpu_soft_stats"): (2, STATE),
    ("src/pc/features/key_names.c", "gpu_select_write_rect"): (1, THROUGH),
    ("src/pc/features/precise/lookup.c", "gpu_soft_set_observer"): (1, STATE),
    ("src/pc/features/renderer_opt.c", "vkback_built"): (4, STATE),      # the fourth: the build query of the version banner
    ("src/pc/features/renderer_opt.c", "vkback_device"): (1, STATE),
    ("src/pc/features/steady_models.c", "vkback_exact_counts"): (1, STATE),      # three counters of the back end: no pixel
    ("src/pc/features/upscale/live.c", "vkback_generation"): (1, STATE),      # counts and the shift of FSR 2.3 and 3.1: no pixel
    ("src/pc/features/upscale/live.c", "vkback_page_world"): (1, STATE),
    ("src/pc/features/upscale/live.c", "vkback_unshifted"): (1, STATE),
    ("src/pc/features/upscale/live.c", "vkback_page_clears"): (1, STATE),
    ("src/pc/game/frontend.c", "gpu_soft_display"): (2, STATE),
    ("src/pc/game/frontend.c", "gpu_select_set_unseen"): (1, HIDES),
    ("src/pc/game/pc_main.c", "vkback_upscaler"): (3, STATE),  # build support and current device, no pixels
    ("src/pc/gpu/display.c", "gpu_soft_display"): (1, STATE),
    ("src/pc/gpu/classcensus.c", "gpu_soft_env"): (1, STATE),
    ("src/pc/gpu/classcensus.c", "gpu_soft_set_tap"): (2, STATE),
    ("src/pc/gpu/classcensus.c", "gpu_soft_stats"): (3, STATE),
    ("src/pc/gpu/fbcensus.c", "gpu_soft_display"): (1, STATE),
    ("src/pc/gpu/fbcensus.c", "gpu_soft_env"): (1, STATE),
    ("src/pc/gpu/fbcensus.c", "gpu_soft_set_observer"): (2, STATE),
    ("src/pc/gpu/gpucap.c", "gpu_soft_display"): (1, STATE),
    ("src/pc/gpu/gpucap.c", "gpu_soft_env"): (1, STATE),
    ("src/pc/gpu/gpucap.c", "gpu_soft_set_tap"): (2, STATE),
    ("src/pc/gpu/gpucap.c", "gpu_soft_xfer_pending"): (1, STATE),
}
THE_GPUS = ("src/pc/gpu/gpu_soft.c", "src/pc/gpu/gpu_select.c", "src/pc/gpu/gpu_classic.c")
FOLDERS_OF_TESTS = ("src/pc/gpusoft/", "src/pc/gpuvk/", "src/pc/gputest/", "src/pc/videotest/", "src/pc/functest/")
SITE_RE = re.compile(r"\b(gpu_soft_[a-z0-9_]+|vkback_[a-z0-9_]+|gpu_vk_[a-z0-9_]+|gpu_set_prim_sink|"
                     r"gpu_select_(?:watch|on_mode|set_packet_listener|hold_soft_pixels|read_rect|write_rect|set_unseen))\s*\(")
# the calls that would draw, read or change pixels behind the switch: none of them may stand in SITES at all
PIXELS_PAST_THE_SWITCH = re.compile(r"gpu_soft_(gp0|gp1|gpuread|sink|install|reset|vram|vram_hash|read_vram|write_vram|watch|set_drawing|set_unseen|"
                                    r"state_get|state_set)$|gpu_set_prim_sink$|gpu_vk_|vkback_(gp0|gp1|read|write|reset)$")


def drawing_sites(root=ROOT):
    """{(file, function): [line, ...]} by the rule above."""
    found = {}
    for path in sorted((root / "src/pc").rglob("*.c")) + sorted((root / "src/pc").rglob("*.cpp")):
        rel = path.relative_to(root).as_posix()
        if rel in THE_GPUS or rel.startswith(FOLDERS_OF_TESTS) or rel.startswith("src/pc/gpu/vk/"):
            continue
        source = path.read_text()
        for m in SITE_RE.finditer(source):
            found.setdefault((rel, m.group(1)), []).append(source.count("\n", 0, m.start()) + 1)
    return found


def test_every_place_that_touches_the_drawing_is_listed_and_goes_through_the_switch():
    found = drawing_sites()
    assert {k: len(v) for k, v in found.items()} == {k: n for k, (n, _) in SITES.items()}
    assert sum(len(v) for v in found.values()) == 64
    for (rel, name), (_, kind) in SITES.items():
        assert kind in (THROUGH, STATE, ORIGINAL, HIDES, SHARP), (rel, name)
        assert not PIXELS_PAST_THE_SWITCH.search(name) or (rel, name) in (
            ("src/pc/features/renderer_opt.c", "vkback_start"), ("src/pc/features/renderer_opt.c", "vkback_stop")), (rel, name)
    # Compare the whole table, including duplicates, independently of source positions.
    plan = text("docs/design-2.0/renderer-plan.md")
    header = "| File | Call | Count | Class |\n|---|---|---|---|\n"
    _, table = plan.split(header)
    rows, _ = table.split("\n\nThe five classes:", 1)
    assert rows.splitlines() == [f"| `{rel}` | `{name}` | {count} | {kind} |"
                                 for (rel, name), (count, kind) in SITES.items()]
    assert len(SITES) == 40 and "40 rows, 64 calls" in plan


def test_the_census_of_drawing_sites_sees_a_call_past_the_switch(tmp_path):
    """The planted fault: one feature that installs its own sink (what the flicker recorder did) is found and is not in the list."""
    for rel in ("src/pc/features/glyphs.c", "src/pc/gpu/gpu_soft.c", "src/pc/gpusoft/scenes.c"):
        (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / rel).write_text(text(rel))
    (tmp_path / "src/pc/features/new.c").write_text("void f(void) {\n    old = gpu_set_prim_sink(sink, NULL);\n    gpu_soft_gp0(w, 1);\n}\n")
    found = drawing_sites(tmp_path)
    assert found[("src/pc/features/new.c", "gpu_set_prim_sink")] == [2] and found[("src/pc/features/new.c", "gpu_soft_gp0")] == [3]
    assert all(rel in ("src/pc/features/new.c", "src/pc/features/glyphs.c") for rel, _ in found)       # the GPU and its tests: not sites
    assert all(PIXELS_PAST_THE_SWITCH.search(name) for (rel, name) in found if rel.endswith("new.c"))
    assert not set(found) <= set(SITES)


# ---- m7-sinkmerge20afix2: where the switch decides by a box, a count or a late write --------------------------------------------

COARSE_RE = re.compile(r"\b(Box|Span|Patch)\b|TOL_|PATCHES|JOURNAL_|s\.every|patches_late|patch_lost|pixels_carried|pixels_stray|"
                       r"ends_unread|j_big")
DEFINITION_RE = re.compile(r"^(?:static )?[A-Za-z_][A-Za-z0-9_ ]*[ *]([a-z_0-9]+)\([^;]*$")

# The rule's reader (m7-sinkmerge20afix3: the m7-sinkmerge20afix2 r1 review planted an indented function and the reader, which
# knew file scope by column 0, passed over it). File scope is now where no brace is open, counted over the text with its comments,
# string and character literals and preprocessor lines blanked; indentation and line breaks mean nothing. Everything at file scope
# must be one of:
#   a function: `TYPE WORDS name(PARAMETERS) {`, the head ending in its one parenthesis, no parenthesis inside it;
#   a type: `[typedef|static|const] struct|enum|union [TAG] { ... } [DECLARATORS];`;
#   data with an initializer: `... = { ... };`;
#   a statement without a brace, ending in `;`: a typedef, a prototype (the function's head), a variable (`TYPE WORDS name[N] [= ...]`).
# Anything else is `unparsed` and fails with its line: a head with an attribute's parentheses in it, a function made by a macro, a
# function that returns a function pointer, parameter declarations between the head and the brace, a brace that is never closed or
# never opened, a comment or literal that does not end. A definition the reader does not know could hold a decision nobody listed.
WORD = r"[A-Za-z_]\w*"
HEAD_RE = re.compile(rf"^(?:{WORD}[\s*]+)+({WORD})\s*\([^()]*\)$")
TYPE_RE = re.compile(rf"^(?:(?:typedef|static|const)\s+)*(?:struct|enum|union)(?:\s+{WORD})?$")
VARIABLE_RE = re.compile(rf"^(?:{WORD}[\s*]+)+{WORD}\s*(?:\[[^\[\]]*\]\s*)*(?:=[^=].*)?$", re.S)
TAIL_RE = re.compile(r"^[\w\s*,\[\]]*$")


def unparsed(source, at, why):
    number = source.count("\n", 0, at) + 1
    return AssertionError(f"unparsed: line {number}: {why}: {source.splitlines()[number - 1] if source else ''}")


def blanked(source):
    """`source` with every comment, string and character literal and preprocessor line (with its continuation lines) turned into
    spaces: the same length, the same line breaks."""
    out, i, n = list(source), 0, len(source)
    while i < n:
        if source.startswith("/*", i):
            j = source.find("*/", i + 2)
            if j < 0:
                raise unparsed(source, i, "a comment that does not end")
            j += 2
        elif source.startswith("//", i):
            j = source.find("\n", i)
            j = n if j < 0 else j
        elif source[i] in "\"'":
            j = i + 1
            while j < n and source[j] != source[i]:
                if source[j] == "\n":
                    raise unparsed(source, i, "a literal that does not end")
                j += 2 if source[j] == "\\" else 1
            if j >= n:
                raise unparsed(source, i, "a literal that does not end")
            j += 1
        else:
            i += 1
            continue
        for k in range(i, j):
            if out[k] != "\n":
                out[k] = " "
        i = j
    lines, more = "".join(out).split("\n"), False
    for k, line in enumerate(lines):
        if more or line.lstrip().startswith("#"):
            more = line.rstrip().endswith("\\")
            lines[k] = " " * len(line)
    return "\n".join(lines)


def closing(text, source, at):
    """The index of the brace that closes the one at `at`."""
    depth = 0
    for i in range(at, len(text)):
        depth += (text[i] == "{") - (text[i] == "}")
        if depth == 0:
            return i
    raise unparsed(source, at, "a brace that is never closed")


def file_scope_functions(source):
    """Every function defined in a C file, in order: (name, the text from its head to its closing brace, as written). Fails
    (`unparsed`) on anything at file scope that is none of the forms above."""
    text, found, i, n = blanked(source), [], 0, len(source)
    while i < n:
        if text[i].isspace():
            i += 1
            continue
        j = i
        while j < n and text[j] not in ";{}":
            j += 1
        head = text[i:j].strip()
        if j >= n:
            raise unparsed(source, i, "the file ends inside a declaration")
        if text[j] == "}":
            raise unparsed(source, j, "a closing brace at file scope")
        if text[j] == ";":
            if head and not (head.startswith("typedef ") or HEAD_RE.match(head) or VARIABLE_RE.match(head)):
                raise unparsed(source, i, "not a typedef, a prototype or a variable")
            i = j + 1
            continue
        end = closing(text, source, j)
        m = HEAD_RE.match(head)
        if m and "=" not in head and not head.startswith("typedef "):
            found.append((m.group(1), source[i:end + 1]))
            i = end + 1
            continue
        if not (TYPE_RE.match(head) or (head.count("=") == 1 and head.endswith("="))):
            raise unparsed(source, i, "a block that is not a function's, a type's or an initializer's" if head else "a block without a head")
        semi = text.find(";", end)
        if semi < 0 or not TAIL_RE.match(text[end + 1:semi]) or (not TYPE_RE.match(head) and text[end + 1:semi].strip()):
            raise unparsed(source, end, "what follows the closing brace of a type or an initializer")
        i = semi + 1
    return found


def coarse_functions(source):
    """The functions of a C file whose text (from the head to the closing brace) holds a word of COARSE_RE, in order."""
    found = []
    for name, body in file_scope_functions(source):
        if COARSE_RE.search(body) and name not in found:
            found.append(name)
    return found


def listed_functions(plan):
    """The functions the plan's table names: the first cell of each row between the section's heading and the next heading."""
    section = plan.split("### Where the switch decides by a box, a count or a late write (m7-sinkmerge20afix2)")[1].split("\n### ")[0]
    rows = [ln for ln in section.splitlines() if ln.startswith("| `")]
    names = [n for ln in rows for n in re.findall(r"`([a-z_0-9]+)`", ln.split("|")[1])]
    assert all(ln.count("|") == 4 and ln.split("|")[3].strip() for ln in rows)     # every row says exact or why it is safe
    return names


def test_every_place_that_decides_by_a_box_a_count_or_a_late_write_is_listed():
    found = coarse_functions(text("src/pc/gpu/gpu_select.c"))
    plan = text("docs/design-2.0/renderer-plan.md")
    listed = listed_functions(plan)
    assert sorted(found) == sorted(listed) and len(listed) == len(set(listed))
    assert len(found) == 29 and "The rule gives 29 functions." in plan


def test_the_reader_finds_the_functions_a_second_rule_finds():
    """The reader against a rule that shares nothing with it: the lines of the file that begin a definition at column 0 (the
    pattern the reader used before), and a count made by hand (`grep -c` with that pattern: 72 at
    m7-sinkmerge20afix3, `stray_trace` the last added; 73 with `feats_of`, m7-shadowscope20a; 11 more with the kept frame lists,
    m7-precisejoin20a; 3 more with `gpu_select_draw_exact`, `gpu_select_scale` and `gpu_select_set_scale` of the "Steady models"
    branch, m7-steady20afix1: plus three from flicker (drawing_coord, gpu_select_on_mode and set_active_mode), and two presentation
    history functions, gpu_select_set_picture and gpu_select_shrink, unseen_place, gpu_select_set_unseen and gpu_select_picture_old,
    plus five private drawing functions, keep_lists, gpu_select_motion_lists and gpu_select_layers, the four of the window's
    in-between pictures (gpu_select_between_ahead, _walk, _room and _step, m7-pace60x20a), plus `gpu_select_between_sprites`, m7-backdrop20a,
    and four of the picture's edge (draw_beside, gpu_select_exact_corners, gpu_select_between_fill and _split, m7-pace60x20afix1),
    gpu_select_draw_motion and gpu_select_answer_lists of the velocity picture, m7-motionvec20a,
    gpu_select_answer_lists_off, gpu_select_inputs, gpu_select_inputs_made and gpu_select_restart_lists of FSR 2.3 and 3.1 while playing,
    m7-fsrlive20a, 120 total). A function the two do not agree on, in
    either direction, fails here."""
    source = text("src/pc/gpu/gpu_select.c")
    by_line = [m.group(1) for m in map(DEFINITION_RE.match, source.splitlines()) if m]
    by_brace = [name for name, _ in file_scope_functions(source)]
    assert by_brace == by_line and len(by_brace) == len(set(by_brace)) == 120


def test_the_list_of_coarse_decisions_sees_a_new_one():
    """The planted fault: a function that decides by a box and is not in the plan is found."""
    source = text("src/pc/gpu/gpu_select.c") + "\nstatic int new_guess(const u32 *w) {\n    Box b;\n\n    return b.w != 0;\n}\n"
    found = coarse_functions(source)
    assert found[-1] == "new_guess" and "new_guess" not in listed_functions(text("docs/design-2.0/renderer-plan.md"))
    # and one that decides by none of them is not listed
    assert "sext11" not in found and "env_step" not in found


# the m7-sinkmerge20afix2 r1 review's function, as it wrote it: every line indented
INDENTED = " static int new_guess(void) {\n    Box b = {0};\n    return b.w != 0;\n }\n"


def test_the_list_of_coarse_decisions_sees_an_indented_one():
    """The review's planted fault in the whole source: found, and the census is no longer the plan's list."""
    source = text("src/pc/gpu/gpu_select.c") + INDENTED
    found = coarse_functions(source)
    listed = listed_functions(text("docs/design-2.0/renderer-plan.md"))
    assert found[-1] == "new_guess" and found[:-1] == coarse_functions(text("src/pc/gpu/gpu_select.c"))
    assert sorted(found) != sorted(listed) and len(found) == 30
    # the second rule (column 0) does not see it: the two rules disagree, which test_the_reader_finds_... refuses
    assert "new_guess" not in [m.group(1) for m in map(DEFINITION_RE.match, source.splitlines()) if m]


BODY = " {\n    Box b;\n\n    return b.w != 0;\n}\n"


@pytest.mark.parametrize("form,want", [
    ("static int one_line(const u32 *w)" + BODY, ["one_line"]),
    ("static int two_lines(const u32 *w, u32 count,\n                     u32 *out)" + BODY, ["two_lines"]),
    ("static int brace_below(const u32 *w)\n{\n    Box b;\n\n    return b.w != 0;\n}\n", ["brace_below"]),
    (INDENTED, ["new_guess"]),
    ("\tstatic int with_tabs(void)\n\t{\n\t\tBox b = {0};\n\t\treturn b.w != 0;\n\t}\n", ["with_tabs"]),
    ("static int\nown_line(const u32 *w)" + BODY, ["own_line"]),                             # the return type on its own line
    ("static int Capital(const u32 *w)" + BODY, ["Capital"]),
    ("static Box *pointer(void)" + BODY, ["pointer"]),
    ("static int a(void) { return 0; } static int b(void) { Box x; return x.w != 0; }\n", ["b"]),      # two on one line
    ("static int braces(void) {\n    const char *s = \"}\"; /* } */\n    char c = '}';\n    Box b;\n    return b.w != 0 && s && c;\n}\n", ["braces"]),
    ("static int plain(void) {\n    return 0;\n}\n/* a Box */\n", []),
    ("static u16 store[4];          /* a Box (no decision: not in a function) */\nstatic int after(void);\n", []),
    ("typedef struct {\n    Box box;\n} Holder;\n\nstatic struct {\n    Span span;\n} t;\n\nenum { PATCHES_A, PATCHES_B };\n", []),
    ("#define TOL_NEW 3u\n#define LONG(x) \\\n    { Box x; }\n/* a Box */\n", []),
    ("static int (*table[2])(const u32 *w) = {\n    0, 0\n};\nstatic const Box none = {0, 0, 0, 0};\n", []),     # data, not functions
])
def test_the_reader_of_the_list_knows_each_file_scope_form(form, want):
    """One case per accepted form: a definition on one line, with its parameters on two, with its brace below, indented by
    spaces (the review's) and by tabs, with the return type on a line of its own, with a capital in its name, returning a
    pointer, two on one line, with braces inside a literal and a comment; a function that decides by nothing; a declaration with
    a comment after it and a prototype; types; preprocessor lines (one continued) and a comment; data with an initializer."""
    assert coarse_functions(form) == want
    # behind the real file too: the same functions more
    real = coarse_functions(text("src/pc/gpu/gpu_select.c"))
    assert coarse_functions(text("src/pc/gpu/gpu_select.c") + "\n" + form) == real + want


@pytest.mark.parametrize("form", [
    "static __attribute__((noinline)) int attribute_first(const u32 *w)" + BODY,          # an attribute before the name
    "static int attribute_last(const u32 *w) __attribute__((unused))" + BODY,             # and behind the parameters
    "static int old_style(w)\n    const u32 *w;\n{\n    Box b;\n\n    return b.w != 0;\n}\n",   # K&R: parameter declarations before the brace
    "MAKE_FUNCTION(guess)\n{\n    Box b;\n\n    return b.w != 0;\n}\n",                    # a definition made by a macro
    "DEFINE_GUESS(new_guess, Box);\n",                                                     # a whole function made by a macro
    "static int (*returns_a_function(void))(int)" + BODY,                                  # a function that returns a function pointer
    "static int takes_a_function(int (*fn)(int))" + BODY,                                  # a parenthesis inside the parameters
    "static int never_closed(void) {\n    Box b;\n    return b.w != 0;\n",                 # a brace that is never closed
    "}\n",                                                                                 # one that was never opened
    "static int in_a_comment(void) {\n    Box b;\n    return b.w != 0;\n}\n/* no end\n",   # a comment that does not end
    "static const char *s = \"no end;\nstatic int after_it(void)" + BODY,                  # a string that does not end
    "static int tail(void)" + BODY + "static int half",                                    # the file ends inside a declaration
])
def test_the_reader_of_the_list_fails_on_a_form_it_does_not_know(form):
    """The planted faults of the reader: each holds a function (or what could be one) in a form outside the list above."""
    with pytest.raises(AssertionError, match="unparsed: line "):
        coarse_functions(form)
    # at the end of the real file too
    with pytest.raises(AssertionError, match="unparsed: line "):
        coarse_functions(text("src/pc/gpu/gpu_select.c") + "\n" + form)


def test_the_live_tolerance_has_the_reference_tests_numbers():
    """The live comparison's numbers are the reference test's, each read from its own file (and from this table: a change of
    both files alike still fails here)."""
    want = {"GOURAUD_PERMILLE": "15u", "SLACK": "8u", "STEP": "1u", "STEEP": "64", "STEEP_MAX": "64", "TEXTURED_PERMILLE": "30u", "PAIR_STEP": "2"}
    live = dict(re.findall(r"^#define TOL_([A-Z_]+?)(?:_PIXELS)? +(\w+)", text("src/pc/gpu/gpu_select.c"), re.M))
    ref = dict(re.findall(r"^#define TOL_([A-Z_]+) +(\w+)", text("src/pc/gpuvk/vkcmp.c"), re.M))
    assert live == want
    assert {k: ref[k] for k in ("GOURAUD_PERMILLE", "STEP", "STEEP", "STEEP_MAX", "PAIR_STEP")} == {k: want[k] for k in ("GOURAUD_PERMILLE", "STEP", "STEEP", "STEEP_MAX", "PAIR_STEP")}
    assert ref["TEX_PERMILLE"] == ref["TEX_GOURAUD_PERMILLE"] == want["TEXTURED_PERMILLE"] and ref["SMALL"] == want["SLACK"]


def test_the_pass_order_of_the_features_is_the_one_2_0_has():
    hooks = text("src/pc/runtime/hooks.c")
    assert hooks.count("void pc_hooks_set_features_pass(PcHookFn fn) {") == 1
    # the two calls stand whole, the option table's first (a cut that leaves one of the six lines behind fails too)
    assert ("    if (features_pass_fn != NULL) {\n        features_pass_fn();\n    }\n"
            "    if (pass_start_fn != NULL) {\n        pass_start_fn();\n    }\n") in body(hooks, "void pc_hook_frame(void) {")
    main = text("src/pc/game/pc_main.c")
    assert "pc_hooks_set_features_pass(on_options_pass);" in main and "pc_hooks_set_pass_start(on_aim_pass);" in main
    assert "features_pass(void)" not in main       # the older name of the aim pass: one handler, not two


def test_the_renderer_option_row_and_its_developer_switch():
    opt = text("src/pc/features/renderer_opt.c")
    assert "PC_OPT_RENDERER" in opt and "gpu_select_set_mode(mode, shadow_every, why, sizeof(why)) != 0" in opt
    assert '"--renderer"' in opt
    # 2.0's option table is installed as before
    assert "pc_hooks_set_features_pass(on_options_pass);" in text("src/pc/game/pc_main.c")
    # the row is live: the command line's choice, else the stored value; started with the stored options in place, before they come into force
    table = text("src/pc/features/options/option_table.c")
    row = table[table.index('[PC_OPT_RENDERER] = {.key = "graphics.renderer"'):]
    assert ".built = 1" in row[:row.index("},\n")]
    assert "chosen >= 0 ? chosen : pc_option_stored(PC_OPT_RENDERER)" in body(opt, "PcRenderer pc_renderer_option(void) {")
    start = body(text("src/pc/game/pc_main.c"), "static void start_options(")
    assert start.index("pc_option_set((PcOptionId)i, config->options[i])") < start.index("pc_renderer_opt_start(config_path);") < start.index(
        "pc_option_start();") < start.index("pc_render_scale_start();")


def test_the_resolution_row_and_the_scale():
    """The Resolution row is live: pc_render_scale_option() reads it, the command line first; the window's size is told before the frame edge."""
    table = text("src/pc/features/options/option_table.c")
    row = table[table.index('[PC_OPT_RESOLUTION] = {.key = "graphics.resolution"'):]
    assert ".built = 1" in row[:row.index("},\n")]
    option = body(text("src/pc/features/render_scale.c"), "int pc_render_scale_option(void) {")
    assert option.index("if (chosen != 0) return chosen;") < option.index("window_scale")
    vblank = body(text("src/pc/game/frontend.c"), "static void on_vblank(u32 vblank) {")
    assert vblank.index("pc_render_scale_window(w, h);") < vblank.index("pc_render_scale_frame(vblank);") < vblank.index("pc_display_area(&area);")


def test_the_make_targets_of_the_package_and_of_2_0_are_all_there():
    make = text("Makefile")
    for target in ("pc-vk-sdk", "pc-vk", "pc-vk-game", "pc-vk-present-test", "pc-vk-select-test", "pc-vk-shadow", "pc-vk-test",
                   "pc-fsr-sdk", "pc-fsr-test", "pc-fsr-gpu"):
        assert len(re.findall(r"^%s:" % re.escape(target), make, re.M)) == 1, target
    test = make[make.index("\npc-vk-test: pc-vk\n"):make.index("\nendif\n", make.index("\npc-vk-test: pc-vk\n"))]
    assert "tests/vk_prim.c" in test and "build/pc/pc_vkprim build/pc/vkcmp/scenes.bin" in test     # 2.0's six-stage score
    assert "--wrong-pixel 20" in test and "--wrong-steep $$kind" in test                             # the four negative controls
    assert "tests/test_pc_gpuselect.py" in make and "tools/pc/vk_shadow.py $(VK_SHADOW_ARGS)" in make


def test_the_upscaler_kit_is_pinned_and_has_its_tools():
    lock = text("tools/tools.lock")
    for name in ("fidelityfx-sdk", "miniz-src", "vulkan-headers", "glslang-src"):
        assert '"name": "%s"' % name in lock, name
    for rel in ("tools/pc/fsr_sdk.py", "tools/pc/fsr/fsrtest.cpp", "tools/pc/fsr/mml_ffx_shim.h", "tools/pc/fsr/mml_ffx_providers.cpp",
                "tools/pc/fsr/mml_ffx_provider_external.h", "tests/test_fsr_sdk.py", "docs/design-2.0/upscalers-plan.md"):
        assert (ROOT / rel).is_file(), rel
    make = text("Makefile")
    assert "tools/pc/fsr_sdk.py fetch" in make and "tools/pc/fsr_sdk.py check" in make


def test_no_direct_software_vram_or_install_outside_gpu_and_its_programs():
    """Check identifiers, including function pointers and calls split over lines, also in headers."""
    forbidden = re.compile(r"\bgpu_soft_(?:vram(?:_hash)?|install|reset)\b")
    excluded = {"gpu", "gpusoft", "gpuvk", "videotest"}
    hits = []

    def unreadable(error):
        raise error

    for base in ("src", "include"):
        for folder, dirs, files in os.walk(ROOT / base, onerror=unreadable):
            here = Path(folder)
            if here == ROOT / "src/pc":
                dirs[:] = [d for d in dirs if d not in excluded]
            for name in files:
                path = here / name
                if path.suffix in {".c", ".cpp", ".cc", ".h", ".hpp", ".inc", ".inl"}:
                    for match in forbidden.finditer(path.read_text().replace("\\\n", "")):
                        hits.append((str(path.relative_to(ROOT)), match.group()))
    assert not hits, hits


def test_a_test_program_built_on_another_defines_no_name_twice():
    """tests/pc_smoothedges.c includes tests/pc_scaleplay.c. Both are compiled only where a Vulkan driver is, so two branches that each
    added a `case_memory` met in mml1-2.0 (e1ccf0837a) without a red test. `main` is renamed by the including file."""
    def names(source):
        return {m.group(1) for m in map(DEFINITION_RE.match, source.splitlines()) if m}

    pairs = 0
    for path in sorted((ROOT / "tests").glob("*.c")):
        source = path.read_text()
        for other in re.findall(r'^#include "(\w+\.c)"$', source, re.M):
            pairs += 1
            both = names(source) & names((ROOT / "tests" / other).read_text())
            assert both <= {"main"}, f"{path.name} and {other} both define {sorted(both - {'main'})}"
    assert pairs >= 1


def not_renamed(soft, probe):
    """The functions gpu_soft.c gives to other files that wrap_probe.c, which holds a second copy of it, does not rename: each would exist
    twice in the probe's program, and it would not link."""
    given = re.findall(r"^(?!static\b)[A-Za-z_][\w *]*?\b(gpu_\w+)\([^;{]*\)\s*\{", soft, re.M)
    return sorted(set(given) - set(re.findall(r"^#define (gpu_\w+) second_\w+$", probe, re.M)))


def test_the_second_gpu_of_the_wrap_probe_renames_every_function():
    soft, probe = text("src/pc/gpu/gpu_soft.c"), text("tools/pc/wrap_probe.c")
    assert "gpu_soft_gp0" in not_renamed(soft, "")      # the search finds the functions at all
    assert not_renamed(soft + "\nint gpu_soft_new(void) {\n}\n", probe) == ["gpu_soft_new"]
    assert not_renamed(soft, probe) == []
