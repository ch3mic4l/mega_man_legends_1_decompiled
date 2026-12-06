/* DATA-OK: synthetic records and table bytes only. m7-sceneuse1 r3 (the d16sweep8 item): st06 St06_init_city_hall_linked_slots and
 * St06_place_city_hall_linked_slots, the seven-record spawn and its re-placement.
 * ASM St06_init_city_hall_linked_slots: switch on +9. Case 0: +9 += 1; then for i = 0..6 take a record o from Pool_take_class20_actor and, if one
 * comes, with e = St06_city_hall_linked_slot_inits + i * 0x10: St06_city_hall_linked_slot_actors[i] = o's PS1 address, o +0/+2/+4/+3 = e bytes +0..+3, the word
 * o +8 = 0 (the D16 site: STG_SET_BYTE_QUAD over f08/f09/state/f0B), the word o +0xC = e word +4, o +0xC |= 0x10,
 * o +0x14/+0x16/+0x18 = e halfwords +8/+0xA/+0xC, the words o +0x1C/+0x20/+0x24 = those (signed) << 16, o +0x54 = 0,
 * o +0x56 = e +0xE, o +0x58 = 0, the word o +0x328 = 0 (for i == 5: St06_city_hall_linked_slot_actors[1] as it then is). Case 1: when the
 * byte D_800C4C48 is nonzero, +9 += 1 and the halfword +0xA = 0. Case 2: when it is 0, +9 = 0, +0xA = 0, +8 += 1.
 * Any other +9: nothing.
 * ASM St06_place_city_hall_linked_slots: St06_linked_slot_mask_04_count = St06_linked_slot_kind_20_count = St06_linked_slot_mask = 0; for i = 0..6, o = the record at St06_city_hall_linked_slot_actors[i], e =
 * St06_city_hall_linked_slot_places + i * 0x10: St06_linked_slot_mask |= 1 << i, the word o +8 = 0 (the second D16 site), o +0xC = e word +4, the same
 * position, f54/f56/f58 stores as above and the word o +0x328 = 0; then +8 += 1.
 * The test hooks the allocator (ft_hook_st08_hit, FTG_ST08_31418) and compares the caller record, the seven record
 * windows (bytes +0..+0x32B) and the globals with a model. Negative controls: models that clear only the byte +8 or
 * only the halfword +8 (the rest of the word kept from before) must each differ from the C's image (each counted); so
 * must models that store only the byte or the halfword +0xC of the e word +4 (the PS1_SET_BYTE_QUAD_WORD site, sceneuse1 r5)
 * or only the halfword +0x328 of its word (the pair macro sites).
 * Saved and put back: the record windows, both tables, St06_linked_slot_mask/A4/A8/AC and the byte D_800C4C48.
 * Two registry rows (sceneuse1 r5): st06_St06_init_city_hall_linked_slots and st06_St06_place_city_hall_linked_slots, one per FAKEMATCH function. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st06__St06_init_city_hall_linked_slots(StgRec *);
void st06__St06_place_city_hall_linked_slots(StgRec *);
extern u8 D_800C4C48[];
extern u16 St06_linked_slot_mask;
extern u8 St06_linked_slot_kind_20_count;
extern s8 St06_linked_slot_mask_04_count;
extern u32 St06_city_hall_linked_slot_actors[7];
extern u8 St06_city_hall_linked_slot_inits[];
extern u8 St06_city_hall_linked_slot_places[];

#define Q_SELF 0x142000u
#define Q_SELFWIN 0x60u
#define Q_REC 0x140000u
#define Q_WIN 0x330u
#define Q_N 7u

static u8 q_want[Q_N * Q_WIN], q_before[Q_N * Q_WIN];
static unsigned q_alloc, q_give_mask, q_bad, q_part[3];

static u16 rd16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static u32 rd32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static long long q_hook(int kind, long long a, long long b, long long c) {
    unsigned k;
    (void)a; (void)b; (void)c;
    if (kind != FTG_ST08_31418) { q_bad++; return 0; }
    k = q_alloc++;
    if (ps1ram[Q_SELF + 9] != 1) q_bad++; /* +9 is stepped before the first record is taken */
    return k < Q_N && (q_give_mask >> k & 1) ? (long long)(intptr_t)(ps1ram + Q_REC + k * Q_WIN) : 0;
}

/* the position, f54/f56/f58 and +0x328 stores both functions make for one record */
static void q_place(u8 *m, const u8 *e, u32 w328) {
    wr32(m, 8, 0);
    wr32(m, 0xC, rd32(e, 4));
    wr16(m, 0x14, rd16(e, 8)); wr16(m, 0x16, rd16(e, 0xA)); wr16(m, 0x18, rd16(e, 0xC));
    wr32(m, 0x1C, (u32)(s32)(s16)rd16(e, 8) << 16);
    wr32(m, 0x20, (u32)(s32)(s16)rd16(e, 0xA) << 16);
    wr32(m, 0x24, (u32)(s32)(s16)rd16(e, 0xC) << 16);
    wr16(m, 0x54, 0); wr16(m, 0x56, rd16(e, 0xE)); wr16(m, 0x58, 0);
    wr32(m, 0x328, w328);
}

static void q_seed(unsigned seed, u8 *t1, u8 *t2) {
    unsigned i;
    for (i = 0; i < Q_N * Q_WIN; i++) ps1ram[Q_REC + i] = (u8)(i * 29 + seed * 13 + 1) | 0x40; /* never 0 */
    for (i = 0; i < Q_SELFWIN; i++) ps1ram[Q_SELF + i] = (u8)(i * 37 + seed * 11 + 3) | 0x20;
    for (i = 0; i < Q_N * 0x10; i++) { t1[i] = (u8)(i * 17 + seed * 5); t2[i] = (u8)(i * 23 + seed * 3 + 9); }
    for (i = 0; i < Q_N; i++) St06_city_hall_linked_slot_actors[i] = seed * 0x01010101u + i;
    St06_linked_slot_mask = (u16)(seed * 0x1111); St06_linked_slot_kind_20_count = (u8)(seed | 1); St06_linked_slot_mask_04_count = (s8)(seed | 2);
    memcpy(q_before, ps1ram + Q_REC, sizeof q_before);
}

/* the two short controls for the word +8 of record k: the C's image must differ from each */
static void q_controls(unsigned k, unsigned *lo8, unsigned *lo16) {
    static u8 alt[Q_N * Q_WIN];
    memcpy(alt, q_want, sizeof alt);
    memcpy(alt + k * Q_WIN + 9, q_before + k * Q_WIN + 9, 3); /* only the byte f08 cleared */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, sizeof alt) != 0); (*lo8)++;
    memcpy(alt, q_want, sizeof alt);
    memcpy(alt + k * Q_WIN + 0xA, q_before + k * Q_WIN + 0xA, 2); /* only the halfword f08/f09 cleared */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, sizeof alt) != 0); (*lo16)++;
    memcpy(alt, q_want, sizeof alt);
    memcpy(alt + k * Q_WIN + 0xD, q_before + k * Q_WIN + 0xD, 3); /* only the byte f0C of the word +0xC stored */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, sizeof alt) != 0); q_part[0]++;
    memcpy(alt, q_want, sizeof alt);
    memcpy(alt + k * Q_WIN + 0xE, q_before + k * Q_WIN + 0xE, 2); /* only the halfword f0C/f0D of the word +0xC stored */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, sizeof alt) != 0); q_part[1]++;
    memcpy(alt, q_want, sizeof alt);
    memcpy(alt + k * Q_WIN + 0x32A, q_before + k * Q_WIN + 0x32A, 2); /* only the halfword f328 of the word +0x328 stored */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, sizeof alt) != 0); q_part[2]++;
}

void functest_st06_St06_init_city_hall_linked_slots(void) {
    static const u32 masks[] = {0x7F, 0x00, 0x55, 0x2A, 0x5D, 0x20, 0x02};
    static const u8 f09s[] = {0, 1, 2, 3, 0xFF};
    static u8 save_rec[Q_N * Q_WIN];
    u8 save_self[Q_SELFWIN], save_t1[Q_N * 0x10], save_t2[Q_N * 0x10], want_self[Q_SELFWIN];
    u32 save_ac[Q_N], want_ac[Q_N];
    u16 save_a0 = St06_linked_slot_mask; u8 save_a4 = St06_linked_slot_kind_20_count; s8 save_a8 = St06_linked_slot_mask_04_count; u8 save_scene = D_800C4C48[0];
    FtGenHook *old_hook = ft_hook_st08_hit;
    unsigned m, f, sc, i, seed = 0, lo8 = 0, lo16 = 0, placed = 0;

    q_part[0] = q_part[1] = q_part[2] = 0;

    memcpy(save_rec, ps1ram + Q_REC, sizeof save_rec); memcpy(save_self, ps1ram + Q_SELF, Q_SELFWIN);
    memcpy(save_t1, St06_city_hall_linked_slot_inits, sizeof save_t1); memcpy(save_t2, St06_city_hall_linked_slot_places, sizeof save_t2);
    memcpy(save_ac, St06_city_hall_linked_slot_actors, sizeof save_ac);
    ft_hook_st08_hit = q_hook;

    /* St06_init_city_hall_linked_slots, every +9 case, the scene byte zero and nonzero, records given by mask in case 0 */
    for (f = 0; f < sizeof f09s; f++)
    for (sc = 0; sc < 2; sc++)
    for (m = 0; m < (f09s[f] == 0 ? sizeof masks / sizeof masks[0] : 1u); m++) {
        u8 *self = ps1ram + Q_SELF;
        seed++;
        q_seed(seed, St06_city_hall_linked_slot_inits, St06_city_hall_linked_slot_places);
        self[9] = f09s[f]; /* PS1-layout: the caller record's +9 state */
        D_800C4C48[0] = sc ? (u8)(seed | 0x80) : 0;
        q_give_mask = masks[m];
        memcpy(q_want, q_before, sizeof q_want); memcpy(want_self, self, Q_SELFWIN); memcpy(want_ac, St06_city_hall_linked_slot_actors, sizeof want_ac);
        if (f09s[f] == 0) {
            want_self[9] = 1;
            for (i = 0; i < Q_N; i++) {
                const u8 *e = St06_city_hall_linked_slot_inits + i * 0x10;
                u8 *o = q_want + i * Q_WIN;
                if (!(q_give_mask >> i & 1)) continue;
                want_ac[i] = PS1_KSEG0_BASE + Q_REC + i * Q_WIN;
                o[0] = e[0]; o[2] = e[1]; o[4] = e[2]; o[3] = e[3]; /* PS1-layout */
                q_place(o, e, i != 5 ? 0 : want_ac[1]);
                o[0xC] |= 0x10; /* PS1-layout */
            }
        } else if (f09s[f] == 1) {
            if (sc) { want_self[9] = 2; wr16(want_self, 0xA, 0); }
        } else if (f09s[f] == 2) {
            if (!sc) { want_self[9] = 0; wr16(want_self, 0xA, 0); want_self[8]++; }
        }
        q_alloc = q_bad = 0;
        st06__St06_init_city_hall_linked_slots((StgRec *)self);
        FT_CHECK(q_bad == 0 && q_alloc == (f09s[f] == 0 ? Q_N : 0u));
        FT_CHECK(memcmp(self, want_self, Q_SELFWIN) == 0);
        FT_CHECK(memcmp(ps1ram + Q_REC, q_want, sizeof q_want) == 0);
        FT_CHECK(memcmp(St06_city_hall_linked_slot_actors, want_ac, sizeof want_ac) == 0);
        if (f09s[f] == 0) {
            for (i = 0; i < Q_N; i++) {
                if (q_give_mask >> i & 1) { q_controls(i, &lo8, &lo16); placed++; }
            }
        }
    }

    FT_CHECK(lo8 > 0 && lo16 > 0 && placed > 0 && q_part[0] == placed && q_part[1] == placed && q_part[2] == placed);

    ft_hook_st08_hit = old_hook;
    memcpy(ps1ram + Q_REC, save_rec, sizeof save_rec); memcpy(ps1ram + Q_SELF, save_self, Q_SELFWIN);
    memcpy(St06_city_hall_linked_slot_inits, save_t1, sizeof save_t1); memcpy(St06_city_hall_linked_slot_places, save_t2, sizeof save_t2);
    memcpy(St06_city_hall_linked_slot_actors, save_ac, sizeof save_ac);
    St06_linked_slot_mask = save_a0; St06_linked_slot_kind_20_count = save_a4; St06_linked_slot_mask_04_count = save_a8; D_800C4C48[0] = save_scene;
}

/* St06_place_city_hall_linked_slots (its own registry row: a FAKEMATCH function keeps a functest of its own name), the same records, model and controls */
void functest_st06_St06_place_city_hall_linked_slots(void) {
    static u8 save_rec[Q_N * Q_WIN];
    u8 save_self[Q_SELFWIN], save_t1[Q_N * 0x10], save_t2[Q_N * 0x10], want_self[Q_SELFWIN];
    u32 save_ac[Q_N];
    u16 save_a0 = St06_linked_slot_mask; u8 save_a4 = St06_linked_slot_kind_20_count; s8 save_a8 = St06_linked_slot_mask_04_count; u8 save_scene = D_800C4C48[0];
    FtGenHook *old_hook = ft_hook_st08_hit;
    unsigned m, i, seed = 0, lo8 = 0, lo16 = 0, placed = 0;

    q_part[0] = q_part[1] = q_part[2] = 0;

    memcpy(save_rec, ps1ram + Q_REC, sizeof save_rec); memcpy(save_self, ps1ram + Q_SELF, Q_SELFWIN);
    memcpy(save_t1, St06_city_hall_linked_slot_inits, sizeof save_t1); memcpy(save_t2, St06_city_hall_linked_slot_places, sizeof save_t2);
    memcpy(save_ac, St06_city_hall_linked_slot_actors, sizeof save_ac);
    ft_hook_st08_hit = q_hook;

    /* St06_place_city_hall_linked_slots over the seven records St06_city_hall_linked_slot_actors names */
    for (m = 0; m < 4; m++) {
        u8 *self = ps1ram + Q_SELF;
        seed++;
        q_seed(seed, St06_city_hall_linked_slot_inits, St06_city_hall_linked_slot_places);
        for (i = 0; i < Q_N; i++) St06_city_hall_linked_slot_actors[i] = PS1_KSEG0_BASE + Q_REC + ((i + m) % Q_N) * Q_WIN; /* a rotated order */
        memcpy(q_want, q_before, sizeof q_want); memcpy(want_self, self, Q_SELFWIN);
        for (i = 0; i < Q_N; i++) q_place(q_want + ((i + m) % Q_N) * Q_WIN, St06_city_hall_linked_slot_places + i * 0x10, 0);
        want_self[8]++;
        q_alloc = q_bad = 0;
        st06__St06_place_city_hall_linked_slots((StgRec *)self);
        FT_CHECK(q_bad == 0 && q_alloc == 0);
        FT_CHECK(St06_linked_slot_mask == 0x7F && St06_linked_slot_kind_20_count == 0 && St06_linked_slot_mask_04_count == 0);
        FT_CHECK(memcmp(self, want_self, Q_SELFWIN) == 0);
        FT_CHECK(memcmp(ps1ram + Q_REC, q_want, sizeof q_want) == 0);
        for (i = 0; i < Q_N; i++) { q_controls(i, &lo8, &lo16); placed++; }
    }
    FT_CHECK(lo8 > 0 && lo16 > 0 && placed > 0 && q_part[0] == placed && q_part[1] == placed && q_part[2] == placed);

    ft_hook_st08_hit = old_hook;
    memcpy(ps1ram + Q_REC, save_rec, sizeof save_rec); memcpy(ps1ram + Q_SELF, save_self, Q_SELFWIN);
    memcpy(St06_city_hall_linked_slot_inits, save_t1, sizeof save_t1); memcpy(St06_city_hall_linked_slot_places, save_t2, sizeof save_t2);
    memcpy(St06_city_hall_linked_slot_actors, save_ac, sizeof save_ac);
    St06_linked_slot_mask = save_a0; St06_linked_slot_kind_20_count = save_a4; St06_linked_slot_mask_04_count = save_a8; D_800C4C48[0] = save_scene;
}
