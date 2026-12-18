/* DATA-OK: synthetic fixtures. st05 St05_apply_hit_damage (196 B asm, MATCHING; m7-stgapply65 r1): w = lw sub +0x20, amount = w & 0xFFFFFF.
 * amount 0: lhu sub +0, & 0xFFFB, sh. Else, when w & 0x18000000: old = lhu +0x6E, sh old - amount to +0x6E and old to +0xB2; when the new
 * halfword is 0 or below as s16, lhu sub +0, & 0xFF1D | 0x201, sh; then Sound_queue_command_at(0xA0, rec + 0x14) and sh 0x7FFF to +0x15E; otherwise
 * Sound_queue_command_at(0xA3, rec + 0x14). Both then lhu sub +0 again (after the call), | 4, sh.
 * Cases: the amount is 0 or not, with the kind bits 0x08000000 / 0x10000000 / 0x18000000 or only other bits; +0x6E above, at or below the
 * amount (the s16 sign of the difference, 0 included); the callee writes the sub flags, so the reload after the call shows; every call
 * (id, position, record at the call) and every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
#define FT_SOUND65 4003
void st05__St05_apply_hit_damage(u8 *, u8 *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static void setup(void) {
    static const unsigned kind[] = {0x08000000, 0x10000000, 0x18000000, 0x20000000, 0xE7000000, 1u << 31};
    static const unsigned amount[] = {0, 1, 5, 0x30, 0x7FFF, 0x8000, 0x12345, (1u << 24) - 1};
    static const unsigned hp[] = {0x30, 0x2F, 0x31, 0, 0x8000, 0x7FFF, 0xFFFF, 5};
    fc_w32(ps1ram + FC_SUB + 0x20, kind[fc_case % 6] | amount[(fc_case / 6) % 8]);
    fc_w16(ps1ram + FC_REC + 0x6E, hp[(fc_case / 48) % 8]);
}
static void callee_write(int kind) {
    if (kind == FT_SOUND65) fc_w16(fc_ram + FC_SUB, fc_r16(fc_ram + FC_SUB) ^ (0x5A5A + fc_case));
}
static void hook_sound(s16 id, void *pos) { fc_event(FT_SOUND65, id, fc_ptr((intptr_t)pos), 0, 0); }
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC, *s = im + FC_SUB;
    unsigned w = fc_r32(s + 0x20), amount = w & ((1u << 24) - 1);
    if (amount == 0) {
        fc_w16(s, fc_r16(s) & 0xFFFB);
        return;
    }
    if (w & 0x18000000) {
        unsigned old = fc_r16(r + 0x6E), now = (old - amount) & 0xFFFF;
        fc_w16(r + 0x6E, now);
        fc_w16(r + 0xB2, old);
        if ((short)now <= 0) fc_w16(s, (fc_r16(s) & 0xFF1D) | 0x201);
        fc_event(FT_SOUND65, 0xA0, FC_REC + 0x14, 0, 0);
        fc_w16(r + 0x15E, 0x7FFF);
    } else {
        fc_event(FT_SOUND65, 0xA3, FC_REC + 0x14, 0, 0);
    }
    fc_w16(s, fc_r16(s) | 4);
}
static void step(void) {
    ft_hook_Sound_queue_command_at = hook_sound;
    st05__St05_apply_hit_damage(ps1ram + FC_REC, ps1ram + FC_SUB);
    ft_hook_Sound_queue_command_at = NULL;
}
void functest_st05_St05_apply_hit_damage(void) {
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
