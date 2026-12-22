/* Synthetic GPUSCN02 sweeps, N=1. Reuse the reference harness's polygon
 * coverage, tolerances, per-command repair and verdicts. Its original replay
 * only scores V1-V3 and consumes GPUREAD on the reference side alone. */
#define main vkcmp_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main

static u32 reads, bad_reads, skipped;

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
                if (compare(cmd, 1, p, n, &env)) {
                    return 3;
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
        rc = print_rows(1) || skipped || !reads || bad_reads;
    }
    gpu_vk_shutdown();
    return rc;
}
