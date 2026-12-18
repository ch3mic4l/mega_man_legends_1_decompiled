/* DATA-OK: synthetic fixtures. Family 490 (256 B, MATCHING, three copies: st03 Stg_waypoint_actor_init, st04 Stg_waypoint_actor_init,
 * st06 Stg_waypoint_actor_init; the st04 body changed in m7-stgunblock4 r1's formlint repair). The model is written from the
 * st04 asm with the record's asm offsets (PS1-layout), never from the C:
 *   8 bytes +0x14 copied to +0xAC; words 0 at +0x54 +0x58 +0x44 +0x48 +0x64 +0x70 +0x74; halfwords 0 at +0x54 +0x58;
 *   byte +0 |= 4; sh (lbu +0x0C << 9) & 0xE00 at +0x56; Table_lookup_entry_stage(r, 0); sh 0 at +0xBC, sw 0 at +0xC0;
 *   RotMatrixYXZ(r+0x54, r+0x8C); ScaleMatrix(r+0x8C, {0x200, 0x200, 0x200}); sh 0x400 at +0x6E; sw the overlay's
 *   data address at +0x78; sw 0 at +0x10; sb 1 at +0x08, sb 0 at +0x09, sh 0 at +0x0A; sw 0x808080 at +0xB4. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st03__Stg_waypoint_actor_init(StgRec *);
void st04__Stg_waypoint_actor_init(StgRec *);
void st06__Stg_waypoint_actor_init(StgRec *);

#define WP_REC 0x150000u
#define WP_LEN 0xC8u
typedef struct {
    long long kind, a, b, v[3];
    u8 rec[WP_LEN];
} WpCall;
static WpCall wp_want[4], wp_got[4], *wp_log;
static unsigned wp_n_want, wp_n_got, *wp_n;
static u8 *wp_ram;
static unsigned wp_case;

static WpCall *wp_next(int kind, long long a, long long b) {
    unsigned k = *wp_n;
    WpCall *e = &wp_log[k < 4 ? k : 3];
    (*wp_n)++;
    e->kind = kind; e->a = a; e->b = b;
    memcpy(e->rec, wp_ram + WP_REC, WP_LEN);
    return e;
}

/* Table_lookup_entry_stage (the generic hook): logged; it rewrites the rotation input at +0x54 so RotMatrixYXZ must see it. */
static long long wp_gen(int kind, long long a, long long b, long long c) {
    u8 *r = wp_ram + WP_REC;
    (void)c;
    wp_next(kind, (long long)((u8 *)(intptr_t)a - wp_ram), b);
    r[0x54] /* PS1-layout */ = (u8)(0x31 + wp_case);
    r[0x57] /* PS1-layout */ = (u8)(0x0E ^ wp_case);
    return 0;
}

/* RotMatrixYXZ: logged; it fills the matrix so ScaleMatrix gets that one. */
static void wp_rot(SVECTOR *rv, MATRIX *m) {
    unsigned j;
    wp_next(100, (long long)((u8 *)rv - wp_ram), (long long)((u8 *)m - wp_ram));
    for (j = 0; j < sizeof *m; j++) ((u8 *)m)[j] = (u8)(j * 13 + wp_case);
}

static MATRIX *wp_scale(MATRIX *m, VECTOR *v) {
    WpCall *e = wp_next(101, (long long)((u8 *)m - wp_ram), 0);
    e->v[0] = v->vx; e->v[1] = v->vy; e->v[2] = v->vz;
    ((u8 *)m)[0] /* PS1-layout */ ^= 0x5A;
    return m;
}

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static void model(u32 data) {
    u8 *r = wp_ram + WP_REC;
    VECTOR sc;
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    memmove(r + 0xAC /* PS1-layout */, r + 0x14 /* PS1-layout */, 8);
    w32(r + 0x54 /* PS1-layout */, 0); w32(r + 0x58 /* PS1-layout */, 0); w32(r + 0x44 /* PS1-layout */, 0);
    w32(r + 0x48 /* PS1-layout */, 0); w32(r + 0x64 /* PS1-layout */, 0); w32(r + 0x70 /* PS1-layout */, 0);
    w32(r + 0x74 /* PS1-layout */, 0);
    w16(r + 0x54 /* PS1-layout */, 0); w16(r + 0x58 /* PS1-layout */, 0);
    r[0] |= 4;
    w16(r + 0x56 /* PS1-layout */, ((u32)r[0x0C] /* PS1-layout */ << 9) & 0xE00);
    wp_gen(FTG_F9C4, (long long)(intptr_t)r, 0, 0);
    w16(r + 0xBC /* PS1-layout */, 0);
    w32(r + 0xC0 /* PS1-layout */, 0);
    wp_rot((SVECTOR *)(r + 0x54 /* PS1-layout */), (MATRIX *)(r + 0x8C /* PS1-layout */));
    sc.vx = sc.vy = sc.vz = 0x200;
    sc.pad = 0;
    wp_scale((MATRIX *)(r + 0x8C /* PS1-layout */), &sc);
    w16(r + 0x6E /* PS1-layout */, 0x400);
    w32(r + 0x78 /* PS1-layout */, data);
    w32(r + 0x10 /* PS1-layout */, 0);
    r[0x08] /* PS1-layout */ = 1;
    r[0x09] /* PS1-layout */ = 0;
    w16(r + 0x0A /* PS1-layout */, 0);
    w32(r + 0xB4 /* PS1-layout */, 0x808080u);
}

static void run(void (*fn)(StgRec *), u32 data) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (wp_case = 0; wp_case < 64; wp_case++) {
        unsigned j;
        for (j = 0; j < WP_LEN; j++) ps1ram[WP_REC + j] = (u8)(j * 59 + wp_case * 37 + 1);
        ps1ram[WP_REC + 0x0C] /* PS1-layout */ = (u8)(wp_case * 4 + 3);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(wp_want, 0, sizeof wp_want);
        memset(wp_got, 0, sizeof wp_got);
        wp_n_want = wp_n_got = 0;
        wp_ram = want; wp_log = wp_want; wp_n = &wp_n_want;
        model(data);
        wp_ram = ps1ram; wp_log = wp_got; wp_n = &wp_n_got;
        fn((StgRec *)(ps1ram + WP_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(wp_n_got == wp_n_want);
        FT_CHECK(memcmp(wp_got, wp_want, sizeof wp_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st04_Stg_waypoint_actor_init(void) {
    FtGenHook *old_gen = ft_gen_hook;
    FtRotYXZ *old_rot = ft_hook_RotMatrixYXZ;
    FtScaleMat *old_scale = ft_hook_ScaleMatrix;
    ft_gen_hook = wp_gen;
    ft_hook_RotMatrixYXZ = wp_rot;
    ft_hook_ScaleMatrix = wp_scale;
    run(st03__Stg_waypoint_actor_init, PS1_KSEG0_BASE | 0x117268u); /* st03 St03_waypoint_actor_collision_bounds */
    run(st04__Stg_waypoint_actor_init, PS1_KSEG0_BASE | 0x10CAC0u); /* st04 St04_waypoint_actor_collision_bounds */
    run(st06__Stg_waypoint_actor_init, PS1_KSEG0_BASE | 0x12B6E8u); /* st06 St06_waypoint_actor_collision_bounds */
    ft_gen_hook = old_gen;
    ft_hook_RotMatrixYXZ = old_rot;
    ft_hook_ScaleMatrix = old_scale;
}
