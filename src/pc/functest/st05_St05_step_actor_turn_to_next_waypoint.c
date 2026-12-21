/* DATA-OK: synthetic fixtures. st05 St05_step_actor_turn_to_next_waypoint (220 B asm, MATCHING; m7-stgapply65 r1): the entry St05_waypoint_route_entries +
 * lbu +0xA * 4, its byte 3 = k; the stack target (vx, vy, vz) = (St05_waypoint_x_coords[k * 2] << 8, lhu +0x16, St05_waypoint_z_coords[k * 2] << 8)
 * as halfwords; Bearing_step_yaw(rec + 0x14, &target, lh +0x56, lh +0x64) = t; then lhu +0x56, + t, & 0xFFF, sh +0x56; when
 * t is 0 (the whole word): lbu +0xA, +1, sb; when that byte is 0xE or more, sb 0 to +0xA; then sb 1 to +9.
 * Cases: +0xA takes every value (0xD -> 0xE resets, 0xFF wraps to 0 and stays); the tables are pattern-filled per case;
 * the turn returns 0, small signed steps, 0x10000 (zero low half, nonzero word) and 0xFFFF0011; the target is recorded
 * at the call (all three halfwords); every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
#define FT_TURN65 4002
void st05__St05_step_actor_turn_to_next_waypoint(StgRec *);
static unsigned turn_n;
static void setup(void) {
    unsigned i;
    ps1ram[FC_REC + 0xA] = fc_case;
    for (i = 0; i < 0x420; i++) ps1ram[0x1322CC + i] = (unsigned char)(i * 29 + fc_case * 7);
    turn_n = 0;
}
static long long turn_ret(void) {
    static const int ret[] = {0, 17, -17, 0x10000, (int)0xFFFF0011, 0, 0x7FF, -0x800};
    return ret[(fc_case >> 3) % 8];
}
static s32 hook_turn(SVECTOR *a, SVECTOR *b, s16 c, s32 d) {
    unsigned long long vx = (u16)b->vx, vy = (u16)b->vy, vz = (u16)b->vz;
    fc_event(FT_TURN65, fc_ptr((intptr_t)a) | (long long)(vz << 32), (long long)(vx | vy << 16), c, d);
    return (s32)turn_ret();
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned k = im[0x1322E4 + r[0xa] * 4 + 3];
    unsigned vx = (unsigned)im[0x1322CC + k * 2] << 8, vz = (unsigned)im[0x1322CD + k * 2] << 8, vy = fc_r16(r + 0x16);
    s32 t;
    fc_event(FT_TURN65, (FC_REC + 0x14) | ((long long)vz << 32), vx | ((long long)vy << 16),
             (s16)fc_r16(r + 0x56), (s16)fc_r16(r + 0x64));
    t = (s32)turn_ret();
    fc_w16(r + 0x56, (fc_r16(r + 0x56) + (unsigned)t) & 0xFFF);
    if (t == 0) {
        r[0xa] = (unsigned char)(r[0xa] + 1);
        if (r[0xa] >= 0xE) r[0xa] = 0;
        r[9] = 1;
    }
}
static void step(void) {
    ft_hook_Bearing_step_yaw = hook_turn;
    st05__St05_step_actor_turn_to_next_waypoint((StgRec *)(ps1ram + FC_REC));
}
void functest_st05_St05_step_actor_turn_to_next_waypoint(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes and a halfword only */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
