/* DATA-OK: synthetic fixtures. st02 St02_advance_linked_phase_on_timer (60 B asm, MATCHING; m7-stgapply65 r1): lbu +0xC, -1, sb +0xC; when the stored byte is 0 (sll 24, bnez): lw +0x44 (a KSEG0 record address), lbu +8 of that record, +1, sb. No call.
 * Cases: the byte +0xC is 1 on half the cases (so the link step runs), else every even value (0 -> 0xFF hits); the word +0x44 aims at another record, at this record itself (so +8 is its own byte) or at a record whose +8 is 0xFF (the wrap).
 * Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
#include "memmap.h"
void st02__St02_advance_linked_phase_on_timer(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static void setup(void) {
    static const unsigned link[] = {FC_SUB, FC_REC, FC_TABLE + 0x10};
    ps1ram[FC_REC + 0xC] = fc_case & 1 ? 1 : fc_case; /* half the cases reach 0 */
    fc_w32(ps1ram + FC_REC + 0x44, PS1_KSEG0_BASE | link[(fc_case >> 1) % 3]);
    if (fc_case & 0x40) ps1ram[link[(fc_case >> 1) % 3] + 8] = 0xFF;
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0xc] = (unsigned char)(r[0xc] - 1);
    if (r[0xc] == 0) {
        unsigned char *l = im + (fc_r32(r + 0x44) & 0x1FFFFFu);
        l[8] = (unsigned char)(l[8] + 1);
    }
}
static void step(void) { st02__St02_advance_linked_phase_on_timer((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_advance_linked_phase_on_timer(void) {
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
