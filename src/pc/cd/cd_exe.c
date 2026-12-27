/* The PS-X EXE loader shared by `pc_game` and `pc_cdcheck` (docs/pc-port.md, "pc_game start-up"). */
#include "cd_exe.h"
#include "../game/user_config.h"

#include "psyq/libcd.h"

#include "runtime.h"
#include "sha1.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define EXE_MIN_SIZE (PC_EXE_HEADER_SIZE + 4)
#define EXE_MAX_SIZE (4u << 20)
/* config/disc.us.yaml, files.ROCK_NEO.EXE. The released checker works without the source tree. */
#define US_EXE_SHA1 "ffc08fd2b6113e84dc0e75ba63a4feaca0eb1d46"

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static u32 le32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

/* [addr, addr + size) lies in KSEG0 RAM */
static int in_ram(u32 addr, u32 size) {
    return addr - PS1_KSEG0_BASE < PS1_RAM_SIZE && size <= PS1_RAM_SIZE - (addr - PS1_KSEG0_BASE);
}

int pc_exe_parse(const u8 *file, u32 size, PcExeHeader *h, char *err, size_t err_size) {
    if (size < EXE_MIN_SIZE || memcmp(file, "PS-X EXE", 8) != 0) {
        set_err(err, err_size, "not a PS-X EXE (size %u, no \"PS-X EXE\" magic)", (unsigned)size);
        return -1;
    }
    h->pc0 = le32(file + 0x10);
    h->gp0 = le32(file + 0x14);
    h->text_addr = le32(file + 0x18);
    h->text_size = le32(file + 0x1C);
    h->bss_addr = le32(file + 0x28);
    h->bss_size = le32(file + 0x2C);
    h->sp = le32(file + 0x30);
    if (h->text_size == 0 || h->text_size > size - PC_EXE_HEADER_SIZE) {
        set_err(err, err_size, "the text size %u does not fit the file (%u bytes after the header)", (unsigned)h->text_size,
                (unsigned)(size - PC_EXE_HEADER_SIZE));
        return -1;
    }
    if ((h->text_addr & 3) != 0 || !in_ram(h->text_addr, h->text_size)) {
        set_err(err, err_size, "the text segment 0x%08X + 0x%X is not word aligned or not inside RAM", (unsigned)h->text_addr,
                (unsigned)h->text_size);
        return -1;
    }
    if (h->bss_size != 0 && !in_ram(h->bss_addr, h->bss_size)) {
        set_err(err, err_size, "the header's bss range 0x%08X + 0x%X is not inside RAM", (unsigned)h->bss_addr, (unsigned)h->bss_size);
        return -1;
    }
    return 0;
}

int pc_exe_choose_bss(const PcExeHeader *h, u32 linked_start, u32 linked_end, PcExeBss *out, char *err, size_t err_size) {
    if (h->bss_size != 0) {
        out->addr = h->bss_addr;
        out->size = h->bss_size;
        out->source = "header";
        return 0;
    }
    if (linked_end <= linked_start || !in_ram(linked_start, linked_end - linked_start)) {
        set_err(err, err_size, "the header has no bss range and the linked bounds 0x%08X..0x%08X are empty or outside RAM",
                (unsigned)linked_start, (unsigned)linked_end);
        return -1;
    }
    out->addr = linked_start;
    out->size = linked_end - linked_start;
    out->source = "linked";
    return 0;
}

void pc_exe_load(const u8 *file, const PcExeHeader *h, const PcExeBss *bss) {
    memcpy(ps1_to_host(h->text_addr), file + PC_EXE_HEADER_SIZE, h->text_size);
    memset(ps1_to_host(bss->addr), 0, bss->size);
}

int pc_exe_verify(const u8 *file, const PcExeHeader *h, const PcExeBss *bss, u32 *bad_addr) {
    const u8 *ram = ps1_to_host(h->text_addr);
    const u8 *src = file + PC_EXE_HEADER_SIZE;
    u32 i;

    for (i = 0; i < h->text_size; i++) {
        u32 a = h->text_addr + i;
        u8 want = (a - bss->addr < bss->size) ? 0 : src[i];

        if (ram[i] != want) {
            *bad_addr = a;
            return -1;
        }
    }
    ram = ps1_to_host(bss->addr);
    for (i = 0; i < bss->size; i++) {
        if (ram[i] != 0) {
            *bad_addr = bss->addr + i;
            return -1;
        }
    }
    return 0;
}

static u8 *read_exe(PcCdImage *image, const char *name, const char *want_sha1, PcExeLoad *out, int *read_status, char *err, size_t err_size) {
    u8 *buf = NULL;

    int status = pc_cd_iso_read_image_file(image, name, EXE_MIN_SIZE, EXE_MAX_SIZE, &out->file, &buf, err, err_size);
    if (read_status != NULL) *read_status = status;
    if (status != 0) {
        return NULL;
    }
    pc_sha1_hex_of(buf, out->file.size, out->sha1);
    if (want_sha1 != NULL && strcasecmp(want_sha1, out->sha1) != 0) {
        set_err(err, err_size, "%s at LBA %d has another SHA-1 than expected (this is not the disc image the build was made for)", name,
                (int)out->file.lba);
        free(buf);
        return NULL;
    }
    if (pc_exe_parse(buf, out->file.size, &out->header, err, err_size) != 0) {
        free(buf);
        return NULL;
    }
    return buf;
}

int pc_exe_boot_load(const char *name, const char *want_sha1, u32 linked_bss_start, u32 linked_bss_end, PcExeLoad *out, char *err,
                     size_t err_size) {
    u32 bad;

    if (CdInit() != 1) {
        set_err(err, err_size, "CdInit failed");
        return -1;
    }
    u8 *buf = read_exe(NULL, name, want_sha1, out, NULL, err, err_size);
    if (buf == NULL) return -1;
    if (pc_exe_choose_bss(&out->header, linked_bss_start, linked_bss_end, &out->bss, err, err_size) != 0) {
        free(buf);
        return -1;
    }
    pc_exe_load(buf, &out->header, &out->bss);
    if (pc_exe_verify(buf, &out->header, &out->bss, &bad) != 0) {
        free(buf);
        ps1_fatal("the EXE image in ps1ram differs from the file after the load (first at 0x%08X)", (unsigned)bad);
    }
    free(buf);
    return 0;
}

int pc_user_disc_check(const char *path, char *err, size_t size) {
    struct stat st;
    PcExeLoad exe;
    char why[PC_CD_ERR_SIZE];

    if (stat(path, &st) != 0) {
        set_err(err, size, "%s", errno == ENOENT || errno == ENOTDIR ? "file not found" : "cannot access this file");
        return -1;
    }
    if (!S_ISREG(st.st_mode)) {
        set_err(err, size, "not a CHD, CUE or PBP file");
        return -1;
    }
    PcCdImage *image = pc_cd_image_open(path, why, sizeof(why));
    if (image == NULL) {
        const char *ext = strrchr(path, '.');
        const char *msg = "not a CHD, CUE or PBP file";
        if (strncmp(why, "cannot open the image ", sizeof("cannot open the image ") - 1) == 0) {
            msg = "cannot open the BIN file named by this CUE";
        } else if (strncmp(why, "PBP:", 4) == 0 || strncmp(why, "drive-relative ", sizeof("drive-relative ") - 1) == 0) {
            msg = why;
        } else if (ext != NULL && strcasecmp(ext, ".chd") == 0) {
            msg = "cannot open this CHD file";
        }
        set_err(err, size, "%s", msg);
        return -1;
    }
    int read_status;
    u8 *buf = read_exe(image, "ROCK_NEO.EXE", US_EXE_SHA1, &exe, &read_status, why, sizeof(why));
    pc_cd_image_close(image);
    if (buf == NULL) {
        if (read_status == PC_CD_ISO_IO_ERROR)
            set_err(err, size, "cannot read this disc image: %s", why);
        else
            set_err(err, size, "this is not Mega Man Legends (USA)");
        return -1;
    }
    free(buf);
    if (err != NULL && size != 0) *err = '\0';
    return 0;
}
