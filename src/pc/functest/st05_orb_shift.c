/* DATA-OK: test fixtures, not game data. The hex literals are record offsets derived by hand from the asm. */
/* Regression test of the MATCHING orb set-ups `st05:Stg_event_object_init` and `st05:Stg_award_a_init` (src/ovl/st05/title_intro_raid_scenes.c; the C symbols of the PC build are st05__Stg_event_object_init and st05__Stg_award_a_init) on
 * negative signed bytes: the owner byte +0xD (`Stg_event_object_init`: `t = (s8)+0xD << 2`, the flag numbers `t + 0x681..0x683` asked of the stage-0x105 flags) and the angle byte +0xF
 * (`Stg_award_a_init`: `RotMatrixY((s8)+0xF << 6, m)`). A left shift of a negative `int` is undefined (the PC build's `-fwrapv` defines it, so `make pc-san-test` cannot see it; a build without `-fwrapv` under UBSan stops on `-1 << 2`); the C shifts the sign-extended value as an unsigned one. The test pins the results for
 * the negative bytes (and the extremes 0x80, 0x7F), so a spelling that changed them would fail here.
 * The flag query is a recording double (wraps.h `ft_hook_Sce_flag_test`) that answers 0 and keeps the numbers asked; the bank wrapper `Table_lookup_entry_stage` is the generic hook's no-op. Expected values
 * come from the asm's arithmetic, not from the C: the three flag numbers are `(s8)b * 4 + 0x681 + {0,1,2}` and the rotation is the library's `RotMatrixY((s8)b * 64)` on a scratch MATRIX. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <math.h>
#include <string.h>

void st05__Stg_event_object_init(StgRec *obj);
void st05__Stg_award_a_init(StgRec *obj);

#define REC 0x00140000u
#define STAGE 0x000C1B60u /* Game_stage */
#define SINTAB 0x00092348u /* D_80092348: the library's quarter sine table (1025 halfwords), which RotMatrixY reads; with the table zero every angle gives the same matrix and a wrong rotation argument would pass */

static u32 asked[8];
static u32 nasked;

static s32 h_q(u32 n) {
    if (nasked < 8) {
        asked[nasked] = n;
    }
    nasked++;
    return 0;
}
static long long gen(int kind, long long a, long long b, long long c) {
    (void)kind;
    (void)a;
    (void)b;
    (void)c;
    return 0;
}

/* the set-ups write the identity into the record's matrix, then turn it (RotMatrixY multiplies the matrix it is given) */
static void ident(MATRIX *m) {
    memset(m, 0, sizeof(*m));
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 0x1000;
}

static void fresh(u8 f03, u8 f0D, u8 f0F) {
    memset(ps1ram + REC, 0xA5, 0x60);
    ps1ram[REC + 3] = f03;
    ps1ram[REC + 8] = 4;
    ps1ram[REC + 0xD] = f0D;
    ps1ram[REC + 0xF] = f0F;
    nasked = 0;
}

void functest_st05_orb_shift(void) {
    static const u8 B[] = {0xFF, 0x80, 0x7F, 0x00, 0xFE, 0x01};
    static u8 keep[0x60];
    static u8 keep_tab[1025 * 2];
    u32 i, k;
    u16 stage = 0x0105;
    u16 keep_stage;

    memcpy(keep, ps1ram + REC, sizeof(keep));
    memcpy(keep_tab, ps1ram + SINTAB, sizeof(keep_tab));
    for (i = 0; i < 1025; i++) {
        s16 v = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));

        memcpy(ps1ram + SINTAB + 2u * i, &v, 2);
    }
    memcpy(&keep_stage, ps1ram + STAGE, 2);
    memcpy(ps1ram + STAGE, &stage, 2);
    ft_gen_hook = gen;
    ft_hook_Sce_flag_test = h_q;
    for (i = 0; i < sizeof(B); i++) {
        s32 t = (s32)(s8)B[i] * 4;
        MATRIX m;
        s32 ang = (s32)(s8)B[i] * 64;

        fresh(0x07, B[i], 0);
        st05__Stg_event_object_init((StgRec *)(ps1ram + REC));
        FT_CHECK(nasked == 3);
        for (k = 0; k < 3 && k < nasked; k++) {
            FT_CHECK((s32)asked[k] == t + 0x681 + (s32)k);
        }
        FT_CHECK(ps1ram[REC + 8] == 5 && ps1ram[REC + 0xF] == 0x28);
        ident(&m);
        RotMatrixY((0x07 & 3) << 10, &m);
        FT_CHECK(memcmp(ps1ram + REC + 0x18, &m, 18) == 0);
        FT_CHECK(m.m[2][0] == 0x1000 && m.m[0][0] == 0); /* 0x07 & 3 = 3: a turn of 3072 (270 degrees) is not the identity */

        fresh(0x01, 0, B[i]);
        st05__Stg_award_a_init((StgRec *)(ps1ram + REC));
        FT_CHECK(ps1ram[REC + 8] == 5);
        ident(&m);
        RotMatrixY(ang, &m);
        FT_CHECK(memcmp(ps1ram + REC + 0x18, &m, 18) == 0);
    }
    ft_gen_hook = NULL;
    ft_hook_Sce_flag_test = NULL;
    memcpy(ps1ram + REC, keep, sizeof(keep));
    memcpy(ps1ram + SINTAB, keep_tab, sizeof(keep_tab));
    memcpy(ps1ram + STAGE, &keep_stage, 2);
}
