/* DATA-OK: synthetic fixtures. Shared recording doubles for m7-ftcov1d.
 * The models use byte offsets from the original asm, independently of StgRec.
 * Compare every RAM/scratch byte and call arguments/order; at each call also
 * compare the record, scene byte and table slots. Callee writes expose reloads. */
#ifndef FTCOV1D_FIXTURE_H
#define FTCOV1D_FIXTURE_H
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define FC_REC 0x1e0000u
#define FC_SIZE 0x700u
#define FC_SUB (FC_REC + 0x600u)
#define FC_SCENE 0xc4c49u
#define FC_TABLE 0x113ea0u
#define FC_TURN 999
/* PS1-layout: all offsets below are asm record offsets, never native fields. */
typedef struct {
    int kind;
    long long a, b, c, d;
    unsigned char rec[FC_SIZE], tables[0x40], scene, scratch[2];
} FcCall;
typedef struct { unsigned n; FcCall c[12]; } FcLog;
static FcLog fc_expected, fc_actual, *fc_log;
static unsigned char *fc_ram, *fc_scratch;
static void (*fc_setup)(void), (*fc_callee_write)(int);
static FtGenHook *fc_extra_gen;
static unsigned fc_case, fc_rand_n, fc_turn_n;
static const int fc_heights[] = {0, 1, -1, 32767, -32768, 0x12348000, -65537, 100};
static const int fc_random[] = {0, 1, 7, 8, 15, 127, 128, 32767};
static inline unsigned fc_r16(const unsigned char *p) { unsigned short v; memcpy(&v, p, 2); return v; }
static void fc_w16(unsigned char *p, unsigned v) { unsigned short h = v; memcpy(p, &h, 2); }
static void fc_w32(unsigned char *p, unsigned v) { memcpy(p, &v, 4); }
static long long fc_ptr(long long v) {
    uintptr_t a = (uintptr_t)v, b = (uintptr_t)ps1ram;
    return !v ? 0 : a >= b && a < b + PS1_RAM_SIZE ? (long long)(a-b) : -1;
}
static long long fc_event(int kind, long long a, long long b, long long c, long long d) {
    unsigned char *r = fc_ram + FC_REC;
    FcCall *e;
    FT_CHECK(fc_log->n < 12);
    if (fc_log->n >= 12) return 0;
    e = &fc_log->c[fc_log->n++];
    e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d;
    memcpy(e->rec, r, FC_SIZE);
    memcpy(e->tables, fc_ram + FC_TABLE, sizeof e->tables);
    e->scene = fc_ram[FC_SCENE];
    memcpy(e->scratch, fc_scratch+0x12c, 2);
    if (kind == FTG_F9C4) {
        r[8] ^= 0x81;
        fc_w16(r + 0x16, 0x8000u + fc_case);
        /* Some cases change the scene inside the call; the branch must reload. */
        if (fc_case & 4) fc_ram[FC_SCENE] = fc_ram[FC_SCENE] == 0x48 ? 0x49 : 0x48;
    } else if (kind == FTG_22A8) {
        r[8] ^= 0x43;
    } else if (kind == FTG_8E6C) {
        return fc_heights[fc_case % 8];
    } else if (kind == FTG_RAND) {
        return fc_random[(fc_case + 3 * fc_rand_n++) % 8];
    } else if (kind == FC_TURN) {
        /* Vary calls independently, including opposite word/halfword signs. */
        static const int first[] = {17, -17, 0x00018000, (int)0xFFFF0011};
        static const int second[] = {12345, -32768, 0x12348000, (int)0xFFFF0011};
        if (fc_turn_n++ == 0) return first[fc_case & 3];
        return second[(fc_case >> 2) & 3];
    }
    if (fc_callee_write) fc_callee_write(kind);
    return 0;
}
static long long fc_gen(int k, long long a, long long b, long long c) {
    if (k == FTG_RAND) return fc_event(k, 0, 0, 0, 0);
    if (k == FTG_F9C4) return fc_event(k, fc_ptr(a), fc_ptr(b), 0, 0);
    if (k == FTG_22A8) return fc_event(k, fc_ptr(a), b, c, 0);
    if (k == FTG_2488 || k == FTG_33A28 || k == FTG_346C) return fc_event(k, fc_ptr(a), 0, 0, 0);
    if (k == FTG_8E6C) return fc_event(k, fc_ptr(a), 0, 0, 0);
    if (fc_extra_gen) return fc_extra_gen(k, a, b, c);
    FT_CHECK(0); return 0;
}
static s32 fc_turn(SVECTOR *a, SVECTOR *b, s16 c, s32 d) {
    return fc_event(FC_TURN, fc_ptr((intptr_t)a), fc_ptr((intptr_t)b), c, d);
}
static void fc_begin(unsigned char *ram, unsigned char *scratch, FcLog *log) {
    fc_ram = ram; fc_scratch = scratch; fc_log = log; fc_rand_n = fc_turn_n = 0;
    memset(log, 0, sizeof *log);
}
static void fc_run(void (*model)(unsigned char *), void (*step)(void)) {
    unsigned char *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned char scratch[PS1_SCRATCH_SIZE], want_scratch[PS1_SCRATCH_SIZE];
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE); memcpy(scratch, g_scratch, sizeof scratch);
    memset(ps1ram, 0xa5, PS1_RAM_SIZE);
    for (fc_case = 0; fc_case < 256; fc_case++) {
        unsigned j;
        for (j = 0; j < FC_SIZE; j++) ps1ram[FC_REC+j] = (j*73 + fc_case*29 + 19) & 255;
        for (j = 0; j < 0x40; j++) ps1ram[FC_TABLE+j] = (j*37 + fc_case*11) & 255;
        ps1ram[FC_REC] = fc_case;
        ps1ram[FC_REC+8] = fc_case;
        fc_w16(ps1ram+FC_REC+0x56, 0x8001u + fc_case*257u);
        ps1ram[FC_SCENE] = (const unsigned char[]){0x48, 0, 0x49, 0xff}[fc_case%4];
        if (fc_setup) fc_setup();
        memcpy(want_scratch, g_scratch, sizeof want_scratch);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        fc_begin(want, want_scratch, &fc_expected); model(want);
        fc_begin(ps1ram, g_scratch, &fc_actual);
        ft_gen_hook = fc_gen; ft_hook_Bearing_step_yaw = fc_turn;
        step();
        ft_gen_hook = NULL; ft_hook_Bearing_step_yaw = NULL;
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(&fc_actual, &fc_expected, sizeof fc_actual) == 0);
        FT_CHECK(memcmp(g_scratch, want_scratch, sizeof want_scratch) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE); memcpy(g_scratch, scratch, sizeof scratch);
    free(keep); free(want);
}
#endif
