#ifndef PC_RAMHASH_H
#define PC_RAMHASH_H

#include "common.h"

#include <stddef.h>

/* The PC side of the boot-rung RAM comparison (docs/pc-port.md, "Boot-rung RAM comparison" and "pc_game start-up"): 512 FNV-1a hashes
 * of the 4 KiB pages of ps1ram at each checkpoint, written as the schema-1 JSON tools/pc/redux_ramhash.py writes for Redux, which
 * tools/pc/ramhash_compare.py reads. The hash is the one the Redux probe computes (redux/ramhash_fnv.lua), per 32-bit little-endian
 * word w of the page: h = ((h ^ w) * 0x01000193) mod 2^32 from 0x811C9DC5. Hashes, addresses and counts only: the RAM never leaves
 * the process. */

#define PC_RAMHASH_PAGE_SIZE 4096u
#define PC_RAMHASH_PAGES 512u
/* the window word the stop rule watches: the stage overlay window's first word is the loaded chunk's id; 0x14 is the title's */
#define PC_RAMHASH_TITLE_WORD 0x14u
/* a run that never reaches its stop rule is cut here, loudly */
#define PC_RAMHASH_MAX_CHECKPOINTS 1024

typedef enum {
    PC_RAMHASH_MAIN = 0,         /* checkpoint 0: the entry of `main`, before any game function ran */
    PC_RAMHASH_CD_FINISH = 1     /* the entry of Cd_request_finish */
} PcRamhashKind;

/* 32-bit FNV-1a over the little-endian words of `page` (PC_RAMHASH_PAGE_SIZE bytes) */
u32 pc_ramhash_page(const u8 *page);
/* all PC_RAMHASH_PAGES hashes of ps1ram */
void pc_ramhash_ram(u32 out[PC_RAMHASH_PAGES]);

typedef struct PcRamhash PcRamhash;

/* Opens the result `file` (a relative one is relative to the repository `root`, an absolute one is taken as it is) for writing:
 * its directory must exist and lie under <root>/build, plain directories all the way (src/pc/runtime/outpath.c), and the file itself
 * must not be a symbolic link, a directory or a hard-linked file, the name (and the temporary file's, +4) must fit the file system, and the
 * temporary file is created and removed again, so that an output that cannot be written is this call's failure (a setup error for the
 * caller), not checkpoint 0's. No checkpoint is written yet. `max_checkpoints` N > 0 stops after
 * checkpoint N (0..N); 0 stops `margin` checkpoints after the first Cd_request_finish whose window word is the title's (the Redux side's
 * rule). `exe_sha1` is recorded (the EXE the image came from). NULL with a message in err on failure. */
PcRamhash *pc_ramhash_open(const char *root, const char *file, int max_checkpoints, int margin, const char *exe_sha1, char *err,
                           size_t err_size);

/* Takes checkpoint number n (0 for the first call, then 1, 2, ...) of the ps1ram as it is now with the given virtual-clock frame,
 * window word and Game_stage, and rewrites the whole file: a temporary file next to it, flushed, then renamed over it, so the file on
 * disk is always a complete valid JSON document (a run that aborts later leaves the checkpoints it reached; `complete` in the file says
 * whether the stop rule was met). 0, or -1 with a message. A run that exceeds PC_RAMHASH_MAX_CHECKPOINTS is a failure. */
int pc_ramhash_checkpoint(PcRamhash *r, PcRamhashKind kind, u32 frame, u32 window, int stage, char *err, size_t err_size);

int pc_ramhash_count(const PcRamhash *r);        /* checkpoints taken */
int pc_ramhash_done(const PcRamhash *r);         /* the stop rule is met */
const char *pc_ramhash_path(const PcRamhash *r); /* the result file */
void pc_ramhash_close(PcRamhash *r);

/* The text of the hash definition, the one line both sides carry (tools/pc/redux_ramhash.py's HASH_DEFINITION) */
extern const char pc_ramhash_definition[];

#endif /* PC_RAMHASH_H */
