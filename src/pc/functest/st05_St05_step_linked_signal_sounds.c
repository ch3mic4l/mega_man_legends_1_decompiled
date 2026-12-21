/* DATA-OK: synthetic fixtures. st05 St05_step_linked_signal_sounds (320 B asm, MATCHING; m7-stgapply71 r1), from the built object's asm: lbu +0xA, a
 * five-entry jump table (state 5 and up: nothing). The sub-record is +0x328, its word +0x34 the linked record L.
 * 0: lbu L+0xF; bit 0x20: sb 1 +8, sb 3 +9, sh 0 +0xA, done; no bit 0x10: done. 1: sb 1 +0xAC, lbu +0xA +1 sb, lw L again, sh 8 sub+4,
 * sh 0 sub+8, lbu L+0xF & 0xEF sb, Sound_queue_command_at(0xDF, rec + 0x14). 2: lw L (after the call), lbu L+0xF; no bit 0x10: done; sb & 0xEF.
 * 3: sb 4 +0xA, sb 2 +0xAC, sh 8 sub+4, sh 0 sub+8, Sound_queue_command_at(0xE0, rec + 0x14). 4: lhu sub+4 (after the call) -1 sh; below 0 as
 * s16: sb 0 +0xAC, sb 0 +0xA. Cases: every state, the four bit 0x10/0x20 mixes, L in a table or aliasing sub+4 or the state byte; the
 * callee moves L and writes sub+4, so each reload shows. Every RAM and scratch byte compared, and the calls (id, position, order). */
#include "ftcov1d_fixture.h"
#include "memmap.h"
#define FT_SOUND66 4004
void st05__St05_step_linked_signal_sounds(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static const unsigned link_at[] = {FC_TABLE + 3, FC_REC + 0x328 + 4 - 0xF, FC_REC + 0xA - 0xF, FC_TABLE + 0x20};
static void setup(void) {
    static const unsigned char flag[] = {0x00, 0x10, 0x20, 0x30};
    static const unsigned f4[] = {0, 1, 0x8000, 0x7FFF};
    unsigned char *r = ps1ram + FC_REC, *s = r + 0x328;
    unsigned at = link_at[(fc_case / 24) % 4];
    fc_w16(s + 4, f4[(fc_case / 96) % 4]);
    fc_w32(s + 0x34, PS1_KSEG0_BASE | at);
    ps1ram[at + 0xF] = (unsigned char)((ps1ram[at + 0xF] & 0xCF) | flag[(fc_case / 6) % 4]);
    r[0xA] = (unsigned char)(fc_case % 6);
}
static void callee_write(int kind) {
    unsigned char *s = fc_ram + FC_REC + 0x328;
    unsigned at = link_at[(fc_case / 24 + 1) % 4];
    if (kind != FT_SOUND66) return;
    fc_w32(s + 0x34, PS1_KSEG0_BASE | at);
    if (fc_case & 1) fc_ram[at + 0xF] ^= 0x10;
    if (fc_case & 2) fc_w16(s + 4, 0x7FFF & (fc_case * 0x101));
}
static void hook_sound(s16 id, void *pos) { fc_event(FT_SOUND66, id, fc_ptr((intptr_t)pos), 0, 0); }
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC, *s = r + 0x328;
    unsigned l, v, h;
    switch (r[0xA]) {
    case 0:
        v = im[(fc_r32(s + 0x34) & 0x1FFFFFu) + 0xF];
        if (v & 0x20) {
            r[8] = 1;
            r[9] = 3;
            fc_w16(r + 0xA, 0);
            return;
        }
        if (!(v & 0x10)) return;
        /* fall through */
    case 1:
        r[0xAC] = 1;
        r[0xA] = (unsigned char)(r[0xA] + 1);
        l = fc_r32(s + 0x34) & 0x1FFFFFu;
        fc_w16(s + 4, 8);
        fc_w16(s + 8, 0);
        im[l + 0xF] = (unsigned char)(im[l + 0xF] & 0xEF);
        fc_event(FT_SOUND66, 0xDF, FC_REC + 0x14, 0, 0);
        /* fall through */
    case 2:
        l = fc_r32(s + 0x34) & 0x1FFFFFu;
        v = im[l + 0xF];
        if (!(v & 0x10)) return;
        im[l + 0xF] = (unsigned char)(v & 0xEF);
        /* fall through */
    case 3:
        r[0xA] = 4;
        r[0xAC] = 2;
        fc_w16(s + 4, 8);
        fc_w16(s + 8, 0);
        fc_event(FT_SOUND66, 0xE0, FC_REC + 0x14, 0, 0);
        /* fall through */
    case 4:
        h = (fc_r16(s + 4) - 1) & 0xFFFF;
        fc_w16(s + 4, h);
        if ((short)h < 0) {
            r[0xAC] = 0;
            r[0xA] = 0;
        }
        break;
    default:
        break;
    }
}
static void step(void) {
    ft_hook_Sound_queue_command_at = hook_sound;
    st05__St05_step_linked_signal_sounds((StgRec *)(ps1ram + FC_REC));
    ft_hook_Sound_queue_command_at = NULL;
}
void functest_st05_St05_step_linked_signal_sounds(void) {
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
