"""P6 shared temporal inputs (src/pc/gpu/temporal.{c,h}) without game data: option/quality tests live in
test_pc_presenter.py; here are the camera reprojection from depth + previous GTE camera, Halton jitter, history
reset policy (first/area/scene/cut/load/resize), reactive-mask classification and moving-object key history."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "temporal.h"
#include "gte_state.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void set_identity_ctrl(uint32_t ctrl[32], double tx, double ty, double tz, double h, double ofx, double ofy) {
    memset(ctrl, 0, 32 * sizeof(uint32_t));
    ctrl[0] = 0x1000u;                       /* r00=0x1000, r01=0 */
    ctrl[1] = 0u;
    ctrl[2] = 0x1000u;                       /* r11=0x1000, r12=0 */
    ctrl[3] = 0u;
    ctrl[4] = 0x1000u;                       /* r22=0x1000 */
    ctrl[5] = (uint32_t)(int32_t)tx;
    ctrl[6] = (uint32_t)(int32_t)ty;
    ctrl[7] = (uint32_t)(int32_t)tz;
    ctrl[24] = (uint32_t)(int32_t)llround(ofx * 65536.0);
    ctrl[25] = (uint32_t)(int32_t)llround(ofy * 65536.0);
    ctrl[26] = (uint32_t)(int32_t)llround(h);
}

static void test_camera_motion(void) {
    uint32_t ctrl[32];
    PcTemporalCamera cur, prev;
    PcTemporalMotion m;
    double z;

    set_identity_ctrl(ctrl, 0, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&cur, ctrl);
    CHECK(cur.valid && fabs(cur.h - 384.0) < 1e-9 && fabs(cur.ofx - 160.0) < 1e-9 && fabs(cur.ofy - 120.0) < 1e-9);
    CHECK(fabs(cur.rot[0] - 1.0) < 1e-12 && fabs(cur.rot[4] - 1.0) < 1e-12 && fabs(cur.rot[8] - 1.0) < 1e-12);
    CHECK(fabs(cur.rot[1]) < 1e-12 && fabs(cur.rot[3]) < 1e-12);

    /* Static world point at the screen centre depth 0.5 while the camera moves right by 100 units in world space
     * (prev TR = +100, cur TR = 0): it appeared right of centre last frame; motion vector = prev - cur > 0. */
    set_identity_ctrl(ctrl, 0, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&cur, ctrl);
    set_identity_ctrl(ctrl, 100, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&prev, ctrl);
    z = 0.5 * 65535.0;
    CHECK(pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 0.5, &m));
    CHECK(m.valid);
    {
        double want_x = 160.0 + 384.0 * (100.0 / z) - 160.0;
        CHECK(fabs(m.x - want_x) < 1e-9);
        CHECK(fabs(m.y) < 1e-9);
        CHECK(fabs(pc_temporal_motion_to_pixels(m.x, 640, 320) - m.x * 2.0) < 1e-9);
    }

    /* Translation along Z scales the reprojection with depth. */
    set_identity_ctrl(ctrl, 0, 0, 500, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&prev, ctrl);
    CHECK(pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 0.5, &m));
    CHECK(fabs(m.x) < 1e-9 && fabs(m.y) < 1e-9);

    /* A non-centre point gets the expected camera pan delta. */
    set_identity_ctrl(ctrl, 100, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&prev, ctrl);
    CHECK(pc_temporal_camera_motion(&cur, &prev, 200.0, 120.0, 0.25, &m));
    CHECK(m.x > 0.0 && m.valid);

    /* Fallback/far depth (1.0) and zero/behind depth are misses. */
    CHECK(!pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 1.0, &m) && !m.valid);
    CHECK(!pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 0.0, &m) && !m.valid);
    /* Previous camera behind the point (z <= 0) is a miss. */
    set_identity_ctrl(ctrl, 0, 0, -100000, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&prev, ctrl);
    CHECK(!pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 0.5, &m));
    /* Invalid camera snapshot (H <= 0) is a miss. */
    set_identity_ctrl(ctrl, 0, 0, 0, 0.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&prev, ctrl);
    CHECK(!prev.valid);
    CHECK(!pc_temporal_camera_motion(&cur, &prev, 160.0, 120.0, 0.5, &m));

    /* pc_temporal_capture_camera_matrix reads scratchpad MATRIX words for RT/TR and GTE H/OFX/OFY. */
    {
        uint32_t words[8];
        uint32_t pc[32];
        set_identity_ctrl(pc, 0, 0, 0, 256.0, 100.0, 90.0);
        memcpy(pc_gte.ctrl, pc, sizeof(pc));
        set_identity_ctrl(ctrl, 12, -34, 56, 0.0, 0.0, 0.0);
        memcpy(words, ctrl, 8 * sizeof(uint32_t));
        pc_temporal_capture_camera_matrix(&cur, words, pc);
        CHECK(cur.valid && fabs(cur.h - 256.0) < 1e-9 && fabs(cur.ofx - 100.0) < 1e-9 && fabs(cur.ofy - 90.0) < 1e-9);
        CHECK(fabs(cur.tr[0] - 12.0) < 1e-9 && fabs(cur.tr[1] + 34.0) < 1e-9 && fabs(cur.tr[2] - 56.0) < 1e-9);
    }
}

static void test_jitter(void) {
    double x1, y1, x2, y2, x3, y3;
    pc_temporal_jitter_offset(0, &x1, &y1);
    pc_temporal_jitter_offset(0, &x2, &y2);
    CHECK(x1 == x2 && y1 == y2);
    CHECK(x1 >= -0.5 && x1 < 0.5 && y1 >= -0.5 && y1 < 0.5);
    pc_temporal_jitter_offset(1, &x2, &y2);
    pc_temporal_jitter_offset(2, &x3, &y3);
    CHECK((x1 != x2 || y1 != y2) && (x2 != x3 || y2 != y3));
    CHECK(x2 >= -0.5 && x2 < 0.5 && y2 >= -0.5 && y2 < 0.5 && x3 >= -0.5 && x3 < 0.5 && y3 >= -0.5 && y3 < 0.5);
    /* Bounded and deterministic over a long run (no drift outside one input pixel). */
    for (uint32_t f = 0; f < 256; f++) {
        pc_temporal_jitter_offset(f, &x1, &y1);
        CHECK(x1 >= -0.5 && x1 < 0.5 && y1 >= -0.5 && y1 < 0.5);
    }
}

static void test_reset_policy(void) {
    PcTemporalState s;
    PcTemporalCamera cam;
    PcTemporalFrame frame;
    uint32_t ctrl[32];
    PcTemporalCamera moved;

    pc_temporal_state_init(&s);
    set_identity_ctrl(ctrl, 0, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&cam, ctrl);
    CHECK(pc_temporal_state_begin_frame(&s, &cam, 0, 0, 320, 240, 1) == 1);
    CHECK(s.reset_reasons & PC_TEMPORAL_RESET_FIRST);
    CHECK(s.jitter_x == 0.0 && s.jitter_y == 0.0);
    CHECK(s.frames == 1 && s.reset_count == 1);

    /* A normal next frame (small camera move) does not reset and advances the Halton jitter. */
    set_identity_ctrl(ctrl, 10, 0, 0, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&moved, ctrl);
    CHECK(pc_temporal_state_begin_frame(&s, &moved, 0, 0, 320, 240, 1) == 0);
    CHECK(s.jitter_x != 0.0 || s.jitter_y != 0.0);
    CHECK(fabs(s.previous.tr[0] - 0.0) < 1e-9 && fabs(s.current.tr[0] - 10.0) < 1e-9);
    pc_temporal_state_snapshot(&s, &frame);
    CHECK(frame.valid && frame.reset == 0 && frame.serial == s.serial && frame.area_w == 320);

    /* Display area change resets. */
    CHECK(pc_temporal_state_begin_frame(&s, &moved, 0, 0, 256, 240, 1) == 1);
    CHECK(s.reset_reasons & PC_TEMPORAL_RESET_AREA);
    /* Stage/scene change resets. */
    CHECK(pc_temporal_state_begin_frame(&s, &moved, 0, 0, 256, 240, 2) == 1);
    CHECK(s.reset_reasons & PC_TEMPORAL_RESET_SCENE);
    /* Camera cut (large rotation) resets. */
    {
        PcTemporalCamera cut = moved;
        cut.rot[0] = 0.0; cut.rot[4] = 0.0; cut.rot[8] = -1.0; cut.rot[1] = 1.0; cut.rot[3] = -1.0;
        CHECK(pc_temporal_state_begin_frame(&s, &cut, 0, 0, 256, 240, 2) == 1);
        CHECK(s.reset_reasons & PC_TEMPORAL_RESET_CUT);
    }
    /* Explicit option/resize request and external load notification reset. */
    pc_temporal_state_request_reset(&s, PC_TEMPORAL_RESET_RESIZE);
    CHECK(pc_temporal_state_begin_frame(&s, &moved, 0, 0, 256, 240, 2) == 1);
    CHECK(s.reset_reasons & PC_TEMPORAL_RESET_RESIZE);
    pc_temporal_note_reset(PC_TEMPORAL_RESET_LOAD);
    CHECK((pc_temporal_take_pending_reset() & PC_TEMPORAL_RESET_LOAD) != 0);
    pc_temporal_note_reset(PC_TEMPORAL_RESET_LOAD);
    CHECK(pc_temporal_state_begin_frame(&s, &moved, 0, 0, 256, 240, 2) == 1);
    CHECK(s.reset_reasons & PC_TEMPORAL_RESET_LOAD);
    CHECK(s.reset_count == 6);

    /* Discontinuity helper direct checks. */
    CHECK(pc_temporal_camera_discontinuity(&moved, &moved) == 0);
    {
        PcTemporalCamera jump = moved;
        jump.tr[0] += 30000.0;
        CHECK(pc_temporal_camera_discontinuity(&jump, &moved) == 1);
    }
}

static void test_uniforms_and_reactive(void) {
    PcTemporalState s;
    PcTemporalCamera cam;
    PcTemporalUniforms u;
    uint32_t ctrl[32];

    pc_temporal_state_init(&s);
    set_identity_ctrl(ctrl, 1, 2, 3, 384.0, 160.0, 120.0);
    pc_temporal_camera_from_ctrl(&cam, ctrl);
    pc_temporal_state_begin_frame(&s, &cam, 4, 8, 320, 240, 1);
    pc_temporal_state_begin_frame(&s, &cam, 4, 8, 320, 240, 1);
    pc_temporal_fill_uniforms(&u, &s, 0, 4, 8, 320, 240, 320, 240, 1);
    CHECK(sizeof(PcTemporalUniforms) == 176);
    CHECK(u.area_x == 4.0f && u.area_y == 8.0f && u.area_w == 320.0f && u.area_h == 240.0f);
    CHECK(u.vram_w == 1024.0f && u.vram_h == 512.0f && u.in_w == 320.0f && u.in_h == 240.0f);
    CHECK(u.cur_proj[0] == 384.0f && u.cur_proj[1] == 160.0f && u.cur_proj[2] == 120.0f);
    CHECK(fabs(u.cur_rot[0] - 1.0f) < 1e-6 && fabsf(u.cur_tr[0] - 1.0f) < 1e-6);
    CHECK(u.reset == 0u && (u.flags & 3u) == 3u);
    pc_temporal_fill_uniforms(&u, NULL, 1, 0, 0, 320, 240, 640, 480, 0);
    CHECK(u.reset == 1u && (u.flags & 1u) == 0u && u.cur_rot[0] == 1.0f && u.cur_proj[0] == 384.0f);

    CHECK(pc_temporal_reactive_for(1, 0, 0, 0) == 0.0f);
    CHECK(pc_temporal_reactive_for(1, 0, 1, 0) == 0.5f);
    CHECK(pc_temporal_reactive_for(0, 0, 0, 0) == 1.0f);   /* R2 miss */
    CHECK(pc_temporal_reactive_for(1, 1, 0, 0) == 1.0f);   /* 2D/HUD */
    CHECK(pc_temporal_reactive_for(1, 0, 0, 1) == 1.0f);   /* moving-object history miss */
}

static void test_object_keys(void) {
    int obj1 = 1, obj2 = 2;
    int vtx_a[8], vtx_b[8];
    double mx, my;
    PcTemporalObjectStats st;

    pc_temporal_object_reset();
    pc_temporal_object_begin_frame();
    /* First pass: miss (no previous position), vertical shift is reactive. */
    CHECK(!pc_temporal_object_motion(&obj1, &vtx_a[0], 10.0, 20.0, 0.25, &mx, &my));
    CHECK(mx == 0.0 && my == 0.0);
    /* Repeated lookup of the same vertex within one pass stays a miss (does not treat itself as previous). */
    CHECK(!pc_temporal_object_motion(&obj1, &vtx_a[0], 10.0, 20.0, 0.25, &mx, &my));
    pc_temporal_object_stats(&st);
    CHECK(st.keys == 2 && st.hits == 0 && st.misses == 2 && st.frames == 1 && st.live == 1);
    pc_temporal_object_begin_frame();
    /* Second pass: the same vertex moved +3 x, -2 y -> previous minus current = (-3, +2). */
    CHECK(pc_temporal_object_motion(&obj1, &vtx_a[0], 13.0, 18.0, 0.3, &mx, &my));
    CHECK(fabs(mx + 3.0) < 1e-9 && fabs(my - 2.0) < 1e-9);
    /* Duplicate lookup in the same pass keeps the same previous sample. */
    CHECK(pc_temporal_object_motion(&obj1, &vtx_a[0], 13.0, 18.0, 0.3, &mx, &my));
    CHECK(fabs(mx + 3.0) < 1e-9 && fabs(my - 2.0) < 1e-9);
    /* Different source address under the same object is its own key (miss first time). */
    CHECK(!pc_temporal_object_motion(&obj1, &vtx_b[0], 50.0, 50.0, 0.4, &mx, &my));
    /* Same source under a different object record is a different key (miss). */
    CHECK(!pc_temporal_object_motion(&obj2, &vtx_a[0], 10.0, 20.0, 0.25, &mx, &my));
    /* A skipped pass (three generations later) invalidates the previous sample. */
    pc_temporal_object_begin_frame();
    pc_temporal_object_begin_frame();
    pc_temporal_object_begin_frame();
    CHECK(!pc_temporal_object_motion(&obj1, &vtx_a[0], 14.0, 19.0, 0.3, &mx, &my));
    pc_temporal_object_stats(&st);
    CHECK(st.hits == 2 && st.misses >= 5 && st.capacity == PC_TEMPORAL_OBJECT_CAPACITY);
    pc_temporal_object_reset();
    pc_temporal_object_stats(&st);
    CHECK(st.keys == 0 && st.frames == 0 && st.live == 0);

    /* Capacity bound: more keys than capacity keeps the table bounded and evicts. */
    {
        static char sinks[PC_TEMPORAL_OBJECT_CAPACITY + 64];
        uint32_t i;
        pc_temporal_object_reset();
        pc_temporal_object_begin_frame();
        for (i = 0; i < PC_TEMPORAL_OBJECT_CAPACITY + 64; i++) {
            (void)pc_temporal_object_motion(&obj1, &sinks[i], (double)i, 0.0, 0.5, &mx, &my);
        }
        pc_temporal_object_stats(&st);
        CHECK(st.live <= PC_TEMPORAL_OBJECT_CAPACITY);
        CHECK(st.evictions > 0);
        pc_temporal_object_reset();
    }
}

int main(void) {
    test_camera_motion();
    test_jitter();
    test_reset_policy();
    test_uniforms_and_reactive();
    test_object_keys();
    if (failed) { printf("pc-temporal: FAIL (%d of %d)\n", failed, checks); return 1; }
    printf("pc-temporal: PASS (%d checks)\n", checks);
    return 0;
}
'''


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if CC is None:
        pytest.skip("no host C compiler")
    work = tmp_path_factory.mktemp("pc-temporal")
    src = work / "probe.c"
    src.write_text(PROBE)
    exe = work / "probe"
    cmd = [CC, "-std=gnu17", "-O2", "-DVERSION_PC", "-Wall", "-Wextra", "-Werror",
           "-Iinclude", "-Isrc/pc/gpu", "-Isrc/pc/gte",
           str(src), str(PC / "gpu" / "temporal.c"), str(PC / "gte" / "gte.c"), "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    return exe


def test_temporal_probe(probe):
    p = subprocess.run([str(probe)], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-temporal: PASS" in p.stdout
