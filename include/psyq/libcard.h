#ifndef PSYQ_LIBCARD_H
#define PSYQ_LIBCARD_H

#include "common.h"
#include "ps1ptr.h"

/* The memory-card BIOS calls beyond the three set-up calls of libapi.h (InitCARD, StartCARD, _bu_init): the asynchronous card calls (A0 calls
 * 0xAB..., B0 0x4E/0x50; psx-spx, "BIOS Memory Card Functions") and the BIOS file calls on "bu00:"/"bu10:" (B0 0x32..0x36, 0x41..0x43;
 * "BIOS File Functions"). Written for this project from observed usage (docs/legal.md); only what the game calls is declared. `chan` is
 * the slot << 4. The PC build's HLE is src/pc/psyq/libcard.c (docs/pc-port.md, "Memory card", "T3: operation model and HLE").
 *
 * `open`, `read`, `write` and `close` are names the host libc exports, so under VERSION_PC the game's calls are the native names
 * psyq_open ... (the `rand` pattern of include/psyq/libc.h): no host function can answer them, and tools/pc/closure.py knows the four as the
 * library functions' aliases. The PS1 build keeps the names. */

#ifdef VERSION_PC
#define open psyq_open
#define read psyq_read
#define write psyq_write
#define close psyq_close
#endif

/* the BIOS's DIRENTRY (psx-spx, "BIOS File Functions"): what firstfile/nextfile fill. The game reads the size (+0x18) and compares the
 * returned pointer with its buffer; `next` is a PS1 pointer the BIOS keeps ("not used?"), a u32 here (C1). */
typedef struct DIRENTRY {
    char name[20];       /* +0x00 */
    u32 attr;            /* +0x14: 0x50 for a card file */
    s32 size;            /* +0x18: bytes */
    u32 next;            /* +0x1C: not written by the card BIOS */
    u32 head;            /* +0x20: the first sector (64 * block) */
    u32 system;          /* +0x24: not written */
} DIRENTRY;
PS1_LAYOUT(DIRENTRY, 0x28);

s32 _card_info(s32 chan);
s32 _card_load(s32 chan);
s32 _card_clear(s32 chan);
s32 _card_write(s32 chan, s32 sector, void *buf);
void _new_card(void);

s32 open(const char *name, u32 flags);
s32 read(s32 fd, void *buf, s32 n);
s32 write(s32 fd, void *buf, s32 n);
s32 close(s32 fd);
s32 format(const char *dev);
DIRENTRY *firstfile(const char *pattern, DIRENTRY *entry);
DIRENTRY *nextfile(DIRENTRY *entry);

#endif /* PSYQ_LIBCARD_H */
