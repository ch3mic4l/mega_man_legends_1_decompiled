"""The real tree after a merge: every feature of the renderer package and of 2.0 beside it is still built and still reached.

One test per feature (m7-sinkmerge20a: git merged pc_main.c without a conflict and without the census block). Each reads the
tree itself, like tests/test_aim_wiring.py, never a fixture: a line a merge drops makes its test fail. What the features do is
tested where they live (tests/test_pc_gpuselect.py, test_pc_vkpresent.py, test_vk_fbcensus.py, test_fsr_sdk.py, test_pc_flickcap.py).
"""
import re
import sys
from pathlib import Path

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
    assert frontend.count("gpu_select_vram()") >= 4 and "gpu_select_vram_hash()" in frontend
    libgpu = text("src/pc/psyq/libgpu.c")
    assert libgpu.count("gpu_select_gpuread()") == 2 and "gpu_soft_gpuread" not in libgpu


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
    assert re.search(r"if \(frontend == NULL\) \{\s+gpu_soft_reset\(\);\s+gpu_soft_install\(\);", block)   # a headless run draws
    assert "fbcensus_begin_dir(fbdir, fbcensus_leg, &fbctx, err, sizeof(err)) != 0" in block
    assert 'return setup_error("PC_FBCENSUS_DIR", err);' in block
    # after the picture is started (frontend is known), before the first pass
    assert start.index("frontend = pc_frontend_start(") < start.index('getenv("PC_FBCENSUS_DIR")') < start.index("pc_jev_start(")
    census = text("src/pc/gpu/fbcensus.c")
    assert "int fbcensus_begin_dir(" in census and "gpu_soft_set_observer(observe, NULL);" in census


def test_the_flicker_recorder_block_of_pc_main_is_there_beside_the_census():
    start = body(text("src/pc/game/pc_main.c"), "int main(int argc, char **argv) {")
    assert "pc_flickcap_start(f, D_80098934, flicker_first, flicker_last, err, sizeof(err)) != 0" in start
    assert "atexit(close_flicker_log);" in start
    assert start.index('getenv("PC_FBCENSUS_DIR")') < start.index("pc_flickcap_start(") < start.index("pc_jev_start(")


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
    assert '"graphics.renderer"' in opt and "gpu_select_set_mode(mode, shadow_every, why, sizeof(why)) != 0" in opt
    assert '"--renderer"' in opt
    # 2.0's option table is installed as before
    assert "pc_hooks_set_features_pass(on_options_pass);" in text("src/pc/game/pc_main.c")
    # as it stands: the table's own Renderer row is not built yet (greyed), so --renderer is the one way to the switch;
    # this fails, to be rewritten, when the row is joined to pc_renderer_option()
    table = text("src/pc/features/options/option_table.c")
    row = table[table.index('[PC_OPT_RENDERER] = {.key = "graphics.renderer"'):]
    assert ".built = PC_OPTION_LATER" in row[:row.index("},\n")]
    assert "return chosen;" in body(opt, "PcRenderer pc_renderer_option(void) {")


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
