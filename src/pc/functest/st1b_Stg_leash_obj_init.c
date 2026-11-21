/* DATA-OK: synthetic fixtures. 256 B asm: clear 54/56/58, 64=80, byte 0
 * |=2 before rand; 66=(rand&15)-8 before F9C4(rec,NULL); 158/15C =
 * 01800180/42100180 and 78=0 before height(rec); low halfword(height-100)
 * at 16 and <<16 at 20; copy 8 bytes 14..1B to 364..36B; clear 6E/B0/B2,
 * 44=10,46/48=0 before second rand; 34C=(rand&127)|1 before 22A8(rec,0,0);
 * byte 8=1, B=0. No branches; random mask boundaries and height wrap tested. */
#include "ftcov1d_fixture.h"
void st1b__Stg_leash_obj_init(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned h, v;
    fc_w16(r+0x54,0); fc_w16(r+0x56,0); fc_w16(r+0x58,0); fc_w16(r+0x64,0x80); r[0]|=2;
    v = fc_event(FTG_RAND, 0, 0, 0, 0); fc_w16(r+0x66,(v&15)-8);
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158,0x01800180); fc_w32(r+0x15c,0x42100180); fc_w32(r+0x78,0);
    h = (unsigned)fc_event(FTG_8E6C, FC_REC, 0, 0, 0)-100;
    fc_w16(r+0x16,h); fc_w32(r+0x20,h<<16); memcpy(r+0x364,r+0x14,8);
    fc_w16(r+0x6e,0); fc_w16(r+0xb0,0); fc_w16(r+0xb2,0);
    fc_w16(r+0x44,0x10); fc_w16(r+0x46,0); fc_w16(r+0x48,0);
    v = fc_event(FTG_RAND, 0, 0, 0, 0); fc_w16(r+0x34c,(v&127)|1);
    fc_event(FTG_22A8, FC_REC, 0, 0, 0); r[8]=1; r[0xb]=0;
}
static void step(void) { st1b__Stg_leash_obj_init((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_Stg_leash_obj_init(void) { fc_run(model,step); }
