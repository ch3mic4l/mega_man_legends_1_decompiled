/* The lookup of the exact corners (src/pc/features/precise/lookup.c, told its polygons by src/pc/gpu/gpu_select.c;
 * docs/design-2.0/precise-lookup.md; renderer-plan.md, row P2) on synthetic input: no game data, no window.
 * tests/test_pc_precise.py builds and runs it, one case per run:
 *
 *   off         (any build) the lookup off: the walker's sink is the software GPU's own, no function of lookup.c is called, the
 *               GTE record is off
 *   classes     (any build, the original renderer) every polygon code 20h..3Fh with all, some and no corners recorded: the class,
 *               the corners, the ids and the records behind them; a packet of two commands (the second polygon's corners are asked
 *               for at their own addresses); a polygon written straight to GP0 has no address and says so; the data words of an
 *               upload that look like polygons are not looked up; a word changed after its record was made is a whole-pixel corner;
 *               the counts per stage, code and class, and the report's text
 *   stale       after a new pass (the game's bank flip), after two passes without one, after pc_precise_clear (a load, a state
 *               change) and after the lookup was switched off and on, the same address with the same word has no exact place; an id
 *               is readable for the epoch it was given in and the two after it, then refused (counted), never another record
 *   owned       (any build; the frame lists fed by the test itself, as the sink switch feeds them) the two clocks of an id's life
 *               (lookup.h): an id a kept list owns answers through any number of the recorder's clears inside one display frame,
 *               through the flip that makes its list the previous one, and ends with the second flip; clears with no polygon
 *               looked up between them are each an epoch (three of them end an id nobody owns, two do not); a list dropped or
 *               begun again early gives its ids up at once when their epochs are over, else with them; a polygon no list kept an
 *               entry for ends with its epochs although a list is kept; a table of 8 stays 8 through a display frame of many
 *               passes (the rest counted as overflow, nothing given before touched) and is usable again two flips later; a
 *               record that no longer answers is refused while it is still stored behind one that does
 *   bounds      a table of 8 records: the ninth corner is a whole-pixel corner and counted, the ids given before stay right, and
 *               the table is usable again three epochs later; no table at all (the allocation failed): every corner whole-pixel,
 *               counted, the classes say so
 *   twin MODE FIRST COUNT
 *               MODE soft, shadow or vulkan (the last two need a Vulkan driver). COUNT random streams (seeds FIRST...): frames of
 *               packets through the walker's sink (polygons of every code, rectangles, lines, copies, uploads whose data arrives in
 *               the next packets), GP0 calls, reads, flips, GTE records planted on random corners, and the events a record must
 *               not outlive (a pass without a bank flip, two passes at once, pc_precise_clear, a changed word, a packet walked
 *               again in the next frame); in the Vulkan modes also changes of renderer. Each stream runs twice: the lookup off,
 *               then on. THE DEFINITION: with the lookup on, every word that reaches the software GPU (its tap: every command, data
 *               word, GP1 word and read, in order), every word the Vulkan renderer is given (the kept frame lists: every entry's
 *               kind, state and words), every answer of a call, the GPU's state and the switch's counters after every call, and the
 *               VRAM at the end are the same as with it off; the first difference is printed with its seed and call. Off: no call
 *               of lookup.c. On: the classes counted equal the test's own model of the record's rules (which corners were planted,
 *               what cleared them), and every id in the kept lists gives the record planted for that corner or nothing, never
 *               another's. In the Vulkan modes the frame lists' check runs too (every list drawn again at its flip): a list drawn
 *               again is not looked up again.
 *   kept MODE   (shadow or vulkan) the side table follows the kept frame lists: at every flip, and again after the next pass has
 *               cleared the GTE record and while its packets are walked, every polygon entry of the current and of the previous
 *               list gives each corner's own record; the ids of the list three flips back are refused. Twice: streams with a
 *               flip in every pass, then streams with three to five passes (as many clears of the GTE record) in one display
 *               frame, where the list's first pass is older than the recorder's three epochs and must answer all the same.
 *   mix MODE FIRST COUNT
 *               (shadow or vulkan) random orders of everything that could put another frame under the kept lists or the ids:
 *               stretches on the original renderer seen and unseen, the other mode, a failure of the Vulkan GPU, the reset, the
 *               lists or the lookup off and on, flips, passes, uploads cut by any of these, a listener's pixels, a recorder's
 *               hold. After every step both lists' ids are their own corners' records, after some both lists are drawn again; the
 *               ids of a list that is gone are refused
 *   bench       (any build, the original renderer, drawing off) the time of a frame's walk with the lookup off and on, for 512,
 *               2,048 and 8,192 polygons
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "runtime.h"
#include "../src/pc/features/precise/lookup.h"
#include "../src/pc/gpu/gpu_classic.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/gpu_soft.h"
#include "../src/pc/gpu/vk/framelist.h"
#include "../src/pc/gpu/vk/vk_backend.h"

#define PIXELS (1024u * 512u)
#define CHECK(c) do { if (!(c)) { printf("precise: FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | (u32)(rgb))
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_select_gp0(w_, (u32)(sizeof(w_) / sizeof(w_[0]))); } while (0)
#define FLIP(n) gpu_select_gp1(0x05000000u | (((u32)(n) & 1u) * 240u) << 10)

static void to_mode(GpuSelectMode mode) {
    static char named[256];
    char why[256] = "";

    if (gpu_select_set_mode(mode, 100000, why, sizeof(why)) != 0) {
        printf("precise: FAIL: mode %d refused: %s\n", (int)mode, why);
        exit(1);
    }
    CHECK(gpu_select_mode() == mode);
    if (mode != GPU_SELECT_SOFT && strcmp(named, vkback_device()) != 0) {       /* read by run() of the Python test: once, and at a change */
        snprintf(named, sizeof(named), "%s", vkback_device());
        fprintf(stderr, "drawing device: %s\n", named);
    }
}

static GpuSelectMode mode_of(const char *name) {
    if (strcmp(name, "soft") == 0) {
        return GPU_SELECT_SOFT;
    }
    if (strcmp(name, "shadow") == 0) {
        return GPU_SELECT_SHADOW;
    }
    CHECK(strcmp(name, "vulkan") == 0);
    return GPU_SELECT_VULKAN;
}

static void set_env(void) {
    GP0(0xE1000000u | 0x0400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
}

/* the ordering-table walker's sink, whichever is installed now */
static GpuPrimSink sink_now(void) {
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);

    CHECK(sink != NULL);
    (void)gpu_set_prim_sink(sink, NULL);
    return sink;
}

/* one packet through it */
static void ot(const u32 *words, u32 count) {
    sink_now()(words, count, NULL);
}

/* ---- the game's side of the GTE record, as the test plays it ---------------------------------------------------------------- */

static u16 pass_now(void) {
    return (u16)(g_scratch[2] | (u16)g_scratch[3] << 8);
}

static void pass_add(u32 n) {
    u16 p = (u16)(pass_now() + n);

    g_scratch[2] = (u8)p;
    g_scratch[3] = (u8)(p >> 8);
}

static void bank_flip(void) {
    g_scratch[0] ^= 1u;
}

/* What the GTE's hooks do for one projected corner stored at `address` (src/pc/gte/gte.c calls them only while the record is on,
 * and so does this): the exact place is (tag, -tag), so a record is known by its number. `word`: the screen word the GTE stored. */
static void plant(const u32 *address, u32 word, s32 tag) {
    static const int64_t view[3] = {4096, 8192, 409600}, input[3] = {0, 0, 0};
    u32 ctrl[32];

    if (!pc_precise_enabled) {
        return;
    }
    memset(ctrl, 0, sizeof(ctrl));
    pc_hook_precise_project(view, 65536, tag, -tag, ctrl, word, input, 1);
    pc_hook_precise_store(14, address, word);
}

static int is_tag(u32 id, s32 tag) {
    const PcVertex *v = pc_precise_vertex(id);

    return v != NULL && v->x == (double)tag && v->y == (double)-tag && v->view[2] == 100.0;
}

/* the polygon `code` at w[0..]: its words (corner i at XY(base + 10 i, base + 7 i)); returns the count */
static u32 polygon(u32 *w, u32 code, u32 base) {
    u32 corners = (code & 0x08u) ? 4u : 3u, tex = (code >> 2) & 1u, shaded = (code >> 4) & 1u;
    u32 i, n = 0;

    w[n++] = CMD(code, 0x405060);
    for (i = 0; i < corners; i++) {
        if (i != 0 && shaded) {
            w[n++] = 0x00102030u * (i + 1u);
        }
        w[n++] = XY(base + 10u * i * (i & 1u), base + 7u * i);
        if (tex) {
            w[n++] = i == 1 ? 0x01480000u : 0u;       /* corner 1 carries the page: 15-bit, x 512 */
        }
    }
    return n;
}

static u32 corner_at(u32 code, u32 i) {
    return 1u + i * (1u + ((code >> 2) & 1u) + ((code >> 4) & 1u));
}

static uint64_t class_total(u32 stage, u32 cls) {
    const PcPreciseStats *st = pc_precise_lookup_stats();
    uint64_t n = 0;
    u32 code;

    for (code = 0; code < 32; code++) {
        n += st->polygons[stage][code][cls];
    }
    return n;
}

/* ---- off -------------------------------------------------------------------------------------------------------------------- */

static void case_off(void) {
    u32 packet[16];
    PcVertex v;
    u32 n;

    CHECK(!pc_precise_lookup_on() && !pc_precise_enabled);
    gpu_select_reset();
    gpu_select_install();
    CHECK(gpu_set_prim_sink(gpu_soft_sink, NULL) == gpu_soft_sink);        /* the software GPU's own sink, not the switch's */
    set_env();
    n = polygon(packet, 0x2C, 20);
    plant(packet + 1, packet[1], 7);            /* does nothing: the record is off */
    ot(packet, n);
    (void)gpu_select_gp0(packet, n);
    CHECK(pc_precise_lookup_stats()->calls == 0 && pc_precise_clears == 0);
    CHECK(pc_precise_lookup(packet + 1, packet[1], &v) == 0 && pc_precise_vertex(1) == NULL);
    pc_precise_pass(3);
    CHECK(class_total(3, PC_PRECISE_ALL) + class_total(3, PC_PRECISE_NO_ADDRESS) == 0);
    /* on and off again: the sink is the switch's while it is on, the software GPU's own after */
    CHECK(pc_precise_lookup_enable(1) == 0 && pc_precise_lookup_on() && pc_precise_enabled);
    CHECK(gpu_set_prim_sink(gpu_soft_sink, NULL) != gpu_soft_sink);
    gpu_select_install();
    CHECK(pc_precise_lookup_enable(0) == 0 && !pc_precise_lookup_on() && !pc_precise_enabled);
    CHECK(gpu_set_prim_sink(gpu_soft_sink, NULL) == gpu_soft_sink);
    ot(packet, n);
    CHECK(pc_precise_lookup_stats()->calls == 0);
}

/* ---- classes ---------------------------------------------------------------------------------------------------------------- */

static void case_classes(void) {
    static u32 pk[32][3][16];
    static u32 two[32], up[40], straight[16];
    static char text[1 << 16];
    const PcPreciseStats *st = pc_precise_lookup_stats();
    PcPrecisePrim prim;
    FILE *f;
    u32 code, kind, i, n, at;
    s32 tag = 1;
    size_t got;

    gpu_select_reset();
    gpu_select_install();
    CHECK(pc_precise_lookup_enable(1) == 0);
    set_env();
    pc_precise_pass(3);
    /* per code: a polygon with every corner planted, one with some (corner 0 and the last), one with none */
    for (code = 0x20; code < 0x40; code++) {
        u32 corners = (code & 0x08u) ? 4u : 3u;

        for (kind = 0; kind < 3; kind++) {
            u32 *w = pk[code - 0x20][kind];
            u32 expect = kind == 0 ? (1u << corners) - 1u : kind == 1 ? 1u | 1u << (corners - 1u) : 0u;

            n = polygon(w, code, 16u + code);
            for (i = 0; i < corners; i++) {
                if (expect & (1u << i)) {
                    plant(w + corner_at(code, i), w[corner_at(code, i)], tag + (s32)i);
                }
            }
            pc_precise_polygon(w, w, n, &prim);         /* the answer, asked for directly */
            CHECK(prim.corners == corners && prim.exact == expect && prim.cls == (u32)kind);
            for (i = 0; i < corners; i++) {
                CHECK((expect & (1u << i)) ? is_tag(prim.id[i], tag + (s32)i) : prim.id[i] == 0);
            }
            ot(w, n);                                   /* and through the walker's sink: counted a second time */
            tag += 4;
        }
        CHECK(st->polygons[3][code - 0x20][PC_PRECISE_ALL] == 2 && st->polygons[3][code - 0x20][PC_PRECISE_SOME] == 2);
        CHECK(st->polygons[3][code - 0x20][PC_PRECISE_NONE] == 2 && st->polygons[3][code - 0x20][PC_PRECISE_NO_ADDRESS] == 0);
        CHECK(st->pattern[code - 0x20][1u | 1u << (corners - 1u)] == 2);
    }
    CHECK(st->calls == 32u * 3u * 2u && st->corners[3] == 2u * 3u * (16u * 3u + 16u * 4u));
    CHECK(st->exact[3] == 2u * (16u * (3u + 2u) + 16u * (4u + 2u)) && st->overflow == 0 && st->no_table == 0 && st->expired == 0);
    CHECK(st->whole[3][3] == 4u * 2u * (2u + 4u) && st->whole[3][0] == 4u * 2u * (1u + 3u));    /* 2Ch..2Fh: four quad codes; 20h..23h: triangles */

    /* a packet of two commands: a rectangle, then a quad whose corners are recorded at their own addresses in the packet */
    pc_precise_pass(5);
    two[0] = CMD(0x60, 0x112233);
    two[1] = XY(100, 100);
    two[2] = XY(8, 8);
    n = 3 + polygon(two + 3, 0x3C, 60);
    for (i = 0; i < 4; i++) {
        at = 3 + corner_at(0x3C, i);
        plant(two + at, two[at], 900 + (s32)i);
    }
    plant(two + 1, two[1], 950);                        /* a record on a rectangle's word changes nothing: not a polygon */
    ot(two, n);
    CHECK(class_total(5, PC_PRECISE_ALL) == 1 && st->polygons[5][0x3C - 0x20][PC_PRECISE_ALL] == 1 && st->corners[5] == 4 && st->exact[5] == 4);
    pc_precise_polygon(two + 3, two + 3, n - 3, &prim);
    CHECK(prim.cls == PC_PRECISE_ALL && is_tag(prim.id[0], 900) && is_tag(prim.id[3], 903));

    /* written straight to GP0: no address, whatever is recorded at the words' place */
    pc_precise_pass(6);
    n = polygon(straight, 0x28, 40);
    for (i = 0; i < 4; i++) {
        plant(straight + corner_at(0x28, i), straight[corner_at(0x28, i)], 700 + (s32)i);
    }
    (void)gpu_select_gp0(straight, n);
    CHECK(class_total(6, PC_PRECISE_NO_ADDRESS) == 1 && class_total(6, PC_PRECISE_ALL) == 0 && st->exact[6] == 0 && st->corners[6] == 4);
    CHECK(st->whole[6][2] == 4);

    /* an upload through the sink: its data words look like quads and are recorded as corners; none is looked up, in the packet of
     * the command or in the next one; the polygon behind the data in that packet is */
    pc_precise_pass(7);
    up[0] = 0xA0000000u;
    up[1] = XY(700, 10);
    up[2] = XY(8, 4);                                   /* 32 pixels: 16 data words */
    for (i = 0; i < 16; i++) {
        up[3 + i] = CMD(0x2C, 0x000001u * i);
        plant(up + 3 + i, up[3 + i], 500 + (s32)i);
    }
    n = polygon(up + 19, 0x20, 30);
    plant(up + 19 + 1, up[19 + 1], 600);
    ot(up, 3 + 6);
    ot(up + 9, 10 + n);
    CHECK(class_total(7, PC_PRECISE_SOME) == 1 && st->polygons[7][0][PC_PRECISE_SOME] == 1 && st->corners[7] == 3 && st->exact[7] == 1);
    CHECK(class_total(7, PC_PRECISE_ALL) + class_total(7, PC_PRECISE_NONE) + class_total(7, PC_PRECISE_NO_ADDRESS) == 0);

    /* a word the game changed after the GTE stored it (a CPU overwrite): whole-pixel */
    pc_precise_pass(8);
    n = polygon(straight, 0x20, 80);
    for (i = 0; i < 3; i++) {
        plant(straight + corner_at(0x20, i), straight[corner_at(0x20, i)], 800 + (s32)i);
    }
    straight[corner_at(0x20, 1)] ^= 0x00010000u;
    ot(straight, n);
    CHECK(st->polygons[8][0][PC_PRECISE_SOME] == 1 && st->exact[8] == 2 && st->pattern[0][5] == 3);     /* two of pass 3 (corners 0 and 2), and this one */

    /* the report: one line per stage, per code, per pattern, the table */
    f = tmpfile();
    CHECK(f != NULL);
    pc_precise_lookup_report(f);
    rewind(f);
    got = fread(text, 1, sizeof(text) - 1, f);
    text[got] = 0;
    fclose(f);
    CHECK(strstr(text, "precise: stage 3: polygons 192 (all=64, some=64, none=64, no address=0); corners exact=352 of 672 (523 permille);") != NULL);
    CHECK(strstr(text, "precise: stage 3 code 2Ch: all=2 some=2 none=2 no address=0\n") != NULL);
    CHECK(strstr(text, "precise: stage 6: polygons 1 (all=0, some=0, none=0, no address=1); corners exact=0 of 4 (0 permille);") != NULL);
    CHECK(strstr(text, "precise: some exact: code 20h, corners 1010 (corner 0 first): 3\n") != NULL);
    CHECK(strstr(text, "precise: some exact: code 2Ch, corners 1001 (corner 0 first): 2\n") != NULL);
    CHECK(strstr(text, "; overflow=0 no table=0 expired=0; lookups=") != NULL && strstr(text, "precise: trace:") == NULL);
    fputs(text, stdout);
    CHECK(pc_precise_lookup_enable(0) == 0);
}

/* ---- stale ------------------------------------------------------------------------------------------------------------------ */

static void case_stale(void) {
    static u32 a[16];
    const PcPreciseStats *st = pc_precise_lookup_stats();
    PcPrecisePrim prim, first, second;
    u32 n, i, frames;

    gpu_select_reset();
    gpu_select_install();
    CHECK(pc_precise_lookup_enable(1) == 0);
    set_env();
    n = polygon(a, 0x28, 50);
#define PLANT_ALL(tag) do { for (i = 0; i < 4; i++) { plant(a + corner_at(0x28, i), a[corner_at(0x28, i)], (tag) + (s32)i); } } while (0)
#define ASK() pc_precise_polygon(a, a, n, &prim)
    PLANT_ALL(10);
    pass_add(1);                        /* the pass count moves between construction and the walk: still this pass's records */
    ASK();
    CHECK(prim.cls == PC_PRECISE_ALL && is_tag(prim.id[2], 12));
    first = prim;
    /* the game's bank flip: a new pass. The same address with the same word has no exact place */
    bank_flip();
    ASK();
    CHECK(prim.cls == PC_PRECISE_NONE && prim.exact == 0 && prim.id[0] == 0);
    CHECK(is_tag(first.id[0], 10) && is_tag(first.id[3], 13));          /* the frame before stays readable by its ids */
    /* two passes without a bank flip (an idle pass in between) */
    PLANT_ALL(20);
    ASK();
    CHECK(prim.cls == PC_PRECISE_ALL && is_tag(prim.id[1], 21));
    second = prim;
    pass_add(2);
    ASK();
    CHECK(prim.cls == PC_PRECISE_NONE);
    /* a load or a state change: pc_precise_clear */
    PLANT_ALL(30);
    ASK();
    CHECK(prim.cls == PC_PRECISE_ALL && is_tag(prim.id[3], 33));
    pc_precise_clear();
    ASK();
    CHECK(prim.cls == PC_PRECISE_NONE);
    /* three epochs have begun since `first` was given (the bank flip, the idle passes, the clear) and no list owns it: its ids
     * are refused; `second`'s epoch is the oldest that answers */
    frames = st->frames;
    CHECK(frames >= 3 && st->expired == 0);
    CHECK(pc_precise_vertex(first.id[0]) == NULL && pc_precise_vertex(first.id[3]) == NULL && st->expired == 2);
    CHECK(is_tag(second.id[0], 20) && is_tag(second.id[3], 23));
    /* one more frame: `second` goes too; nothing ever answers with another record */
    bank_flip();
    PLANT_ALL(40);
    ASK();
    CHECK(prim.cls == PC_PRECISE_ALL && st->frames == frames + 1);
    CHECK(pc_precise_vertex(second.id[0]) == NULL && is_tag(prim.id[0], 40) && !is_tag(second.id[0], 40));
    /* off and on: every id given before is refused, the records are gone */
    first = prim;
    CHECK(pc_precise_lookup_enable(0) == 0 && pc_precise_vertex(first.id[0]) == NULL);
    CHECK(pc_precise_lookup_enable(1) == 0);
    CHECK(pc_precise_vertex(first.id[0]) == NULL && pc_precise_vertex(first.id[3]) == NULL);
    ASK();
    CHECK(prim.cls == PC_PRECISE_NONE);
    PLANT_ALL(50);
    ASK();
    CHECK(prim.cls == PC_PRECISE_ALL && is_tag(prim.id[0], 50) && prim.id[0] != first.id[0] && pc_precise_vertex(first.id[0]) == NULL);
    CHECK(pc_precise_vertex(0) == NULL && pc_precise_vertex(prim.id[3] + 1u) == NULL && pc_precise_vertex(0xFFFFFFF0u) == NULL);
    CHECK(pc_precise_lookup_enable(0) == 0);
#undef PLANT_ALL
#undef ASK
}

/* ---- bounds ----------------------------------------------------------------------------------------------------------------- */

static void case_bounds(void) {
    static u32 a[3][16];
    const PcPreciseStats *st = pc_precise_lookup_stats();
    PcPrecisePrim p[3], q;
    u32 n = 0, k, i;
    uint64_t overflow;

    gpu_select_reset();
    gpu_select_install();
    set_env();
    pc_precise_lookup_capacity(8);
    CHECK(pc_precise_lookup_enable(1) == 0 && st->capacity == 8);
    for (k = 0; k < 3; k++) {
        n = polygon(a[k], 0x28, 30u + 20u * k);
        for (i = 0; i < 4; i++) {
            plant(a[k] + corner_at(0x28, i), a[k][corner_at(0x28, i)], (s32)(100u * k + i));
        }
    }
    pc_precise_polygon(a[0], a[0], n, &p[0]);
    pc_precise_polygon(a[1], a[1], n, &p[1]);
    CHECK(p[0].cls == PC_PRECISE_ALL && p[1].cls == PC_PRECISE_ALL && st->overflow == 0 && st->largest_kept == 8);
    pc_precise_polygon(a[2], a[2], n, &p[2]);           /* the table is full: whole-pixel, counted, and nothing given before is touched */
    CHECK(p[2].cls == PC_PRECISE_NONE && p[2].exact == 0 && p[2].id[0] == 0 && p[2].id[3] == 0 && st->overflow == 4);
    CHECK(st->whole[PC_PRECISE_STAGES][2] == 4);
    for (k = 0; k < 2; k++) {
        for (i = 0; i < 4; i++) {
            CHECK(is_tag(p[k].id[i], (s32)(100u * k + i)));
        }
    }
    /* a frame later the two frames' eight records are still kept (the list of the frame before may be drawn): still no room */
    bank_flip();
    plant(a[2] + 1, a[2][1], 300);
    pc_precise_polygon(a[2], a[2], n, &q);
    CHECK(q.cls == PC_PRECISE_NONE && st->overflow == 5 && is_tag(p[0].id[0], 0));
    bank_flip();
    plant(a[2] + 1, a[2][1], 301);
    pc_precise_polygon(a[2], a[2], n, &q);
    CHECK(q.cls == PC_PRECISE_NONE && st->overflow == 6);
    /* the third frame after: the first eight are no longer kept, there is room, and the old ids are refused, not answered anew */
    bank_flip();
    plant(a[2] + 1, a[2][1], 302);
    pc_precise_polygon(a[2], a[2], n, &q);
    CHECK(q.cls == PC_PRECISE_SOME && q.exact == 1 && is_tag(q.id[0], 302) && st->overflow == 6);
    CHECK(pc_precise_vertex(p[0].id[0]) == NULL && pc_precise_vertex(p[1].id[3]) == NULL && !is_tag(p[0].id[0], 302));
    overflow = st->overflow;
    CHECK(pc_precise_lookup_enable(0) == 0);

    /* no table: the allocation failed */
    pc_precise_lookup_capacity(0);
    CHECK(pc_precise_lookup_enable(1) == -1 && pc_precise_lookup_on() && st->capacity == 0 && st->no_table == 0);
    for (i = 0; i < 4; i++) {
        plant(a[0] + corner_at(0x28, i), a[0][corner_at(0x28, i)], 400 + (s32)i);
    }
    ot(a[0], n);
    pc_precise_polygon(a[0], a[0], n, &q);
    CHECK(q.cls == PC_PRECISE_NONE && q.id[0] == 0 && st->no_table == 8 && st->overflow == overflow && pc_precise_vertex(1) == NULL);
    CHECK(pc_precise_lookup_enable(0) == 0);
    pc_precise_lookup_capacity(PC_PRECISE_TABLE_VERTICES);
    CHECK(pc_precise_lookup_enable(1) == 0 && st->capacity == PC_PRECISE_TABLE_VERTICES);
    CHECK(pc_precise_lookup_enable(0) == 0);
    printf("precise: bounds: a table of 8: 6 corners counted as overflow; no table: 8 corners counted\n");
}

/* ---- the random streams ----------------------------------------------------------------------------------------------------- */

#define MAX_WORDS 200000u
#define MAX_OPS 8000u
#define MAX_POLYS 3000u

enum { OP_OT, OP_GP0, OP_GP1, OP_READ, OP_PLANT, OP_PASS, OP_BANK, OP_CLEAR, OP_POKE, OP_MODE, OP_MARK };

typedef struct {
    u8 kind;
    u32 at, n;      /* OP_OT, OP_GP0: pool words; OP_PLANT: the word's place, n: the word planted; OP_POKE: the place, n: the new word */
    u32 word;       /* OP_GP1; OP_PASS: how many; OP_PLANT: the tag; OP_MODE: the mode */
} Op;

/* a polygon of the stream, as the test's own model expects it */
typedef struct {
    u32 op;             /* the OP_OT / OP_GP0 that sends it */
    u32 at;             /* its first word in the pool */
    u8 code, corners;
    u8 straight;        /* sent by GP0: no address */
    u8 expect;          /* the corners the model says are exact when it is sent */
    s32 tag[4];         /* the record's number per exact corner */
    u32 frame;
} Poly;

static u32 pool[MAX_WORDS];
static Op ops[MAX_OPS];
static Poly polys[MAX_POLYS];
static u32 n_pool, n_ops, n_polys, rnd_state;

/* the model of the record's rules (docs/design-2.0/gte-record.md), kept apart from record.c: what is recorded where, and what
 * clears it. Like the record it looks at the bank and the pass count only when it is used. */
static struct {
    u32 word[MAX_WORDS];
    s32 tag[MAX_WORDS];
    u8 live[MAX_WORDS];
    u32 bank, pass;         /* as the model last saw them */
    u32 now_bank, now_pass;
} model;

static void model_clear(void) {
    memset(model.live, 0, sizeof(model.live));
    model.bank = model.now_bank;
    model.pass = model.now_pass;
}

static void model_sync(void) {
    if (model.bank != model.now_bank || ((model.now_pass - model.pass) & 0xFFFFu) > 1u) {
        model_clear();
    }
}

static u32 rnd(void) {
    rnd_state ^= rnd_state << 13;
    rnd_state ^= rnd_state >> 17;
    rnd_state ^= rnd_state << 5;
    return rnd_state;
}

static u32 below(u32 n) {
    return (rnd() >> 8) % n;
}

static u32 put(u32 word) {
    CHECK(n_pool < MAX_WORDS);
    pool[n_pool] = word;
    return n_pool++;
}

static void add_op(u8 kind, u32 at, u32 n, u32 word) {
    CHECK(n_ops < MAX_OPS);
    ops[n_ops].kind = kind;
    ops[n_ops].at = at;
    ops[n_ops].n = n;
    ops[n_ops].word = word;
    n_ops++;
}

static u32 vertex(void) {
    return XY((s32)below(400) - 40, (s32)below(300) - 30);
}

/* a random polygon's words into the pool; returns its first word's place */
static u32 put_polygon(u32 code) {
    u32 corners = (code & 0x08u) ? 4u : 3u, tex = (code >> 2) & 1u, shaded = (code >> 4) & 1u;
    u32 at = put(CMD(code, rnd() & 0xFFFFFFu)), i;

    for (i = 0; i < corners; i++) {
        if (i != 0 && shaded) {
            put(rnd() & 0xFFFFFFu);
        }
        put(vertex());
        if (tex) {
            put(i == 1 ? ((below(2) ? 0x0148u : 0x0008u) << 16) | (rnd() & 0xFFFFu) : rnd() & 0xFFFFu);
        }
    }
    return at;
}

static void put_other(void) {
    switch (below(5)) {
    case 0:
        put(CMD(0x60 + 4 * below(2), rnd() & 0xFFFFFFu));      /* a rectangle, plain or textured */
        put(vertex());
        if (pool[n_pool - 2] & 0x04000000u) {
            put(rnd() & 0xFFFFu);
        }
        put(XY(1 + below(40), 1 + below(40)));
        break;
    case 1:
        put(CMD(0x40, rnd() & 0xFFFFFFu));                      /* a line */
        put(vertex());
        put(vertex());
        break;
    case 2:
        put(CMD(0x48, rnd() & 0xFFFFFFu));                      /* a polyline */
        put(vertex());
        put(vertex());
        put(vertex());
        put(0x55555555u);
        break;
    case 3:
        put(0x80000000u);                                       /* a copy */
        put(XY(below(300), below(200)));
        put(XY(600 + below(300), below(200)));
        put(XY(1 + below(16), 1 + below(16)));
        break;
    default:
        put(CMD(0x02, rnd() & 0xFFFFFFu));                      /* a fill */
        put(XY(below(20) * 16, below(200)));
        put(XY(16 + below(4) * 16, 1 + below(30)));
        break;
    }
}

/* the polygon at pool[at], sent by the op being built: the model's answer for it */
static void expect_polygon(u32 at, int straight, u32 frame) {
    Poly *p;
    u32 code = pool[at] >> 24, i;

    CHECK(n_polys < MAX_POLYS);
    p = &polys[n_polys++];
    memset(p, 0, sizeof(*p));
    p->op = n_ops;
    p->at = at;
    p->code = (u8)code;
    p->corners = (code & 0x08u) ? 4u : 3u;
    p->straight = (u8)straight;
    p->frame = frame;
    if (straight) {
        return;
    }
    model_sync();
    for (i = 0; i < p->corners; i++) {
        u32 w = at + corner_at(code, i);

        if (model.live[w] && model.word[w] == pool[w]) {
            p->expect |= (u8)(1u << i);
            p->tag[i] = model.tag[w];
        }
    }
}

/* One stream: frames in the game's order (the pass count moves, the flip, the walk of the packets built in the pass before, the
 * bank flip, the next packets are built and their corners recorded), with the events of the head. `modes`: changes of renderer
 * too (the Vulkan cases). `regular`: only whole frames, every packet with at least one recorded polygon (the `kept` case); 2: the
 * same with a flip only in every `stride`-th pass (3 to 5 by the seed), so one display frame holds that many passes. */
static void make_stream(u32 seed, int modes, int regular, GpuSelectMode mode0) {
    u32 frames = regular == 2 ? 30 : 5 + (regular ? 3 : below(5));
    u32 stride = regular == 2 ? 3 + seed % 3 : 1;
    u32 f, k, i;
    s32 tag = 1;
    u32 walk_at[160], walk_n[160], walks, again_at[8], again_n[8], agains = 0;
    u8 walk_data[160];      /* the packet is upload data: no command in it */
    GpuSelectMode mode = mode0;

    rnd_state = seed * 2654435761u + 12345u;
    if (rnd_state == 0) {
        rnd_state = 1;
    }
    n_pool = n_ops = n_polys = 0;
    memset(&model, 0, sizeof(model));
    walks = 0;
    for (f = 0; f <= frames; f++) {
        /* the walk of what the pass before built (nothing in the first frame) */
        add_op(OP_PASS, 0, 0, 1);
        model.now_pass++;
        if (f % stride == 0) {
            add_op(OP_GP1, 0, 0, 0x05000000u | (((f / stride) & 1u) * 240u) << 10);
        }
        add_op(OP_MARK, 0, 0, f);
        if (!regular && below(3) == 0) {
            u32 at = put(0xE1000000u | 0x0400u | (below(2) << 9));

            put(0xE2000000u | (below(4) == 0 ? 0x0421u : 0u));
            put(0xE5000000u | below(8) | (below(8) << 11));
            add_op(OP_GP0, at, 3, 0);
        }
        if (!regular && below(4) == 0) {            /* a polygon written straight to GP0 */
            u32 at = put_polygon(0x20 + below(32));

            expect_polygon(at, 1, f);
            add_op(OP_GP0, at, n_pool - at, 0);
        }
        for (k = 0; k < walks; k++) {
            u32 at = walk_at[k], end = walk_data[k] ? at : at + walk_n[k], w = at;

            /* the polygons of this packet, in order (an upload's data is skipped as the GPU skips it: the generator never puts a
             * polygon behind upload data in one packet) */
            while (w < end) {
                u32 code = pool[w] >> 24;

                if ((code >> 5) == 1) {
                    expect_polygon(w, 0, f);
                    w += corner_at(code, ((code & 0x08u) ? 3u : 2u)) + 1u + ((code >> 2) & 1u);
                } else if ((code >> 5) == 5) {
                    break;
                } else if (code == 0x48) {
                    w += 5;
                } else if ((code >> 5) == 3) {
                    w += (code & 0x04u) ? 4u : 3u;
                } else if (code == 0x40 || code == 0x02) {
                    w += 3;
                } else if (code == 0x80) {
                    w += 4;
                } else {
                    CHECK(0);   /* the generator made a command this loop does not know */
                }
            }
            add_op(OP_OT, at, walk_n[k], 0);
            if (!regular && below(40) == 0) {
                u32 at2 = put(0xC0000000u);

                put(XY(below(300), below(200)));
                put(XY(2, 1));
                add_op(OP_GP0, at2, 3, 0);
                add_op(OP_READ, 0, 0, 0);
            }
            if (modes && below(60) == 0) {
                mode = mode == GPU_SELECT_SOFT ? mode0 : below(3) == 0 ? GPU_SELECT_SOFT : mode == GPU_SELECT_SHADOW ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW;
                add_op(OP_MODE, 0, 0, (u32)mode);
            }
        }
        /* the end of the pass: the bank flips (not after an idle pass), then the next pass builds its packets */
        if (regular || below(8) != 0) {
            add_op(OP_BANK, 0, 0, 0);
            model.now_bank ^= 1u;
        } else if (below(2) == 0) {
            add_op(OP_PASS, 0, 0, 1);               /* an idle pass on top: two passes without a bank flip */
            model.now_pass++;
        }
        if (f == frames) {
            break;
        }
        walks = 0;
        /* some of the last frame's packets are walked again, at the same place with the same words, and nothing is recorded anew */
        for (k = 0; k < agains && !regular; k++) {
            walk_at[walks] = again_at[k];
            walk_data[walks] = 0;
            walk_n[walks++] = again_n[k];
        }
        agains = 0;
        for (k = 0; k < 10 + below(regular ? 6 : 30); k++) {
            u32 at = n_pool, code;

            CHECK(walks < 150);
            if (!regular && below(12) == 0) {       /* an upload: the command in one packet, the data in the next ones, shaped like quads */
                u32 w = 2 + 2 * below(8), h = 1 + below(6), data = (w * h + 1u) / 2u, cut;

                put(0xA0000000u);
                put(XY(640 + below(300), below(400)));
                put(XY(w, h));
                walk_at[walks] = at;
                walk_data[walks] = 0;
                walk_n[walks++] = 3;
                at = n_pool;
                for (i = 0; i < data; i++) {
                    u32 d = put(CMD(0x2C, rnd() & 0xFFFFu));

                    add_op(OP_PLANT, d, pool[d], (u32)tag);     /* recorded like a corner: must not be looked up */
                    model_sync();
                    model.live[d] = 1;
                    model.word[d] = pool[d];
                    model.tag[d] = tag++;
                }
                cut = data > 1 ? 1 + below(data - 1) : data;
                walk_at[walks] = at;
                walk_data[walks] = 1;
                walk_n[walks++] = cut;
                if (cut < data) {
                    walk_at[walks] = at + cut;
                    walk_data[walks] = 1;
                    walk_n[walks++] = data - cut;
                }
                continue;
            }
            if (!regular && below(4) == 0) {
                put_other();
            }
            code = 0x20 + below(32);
            {
                u32 pat = put_polygon(code), corners = (code & 0x08u) ? 4u : 3u;
                u32 how = regular ? 1u + below(2) : below(4);     /* 0: none recorded, 1: all, 2 and 3: some */

                for (i = 0; i < corners; i++) {
                    u32 w = pat + corner_at(code, i);

                    if (how == 1 || (how >= 2 && (i == 0 || below(2) != 0))) {
                        u32 word = pool[w];

                        if (!regular && below(25) == 0) {
                            word ^= 0x00010000u;        /* the GTE stored another word than the packet holds now */
                        }
                        add_op(OP_PLANT, w, word, (u32)tag);
                        model_sync();
                        model.live[w] = 1;
                        model.word[w] = word;
                        model.tag[w] = tag++;
                    }
                }
            }
            if (!regular && below(6) == 0) {
                put_other();
            }
            walk_at[walks] = at;
            walk_data[walks] = 0;
            walk_n[walks++] = n_pool - at;
            if (!regular && below(10) == 0 && agains < 8) {
                again_at[agains] = at;
                again_n[agains++] = n_pool - at;
            }
        }
        if (!regular && below(10) == 0) {           /* a load, a state change */
            add_op(OP_CLEAR, 0, 0, 0);
            model_sync();
            model_clear();
        }
    }
}

static void stream_fail(u32 seed, u32 op, const char *text) {
    printf("precise: FAIL seed %u at call %u of %u: %s\n", seed, op, n_ops, text);
    exit(1);
}

/* ---- twin ------------------------------------------------------------------------------------------------------------------- */

static u32 fnv(u32 h, u32 v) {
    u32 i;

    for (i = 0; i < 4; i++) {
        h = (h ^ ((v >> (8 * i)) & 0xFFu)) * 16777619u;
    }
    return h;
}

static u32 tap_hash;
static uint64_t tap_words;

/* every word that reaches the software GPU, with its framing */
static void on_tap(int kind, const u32 *words, u32 count, void *user) {
    u32 i;

    (void)user;
    tap_hash = fnv(fnv(tap_hash, (u32)kind), count);
    for (i = 0; words != NULL && i < count; i++) {
        tap_hash = fnv(tap_hash, words[i]);
        tap_words++;
    }
}

/* everything the software GPU holds between two commands that can be asked for, the switch's counters, the words so far */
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
    return fnv(fnv(h, (u32)gpu_select_mode()), tap_hash);
}

/* What the Vulkan renderer was given in the frame that just ended: the previous list, entry by entry (kind, code, state, words,
 * where it came from), without the ids. Also checks the ids against the model: `seen` counts the corners with a record. The list
 * is kept (the previous one), so every id in it answers, whatever the recorder cleared meanwhile. */
static u32 list_hash(u32 seed, u32 op, u32 *seen) {
    const FrameListInfo *info = framelist_info(1);
    u32 h = fnv(fnv(2166136261u, info->state), info->entries), i, k, c;

    for (i = 0; i < info->entries; i++) {
        const FrameListEntry *e = framelist_entry(1, i);
        const u32 *w = framelist_words(1, e);

        h = fnv(fnv(fnv(h, e->kind), e->code), e->count);
        for (k = 0; k < 6; k++) {
            h = fnv(h, e->env[k]);
        }
        for (k = 0; k < e->count; k++) {
            h = fnv(h, w[k]);
        }
        h = fnv(h, e->source != NULL ? (u32)(e->source - pool) : 0xFFFFFFFFu);
        if (e->kind != FRAMELIST_DRAW || (e->code >> 5) != 1) {
            CHECK(e->record[0] == 0 && e->record[1] == 0 && e->record[2] == 0 && e->record[3] == 0);
            continue;
        }
        if (!pc_precise_lookup_on()) {
            CHECK(e->record[0] == 0 && e->record[1] == 0 && e->record[2] == 0 && e->record[3] == 0);
            continue;
        }
        /* the model's polygon for this entry: by its place in the pool (an entry keeps its source); straight ones have none */
        if (e->source == NULL) {
            CHECK(e->record[0] == 0 && e->record[1] == 0 && e->record[2] == 0 && e->record[3] == 0);
            continue;
        }
        for (k = 0; k < n_polys; k++) {
            u32 j = k;

            if (!polys[j].straight && pool + polys[j].at == e->source && polys[j].op < op) {
                /* the latest sending of that place before this flip: a packet walked again is found again, later */
                u32 best = j, m;

                for (m = j + 1; m < n_polys && polys[m].op < op; m++) {
                    if (!polys[m].straight && polys[m].at == polys[j].at) {
                        best = m;
                    }
                }
                j = best;
                for (c = 0; c < polys[j].corners; c++) {
                    if (e->record[c] == 0) {
                        if (polys[j].expect & (1u << c)) {
                            stream_fail(seed, op, "a kept polygon's corner has no id where the model has a record");
                        }
                    } else if (!(polys[j].expect & (1u << c))) {
                        stream_fail(seed, op, "a kept polygon's corner has an id where the model has no record");
                    } else if (pc_precise_vertex(e->record[c]) == NULL) {
                        stream_fail(seed, op, "an id of a kept list is refused");
                    } else if (!is_tag(e->record[c], polys[j].tag[c])) {
                        stream_fail(seed, op, "a kept polygon's id gives another corner's record");
                    } else {
                        (*seen)++;
                    }
                }
                break;
            }
        }
        if (k == n_polys) {
            stream_fail(seed, op, "a kept polygon is none of the stream's");
        }
    }
    return h;
}

static void case_twin(const char *name, u32 first, u32 count) {
    GpuSelectMode mode0 = mode_of(name);
    static u16 final[PIXELS];
    static u32 ref_sig[MAX_OPS], ref_ret[MAX_OPS];
    const PcPreciseStats *st = pc_precise_lookup_stats();
    double seconds[2] = {0, 0};
    uint64_t polygons = 0, by_class[PC_PRECISE_CLASSES] = {0, 0, 0, 0}, words = 0;
    u32 seed, seen = 0, lists = 0;
    int vk = mode0 != GPU_SELECT_SOFT;

    gpu_soft_set_tap(on_tap, NULL);
    for (seed = first; seed < first + count; seed++) {
        u32 run;

        make_stream(seed, vk, 0, mode0);
        for (run = 0; run < 2; run++) {
            PcPreciseStats before = *st;
            uint64_t want[PC_PRECISE_CLASSES] = {0, 0, 0, 0};
            clock_t t0 = clock();
            u32 i, k;

            memset(g_scratch, 0, 4);
            gpu_select_reset();
            to_mode(GPU_SELECT_SOFT);
            gpu_select_framelist(0, 0);
            gpu_select_reset();
            to_mode(mode0);
            gpu_select_install();
            gpu_select_framelist(vk, 1);    /* with the check: every list is drawn again at its flip, and that is not looked up again */
            CHECK(pc_precise_lookup_enable((int)run) == 0);
            pc_precise_pass(9);
            tap_hash = 2166136261u;
            tap_words = 0;
            set_env();
            for (i = 0; i < n_ops; i++) {
                const Op *o = &ops[i];
                u32 ret = 0, sig;

                switch (o->kind) {
                case OP_OT:
                    ot(pool + o->at, o->n);
                    break;
                case OP_GP0:
                    ret = gpu_select_gp0(pool + o->at, o->n);
                    break;
                case OP_GP1:
                    if (vk && gpu_select_mode() != GPU_SELECT_SOFT) {
                        u32 h;

                        gpu_select_gp1(o->word);
                        h = list_hash(seed, i, &seen);    /* the frame that ended, as the Vulkan renderer was given it */
                        tap_hash = fnv(tap_hash, h);
                        lists++;
                    } else {
                        gpu_select_gp1(o->word);
                    }
                    break;
                case OP_READ:
                    ret = gpu_select_gpuread();
                    break;
                case OP_PLANT:
                    plant(pool + o->at, o->n, (s32)o->word);
                    break;
                case OP_PASS:
                    pass_add(o->word);
                    break;
                case OP_BANK:
                    bank_flip();
                    break;
                case OP_CLEAR:
                    if (pc_precise_enabled) {       /* as the GTE's own call: only while the record is on */
                        pc_precise_clear();
                    }
                    break;
                case OP_MODE:
                    to_mode((GpuSelectMode)o->word);
                    break;
                default:
                    break;
                }
                sig = signature();
                if (run == 0) {
                    ref_ret[i] = ret;
                    ref_sig[i] = sig;
                } else if (ret != ref_ret[i] || sig != ref_sig[i]) {
                    char text[200];

                    snprintf(text, sizeof(text), "the lookup on: the call (kind %u) answers 0x%08X (off: 0x%08X); the words, the state and the "
                             "counters are %s", o->kind, ret, ref_ret[i], sig == ref_sig[i] ? "equal" : "different");
                    stream_fail(seed, i, text);
                }
            }
            if (run == 0) {
                memcpy(final, gpu_select_vram(), sizeof(final));
                CHECK(st->calls == before.calls && st->ids == before.ids && !pc_precise_enabled);
                words += tap_words;
            } else {
                const u16 *got = gpu_select_vram();
                u32 p;

                for (p = 0; p < PIXELS && got[p] == final[p]; p++) {
                }
                if (p < PIXELS) {
                    char text[120];

                    snprintf(text, sizeof(text), "the lookup on: the VRAM differs from the run with it off, first at (%u, %u)", p % 1024u, p / 1024u);
                    stream_fail(seed, n_ops, text);
                }
                /* the classes counted against the model's */
                for (k = 0; k < n_polys; k++) {
                    const Poly *q = &polys[k];
                    u32 all = (1u << q->corners) - 1u;

                    want[q->straight ? PC_PRECISE_NO_ADDRESS : q->expect == all ? PC_PRECISE_ALL : q->expect != 0 ? PC_PRECISE_SOME : PC_PRECISE_NONE]++;
                }
                for (k = 0; k < PC_PRECISE_CLASSES; k++) {
                    uint64_t got_k = class_total(9, k);
                    uint64_t was = 0;
                    u32 code;

                    for (code = 0; code < 32; code++) {
                        was += before.polygons[9][code][k];
                    }
                    if (got_k - was != want[k]) {
                        char text[160];

                        snprintf(text, sizeof(text), "class %u: %llu polygons counted, the model has %llu", k, (unsigned long long)(got_k - was),
                                 (unsigned long long)want[k]);
                        stream_fail(seed, n_ops, text);
                    }
                    by_class[k] += want[k];
                }
                polygons += n_polys;
                CHECK(st->overflow == 0 && st->no_table == 0);
            }
            seconds[run] += (double)(clock() - t0) / CLOCKS_PER_SEC;
            CHECK(pc_precise_lookup_enable(0) == 0);
        }
    }
    gpu_soft_set_tap(NULL, NULL);
    /* a run that looked at nothing is a failure */
    CHECK(polygons > 20u * count && by_class[0] > 0 && by_class[1] > 0 && by_class[2] > 0 && by_class[3] > 0 && words > 100u * count);
    if (vk) {
        CHECK(lists > 4u * count && seen > 10u * count);
    }
    printf("precise: twin %s seeds %u..%u: %u streams twice, %llu words to the software GPU a run, %llu polygons (all %llu, some %llu, none %llu, "
           "no address %llu) as the model has them; kept lists %u, corners read back by id %u, none refused; off %.2f s, on %.2f s: "
           "0 differences\n", name, first,
           first + count - 1, count, (unsigned long long)(words / count), (unsigned long long)polygons, (unsigned long long)by_class[0],
           (unsigned long long)by_class[1], (unsigned long long)by_class[2], (unsigned long long)by_class[3], lists, seen, seconds[0],
           seconds[1]);
}

/* ---- owned: the two clocks ---------------------------------------------------------------------------------------------------- */

static u32 own_a[6][16];
static u32 own_n;

/* The polygon own_a[k] with its four corners recorded as tag..tag+3, looked up as the sink switch does it. `entry`: the current
 * frame list gets an entry for it first (framelist_command, the switch's call); 0: the list's newest entry is not this polygon's
 * (a word that makes no entry was the last thing the list was given: what a list over its ceiling leaves, too). */
static void own_send(u32 k, s32 tag, int entry, PcPrecisePrim *out) {
    static const u32 env[6] = {0xE1000400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u};
    u32 i;

    for (i = 0; i < 4; i++) {
        plant(own_a[k] + corner_at(0x28, i), own_a[k][corner_at(0x28, i)], tag + (s32)i);
    }
    if (entry) {
        framelist_command(env, own_a[k], own_n, own_a[k]);
        CHECK(framelist_last() != NULL && framelist_last()->source == own_a[k]);
    } else {
        framelist_command(env, env, 1, NULL);
        CHECK(framelist_last() == NULL);
    }
    pc_precise_polygon(own_a[k], own_a[k], own_n, out);
    if (entry) {
        memcpy(framelist_last()->record, out->id, sizeof(out->id));
    }
}

static int own_is(const PcPrecisePrim *p, s32 tag) {
    return p->cls == PC_PRECISE_ALL && is_tag(p->id[0], tag) && is_tag(p->id[1], tag + 1) && is_tag(p->id[2], tag + 2) && is_tag(p->id[3], tag + 3);
}

static int own_gone(const PcPrecisePrim *p) {
    return pc_precise_vertex(p->id[0]) == NULL && pc_precise_vertex(p->id[1]) == NULL && pc_precise_vertex(p->id[2]) == NULL &&
           pc_precise_vertex(p->id[3]) == NULL;
}

/* The original renderer with the frame-list option on keeps nothing by itself, so the lists are the test's to feed; the option
 * must be on for the lookup to ask the lists at all. */
static void own_begin(u32 capacity) {
    gpu_select_reset();
    gpu_select_install();
    gpu_select_framelist(1, 0);
    framelist_drop();
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && gpu_select_framelist_on() && framelist_info(0)->state == FRAMELIST_NONE);
    pc_precise_lookup_capacity(capacity);
    CHECK(pc_precise_lookup_enable(1) == 0);
}

static void case_owned(void) {
    const PcPreciseStats *st = pc_precise_lookup_stats();
    PcPrecisePrim first, p, q, last, full[2];
    uint64_t expired, overflow;
    u32 k, r, frames, number;

    for (k = 0; k < 6; k++) {
        own_n = polygon(own_a[k], 0x28, 20u + 20u * k);
    }

    /* 1. THE REVIEW'S SEQUENCE. An exact polygon in the current list, then passes of the game without a display flip: each one a
     * clear of the recorder followed by another addressed polygon. The first polygon's entry is in the list all along. */
    own_begin(PC_PRECISE_TABLE_VERTICES);
    framelist_begin();
    number = framelist_info(0)->number;
    CHECK(number != 0);
    own_send(0, 10, 1, &first);
    CHECK(own_is(&first, 10));
    frames = st->frames;
    for (r = 0; r < 7; r++) {
        bank_flip();                            /* a new pass: the recorder clears with the first corner projected in it */
        own_send(1 + r % 2, 100 + 10 * (s32)r, 1, &p);
        CHECK(own_is(&p, 100 + 10 * (s32)r));
        CHECK(st->frames == frames + r + 1);    /* the recorder's clock went on ... */
        CHECK(framelist_info(0)->number == number && framelist_entry(0, 0)->record[0] == first.id[0]);  /* ... the display's did not */
        CHECK(own_is(&first, 10));              /* and the list's first polygon still has its own corners */
    }
    CHECK(st->expired == 0 && st->overflow == 0);
    last = p;
    /* the flip: the list is the previous one, and is drawn while the next frame's passes clear the recorder again */
    framelist_flip(0x05000000u);
    CHECK(framelist_info(1)->number == number && own_is(&first, 10));
    for (r = 0; r < 4; r++) {
        bank_flip();
        own_send(3, 300 + 10 * (s32)r, 1, &p);
        CHECK(own_is(&first, 10) && own_is(&last, 160));
    }
    /* the second flip: no list holds it any more. `first` is far older than the epochs: refused, counted, for good. `p`, of the
     * list that is now the previous one, answers. */
    expired = st->expired;
    framelist_flip(0x05000000u);
    CHECK(own_gone(&first) && own_gone(&last) && st->expired == expired + 8);
    CHECK(own_is(&p, 330));
    CHECK(pc_precise_lookup_enable(0) == 0);

    /* 2. CLEARS WITH NO POLYGON LOOKED UP BETWEEN THEM are each an epoch, and an id asked for sees them. Nobody owns these. */
    own_begin(PC_PRECISE_TABLE_VERTICES);
    own_send(0, 20, 0, &q);
    CHECK(own_is(&q, 20));
    frames = st->frames;
    pc_precise_clear();
    pc_precise_clear();
    CHECK(own_is(&q, 20) && st->frames == frames + 2);          /* two epochs later: still its own record */
    pc_precise_clear();
    expired = st->expired;
    CHECK(own_gone(&q) && st->frames == frames + 3 && st->expired == expired + 4);      /* the third: over, with no polygon in between */
    /* the same seen by the next polygon instead: three clears in a row are three epochs, not one */
    own_send(1, 30, 0, &q);
    pc_precise_clear();
    pc_precise_clear();
    pc_precise_clear();
    own_send(2, 40, 0, &p);
    CHECK(own_gone(&q) && own_is(&p, 40));
    CHECK(pc_precise_lookup_enable(0) == 0);

    /* 3. A LIST DROPPED EARLY gives its ids up: at once when their epochs are over, else with them. */
    own_begin(PC_PRECISE_TABLE_VERTICES);
    framelist_begin();
    own_send(0, 50, 1, &first);
    for (r = 0; r < 4; r++) {
        bank_flip();
        own_send(1, 60 + 10 * (s32)r, 1, &last);
    }
    CHECK(own_is(&first, 50) && own_is(&last, 90));
    framelist_drop();
    CHECK(own_gone(&first));                    /* four epochs old and no list: gone with the drop */
    CHECK(own_is(&last, 90));                   /* of the epoch in hand: answers as an id nobody owns does */
    pc_precise_clear();
    pc_precise_clear();
    CHECK(own_is(&last, 90));
    pc_precise_clear();
    CHECK(own_gone(&last));
    /* a list begun again in the middle (a change of renderer): the list before it is gone, and the new one does not own its ids */
    framelist_begin();
    own_send(0, 70, 1, &first);
    for (r = 0; r < 3; r++) {
        bank_flip();
        own_send(1, 80, 1, &last);
    }
    CHECK(own_is(&first, 70));
    framelist_begin();
    CHECK(own_gone(&first) && own_is(&last, 80));
    framelist_drop();
    CHECK(pc_precise_lookup_enable(0) == 0);

    /* 4. A POLYGON NO LIST KEPT AN ENTRY FOR ends with its epochs, although a list is kept and owns the polygons around it. */
    own_begin(PC_PRECISE_TABLE_VERTICES);
    framelist_begin();
    own_send(0, 110, 1, &first);
    own_send(1, 120, 0, &q);
    CHECK(own_is(&first, 110) && own_is(&q, 120));
    for (r = 0; r < 3; r++) {
        CHECK(own_is(&q, 120));
        bank_flip();
        own_send(2, 130, 1, &p);
    }
    CHECK(own_is(&first, 110) && own_gone(&q) && own_is(&p, 130));
    framelist_drop();
    CHECK(pc_precise_lookup_enable(0) == 0);

    /* 5. BOUNDED. A table of 8 in a display frame of many passes: the list in hand owns the first eight records, every later
     * corner is a whole-pixel corner and counted, nothing given before is touched; two flips later there is room again. */
    own_begin(8);
    framelist_begin();
    own_send(0, 200, 1, &full[0]);
    own_send(1, 210, 1, &full[1]);
    CHECK(own_is(&full[0], 200) && own_is(&full[1], 210) && st->capacity == 8);
    overflow = st->overflow;
    for (r = 0; r < 6; r++) {
        bank_flip();
        own_send(2, 220, 1, &p);
        CHECK(p.cls == PC_PRECISE_NONE && p.id[0] == 0 && p.id[3] == 0 && st->overflow == overflow + 4u * (r + 1u));
        CHECK(own_is(&full[0], 200) && own_is(&full[1], 210));
    }
    framelist_flip(0x05000000u);
    bank_flip();
    own_send(2, 230, 1, &p);
    CHECK(p.cls == PC_PRECISE_NONE && own_is(&full[0], 200) && own_is(&full[1], 210));      /* the previous list: still kept, still no room */
    framelist_flip(0x05000000u);
    bank_flip();
    own_send(2, 240, 1, &p);
    CHECK(own_is(&p, 240) && own_gone(&full[0]) && own_gone(&full[1]) && !is_tag(full[0].id[0], 240));
    framelist_drop();
    CHECK(pc_precise_lookup_enable(0) == 0);
    /* a record nobody owns behind one a list owns: over after its epochs and refused, though its room is not free yet (a ring gives
     * room back only from its oldest end), and the corner that finds no room is counted */
    own_begin(8);
    framelist_begin();
    own_send(0, 250, 1, &first);
    own_send(1, 260, 0, &q);
    overflow = st->overflow;
    for (r = 0; r < 3; r++) {
        CHECK(own_is(&q, 260));
        bank_flip();
        own_send(2, 270, 1, &p);
        CHECK(p.cls == PC_PRECISE_NONE && st->overflow == overflow + 4u * (r + 1u));
    }
    expired = st->expired;
    CHECK(own_is(&first, 250) && own_gone(&q) && st->expired == expired + 4);
    framelist_drop();
    CHECK(pc_precise_lookup_enable(0) == 0);
    pc_precise_lookup_capacity(PC_PRECISE_TABLE_VERTICES);
    /* the frame-list option off: the lists are not asked, so a list the test feeds owns nothing (the ids end with their epochs) */
    own_begin(PC_PRECISE_TABLE_VERTICES);
    gpu_select_framelist(0, 0);
    framelist_begin();
    own_send(0, 400, 1, &first);
    for (r = 0; r < 3; r++) {
        CHECK(own_is(&first, 400));
        bank_flip();
        own_send(1, 410, 1, &p);
    }
    CHECK(own_gone(&first) && own_is(&p, 410));
    framelist_drop();
    CHECK(pc_precise_lookup_enable(0) == 0);
    printf("precise: owned: a kept list's ids answered through 7 recorder epochs in one display frame and 4 more as the previous list, "
           "and ended with the second flip; 3 clears with no lookup between ended an unowned id, 2 did not; a dropped list and a list "
           "begun again gave their ids up; a table of 8 stayed 8\n");
}

/* ---- kept ------------------------------------------------------------------------------------------------------------------- */

/* every polygon entry of list `which` (sent before call `before_op`) gives each recorded corner's own record; returns the corners read */
static u32 list_reads(u32 which, u32 before_op) {
    const FrameListInfo *info = framelist_info(which);
    u32 i, k, c, read = 0;

    CHECK(info->state == FRAMELIST_WHOLE && info->replayable);
    for (i = 0; i < info->entries; i++) {
        const FrameListEntry *e = framelist_entry(which, i);

        if (e->kind != FRAMELIST_DRAW || (e->code >> 5) != 1) {
            continue;
        }
        CHECK(e->source != NULL);
        for (k = 0; k < n_polys && !(pool + polys[k].at == e->source && polys[k].op < before_op); k++) {
        }
        CHECK(k < n_polys);
        for (c = 0; c < polys[k].corners; c++) {
            if (polys[k].expect & (1u << c)) {
                CHECK(is_tag(e->record[c], polys[k].tag[c]));
                read++;
            } else {
                CHECK(e->record[c] == 0);
            }
        }
    }
    return read;
}

/* `regular`: make_stream's (1: a flip in every pass; 2: several passes in one display frame) */
static void kept_streams(GpuSelectMode mode, int regular) {
    static u32 hist[3][4096];       /* the ids of the previous list, of the list before it, and of the one before that */
    const PcPreciseStats *st = pc_precise_lookup_stats();
    u32 seed, read = 0, lists = 0, gone = 0, long_lists = 0;

    for (seed = 1; seed <= 6; seed++) {
        u32 i, k, c, frame = 0, walked = 0;
        u32 n_hist[3] = {0, 0, 0};
        unsigned clears_at_flip = pc_precise_clears;

        make_stream(seed, 0, regular, mode);
        memset(g_scratch, 0, 4);
        gpu_select_reset();
        to_mode(GPU_SELECT_SOFT);
        gpu_select_framelist(0, 0);
        gpu_select_reset();
        to_mode(mode);
        gpu_select_install();
        gpu_select_framelist(1, 0);
        CHECK(pc_precise_lookup_enable(1) == 0);
        set_env();
        for (i = 0; i < n_ops; i++) {
            const Op *o = &ops[i];

            switch (o->kind) {
            case OP_OT:
                ot(pool + o->at, o->n);
                if (++walked == 2 && frame >= 3) {
                    /* in the middle of the walk, after the new pass cleared the GTE record and the table began its frame: the
                     * previous list still gives its corners; the ids of the list three flips back are refused */
                    read += list_reads(1, i);
                    lists++;
                    for (k = 0; k < n_hist[2]; k++) {
                        CHECK(pc_precise_vertex(hist[2][k]) == NULL);
                        gone++;
                    }
                }
                break;
            case OP_GP1: {
                const FrameListInfo *now = framelist_info(0);

                /* before the flip: the list in hand (the frame that ends) and the one before it */
                if (frame >= 3) {
                    read += list_reads(0, i);
                    read += list_reads(1, i);
                    lists += 2;
                    /* the list in hand saw more of the recorder's clears than an unowned record lives: its first pass was read
                     * back above all the same */
                    long_lists += pc_precise_clears - clears_at_flip >= PC_PRECISE_EPOCHS;
                }
                clears_at_flip = pc_precise_clears;
                memcpy(hist[2], hist[1], sizeof(hist[1]));
                memcpy(hist[1], hist[0], sizeof(hist[0]));
                n_hist[2] = n_hist[1];
                n_hist[1] = n_hist[0];
                n_hist[0] = 0;
                for (k = 0; k < now->entries; k++) {
                    const FrameListEntry *e = framelist_entry(0, k);

                    for (c = 0; c < 4 && e->kind == FRAMELIST_DRAW; c++) {
                        if (e->record[c] != 0 && n_hist[0] < 4096) {
                            hist[0][n_hist[0]++] = e->record[c];
                        }
                    }
                }
                gpu_select_gp1(o->word);
                if (frame >= 3) {
                    read += list_reads(1, i);           /* right after the flip: the same list, now the previous one */
                    lists++;
                }
                frame++;
                walked = 0;
                break;
            }
            case OP_PLANT:
                plant(pool + o->at, o->n, (s32)o->word);
                break;
            case OP_PASS:
                pass_add(o->word);
                break;
            case OP_BANK:
                bank_flip();
                break;
            default:
                break;
            }
        }
        CHECK(st->overflow == 0 && st->no_table == 0);
        CHECK(pc_precise_lookup_enable(0) == 0);
    }
    /* a run that looked at nothing is a failure; the streams of several passes must really have had lists longer than the epochs */
    CHECK(read > 500 && lists >= (regular == 2 ? 30u : 60u) && gone > 100);
    CHECK(regular == 2 ? long_lists >= 15 : long_lists == 0);
    printf("precise: kept %s%s: 6 streams, %u list checks, %u corners read back by id as their own record (before the flip, after it, and "
           "while the next frame is walked), %u ids of the list three flips back refused, %u lists of %u or more recorder epochs\n",
           mode == GPU_SELECT_SHADOW ? "shadow" : "vulkan", regular == 2 ? ", several passes a display frame" : "", lists, read, gone, long_lists,
           PC_PRECISE_EPOCHS);
}

static void case_kept(GpuSelectMode mode) {
    kept_streams(mode, 1);
    kept_streams(mode, 2);
}

/* ---- mix -------------------------------------------------------------------------------------------------------------------- */

/* What the test expects of the entries of the two kept lists, by role (0: the current list, 1: the previous one) and entry. */
#define MIX_ENTRIES 4096u
typedef struct { s32 tag; u8 corners, mask, over; } MixPoly;     /* corners 0: no polygon; over: the lookup was switched off since */
static MixPoly mix_e[2][MIX_ENTRIES];
static u16 mix_vram[3][PIXELS], mix_button[31 * 13];
static u16 *mix_begin[2] = {mix_vram[0], mix_vram[1]}, *mix_end = mix_vram[2];     /* the VRAM each list began on; room for now */
static int mix_have[2];
static u32 mix_at, mix_answers, mix_seed, mix_step, mix_polys, mix_lists, mix_read, mix_gone, mix_events[12];
static s32 mix_tag;

static void mix_fail(const char *what) {
    printf("precise: FAIL mix: seed %u step %u (renderer %d): %s\n", mix_seed, mix_step, (int)gpu_select_mode(), what);
    exit(1);
}

static void mix_write(GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    if (event != GPU_WATCH_START && mix_answers != 0 && w != 0 && h != 0 && x >= 512 && x < 544 && y < 32) {
        mix_answers--;
        mix_button[0] = (u16)(0x8000u | mix_answers);
        (void)gpu_select_write_rect(513, 1, 31, 13, mix_button);
    }
}

static void mix_began(void) {       /* a new partial list on the VRAM as it is now, and no list before it */
    if (framelist_info(0)->state != FRAMELIST_PARTIAL || framelist_info(0)->entries != 0 || framelist_info(1)->state != FRAMELIST_NONE) {
        mix_fail("the lists did not begin again");
    }
    memset(mix_e, 0, sizeof(mix_e));
    memcpy(mix_begin[0], gpu_select_vram(), sizeof(mix_vram[0]));
    mix_have[0] = 1;
    mix_have[1] = 0;
}

/* one polygon through the walker, some of its corners recorded in this pass */
static void mix_polygon(void) {
    u32 code = 0x20u + below(32), i, n;
    u32 *w;
    MixPoly m = {mix_tag, (code & 0x08u) ? 4 : 3, 0, 0};

    mix_at = (mix_at + 16u) % 4096u;        /* the game uses its packet room again */
    w = &pool[mix_at];
    n = polygon(w, code, below(480));
    m.mask = (u8)(rnd() >> 9) & (u8)((1u << m.corners) - 1u);
    mix_tag += 4;
    for (i = 0; i < m.corners; i++) {
        if (m.mask & (1u << i)) {
            plant(&w[corner_at(code, i)], w[corner_at(code, i)], m.tag + (s32)i);
        } else {        /* another word: what an earlier packet recorded here is not this corner's */
            w[corner_at(code, i)] ^= 1u + (rnd() & 1u);
            plant(&w[corner_at(code, i)], w[corner_at(code, i)] ^ 4u, -7);
        }
    }
    ot(w, n);
    mix_polys++;
    if (framelist_info(0)->state != FRAMELIST_NONE) {
        u32 at = framelist_info(0)->entries - 1u;

        CHECK(at < MIX_ENTRIES);
        if (framelist_entry(0, at)->source != w) {
            mix_fail("the newest entry is not the polygon just walked");
        }
        mix_e[0][at] = m;
    }
}

/* both kept lists: every id is its own corner's record; drawn again (not every time) each list is what the renderer drew */
static void mix_look(int draw) {
    u32 which, i, c;

    if (draw) {
        memcpy(mix_end, gpu_select_vram(), sizeof(mix_vram[0]));
    }
    for (which = 0; which < 2; which++) {
        const FrameListInfo *info = framelist_info(which);
        u32 x = 0, y = 0;

        if ((info->state != FRAMELIST_NONE) != mix_have[which]) {
            mix_fail(which ? "the previous list is there and should not be, or the other way round" : "no current list, or one too many");
        }
        if (!mix_have[which]) {
            continue;
        }
        for (i = 0; i < info->entries; i++) {
            const FrameListEntry *e = framelist_entry(which, i);
            const MixPoly *m = &mix_e[which][i];

            for (c = 0; c < 4; c++) {
                int want = c < m->corners && (m->mask & (1u << c)) != 0;

                if (!want ? e->record[c] != 0 : m->over ? pc_precise_vertex(e->record[c]) != NULL : !is_tag(e->record[c], m->tag + (s32)c)) {
                    mix_fail(which ? "a corner of the previous list is not its own record" : "a corner of the current list is not its own record");
                }
                mix_read += want && !m->over;
            }
        }
        if (draw) {
            if (gpu_select_framelist_check(which, mix_begin[which], which ? mix_begin[0] : mix_end, &x, &y) != 0) {
                mix_fail(which ? "the previous list drawn again is not its frame" : "the current list drawn again is not its frame");
            }
            mix_lists++;
        }
    }
}

static void mix_flip(void) {
    u16 *t = mix_begin[1];

    memcpy(mix_end, gpu_select_vram(), sizeof(mix_vram[0]));
    FLIP(rnd());
    mix_begin[1] = mix_begin[0];
    mix_begin[0] = mix_end;
    mix_end = t;
    mix_have[1] = mix_have[0];
    memcpy(mix_e[1], mix_e[0], sizeof(mix_e[0]));
    memset(mix_e[0], 0, sizeof(mix_e[0]));
}

/* the ids the lists hold now are over once the lists are gone and the recorder has cleared three times: nobody gets another's */
static u32 mix_old[8 * MIX_ENTRIES], mix_n_old;

static void mix_remember(void) {
    u32 which, i, c;

    mix_n_old = 0;
    for (which = 0; which < 2; which++) {
        for (i = 0; mix_have[which] && i < framelist_info(which)->entries; i++) {
            for (c = 0; c < 4; c++) {
                if (framelist_entry(which, i)->record[c] != 0) {
                    mix_old[mix_n_old++] = framelist_entry(which, i)->record[c];
                }
            }
        }
    }
}

static void mix_forgotten(void) {
    u32 i;

    for (i = 0; i < 3; i++) {
        pc_precise_clear();
        mix_polygon();
    }
    for (i = 0; i < mix_n_old; i++) {
        if (pc_precise_vertex(mix_old[i]) != NULL) {
            mix_fail("an id of a list that is gone still answers");
        }
    }
    mix_gone += mix_n_old;
}

static void mix_away(int unseen) {      /* a stretch on the original renderer, seen or not */
    u32 i, n = 1 + below(12);

    to_mode(GPU_SELECT_SOFT);
    mix_have[0] = mix_have[1] = 0;
    mix_look(0);
    gpu_soft_set_unseen(unseen);
    for (i = 0; i < n; i++) {
        mix_polygon();
        if (below(3) == 0) {
            FLIP(i);
        }
        if (below(3) == 0) {
            bank_flip();
        }
        if (below(6) == 0) {
            (void)gpu_select_vram();
        }
    }
    gpu_soft_set_unseen(0);
}

/* Everything that can put another frame under the kept lists or the ids, in random order: flips, passes without one and flips
 * without a pass, stretches on the original renderer seen and unseen, the other mode, a failure of the Vulkan GPU, the reset, the
 * lists or the lookup switched off and on, a recorder's hold, a listener's pixels, a mask setting, reads, uploads in two pieces with
 * a change of renderer or a flip between them, a listener's pictures as the upload begins and ends. */
static void case_mix(GpuSelectMode mode0, u32 first, u32 count) {
    static u32 up[3 + 32 * 32 / 2];
    u32 i;

    for (i = 0; i < 31 * 13; i++) {
        mix_button[i] = (u16)(0x8000u | (i * 37u));
    }
    for (mix_seed = first; mix_seed < first + count; mix_seed++) {
        GpuSelectMode mode = mode0;

        rnd_state = mix_seed * 2654435761u + 99u;
        memset(g_scratch, 0, 4);
        gpu_select_framelist(0, 0);
        to_mode(GPU_SELECT_SOFT);
        gpu_select_reset();
        to_mode(mode);
        gpu_select_install();
        gpu_select_framelist(1, 0);
        CHECK(pc_precise_lookup_enable(1) == 0);
        gpu_select_watch(mix_write);
        set_env();
        mix_began();
        for (mix_step = 0; mix_step < 160; mix_step++) {
            u32 what = below(40), again = 0, cut;

            switch (what) {
            case 0:
            case 1:
                mix_remember();
                mix_away(what);
                again = 1;
                mix_events[what]++;
                break;
            case 2:
                mix_remember();
                mode = mode == GPU_SELECT_SHADOW ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW;
                again = 1;
                mix_events[2]++;
                break;
            case 3:
                mix_remember();
                vkback_inject_failure("forced (test)");
                GP0(0x00000000u);
                (void)gpu_select_vram();
                vkback_inject_failure(NULL);
                CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
                mix_have[0] = mix_have[1] = 0;
                mix_look(0);
                mix_polygon();
                again = 1;
                mix_events[3]++;
                break;
            case 4:
                mix_remember();
                gpu_select_reset();
                mix_began();
                set_env();
                mix_forgotten();
                mix_events[4]++;
                break;
            case 5:
                mix_remember();
                gpu_select_framelist(0, 0);
                mix_have[0] = mix_have[1] = 0;
                mix_polygon();
                gpu_select_framelist(1, 0);
                mix_began();
                mix_forgotten();
                mix_events[5]++;
                break;
            case 6:
                CHECK(pc_precise_lookup_enable(0) == 0 && pc_precise_lookup_enable(1) == 0);
                for (i = 0; i < 2u * MIX_ENTRIES; i++) {
                    mix_e[i / MIX_ENTRIES][i % MIX_ENTRIES].over = 1;
                }
                mix_events[6]++;
                break;
            case 7:
                if (mode == GPU_SELECT_SHADOW) {
                    CHECK(gpu_select_hold_soft_pixels(1) == 0);
                    mix_polygon();
                    if (gpu_select_framelist_check(0, mix_begin[0], mix_begin[0], NULL, NULL) != -1) {
                        mix_fail("a list was drawn again under a recorder's hold");
                    }
                    (void)gpu_select_hold_soft_pixels(0);
                    mix_events[7]++;
                }
                break;
            case 8:
            case 9:         /* an upload in two pieces, into the texture page */
                up[0] = 0xA0000000u;
                up[1] = XY(512, 0);
                up[2] = XY(32, 32);
                for (i = 0; i < 32 * 32 / 2; i++) {
                    up[3 + i] = rnd();
                }
                cut = 3 + below(32 * 32 / 2);
                mix_answers = below(2);
                (void)gpu_select_gp0(up, cut);
                /* No listener's picture here: LoadImage sends its pieces in one loop (src/pc/psyq/libgpu.c) and the reports come with
                 * the upload's command and behind its last word, so nothing writes between two pieces. (In GPU_SELECT_VULKAN the
                 * upload is written whole at its end, over such a picture; the kept list would hold it on top.) */
                switch (below(4)) {
                case 0:
                    mix_flip();
                    break;
                case 1:
                    to_mode(GPU_SELECT_SOFT);
                    to_mode(mode);
                    mix_began();
                    break;
                case 2:
                    mix_look(1);
                    break;
                default:
                    break;
                }
                (void)gpu_select_gp0(up + cut, 3 + 32 * 32 / 2 - cut);
                mix_answers = 0;
                mix_events[8]++;
                break;
            case 10:
                mix_answers = 1 + below(3);
                GP0(CMD(0x02, rnd() & 0xFFFFFFu), XY(512, 0), XY(32, 32));
                mix_answers = 0;
                (void)gpu_select_write_rect(512 + below(8), below(8), 5, 3, mix_button);
                mix_events[9]++;
                break;
            case 11:
                GP0(0xE6000000u | below(4));
                break;
            case 12:
                GP0(0xC0000000u, XY(below(500), below(400)), XY(2, 1));
                (void)gpu_select_gpuread();
                (void)gpu_select_vram();
                mix_events[10]++;
                break;
            case 13:
            case 14:
            case 15:
            case 16:
                mix_flip();
                mix_events[11]++;
                break;
            case 17:
            case 18:
            case 19:
                bank_flip();
                break;
            default:
                mix_polygon();
                break;
            }
            if (again) {
                to_mode(mode);
                mix_began();
                mix_forgotten();
            }
            mix_look(below(4) == 0);
        }
        gpu_select_watch(NULL);
        CHECK(pc_precise_lookup_stats()->overflow == 0);
        CHECK(pc_precise_lookup_enable(0) == 0);
    }
    gpu_select_framelist(0, 0);
    for (i = 0; i < 12; i++) {
        CHECK(mix_events[i] > 0);
    }
    CHECK(mix_lists > count && mix_read > 100 * count && mix_gone > count);
    printf("precise: mix %s %u to %u: %u polygons, %u lists drawn again, %u corners read back as their own, %u ids of lists that are gone "
           "refused; original renderer seen %u, unseen %u, other mode %u, failure %u, reset %u, lists off and on %u, lookup off and on %u, "
           "hold %u, uploads in two pieces %u, listener's pictures %u, reads %u, flips %u\n", mode0 == GPU_SELECT_SHADOW ? "shadow" : "vulkan",
           first, first + count - 1u, mix_polys, mix_lists, mix_read, mix_gone, mix_events[0], mix_events[1], mix_events[2], mix_events[3],
           mix_events[4], mix_events[5], mix_events[6], mix_events[7], mix_events[8], mix_events[9], mix_events[10], mix_events[11]);
}

/* ---- bench ------------------------------------------------------------------------------------------------------------------ */

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void case_bench(void) {
    static u32 packets[8192][12];
    static const u32 sizes[3] = {512, 2048, 8192};
    u32 s, k, i, frame, n;
    GpuPrimSink sink;

    gpu_select_reset();
    gpu_select_install();
    set_env();
    gpu_soft_set_drawing(0);            /* the walk's own cost, not the rasterizer's */
    for (k = 0; k < 8192; k++) {
        (void)polygon(packets[k], 0x2C, 20 + (k & 63u));
    }
    n = 9;
    for (s = 0; s < 3; s++) {
        double best[2] = {1e9, 1e9};
        u32 round, on;

        for (round = 0; round < 5; round++) {
            for (on = 0; on < 2; on++) {
                double t = 0;

                CHECK(pc_precise_lookup_enable((int)on) == 0);
                for (frame = 0; frame < 200; frame++) {
                    double t0;

                    for (k = 0; k < sizes[s] && on; k++) {
                        for (i = 0; i < 4; i++) {
                            plant(packets[k] + corner_at(0x2C, i), packets[k][corner_at(0x2C, i)], (s32)(k * 4u + i));
                        }
                    }
                    pass_add(1);
                    sink = sink_now();
                    t0 = now_s();
                    for (k = 0; k < sizes[s]; k++) {
                        sink(packets[k], n, NULL);
                    }
                    t += now_s() - t0;
                    bank_flip();
                }
                if (t / 200.0 < best[on]) {
                    best[on] = t / 200.0;
                }
                CHECK(pc_precise_lookup_stats()->overflow == 0 && pc_precise_lookup_stats()->no_table == 0);
                CHECK(pc_precise_lookup_enable(0) == 0);
            }
        }
        CHECK(pc_precise_lookup_stats()->exact[PC_PRECISE_STAGES] >= 5u * 200u * 4u * sizes[s]);
        printf("precise: bench: %u quads a frame, every corner recorded: the walk takes %.1f us with the lookup off, %.1f us on (+%.1f us, "
               "%.0f ns a polygon)\n", sizes[s], best[0] * 1e6, best[1] * 1e6, (best[1] - best[0]) * 1e6, (best[1] - best[0]) * 1e9 / sizes[s]);
    }
    gpu_soft_set_drawing(1);
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "off") == 0) {
        case_off();
    } else if (argc == 2 && strcmp(argv[1], "classes") == 0) {
        case_classes();
    } else if (argc == 2 && strcmp(argv[1], "stale") == 0) {
        case_stale();
    } else if (argc == 2 && strcmp(argv[1], "bounds") == 0) {
        case_bounds();
    } else if (argc == 2 && strcmp(argv[1], "owned") == 0) {
        case_owned();
    } else if (argc == 5 && strcmp(argv[1], "twin") == 0) {
        case_twin(argv[2], (u32)strtoul(argv[3], NULL, 10), (u32)strtoul(argv[4], NULL, 10));
    } else if (argc == 3 && strcmp(argv[1], "kept") == 0 && strcmp(argv[2], "soft") != 0) {
        case_kept(mode_of(argv[2]));
    } else if (argc == 5 && strcmp(argv[1], "mix") == 0 && strcmp(argv[2], "soft") != 0) {
        case_mix(mode_of(argv[2]), (u32)strtoul(argv[3], NULL, 10), (u32)strtoul(argv[4], NULL, 10));
    } else if (argc == 2 && strcmp(argv[1], "bench") == 0) {
        case_bench();
    } else {
        printf("usage: pc_precise off | classes | stale | bounds | owned | twin MODE FIRST COUNT | kept MODE | mix MODE FIRST COUNT | bench (MODE: soft, shadow, vulkan)\n");
        return 2;
    }
    printf("precise: PASS %s\n", argv[1]);
    return 0;
}
