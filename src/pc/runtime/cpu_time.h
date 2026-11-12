#ifndef PC_CPU_TIME_H
#define PC_CPU_TIME_H

#include "common.h"

/* The CPU-time model of `pc_game --cd-timing cpu` (m7-cdlag3; docs/pc-port.md, "Timing"). Off until enabled: the function tests and pc_cdtest
 * keep it off; pc_game enables it by default since 2026-11-11 (the user's decision, m7-cdflip1), and `--cd-timing off` keeps the old run, where
 * no model time goes to CPU work (only VSync(1), CD polls, blocking CD commands and the idle wait move the clock). When on, four measured costs move the virtual clock, and the CD model drops its Seek bit
 * (cd_drive.h, pc_cd_set_seek_bit). Every constant is a Redux `-interpreter` measurement (m7-cdlag1, m7-cdlag2, m7-cdlag4) in tenths of a CPU cycle;
 * 1 model tick = 3,763.2 cycles (docs/pc-port.md, Timing: Redux cycles / 3763.2). */
#define PC_CPU_TICK_DECICYCLES 37632u            /* one model tick */
#define PC_CPU_COPY_BYTE_DECICYCLES 179u         /* func_8001BB4C's byte-copy loop: 17.9 cycles a byte (one shared 8-instruction body) */
#define PC_CPU_SECTOR_COPY_DECICYCLES 37250u     /* func_8001BB4C: a whole sector copied by func_800176DC (0x40 blocks of 32 bytes), the ring loop's
                                                  * turn included: 3,725 cycles (m7-inphase4: Main Gate's card, 41 of 55 Redux turns; 14 at 3,784) */
#define PC_CPU_VAB_BODY_DECICYCLES 66380u        /* func_8001BB4C: a sector of a sound bank's body (SsVabTransBodyPartly of 0x800 bytes, then
                                                  * SsVabTransCompleted(1)), the loop's turn included: 6,638 cycles (m7-inphase4: 82 of 110; 26 at 6,697) */
#define PC_CPU_THREADS_PASS_DECICYCLES 26342u    /* func_80012C80, the game threads' work in a quiet pass: 0.7 ticks (2,634.2 cycles) */
#define PC_CPU_RTPT_DECICYCLES 6840u             /* the game threads' work per GTE RTPT run in the pass (m7-inphase2): 684 cycles, a
                                                  * least-squares fit of Redux's func_80012C80 time per pass on the PC's RTPT count over
                                                  * the tree route (passes 5000-6869, 0.7-tick base kept); the RTPT stands for the whole
                                                  * polygon pipeline (transform, NCLIP, OT insert, primitive), not the command itself */
#define PC_CPU_CLEAR_WORD_DECICYCLES 70u         /* func_800177CC's word clear: 7 cycles a word (m7-cdlag4: all 72 calls of cdlag2's script
                                                  * to pass 7000, 78,452 words, 549,164 cycles, every call exactly 7 a word) */

void pc_cpu_time_enable(int on);   /* also clears the carried fraction */
int pc_cpu_time_enabled(void);

/* Charges `decicycles` of CPU time: the carried fraction grows, and each whole tick it reaches moves the clock by one tick at once
 * (pc_clock_advance(1)), so a callback falls due inside the work as an interrupt would. Does nothing while the model is off. */
void pc_cpu_time_charge(u32 decicycles);

/* pc_cpu_time_charge(decicycles) `count` times, one after the other. */
void pc_cpu_time_charge_n(u32 count, u32 decicycles);

#endif /* PC_CPU_TIME_H */
