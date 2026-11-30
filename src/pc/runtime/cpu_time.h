#ifndef PC_CPU_TIME_H
#define PC_CPU_TIME_H

#include "common.h"

/* The CPU-time model of `pc_game --cd-timing cpu` (m7-cdlag3; docs/pc-port.md, "Timing"). Off until enabled: the function tests and pc_cdtest
 * keep it off; pc_game enables it by default since 2026-11-11 (the user's decision, m7-cdflip1), and `--cd-timing off` keeps the old run, where
 * no model time goes to CPU work (only VSync(1), a whole tick each, CD polls, blocking CD commands and the idle wait move the clock). When on, the
 * measured costs below move the virtual clock (VSync(1) charges its own instead of a tick), and the CD model drops its Seek bit
 * (cd_drive.h, pc_cd_set_seek_bit). Every constant is a Redux `-interpreter` measurement (m7-cdlag1, m7-cdlag2, m7-cdlag4, m7-inphase2/4/5)
 * in tenths of a CPU cycle; 1 model tick = 3,763.2 cycles (docs/pc-port.md, Timing: Redux cycles / 3763.2). */
#define PC_CPU_TICK_DECICYCLES 37632u            /* one model tick */
#define PC_CPU_COPY_BYTE_DECICYCLES 179u         /* Cd_state_read_chunks's byte-copy loop: 17.9 cycles a byte (one shared 8-instruction body) */
#define PC_CPU_SECTOR_COPY_DECICYCLES 37250u     /* Cd_state_read_chunks: a whole sector copied by func_800176DC (0x40 blocks of 32 bytes), the ring loop's
                                                  * turn included: 3,725 cycles (m7-inphase4: Main Gate's card, 41 of 55 Redux turns; 14 at 3,784) */
#define PC_CPU_VAB_BODY_DECICYCLES 66380u        /* Cd_state_read_chunks: a sector of a sound bank's body (SsVabTransBodyPartly of 0x800 bytes, then
                                                  * SsVabTransCompleted(1)), the loop's turn included: 6,638 cycles (m7-inphase4: 82 of 110; 26 at 6,697) */
#define PC_CPU_THREADS_PASS_DECICYCLES 26342u    /* Thread_slots_run, the game threads' work in a quiet pass: 0.7 ticks (2,634.2 cycles) */
#define PC_CPU_RTPT_DECICYCLES 6840u             /* the game threads' work per GTE RTPT run in the pass (m7-inphase2): 684 cycles, a
                                                  * least-squares fit of Redux's Thread_slots_run time per pass on the PC's RTPT count over
                                                  * the tree route (passes 5000-6869, 0.7-tick base kept); the RTPT stands for the whole
                                                  * polygon pipeline (transform, NCLIP, OT insert, primitive), not the command itself */
/* The library calls of the main loop (m7-inphase5: Redux, scene 2's card, from the call site's jal to its return, passes 40-140 and
 * 5995-6025, every call the same; the PC's own versions of these calls take no time). Without them, the PC's loop reaches the threads
 * and the CD ring sooner after its wake than Redux (2.17 ticks at boot, 2.69 in play), and a VSync(1) of a whole tick stood in for them. */
#define PC_CPU_VSYNC_POLL_DECICYCLES 650u       /* VSync(1), the game's free-running timer (21 calls in a play pass): 65 cycles (14,721 calls
                                                  * over passes 5500-6200 take 57 from entry to return; the call and return add 8) */
#define PC_CPU_DRAWSYNC0_DECICYCLES 2310u       /* DrawSync(0) with nothing to wait for: 231 cycles */
#define PC_CPU_DRAWSYNC1_DECICYCLES 1310u       /* DrawSync(1): 131 cycles */
#define PC_CPU_RESETGRAPH1_DECICYCLES 2310u     /* ResetGraph(1): 231 cycles (other modes unmeasured: no charge) */
#define PC_CPU_PUTDISPENV_DECICYCLES 7010u      /* PutDispEnv: 701 cycles */
#define PC_CPU_PUTDRAWENV_DECICYCLES 12480u     /* PutDrawEnv: 1,248 cycles */
#define PC_CPU_DRAWOTAG_DECICYCLES 4240u        /* DrawOTag: 424 cycles (the call; the transfer runs on its own) */
#define PC_CPU_CLEAROTAGR_BASE_DECICYCLES 2380u /* ClearOTagR(ot, n): 238 + n cycles, the least-squares line through 277 (n 8), */
#define PC_CPU_CLEAROTAGR_ENTRY_DECICYCLES 10u  /* 714 (n 0x200) and 4,339 (n 0x1000); errors -31, +36, -4 cycles */
#define PC_CPU_CLEAR_WORD_DECICYCLES 70u         /* Memory_range_zero's word clear: 7 cycles a word (m7-cdlag4: all 72 calls of cdlag2's script
                                                  * to pass 7000, 78,452 words, 549,164 cycles, every call exactly 7 a word) */

/* The stage set-up after a stage's data is in, charged only behind the opt-in switch below (`pc_game --stage-setup-charge`; m7-cdcharge1:
 * the default omits it until the whole release chain is green with it on, the user's 2026-11-26 gate; m7-cdphase1: Stage_main_step's first pass, Redux 8.2 M cycles on Clozer's earned cards, 2,180
 * ticks, which the PC spent in no time; the CD read the next pass issues then fell 89 ticks earlier in its vblank, and its finish a pass early).
 * Fitted on two stage loads (Clozer area 5 and Apple Market, Redux `-interpreter`, exec breakpoints with the cycle counter); each segment's
 * total is within 3 ticks of these rates, the interrupt time Redux spends inside the loops included. */
#define PC_CPU_IDX_RECORD_DECICYCLES 210u        /* Stage_idx_hed_init: one IDX record looked at (2,048 a call: 43,025 cycles with no HED record) */
#define PC_CPU_IDX_HED_STEP_DECICYCLES 372u      /* ... and one HED record compared: 37.2 cycles (Clozer 37,270 steps 1,388,948 cycles, Apple Market 1,638 steps 36.3 a step) */
#define PC_CPU_LIGHT_ITEM_DECICYCLES 1100u       /* Light_bake_item_faces: a call (110 cycles; the per-call fits 89 and 133) */
#define PC_CPU_LIGHT_SKIP_DECICYCLES 240u        /* ... a primitive it skips (24 cycles; fits 22 and 26) */
#define PC_CPU_LIGHT_PRIM_DECICYCLES 5150u       /* ... a primitive it lights: OuterProduct0, VectorNormal, NormalColorCol (515 cycles; fits 511 and 520) */
#define PC_CPU_MASK_ZERO_DECICYCLES 126u         /* Stage_image_set_stp_bits: a zero halfword (12.6 cycles) */
#define PC_CPU_MASK_SET_DECICYCLES 325u          /* ... a nonzero one, stored back (32.5 cycles; Clozer 4,026 / 4,166 in 187,922 cycles, Apple Market 2,440 / 5,752 in 219,422) */
#define PC_CPU_POST_THREAD_DECICYCLES 130100u  /* trial T1 (m7-cdcharge1), with the set-up switch only: Redux's Sound_frame_step-to-loop-top work after
                                                  * the threads, 13,241 cycles (median of 151 train passes 5600-5750; minimum 13,225), less the 231
                                                  * the PC charges there already (DrawSync(0)) */

void pc_cpu_time_enable(int on);   /* also clears the carried fraction */
int pc_cpu_time_enabled(void);

/* The stage set-up charges above (PC_CPU_IDX_* .. PC_CPU_MASK_*): off by default; on, they charge like the rest while the model is on.
 * Off, the set-up takes no modelled time (the 1.0 routes' timing, R4). */
void pc_cpu_setup_charge_enable(int on);
int pc_cpu_setup_charge_enabled(void);

/* Charges `decicycles` of CPU time: the carried fraction grows, and each whole tick it reaches moves the clock by one tick at once
 * (pc_clock_advance(1)), so a callback falls due inside the work as an interrupt would. Does nothing while the model is off. */
void pc_cpu_time_charge(u32 decicycles);

/* pc_cpu_time_charge(decicycles) `count` times, one after the other. */
void pc_cpu_time_charge_n(u32 count, u32 decicycles);

#endif /* PC_CPU_TIME_H */
