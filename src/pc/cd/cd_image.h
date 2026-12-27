#ifndef PC_CD_IMAGE_H
#define PC_CD_IMAGE_H

#include "common.h"

#include <stddef.h>

/* The disc image reader: CHD, or a CUE sheet and the BIN files it names; raw 2352-byte sectors read by LBA
 * (docs/pc-port.md, "CD layer"). Sources: psx-spx, "CDROM File Formats" (CUE/BIN) and "CDROM Sector Encoding"
 * (the sector formats and the MSF/LBA relation). */

#define PC_CD_SECTOR_SIZE 2352    /* a raw MODE2/2352 sector: sync 12, header 4, subheader 8, user data and EDC/ECC */
#define PC_CD_PREGAP 150          /* absolute MSF 00:02:00 is LBA 0 */
#define PC_CD_OPEN_ERR_SIZE 640   /* reason and a full 511-byte FILE name */
#define PC_CD_ERR_SIZE 160        /* a good size for the `err` buffers below */

/* Offsets inside a raw sector (psx-spx, "CDROM Sector Encoding"): the header's MM SS FF (BCD, absolute time) and
 * mode, then the subheader file, channel, submode and coding, then 2048 bytes of Form 1 user data at +24. */
#define PC_CD_OFF_HEADER 12
#define PC_CD_OFF_SUBHEADER 16
#define PC_CD_OFF_DATA 24

typedef struct PcCdImage PcCdImage;

/* File offsets in raw sectors. INDEX 00, if present, begins the stored audio pause. */
#define PC_CD_MAX_TRACKS 99
typedef struct {
    u32 file, start, index_one, pregap, postgap;
} PcCueTrack;

typedef struct {
    char file[PC_CD_MAX_TRACKS][512];
    PcCueTrack track[PC_CD_MAX_TRACKS];
    u32 files, tracks;
} PcCdCue;

/* Parses the text of a CUE sheet. 0 on success; -1 with a message ("cue line N: ...") in err. */
int pc_cd_cue_parse(const char *text, PcCdCue *out, char *err, size_t err_size);

/* Opens a CHD (identified by its magic or .chd suffix), or a CUE sheet and its BIN files (read-only;
 * a relative FILE name is relative to the cue's directory). The BIN
 * must hold a whole number of sectors. NULL with a message in err on any failure. */
PcCdImage *pc_cd_image_open(const char *cue_path, char *err, size_t err_size);
int pc_cd_image_check_us_data(const PcCdImage *image, char *err, size_t size);
void pc_cd_image_close(PcCdImage *image);
u32 pc_cd_image_sector_count(const PcCdImage *image);

/* Track extents exclude CHD's four-frame storage padding. CUE and CHD share the same logical coordinates. */
u32 pc_cd_image_track_count(const PcCdImage *image);
int pc_cd_image_track(const PcCdImage *image, u32 track, u32 *start, u32 *frames);

/* Reads the sector at `lba` (a negative one is in the pregap, which the image does not hold) into out[2352]. 0 on
 * success; -1 with a message when `lba` is outside [0, sector count) or the read fails. Never silent. */
int pc_cd_image_read(PcCdImage *image, s32 lba, u8 *out, char *err, size_t err_size);

/* BCD and MSF. LBA = (MM * 60 + SS) * 75 + FF - 150 (psx-spx). */
int pc_cd_bcd_valid(u8 b);                  /* both nibbles 0..9 */
u8 pc_cd_to_bcd(u32 n);                     /* n <= 99 */
s32 pc_cd_from_bcd(u8 b);                   /* no validity check: high nibble * 10 + low nibble */
s32 pc_cd_msf_to_lba(u8 mm, u8 ss, u8 ff);  /* binary values */
int pc_cd_lba_to_msf(s32 lba, u8 *mm, u8 *ss, u8 *ff);   /* 0, or -1 when lba + 150 is outside 00:00:00..99:59:74 */

#endif /* PC_CD_IMAGE_H */
