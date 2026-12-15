"""R2 precise vertex table (src/pc/gte/gte.c, gte_state.h) without game data: synthetic GTE projections record
sub-pixel x/y and per-vertex depth keyed by the SWC2 screen-word address, misses fall back, reset/frame-generation/
capacity lifecycle and instrumentation, manual copy/derive hooks, jitter only on lookup, and the GTE results and
screen-word bytes stay unchanged."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
GTE_C = ROOT / "src" / "pc" / "gte" / "gte.c"
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "gte_state.h"
#include "gte.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void init_identity(void)
{
    pc_gte_reset();
    /* RT = identity 0x1000 diagonal, TR = 0, OFX/OFY = 0, H = 0x100 */
    pc_gte_ctc2(0, 0x1000u);
    pc_gte_ctc2(1, 0u);
    pc_gte_ctc2(2, 0x1000u);
    pc_gte_ctc2(3, 0u);
    pc_gte_ctc2(4, 0x1000u);
    pc_gte_ctc2(5, 0u);
    pc_gte_ctc2(6, 0u);
    pc_gte_ctc2(7, 0u);
    pc_gte_ctc2(24, 0u);
    pc_gte_ctc2(25, 0u);
    pc_gte_ctc2(26, 0x100u);
}
'''

PROBE = PROBE.replace("(int32_t)pc_gte_ctc2_unused", "0")

PROBE += r'''
static void test_rtpt_records_and_gte_unchanged(void)
{
    static uint32_t words[4];
    PcGteVertexPos vp;
    PcGteVertexStats st;
    uint64_t n;
    uint32_t regs_before[64], regs_after[64];
    int vx[3] = {0x30, 0x40, 0x28};
    int vy[3] = {0x20, 0x18, 0x22};
    int vz[3] = {0x100, 0x180, 0x200};
    struct { double x, y, depth; uint32_t sz; } exp[3];
    int i;
    int ovf;

    init_identity();
    pc_gte_vertex_stats_reset();
    pc_gte_mtc2(0, (uint32_t)(uint16_t)vx[0] | ((uint32_t)(uint16_t)vy[0] << 16));
    pc_gte_mtc2(1, (uint32_t)(uint16_t)vz[0]);
    pc_gte_mtc2(2, (uint32_t)(uint16_t)vx[1] | ((uint32_t)(uint16_t)vy[1] << 16));
    pc_gte_mtc2(3, (uint32_t)(uint16_t)vz[1]);
    pc_gte_mtc2(4, (uint32_t)(uint16_t)vx[2] | ((uint32_t)(uint16_t)vy[2] << 16));
    pc_gte_mtc2(5, (uint32_t)(uint16_t)vz[2]);
    pc_gte_cmd(GTE_IMM(0x02, 0x30, 1, 0, 0, 0, 0));
    pc_gte_swc2(12, &words[0]);
    pc_gte_swc2(13, &words[1]);
    pc_gte_swc2(14, &words[2]);
    for (i = 0; i < 3; i++) {
        n = (int64_t)pc_gte_divide(0x100u, (uint32_t)vz[i], &ovf);
        exp[i].x = (double)(n * vx[i]) / 65536.0;
        exp[i].y = (double)(n * vy[i]) / 65536.0;
        exp[i].sz = (uint32_t)vz[i];
        exp[i].depth = (double)exp[i].sz / 65535.0;
        CHECK(words[i] == pc_gte_mfc2((uint32_t)(12 + i)));
        CHECK(pc_gte_vertex_lookup_raw(&words[i], &vp));
        CHECK(vp.valid);
        CHECK(fabs(vp.x - exp[i].x) < 1e-9);
        CHECK(fabs(vp.y - exp[i].y) < 1e-9);
        CHECK(vp.sz == exp[i].sz);
        CHECK(fabs(vp.depth - exp[i].depth) < 1e-12);
    }
    CHECK(exp[0].x != floor(exp[0].x) || exp[1].x != floor(exp[1].x) || exp[2].x != floor(exp[2].x));
    CHECK(pc_gte_vertex_lookup_raw(&words[3], &vp) == 0 && !vp.valid);
    pc_gte_vertex_stats(&st);
    CHECK(st.records >= 3 && st.hits == 3 && st.misses == 1);
    CHECK(st.capacity == pc_gte_vertex_capacity() && st.live >= 3);

    /* lookup/jitter/copy never changes GTE outputs or the stored screen-word bytes */
    pc_gte_get_regs(regs_before);
    pc_gte_vertex_set_jitter(0.25, -0.5);
    CHECK(pc_gte_vertex_lookup(&words[0], &vp));
    CHECK(fabs(vp.x - (exp[0].x + 0.25)) < 1e-9 && fabs(vp.y - (exp[0].y - 0.5)) < 1e-9);
    CHECK(pc_gte_vertex_lookup_raw(&words[0], &vp));
    CHECK(fabs(vp.x - exp[0].x) < 1e-9);
    pc_gte_vertex_set_jitter(0.0, 0.0);
    pc_gte_get_regs(regs_after);
    CHECK(memcmp(regs_before, regs_after, sizeof(regs_before)) == 0);
    CHECK(words[0] == pc_gte_mfc2(12));
}

static void test_lifecycle_reset_and_generation(void)
{
    static uint32_t words[4];
    PcGteVertexPos vp;
    PcGteVertexStats st;

    init_identity();
    pc_gte_mtc2(0, 0x00060007u); /* vx = 7, vy = 6 */
    pc_gte_mtc2(1, 0x120u);
    pc_gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0));
    pc_gte_swc2(14, &words[0]);
    CHECK(pc_gte_vertex_lookup_raw(&words[0], &vp));
    /* current generation is visible */
    pc_gte_vertex_begin_frame();
    CHECK(pc_gte_vertex_lookup_raw(&words[0], &vp));       /* previous generation still visible (DrawOTag) */
    pc_gte_vertex_begin_frame();
    CHECK(!pc_gte_vertex_lookup_raw(&words[0], &vp));      /* stale after two frames */
    /* recording again refreshes the address */
    pc_gte_swc2(14, &words[0]);
    CHECK(pc_gte_vertex_lookup_raw(&words[0], &vp));
    pc_gte_vertex_reset();
    CHECK(!pc_gte_vertex_lookup_raw(&words[0], &vp));
    CHECK(!pc_gte_vertex_lookup(&words[0], &vp));
    pc_gte_vertex_stats(&st);
    CHECK(st.resets >= 1 && st.live == 0);
    pc_gte_vertex_stats_reset();
    pc_gte_vertex_stats(&st);
    CHECK(st.records == 0 && st.lookups == 0 && st.hits == 0 && st.misses == 0 && st.live == 0);
}

static void test_copy_derive_and_rounding(void)
{
    static uint32_t src[4], dst[4];
    PcGteVertexPos vp, base;

    init_identity();
    pc_gte_vertex_reset();
    CHECK(pc_gte_vertex_record(&src[0], 10.25, 20.5, 0x4000));
    CHECK(pc_gte_vertex_lookup_raw(&src[0], &base));
    CHECK(base.sz == 0x4000 && fabs(base.depth - (double)0x4000 / 65535.0) < 1e-12);
    CHECK(pc_gte_vertex_copy(&dst[0], &src[0]));
    CHECK(pc_gte_vertex_lookup_raw(&dst[0], &vp));
    CHECK(fabs(vp.x - 10.25) < 1e-9 && fabs(vp.y - 20.5) < 1e-9 && vp.sz == 0x4000);
    CHECK(pc_gte_vertex_copy(&dst[1], &src[1]) == 0); /* source miss */
    CHECK(pc_gte_vertex_record(&src[2], 30.75, 40.25, 0x8000));
    CHECK(pc_gte_vertex_derive2(&dst[2], &src[2], 2.0, &src[0], -1.0, &src[2]));
    CHECK(pc_gte_vertex_lookup_raw(&dst[2], &vp));
    CHECK(fabs(vp.x - (2.0 * 30.75 - 10.25)) < 1e-9);
    CHECK(fabs(vp.y - (2.0 * 40.25 - 20.5)) < 1e-9);
    CHECK(vp.sz == 0x8000);
    CHECK(pc_gte_vertex_derive2(&dst[3], &src[2], 2.0, &src[1], -1.0, &src[2]) == 0);
    pc_gte_vertex_stats(&st_dummy_placeholder);
}
'''

# remove placeholder line we don't want
PROBE = PROBE.replace("    pc_gte_vertex_stats(&st_dummy_placeholder);\n", "")

PROBE += r'''
static void test_manual_override_invalidates_projection(void)
{
    static uint32_t words[2];
    PcGteVertexPos vp;
    PcGteVertexStats st;

    init_identity();
    pc_gte_vertex_reset();
    pc_gte_mtc2(0, 0x00040005u);
    pc_gte_mtc2(1, 0x100u);
    pc_gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0));
    /* overwrite SXY2 by hand, then SWC2: the table must not pair the old projection with the new store */
    pc_gte_mtc2(14, 0x00200030u);
    pc_gte_vertex_stats_reset();
    pc_gte_swc2(14, &words[0]);
    CHECK(!pc_gte_vertex_lookup_raw(&words[0], &vp));
    pc_gte_vertex_stats(&st);
    CHECK(st.records == 0 && st.record_skips == 1);
    /* SXYP moves SXY2 to SXY1 and invalidates the new slot too */
    pc_gte_vertex_reset();
    pc_gte_mtc2(0, 0x00040005u);
    pc_gte_mtc2(1, 0x100u);
    pc_gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0));
    pc_gte_mtc2(15, 0x00080009u);
    pc_gte_swc2(13, &words[1]); /* SXY1 came from the old SXY2 projection? after SXYP it is the old SXY2, valid */
    CHECK(pc_gte_vertex_lookup_raw(&words[1], &vp));
    pc_gte_swc2(14, &words[1]); /* SXY2 is the manual value: invalid */
    /* same address was overwritten by the new projection-less? second store skipped, old entry remains; use fresh */
    {
        static uint32_t w2[1];
        pc_gte_swc2(14, &w2[0]);
        CHECK(!pc_gte_vertex_lookup_raw(&w2[0], &vp));
    }
}

static void test_capacity_and_disable(void)
{
    uint32_t cap = pc_gte_vertex_capacity();
    uint32_t *words = (uint32_t *)malloc((size_t)(cap + 64u) * sizeof(uint32_t));
    PcGteVertexPos vp;
    PcGteVertexStats st;
    uint32_t i;

    CHECK(words != NULL);
    if (words == NULL) return;
    pc_gte_vertex_reset();
    pc_gte_vertex_stats_reset();
    for (i = 0; i < cap + 64u; i++) {
        CHECK(pc_gte_vertex_record(&words[i], (double)(i % 320), (double)(i / 320), i & 0xFFFFu));
    }
    pc_gte_vertex_stats(&st);
    CHECK(st.records == (uint64_t)cap + 64u);
    CHECK(st.live <= cap && st.evictions > 0);
    /* most recent records remain reachable; table capacity is bounded */
    CHECK(pc_gte_vertex_lookup_raw(&words[cap + 63u], &vp));
    /* disabled recording and lookup fall back: bytes still written by SWC2 */
    init_identity();
    pc_gte_vertex_reset();
    pc_gte_vertex_set_enabled(0);
    pc_gte_mtc2(0, 0x00040005u);
    pc_gte_mtc2(1, 0x100u);
    pc_gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0));
    {
        uint32_t w = 0;
        pc_gte_swc2(14, &w);
        CHECK(w == pc_gte_mfc2(14));
        CHECK(!pc_gte_vertex_lookup_raw(&w, &vp));
    }
    pc_gte_vertex_set_enabled(1);
    free(words);
}


static void test_current_project_and_homogeneous(void)
{
    static uint32_t words[4];
    PcGteVertexPos vp, cur, proj, cam;
    uint32_t regs_before[64], regs_after[64];
    PcGteVertexStats st_before, st_after;

    init_identity();
    pc_gte_vertex_reset();
    pc_gte_vertex_stats_reset();
    pc_gte_mtc2(0, 0x00060007u); /* v0: (7, 6), z below */
    pc_gte_mtc2(1, 0x100u);
    pc_gte_mtc2(2, 0x0014000Au); /* v1: (10, 20), z below */
    pc_gte_mtc2(3, 0x200u);
    pc_gte_mtc2(4, 0x00080009u); /* v2: (9, 8), z below */
    pc_gte_mtc2(5, 0x300u);
    pc_gte_cmd(GTE_IMM(0x02, 0x30, 1, 0, 0, 0, 0)); /* RTPT */
    pc_gte_swc2(12, &words[0]);
    pc_gte_swc2(13, &words[1]);
    pc_gte_swc2(14, &words[2]);
    CHECK(pc_gte_vertex_current(0, &cur) && cur.valid);
    CHECK(pc_gte_vertex_lookup_raw(&words[0], &vp));
    CHECK(fabs(cur.x - vp.x) < 1e-9 && fabs(cur.y - vp.y) < 1e-9 && cur.sz == vp.sz);
    CHECK(vp.hw_valid && fabs(vp.hz - (double)0x100 / 65535.0) < 1e-12);
    CHECK(fabs(vp.hx / vp.hz - vp.x) < 0.05); /* homogeneous screen coordinate matches the projected x */
    CHECK(pc_gte_vertex_current(2, &cur) && cur.valid && fabs(cur.hz - (double)0x300 / 65535.0) < 1e-12);
    CHECK(fabs(cur.x - (double)(pc_gte_divide(0x100u, 0x300u, &(int){0}) * 9) / 65536.0) < 1e-9);
    CHECK(!pc_gte_vertex_current(3, &cur) && !cur.valid);

    /* pure projection: same arithmetic, no register/flag/table/stats side effects */
    pc_gte_get_regs(regs_before);
    pc_gte_vertex_stats(&st_before);
    CHECK(pc_gte_vertex_project((int16_t)0x30, (int16_t)-0x20, (int16_t)0x180, &proj));
    CHECK(proj.valid && proj.hw_valid && proj.sz == 0x180 && fabs(proj.depth - 0x180 / 65535.0) < 1e-12);
    CHECK(fabs(proj.hx / proj.hz - proj.x) < 0.05);
    CHECK(pc_gte_vertex_project_camera(0x30, -0x20, 0x180, &cam));
    CHECK(cam.valid && cam.hw_valid && fabs(cam.x - proj.x) < 1e-12 && fabs(cam.hy / cam.hz - proj.y) < 0.05);
    pc_gte_get_regs(regs_after);
    CHECK(memcmp(regs_before, regs_after, sizeof(regs_before)) == 0);
    pc_gte_vertex_stats(&st_after);
    CHECK(st_after.records == st_before.records && st_after.live == st_before.live);

    /* a vertex behind the camera keeps linear/negative homogeneous Z and clamped depth 0 */
    CHECK(pc_gte_vertex_project((int16_t)0x20, (int16_t)0x10, (int16_t)-0xC8, &proj));
    CHECK(proj.valid && proj.hw_valid && proj.sz == 0 && proj.depth == 0.0);
    CHECK(fabs(proj.hz - (-200.0 / 65535.0)) < 1e-12);
    CHECK(proj.hx > 0.0 && proj.hx / proj.hz < 0.0); /* screen ray on the opposite side of the projection */
    CHECK(pc_gte_vertex_project_camera(0x20, 0x10, -200, &cam));
    CHECK(cam.valid && fabs(cam.hz - proj.hz) < 1e-12 && fabs(cam.hx - proj.hx) < 1e-12);
}

int main(void)
{
    test_rtpt_records_and_gte_unchanged();
    test_lifecycle_reset_and_generation();
    test_copy_derive_and_rounding();
    test_manual_override_invalidates_projection();
    test_capacity_and_disable();
    test_current_project_and_homogeneous();
    if (failed) { printf("pc-gte-vertices: FAIL (%d of %d)\n", failed, checks); return 1; }
    printf("pc-gte-vertices: PASS (%d checks)\n", checks);
    return 0;
}
'''


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if CC is None:
        pytest.skip("no host C compiler")
    work = tmp_path_factory.mktemp("pc-gte-vertices")
    src = work / "probe.c"
    src.write_text(PROBE)
    exe = work / "probe"
    cmd = [CC, "-std=gnu17", "-O2", "-DVERSION_PC", "-Wall", "-Wextra", "-Werror",
           "-I", str(ROOT / "src" / "pc" / "gte"), "-I", str(ROOT / "include"),
           str(src), str(GTE_C), "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    return exe


def test_gte_vertex_table_probe(probe):
    p = subprocess.run([str(probe)], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-gte-vertices: PASS" in p.stdout
