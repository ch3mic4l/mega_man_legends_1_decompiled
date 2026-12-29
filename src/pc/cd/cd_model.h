#ifndef PC_CD_MODEL_H
#define PC_CD_MODEL_H

/* The CD drive model's numbers, in one place (docs/pc-port/cd-layer.md, "CD layer").
 *
 * [P] = from psx-spx ("CDROM Controller": the sector rates, the status byte, the command and response tables, the
 *       interrupt numbers).
 * [R] = measured: the original library (the game's own libcd, run as a black box) in PCSX-Redux, probe tools/pc/redux_libcd.py; docs/pc-port.md, "Measured record" says how and what. Where psx-spx is definite and Redux
 *       contradicts it, the model keeps psx-spx (a note says so); where psx-spx is silent or rough it takes Redux's value.
 * [A] = an assumption: psx-spx does not say, or says it only roughly, and the probe could not measure it (the doc lists
 *       what is left and why).
 *
 * Time unit: one CD tick = 1/9000 s. 9000 is the smallest round number in which both sector periods and both video
 * frame periods are whole: 75 sectors/s = 120 ticks, 150 sectors/s = 60 ticks, one NTSC vsync (1/60 s) = 150 ticks,
 * one PAL vsync (1/50 s) = 180 ticks. The caller of pc_cd_advance() (the virtual clock, src/pc/runtime/clock.c, and the tests) converts. */

#define PC_CD_TICKS_PER_SECOND 9000u

/* [P] a data disc is read at 75 sectors per second, at 150 with Setmode bit 7 */
#define PC_CD_SECTOR_TICKS_1X 120u
#define PC_CD_SECTOR_TICKS_2X 60u

/* [R] the first response (INT3) of a command, from the moment it is issued: 3746 CPU cycles = 1.0 tick, the same for every
 * command and idle phase (docs/pc-port.md, "Measured record", Q1) */
#define PC_CD_ACK_TICKS 1u
/* [R] the second response (INT2) of Pause after its INT3: 7003 cycles = 1.86 ticks, whatever the drive was doing and at
 * either speed (Q2) */
#define PC_CD_PAUSE_SECOND_TICKS 2u
/* [R] the second response (INT2) of SeekP after its INT3: 1,806,341 cycles = 480.0 ticks (53 ms) when the target is more
 * than PC_CD_SEEK_NEAR_SECTORS from the head, whatever the distance (forward or back, up to the whole disc) (Q3) */
#define PC_CD_SEEK_SECOND_TICKS 480u
/* [R] ... and about 750 cycles = 0.2 tick, taken as none (the INT2 is due at the INT3's tick), when the target is within
 * that many sectors of the head: 16 sectors answered at once, 17 took the full time (forward and back) */
#define PC_CD_SEEK_NEAR_TICKS 0u
#define PC_CD_SEEK_NEAR_SECTORS 16
/* [R] the second response (INT2) of Init after its INT3: 4,100,040 cycles = 1089.5 ticks (Q4). CdInit and CdReset also
 * send Getstat before it and Demute after it, one first response (PC_CD_ACK_TICKS) each: the library call took 4,130,286
 * cycles = 1097.6 ticks, the model's 1093 leave out the library's own CPU time (Q4) */
#define PC_CD_INIT_SECOND_TICKS 1090u
/* [R] ReadN/ReadS: the first sector (INT1) comes this many sector periods after the command's first response, at either
 * speed and whatever the distance of a Setloc (0, 1, 10^5 sectors, both directions): Redux has no seek phase of a length that
 * depends on the distance, and its status byte never shows Seek (Q5) */
#define PC_CD_READ_FIRST_PERIODS 2u
/* ... and, with a Setloc pending, that is the model's implicit seek: psx-spx has the status show Seek until the seek is over,
 * which Redux never does (kept deviation, Q5); the duration is Redux's first-sector delay, the only figure it gives. */
/* [R] after a reposition (a Setloc a read consumes, a SeekP) the second sector comes this many sector periods after the
 * first, whatever the distance; reads resumed from a pause and from the sector the head is at have none (Q5) */
#define PC_CD_REPOSITION_PERIODS 30u

/* [R] a CdSync(1) that finds the drive busy returns 0 after 330 cycles = 0.09 tick, one model tick is the smallest step the
 * clock has: the call advances the model by this many ticks (so the spin loop around it ends sooner than on the PS1 in
 * wall time, not in model time per poll). A call that succeeds does not advance it. (CdControl no longer returns 0: Q6) */
#define PC_CD_POLL_TICKS 1u
/* [A] that many busy polls in a row, with no command completing, is a hang: loud failure (1,000,000 ticks is 111 s of
 * model time, far above the slowest command) */
#define PC_CD_POLL_LIMIT 1000000u
/* [A] callbacks nested deeper than this (a callback whose library call delivers a callback, which does the same...) are a loud
 * failure, not a stack overflow; the game's own never nest more than two (a ready callback's Pause, the sync callback of a
 * command that ends with its first response, Q12) */
#define PC_CD_NEST_LIMIT 16u
/* [A] CdSync(0), CdControl and CdControlB give up (loud failure) when the model has moved this many ticks without the awaited
 * response (30 s of model time) */
#define PC_CD_WAIT_LIMIT_TICKS (30u * PC_CD_TICKS_PER_SECOND)

/* [P] the Setmode value after Init: psx-spx, "Init - Command 0Ah": "Sets mode=20h" (the whole-sector view; the game sets its
 * own right after CdInit) */
#define PC_CD_MODE_AFTER_INIT 0x20u
/* [P] INT5 error code for a Setloc with an invalid parameter: psx-spx lists 10h "invalid argument". Redux answers an invalid
 * Setloc (bad BCD, seconds 60, frames 75) with a plain INT3 (Q7); psx-spx is definite, so the model keeps the INT5. */
#define PC_CD_ERR_INVALID_ARG 0x10u

#endif /* PC_CD_MODEL_H */
