/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and constants read off the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_actor_variant_init_alt` of the st1d overlay (src/ovl/st1d/gunner_and_patrol.c; the C symbol of the PC build is st1d__Stg_actor_variant_init_alt): the set-up of a stage 29
 * record. The asm (Stg_actor_variant_init_alt.s of the matching build's split), in order, R the record (a0), T the word D_80098844 (the table of entry addresses), E(k) = the word T[k]:
 *   1. Actor_reset_13_joint_scales(R);
 *   2. R[0x54], R[0x58] halfwords = 0; R[2] = 0x37; R[0] |= 2; Table_lookup_entry_stage(R, 0);
 *   3. R[2] = 0x67; the word R[0x15C] = 0x180; the word R[0x78] = the address of St1d_alt_variant_actor_ground_probe_vector; the word R[0x158] = 0x01800180; the words R[0x64], R[0x70], R[0x74] = 0; R[0x386] = 0;
 *      R[0x73] = byte 0xA of E(R[2]); then R[0x1DC] = 0, halfword R[0x1D8] = 0, R[0x1DD] = 0x1E, R[0x67] = 0, R[0xCA] = 0, halfword R[0xC8] = byte 0xB of E(R[2]);
 *   4. Chase_init(R + 0x368, 5, -0x60);
 *   5. v = byte 8 of E(R[2]) << 4: halfwords R[0x6E], R[0xB0], R[0xB2] = v; R[8] = 1;
 *   6. when R[3] == 0: halfword R[0x44] = 0x80, R[9] = R[0xA] = R[0xF] = 0, R[0xAC] = 1; otherwise R[8] = 3, R[0x44] = 0x2D0, R[0xAC] = 0; both: R[0x385] = 0x78, R[0x384] = 0;
 *   7. halfword R[0x15E] = 0x4210, halfword R[0x4E] = 0x60; Actor_anim_select_yaw_pose(R, the unsigned byte R[0xAC], 0);
 *   8. the word R[0x350] = 0 (the delay slot of the next call, so before it); Stg_actor_variant_step_alt(R).
 * Nothing else is written but the stack. The five callees are recorded by the generic hook (wraps.h FTG_3354C, FTG_F9C4, FTG_6478, FTG_22A8, FTG_ST1D_D424), each with a snapshot of the record at
 * the call. Expectations: `model()` is the asm above on a copy of the 2 MiB image, producing the final image and the five snapshots with their arguments; the C must match them all, over 400
 * seeded records with random bytes in every unspecified place, entry bytes that differ per slot (the slots of the old R[2], of 0x37 and of 0x67 are told apart) and every R[3] class. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

void st1d__Stg_actor_variant_init_alt(u8 *h);

#define REC 0x0016D000u   /* the record (0x400 bytes) */
#define RSPAN 0x400u
#define TBL 0x0016E000u   /* the table T: 256 entry addresses */
#define ENT 0x0016E400u   /* the entries, 0x10 bytes each */
#define SPAN_END 0x0016F400u
#define W_TBL 0x00098844u /* D_80098844 */
#define A_14E38 (PS1_KSEG0_BASE + 0x00114E38u)
#define NCASE 400

static u8 pre[PS1_RAM_SIZE], want[PS1_RAM_SIZE], keep[SPAN_END - REC], keep_w[4];
static u8 snap_want[5][RSPAN];
static intptr_t arg_want[5][3];
static u8 snap_got[5][RSPAN];
static intptr_t arg_got[5][3];
static int kind_got[8];
static int ngot;

static long long gen(int kind, long long a, long long b, long long c) {
    if (ngot < 5) {
        memcpy(snap_got[ngot], ps1ram + REC, RSPAN);
        arg_got[ngot][0] = (intptr_t)a;
        arg_got[ngot][1] = (intptr_t)b;
        arg_got[ngot][2] = (intptr_t)c;
        kind_got[ngot] = kind;
    }
    ngot++;
    return 0;
}

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static void wr32(u8 *m, u32 off, u32 v) { memcpy(m + off, &v, 4); }
static void wr16(u8 *m, u32 off, u32 v) { m[off] = (u8)v; m[off + 1] = (u8)(v >> 8); }

/* byte `b` of the entry E(k) = T[k] */
static u8 ebyte(const u8 *m, u32 k, u32 b) {
    u32 t = rd32(m, W_TBL) & 0x1FFFFFu;
    u32 e = rd32(m, t + 4 * k) & 0x1FFFFFu;

    return m[e + b];
}

static void shot(u8 *m, int k, intptr_t a, intptr_t b, intptr_t c) {
    memcpy(snap_want[k], m + REC, RSPAN);
    arg_want[k][0] = a;
    arg_want[k][1] = b;
    arg_want[k][2] = c;
}

/* the asm above, on the image m */
static void model(u8 *m) {
    u8 *r = m + REC;
    intptr_t host = (intptr_t)(ps1ram + REC); /* the call sees the live image, not the copy */
    u32 v;

    /* PS1-layout: the record offsets r[2], r[3], r[8], r[9], r[0xA], r[0xF], r[0x67], r[0x73], r[0xAC], r[0xCA], r[0x1DC], r[0x1DD], r[0x384], r[0x385], r[0x386] are the asm's */
    shot(m, 0, host, 0, 0);
    wr16(m, REC + 0x54, 0);
    wr16(m, REC + 0x58, 0);
    r[2] = 0x37; /* PS1-layout */
    r[0] |= 2; /* PS1-layout */
    shot(m, 1, host, 0, 0);
    r[2] = 0x67; /* PS1-layout */
    wr32(m, REC + 0x15C, 0x180);
    wr32(m, REC + 0x78, A_14E38);
    wr32(m, REC + 0x158, 0x01800180u);
    wr32(m, REC + 0x64, 0);
    wr32(m, REC + 0x70, 0);
    wr32(m, REC + 0x74, 0);
    r[0x386] = 0; /* PS1-layout */
    r[0x73] = ebyte(m, r[2], 0xA); /* PS1-layout */
    r[0x1DC] = 0; /* PS1-layout */
    wr16(m, REC + 0x1D8, 0);
    r[0x1DD] = 0x1E; /* PS1-layout */
    r[0x67] = 0; /* PS1-layout */
    r[0xCA] = 0; /* PS1-layout */
    wr16(m, REC + 0xC8, ebyte(m, r[2], 0xB)); /* PS1-layout */
    shot(m, 2, host + 0x368, 5, 0xFFFFFFA0u);
    v = (u32)ebyte(m, r[2], 8) << 4; /* PS1-layout */
    wr16(m, REC + 0x6E, v);
    wr16(m, REC + 0xB0, v);
    wr16(m, REC + 0xB2, v);
    r[8] = 1; /* PS1-layout */
    if (r[3] == 0) { /* PS1-layout */
        wr16(m, REC + 0x44, 0x80);
        r[9] = 0; /* PS1-layout */
        r[0xA] = 0; /* PS1-layout */
        r[0xF] = 0; /* PS1-layout */
        r[0xAC] = 1; /* PS1-layout */
    } else {
        r[8] = 3; /* PS1-layout */
        wr16(m, REC + 0x44, 0x2D0);
        r[0xAC] = 0; /* PS1-layout */
    }
    r[0x385] = 0x78; /* PS1-layout */
    r[0x384] = 0; /* PS1-layout */
    wr16(m, REC + 0x15E, 0x4210);
    wr16(m, REC + 0x4E, 0x60);
    shot(m, 3, host, r[0xAC], 0); /* PS1-layout */
    wr32(m, REC + 0x350, 0);
    shot(m, 4, host, 0, 0);
}

void functest_st1d_Stg_actor_variant_init_alt(void) {
    static const int kinds[5] = {FTG_3354C, FTG_F9C4, FTG_6478, FTG_22A8, FTG_ST1D_D424};
    static const u8 f03s[] = {0, 1, 2, 3, 0x40, 0x80, 0xFF};
    u32 seed = 0x8D27C001u;
    int n, k;

    memcpy(keep, ps1ram + REC, sizeof(keep));
    memcpy(keep_w, ps1ram + W_TBL, 4);
    ft_gen_hook = gen;
    for (n = 0; n < NCASE; n++) {
        u32 i;
        int first_bad = 0;

        for (i = 0; i < SPAN_END - REC; i++) {
            seed = seed * 1664525u + 1013904223u;
            ps1ram[REC + i] = (u8)(seed >> 24);
        }
        for (i = 0; i < 256; i++) {
            wr32(ps1ram, TBL + 4 * i, PS1_KSEG0_BASE + ENT + 0x10 * i);
        }
        wr32(ps1ram, W_TBL, PS1_KSEG0_BASE + TBL);
        ps1ram[REC + 3] = n < 40 ? f03s[n % sizeof(f03s)] : ps1ram[REC + 3];
        if (n % 5 == 0) {
            ps1ram[REC + 3] = 0; /* the f03 == 0 branch more often */
        }
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
        memcpy(want, pre, PS1_RAM_SIZE);
        model(want);
        ngot = 0;
        st1d__Stg_actor_variant_init_alt(ps1ram + REC);
        FT_CHECK(ngot == 5);
        for (k = 0; k < 5 && k < ngot; k++) {
            FT_CHECK(kind_got[k] == kinds[k]);
            FT_CHECK(memcmp(snap_got[k], snap_want[k], RSPAN) == 0);
            FT_CHECK(arg_got[k][0] == arg_want[k][0]);
            if (k == 1 || k == 2 || k == 3) {
                FT_CHECK(arg_got[k][1] == arg_want[k][1]);
            }
            if (k == 2 || k == 3) {
                FT_CHECK((u32)arg_got[k][2] == (u32)arg_want[k][2]);
            }
        }
        if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0) {
            first_bad = 1;
        }
        FT_CHECK(first_bad == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep, sizeof(keep));
    memcpy(ps1ram + W_TBL, keep_w, 4);
}
