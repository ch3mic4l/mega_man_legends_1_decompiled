/* Included only in a disposable MJS build, at the end of gpu_vk.c (tools/pc/reactive_play.sh); the same file serves BASE's
 * build. Once a pass, at the pass boundary:
 *   `R pass x y w h depth24 blank ram colour allocated draws`     hashes of the RAM and of the display area's colour, the
 *                                      renderer's own memory and every vkCmdDraw so far
 * and with MML_VK_REACTIVE=1 (REACTIVE_TIP), after asking for the masks as a presenter would, with the table RV_TABLE:
 *   `M pass stage fresh c0..c6 semi moved lost_moved known_marked low_reactive low_transparency us`
 *                                      pixels by class; under a semi-transparent fragment; of those the ones whose colour changed;
 *                                      the same of classes 2..6 but none under a fragment; known pixels the mask names; the
 *                                      smallest mask value (0..255) on a pixel without a vector; the call's time
 * RV_DUMP=FIRST-LAST with RV_FILE: those passes' pictures, for tools/pc/reactive_upscale.cpp `replay`.
 * RV_JITTER=1 (REACTIVE_TIP): the sample point moves as it will under a temporal upscaler: at every pass boundary the next
 * picture is begun with upscale_begin (src/pc/features/upscale/jitter.h). The picture in the display area at pass P was drawn
 * after the boundary of pass P-2 (the game shows a picture one pass after drawing it), so it belongs to what was begun there:
 *   `J pass begun x y reset cuts`      begun: 1 when the picture begun two boundaries ago went to this display area and the
 *                                      one begun at the last boundary did not; x y: its sample point's shift in drawn pixels
 * A dumped pass whose picture is not `begun` ends the run (abort): its shift would be a guess.
 * RV_JUMP=1 (REACTIVE_TIP): `jump pass action height` on the passes 5700..6120, the player's record as the game keeps it
 * (tools/pc/reactive_play.py, the jump of the group `weapons`). */
#include "display.h"
#include "runtime.h"
#include <stdint.h>
#include <time.h>
#ifdef REACTIVE_TIP
#include "../src/pc/features/upscale/game_view.h"
#include "plwork.h"

typedef struct { int begun, x, y, cuts; UpscaleFrame frame; } RvPicture;
static RvPicture rv_pictures[2];        /* begun at the last boundary, and at the one before */

static void rv_begin(u32 n) {
    extern GameDB Display_buffers[];
    static UpscaleSequence sequence;
    RECT clip = Display_buffers[g_scratch[0] & 1].draw.clip;    /* where the picture after this boundary is drawn */
    u32 w = n*(u32)clip.w, h = n*(u32)clip.h;
    UpscaleView view = upscale_game_view((UpscaleSize){w, h, 2*w, 2*h}, 0);

    rv_pictures[1] = rv_pictures[0];
    rv_pictures[0] = (RvPicture){0, clip.x, clip.y, 0, {0}};
    rv_pictures[0].cuts = upscale_begin(&sequence, &view, &rv_pictures[0].frame);
    rv_pictures[0].begun = rv_pictures[0].cuts >= 0;
}
#endif

static uint64_t rv_hash(const void *data, size_t bytes) {
    const u8 *p = data;
    uint64_t h = 14695981039346656037ull, word;
    for (; bytes >= 8; bytes -= 8, p += 8) {
        memcpy(&word, p, 8);
        h = (h ^ word) * 1099511628211ull;
        h ^= h >> 29;
    }
    while (bytes--) h = (h ^ *p++) * 1099511628211ull;
    return h;
}

static FILE *rv_file(u32 pass, u32 w, u32 h) {
    static FILE *file;
    const char *range = getenv("RV_DUMP");
    unsigned first, last, head[3] = {pass, w, h};
    if (!range) return NULL;
    if (sscanf(range, "%u-%u", &first, &last) != 2) abort();
    if (pass < first || pass > last) return NULL;
    if (!file && !(file = fopen(getenv("RV_FILE"), "wb"))) abort();
    if (fwrite(head, sizeof head, 1, file) != 1) abort();
    return file;
}

static void rv_pass(u32 pass) {
    static u16 colour[640*480*16];
    PcDisplayArea a;
    u32 n = gpu_vk_scale(), w, h;
    FILE *file;

    if (g.failed || gpu_vk_device_is_cpu() == (getenv("MML_CARD") != NULL)) abort();
    pc_display_area(&a);
    w = n*a.w*(a.depth24 ? 3u : 2u)/2u;
    h = n*a.h;
    if ((size_t)w*h > sizeof colour/2 || !gpu_vk_read_display(n*a.x, n*a.y, w, h, colour)) abort();
    printf("R %u %u %u %u %u %d %d %016llx %016llx %zu %llu\n", pass, a.x, a.y, a.w, a.h, a.depth24, a.blank,
           (unsigned long long)rv_hash(ps1ram, sizeof ps1ram), (unsigned long long)rv_hash(colour, 2*(size_t)w*h),
           (size_t)g.allocated, rv_draws);
#ifdef REACTIVE_TIP
    if (getenv("RV_JUMP") && pass >= 5700 && pass <= 6120) {        /* the jump of the group `weapons`: his action and height */
        const PL_WORK *p = (const PL_WORK *)Player_work;
        printf("jump %u %u %d\n", pass, p->f09, p->pos.y);
    }
#endif
    file = a.depth24 ? NULL : rv_file(pass, w, h);
    if (file && fwrite(colour, 2, (size_t)w*h, file) != (size_t)w*h) abort();
#ifdef REACTIVE_TIP
    if (g.reactive.cover) {
        extern signed char Game_stage;
        static float v[640*480*4*4], z[640*480*4];
        static u16 before[640*480*4];
        static u8 mask[2][640*480*4];
        static u32 last_pass, last_w, last_h;
        const int moving = getenv("RV_JITTER") != NULL;
        const RvPicture drawn = rv_pictures[1];
        const int begun = drawn.begun && drawn.x == (int)a.x && drawn.y == (int)a.y && !(rv_pictures[0].x == (int)a.x && rv_pictures[0].y == (int)a.y);
        float shift[3] = {0, 0, 0};
        u32 fresh = last_pass != pass-1 || last_w != w || last_h != h || (moving && (!begun || drawn.frame.reset)), count[7] = {0}, semi = 0, moved = 0, lost = 0, marked = 0, low[2] = {255, 255};
        struct timespec from, to;
        VkImage out[2];

        if (a.depth24 || a.blank || !w || !h) {
            printf("M %u none\n", pass);
            last_pass = 0;
            fflush(stdout);
            return;
        }
        if ((size_t)w*h > sizeof before/2) abort();
        if (moving) {
            if (begun) shift[0] = drawn.frame.jitter_x, shift[1] = drawn.frame.jitter_y;
            printf("J %u %d %.6f %.6f %d %d\n", pass, begun, (double)shift[0], (double)shift[1], begun ? drawn.frame.reset : 1, drawn.cuts);
            if (file && !begun) abort();
        }
        shift[2] = (float)fresh;
        clock_gettime(CLOCK_MONOTONIC, &from);
        if (!gpu_vk_reactive(n*a.x, n*a.y, w, h, &vk_reactive_tables[atoi(getenv("RV_TABLE"))], (int)fresh, out)) abort();
        clock_gettime(CLOCK_MONOTONIC, &to);
        if (!gpu_vk_read_velocity(n*a.x, n*a.y, w, h, v) || !gpu_vk_read_reactive(0, mask[0]) || !gpu_vk_read_reactive(1, mask[1])) abort();
        for (size_t i = 0; i < (size_t)w*h; ++i) {
            u32 c = (u32)v[4*i+3];
            int change = 0;
            if (c > 6) abort();
            for (int k = 0; k < 15 && !fresh; k += 5) change = imax(change, abs((colour[i] >> k & 31) - (before[i] >> k & 31)));
            count[c]++;
            if (v[4*i+2] > .02f) semi++, moved += change > 2;
            else if (c > 1) lost += change > 2;
            else if (c == 1) marked += mask[1][i] > 25;
            if (c != 1) for (int k = 0; k < 2; ++k) if (mask[k][i] < low[k]) low[k] = mask[k][i];
        }
        printf("M %u %d %u", pass, Game_stage, fresh);
        for (int c = 0; c < 7; ++c) printf(" %u", count[c]);
        printf(" %u %u %u %u %u %u %.0f\n", semi, moved, lost, marked, low[0], low[1],
               (double)(to.tv_sec-from.tv_sec)*1e6 + (double)(to.tv_nsec-from.tv_nsec)/1e3);
        if (file) {
            if (!gpu_vk_read_depth(n*a.x, n*a.y, w, h, z)) abort();
            if (fwrite(shift, sizeof shift, 1, file) != 1) abort();
            if (fwrite(z, 4, (size_t)w*h, file) != (size_t)w*h || fwrite(v, 16, (size_t)w*h, file) != (size_t)w*h ||
                fwrite(mask[0], 1, (size_t)w*h, file) != (size_t)w*h || fwrite(mask[1], 1, (size_t)w*h, file) != (size_t)w*h) abort();
        }
        memcpy(before, colour, 2*(size_t)w*h);
        last_pass = pass, last_w = w, last_h = h;
    }
#endif
    if (file && fflush(file)) abort();
    fflush(stdout);
}

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    if (!getenv("RV_MODE")) return;
    rv_pass(pass);
#ifdef REACTIVE_TIP
    if (getenv("RV_JITTER") && !g.failed) rv_begin(gpu_vk_scale());   /* after the reads: the next picture's sample point */
#endif
}
