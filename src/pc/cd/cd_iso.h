#ifndef PC_CD_ISO_H
#define PC_CD_ISO_H

#include "cd_image.h"

/* Reading the disc through the libcd HLE the way the game does, and finding a file through ISO 9660 (docs/pc-port.md,
 * "CD layer"): the exit test's and the self-test's way into the drive model. The directory format is ECMA-119's. */

#define PC_CD_ISO_SECTOR 2048

typedef struct {
    s32 lba;     /* first sector of the file's extent */
    u32 size;    /* its length in bytes */
} PcCdIsoFile;

/* Reads `sectors` Form 1 sectors starting at `lba` into dst (sectors * 2048 bytes), with the calls and the pattern of
 * the game's loader: Setmode 0xA0 (double speed, whole 0x924-byte sectors), Setloc, ReadS, a CdReadyCallback that takes
 * the 12 header bytes with CdGetSector(3 words), checks the position they hold against the expected sector, takes the
 * 0x800 data bytes with CdGetSector(0x200 words) into a 10-slot ring, and then Pause. The caller has run CdInit. The
 * model is moved with pc_cd_advance in half-sector steps. 0, or -1 with a message in err. A drive failure that is loud
 * (ps1_fatal) is not caught here. */
int pc_cd_hle_read(s32 lba, u32 sectors, u8 *dst, char *err, size_t err_size);

/* Finds `name` ("ROCK_NEO.EXE", compared without case and without a ";1" version) in the root directory of the
 * ISO 9660 volume (the Primary Volume Descriptor is at LBA 16), reading through pc_cd_hle_read. 0, or -1 with a message. */
int pc_cd_iso_find(const char *name, PcCdIsoFile *out, char *err, size_t err_size);

#endif /* PC_CD_ISO_H */
