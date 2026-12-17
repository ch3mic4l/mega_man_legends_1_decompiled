"""Renderer-neutral GPU front end (src/pc/gpu/gpu_front.{c,h}) without SDL/Metal/game data: GP0 command decode,
GP0/GP1 state parity with gpu_soft, VRAM scale clamping, renderer option selection and the backend router."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "gpu_front.h"
#include "gpu_soft.h"
#include <stdio.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void step_ok(GpuFrontXfer *x, const u32 *w, u32 n, GpuFrontGp0Kind kind, u32 used) {
    GpuFrontStep s;
    u32 got = gpu_front_step_gp0(x, w, n, &s);
    if (!(got == used && s.kind == kind && s.nwords == used))
        fprintf(stderr, "  step got=%u kind=%d nwords=%u want used=%u kind=%d\n", got, (int)s.kind, s.nwords, used, (int)kind);
    CHECK(got == used && s.kind == kind && s.nwords == used);
}

static void test_decode(void) {
    GpuFrontXfer x;
    GpuFrontStep s;
    memset(&x, 0, sizeof(x));
    step_ok(&x, (const u32[]){0}, 1, GPU_FRONT_GP0_NOP, 1);
    step_ok(&x, (const u32[]){0x03000000u}, 1, GPU_FRONT_GP0_UNKNOWN, 1);
    step_ok(&x, (const u32[]){0x1F000000u}, 1, GPU_FRONT_GP0_IRQ, 1);
    step_ok(&x, (const u32[]){0x02000000u, 0x10u, 0x20u}, 3, GPU_FRONT_GP0_FILL, 3);
    step_ok(&x, (const u32[]){0x20000000u, 1, 2, 3}, 4, GPU_FRONT_GP0_POLYGON, 4);
    step_ok(&x, (const u32[]){0x28000000u, 1, 2, 3, 4}, 5, GPU_FRONT_GP0_POLYGON, 5);
    step_ok(&x, (const u32[]){0x30000000u, 1, 2, 3, 4, 5}, 6, GPU_FRONT_GP0_POLYGON, 6);
    step_ok(&x, (const u32[]){0x24000000u, 1, 2, 3, 4, 5, 6, 7}, 7, GPU_FRONT_GP0_POLYGON, 7);
    step_ok(&x, (const u32[]){0x2C000000u, 1,2,3,4,5,6,7,8,9}, 9, GPU_FRONT_GP0_POLYGON, 9);
    {
        const u32 q[] = {0x3C000000u, 1,2,3,4,5,6,7,8,9,10,11,12};
        step_ok(&x, q, 12, GPU_FRONT_GP0_POLYGON, 12);
    }
    step_ok(&x, (const u32[]){0x40000000u, 1, 2}, 3, GPU_FRONT_GP0_LINE, 3);
    step_ok(&x, (const u32[]){0x50000000u, 1, 2, 3, 4}, 4, GPU_FRONT_GP0_LINE, 4);
    step_ok(&x, (const u32[]){0x48000000u, 1, 2, 0x50005000u}, 4, GPU_FRONT_GP0_POLYLINE, 4);
    step_ok(&x, (const u32[]){0x58000000u, 1, 2, 3, 0x50005000u}, 5, GPU_FRONT_GP0_POLYLINE, 5);
    /* a polyline without its terminator is an overrun consuming the call */
    CHECK(gpu_front_step_gp0(&x, (const u32[]){0x48000000u, 1, 2}, 3, &s) == 3 && s.kind == GPU_FRONT_GP0_OVERRUN);
    step_ok(&x, (const u32[]){0x60000000u, 1, 2}, 3, GPU_FRONT_GP0_RECT, 3);
    step_ok(&x, (const u32[]){0x64000000u, 1, 2, 3}, 4, GPU_FRONT_GP0_RECT, 4);
    step_ok(&x, (const u32[]){0x68000000u, 1}, 2, GPU_FRONT_GP0_RECT, 2);
    step_ok(&x, (const u32[]){0x80000000u, 1, 2, 3}, 4, GPU_FRONT_GP0_COPY, 4);
    step_ok(&x, (const u32[]){0xE1000000u}, 1, GPU_FRONT_GP0_ENV, 1);
    step_ok(&x, (const u32[]){0xFF000000u}, 1, GPU_FRONT_GP0_UNKNOWN, 1);

    /* fill masking mirrors gpu_soft: x rounded down to 16, width rounded up to 16 */
    CHECK(gpu_front_step_gp0(&x, (const u32[]){0x02000000u, 0x001F001Fu, (10u<<16)|2u}, 3, &s) == 3);
    CHECK(s.x == 0x10 && s.y == 0x1F && s.w == 16 && s.h == 10);

    /* upload header, then data across calls (odd pixel count leaves the upper half of the last word unused) */
    CHECK(gpu_front_step_gp0(&x, (const u32[]){0xA0000000u, (5u<<16)|7u, (3u<<16)|2u}, 3, &s) == 3);
    CHECK(s.kind == GPU_FRONT_GP0_UPLOAD && s.x == 7 && s.y == 5 && s.w == 2 && s.h == 3 && s.pending_after);
    step_ok(&x, (const u32[]){0x11111111u}, 1, GPU_FRONT_GP0_UPLOAD_DATA, 1);
    step_ok(&x, (const u32[]){0x22222222u, 0x33333333u}, 2, GPU_FRONT_GP0_UPLOAD_DATA, 2);
    CHECK(!x.wr_active);
    /* a 0 size word means the maximum, as gpu_soft's copy_w/copy_h */
    CHECK(gpu_front_step_gp0(&x, (const u32[]){0xC0000000u, 0, 0}, 3, &s) == 3);
    CHECK(s.w == 1024 && s.h == 512);

    /* overrun: a polygon cut short is reported and the rest of the call skipped */
    CHECK(gpu_front_step_gp0(&x, (const u32[]){0x20000000u, 1, 2}, 3, &s) == 3 && s.kind == GPU_FRONT_GP0_OVERRUN);
}

static void test_state_parity(void) {
    GpuFrontState fs;
    GpuSoftEnv env;
    GpuSoftDisplay d;
    static const u32 stream[] = {
        0xE1000000u | 0x1A5u,      /* draw mode: page, abr, tpf */
        0xE2000000u | 0x12345u,    /* texture window */
        0xE3000000u | 0x14u | (0x12u << 10),
        0xE4000000u | 0x3FFu | (0x1FFu << 10),
        0xE5000000u | 0x7FDu | (2u << 11),
        0xE6000000u | 3u,
    };
    static const u32 gp1s[] = {
        0x08000021u,               /* 320x240 interlaced */
        0x05000000u | 8u | (256u << 10),
        0x06000000u | 0x260u | (0xC60u << 12),
        0x07000000u | 0x10u | (0x100u << 10),
        0x03000000u,               /* display on */
        0x04000002u,
    };
    u32 e[6];
    int i;
    gpu_soft_reset();
    gpu_front_state_init(&fs);
    for (i = 0; i < (int)(sizeof(stream) / sizeof(stream[0])); i++) {
        GpuFrontXfer x;
        GpuFrontStep s;
        memset(&x, 0, sizeof(x));
        CHECK(gpu_front_step_gp0(&x, &stream[i], 1, &s) == 1 && s.kind == GPU_FRONT_GP0_ENV);
        CHECK(gpu_front_state_gp0_env(&fs, stream[i]) == 1);
    }
    for (i = 0; i < (int)(sizeof(gp1s) / sizeof(gp1s[0])); i++) {
        gpu_front_state_gp1(&fs, gp1s[i]);
    }
    gpu_soft_gp0(stream, (u32)(sizeof(stream) / sizeof(stream[0])));
    for (i = 0; i < (int)(sizeof(gp1s) / sizeof(gp1s[0])); i++) gpu_soft_gp1(gp1s[i]);
    gpu_soft_env(&env);
    gpu_front_state_env_words(&fs, e);
    CHECK(memcmp(e, env.e, sizeof(e)) == 0);
    gpu_soft_display(&d);
    CHECK(fs.start_x == d.start_x && fs.start_y == d.start_y && fs.mode == d.mode && fs.display_off == d.display_off);
    CHECK(fs.hrange_x1 == d.hrange_x1 && fs.hrange_x2 == d.hrange_x2 && fs.vrange_y1 == d.vrange_y1 &&
          fs.vrange_y2 == d.vrange_y2 && fs.dma_dir == d.dma_dir && fs.irq == d.irq);
    CHECK(gpu_front_state_status(&fs) == gpu_soft_status());

    /* a textured polygon's tpage attribute updates only bits 0-8 and 11 of E1h */
    gpu_front_state_init(&fs);
    gpu_front_state_gp0_env(&fs, 0xE1000000u | 0x3000u);
    gpu_front_state_polygon_tpage(&fs, 0xE5Fu);
    CHECK((fs.draw_mode & 0x9FFu) == (0xE5Fu & 0x9FFu) && (fs.draw_mode & 0x3000u) == 0x3000u);

    /* GP1(00h) reset state, GP1(10h) info latch */
    gpu_front_state_gp1(&fs, 0x00000000u);
    CHECK(fs.display_off == 1 && fs.mode == 0 && fs.hrange_x1 == 0x200 && fs.vrange_y2 == 0x100);
    gpu_front_state_gp1(&fs, 0x10000007u);
    CHECK(fs.gpuread == 2);
}

static void test_scale(void) {
    char why[64];
    CHECK(gpu_front_scale_clamp(0, 16384, 0, 8, why, sizeof(why)) == 1);
    CHECK(gpu_front_scale_clamp(9, 16384, 0, 8, why, sizeof(why)) == 8);
    CHECK(gpu_front_scale_clamp(4, 16384, 0, 8, why, sizeof(why)) == 4);
    CHECK(gpu_front_scale_clamp(8, 16384, 0, 8, why, sizeof(why)) == 8);
    CHECK(gpu_front_scale_clamp(4, 2048, 0, 8, why, sizeof(why)) == 2 && strstr(why, "texture") != NULL);
    CHECK(gpu_front_scale_w(3) == 3072 && gpu_front_scale_h(3) == 1536);
    CHECK(gpu_front_scale_bytes(2, 8) == 1024ull * 512ull * 4ull * 8ull);
    /* 1024*512*8 = 4 MiB at N=1, 16 MiB at N=2 */
    CHECK(gpu_front_scale_clamp(4, 0, 16ull * 1024 * 1024, 8, why, sizeof(why)) == 2 && strstr(why, "memory") != NULL);
    CHECK(gpu_front_scale_clamp(4, 0, 15ull * 1024 * 1024, 8, why, sizeof(why)) == 1);
    /* minimum is always 1 even when the budget is tiny */
    CHECK(gpu_front_scale_clamp(8, 1024, 1, 8, why, sizeof(why)) == 1);
}

static void test_option(void) {
    PcGpuRendererKind k = PC_GPU_RENDERER_METAL;
    CHECK(pc_gpu_renderer_parse("soft", &k) == 0 && k == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_parse("auto", &k) == 0 && k == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_parse("default", &k) == 0 && k == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_parse("metal", &k) == 0 && k == PC_GPU_RENDERER_METAL);
    CHECK(pc_gpu_renderer_parse("", &k) != 0 && pc_gpu_renderer_parse(NULL, &k) != 0 && pc_gpu_renderer_parse("vulkan", &k) != 0);
    CHECK(strcmp(pc_gpu_renderer_name(PC_GPU_RENDERER_SOFT), "soft") == 0);
    CHECK(strcmp(pc_gpu_renderer_name(PC_GPU_RENDERER_METAL), "metal") == 0);
    /* option off by default; CLI overrides config; unknown falls back to soft */
    CHECK(pc_gpu_renderer_select(NULL, NULL) == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_select("metal", NULL) == PC_GPU_RENDERER_METAL);
    CHECK(pc_gpu_renderer_select("metal", "soft") == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_select("soft", "metal") == PC_GPU_RENDERER_METAL);
    CHECK(pc_gpu_renderer_select("bogus", NULL) == PC_GPU_RENDERER_SOFT);
    CHECK(pc_gpu_renderer_supported(PC_GPU_RENDERER_SOFT));
#ifdef __APPLE__
    CHECK(pc_gpu_renderer_supported(PC_GPU_RENDERER_METAL));
#else
    CHECK(!pc_gpu_renderer_supported(PC_GPU_RENDERER_METAL));
#endif
}

static int b_resets, b_gp0s, b_gp1s, b_ot_ends;
static u32 b_words;
static void cb_reset(void *u) { (void)u; b_resets++; }
static void cb_gp0(const u32 *w, u32 n, void *u) { (void)w; (void)u; b_gp0s++; b_words += n; }
static void cb_gp1(u32 w, void *u) { (void)w; (void)u; b_gp1s++; }
static void cb_ot_end(void *u) { (void)u; b_ot_ends++; }

static void test_router(void) {
    GpuFrontBackend b = {cb_reset, cb_gp0, cb_gp1, cb_ot_end};
    const u32 fill[] = {0x02FF0000u, 0, 0x01000200u};

    gpu_front_set_backend(NULL, NULL);
    gpu_front_reset();
    CHECK(!gpu_front_backend_active());
    gpu_front_gp1(0x03000000u);
    CHECK(gpu_front_status() & (1u << 23) ? 0 : 1);   /* display on clears bit 23 */
    CHECK(gpu_front_gp0(fill, 3) == 1);
    CHECK(gpu_soft_vram()[0] == 0x7C00 && gpu_soft_vram()[16] == 0x7C00);

    b_resets = b_gp0s = b_gp1s = b_ot_ends = 0; b_words = 0;
    gpu_front_set_backend(&b, NULL);
    CHECK(gpu_front_backend_active());
    gpu_front_reset();
    CHECK(b_resets == 1);
    gpu_front_ot_end();
    CHECK(b_ot_ends == 1);
    gpu_front_gp1(0x03000001u);
    CHECK(b_gp1s == 1 && (gpu_soft_status() & (1u << 23)) != 0);
    gpu_front_gp0(fill, 3);
    CHECK(b_gp0s == 1 && b_words == 3);
    /* the software GPU shadow also received the fill */
    CHECK(gpu_soft_vram()[0] == 0x7C00);
    gpu_front_set_backend(NULL, NULL);
    CHECK(!gpu_front_backend_active());
    gpu_front_gp0(fill, 3);
    CHECK(b_gp0s == 1);
}

int main(void) {
    test_decode();
    test_state_parity();
    test_scale();
    test_option();
    test_router();
    if (failed) { printf("pc-gpu-front: FAIL (%d of %d)\n", failed, checks); return 1; }
    printf("pc-gpu-front: PASS (%d checks)\n", checks);
    return 0;
}
'''


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if CC is None:
        pytest.skip("no host C compiler")
    work = tmp_path_factory.mktemp("pc-gpu-front")
    src = work / "probe.c"
    src.write_text(PROBE)
    exe = work / "probe"
    # Linker script free (Mach-O and ELF alike): provide the walker's arena/fatal symbols in the probe's stub object.
    stubs = work / "stubs.c"
    stubs.write_text(
        'unsigned char g_arena[4];\nunsigned char g_arena_end[4];\n'
        'void ps1_fatal(const char *fmt, ...) { (void)fmt; __builtin_trap(); }\n')
    cmd = [CC, "-std=gnu17", "-O2", "-DVERSION_PC", "-funsigned-char", "-Wall", "-Wextra", "-Werror",
           "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", str(src), str(stubs),
           str(ROOT / "src/pc/gpu/gpu_front.c"), str(ROOT / "src/pc/gpu/flicker.c"),
           str(ROOT / "src/pc/gpu/gpu_soft.c"), str(ROOT / "src/pc/gpu/gpu_classic.c"), "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    return exe


def test_gpu_front_probe(probe):
    p = subprocess.run([str(probe)], cwd=ROOT, capture_output=True, text=True, timeout=30)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-gpu-front: PASS" in p.stdout


def test_config_gpu_renderer_and_scale(tmp_path):
    """The player config keys are opt-in: defaults soft/0, metal and 1..8 accepted, invalid values fall back."""
    if CC is None:
        pytest.skip("no host C compiler")
    src = tmp_path / "config_probe.c"
    src.write_text(r'''
#include "user_config.h"
#include <stdio.h>
#include <string.h>
int pc_user_renderer_available(const char *name) {
    return name != NULL && (strcmp(name, "auto") == 0 || strcmp(name, "software") == 0);
}
static int parse(PcUserConfig *c, const char *text) {
    FILE *f = tmpfile();
    int r;
    fputs(text, f); rewind(f);
    r = pc_user_config_parse(f, NULL, c);
    fclose(f);
    return r;
}
int main(void) {
    PcUserConfig c;
    pc_user_config_init(&c);
    if (strcmp(c.gpu_renderer, "soft") != 0 || c.gpu_scale != 0 || strcmp(c.fix_flicker, "off") != 0) return 1;
    if (parse(&c, "[display]\ngpu_renderer=metal\ngpu_scale=8\n") != 0) return 2;
    if (strcmp(c.gpu_renderer, "metal") != 0 || c.gpu_scale != 8) return 3;
    if (parse(&c, "[display]\ngpu_renderer=bogus\ngpu_scale=9\n") != 0) return 4;
    if (strcmp(c.gpu_renderer, "soft") != 0 || c.gpu_scale != 0) return 5;
    if (parse(&c, "[display]\nfix_flicker=on\n") != 0) return 6;
    if (strcmp(c.fix_flicker, "on") != 0) return 7;
    if (parse(&c, "[display]\nfix_flicker=f1\n") != 0) return 8;
    if (strcmp(c.fix_flicker, "f1") != 0) return 9;
    if (parse(&c, "[display]\nfix_flicker=f2\n") != 0) return 10;
    if (strcmp(c.fix_flicker, "f2") != 0) return 11;
    if (parse(&c, "[display]\nfix_flicker=bogus\n") != 0) return 12;
    if (strcmp(c.fix_flicker, "off") != 0) return 13;
    puts("config gpu: PASS");
    return 0;
}
''')
    exe = tmp_path / "config_probe"
    cmd = [CC, "-std=gnu17", "-DVERSION_PC", "-funsigned-char", "-Wall", "-Wextra", "-Werror",
           "-Iinclude", "-Isrc/pc/game", str(src), str(ROOT / "src/pc/game/user_config.c"),
           str(ROOT / "src/pc/game/user_paths.c"), "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr + " ".join(cmd)
    p = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "config gpu: PASS" in p.stdout
