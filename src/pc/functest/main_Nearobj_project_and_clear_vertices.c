/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and values chosen by hand. */
/* Equivalence test of the FAKEMATCH `Nearobj_project_and_clear_vertices` (src/main/game_8003545C.c): the GTE pass over the marked near objects. The expectation is a hand model of the asm
 * (Nearobj_project_and_clear_vertices.s), run on the real GTE as the oracle of RTPS:
 *
 *   - the eight scratchpad words 0x08..0x24 go into control registers 0..7 (lw + ctc2 each) BEFORE the mask test, so they are loaded even when no object is marked;
 *   - bits = Nearobj_slot_mask & -0x100; zero returns at once (a mask with only its low byte set: control registers loaded, no RTPS, no store);
 *   - for i = 0..23: when bit 31 of bits is set (sltu 0x7FFFFFFF < bits), the object Nearobj_slot_records[i] gets lwc2 $0 / $1 from +0xBC / +0xC0, RTPS, then the zero stores at
 *     +0xBC and +0xC0; bits <<= 1 each step (the low byte reaches bit 31 only at i >= 24, never seen).
 * The test compares all 32 data and 32 control registers of the GTE and the objects' words (the two cleared words, guard words around them, the unmarked objects untouched)
 * between the model and the C. The two stack stores (SZ3 >> 2 and SXY2) are dead and not observable; the reload of Nearobj_slot_records[i] between the two stores is not observable
 * either (a slot that aliases its own object's +0xBC would make the second address 0, which the PC cannot map). */
#include "functest.h"

#include "common.h"
#include "gte.h"
#include "gte_state.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Nearobj_project_and_clear_vertices(void);

#define MARK 0x00098798u  /* Nearobj_slot_mask */
#define SLOTS 0x000BE478u /* Nearobj_slot_records[24]: PS1 addresses of the objects */
#define OBJS 0x000E3000u  /* object i at OBJS + i * 0x100 */
#define NOBJ 24

typedef struct {
    u32 data[32], ctrl[32];
    u8 objs[NOBJ * 0x100];
    u32 mark;
} Snap;

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the fixture: the scratchpad matrix and translation (variant v changes them), the GTE's other registers, the objects and the mask */
static void setup(u32 mark, int v) {
    u32 i;

    pc_gte_reset();
    /* the scratchpad words 0x08..0x24: RT11/RT12, RT13/RT21, RT22/RT23, RT31/RT32, RT33, TRX, TRY, TRZ */
    put32(g_scratch + 0x08, v ? 0x00400F00u : 0x00000FC0u);
    put32(g_scratch + 0x0C, v ? 0xFF800030u : 0x00200000u);
    put32(g_scratch + 0x10, v ? 0x00100E80u : 0xFFF01000u);
    put32(g_scratch + 0x14, v ? 0x00000040u : 0x00080010u);
    put32(g_scratch + 0x18, v ? 0x00000F40u : 0x00001020u);
    put32(g_scratch + 0x1C, v ? 0xFFFFFF00u : 0x00000040u);
    put32(g_scratch + 0x20, v ? 0x00000200u : 0xFFFFFFC0u);
    put32(g_scratch + 0x24, v ? 0x00001000u : 0x00000600u);
    /* control registers 0..7 hold other values first: the load must replace them */
    for (i = 0; i < 8; i++) {
        pc_gte_ctc2(i, 0x11110000u + i);
    }
    pc_gte_ctc2(24, 0xA0u << 16); /* OFX */
    pc_gte_ctc2(25, 0x78u << 16); /* OFY */
    pc_gte_ctc2(26, 0x100);       /* H */
    pc_gte_ctc2(27, 0x0155);      /* DQA */
    pc_gte_ctc2(28, 0x100000);    /* DQB */
    /* data registers: a stale vertex in V0 and a known FIFO, so a missed load or a missed / extra RTPS shows */
    pc_gte_mtc2(0, 0x01230456u);
    pc_gte_mtc2(1, 0x00000789u);
    pc_gte_mtc2(12, 0x00110022u);
    pc_gte_mtc2(13, 0x00330044u);
    pc_gte_mtc2(14, 0x00550066u);
    pc_gte_mtc2(16, 0x111);
    pc_gte_mtc2(17, 0x222);
    pc_gte_mtc2(18, 0x333);
    pc_gte_mtc2(19, 0x444);
    for (i = 0; i < NOBJ; i++) {
        u32 o = OBJS + i * 0x100;
        s32 x = (s32)(i * 37) - 300, y = (s32)(i * 19) - 200, z = 0x300 + (s32)(i * 0x41);

        memset(ps1ram + o, 0xA0 + (u8)i, 0x100);
        wr32(o + 0xBC, ((u32)(u16)y << 16) | (u16)x);
        wr32(o + 0xC0, 0xBEEF0000u | (u16)z); /* the high half (pad) is ignored by LWC2 of VZ0 */
        wr32(SLOTS + i * 4, PS1_KSEG0_BASE + o);
    }
    wr32(MARK, mark);
}

static void snap(Snap *s) {
    u32 i;

    for (i = 0; i < 32; i++) {
        s->data[i] = pc_gte_mfc2(i);
        s->ctrl[i] = pc_gte_cfc2(i);
    }
    memcpy(s->objs, ps1ram + OBJS, sizeof s->objs);
    s->mark = rd32(MARK);
}

/* the asm, by hand */
static void model(void) {
    u32 bits;
    u32 i;

    for (i = 0; i < 8; i++) {
        u32 w;

        memcpy(&w, g_scratch + 8 + i * 4, 4);
        pc_gte_ctc2(i, w);
    }
    bits = rd32(MARK) & 0xFFFFFF00u;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < NOBJ; i++, bits <<= 1) {
        if (bits > 0x7FFFFFFFu) {
            u32 o = rd32(SLOTS + i * 4) & 0x1FFFFFu;

            pc_gte_mtc2(0, rd32(o + 0xBC));
            pc_gte_mtc2(1, rd32(o + 0xC0));
            gte_rtps();
            wr32(o + 0xBC, 0);
            wr32(o + 0xC0, 0);
        }
    }
}

static int nfail;

static void run_case(const char *name, u32 mark, int v) {
    static Snap want, got;
    u32 i;
    int bad = 0;

    setup(mark, v);
    model();
    snap(&want);
    setup(mark, v);
    Nearobj_project_and_clear_vertices();
    snap(&got);
    for (i = 0; i < 32; i++) {
        if (want.data[i] != got.data[i]) {
            if (bad++ < 8) printf("  %s: data r%u want %08X got %08X\n", name, i, want.data[i], got.data[i]);
        }
        if (want.ctrl[i] != got.ctrl[i]) {
            if (bad++ < 8) printf("  %s: ctrl r%u want %08X got %08X\n", name, i, want.ctrl[i], got.ctrl[i]);
        }
    }
    for (i = 0; i < sizeof want.objs; i++) {
        if (want.objs[i] != got.objs[i]) {
            if (bad++ < 8) printf("  %s: object %u byte +0x%X want %02X got %02X\n", name, i / 0x100, i % 0x100, want.objs[i], got.objs[i]);
        }
    }
    FT_CHECK(bad == 0);
    FT_CHECK(want.mark == mark && got.mark == mark); /* the mask is read only */
    if (bad != 0) {
        nfail++;
    }
}

void functest_main_Nearobj_project_and_clear_vertices(void) {
    u32 i, n;

    nfail = 0;
    /* no object marked: only the low byte of the mask set (masked off), and an empty mask; the control registers still load */
    run_case("low byte only", 0x000000FFu, 0);
    run_case("empty", 0, 1);
    /* objects 0 (bit 31), 5 (bit 26) and 23 (bit 8, the last one the loop sees), with low-byte bits that must not count */
    run_case("0,5,23", 0x84000100u | 0x5Au, 0);
    /* object 23 alone: the last step of the loop */
    run_case("23 only", 0x00000100u, 1);
    /* object 0 alone: bit 31 (the sltu, not a signed test) */
    run_case("0 only", (1u << 31), 1);
    /* all 24: the FIFO after the last three transforms */
    run_case("all", 0xFFFFFFFFu, 0);
    /* every single object, one at a time */
    for (i = 0; i < NOBJ; i++) {
        char name[24];

        snprintf(name, sizeof name, "single %u", i);
        run_case(name, (1u << 31) >> i, (int)(i & 1));
    }
    /* a sparse pattern (every third object) */
    for (n = 0, i = 0; i < NOBJ; i += 3) {
        n |= (1u << 31) >> i;
    }
    run_case("every third", n, 1);
    /* the model's own sanity: in "all" every object's two words end 0 and the RTPS ran (SZ3 is not the seeded 0x444) */
    setup(0xFFFFFF00u, 0);
    Nearobj_project_and_clear_vertices();
    for (i = 0; i < NOBJ; i++) {
        FT_CHECK(rd32(OBJS + i * 0x100 + 0xBC) == 0 && rd32(OBJS + i * 0x100 + 0xC0) == 0);
        FT_CHECK(rd32(OBJS + i * 0x100 + 0xB8) == 0x01010101u * (0xA0u + i));
        FT_CHECK(rd32(OBJS + i * 0x100 + 0xC4) == 0x01010101u * (0xA0u + i));
    }
    FT_CHECK(pc_gte_mfc2(19) != 0x444);
    printf("Nearobj_project_and_clear_vertices: %s\n", nfail == 0 ? "ok" : "FAIL");
}
