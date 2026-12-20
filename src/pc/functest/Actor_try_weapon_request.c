/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `Actor_try_weapon_request` (MATCHING since m7-lane6gap1) (src/main/game_8003BE40.c): the attack/action request of an actor record. The asm is read from Actor_try_weapon_request.s of the
 * matching build's split (664 bytes). With s4 = the first byte of the 12-byte row Weapon_attack_rows[(s8)rec[0x170]], s3 = the same for rec[0x171], s1 = the halfword +0x11C:
 *   while (s8)rec[0x174] & 0xC0 is 0:
 *    (a) (s8)rec[0x177] == 1, (the halfword +0x13A & s1 or (rec[0x176] & 3) == 2), (rec[0x175] & 5) == 5 and Weapon_dispatch_attack_request(rec, 0, (s16)arg1, s3) != 0: accept;
 *    (b) else (s8)rec[0x177] == 2, (+0x13C & s1 or (rec[0x176] & 3) == 1), (rec[0x175] & 3) == 3, Actor_test_pool_room() != 0 and Weapon_dispatch_attack_request(rec, 2, (s16)arg1, s4) != 0: accept;
 *        accept: the halfword +0x178 = 1, rec[0x177] = 0, rec[0x176] = 0, answer 1;
 *    (c) else (+0x13A & s1 or (rec[0x176] & 3) == 2), the halfword at rec + (s8)rec[0x171] * 8 + 0x4FA above 0 (signed) and (rec[0x175] & 5) == 5: rec[0x176] = 0,
 *        answer Weapon_dispatch_attack_request(rec, 4, (s16)arg1, s3);
 *    (d) else (+0x13C & s1 or (rec[0x176] & 3) == 1), the halfword at rec + (s8)rec[0x170] * 8 + 0x4FA above 0, (rec[0x175] & 3) == 3 and Actor_test_pool_room() != 0:
 *        rec[0x176] = 0, answer Weapon_dispatch_attack_request(rec, 6, (s16)arg1, s4);
 *   otherwise rec[0x176] = 0 and answer 0.
 * The chain below it is the real one: Weapon_dispatch_attack_request -> Weapon_apply_attack_selection -> Weapon_select_normal_attack_animation / Weapon_select_special_attack_animation / Actor_anim_request, and Actor_test_pool_room over the pool Pool_child_effect_records (all slots dead
 * here, so every counter is 0 and the answer is whether the table byte Actor_effect_limits[0] (mode 0, selector 0) is nonzero).
 *
 * Two independent expectations: (1) the literal rows `fixtures`: the complete image (the record's 0x900 bytes, the 0xC00 table bytes around Weapon_attack_rows, the pool, the counter bytes,
 * the mode / selector / table cells; every unchanged byte included) = the initial pattern plus the stores of the path taken, the chain's effect from `ch_want_e00`/`ch_want_e9c`
 * (the literal tables pinned by their own tests), the answer written out; (2) `model()`, the asm's code over the same bytes with the real callees, run before the C. Every row:
 * model == literal == C, the collateral-store control, and the model-only controls (6 wrong models, each must be rejected by the actual row runner). Random: seeded, every field
 * from edge-biased values (signed index bytes -128..127, the three request values and the halfword edges of arg1, a3 low halfword, flags with each bit); the coverage asserts name
 * every branch. */
#define CH_LEN 0x900u
#include "chain.h"

#include "memmap.h"

extern u8 Weapon_attack_rows[], Pool_child_effect_records[], Actor_effect_counts_by_class[], Actor_effect_limits[], Player_effect_limit_rows[];
extern s8 D_800B5320[], Player_mode6_effect_limit_row[];

s32 Actor_try_weapon_request(u8 *rec, s32 request);
s32 Weapon_dispatch_attack_request(u8 *rec, s32 a1, s16 a2, s32 a3);
s32 Actor_test_pool_room(void);

#define LAUNDER(sym) ({ u8 *p_ = (u8 *)(sym); __asm__("" : "+r"(p_)); p_; })
#define P_TAB ((u8 *)LAUNDER(Weapon_attack_rows))
#define P_POOL ((u8 *)LAUNDER(Pool_child_effect_records))
#define P_CNT ((u8 *)LAUNDER(Actor_effect_counts_by_class))
#define P_T37 ((u8 *)LAUNDER(Actor_effect_limits))
#define P_SEL ((u8 *)LAUNDER(Player_effect_limit_rows))
#define P_MODE ((u8 *)LAUNDER(D_800B5320))
#define P_B6D8 ((u8 *)LAUNDER(Player_mode6_effect_limit_row))

#define TAB_LO 0x600u
#define TAB_LEN 0xC00u
#define POOL_LEN (16u * 0x10Cu)
#define CNT_LO 0x10u
#define CNT_LEN 0x30u
#define IMG_LEN (CH_LEN + TAB_LEN + POOL_LEN + CNT_LEN + 0x10u)
#define OFF_TAB CH_LEN
#define OFF_POOL (OFF_TAB + TAB_LEN)
#define OFF_CNT (OFF_POOL + POOL_LEN)
#define OFF_GLB (OFF_CNT + CNT_LEN)

static int model_wrong;
typedef struct {
    int a, b, c, d, none, z37, e00;
} Stat;

static s32 model(u8 *r, s32 arg1, Stat *st) {
    /* PS1-layout: signed weapon indices at +0x170/+0x171 and held mask at +0x11C. */
    s32 s4 = P_TAB[(s8)r[0x170] * 12];
    s32 s3 = P_TAB[(s8)r[0x171] * 12];
    u32 s1 = rd16u(r + 0x11C);
    s32 t;

    /* PS1-layout: weapon state at +0x174. */
    if (model_wrong == 1 ? ((s8)r[0x174] & 0x80) == 0 : ((s8)r[0x174] & 0xC0) == 0) {
        /* PS1-layout: normal request kind +0x177, mask +0x13A, queue +0x176, and flags +0x175. */
        if ((s8)r[0x177] == 1 && ((rd16u(r + 0x13A) & s1) != 0 || (r[0x176] & 3) == 2) && (r[0x175] & 5) == 5) {
            st->e00++;
            if (Weapon_dispatch_attack_request(r, 0, (s16)arg1, s3) != 0) {
                st->a++;
                goto accept;
            }
        }
        /* PS1-layout: special request kind +0x177, mask +0x13C, queue +0x176, and flags +0x175. */
        if ((s8)r[0x177] == 2 && ((rd16u(r + 0x13C) & s1) != 0 || (r[0x176] & 3) == 1) && (r[0x175] & 3) == 3) {
            st->z37++;
            if (Actor_test_pool_room() != 0) {
                st->e00++;
                if (Weapon_dispatch_attack_request(r, 2, (s16)arg1, s4) != 0) {
                    st->b++;
                    goto accept;
                }
            }
        }
        /* PS1-layout: normal mask +0x13A and queue +0x176. */
        if ((rd16u(r + 0x13A) & s1) != 0 || (r[0x176] & 3) == 2) {
            /* PS1-layout: weapon halfword at +0x4FA indexed by +0x171, flags at +0x175. */
            if (rd16s(r + (s8)r[0x171] * 8 + 0x4FA) > 0 && (r[0x175] & (model_wrong == 2 ? 1 : 5)) == (model_wrong == 2 ? 1 : 5)) {
                r[0x176] = 0; /* PS1-layout */
                st->c++;
                st->e00++;
                return Weapon_dispatch_attack_request(r, model_wrong == 3 ? 6 : 4, (s16)arg1, s3);
            }
        }
        /* PS1-layout: special mask +0x13C and queue +0x176. */
        if ((rd16u(r + 0x13C) & s1) != 0 || (r[0x176] & 3) == 1) {
            /* PS1-layout: weapon halfword at +0x4FA indexed by +0x170, flags at +0x175. */
            if (rd16s(r + (s8)r[0x170] * 8 + 0x4FA) > (model_wrong == 4 ? 1 : 0) && (r[0x175] & 3) == 3) {
                st->z37++;
                t = Actor_test_pool_room();
                if (t != 0) {
                    r[0x176] = 0; /* PS1-layout */
                    st->d++;
                    st->e00++;
                    return Weapon_dispatch_attack_request(r, 6, (s16)arg1, model_wrong == 5 ? s3 : s4);
                }
            }
        }
    }
    /* PS1-layout: a refused request clears +0x176. */
    r[0x176] = 0;
    st->none++;
    return 0;
accept:
    /* PS1-layout: acceptance sets +0x178 and clears +0x177 and +0x176. */
    wr16(r, 0x178, 1);
    r[0x177] = 0;
    r[0x176] = model_wrong == 6 ? r[0x176] : 0;
    return 1;
}

typedef enum { P_A, P_B, P_C, P_D, P_NONE } Path;

typedef struct {
    const char *name;
    s8 b170, b171;
    u8 b174, b175, b176, b177;
    u16 h11c, h13a, h13c;
    s16 hp170, hp171; /* the halfwords at rec + b170 * 8 + 0x4FA and rec + b171 * 8 + 0x4FA */
    u8 row170, row171;   /* the first bytes of the table rows b170 and b171: s4, s3 */
    u8 t37;           /* Actor_effect_limits[0]: Actor_test_pool_room() answers it != 0 */
    s32 arg1;
    u8 mode, r112, ac, ad;
    Path path;
    int nc;           /* the Weapon_dispatch_attack_request calls the path makes, in order: their a1 and a3 (a2 is arg1 as a halfword) */
    s32 ca1[3], ca3[3];
    int z37;          /* Actor_test_pool_room ran (zeroes the 16 counters) */
    s32 want;
} Fx;

#define D0 .b170 = 1, .b171 = 2, .h11c = 0x0100, .h13a = 0x0100, .b175 = 0xFF, .b177 = 1, .hp170 = 1, .hp171 = 1, .row170 = 5, .row171 = 6, .t37 = 1, .mode = 2
/* every row starts from the defaults D0; a later designator of the row deliberately overrides one of them */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
static const Fx fixtures[] = {
    {.name = "(a) arg1 0: E00 req 0 (selector 1), accepted", D0, .arg1 = 0, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) arg1 1, s3 6: E00 req 1 runs selector 0", D0, .arg1 = 1, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) arg1 0x10001 -> (s16) 1", D0, .arg1 = 0x10001, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) arg1 5: E00 answers 1 with no call", D0, .arg1 = 5, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) via the +0x176 & 3 == 2 (no +0x13A bit)", D0, .h13a = 0x0200, .b176 = 0xFE, .arg1 = 0, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) +0x175 = 5: bits 0 and 2", D0, .b175 = 5, .arg1 = 0, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "(a) +0x174 = 0x3F: not blocked (bits 6 and 7 clear)", D0, .b174 = 0x3F, .arg1 = 0, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {6}, .want = 1},
    {.name = "+0x174 = 0x40: blocked: answer 0, +0x176 cleared", D0, .b174 = 0x40, .b176 = 0x77, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "+0x174 = 0x80: blocked", D0, .b174 = 0x80, .b176 = 0x77, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "+0x174 = 0xC0: blocked", D0, .b174 = 0xC0, .b176 = 0x77, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(a) refused (arg1 1, s3 0: E00 clears +9, answers 0) then (c): arg1 1 again, s3 0: refused again, answer 0", D0, .row171 = 0, .arg1 = 1, .path = P_C, .nc = 2, .ca1 = {0, 4}, .ca3 = {0, 0},
     .want = 0},
    {.name = "(a) fails (+0x175 = 0xFA: bit 0 clear), (b) not (+0x177 = 1), (c) needs +0x175 & 5 = 5: fails, (d) +0x175 & 3 = 2: fails: answer 0", D0, .b175 = 0xFA, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(a) +0x177 = 0: nothing; (c) runs: E00(4, arg1 0: selector 5)", D0, .b177 = 0, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {6}, .want = 1},
    {.name = "(a) +0x177 = 0xFF (-1): not 1; (c)", D0, .b177 = 0xFF, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {6}, .want = 1},
    {.name = "(c) hp171 = 0: not above 0; (d) +0x13C = 0, +0x176 & 3 = 0: answer 0", D0, .b177 = 0, .hp171 = 0, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) hp171 = -1: not above 0", D0, .b177 = 0, .hp171 = -1, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) hp171 = 0x8000: negative", D0, .b177 = 0, .hp171 = (s16)0x8000, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) hp171 = 0x7FFF", D0, .b177 = 0, .hp171 = 0x7FFF, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {6}, .want = 1},
    {.name = "(c) b171 = -1 (row -1, +0x4F2): s3 from the row before", D0, .b171 = -1, .b177 = 0, .hp171 = 3, .row171 = 9, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {9}, .want = 1},
    {.name = "(c) b171 = -128 (row -128, +0x10A)", D0, .b171 = -128, .b177 = 0, .hp171 = 3, .row171 = 9, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {9}, .want = 1},
    {.name = "(c) b171 = 127 (row 127, +0x8F2)", D0, .b171 = 127, .b177 = 0, .hp171 = 3, .row171 = 9, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {9}, .want = 1},
    {.name = "(c) arg1 2, s3 0: E00 req 2 refuses: answer 0 (no store)", D0, .b177 = 0, .row171 = 0, .arg1 = 2, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {0}, .want = 0},
    {.name = "(c) arg1 7: answer 1", D0, .b177 = 0, .arg1 = 7, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {6}, .want = 1},
    {.name = "(c) +0x175 = 0xFB (bit 0 set, bit 2 clear): no", D0, .b177 = 0, .b175 = 0xFB, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) +0x175 = 0xFE (bit 2 set, bit 0 clear): no", D0, .b177 = 0, .b175 = 0xFE, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) via +0x176 & 3 == 2", D0, .b177 = 0, .h13a = 0, .b176 = 0xAA, .arg1 = 0, .path = P_C, .nc = 1, .ca1 = {4}, .ca3 = {6}, .want = 1},
    {.name = "(c) via +0x176 & 3 == 3: no", D0, .b177 = 0, .h13a = 0, .b176 = 0xAB, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(c) +0x11C & +0x13A = 0: no", D0, .b177 = 0, .h13a = 0x0200, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(b) +0x177 = 2, +0x13C bit, 37440 true: E00(2, arg1 0: selector 3), accepted", D0, .b177 = 2, .h13a = 0, .h13c = 0x0100, .arg1 = 0, .path = P_B, .nc = 1, .ca1 = {2}, .ca3 = {5}, .z37 = 1,
     .want = 1},
    {.name = "(b) arg1 1: E00 req 1 (s4 5: selector 2)", D0, .b177 = 2, .h13a = 0, .h13c = 0x0100, .arg1 = 1, .path = P_B, .nc = 1, .ca1 = {2}, .ca3 = {5}, .z37 = 1, .want = 1},
    {.name = "(b) via +0x176 & 3 == 1", D0, .b177 = 2, .h13a = 0, .h13c = 0, .b176 = 0x01, .arg1 = 0, .path = P_B, .nc = 1, .ca1 = {2}, .ca3 = {5}, .z37 = 1, .want = 1},
    {.name = "(b) +0x175 = 3: bits 0 and 1", D0, .b177 = 2, .b175 = 3, .h13a = 0, .h13c = 0x0100, .arg1 = 0, .path = P_B, .nc = 1, .ca1 = {2}, .ca3 = {5}, .z37 = 1, .want = 1},
    {.name = "(b) 37440 false (table byte 0): (c) runs next: +0x13A is 0 and +0x176 & 3 is 0: no; (d) 37440 again false: answer 0", D0, .b177 = 2, .h13a = 0, .h13c = 0x0100, .t37 = 0, .arg1 = 0,
     .path = P_NONE, .z37 = 1, .want = 0},
    {.name = "(b) E00 refuses (arg1 1, s4 0): (c) no, (d) runs: 37440 true: E00(6, 1, s4 0): refuses too: answer 0", D0, .b177 = 2, .h13a = 0, .h13c = 0x0100, .row170 = 0, .arg1 = 1, .path = P_D,
     .nc = 2, .ca1 = {2, 6}, .ca3 = {0, 0}, .z37 = 1, .want = 0},
    {.name = "(d) +0x177 = 0: 37440, E00(6, arg1 0: selector 7)", D0, .b177 = 0, .h13a = 0, .h13c = 0x0100, .arg1 = 0, .path = P_D, .nc = 1, .ca1 = {6}, .ca3 = {5}, .z37 = 1, .want = 1},
    {.name = "(d) hp170 = 0: no", D0, .b177 = 0, .h13a = 0, .h13c = 0x0100, .hp170 = 0, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(d) hp170 = -1: no", D0, .b177 = 0, .h13a = 0, .h13c = 0x0100, .hp170 = -1, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(d) hp170 = 1, +0x175 & 3 = 3 needed: 0xFD: no", D0, .b177 = 0, .b175 = 0xFD, .h13a = 0, .h13c = 0x0100, .arg1 = 0, .path = P_NONE, .want = 0},
    {.name = "(d) 37440 false: no E00, answer 0", D0, .b177 = 0, .h13a = 0, .h13c = 0x0100, .t37 = 0, .arg1 = 0, .path = P_NONE, .z37 = 1, .want = 0},
    {.name = "(d) b170 = -1, row -1 and +0x4F2", D0, .b170 = -1, .b177 = 0, .h13a = 0, .h13c = 0x0100, .hp170 = 4, .row170 = 8, .arg1 = 0, .path = P_D, .nc = 1, .ca1 = {6}, .ca3 = {8}, .z37 = 1,
     .want = 1},
    {.name = "(d) b170 = -128", D0, .b170 = -128, .b177 = 0, .h13a = 0, .h13c = 0x0100, .hp170 = 4, .row170 = 8, .arg1 = 0, .path = P_D, .nc = 1, .ca1 = {6}, .ca3 = {8}, .z37 = 1, .want = 1},
    {.name = "(d) b170 = 127", D0, .b170 = 127, .b177 = 0, .h13a = 0, .h13c = 0x0100, .hp170 = 4, .row170 = 8, .arg1 = 0, .path = P_D, .nc = 1, .ca1 = {6}, .ca3 = {8}, .z37 = 1, .want = 1},
    {.name = "(d) arg1 -1 (halfword edge): E00 answers 1", D0, .b177 = 0, .h13a = 0, .h13c = 0x0100, .arg1 = -1, .path = P_D, .nc = 1, .ca1 = {6}, .ca3 = {5}, .z37 = 1, .want = 1},
    {.name = "(a) rows with s3 / s4 swapped: (a) uses s3 (row b171), (b) s4 (row b170)", D0, .row170 = 0, .row171 = 7, .arg1 = 1, .path = P_A, .nc = 1, .ca1 = {0}, .ca3 = {7}, .want = 1},
    {.name = "(b) with s4 0 and s3 7: arg1 2 refuses", D0, .b177 = 2, .h13a = 0, .h13c = 0x0100, .row170 = 0, .row171 = 7, .arg1 = 2, .path = P_D, .nc = 2, .ca1 = {2, 6}, .ca3 = {0, 0}, .z37 = 1,
     .want = 0},
};
#pragma GCC diagnostic pop

static unsigned fx_fail;
typedef struct {
    unsigned n, a, b, c, d, none, blocked, z37, e00, e00_refused, neg_idx, hp_pos, hp_neg;
} Counts;
static Counts ct;

static void snap(u8 *img) {
    memcpy(img, rec_at(0), CH_LEN);
    memcpy(img + OFF_TAB, P_TAB - TAB_LO, TAB_LEN);
    memcpy(img + OFF_POOL, P_POOL, POOL_LEN);
    memcpy(img + OFF_CNT, P_CNT - CNT_LO, CNT_LEN);
    img[OFF_GLB + 0] = P_MODE[0];
    img[OFF_GLB + 1] = P_SEL[0];
    img[OFF_GLB + 2] = P_T37[0];
    img[OFF_GLB + 3] = P_B6D8[0];
}
static void restore(const u8 *img) {
    memcpy(rec_at(0), img, CH_LEN);
    memcpy(P_TAB - TAB_LO, img + OFF_TAB, TAB_LEN);
    memcpy(P_POOL, img + OFF_POOL, POOL_LEN);
    memcpy(P_CNT - CNT_LO, img + OFF_CNT, CNT_LEN);
    P_MODE[0] = img[OFF_GLB + 0];
    P_SEL[0] = img[OFF_GLB + 1];
    P_T37[0] = img[OFF_GLB + 2];
    P_B6D8[0] = img[OFF_GLB + 3];
}

/* the window's pattern: the record, the table rows, the pool with every slot dead (flag byte bit 0 clear), the counters, the globals (mode 0, selector 0) */
static void fill_all(void) {
    u32 k;

    ch_fill();
    for (k = 0; k < TAB_LEN; k++)
        (P_TAB - TAB_LO)[k] = (u8)(0x20 + k * 5);
    for (k = 0; k < POOL_LEN; k++)
        P_POOL[k] = (u8)(0x5A + k * 3);
    for (k = 0; k < 16; k++)
        P_POOL[k * 0x10C] &= 0xFE;
    for (k = 0; k < CNT_LEN; k++)
        (P_CNT - CNT_LO)[k] = 0x11;
    P_MODE[0] = 0;
    P_SEL[0] = 0;
    P_B6D8[0] = 5;
    P_T37[0] = 1;
}

static void run_one(const Fx *x, s32 arg1, const char *what) {
    static u8 init[IMG_LEN], img_m[IMG_LEN], img_c[IMG_LEN], want[IMG_LEN];
    static Stat st;
    s32 rm, rc;

    snap(init);
    memset(&st, 0, sizeof(st));
    rm = model(rec_at(0), arg1, &st);
    snap(img_m);
    restore(init);
    rc = Actor_try_weapon_request(rec_at(0), arg1);
    snap(img_c);
    RK(rm == rc);
    RK(memcmp(img_m, img_c, IMG_LEN) == 0);
    if (x != NULL) {
        int ok, k;
        s32 r = 1;

        memcpy(want, init, IMG_LEN);
        for (k = 0; k < x->nc; k++)
            r = ch_want_e00(want, x->ca1[k], (s16)arg1, x->ca3[k]);
        if (x->z37)
            memset(want + OFF_CNT + CNT_LO, 0, 16);
        if (x->path == P_A || x->path == P_B) {
            want[0x178] = 1;
            want[0x179] = 0;
            want[0x177] = 0;
        }
        want[0x176] = 0;
        (void)r;
        ok = rc == x->want && rm == x->want;
        if (!ok) {
            if (!chain_quiet)
                fprintf(stderr, "%s: result C %d model %d want %d\n", what, (int)rc, (int)rm, (int)x->want);
            fx_fail++;
        }
        RK(ok);
        ok = chain_quiet ? (!fi_differs(want, img_m, IMG_LEN) && !fi_differs(want, img_c, IMG_LEN))
                         : (!fi_cmp(what, "the model", want, img_m, 0, IMG_LEN) && !fi_cmp(what, "the C", want, img_c, 0, IMG_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want, img_c, img_m, IMG_LEN));
    } else {
        ct.n++;
        ct.a += st.a > 0;
        ct.b += st.b > 0;
        ct.c += st.c > 0;
        ct.d += st.d > 0;
        ct.none += st.none > 0;
        ct.z37 += st.z37 > 0;
        ct.e00 += st.e00 > 0;
        ct.e00_refused += st.e00 > 0 && rm == 0 && (st.c > 0 || st.d > 0);
        ct.blocked += ((s8)init[0x174] & 0xC0) != 0;
    }
}

static void fx_run(const Fx *x) {
    u8 *r;

    fill_all();
    r = rec_at(0);
    /* PS1-layout: literal case inputs for weapon indices and state at +0x170..+0x177,
     * masks at +0x11C/+0x13A/+0x13C, indexed halfwords from +0x4FA, and mode bytes at +9/+0x112/+0xAC/+0xAD. */
    r[0x170] = (u8)x->b170;
    r[0x171] = (u8)x->b171;
    r[0x174] = x->b174;
    r[0x175] = x->b175;
    r[0x176] = x->b176;
    r[0x177] = x->b177;
    wr16(r, 0x11C, x->h11c);
    wr16(r, 0x13A, x->h13a);
    wr16(r, 0x13C, x->h13c);
    wr16(r, 0x4FA + x->b170 * 8, (u16)x->hp170);
    wr16(r, 0x4FA + x->b171 * 8, (u16)x->hp171);
    P_TAB[x->b170 * 12] = x->row170;
    P_TAB[x->b171 * 12] = x->row171;
    r[9] = x->mode;
    r[0x112] = x->r112;
    if (x->ac) {
        /* PS1-layout: optional case inputs at +0xAC/+0xAD. */
        r[0xAC] = x->ac;
        r[0xAD] = x->ad;
    }
    P_T37[0] = x->t37;
    run_one(x, x->arg1, x->name);
}

static s32 edge_idx(void) {
    static const s32 e[] = {0, 1, 2, -1, -2, 127, -128, 5, -5, 60, -60};
    return rng() % 3 ? e[rng() % (sizeof(e) / sizeof(e[0]))] : (s32)(s8)rng();
}

static void run_case(void) {
    static const s32 args[] = {0, 1, 2, 3, 4, 5, 6, -1, -2, 0x7FFF, -32768, 0x10000, 0x10001, 0x10002, 0xFFFF, 0x20000, 0x30000, 7};
    u8 *r;
    s32 i170, i171;
    char what[32];

    fill_all();
    r = rec_at(0);
    i170 = edge_idx();
    i171 = rng() % 8 ? edge_idx() : i170;
    /* PS1-layout: random case inputs for the same weapon fields at +0x170..+0x177,
     * masks at +0x11C/+0x13A/+0x13C, indexed halfwords from +0x4FA, and mode bytes at +9/+0x112/+0xAC/+0xAD. */
    r[0x170] = (u8)i170;
    r[0x171] = (u8)i171;
    r[0x174] = rng() % 2 ? (u8)(rng() & 0x3F) : (u8)rng();
    r[0x175] = rng() % 3 ? (u8)(rng() % 2 ? 0xFF : (rng() | 3)) : (u8)rng();
    r[0x176] = rng() % 3 ? (u8)rng() : (u8)(rng() & 3);
    r[0x177] = (u8)(rng() % 4 == 0 ? rng() : rng() % 4);
    wr16(r, 0x11C, rng() % 3 ? 0x0100 : rng());
    wr16(r, 0x13A, rng() % 2 ? 0x0100 : (rng() % 2 ? 0 : rng()));
    wr16(r, 0x13C, rng() % 2 ? 0x0100 : (rng() % 2 ? 0 : rng()));
    wr16(r, 0x4FA + i170 * 8, rng() % 3 ? (u16)rnd(-2, 3) : (u16)rng());
    wr16(r, 0x4FA + i171 * 8, rng() % 3 ? (u16)rnd(-2, 3) : (u16)rng());
    P_TAB[i170 * 12] = rng() % 3 ? (u8)rnd(0, 3) : (u8)rng();
    P_TAB[i171 * 12] = rng() % 3 ? (u8)rnd(0, 3) : (u8)rng();
    r[9] = (u8)rnd(0, 12);
    r[0x112] = (u8)rnd(-3, 4);
    r[0xAC] = (u8)rng();
    r[0xAD] = rng() % 2 ? r[0xAC] : (u8)rng();
    P_T37[0] = rng() % 4 ? 1 : 0;
    ct.neg_idx += i170 < 0 || i171 < 0;
    snprintf(what, sizeof(what), "random case %u", ct.n);
    run_one(NULL, args[rng() % (sizeof(args) / sizeof(args[0]))], what);
}

/* the model-only control: each wrong model must be rejected by at least one row of the actual row runner: 1 only bit 7 of +0x174 blocks, 2 (c) tests +0x175 & 1, 3 (c) calls
 * E00 with a1 6, 4 (d) wants the halfword above 1, 5 (d) passes s3 instead of s4, 6 the accept keeps +0x176 */
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= 6; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            model_wrong = w;
            chain_quiet = 1;
            fx_run(&fixtures[i]);
            chain_quiet = 0;
            model_wrong = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        if (rejected < 1)
            fprintf(stderr, "model control %d rejected %u\n", w, rejected);
        FT_CHECK(rejected >= 1);
    }
}

void functest_Actor_try_weapon_request(void) {
    int i;
    static u8 saved[IMG_LEN];

    snap(saved);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    memset(&ct, 0, sizeof(ct));
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80040B68 counts: cases %u a %u b %u c %u d %u none %u blocked %u z37 %u e00 %u e00-refused %u neg-idx %u\n", ct.n, ct.a, ct.b, ct.c, ct.d, ct.none, ct.blocked,
                ct.z37, ct.e00, ct.e00_refused, ct.neg_idx);
    FT_CHECK(ct.a > 500 && ct.b > 200 && ct.c > 500 && ct.d > 200 && ct.none > 1000 && ct.blocked > 3000 && ct.z37 > 500 && ct.e00_refused > 50 && ct.neg_idx > 5000);
    restore(saved);
}
