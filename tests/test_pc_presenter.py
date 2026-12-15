"""Pure-C presentation helpers (src/pc/gpu/presenter.{c,h}): presenter selection/option-off parity, fit and
backing-size math, RGB packing and the 60 Hz pacer shared by the SDL and provisional Metal paths. No SDL3 or
window needed; compiled with the host C compiler."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "presenter.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void test_selection(void) {
    PcPresenterKind k = PC_PRESENTER_METAL;
    CHECK(pc_presenter_parse("auto", &k) == 0 && k == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_parse("sdl", &k) == 0 && k == PC_PRESENTER_SDL);
    CHECK(pc_presenter_parse("default", &k) == 0 && k == PC_PRESENTER_SDL);
    CHECK(pc_presenter_parse("metal", &k) == 0 && k == PC_PRESENTER_METAL);
    CHECK(pc_presenter_parse("", &k) != 0);
    CHECK(pc_presenter_parse("vulkan", &k) != 0);
    CHECK(pc_presenter_parse(NULL, &k) != 0);
    CHECK(strcmp(pc_presenter_kind_name(PC_PRESENTER_AUTO), "auto") == 0);
    CHECK(strcmp(pc_presenter_kind_name(PC_PRESENTER_SDL), "sdl") == 0);
    CHECK(strcmp(pc_presenter_kind_name(PC_PRESENTER_METAL), "metal") == 0);
    CHECK(strcmp(pc_presenter_filter_name(PC_PRESENTER_FILTER_NEAREST), "nearest") == 0);
    CHECK(strcmp(pc_presenter_filter_name(PC_PRESENTER_FILTER_LINEAR), "linear") == 0);
    CHECK(strcmp(pc_presenter_fit_name(PC_PRESENTER_FIT_4_3), "4:3") == 0);
    CHECK(strcmp(pc_presenter_fit_name(PC_PRESENTER_FIT_INTEGER), "integer") == 0);
    CHECK(strcmp(pc_presenter_fit_name(PC_PRESENTER_FIT_STRETCH), "stretch") == 0);

    /* Option-off parity: absent config and CLI select auto, which resolves to the existing SDL_Renderer path. */
    CHECK(pc_presenter_select(NULL, NULL) == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_select("", NULL) == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_select("auto", NULL) == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_resolve(pc_presenter_select(NULL, NULL)) == PC_PRESENTER_SDL);
    CHECK(pc_presenter_select("sdl", NULL) == PC_PRESENTER_SDL);
    CHECK(pc_presenter_resolve(pc_presenter_select("sdl", NULL)) == PC_PRESENTER_SDL);
    CHECK(pc_presenter_select("metal", NULL) == PC_PRESENTER_METAL);
    CHECK(pc_presenter_resolve(pc_presenter_select("metal", NULL)) == PC_PRESENTER_METAL);
    /* CLI overrides config; unknown values fall back to auto/sdl. */
    CHECK(pc_presenter_select("metal", "sdl") == PC_PRESENTER_SDL);
    CHECK(pc_presenter_select("metal", "auto") == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_select("metal", "bogus") == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_select("sdl", "metal") == PC_PRESENTER_METAL);
    CHECK(pc_presenter_select("bogus", NULL) == PC_PRESENTER_AUTO);
    CHECK(pc_presenter_kind_supported(PC_PRESENTER_AUTO) && pc_presenter_kind_supported(PC_PRESENTER_SDL));
#ifdef __APPLE__
    CHECK(pc_presenter_kind_supported(PC_PRESENTER_METAL));
#else
    CHECK(!pc_presenter_kind_supported(PC_PRESENTER_METAL));
#endif
}

static void check_rect(PcPresenterRect r, int x, int y, int w, int h) {
    if (r.x != x || r.y != y || r.w != w || r.h != h) {
        fprintf(stderr, "rect got %d,%d %dx%d want %d,%d %dx%d\n", r.x, r.y, r.w, r.h, x, y, w, h);
        failed++;
    }
    checks++;
}

static void test_fit(void) {
    PcPresenterRect r;
    /* stretch fills the drawable */
    check_rect(pc_presenter_fit_rect(320, 240, 700, 500, PC_PRESENTER_FIT_STRETCH), 0, 0, 700, 500);
    check_rect(pc_presenter_fit_rect(256, 240, 640, 480, PC_PRESENTER_FIT_STRETCH), 0, 0, 640, 480);
    /* 4:3 letterbox preserves the picture aspect ratio and centres black bars */
    check_rect(pc_presenter_fit_rect(320, 240, 640, 480, PC_PRESENTER_FIT_4_3), 0, 0, 640, 480);
    check_rect(pc_presenter_fit_rect(320, 240, 700, 500, PC_PRESENTER_FIT_4_3), 17, 0, 666, 500);
    check_rect(pc_presenter_fit_rect(256, 240, 640, 480, PC_PRESENTER_FIT_4_3), 64, 0, 512, 480);
    check_rect(pc_presenter_fit_rect(368, 240, 640, 480, PC_PRESENTER_FIT_4_3), 0, 31, 640, 417);
    check_rect(pc_presenter_fit_rect(320, 240, 640, 240, PC_PRESENTER_FIT_4_3), 160, 0, 320, 240);
    /* integer scales in whole multiples, at least 1 (centred and clipped if the drawable is smaller) */
    check_rect(pc_presenter_fit_rect(320, 240, 700, 500, PC_PRESENTER_FIT_INTEGER), 30, 10, 640, 480);
    check_rect(pc_presenter_fit_rect(256, 240, 640, 480, PC_PRESENTER_FIT_INTEGER), 64, 0, 512, 480);
    check_rect(pc_presenter_fit_rect(320, 240, 1280, 960, PC_PRESENTER_FIT_INTEGER), 0, 0, 1280, 960);
    check_rect(pc_presenter_fit_rect(320, 240, 300, 200, PC_PRESENTER_FIT_INTEGER), -10, -20, 320, 240);
    /* empty inputs give an empty rectangle */
    check_rect(pc_presenter_fit_rect(0, 240, 640, 480, PC_PRESENTER_FIT_4_3), 0, 0, 0, 0);
    check_rect(pc_presenter_fit_rect(320, 240, 0, 480, PC_PRESENTER_FIT_4_3), 0, 0, 0, 0);
    (void)r;
}

static void test_sizing(void) {
    u32 w, h;
    pc_presenter_drawable_size(640, 480, 1.0f, &w, &h);
    CHECK(w == 640 && h == 480);
    pc_presenter_drawable_size(640, 480, 2.0f, &w, &h);      /* Retina 2x backing pixels */
    CHECK(w == 1280 && h == 960);
    pc_presenter_drawable_size(701, 501, 1.5f, &w, &h);
    CHECK(w == 1052 && h == 752);
    pc_presenter_drawable_size(0, 0, 2.0f, &w, &h);
    CHECK(w == 1 && h == 1);
    pc_presenter_drawable_size(640, 480, 0.0f, &w, &h);
    CHECK(w == 640 && h == 480);
    pc_presenter_drawable_size(640, 480, 2.0f, NULL, NULL);
}

static void test_pack(void) {
    const u8 rgb[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    u8 out[16];
    memset(out, 0, sizeof(out));
    CHECK(pc_presenter_pack_rgba(rgb, 2, 2, out, sizeof(out)) == 16);
    CHECK(out[0] == 1 && out[1] == 2 && out[2] == 3 && out[3] == 255);
    CHECK(out[4] == 4 && out[5] == 5 && out[6] == 6 && out[7] == 255);
    CHECK(out[12] == 10 && out[13] == 11 && out[14] == 12 && out[15] == 255);
    CHECK(pc_presenter_pack_rgba(rgb, 2, 2, out, 15) == 0);
    CHECK(pc_presenter_pack_rgba(NULL, 2, 2, out, sizeof(out)) == 0);
    CHECK(pc_presenter_pack_rgba(rgb, 0, 2, out, sizeof(out)) == 0);
}

static void test_pacer(void) {
    PcPresenterPacer p;
    const uint64_t frame = PC_PRESENTER_FRAME_NS;
    uint64_t t = 1000000000ull;

    /* Unpaced: never waits, still counts presents and advances the schedule. */
    pc_presenter_pacer_init(&p, 0, t);
    CHECK(pc_presenter_pacer_delay_ns(&p, t + 999) == 0);
    pc_presenter_pacer_finish(&p, t, t + 500000);
    CHECK(p.presented == 1 && p.last_ns == t + 500000 && p.next_ns == t + 500000 + frame);
    CHECK(p.reanchors == 0);

    /* Paced: first present immediate, later presents at absolute 60 Hz deadlines. */
    pc_presenter_pacer_init(&p, 1, t);
    CHECK(pc_presenter_pacer_delay_ns(&p, t) == 0);
    pc_presenter_pacer_finish(&p, t, t + 400000);
    CHECK(p.presented == 1 && p.next_ns == t + 400000 + frame);
    CHECK(pc_presenter_pacer_delay_ns(&p, t + 400000) == frame);
    /* The schedule is absolute: a late caller gets a smaller wait. */
    CHECK(pc_presenter_pacer_delay_ns(&p, t + 400000 + 1000000) == frame - 1000000);
    CHECK(pc_presenter_pacer_delay_ns(&p, t + 400000 + frame + 1) == 0);
    /* Present cost history: the 15 ms floor uses the shortest recent present cost. */
    t = p.next_ns;
    pc_presenter_pacer_finish(&p, t, t + 3000000);
    CHECK(p.next_ns == t + frame);
    /* Present cost history: with the shortest recent cost 0.4 ms, the 15 ms floor is 14.6 ms after completion
     * and can push the next present past the absolute deadline. */
    {
        uint64_t now = p.last_ns;
        CHECK(pc_presenter_pacer_delay_ns(&p, now) == PC_PRESENTER_MIN_GAP_NS - 400000);
    }
    /* A synthetic late delay re-anchors once and is cleared. */
    p.late_ns = 40000000ull;
    t = p.next_ns;
    pc_presenter_pacer_finish(&p, t, t + 500000);
    CHECK(p.reanchors == 1 && p.late_ns == 0 && p.next_ns == t + 500000 + frame);
    /* > 2 fields past the deadline re-anchors; ordinary completion does not. */
    t = p.next_ns + PC_PRESENTER_MAX_LAG_NS + 1;
    pc_presenter_pacer_finish(&p, t, t + 500000);
    CHECK(p.reanchors == 2 && p.next_ns == t + 500000 + frame);
    t = p.next_ns;
    pc_presenter_pacer_finish(&p, t, t + 500000);
    CHECK(p.reanchors == 2 && p.next_ns == t + frame);
}

int main(void) {
    test_selection();
    test_fit();
    test_sizing();
    test_pack();
    test_pacer();
    if (failed) { printf("pc-presenter-probe: FAIL (%d of %d)\n", failed, checks); return 1; }
    printf("pc-presenter-probe: PASS (%d checks)\n", checks);
    return 0;
}
'''


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if CC is None:
        pytest.skip("no host C compiler")
    work = tmp_path_factory.mktemp("pc-presenter")
    src = work / "probe.c"
    src.write_text(PROBE)
    exe = work / "probe"
    cmd = [CC, "-std=gnu17", "-DVERSION_PC", "-funsigned-char", "-Wall", "-Wextra", "-Werror",
           "-Iinclude", "-Isrc/pc/gpu", str(src), str(ROOT / "src/pc/gpu/presenter.c"), "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    return exe


def test_presenter_helpers(probe):
    p = subprocess.run([str(probe)], cwd=ROOT, capture_output=True, text=True, timeout=30)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-presenter-probe: PASS" in p.stdout


def test_config_presenter_default_is_auto_and_accepts_metal(tmp_path):
    """The player config key is opt-in: missing/auto/sdl keep the old path, invalid values fall back to auto."""
    src = tmp_path / "config_probe.c"
    src.write_text(r'''
#include "user_config.h"
#include <stdio.h>
#include <string.h>
int pc_user_renderer_available(const char *name) {
    return name != NULL && (strcmp(name, "auto") == 0 || strcmp(name, "software") == 0);
}
int main(void) {
    PcUserConfig c;
    FILE *f;
    pc_user_config_init(&c);
    if (strcmp(c.presenter, "auto") != 0) return 1;
    f = tmpfile();
    fputs("[display]\npresenter=metal\n", f); rewind(f);
    if (pc_user_config_parse(f, NULL, &c) != 0 || strcmp(c.presenter, "metal") != 0) return 2;
    fclose(f);
    f = tmpfile();
    fputs("[display]\npresenter=bogus\n", f); rewind(f);
    if (pc_user_config_parse(f, NULL, &c) != 0 || strcmp(c.presenter, "auto") != 0) return 3;
    fclose(f);
    puts("config presenter: PASS");
    return 0;
}
''')
    if CC is None:
        pytest.skip("no host C compiler")
    exe = tmp_path / "config_probe"
    cmd = [CC, "-std=gnu17", "-DVERSION_PC", "-funsigned-char", "-Wall", "-Wextra", "-Werror",
           "-Iinclude", "-Isrc/pc/game", str(src), str(ROOT / "src/pc/game/user_config.c"),
           str(ROOT / "src/pc/game/user_paths.c"), "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    p = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "config presenter: PASS" in p.stdout
