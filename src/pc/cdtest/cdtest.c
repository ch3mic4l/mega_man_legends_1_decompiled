/* Test of the PC CD layer (`make pc-test`): the CUE/BIN reader, the libcd calls over the drive model, the XA routing, the
 * HLE read and the ISO 9660 walk, on a synthetic disc image built here from a formula. No SDL3, no game code, no game
 * data. Every expected value comes from the image's construction or from psx-spx's formats (see the comments), not
 * from running the code under test. Prints one summary line; exit 0 if every check passed, 1 otherwise.
 *
 *     pc_cdtest [WORKDIR]      (default build/pc/cdtest-work, created if missing; the image files go there) */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "cd_iso.h"
#include "cd_model.h"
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
        {"REM comment\n\nFILE \"my disc.bin\" BINARY\n\n  TRACK 1 MODE2/2352\n  INDEX 1 00:00:00", "my disc.bin"},
        {"file plain.bin binary\ntrack 01 mode2/2352\nindex 01 00:00:00\n", "plain.bin"},
    };
    static const struct {
        const char *text, *needle;
    } bad[] = {
        {"", "missing FILE"},
        {"REM only\n", "missing FILE"},
        {"FILE \"a.bin\" BINARY\n", "missing TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\n", "missing INDEX"},
        {"FILE \"a.wav\" WAVE\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", "WAVE"},
        {"FILE \"a.bin\" BINARY\nFILE \"b.bin\" BINARY\n", "line 2: a second FILE"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nTRACK 02 AUDIO\n", "line 3: a second TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE1/2352\nINDEX 01 00:00:00\n", "MODE1/2352"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2048\nINDEX 01 00:00:00\n", "MODE2/2048"},
        {"FILE \"a.bin\" BINARY\nTRACK 02 MODE2/2352\nINDEX 01 00:00:00\n", "only track 1"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 00 00:00:00\n", "only INDEX 01"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:01\n", "00:00:01 is not supported"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 0:0:0\n", "expected INDEX 01 mm:ss:ff"},
        {"TRACK 01 MODE2/2352\n", "line 1: TRACK before FILE"},
        {"FILE \"a.bin\" BINARY\nINDEX 01 00:00:00\n", "line 2: INDEX before TRACK"},
        {"FILE \"a.bin\" BINARY\nTRACK 01 MODE2/2352\nPREGAP 00:02:00\n", "unsupported command \"PREGAP\""},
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
        CHECK(strcmp(cue.file, good[i][1]) == 0);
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

    /* failures of the open */
    CHECK(pc_cd_image_open(path_of("nothing.cue"), err, sizeof(err)) == NULL && strstr(err, "cannot open cue"));
    CHECK(write_text("nobin.cue", "FILE \"nobin.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("nobin.cue"), err, sizeof(err)) == NULL && strstr(err, "cannot open the image"));
    memset(big, 0, 2353);
    CHECK(write_file("odd.bin", big, 2353) == 0);
    CHECK(write_text("odd.cue", "FILE \"odd.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("odd.cue"), err, sizeof(err)) == NULL && strstr(err, "not a whole number"));
    CHECK(write_file("empty.bin", big, 0) == 0);
    CHECK(write_text("empty.cue", "FILE \"empty.bin\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n") == 0);
    CHECK(pc_cd_image_open(path_of("empty.cue"), err, sizeof(err)) == NULL && strstr(err, "not a whole number"));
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

    /* CdInit: Init's INT3 after the ack time, its INT2 after the second-response time (psx-spx: INT3 then INT2) */
    t0 = pc_cd_now();
    CHECK(CdSyncCallback(sync_cb) == NULL);
    CHECK(CdSyncCallback(sync_cb) == sync_cb);
    CHECK(CdReadyCallback(ready_cb_plain) == NULL);
    reset_logs();
    CHECK(CdInit() == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);
    CHECK(nlog == 0);                              /* CdInit clears the callbacks first */
    CHECK(CdSyncCallback(sync_cb) == NULL);         /* ... so there was none */
    CHECK(CdReadyCallback(NULL) == NULL);
    memset(res, 0xEE, sizeof(res));
    CHECK(CdSync(1, res) == 2 && res[0] == PC_CD_STAT_MOTOR && res[1] == 0xEE);   /* CdlComplete, stat: motor on */
    CHECK(CdSync(0, res) == 2);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);

    /* a command: nothing runs inside CdControl; busy polls move time by one quantum */
    reset_logs();
    mode = 0x20;
    t0 = pc_cd_now();
    memset(res, 0xEE, sizeof(res));
    CHECK(CdControl(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(nlog == 0 && pc_cd_now() == t0 && res[0] == 0xEE);
    CHECK(CdSync(1, res) == 0 && pc_cd_now() == t0 + PC_CD_POLL_TICKS);           /* still in flight */
    CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res) == 0 && pc_cd_now() == t0 + 2 * PC_CD_POLL_TICKS);
    CHECK(nlog == 0);
    pc_cd_advance(PC_CD_ACK_TICKS - 3);            /* one tick before the response */
    CHECK(nlog == 0 && pc_cd_now() == t0 + PC_CD_ACK_TICKS - 1);
    CHECK(CdSync(1, res) == PC_CD_INT_ACK);        /* this poll's tick delivers it: INT3, the command's last response */
    CHECK(nlog == 1 && evlog[0].kind == 1 && evlog[0].intr == 3 && evlog[0].r0 == PC_CD_STAT_MOTOR);
    CHECK(evlog[0].at == t0 + PC_CD_ACK_TICKS);
    CHECK(res[0] == PC_CD_STAT_MOTOR && res[1] == 0xEE);
    CHECK(CdSync(1, res) == 3 && CdSync(0, res) == 3 && nlog == 1);               /* CdSync repeats the last one */

    /* CdControlB: waits for the first response only */
    reset_logs();
    mode = 0x00;
    t0 = pc_cd_now();
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && nlog == 1 && evlog[0].intr == 3);
    mode = 0x20;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);

    /* Pause: INT3 (not a completion: no CdSyncCallback), INT2 after the second-response time (completion) */
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && nlog == 0 && res[0] == PC_CD_STAT_MOTOR);
    CHECK(CdSync(1, res) == 0);
    CHECK(CdSync(0, res) == 2);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(nlog == 1 && evlog[0].intr == 2 && evlog[0].at == t0 + PC_CD_ACK_TICKS + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(res[0] == PC_CD_STAT_MOTOR);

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
        CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1 && CdSync(1, res) == 3 && evlog[0].intr == 3);
    }

    /* CdMix stores the volumes for the audio path */
    memset(&back, 0, sizeof(back));
    pc_cd_get_mix(&back);
    CHECK(back.val0 == 0 && back.val1 == 0 && back.val2 == 0 && back.val3 == 0);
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
    /* psx-spx, status code: Read is not set until the seek has completed: the head had to move (Init leaves it at
     * LBA 0, Setloc says 20), so the first response shows Seek */
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(nlog == 1 && evlog[0].kind == 1 && evlog[0].intr == 3);           /* ReadS: INT3 completes the command */
    /* the first sector: after the seek (Setloc moved the head) and one sector period; then one period apart */
    pc_cd_advance(PC_CD_READ_SEEK_TICKS + PC_CD_SECTOR_TICKS_1X - 1);
    CHECK(nlog == 1 && rd_n == 0);
    pc_cd_advance(1);
    CHECK(nlog == 2 && rd_n == 1 && evlog[1].kind == 2 && evlog[1].intr == 1 && evlog[1].r0 == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    CHECK(evlog[1].at == t_ack + PC_CD_READ_SEEK_TICKS + PC_CD_SECTOR_TICKS_1X);
    pc_cd_advance(PC_CD_SECTOR_TICKS_1X);
    pc_cd_advance(PC_CD_SECTOR_TICKS_1X);
    CHECK(rd_n == 3 && evlog[2].at == evlog[1].at + PC_CD_SECTOR_TICKS_1X && evlog[3].at == evlog[1].at + 2 * PC_CD_SECTOR_TICKS_1X);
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
    /* Getstat during the implicit seek: Seek; once it is over (PC_CD_READ_SEEK_TICKS after the first response) and
     * before the first sector: Read */
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(pc_cd_now() == t_ack + PC_CD_ACK_TICKS);
    pc_cd_advance(PC_CD_READ_SEEK_TICKS - PC_CD_ACK_TICKS);
    CHECK(pc_cd_now() == t_ack + PC_CD_READ_SEEK_TICKS && rd_n == 0);
    CHECK(CdControlB(PC_CD_CMD_GETSTAT, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    pc_cd_advance(PC_CD_SECTOR_TICKS_1X - PC_CD_ACK_TICKS);    /* the first sector is one period after the seek's end */
    CHECK(rd_n == 1);
    CdGetSector(tail, 70);
    build_raw(20, raw);
    CHECK(memcmp(tail, raw + PC_CD_OFF_DATA + 2048, 280) == 0);    /* what follows the user data: the formula's EDC/ECC area */
    CHECK(PC_CD_OFF_DATA + 2048 + 280 == PC_CD_SECTOR_SIZE);
    EXPECT_FATAL(CdGetSector(tail, 1), "run past");
    recover();

    /* the read goes on where it was: no Setloc, no seek time; the head is where the last sector was */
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
    CHECK(evlog[2].at - evlog[1].at == PC_CD_SECTOR_TICKS_2X);      /* double speed: 60 ticks */
    pause_and_wait(res);
    CHECK(res[0] == PC_CD_STAT_MOTOR);                       /* INT2: the read bit is gone */
    {
        int n = nlog;
        uint64_t before, t_sector;

        pc_cd_advance(10 * PC_CD_SECTOR_TICKS_1X);          /* paused: no more sectors */
        CHECK(nlog == n && rd_n == 2);
        /* GetlocP: track 1, index 1, relative 00:00:41 (LBA 41), absolute 00:02:41 (LBA + 150 frames) */
        memset(res, 0xEE, sizeof(res));
        CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
        CHECK(res[0] == 0x01 && res[1] == 0x01 && res[2] == 0x00 && res[3] == 0x00 && res[4] == 0x41 && res[5] == 0x00 &&
              res[6] == 0x02 && res[7] == 0x41);
        /* psx-spx, "Setloc, Read, Pause": a ReadS with no unprocessed Setloc after a Pause resumes at the most recently
         * received sector, "returning that sector once another time": 41 again, then 42; no seek, so the first sector is
         * one period after the first response, and the first response shows Read */
        reset_logs();
        CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
        CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
        before = pc_cd_now();
        pc_cd_advance(PC_CD_SECTOR_TICKS_2X - 1);
        CHECK(rd_n == 0);
        pc_cd_advance(1);
        CHECK(rd_n == 1 && evlog[nlog - 1].kind == 2 && evlog[nlog - 1].at == before + PC_CD_SECTOR_TICKS_2X);
        check_header(rd_head[0], 41);
        t_sector = evlog[nlog - 1].at;
        /* a ReadS while the read is running "just continues": its deadlines do not move (42 comes 60 ticks after 41,
         * though the command was issued 10 ticks after 41 and answered 14 ticks later) */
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

    /* CdReset(0) does not touch the drive's own state, the mode among it: still 20h here */
    CHECK(CdReset(0) == 1);
    CdReadyCallback(ready_cb_read);
    reset_logs();
    CdIntToPos(23, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    advance_sectors(1);
    check_header(rd_head[0], 23);
    pause_and_wait(res);

    /* psx-spx, Read with a Setloc at the position the head is at (the next sector, 24): no seek, the first response already
     * shows Read, the first sector comes one period after it */
    mode = PC_CD_MODE_WHOLE_SECTOR;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    reset_logs();
    CdIntToPos(24, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    t_ack = pc_cd_now();
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));
    pc_cd_advance(PC_CD_SECTOR_TICKS_1X - 1);
    CHECK(rd_n == 0);
    pc_cd_advance(1);
    CHECK(rd_n == 1 && pc_cd_now() == t_ack + PC_CD_SECTOR_TICKS_1X);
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
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_READ));       /* the head is there: no implicit seek */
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

    /* [A] a Pause during the implicit seek cancels the read; the head stays at the Setloc target, so a ReadS with no
     * Setloc then starts there. The first response of that Pause still shows the Seek bit, the second shows neither. */
    CdReadyCallback(ready_cb_read);
    CdIntToPos(60, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1 && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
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
     * audio+real-time sector whatever its file and channel: no sink, no INT1; the ordinary data sectors (29, 36) arrive */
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

static void test_seek_and_reset(void) {
    u8 res[8], pos[4], mode;
    uint64_t t0;

    CdSyncCallback(sync_cb);
    CdReadyCallback(NULL);
    CdIntToPos(60, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    reset_logs();
    t0 = pc_cd_now();
    CHECK(CdControlB(PC_CD_CMD_SEEKP, NULL, res) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS && res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK) && nlog == 0);
    CHECK(CdSync(0, res) == 2 && res[0] == PC_CD_STAT_MOTOR);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_SEEK_SECOND_TICKS);
    CHECK(nlog == 1 && evlog[0].intr == 2);                 /* one completion, at the second response */
    CHECK(CdControlB(PC_CD_CMD_GETLOCP, NULL, res) == 1);
    CHECK(res[2] == 0x00 && res[3] == 0x00 && res[4] == 0x60 && res[5] == 0x00 && res[6] == 0x02 && res[7] == 0x60);

    /* the game passes SeekP the position to seek to (Cd_state_seek): the Setloc is implied; a bad one is INT5 */
    CdIntToPos(70, pos);
    reset_logs();
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    CHECK(res[0] == (PC_CD_STAT_MOTOR | PC_CD_STAT_SEEK));
    CHECK(CdSync(0, res) == 2 && nlog == 1 && evlog[0].intr == 2);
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

    /* CdReset(0): callbacks gone, nothing in flight, nothing reading; CdSync reports a completed command */
    mode = PC_CD_MODE_DOUBLE_SPEED;
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    CdReadyCallback(ready_cb_plain);
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    CHECK(CdControl(PC_CD_CMD_PAUSE, NULL, res) == 1);
    t0 = pc_cd_now();
    reset_logs();
    CHECK(CdReset(0) == 1);
    CHECK(pc_cd_now() == t0);
    CHECK(CdSync(1, res) == 2);
    CHECK(CdSyncCallback(NULL) == NULL && CdReadyCallback(NULL) == NULL);
    pc_cd_advance(5 * PC_CD_SECTOR_TICKS_2X + PC_CD_PAUSE_SECOND_TICKS);
    CHECK(nlog == 0);
    CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res) == 1);    /* the drive accepts commands again */
    CHECK(CdSync(0, res) == 3);
    /* CdReset(1) is the full initialisation: it takes the Init time */
    t0 = pc_cd_now();
    CHECK(CdReset(1) == 1);
    CHECK(pc_cd_now() == t0 + PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS);
}

static void spin_cb(u8 intr, u8 *r) {
    (void)intr;
    CdControl(PC_CD_CMD_GETSTAT, NULL, r);
    for (;;) {
        if (CdSync(1, r) != 0) {
            break;
        }
    }
}

static void wait_cb(u8 intr, u8 *r) {
    (void)intr;
    CdControl(PC_CD_CMD_GETSTAT, NULL, r);
    CdSync(0, r);
}

static void test_bounds(void) {
    u8 mode = 0x20, res[8];
    u8 pos[4];

    /* a handler that spins on a command it just issued: nothing is delivered while it runs, so the busy polls reach
     * their limit (PC_CD_POLL_LIMIT in a row) and the failure is loud */
    CdSyncCallback(spin_cb);
    CHECK(CdControl(PC_CD_CMD_SETMODE, &mode, res) == 1);
    EXPECT_FATAL(pc_cd_advance(100), "busy for");
    recover();
    /* CdSync(0) in a handler can never complete: refused at once */
    CdSyncCallback(wait_cb);
    CHECK(CdControl(PC_CD_CMD_SETMODE, &mode, res) == 1);
    EXPECT_FATAL(pc_cd_advance(100), "inside a CD callback");
    recover();
    /* and CdControlB waits for a response, so it cannot be used there either */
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

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "build/pc/cdtest-work";
    struct stat st;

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
    test_image();
    test_drive_basics();
    test_read_stream();
    test_init_mode_and_seek_states();
    test_xa_routing();
    test_buffer_survives();
    test_seek_and_reset();
    test_bounds();
    test_hle_and_iso();

    if (n_failed != 0) {
        printf("pc-cdtest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-cdtest: PASS (%d checks; synthetic image of %d sectors)\n", n_checks, SECTORS);
    return 0;
}
