/* Extra checks for the synthetic GPUSCN02 scenes, using the capture replay. */
#define main vkcmp_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main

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
        rc = checks.skipped || !checks.reads || checks.bad_reads || !checks.windows || checks.bad_windows || neighbour();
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
