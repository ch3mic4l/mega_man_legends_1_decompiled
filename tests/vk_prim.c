/* Synthetic GPUSCN02 sweeps, N=1. Reuse the reference harness's polygon
 * coverage, tolerances, per-command repair and verdicts. Its original replay
 * only scores V1-V3 and consumes GPUREAD on the reference side alone. */
#define main vkcmp_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main

static u32 reads, bad_reads, skipped;
static u32 windows, bad_windows;

static int sweep(const u32 *p, u32 left) {
    GpuVkStats stats;

    gpu_soft_reset();
    gpu_vk_reset();
    memset(prev, 0, sizeof(prev));
    while (left) {
        u32 header = *p++, kind = header >> 24, n = header & 0xffffffu, i;

        if (n > --left || kind > KIND_META) {
            return 2;
        }
        if (n && (kind == KIND_GP0_CMD || kind == KIND_GP0_DATA)) {
            GpuSoftEnv env;
            u32 cmd = kind == KIND_GP0_DATA ? 0xa0 : p[0] >> 24;

            gpu_soft_env(&env);
            gpu_soft_gp0(p, n);
            gpu_vk_gp0(p, n);
            if (is_draw(cmd) || (cmd == 0xa0 && !gpu_soft_xfer_pending())) {
                uint64_t before = rows[0][cmd].differ;

                if (compare(cmd, 1, p, n, &env)) {
                    return 3;
                }
                /* The window sweeps use integer UV steps, even for polygons.
                 * Don't let the general texture tolerance hide a bad E2 bit. */
                if ((env.e[1] & 0xfffffu) && (cmd & 4u) &&
                    ((cmd >= 0x20 && cmd < 0x40) || (cmd >= 0x60 && cmd < 0x80))) {
                    windows++;
                    bad_windows += rows[0][cmd].differ != before;
                }
            }
        } else if (kind == KIND_GP1) {
            for (i = 0; i < n; i++) {
                gpu_soft_gp1(p[i]);
                gpu_vk_gp1(p[i]);
            }
        } else if (kind == KIND_READ) {
            for (i = 0; i < n; i++) {
                u32 ref = gpu_soft_gpuread(), got = gpu_vk_gpuread();

                reads++;
                bad_reads += ref != got || ref != p[i];
            }
        }
        p += n;
        left -= n;
    }
    gpu_vk_stats(&stats);
    skipped += stats.skipped;
    return gpu_vk_error() ? 3 : 0;
}

static int sweeps(const u8 *data, size_t size) {
    size_t pos = 12;
    u32 s;

    if (size < pos || memcmp(data, "GPUSCN02", 8)) {
        return 2;
    }
    for (s = 0; s < le32(data + 8); s++) {
        u32 *words, n, i;
        int rc;

        if (size - pos < 2) {
            return 2;
        }
        pos += 2 + data[pos] + 256u * data[pos + 1];
        if (pos > size || size - pos < 8) {
            return 2;
        }
        n = le32(data + pos + 4);
        pos += 8;
        if (n > (size - pos) / 4 || !(words = calloc(n ? n : 1, sizeof(*words)))) {
            return 2;
        }
        for (i = 0; i < n; i++, pos += 4) {
            words[i] = le32(data + pos);
        }
        scene_no = s + 1;
        rc = sweep(words, n);
        free(words);
        if (rc) {
            return rc;
        }
    }
    return pos == size ? 0 : 2;
}

/* Compare an interior 4x4 tile at scale two against the original pixel
 * grid. The reference sees E1 dither only for the opt-in case. */
static int scaled_phase(void) {
    u32 triangle[] = {0x300a0807, 0, 0x0a0807, 24, 0x0a0807, 24u << 16};
    u32 area = 0xe407ffff, mode = 0xe1000200, off = 0xe1000000;
    u16 got[16], ref[16];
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
        if (!gpu_soft_read_vram(4, 4, 4, 4, ref) || !gpu_vk_read_vram(4, 4, 4, 4, got) ||
            memcmp(ref, got, sizeof(ref))) {
            fprintf(stderr, "scale 2 dither mismatch (enabled=%d)\n", enabled);
            return 1;
        }
    }
    puts("Scale 2 dither: default off and original pixel phase PASS");
    return 0;
}

int main(int argc, char **argv) {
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
    show_far = 5;
    rc = sweeps(data, size);
    free(data);
    if (rc) {
        fprintf(stderr, "scene %u: %s\n", scene_no, gpu_vk_error() ? gpu_vk_error() : "invalid sweep or failed readback");
    } else {
        printf("V1-V6: %u scenes, %u unsupported commands, %u GPUREAD words, %u wrong\n", scene_no, skipped, reads, bad_reads);
        printf("Texture window: %u commands, %u mismatches\n", windows, bad_windows);
        rc = print_rows(1) || skipped || !reads || bad_reads || !windows || bad_windows;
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
