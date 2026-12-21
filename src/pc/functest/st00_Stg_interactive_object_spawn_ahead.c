/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * Test of st00's MATCHING `Stg_interactive_object_spawn_ahead` (the functest is kept from its FUNCTIONAL tier) (src/ovl/st00/interactive_objects.c; PC symbol st00__Stg_interactive_object_spawn_ahead); st09 Stg_interactive_object_spawn_ahead and
 * st0e Stg_interactive_object_spawn_ahead have byte-identical asm and run the same cases.
 * Contract: spawns an object from Pool_take_class60_actor (NULL: returns 0) placed at the record's position, moves the record's saved positions
 * into place, plays sound 0xB2 at it and returns 1.
 * Provenance: the model follows the asm (Stg_interactive_object_spawn_ahead.s), with its load and store order and the calls between them.
 * Aliasing: the object is placed apart from the record and over it at every word offset from -0xA4 to +0x58, so every read-before-store
 * order shows; recording doubles log each call (with the object's first word at Actor_move_by_heading), then scramble the record and the object,
 * so a load or store moved across a call shows. Whole RAM, the call logs and the result must agree.
 * Mutant: `0x3C` -> `0x3D` fails. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>

s32 st00__Stg_interactive_object_spawn_ahead(StgRec *);
s32 st09__Stg_interactive_object_spawn_ahead(StgRec *);
s32 st0e__Stg_interactive_object_spawn_ahead(StgRec *);
typedef s32 Fn(StgRec *);

typedef struct { u32 kind, a, b, c, d, e; } Call;
typedef struct { unsigned n; Call c[4]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static Log got, want;
static u32 rng_state = 0x6b2e19d5u, obj_at, seed;

static u32 rng(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 17; rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 get16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; } /* PS1-layout: little-endian halfword. */
static void put16(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; }          /* PS1-layout: little-endian halfword. */
static u32 get32(const u8 *p) { return get16(p) | get16(p + 2) << 16; } /* PS1-layout: little-endian word. */
static void put32(u8 *p, u32 v) { put16(p, v); put16(p + 2, v >> 16); } /* PS1-layout: little-endian word. */
static s32 sh16(u32 v) { return (s16)v; }

static void log_call(Log *l, u32 kind, u32 a, u32 b, u32 c, u32 d, u32 e) {
    Call *k = &l->c[l->n++];
    k->kind = kind; k->a = a; k->b = b; k->c = c; k->d = d; k->e = e;
}
/* After a logged call: xor a call-specific pattern over 0x40 bytes of the record (from +0x14) and of the object (from +0). */
static void scramble(u8 *m, u32 rec, u32 obj, u32 kind) {
    u32 s = seed * (kind + 3) | 1, i;
    for (i = 0; i < 0x40; i++) {
        s = s * 1103515245u + 12345u;
        m[rec + 0x14 + i] ^= (u8)(s >> 16);
        if (obj != 0) m[obj + i] ^= (u8)(s >> 24);
    }
}
static u32 rec_at;
static u8 *h_alloc(void) {
    log_call(&got, 1, 0, 0, 0, 0, 0);
    return obj_at != 0 ? ps1ram + obj_at : NULL;
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    log_call(&got, 2, PS1_A(rec), (u32)a, (u32)b, (u32)c, get32(ps1ram + obj_at));
    scramble(ps1ram, rec_at, obj_at, 2);
}
static void h_sound(s32 id, void *pos) {
    log_call(&got, 3, (u32)id, PS1_A(pos), 0, 0, 0);
    scramble(ps1ram, rec_at, obj_at, 3);
}

static s32 model(u8 *m, u32 rec, u32 obj) {
    u32 w0, w1, w2, w3, f;
    s32 x, y, z;
    log_call(&want, 1, 0, 0, 0, 0, 0);
    if (obj == 0) return 0;
    m[obj] = 3; m[obj + 2] = 6; m[obj + 3] = 0;
    log_call(&want, 2, PS1_KSEG0_BASE | rec, 0x6e, 0, 0, get32(m + obj));
    scramble(m, rec, obj, 2);
    put16(m + rec + 0x16, get16(m + rec + 0x16) - 0x3c);
    w0 = get32(m + rec + 0x14); w1 = get32(m + rec + 0x18);
    put32(m + obj + 0x14, w0); put32(m + obj + 0x18, w1);
    x = sh16(get16(m + obj + 0x14)); z = sh16(get16(m + obj + 0x18));
    put32(m + obj + 0x1c, (u32)x << 16);
    y = sh16(get16(m + obj + 0x16));
    put32(m + obj + 0x24, (u32)z << 16); put32(m + obj + 0x20, (u32)y << 16);
    f = get16(m + rec + 0x56);
    put32(m + obj + 0x9c, 0x20); put32(m + obj + 0xa0, 0x10); put16(m + obj + 0x64, f);
    w0 = get32(m + rec + 0x2c); w1 = get32(m + rec + 0x30);
    put32(m + rec + 0x14, w0); put32(m + rec + 0x18, w1);
    w0 = get32(m + rec + 0x34); w1 = get32(m + rec + 0x38); w2 = get32(m + rec + 0x3c); w3 = get32(m + rec + 0x40);
    put32(m + rec + 0x1c, w0); put32(m + rec + 0x20, w1); put32(m + rec + 0x24, w2); put32(m + rec + 0x28, w3);
    log_call(&want, 3, 0xb2, PS1_KSEG0_BASE | (rec + 0x14), 0, 0, 0);
    scramble(m, rec, obj, 3);
    return 1;
}

static void run_case(Fn *fn) {
    unsigned n, i;
    memcpy(saved, ps1ram, sizeof(saved));
    rng_state = 0x6b2e19d5u;
    for (i = 0; i < sizeof(initial); i++) initial[i] = (u8)rng();
    ft_hook_Pool_take_class60_actor = h_alloc; ft_hook_Actor_move_by_heading = h_move; ft_hook_Sound_queue_command_at_word = h_sound;
    for (n = 0; n < 2400; n++) {
        unsigned mode = n % 60; /* 0: NULL; 1..3: apart; 4..59: obj = rec + 4 * (mode - 4) - 0xa4 (-0xa4 .. +0x58) */
        s32 r, e;
        rec_at = 0x140000u + (rng() & 0xfffc); seed = rng();
        obj_at = mode == 0 ? 0 : mode < 4 ? 0x120000u + (rng() & 0xfffc) : rec_at + 4 * (mode - 4) - 0xa4;
        memcpy(ps1ram, initial, sizeof(initial));
        memcpy(expected, ps1ram, sizeof(expected));
        memset(&got, 0, sizeof(got)); memset(&want, 0, sizeof(want));
        e = model(expected, rec_at, obj_at);
        r = fn((StgRec *)(ps1ram + rec_at));
        FT_CHECK(r == e);
        FT_CHECK(memcmp(&got, &want, sizeof(got)) == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
    }
    ft_hook_Pool_take_class60_actor = NULL; ft_hook_Actor_move_by_heading = NULL; ft_hook_Sound_queue_command_at_word = NULL;
    memcpy(ps1ram, saved, sizeof(saved));
}

void functest_st00_Stg_interactive_object_spawn_ahead(void) { run_case(st00__Stg_interactive_object_spawn_ahead); }
void functest_st09_Stg_interactive_object_spawn_ahead(void) { run_case(st09__Stg_interactive_object_spawn_ahead); }
void functest_st0e_Stg_interactive_object_spawn_ahead(void) { run_case(st0e__Stg_interactive_object_spawn_ahead); }
