#ifndef PC_GAME_SPU_SNAP_H
#define PC_GAME_SPU_SNAP_H
/* pc_game --spu-snaps LIST DIR (D9 S20; docs/sound-d9-reverb.md, "Work area: native against R3"). At the sequencer tick of each
 * listed vblank (pc_clock_vblanks(); the frames up to it rendered, its key writes not yet made) the reverb work area, sound RAM
 * from the work area's start to 7FFFFh, goes to DIR/spuram-V.bin, and one line to DIR/snaps.txt:
 *   snap V base=0x.. cur=0x.. frame=N vlout=0x.. vrout=0x.. eon=0x.. spucnt=0x.. mbase=0x..
 * (cur: the buffer address; frame: the unit's 44,100 Hz frames since reset, even = the next one computes the left side). It only
 * reads: the sound, the clock and the game are unchanged. DIR must exist under build/ (the output confinement, outpath.h); a
 * failed write stops the snapshots with one message, not the run (the rule of --audio-wav); at exit one line gives the count. A
 * listed vblank the run never ticks writes nothing; the comparison tool (tools/pc/reverb_area.py) reports it. Needs a sink
 * (--audio-wav or a window's device): no sink, no ticks, and the option is refused. */
#include <stddef.h>

#define PC_SPU_SNAP_MAX 512

/* "A,B-C,..." of vblank numbers; 0, or -1 with a message. Repeatable (the lists add up). */
int pc_spu_snap_parse(const char *list, char *err, size_t err_size);
/* The output directory, confined under <root>/build; 0, or -1 with a message. */
int pc_spu_snap_dir(const char *root, const char *dir, char *err, size_t err_size);
/* Install the tick observer when a list was given (truncates DIR/snaps.txt); 0, or -1 with a message. */
int pc_spu_snap_install(char *err, size_t err_size);
/* The count written and whether a write failed (1). */
int pc_spu_snap_written(void);
int pc_spu_snap_failed(void);
/* 1 when a list was given. */
int pc_spu_snap_wanted(void);

#endif
