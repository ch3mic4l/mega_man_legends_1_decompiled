#ifndef PC_RAMHASH_H
#define PC_RAMHASH_H

#include "common.h"
#include "outpath.h"

#include <stddef.h>

/* The PC side of the boot-rung RAM comparison (docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM comparison" and docs/pc-port/pc-game-start-up.md, "pc_game start-up"): 512 FNV-1a hashes
 * of the 4 KiB pages of ps1ram at each checkpoint, written as the schema-1 JSON tools/pc/redux_ramhash.py writes for Redux, which
 * tools/pc/ramhash_compare.py reads. The hash is the one the Redux probe computes (redux/ramhash_fnv.lua), per 32-bit little-endian
 * word w of the page: h = ((h ^ w) * 0x01000193) mod 2^32 from 0x811C9DC5. Hashes, addresses and counts only: the RAM never leaves
 * the process. */

#define PC_RAMHASH_PAGE_SIZE 4096u
#define PC_RAMHASH_PAGES 512u
/* the finer unit of the line mode: 64 bytes (16 words), 64 lines per page */
#define PC_RAMHASH_LINE_SIZE 64u
#define PC_RAMHASH_LINES (PC_RAMHASH_PAGE_SIZE / PC_RAMHASH_LINE_SIZE)
/* The word masks (tools/pc/ramhash_mask.py, docs/pc-port/word-masks.md "Word masks"): before the page and line hashes of a checkpoint are made, the
 * words the mask file lists are ANDed with their `keep` bits in a scratch copy of ps1ram (ps1ram itself is never written); the Redux probe
 * does the same on its side from the same file. */
#define PC_RAMHASH_MASK_MAX_RUNS 100000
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
/* the same hash over one 64-byte line, and over every line of ps1ram (page p, line l at out[p * PC_RAMHASH_LINES + l]) */
u32 pc_ramhash_line(const u8 *line);
void pc_ramhash_ram_lines(u32 out[PC_RAMHASH_PAGES * PC_RAMHASH_LINES]);

typedef struct PcRamhash PcRamhash;

/* The names the writers of one run will rename a file over, worked out without creating, opening, truncating or removing anything (the
 * resolver pc_ramhash_open uses): the result file, then, when `lines_file` is not NULL, the lines file, each in both spellings (outpath.h's
 * PcOutName). The temporary files are uniquely named at each write (outpath.h) and have no name to avoid. `names` has room for
 * PC_RAMHASH_NAMES; *n is how many were written (1 or 2). pc_game passes them to the frame-dump check (src/pc/game/frontend.h) before
 * either side opens anything, so a dump can never be one of them. 0, or -1 with the message pc_ramhash_open would give for the same file. */
#define PC_RAMHASH_NAMES 2
int pc_ramhash_names(const char *root, const char *file, const char *lines_file, PcOutName *names, int *n, char *err, size_t err_size);

/* Opens the result `file` (a relative one is relative to the repository `root`, an absolute one is taken as it is) for writing:
 * its directory must exist and lie under <root>/build, plain directories all the way (src/pc/runtime/outpath.c), and the file itself
 * must not be a symbolic link, a directory or a hard-linked file, the name must fit the file system and not start with outpath.h's
 * temporary prefix, and a temporary file is created and removed again in its directory, so that an output that cannot be written is
 * this call's failure (a setup error for the caller), not checkpoint 0's. Nothing is made at FILE.tmp: an existing file of that name is
 * not looked at, let alone truncated, linked through or removed. No checkpoint is written yet. `max_checkpoints` N > 0 stops after
 * checkpoint N (0..N); 0 stops `margin` checkpoints after the first Cd_request_finish whose window word is the title's (the Redux side's
 * rule). `lines_file` (NULL: none) is a second result, the 64-byte-line hashes of every page at every checkpoint (same confinement and
 * checks as the result file; rewritten whole at each checkpoint like it: schema-1 JSON of kind "lines"). The two results must not be the
 * same file (as written or behind the directory's real path): both names are compared before any file is created, and a collision is
 * this call's failure with every existing file left as it was. `exe_sha1` is recorded (the EXE the image came from). NULL with a message in err on failure. */
PcRamhash *pc_ramhash_open(const char *root, const char *file, const char *lines_file, int max_checkpoints, int margin,
                           const char *exe_sha1, char *err, size_t err_size);

/* Takes checkpoint number n (0 for the first call, then 1, 2, ...) of the ps1ram as it is now with the given virtual-clock frame,
 * window word and Game_stage, and rewrites the whole file: a uniquely named temporary file next to it (outpath.h), flushed and fsync'd,
 * then renamed over it, so the file on disk is always a complete valid JSON document (a run that aborts later leaves the checkpoints it reached; `complete` in the file says
 * whether the stop rule was met). 0, or -1 with a message. A run that exceeds PC_RAMHASH_MAX_CHECKPOINTS is a failure. */
int pc_ramhash_checkpoint(PcRamhash *r, PcRamhashKind kind, u32 frame, u32 window, int stage, char *err, size_t err_size);

/* Reads the mask file `path` (the format of tools/pc/ramhash_mask.py's docstring: `rammask 1`, the SHA-1 of the run lines, the counts, the
 * `run 0x<addr> <nwords> 0x<keep> <*|0x<window>> <0|1>` lines, `end`) and applies it to every later checkpoint. The file is refused (-1, with
 * a message, the run not started) when it is not a regular file, a header or run line is malformed, a run leaves the RAM or is misaligned or
 * overlaps another, the counts do not match, or the SHA-1 of the run lines is not the one in the header. Call it after pc_ramhash_open and
 * before the first checkpoint. A run `when` a window word applies only at the checkpoints whose own window word is that value. A guarded run
 * (loader-leftover) counts as a violation every masked word with a masked bit set (the PC never ran the program that left them): the count is
 * written per checkpoint ("guard_violations"), as is the number of words masked ("masked"). */
int pc_ramhash_set_mask(PcRamhash *r, const char *path, char *err, size_t err_size);
/* Reads the ownership record `path` (tools/pc/ramhash_mask.py `owned_text`: `ramowned 1`, the mask's SHA-1 -- which must be the mask in use --,
 * the SHA-1 of the cp lines, `cp <n> <-|0x<addr>:<nwords>,...>` per Redux checkpoint, `end`; the same refusals as the mask file, and the
 * runs sorted, merged, word-aligned, in RAM) after pc_ramhash_set_mask and before the first checkpoint. At checkpoint n the guarded words
 * of run n are compared as they are (Redux's probe saw a load write them since checkpoint 0: they are no longer leftover); the number is
 * written per checkpoint ("owned_words"), the file's SHA-1 as the result's "owned". A mask with a guarded run needs the record: the first
 * checkpoint is refused without it, and so is a checkpoint the record has no line for. */
int pc_ramhash_set_owned(PcRamhash *r, const char *path, char *err, size_t err_size);
const char *pc_ramhash_owned_sha1(const PcRamhash *r);      /* NULL = no record */
u32 pc_ramhash_checkpoint_owned(const PcRamhash *r, int n);  /* the words checkpoint n left unmasked because a load owns them */
/* the SHA-1 of the run lines of the mask in use, or NULL when there is none; the words it lists */
const char *pc_ramhash_mask_sha1(const PcRamhash *r);
u32 pc_ramhash_mask_words(const PcRamhash *r);
/* the checkpoint's masked-word and guard-violation counts (0 for a checkpoint that does not exist) */
u32 pc_ramhash_checkpoint_masked(const PcRamhash *r, int n);
u32 pc_ramhash_checkpoint_violations(const PcRamhash *r, int n);

int pc_ramhash_count(const PcRamhash *r);        /* checkpoints taken */
int pc_ramhash_done(const PcRamhash *r);         /* the stop rule is met */
const char *pc_ramhash_path(const PcRamhash *r); /* the result file */
void pc_ramhash_close(PcRamhash *r);

/* The text of the hash definition, the one line both sides carry (tools/pc/redux_ramhash.py's HASH_DEFINITION) */
extern const char pc_ramhash_definition[];
/* and the lines file's (the same hash over 64-byte lines) */
extern const char pc_ramhash_lines_definition[];

#endif /* PC_RAMHASH_H */
