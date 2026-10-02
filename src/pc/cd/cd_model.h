#ifndef PC_CD_MODEL_H
#define PC_CD_MODEL_H

/* The CD drive model's numbers, in one place (docs/pc-port.md, "CD layer").
 *
 * [P] = from psx-spx ("CDROM Controller": the sector rates, the status byte, the command and response tables, the
 *       interrupt numbers).
 * [A] = an assumption: psx-spx does not say, or says it only roughly, and nothing here was measured. Task pccd part 3
 *       measures the original library in PCSX-Redux and replaces these (the list is in the doc).
 *
 * Time unit: one CD tick = 1/9000 s. 9000 is the smallest round number in which both sector periods and both video
 * frame periods are whole: 75 sectors/s = 120 ticks, 150 sectors/s = 60 ticks, one NTSC vsync (1/60 s) = 150 ticks,
 * one PAL vsync (1/50 s) = 180 ticks. The caller of pc_cd_advance() (task 10's virtual clock, the tests) converts. */

#define PC_CD_TICKS_PER_SECOND 9000u

/* [P] a data disc is read at 75 sectors per second, at 150 with Setmode bit 7 */
#define PC_CD_SECTOR_TICKS_1X 120u
#define PC_CD_SECTOR_TICKS_2X 60u

/* [A] the first response (INT3) of a command, from the moment it is issued: about 1.6 ms */
#define PC_CD_ACK_TICKS 14u
/* [A] the second response (INT2) of Pause after its INT3: about 30 ms */
#define PC_CD_PAUSE_SECOND_TICKS 270u
/* [A] the second response (INT2) of SeekP after its INT3: about 100 ms */
#define PC_CD_SEEK_SECOND_TICKS 900u
/* [A] the second response (INT2) of Init after its INT3: about 110 ms */
#define PC_CD_INIT_SECOND_TICKS 1000u
/* [A] ReadN/ReadS: the implicit seek before the first sector when Setloc moved the head, about 50 ms (the status byte
 * shows Seek, not Read, for this long; none when the read starts at the position it is already at) */
#define PC_CD_READ_SEEK_TICKS 450u

/* [A] a call that finds the drive busy (CdControl returning 0, CdSync(1) returning 0) stands for the time a spin
 * loop around it takes: it advances the model by this many ticks before it returns. A call that succeeds does not. */
#define PC_CD_POLL_TICKS 1u
/* [A] that many busy polls in a row, with no command completing, is a hang: loud failure (1,000,000 ticks is 111 s of
 * model time, far above the slowest command) */
#define PC_CD_POLL_LIMIT 1000000u
/* [A] CdSync(0) and CdControlB give up (loud failure) when the model has moved this many ticks without the awaited
 * response (30 s of model time) */
#define PC_CD_WAIT_LIMIT_TICKS (30u * PC_CD_TICKS_PER_SECOND)

/* [P] the Setmode value after Init: psx-spx, "Init - Command 0Ah": "Sets mode=20h" (the whole-sector view; the game sets its
 * own right after CdInit) */
#define PC_CD_MODE_AFTER_INIT 0x20u
/* [A] INT5 error code for a Setloc with an invalid parameter: psx-spx lists 10h "invalid argument" */
#define PC_CD_ERR_INVALID_ARG 0x10u

#endif /* PC_CD_MODEL_H */
