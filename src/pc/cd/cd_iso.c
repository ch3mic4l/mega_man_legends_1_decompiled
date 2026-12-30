/* The HLE read and the ISO 9660 walk (docs/pc-port/cd-layer.md, "CD layer"). The read pattern is the one of
 * src/main/cd_loader.c (Cd_ready_cb_ring and its callers); the directory structures are ECMA-119's (8.4 the
 * primary volume descriptor, 9.1 the directory record). */
#include "cd_iso.h"

#include "cd_drive.h"
#include "cd_model.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define RING_SLOTS 10
#define MAX_DIR_BYTES (1u << 20)

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static struct {
    u8 data[RING_SLOTS][PC_CD_ISO_SECTOR];
    u8 full[RING_SLOTS];
    u32 write_idx;
    s32 expect_lba;
    u32 arrived;
    int error;    /* 0 none, 1 overrun, 2 position mismatch, 3 not INT1 */
    s32 bad_pos;
} ring;

/* the ready callback, as Cd_ready_cb_ring: INT1, header and subheader (3 words), position check, the 0x800 data bytes */
static void ready_cb(u8 intr, u8 *result) {
    u8 head[12];
    s32 pos;

    (void)result;
    if (intr != PC_CD_INT_DATA_READY) {
        ring.error = 3;
        return;
    }
    if (ring.full[ring.write_idx] != 0) {
        ring.error = 1;
        return;
    }
    CdGetSector(head, 3);
    pos = CdPosToInt(head);
    if (pos != ring.expect_lba) {
        ring.error = 2;
        ring.bad_pos = pos;
        return;
    }
    ring.expect_lba = pos + 1;
    CdGetSector(ring.data[ring.write_idx], 0x200);
    ring.full[ring.write_idx] = 1;
    ring.write_idx = (ring.write_idx + 1) % RING_SLOTS;
    ring.arrived++;
}

/* waits for the command in flight and issues `cmd` (the game's Cd_control_retry) */
static void control_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

static void control_b_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

int pc_cd_hle_read(s32 lba, u32 sectors, u8 *dst, char *err, size_t err_size) {
    u8 mode = PC_CD_MODE_DOUBLE_SPEED | PC_CD_MODE_WHOLE_SECTOR;
    u8 pos[4];
    u8 result[8];
    u32 taken = 0, rd = 0;
    u32 steps = 0, max_steps;
    int rc = 0;

    memset(&ring, 0, sizeof(ring));
    ring.expect_lba = lba;
    control_b_retry(PC_CD_CMD_SETMODE, &mode, result);
    CdSyncCallback(NULL);
    CdReadyCallback(ready_cb);
    CdIntToPos(lba, pos);
    control_b_retry(PC_CD_CMD_SETLOC, pos, result);
    control_b_retry(PC_CD_CMD_READS, NULL, result);
    max_steps = sectors * 8 + 4000;    /* a sector is two steps at double speed: a generous bound */
    while (taken < sectors && ring.error == 0) {
        if (++steps > max_steps) {
            set_err(err, err_size, "reading %u sectors at %d: only %u arrived in %u steps", (unsigned)sectors, (int)lba,
                    (unsigned)taken, (unsigned)steps);
            rc = -1;
            break;
        }
        pc_cd_advance(PC_CD_SECTOR_TICKS_2X / 2);
        while (ring.full[rd] != 0 && taken < sectors) {
            memcpy(dst + (size_t)taken * PC_CD_ISO_SECTOR, ring.data[rd], PC_CD_ISO_SECTOR);
            ring.full[rd] = 0;
            rd = (rd + 1) % RING_SLOTS;
            taken++;
        }
    }
    CdReadyCallback(NULL);
    control_retry(PC_CD_CMD_PAUSE, NULL, result);
    CdSync(0, result);
    if (rc == 0 && ring.error != 0) {
        if (ring.error == 2) {
            set_err(err, err_size, "sector header says position %d, expected %d", (int)ring.bad_pos, (int)ring.expect_lba);
        } else {
            set_err(err, err_size, "ready callback error %d (1 ring overrun, 3 not INT1)", ring.error);
        }
        rc = -1;
    }
    return rc;
}

/* the little-endian half of an ECMA-119 both-byte-order field */
static u32 le32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

/* name equal to the file identifier of a directory record: no case, an optional ";version" ignored */
static int name_matches(const u8 *id, u32 id_len, const char *name) {
    size_t n = strlen(name);
    u32 len = id_len;
    u32 i;

    for (i = 0; i < id_len; i++) {
        if (id[i] == ';') {
            len = i;
            break;
        }
    }
    return len == n && strncasecmp((const char *)id, name, n) == 0;
}

/* The span [lba, lba + sectors) of the attached image is inside it and readable, sector by sector, before the HLE reads it: a short or
 * damaged image, or an extent past its end, is a message here (a start-up error for the caller), not the drive model's loud stop on a
 * sector it cannot deliver. The reads are of the image file only; the drive model is not touched. */
static int image_span(PcCdImage *image, const char *what, s32 lba, u32 sectors, u8 *dst, char *err, size_t err_size) {
    u8 raw[PC_CD_SECTOR_SIZE];
    char why[PC_CD_ERR_SIZE];
    u32 i;

    if (image == NULL) {
        set_err(err, err_size, "no disc image is open");
        return -1;
    }
    if (lba < 0 || sectors > pc_cd_image_sector_count(image) || (u32)lba > pc_cd_image_sector_count(image) - sectors) {
        set_err(err, err_size, "%s: sectors %d..%lld lie outside the image (%u sectors)", what, (int)lba, (long long)lba + sectors - 1,
                (unsigned)pc_cd_image_sector_count(image));
        return -1;
    }
    for (i = 0; i < sectors; i++) {
        if (pc_cd_image_read(image, lba + (s32)i, raw, why, sizeof(why)) != 0) {
            set_err(err, err_size, "%s: %s", what, why);
            return PC_CD_ISO_IO_ERROR;
        }
        if (dst != NULL) {
            u8 mm, ss, ff;
            const u8 *header = raw + PC_CD_OFF_HEADER;

            if (pc_cd_lba_to_msf(lba + (s32)i, &mm, &ss, &ff) != 0 ||
                header[0] != pc_cd_to_bcd(mm) || header[1] != pc_cd_to_bcd(ss) || header[2] != pc_cd_to_bcd(ff) ||
                header[3] != 2 || (raw[PC_CD_OFF_SUBHEADER + 2] & 0x20) != 0) {
                set_err(err, err_size, "%s: sector %d is not the expected Mode 2 Form 1 sector", what, lba + (s32)i);
                return -1;
            }
            memcpy(dst + (size_t)i * PC_CD_ISO_SECTOR, raw + PC_CD_OFF_DATA, PC_CD_ISO_SECTOR);
        }
    }
    return 0;
}

/* A supplied image is read directly, without changing the live drive. The boot path still goes through the HLE. */
static int read_span(PcCdImage *image, const char *what, s32 lba, u32 sectors, u8 *dst, char *err, size_t err_size) {
    if (image != NULL) return image_span(image, what, lba, sectors, dst, err, err_size);
    if (image_span(pc_cd_image(), what, lba, sectors, NULL, err, err_size) != 0) return -1;
    return pc_cd_hle_read(lba, sectors, dst, err, err_size);
}

static int find_file(PcCdImage *image, const char *name, PcCdIsoFile *out, char *err, size_t err_size) {
    u8 pvd[PC_CD_ISO_SECTOR];
    u8 *dir;
    u32 dir_lba, dir_size, off = 0;
    int rc = read_span(image, "the primary volume descriptor", 16, 1, pvd, err, err_size);
    if (rc != 0) return rc;
    /* ECMA-119 8.4: type 1, "CD001", version 1; the root directory record is at +156 (9.1: extent at +2, length at +10) */
    if (pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0 || pvd[6] != 1) {
        set_err(err, err_size, "sector 16 is not an ISO 9660 primary volume descriptor");
        return -1;
    }
    dir_lba = (u32)le32(pvd + 156 + 2);
    dir_size = le32(pvd + 156 + 10);
    if (dir_size == 0 || dir_size > MAX_DIR_BYTES || dir_lba >= 0x7FFFFFFFu) {
        set_err(err, err_size, "the root directory (extent %u, %u bytes) is not plausible", (unsigned)dir_lba,
                (unsigned)dir_size);
        return -1;
    }
    dir_size = (dir_size + PC_CD_ISO_SECTOR - 1) / PC_CD_ISO_SECTOR * PC_CD_ISO_SECTOR;
    dir = malloc(dir_size);
    if (dir == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    rc = read_span(image, "the root directory", (s32)dir_lba, dir_size / PC_CD_ISO_SECTOR, dir, err, err_size);
    if (rc != 0) {
        free(dir);
        return rc;
    }
    rc = -1;
    while (off < dir_size) {
        u32 len = dir[off];

        if (len == 0) {    /* records do not cross a sector: the rest of it is padding */
            off = (off / PC_CD_ISO_SECTOR + 1) * PC_CD_ISO_SECTOR;
            continue;
        }
        if (len < 34 || off + len > dir_size || 33u + dir[off + 32] > len) {
            set_err(err, err_size, "malformed directory record at +%u", (unsigned)off);
            break;
        }
        if (name_matches(dir + off + 33, dir[off + 32], name) && (dir[off + 25] & 2) == 0) {
            out->lba = (s32)le32(dir + off + 2);
            out->size = le32(dir + off + 10);
            rc = 0;
            break;
        }
        off += len;
    }
    if (rc != 0 && off >= dir_size) {
        set_err(err, err_size, "\"%s\" is not in the root directory", name);
    }
    free(dir);
    return rc;
}

int pc_cd_iso_find(const char *name, PcCdIsoFile *out, char *err, size_t err_size) {
    return find_file(NULL, name, out, err, err_size);
}

int pc_cd_iso_read_image_file(PcCdImage *image, const char *name, u32 min_size, u32 max_size, PcCdIsoFile *file, u8 **data,
                              char *err, size_t err_size) {
    u32 sectors;
    u8 *buf;

    int rc = find_file(image, name, file, err, err_size);
    if (rc != 0) return rc;
    if (file->size < min_size || file->size > max_size) {
        set_err(err, err_size, "%s: implausible size %u (expected %u to %u)", name, (unsigned)file->size, (unsigned)min_size,
                (unsigned)max_size);
        return -1;
    }
    sectors = (file->size + PC_CD_ISO_SECTOR - 1) / PC_CD_ISO_SECTOR;
    buf = malloc((size_t)(sectors + 1) * PC_CD_ISO_SECTOR);
    if (buf == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    rc = read_span(image, name, file->lba, sectors, buf, err, err_size);
    if (rc != 0) {
        free(buf);
        return rc;
    }
    *data = buf;
    return 0;
}

int pc_cd_iso_read_file(const char *name, u32 min_size, u32 max_size, PcCdIsoFile *file, u8 **data, char *err, size_t err_size) {
    return pc_cd_iso_read_image_file(NULL, name, min_size, max_size, file, data, err, err_size) == 0 ? 0 : -1;
}
