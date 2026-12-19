/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test (MATCHING since m7-stagerule1) of `Stg_timed_retreat_step(rec)` of the st0a overlay (src/ovl/st0a/text_80108794.c; the C symbol of the PC build is st0a__Stg_timed_retreat_step): a timed mover of a stage record.
 * The asm, in its order, on the record r (r+N = the byte offset N), h(N) = signed halfword r+N:
 *   - h(0x32E) == 0: r+9 := 1, r+0x336 := 0, r+0x33B := 0, return;
 *   - t := signed byte r+0x330; t == 0: Sound_queue_command_at(0xDB, r+0x14) and r+0x330 := 0x30; else r+0x330 := t - 1;
 *   - Position_add_rotated_offset(r+0x14, r+0x1C, h(0x56) + 0x800, h(0x44), 0, 0);
 *   - Contact_move_actor(r) & 0x3000 == 0: y := Record_height_probe(r); the halfword r+0x16 := y (the low 16 bits) and the word r+0x20 := (s16)y << 16;
 *   - the halfword r+0x32E := r+0x32E - 1 (u16 wrap).
 *
 * Expectations. `model()` replays that on a copy of the fixture image and logs the callee calls; the C runs with **recording doubles** (wraps.h; test doubles of pc_functest only) for
 * Sound_queue_command_at, Position_add_rotated_offset (this one also leaves a case-scripted position in r+0x14.. and words in r+0x1C.., so the later steps see changed values), Contact_move_actor (answers a case value)
 * and Record_height_probe (answers a case value of up to 32 bits: the store truncates it). The call logs (kind and arguments, a pointer as its RAM offset) and the whole image must be equal.
 * Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see FLAW below). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__Stg_timed_retreat_step(StgRec *rec);

#define REC 0x001F0000u
#define SZ_REC 0x400u
#define NFLAW 22
#define MAXCALL 4

enum { K_SOUND = 1, K_MOVE, K_PROBE, K_HEIGHT };

typedef struct {
    int kind;
    long long v[6];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u16 h32E;
    u8 b330;
    s16 h56, h44;
    s32 probe;     /* what Contact_move_actor answers */
    s32 height;    /* what Record_height_probe answers */
    s16 after[3];  /* what Position_add_rotated_offset leaves in r+0x14.. */
    u32 fixv[3];   /* and in r+0x1C.. */
} Case;

static const Case *g_c;
static Log *g_log;

static u32 rdu16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static s32 rds16(const u8 *p) {
    return (s16)rdu16(p);
}

static void log_call(Log *l, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
        k->v[2] = c;
        k->v[3] = d;
        k->v[4] = e;
        k->v[5] = f;
    }
    l->n++;
}

static void load(u8 *img, const Case *c) {
    memset(img + REC, 0x77, SZ_REC);
    wr16(img + REC + 0x32E, c->h32E);
    img[REC + 0x330] = c->b330;
    wr16(img + REC + 0x56, (u32)c->h56);
    wr16(img + REC + 0x44, (u32)c->h44);
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(u8 *img, const Case *c, int flaw, Log *l) {
    u8 *r = img + REC;
    int i, t;
    s32 ang;
    s32 cnt;

    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    cnt = flaw == 17 ? (s16)rdu16(r + 0x32E) > 0 : rdu16(r + 0x32E) != 0; /* PS1-layout */
    if (!cnt) {
        r[9] = flaw == 14 ? 2 : 1; /* PS1-layout */
        if (flaw != 15) {
            r[0x336] = 0; /* PS1-layout */
        }
        if (flaw != 16) {
            r[0x33B] = 0; /* PS1-layout */
        }
        return;
    }
    t = (s8)r[0x330]; /* PS1-layout */
    if (flaw == 1 ? t != 0 : t == 0) {
        log_call(l, K_SOUND, flaw == 2 ? 0xDA : 0xDB, REC + (flaw == 19 ? 0x1Cu : 0x14u), 0, 0, 0, 0);
        if (flaw == 18) {
            wr16(r + 0x330, 0x30); /* PS1-layout */
        } else {
            r[0x330] = flaw == 3 ? 0x2F : 0x30; /* PS1-layout */
        }
    } else {
        r[0x330] = (u8)(t - (flaw == 4 ? 2 : 1)); /* PS1-layout */
    }
    log_call(l, K_MOVE, REC + 0x14, REC + 0x1C, rds16(r + 0x56) + (flaw == 5 ? 0x7FF : (flaw == 20 ? 0 : 0x800)), rds16(r + (flaw == 6 ? 0x56u : 0x44u)), 0, 0); /* PS1-layout */
    for (i = 0; i < 3; i++) {
        wr16(r + 0x14 + 2 * (u32)i, (u32)c->after[i]); /* PS1-layout */
        wr32(r + 0x1C + 4 * (u32)i, c->fixv[i]); /* PS1-layout */
    }
    log_call(l, K_PROBE, REC, 0, 0, 0, 0, 0);
    if (flaw == 21 || !((u32)c->probe & (flaw == 7 ? 0x1000u : (flaw == 8 ? 0x2000u : 0x3000u)))) {
        log_call(l, K_HEIGHT, REC, 0, 0, 0, 0, 0);
        ang = (s16)c->height;
        wr16(r + (flaw == 22 ? 0x18u : 0x16u), (u32)(flaw == 9 ? ang + 1 : c->height)); /* PS1-layout */
        wr32(r + 0x20, flaw == 11 ? (u32)(u16)c->height : (u32)ang << (flaw == 10 ? 15 : 16)); /* PS1-layout */
    }
    if (flaw != 13) {
        u32 old = rdu16(r + 0x32E); /* PS1-layout */

        wr16(r + 0x32E, old - (flaw == 12 ? 2u : 1u)); /* PS1-layout */
    }
}

static void h_sound(s16 id, void *pos) {
    log_call(g_log, K_SOUND, id, (u8 *)pos - ps1ram, 0, 0, 0, 0);
}

static void h_move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 cc) {
    int i;

    log_call(g_log, K_MOVE, (u8 *)pos - ps1ram, (u8 *)fix - ps1ram, ang, a, b, cc);
    for (i = 0; i < 3; i++) {
        wr16((u8 *)pos + 2 * i, (u32)g_c->after[i]); /* PS1-layout */
        wr32((u8 *)fix + 4 * i, g_c->fixv[i]); /* PS1-layout */
    }
}

static s32 h_probe(u8 *rec) {
    log_call(g_log, K_PROBE, rec - ps1ram, 0, 0, 0, 0, 0);
    return g_c->probe;
}

static s32 h_height(u8 *rec) {
    log_call(g_log, K_HEIGHT, rec - ps1ram, 0, 0, 0, 0, 0);
    return g_c->height;
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static s32 rnd_s16(u32 *s) {
    static const s16 pick[] = {0, 1, -1, 5, -5, 0x7FFF, -0x8000, 0x123, -0x321};

    *s = *s * 1664525u + 1013904223u;
    return ((*s >> 16) & 1u) ? pick[(*s >> 20) % 9u] : (s16)(*s >> 8);
}

void functest_st0a_Stg_timed_retreat_step(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    u32 s = 0x10A350u;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && tmp != NULL);
    if (saved == NULL || exp == NULL || tmp == NULL) {
        free(saved);
        free(exp);
        free(tmp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 500; c++) {
        static const u8 timers[] = {0, 0, 0, 1, 0x30, 0x7F, 0x80, 0xFF, 2};
        static const u16 counts[] = {0, 1, 2, 0x8000, 0xFFFF, 0x7FFF, 0x30, 0, 0x100};
        static const s32 probes[] = {0, 0x1000, 0x2000, 0x3000, 0x5A5A, 0x4000, 0x100, 0, 0x2FFF};
        static const s32 heights[] = {0, 1, -1, 0x7FFF, -0x8000, 0x8000, 0x12345, -0x12345, 0x7FFFFFFF};
        Case cs;
        Log lg, ml, cl;
        int i;

        memset(&cs, 0, sizeof(cs));
        s = s * 1664525u + 1013904223u;
        cs.h32E = counts[(s >> 16) % 9u];
        cs.b330 = timers[(s >> 20) % 9u];
        s = s * 1664525u + 1013904223u;
        cs.probe = probes[(s >> 16) % 9u];
        cs.height = ((s >> 12) & 1u) ? heights[(s >> 20) % 9u] : (s32)(s * 2654435761u);
        cs.h56 = (s16)rnd_s16(&s);
        cs.h44 = (s16)rnd_s16(&s);
        for (i = 0; i < 3; i++) {
            cs.after[i] = (s16)rnd_s16(&s);
            s = s * 1664525u + 1013904223u;
            cs.fixv[i] = s;
        }

        memcpy(exp, saved, PS1_RAM_SIZE);
        load(exp, &cs);
        model(exp, &cs, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, saved, PS1_RAM_SIZE);
            load(tmp, &cs);
            model(tmp, &cs, f, &ml);
            if (!same_log(&lg, &ml) || memcmp(tmp + REC, exp + REC, SZ_REC) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram, &cs);
        memset(&cl, 0, sizeof(cl));
        g_c = &cs;
        g_log = &cl;
        ft_hook_Sound_queue_command_at = h_sound;
        ft_hook_Position_add_rotated_offset = h_move;
        ft_hook_Contact_move_actor = h_probe;
        ft_hook_Record_height_probe = h_height;
        st0a__Stg_timed_retreat_step((StgRec *)(ps1ram + REC));
        ft_hook_Sound_queue_command_at = NULL;
        ft_hook_Position_add_rotated_offset = NULL;
        ft_hook_Contact_move_actor = NULL;
        ft_hook_Record_height_probe = NULL;
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(tmp);
}
