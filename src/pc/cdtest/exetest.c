/* The start-up pieces of `pc_game` (docs/pc-port.md, "pc_game start-up"), tested on synthetic data, no game bytes: the PS-X EXE loader
 * (src/pc/cd/cd_exe.c) on a synthetic image, and the RAM-hash writer (src/pc/runtime/ramhash.c). Called by pc_cdtest's main; the
 * counts go into its summary. */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_exe.h"
#include "cd_image.h"
#include "cd_iso.h"
#include "outpath.h"
#include "ramhash.h"
#include "runtime.h"
#include "sha1.h"

#include <dirent.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "exetest.c:%d: FAILED: %s\n", line, what);
    }
}

static char work[200];

static char *path_of(const char *name) {
    static char buf[4][300];
    static int next;
    char *p = buf[next++ & 3];

    snprintf(p, 300, "%s/%s", work, name);
    return p;
}

/* ---- the synthetic image: ISO 9660 with five files, MODE2/2352 ---- */

#define LBA_PVD 16
#define LBA_ROOT 17
#define IMAGE_SECTORS 100
#define TEXT_ADDR (PS1_KSEG0_BASE + 0x010000u)
#define TEXT_SIZE 0x2800u
#define LINKED_BSS_START (PS1_KSEG0_BASE + 0x012000u)       /* the linked bss: its first 0x800 bytes are the text range's last ones, the rest is past it */
#define LINKED_BSS_END (PS1_KSEG0_BASE + 0x013000u)

typedef struct {
    const char *iso_name;
    s32 lba;
    u32 size;
} ImgFile;

static ImgFile files[] = {
    {"ROCK_NEO.EXE;1", 20, PC_EXE_HEADER_SIZE + TEXT_SIZE},     /* a good EXE, no bss range in the header */
    {"HDRBSS.EXE;1", 30, PC_EXE_HEADER_SIZE + TEXT_SIZE},       /* a good EXE with a bss range in the header */
    {"BADMAGIC.EXE;1", 40, PC_EXE_HEADER_SIZE + TEXT_SIZE},     /* the magic is wrong */
    {"BIGTEXT.EXE;1", 50, PC_EXE_HEADER_SIZE + TEXT_SIZE},      /* the text size does not fit the file */
    {"TINY.EXE;1", 60, 0x800},                                  /* a file without a text segment */
    {"HIGHTEXT.EXE;1", 70, PC_EXE_HEADER_SIZE + TEXT_SIZE},     /* the text segment runs off the end of RAM */
    {"BSSOUT.EXE;1", 80, PC_EXE_HEADER_SIZE + TEXT_SIZE},       /* the header's bss range is outside RAM */
};
#define N_FILES ((int)(sizeof(files) / sizeof(files[0])))

static void put_le32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

static void put_both32(u8 *p, u32 v) {
    put_le32(p, v);
    p[4] = (u8)(v >> 24);
    p[5] = (u8)(v >> 16);
    p[6] = (u8)(v >> 8);
    p[7] = (u8)v;
}

static u32 dir_record(u8 *p, u32 extent, u32 size, int is_dir, const char *name, u32 name_len) {
    u32 len = 33 + name_len;

    len += len & 1;
    memset(p, 0, len);
    p[0] = (u8)len;
    put_both32(p + 2, extent);
    put_both32(p + 10, size);
    p[25] = is_dir ? 2 : 0;
    p[32] = (u8)name_len;
    memcpy(p + 33, name, name_len);
    return len;
}

/* the text byte at offset i of every EXE; the header fields differ per file (exe_header) */
static u8 text_byte(u32 i) {
    return (u8)(i * 13u + 7u);
}

static void exe_header(int which, u8 *h) {
    memset(h, 0, PC_EXE_HEADER_SIZE);
    memcpy(h, "PS-X EXE", 8);
    put_le32(h + 0x10, (PS1_KSEG0_BASE + 0x068000u));
    put_le32(h + 0x18, TEXT_ADDR);
    put_le32(h + 0x1C, TEXT_SIZE);
    put_le32(h + 0x30, (PS1_KSEG0_BASE + 0x1FFFF0u));
    switch (which) {
    case 1:     /* HDRBSS: bss (PS1_KSEG0_BASE + 0x010800)..(PS1_KSEG0_BASE + 0x010C00), inside the text range */
        put_le32(h + 0x28, (PS1_KSEG0_BASE + 0x010800u));
        put_le32(h + 0x2C, 0x400u);
        break;
    case 2:
        h[0] = 'X';
        break;
    case 3:
        put_le32(h + 0x1C, TEXT_SIZE + 0x1000u);
        break;
    case 5:
        put_le32(h + 0x18, (PS1_KSEG0_BASE + 0x1FFC00u));     /* + 0x2800 passes the end of RAM */
        break;
    case 6:
        put_le32(h + 0x28, (PS1_KSEG0_BASE + 0x200000u));
        put_le32(h + 0x2C, 0x100u);
        break;
    default:
        break;
    }
}

static void build_raw(s32 lba, u8 *raw) {
    u8 mm, ss, ff, *d = raw + PC_CD_OFF_DATA;
    int k;

    memset(raw, 0, PC_CD_SECTOR_SIZE);
    memset(raw + 1, 0xFF, 10);
    (void)pc_cd_lba_to_msf(lba, &mm, &ss, &ff);
    raw[12] = pc_cd_to_bcd(mm);
    raw[13] = pc_cd_to_bcd(ss);
    raw[14] = pc_cd_to_bcd(ff);
    raw[15] = 2;
    raw[18] = raw[22] = 0x08;
    if (lba == LBA_PVD) {
        d[0] = 1;
        memcpy(d + 1, "CD001", 5);
        d[6] = 1;
        dir_record(d + 156, LBA_ROOT, 2048, 1, "\0", 1);
    } else if (lba == LBA_ROOT) {
        u32 off = 0;

        off += dir_record(d + off, LBA_ROOT, 2048, 1, "\0", 1);
        off += dir_record(d + off, LBA_ROOT, 2048, 1, "\1", 1);
        for (k = 0; k < N_FILES; k++) {
            off += dir_record(d + off, (u32)files[k].lba, files[k].size, 0, files[k].iso_name, (u32)strlen(files[k].iso_name));
        }
    }
    for (k = 0; k < N_FILES; k++) {
        if (lba >= files[k].lba && lba < files[k].lba + (s32)((files[k].size + 2047) / 2048)) {
            u32 byte0 = (u32)(lba - files[k].lba) * 2048u, i;

            for (i = 0; i < 2048 && byte0 + i < files[k].size; i++) {
                u32 pos = byte0 + i;

                if (k == 4) {
                    d[i] = 0x55;
                } else if (pos < PC_EXE_HEADER_SIZE) {
                    u8 h[PC_EXE_HEADER_SIZE];

                    exe_header(k, h);
                    d[i] = h[pos];
                } else {
                    d[i] = text_byte(pos - PC_EXE_HEADER_SIZE);
                }
            }
        }
    }
}

/* `<stem>.bin` of `sectors` sectors and `<stem>.cue`; ROCK_NEO.EXE's directory record gives it `rock_lba` */
static int make_image_as(const char *stem, s32 sectors, s32 rock_lba) {
    char bin[64], cue_name[64], cue[200];
    FILE *f;
    u8 raw[PC_CD_SECTOR_SIZE];
    s32 lba, saved = files[0].lba;
    int ok = 1;

    snprintf(bin, sizeof(bin), "%s.bin", stem);
    snprintf(cue_name, sizeof(cue_name), "%s.cue", stem);
    snprintf(cue, sizeof(cue), "FILE \"%s\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n", bin);
    f = fopen(path_of(bin), "wb");
    if (f == NULL) {
        return -1;
    }
    files[0].lba = rock_lba;
    for (lba = 0; lba < sectors; lba++) {
        build_raw(lba, raw);
        ok &= fwrite(raw, 1, sizeof(raw), f) == sizeof(raw);
    }
    files[0].lba = saved;
    if (fclose(f) != 0 || !ok) {
        return -1;
    }
    f = fopen(path_of(cue_name), "wb");
    if (f == NULL) {
        return -1;
    }
    ok = fwrite(cue, 1, strlen(cue), f) == strlen(cue);
    return (fclose(f) == 0 && ok) ? 0 : -1;
}

/* the images the loader tests and (through build/pc/cdtest-work/) tests/test_pc_ramhash.py use: the whole one; the same cut short just
 * before the EXE's last sector, before the root directory, before the volume descriptor; and a whole-length one whose directory record
 * puts ROCK_NEO.EXE's extent past the end */
#define ROCK_SECTORS ((PC_EXE_HEADER_SIZE + TEXT_SIZE + 2047) / 2048)
static int make_image(void) {
    return make_image_as("exe", IMAGE_SECTORS, files[0].lba) || make_image_as("short-file", files[0].lba + ROCK_SECTORS - 1, files[0].lba) ||
           make_image_as("short-root", LBA_ROOT, files[0].lba) || make_image_as("short-pvd", LBA_PVD, files[0].lba) ||
           make_image_as("pasteof", IMAGE_SECTORS, IMAGE_SECTORS - 2) || make_image_as("negative", IMAGE_SECTORS, -16);
}

/* the SHA-1 of file k as the image holds it */
static void file_sha1(int k, char hex[41]) {
    u8 *buf = malloc(files[k].size), h[PC_EXE_HEADER_SIZE];
    u32 i;

    exe_header(k, h);
    for (i = 0; i < files[k].size; i++) {
        buf[i] = k == 4 ? 0x55 : i < PC_EXE_HEADER_SIZE ? h[i] : text_byte(i - PC_EXE_HEADER_SIZE);
    }
    pc_sha1_hex_of(buf, files[k].size, hex);
    free(buf);
}

static void clear_ram_area(void) {
    memset(ps1ram, 0, 0x20000);
}

/* every byte of the text range outside [bss_a, bss_a + bss_n) is the formula's, the bss range is zero */
static int image_is(u32 bss_a, u32 bss_n) {
    u32 i;

    for (i = 0; i < TEXT_SIZE; i++) {
        u32 a = TEXT_ADDR + i;
        u8 want = (a - bss_a < bss_n) ? 0 : text_byte(i);

        if (ps1ram[a - PS1_KSEG0_BASE] != want) {
            return 0;
        }
    }
    for (i = 0; i < bss_n; i++) {
        if (ps1ram[bss_a - PS1_KSEG0_BASE + i] != 0) {
            return 0;
        }
    }
    return 1;
}

static int write_copy(const char *from, const char *to);
static int write_text(const char *to, const char *text);

static void test_loader(void) {
    char err[PC_CD_ERR_SIZE], sha[41], bad[41];
    PcExeLoad ld;
    PcExeHeader h;
    PcExeBss bss;
    u8 file[PC_EXE_HEADER_SIZE + 16];
    u32 where = 0;
    u8 raw0[PC_EXE_HEADER_SIZE + TEXT_SIZE], *text = raw0 + PC_EXE_HEADER_SIZE;
    u32 i;

    CHECK(pc_cd_open_image(path_of("exe.cue"), err, sizeof(err)) == 0);

    /* the good EXE: bss from the linked bounds, partly past the end of the text segment, garbage there before */
    file_sha1(0, sha);
    clear_ram_area();
    memset(ps1ram + (LINKED_BSS_START - PS1_KSEG0_BASE), 0xAA, LINKED_BSS_END - LINKED_BSS_START);
    memset(ps1ram + (TEXT_ADDR - PS1_KSEG0_BASE), 0xBB, 0x100);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == 0);
    CHECK(ld.file.lba == files[0].lba && ld.file.size == files[0].size && strcmp(ld.sha1, sha) == 0);
    CHECK(ld.header.text_addr == TEXT_ADDR && ld.header.text_size == TEXT_SIZE && ld.header.pc0 == (PS1_KSEG0_BASE + 0x068000u) &&
          ld.header.sp == (PS1_KSEG0_BASE + 0x1FFFF0u) && ld.header.bss_size == 0);
    CHECK(strcmp(ld.bss.source, "linked") == 0 && ld.bss.addr == LINKED_BSS_START && ld.bss.size == LINKED_BSS_END - LINKED_BSS_START);
    CHECK(image_is(LINKED_BSS_START, LINKED_BSS_END - LINKED_BSS_START));
    CHECK(ps1ram[LINKED_BSS_START - PS1_KSEG0_BASE + 0x800] == 0);          /* past the text range: cleared too */
    CHECK(ps1ram[TEXT_ADDR - PS1_KSEG0_BASE + 0x2800] == 0);                /* the end of the text range is inside the bss range */

    /* the case without a check value, a lower-case or upper-case value, and the name's case */
    clear_ram_area();
    CHECK(pc_exe_boot_load("rock_neo.exe", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == 0);
    for (i = 0; i < 40; i++) {
        bad[i] = (char)(sha[i] >= 'a' && sha[i] <= 'f' ? sha[i] - 32 : sha[i]);
    }
    bad[40] = 0;
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", bad, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == 0);

    /* another SHA-1 is an error and loads nothing */
    clear_ram_area();
    memcpy(bad, sha, 41);
    bad[0] = bad[0] == '0' ? '1' : '0';
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", bad, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "another SHA-1") != NULL);
    CHECK(ps1ram[TEXT_ADDR - PS1_KSEG0_BASE + 1] == 0 && ps1ram[TEXT_ADDR - PS1_KSEG0_BASE + 0x100] == 0);

    /* a bss range in the header wins over the linked bounds */
    file_sha1(1, sha);
    clear_ram_area();
    memset(ps1ram + (TEXT_ADDR - PS1_KSEG0_BASE), 0xCC, 0x2000);
    CHECK(pc_exe_boot_load("HDRBSS.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == 0);
    CHECK(strcmp(ld.bss.source, "header") == 0 && ld.bss.addr == (PS1_KSEG0_BASE + 0x010800u) && ld.bss.size == 0x400);
    CHECK(image_is((PS1_KSEG0_BASE + 0x010800u), 0x400));
    CHECK(ps1ram[0x10800 + 0x400] == text_byte(0x800 + 0x400));        /* the byte after the header's bss is the file's */

    /* the failures: all of them messages, none a fatal, no write for the ones before the load */
    clear_ram_area();
    CHECK(pc_exe_boot_load("MISSING.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "not in the root directory") != NULL);
    CHECK(pc_exe_boot_load("BADMAGIC.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "not a PS-X EXE") != NULL);
    CHECK(pc_exe_boot_load("BIGTEXT.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "does not fit the file") != NULL);
    CHECK(pc_exe_boot_load("TINY.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "implausible size") != NULL);
    CHECK(pc_exe_boot_load("HIGHTEXT.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "not word aligned or not inside RAM") != NULL);
    CHECK(pc_exe_boot_load("BSSOUT.EXE", NULL, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "bss range") != NULL);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", NULL, LINKED_BSS_END, LINKED_BSS_START, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "linked bounds") != NULL);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", NULL, (PS1_KSEG0_BASE + 0x200000u), (PS1_KSEG0_BASE + 0x200100u), &ld, err, sizeof(err)) == -1);
    CHECK(ps1ram[TEXT_ADDR - PS1_KSEG0_BASE + 1] == 0);

    /* the parser and the bss choice on their own */
    memset(file, 0, sizeof(file));
    memcpy(file, "PS-X EXE", 8);
    CHECK(pc_exe_parse(file, sizeof(file), &h, err, sizeof(err)) == -1);                 /* text size 0 */
    CHECK(pc_exe_parse(file, 0x800, &h, err, sizeof(err)) == -1);                         /* no room for text */
    exe_header(0, raw0);
    CHECK(pc_exe_parse(raw0, sizeof(raw0), &h, err, sizeof(err)) == 0 && h.gp0 == 0 && h.text_size == TEXT_SIZE);
    put_le32(raw0 + 0x18, TEXT_ADDR + 2);
    CHECK(pc_exe_parse(raw0, sizeof(raw0), &h, err, sizeof(err)) == -1);                 /* not word aligned */
    put_le32(raw0 + 0x18, 0xA0010000u);
    CHECK(pc_exe_parse(raw0, sizeof(raw0), &h, err, sizeof(err)) == -1);                 /* KSEG1 is not accepted as an EXE address */
    exe_header(0, raw0);
    CHECK(pc_exe_choose_bss(&h, (PS1_KSEG0_BASE + 0x010000u), (PS1_KSEG0_BASE + 0x010000u), &bss, err, sizeof(err)) == -1);
    CHECK(pc_exe_choose_bss(&h, (PS1_KSEG0_BASE + 0x0FFFFFu), (PS1_KSEG0_BASE + 0x200001u), &bss, err, sizeof(err)) == -1);
    CHECK(pc_exe_choose_bss(&h, (PS1_KSEG0_BASE + 0x1FFF00u), (PS1_KSEG0_BASE + 0x200000u), &bss, err, sizeof(err)) == 0 && bss.addr == (PS1_KSEG0_BASE + 0x1FFF00u) && bss.size == 0x100);

    /* the image check sees a changed byte in the text, in the bss range and a nonzero byte in the bss range */
    for (i = 0; i < TEXT_SIZE; i++) {
        text[i] = text_byte(i);
    }
    exe_header(0, raw0);
    CHECK(pc_exe_parse(raw0, sizeof(raw0), &h, err, sizeof(err)) == 0);
    bss.addr = LINKED_BSS_START;
    bss.size = LINKED_BSS_END - LINKED_BSS_START;
    bss.source = "linked";
    clear_ram_area();
    pc_exe_load(raw0, &h, &bss);
    CHECK(pc_exe_verify(raw0, &h, &bss, &where) == 0);
    ps1ram[0x10000 + 0x123] ^= 1;
    CHECK(pc_exe_verify(raw0, &h, &bss, &where) == -1 && where == (PS1_KSEG0_BASE + 0x010123u));
    ps1ram[0x10000 + 0x123] ^= 1;
    CHECK(pc_exe_verify(raw0, &h, &bss, &where) == 0);
    ps1ram[0x12000 + 0x900] = 1;                                                       /* past the text, inside the bss */
    CHECK(pc_exe_verify(raw0, &h, &bss, &where) == -1 && where == (PS1_KSEG0_BASE + 0x012900u));
    ps1ram[0x12000 + 0x900] = 0;
    ps1ram[0x10000 + 0x2000 + 3] = 1;                                                  /* the bss range's start, inside the text range */
    CHECK(pc_exe_verify(raw0, &h, &bss, &where) == -1 && where == (PS1_KSEG0_BASE + 0x012003u));
    clear_ram_area();
}

/* ---- start-up disc errors: a short image, an extent past its end, an unreadable sector are messages, not the drive's fatal ---- */

static void test_disc_spans(void) {
    char err[PC_CD_ERR_SIZE], sha[41];
    PcExeLoad ld;
    PcCdIsoFile f;
    u8 *buf = NULL;
    FILE *cue;
    long keep = 22L * PC_CD_SECTOR_SIZE + 100;

    file_sha1(0, sha);
    clear_ram_area();

    /* cut short inside the EXE: its extent ends past the image */
    CHECK(pc_cd_open_image(path_of("short-file.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "ROCK_NEO.EXE: sectors 20..25 lie outside the image (25 sectors)") != NULL);
    CHECK(pc_cd_iso_read_file("ROCK_NEO.EXE", 0x800, 4u << 20, &f, &buf, err, sizeof(err)) == -1 && buf == NULL);
    CHECK(pc_cd_iso_find("ROCK_NEO.EXE", &f, err, sizeof(err)) == 0 && f.lba == files[0].lba);      /* the walk itself is whole */
    /* before the root directory, before the volume descriptor */
    CHECK(pc_cd_open_image(path_of("short-root.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "the root directory: sectors 17..17 lie outside the image (17 sectors)") != NULL);
    CHECK(pc_cd_open_image(path_of("short-pvd.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "the primary volume descriptor: sectors 16..16 lie outside the image (16 sectors)") != NULL);
    /* a whole-length image whose directory record puts the file past the end, and one whose extent is negative */
    CHECK(pc_cd_open_image(path_of("pasteof.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "sectors 98..103 lie outside the image (100 sectors)") != NULL);
    CHECK(pc_cd_open_image(path_of("negative.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "sectors -16..-11 lie outside the image") != NULL);
    CHECK(ps1ram[TEXT_ADDR - PS1_KSEG0_BASE + 1] == 0);                                              /* nothing was loaded */

    /* a file that shrank after it was opened: the sector count is the open-time one, the read comes back short */
    CHECK(write_copy(path_of("exe.bin"), path_of("shrunk.bin")) == 0);
    cue = fopen(path_of("shrunk.cue"), "wb");
    CHECK(cue != NULL);
    if (cue != NULL) {
        fprintf(cue, "FILE \"shrunk.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n");
        fclose(cue);
    }
    CHECK(pc_cd_open_image(path_of("shrunk.cue"), err, sizeof(err)) == 0);
    CHECK(truncate(path_of("shrunk.bin"), keep) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == -1 &&
          strstr(err, "ROCK_NEO.EXE: reading sector 22 of the image failed: short read") != NULL);
    unlink(path_of("shrunk.bin"));
    unlink(path_of("shrunk.cue"));

    /* the whole image still loads */
    CHECK(pc_cd_open_image(path_of("exe.cue"), err, sizeof(err)) == 0);
    CHECK(pc_exe_boot_load("ROCK_NEO.EXE", sha, LINKED_BSS_START, LINKED_BSS_END, &ld, err, sizeof(err)) == 0);
    clear_ram_area();
}

/* ---- the RAM-hash writer ---- */

static u32 formula_word(u32 g) {
    return (g + 1u) * 0x9E3779B1u;
}

static void fill_formula(void) {
    u32 g;

    for (g = 0; g < PS1_RAM_SIZE / 4; g++) {
        u32 w = formula_word(g);

        ps1ram[g * 4] = (u8)w;
        ps1ram[g * 4 + 1] = (u8)(w >> 8);
        ps1ram[g * 4 + 2] = (u8)(w >> 16);
        ps1ram[g * 4 + 3] = (u8)(w >> 24);
    }
}

/* the whole file as a string (malloc), NULL if unreadable */
static char *slurp(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;

    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf == NULL || fread(buf, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    buf[n] = 0;
    if (len != NULL) {
        *len = (size_t)n;
    }
    return buf;
}

static int count_of(const char *hay, const char *needle) {
    int n = 0;

    while ((hay = strstr(hay, needle)) != NULL) {
        n++;
        hay += strlen(needle);
    }
    return n;
}

static int write_copy(const char *from, const char *to) {
    size_t n;
    char *d = slurp(from, &n);
    FILE *f;
    int ok;

    if (d == NULL) {
        return -1;
    }
    f = fopen(to, "wb");
    if (f == NULL) {
        free(d);
        return -1;
    }
    ok = fwrite(d, 1, n, f) == n;
    free(d);
    return (fclose(f) == 0 && ok) ? 0 : -1;
}

static int write_text(const char *to, const char *text) {
    FILE *f = fopen(to, "wb");
    int ok;

    if (f == NULL) {
        return -1;
    }
    ok = fputs(text, f) >= 0;
    return (fclose(f) == 0 && ok) ? 0 : -1;
}

/* the temporary files of the output rules (names with PC_OUT_TMP_PREFIX) in the work directory */
static int count_pcout(void) {
    DIR *d = opendir(work);
    struct dirent *e;
    int n = 0;

    if (d == NULL) {
        return -1;
    }
    while ((e = readdir(d)) != NULL) {
        n += pc_out_name_reserved(e->d_name);
    }
    closedir(d);
    return n;
}

static void test_ramhash(void) {
    char err[PC_CD_ERR_SIZE], rel[300], tmp[320];
    u8 zero[PC_RAMHASH_PAGE_SIZE];
    u32 pages[PC_RAMHASH_PAGES], g;
    PcRamhash *r;
    char *text;
    struct stat st;

    /* the hash: the zero page and a formula page against the values tools/pc/redux_ramhash.py's reference gives */
    memset(zero, 0, sizeof(zero));
    CHECK(pc_ramhash_page(zero) == 0x1F116DC5u);
    fill_formula();
    CHECK(pc_ramhash_page(ps1ram) == 0x5A9159C5u);
    CHECK(pc_ramhash_page(ps1ram + 5 * PC_RAMHASH_PAGE_SIZE) == 0x30E9C1C5u);
    pc_ramhash_ram(pages);
    CHECK(pages[0] == 0x5A9159C5u && pages[5] == 0x30E9C1C5u);
    for (g = 0; g < PC_RAMHASH_PAGES; g++) {
        CHECK(pages[g] == pc_ramhash_page(ps1ram + (size_t)g * PC_RAMHASH_PAGE_SIZE));
    }
    CHECK(strstr(pc_ramhash_definition, "fnv1a32-words: h = 0x811C9DC5;") == pc_ramhash_definition);

    /* the line mode: 64-byte lines against the Python reference's values (tests/test_pc_ramhash.py recomputes them) */
    CHECK(pc_ramhash_line(zero) == 0x69691905u);
    CHECK(pc_ramhash_line(ps1ram) == 0x7B30B2B5u && pc_ramhash_line(ps1ram + 63 * PC_RAMHASH_LINE_SIZE) == 0x798911D5u);
    CHECK(pc_ramhash_line(ps1ram + 5 * PC_RAMHASH_PAGE_SIZE + 3 * PC_RAMHASH_LINE_SIZE) == 0x9A3AF555u);
    {
        u32 *lines = malloc((size_t)PC_RAMHASH_PAGES * PC_RAMHASH_LINES * sizeof(u32));

        CHECK(lines != NULL && PC_RAMHASH_LINES == 64u);
        if (lines != NULL) {
            pc_ramhash_ram_lines(lines);
            CHECK(lines[0] == 0x7B30B2B5u && lines[63] == 0x798911D5u && lines[5 * 64 + 3] == 0x9A3AF555u);
            for (g = 0; g < PC_RAMHASH_PAGES * PC_RAMHASH_LINES; g++) {
                CHECK(lines[g] == pc_ramhash_line(ps1ram + (size_t)g * PC_RAMHASH_LINE_SIZE));
            }
            free(lines);
        }
    }
    CHECK(strstr(pc_ramhash_lines_definition, "fnv1a32-words") != NULL);

    /* the lines file: the same confinement as the page file, never the page file itself, nor either one's temporary file */
    snprintf(rel, sizeof(rel), "%s/rh-lines-a.json", work);
    snprintf(tmp, sizeof(tmp), "%s/rh-lines-a.lines.json", work);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, "/tmp/x.lines.json", 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not under") != NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, rel, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "is the page-hash file") != NULL);
    r = pc_ramhash_open(PC_REPO_ROOT, rel, tmp, 0, 1, "", err, sizeof(err));
    CHECK(r != NULL);
    if (r != NULL) {
        CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == 0);
        text = slurp(tmp, NULL);
        CHECK(text != NULL && strstr(text, "\"kind\": \"lines\"") != NULL && strstr(text, "\"side\": \"pc\"") != NULL &&
              strstr(text, "\"line_size\": 64, \"lines_per_page\": 64") != NULL && count_of(text, "\"n\": ") == 1 &&
              strstr(text, "7b30b2b5") != NULL);
        free(text);
        pc_ramhash_close(r);
    }
    /* the two results are one file by either spelling (the directory spelled with a "."): refused before any file is created, truncated or
     * removed, so a result that exists already survives byte for byte */
    {
        char x[320], dotted[340];
        const char *keep = "an earlier result\n";

        snprintf(x, sizeof(x), "%s/rh-col.json", work);
        snprintf(dotted, sizeof(dotted), "%s/./rh-col.json", work);
        unlink(x);
        CHECK(write_text(x, keep) == 0);
        r = pc_ramhash_open(PC_REPO_ROOT, x, dotted, 0, 1, "", err, sizeof(err));
        CHECK(r == NULL && strstr(err, "is the page-hash file") != NULL);
        if (r != NULL) {
            pc_ramhash_close(r);
        }
        text = slurp(x, NULL);
        CHECK(text != NULL && strcmp(text, keep) == 0 && count_pcout() == 0);
        free(text);
        unlink(x);
    }
    /* the temporaries are named by the output rules, not by the results: X.tmp is an ordinary name, so a lines file called X.tmp is
     * accepted (and left alone until its own first write), and the reserved prefix is refused */
    {
        char x[320], xtmp[330];
        const char *keep = "a file called like the old temporary\n";

        snprintf(x, sizeof(x), "%s/rh-ord.json", work);
        snprintf(xtmp, sizeof(xtmp), "%s.tmp", x);
        unlink(x);
        CHECK(write_text(xtmp, keep) == 0);
        r = pc_ramhash_open(PC_REPO_ROOT, x, xtmp, 0, 1, "", err, sizeof(err));
        CHECK(r != NULL);
        text = slurp(xtmp, NULL);
        CHECK(text != NULL && strcmp(text, keep) == 0);
        free(text);
        if (r != NULL) {
            CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == 0);
            text = slurp(xtmp, NULL);
            CHECK(text != NULL && strstr(text, "\"kind\": \"lines\"") != NULL);      /* it is the lines result now */
            free(text);
            pc_ramhash_close(r);
        }
        unlink(x);
        unlink(xtmp);
        snprintf(x, sizeof(x), "%s/%sabc.json", work, PC_OUT_TMP_PREFIX);
        CHECK(pc_ramhash_open(PC_REPO_ROOT, x, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "temporary files'") != NULL);
        snprintf(xtmp, sizeof(xtmp), "%s/rh-ord.json", work);
        CHECK(pc_ramhash_open(PC_REPO_ROOT, xtmp, x, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "temporary files'") != NULL);
        CHECK(stat(x, &st) != 0 && stat(xtmp, &st) != 0 && count_pcout() == 0);
    }

    /* the confinement: not under build/, a directory, an unusable name */
    CHECK(pc_ramhash_open(PC_REPO_ROOT, "/tmp/x.json", NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not under") != NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, "x.json", NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not under") != NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, "build/../x.json", NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not under") != NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, "build/pc/no-such-directory/x.json", NULL, 0, 1, "", err, sizeof(err)) == NULL);
    snprintf(rel, sizeof(rel), "%s/", work);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not a file name") != NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, work, NULL, 0, 1, "", err, sizeof(err)) == NULL);                 /* the directory itself as the file */
    snprintf(rel, sizeof(rel), "%s/rh.json", work);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, -1, 1, "", err, sizeof(err)) == NULL);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, PC_RAMHASH_MAX_CHECKPOINTS, "", err, sizeof(err)) == NULL);
    /* a link as the result file, and as the temporary file */
    snprintf(tmp, sizeof(tmp), "%s/rh-link.json", work);
    unlink(tmp);
    CHECK(symlink("rh-target", tmp) == 0);
    snprintf(rel, sizeof(rel), "%s/rh-link.json", work);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "not a plain file") != NULL);
    unlink(tmp);
    /* an existing FILE.tmp (a link, a file with a second hard link, a plain file) is nobody's: not looked at, truncated, followed or
     * removed by the open or by any checkpoint */
    {
        char other[320], tmpn[320], target[320];
        const char *keep = "not ours\n";
        int kind;

        snprintf(rel, sizeof(rel), "%s/rh-tl.json", work);
        snprintf(tmpn, sizeof(tmpn), "%s/rh-tl.json.tmp", work);
        snprintf(other, sizeof(other), "%s/rh-tl.other", work);
        snprintf(target, sizeof(target), "%s/rh-target", work);
        for (kind = 0; kind < 3; kind++) {
            unlink(rel);
            unlink(tmpn);
            unlink(other);
            unlink(target);
            CHECK(kind != 0 || symlink("rh-target", tmpn) == 0);                       /* a link to a name that does not exist */
            CHECK(kind != 1 || (write_text(other, keep) == 0 && link(other, tmpn) == 0));   /* two hard links */
            CHECK(kind != 2 || write_text(tmpn, keep) == 0);
            r = pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err));
            CHECK(r != NULL);
            CHECK(r != NULL && pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == 0);
            CHECK(r != NULL && pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 1, 0, 0, err, sizeof(err)) == 0);
            pc_ramhash_close(r);
            CHECK(lstat(tmpn, &st) == 0 && S_ISLNK(st.st_mode) == (kind == 0) && (kind != 1 || st.st_nlink == 2));
            CHECK(stat(target, &st) != 0);                                              /* nothing was written through the link */
            if (kind != 0) {
                text = slurp(tmpn, NULL);
                CHECK(text != NULL && strcmp(text, keep) == 0);
                free(text);
            }
            text = slurp(rel, NULL);
            CHECK(text != NULL && count_of(text, "\"n\": ") == 2);                      /* the result is written, whole */
            free(text);
            CHECK(count_pcout() == 0);                                                  /* and no temporary of ours is left */
        }
        unlink(rel);
        unlink(tmpn);
        unlink(other);
    }
    /* a name the file system refuses: 256 characters (the limit is 255; the temporary file has its own short name) */
    {
        char longname[400];
        size_t n = strlen(work) + 1;

        snprintf(longname, sizeof(longname), "%s/", work);
        memset(longname + n, 'a', 256);
        strcpy(longname + n + 256, ".json");
        CHECK(pc_ramhash_open(PC_REPO_ROOT, longname, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "too long") != NULL);
        longname[n + 256] = 0;                    /* 256 characters: still too long */
        CHECK(pc_ramhash_open(PC_REPO_ROOT, longname, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "too long") != NULL);
        longname[n + 255] = 0;                    /* 255: fits (nothing is made at NAME + ".tmp" any more) */
        r = pc_ramhash_open(PC_REPO_ROOT, longname, NULL, 0, 1, "", err, sizeof(err));
        CHECK(r != NULL);
        pc_ramhash_close(r);
        CHECK(stat(longname, &st) != 0);
    }
    /* a result path whose parent is a file: lstat answers ENOTDIR, not ENOENT */
    snprintf(tmp, sizeof(tmp), "%s/rh-notdir", work);
    CHECK(write_copy(path_of("exe.cue"), tmp) == 0);
    snprintf(rel, sizeof(rel), "%s/rh-notdir/x.json", work);
    CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err)) == NULL);
    unlink(tmp);
    /* a directory nobody can write to (not testable as root: root writes anywhere) */
    if (geteuid() != 0) {
        char dirp[300];

        snprintf(dirp, sizeof(dirp), "%s/rh-ro", work);
        rmdir(dirp);
        CHECK(mkdir(dirp, 0755) == 0 && chmod(dirp, 0555) == 0);
        snprintf(rel, sizeof(rel), "%s/rh-ro/x.json", work);
        CHECK(pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err)) == NULL && strstr(err, "cannot create a temporary file") != NULL);
        /* a directory that turns unwritable after the open: checkpoint 0's write fails (and says so), nothing is left behind */
        chmod(dirp, 0755);
        r = pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err));
        CHECK(r != NULL);
        CHECK(chmod(dirp, 0555) == 0);
        CHECK(r != NULL && pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == -1 && strstr(err, "cannot create a temporary file") != NULL);
        pc_ramhash_close(r);
        chmod(dirp, 0755);
        rmdir(dirp);
    } else {
        fprintf(stderr, "exetest.c: running as root: the unwritable-directory case is skipped\n");
    }
    /* a failure at a later checkpoint is the writer's -1 as well: the result is looked at again before the rename, so a link or another file
     * put there after checkpoint 0 is refused, never followed or replaced */
    snprintf(rel, sizeof(rel), "%s/rh-late.json", work);
    snprintf(tmp, sizeof(tmp), "%s/rh-late.spare", work);
    for (g = 0; g < 2; g++) {
        unlink(rel);
        unlink(tmp);
        r = pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 1, "", err, sizeof(err));
        CHECK(r != NULL);
        CHECK(r != NULL && pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == 0);
        if (g == 0) {
            CHECK(unlink(rel) == 0);
            CHECK(symlink("rh-target", rel) == 0);                  /* a link in its place */
        } else {
            /* the old file stays alive under another name, so the new one cannot get its inode number back */
            CHECK(rename(rel, tmp) == 0);
            CHECK(write_text(rel, "someone else's file\n") == 0);    /* another file in its place */
        }
        CHECK(r != NULL && pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 1, 0, 0, err, sizeof(err)) == -1 &&
              strstr(err, g == 0 ? "not a plain file" : "changed since") != NULL);
        pc_ramhash_close(r);
        if (g == 1) {
            text = slurp(rel, NULL);
            CHECK(text != NULL && strcmp(text, "someone else's file\n") == 0);
            free(text);
        }
        CHECK(count_pcout() == 0);
        unlink(rel);
        unlink(tmp);
    }

    /* the default stop rule: the title window word plus a margin of 1; the file is complete JSON after every checkpoint */
    snprintf(rel, sizeof(rel), "%s/ramhash-sample.json", work);
    snprintf(tmp, sizeof(tmp), "%s/ramhash-sample.lines.json", work);          /* tests/test_pc_ramhash.py reads the lines file */
    r = pc_ramhash_open(PC_REPO_ROOT, rel, tmp, 0, 1, "0123456789abcdef0123456789abcdef01234567", err, sizeof(err));
    CHECK(r != NULL);
    if (r == NULL) {
        return;
    }
    CHECK(pc_ramhash_count(r) == 0 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 0, 0, 0, err, sizeof(err)) == -1);   /* main comes first */
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, (PS1_KSEG0_BASE + 0x010160u), 0, err, sizeof(err)) == 0);
    CHECK(pc_ramhash_count(r) == 1 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == -1);        /* and only once */
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 11, (PS1_KSEG0_BASE + 0x010160u), -1, err, sizeof(err)) == 0);
    CHECK(!pc_ramhash_done(r));
    snprintf(tmp, sizeof(tmp), "%s/ramhash-partial.json", work);
    CHECK(write_copy(rel, tmp) == 0);                              /* what a run that aborts here leaves */
    text = slurp(rel, NULL);
    CHECK(text != NULL && count_of(text, "\"n\": ") == 2 && strstr(text, "\"complete\": false") != NULL &&
          strstr(text, "\"side\": \"pc\"") != NULL && strstr(text, "\"stage\": -1") != NULL);
    free(text);
    CHECK(count_pcout() == 0);                                     /* the temporary file is gone after the rename */
    ps1ram[0x100000] = 0x14;                                       /* the title chunk lands in the window */
    ps1ram[0x100001] = ps1ram[0x100002] = ps1ram[0x100003] = 0;
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 22, 0x14, 1, err, sizeof(err)) == 0);
    CHECK(!pc_ramhash_done(r));                                    /* the margin: one more */
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 33, 0x14, 1, err, sizeof(err)) == 0);
    CHECK(pc_ramhash_done(r) && pc_ramhash_count(r) == 4);
    text = slurp(rel, NULL);
    CHECK(text != NULL && count_of(text, "\"n\": ") == 4 && strstr(text, "\"complete\": true") != NULL &&
          strstr(text, "\"exe_sha1\": \"0123456789abcdef0123456789abcdef01234567\"") != NULL &&
          strstr(text, "\"max_checkpoints\": null, \"margin\": 1") != NULL && strstr(text, pc_ramhash_definition) != NULL);
    free(text);
    pc_ramhash_close(r);

    /* the other rules: a margin of 0 stops at the title checkpoint, a cap N stops after checkpoint N */
    snprintf(rel, sizeof(rel), "%s/rh-m0.json", work);
    r = pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 0, 0, NULL, err, sizeof(err));
    CHECK(r != NULL);
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0, 0, err, sizeof(err)) == 0 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 1, 0, 0, err, sizeof(err)) == 0 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 2, 0x14, 0, err, sizeof(err)) == 0 && pc_ramhash_done(r));
    pc_ramhash_close(r);
    snprintf(rel, sizeof(rel), "%s/rh-cap.json", work);
    r = pc_ramhash_open(PC_REPO_ROOT, rel, NULL, 2, 1, NULL, err, sizeof(err));
    CHECK(r != NULL);
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_MAIN, 0, 0x14, 0, err, sizeof(err)) == 0 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 1, 0x14, 0, err, sizeof(err)) == 0 && !pc_ramhash_done(r));
    CHECK(pc_ramhash_checkpoint(r, PC_RAMHASH_CD_FINISH, 2, 0, 0, err, sizeof(err)) == 0 && pc_ramhash_done(r));
    text = slurp(rel, NULL);
    CHECK(text != NULL && strstr(text, "\"max_checkpoints\": 2, \"margin\": 1") != NULL);
    free(text);
    pc_ramhash_close(r);
    clear_ram_area();
    memset(ps1ram, 0, PS1_RAM_SIZE);
}

int pc_exetest(const char *workdir, int *checks) {
    snprintf(work, sizeof(work), "%s", workdir);
    if (make_image() != 0) {
        fprintf(stderr, "exetest.c: cannot write the synthetic EXE image under %s\n", work);
        *checks = 0;
        return 1;
    }
    test_loader();
    test_disc_spans();
    test_ramhash();
    *checks = n_checks;
    return n_failed;
}
