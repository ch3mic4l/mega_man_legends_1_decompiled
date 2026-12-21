/* DATA-OK: synthetic records, player words, slot table and attachment tables. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <stdlib.h>
#include <string.h>
void shl_09__Shl09_update_attachment_matrix(StgRec *rec);
extern u32 Weapon_slot_stat_tables[];
extern s32 Shl09_attachment_offsets[8];
extern s32 Shl09_attachment_radii[8];
extern s32 Shl09_attachment_scales[16]; /* 8 rows of (y, xz) */
#define REC 0x1a0000u
#define TAB 0x1a1000u /* the slot-9 table Weapon_slot_stat_tables[9] points at */
#define RECSIZE 0x200u
#define OFFS 0x000D9758u /* Shl09_attachment_offsets: eight words */
#define RADII 0x000D9778u /* Shl09_attachment_radii: eight words, directly after */
#define SCALES 0x000D9798u /* Shl09_attachment_scales: eight rows of two words (y, xz), directly after */
/* Instruction-derived model (Shl09_update_attachment_matrix.s, 732 B, no branches). level = lb player+0x53C; contact = Weapon_get_slot_hit_value(player, 9) (the real
 * callee: the s16 at Weapon_slot_stat_tables[9] + byte(+0x4F4 + 9 * 8) * 8, the same byte); the 32 bytes of the player's matrix +0x248 copied to the
 * stack, the 8 bytes of +0x3C8 likewise. Stores the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 at rec+0x8C..+0xA8 (the m[2][2] word
 * also clears the padding halfword +0x9E), then ScaleMatrix(rec+0x8C, {0x1000 x3}), MulMatrix2(stack copy, rec+0x8C), ApplyMatrix(
 * rec+0x8C, {0, 0x1000, 0}, out). Per axis: a = (out * 0x50) >> 4 (32-bit, sra), b = (a << 16) >> 8, sum = (pos << 16) + b *
 * offsets[level], the s16 sent on = sum >> 16. ScaleMatrix(rec+0x8C, {xz + 0x1000, y + 0x1000, xz + 0x1000}) with the scale row of
 * level; Nearobj_append_pair(&s16 triple, radius, rec+0x14, radius, 0x200, 0x4000, lbu rec+1, rec+0xBC, contact | 0x28000000, 0, 0x80) with
 * radius = radii[level]; then the words +0xBC and +0xC0 are cleared. Nothing else in the record or the player is written.
 * The level is not bounded: the asm scales the sign-extended byte (sll 2, sll 3) and adds each table's address, so a level outside 0..7 reads the
 * words at OFFS + 4 * level, RADII + 4 * level and SCALES + 8 * level (+4) whatever object holds them (level 8: the next table's first row). The
 * levels -128, -1, 8 and 127 run beside 0..7 with seeded words at those addresses and the in-range rows holding other values, so a clamp, a mask or
 * an unsigned index of the C fails (m7-ps1exact2: the PC body reads through the RAM image, the PS1-exact arm indexes as the original). */
static s32 word_at(u32 off) { s32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void word_set(u32 off, s32 v) { memcpy(ps1ram + off, &v, 4); }
static unsigned step, seed;
static s32 out[3], want_off[3], want_scale[3], want_radius, want_contact;
static u8 want_matrix[32], player_matrix[32];
static u8 *rec;
static void fill(u8 *p, unsigned n, unsigned k) { unsigned i; for (i = 0; i < n; i++) p[i] = (u8)(k * 29u + i * 113u + 7u); }
static MATRIX *scale(MATRIX *m, VECTOR *v) {
    if (step == 0) {
        static const u32 identity[8] = { 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 };
        FT_CHECK((u8 *)m == rec + 0x8C && memcmp(m, identity, 32) == 0);
        FT_CHECK(v->vx == 0x1000 && v->vy == 0x1000 && v->vz == 0x1000);
        step = 1;
    } else {
        FT_CHECK(step == 3 && (u8 *)m == rec + 0x8C && memcmp(m, want_matrix, 32) == 0);
        FT_CHECK(v->vx == want_scale[0] && v->vy == want_scale[1] && v->vz == want_scale[2]);
        step = 4;
    }
    fill((u8 *)m, 32, seed + step * 3u); /* the callee's result: the caller must not rewrite it */
    memcpy(want_matrix, m, 32);
    return m;
}
static MATRIX *mul(MATRIX *a, MATRIX *b) {
    FT_CHECK(step == 1 && (u8 *)b == rec + 0x8C && memcmp(b, want_matrix, 32) == 0);
    FT_CHECK((u8 *)a != Player_work + 0x248 /* PS1-layout: the player's matrix */ && memcmp(a, player_matrix, 32) == 0); /* a copy */
    step = 2;
    fill((u8 *)b, 32, seed + 77u);
    memcpy(want_matrix, b, 32);
    return b;
}
static VECTOR *apply(MATRIX *m, SVECTOR *v, VECTOR *o) {
    FT_CHECK(step == 2 && (u8 *)m == rec + 0x8C && memcmp(m, want_matrix, 32) == 0);
    FT_CHECK(v->vx == 0 && v->vy == 0x1000 && v->vz == 0);
    step = 3;
    o->vx = out[0]; o->vy = out[1]; o->vz = out[2];
    return o;
}
static s32 near(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    s16 *off = (s16 *)a;
    FT_CHECK(step == 4 && memcmp(rec + 0x8C, want_matrix, 32) == 0);
    FT_CHECK(off[0] == (s16)want_off[0] && off[1] == (s16)want_off[1] && off[2] == (s16)want_off[2]);
    FT_CHECK(b == want_radius && b2 == want_radius && a2 == rec + 0x14 && f == rec + 0xBC);
    FT_CHECK(c == 0x200 && d == 0x4000 && e == rec[1] && g == want_contact && h == 0 && i == 0x80);
    step = 5;
    memset(rec + 0xBC, 0xA5, 8); /* the callee may fill the result words; the caller clears them after */
    return 0x1234;
}
void functest_shl_09_Shl09_update_attachment_matrix(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *initial = malloc(PS1_RAM_SIZE);
    s32 offs[8], radii[8], scales[16];
    u32 slot9 = Weapon_slot_stat_tables[9];
    u8 want[RECSIZE];
    FtScaleMat *old_scale = ft_hook_ScaleMatrix; FtMulMatrix *old_mul = ft_hook_MulMatrix2;
    FtApplyMatrix *old_apply = ft_hook_ApplyMatrix; FtEffect430C *old_near = ft_hook_Nearobj_append_pair;
    PL_WORK *pl = (PL_WORK *)Player_work;
    unsigned i;
    FT_CHECK(saved != NULL && initial != NULL); if (!saved || !initial) { free(saved); free(initial); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(offs, Shl09_attachment_offsets, sizeof offs); memcpy(radii, Shl09_attachment_radii, sizeof radii);
    memcpy(scales, Shl09_attachment_scales, sizeof scales);
    rec = ps1ram + REC;
    ft_hook_ScaleMatrix = scale; ft_hook_MulMatrix2 = mul; ft_hook_ApplyMatrix = apply; ft_hook_Nearobj_append_pair = near;
    for (seed = 0; seed < 512; seed++) {
        static const s8 levels[16] = { 0, 1, 2, 3, 4, 5, 6, 7, -128, -1, 8, 127, 3, -128, 127, 8 };
        s8 level = levels[seed & 15];
        u32 off_cell = OFFS + (u32)(level * 4), radius_cell = RADII + (u32)(level * 4), scale_cell = SCALES + (u32)(level * 8);
        s16 pos[3], contact;
        fill(rec, RECSIZE, seed);
        fill(Player_work + 0x248, 32, seed + 5u); /* PS1-layout: the player's matrix */
        memcpy(player_matrix, Player_work + 0x248, 32); /* PS1-layout */
        fill((u8 *)&pl->weapon_pos, 8, seed + 9u);
        Player_work[0x53C] = (u8)level; /* PS1-layout: the player's signed byte +0x53C */
        Weapon_slot_stat_tables[9] = PS1_KSEG0_BASE + TAB;
        contact = (s16)(seed * 0x2F3u + 0x8000u); /* both signs: the halfword is sign-extended before the or */
        fill(ps1ram + TAB, 64, seed + 13u);
        memcpy(ps1ram + TAB + 8 * level, &contact, 2);
        for (i = 0; i < 8; i++) {
            Shl09_attachment_offsets[i] = (s32)(seed * 0x9E3779B1u + i * 0x45u) >> 20;
            Shl09_attachment_radii[i] = (s32)((seed * 37u + i * 101u) & 0x3FFu);
            Shl09_attachment_scales[2 * i] = (s32)((seed * 0x51u + i * 0x33u) & 0x1FFFu) - 0x1000;
            Shl09_attachment_scales[2 * i + 1] = (s32)((seed * 0x63u + i * 0x29u) & 0x1FFFu) - 0x1000;
        }
        if (level < 0 || level > 7) { /* the words the asm reads for this level, wherever they lie; written last so the reads below see the final image */
            word_set(off_cell, (s32)(seed * 0x7F4A7C15u + 0x1234u) >> 20);
            word_set(radius_cell, (s32)((seed * 53u + 0x155u) & 0x3FFu));
            word_set(scale_cell, (s32)((seed * 0x47u + 0x111u) & 0x1FFFu) - 0x1000);
            word_set(scale_cell + 4, (s32)((seed * 0x59u + 0x777u) & 0x1FFFu) - 0x1000);
        }
        for (i = 0; i < 3; i++) out[i] = (s32)(seed * 0x10001u * (i + 3u) + i * 0x7123u) - (seed & 64 ? 0x40000000 : 0x1800);
        memcpy(pos, &pl->weapon_pos, 6);
        for (i = 0; i < 3; i++) {
            s32 a = (s32)((u32)out[i] * 0x50u) >> 4;
            s32 b = (s32)((u32)a << 16) >> 8;
            u32 sum = ((u32)(s32)pos[i] << 16) + (u32)b * (u32)word_at(off_cell);
            want_off[i] = (s16)(sum >> 16);
        }
        want_scale[0] = want_scale[2] = word_at(scale_cell + 4) + 0x1000;
        want_scale[1] = word_at(scale_cell) + 0x1000;
        want_radius = word_at(radius_cell);
        want_contact = (s32)contact | 0x28000000;
        memcpy(initial, ps1ram, PS1_RAM_SIZE);
        step = 0;
        shl_09__Shl09_update_attachment_matrix((StgRec *)rec);
        FT_CHECK(step == 5);
        memcpy(want, initial + REC, RECSIZE);
        memcpy(want + 0x8C, want_matrix, 32);
        memset(want + 0xBC, 0, 8);
        FT_CHECK(memcmp(rec, want, RECSIZE) == 0);
        memcpy(rec, initial + REC, RECSIZE);
        FT_CHECK(memcmp(ps1ram, initial, PS1_RAM_SIZE) == 0); /* the player, the slot table and its row are only read */
    }
    ft_hook_ScaleMatrix = old_scale; ft_hook_MulMatrix2 = old_mul; ft_hook_ApplyMatrix = old_apply; ft_hook_Nearobj_append_pair = old_near;
    memcpy(Shl09_attachment_offsets, offs, sizeof offs); memcpy(Shl09_attachment_radii, radii, sizeof radii);
    memcpy(Shl09_attachment_scales, scales, sizeof scales);
    memcpy(ps1ram, saved, PS1_RAM_SIZE); Weapon_slot_stat_tables[9] = slot9; free(saved); free(initial);
}
