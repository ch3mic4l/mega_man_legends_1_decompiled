/* DATA-OK: synthetic fixtures. st13 Stg_spark_wander_step (628 B, MATCHING; family with st1a Stg_spark_wander_step; its formlint
 * repair, m7-stgunblock4 r1). The model is written from the asm with the record's asm offsets (PS1-layout), never
 * from the C: jal Map_probe_move_blocked(rec+0x1C, rec+0x1C, St13_spark_ground_probe_vector, lbu +0x01); nonzero, or lw +0x30 with mask
 * 0x02000000, goes to the tail (lbu/addiu/sb +0x08). Else lh +0x2E (< 6: sll 4, else 0x80) sb +0x40; lbu +0x40 into
 * the three colour bytes of sw +0x18 (0x2E000000); lbu +0x41 + 1, back to 0 at >= 7; +0x22/+0x23 from
 * St13_spark_frame_pairs/St13_spark_frame_pairs_second[+0x41 * 2]; +0x24 += 2; +0x42 += 1, rsin((that & 0x3F) << 6) << 8 >> 12 plus lw +0x28 masked
 * 0xFFF; +0x1C += rsin * 40 >> 12; +0x20 += rcos * 40 >> 12; +0x2C = (+0x2C + 0x20) & 0xFFF, +0x1E = lhu +0x3A +
 * rsin(+0x2C) * 80 >> 12; Map_probe_floor(the reloaded x, y, z on the stack, St13_spark_ground_probe_vector, 0, +0x01), its result stored
 * at +0x1E when (s16) lower than the reloaded lh +0x1E; Nearobj_append_single(rec+0x1C, lhu +0x24, 0, 0xA000, +0x01,
 * rec+0x30, 0x68000010, 0, 0x80); sw 0 at +0x30, lhu +0x2E - 1 stored, and +0x08 += 1 when it is 0. Each call is
 * logged with its arguments and the record as it is; the doubles then write the record so later reads must reload. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_spark_wander_step(StgRec *);
s32 rsin(s32 a);
s32 rcos(s32 a);

#define SP_REC 0x150000u
#define SP_LEN 0x48u
#define SP_TAB 0x117644u  /* St13_spark_frame_pairs / St13_spark_frame_pairs_second (16 bytes), then St13_spark_ground_probe_vector */
enum { SP_PROBE = 1, SP_HEIGHT, SP_FX };
typedef struct {
    int kind;
    s32 a[9];
    u8 rec[SP_LEN];
} SpCall;
typedef struct {
    unsigned n;
    SpCall c[3];
} SpLog;
static SpLog sp_want, sp_got, *sp_log;
static u8 *sp_ram;
static unsigned sp_case;

static void w16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static s32 off(const void *p) { return (s32)((const u8 *)p - sp_ram); }

static SpCall *sp_add(int kind) {
    SpCall *e;
    FT_CHECK(sp_log->n < 3);
    if (sp_log->n >= 3) return NULL;
    e = &sp_log->c[sp_log->n++];
    memset(e, 0, sizeof *e);
    e->kind = kind;
    memcpy(e->rec, sp_ram + SP_REC, SP_LEN);
    return e;
}
/* Map_probe_move_blocked: 0 (go on) in most cases; it also rewrites the flags word, +0x2E and the position. */
static s32 sp_probe(u8 *a, u8 *b, u8 *tab, u32 mask) {
    u8 *r = sp_ram + SP_REC;
    SpCall *e = sp_add(SP_PROBE);
    /* PS1-layout: the record's asm offsets +0x1C, +0x20, +0x2E, +0x30 */
    if (e) { e->a[0] = off(a); e->a[1] = off(b); e->a[2] = off(tab); e->a[3] = (s32)mask; }
    w16(r + 0x1C /* PS1-layout */, 0x0100u + sp_case * 7);
    w16(r + 0x20 /* PS1-layout */, 0xFF00u - sp_case * 5);
    w32(r + 0x30 /* PS1-layout */, (sp_case % 9 == 4) ? 0x02000000u : 0xFDFFFFFFu ^ (sp_case << 3));
    w16(r + 0x2E /* PS1-layout */, (u32)(s32)((s32)(sp_case % 11) - 3) + (sp_case % 13 == 6 ? 0x7FFAu : 0));
    return (sp_case % 6 == 5) ? (sp_case & 1 ? -1 : 0x100) : 0;
}
static s32 sp_probe_hook(SVECTOR *a, SVECTOR *b, u8 *tab, u32 mask) { return sp_probe((u8 *)a, (u8 *)b, tab, mask); }
/* Map_probe_floor: logs the x, y, z it is given (the fourth halfword is stack residue), returns a height near +0x1E
 * and rewrites +0x1E so the asm's compare must reload it. */
static s32 sp_height(u8 *pos, s32 *vec, s32 a2, u32 a3) {
    u8 *r = sp_ram + SP_REC;
    SpCall *e = sp_add(SP_HEIGHT);
    /* PS1-layout: the record's asm offset +0x1E */
    if (e) {
        e->a[0] = (s32)r16(pos); e->a[1] = (s32)r16(pos + 2 /* PS1-layout */); e->a[2] = (s32)r16(pos + 4 /* PS1-layout */);
        e->a[3] = off(vec); e->a[4] = a2; e->a[5] = (s32)a3;
    }
    w16(r + 0x1E /* PS1-layout */, 0x0040u + sp_case * 3);
    return (s32)(0x0040u + sp_case * 3) + (s32)(sp_case % 5) - 2 + (sp_case % 17 == 3 ? 0x10000 : 0);
}
static s32 sp_height_hook(u8 *pos, s32 *vec, s32 a2, u32 a3) { return sp_height(pos, vec, a2, a3); }
/* Nearobj_append_single: logged; then rewrites +0x2E (1 in some cases, so the decrement reaches 0) and +0x30. */
static s32 sp_fx(u8 *a, s32 b, s32 c, s32 d, s32 e5, u8 *f, s32 g, s32 h, s32 i) {
    u8 *r = sp_ram + SP_REC;
    SpCall *e = sp_add(SP_FX);
    /* PS1-layout: the record's asm offsets +0x2E, +0x30 */
    if (e) {
        e->a[0] = off(a); e->a[1] = b; e->a[2] = c; e->a[3] = d; e->a[4] = e5;
        e->a[5] = off(f); e->a[6] = g; e->a[7] = h; e->a[8] = i;
    }
    w16(r + 0x2E /* PS1-layout */, (sp_case % 3 == 0) ? 1u : (sp_case % 3 == 1) ? 0u : 0x8001u);
    w32(r + 0x30 /* PS1-layout */, 0x12345678u + sp_case);
    return 0;
}

/* The asm, step by step (r = the record, s2 = r + 0x28). */
static void model(u8 *ram, u8 *r) {
    u8 *tab = ram + SP_TAB;
    s32 v, a, s0, h;
    u32 n, i;
    u8 pos[8];
    /* PS1-layout: the record's asm offsets +0x01 .. +0x42 (the header comment lists them) */
    if (sp_probe(r + 0x1C /* PS1-layout */, r + 0x1C /* PS1-layout */, tab + 0x10 /* PS1-layout */, r[0x01] /* PS1-layout */) != 0 || (r32(r + 0x30 /* PS1-layout */) & 0x02000000u)) {
        r[0x08] /* PS1-layout */ = r[0x08] /* PS1-layout */ + 1;
        return;
    }
    v = (s16)r16(r + 0x2E /* PS1-layout */);
    r[0x40] /* PS1-layout */ = (u8)(v < 6 ? (u32)v << 4 : 0x80);
    n = r[0x40] /* PS1-layout */;
    w32(r + 0x18 /* PS1-layout */, (n << 16) | ((n << 8) | 0x2E000000u) | n);
    r[0x41] /* PS1-layout */ = r[0x41] /* PS1-layout */ + 1;
    if (r[0x41] /* PS1-layout */ >= 7) r[0x41] /* PS1-layout */ = 0;
    i = r[0x41] /* PS1-layout */;
    r[0x22] /* PS1-layout */ = tab[i * 2];
    r[0x23] /* PS1-layout */ = tab[i * 2 + 1];
    w16(r + 0x24 /* PS1-layout */, r16(r + 0x24 /* PS1-layout */) + 2);
    w16(r + 0x42 /* PS1-layout */, r16(r + 0x42 /* PS1-layout */) + 1);
    a = rsin((s32)((r16(r + 0x42 /* PS1-layout */) & 0x3F) << 6));
    s0 = ((s32)r32(r + 0x28 /* PS1-layout */) + ((s32)((u32)a << 8) >> 12)) & 0xFFF;
    w16(r + 0x1C /* PS1-layout */, r16(r + 0x1C /* PS1-layout */) + (u32)((rsin(s0) * 40) >> 12));
    w16(r + 0x20 /* PS1-layout */, r16(r + 0x20 /* PS1-layout */) + (u32)((rcos(s0) * 40) >> 12));
    w16(r + 0x2C /* PS1-layout */, (r16(r + 0x2C /* PS1-layout */) + 0x20) & 0xFFF);
    w16(r + 0x1E /* PS1-layout */, r16(r + 0x3A /* PS1-layout */) + (u32)((rsin((s32)r16(r + 0x2C /* PS1-layout */)) * 80) >> 12));
    memset(pos, 0, sizeof pos);
    w16(pos, r16(r + 0x1C /* PS1-layout */));
    w16(pos + 2, r16(r + 0x1E /* PS1-layout */));
    w16(pos + 4, r16(r + 0x20 /* PS1-layout */));
    h = sp_height(pos, (s32 *)(tab + 0x10 /* PS1-layout */), 0, r[0x01] /* PS1-layout */);
    if ((s16)h < (s16)r16(r + 0x1E /* PS1-layout */)) w16(r + 0x1E /* PS1-layout */, (u32)h);
    sp_fx(r + 0x1C /* PS1-layout */, (s32)r16(r + 0x24 /* PS1-layout */), 0, 0xA000, r[0x01] /* PS1-layout */, r + 0x30 /* PS1-layout */, 0x68000010, 0, 0x80);
    w32(r + 0x30 /* PS1-layout */, 0);
    w16(r + 0x2E /* PS1-layout */, r16(r + 0x2E /* PS1-layout */) - 1);
    if (r16(r + 0x2E /* PS1-layout */) == 0) r[0x08] /* PS1-layout */ = r[0x08] /* PS1-layout */ + 1;
}

void functest_st13_Stg_spark_wander_step(void) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const u16 f2e[] = {0xFFFF, 0, 5, 6, 7, 0x7FFF, 0x8000, 1};
    static const u8 f41[] = {5, 6, 7, 0xFF, 0, 3};
    FtMoveProbe *old_probe = ft_hook_Map_probe_move_blocked;
    FtHeight *old_height = ft_hook_Map_probe_floor;
    FtEffect41BC *old_fx = ft_hook_Nearobj_append_single;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    ft_hook_Map_probe_move_blocked = sp_probe_hook;
    ft_hook_Map_probe_floor = sp_height_hook;
    ft_hook_Nearobj_append_single = sp_fx;
    for (sp_case = 0; sp_case < 240; sp_case++) {
        unsigned j;
        u8 *r = ps1ram + SP_REC;
        for (j = 0; j < SP_LEN; j++) r[j] = (u8)(j * 73 + sp_case * 29 + 19);
        for (j = 0; j < 0x1C; j++) ps1ram[SP_TAB + j] = (u8)(j * 37 + sp_case * 11 + 5);
        /* PS1-layout: the asm offsets of the record */
        w16(r + 0x2E /* PS1-layout */, f2e[sp_case % 8]);
        r[0x41] /* PS1-layout */ = f41[sp_case % 6];
        w32(r + 0x28 /* PS1-layout */, 0xFFFFF000u + sp_case * 0x135);
        w16(r + 0x42 /* PS1-layout */, 0xFFF0u + sp_case);
        w16(r + 0x2C /* PS1-layout */, 0x0FF0u + sp_case * 3);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(&sp_want, 0, sizeof sp_want);
        memset(&sp_got, 0, sizeof sp_got);
        sp_ram = want; sp_log = &sp_want;
        model(want, want + SP_REC);
        sp_ram = ps1ram; sp_log = &sp_got;
        st13__Stg_spark_wander_step((StgRec *)(ps1ram + SP_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(&sp_got, &sp_want, sizeof sp_got) == 0);
    }
    ft_hook_Map_probe_move_blocked = old_probe;
    ft_hook_Map_probe_floor = old_height;
    ft_hook_Nearobj_append_single = old_fx;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}
