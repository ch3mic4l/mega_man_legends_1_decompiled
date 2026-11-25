/* DATA-OK: synthetic fixtures. st02 func_80102244 (20 B asm, MATCHING; m7-stgapply71 r1): lbu +0xA, +1, sb +0xA (in the jr delay slot).
 * Cases: the state byte at every value (0xFF wraps). No calls. Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st02__func_80102244(StgRec *);
static void setup(void) { ps1ram[FC_REC + 0xA] = (unsigned char)fc_case; }
static void model(unsigned char *im) { im[FC_REC + 0xA] = (unsigned char)(im[FC_REC + 0xA] + 1); }
static void step(void) { st02__func_80102244((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_func_80102244(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes only */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
