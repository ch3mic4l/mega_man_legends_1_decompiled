/* The kept frame lists (src/pc/gpu/vk/framelist.c, fed by src/pc/gpu/gpu_select.c; docs/design-2.0/renderer-plan.md, row V10) on
 * synthetic input: no game data, no window. tests/test_pc_framelist.py builds and runs it, one case per run:
 *
 *   soft        (any build) with the original renderer the option keeps nothing and calls nothing of framelist.c, on or off
 *   entries     what an entry holds: the state it met, a textured polygon's own page, the source address of a command that came
 *               through the ordering-table sink, an upload in several calls as one entry; the check's own negative controls (one
 *               wrong pixel in the expected VRAM, the wrong starting VRAM: both are told)
 *   events MODE what the renderer brought beside the game's input: a listener's pixels (over an upload, under a fill, outside a call,
 *               between two pieces of an upload, more than shadow mode has places for) are in the list where the renderer got them,
 *               and no listener hears a list drawn again; none is drawn again under a recorder's hold; a read, a stretch drawn
 *               unseen on the original renderer, a change of renderer in the middle of a frame, the reset
 *   ceiling     a list exactly at the entry ceiling is drawn again; one entry more, or more upload data than the word ceiling,
 *               marks the list not replayable: what it asked for is still counted, nothing is drawn again, the game's VRAM is
 *               what it is without the option, and the next list is whole again
 *   frames MODE FIRST COUNT
 *               MODE shadow (the software GPU's VRAM, drawn again by the software GPU) or vulkan (the Vulkan VRAM, drawn again
 *               by the Vulkan GPU through the switch). COUNT random streams (seeds FIRST...) of every command class, uploads in
 *               pieces, reads, GP1 words, cut into frames by GP1(05h) words, with the events of the plan's "What a frame is":
 *               a flip, a present without a flip (the picture is read), two flips in a row, flips nobody watches, a load (large
 *               uploads), a film (a whole-screen upload per frame), an upload cut by a flip or cancelled, a change to the
 *               original renderer and back, a change to the other mode, a failure of the Vulkan GPU. At every watched flip the
 *               list that ends is drawn again onto the VRAM its frame began on and all 1024 x 512 pixels are compared with the
 *               direct run; the previous list is drawn again a second time, one frame later, onto the VRAM its own frame began
 *               on; in the middle of frames the current list is drawn again as far as it has come.
 *   twin MODE FIRST COUNT
 *               the same streams three times: the option off, on, and on with the check at every flip. After every call the
 *               software GPU's state, the call's answer and the switch's counters, and at the end the VRAM, must be equal: the
 *               option changes nothing. Off: no call of framelist.c at all. The run times are printed. One limit, counted and
 *               printed: the check reads the picture at a flip, and after a failure of the Vulkan GPU the original renderer goes
 *               on from the last picture read; so the run with the check is compared up to a failure met in Vulkan mode, not
 *               beyond (the run with the option on and no check is compared to the end, always).
 *
 * Every list must be replayable in `frames` and `twin` (the streams stay under the ceiling). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "../src/pc/gpu/gpu_classic.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/gpu_soft.h"
#include "../src/pc/gpu/vk/framelist.h"
#include "../src/pc/gpu/vk/vk_backend.h"

#define PIXELS (1024u * 512u)
#define CHECK(c) do { if (!(c)) { printf("framelist: FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | (u32)(rgb))
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_select_gp0(w_, (u32)(sizeof(w_) / sizeof(w_[0]))); } while (0)
#define FLIP(n) gpu_select_gp1(0x05000000u | (((u32)(n) & 1u) * 240u) << 10)

/* The two lists by role, asked for at every use: a flip swaps which storage holds which, so a pointer kept across one names the
 * other list (the first MJS run of this file failed on exactly that, at every stream's first watched flip). */
#define cur framelist_info(0)
#define prev framelist_info(1)

static u16 snap_a[PIXELS], snap_b[PIXELS], snap_c[PIXELS];

static void to_mode(GpuSelectMode mode) {
    static char named[256];
    char why[256] = "";

    if (gpu_select_set_mode(mode, 100000, why, sizeof(why)) != 0) {
        printf("framelist: FAIL: mode %d refused: %s\n", (int)mode, why);
        exit(1);
    }
    CHECK(gpu_select_mode() == mode);
    if (mode != GPU_SELECT_SOFT && strcmp(named, vkback_device()) != 0) {       /* read by run() of the Python test: once, and at a change */
        snprintf(named, sizeof(named), "%s", vkback_device());
        fprintf(stderr, "drawing device: %s\n", named);
    }
}

static void snapshot(u16 *out) {
    memcpy(out, gpu_select_vram(), PIXELS * sizeof(u16));
}

static u32 calls(void) {
    FrameListStats st;

    framelist_stats(&st);
    return st.calls;
}

static void set_env(void) {
    GP0(0xE1000000u | 0x0400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
}

static GpuSelectMode mode_of(const char *name) {
    if (strcmp(name, "shadow") == 0) {
        return GPU_SELECT_SHADOW;
    }
    CHECK(strcmp(name, "vulkan") == 0);
    return GPU_SELECT_VULKAN;
}

/* ---- soft ------------------------------------------------------------------------------------------------------------------- */

static void small_scene(void) {
    FLIP(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(320, 240));
    GP0(CMD(0x20, 0x0000FF), XY(10, 10), XY(120, 30), XY(40, 110));
    GP0(0xA0000000u, XY(640, 0), XY(2, 2), 0x7FFF0001u, 0x12345678u);
    FLIP(1);
    GP0(CMD(0x60, 0x8080FF), XY(200, 150), XY(64, 40));
    FLIP(0);
}

static void case_soft(void) {
    u32 hash, before = calls();

    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && !gpu_select_framelist_on());
    gpu_select_reset();
    small_scene();
    hash = gpu_select_vram_hash();
    CHECK(calls() == before);
    gpu_select_framelist(1, 1);         /* on, with the check: the original renderer keeps nothing all the same */
    CHECK(gpu_select_framelist_on());
    gpu_select_reset();
    small_scene();
    CHECK(gpu_select_vram_hash() == hash);
    CHECK(calls() == before);
    CHECK(framelist_info(0)->state == FRAMELIST_NONE && framelist_info(1)->state == FRAMELIST_NONE);
    CHECK(framelist_replay(0, NULL, NULL, NULL) == -1 && framelist_replay(1, NULL, NULL, NULL) == -1);
    CHECK(gpu_select_framelist_check(0, snap_a, snap_a, NULL, NULL) == -1);
    gpu_select_framelist(0, 0);
    CHECK(!gpu_select_framelist_on());
}

/* ---- entries ---------------------------------------------------------------------------------------------------------------- */

static void case_entries(GpuSelectMode mode) {
    static u32 packet[16];
    static u32 up[3 + 32];
    const FrameListEntry *e;
    const u32 *w;
    FrameListState st;
    GpuPrimSink sink;
    u32 i, x = 9999, y = 9999;

    gpu_select_reset();
    to_mode(mode);
    gpu_select_install();
    gpu_select_framelist(1, 0);
    CHECK(cur->state == FRAMELIST_PARTIAL && cur->entries == 0 && cur->replayable && prev->state == FRAMELIST_NONE);
    set_env();
    FLIP(0);
    CHECK(cur->state == FRAMELIST_WHOLE && cur->flip == 0x05000000u && prev->state == FRAMELIST_PARTIAL && prev->entries == 0);
    snapshot(snap_a);

    /* a fill (a libgpu call), then state words, then a packet of two commands through the ordering-table sink */
    GP0(CMD(0x02, 0x204060), XY(0, 0), XY(320, 240));
    GP0(0xE1000000u | 0x0200u | 0x0005u, 0xE3000000u | 8u | (16u << 10), 0xE4000000u | 300u | (200u << 10));
    GP0(0xE5000000u | 3u | (5u << 11), 0xE6000000u | 1u, 0xE2000000u | 0x0421u);
    packet[0] = CMD(0x24, 0x808080);            /* a textured triangle: its own page 0x108 (x 512, 15-bit) and blend mode 2 */
    packet[1] = XY(20, 20);
    packet[2] = 0x00000000u;
    packet[3] = XY(90, 30);
    packet[4] = (0x0148u << 16) | 0x0010u;
    packet[5] = XY(40, 100);
    packet[6] = 0x00001000u;
    packet[7] = CMD(0x60, 0x112233);            /* and a rectangle behind it in the same packet */
    packet[8] = XY(100, 100);
    packet[9] = XY(8, 8);
    sink = gpu_set_prim_sink(NULL, NULL);
    CHECK(sink != NULL);
    (void)gpu_set_prim_sink(sink, NULL);
    sink(packet, 10, NULL);
    /* an upload whose data comes in three calls: one entry */
    up[0] = 0xA0000000u;
    up[1] = XY(700, 10);
    up[2] = XY(8, 8);
    for (i = 0; i < 32; i++) {
        up[3 + i] = 0x00010001u * (i + 1u);
    }
    (void)gpu_select_gp0(up, 3 + 5);
    (void)gpu_select_gp0(up + 8, 20);
    (void)gpu_select_gp0(up + 28, 7);
    GP0(0x80000000u, XY(0, 0), XY(600, 300), XY(16, 16));
    GP0(0xC0000000u, XY(5, 5), XY(2, 1));
    (void)gpu_select_gpuread();
    GP0(CMD(0x40, 0xFFFFFF), XY(1, 1), XY(50, 60));

    CHECK(cur->entries == 7 && cur->need_entries == 7 && cur->replayable && cur->words == cur->need_words);
    e = framelist_entry(0, 0);
    CHECK(e->kind == FRAMELIST_FILL && e->code == 0x02 && e->count == 3 && e->source == NULL && e->env[0] == (0xE1000000u | 0x0400u));
    e = framelist_entry(0, 1);
    w = framelist_words(0, e);
    CHECK(e->kind == FRAMELIST_DRAW && e->code == 0x24 && e->count == 7 && e->vertices == 3 && e->source == packet);
    CHECK(memcmp(w, packet, 7 * sizeof(u32)) == 0);
    CHECK(e->env[0] == (0xE1000000u | 0x0205u) && e->env[1] == (0xE2000000u | 0x0421u) && e->env[5] == (0xE6000000u | 1u));
    framelist_state(e, w, &st);
    CHECK(st.area_x1 == 8 && st.area_y1 == 16 && st.area_x2 == 300 && st.area_y2 == 200 && st.offset_x == 3 && st.offset_y == 5);
    CHECK(st.window == 0x0421u && st.mask_set == 1 && st.mask_check == 0 && st.dither == 1);
    CHECK(st.page_x == 512 && st.page_y == 0 && st.depth == 2 && st.blend == 2);    /* the polygon's own page and blend mode */
    e = framelist_entry(0, 2);
    w = framelist_words(0, e);
    CHECK(e->kind == FRAMELIST_DRAW && e->code == 0x60 && e->vertices == 1 && e->source == packet + 7 && e->count == 3);
    CHECK(e->env[0] == (0xE1000000u | 0x0348u));         /* the state the polygon left: the rectangle met it */
    framelist_state(e, w, &st);
    CHECK(st.page_x == 512 && st.blend == 2 && st.dither == 1);
    e = framelist_entry(0, 3);
    CHECK(e->kind == FRAMELIST_UPLOAD && e->x == 700 && e->y == 10 && e->w == 8 && e->h == 8 && e->first == 0 && e->pixels == 64);
    CHECK(e->count == 32 && memcmp(framelist_words(0, e), up + 3, 32 * sizeof(u32)) == 0 && e->source == NULL);
    CHECK(framelist_entry(0, 4)->kind == FRAMELIST_COPY && framelist_entry(0, 4)->count == 4);
    CHECK(framelist_entry(0, 5)->kind == FRAMELIST_READ && framelist_entry(0, 5)->count == 3);
    e = framelist_entry(0, 6);
    CHECK(e->kind == FRAMELIST_DRAW && e->code == 0x40 && e->vertices == 2 && framelist_entry(0, 7) == NULL);
    CHECK(framelist_last() == NULL || framelist_last() == e);

    /* drawn again it is the direct run; and the check tells a wrong pixel and a wrong start */
    snapshot(snap_b);
    CHECK(gpu_select_framelist_check(0, snap_a, snap_b, &x, &y) == 0);
    CHECK(cur->entries == 7 && framelist_entry(0, 6) == e);         /* the check kept nothing again */
    memcpy(snap_c, snap_b, sizeof(snap_c));
    snap_c[300u * 1024u + 77u] ^= 0x0400u;
    CHECK(gpu_select_framelist_check(0, snap_a, snap_c, &x, &y) == 1 && x == 77 && y == 300);
    memcpy(snap_c, snap_a, sizeof(snap_c));
    snap_c[400u * 1024u + 900u] ^= 0x0001u;                         /* a pixel no entry writes: a wrong start shows at the end */
    CHECK(gpu_select_framelist_check(0, snap_c, snap_b, &x, &y) == 1 && x == 900 && y == 400);
    snapshot(snap_c);
    CHECK(memcmp(snap_c, snap_b, sizeof(snap_c)) == 0);             /* the VRAM is as before the checks */

    /* the flip: the list is the previous one, unchanged, until the next flip */
    FLIP(1);
    CHECK(prev->state == FRAMELIST_WHOLE && prev->entries == 7 && cur->entries == 0 && cur->number == prev->number + 1);
    GP0(CMD(0x60, 0x445566), XY(10, 200), XY(30, 30));
    CHECK(cur->entries == 1 && gpu_select_framelist_check(1, snap_a, snap_b, NULL, NULL) == 0);
    FLIP(0);
    FLIP(1);                                                        /* two flips in a row: an empty list */
    CHECK(prev->state == FRAMELIST_WHOLE && prev->entries == 0 && cur->entries == 0);
    snapshot(snap_a);
    CHECK(gpu_select_framelist_check(1, snap_a, snap_a, NULL, NULL) == 0);

    /* the original renderer: nothing is kept; back: a partial list */
    to_mode(GPU_SELECT_SOFT);
    CHECK(cur->state == FRAMELIST_NONE && prev->state == FRAMELIST_NONE);
    GP0(CMD(0x60, 0x778899), XY(50, 200), XY(30, 30));
    FLIP(0);
    CHECK(cur->state == FRAMELIST_NONE && gpu_select_framelist_check(0, snap_a, snap_a, NULL, NULL) == -1);
    to_mode(mode);
    CHECK(cur->state == FRAMELIST_PARTIAL && prev->state == FRAMELIST_NONE);
    snapshot(snap_a);
    GP0(CMD(0x60, 0x99AABB), XY(90, 200), XY(30, 30));
    snapshot(snap_b);
    CHECK(cur->entries == 1 && gpu_select_framelist_check(0, snap_a, snap_b, NULL, NULL) == 0);
    gpu_select_framelist(0, 0);
    CHECK(cur->state == FRAMELIST_NONE && prev->state == FRAMELIST_NONE);
    i = calls();
    GP0(CMD(0x60, 0x99AABB), XY(90, 200), XY(30, 30));
    FLIP(0);
    CHECK(calls() == i);
}

/* ---- ceiling ---------------------------------------------------------------------------------------------------------------- */

static u32 big[3 + PIXELS / 2u];

static void whole_upload(u32 seed) {
    u32 i;

    big[0] = 0xA0000000u;
    big[1] = XY(0, 0);
    big[2] = XY(1024, 512);
    for (i = 0; i < PIXELS / 2u; i++) {
        big[3 + i] = (i * 2654435761u + seed) & 0x7FFF7FFFu;
    }
    (void)gpu_select_gp0(big, 3 + PIXELS / 2u);
}

/* whole-VRAM uploads in one frame that pass the word ceiling (the last of them does) */
#define LOAD_UPLOADS (FRAMELIST_MAX_WORDS / (PIXELS / 2u) + 1u)

static void case_ceiling(GpuSelectMode mode) {
    FrameListStats st;
    u32 i, pass, hash[2] = {0, 0};

    CHECK(FRAMELIST_MAX_WORDS < LOAD_UPLOADS * (PIXELS / 2u) && FRAMELIST_MAX_WORDS >= (LOAD_UPLOADS - 1u) * (PIXELS / 2u));
    for (pass = 0; pass < 2; pass++) {          /* 0: the option off; 1: on */
        gpu_select_reset();
        to_mode(mode);
        gpu_select_framelist((int)pass, 0);
        set_env();
        FLIP(0);
        snapshot(snap_a);
        /* exactly at the entry ceiling */
        for (i = 0; i < FRAMELIST_MAX_ENTRIES; i++) {
            GP0(CMD(0x60, i * 77u), XY(i % 320u, (i / 320u) % 240u), XY(3, 2));
        }
        if (pass == 1) {
            CHECK(cur->replayable && cur->entries == FRAMELIST_MAX_ENTRIES && cur->need_entries == FRAMELIST_MAX_ENTRIES);
            snapshot(snap_b);
            CHECK(gpu_select_framelist_check(0, snap_a, snap_b, NULL, NULL) == 0);
        }
        /* one more: not replayable, counted, not drawn again */
        GP0(CMD(0x60, 0xFFFFFF), XY(5, 5), XY(3, 2));
        GP0(CMD(0x60, 0x00FF00), XY(9, 5), XY(3, 2));
        if (pass == 1) {
            CHECK(!cur->replayable && cur->entries == FRAMELIST_MAX_ENTRIES && cur->need_entries == FRAMELIST_MAX_ENTRIES + 2u);
            CHECK(cur->need_words == cur->words + 6u && framelist_last() == NULL);
            snapshot(snap_b);
            CHECK(gpu_select_framelist_check(0, snap_a, snap_b, NULL, NULL) == -1);
            CHECK(framelist_replay(0, NULL, NULL, NULL) == -1);
        }
        FLIP(1);
        if (pass == 1) {
            CHECK(prev->state == FRAMELIST_WHOLE && !prev->replayable && cur->replayable && cur->entries == 0);
            CHECK(gpu_select_framelist_check(1, snap_a, snap_b, NULL, NULL) == -1);
        }
        /* a load: more upload data than the word ceiling, the last upload in pieces */
        snapshot(snap_a);
        for (i = 0; i < LOAD_UPLOADS; i++) {
            whole_upload(i);
        }
        if (pass == 1) {
            CHECK(!cur->replayable && cur->need_entries == LOAD_UPLOADS && cur->need_words == LOAD_UPLOADS * (PIXELS / 2u)
                  && cur->entries < LOAD_UPLOADS);
        }
        (void)gpu_select_gp0(big, 3 + 1000);
        (void)gpu_select_gp0(big + 3 + 1000, PIXELS / 2u - 1000);
        GP0(CMD(0x60, 0x123456), XY(5, 5), XY(30, 20));
        if (pass == 1) {
            CHECK(!cur->replayable && cur->need_entries == LOAD_UPLOADS + 2u && cur->need_words == (LOAD_UPLOADS + 1u) * (PIXELS / 2u) + 3u);
            snapshot(snap_b);
            CHECK(gpu_select_framelist_check(0, snap_a, snap_b, NULL, NULL) == -1);
        }
        FLIP(0);
        /* the list after it is whole and drawn again */
        snapshot(snap_a);
        GP0(CMD(0x60, 0x654321), XY(50, 50), XY(30, 20));
        whole_upload(9);
        GP0(CMD(0x62, 0x808080), XY(40, 40), XY(100, 100));
        if (pass == 1) {
            snapshot(snap_b);
            CHECK(cur->replayable && cur->entries == 3 && !prev->replayable);
            CHECK(gpu_select_framelist_check(0, snap_a, snap_b, NULL, NULL) == 0);
        }
        hash[pass] = gpu_select_vram_hash();
    }
    CHECK(hash[0] == hash[1]);          /* the game's VRAM does not know about the ceiling */
    framelist_stats(&st);
    CHECK(st.not_replayable == 2 && st.max_entries == FRAMELIST_MAX_ENTRIES + 2u && st.max_words == (LOAD_UPLOADS + 1u) * (PIXELS / 2u) + 3u);
    printf("framelist: ceiling: %u entries and %u words a list; over it: counted (%u entries, %u words asked), not drawn again\n",
           FRAMELIST_MAX_ENTRIES, FRAMELIST_MAX_WORDS, st.max_entries, st.max_words);
    gpu_select_framelist(0, 0);
}

/* ---- the random streams ----------------------------------------------------------------------------------------------------- */

#define MAX_WORDS 600000u
#define MAX_OPS 400u

enum { OP_GP0, OP_GP1, OP_READ, OP_PRESENT, OP_MID, OP_SOFT, OP_BACK, OP_OTHER, OP_FAIL };

typedef struct {
    u8 kind;
    u8 watch;       /* a GP1(05h): the test looks at this flip */
    u32 at, n;      /* OP_GP0: pool words */
    u32 word;       /* OP_GP1 */
} Op;

static u32 pool[MAX_WORDS];
static Op ops[MAX_OPS];
static u32 n_pool, n_ops, owed, rnd_state;

static u32 rnd(void) {
    rnd_state ^= rnd_state << 13;
    rnd_state ^= rnd_state >> 17;
    rnd_state ^= rnd_state << 5;
    return rnd_state;
}

static u32 below(u32 n) {
    return (rnd() >> 8) % n;
}

static void put(u32 word) {
    CHECK(n_pool < MAX_WORDS);
    pool[n_pool++] = word;
}

static u32 vertex(void) {
    return below(40) == 0 ? XY(below(2048), below(2048)) : XY((s32)below(420) - 40, (s32)below(330) - 40);
}

/* one command, any class; an upload leaves its data owed */
static void command(void) {
    u32 r = below(100), cmd, i, nv;

    if (r < 24) {                   /* a polygon */
        cmd = 0x20u + below(32);
        nv = (cmd & 8u) ? 4u : 3u;
        put(CMD(cmd, rnd() & 0xFFFFFFu));
        for (i = 0; i < nv; i++) {
            if (i > 0 && (cmd & 0x10u)) {
                put(rnd() & 0xFFFFFFu);
            }
            put(vertex());
            if (cmd & 4u) {         /* u, v and above them any CLUT or texture-page attribute */
                put(rnd());
            }
        }
    } else if (r < 32) {            /* a line or a polyline */
        cmd = 0x40u + below(32);
        nv = (cmd & 8u) ? 2u + below(4) : 2u;
        put(CMD(cmd, rnd() & 0xFFFFFFu));
        for (i = 0; i < nv; i++) {
            if (i > 0 && (cmd & 0x10u)) {
                put(rnd() & 0xFFFFFFu);
            }
            put(vertex());
        }
        if (cmd & 8u) {
            put(0x55555555u);
        }
    } else if (r < 52) {            /* a rectangle */
        cmd = 0x60u + below(32);
        put(CMD(cmd, rnd() & 0xFFFFFFu));
        put(vertex());
        if (cmd & 4u) {
            put(rnd());
        }
        if ((cmd & 0x18u) == 0) {
            put(XY(below(48), below(40)));
        }
    } else if (r < 58) {            /* a fill */
        put(CMD(0x02, rnd() & 0xFFFFFFu));
        put(XY(below(1024), below(512)));
        put(XY(1u + below(200), 1u + below(120)));
    } else if (r < 66) {            /* a copy, sometimes across a VRAM edge */
        put(0x80000000u);
        put(XY(below(1024), below(512)));
        put(XY(below(1024), below(512)));
        put(XY(1u + below(90), 1u + below(70)));
    } else if (r < 78) {            /* an upload, sometimes across a VRAM edge */
        u32 w = 1u + below(40), h = 1u + below(24);

        put(0xA0000000u);
        put(XY(below(8) == 0 ? 1000u + below(24) : below(900), below(8) == 0 ? 500u + below(12) : below(480)));
        put(XY(w, h));
        owed = (w * h + 1u) / 2u;
    } else if (r < 81) {            /* a read (its GPUREAD reads come as ops, or never) */
        put(0xC0000000u);
        put(XY(below(1024), below(512)));
        put(XY(1u + below(3), 1u + below(3)));
    } else if (r < 96) {            /* the drawing environment */
        switch (below(6)) {
        case 0:
            put(0xE1000000u | (rnd() & 0x3FFFu));
            break;
        case 1:
            put(0xE2000000u | (below(2) ? 0u : rnd() & 0xFFFFFu));
            break;
        case 2:
            put(0xE3000000u | below(100) | (below(100) << 10));
            break;
        case 3:
            put(0xE4000000u | (200u + below(824)) | ((150u + below(362)) << 10));
            break;
        case 4:
            put(0xE5000000u | ((below(64) - 16u) & 0x7FFu) | (((below(64) - 16u) & 0x7FFu) << 11));
            break;
        default:
            put(0xE6000000u | below(4));
            break;
        }
    } else {                        /* the one-word rest: no-ops, the IRQ request, unknown codes */
        static const u8 codes[] = {0x00, 0x01, 0x03, 0x1F, 0xE0, 0xE7, 0xF5};

        put(((u32)codes[below(sizeof(codes))] << 24) | (rnd() & 0xFFFFFFu));
    }
}

static void add_op(u8 kind, u32 at, u32 n, u32 word) {
    CHECK(n_ops < MAX_OPS);
    ops[n_ops].kind = kind;
    ops[n_ops].watch = 0;
    ops[n_ops].at = at;
    ops[n_ops].n = n;
    ops[n_ops++].word = word;
}

static void add_flip(void) {
    add_op(OP_GP1, 0, 0, 0x05000000u | (below(3) == 0 ? below(1024) | (below(512) << 10) : below(2) * (240u << 10)));
    ops[n_ops - 1].watch = below(6) != 0;
}

static void data_words(u32 n) {
    owed -= n;
    while (n-- != 0) {
        put(rnd());
    }
}

/* an upload of w x h at (x, y) with all its data, as one op */
static void full_upload(u32 x, u32 y, u32 w, u32 h) {
    u32 at = n_pool;

    put(0xA0000000u);
    put(XY(x, y));
    put(XY(w, h));
    owed = (w * h + 1u) / 2u;
    data_words(owed);
    add_op(OP_GP0, at, n_pool - at, 0);
}

static void make_stream(u32 seed) {
    static const u8 gp1[] = {0x01, 0x02, 0x03, 0x04, 0x06, 0x07, 0x08, 0x10, 0x09, 0x00};
    u32 target, at, i, k, away = 0, loads = 0, films = 0;

    rnd_state = seed * 2654435761u + 0x9E3779B9u;
    rnd_state = rnd_state == 0 ? 1u : rnd_state;
    n_pool = n_ops = owed = 0;
    target = 120u + below(80);
    at = n_pool;
    put(0xE1000000u | 0x0400u | 0x0100u | 10u);
    put(0xE3000000u);
    put(0xE4000000u | (511u << 10) | 1023u);
    add_op(OP_GP0, at, n_pool - at, 0);
    while (n_ops < target) {
        u32 r = below(100);

        if (away != 0) {            /* the original renderer draws for a while, then the Vulkan one again */
            if (--away == 0) {
                add_op(OP_BACK, 0, 0, 0);
                continue;
            }
        } else if (r >= 98 && n_ops > 10) {     /* a failure only between two commands: the test meets it with a no-op word */
            add_op(below(3) == 0 && owed == 0 ? OP_FAIL : below(2) ? OP_SOFT : OP_OTHER, 0, 0, 0);
            away = ops[n_ops - 1].kind == OP_OTHER ? 0u : 2u + below(12);
            continue;
        }
        if (r < 11) {
            add_flip();
            if (below(8) == 0) {    /* two flips in a row */
                add_flip();
            }
        } else if (r < 15) {
            u32 cmd = gp1[below(sizeof(gp1))];

            if (cmd == 0x00 && below(3) != 0) {
                cmd = 0x01;
            }
            if (cmd <= 0x01) {
                owed = 0;
            }
            add_op(OP_GP1, 0, 0, (cmd << 24) | (cmd == 0x10 ? below(16) : rnd() & 0xFFFFFFu));
        } else if (r < 20) {
            add_op(OP_READ, 0, 0, 0);
        } else if (r < 24) {
            add_op(OP_PRESENT, 0, 0, 0);
        } else if (r < 28) {
            add_op(OP_MID, 0, 0, 0);
        } else if (owed != 0) {     /* the data of an upload, in a call of its own: all of it or a part */
            at = n_pool;
            data_words(below(3) == 0 ? owed : 1u + below(owed));
            add_op(OP_GP0, at, n_pool - at, 0);
        } else if (r < 31 && seed % 3u == 0 && loads++ == 0) {      /* a load: three texture pages in one frame */
            for (i = 0; i < 3; i++) {
                full_upload(below(12) * 64u, below(2) * 256u, 256, 256);
            }
        } else if (r < 34 && seed % 3u == 1 && films++ == 0) {      /* a film: a whole-screen upload a frame, four frames */
            for (i = 0; i < 4; i++) {
                add_flip();
                full_upload(0, (i & 1u) * 240u, 320, 240);
            }
        } else {
            at = n_pool;
            k = 1u + below(4);
            for (i = 0; i < k && owed == 0; i++) {
                command();
                if (owed != 0 && below(2) == 0) {       /* data in the command's own call */
                    data_words(below(2) == 0 ? owed : below(owed + 1u));
                }
            }
            add_op(OP_GP0, at, n_pool - at, 0);
        }
    }
    if (away != 0) {
        add_op(OP_BACK, 0, 0, 0);
    }
    add_flip();
    ops[n_ops - 1].watch = 1;
}

static void stream_fail(u32 seed, u32 op, const char *text) {
    printf("framelist: FAIL stream %u at op %u of %u: %s\n", seed, op, n_ops, text);
    exit(1);
}

static struct {
    u32 current, previous, mid, partial, empty, cut_uploads, unwatched, presents, away, failures, entries, lists;
} tot;

/* list `which` drawn again onto `begin` must be `end` */
static void must_replay(u32 seed, u32 op, u32 which, const u16 *begin, const u16 *end, const char *what) {
    const FrameListInfo *info = framelist_info(which);
    char text[240];
    u32 x = 0, y = 0;
    int r;

    if (!info->replayable) {
        snprintf(text, sizeof(text), "%s: list %u is not replayable (%u entries, %u words asked)", what, info->number, info->need_entries,
                 info->need_words);
        stream_fail(seed, op, text);
    }
    r = gpu_select_framelist_check(which, begin, end, &x, &y);
    if (r != 0) {
        snprintf(text, sizeof(text), "%s: list %u (%s, %u entries) drawn again %s (%u, %u)", what, info->number,
                 info->state == FRAMELIST_PARTIAL ? "partial" : "whole", info->entries,
                 r == 1 ? "differs from the direct run, first at" : "could not be checked", x, y);
        stream_fail(seed, op, text);
    }
}

static u32 cut_uploads(u32 which) {
    const FrameListInfo *info = framelist_info(which);
    u32 i, n = 0;

    for (i = 0; i < info->entries; i++) {
        const FrameListEntry *e = framelist_entry(which, i);

        n += e->kind == FRAMELIST_UPLOAD && (e->first != 0 || e->pixels != e->w * e->h);
    }
    return n;
}

static void case_frames(GpuSelectMode mode0, u32 first, u32 count) {
    static u16 vram_a[PIXELS], vram_b[PIXELS], vram_c[PIXELS];
    u32 seed;

    for (seed = first; seed < first + count; seed++) {
        GpuSelectMode mode = mode0;
        u16 *begin_cur = vram_a, *begin_prev = vram_b, *end = vram_c, *t;
        int have_cur, have_prev = 0;
        u32 i;

        make_stream(seed);
        gpu_select_reset();
        to_mode(mode);
        gpu_select_framelist(1, 0);
        snapshot(begin_cur);
        have_cur = 1;
        for (i = 0; i < n_ops; i++) {
            const Op *o = &ops[i];
            int on = gpu_select_mode() != GPU_SELECT_SOFT;

            switch (o->kind) {
            case OP_GP0:
                (void)gpu_select_gp0(pool + o->at, o->n);
                break;
            case OP_READ:
                (void)gpu_select_gpuread();
                break;
            case OP_GP1:
                if ((o->word >> 24) != 0x05 || !on) {
                    gpu_select_gp1(o->word);
                    break;
                }
                if (o->watch) {
                    u32 number = cur->number;

                    snapshot(end);
                    if (have_cur) {
                        must_replay(seed, i, 0, begin_cur, end, "at its flip");
                        tot.current++;
                        tot.partial += cur->state == FRAMELIST_PARTIAL;
                        tot.empty += cur->entries == 0;
                        tot.cut_uploads += cut_uploads(0);
                        tot.entries += cur->entries;
                    }
                    if (have_cur && have_prev) {
                        must_replay(seed, i, 1, begin_prev, begin_cur, "the previous list, a frame later");
                        tot.previous++;
                    }
                    gpu_select_gp1(o->word);
                    CHECK(gpu_select_mode() == mode);
                    if (prev->number != number || cur->number != number + 1u || cur->state != FRAMELIST_WHOLE || cur->entries != 0
                        || cur->flip != o->word) {
                        stream_fail(seed, i, "the flip did not make the current list the previous one and begin an empty whole one");
                    }
                    t = begin_prev;
                    begin_prev = begin_cur;
                    begin_cur = end;
                    end = t;
                    have_prev = have_cur;
                    have_cur = 1;
                } else {            /* nobody looks: no picture is read at this flip */
                    gpu_select_gp1(o->word);
                    have_cur = have_prev = 0;
                    tot.unwatched++;
                }
                tot.lists++;
                break;
            case OP_PRESENT: {      /* a vblank without a flip: the picture is read, the lists stay */
                u32 number = cur->number, entries = cur->entries, words = cur->words;

                (void)gpu_select_vram();
                if (gpu_select_mode() != (on ? mode : GPU_SELECT_SOFT) || cur->number != number || cur->entries != entries || cur->words != words) {
                    stream_fail(seed, i, "reading the picture changed the current list");
                }
                tot.presents += on;
                break;
            }
            case OP_MID:            /* in the middle of a frame: the current list as far as it has come, and the previous one again */
                if (on && have_cur) {
                    snapshot(end);
                    must_replay(seed, i, 0, begin_cur, end, "in the middle of its frame");
                    if (have_prev) {
                        must_replay(seed, i, 1, begin_prev, begin_cur, "the previous list, in the middle of the next frame");
                    }
                    tot.mid++;
                }
                break;
            case OP_FAIL:
            case OP_SOFT:
                if (o->kind == OP_FAIL) {
                    vkback_inject_failure("forced (test)");
                    GP0(0x00000000u);               /* the failure is met at the next call */
                    (void)gpu_select_vram();
                    vkback_inject_failure(NULL);
                    tot.failures++;
                } else {
                    to_mode(GPU_SELECT_SOFT);
                }
                CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
                if (cur->state != FRAMELIST_NONE || prev->state != FRAMELIST_NONE
                    || gpu_select_framelist_check(0, begin_cur, begin_cur, NULL, NULL) != -1) {
                    stream_fail(seed, i, "lists are kept while the original renderer draws");
                }
                have_cur = have_prev = 0;
                tot.away++;
                break;
            case OP_OTHER:
                mode = mode == GPU_SELECT_SHADOW ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW;
                /* fall through */
            case OP_BACK:
                to_mode(mode);
                if (cur->state != FRAMELIST_PARTIAL || cur->entries != 0 || prev->state != FRAMELIST_NONE) {
                    stream_fail(seed, i, "a change of renderer did not begin a partial list");
                }
                snapshot(begin_cur);
                have_cur = 1;
                have_prev = 0;
                break;
            default:
                CHECK(0);
            }
        }
        gpu_select_framelist(0, 0);
        to_mode(GPU_SELECT_SOFT);
    }
    printf("framelist: frames %s %u to %u: %u streams, %u lists: drawn again at their flip %u (%u entries; %u partial, %u empty, "
           "%u uploads cut), as the previous list %u, in the middle of a frame %u; flips nobody watched %u, pictures read %u, times on "
           "the original renderer %u (%u by a failure): 0 differences\n", mode0 == GPU_SELECT_SHADOW ? "shadow" : "vulkan", first,
           first + count - 1u, count, tot.lists, tot.current, tot.entries, tot.partial, tot.empty, tot.cut_uploads, tot.previous, tot.mid,
           tot.unwatched, tot.presents, tot.away, tot.failures);
}

/* ---- twin ------------------------------------------------------------------------------------------------------------------- */

static u32 fnv(u32 h, u32 v) {
    u32 i;

    for (i = 0; i < 4; i++) {
        h = (h ^ ((v >> (8 * i)) & 0xFFu)) * 16777619u;
    }
    return h;
}

/* everything the software GPU holds between two commands that can be asked for, and the switch's counters, as one number */
static u32 signature(void) {
    GpuSoftEnv env;
    GpuSoftDisplay d;
    GpuSoftStats st;
    GpuSelectStats sel;
    GpuSoftXfer x[2];
    u32 h = 2166136261u, i;
    const u32 *sw = (const u32 *)&st;
    const u32 *ss = (const u32 *)&sel;

    gpu_soft_env(&env);
    gpu_soft_display(&d);
    gpu_soft_stats(&st);
    gpu_select_stats(&sel);
    gpu_soft_xfers(&x[0], &x[1]);
    h = fnv(h, gpu_soft_status());
    for (i = 0; i < 6; i++) {
        h = fnv(h, env.e[i]);
    }
    h = fnv(fnv(fnv(h, d.start_x), d.start_y), d.hrange_x1);
    h = fnv(fnv(fnv(h, d.hrange_x2), d.vrange_y1), d.vrange_y2);
    h = fnv(fnv(fnv(fnv(h, d.mode), d.display_off), d.dma_dir), d.irq);
    for (i = 0; i < sizeof(st) / sizeof(u32); i++) {
        h = fnv(h, sw[i]);
    }
    for (i = 0; i < sizeof(sel) / sizeof(u32); i++) {
        h = fnv(h, ss[i]);
    }
    for (i = 0; i < 2; i++) {
        h = fnv(fnv(fnv(h, (u32)x[i].active), x[i].x), x[i].y);
        h = fnv(fnv(fnv(h, x[i].w), x[i].h), x[i].idx);
    }
    return fnv(h, (u32)gpu_select_mode());
}

static void case_twin(GpuSelectMode mode0, u32 first, u32 count) {
    static u16 final[PIXELS];
    static u32 ref_sig[MAX_OPS], ref_ret[MAX_OPS];
    static const char *const names[3] = {"off", "on", "on with the check"};
    GpuSelectListCheck before, after;
    double seconds[3] = {0, 0, 0};
    u32 seed, kept = 0, loose_streams = 0;

    gpu_select_framelist_checks(&before);
    for (seed = first; seed < first + count; seed++) {
        u32 pass;

        make_stream(seed);
        for (pass = 0; pass < 3; pass++) {
            GpuSelectMode mode = mode0;
            clock_t t0 = clock();
            u32 c0 = calls(), i;
            int loose = 0;      /* the run with the check, after a failure in Vulkan mode: not compared (see the head) */

            gpu_select_reset();
            to_mode(mode);
            gpu_select_framelist(pass != 0, pass == 2);
            for (i = 0; i < n_ops; i++) {
                const Op *o = &ops[i];
                char text[200];
                u32 ret = 0, sig;

                switch (o->kind) {
                case OP_GP0:
                    ret = gpu_select_gp0(pool + o->at, o->n);
                    break;
                case OP_READ:
                    ret = gpu_select_gpuread();
                    break;
                case OP_GP1:
                    gpu_select_gp1(o->word);
                    break;
                case OP_PRESENT:
                    ret = gpu_select_vram_hash();
                    break;
                case OP_MID:
                    break;
                case OP_FAIL:
                    loose |= pass == 2 && gpu_select_mode() == GPU_SELECT_VULKAN;
                    vkback_inject_failure("forced (test)");
                    GP0(0x00000000u);
                    (void)gpu_select_vram();
                    vkback_inject_failure(NULL);
                    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
                    break;
                case OP_SOFT:
                    to_mode(GPU_SELECT_SOFT);
                    break;
                case OP_OTHER:
                    mode = mode == GPU_SELECT_SHADOW ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW;
                    /* fall through */
                default:
                    to_mode(mode);
                    break;
                }
                sig = signature();
                if (pass == 0) {
                    ref_ret[i] = ret;
                    ref_sig[i] = sig;
                } else if (!loose && (ret != ref_ret[i] || sig != ref_sig[i])) {
                    snprintf(text, sizeof(text), "the option %s: the call answers 0x%08X (off: 0x%08X), the state and counters are %s",
                             names[pass], ret, ref_ret[i], sig == ref_sig[i] ? "equal" : "different");
                    stream_fail(seed, i, text);
                }
            }
            if (pass == 0) {
                snapshot(final);
                CHECK(calls() == c0 && framelist_info(0)->state == FRAMELIST_NONE && framelist_info(1)->state == FRAMELIST_NONE);
            } else {
                const u16 *got = gpu_select_vram();
                u32 p;

                loose_streams += (u32)loose;
                for (p = 0; p < PIXELS && !loose; p++) {
                    if (got[p] != final[p]) {
                        char text[200];

                        snprintf(text, sizeof(text), "the option %s: at the end pixel (%u, %u) is 0x%04X, with the option off 0x%04X",
                                 names[pass], p % 1024u, p / 1024u, (unsigned)got[p], (unsigned)final[p]);
                        stream_fail(seed, n_ops, text);
                    }
                }
                CHECK(calls() != c0);
                kept += pass == 1;
            }
            seconds[pass] += (double)(clock() - t0) / CLOCKS_PER_SEC;
            gpu_select_framelist(0, 0);
            to_mode(GPU_SELECT_SOFT);
        }
    }
    gpu_select_framelist_checks(&after);
    CHECK(after.differing == before.differing && after.unsure == before.unsure && after.not_replayable == before.not_replayable);
    CHECK(after.checked > before.checked);
    printf("framelist: twin %s %u to %u: %u streams, the option off, on and on with the check: 0 differences; off: 0 calls of "
           "framelist.c; lists checked at their flip %u, differing 0\n", mode0 == GPU_SELECT_SHADOW ? "shadow" : "vulkan", first,
           first + count - 1u, count, after.checked - before.checked);
    printf("framelist: twin: runs with the check compared only up to a failure met in Vulkan mode: %u of %u\n", loose_streams, count);
    printf("framelist: twin time: off %.2f s, on %.2f s, on with the check %.2f s (CPU time of this process)\n", seconds[0], seconds[1],
           seconds[2]);
    CHECK(kept == count);
}

/* ---- events ----------------------------------------------------------------------------------------------------------------- */

static u32 heard, answers;          /* events told; writes the listener still answers with a picture of its own */
static u16 button[31 * 13];         /* an odd number of pixels: the last data word is half used */

/* the button pictures' part: it answers a write in the watched corner, and an upload that is complete, with pixels */
static void on_write(GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    if (event == GPU_WATCH_START) {
        return;
    }
    heard++;
    if (answers != 0 && event != GPU_UPLOAD_BEGIN && x + w > 960u && y + h > 256u) {
        answers--;
        button[0] = (u16)(0x8000u | answers);       /* each picture is another one */
        CHECK(gpu_select_write_rect(966, 262, 31, 13, button) == 1);
    }
}

/* the current list, drawn again from `snap_a`, is the VRAM as it is now; nobody hears it */
static void same_again(u32 which, const char *what) {
    u32 before = heard, left = answers, x = 0, y = 0;
    int got;

    snapshot(snap_b);
    got = gpu_select_framelist_check(which, snap_a, snap_b, &x, &y);
    if (got != 0) {
        printf("framelist: FAIL events: %s: the list drawn again gives %d, first at (%u, %u)\n", what, got, x, y);
        exit(1);
    }
    if (heard != before || answers != left) {
        printf("framelist: FAIL events: %s: a listener heard the list drawn again\n", what);
        exit(1);
    }
    snapshot(snap_c);
    CHECK(memcmp(snap_b, snap_c, sizeof(snap_b)) == 0);
}

static void rect_at(u32 x, u32 rgb) {
    GP0(CMD(0x60, rgb), XY(x, 150), XY(20, 20));
}

/* What the renderer of 2.0 brought beside the game's own input: a listener's pixels, a recorder's hold, the drawing a skipped scene
 * leaves out, a read, a change of renderer in the middle of a frame, the reset. */
static void case_events(GpuSelectMode mode) {
    static u32 many[3 * 70];
    static u32 up[3 + 32 * 32];
    GpuSelectMode other = mode == GPU_SELECT_SHADOW ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW;
    u32 i, before, number;

    for (i = 0; i < 31 * 13; i++) {
        button[i] = (u16)(0x8000u | (i * 37u));
    }
    up[0] = 0xA0000000u;
    up[1] = XY(960, 256);
    up[2] = XY(64, 32);
    for (i = 0; i < 32 * 32; i++) {
        up[3 + i] = 0x04210421u * (1u + i % 7u);
    }
    gpu_select_reset();
    to_mode(mode);
    gpu_select_install();
    gpu_select_framelist(1, 0);
    set_env();
    GP0(0xE4000000u | (511u << 10) | 1023u);
    FLIP(0);
    snapshot(snap_a);
    gpu_select_watch(on_write);

    /* a listener's pixels: over an upload that is complete, sampled by the polygon behind it in the same call; under a fill that comes
     * right after them; outside a call; between two pieces of an upload; with a mask setting in force that must not touch them */
    GP0(0xE1000000u | 0x0400u | 0x011Fu);                       /* the corner's page, 15-bit */
    answers = 1;
    (void)gpu_select_gp0(up, 3 + 32 * 32);
    CHECK(answers == 0);
    GP0(CMD(0x65, 0x808080), XY(100, 20), 0, XY(60, 30));
    same_again(0, "a picture over a complete upload");
    CHECK(cur->entries == 3 && framelist_entry(0, 1)->kind == FRAMELIST_UPLOAD && framelist_entry(0, 1)->pixels == 31 * 13);
    answers = 1;
    GP0(CMD(0x02, 0x4080C0), XY(960, 256), XY(16, 24));
    CHECK(answers == 0);
    same_again(0, "a picture, then the fill that was told");
    GP0(CMD(0x65, 0x808080), XY(200, 20), 0, XY(60, 30));
    GP0(0xE6000000u | 3u);
    CHECK(gpu_select_write_rect(964, 260, 31, 13, button) == 1);
    CHECK(gpu_select_write_rect(963, 270, 3, 1, button + 5) == 1);
    same_again(0, "pictures outside a call, under a mask setting");
    (void)gpu_select_gp0(up, 3 + 200);
    CHECK(gpu_select_write_rect(966, 300, 31, 13, button) == 1);
    CHECK(gpu_select_write_rect(961, 257, 31, 13, button) == 1);
    (void)gpu_select_gp0(up + 3 + 200, 32 * 32 - 200);
    GP0(0xE6000000u);
    GP0(CMD(0x65, 0x808080), XY(20, 60), 0, XY(60, 40));
    same_again(0, "pictures between two pieces of an upload");
    before = heard;
    GP0(CMD(0x02, 0x4080C0), XY(960, 256), XY(16, 24));
    CHECK(heard > before);                                     /* the listener is still there after the checks */

    /* more answers in one call than shadow mode has places for: the whole picture goes over, and into the list */
    for (i = 0; i < 70; i++) {
        many[3 * i] = CMD(0x02, i * 0x030201u);
        many[3 * i + 1] = XY(960, 256 + i);
        many[3 * i + 2] = XY(16, 1);
    }
    answers = 70;
    (void)gpu_select_gp0(many, 3 * 70);
    CHECK(answers == 0);
    same_again(0, "seventy pictures in one call");
    gpu_select_watch(NULL);
    snapshot(snap_b);
    FLIP(1);
    rect_at(10, 0x0000FF);
    CHECK(gpu_select_framelist_check(1, snap_a, snap_b, NULL, NULL) == 0);

    /* a recorder of the software GPU's pixels must not see a list drawn again: no check while it holds */
    if (mode == GPU_SELECT_SHADOW) {
        snapshot(snap_c);
        CHECK(gpu_select_hold_soft_pixels(1) == 0);
        if (gpu_select_framelist_check(1, snap_a, snap_b, NULL, NULL) != -1) {
            printf("framelist: FAIL events: a list was drawn again under a recorder's hold\n");
            exit(1);
        }
        CHECK(memcmp(gpu_select_vram(), snap_c, sizeof(snap_c)) == 0);
        (void)gpu_select_hold_soft_pixels(0);
        CHECK(gpu_select_framelist_check(1, snap_a, snap_b, NULL, NULL) == 0);
    }

    /* a read, and the picture asked for, in the middle of a frame: the list goes on */
    FLIP(0);
    snapshot(snap_a);
    rect_at(40, 0x00FF00);
    number = cur->number;
    GP0(0xC0000000u, XY(40, 150), XY(2, 1));
    (void)gpu_select_gpuread();
    (void)gpu_select_vram();
    rect_at(70, 0xFF0000);
    CHECK(cur->number == number && cur->entries == 3 && framelist_entry(0, 1)->kind == FRAMELIST_READ);
    same_again(0, "a read in the middle");

    /* a stretch nobody sees (Skip cutscene: the original renderer with its drawing left out): nothing is kept and no list of before
     * is left; a renderer that starts in the middle of a frame starts a partial list on the picture as it is then */
    rect_at(100, 0x00FFFF);
    to_mode(GPU_SELECT_SOFT);
    if (cur->state != FRAMELIST_NONE || prev->state != FRAMELIST_NONE) {
        printf("framelist: FAIL events: a list is left on the original renderer\n");
        exit(1);
    }
    before = calls();
    GP0(0xE4000000u | (239u << 10) | 319u);
    gpu_soft_set_unseen(1);
    for (i = 0; i < 5; i++) {
        rect_at(130 + 10 * i, 0x123456);
        FLIP(i);
        CHECK(gpu_soft_vram()[150 * 1024 + 135 + 10 * i] == 0);  /* really left out */
    }
    CHECK(calls() == before);
    gpu_soft_set_unseen(0);
    rect_at(130, 0x654321);
    to_mode(mode);
    if (cur->state != FRAMELIST_PARTIAL || cur->entries != 0 || prev->state != FRAMELIST_NONE) {
        printf("framelist: FAIL events: after a stretch nobody saw the list is not a new one\n");
        exit(1);
    }
    snapshot(snap_a);
    rect_at(160, 0xABCDEF);
    CHECK(cur->entries == 1);
    same_again(0, "after a stretch nobody saw");
    FLIP(0);
    CHECK(cur->state == FRAMELIST_WHOLE && prev->state == FRAMELIST_PARTIAL);

    /* the other mode, in the middle of a frame */
    rect_at(190, 0x111111);
    to_mode(other);
    if (cur->state != FRAMELIST_PARTIAL || cur->entries != 0 || prev->state != FRAMELIST_NONE) {
        printf("framelist: FAIL events: after a change of renderer the list is not a new one\n");
        exit(1);
    }
    snapshot(snap_a);
    rect_at(220, 0x808080);
    same_again(0, "after a change of renderer");
    to_mode(mode);

    /* the reset (back to the title): the cleared VRAM is no entry */
    FLIP(1);
    rect_at(250, 0x808080);
    gpu_select_reset();
    if (cur->state != FRAMELIST_PARTIAL || cur->entries != 0 || prev->state != FRAMELIST_NONE) {
        printf("framelist: FAIL events: after the reset the list is not a new one\n");
        exit(1);
    }
    snapshot(snap_a);
    set_env();
    rect_at(10, 0x404040);
    same_again(0, "after the reset");
    gpu_select_framelist(0, 0);
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "soft") == 0) {
        case_soft();
    } else if (argc == 3 && strcmp(argv[1], "entries") == 0) {
        case_entries(mode_of(argv[2]));
    } else if (argc == 3 && strcmp(argv[1], "events") == 0) {
        case_events(mode_of(argv[2]));
    } else if (argc == 3 && strcmp(argv[1], "ceiling") == 0) {
        case_ceiling(mode_of(argv[2]));
    } else if (argc == 5 && strcmp(argv[1], "frames") == 0) {
        case_frames(mode_of(argv[2]), (u32)strtoul(argv[3], NULL, 10), (u32)strtoul(argv[4], NULL, 10));
    } else if (argc == 5 && strcmp(argv[1], "twin") == 0) {
        case_twin(mode_of(argv[2]), (u32)strtoul(argv[3], NULL, 10), (u32)strtoul(argv[4], NULL, 10));
    } else {
        printf("usage: pc_framelist soft | entries MODE | events MODE | ceiling MODE | frames MODE FIRST COUNT | twin MODE FIRST COUNT (MODE: shadow, vulkan)\n");
        return 2;
    }
    printf("framelist: PASS %s\n", argv[1]);
    return 0;
}
