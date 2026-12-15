"""P5 flicker module (src/pc/gpu/flicker.{c,h}) without game data: option parsing/defaults, capture-list lifecycle,
rejection/classification (near, saturated, size, window, winding), CPU near-plane clipping with homogeneous
camera-space vertices and perspective-correct attributes, and option-off no-op behavior."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "flicker.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static PcFlickerRaw raw(double x, double y, double d) {
    PcFlickerRaw v;
    memset(&v, 0, sizeof(v));
    v.x = x; v.y = y; v.depth = d;
    return v;
}
static PcFlickerVertex vert(double x, double y, double d, double u, double v, float r, float g, float b) {
    PcFlickerVertex o;
    memset(&o, 0, sizeof(o));
    o.x = x; o.y = y; o.depth = d; o.u = u; o.v = v; o.r = r; o.g = g; o.b = b;
    return o;
}
static PcFlickerVertex hvert(double hx, double hy, double hz, double u, double v, float r, float g, float b) {
    PcFlickerVertex o = vert(0, 0, 0, u, v, r, g, b);
    o.hx = hx; o.hy = hy; o.hz = hz; o.hw_valid = 1;
    o.x = hx / hz; o.y = hy / hz;
    o.depth = hz < 0 ? 0 : hz > 1 ? 1 : hz;
    return o;
}

static void test_options(void) {
    u32 m = 99;
    CHECK(pc_flicker_parse("off", &m) == 0 && m == PC_FLICKER_OFF);
    CHECK(pc_flicker_parse("0", &m) == 0 && m == PC_FLICKER_OFF);
    CHECK(pc_flicker_parse("false", &m) == 0 && m == PC_FLICKER_OFF);
    CHECK(pc_flicker_parse("on", &m) == 0 && m == PC_FLICKER_ON);
    CHECK(pc_flicker_parse("1", &m) == 0 && m == PC_FLICKER_ON);
    CHECK(pc_flicker_parse("true", &m) == 0 && m == PC_FLICKER_ON);
    CHECK(pc_flicker_parse("all", &m) == 0 && m == PC_FLICKER_ON);
    CHECK(pc_flicker_parse("f1", &m) == 0 && m == PC_FLICKER_F1);
    CHECK(pc_flicker_parse("f2", &m) == 0 && m == PC_FLICKER_F2);
    CHECK(pc_flicker_parse("bogus", &m) != 0);
    CHECK(pc_flicker_parse("", &m) != 0);
    CHECK(pc_flicker_parse(NULL, &m) != 0);
    CHECK(strcmp(pc_flicker_name(PC_FLICKER_OFF), "off") == 0);
    CHECK(strcmp(pc_flicker_name(PC_FLICKER_F1), "f1") == 0);
    CHECK(strcmp(pc_flicker_name(PC_FLICKER_F2), "f2") == 0);
    CHECK(strcmp(pc_flicker_name(PC_FLICKER_ON), "on") == 0);
    /* default off; CLI wins over config; invalid falls back to off */
    CHECK(pc_flicker_select(NULL, NULL) == PC_FLICKER_OFF);
    CHECK(pc_flicker_select("", NULL) == PC_FLICKER_OFF);
    CHECK(pc_flicker_select("on", NULL) == PC_FLICKER_ON);
    CHECK(pc_flicker_select("f1", NULL) == PC_FLICKER_F1);
    CHECK(pc_flicker_select("f2", "off") == PC_FLICKER_OFF);
    CHECK(pc_flicker_select("off", "on") == PC_FLICKER_ON);
    CHECK(pc_flicker_select("on", "bogus") == PC_FLICKER_OFF);
    CHECK(pc_flicker_select("bogus", NULL) == PC_FLICKER_OFF);
}

static void test_classify(void) {
    PcFlickerRaw v[4];
    u32 r;
    CHECK(pc_flicker_outside_window(0, 0) == 0);
    CHECK(pc_flicker_outside_window(672, 888) == 0);
    CHECK(pc_flicker_outside_window(673, 0) != 0);
    CHECK(pc_flicker_outside_window(-353, 0) != 0);
    CHECK(pc_flicker_outside_window(0, 889) != 0);
    CHECK(pc_flicker_outside_window(0, -137) != 0);

    v[0] = raw(10, 20, 0.5); v[1] = raw(100, 20, 0.5); v[2] = raw(10, 90, 0.5);
    pc_flicker_classify(v, 3, 0.0, 0, &r);
    CHECK(r == PC_FLICKER_REASON_NONE);
    pc_flicker_classify(v, 3, 0.6, 0, &r);
    CHECK(r == PC_FLICKER_REASON_NEAR);
    pc_flicker_classify(v, 3, 0.6, 1, &r);
    CHECK(r == (PC_FLICKER_REASON_NEAR | PC_FLICKER_REASON_WINDING));
    v[2] = raw(2000, 90, 0.5);
    pc_flicker_classify(v, 3, 0.0, 0, &r);
    CHECK((r & PC_FLICKER_REASON_SATURATED) != 0 && (r & PC_FLICKER_REASON_TOO_BIG) != 0);

    /* gpu_soft's size rule: triangles 0,1,2 and (for a quad) 1,2,3 only; the 0-3 diagonal is not compared. */
    CHECK(pc_flicker_too_big(v, 3));
    v[0] = raw(-500, 0, 0.5); v[1] = raw(0, 0, 0.5); v[2] = raw(0, 100, 0.5); v[3] = raw(600, 100, 0.5);
    CHECK(!pc_flicker_too_big(v, 4));   /* diagonal 0-3 spans 1100 but no triangle edge does */
    CHECK(pc_flicker_too_big(v, 2) == 0);
    v[3] = raw(700, 100, 0.5);          /* edge 1-3 spans 700, 2-3 spans 700, still small */
    CHECK(!pc_flicker_too_big(v, 4));
    v[3] = raw(1100, 100, 0.5);         /* edge 1-3 spans 1100 > 1023 */
    CHECK(pc_flicker_too_big(v, 4));
}

static void test_clip(void) {
    PcFlickerVertex in[3], out[2][3];
    int n;

    /* entirely in front: one unchanged triangle */
    in[0] = vert(10, 20, 0.5, 1, 2, 10, 20, 30);
    in[1] = vert(80, 20, 0.5, 3, 4, 40, 50, 60);
    in[2] = vert(10, 70, 0.5, 5, 6, 70, 80, 90);
    n = pc_flicker_clip_triangle(in, 0.25, out);
    CHECK(n == 1);
    for (int i = 0; i < 3; i++) {
        CHECK(fabs(out[0][i].x - in[i].x) < 1e-9 && fabs(out[0][i].y - in[i].y) < 1e-9);
        CHECK(fabs(out[0][i].depth - 0.5) < 1e-9 && out[0][i].r == in[i].r && out[0][i].u == in[i].u);
    }
    /* entirely behind: nothing */
    for (int i = 0; i < 3; i++) in[i].depth = 0.1;
    CHECK(pc_flicker_clip_triangle(in, 0.25, out) == 0);

    /* one behind (fallback depth homogeneous): two triangles, interpolated attributes at the near plane */
    in[0] = vert(100, 100, 0.5, 0, 0, 255, 0, 0);
    in[1] = vert(200, 100, 0.5, 100, 0, 255, 0, 0);
    in[2] = vert(150, 200, -0.25, 0, 100, 0, 255, 0);
    n = pc_flicker_clip_triangle(in, 0.25, out);
    CHECK(n == 2);
    for (int t = 0; t < n; t++)
        for (int i = 0; i < 3; i++) {
            CHECK(out[t][i].depth >= 0.25 - 1e-12 && out[t][i].depth <= 1.0 + 1e-12);
            CHECK(fabs(out[t][i].x * out[t][i].hz - out[t][i].hx) < 1e-7 ||
                  !out[t][i].hw_valid);
        }
    /* the new near-plane vertices sit at depth 0.25 with perspective-correct u/v and colour */
    {
        double t = (0.25 - 0.5) / (-0.25 - 0.5); /* 1/3 along edges 0->2 and 1->2 */
        int seen = 0, saw_u0 = 0, saw_u100 = 0;
        for (int tri = 0; tri < n; tri++)
            for (int i = 0; i < 3; i++) {
                if (fabs(out[tri][i].depth - 0.25) < 1e-9) {
                    seen++;
                    CHECK(fabs(out[tri][i].v - 100 * t) < 1e-6);
                    CHECK(fabs(out[tri][i].r - 255 * (1 - t)) < 0.01 && fabs(out[tri][i].g - 255 * t) < 0.01);
                    if (fabs(out[tri][i].u - 0.0) < 1e-6) saw_u0++;
                    if (fabs(out[tri][i].u - 100 * (1 - t)) < 1e-6) saw_u100++;
                }
            }
        CHECK(seen == 3 && saw_u0 == 1 && saw_u100 == 2);
    }

    /* two behind, one in front: one triangle */
    in[0] = vert(10, 10, 0.5, 0, 0, 1, 1, 1);
    in[1] = vert(100, 10, 0.1, 0, 0, 1, 1, 1);
    in[2] = vert(10, 100, 0.1, 0, 0, 1, 1, 1);
    CHECK(pc_flicker_clip_triangle(in, 0.25, out) == 1);

    /* homogeneous camera-space clip: a vertex with negative Z clips exactly at hz = near, screen = hx/hz */
    in[0] = hvert(0.2, 0.2, 0.5, 0, 0, 255, 0, 0);
    in[1] = hvert(0.8, 0.2, 0.5, 0, 0, 255, 0, 0);
    in[2] = hvert(-0.3, 0.6, -0.5, 0, 0, 0, 255, 0);
    n = pc_flicker_clip_triangle(in, 0.25, out);
    CHECK(n == 2);
    {
        double t = (0.25 - 0.5) / (-0.5 - 0.5); /* 0.25 */
        double ex0 = (0.2 + (-0.3 - 0.2) * t) / 0.25;
        double ex1 = (0.8 + (-0.3 - 0.8) * t) / 0.25;
        double ey = (0.2 + (0.6 - 0.2) * t) / 0.25;
        int found = 0, saw0 = 0, saw1 = 0;
        for (int tri = 0; tri < n; tri++)
            for (int i = 0; i < 3; i++) {
                if (fabs(out[tri][i].depth - 0.25) < 1e-9) {
                    found++;
                    CHECK(fabs(out[tri][i].y - ey) < 1e-7);
                    CHECK(fabs(out[tri][i].r - (255 - 255 * t)) < 0.01 && fabs(out[tri][i].g - 255 * t) < 0.01);
                    if (fabs(out[tri][i].x - ex0) < 1e-7) saw0++;
                    if (fabs(out[tri][i].x - ex1) < 1e-7) saw1++;
                }
            }
        CHECK(found == 3 && saw0 == 1 && saw1 == 2);
    }
    /* near_depth <= 0 uses the default tiny step */
    in[0] = hvert(0, 0, 0.0, 0, 0, 1, 1, 1);
    in[1] = hvert(1, 0, 1.0, 0, 0, 1, 1, 1);
    in[2] = hvert(0, 1, 1.0, 0, 0, 1, 1, 1);
    CHECK(pc_flicker_clip_triangle(in, 0.0, out) == 2);
    for (int i = 0; i < 3; i++) in[i].depth = in[i].hz = 0.1;
    CHECK(pc_flicker_clip_triangle(in, 0.25, out) == 0);
}

static void test_capture_list(void) {
    u32 w[4] = {0x20ABCDEFu, 10, 20, 30};
    PcFlickerRaw v[3] = {raw(1, 2, 0.5), raw(30, 2, 0.5), raw(1, 40, 0.5)};

    pc_flicker_clear_captures();
    pc_flicker_set_active(PC_FLICKER_OFF);
    CHECK(pc_flicker_active() == PC_FLICKER_OFF);
    CHECK(pc_flicker_capture_polygon(w, 4, v, 3, PC_FLICKER_REASON_NEAR) == 0);
    CHECK(pc_flicker_capture_count() == 0);

    pc_flicker_set_active(PC_FLICKER_F2);
    CHECK(pc_flicker_capture_polygon(w, 4, v, 3, PC_FLICKER_REASON_NEAR) == 0);
    CHECK(pc_flicker_capture_count() == 0);

    pc_flicker_set_active(PC_FLICKER_F1);
    CHECK(pc_flicker_active() == PC_FLICKER_F1);
    CHECK(pc_flicker_capture_polygon(w, 4, v, 3, PC_FLICKER_REASON_NEAR | PC_FLICKER_REASON_SATURATED) == 1);
    CHECK(pc_flicker_capture_count() == 1);
    {
        const PcFlickerCapture *c = pc_flicker_capture_at(0);
        CHECK(c != NULL && c->nwords == 4 && c->nverts == 3);
        CHECK(memcmp(c->words, w, sizeof(w)) == 0);
        CHECK(c->reason == (PC_FLICKER_REASON_NEAR | PC_FLICKER_REASON_SATURATED));
        CHECK(c->semi == 0);
        CHECK(fabs(c->sort_depth - 0.5) < 1e-9);
    }
    /* semi-transparency bit from the GP0 command word */
    w[0] = 0x2EABCDEFu;
    CHECK(pc_flicker_capture_polygon(w, 4, v, 3, 1) == 1);
    CHECK(pc_flicker_capture_at(1) != NULL && pc_flicker_capture_at(1)->semi == 1);
    /* invalid shapes count as dropped; f2-only active clears the list */
    CHECK(pc_flicker_capture_polygon(w, 3, v, 3, 1) == 0);
    CHECK(pc_flicker_capture_polygon(w, 4, v, 2, 1) == 0);
    CHECK(pc_flicker_capture_dropped() == 2);
    pc_flicker_set_active(PC_FLICKER_F2);
    CHECK(pc_flicker_capture_count() == 0);
    CHECK(pc_flicker_capture_dropped() == 0);

    /* bounded capacity */
    pc_flicker_set_active(PC_FLICKER_F1);
    for (u32 i = 0; i < PC_FLICKER_MAX_CAPTURES; i++)
        CHECK(pc_flicker_capture_polygon(w, 4, v, 3, 1) == 1);
    CHECK(pc_flicker_capture_count() == PC_FLICKER_MAX_CAPTURES);
    CHECK(pc_flicker_capture_polygon(w, 4, v, 3, 1) == 0);
    CHECK(pc_flicker_capture_dropped() == 1);
    CHECK(pc_flicker_capture_at(PC_FLICKER_MAX_CAPTURES) == NULL);
    pc_flicker_clear_captures();
    CHECK(pc_flicker_capture_count() == 0 && pc_flicker_capture_dropped() == 0);
    pc_flicker_set_active(PC_FLICKER_OFF);
}

int main(void) {
    test_options();
    test_classify();
    test_clip();
    test_capture_list();
    if (failed) { printf("pc-flicker: FAIL (%d of %d)\n", failed, checks); return 1; }
    printf("pc-flicker: PASS (%d checks)\n", checks);
    return 0;
}
'''

@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if CC is None:
        pytest.skip("no host C compiler")
    work = tmp_path_factory.mktemp("pc-flicker")
    src = work / "probe.c"
    src.write_text(PROBE)
    exe = work / "probe"
    cmd = [CC, "-std=gnu17", "-O2", "-DVERSION_PC", "-Wall", "-Wextra", "-Werror",
           "-I", str(ROOT / "include"), "-I", str(PC / "gpu"),
           str(src), str(PC / "gpu" / "flicker.c"), "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    return exe


def test_flicker_probe(probe):
    p = subprocess.run([str(probe)], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-flicker: PASS" in p.stdout
