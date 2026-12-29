#ifndef PC_CD_EXE_H
#define PC_CD_EXE_H

#include "cd_iso.h"

/* Loading a PS-X EXE from the disc into ps1ram, the way the PS1's boot does it before the game's own code runs (docs/pc-port/pc-game-start-up.md,
 * "pc_game start-up"; `make pc-cd`'s program and `pc_game` share it). The format is psx-spx's, "PSX EXE Files": the 0x800-byte
 * header (magic "PS-X EXE" at 0, initial PC at +0x10, initial GP at +0x14, text address at +0x18, text size at +0x1C, bss address at
 * +0x28, bss size at +0x2C, initial SP at +0x30) and the text segment at +0x800. */

#define PC_EXE_HEADER_SIZE 0x800

typedef struct {
    u32 pc0, gp0;                 /* the header's initial PC and GP (the PC build has neither: crt0 does not run) */
    u32 text_addr, text_size;     /* where the text segment (text and initialised data) goes, and how long it is */
    u32 bss_addr, bss_size;       /* the header's bss range: 0 when the linker left it out */
    u32 sp;
} PcExeHeader;

typedef struct {
    u32 addr, size;
    const char *source;           /* "header" or "linked" */
} PcExeBss;

/* Checks the header of the file `file` (size bytes): the magic, a non-empty text segment that lies inside the file, a word-aligned
 * text address and a text range inside KSEG0 RAM, and a bss range (when the header has one) inside RAM. 0, or -1 with a message. */
int pc_exe_parse(const u8 *file, u32 size, PcExeHeader *h, char *err, size_t err_size);

/* Which range the bss is. The header's own, when it carries one (a nonzero size); otherwise the linked bounds [linked_start,
 * linked_end) the caller got from the matching build (the game's bss symbols, via syms.ld): the PS1's crt0 clears that range, and
 * the EXE header of this game has none. 0, or -1 with a message (an empty or reversed linked range, a range outside RAM). */
int pc_exe_choose_bss(const PcExeHeader *h, u32 linked_start, u32 linked_end, PcExeBss *out, char *err, size_t err_size);

/* The load: the text segment is copied to its address in ps1ram, then the bss range is cleared (crt0's order: what the file holds
 * in the bss range is overwritten). The ranges were checked by the two functions above. */
void pc_exe_load(const u8 *file, const PcExeHeader *h, const PcExeBss *bss);

/* The image check (docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM comparison": the PC's ps1ram after the load equals the EXE's own bytes): every
 * byte of the text range outside the bss range equals the file's, every byte of the bss range is zero. 0, or -1 and the first
 * differing PS1 address in *bad_addr (not printed with its bytes: addresses only). */
int pc_exe_verify(const u8 *file, const PcExeHeader *h, const PcExeBss *bss, u32 *bad_addr);

typedef struct {
    PcCdIsoFile file;
    PcExeHeader header;
    PcExeBss bss;
    char sha1[41];                /* the file's SHA-1 */
} PcExeLoad;

/* The whole start-up load: CdInit, `name` found through ISO 9660 and read through the HLE (pc_cd_iso_read_file, 0x800 to 4 MiB),
 * its SHA-1 compared with `want_sha1` (40 hex digits, any case; NULL skips the check), the header parsed, the bss chosen, the text
 * loaded and the image verified. The image must be open (pc_cd_open_image). 0 and *out, or -1 with a message in err for everything
 * about the disc and the file (missing, unreadable, another SHA-1, a malformed header: a setup error); a failed image check is a
 * ps1_fatal (the loader itself is wrong). */
int pc_exe_boot_load(const char *name, const char *want_sha1, u32 linked_bss_start, u32 linked_bss_end, PcExeLoad *out, char *err,
                     size_t err_size);

#endif /* PC_CD_EXE_H */
