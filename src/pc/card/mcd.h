#ifndef PC_CARD_MCD_H
#define PC_CARD_MCD_H

/* The memory-card image core (M7 task 19, T2; docs/pc-card.md, "Memory card", "T2: image core").
 *
 * One raw card image is 131,072 bytes: 16 blocks of 8,192 bytes = 1,024 frames of 128 bytes (psx-spx, "Memory Card Data Format"). Block 0
 * holds the header frame (0), the 15 directory frames (1-15, one per data block), the broken-sector list (16-35), the replacement frames
 * (36-55), the unused frames (56-62) and the write-test frame (63); blocks 1-15 hold the files. A sector number is `64 * block + frame`
 * (so the file block `b` frame `f` is the image bytes `b * 8192 + f * 128`).
 *
 * Pure C, native types, no host I/O (that is T4), no events and no timing (that is T3): every function works on a caller's buffer of
 * exactly MCD_SIZE bytes (`mcd_size_ok` is the host's size test) and returns a result code that the T3 operation model maps to the BIOS
 * returns. Where the measurements of docs/pc-card.md ("Measured record, T1") and psx-spx disagree with the design note, the measurement
 * is what is implemented; the deviations and the choices psx-spx and the captures leave open are listed in docs/pc-card.md, "T2: image
 * core". Game-specific slot helpers are declared separately in card20.h. */

#include <stddef.h>
#include <stdint.h>

#define MCD_SIZE 131072u
#define MCD_FRAME 128u
#define MCD_BLOCK 8192u
#define MCD_FRAMES 1024u
#define MCD_DATA_BLOCKS 15u           /* blocks 1..15 */
#define MCD_NAME_MAX 20u              /* characters of a file name (the directory frame has room for 20 plus the NUL) */
#define MCD_PAT_MAX 32u               /* characters of a search pattern a search accepts */
#define MCD_DIRENTRY_SIZE 0x28u       /* the BIOS's DIRENTRY: the bytes this core touches lie below this */

/* the directory frames' block allocation states (psx-spx) */
#define MCD_ST_FIRST 0x51u
#define MCD_ST_MIDDLE 0x52u
#define MCD_ST_LAST 0x53u
#define MCD_ST_FREE 0xA0u             /* free, freshly formatted; 0xA1..0xA3 free, deleted */

/* the result codes */
typedef enum {
    MCD_OK = 0,
    MCD_E_NOMORE,         /* no (further) match of a directory search; not a failure of the card */
    MCD_E_UNFORMATTED,    /* frame 0 does not start with "MC" */
    MCD_E_NOTFOUND,       /* no file of that name (an entry with a bad sum is not listed) */
    MCD_E_EXISTS,         /* create: the name is taken */
    MCD_E_FULL,           /* create: fewer free blocks than asked for */
    MCD_E_NAME,           /* a name that is empty, longer than MCD_NAME_MAX or has no terminator */
    MCD_E_ARG,            /* a sector number or a block count out of range, a block that is not 1..15, a NULL pointer */
    MCD_E_PASTEND,        /* read/write: the access starts at or after the end of the file */
    MCD_E_OVERRUN,        /* read/write: the access starts inside the file and runs past its end: refused, nothing transferred (a
                             documented deviation: the original runs on into other blocks and can destroy the directory) */
    MCD_E_CHAIN           /* the file's directory chain is malformed (not a first block, a bad sum or state, a loop, a pointer off the card) */
} McdResult;

/* A directory entry as the search functions return it. `name` is NUL-terminated. `block` is the first block (1..15). */
typedef struct {
    char name[MCD_NAME_MAX + 1];
    uint32_t size;
    uint32_t block;
} McdEntry;

/* A directory search in progress: the pattern and the next directory frame to look at (1..16). */
typedef struct {
    char pattern[MCD_PAT_MAX + 1];
    uint32_t next;
} McdIter;

/* 1 if `size` is the size of a card image */
int mcd_size_ok(size_t size);

/* XOR of the first `n` bytes (the checksum of a frame is `mcd_xor(frame, 127)`) */
uint8_t mcd_xor(const uint8_t *p, size_t n);

/* 1 if frame 0 starts with "MC" (the sum is not checked, as the measured BIOS does not) */
int mcd_formatted(const uint8_t *img);

/* 1 if the directory frame `k` (1..15) has the right sum */
int mcd_dir_frame_ok(const uint8_t *img, uint32_t k);

/* `format`: writes frames 0..35 (header, 15 free directory frames, 20 empty broken-sector frames) and nothing else: frames 36-63 and the
 * data blocks stay as they were. */
void mcd_format(uint8_t *img);

/* A card as a fresh emulator file is (and what the host creates for a missing card file): all zero, formatted, frame 63 equal to frame 0. */
void mcd_make_fresh(uint8_t *img);

/* the number of blocks `create` may use: a directory frame is free if its state is 0xA0..0xA3 or its sum is wrong */
uint32_t mcd_free_blocks(const uint8_t *img);

/* `*out` = the first listed file whose name is `name` exactly (a listed file: the first frame of a file, state 0x51, right sum) */
McdResult mcd_find(const uint8_t *img, const char *name, McdEntry *out);

/* `firstfile`/`nextfile`: the listed files in directory order whose name matches `pattern` (`*` ignores everything after it, `?` one
 * character, or the name's terminator, after which the rest of the pattern is ignored (psx-spx); a pattern longer than MCD_PAT_MAX is MCD_E_NAME). MCD_E_NOMORE at the end; `out` is written only on MCD_OK; `mcd_next` on
 * an iterator `mcd_first` did not start (or that ended) is MCD_E_NOMORE. */
McdResult mcd_first(const uint8_t *img, const char *pattern, McdIter *it, McdEntry *out);
McdResult mcd_next(const uint8_t *img, McdIter *it, McdEntry *out);

/* 1 if `name` matches `pattern` */
int mcd_match(const char *pattern, const char *name);

/* the DIRENTRY the BIOS fills: name (20 bytes, zero padded) at +0, attribute 0x50 at +0x14, size at +0x18, first sector (64 * block) at
 * +0x20; +0x1C and +0x24 are not written. `dst` has room for MCD_DIRENTRY_SIZE bytes. */
void mcd_direntry(uint8_t *dst, const McdEntry *e);

/* `create`: a file of `blocks` blocks (1..15) on the lowest free blocks, chained in ascending order, the data blocks untouched. */
McdResult mcd_create(uint8_t *img, const char *name, uint32_t blocks, uint32_t *first_block);

/* the blocks of the file whose first block is `first_block`, in chain order; `*n` their number */
McdResult mcd_chain(const uint8_t *img, uint32_t first_block, uint8_t blocks[MCD_DATA_BLOCKS], uint32_t *n);

/* `read`/`write` of `len` bytes at byte position `pos` of the file starting at block `first_block`, in chain order, directory untouched.
 * The end of a file is the smaller of its size and its chain's length. A zero `len` inside the file is MCD_OK. */
McdResult mcd_file_read(const uint8_t *img, uint32_t first_block, uint32_t pos, uint8_t *dst, uint32_t len);
McdResult mcd_file_write(uint8_t *img, uint32_t first_block, uint32_t pos, const uint8_t *src, uint32_t len);

/* the raw sector access of `_card_write` and the reads of `_card_load`: one 128-byte sector, no checksum recomputed */
McdResult mcd_sector_read(const uint8_t *img, uint32_t sector, uint8_t dst[MCD_FRAME]);
McdResult mcd_sector_write(uint8_t *img, uint32_t sector, const uint8_t src[MCD_FRAME]);

#endif /* PC_CARD_MCD_H */
