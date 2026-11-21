/* DATA-OK: synthetic fixtures. 284 B asm: clear 54/58, byte 0|=2;
 * turn(rec+14,player+14,(s16)56,800) twice. Branch on the FIRST signed
 * halfword; negative arm takes unsigned -second >>3, positive arm signed
 * second >>3, storing low halfword at 64 before F9C4(rec,NULL). Set
 * 158/15C=02000200/42100200,78=0 before height(rec); height low halfword
 * at 16 and <<16 at 20; clear 6E/B0/B2 before 22A8(rec,0,0); byte 8=1,9=0.
 * Both sign arms and independent second-call returns are covered. */
#include "ftcov1d_fixture.h"
void st1b__Flutter_init_facing_dialogue_actor(u8 *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    int first, second;
    unsigned h, v;
    fc_w16(r+0x54,0); fc_w16(r+0x58,0); r[0]|=2;
    first = (short)fc_event(FC_TURN,FC_REC+0x14,0xb51c4,(short)fc_r16(r+0x56),0x800);
    second = (short)fc_event(FC_TURN,FC_REC+0x14,0xb51c4,(short)fc_r16(r+0x56),0x800);
    v = first < 0 ? (0u-(unsigned)second)>>3 : (unsigned)(second>>3);
    fc_w16(r+0x64,v); fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); fc_w32(r+0x78,0);
    h = fc_event(FTG_8E6C, FC_REC, 0, 0, 0); fc_w16(r+0x16,h); fc_w32(r+0x20,h<<16);
    fc_w16(r+0x6e,0); fc_w16(r+0xb0,0); fc_w16(r+0xb2,0);
    fc_event(FTG_22A8, FC_REC, 0, 0, 0); r[8]=1; r[9]=0;
}
static void step(void) { st1b__Flutter_init_facing_dialogue_actor(ps1ram+FC_REC); }
void functest_st1b_Flutter_init_facing_dialogue_actor(void) { fc_run(model,step); }
