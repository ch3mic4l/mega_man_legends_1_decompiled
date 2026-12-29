/* Test of the PC CD layer (`make pc-test`): the CUE/BIN reader, the libcd calls over the drive model, the XA routing, the
 * HLE read and the ISO 9660 walk, on a synthetic disc image built here from a formula. No SDL3, no game code, no game
 * data. Every expected value comes from the image's construction or from psx-spx's formats (see the comments), not
 * from running the code under test. Prints one summary line; exit 0 if every check passed, 1 otherwise.
 *
 *     pc_cdtest [WORKDIR [--image-only]]      (default build/pc/cdtest-work, created if missing; the image files go there) */
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "../path.h"
#include "../game/user_config.h"
#include "cd_iso.h"
#include "cd_model.h"
#include "clock.h"
#include "cpu_time.h"
#include "pc_hooks.h"
#include "runtime.h"
#include "sha1.h"

#include <errno.h>
#include <limits.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "cdtest.c:%d: FAILED: %s\n", line, what);
    }
}

/* ---- loud failures: the hook longjmps back; a fatal nobody expected ends the program ---- */

static jmp_buf fatal_jmp;
static char last_message[240];
static int expecting;

static void on_fatal(const char *message) {
    if (!expecting) {
        fprintf(stderr, "cdtest.c: unexpected ps1_fatal: %s\n", message);
        printf("pc-cdtest: FAIL (unexpected fatal: %s)\n", message);
        exit(1);
    }
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

static int message_has(const char *s) {
    return strstr(last_message, s) != NULL;
}

#define EXPECT_FATAL(stmt, needle)                                                                        \
    do {                                                                                                  \
        volatile int fatal_ = 0;                                                                          \
                                                                                                          \
        last_message[0] = 0;                                                                              \
        expecting = 1;                                                                                    \
        if (setjmp(fatal_jmp) == 0) {                                                                     \
            stmt;                                                                                         \
        } else {                                                                                          \
            fatal_ = 1;                                                                                   \
        }                                                                                                 \
        expecting = 0;                                                                                    \
        check(fatal_, "fatal expected: " #stmt, __LINE__);                                                \
        check(fatal_ && message_has(needle), "message has \"" needle "\": " #stmt, __LINE__);             \
        if (fatal_ && !message_has(needle)) {                                                             \
            fprintf(stderr, "  message was: %s\n", last_message);                                         \
        }                                                                                                 \
    } while (0)

/* ---- the synthetic image ---- */

#define SECTORS 100
#define LBA_PVD 16
#define LBA_ROOT 18
#define LBA_TEST 20      /* TEST.BIN: 5 sectors, size 5 * 2048 - 100 */
#define TEST_SECTORS 5
#define TEST_SIZE (5 * 2048 - 100)
#define LBA_AUDIO 29     /* 29 audio but not real-time, 30..41 as in audio_kind() */
#define LBA_BIG 42       /* BIG.BIN: 30 sectors */
#define BIG_SECTORS 30

/* what the sector at `lba` is: 0 data (Form 1, submode 0x08), 1 real-time audio (Form 2, submode 0x64, file/channel),
 * 2 audio without the real-time bit (submode 0x24) */
static int audio_kind(s32 lba, u8 *file, u8 *channel) {
    static const u8 fc[12][2] = {{1, 1}, {1, 2}, {2, 1}, {1, 2}, {3, 2}, {1, 2}, {0, 0}, {1, 1}, {1, 2}, {2, 2}, {1, 2}, {1, 3}};

    *file = *channel = 0;
    if (lba == LBA_AUDIO) {
        *file = 1;
        *channel = 2;
        return 2;
    }
    if (lba >= 30 && lba <= 41) {
        if (lba == 36) {
            return 0;
        }
        *file = fc[lba - 30][0];
        *channel = fc[lba - 30][1];
        return 1;
    }
    return 0;
}

static u8 fill_byte(s32 lba, u32 off) {
    return (u8)(((u32)lba * 131u + off * 7u + 13u) & 0xFFu);
}

static void put_le32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

/* ECMA-119 both-byte-order 32-bit field */
static void put_both32(u8 *p, u32 v) {
    put_le32(p, v);
    p[4] = (u8)(v >> 24);
    p[5] = (u8)(v >> 16);
    p[6] = (u8)(v >> 8);
    p[7] = (u8)v;
}

static u32 dir_record(u8 *p, u32 extent, u32 size, int is_dir, const char *name, u32 name_len) {
    u32 len = 33 + name_len;

    len += len & 1;    /* the record length is even */
    memset(p, 0, len);
    p[0] = (u8)len;
    put_both32(p + 2, extent);
    put_both32(p + 10, size);
    p[25] = is_dir ? 2 : 0;
    p[32] = (u8)name_len;
    memcpy(p + 33, name, name_len);
    return len;
}

/* the raw 2352-byte sector `lba`: psx-spx's layout, sync 00 FF*10 00, header (BCD absolute MM SS FF, mode 2), subheader
 * (file, channel, submode, coding) twice, then the formula's bytes where user data and EDC/ECC are */
static void build_raw(s32 lba, u8 *raw) {
    u8 file, channel, mm, ss, ff;
    int kind = audio_kind(lba, &file, &channel);
    u32 i;

    for (i = 0; i < PC_CD_SECTOR_SIZE; i++) {
        raw[i] = fill_byte(lba, i);
    }
    raw[0] = 0;
    memset(raw + 1, 0xFF, 10);
    raw[11] = 0;
    (void)pc_cd_lba_to_msf(lba, &mm, &ss, &ff);
    raw[12] = pc_cd_to_bcd(mm);
    raw[13] = pc_cd_to_bcd(ss);
    raw[14] = pc_cd_to_bcd(ff);
    raw[15] = 2;
    raw[16] = raw[20] = file;
    raw[17] = raw[21] = channel;
    raw[18] = raw[22] = kind == 1 ? 0x64 : kind == 2 ? 0x24 : 0x08;
    raw[19] = raw[23] = kind != 0 ? 0x01 : 0x00;
    if (lba == LBA_PVD) {
        u8 *d = raw + PC_CD_OFF_DATA;

        memset(d, 0, 2048);
        d[0] = 1;
        memcpy(d + 1, "CD001", 5);
        d[6] = 1;
        dir_record(d + 156, LBA_ROOT, 2048, 1, "\0", 1);
    } else if (lba == LBA_ROOT) {
        u8 *d = raw + PC_CD_OFF_DATA;
        u32 off = 0;

        memset(d, 0, 2048);
        off += dir_record(d + off, LBA_ROOT, 2048, 1, "\0", 1);
        off += dir_record(d + off, LBA_ROOT, 2048, 1, "\1", 1);
        off += dir_record(d + off, LBA_TEST, TEST_SIZE, 0, "TEST.BIN;1", 10);
        off += dir_record(d + off, LBA_BIG, BIG_SECTORS * 2048, 0, "BIG.BIN;1", 9);
        off += dir_record(d + off, 12, 2048, 1, "SUBDIR", 6);
        (void)off;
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

static int write_file(const char *name, const void *data, size_t len) {
    FILE *f = fopen(path_of(name), "wb");
    int ok;

    if (f == NULL) {
        return -1;
    }
    ok = fwrite(data, 1, len, f) == len;
    return (fclose(f) == 0 && ok) ? 0 : -1;
}

static int write_text(const char *name, const char *text) {
    return write_file(name, text, strlen(text));
}

static int make_image(void) {
    FILE *f = fopen(path_of("disc.bin"), "wb");
    u8 raw[PC_CD_SECTOR_SIZE];
    s32 lba;

    if (f == NULL) {
        return -1;
    }
    for (lba = 0; lba < SECTORS; lba++) {
        build_raw(lba, raw);
        if (fwrite(raw, 1, sizeof(raw), f) != sizeof(raw)) {
            fclose(f);
            return -1;
        }
    }
    if (fclose(f) != 0) {
        return -1;
    }
    return write_text("disc.cue", "FILE \"disc.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n");
}

/* ---- logs ---- */

typedef struct {
    int kind;    /* 1 sync, 2 ready */
    u8 intr, r0, r1;
    uint64_t at;
} Ev;

static Ev evlog[512];
static int nlog;

static void push(int kind, u8 intr, const u8 *r) {
    if (nlog < 512) {
        evlog[nlog].kind = kind;
        evlog[nlog].intr = intr;
        evlog[nlog].r0 = r[0];
        evlog[nlog].r1 = r[1];
        evlog[nlog].at = pc_cd_now();
    }
    nlog++;
}

static void sync_cb(u8 intr, u8 *r) {
    push(1, intr, r);
}

static void ready_cb_plain(u8 intr, u8 *r) {
    push(2, intr, r);
}

/* a ready callback that takes the sector like the game does */
static int rd_whole;
static u8 rd_head[16][12];
static u8 rd_data[16][2048];
static int rd_n;

static void ready_cb_read(u8 intr, u8 *r) {
    push(2, intr, r);
    if (rd_n < 16) {
        if (rd_whole) {
            CdGetSector(rd_head[rd_n], 3);
        }
        CdGetSector(rd_data[rd_n], 0x200);
    }
    rd_n++;
}

static void reset_logs(void) {
    nlog = 0;
    rd_n = 0;
    memset(rd_head, 0, sizeof(rd_head));
    memset(rd_data, 0, sizeof(rd_data));
}

static void recover(void) {
    expecting = 0;
    (void)CdInit();
    reset_logs();
}

/* run the model one tick at a time until the drive has read `n` more sectors */
static void advance_sectors(u32 n) {
    PcCdStats s;
    u32 before, guard = 0;

    pc_cd_get_stats(&s);
    before = s.sectors_read;
    do {
        pc_cd_advance(1);
        pc_cd_get_stats(&s);
        if (++guard > 200000) {
            check(0, "advance_sectors: no progress", __LINE__);
            return;
        }
    } while (s.sectors_read < before + n);
}

static void pause_and_wait(u8 *res) {
    while (CdSync(1, res) == 0) {
    }
    while (CdControl(PC_CD_CMD_PAUSE, NULL, res) == 0) {
    }
    CHECK(CdSync(0, res) == 2);
}

/* ---- the tests ---- */

static void test_sha1(void) {
    static const char *const cases[][2] = {
        {"", "da39a3ee5e6b4b0d3255bfef95601890afd80709"},
        {"abc", "a9993e364706816aba3e25717850c26c9cd0d89d"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", "84983e441c3bd26ebaae4aa1f95129e5e54670f1"},
        {"abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
         "a49b2446a02c645bf419f995b67091253a04a259"},
    };
    uint8_t d[20];
    char hex[41];
    PcSha1 s;
    size_t i;
    char *million;

    /* the FIPS 180-4 / NIST example messages */
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        pc_sha1_init(&s);
        pc_sha1_update(&s, cases[i][0], strlen(cases[i][0]));
        pc_sha1_final(&s, d);
        pc_sha1_hex(d, hex);
        CHECK(strcmp(hex, cases[i][1]) == 0);
    }
    /* one million 'a', in odd-sized pieces */
    million = malloc(1000000);
    memset(million, 'a', 1000000);
    pc_sha1_init(&s);
    for (i = 0; i < 1000000;) {
        size_t n = 1 + (i * 7) % 129;

        if (n > 1000000 - i) {
            n = 1000000 - i;
        }
        pc_sha1_update(&s, million + i, n);
        i += n;
    }
    pc_sha1_final(&s, d);
    pc_sha1_hex(d, hex);
    CHECK(strcmp(hex, "34aa973cd4c4daa4f61eeb2bdbad27316534016f") == 0);
    free(million);
}

static void test_msf(void) {
    u8 mm, ss, ff, p[3];
    s32 lba;

    CHECK(pc_cd_to_bcd(0) == 0x00 && pc_cd_to_bcd(9) == 0x09 && pc_cd_to_bcd(10) == 0x10 && pc_cd_to_bcd(59) == 0x59 &&
          pc_cd_to_bcd(99) == 0x99);
    CHECK(pc_cd_from_bcd(0x00) == 0 && pc_cd_from_bcd(0x09) == 9 && pc_cd_from_bcd(0x10) == 10 && pc_cd_from_bcd(0x74) == 74);
    CHECK(pc_cd_bcd_valid(0x00) && pc_cd_bcd_valid(0x99) && pc_cd_bcd_valid(0x59));
    CHECK(!pc_cd_bcd_valid(0x0A) && !pc_cd_bcd_valid(0xA0) && !pc_cd_bcd_valid(0x1F) && !pc_cd_bcd_valid(0xFF));
    /* LBA = (MM*60 + SS)*75 + FF - 150 */
    CHECK(pc_cd_msf_to_lba(0, 2, 0) == 0);
    CHECK(pc_cd_msf_to_lba(0, 2, 1) == 1);
    CHECK(pc_cd_msf_to_lba(0, 0, 0) == -150);
    CHECK(pc_cd_msf_to_lba(1, 0, 0) == 4350);                /* 60 s * 75 - 150 */
    CHECK(pc_cd_msf_to_lba(74, 59, 74) == 337349);           /* (74*60 + 59) * 75 + 74 - 150 */
    CHECK(pc_cd_lba_to_msf(0, &mm, &ss, &ff) == 0 && mm == 0 && ss == 2 && ff == 0);
    CHECK(pc_cd_lba_to_msf(-150, &mm, &ss, &ff) == 0 && mm == 0 && ss == 0 && ff == 0);
    CHECK(pc_cd_lba_to_msf(4350, &mm, &ss, &ff) == 0 && mm == 1 && ss == 0 && ff == 0);
    CHECK(pc_cd_lba_to_msf(449849, &mm, &ss, &ff) == 0 && mm == 99 && ss == 59 && ff == 74);   /* 100*60*75 - 1 - 150 */
    CHECK(pc_cd_lba_to_msf(449850, &mm, &ss, &ff) == -1);
    CHECK(pc_cd_lba_to_msf(-151, &mm, &ss, &ff) == -1);
    for (lba = -150; lba < 449850; lba += 997) {
        CHECK(pc_cd_lba_to_msf(lba, &mm, &ss, &ff) == 0 && pc_cd_msf_to_lba(mm, ss, ff) == lba);
    }
    /* CdIntToPos / CdPosToInt: BCD of the absolute time */
    CHECK(CdIntToPos(0, p) == p && p[0] == 0x00 && p[1] == 0x02 && p[2] == 0x00);
    CdIntToPos(172, p);    /* 322 frames = 4 s 22 f */
    CHECK(p[0] == 0x00 && p[1] == 0x04 && p[2] == 0x22);
    CdIntToPos(4350, p);
    CHECK(p[0] == 0x01 && p[1] == 0x00 && p[2] == 0x00);
    CdIntToPos(449849, p);
    CHECK(p[0] == 0x99 && p[1] == 0x59 && p[2] == 0x74);
    CHECK(CdPosToInt(p) == 449849);
    p[0] = 0x00;
    p[1] = 0x02;
    p[2] = 0x01;
    CHECK(CdPosToInt(p) == 1);
    p[0] = 0x01;
    p[1] = 0x00;
    p[2] = 0x00;
    CHECK(CdPosToInt(p) == 4350);
    for (lba = 0; lba < 400000; lba += 1013) {
        CdIntToPos(lba, p);
        CHECK(CdPosToInt(p) == lba);
    }
    EXPECT_FATAL(CdIntToPos(-151, p), "outside");
    EXPECT_FATAL(CdIntToPos(449850, p), "outside");
}

static void test_cue(void) {
    PcCdCue cue;
    char err[PC_CD_ERR_SIZE];
    static const char *const good[][2] = {
        {"FILE \"a.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n", "a.bin"},
        {"FILE \"a.bin\" BINARY\r\nTRACK 01 MODE2/2352\r\nINDEX 01 00:00:00\r\n", "a.bin"},
        {"FILE \"a.bin\" BINARY\rTRACK 01 MODE2/2352\rINDEX 01 00:00:00\r", "a.bin"},
        {"FILE \"a\rb.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", "a\rb.bin"},
        {"FILE \"a\rb.bin\" BINARY\r\nTRACK 01 MODE2/2352\r\nINDEX 01 00:00:00\r\n", "a\rb.bin"},
        {"REM comment\n\nFILE \"my disc.bin\" BINARY\n\n  TRACK 1 MODE2/2352\n  INDEX 1 00:00:00", "my disc.bin"},
        {"file plain.bin binary\ntrack 01 mode2/2352\nindex 01 00:00:00\n", "plain.bin"},
    };
    static const struct {
        const char *text, *needle;
    } bad[] = {
        {"", "missing FILE"},
        {"FILE \"a\rb.bin\" BINARY\rTRACK 01 MODE2/2352\rINDEX 01 00:00:00\r", "expected FILE"},
        {"REM only\n", "missing FILE"},
        {"FILE \"a.bin\" BINARY\n", "missing TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\n", "missing INDEX"},
        {"FILE \"a.wav\" WAVE\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", "WAVE"},
        {"FILE \"a.bin\" BINARY\nFILE \"b.bin\" BINARY\n", "line 2: missing TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nTRACK 02 AUDIO\n", "line 3: missing INDEX 01"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE1/2352\nINDEX 01 00:00:00\n", "MODE1/2352"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2048\nINDEX 01 00:00:00\n", "MODE2/2048"},
        {"FILE \"a.bin\" BINARY\nTRACK 02 MODE2/2352\nINDEX 01 00:00:00\n", "expected TRACK 01"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 00 00:00:00\n", "missing INDEX 01"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:60:01\n", "expected INDEX"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 0:0:0\n", "expected INDEX 01 mm:ss:ff"},
        {"TRACK 01 MODE2/2352\n", "line 1: TRACK before FILE"},
        {"FILE \"a.bin\" BINARY\nINDEX 01 00:00:00\n", "line 2: INDEX before TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nPREGAP 00:02:00\n", "missing INDEX 01"},
        {"\"FILE a BINARY\n", "unterminated quote"},
        {"FILE \"a.bin BINARY\n", "expected FILE"},
        {"FILE \"a.bin\"\n", "expected FILE"},
        {"FILE \"\" BINARY\n", "empty name"},
        {"FILE \"a.bin\" BINARY extra\n", "expected FILE"},
    };
    size_t i;
    char *longline = malloc(1200);

    for (i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        CHECK(pc_cd_cue_parse(good[i][0], &cue, err, sizeof(err)) == 0);
        CHECK(strcmp(cue.file[0], good[i][1]) == 0);
    }
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        err[0] = 0;
        if (pc_cd_cue_parse(bad[i].text, &cue, err, sizeof(err)) == 0 || strstr(err, bad[i].needle) == NULL) {
            fprintf(stderr, "  cue case %zu: expected an error with \"%s\", got \"%s\"\n", i, bad[i].needle, err);
            CHECK(0);
        } else {
            CHECK(1);
        }
    }
    memset(longline, 'x', 1100);
    longline[1100] = 0;
    CHECK(pc_cd_cue_parse(longline, &cue, err, sizeof(err)) == -1 && strstr(err, "line 1: longer than") != NULL);
    free(longline);
}

static void test_paths(void) {
    static const struct {
        int windows;
        const char *cue, *bin, *expected;
    } cases[] = {
        {1, "D:\\music\\a.cue", "a.bin", "D:\\music\\a.bin"},
        {1, "D:/one\\two/a.cue", "sub\\a.bin", "D:/one\\two/sub\\a.bin"},
        {1, "D:/one\\two\\a.cue", "a.bin", "D:/one\\two\\a.bin"},
        {1, "D:/one/a.cue", "c:/a.bin", "c:/a.bin"},
        {1, "D:/one/a.cue", "C:\\a.bin", "C:\\a.bin"},
        {1, "D:/one/a.cue", "\\a.bin", "\\a.bin"},
        {1, "D:/one/a.cue", "\\\\host\\share\\a.bin", "\\\\host\\share\\a.bin"},
        {1, "\\\\host\\share\\a.cue", "a.bin", "\\\\host\\share\\a.bin"},
        {1, "a.cue", "C:a.bin", NULL},
        {1, "a.cue", "d:", NULL},
        {1, "d:a.cue", "a.bin", NULL},
        {0, "one/two\\a.cue", "c:\\a.bin", "one/c:\\a.bin"},
        {0, "one/a.cue", "\\a.bin", "one/\\a.bin"},
        {0, "one/a.cue", "C:a.bin", "one/C:a.bin"},
        {0, "one/a.cue", "/a.bin", "/a.bin"},
        {0, "one\\a.cue", "a.bin", "a.bin"},
    };
    char out[128];
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const char *expected = cases[i].expected;
        size_t size = expected ? strlen(expected) + 1 : sizeof(out);
        enum PcPathResult result = pc_path_beside(cases[i].cue, cases[i].bin, cases[i].windows, out, size);
        if (!expected) {
            CHECK(result == PC_PATH_DRIVE_RELATIVE);
        } else {
            CHECK(result == PC_PATH_OK && strcmp(out, expected) == 0);
            CHECK(pc_path_beside(cases[i].cue, cases[i].bin, cases[i].windows, out, size - 1) == PC_PATH_TOO_LONG);
        }
    }
#ifdef _WIN32
    char picked[PATH_MAX], err[PC_CD_ERR_SIZE];
    if (realpath(path_of("disc.cue"), picked) == NULL) {
        CHECK(0);
        return;
    }
    for (char *p = picked; *p; ++p) if (*p == '/') *p = '\\';
    PcCdImage *image = pc_cd_image_open(picked, err, sizeof(err));
    CHECK(image && pc_cd_image_sector_count(image) == SECTORS);
    pc_cd_image_close(image);
    /* An invented disc opens, then fails the launcher's identity check. */
    CHECK(pc_user_disc_check(picked, err, sizeof(err)) != 0);
    printf("picker path %s: %s\n", picked, err);
    CHECK(strcmp(err, "Cannot verify this disc. Choose Mega Man Legends (USA).") == 0);
    CHECK(write_text("relative.cue", "FILE \"D:disc.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_user_disc_check(path_of("relative.cue"), err, sizeof(err)) != 0 && strstr(err, "drive-relative FILE"));
#endif
}

static void test_image(void) {
    char err[PC_CD_ERR_SIZE];
    PcCdImage *img;
    u8 got[PC_CD_SECTOR_SIZE], want[PC_CD_SECTOR_SIZE];
    s32 lba;
    u8 *big = malloc(2353);
    char abs_cue[PATH_MAX + 200], abs_bin[PATH_MAX];

    img = pc_cd_image_open(path_of("disc.cue"), err, sizeof(err));
    CHECK(img != NULL);
    if (img == NULL) {
        fprintf(stderr, "  %s\n", err);
        free(big);
        return;
    }
    CHECK(pc_cd_image_sector_count(img) == SECTORS);
    for (lba = 0; lba < SECTORS; lba++) {
        build_raw(lba, want);
        CHECK(pc_cd_image_read(img, lba, got, err, sizeof(err)) == 0 && memcmp(got, want, sizeof(got)) == 0);
    }
    CHECK(pc_cd_image_read(img, SECTORS, got, err, sizeof(err)) == -1 && strstr(err, "past the end of the image (100 sectors)"));
    CHECK(pc_cd_image_read(img, SECTORS + 1000, got, err, sizeof(err)) == -1 && strstr(err, "past the end"));
    CHECK(pc_cd_image_read(img, -1, got, err, sizeof(err)) == -1 && strstr(err, "pregap"));
    CHECK(pc_cd_image_read(img, -150, got, err, sizeof(err)) == -1);
    pc_cd_image_close(img);

    /* Same independently built sectors under both ways to describe a lead-in. */
    const char *gaps[] = {"PREGAP 00:02:00", "INDEX 00 00:00:00", "PREGAP 00:00:00"};
    for (unsigned i = 0; i < sizeof(gaps) / sizeof(gaps[0]); ++i) {
        char sheet[512];
        snprintf(sheet, sizeof(sheet), "\xef\xbb\xbf" "CATALOG 1234567890123\nTITLE Test\nPERFORMER A\n"
                 "SONGWRITER A\nCDTEXTFILE text.cdt\nFILE disc.bin BINARY\nTRACK 01 MODE2/2352\n"
                 "ISRC USABC2300001\nFLAGS DCP\n%s\nINDEX 01 00:00:00\nPOSTGAP 00:01:00\n", gaps[i]);
        CHECK(write_text("metadata.cue", sheet) == 0);
        img = pc_cd_image_open(path_of("metadata.cue"), err, sizeof(err));
        CHECK(img != NULL);
        if (!img) continue;
        CHECK(pc_cd_image_sector_count(img) == SECTORS);
        for (lba = 0; lba < SECTORS; ++lba) {
            build_raw(lba, want);
            CHECK(pc_cd_image_read(img, lba, got, err, sizeof(err)) == 0 && !memcmp(got, want, sizeof(got)));
        }
        pc_cd_image_close(img);
    }

    /* failures of the open */
    CHECK(pc_cd_image_open(path_of("nothing.cue"), err, sizeof(err)) == NULL && strstr(err, "cannot open cue"));
    CHECK(write_text("nobin.cue", "FILE \"nobin.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("nobin.cue"), err, sizeof(err)) == NULL && strstr(err, "Cannot open BIN"));
    memset(big, 0, 2353);
    CHECK(write_file("odd.bin", big, 2353) == 0);
    CHECK(write_text("odd.cue", "FILE \"odd.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("odd.cue"), err, sizeof(err)) == NULL && strstr(err, "BIN size"));
    CHECK(write_file("empty.bin", big, 0) == 0);
    CHECK(write_text("empty.cue", "FILE \"empty.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("empty.cue"), err, sizeof(err)) == NULL && strstr(err, "BIN size"));
    CHECK(write_text("bad.cue", "FILE \"disc.bin\" BINARY\nTRACK 01 MODE1/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("bad.cue"), err, sizeof(err)) == NULL && strstr(err, "MODE1/2352"));
    /* an absolute FILE name is used as it is */
    CHECK(realpath(path_of("disc.bin"), abs_bin) != NULL);
    snprintf(abs_cue, sizeof(abs_cue), "FILE \"%s\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", abs_bin);
    CHECK(write_text("abs.cue", abs_cue) == 0);
    img = pc_cd_image_open(path_of("abs.cue"), err, sizeof(err));
    CHECK(img != NULL && pc_cd_image_sector_count(img) == SECTORS);
    pc_cd_image_close(img);
    free(big);
}

/* The test of the drive proper, through the libcd calls. */
static void test_drive_basics(void) {
    u8 res[8], mode, pos[4];
    uint64_t t0;
    char err[PC_CD_ERR_SIZE];
    CdlATV vol = {1, 2, 3, 4}, back;

    /* nothing works before CdInit, and CdInit needs an image */
    pc_cd_attach_image(NULL);
    EXPECT_FATAL(CdInit(), "no disc image");
    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    EXPECT_FATAL(CdControl(PC_CD_CMD_GETSTAT, NULL, res), "not initialised");
    EXPECT_FATAL(CdSync(1, res), "not initialised");
    pc_cd_attach_image(NULL);
    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);

    /* CdInit [R]: the library sends Getstat, Init, Demute: three first responses and Init's second (psx-spx: INT3 then INT2), the
     * call returns after the last, 3 * 1 + 1090 ticks (measured 1097.6: the model has no library CPU time) */
    t0 = pc_cd_now();
    CHECK(CdSyncCallback(sync_cb) == NULL);
    CHECK(CdSyncCallback(sync_cb) == sync_cb);
    CHECK(CdReadyCallback(ready_cb_plain) == NULL);
    reset_logs();
    CHECK(CdInit() == 1);
    CHECK(pc_cd_now() == t0 + 3 * PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);
    CHECK(nlog == 0);                              /* CdInit clears the callbacks first */
    CHECK(CdSyncCallback(sync_cb) == NULL);         /* ... so there was none */
    CHECK(CdReadyCallback(NULL) == NULL);
    memset(res, 0xEE, sizeof(res));
    CHECK(CdSync(1, res) == 2 && res[0] == PC_CD_STAT_MOTOR && res[1] == 0xEE);   /* CdlComplete, stat: motor on */
    CHECK(CdSync(0, res) == 2);
    CHECK(pc_cd_now() == t0 + 3 * PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);

    /* a command [R]: CdControl blocks until the command's first response, and the callback of a command that ends with it
     * runs inside the call, handed CdlComplete (2) although the response is an INT3 */
    reset_logs();
    mode = 0x20;
    t0 = pc_cd_now();
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControl(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS);
    CHECK(nlog == 1 && evlog[0].kind == 1 && evlog[0].intr == 2 && evlog[0].r0 == PC_CD_STAT_MOTOR);
    CHECK(evlog[0].at == t0 + PC_CD_ACK_TICKS);
    CHECK(res[0] == PC_CD_STAT_MOTOR && res[1] == 0xEE);
    CHECK(CdSync(1, res) == 2 && CdSync(0, res) == 2 && nlog == 1 && pc_cd_now() == t0 + PC_CD_ACK_TICKS);    /* CdSync repeats it */

    /* a command with a second response: CdControl returns after the INT3 (no callback), CdSync(1) polls move time by one
     * quantum each, and the INT2 is the completion */
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControl(PC_CD_CMD_PAUSE, NULL, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && nlog == 0 && res[0] == PC_CD_STAT_MOTOR);
    CHECK(PC_CD_PAUSE_SECOND_TICKS == 2 * PC_CD_POLL_TICKS);
    CHECK(CdSync(1, res) == 0 && pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_POLL_TICKS);           /* still in flight */
    CHECK(nlog == 0);
    CHECK(CdSync(1, res) == 2 && pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(nlog == 1 && evlog[0].intr == 2 && evlog[0].at == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);

    /* a command issued while one is in flight [R]: CdControl waits for the first one's last response (its callback runs),
     * then sends its own and waits for its first; it returns 1, never 0 */
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControl(PC_CD_CMD_PAUSE, NULL, res) == 1);
    CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS + PC_CD_ACK_TICKS);
    CHECK(nlog == 2 && evlog[0].intr == 2 && evlog[0].at == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(evlog[1].intr == 2 && evlog[1].at == pc_cd_now());
    CHECK(CdSync(0, res) == 2 && pc_cd_now() == evlog[1].at);

    /* CdControlB [R]: waits for the command's last response. A command with one response is the same as CdControl; Pause's
     * INT2 and its callback come inside the call */
    reset_logs();
    mode = 0x00;
    t0 = pc_cd_now();
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && nlog == 1 && evlog[0].intr == 2);
    mode = 0x20;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    reset_logs();
    t0 = pc_cd_now();
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(nlog == 1 && evlog[0].intr == 2 && evlog[0].at == pc_cd_now());
    CHECK(res[0] == PC_CD_STAT_MOTOR);
    CHECK(CdSync(1, res) == 2 && CdSync(0, res) == 2);

    /* errors: Setloc with an invalid BCD / out-of-range field is INT5 with (stat | 1, 10h), and the command is complete */
    {
        static const u8 badpos[4][3] = {{0x00, 0x02, 0x7A}, {0x00, 0x60, 0x00}, {0x00, 0x02, 0x75}, {0x1A, 0x00, 0x00}};
        int i;

        for (i = 0; i < 4; i++) {
            reset_logs();
            memcpy(pos, badpos[i], 3);
            CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
            CHECK(CdSync(1, res) == PC_CD_INT_ERROR);
            CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_ERROR) && res[1] == PC_CD_ERR_INVALID_ARG);
            CHECK(nlog == 1 && evlog[0].intr == 5 && evlog[0].r0 == 0x03 && evlog[0].r1 == 0x10);
        }
        /* the largest valid position is accepted (nothing reads it) */
        reset_logs();
        pos[0] = 0x99;
        pos[1] = 0x59;
        pos[2] = 0x74;
        CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1 && CdSync(1, res) == 2 && evlog[0].intr == 2);
    }

    /* CdMix stores the volumes for the audio path; [R] CdInit left the normal stereo mix, 0x80 0 0x80 0 */
    memset(&back, 0, sizeof(back));
    pc_cd_get_mix(&back);
    CHECK(back.val0 == 0x80 && back.val1 == 0 && back.val2 == 0x80 && back.val3 == 0);
    CdMix(&vol);
    pc_cd_get_mix(&back);
    CHECK(back.val0 == 1 && back.val1 == 2 && back.val2 == 3 && back.val3 == 4);
    EXPECT_FATAL(CdMix(NULL), "NULL");

    /* loud failures of the calls */
    EXPECT_FATAL(CdControl(0x19, NULL, res), "0x19");
    EXPECT_FATAL(CdControl(PC_CD_CMD_SETLOC, NULL, res), "parameter");
    mode = 0x01;
    EXPECT_FATAL(CdControl(PC_CD_CMD_SETMODE, &mode, res), "Setmode");
    mode = 0x10;
    EXPECT_FATAL(CdControlB(PC_CD_CMD_SETMODE, &mode, res), "Setmode");
    EXPECT_FATAL(CdSync(2, res), "mode 2");
    EXPECT_FATAL(CdGetSector(res, 1), "no sector");
    recover();
}

static void check_header(const u8 *head, s32 lba) {
    u8 raw[PC_CD_SECTOR_SIZE];

    build_raw(lba, raw);
    CHECK(memcmp(head, raw + PC_CD_OFF_HEADER, 12) == 0);
    CHECK(CdPosToInt((u8 *)head) == lba);
}

static void check_data(const u8 *data, s32 lba) {
    u8 raw[PC_CD_SECTOR_SIZE];

    build_raw(lba, raw);
    CHECK(memcmp(data, raw + PC_CD_OFF_DATA, 2048) == 0);
}

static void test_read_stream(void) {
    u8 res[8], mode, pos[4];
    uint64_t t_ack;
    u8 raw[PC_CD_SECTOR_SIZE], tail[280];

    /* whole-sector mode at single speed: Setmode 0x20, Setloc 20, ReadS */
    mode = PC_CD_MODE_WHOLE_SECTOR;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdSyncCallback(sync_cb);
    CdReadyCallback(ready_cb_read);
    rd_whole = 1;
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    t_ack = pc_cd_now();
    /* psx-spx, status code: Read is not set until the seek has completed: a Setloc is pending, so the drive seeks first and the
     * first response shows Seek, not Read. [R] Redux shows Read here (it has no seek state, Q5): psx-spx is definite, the model
     * keeps the Seek bit. The implicit seek lasts until the first sector, PC_CD_READ_FIRST_PERIODS periods after the first
     * response (Redux's delay before the first sector, whatever the distance; the model has no figure of its own) */
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(nlog == 1 && evlog[0].kind == 1 && evlog[0].intr == 2);           /* ReadS: INT3 completes the command (CdlComplete) */
    pc_cd_advance(PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X - 1);
    CHECK(nlog == 1 && rd_n == 0);
    pc_cd_advance(1);
    CHECK(nlog == 2 && rd_n == 1 && evlog[1].kind == 2 && evlog[1].intr == 1 && evlog[1].r0 == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    CHECK(evlog[1].at == t_ack + PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X);
    /* [R] the Setloc was a reposition: the second sector is PC_CD_REPOSITION_PERIODS periods after the first, then one apart */
    pc_cd_advance(PC_CD_REPOSITION_PERIODS * PC_CD_SECTOR_TICKS_1X - 1);
    CHECK(rd_n == 1);
    pc_cd_advance(1);
    CHECK(rd_n == 2 && evlog[2].at == evlog[1].at + PC_CD_REPOSITION_PERIODS * PC_CD_SECTOR_TICKS_1X);
    pc_cd_advance(PC_CD_SECTOR_TICKS_1X);
    CHECK(rd_n == 3 && evlog[3].at == evlog[2].at + PC_CD_SECTOR_TICKS_1X);
    check_header(rd_head[0], 20);
    check_header(rd_head[1], 21);
    check_header(rd_head[2], 22);
    check_data(rd_data[0], 20);
    check_data(rd_data[1], 21);
    check_data(rd_data[2], 22);
    /* the buffer is a 0x924-byte window from the header: 12 + 2048 taken, 280 bytes (EDC/ECC) are left, no more */
    EXPECT_FATAL(CdGetSector(tail, 71), "run past");
    recover();
    /* (CdInit cleared everything: do it again from the same state) */
    mode = PC_CD_MODE_WHOLE_SECTOR;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdReadyCallback(ready_cb_read);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    t_ack = pc_cd_now();
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    /* Getstat during the implicit seek (before the first sector): Seek, and the first sector is not moved by it; the INT1 of the
     * first sector shows Read, and so does a Getstat after it */
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(pc_cd_now() == t_ack + PC_CD_ACK_TICKS && rd_n == 0);
    /* m7-cdlag3: with the Seek bit hidden (pc_game --cd-timing cpu) the same moment shows Read, as Redux does, and the first sector
     * keeps its time; the setting is restored after */
    CHECK(pc_cd_set_seek_bit(0) == 1);
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    CHECK(pc_cd_set_seek_bit(1) == 0);
    CHECK(pc_cd_now() == t_ack + 2 * PC_CD_ACK_TICKS && rd_n == 0);
    pc_cd_advance(PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X - 2 * PC_CD_ACK_TICKS - 1);
    CHECK(rd_n == 0);
    pc_cd_advance(1);
    CHECK(rd_n == 1);
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));    /* the seek is over */
    CdGetSector(tail, 70);
    build_raw(20, raw);
    CHECK(memcmp(tail, raw + PC_CD_OFF_DATA + 2048, 280) == 0);    /* what follows the user data: the formula's EDC/ECC area */
    CHECK(PC_CD_OFF_DATA + 2048 + 280 == PC_CD_SECTOR_SIZE);
    EXPECT_FATAL(CdGetSector(tail, 1), "run past");
    recover();

    /* the read goes on where it was: no Setloc, no stall; the head is where the last sector was */
    mode = PC_CD_MODE_WHOLE_SECTOR | PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(40, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdSyncCallback(sync_cb);
    CdReadyCallback(ready_cb_read);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(2);                                     /* 40, 41 */
    CHECK(rd_n == 2);
    check_header(rd_head[0], 40);
    check_header(rd_head[1], 41);
    CHECK(evlog[2].at - evlog[1].at == PC_CD_REPOSITION_PERIODS * PC_CD_SECTOR_TICKS_2X);   /* double speed: 60 ticks a period */
    pause_and_wait(res);
    CHECK(res[0] == PC_CD_STAT_MOTOR);                       /* INT2: the read bit is gone */
    {
        int n = nlog;
        uint64_t before, t_sector;

        pc_cd_advance(10 * PC_CD_SECTOR_TICKS_1X);          /* paused: no more sectors */
        CHECK(nlog == n && rd_n == 2);
        /* GetlocP: track 1, index 1, relative 00:00:41 (LBA 41), absolute 00:02:41 (LBA + 150 frames). psx-spx: the index is the
         * subchannel Q index of the position, 01 inside the track's data, reading or not. [R] Redux says 00 when no read is
         * running (Q8); psx-spx is definite, so the model keeps 01 */
        memset(res, 0xEE, sizeof(res));
        CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
        CHECK(res[0] == 0x01 && res[1] == 0x01 && res[2] == 0x00 && res[3] == 0x00 && res[4] == 0x41 && res[5] == 0x00 &&
              res[6] == 0x02 && res[7] == 0x41);
        /* psx-spx, "Setloc, Read, Pause": a ReadS with no unprocessed Setloc after a Pause resumes at the most recently
         * received sector, "returning that sector once another time": 41 again, then 42. [R] Redux goes on with 42 instead
         * (Q5); psx-spx is definite, so the model repeats. The first response shows Read, the first sector comes
         * PC_CD_READ_FIRST_PERIODS periods after it and, a resume being no reposition, the next one period later */
        reset_logs();
        CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
        CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
        before = pc_cd_now();
        pc_cd_advance(PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_2X - 1);
        CHECK(rd_n == 0);
        pc_cd_advance(1);
        CHECK(rd_n == 1 && evlog[nlog - 1].kind == 2 && evlog[nlog - 1].at == before + PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_2X);
        check_header(rd_head[0], 41);
        t_sector = evlog[nlog - 1].at;
        /* a ReadS while the read is running "just continues": its deadlines do not move (42 comes 60 ticks after 41,
         * though the command was issued 10 ticks after 41 and answered 1 tick later). [R] Redux restarts the read, the
         * first sector 2 periods after the new response (Q5); psx-spx is definite, so the model keeps the deadline */
        pc_cd_advance(10);
        CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
        CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ) && pc_cd_now() == t_sector + 10 + PC_CD_ACK_TICKS);
        CHECK(rd_n == 1);
        pc_cd_advance(t_sector + PC_CD_SECTOR_TICKS_2X - pc_cd_now() - 1);
        CHECK(rd_n == 1);
        pc_cd_advance(1);
        CHECK(rd_n == 2 && evlog[nlog - 1].kind == 2 && evlog[nlog - 1].at == t_sector + PC_CD_SECTOR_TICKS_2X);
        check_header(rd_head[1], 42);
        pause_and_wait(res);
    }

    /* 0x800 mode: CdGetSector gives the user data from +24 on, and the buffer ends after it */
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(25, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    reset_logs();
    rd_whole = 0;
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(3);
    CHECK(rd_n == 3);
    check_data(rd_data[0], 25);
    check_data(rd_data[1], 26);
    check_data(rd_data[2], 27);
    EXPECT_FATAL(CdGetSector(tail, 1), "run past");
    recover();

    /* ReadN is read the same way */
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(26, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdReadyCallback(ready_cb_read);
    CHECK(CdControlB(PC_CD_CMD_READN, NULL, res) == 1);
    advance_sectors(1);
    CHECK(rd_n == 1);
    check_data(rd_data[0], 26);
    pause_and_wait(res);
    CdReadyCallback(NULL);
}

/* psx-spx "Init" (mode 20h after it), "Setloc, Read, Pause" (the explicit seek target, Pause during the seek) and the status
 * code (Seek, then Read) */
static void test_init_mode_and_seek_states(void) {
    u8 res[8], mode, pos[4];
    uint64_t t_ack;

    /* Init sets mode 20h: a read with no Setmode at all gives the whole sector, header first, after CdInit ... */
    CHECK(CdInit() == 1);
    reset_logs();
    CdSyncCallback(NULL);
    CdReadyCallback(ready_cb_read);
    rd_whole = 1;
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(1);
    CHECK(rd_n == 1);
    check_header(rd_head[0], 20);
    check_data(rd_data[0], 20);
    pause_and_wait(res);

    /* ... and a Setmode of 0 gives the 0x800 bytes of user data only: the buffer ends after them */
    mode = 0x00;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    reset_logs();
    rd_whole = 0;
    CdIntToPos(21, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(1);
    check_data(rd_data[0], 21);
    EXPECT_FATAL(CdGetSector(res, 1), "run past");
    recover();

    /* ... and CdReset(1) is an Init again: mode 20h, whatever Setmode said before */
    mode = 0x00;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(CdReset(1) == 1);
    CdReadyCallback(ready_cb_read);
    rd_whole = 1;
    reset_logs();
    CdIntToPos(22, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(1);
    check_header(rd_head[0], 22);
    check_data(rd_data[0], 22);
    pause_and_wait(res);

    /* [R] CdReset(0) runs the Init too (Getstat, Init, Demute, as CdInit does) and so sets the mode 20h again, only the
     * volumes are left alone */
    mode = 0x00;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(CdReset(0) == 1);
    CdReadyCallback(ready_cb_read);
    reset_logs();
    CdIntToPos(23, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(1);
    check_header(rd_head[0], 23);
    pause_and_wait(res);

    /* psx-spx, Read with a Setloc at the position the head is at (the next sector, 24): the Setloc is unprocessed, so the drive
     * seeks (to where it is) like for any other Setloc: the first response shows Seek ([R] Redux: Read, no seek state, Q5),
     * the first sector comes PC_CD_READ_FIRST_PERIODS periods after it, showing Read */
    mode = PC_CD_MODE_WHOLE_SECTOR;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    reset_logs();
    CdIntToPos(24, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    t_ack = pc_cd_now();
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    pc_cd_advance(PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X - 1);
    CHECK(rd_n == 0);
    pc_cd_advance(1);
    CHECK(rd_n == 1 && pc_cd_now() == t_ack + PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X);
    CHECK(evlog[nlog - 1].r0 == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    check_header(rd_head[0], 24);
    pause_and_wait(res);

    /* an explicit seek target is kept: Setloc + SeekP, then ReadS with no Setloc reads from the target (no Setloc is left
     * unprocessed: SeekP processed it) */
    reset_logs();
    CdIntToPos(50, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, NULL, res) == 1);
    CHECK(CdSync(0, res) == 2);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    advance_sectors(2);
    CHECK(rd_n == 2);
    check_header(rd_head[0], 50);
    check_header(rd_head[1], 51);
    pause_and_wait(res);

    /* psx-spx: SeekP is command 16h and stops a running read; 15h (SeekL) is not modelled (the game never sends it) */
    CHECK(PC_CD_CMD_SEEKP == 0x16);
    CdIntToPos(60, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CdIntToPos(70, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, NULL, res) == 1);
    CHECK(CdSync(0, res) == 2 && res[0] == PC_CD_STAT_MOTOR);    /* no read bit: the read was stopped */
    reset_logs();
    pc_cd_advance(5 * PC_CD_SECTOR_TICKS_1X);
    CHECK(rd_n == 0);
    EXPECT_FATAL(CdControl(0x15, NULL, res), "0x15");
    recover();

    /* [A] a Pause during the implicit seek cancels the read (Redux has no seek phase to try it in, Q5): no sector ever comes,
     * the head stays at the Setloc target, so a ReadS with no Setloc then starts there. The first response of that Pause still
     * shows the Seek bit (psx-spx: the first response shows what was in progress), the second shows neither. */
    CdReadyCallback(ready_cb_read);
    CdIntToPos(60, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(CdControl(PC_CD_CMD_PAUSE, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(CdSync(0, res) == 2 && res[0] == PC_CD_STAT_MOTOR);
    pc_cd_advance(10 * PC_CD_SECTOR_TICKS_1X);
    CHECK(rd_n == 0);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    rd_whole = 1;
    advance_sectors(1);
    CHECK(rd_n == 1);
    check_header(rd_head[0], 60);
    pause_and_wait(res);
    CdReadyCallback(NULL);
}

static PcCdXaSector seen[32];
static u8 seen_first[32][PC_CD_SECTOR_SIZE];
static int n_seen;
static void *sink_user_seen;

static void sink(const PcCdXaSector *s, void *user) {
    sink_user_seen = user;
    if (n_seen < 32) {
        seen[n_seen] = *s;
        memcpy(seen_first[n_seen], s->raw, PC_CD_SECTOR_SIZE);
    }
    n_seen++;
}

/* reads LBA 29..41 (13 sectors) in the given Setmode, with the Setfilter of (file, channel) */
static void read_audio_region(u8 mode, u8 file, u8 channel, PcCdStats *delta) {
    PcCdStats a, b;
    u8 res[8], pos[4], fc[2];

    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    fc[0] = file;
    fc[1] = channel;
    CHECK(CdControlB(PC_CD_CMD_SETFILTER, fc, res) == 1);
    CdIntToPos(LBA_AUDIO, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    reset_logs();
    n_seen = 0;
    CdSyncCallback(NULL);
    CdReadyCallback(ready_cb_read);
    rd_whole = 0;
    pc_cd_get_stats(&a);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(13);
    CdReadyCallback(NULL);
    CdSyncCallback(sync_cb);
    pause_and_wait(res);
    pc_cd_get_stats(&b);
    delta->sectors_read = b.sectors_read - a.sectors_read;
    delta->data_sectors = b.data_sectors - a.data_sectors;
    delta->xa_to_sink = b.xa_to_sink - a.xa_to_sink;
    delta->xa_filtered_out = b.xa_filtered_out - a.xa_filtered_out;
    delta->xa_default_drops = b.xa_default_drops - a.xa_default_drops;
}

static void test_xa_routing(void) {
    PcCdStats d;
    int i, k;
    static const s32 match12[5] = {31, 33, 35, 38, 40};          /* file 1 channel 2 among the real-time audio of 30..41 */
    static const s32 all_audio[11] = {30, 31, 32, 33, 34, 35, 37, 38, 39, 40, 41};
    int user_marker = 7;

    CHECK(pc_cd_set_xa_sink(sink, &user_marker) == NULL);

    /* Setmode 0xC8 (double speed, XA on, filter on), Setfilter file 1 channel 2: only those audio sectors reach the sink;
     * the other audio sectors are dropped; sector 36 (data) and 29 (audio without the real-time bit) are data: INT1 */
    read_audio_region(0xC8, 1, 2, &d);
    CHECK(d.sectors_read == 13 && d.data_sectors == 2 && d.xa_to_sink == 5 && d.xa_filtered_out == 6 && d.xa_default_drops == 0);
    CHECK(n_seen == 5 && sink_user_seen == &user_marker);
    for (i = 0; i < 5 && i < n_seen; i++) {
        u8 want[PC_CD_SECTOR_SIZE];

        CHECK(seen[i].lba == match12[i] && seen[i].file == 1 && seen[i].channel == 2 && seen[i].submode == 0x64 &&
              seen[i].coding == 0x01);
        build_raw(match12[i], want);
        CHECK(memcmp(seen_first[i], want, sizeof(want)) == 0);
    }
    CHECK(rd_n == 2);
    check_data(rd_data[0], 29);
    check_data(rd_data[1], 36);
    {
        int ready = 0;

        for (k = 0; k < nlog; k++) {
            ready += evlog[k].kind == 2;
        }
        CHECK(ready == 2);
    }

    /* the filter off: every real-time audio sector reaches the sink, in order */
    read_audio_region(0xC0, 1, 2, &d);
    CHECK(d.sectors_read == 13 && d.data_sectors == 2 && d.xa_to_sink == 11 && d.xa_filtered_out == 0);
    CHECK(n_seen == 11);
    for (i = 0; i < 11 && i < n_seen; i++) {
        CHECK(seen[i].lba == all_audio[i]);
    }

    /* another file and channel */
    read_audio_region(0xC8, 3, 2, &d);
    CHECK(d.xa_to_sink == 1 && d.xa_filtered_out == 10 && n_seen == 1 && seen[0].lba == 34);
    read_audio_region(0xC8, 7, 7, &d);
    CHECK(d.xa_to_sink == 0 && d.xa_filtered_out == 11 && d.data_sectors == 2 && n_seen == 0);

    /* psx-spx, data delivery: with the filter on (bit 3) and ADPCM off (bit 6 clear), the data path rejects every
     * audio+real-time sector whatever its file and channel: no sink, no INT1; the ordinary data sectors (29, 36) arrive.
     * [R] Redux raises INT1 for all 13 sectors in this mode (Q9); psx-spx is definite, so the model keeps its rule */
    read_audio_region(0x88, 1, 2, &d);
    CHECK(d.sectors_read == 13 && d.data_sectors == 2 && d.xa_to_sink == 0 && d.xa_filtered_out == 11 && n_seen == 0);
    CHECK(rd_n == 2);
    check_data(rd_data[0], 29);
    check_data(rd_data[1], 36);
    read_audio_region(0x88, 7, 7, &d);
    CHECK(d.sectors_read == 13 && d.data_sectors == 2 && d.xa_to_sink == 0 && d.xa_filtered_out == 11 && n_seen == 0);
    CHECK(rd_n == 2);

    /* XA off: the audio sectors are plain data sectors (0x800 bytes from +24), the filter does not apply */
    read_audio_region(0x80, 1, 2, &d);
    CHECK(d.sectors_read == 13 && d.data_sectors == 13 && d.xa_to_sink == 0 && d.xa_filtered_out == 0 && n_seen == 0);
    CHECK(rd_n == 13);
    for (i = 0; i < 13; i++) {
        check_data(rd_data[i], LBA_AUDIO + i);
    }

    /* no sink installed: counted and dropped */
    CHECK(pc_cd_set_xa_sink(NULL, NULL) == sink);
    read_audio_region(0xC8, 1, 2, &d);
    CHECK(d.xa_to_sink == 5 && d.xa_default_drops == 5 && n_seen == 0);
}

/* ---- the CPU data buffer survives a sector that does not go to it ---- */

/* CdGetSector `words` words in the 0x800 mode and compare them with the formula's user data of `lba` from byte `off`:
 * hand-derived, build_raw() is the formula */
static void take_check(s32 lba, u32 off, u32 words) {
    u8 raw[PC_CD_SECTOR_SIZE], got[2048];

    CdGetSector(got, (s32)words);
    build_raw(lba, raw);
    CHECK(off + words * 4 <= 2048 && memcmp(got, raw + PC_CD_OFF_DATA + off, words * 4) == 0);
}

static int ready_events(void) {
    int k, n = 0;

    for (k = 0; k < nlog && k < 512; k++) {
        n += evlog[k].kind == 2;
    }
    return n;
}

/* Setmode, Setfilter, Setloc, ReadS with a ready callback that does not touch the buffer (the data waits for the test) */
static void begin_read(u8 mode, u8 file, u8 channel, s32 lba) {
    u8 res[8], pos[4], fc[2];

    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    fc[0] = file;
    fc[1] = channel;
    CHECK(CdControlB(PC_CD_CMD_SETFILTER, fc, res) == 1);
    CdIntToPos(lba, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdSyncCallback(NULL);
    CdReadyCallback(ready_cb_plain);
    reset_logs();
    n_seen = 0;
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
}

/* psx-spx keeps ADPCM delivery apart from the CPU's data FIFO: a sector the decoder takes, or the data path rejects, is
 * no INT1 and does not touch what the last INT1 announced. Synthetic image: 29 is data (audio without real-time bit),
 * 30 is real-time audio file 1 channel 1, 31 file 1 channel 2, 32 file 2 channel 1, 36 data, 37 file 0 channel 0. */
static void test_buffer_survives(void) {
    PcCdStats a, b;
    u8 res[8], got[2048], pos[4];

    CHECK(pc_cd_set_xa_sink(sink, NULL) == NULL);

    /* a filtered-out sector (0xC8, ADPCM on, filter (7,7): 30 has no match) between the INT1 of 29 and the read */
    begin_read(0xC8, 7, 7, 29);
    advance_sectors(1);                                      /* 29: INT1 */
    CHECK(ready_events() == 1);
    take_check(29, 0, 4);                                    /* bytes 0..15 */
    pc_cd_get_stats(&a);
    advance_sectors(1);                                      /* 30: filtered out, no INT1 */
    pc_cd_get_stats(&b);
    CHECK(b.xa_filtered_out == a.xa_filtered_out + 1 && b.data_sectors == a.data_sectors && ready_events() == 1);
    take_check(29, 16, 4);                                   /* the cursor stayed: bytes 16..31 of 29, not of 30 */
    advance_sectors(2);                                      /* 31, 32 */
    CHECK(ready_events() == 1);
    take_check(29, 32, 0x200 - 8);                           /* the rest of 29 */
    EXPECT_FATAL(CdGetSector(got, 1), "run past");           /* and exactly the 2048 bytes of 29 */
    recover();

    /* the same, the whole sector deferred, the filter on with ADPCM off (0x88: the data path rejects all of them) */
    begin_read(0x88, 1, 2, 29);
    advance_sectors(1);
    pc_cd_get_stats(&a);
    advance_sectors(3);                                      /* 30, 31, 32 */
    pc_cd_get_stats(&b);
    CHECK(b.xa_filtered_out == a.xa_filtered_out + 3 && b.xa_to_sink == a.xa_to_sink && ready_events() == 1);
    take_check(29, 0, 0x200);
    recover();

    /* a sector sent to the XA sink: 0xC8 with filter (1,1): 30 goes to the sink, 31 and 32 are filtered out */
    begin_read(0xC8, 1, 1, 29);
    advance_sectors(1);
    take_check(29, 0, 8);                                    /* bytes 0..31 */
    advance_sectors(1);                                      /* 30: to the sink */
    CHECK(n_seen == 1 && seen[0].lba == 30 && ready_events() == 1);
    take_check(29, 32, 8);                                   /* bytes 32..63 of 29 */
    advance_sectors(2);
    take_check(29, 64, 0x200 - 16);
    recover();

    /* ... deferred entirely, filter off (0xC0): every real-time audio sector goes to the sink */
    begin_read(0xC0, 0, 0, 29);
    advance_sectors(1);
    advance_sectors(5);                                      /* 30..34 */
    CHECK(n_seen == 5 && seen[0].lba == 30 && seen[4].lba == 34 && ready_events() == 1);
    take_check(29, 0, 0x200);
    recover();

    /* no sink installed (counted and dropped): the same */
    CHECK(pc_cd_set_xa_sink(NULL, NULL) == sink);
    begin_read(0xC0, 0, 0, 29);
    advance_sectors(1);
    take_check(29, 0, 2);
    pc_cd_get_stats(&a);
    advance_sectors(2);
    pc_cd_get_stats(&b);
    CHECK(b.xa_default_drops == a.xa_default_drops + 2 && n_seen == 0);
    take_check(29, 8, 0x200 - 2);
    recover();
    CHECK(pc_cd_set_xa_sink(sink, NULL) == NULL);

    /* a filtered sector alone does not make a buffer: nothing was delivered yet, so CdGetSector is still refused */
    begin_read(0xC8, 7, 7, 35);
    advance_sectors(1);                                      /* 35 (file 1 channel 2): filtered out */
    EXPECT_FATAL(CdGetSector(got, 1), "no sector");
    /* then 36, a data sector, replaces the buffer and starts its cursor at 0; the audio after it leaves it alone */
    advance_sectors(1);
    CHECK(ready_events() == 1);
    take_check(36, 0, 2);
    advance_sectors(3);                                      /* 37, 38, 39 */
    take_check(36, 8, 0x200 - 2);
    recover();

    /* Pause in the middle of the stream, and a SeekP after it: the buffer and its cursor are untouched */
    begin_read(0xC8, 7, 7, 29);
    advance_sectors(1);
    take_check(29, 0, 2);
    advance_sectors(1);
    pause_and_wait(res);                                     /* more sectors may fall due before the Pause: all filtered */
    take_check(29, 8, 2);
    CdIntToPos(70, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, NULL, res) == 1);
    CHECK(CdSync(0, res) == 2);
    take_check(29, 16, 2);
    pc_cd_advance(1000);
    take_check(29, 24, 0x200 - 6);
    recover();

    /* a read error (past the end of the image) must not damage the buffer either: the sector is read into scratch */
    begin_read(0x80, 0, 0, SECTORS - 1);
    advance_sectors(1);                                      /* 99 */
    take_check(SECTORS - 1, 0, 4);
    EXPECT_FATAL(advance_sectors(1), "past the end of the image (100 sectors)");
    take_check(SECTORS - 1, 16, 0x200 - 4);
    recover();

    CHECK(pc_cd_set_xa_sink(NULL, NULL) == sink);
    CdReadyCallback(NULL);
}

/* [R] SeekP's second response (Q3): the head is at `from`, then SeekP goes to `to` (the game's way: the position goes to SeekP).
 * The library's Setloc comes first, so the SeekP's first response is one more PC_CD_ACK_TICKS away; the second comes `second`
 * ticks after it. */
static void check_seek(s32 from, s32 to, uint64_t second) {
    u8 res[8], pos[4];
    uint64_t t0;

    CdIntToPos(from, pos);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    reset_logs();
    CdIntToPos(to, pos);
    t0 = pc_cd_now();
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    CHECK(pc_cd_now() == t0 + 2 * PC_CD_ACK_TICKS + second);
    CHECK(nlog == 1 && evlog[0].intr == 2 && evlog[0].at == pc_cd_now());
}

/* A drive nothing has positioned (a freshly attached image, CdInit): a ReadS with no Setloc and no seek before it reads from the
 * start (LBA 0), and the head then has a position, so GetlocP stops answering zeros. [A] the original's behaviour in this state is
 * what `redux_libcd.py`'s `fresh` case measures (docs/pc-port.md, Q8). */
static void test_read_without_setloc(void) {
    u8 res[8], mode;
    char err[PC_CD_ERR_SIZE];
    int k;

    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    CHECK(CdInit() == 1);
    CdSyncCallback(sync_cb);
    CdReadyCallback(ready_cb_plain);
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    for (k = 0; k < 8; k++) {
        CHECK(res[k] == 0);                                     /* no position yet */
    }
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);         /* no Setloc, no SeekP */
    advance_sectors(3);                                         /* sectors 0, 1 and 2 are delivered */
    CHECK(ready_events() >= 3);
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    /* the head is at the last sector delivered: LBA n-1 as a time, the absolute one 150 frames on (track 1, index 1 while reading) */
    CHECK(res[0] == 0x01 && res[1] == 0x01);
    CHECK(res[2] == 0x00 && res[3] == 0x00 && res[4] <= 0x03);
    CHECK(res[5] == 0x00 && res[6] == 0x02 && res[7] == res[4]);
    CHECK(res[4] >= 0x02);                                      /* at least the third sector (LBA 2) was delivered */
    CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1);
    CHECK(CdSync(0, res) == 2);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);        /* paused: the position stays (index 0 is Redux's, not ours) */
    CHECK(res[0] == 0x01 && res[2] == 0x00 && res[3] == 0x00 && res[4] >= 0x02 && res[4] <= 0x04);
    CdReadyCallback(NULL);
    recover();
}

/* The ring loader's way (Cd_ring_read_start): ReadN with the position as its parameter and no Setloc before it. [R] Redux, probe case `readpos`
 * (docs/pc-port.md Q14): CdControl/CdControlB(ReadN|ReadS, pos) write Setloc then the read command, answer INT3 twice (1.0 and 2.4 ticks, the
 * pair SeekP's position gives, Q3; the model's 2 ticks as for SeekP) and the first sector delivered is the position's. The invalid position
 * is INT5 with no read: psx-spx's Setloc rule [P] (Q7: Redux answers INT3 and carries on). Play/SeekL are unsupported (param_count()). */
static void test_read_with_position(void) {
    u8 res[8], mode, pos[4];
    char err[PC_CD_ERR_SIZE];
    u32 t0;
    int cmd;

    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    CHECK(CdInit() == 1);
    CdSyncCallback(sync_cb);
    CdReadyCallback(ready_cb_plain);
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    for (cmd = 0; cmd < 2; cmd++) {
        u8 c = cmd == 0 ? PC_CD_CMD_READN : PC_CD_CMD_READS;
        int first;

        CdIntToPos(40 + 10 * cmd, pos);
        reset_logs();
        t0 = pc_cd_now();
        CHECK(CdControl(c, pos, res) == 1);
        CHECK(pc_cd_now() == t0 + 2 * PC_CD_ACK_TICKS);        /* the Setloc's response, then the read's (Q14: 2.4 measured, SeekP's pair) */
        advance_sectors(1);
        first = ready_events();
        CHECK(first >= 1);
        CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
        CHECK(res[0] == 0x01 && res[1] == 0x01);
        CHECK(res[4] == (cmd == 0 ? 0x40 : 0x50) && res[7] == res[4]);      /* the first sector read is the one asked for */
        CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1);
        CHECK(CdSync(0, res) == 2);
    }
    pos[0] = 0x00;
    pos[1] = 0x60;
    pos[2] = 0x00;
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READN, pos, res) == 1);
    CHECK(CdSync(1, res) == PC_CD_INT_ERROR && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_ERROR) && res[1] == PC_CD_ERR_INVALID_ARG);
    pc_cd_advance(10 * PC_CD_SECTOR_TICKS_2X);
    CHECK(ready_events() == 0);                                 /* no read started */
    CdReadyCallback(NULL);
    recover();
}

/* The CPU-time switch's charges (src/pc/runtime/cpu_time.h): nothing while it is off; on, tenths of a cycle carried to whole ticks, and a
 * counted charge (m7-inphase2, the threads' cost per GTE RTPT) the same as that many single charges. */
static void test_cpu_time(void) {
    uint64_t t0;

    pc_cpu_time_enable(0);
    t0 = pc_clock_now();
    pc_cpu_time_charge_n(1000, PC_CPU_RTPT_DECICYCLES);
    pc_cpu_time_charge(PC_CPU_TICK_DECICYCLES);
    CHECK(pc_clock_now() == t0);
    pc_cpu_time_enable(1);
    pc_cpu_time_charge_n(0, PC_CPU_RTPT_DECICYCLES);
    CHECK(pc_clock_now() == t0);
    pc_cpu_time_charge_n(55, 6840);                     /* 376,200: 9 ticks of 37,632 and 37,512 carried */
    CHECK(pc_clock_now() == t0 + 9);
    pc_cpu_time_charge(119);
    CHECK(pc_clock_now() == t0 + 9);
    pc_cpu_time_charge(1);                              /* the carry reaches a whole tick */
    CHECK(pc_clock_now() == t0 + 10);
    pc_cpu_time_enable(0);                              /* clears the carry */
    pc_cpu_time_enable(1);
    pc_cpu_time_charge(PC_CPU_TICK_DECICYCLES - 1);
    CHECK(pc_clock_now() == t0 + 10);
    pc_cpu_time_enable(0);
}

/* The stage set-up's charges (m7-cdphase1; cpu_time.h, the hooks in Stage_idx_hed_init, Light_bake_item_faces and Stage_image_set_stp_bits): nothing while the
 * model or the opt-in set-up switch is off; on, the operation counts of Clozer area 5's set-up (the PC's counts, equal to Redux's: 2,048 IDX records, 37,270 HED
 * compares, 2,302 calls, 5,456 skipped and 11,996 lit primitives, 4,026 zero and 4,166 nonzero halfwords) come to 2,173 ticks, within 5 of
 * the 2,177.2 Redux spent in the same segments (8,193,268 cycles), and Apple Market's to 1,249 (Redux 1,247.5). */
static void charge_stage_setup(u32 rec, u32 step, u32 item, u32 skip, u32 prim, u32 zero, u32 set) {
    u32 k;

    for (k = 0; k < rec; k++) pc_hook_cpu_idx_record();
    for (k = 0; k < step; k++) pc_hook_cpu_idx_hed_step();
    for (k = 0; k < item; k++) pc_hook_cpu_light_item();
    for (k = 0; k < skip; k++) pc_hook_cpu_light_skip();
    for (k = 0; k < prim; k++) pc_hook_cpu_light_prim();
    for (k = 0; k < zero; k++) pc_hook_cpu_mask_halfword(0);
    for (k = 0; k < set; k++) pc_hook_cpu_mask_halfword(1);
}

static void test_cpu_stage_setup(void) {
    uint64_t t0;

    CHECK(!pc_cpu_setup_charge_enabled());   /* off until enabled (pc_game enables it at start since m7-cdcharge5) */
    pc_cpu_time_enable(1);
    t0 = pc_clock_now();
    charge_stage_setup(2048, 37270, 2302, 5456, 11996, 4026, 4166);
    CHECK(pc_clock_now() == t0);   /* the model on, the set-up switch off: no charge */
    pc_cpu_setup_charge_enable(1);
    pc_cpu_time_enable(0);
    charge_stage_setup(2048, 37270, 2302, 5456, 11996, 4026, 4166);
    CHECK(pc_clock_now() == t0);   /* the switch on, the model off: no charge */
    pc_cpu_time_enable(1);
    charge_stage_setup(2048, 37270, 2302, 5456, 11996, 4026, 4166);
    CHECK(pc_clock_now() == t0 + 2173);
    pc_cpu_time_enable(0);
    pc_cpu_time_enable(1);
    t0 = pc_clock_now();
    charge_stage_setup(2048, 1638, 1628, 4306, 7956, 2440, 5752);
    CHECK(pc_clock_now() == t0 + 1249);
    pc_cpu_time_enable(0);
    pc_cpu_setup_charge_enable(0);
}

/* VSync(1) and the loop head's library calls under the switch (m7-inphase5/6): off, a VSync(1) is a whole tick and the library calls take
 * none; on, VSync(1) charges its 65 measured cycles (57 calls stay inside one tick, the 58th crosses it) and DrawSync(0)/(1) theirs. */
static void test_cpu_time_library(void) {
    uint64_t t0;
    int i;

    pc_cpu_time_enable(0);
    t0 = pc_clock_now();
    for (i = 0; i < 3; i++) {
        VSync(1);
    }
    CHECK(pc_clock_now() == t0 + 3);
    CHECK(DrawSync(0) == 0 && DrawSync(1) == 0);
    CHECK(pc_clock_now() == t0 + 3);
    pc_cpu_time_enable(1);                              /* the carry starts at 0 */
    t0 = pc_clock_now();
    for (i = 0; i < 57; i++) {                          /* 57 x 650 = 37,050 < 37,632 */
        VSync(1);
    }
    CHECK(pc_clock_now() == t0);
    VSync(1);                                           /* 37,700: one tick, 68 carried */
    CHECK(pc_clock_now() == t0 + 1);
    pc_cpu_time_enable(0);
    pc_cpu_time_enable(1);
    t0 = pc_clock_now();
    for (i = 0; i < 16; i++) {                          /* 16 x 2,310 = 36,960 */
        CHECK(DrawSync(0) == 0);
    }
    CHECK(pc_clock_now() == t0);
    CHECK(DrawSync(1) == 0);                            /* + 1,310 = 38,270: one tick */
    CHECK(pc_clock_now() == t0 + 1);
    pc_cpu_time_enable(0);
}

static void test_seek_and_reset(void) {
    u8 res[8], pos[4], mode;
    uint64_t t0;
    char err[PC_CD_ERR_SIZE];
    CdlATV vol = {1, 2, 3, 4}, back;

    /* a drive nothing has happened to: reopening the image is a power-on (the earlier tests moved the head, and CdInit keeps
     * the head's position [R]) */
    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    CHECK(CdInit() == 1);
    CdSyncCallback(sync_cb);
    CdReadyCallback(NULL);

    /* GetlocP before the head has a position (Init, no read or seek yet): all zero [R] */
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    CHECK(res[0] == 0 && res[1] == 0 && res[2] == 0 && res[3] == 0 && res[4] == 0 && res[5] == 0 && res[6] == 0 && res[7] == 0);
    CdIntToPos(60, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[0] == 0 && res[7] == 0);    /* a Setloc alone does not give one */
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControl(PC_CD_CMD_SEEKP, NULL, res) == 1);
    /* [R] the head is 60 sectors from where it was: the full time. psx-spx: the status shows Seek from the first response to
     * the second ([R] Redux shows no Seek bit in either, and the library holds a Getstat back until the seek is over, so the
     * window cannot be looked at there, Q3; the model follows psx-spx and a Getstat in it sees Seek) */
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK) && nlog == 0);
    CHECK(CdSync(0, res) == 2 && res[0] == PC_CD_STAT_MOTOR);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_SEEK_SECOND_TICKS);
    CHECK(nlog == 1 && evlog[0].intr == 2);                 /* one completion, at the second response */
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    CHECK(res[0] == 0x01 && res[1] == 0x01);                /* track 1, index 1 (psx-spx; [R] Redux: 00 when not reading) */
    CHECK(res[2] == 0x00 && res[3] == 0x00 && res[4] == 0x60 && res[5] == 0x00 && res[6] == 0x02 && res[7] == 0x60);

    /* the game passes SeekP the position to seek to (Cd_state_seek): the Setloc is implied; a bad one is INT5 */
    CdIntToPos(70, pos);
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControl(PC_CD_CMD_SEEKP, pos, res) == 1);
    /* a near seek: its second response came inside the call, but only the first (INT3, the seek under way) went through `result`
     * ([R] Q13); the second reached the sync callback, and CdSync reports it */
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK) && evlog[0].r0 == PC_CD_STAT_MOTOR);
    CHECK(pc_cd_now() == t0 + 2 * PC_CD_ACK_TICKS);        /* the Setloc's response, then SeekP's: [R] 2 ticks */
    CHECK(nlog == 1 && evlog[0].intr == 2);                /* 10 sectors from the head: the second response came with it */
    CHECK(CdSync(0, res) == 2);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    CHECK(res[2] == 0x00 && res[3] == 0x00 && res[4] == 0x70 && res[5] == 0x00 && res[6] == 0x02 && res[7] == 0x70);
    pos[0] = 0x00;
    pos[1] = 0x60;
    pos[2] = 0x00;
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    CHECK(CdSync(1, res) == PC_CD_INT_ERROR && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_ERROR) && res[1] == PC_CD_ERR_INVALID_ARG);
    CHECK(nlog == 1 && evlog[0].intr == 5);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[4] == 0x70);        /* the head did not move */

    /* [R] near and far: up to PC_CD_SEEK_NEAR_SECTORS (16) from the head the second response comes at once, from 17 on it
     * takes PC_CD_SEEK_SECOND_TICKS, forward or back, whatever the distance */
    check_seek(20000, 20000, PC_CD_SEEK_NEAR_TICKS);
    check_seek(20000, 20000 + PC_CD_SEEK_NEAR_SECTORS, PC_CD_SEEK_NEAR_TICKS);
    check_seek(20000, 20000 - PC_CD_SEEK_NEAR_SECTORS, PC_CD_SEEK_NEAR_TICKS);
    check_seek(20000, 20000 + PC_CD_SEEK_NEAR_SECTORS + 1, PC_CD_SEEK_SECOND_TICKS);
    check_seek(20000, 20000 - PC_CD_SEEK_NEAR_SECTORS - 1, PC_CD_SEEK_SECOND_TICKS);
    check_seek(20000, 200000, PC_CD_SEEK_SECOND_TICKS);
    check_seek(200000, 150, PC_CD_SEEK_SECOND_TICKS);

    /* a seek is a reposition: the second sector of a read that follows (no Setloc) comes PC_CD_REPOSITION_PERIODS periods late [R] */
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdIntToPos(30, pos);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    CdReadyCallback(ready_cb_plain);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(evlog[0].kind == 1);
    advance_sectors(2);
    CHECK(ready_events() == 2 && evlog[2].at - evlog[1].at == PC_CD_REPOSITION_PERIODS * PC_CD_SECTOR_TICKS_2X);
    CHECK(evlog[1].r0 == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    /* GetlocP while reading: index 1 */
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[0] == 0x01 && res[1] == 0x01);
    CdReadyCallback(NULL);
    recover();
    CdSyncCallback(sync_cb);

    /* CdReset(0) [R]: the library's Getstat, Init, Demute again, so the callbacks are gone, nothing is in flight or reading
     * and the mode is the Init's; the head's position and a Setloc still waiting survive it (Q4), and so do the volumes;
     * CdSync reports a completed command (2) */
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdReadyCallback(ready_cb_plain);
    CdMix(&vol);
    CdIntToPos(5000, pos);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    CHECK(CdSync(0, res) == 2);
    CdIntToPos(70, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);    /* left pending: nothing has processed it */
    t0 = pc_cd_now();
    reset_logs();
    CHECK(CdReset(0) == 1);
    CHECK(pc_cd_now() == t0 + 3 * PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);
    CHECK(CdSync(1, res) == 2);
    CHECK(CdSyncCallback(NULL) == NULL && CdReadyCallback(NULL) == NULL);
    pc_cd_get_mix(&back);
    CHECK(back.val0 == 1 && back.val1 == 2 && back.val2 == 3 && back.val3 == 4);
    pc_cd_advance(5 * PC_CD_SECTOR_TICKS_2X + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(nlog == 0);
    CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == PC_CD_STAT_MOTOR);    /* the drive accepts commands again */
    CHECK(CdSync(0, res) == 2);
    /* seek, CdReset(0), GetlocP: the position is still the sector sought to (5000), index 1 [R] */
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    CHECK(res[0] == 0x01 && res[1] == 0x01 && res[2] == 0x01 && res[3] == 0x06 && res[4] == 0x50 &&
          res[5] == 0x01 && res[6] == 0x08 && res[7] == 0x50);
    /* the Setloc still waiting is used by a ReadS with none of its own, at the Init's mode (single speed, no whole sector) */
    CdReadyCallback(ready_cb_plain);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    advance_sectors(1);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[4] == 0x70);    /* sector 70: it read from the pending Setloc */
    CdReadyCallback(NULL);
    pause_and_wait(res);
    /* CdReset(1) is the full initialisation: the same time, the volumes 0x80 0 0x80 0, and the same position */
    t0 = pc_cd_now();
    CHECK(CdReset(1) == 1);
    CHECK(pc_cd_now() == t0 + 3 * PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);
    pc_cd_get_mix(&back);
    CHECK(back.val0 == 0x80 && back.val1 == 0 && back.val2 == 0x80 && back.val3 == 0);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[4] == 0x70);
    /* CdInit keeps the position too, and takes the Setloc-less mode back to 0x20 */
    CHECK(CdInit() == 1);
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1 && res[0] == 0x01 && res[4] == 0x70);
}

/* ---- commands from inside callbacks [R] (Q12): the game's loader does it ---- */

/* The loader's result buffer is one static (Cd_result) passed to CdSync and to every CdControl; [R] Q13 the library writes the
 * command's first response through the pointer and no later one, so the buffer has to live until the call returns. */
static u8 lc_res[8];
static int lc_sectors, lc_last, lc_calls, lc_ret, lc_ring, lc_sync_n, lc_sync_intr, lc_sync_in_ready, lc_in_ready, lc_installed_after;
static u8 lc_stat, lc_first;

static void lc_sync(u8 intr, u8 *r) {
    lc_sync_n++;
    lc_sync_intr = intr;
    lc_sync_in_ready = lc_in_ready;
    lc_stat = r[0];
    CdSyncCallback(NULL);    /* Cd_sync_cb clears itself */
}

/* The shape of Cd_ready_cb_buffer (the sync callback installed, then `Cd_control_retry(Pause)`: `while (CdSync(1) == 0); while
 * (CdControl(...) == 0);`) and, with lc_ring, of Cd_ready_cb_ring (Pause first, the sync callback installed after the call). */
static void lc_ready(u8 intr, u8 *r) {
    (void)r;
    lc_in_ready = 1;
    if (intr == 1) {
        CdGetSector(rd_head[lc_sectors < 16 ? lc_sectors : 15], 3);
        CdGetSector(rd_data[lc_sectors < 16 ? lc_sectors : 15], 0x200);
    }
    lc_sectors++;
    if (lc_sectors == lc_last || intr != 1) {
        CdReadyCallback(NULL);
        if (!lc_ring) {
            CdSyncCallback(lc_sync);
        }
        while (CdSync(1, lc_res) == 0) {
        }
        do {
            lc_calls++;
            lc_ret = CdControl(PC_CD_CMD_PAUSE, NULL, lc_res);
        } while (lc_ret == 0);
        lc_first = lc_res[0];
        if (lc_ring) {
            CdSyncCallback(lc_sync);
            lc_installed_after = 1;
        }
    }
    lc_in_ready = 0;
}

/* One read of `last` sectors from `lba` the loader's way, to the end: Setloc, ReadS, the ready callback takes the sectors and at the
 * last one Pauses from inside itself, the Pause's INT2 and the sync callback come after it returned, nothing more is read. */
static void lc_read_once(s32 lba, int last, int ring) {
    u8 res[8], pos[4];
    uint64_t t_pause;
    PcCdStats st0, st1;
    int i;

    CdIntToPos(lba, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    reset_logs();
    lc_sectors = lc_calls = lc_ret = lc_sync_n = lc_sync_in_ready = lc_in_ready = lc_installed_after = 0;
    lc_last = last;
    lc_ring = ring;
    memset(lc_res, 0, sizeof(lc_res));
    CdSyncCallback(NULL);
    CdReadyCallback(lc_ready);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    while (lc_sectors < lc_last) {
        pc_cd_advance(1);
    }
    /* [R] the Pause's first response came inside the call, which returned 1 once (CdSync(1) found the drive idle), and the
     * persistent buffer holds that response: Pause's first response still shows the read in progress (psx-spx) */
    CHECK(lc_calls == 1 && lc_ret == 1 && lc_in_ready == 0);
    CHECK(lc_first == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ) && lc_res[0] == lc_first);
    CHECK(lc_installed_after == ring);
    CHECK(lc_sync_n == 0);                       /* its INT2, and so the sync callback, come after the ready callback returned */
    for (i = 0; i < last; i++) {
        check_header(rd_head[i], lba + i);
    }
    pc_cd_get_stats(&st0);
    memset(lc_res, 0xEE, sizeof(lc_res));
    t_pause = pc_cd_now();
    pc_cd_advance(PC_CD_PAUSE_SECOND_TICKS);
    CHECK(lc_sync_n == 1 && lc_sync_intr == 2 && lc_sync_in_ready == 0 && lc_stat == PC_CD_STAT_MOTOR);
    CHECK(pc_cd_now() == t_pause + PC_CD_PAUSE_SECOND_TICKS);
    /* [R] Q13: the INT2's bytes went to the sync callback (lc_stat), not through the pointer of the Pause call */
    for (i = 0; i < 8; i++) {
        CHECK(lc_res[i] == 0xEE);
    }
    pc_cd_advance(10 * PC_CD_SECTOR_TICKS_2X);
    pc_cd_get_stats(&st1);
    CHECK(st1.sectors_read == st0.sectors_read && lc_sectors == last);    /* no INT1 after a Pause */
    CHECK(CdSync(1, res) == 2);
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == PC_CD_STAT_MOTOR);
}

/* a sync callback that issues commands itself, bounded: the first level issues CdControl and CdControlB (Getstat), whose own
 * callbacks (the second level) do nothing */
enum { NE_BEGIN = 1, NE_NESTED, NE_RET_CONTROL, NE_RET_CONTROL_B, NE_END };
static u8 nest_res[8];
static int nest_level, nest_max, nest_log[16], nest_n, nest_ret[2], nest_intr[4], nest_ni;
static u8 nest_stat[4];

static void nest_note(int code) {
    if (nest_n < 16) {
        nest_log[nest_n] = code;
    }
    nest_n++;
}

static void nest_cb(u8 intr, u8 *r) {
    nest_level++;
    if (nest_level > nest_max) {
        nest_max = nest_level;
    }
    if (nest_ni < 4) {
        nest_intr[nest_ni] = intr;
        nest_stat[nest_ni] = r[0];
        nest_ni++;
    }
    if (nest_level == 1) {
        nest_note(NE_BEGIN);
        nest_ret[0] = CdControl(PC_CD_CMD_GETSTAT, NULL, nest_res);
        nest_note(NE_RET_CONTROL);
        nest_ret[1] = CdControlB(PC_CD_CMD_GETSTAT, NULL, nest_res);
        nest_note(NE_RET_CONTROL_B);
        nest_note(NE_END);
    } else {
        nest_note(NE_NESTED);
    }
    nest_level--;
}

static void test_callback_commands(void) {
    u8 res[8], mode, pos[4];
    static const int order[] = {NE_BEGIN, NE_NESTED, NE_RET_CONTROL, NE_NESTED, NE_RET_CONTROL_B, NE_END};
    int i;

    mode = PC_CD_MODE_WHOLE_SECTOR | PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    /* the buffer loader, one read to its end (Cd_ready_cb_buffer), then a second Setloc/ReadS the same way, then the ring loader's
     * order (Cd_ready_cb_ring: the sync callback installed after the Pause call), then the buffer loader again: every callback the
     * previous read left behind (ready callback dropped, sync callback cleared itself) must not disturb the next */
    lc_read_once(60, 3, 0);
    lc_read_once(30, 2, 0);
    lc_read_once(20, 4, 1);
    lc_read_once(80, 2, 0);

    /* the error path of the same callbacks: an INT5 where the ready callback expects a sector ([R] the model's reads never
     * fail, so the callback is called by hand with the error; its commands then go through the model all the same) */
    CdSyncCallback(NULL);
    lc_sectors = lc_calls = lc_sync_n = lc_in_ready = 0;
    lc_last = 100;
    lc_ring = 0;
    lc_ready(PC_CD_INT_ERROR, res);
    CHECK(lc_calls == 1 && lc_ret == 1);
    CHECK(CdSync(0, res) == 2);
    CHECK(lc_sync_n == 1 && lc_sync_intr == 2 && lc_stat == PC_CD_STAT_MOTOR);

    /* a sync callback that issues CdControl and CdControlB itself (nesting, [R] Q12): the Setloc's last response runs it (level 1);
     * each command of its own ends with its first response (Getstat), whose callback runs inside the call (level 2), before the call
     * returns 1; then the outer callback finishes */
    CdIntToPos(10, pos);
    memset(nest_res, 0xEE, sizeof(nest_res));
    nest_level = nest_max = nest_n = nest_ni = 0;
    CdSyncCallback(nest_cb);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(nest_n == 6 && nest_max == 2 && nest_level == 0);
    for (i = 0; i < 6; i++) {
        CHECK(nest_log[i] == order[i]);
    }
    CHECK(nest_ret[0] == 1 && nest_ret[1] == 1);
    CHECK(nest_ni == 3 && nest_intr[0] == 2 && nest_intr[1] == 2 && nest_intr[2] == 2);
    CHECK(nest_stat[0] == PC_CD_STAT_MOTOR && nest_stat[1] == PC_CD_STAT_MOTOR && nest_res[0] == PC_CD_STAT_MOTOR);
    /* and a later callback still works: the next command's callback arrives once, with its interrupt, after the nesting */
    CdSyncCallback(sync_cb);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1);
    CHECK(nlog == 1 && evlog[0].kind == 1 && evlog[0].intr == 2 && evlog[0].r0 == PC_CD_STAT_MOTOR);
    CdSyncCallback(NULL);
}

static void ctl_cb(u8 intr, u8 *r) {
    (void)intr;
    CdControl(PC_CD_CMD_GETSTAT, NULL, r);
}

static void test_bounds(void) {
    u8 mode = 0x20, res[8];
    u8 pos[4];

    /* a callback that starts what calls itself again ends in a loud failure, not in a stack overflow: every Getstat's own
     * sync callback issues the next one, PC_CD_NEST_LIMIT deep */
    CdSyncCallback(ctl_cb);
    EXPECT_FATAL(CdControl(PC_CD_CMD_SETMODE, &mode, res), "nested");
    recover();
    CdSyncCallback(NULL);

    /* reading past the end of the image, and into the pregap */
    CdIntToPos(SECTORS - 2, pos);
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdReadyCallback(ready_cb_plain);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(2);                                       /* 98 and 99 are there */
    EXPECT_FATAL(advance_sectors(1), "past the end of the image (100 sectors)");
    recover();
    mode = 0x20;
    pos[0] = pos[1] = pos[2] = 0;                              /* 00:00:00 is LBA -150, the pregap */
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    EXPECT_FATAL(advance_sectors(1), "pregap");
    recover();
}

static void test_hle_and_iso(void) {
    char err[PC_CD_ERR_SIZE];
    PcCdIsoFile f;
    u8 *buf, *want;
    uint8_t d1[20], d2[20];
    PcSha1 s;
    s32 i;
    char hex1[41], hex2[41];

    CHECK(pc_cd_iso_find("TEST.BIN", &f, err, sizeof(err)) == 0);
    CHECK(f.lba == LBA_TEST && f.size == TEST_SIZE);
    CHECK(pc_cd_iso_find("test.bin", &f, err, sizeof(err)) == 0 && f.lba == LBA_TEST);
    CHECK(pc_cd_iso_find("BIG.BIN", &f, err, sizeof(err)) == 0 && f.lba == LBA_BIG && f.size == BIG_SECTORS * 2048);
    CHECK(pc_cd_iso_find("MISSING.BIN", &f, err, sizeof(err)) == -1 && strstr(err, "not in the root directory"));
    CHECK(pc_cd_iso_find("SUBDIR", &f, err, sizeof(err)) == -1);      /* a directory is not a file */

    /* the file as the HLE reads it (a ring of 10 slots, 30 sectors) against the formula's user data */
    buf = malloc(BIG_SECTORS * 2048);
    want = malloc(BIG_SECTORS * 2048);
    CHECK(pc_cd_hle_read(LBA_BIG, BIG_SECTORS, buf, err, sizeof(err)) == 0);
    for (i = 0; i < BIG_SECTORS; i++) {
        u8 raw[PC_CD_SECTOR_SIZE];

        build_raw(LBA_BIG + i, raw);
        memcpy(want + (size_t)i * 2048, raw + PC_CD_OFF_DATA, 2048);
    }
    pc_sha1_init(&s);
    pc_sha1_update(&s, buf, BIG_SECTORS * 2048);
    pc_sha1_final(&s, d1);
    pc_sha1_init(&s);
    pc_sha1_update(&s, want, BIG_SECTORS * 2048);
    pc_sha1_final(&s, d2);
    pc_sha1_hex(d1, hex1);
    pc_sha1_hex(d2, hex2);
    CHECK(strcmp(hex1, hex2) == 0);
    CHECK(memcmp(buf, want, BIG_SECTORS * 2048) == 0);

    /* the wrong LBA gives other bytes (and so another hash) */
    CHECK(pc_cd_hle_read(LBA_BIG + 1, BIG_SECTORS, buf, err, sizeof(err)) == 0);
    pc_sha1_init(&s);
    pc_sha1_update(&s, buf, BIG_SECTORS * 2048);
    pc_sha1_final(&s, d1);
    pc_sha1_hex(d1, hex1);
    CHECK(strcmp(hex1, hex2) != 0);

    /* TEST.BIN's bytes: the five sectors cut to its size */
    CHECK(pc_cd_hle_read(LBA_TEST, TEST_SECTORS, buf, err, sizeof(err)) == 0);
    for (i = 0; i < TEST_SECTORS; i++) {
        u8 raw[PC_CD_SECTOR_SIZE];

        build_raw(LBA_TEST + i, raw);
        CHECK(memcmp(buf + (size_t)i * 2048, raw + PC_CD_OFF_DATA, 2048) == 0);
    }

    /* reading past the end is loud, not short */
    EXPECT_FATAL(pc_cd_hle_read(SECTORS - 5, 10, buf, err, sizeof(err)), "past the end");
    recover();
    free(buf);
    free(want);
}

int pc_exetest(const char *workdir, int *checks);     /* exetest.c */
int pc_ramhash_scenario(int argc, char **argv);       /* exetest.c: --ramhash-scenario, driven by tests/test_ramhash_scenario.py */

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "build/pc/cdtest-work";
    struct stat st;

    if (argc > 1 && strcmp(argv[1], "--ramhash-scenario") == 0) {
        return pc_ramhash_scenario(argc, argv);
    }

    snprintf(work, sizeof(work), "%s", dir);
    if (mkdir(work, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "pc-cdtest: cannot create %s: %s\n", work, strerror(errno));
        printf("pc-cdtest: FAIL (cannot create the work directory %s)\n", work);
        return 1;
    }
    if (stat(work, &st) != 0 || !S_ISDIR(st.st_mode) || make_image() != 0) {
        fprintf(stderr, "pc-cdtest: cannot write the synthetic image under %s\n", work);
        printf("pc-cdtest: FAIL (cannot write the synthetic image under %s)\n", work);
        return 1;
    }
    ps1_set_fatal_hook(on_fatal);

    test_sha1();
    test_msf();
    test_cue();
    test_paths();
    test_image();
    if (argc == 3 && strcmp(argv[argc - 1], "--image-only") == 0) {
        printf("pc-cdtest image: %s (%d failures in %d checks)\n", n_failed ? "FAIL" : "PASS", n_failed, n_checks);
        return n_failed != 0;
    }
    test_drive_basics();
    test_read_stream();
    test_init_mode_and_seek_states();
    test_xa_routing();
    test_buffer_survives();
    test_read_without_setloc();
    test_read_with_position();
    test_seek_and_reset();
    test_callback_commands();
    test_bounds();
    test_hle_and_iso();
    test_cpu_time();
    test_cpu_stage_setup();
    test_cpu_time_library();
    {
        int exe_checks = 0;

        n_failed += pc_exetest(work, &exe_checks);
        n_checks += exe_checks;
    }

    if (n_failed != 0) {
        printf("pc-cdtest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-cdtest: PASS (%d checks; synthetic image of %d sectors)\n", n_checks, SECTORS);
    return 0;
}
