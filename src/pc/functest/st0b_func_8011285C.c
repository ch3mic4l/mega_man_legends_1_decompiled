/* DATA-OK: synthetic table values, records and camera entries; the behaviour is modelled on the assembly. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
/* st0b func_8011285C, a step routine on f09 (0..5) over four 5-entry tables indexed by (s8)f0D, and its st0d twin
 * func_80104C9C (byte-identical asm apart from the relocations), run through one run_case. The model follows the asm:
 * 0: the player's f184 against the record's address; 1: func_80053A08(0, a1); 2: the D_80098A58 bit 27 return and the
 * Sce_flag_test(a0) arms; 3: the halfword D_80098A72; 4: the player's fBD bit 6 clear; 5: func_8001DA8C(s1), then for
 * (s8)f0E == 1 the camera entry copy, func_80052528(the record's address), func_800318D8(the record); f09 >= 6 nothing.
 * Every call is logged in order with its arguments; the record, the player, the camera block and the flag words are
 * compared byte for byte. */
void st0b__func_8011285C(StgRec *, s16 *);
void st0d__func_80104C9C(StgRec *, s32 *);
extern s32 D_8011BBCC[5], D_8011BBE0[5], D_8011BC18[5], D_8011BC2C[5];
extern s32 D_8010DC14[5], D_8010DC28[5], D_8010DC60[5], D_8010DC74[5];
#define NONE 0x7FFFFFFF
#define REC 0x140000u
#define RSZ 0x100u
#define COL 0x141000u
#define PL 0x000B51B0u   /* D_800B51B0, the player */
#define PSZ 0x200u
#define CAM 0x000C3550u  /* D_800C3560..D_800C3571 with margins */
#define CSZ 0x30u
#define GLB 0x00098A50u  /* D_80098A58 (word) and D_80098A72 (halfword) with margins */
#define GSZ 0x30u
enum { K_SCE = 100, K_REF, K_18D8 };
enum { P_C0_HIT, P_C0_MISS, P_C1_CALL, P_C1_NONE, P_C2_BIT, P_C2_A0NONE, P_C2_YES, P_C2_NO, P_C2N_A0NONE, P_C2N_YES, P_C2N_NO,
       P_C3_WAIT, P_C3_GO, P_C4, P_C5_NOS1, P_C5_DIRECT, P_C5_ASKYES, P_C5_ASKNO, P_C5_COL, P_C5_NOCOL, P_C5_F0D4, P_C5_ELSE,
       P_DEFAULT, P_N };
typedef struct { int kind; long long a, b; } Call;
static Call got[8], want[8];
static int ngot, nwant;
static s32 answer;
static unsigned paths[P_N];

static void log_got(int kind, long long a, long long b) {
    FT_CHECK(ngot < 8);
    if (ngot < 8) { got[ngot].kind = kind; got[ngot].a = a; got[ngot].b = b; ngot++; }
}
static void log_want(int kind, long long a, long long b) {
    want[nwant].kind = kind; want[nwant].a = a; want[nwant].b = b; nwant++;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_53A08 || kind == FTG_DA8C || kind == FTG_17C30);
    FT_CHECK(c == 0);
    log_got(kind, a, b);
    return 0x5A5A;
}
static void h_pool(int kind, long long a) {
    FT_CHECK(kind == FTP_REF || kind == FTP_18D8);
    log_got(kind == FTP_REF ? K_REF : K_18D8, a, 0);
}
static s32 h_flag(u32 n) {
    log_got(K_SCE, (long long)n, 0);
    return answer;
}
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 seed;
static u8 rnd(void) { seed = seed * 1103515245u + 12345u; return (u8)(seed >> 16); }

/* the Sce_flag_test(a0) arm of step 2 */
static void model_ask(u8 *er, u32 a0, int yes, int no) {
    log_want(K_SCE, (long long)a0, 0);
    if (answer != 0) {
        log_want(FTG_17C30, 0xA, 0);
        er[9] = 3; paths[yes]++; /* PS1-layout */
    } else {
        er[0xE] = 0; er[9] = 4; paths[no]++; /* PS1-layout */
    }
}

/* typed adapters: each entry point is called through its own declared type (its second parameter is unread) */
static void call_st0b(StgRec *rec) { st0b__func_8011285C(rec, NULL); }
static void call_st0d(StgRec *rec) { st0d__func_80104C9C(rec, NULL); }
static void run_case(void (*fn)(StgRec *), s32 *t_a1, s32 *t_s1, s32 *t_col, s32 *t_a0) {
    u8 save_r[RSZ], save_p[PSZ], save_c[CSZ], save_g[GSZ], save_col[0x50];
    u8 er[RSZ], ep[PSZ], ec[CSZ], eg[GSZ];
    s32 save_t[4][5];
    u8 *rec = ps1ram + REC, *pl = ps1ram + PL, *cam = ps1ram + CAM, *glb = ps1ram + GLB, *col = ps1ram + COL;
    u32 recaddr = PS1_A(rec);
    unsigned f09, idx, tabs, ai, bit, a72, f0e, bind, i;
    static const s32 answers[3] = { 0, 1, 0x10000 };
    static const u8 f0es[4] = { 0, 1, 2, 0xFF };
    static const s32 vals[5] = { 0x12, 0x7FFFFFFE, -1, (s32)PS1_KSEG0_BASE, 0x345 };

    memcpy(save_r, rec, RSZ); memcpy(save_p, pl, PSZ); memcpy(save_c, cam, CSZ); memcpy(save_g, glb, GSZ);
    memcpy(save_col, col, sizeof save_col);
    memcpy(save_t[0], t_a1, 20); memcpy(save_t[1], t_s1, 20); memcpy(save_t[2], t_col, 20); memcpy(save_t[3], t_a0, 20);
    memset(paths, 0, sizeof paths);
    for (i = 0; i < sizeof save_col; i++) col[i] = (u8)(i * 7u + 0x21); /* five 16-byte camera entries */
    ft_gen_hook = h_gen; ft_hook_pool = h_pool; ft_hook_Sce_flag_test = h_flag;
    seed = PS1_KSEG0_BASE | 0x11285Cu;
    for (f09 = 0; f09 < 8; f09++) for (idx = 0; idx < 5; idx++) for (tabs = 0; tabs < 16; tabs++) for (ai = 0; ai < 3; ai++)
    for (bit = 0; bit < 2; bit++) for (a72 = 0; a72 < 2; a72++) for (f0e = 0; f0e < 4; f0e++) for (bind = 0; bind < 2; bind++) {
        s32 a1 = (tabs & 1) ? vals[idx] : NONE;
        s32 s1 = (tabs & 2) ? vals[(idx + 1) % 5] : NONE;
        s32 cv = (tabs & 4) ? (s32)PS1_A(col + idx * 16) : NONE;
        s32 a0 = (tabs & 8) ? vals[(idx + 2) % 5] : NONE;
        u32 w;
        /* the other entries of each table hold values the routine must not pick */
        for (i = 0; i < 5; i++) { t_a1[i] = 0x1000 + i; t_s1[i] = 0x2000 + i; t_col[i] = NONE; t_a0[i] = 0x3000 + i; }
        t_a1[idx] = a1; t_s1[idx] = s1; t_col[idx] = cv; t_a0[idx] = a0;
        for (i = 0; i < RSZ; i++) rec[i] = rnd();
        for (i = 0; i < PSZ; i++) pl[i] = rnd();
        for (i = 0; i < CSZ; i++) cam[i] = rnd();
        for (i = 0; i < GSZ; i++) glb[i] = rnd();
        rec[9] = (u8)f09; rec[0xD] = (u8)idx; rec[0xE] = f0es[f0e]; /* PS1-layout */
        w32(pl + 0x184, bind ? recaddr : recaddr ^ 0x40u); /* PS1-layout */
        w = r32(glb + 8); /* PS1-layout */
        w32(glb + 8, bit ? (w | 0x08000000u) : (w & ~0x08000000u)); /* PS1-layout */
        if (a72) { if (glb[0x22] == 0 && glb[0x23] == 0) glb[0x22] = 1; } else { glb[0x22] = 0; glb[0x23] = 0; } /* PS1-layout */
        glb[0x20] |= 0x80; glb[0x24] |= 0x80; /* PS1-layout: the neighbours of the halfword are never 0 */
        answer = answers[ai];
        memcpy(er, rec, RSZ); memcpy(ep, pl, PSZ); memcpy(ec, cam, CSZ); memcpy(eg, glb, GSZ);
        ngot = nwant = 0;

        switch (f09) {
        case 0:
            if (r32(ep + 0x184) == recaddr) { w32(ep + 0x184, 0); ep[0xBD] |= 0x40; er[9]++; paths[P_C0_HIT]++; }
            else paths[P_C0_MISS]++;
            break;
        case 1:
            if (a1 != NONE) { log_want(FTG_53A08, 0, a1); paths[P_C1_CALL]++; } else paths[P_C1_NONE]++;
            er[9]++;
            break;
        case 2:
            if (a1 != NONE) {
                if (r32(eg + 8) & 0x08000000u) { paths[P_C2_BIT]++; break; }
                if (a0 == NONE) { er[9] = 4; paths[P_C2_A0NONE]++; }
                else model_ask(er, (u32)a0, P_C2_YES, P_C2_NO);
            } else {
                if (a0 == a1) { er[9] = 4; paths[P_C2N_A0NONE]++; }
                else model_ask(er, (u32)a0, P_C2N_YES, P_C2N_NO);
            }
            break;
        case 3:
            if (eg[0x22] != 0 || eg[0x23] != 0) { paths[P_C3_WAIT]++; break; }
            er[9]++; paths[P_C3_GO]++;
            break;
        case 4:
            ep[0xBD] &= 0xBF; er[9]++; paths[P_C4]++;
            break;
        case 5:
            if (s1 == NONE) paths[P_C5_NOS1]++;
            else if (a0 == NONE) { log_want(FTG_DA8C, (long long)(u32)s1, 0); paths[P_C5_DIRECT]++; }
            else {
                log_want(K_SCE, (long long)(u32)a0, 0);
                if (answer != 0) { log_want(FTG_DA8C, (long long)(u32)s1, 0); paths[P_C5_ASKYES]++; } else paths[P_C5_ASKNO]++;
            }
            if ((s8)er[0xE] == 1) {
                if (cv != NONE) {
                    const u8 *c = col + idx * 16;
                    ec[0x1C] = c[8]; ec[0x1E] = c[9]; ec[0x1F] = c[0xA]; /* PS1-layout: D_800C356C, 356E, 356F */
                    memcpy(ec + 0x10, c, 6); memcpy(ec + 0x1A, c + 6, 2); /* PS1-layout: D_800C3560/62/64, D_800C356A */
                    ec[0x1D] = 0; ec[0x21] = 0xFF; ec[0x20] = (idx == 4) ? 0xFF : 2;
                    paths[P_C5_COL]++;
                    if (idx == 4) paths[P_C5_F0D4]++;
                } else paths[P_C5_NOCOL]++;
                log_want(K_REF, (long long)(s32)recaddr, 0);
                log_want(K_18D8, (long long)(intptr_t)rec, 0);
            } else {
                er[0xE] = 1; er[9] = 0; paths[P_C5_ELSE]++;
            }
            break;
        default:
            paths[P_DEFAULT]++;
            break;
        }
        fn((StgRec *)rec);
        FT_CHECK(ngot == nwant);
        for (i = 0; i < (unsigned)nwant && i < (unsigned)ngot; i++)
            FT_CHECK(got[i].kind == want[i].kind && got[i].a == want[i].a && got[i].b == want[i].b);
        FT_CHECK(memcmp(rec, er, RSZ) == 0);
        FT_CHECK(memcmp(pl, ep, PSZ) == 0);
        FT_CHECK(memcmp(cam, ec, CSZ) == 0);
        FT_CHECK(memcmp(glb, eg, GSZ) == 0);
    }
    for (i = 0; i < P_N; i++) FT_CHECK(paths[i] > 0);
    ft_gen_hook = NULL; ft_hook_pool = NULL; ft_hook_Sce_flag_test = NULL;
    memcpy(t_a1, save_t[0], 20); memcpy(t_s1, save_t[1], 20); memcpy(t_col, save_t[2], 20); memcpy(t_a0, save_t[3], 20);
    memcpy(col, save_col, sizeof save_col);
    memcpy(rec, save_r, RSZ); memcpy(pl, save_p, PSZ); memcpy(cam, save_c, CSZ); memcpy(glb, save_g, GSZ);
}
void functest_st0b_func_8011285C(void) {
    run_case(call_st0b, D_8011BBCC, D_8011BBE0, D_8011BC18, D_8011BC2C);
    run_case(call_st0d, D_8010DC14, D_8010DC28, D_8010DC60, D_8010DC74);
}
