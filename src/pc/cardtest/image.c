/* pc_cardtest --card-image: the C side of `make pc-card-image` (M7 task 19, T6; docs/pc-card.md, "Memory card", "T6: images across"). The card
 * HLE (src/pc/psyq/libcard.c over the operation model) works on card images across the two directions the cross-image check needs, with the
 * game's own call sequences and no timing (the clock is not touched, the events are taken after every call):
 *
 *     pc_cardtest --card-image read  IMG1|- IMG2|- SPEC...       load the images (`-` = no card in that slot), list every slot with
 *                                                                firstfile/nextfile on "bu00:*" / "bu10:*", read each SPEC's file
 *     pc_cardtest --card-image write OUT1 OUT2 SPEC...            start both slots on a fresh formatted card, run the SPECs, write the two
 *                                                                images to OUT1 and OUT2 (under build/: the T5 output rules, replay.c)
 *
 * read SPEC `SLOT:NAME:N`: open "bu<SLOT-1>0:BASLUS-00603-NAME" for reading, read N bytes, close (SLOT 1 or 2).
 * write SPEC `SLOT:NAME:BLOCKS:N`: the game's save (Card_file_write in the asm's order): open with BLOCKS << 16 | 0x200 (create), close, open for
 *     write, write N bytes of the pattern, close; `SLOT:format`: the BIOS `format` of that slot. The data is the formula every probe write of
 *     tools/pc/redux_libcard.py uses: byte i = (7 i + 13 (i >> 8) + 0x5A) & 0xFF, so the check needs no data file.
 *
 * stdout, one line per fact (numbers, names, hashes; a data byte is never printed):
 *     card-image read|write
 *     slot S none|present
 *     slot S listed K                 then, per file:   slot S file NAME size N
 *     slot S read NAME n=N open=D ret=R|skipped fnv=HHHHHHHH      (`ret=skipped`: the open failed, no read was made)
 *     slot S write NAME blocks=B n=N ret=R | slot S format ret=R
 *     events error=E                  how many times an ERROR event (index 1 or 5) was found ready by the program's takes (must be 0)
 *     done
 * A call that fails or returns something unexpected is printed as it returned (ret=...); the judge is tools/pc/card_image_check.py, this program
 * holds no expectation. Exit 0 ran / 2 setup error. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "psyq/libapi.h"
#include "psyq/libcard.h"

#include "clock.h"
#include "kernel.h"
#include "outpath.h"
#include "pc_card.h"
#include "runtime.h"

/* replay.c */
int card_confine_out(const char *path, char *full, size_t size, PcOutName *name, PcOutState *state);
FILE *card_open_confined_out_checked(const char *path, const PcOutState *state, int truncate);

#define NEV 8
#define BLOCK 0x2000
#define TITLE "BASLUS-00603-"

static s32 ev[NEV];
static unsigned error_ready;
static uint8_t img[2][MCD_SIZE];
static uint8_t have[2];
static uint8_t src_buf[2 * BLOCK];
static uint8_t dst_buf[2 * BLOCK];

static int fail(const char *what) {
    fprintf(stderr, "pc-cardtest: card-image: setup error: %s\n", what);
    return 2;
}

static uint32_t fnv1a(const uint8_t *p, size_t n) {
    uint32_t h = 0x811C9DC5u;
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}

/* The program's counterpart of the game's polling: every event that is ready is taken; an ERROR event (index 1 software, 5 hardware) found
 * ready is counted, the check requires none. */
static void take(void) {
    int i;

    for (i = 0; i < NEV; i++) {
        if (TestEvent(ev[i]) && (i & 3) == 1) {
            error_ready++;
        }
    }
}

static void open_events(void) {
    static const uint32_t spec[4] = {0x0004, 0x8000, 0x0100, 0x2000};
    int i;

    for (i = 0; i < NEV; i++) {
        ev[i] = OpenEvent(i < 4 ? 0xF4000001u : 0xF0000011u, spec[i & 3], 0x2000, NULL);
        EnableEvent(ev[i]);
    }
}

static void dev_name(char *dst, size_t n, int slot, const char *name) {
    snprintf(dst, n, "bu%d0:%s%s", slot - 1, TITLE, name);
}

static int ready_flow(int slot) {
    s32 ch = (slot - 1) << 4;
    int r;

    r = _card_info(ch);
    take();
    if (r != 1) {
        return r;
    }
    r = _card_load(ch);
    take();
    return r;
}

static int parse_spec(char *spec, int *slot, char **name, long *a, long *b) {
    char *p, *end;
    long v;

    *a = *b = -1;
    v = strtol(spec, &end, 10);
    if (end == spec || *end != ':' || (v != 1 && v != 2)) {
        return 0;
    }
    *slot = (int)v;
    *name = end + 1;
    p = strchr(*name, ':');
    if (p == NULL) {
        return strcmp(*name, "format") == 0;
    }
    *p++ = '\0';
    *a = strtol(p, &end, 0);
    if (end == p) {
        return 0;
    }
    if (*end == ':') {
        p = end + 1;
        *b = strtol(p, &end, 0);
        if (end == p) {
            return 0;
        }
    }
    return *end == '\0' && *a >= 0 && *a <= 2 * BLOCK && *b <= 2 * BLOCK;
}

static void list_slot(int slot) {
    char pat[32];
    DIRENTRY d;
    DIRENTRY *r;
    int n = 0;

    memset(&d, 0, sizeof d);
    snprintf(pat, sizeof pat, "bu%d0:*", slot - 1);
    r = firstfile(pat, &d);
    take();
    while (r != NULL) {
        n++;
        r = nextfile(&d);
        take();
    }
    printf("slot %d listed %d\n", slot, n);
    memset(&d, 0, sizeof d);
    r = firstfile(pat, &d);
    take();
    while (r != NULL) {
        printf("slot %d file %.20s size %u\n", slot, d.name, (unsigned)d.size);
        r = nextfile(&d);
        take();
    }
}

static int do_read(char **spec, int nspec) {
    int i;

    for (i = 0; i < nspec; i++) {
        int slot, fd, ret;
        char *name, full[64];
        long n, unused;

        if (!parse_spec(spec[i], &slot, &name, &n, &unused) || n < 0 || unused != -1) {
            return fail("a read SPEC is SLOT:NAME:N");
        }
        if (!have[slot - 1]) {
            printf("slot %d read %s n=%ld open=-1 ret=skipped fnv=00000000\n", slot, name, n);
            continue;
        }
        dev_name(full, sizeof full, slot, name);
        memset(dst_buf, 0xA5, sizeof dst_buf);
        fd = open(full, 1);
        take();
        if (fd >= 0) {
            ret = read(fd, dst_buf, (s32)n);
            take();
            close(fd);
            take();
            printf("slot %d read %s n=%ld open=%d ret=%d fnv=%08X\n", slot, name, n, fd, ret, (unsigned)fnv1a(dst_buf, (size_t)n));
        } else {
            printf("slot %d read %s n=%ld open=%d ret=skipped fnv=%08X\n", slot, name, n, fd, (unsigned)fnv1a(dst_buf, (size_t)n));
        }
    }
    return 0;
}

static int do_write(char **spec, int nspec) {
    int i;

    for (i = 0; i < nspec; i++) {
        int slot, fd, ret;
        char *name, full[64], dev[16];
        long blocks, n;

        if (!parse_spec(spec[i], &slot, &name, &blocks, &n)) {
            return fail("a write SPEC is SLOT:NAME:BLOCKS:N or SLOT:format");
        }
        if (strcmp(name, "format") == 0) {
            snprintf(dev, sizeof dev, "bu%d0:", slot - 1);
            ret = format(dev);
            take();
            printf("slot %d format ret=%d\n", slot, ret);
            continue;
        }
        if (n < 0) {
            return fail("a write SPEC is SLOT:NAME:BLOCKS:N");
        }
        dev_name(full, sizeof full, slot, name);
        fd = open(full, ((u32)blocks << 16) | 0x200);
        take();
        if (fd >= 0) {
            close(fd);
            take();
        }
        fd = open(full, 2);
        take();
        ret = fd >= 0 ? write(fd, src_buf, (s32)n) : -2;
        take();
        if (fd >= 0) {
            close(fd);
            take();
        }
        printf("slot %d write %s blocks=%ld n=%ld ret=%d\n", slot, name, blocks, n, ret);
    }
    return 0;
}

static int load_image(int slot, const char *path) {
    FILE *f;

    if (strcmp(path, "-") == 0) {
        pc_card_attach((unsigned)slot - 1, NULL);
        have[slot - 1] = 0;
        return 0;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        return fail("an image cannot be opened");
    }
    if (fread(img[slot - 1], 1, MCD_SIZE, f) != MCD_SIZE || fgetc(f) != EOF) {
        fclose(f);
        return fail("an image is not 131072 bytes");
    }
    fclose(f);
    pc_card_attach((unsigned)slot - 1, img[slot - 1]);
    have[slot - 1] = 1;
    return 0;
}

/* One output's place as card_confine_out saw it, and the file as it was: the two destinations are judged together before either is touched. */
typedef struct {
    char full[PATH_MAX + 8];
    PcOutName name;
    PcOutState state;
} OutDest;

static int preflight_outputs(const char *path1, const char *path2, OutDest *d) {
    if (card_confine_out(path1, d[0].full, sizeof d[0].full, &d[0].name, &d[0].state) != 0 ||
        card_confine_out(path2, d[1].full, sizeof d[1].full, &d[1].name, &d[1].state) != 0) {
        return 2;
    }
    if (pc_out_name_same(&d[0].name, &d[1].name)) {
        return fail("the two outputs are the same file");
    }
    return 0;
}

/* Publishing: both files are opened first, one after the other, each checked again against what the preflight saw (the same file, still a
 * plain one with a single link, no link followed) and none truncated: a file that exists keeps its bytes and one the open created is empty.
 * A refusal at the second (an unwritable file, an unwritable directory) removes what the first open created and leaves an existing first
 * file as it was. Only when both are open are they truncated and written. */
static int save_images(const char *path1, const char *path2, const OutDest *d) {
    FILE *f1 = card_open_confined_out_checked(path1, &d[0].state, 0);
    FILE *f2;
    int bad;

    if (f1 == NULL) {
        return 2;
    }
    f2 = card_open_confined_out_checked(path2, &d[1].state, 0);
    if (f2 == NULL) {
        fclose(f1);
        if (!d[0].state.exists) {
            unlink(d[0].full);     /* created by the open above, still empty */
        }
        return 2;
    }
    if (ftruncate(fileno(f1), 0) != 0 || ftruncate(fileno(f2), 0) != 0) {
        fclose(f1);
        fclose(f2);
        return fail("an image cannot be written");
    }
    bad = fwrite(img[0], 1, MCD_SIZE, f1) != MCD_SIZE || fwrite(img[1], 1, MCD_SIZE, f2) != MCD_SIZE;
    bad |= fclose(f1) != 0;
    bad |= fclose(f2) != 0;
    return bad ? fail("an image cannot be written") : 0;
}

int card_image(int argc, char **argv) {
    int writing, rc, s, i;
    OutDest dest[2];

    if (argc < 3 || (strcmp(argv[0], "read") != 0 && strcmp(argv[0], "write") != 0)) {
        return fail("usage: --card-image read IMG1 IMG2 SPEC... | write OUT1 OUT2 SPEC...");
    }
    writing = argv[0][0] == 'w';
    if (writing) {
        rc = preflight_outputs(argv[1], argv[2], dest);
        if (rc != 0) {
            return rc;
        }
    }
    for (i = 0; i < (int)sizeof src_buf; i++) {
        src_buf[i] = (uint8_t)((7 * i + 13 * (i >> 8) + 0x5A) & 0xFF);
    }
    pc_kernel_init();
    pc_clock_reset();
    pc_card_reset();
    if (writing) {
        for (s = 1; s <= 2; s++) {
            mcd_make_fresh(img[s - 1]);
            pc_card_attach((unsigned)s - 1, img[s - 1]);
            have[s - 1] = 1;
        }
    } else {
        for (s = 1; s <= 2; s++) {
            rc = load_image(s, argv[s]);
            if (rc != 0) {
                return rc;
            }
        }
    }
    open_events();
    printf("card-image %s\n", argv[0]);
    for (s = 1; s <= 2; s++) {
        printf("slot %d %s\n", s, have[s - 1] ? "present" : "none");
    }
    _bu_init();
    take();
    for (s = 1; s <= 2; s++) {
        if (have[s - 1]) {
            int r = ready_flow(s);

            printf("slot %d ready ret=%d\n", s, r);
            if (!writing) {
                list_slot(s);
            }
        }
    }
    rc = writing ? do_write(argv + 3, argc - 3) : do_read(argv + 3, argc - 3);
    if (rc != 0) {
        return rc;
    }
    if (writing) {
        for (s = 1; s <= 2; s++) {
            list_slot(s);
        }
        rc = save_images(argv[1], argv[2], dest);
        if (rc != 0) {
            return rc;
        }
    }
    printf("events error=%u\n", error_ready);
    printf("done\n");
    return fflush(stdout) == 0 ? 0 : 2;
}
