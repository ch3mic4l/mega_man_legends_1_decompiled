"""The sink switch (src/pc/gpu/gpu_select.c) and the Renderer option (src/pc/features/renderer_opt.c): tests/pc_gpuselect.c, one
case per run, on synthetic input (no game data, no window).

`make pc-vk-select-test` builds the runtime with MML_VK=1 and runs every case on a Vulkan driver (MJS --gpu); it sets MML_VK_TEST=1, and then a renderer that does not start is a failure. In an ordinary build the Vulkan cases are
skipped and the ones that need none run: the default mode is the software GPU's own calls, and the Vulkan mode is refused."""
import os
import re
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gpu_run  # noqa: E402
import vk_shadow  # noqa: E402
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
                           "-Wl,--wrap=vkback_read",    # case_folded2 plants a pixel in what the switch reads back
                           "tests/pc_gpuselect.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)], cwd=ROOT, capture_output=True, text=True)


NO_DEVICE = {"soft", "args", "no-vulkan", "cannot", "listener-soft", "glyphs-soft", "rects"}      # the cases that draw nothing through Vulkan


def run(program, *case, check=True, draws=None, **extra):
    """`draws`: whether this run has to start a device; None: as its case does. Only a mutant that acts otherwise than its case says it."""
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    env.update(extra)
    # Keep the ICD loaded across repeated vkCreateInstance calls in a single case.
    if env.get(gpu_run.CARD, "").startswith("NVIDIA "):
        env["LD_PRELOAD"] = ("libGLX_nvidia.so.0 " + env.get("LD_PRELOAD", "")).rstrip()
    p = subprocess.run([str(program), *case], env=env, capture_output=True, text=True, timeout=1500)
    if gpu_run.CARD in env:
        assert p.returncode >= 0, f"{case} died on signal {-p.returncode}: {p.stdout}{p.stderr}"
    gpu_run.check_drawing(p.stderr, "gpuselect " + " ".join(case), case[0] not in NO_DEVICE if draws is None else draws)
    if check:
        assert p.returncode == 0 and f"gpuselect: PASS {case[0]}" in p.stdout, p.stdout + p.stderr
    return p


@vulkan
@pytest.mark.parametrize("plant,why", [("another card", "not NVIDIA no such card"), ("no name", "it names no device")])
def test_a_run_whose_device_is_not_the_card_is_refused(program, tmp_path, monkeypatch, plant, why):
    """The planted faults of run(): the same good run with another card asked for, and with its stderr, where it names its device, gone."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    if plant == "another card":
        monkeypatch.setenv(gpu_run.CARD, "NVIDIA no such card")
    else:
        monkeypatch.setenv(gpu_run.CARD, os.environ.get(gpu_run.CARD, "NVIDIA no such card"))
        quiet = tmp_path / "quiet"
        quiet.write_text(f'#!/bin/sh\nexec {program} "$@" 2>/dev/null\n')
        quiet.chmod(0o755)
        program = quiet
    with pytest.raises(gpu_run.CardError, match=why):
        run(program, "vulkan")
    code, line = gpu_run.verdict(ledger, 0)
    assert code == 1 and "1 runs judged, 1 not on the card" in line and why in line


@pytest.fixture(scope="module")
def scale(tmp_path_factory):
    """build(NAME, FLAGS...): tests/vk_scale.c as tools/pc/vk_scale.sh builds it."""
    out = tmp_path_factory.mktemp("vkscale")

    def build(name, *more):
        sdk = subprocess.run([sys.executable, "tools/pc/vk_sdk.py", "path"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
        p = subprocess.run(["cc", "-std=gnu17", "-O2", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-pie", "-no-pie",
                            "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk", "-Ibuild/pc/vk", "-isystem", sdk + "/include",
                            "tests/vk_scale.c", *map(str, more), str(LIB), "-T", "src/pc/runtime/arena.ld", "-lm", "-o", str(out / name)], cwd=ROOT, capture_output=True, text=True)
        assert p.returncode == 0, p.stderr
        return out / name
    return build


def first_line(program, card):
    """The program's first line, where it names its device; it is stopped then, or has stopped itself."""
    with subprocess.Popen(["stdbuf", "-oL", str(program)], env={**os.environ, gpu_run.CARD: card}, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) as p:
        line = p.stdout.readline()
        if line:
            p.kill()
        return line, p.stderr.read(), p.wait()


@pytest.mark.skipif(not WITH_VULKAN or gpu_run.CARD not in os.environ, reason="on the card: make pc-vk-select-test")
def test_the_scale_check_refuses_another_device(scale, tmp_path):
    """The planted faults of the device's check in tests/vk_scale.c, main() (its caller: tools/pc/vk_scale.sh): another card asked for, a name that
    only begins like the card's, none, and a device that says it is the processor; and the control, the card itself."""
    card, program = os.environ[gpu_run.CARD], scale("pc_vkscale")
    line, said, _ = first_line(program, card)
    assert line.startswith(f"V9 N=1 {card} limit="), line + said
    for other in ("no such card", card + " ", card[:-1], ""):
        line, said, status = first_line(program, other)
        assert (line, status) == ("", 1) and 'strcmp(getenv("MML_CARD"), gpu_vk_device_name()) == 0' in said, (other, line, said, status)
    (tmp_path / "cpu.c").write_text("int __wrap_gpu_vk_device_is_cpu(void) { return 1; }\n")
    line, said, status = first_line(scale("pc_vkscale_cpu", tmp_path / "cpu.c", "-Wl,--wrap=gpu_vk_device_is_cpu"), card)
    assert (line, status) == ("", 1) and "!gpu_vk_device_is_cpu()" in said, (line, said, status)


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
    "lose-flicker": ("    if (mode_changed) mode_changed(mode);", "    if (mode_changed) mode_changed(mode);\n    gpu_soft_set_offset_wrap(1);"),
    # finding 3: a drawing kind outside "the scope" was never judged
    "kind-not-judged": ("                if (row_outside(cmd, r)) {", "                if (scope == SCOPE_IN && row_outside(cmd, r)) {"),
    # finding 1: the recorder's sink handed the packets to the software GPU, past the switch
    "packets-past-the-switch": ("    select_sink(words, count, user);\n    if (after != NULL) {",
                                "    gpu_soft_sink(words, count, user);\n    if (after != NULL) {"),
    "packets-dropped": ("    select_sink(words, count, user);\n    if (after != NULL) {", "    (void)user;\n    if (after != NULL) {"),
    "hold-not-kept": ("if (mode == GPU_SELECT_VULKAN && s.soft_holds != 0) {", "if (0 && s.soft_holds != 0) {"),
    # finding 2: the button pictures were written into the software GPU's VRAM alone
    "pictures-not-on-vulkan": ("        (void)vkback_write(x, y, w, h, in);\n        list_pixels(x, y, w, h, in);\n        s.mirror_fresh = 0;",
                               "        list_pixels(x, y, w, h, in);\n        s.mirror_fresh = 0;"),
    "pictures-not-on-the-shadow-copy": (
        "            (void)vkback_write(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);\n"
        "            list_pixels(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);\n            p->box.w = 0;",
        "            list_pixels(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);\n            p->box.w = 0;"),
    "pictures-not-in-the-journal": ("    if (s.j_big) {\n        return;\n    }\n    if (n + 1u > JOURNAL_WORDS - s.j_used) {",
                                    "    if (n != 0) {\n        return;\n    }\n    if (n + 1u > JOURNAL_WORDS - s.j_used) {"),
    "vulkan-writes-not-reported": ("    if (s.watch == NULL || s.mode != GPU_SELECT_VULKAN) {\n        return;",
                                   "    if (n != 0) {\n        return;"),
    "vulkan-upload-end-not-reported": ("if (s.watch != NULL && s.mode == GPU_SELECT_VULKAN && (env[5] & 3u) == 0) {",
                                       "if (0 && s.watch != NULL) {"),
    # ---- the drawing a skip leaves out (m7-vkunseen20a) ----
    "unseen-on-the-original-alone": ("s.unseen && s.mode != GPU_SELECT_SHADOW", "s.unseen && s.mode == GPU_SELECT_SOFT"),
    "unseen-in-shadow-mode": ("s.unseen && s.mode != GPU_SELECT_SHADOW", "s.unseen"),
    "unseen-stays-on": ("    s.unseen = on != 0;", "    s.unseen |= on != 0;"),
    "unseen-lost-at-a-failure": ("    watch_place();\n    unseen_place();\n}\n", "    watch_place();\n}\n"),
    "unseen-in-the-journal": ("    gpu_soft_set_unseen(0);     /*", "    /*"),
    "unseen-upload-left-out": ("    if (onto == NULL) {\n        (void)vk_rect(up->x", "    if (onto == NULL && !s.unseen) {\n        (void)vk_rect(up->x"),
    "unseen-old-never": ("        gpu_soft_frames_old();\n", ""),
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
    # ---- the faults of the m7-sinkmerge20afix2 r1 review (m7-sinkmerge20afix3) ----
    # finding 1, the old behaviour: what a compared frame left over is asked at the START of the next compared frame, where under
    # shadow:N (N > 1) the frame before is never a compared one, so it is always called carried
    "leftovers-asked-at-the-next-compared-frame": (
        "            (void)frame_end();\n            if (failed()) {\n                return;\n            }\n"
        "            s.comparing = s.stats.frames % s.every == 0;\n            if (s.comparing) {\n"
        "                s.stats.frames_compared++;\n"
        "                if (!was) {     /* behind a compared frame the two are equal already (frame_end) */\n"
        "                    (void)compare_carried(0);\n                }\n",
        "            s.comparing = s.stats.frames % s.every == 0;\n            if (s.comparing) {\n"
        "                s.stats.frames_compared++;\n                (void)compare_carried(was);\n"),
    # ... the report does not ask for the last compared frame; a change of mode does not ask
    # ---- m7-shadowscope20a: the lines for the semi-transparency modes, the mask bit, dithered lines and reads (case `feats`) ----
    "feat-mode-of-the-draw-mode-for-a-textured-polygon": ("            mode = at < n ? (w[at] >> 21) & 3u : mode;", "            (void)at;\n            (void)n;"),
    "feat-mode-bits-one-off": ("        u32 mode = (env[0] >> 5) & 3u;", "        u32 mode = (env[0] >> 6) & 3u;"),
    "feat-mask-bits-exchanged": ("    feats |= (env[5] & 1u) != 0 ? 1u << FEAT_MASK_SET : 0u;\n    feats |= (env[5] & 2u) != 0 ? 1u << FEAT_MASK_CHECK : 0u;",
                                 "    feats |= (env[5] & 2u) != 0 ? 1u << FEAT_MASK_SET : 0u;\n    feats |= (env[5] & 1u) != 0 ? 1u << FEAT_MASK_CHECK : 0u;"),
    "feat-seen-called-judged": ("            s.feat_seen[feat] += (feats >> feat) & 1u;",
                                "            s.feat_seen[feat] += (feats >> feat) & 1u;\n            s.feat_judged[feat] += (feats >> feat) & 1u;"),
    "feat-of-an-upload-not-judged": ("                    s.up_cmp_feats |= ", "                    s.up_cmp_feats |= 0u * "),
    # m7-shadowscope20a: the commands a compared call holds (Row.held), and the ones that cannot draw (Row.nodraw)
    "held-first-command-only": ("                s.rows[cmd][scope_of(cmd, env)].held += draws_here;",
                                "                s.rows[cmd][scope_of(cmd, env)].held += !found && draws_here;"),
    "held-without-a-pixel": ("                s.rows[cmd][scope_of(cmd, env)].held += draws_here;",
                             "                s.rows[cmd][scope_of(cmd, env)].held += 1u + 0u * (u32)draws_here;"),
    # m7-shadowscope20afix1 (the review's finding 2): the form before, a feature booked for a command with no pixel of its own
    "feat-of-a-command-without-a-pixel-judged": ("            if (draws_here) {\n                info->feats |= feats_of(words + i, n, env);",
                                                 "            if (1) {\n                info->feats |= feats_of(words + i, n, env);"),
    # m7-shadowscope20afix1 (the merge of mml1-2.0 at 711034946e, where vk_feed steps the caller's state): the commands of a
    # compared call booked by the state behind the call
    "held-by-the-state-after-the-call": ("        (void)call_span(words, count, env0, &up0, &span2, &cmd2, &scope2, &again, 1);",
                                         # the two copies stay read: the mutant must compile under -Werror
                                         "        (void)env0;\n        (void)up0;\n"
                                         "        (void)call_span(words, count, env, &up, &span2, &cmd2, &scope2, &again, 1);"),
    # m7-shadowscope20afix1: the judge before the pairs (a quad's two triangles each with a texel move of its own)
    "pairs-not-tried": ("        if (nv == 4 && step[0] <= TOL_PAIR_STEP && step[1] <= TOL_PAIR_STEP) {\n            s32 nu",
                        "        if (0 && nv == 4 && step[0] <= TOL_PAIR_STEP && step[1] <= TOL_PAIR_STEP) {\n            s32 nu"),
    # m7-shadowscope20afix1: the pairs as they first were, only for a quad whose steps are both 1
    "pairs-only-at-step-1": ("        if (nv == 4 && step[0] <= TOL_PAIR_STEP && step[1] <= TOL_PAIR_STEP) {\n            s32 nu",
                             "        if (nv == 4 && step[0] == 1 && step[1] == 1) {\n            s32 nu"),
    "held-in-a-frame-not-compared": ("                s.rows[cmd][scope].nodraw += span_box(&a, &own) == 0;",
                                     "                s.rows[cmd][scope].nodraw += span_box(&a, &own) == 0;\n"
                                     "                s.rows[cmd][scope].held += !s.comparing;"),
    "no-pixels-not-counted": ("                s.rows[cmd][scope].nodraw += span_box(&a, &own) == 0;",
                              "                s.rows[cmd][scope].nodraw += 0u * (u32)span_box(&a, &own);"),
    "feat-of-a-later-command-left-out": ("                info->feats |= feats_of(words + i, n, env);",
                                         "                info->feats |= found ? 0u : feats_of(words + i, n, env);"),
    "feat-dithered-line-without-the-bit": ("    if (group == 2 && (env[0] & 0x200u) != 0) {", "    if (group == 2) {"),
    "reads-not-counted": ("        s.reads_seen += group == 6;", "        s.reads_seen += 0u * group;"),
    "feat-not-seen-called-judged": ("        if (s.feat_seen[kind] == 0) {", "        if (0) {"),
    "report-does-not-end-the-frame": ("        if (frame_end()) {      /* the frame goes on being compared;", "        if (1) {      /*"),
    "mode-change-does-not-end-the-frame": ("    (void)frame_end();  /* leaving shadow mode in a compared frame:", "    /*"),
    # ... a change of mode asks only while the Vulkan picture can be read: the end that cannot be read goes uncounted
    "mode-change-skips-an-unreadable-end": (
        "    (void)frame_end();  /* leaving shadow mode in a compared frame:",
        "    if (vkback_error() == NULL) {\n        (void)frame_end();\n    }\n    /* leaving shadow mode in a compared frame:"),
    # ... a carried pixel is called stray (the loosened side: the sampling must stay what it was)
    "carried-called-stray": ("        if (was) {\n            s.stats.pixels_stray += n;", "        if (was >= 0) {\n            s.stats.pixels_stray += n;"),
    # ... a compared frame whose end cannot be read, or that a failure cuts short, is called fine
    # ... the report's line that says where the first of the pixels outside every compared call is: the box's axes exchanged
    # ... the box of a polygon taken from the sums of vertex and offset without their wrap to 11 bits (the code before this task's
    # last commit): the town replay's 346 pixels
    "box-without-the-wrap": (
        "            x = drawing_coord(w[i], env[4]);\n"
        "            y = drawing_coord(w[i] >> 16, env[4] >> 11);\n",
        "            x = sext11(w[i]) + sext11(env[4]);\n            y = sext11(w[i] >> 16) + sext11(env[4] >> 11);\n"),
    "stray-place-turned": ("            u32 x = i % VW, y = i / VW;", "            u32 x = i / VW, y = i % VW;"),
    "unread-end-not-counted": ("        if (!ok) {\n            s.stats.ends_unread++;\n        }", "        if (!ok) {\n        }"),
    "always-cut": ("return gpu_soft_offset_wrap() ? sext11((u32)sum) : sum;", "return sext11((u32)sum);"),
    "stale-mirror": ("if (!s.mirror_fresh) {", "if (0) {"),
    "cut-short-not-counted": ("        s.stats.ends_unread++;\n        s.comparing = 0;\n    }\n    set_active_mode(GPU_SELECT_SOFT);",
                              "        s.comparing = 0;\n    }\n    set_active_mode(GPU_SELECT_SOFT);"),
    # finding 3: watch_exact without its handling of the picture that cannot be read
    "unreadable-picture-not-reported": (
        "        s.watch(GPU_WRITE, x, y, b->x + b->w - x, b->y + b->h - y);\n        return;",
        "        (void)x;\n        (void)y;\n        return;"),
    # the other error branches of the listeners' calls, each without its handling
    "write-between-calls-does-not-meet-the-failure-vulkan": (
        "            if (s.j_big) {\n                (void)gpu_select_vram();\n            }\n            (void)failed();",
        "            if (s.j_big) {\n                (void)gpu_select_vram();\n            }"),
    "write-between-calls-does-not-meet-the-failure-shadow": (
        "            (void)vkback_write(x, y, w, h, in);\n            list_pixels(x, y, w, h, in);\n"
        "            if (!s.in_call) {\n                (void)failed();\n            }",
        "            (void)vkback_write(x, y, w, h, in);\n            list_pixels(x, y, w, h, in);"),
    "failed-read-in-a-call-answers-yes": ("        return vkback_read(x, y, w, h, out);", "        (void)vkback_read(x, y, w, h, out);\n        return 1;"),
    "shadow-call-does-not-meet-the-failure": (
        "    s.in_call = 0;\n    (void)failed();\n    return executed;\n}\n\n/* one GP0 call in GPU_SELECT_VULKAN",
        "    s.in_call = 0;\n    return executed;\n}\n\n/* one GP0 call in GPU_SELECT_VULKAN"),
    "lost-write-not-counted": ("        list_pixels(0, 0, VW, VH, gpu_soft_vram());\n        late++;",
                               "        list_pixels(0, 0, VW, VH, gpu_soft_vram());"),
    "lost-write-not-written": ("        (void)vkback_write(0, 0, VW, VH, gpu_soft_vram());\n        list_pixels(0, 0, VW, VH, gpu_soft_vram());",
                               "        list_pixels(0, 0, VW, VH, gpu_soft_vram());"),
    "big-write-in-a-call-not-read-back": (
        "    if (s.j_big) {\n        s.mirror_fresh = 0;\n        (void)gpu_select_vram();\n    }\n    (void)failed();\n    return executed;",
        "    (void)failed();\n    return executed;"),
    "big-write-between-calls-not-read-back": (
        "            if (s.j_big) {\n                (void)gpu_select_vram();\n            }\n            (void)failed();",
        "            (void)failed();"),
    "read-outside-the-vram-taken": (
        "x + w > VW || y + h > VH) {\n        return 0;\n    }\n    if (s.mode == GPU_SELECT_VULKAN && s.in_call) {",
        "x + w > VW + 1u || y + h > VH) {\n        return 0;\n    }\n    if (s.mode == GPU_SELECT_VULKAN && s.in_call) {"),
    "write-outside-the-vram-taken": (
        "x + w > VW || y + h > VH) {\n        return 0;\n    }\n    if (s.mode != GPU_SELECT_VULKAN) {\n        gpu_soft_write_vram",
        "x + w > VW + 1u || y + h > VH) {\n        return 0;\n    }\n    if (s.mode != GPU_SELECT_VULKAN) {\n        gpu_soft_write_vram"),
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


# the rule itself (gpu_soft.c) and the Vulkan GPU's use of it
GPU_MUTANTS = {
    "a-column-more": ("gpu_soft.c", "unseen && area_x2 < 320", "unseen && area_x2 <= 320"),
    "texture-pages-too": ("gpu_soft.c", "unseen && area_x2 < 320", "unseen && area_x2 < 1024"),
    "never": ("gpu_soft.c", "unseen && area_x2 < 320", "unseen && area_x2 < 0"),
    "old-but-a-column": ("gpu_soft.c", "width >= 320", "width >= 304"),
    "old-but-a-row": ("gpu_soft.c", "y1 >= i * 256u + 240u", "y1 >= i * 256u + 239u"),
    "old-any-column": ("gpu_soft.c", "x == 0 && width", "x < 1024 && width"),
    "old-any-row": ("gpu_soft.c", "y0 <= i * 256u && ", ""),
    "old-both-at-once": ("gpu_soft.c", "            g.old[i] = 0;", "            g.old[0] = g.old[1] = 0;"),
    "old-for-good": ("gpu_soft.c", "            g.old[i] = 0;", "            ;"),
    "old-right-of-them-too": ("gpu_soft.c", "g.disp.start_x < 320 && g.old", "g.old"),
    "vulkan-draws-on": ("vk/gpu_vk.c", "rect_empty(a) || gpu_soft_unseen_at(g.area_x2)", "rect_empty(a)"),
}


# the faults that the case `unseen` finds on the original renderer, its first one: it stops there, before it starts a device
FOUND_ON_THE_ORIGINAL = {n for n, (rel, _, _) in GPU_MUTANTS.items() if rel == "gpu_soft.c"} | {"unseen-stays-on", "unseen-old-never"}


@vulkan
@pytest.mark.parametrize("name", GPU_MUTANTS)
def test_the_rule_of_what_a_skip_leaves_out_is_needed_as_it_is(tmp_path, name):
    import sys
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import configure_pc
    rel, old, new = GPU_MUTANTS[name]
    text = (ROOT / "src/pc/gpu" / rel).read_text()
    assert text.count(old) == 1, name
    source = tmp_path / Path(rel).name
    source.write_text(text.replace(old, new))
    sdk = configure_pc.vk_build(ROOT, {**os.environ, "MML_VK": "1"})["sdk"]
    p = build(tmp_path / "mutant", ["-DMML_VK", "-isystem", f"{sdk}/include", "-Ibuild/pc/vk", "-Isrc/pc/gpu/vk", "-iquote", ROOT / "src/pc/gpu/vk", source])
    assert p.returncode == 0, p.stderr
    p = run(tmp_path / "mutant", "unseen", check=False, draws=name not in FOUND_ON_THE_ORIGINAL)
    assert failed(p) and "unseen" in p.stdout, p.stdout + p.stderr


@vulkan
def test_a_skip_leaves_out_the_same_drawing_on_both_renderers(program):
    p = run(program, "unseen")
    assert "left out in the frame buffers alone, on both; shadow mode draws all" in p.stdout, p.stdout


@vulkan
@pytest.mark.parametrize("name", [n for n in SWITCH_MUTANTS if n.startswith("unseen-")])
def test_a_fault_in_what_a_skip_leaves_out_is_found(switch_mutant, name):
    p = run(switch_mutant(name), "unseen", check=False, draws=name not in FOUND_ON_THE_ORIGINAL)
    assert failed(p), p.stdout + p.stderr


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


# EXPECTED FAILURES, by stream: drawing differences of the Vulkan renderer that the strict comparison shows (the test before it wrote
# the original run's pixels over them). No limit is widened for them: each stream still fails in the program, in the run and for
# the reason named here (the command, the first pixel, both values, the counts), and this test fails when one of them stops failing,
# fails for another reason, or another stream fails. They are findings for the renderer's owner (m7-vksink20afix3 r1's report has
# each one's small picture); a row leaves this table when the renderer draws its stream as the original does.
EXPECTED_FAILURES = {
    # A textured polygon that draws over its own texture or its own palette: the software GPU reads a texel when it draws the
    # pixel, the Vulkan GPU reads a copy made before the primitive (renderer-plan.md, "VRAM"); the design's table of known gaps
    # does not hold this case. Every row's line must also say that the command itself changes its texture or palette.
    99: ("by choice", "after op 48 (26h, a textured polygon) the Vulkan GPU's pixel (152, 101) is 0x32A4, the original's is 0x2BE2: no move of the texture coordinates within the polygon's steps gives that pixel (384 such pixels of 580 differing)"),
    334: ("by a forced failure", "after op 15 (26h, a textured polygon) the Vulkan GPU's pixel (145, 1) is 0x1081, the original's is 0x00A0: no move of the texture coordinates within the polygon's steps gives that pixel (33064 such pixels of 33064 differing)"),
    435: ("by choice", "after op 71 (3Ch, a textured polygon) the Vulkan GPU's pixel (218, 47) is 0x8ABF, the original's is 0xB79F: no move of the texture coordinates within the polygon's steps gives that pixel (4 such pixels of 4 differing)"),
    438: ("by a forced failure", "after op 22 (36h, a textured polygon) the Vulkan GPU's pixel (174, 124) is 0x4063, the original's is 0x4C40: no move of the texture coordinates within the polygon's steps gives that pixel (2853 such pixels of 3935 differing)"),
    551: ("by a forced failure", "after op 20 (3Ch, a textured polygon) the Vulkan GPU's pixel (169, 48) is 0x205F, the original's is 0x301F: no move of the texture coordinates within the polygon's steps gives that pixel (1114 such pixels of 1348 differing)"),
    582: ("by choice", "after op 38 (2Ch, a textured polygon) the Vulkan GPU's pixel (167, 0) is 0x44E7, the original's is 0x7C03: no move of the texture coordinates within the polygon's steps gives that pixel (9354 such pixels of 16345 differing)"),
    627: ("by choice", "after op 23 (25h, a textured polygon) the Vulkan GPU's pixel (146, 202) is 0x0495, the original's is 0x14CA: no move of the texture coordinates within the polygon's steps gives that pixel (1847 such pixels of 2590 differing)"),
    628: ("by choice", "after op 57 (27h, a textured polygon) the Vulkan GPU's pixel (151, 95) is 0x6C59, the original's is 0x263C: no move of the texture coordinates within the polygon's steps gives that pixel (6022 such pixels of 9313 differing)"),
    639: ("by a forced failure", "after op 5 (2Dh, a textured polygon) the Vulkan GPU's pixel (306, 114) is 0x0000, the original's is 0x780D: no move of the texture coordinates within the polygon's steps gives that pixel (2110 such pixels of 2895 differing)"),
    654: ("by a forced failure", "after op 5 (36h, a textured polygon) the Vulkan GPU's pixel (142, 157) is 0x2A4C, the original's is 0x268A: no move of the texture coordinates within the polygon's steps gives that pixel (327 such pixels of 395 differing)"),
    694: ("by a forced failure", "after op 81 (2Ch, a textured polygon) the Vulkan GPU's pixel (118, 43) is 0x0000, the original's is 0xFCA0: no move of the texture coordinates within the polygon's steps gives that pixel (34027 such pixels of 34359 differing)"),
    712: ("by choice", "after op 95 (3Eh, a textured polygon) the Vulkan GPU's pixel (193, 171) is 0x0000, the original's is 0x0060: no move of the texture coordinates within the polygon's steps gives that pixel (2 such pixels of 52 differing)"),
    734: ("by choice", "after op 69 (2Fh, a textured polygon) the Vulkan GPU's pixel (225, 134) is 0xFBEA, the original's is 0xFFEF: no move of the texture coordinates within the polygon's steps gives that pixel (1759 such pixels of 1759 differing)"),
    747: ("by a forced failure", "after op 67 (3Ch, a textured polygon) the Vulkan GPU's pixel (196, 0) is 0x4E21, the original's is 0x68E1: no move of the texture coordinates within the polygon's steps gives that pixel (28755 such pixels of 28755 differing)"),
    855: ("by choice", "after op 24 (35h, a textured polygon) the class's share is outside the design's limit: 48 differing of 605 touched pixels in 12 commands so far (48 of 541 in this one), the limit is 30 permille plus 8 pixels"),
    867: ("by choice", "after op 59 (34h, a textured polygon) the Vulkan GPU's pixel (215, 65) is 0x2566, the original's is 0x10E5: no move of the texture coordinates within the polygon's steps gives that pixel (1342 such pixels of 1629 differing)"),
    1033: ("by choice", "after op 31 (2Dh, a textured polygon) the Vulkan GPU's pixel (251, 256) is 0x0000, the original's is 0xEDEA: no move of the texture coordinates within the polygon's steps gives that pixel (307 such pixels of 1217 differing)"),
    1095: ("by choice", "after op 60 (2Eh, a textured polygon) the Vulkan GPU's pixel (175, 82) is 0x0000, the original's is 0x0BF2: no move of the texture coordinates within the polygon's steps gives that pixel (1046 such pixels of 1195 differing)"),
    # Streams 20 and 986 (the edge of a polygon with a vertex far outside the drawing area, one pixel) left this table with
    # m7-shadowscope20afix1: the Vulkan GPU's viewport holds every vertex position, so the driver clips no polygon.
}
SELF_READING = "and itself changes "


def failed_streams(out):
    """The streams a survey lists as failed: number -> its FAIL line."""
    found = {}
    for ln in out.splitlines():
        m = re.match(r"gpuselect: FAIL stream (\d+), ", ln)
        if m:
            assert int(m.group(1)) not in found, ln
            found[int(m.group(1))] = ln
    return found


@vulkan
@pytest.mark.parametrize("shard", range(SHARDS))
def test_random_streams_cut_at_any_word_equal_the_original_run(program, shard):
    # a survey: a stream that fails is listed with its small picture and the shard runs on; the status is then 1
    p = run(program, "streams", str(shard * STREAMS), str(STREAMS), "survey", check=False)
    expected = {s: why for s, why in EXPECTED_FAILURES.items() if shard * STREAMS <= s < (shard + 1) * STREAMS}
    failed = failed_streams(p.stdout)
    assert sorted(failed) == sorted(expected), "\n".join(failed.values()) or p.stdout[-3000:] + p.stderr[-3000:]
    for s, (how, why) in expected.items():
        assert failed[s].startswith(f"gpuselect: FAIL stream {s}, changed {how} (") and f"): {why}" in failed[s], failed[s]
        assert (SELF_READING in failed[s]) == ("a textured polygon" in why) and "changes no pixel of either" not in failed[s], failed[s]
    if expected:
        assert p.returncode == 1 and "PASS" not in p.stdout, p.stdout[-3000:]
        assert f"gpuselect: FAIL streams: {len(expected)} streams failed (listed above)" in p.stdout, p.stdout[-3000:]
    else:
        assert p.returncode == 0 and "gpuselect: PASS streams" in p.stdout, p.stdout[-3000:] + p.stderr[-3000:]
    assert f"{STREAMS} streams, each changed by choice and by a forced failure: {len(expected)} differences" in p.stdout, p.stdout[-3000:]
    cut = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: second cut:")][0]
    n = [int(v) for v in re.findall(r" (\d+)", cut)]
    assert sum(n[:4]) == STREAMS and min(n) > 0, cut      # every kind of cut, an upload half sent and a read half done occurred
    strict_lines(p.stdout)
    cancelled = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: uploads cancelled in the middle")][0]
    assert int(cancelled.rsplit(" ", 1)[1]) >= 20, cancelled


def strict_lines(out):
    """The strict comparison's three lines: every class of command that is not drawn to the bit was judged, a pixel was taken from
    the original run only after its proof, and every other comparison tolerated nothing."""
    lines = [ln for ln in out.splitlines() if ln.startswith("gpuselect: strict: ")]
    judged = [int(v) for v in re.findall(r"(\d+) (?:Gouraud|textured|in a known gap)", lines[0])]
    differed = [int(v) for v in re.search(r"with a difference: (\d+), (\d+), (\d+)$", lines[0]).groups()]
    assert len(judged) == 3 and min(judged) > 0 and all(d <= j for d, j in zip(differed, judged)), lines[0]
    assert "each after its proof" in lines[1] and lines[1].endswith("anywhere else: 0"), lines[1]
    taken = [int(v) for v in re.findall(r"(\d+) in ", lines[1])]
    assert len(taken) == 3 and all((t > 0) == (d > 0) for t, d in zip(taken, differed)), lines[:2]
    exact = [int(v) for v in re.findall(r"(\d+) before", lines[2])]
    assert len(exact) == 2 and min(exact) > 0, lines[2]
    assert "textured rectangles" in lines[3] and int(lines[3].rsplit(" ", 1)[1]) > 0, lines[3]
    return judged, differed, taken


# The negative controls of the strict comparison (tests/pc_gpuselect.c, case_control): what is wrong in the Vulkan VRAM and the
# reason the test must give. Each fails before one pixel is written over.
CONTROLS = {
    "missing": ": a channel is more than 1 step away",
    "share": "(30h, a Gouraud polygon) the class's share is outside the design's limit: ",
    "far": ": a channel is more than 1 step away",
    "mask": ": the mask bit differs",
    "beside": "(30h, a Gouraud polygon) the Vulkan GPU's pixel (119, 109) is 0x4211, the original's is 0x4210, and the command does not cover that pixel",
    "wrap": "the Vulkan GPU's pixel (500, 400) is 0x7C1F, the original's is 0x0000, and no command the design tolerates a difference for has drawn since the last proof",
}


@vulkan
def test_the_controls_stream_passes_when_nothing_is_wrong(program):
    p = run(program, "control", "none")
    assert "gpuselect: control:" not in p.stdout and "gpuselect: PASS control none" in p.stdout, p.stdout
    lines = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: strict: ")]
    assert ": 2 Gouraud polygons, 0 textured polygons, 0 in a known gap" in lines[0], lines[0]
    assert lines[2].endswith("2 before a change or a read, 2 before a command that is not drawn to the bit"), lines[2]


@vulkan
@pytest.mark.parametrize("name", sorted(CONTROLS))
def test_a_difference_the_design_does_not_allow_stops_the_test_before_a_pixel_is_written(program, name):
    p = run(program, "control", name, check=False)
    out = p.stdout.splitlines()
    fail = [ln for ln in out if ln.startswith("gpuselect: FAIL")]
    assert p.returncode == 1 and "PASS" not in p.stdout and len(fail) == 1, p.stdout + p.stderr
    assert out.count("gpuselect: control: the Vulkan VRAM made wrong after op %d" % (2 if name == "wrap" else 1)) == 1, p.stdout
    assert fail[0].startswith("gpuselect: FAIL stream 0, changed by choice ") and CONTROLS[name] in fail[0], fail[0]
    if name == "share":     # every pixel of the triangle is near and covered: only the share says no
        n = [int(v) for v in re.search(r": (\d+) differing of (\d+) touched pixels in 1 commands", fail[0]).groups()]
        assert n[0] == n[1] > 1000 and "the limit is 15 permille plus 8 pixels" in fail[0], fail[0]
    if name != "wrap":      # (in `wrap` the triangle before the copy may have had its proven pixels taken)
        assert fail[0].endswith("pixels written over before this, in the whole run: 0"), fail[0]
    if name == "wrap":      # the copy's own two pixels, (1023, 20) and (0, 20), are not what fails
        assert "(1023, 20)" not in fail[0] and "(0, 20)" not in fail[0], fail[0]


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
    p = run(cancel_mutant, "streams", "0", str(STREAMS), "survey", check=False)     # a stream that is not an expected failure fails
    assert p.returncode == 1 and set(failed_streams(p.stdout)) - set(EXPECTED_FAILURES) and "PASS" not in p.stdout, p.stdout[-3000:] + p.stderr[-3000:]


@vulkan
def test_the_mutant_that_does_not_carry_the_texture_page_fails_both(mutant):
    p = run(mutant, "carry", check=False)
    assert p.returncode == 1 and "gpuselect: FAIL line" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
    p = run(mutant, "streams", "0", str(STREAMS), "survey", check=False)
    new = {s: ln for s, ln in failed_streams(p.stdout).items() if s not in EXPECTED_FAILURES}
    assert p.returncode == 1 and any("first difference after op" in ln for ln in new.values()), p.stdout[-3000:] + p.stderr[-3000:]
    assert "PASS" not in p.stdout, p.stdout[-3000:]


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


# ---- m7-shadowscope20a: the case `feats` ---------------------------------------------------------------------------------------

FEATS = ("semi-transparency mode 0", "semi-transparency mode 1", "semi-transparency mode 2", "semi-transparency mode 3",
         "mask bit set while drawing", "mask bit checked while drawing", "dithered lines", "reads")
JUDGED_1 = "seen in 1 commands, judged in 1 compared calls"
READ_1 = "seen in 1 commands, answered by the original renderer, not compared (no verdict)"
NOT_JUDGED_1 = "seen in 1 commands, none in a compared call (no verdict)"
# run -> the features its report must name as seen, each with the rest of its line; every other feature must be `not seen`.
# Written from the lists of case_feats (tests/pc_gpuselect.c), not from a run.
FEATS_RUNS = {
    "semi-0": {FEATS[0]: JUDGED_1}, "semi-1": {FEATS[1]: JUDGED_1}, "semi-2": {FEATS[2]: JUDGED_1}, "semi-3": {FEATS[3]: JUDGED_1},
    "semi-page": {FEATS[2]: "seen in 2 commands, judged in 2 compared calls"},
    "mask-set": {FEATS[4]: JUDGED_1}, "mask-check": {FEATS[5]: JUDGED_1},
    "mask-upload": {FEATS[4]: JUDGED_1, FEATS[5]: JUDGED_1},
    "dither-line": {FEATS[6]: JUDGED_1},
    "line": {},
    "read": {FEATS[7]: READ_1},
    "two": {FEATS[1]: JUDGED_1},
    "line-behind": {}, "line-outside": {}, "line-outside-then-offset": {},
    # m7-shadowscope20afix1: a feature of a command with no pixel inside the drawing area, behind a rectangle whose call is compared
    "dither-outside": {FEATS[6]: NOT_JUDGED_1}, "dither-inside": {FEATS[6]: JUDGED_1},
    "semi-outside": {FEATS[1]: NOT_JUDGED_1}, "semi-inside": {FEATS[1]: JUDGED_1},
    # the other order (the command without a pixel first, the rectangle behind it), and another mode
    "dither-outside-first": {FEATS[6]: NOT_JUDGED_1}, "semi-outside-first": {FEATS[1]: NOT_JUDGED_1},
    "semi-3-outside": {FEATS[3]: NOT_JUDGED_1},
    "not-compared": {FEATS[3]: "seen in 1 commands, none in a compared call (no verdict)",
                     FEATS[4]: "seen in 1 commands, none in a compared call (no verdict)"},
}
# the verdict of each run: every one draws what both renderers draw to the bit (the textured triangle's texels have no mask bit)
FEATS_VERDICT = "gpu_select: shadow: inside the tolerance"


def feats_problems(out):
    """What the reports of the case `feats` say otherwise than FEATS_RUNS; [] when every line is as listed."""
    problems = []
    for name, seen in FEATS_RUNS.items():
        try:
            lines = reports(out, f"gpuselect: feats {name}")
        except (ValueError, StopIteration):
            problems.append(f"{name}: no report")
            continue
        for feat in FEATS:
            got = [ln.removeprefix(f"gpu_select: shadow: {feat}: ") for ln in lines if ln.startswith(f"gpu_select: shadow: {feat}: ")]
            want = seen.get(feat, "not seen (no verdict)")
            if got != [want]:
                problems.append(f"{name}: {feat}: {got}, expected {want!r}")
        if lines[-1] != FEATS_VERDICT:
            problems.append(f"{name}: verdict: {lines[-1]}")
    return problems


@vulkan
def test_shadow_mode_names_the_semi_transparency_modes_the_mask_bit_dithered_lines_and_reads(program):
    p = run(program, "feats")
    assert vulkan_lines(p) == [], p.stderr
    assert feats_problems(p.stdout) == [], p.stdout
    assert len([ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: feats ")]) == len(FEATS_RUNS) == 23


@vulkan
def test_a_feature_of_a_command_outside_the_drawing_area_is_not_judged_by_the_rest_of_its_call(program):
    """The review's path (m7-shadowscope20a r1, finding 2): a visible rectangle and, behind it in the same call, a dithered line
    with no pixel inside the drawing area. The call is compared (the rectangle's row is held), the line is not, and a scene listed
    for dithered lines fails by the tool's own rule (vk_shadow.kind_judged); with the line moved inside it is judged. The same
    for a semi-transparent triangle."""
    p = run(program, "feats")
    for kind, name in (("dither-line", "dither"), ("semi-1", "semi")):
        outside = reports(p.stdout, f"gpuselect: feats {name}-outside")
        inside = reports(p.stdout, f"gpuselect: feats {name}-inside")
        # the call was compared in both runs: the rectangle's row holds one command
        for lines in (outside, inside):
            rect = [ln for ln in lines if ln.startswith("gpu_select: class 60h ")]
            assert len(rect) == 1 and " held=1 no_pixels=0" in rect[0], lines
        assert vk_shadow.kind_judged(kind, outside) == f"{vk_shadow.FEATURE_LINES[kind]}: {NOT_JUDGED_1}", outside
        assert vk_shadow.kind_judged(kind, inside) is None, inside


# the line `lines` and the row of the line's class in the two runs whose line is not its call's first command (case_feats)
LINE_RUNS = {
    "line-behind": ("judged in 1 of 1 commands, in compared calls (0 of the calls charged to the kind)", " compared=0 ", " held=1 no_pixels=0"),
    "line-outside": ("seen in 1 commands (1 with no pixel in the drawing area), none in a compared call (no verdict)", " compared=0 ",
                     " held=0 no_pixels=1 (not compared: no verdict)"),
    # the same call with a drawing offset as its last word that would bring the line inside: booked by the state the call met
    "line-outside-then-offset": ("seen in 1 commands (1 with no pixel in the drawing area), none in a compared call (no verdict)", " compared=0 ",
                                 " held=0 no_pixels=1 (not compared: no verdict)"),
}


def line_problems(out):
    problems = []
    for name, (want, charged, end) in LINE_RUNS.items():
        lines = reports(out, f"gpuselect: feats {name}")
        got = [ln.removeprefix("gpu_select: shadow: lines: ") for ln in lines if ln.startswith("gpu_select: shadow: lines: ")]
        if got != [want]:
            problems.append(f"{name}: lines: {got}, expected {want!r}")
        row = [ln for ln in lines if ln.startswith("gpu_select: class 40h line, flat: commands=1 ")]
        if len(row) != 1 or charged not in row[0] or not row[0].endswith(end):
            problems.append(f"{name}: row: {row}, expected one with {charged!r} ending {end!r}")
    return problems


@vulkan
def test_a_line_behind_another_command_of_its_call_is_judged_and_one_without_a_pixel_is_not(program):
    p = run(program, "feats")
    assert line_problems(p.stdout) == [], p.stdout
    # the first command's row holds its own command too: one call charged, one command held
    behind = reports(p.stdout, "gpuselect: feats line-behind")
    tri = [ln for ln in behind if ln.startswith("gpu_select: class 20h ")]
    assert len(tri) == 1 and " compared=1 " in tri[0] and tri[0].endswith(" held=1 no_pixels=0"), behind
    # an upload's row: held as often as compared
    up = [ln for ln in reports(p.stdout, "gpuselect: feats mask-upload") if ln.startswith("gpu_select: class A0h upload: ")]
    assert len(up) == 1 and re.search(r" compared=(\d+) .* held=\1 no_pixels=0$", up[0]), up
    # a command met only in a frame that is not compared is held by no compared call
    late = reports(p.stdout, "gpuselect: feats not-compared")
    assert [ln for ln in late if ln.startswith("gpu_select: class 22h ") and ln.endswith(" held=0 no_pixels=0 (not compared: no verdict)")], late


@vulkan
def test_the_commands_of_a_compared_call_are_booked_by_the_state_the_call_met(switch_mutant):
    """A call that ends with a drawing offset: the offset is the next call's. The walk that books the call's commands runs behind
    the comparison, when the switch already holds the state behind the call; taken from there (the planted fault), the line with
    no pixel inside the drawing area is moved inside and booked as held. Only the run that holds such a call may say so.
    The row then reads `held=1 no_pixels=1`: the count of commands without a pixel is taken when the command is met, by the
    state the call met, so the mutant books the one line both ways."""
    p = run(switch_mutant("held-by-the-state-after-the-call"), "feats")
    problems = line_problems(p.stdout)
    assert problems and all(pr.startswith("line-outside-then-offset: ") for pr in problems), problems
    assert any(pr.startswith("line-outside-then-offset: lines: ") and "judged in 1 of 1 commands" in pr for pr in problems), problems
    assert any(pr.startswith("line-outside-then-offset: row: ") and "held=1 no_pixels=1'" in pr for pr in problems), problems


@vulkan
@pytest.mark.parametrize("name,run_name", [
    ("held-first-command-only", "line-behind"),         # the form before: a kind counted only at the head of a call
    ("held-without-a-pixel", "line-outside"),
    ("held-in-a-frame-not-compared", "line-behind"),    # held without the comparison: every run's lines would be judged
    ("no-pixels-not-counted", "line-outside"),
])
def test_a_changed_rule_of_the_held_commands_is_found_in_its_own_run(switch_mutant, name, run_name):
    p = run(switch_mutant(name), "feats", check=False)
    problems = line_problems(p.stdout)
    if name == "held-in-a-frame-not-compared":      # this one is found by the run whose line no compared frame held
        late = reports(p.stdout, "gpuselect: feats not-compared")
        assert not any(ln.startswith("gpu_select: class 22h ") and ln.endswith(" (not compared: no verdict)") for ln in late), late
        return
    assert any(pr.startswith(f"{run_name}: ") for pr in problems), problems


# ---- m7-shadowscope20a: the case `hunt` (the twin test of the verdict) ---------------------------------------------------------
# The nine kinds of command the case draws from, written from case_hunt's list (tests/pc_gpuselect.c), not from a run.
HUNT_KINDS = ["20h", "60h", "40h", "30h", "64h", "24h", "22h", "48h", "50h"]
HUNT_SEEDS = 240


def hunt_result(out):
    """(seeds, clean_inside, called_inside, {kind: (first, behind)}) of the case's lines; an AssertionError when a line is missing
    or there twice."""
    last = re.findall(r"^gpuselect: hunt: seeds=(\d+) clean_inside=(\d+) wrong_pixel_called_inside=(\d+)$", out, re.M)
    kinds = re.findall(r"^gpuselect: hunt: kind (\w+): wrong pixel in its box (\d+) times as the call's first command, (\d+) times "
                       r"behind another$", out, re.M)
    assert len(last) == 1 and [k for k, _, _ in kinds] == HUNT_KINDS, out[-3000:]
    return (*map(int, last[0]), {k: (int(a), int(b)) for k, a, b in kinds})


@vulkan
def test_one_wrong_pixel_in_a_random_call_is_never_called_inside_the_tolerance(program):
    p = run(program, "hunt")
    seeds, clean, called, kinds = hunt_result(p.stdout)
    assert seeds == HUNT_SEEDS and called == 0 and "hunt: seed " not in p.stdout, p.stdout
    # the test looked: every seed put its pixel in some command's box, each kind both at the head of a call and behind another
    # command, and at least half the calls were inside the tolerance before the pixel (a call that is outside anyway proves nothing)
    assert sum(a + b for a, b in kinds.values()) == HUNT_SEEDS, kinds
    assert all(a >= 5 and b >= 5 for a, b in kinds.values()), kinds
    assert clean >= HUNT_SEEDS // 2, clean


@vulkan
@pytest.mark.parametrize("name", [
    "far-not-counted",              # a far pixel of an interpolated polygon passes inside the class's share
    "not-judged-called-fine",       # a call that cannot be drawn again one command at a time
    "kind-not-judged",              # the form before m7-sinkmerge20afix1: three kinds booked as a known gap
])
def test_a_switch_that_lets_a_wrong_pixel_pass_is_found_by_the_hunt(switch_mutant, name):
    p = run(switch_mutant(name), "hunt", check=False)
    seeds, _, called, _ = hunt_result(p.stdout)
    first = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: hunt: seed ")]
    assert p.returncode == 1 and seeds == HUNT_SEEDS and called >= 1 and len(first) == 1 and "PASS" not in p.stdout, p.stdout[-3000:]


@vulkan
def test_the_first_command_without_a_pixel_of_a_class_is_printed_once_with_its_words(program):
    p = run(program, "feats")
    lines = [ln for ln in p.stderr.splitlines() if ln.startswith("gpu_select: shadow: first command with no pixel of 40h (line, flat)")]
    # four sessions of the case hold a line outside the drawing area (line-outside and, since m7-shadowscope20afix1, dither-outside:
    # the two feats_run calls of case_feats with the list `outside`; line-outside-then-offset, the list `outside_then_offset`; and
    # dither-outside-first, the list `line_out_rect`: the line before the rectangle); each prints its own line once, the sessions
    # whose lines draw none
    assert len(lines) == 4 and all(re.search(r": frame \d+; drawing area [0-9A-F]{8} [0-9A-F]{8} offset [0-9A-F]{8}; "
                                             r"command: 40[0-9A-F]{6}( [0-9A-F]{8}){2}$", ln) for ln in lines), p.stderr
    for name in ("line-outside", "line-outside-then-offset", "dither-outside", "dither-outside-first"):
        rows = [ln for ln in reports(p.stdout, f"gpuselect: feats {name}") if ln.startswith("gpu_select: class 40h line, flat")
                and " no_pixels=1" in ln]
        assert len(rows) == 1, (name, rows)      # that session's row counts its one command without a pixel
    rows = [ln for ln in p.stdout.splitlines() if ln.startswith("gpu_select: class 40h line, flat") and " no_pixels=" in ln
            and " no_pixels=0" not in ln]
    assert len(rows) == 4, rows                  # and no other session's row counts one


@vulkan
def test_the_first_far_pixels_of_a_class_are_printed_with_their_command(program):
    p = run(program, "scope")
    far = [ln for ln in p.stderr.splitlines() if ln.startswith("gpu_select: shadow: first far pixels of 2Ch (quad, flat, texture) under a texture window: ")]
    assert far and all(re.search(r": frame \d+, [1-9]\d* far of \d+ differing in the box x=\d+ y=\d+ w=\d+ h=\d+, first at \(\d+, \d+\) "
                                 r"original=0x[0-9A-F]{4} vulkan=0x[0-9A-F]{4}; .*; command: 2C[0-9A-F]{6}( [0-9A-F]{8}){8}$", ln) for ln in far), p.stderr


@vulkan
@pytest.mark.parametrize("name,run_name,feat", [
    ("feat-mode-of-the-draw-mode-for-a-textured-polygon", "semi-page", FEATS[2]),
    ("feat-mode-bits-one-off", "semi-1", FEATS[1]),
    ("feat-mask-bits-exchanged", "mask-set", FEATS[4]),
    ("feat-seen-called-judged", "not-compared", FEATS[3]),
    ("feat-of-an-upload-not-judged", "mask-upload", FEATS[4]),
    ("feat-of-a-later-command-left-out", "two", FEATS[1]),
    ("feat-of-a-command-without-a-pixel-judged", "dither-outside", FEATS[6]),
    ("feat-of-a-command-without-a-pixel-judged", "semi-outside", FEATS[1]),
    ("feat-dithered-line-without-the-bit", "line", FEATS[6]),
    ("reads-not-counted", "read", FEATS[7]),
    ("feat-not-seen-called-judged", "semi-0", FEATS[1]),
])
def test_a_changed_rule_of_the_feature_lines_is_found_in_its_own_run(switch_mutant, name, run_name, feat):
    """The planted faults of the feature lines: each changes one rule of gpu_select.c and must be named by the run that holds it."""
    p = run(switch_mutant(name), "feats")
    assert any(pr.startswith(f"{run_name}: {feat}: ") for pr in feats_problems(p.stdout)), feats_problems(p.stdout)


@vulkan
def test_a_folded_quad_is_judged_triangle_by_triangle(program, switch_mutant):
    """The arena's wrapped semi-transparent quad (case `folded`): its differing pixels are near, none far, the run inside the
    tolerance; the judge without the pairs calls the same run outside by far pixels of the 2Eh row."""
    p = run(program, "folded")
    assert vulkan_lines(p) == [], p.stderr
    differing = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: folded: ")]
    assert len(differing) == 1 and int(differing[0].split()[2]) > 0, p.stdout
    row = [ln for ln in p.stdout.splitlines() if ln.startswith("gpu_select: class 2Eh ")]
    assert len(row) == 1 and " far=0 " in row[0] and " not_judged=0 " in row[0] and " differing=0 " not in row[0], p.stdout
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout
    m = run(switch_mutant("pairs-not-tried"), "folded", check=False)
    assert failed(m), m.stdout + m.stderr
    row = [ln for ln in m.stdout.splitlines() if ln.startswith("gpu_select: class 2Eh ")]
    assert len(row) == 1 and " far=0 " not in row[0] and row[0].endswith(" OUTSIDE"), m.stdout
    assert "gpu_select: shadow: outside the tolerance: 2Eh" in m.stdout, m.stdout


@vulkan
def test_a_folded_quad_whose_step_is_2_is_judged_triangle_by_triangle(program, switch_mutant):
    """Sub-city 1's semi-transparent sliver (case `folded2`, u step 2): drawn alike by both; with one pixel planted that only a texel
    for each triangle gives, that one differs and is near, none far, the run inside the tolerance; the judge that gives pairs only to a quad whose steps are 1 calls the same run outside by far pixels of the 2Eh
    row, and still passes the arena's quad (it is the rule before, not a judge without pairs)."""
    p = run(program, "folded2")
    assert vulkan_lines(p) == [], p.stderr
    differing = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: folded2: ")]
    assert differing == ["gpuselect: folded2: 0 differing as drawn, 1 with the planted pixel"], p.stdout
    row = [ln for ln in p.stdout.splitlines() if ln.startswith("gpu_select: class 2Eh ")]
    assert len(row) == 1 and " far=0 " in row[0] and " not_judged=0 " in row[0] and " differing=0 " not in row[0], p.stdout
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout
    for name in ("pairs-only-at-step-1", "pairs-not-tried"):
        m = run(switch_mutant(name), "folded2", check=False)
        assert failed(m), name + m.stdout + m.stderr
        row = [ln for ln in m.stdout.splitlines() if ln.startswith("gpu_select: class 2Eh ")]
        assert len(row) == 1 and " far=0 " not in row[0] and row[0].endswith(" OUTSIDE"), name + m.stdout
        assert "gpu_select: shadow: outside the tolerance: 2Eh" in m.stdout, name + m.stdout
    run(switch_mutant("pairs-only-at-step-1"), "folded")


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
    p = run(switch_mutant(name), "listener-soft", check=False, draws=WITH_VULKAN and name == "hold-not-kept")     # without the hold, Vulkan starts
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


@vulkan
def test_a_font_shape_read_past_the_switch_fails(tmp_path):
    """The planted fault: the Skip prompt's copy of a font shape (pc_glyph_pixels) from the software GPU's VRAM. That one is right on the
    original renderer and does not have the font on the Vulkan one."""
    text = (ROOT / "src/pc/features/glyphs.c").read_text()
    for old, new in (("else (void)gpu_select_read_rect((u32)(X + glyph->original * 3), ROW, 3, 12, &words[0][0]);",
                      "else for (int y = 0; y < 12; y++) memcpy(words[y], gpu_soft_vram() + (ROW + y) * 1024 + X + glyph->original * 3, 6);"),
                     ('#include "../gpu/gpu_select.h"', '#include "gpu_select.h"\n#include "gpu_soft.h"'),
                     ('#include "glyphs.h"', '#include "features/glyphs.h"'),
                     ('#include "glyph_art.h"', '#include "features/glyph_art.h"'), ('#include "options/', '#include "features/options/')):
        assert text.count(old) == 1, old
        text = text.replace(old, new)
    (tmp_path / "glyphs.c").write_text(text)
    p = build(tmp_path / "past", [tmp_path / "glyphs.c", "-Isrc/pc"])
    assert p.returncode == 0, p.stderr
    run(tmp_path / "past", "glyphs-soft")
    p = run(tmp_path / "past", "glyphs", check=False)
    assert failed(p) and "words[i / 3][i % 3] == font" in p.stdout, p.stdout + p.stderr


# ---- m7-sinkmerge20afix3: a sampled shadow run, and the error branches of the listeners' calls ---------------------------------

STRAY = "gpu_select: shadow: not judged: 1 pixels differing outside every compared call"
UNREAD = "gpu_select: shadow: not judged: 1 compared frames ended with the Vulkan picture unreadable"
NO_VERDICT = "gpu_select: shadow: no verdict: pixels were not judged"


def stray_place(frame, times=1):
    """The report's line behind STRAY for the controls' one pixel: tests/pc_gpuselect.c plants it at (900, 500), in the first
    compared frame (the switch's frame number is the interval)."""
    return f"gpu_select: shadow: found {times} times; the first: 1 pixels in frame {frame}, inside x=900 y=500 w=1 h=1"
INSIDE = "gpu_select: shadow: inside the tolerance"


def carried(lines):
    """The count of carried pixels on the report's summary line."""
    line = [ln for ln in lines if ln.startswith("gpu_select: shadow: frames compared=")]
    assert len(line) == 1, lines
    return int(re.search(r"carried in from frames not compared: (\d+) pixels$", line[0]).group(1)), line[0]


@vulkan
def test_a_sampled_shadow_run_judges_what_a_compared_frame_leaves_when_that_frame_ends(program):
    """The m7-sinkmerge20afix2 r1 review, finding 1: under shadow:4 and shadow:15 the review's pixel (900, 500), left by a compared
    frame outside its compared calls and untouched through the frames in between, is `not judged` and the run has no verdict; so
    is one in the last compared frame, with no frame boundary behind it, and one in a frame in which shadow mode is left. A pixel
    left by a frame that is not compared is still carried, and the verdict stands."""
    p = run(program, "sampled")
    out = p.stdout
    for every in (4, 15):
        part = reports(out, f"gpuselect: sampled stray every {every}")
        assert STRAY in part and part[-1] == NO_VERDICT, part
        assert part[part.index(STRAY) + 1] == stray_place(every), part
        n, line = carried(part)
        assert n == 0 and f"frames compared=2 (every {every})" in line, line
    for title in ("last", "last, asked again", "left"):
        part = reports(out, f"gpuselect: sampled {title} every 4")
        assert STRAY in part and part[-1] == NO_VERDICT and carried(part)[0] == 0, part
        assert part[part.index(STRAY) + 1] == stray_place(4), part
    part = reports(out, "gpuselect: sampled carried every 4")
    assert part[-1] == INSIDE and carried(part)[0] == 1 and not any("not judged" in ln for ln in part), part
    part = reports(out, "gpuselect: sampled both every 4")
    assert STRAY in part and part[-1] == NO_VERDICT and carried(part)[0] == 1, part
    # a compared frame that could not be read to its end (at the report, at a change of mode), or that the failure cut short: no verdict
    for title in ("unread", "cut short", "left unread"):
        part = reports(out, f"gpuselect: sampled {title} every 4")
        assert UNREAD in part and part[-1] == NO_VERDICT, part
    # the failure in a frame that is not compared: the compared frame before it keeps its verdict, the fallback is on the first line
    part = reports(out, "gpuselect: sampled failed outside every 4")
    assert part[-1] == INSIDE and " fallbacks=1" in part[0] and not any("not judged" in ln for ln in part), part
    assert vulkan_lines(p) == [FALLBACK] * 2, p.stderr


@vulkan
@pytest.mark.parametrize("name,line", [
    ("leftovers-asked-at-the-next-compared-frame", "FAIL a pixel left by a compared frame is stray when that frame ends"),
    ("stray-called-carried", "FAIL a pixel left by a compared frame is stray when that frame ends"),
    ("report-does-not-end-the-frame", "FAIL a stray pixel in the last compared frame: the report's answer"),
    ("carried-called-stray", "FAIL a pixel left by a frame that is not compared is carried"),
    ("mode-change-does-not-end-the-frame", "FAIL a stray pixel is counted when shadow mode is left in a compared frame"),
    ("unread-end-not-counted", "FAIL a compared frame whose end cannot be read: the report's answer"),
    ("cut-short-not-counted", "FAIL a failure that ends shadow mode in a compared frame is counted"),
    ("mode-change-skips-an-unreadable-end", "FAIL a compared frame left while its end cannot be read is counted"),
])
def test_the_mutants_of_the_sampled_run_fail_at_their_control(switch_mutant, name, line):
    """The planted faults: the first is the code the review read (the leftover asked at the next compared frame); the others each
    take one of this task's checks out, or turn the sampling's own rule round."""
    p = run(switch_mutant(name), "sampled", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr


@vulkan
def test_the_report_says_where_the_first_stray_pixel_is(program, switch_mutant):
    """The line behind `not judged: N pixels differing outside every compared call` names the frame and the box of the first
    find (the place is the control's own: (900, 500), planted by the test). With the box's axes exchanged every control of the
    case still passes (they count), and the line is wrong: this test is the one that fails."""
    p = run(switch_mutant("stray-place-turned"), "sampled")
    part = reports(p.stdout, "gpuselect: sampled stray every 4")
    assert STRAY in part and stray_place(4) not in part, part
    # the pixel is number 500 * 1024 + 900: turned, x = 500 and y = 900, and the box starts from y0 = 512 (the VRAM's height)
    assert "gpu_select: shadow: found 1 times; the first: 1 pixels in frame 4, inside x=500 y=512 w=1 h=389" in part, part


@vulkan
def test_a_polygon_the_offset_wraps_is_compared_where_it_is_drawn(program, switch_mutant):
    """A triangle whose vertex leaves 11 signed bits with the drawing offset (tests/pc_gpuselect.c, sampled_wrapped): the wrong
    pixel in its box is charged to its call and fails the flat class's row; nothing is left outside every compared call. The
    row's `touched` is the number of pixels the test program counted in the software VRAM. With the box taken from the sums
    without the wrap (the code that left the town replay's 346 pixels unjudged) the control fails."""
    p = run(program, "sampled")
    part = reports(p.stdout, "gpuselect: sampled wrapped every 4")
    drew = int(re.search(r"^gpuselect: wrapped drew (\d+) pixels$", p.stdout, re.M).group(1))
    row = [ln for ln in part if ln.startswith("gpu_select: class 20h ")]
    assert len(row) == 1 and f" compared=1 with_difference=1 touched={drew} differing=1 " in row[0] and drew > 1000, part
    assert part[-1].startswith("gpu_select: shadow: outside the tolerance: ") and not any("not judged" in ln for ln in part), part
    q = run(switch_mutant("always-cut"), "sampled", check=False)
    print(q.stdout)
    assert failed(q) and "FAIL a wrong pixel in the unwrapped box" in q.stdout, q.stdout + q.stderr
    q = run(switch_mutant("box-without-the-wrap"), "sampled", check=False)
    assert failed(q) and "FAIL a wrong pixel in the box of a polygon the offset wraps is charged to its call" in q.stdout, q.stdout + q.stderr


@vulkan
def test_the_stray_search_names_the_call_that_left_the_pixel(program):
    """PC_GPUSELECT_STRAY=1: the picture is asked behind every compared call, so the control's pixel is found behind the fill
    that follows it (its three words printed), in the compared frame of each interval, and counted once. The controls that
    inject a failed read count reads, so the case is not required to pass under the search: only its first two runs are read."""
    p = run(program, "sampled", check=False, PC_GPUSELECT_STRAY="1")
    found = [ln for ln in p.stderr.splitlines() if ln.startswith("gpu_select: stray: ")]
    want = "gpu_select: stray: frame {}: 1 pixels inside x=900 y=500 w=1 h=1 behind a call of 3 words: 02304050 00000000 00400040"
    assert found[:2] == [want.format(4), want.format(15)], p.stderr
    for every in (4, 15):
        part = reports(p.stdout, f"gpuselect: sampled stray every {every}")
        assert STRAY in part and stray_place(every) in part and part[-1] == NO_VERDICT, part
    q = run(program, "sampled")
    assert not any(ln.startswith("gpu_select: stray: ") for ln in q.stderr.splitlines()), q.stderr


@vulkan
def test_the_old_code_calls_the_reviews_pixel_carried_and_the_run_fine(switch_mutant):
    """What the review described, seen: with the leftover asked at the next compared frame the interval-4 run of the pixel would
    have ended `inside` with one carried pixel. (The mutant stops at the first control, so its own report is not printed: the
    statistics line of the failing check is the evidence, and the real run's report above the difference.)"""
    p = run(switch_mutant("leftovers-asked-at-the-next-compared-frame"), "sampled", check=False)
    assert failed(p) and "st.pixels_stray == 1" in p.stdout and "sampled stray every 4" not in p.stdout, p.stdout


@vulkan
def test_the_error_branches_of_the_listeners_calls(program):
    """Each error branch run once (tests/pc_gpuselect.c, case `errors`): nine failures (two unreadable pictures, a write between
    two calls in each mode, a read inside a call, a shadow call, three writes that do not fit the journal), each one line and
    the original renderer."""
    p = run(program, "errors")
    assert vulkan_lines(p) == [FALLBACK] * 9, p.stderr
    flood = reports(p.stdout, "gpuselect: errors flood")
    assert "gpu_select: shadow: not judged: 1 writes of a listener reached the Vulkan copy late" in flood and flood[-1] == NO_VERDICT, flood


@vulkan
@pytest.mark.parametrize("name,line", [
    ("unreadable-picture-not-reported", "FAIL after a triangle beside the font page that could not be read"),
    ("write-between-calls-does-not-meet-the-failure-vulkan", "FAIL a listener's write between two calls meets the failure (Vulkan mode)"),
    ("write-between-calls-does-not-meet-the-failure-shadow", "FAIL a listener's write between two calls meets the failure (shadow mode)"),
    ("failed-read-in-a-call-answers-yes", "FAIL a read inside a call is refused when the Vulkan picture cannot be read"),
    ("shadow-call-does-not-meet-the-failure", "FAIL shadow mode ends after a call in which the Vulkan GPU failed"),
    ("lost-write-not-counted", "FAIL the write that did not fit the list is counted as late"),
    ("lost-write-not-written", "FAIL every write of the listener is on the Vulkan copy after the call"),
    ("big-write-in-a-call-not-read-back", "FAIL the software GPU after a failure behind a write in a call that did not fit the journal"),
    ("big-write-between-calls-not-read-back",
     "FAIL the software GPU after a failure behind a write between two calls that did not fit the journal"),
])
def test_the_mutants_without_an_error_branch_fail_at_its_control(switch_mutant, name, line):
    p = run(switch_mutant(name), "errors", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr


@vulkan
def test_the_unreadable_picture_mutant_also_fails_at_the_triangle_into_the_page(switch_mutant, tmp_path):
    """The second control of watch_exact's branch by itself: with the first one (the triangle beside the page) taken out of the
    test program, the mutant fails at the triangle that draws into the page."""
    source = (ROOT / "tests/pc_gpuselect.c").read_text()
    first = '    equal_vram(want, "after a triangle beside the font page that could not be read: the font\'s own cells, the rest as the original");\n'
    assert source.count(first) == 1
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/pc_gpuselect.c").write_text(source.replace(first, "").replace('#include "../src/', f'#include "{ROOT}/src/'))
    mutant_c = switch_mutant("unreadable-picture-not-reported").parent / "gpu_select.c"
    out = tmp_path / "pc_gpuselect_second"
    b = subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
                        str(tmp_path / "tests/pc_gpuselect.c"), str(mutant_c), str(LIB), "-lm", "-o", str(out)], cwd=ROOT, capture_output=True, text=True)
    assert b.returncode == 0, b.stderr
    p = run(out, "errors", check=False)
    assert failed(p) and "FAIL after a triangle into the font page that could not be read" in p.stdout, p.stdout + p.stderr


def test_the_rectangle_calls_refuse_what_is_not_in_the_vram(program):
    p = run(program, "rects")
    assert "ulkan" not in p.stderr, p.stderr


@pytest.mark.parametrize("name,line", [("read-outside-the-vram-taken", "FAIL a read outside the VRAM is refused"),
                                       ("write-outside-the-vram-taken", "FAIL a write outside the VRAM is refused")])
def test_the_rectangle_mutants_fail_without_a_driver(switch_mutant, name, line):
    p = run(switch_mutant(name), "rects", check=False)
    assert failed(p) and line in p.stdout, p.stdout + p.stderr


@vulkan
def test_flicker_follows_active_renderer_until_chosen(program, switch_mutant):
    run(program, "flicker")
    q = run(switch_mutant("stale-mirror"), "flicker", check=False)
    print(q.stdout)
    assert failed(q) and "FAIL journal across flicker change" in q.stdout, q.stdout + q.stderr
    p = run(switch_mutant("lose-flicker"), "flicker", check=False)
    print(p.stdout)
    assert p.returncode == 1 and "!gpu_soft_offset_wrap()" in p.stdout, p.stdout + p.stderr


@vulkan
def test_the_flicker_rule_is_the_one_after_the_readback(tmp_path):
    """The rule taken from the value before the readback, as it was: a device lost inside it leaves the wrong rule behind."""
    folder = ROOT / "src/pc/features/fix_flicker"
    source = (folder / "fix_flicker.c").read_text()
    old = "gpu_soft_set_offset_wrap(!pc_option(PC_OPT_FIX_FLICKER));"
    assert source.count(old) == 1
    source = source.replace('"fix_flicker.h"', f'"{folder}/fix_flicker.h"').replace('"../options/', f'"{folder.parent}/options/')
    (tmp_path / "fix_flicker.c").write_text(source.replace(old, "gpu_soft_set_offset_wrap(!on);"))
    b = build(tmp_path / "mutant", [tmp_path / "fix_flicker.c"])
    assert b.returncode == 0, b.stderr
    p = run(tmp_path / "mutant", "flicker", check=False)
    print(p.stdout)
    assert p.returncode == 1 and "gpu_soft_offset_wrap() == !pc_option(PC_OPT_FIX_FLICKER)" in p.stdout, p.stdout + p.stderr
