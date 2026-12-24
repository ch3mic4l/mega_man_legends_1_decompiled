/* Extra checks for the synthetic GPUSCN02 scenes, using the capture replay. */
#define main vkcmp_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include "classcensus.h"

/* A raw 16-bit triangle samples (1,1) everywhere. Only its +u neighbour
 * carries the high bit. Substitute that whole texel at one interior pixel. */
static int neighbour(void) {
    u32 area = 0xe407ffff, upload[] = {0xa0000000, 0x00010001, 0x00010002, 0x801f001f};
    u32 tri[] = {0x25000000, 0x00100010, 0x0101, 0x00100020, 0x01000101, 0x00200010, 0x0101};
    u16 sample = 0x801f;
    GpuSoftEnv env;
    const Row *row = &rows[0x25];

    gpu_soft_reset();
    gpu_vk_reset();
    memset(rows, 0, sizeof(rows));
    gpu_soft_gp0(&area, 1);
    gpu_vk_gp0(&area, 1);
    gpu_soft_gp0(upload, 4);
    gpu_vk_gp0(upload, 4);
    memcpy(prev, gpu_soft_vram(), sizeof(prev));
    gpu_soft_env(&env);
    gpu_soft_gp0(tri, 7);
    gpu_vk_gp0(tri, 7);
    if (gpu_soft_vram()[18 * VRAM_W + 18] != 0x001f ||
        !gpu_vk_write_vram(18, 18, 1, 1, &sample) || compare(0x25, tri, 7, &env) ||
        row->differ != 1 || row->mask != 1 || row->tested != 1 || row->far ||
        diff_du[0] != 1 || diff_dv[0] != 0 || print_rows()) {
        fprintf(stderr, "Neighbour texel control failed\n");
        return 1;
    }
    puts("Neighbour texel ALLOWED: +1 u, same colour, opposite mask bit PASS");
    return 0;
}

/* Compare an interior 4x4 tile at scale two against the original pixel
 * grid. The reference sees E1 dither only for the opt-in case. */
static int scaled_phase(void) {
    u32 triangle[] = {0x300a0807, 0, 0x0a0807, 24, 0x0a0807, 24u << 16};
    u32 area = 0xe407ffff, mode = 0xe1000200, off = 0xe1000000;
    u16 got[64], ref[16];
    unsigned i;
    int enabled;

    for (enabled = 0; enabled < 2; enabled++) {
        gpu_soft_reset();
        gpu_vk_reset();
        if (enabled) {
            gpu_vk_scaled_dither(1);
        }
        gpu_soft_gp0(&area, 1);
        gpu_vk_gp0(&area, 1);
        gpu_soft_gp0(enabled ? &mode : &off, 1);
        gpu_vk_gp0(&mode, 1);
        gpu_soft_gp0(triangle, 6);
        gpu_vk_gp0(triangle, 6);
        if (!gpu_soft_read_vram(4, 4, 4, 4, ref) || !gpu_vk_read_display(8, 8, 8, 8, got)) {
            fprintf(stderr, "scale 2 dither mismatch (enabled=%d)\n", enabled);
            return 1;
        }
        for (i = 0; i < 64; i++) {
            if (got[i] != ref[(i / 16) * 4 + (i % 8) / 2]) {
                fprintf(stderr, "scale 2 dither pixel %u (enabled=%d)\n", i, enabled);
                return 1;
            }
        }
    }
    puts("Scale 2 dither: default off and original pixel phase PASS");
    return 0;
}

/* The kinds of drawing no scene of the game sends (the class census, tools/pc/vk_classcensus.py, over the 372 release legs and
 * the 31 stages found none: docs/design-2.0/renderer-plan.md, "Scenes for the side-by-side check"), as a made-up list through
 * both renderers. Which kinds a command of the list is of says classcensus_kinds (psx-spx's rules, no code of either renderer);
 * every command's picture is compared by the harness, and here nothing may differ: the list has only flat colours, lines and
 * raw texels at one texel a pixel. Each kind has its own command code in the list, so a control can aim at it: the first
 * command of that code gets one wrong pixel on the Vulkan side (the harness's --wrong-pixel), the read one wrong pixel in the
 * rectangle it reads, and the run must then count a difference. */
#define XY(x, y) (((u32)(y) << 16) | (u32)(x))
#define UNSEEN_READ (NO_CODE + 1u)
enum { UNSEEN_TEX_W = 32, UNSEEN_TEX_H = 32, UNSEEN_READ_W = 128, UNSEEN_READ_H = 40 };

static u32 unseen_count[CC_COUNT];
static u32 unseen_reads, unseen_bad_reads;

static int unseen_send(const u32 *words, u32 count) {
    u32 cmd = words[0] >> 24;
    GpuSoftEnv env;
    u32 kinds, k;

    gpu_soft_env(&env);
    kinds = classcensus_kinds(words[0], cmd >= 0x24 && cmd <= 0x2F && (cmd & 4u) && count > 4 ? words[4] : 0, env.e);
    for (k = 0; k < CC_COUNT; k++) {
        unseen_count[k] += (kinds >> k) & 1u;
    }
    if (play_command(words, count, NULL)) {
        return -1;
    }
    return cmd == 0xA0 ? compare(0xA0, NULL, 0, &env) : 0;
}

/* one run of the list; `wrong`: NO_CODE, a command code or UNSEEN_READ. Returns the differing pixels and wrong read words it
 * counted, or -1 when a renderer failed. */
static long unseen_run(u32 wrong) {
    static u32 tex[3 + UNSEEN_TEX_W * UNSEEN_TEX_H / 2];
    static const u32 setup[] = {0xe3000000, 0xe407ffff, 0xe5000000, 0xe1000101, 0xe2000000, 0xe6000000};
    static const u32 fill[] = {0x02203040, XY(0, 256), XY(320, 240)};
    static const u32 polyline[] = {0x48f08040, XY(10, 266), XY(60, 266), XY(60, 290), XY(20, 280), 0x55555555};
    static const u32 dither_on[] = {0xe1000301}, dither_off[] = {0xe1000101};
    static const u32 dline_a[] = {0x500000ff, XY(10, 300), 0x0000ff00, XY(150, 300)};
    static const u32 dline_b[] = {0x50102030, XY(10, 305), 0x00f0e0d0, XY(100, 330)};
    static const u32 dline_c[] = {0x5800ff00, XY(160, 300), 0x000000ff, XY(210, 304), 0x00ff0000, XY(180, 330), 0x55555555};
    static const u32 window_on[] = {0xe2000421}, window_off[] = {0xe2000000};
    static const u32 wquad[] = {0x2d808080, XY(10, 340), 0x0000, XY(42, 340), 0x01010020, XY(10, 372), 0x2000, XY(42, 372), 0x2020};
    static const u32 wrect[] = {0x65808080, XY(60, 340), 0x0404, XY(40, 24)};
    static const u32 semi3_on[] = {0xe1000161}, semi3_off[] = {0xe1000101};
    static const u32 srect[] = {0x62808080, XY(10, 390), XY(30, 20)};
    static const u32 stri[] = {0x22ff4020, XY(50, 390), XY(90, 390), XY(50, 420)};
    static const u32 squad[] = {0x2f808080, XY(100, 390), 0x0000, XY(132, 390), 0x01610020, XY(100, 422), 0x2000, XY(132, 422), 0x2020};
    static const u32 sline[] = {0x42c0c0c0, XY(140, 390), XY(170, 410)};
    static const u32 mask_set[] = {0xe6000001}, mask_check[] = {0xe6000002}, mask_both[] = {0xe6000003}, mask_off[] = {0xe6000000};
    static const u32 mrect[] = {0x60a0b0c0, XY(10, 430), XY(40, 20)};
    static const u32 mtri[] = {0x20304050, XY(60, 430), XY(90, 430), XY(60, 450)};
    static const u32 mup[] = {0xa0000000, XY(100, 430), XY(4, 2), 0x7fff001f, 0x03e07c00, 0x0001001f, 0x7c1f03ff};
    static const u32 mcopy[] = {0x80000000, XY(10, 430), XY(120, 430), XY(20, 10)};
    static const u32 cquad[] = {0x28ffffff, XY(0, 425), XY(150, 425), XY(0, 455), XY(150, 455)};
    static const u32 ccopy[] = {0x80000000, XY(0, 300), XY(20, 432), XY(60, 12)};
    static const u32 cup[] = {0xa0000000, XY(98, 428), XY(4, 2), 0x00ff7c00, 0x001f03e0, 0x7fff0001, 0x56781234};
    static const u32 brect[] = {0x60c0b0a0, XY(30, 440), XY(100, 12)};
    static const u32 rd[] = {0xc0000000, XY(0, 420), XY(UNSEEN_READ_W, UNSEEN_READ_H)};
    static const struct { const u32 *w; u32 n; } list[] = {
        {setup, 1}, {setup + 1, 1}, {setup + 2, 1}, {setup + 3, 1}, {setup + 4, 1}, {setup + 5, 1}, {tex, 3 + UNSEEN_TEX_W * UNSEEN_TEX_H / 2},
        {fill, 3}, {polyline, 6},
        {dither_on, 1}, {dline_a, 4}, {dline_b, 4}, {dline_c, 7}, {dither_off, 1},
        {window_on, 1}, {wquad, 9}, {wrect, 4}, {window_off, 1},
        {semi3_on, 1}, {srect, 3}, {stri, 4}, {squad, 9}, {sline, 3}, {semi3_off, 1},
        {mask_set, 1}, {mrect, 3}, {mtri, 4}, {mup, 7}, {mcopy, 4},
        {mask_check, 1}, {cquad, 5}, {ccopy, 4}, {cup, 7},
        {mask_both, 1}, {brect, 3}, {mask_off, 1}};
    uint64_t differ = 0;
    u32 i;

    tex[0] = 0xa0000000;
    tex[1] = XY(64, 0);
    tex[2] = XY(UNSEEN_TEX_W, UNSEEN_TEX_H);
    for (i = 0; i < UNSEEN_TEX_W * UNSEEN_TEX_H / 2; i++) {       /* no texel 0 (a textured primitive leaves that one out); every third with bit 15 */
        u32 a = ((2 * i * 37u + 5u) & 0x7fffu) | 1u, b = (((2 * i + 1) * 37u + 5u) & 0x7fffu) | 1u;

        tex[3 + i] = (a | (i % 3 == 0 ? 0x8000u : 0u)) | ((b | (i % 3 == 1 ? 0x8000u : 0u)) << 16);
    }
    gpu_soft_reset();
    gpu_vk_reset();
    memset(rows, 0, sizeof(rows));
    memset(prev, 0, sizeof(prev));
    memset(unseen_count, 0, sizeof(unseen_count));
    unseen_reads = unseen_bad_reads = 0;
    wrong_code = wrong == UNSEEN_READ ? NO_CODE : wrong;
    wrong_done = 0;
    for (i = 0; i < sizeof(list) / sizeof(list[0]); i++) {
        if (unseen_send(list[i].w, list[i].n)) {
            wrong_code = NO_CODE;
            return -1;
        }
    }
    wrong_code = NO_CODE;
    if (wrong == UNSEEN_READ) {
        u16 bad = gpu_soft_vram()[(420 + 7) * VRAM_W + 5] ^ 1u;

        if (!gpu_vk_write_vram(5, 420 + 7, 1, 1, &bad)) {
            return -1;
        }
    }
    if (unseen_send(rd, 3)) {
        return -1;
    }
    for (i = 0; i < UNSEEN_READ_W * UNSEEN_READ_H / 2; i++) {
        u32 ref = gpu_soft_gpuread(), got = gpu_vk_gpuread();
        const u16 *px = gpu_soft_vram() + (420 + (2 * i) / UNSEEN_READ_W) * VRAM_W + (2 * i) % UNSEEN_READ_W;

        unseen_reads++;
        unseen_bad_reads += ref != got || (wrong != UNSEEN_READ && ref != ((u32)px[0] | ((u32)px[1] << 16)));
    }
    for (i = 0; i < 256; i++) {
        differ += rows[i].differ;
    }
    return gpu_vk_error() ? -1 : (long)(differ + unseen_bad_reads);
}

static int unseen(void) {
    static const struct { int kind; u32 code; } kinds[] = {
        {CC_POLYLINE, 0x48}, {CC_DITHER_LINE, 0x50}, {CC_WINDOW_POLYGON, 0x2d}, {CC_WINDOW_RECTANGLE, 0x65}, {CC_SEMI_3, 0x62},
        {CC_MASK_SET, 0x60}, {CC_MASK_CHECK, 0x28}, {CC_READ, UNSEEN_READ}};
    u32 counts[CC_COUNT], i;
    long clean = unseen_run(NO_CODE);
    int bad = 0;

    memcpy(counts, unseen_count, sizeof(counts));
    if (clean != 0 || unseen_reads != UNSEEN_READ_W * UNSEEN_READ_H / 2) {
        fprintf(stderr, "Unseen kinds: the made-up list differs: %ld pixels or read words (%u of %u read words wrong)\n", clean,
                (unsigned)unseen_bad_reads, (unsigned)unseen_reads);
        (void)print_rows();
        return 1;
    }
    for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        long control;

        if (counts[kinds[i].kind] == 0) {
            fprintf(stderr, "Unseen kinds: the made-up list holds no command of the kind %s\n", classcensus_name(kinds[i].kind));
            bad = 1;
            continue;
        }
        control = unseen_run(kinds[i].code);
        if (control <= 0 || (kinds[i].code != UNSEEN_READ && (!wrong_done || rows[kinds[i].code].differ == 0)) ||
            (kinds[i].code == UNSEEN_READ && unseen_bad_reads == 0)) {
            fprintf(stderr, "Unseen kinds: control of %s: one wrong pixel was not counted (%ld)\n", classcensus_name(kinds[i].kind), control);
            bad = 1;
            continue;
        }
        printf("Unseen kind %s: %u commands of the made-up list, nothing differs; control (one wrong pixel): %ld counted PASS\n",
               classcensus_name(kinds[i].kind), (unsigned)counts[kinds[i].kind], control);
    }
    return bad;
}

int main(int argc, char **argv) {
    SweepChecks checks = {0};
    u32 scenes;
    size_t size = 0;
    u8 *data;
    char err[512];
    int rc;

    if (argc != 2 || !(data = read_file(argv[1], &size))) {
        return 2;
    }
    if (gpu_vk_init(1, NULL, err, sizeof(err))) {
        fprintf(stderr, "%s\n", err);
        free(data);
        return 3;
    }
    rc = play_image(data, size, &scenes, &checks);
    free(data);
    if (rc) {
        fprintf(stderr, "scene %u: %s\n", scene_no, gpu_vk_error() ? gpu_vk_error() : "invalid sweep or failed readback");
    } else {
        printf("V1-V6: %u scenes, %u unsupported commands, %u GPUREAD words, %u wrong\n", scenes, checks.skipped, checks.reads, checks.bad_reads);
        printf("Texture window: %u commands, %u mismatches\n", checks.windows, checks.bad_windows);
        rc = checks.skipped || !checks.reads || checks.bad_reads || !checks.windows || checks.bad_windows || neighbour() || unseen();
    }
    gpu_vk_shutdown();
    if (!rc) {
        if (gpu_vk_init(2, NULL, err, sizeof(err))) {
            fprintf(stderr, "%s\n", err);
            return 3;
        }
        rc = scaled_phase();
        gpu_vk_shutdown();
    }
    return rc;
}
