/* DATA-OK: synthetic fixtures. The shared harness of the st09 leaper repair tests (m7-stgunblock2 r1): the models are
 * written from the asm with asm record offsets (PS1-layout), never from the C. Each case fills the record, runs the
 * model on a copy of ps1ram and the function on ps1ram, then compares all of ps1ram and the two call logs (kind,
 * arguments, the record as it is at each call). The move (Actor_move_by_heading) and sound (Sound_queue_command_at) doubles rewrite
 * f44, f46, f48 and f4E after logging, so a read the asm makes after a call must reload to match. */
#ifndef LEAPER09_H
#define LEAPER09_H
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define LP_REC 0x150000u
#define LP_LEN 0x120u
enum { LP_MOVE = 1, LP_SOUND };
typedef struct {
    int kind;
    s32 a, b, c, d;
    u8 rec[LP_LEN];
} LpCall;
typedef struct {
    unsigned n;
    LpCall c[4];
} LpLog;
static LpLog lp_want, lp_got, *lp_log;
static u8 *lp_ram;
static unsigned lp_case;

static void lp_w16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void lp_w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 lp_r16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static s32 lp_s16(const u8 *p) { return (s16)lp_r16(p); }
static u32 lp_r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static s32 lp_off(void *p) {
    uintptr_t a = (uintptr_t)p, b = (uintptr_t)ps1ram;
    return a >= b && a < b + PS1_RAM_SIZE ? (s32)(a - b) : -1;
}
/* One call: logged with the record as it is, then the callee's writes. */
static void lp_call(int kind, s32 a, s32 b, s32 c, s32 d) {
    u8 *r = lp_ram + LP_REC;
    LpCall *e;
    FT_CHECK(lp_log->n < 4);
    if (lp_log->n >= 4) return;
    e = &lp_log->c[lp_log->n++];
    e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d;
    memcpy(e->rec, r, LP_LEN);
    lp_w16(r + 0x44, 0x1111u * (lp_case & 7) + kind);
    lp_w16(r + 0x46, 0x7FF0u + lp_case * 3 + kind);
    lp_w16(r + 0x48, 0x8123u + lp_case);
    lp_w16(r + 0x4E, 0xFF00u + lp_case * 5 + kind);
}
static void lp_move(u8 *rec, s32 a, s32 b, s32 c) { lp_call(LP_MOVE, lp_off(rec), a, b, c); }
static void lp_sound(s16 id, void *pos) { lp_call(LP_SOUND, id, lp_off(pos), 0, 0); }
static void lp_run(unsigned cases, void (*setup)(u8 *ram, u8 *r), void (*model)(u8 *ram, u8 *r), void (*step)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    ft_hook_Actor_move_by_heading = lp_move;
    ft_hook_Sound_queue_command_at = lp_sound;
    for (lp_case = 0; lp_case < cases; lp_case++) {
        unsigned j;
        for (j = 0; j < LP_LEN; j++) ps1ram[LP_REC + j] = (u8)(j * 73 + lp_case * 29 + 19);
        setup(ps1ram, ps1ram + LP_REC);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(&lp_want, 0, sizeof lp_want);
        memset(&lp_got, 0, sizeof lp_got);
        lp_ram = want; lp_log = &lp_want;
        model(want, want + LP_REC);
        lp_ram = ps1ram; lp_log = &lp_got;
        step((StgRec *)(ps1ram + LP_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(&lp_got, &lp_want, sizeof lp_got) == 0);
    }
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}
#endif
