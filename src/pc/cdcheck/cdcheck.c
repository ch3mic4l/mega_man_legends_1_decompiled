/* M6 exit test 3 (`make pc-cd`, tools/pc/cd_check.py): ROCK_NEO.EXE read from a disc image by LBA through the libcd HLE, its
 * SHA-1 checked, its text segment loaded into ps1ram and two main data symbols read through the generated syms.ld.
 *
 *     pc_cdcheck --cue FILE --name ROCK_NEO.EXE --lba N --sha1 HEX [--sym NAME=ADDR:HEXBYTES ...]
 *
 * The image is opened read-only. The expected SHA-1 and the symbols' expected bytes come from the command line (the Python
 * wrapper derives them at run time from config/disc.us.yaml, the matching build's ELF and the extracted EXE): nothing of
 * the game is stored in the repository, and the bytes are never printed. Prints one summary line `pc-cdcheck: PASS (...)`
 * or `FAIL (...)`; exit 0 / 1 / 2 (usage or the image cannot be opened). */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "cd_iso.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "sha1.h"

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* two data symbols of the main EXE, placed in ps1ram by build/pc/syms.ld (tools/pc/gen_syms.py): the file table and a table of
 * function pointers, both initialised data, so both are in the EXE's text segment */
extern u8 Cd_file_table[];
extern u8 D_80087670[];

static const struct {
    const char *name;
    const u8 *p;
} known_syms[] = {
    {"Cd_file_table", Cd_file_table},
    {"D_80087670", D_80087670},
};

#define MAX_SYMS 8
#define MAX_SYM_BYTES 64

typedef struct {
    const char *name;
    const u8 *p;
    u32 addr;
    u32 len;
    u8 bytes[MAX_SYM_BYTES];
} Sym;

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "cdcheck.c:%d: FAILED: %s\n", line, what);
    }
}

static jmp_buf fatal_jmp;
static char last_message[240];
static int expecting;

static void on_fatal(const char *message) {
    if (!expecting) {
        fprintf(stderr, "ps1: %s\n", message);
        printf("pc-cdcheck: FAIL (unexpected fatal: %s)\n", message);
        exit(1);
    }
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

static int usage(const char *why) {
    fprintf(stderr, "pc-cdcheck: %s\n", why);
    fprintf(stderr, "usage: pc_cdcheck --cue FILE --name NAME --lba N --sha1 HEX [--sym NAME=ADDR:HEXBYTES ...]\n");
    printf("pc-cdcheck: FAIL (usage: %s)\n", why);
    return 2;
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

/* NAME=ADDR:HEXBYTES */
static int parse_sym(const char *arg, Sym *s) {
    static char name[64];
    const char *eq = strchr(arg, '='), *colon = eq ? strchr(eq, ':') : NULL;
    char *end;
    size_t i, nhex;

    if (eq == NULL || colon == NULL || (size_t)(eq - arg) >= sizeof(name)) {
        return -1;
    }
    memset(name, 0, sizeof(name));
    memcpy(name, arg, (size_t)(eq - arg));
    s->addr = (u32)strtoul(eq + 1, &end, 0);
    if (end != colon) {
        return -1;
    }
    nhex = strlen(colon + 1);
    if (nhex == 0 || nhex % 2 != 0 || nhex / 2 > MAX_SYM_BYTES) {
        return -1;
    }
    for (i = 0; i < nhex; i += 2) {
        int hi = hexval(colon[1 + i]), lo = hexval(colon[2 + i]);

        if (hi < 0 || lo < 0) {
            return -1;
        }
        s->bytes[i / 2] = (u8)(hi * 16 + lo);
    }
    s->len = (u32)(nhex / 2);
    s->name = NULL;
    s->p = NULL;
    for (i = 0; i < sizeof(known_syms) / sizeof(known_syms[0]); i++) {
        if (strcmp(known_syms[i].name, name) == 0) {
            s->name = known_syms[i].name;
            s->p = known_syms[i].p;
        }
    }
    return s->name != NULL ? 0 : -2;
}

static u32 le32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static void sha1_hex_of(const u8 *data, size_t len, char hex[41]) {
    PcSha1 s;
    uint8_t d[20];

    pc_sha1_init(&s);
    pc_sha1_update(&s, data, len);
    pc_sha1_final(&s, d);
    pc_sha1_hex(d, hex);
}

/* The read over the end of the image, with the fatal hook turned into a longjmp. Its own function: the locals that live across
 * the setjmp are all here (volatile), and nothing else in main() can be clobbered by the jump. Returns 1 when the read was
 * refused (a fatal error or a nonzero return), 0 when the HLE reported success. */
static int read_over_the_end_fails(u32 image_sectors, u8 *buf, char *err, size_t err_size) {
    volatile int fatal = 0, rc = 0;

    last_message[0] = 0;
    expecting = 1;
    if (setjmp(fatal_jmp) == 0) {
        rc = pc_cd_hle_read((s32)image_sectors - 2, 6, buf, err, err_size);
    } else {
        fatal = 1;
    }
    expecting = 0;
    return fatal || rc != 0;
}

int main(int argc, char **argv) {
    const char *cue = NULL, *name = NULL, *want_sha = NULL;
    long want_lba = -1;
    Sym syms[MAX_SYMS];
    int nsyms = 0, i;
    char err[PC_CD_ERR_SIZE], hex[41];
    PcCdIsoFile file;
    u32 sectors, t_addr, t_size, image_sectors;
    u8 *buf;
    volatile int zero_before = 0;
    u8 *dst;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--cue") == 0 && i + 1 < argc) {
            cue = argv[++i];
        } else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
            name = argv[++i];
        } else if (strcmp(argv[i], "--lba") == 0 && i + 1 < argc) {
            want_lba = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--sha1") == 0 && i + 1 < argc) {
            want_sha = argv[++i];
        } else if (strcmp(argv[i], "--sym") == 0 && i + 1 < argc) {
            int r;

            if (nsyms >= MAX_SYMS) {
                return usage("too many --sym");
            }
            r = parse_sym(argv[++i], &syms[nsyms]);
            if (r == -2) {
                return usage("--sym names a symbol this program does not reference");
            }
            if (r != 0) {
                return usage("--sym is not NAME=ADDR:HEXBYTES");
            }
            nsyms++;
        } else {
            return usage("unknown or incomplete argument");
        }
    }
    if (cue == NULL || name == NULL || want_lba < 0 || want_sha == NULL || strlen(want_sha) != 40) {
        return usage("--cue, --name, --lba and a 40-digit --sha1 are required");
    }
    ps1_set_fatal_hook(on_fatal);
    if (pc_cd_open_image(cue, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc-cdcheck: %s\n", err);
        printf("pc-cdcheck: FAIL (cannot open the image: %s)\n", err);
        return 2;
    }
    image_sectors = pc_cd_image_sector_count(pc_cd_image());
    CHECK(CdInit() == 1);

    /* the file, found through the ISO 9660 directory by reads through the HLE */
    if (pc_cd_iso_find(name, &file, err, sizeof(err)) != 0) {
        printf("pc-cdcheck: FAIL (%s: %s)\n", name, err);
        return 1;
    }
    CHECK(file.lba == want_lba);
    if (file.size < 0x800 || file.size > (4u << 20)) {
        printf("pc-cdcheck: FAIL (%s: implausible size %u)\n", name, (unsigned)file.size);
        return 1;
    }
    sectors = (file.size + PC_CD_ISO_SECTOR - 1) / PC_CD_ISO_SECTOR;
    buf = malloc((size_t)(sectors + 1) * PC_CD_ISO_SECTOR);
    if (buf == NULL) {
        printf("pc-cdcheck: FAIL (out of memory)\n");
        return 1;
    }
    if (pc_cd_hle_read(file.lba, sectors, buf, err, sizeof(err)) != 0) {
        printf("pc-cdcheck: FAIL (reading %s at LBA %d: %s)\n", name, (int)file.lba, err);
        free(buf);
        return 1;
    }
    sha1_hex_of(buf, file.size, hex);
    CHECK(strcmp(hex, want_sha) == 0);

    /* a wrong LBA reads other bytes: the hash check can fail */
    {
        u8 *wrong = malloc((size_t)sectors * PC_CD_ISO_SECTOR);
        char hex2[41];

        if (wrong == NULL) {
            printf("pc-cdcheck: FAIL (out of memory)\n");
            return 1;
        }
        CHECK(pc_cd_hle_read(file.lba + 1, sectors, wrong, err, sizeof(err)) == 0);
        sha1_hex_of(wrong, file.size, hex2);
        CHECK(strcmp(hex2, want_sha) != 0);
        free(wrong);
    }
    /* a read that runs off the end of the image is a loud failure, not a short read. The image's own reader says so, and a
     * read through the HLE over the end never returns success (the padding at the end of the disc is zero sectors whose
     * header is not the position asked for, so the HLE can refuse it before the end: either way it is not a short read) */
    {
        u8 raw[PC_CD_SECTOR_SIZE];

        CHECK(pc_cd_image_read(pc_cd_image(), (s32)image_sectors, raw, err, sizeof(err)) == -1 &&
              strstr(err, "past the end of the image") != NULL);
        CHECK(read_over_the_end_fails(image_sectors, buf, err, sizeof(err)));
        (void)CdInit();
    }

    /* the PS-X EXE header (psx-spx, "PSX EXE Files"): "PS-X EXE", text address at +18h, text size at +1Ch, the text at +800h */
    CHECK(memcmp(buf, "PS-X EXE", 8) == 0);
    t_addr = le32(buf + 0x18);
    t_size = le32(buf + 0x1C);
    CHECK(t_size != 0 && t_size <= file.size - 0x800 && (t_addr & 3) == 0);
    CHECK((t_addr & PS1_RAM_MASK) + (uint64_t)t_size <= PS1_RAM_SIZE && t_addr - PS1_KSEG0_BASE < PS1_RAM_SIZE);
    if (n_failed != 0) {
        printf("pc-cdcheck: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        free(buf);
        return 1;
    }
    for (i = 0; i < nsyms; i++) {
        u32 k;
        int all_zero = 1;

        CHECK(ps1_from_host(syms[i].p) == syms[i].addr);       /* the linker put the symbol where main.elf has it */
        for (k = 0; k < syms[i].len; k++) {
            all_zero &= syms[i].bytes[k] == 0;
        }
        /* before the load the RAM image is zero: the check afterwards cannot pass by accident (unless all zero) */
        if (!all_zero) {
            zero_before += memcmp(syms[i].p, syms[i].bytes, syms[i].len) != 0;
        } else {
            zero_before++;
        }
    }
    CHECK(zero_before == nsyms);
    dst = ps1_to_host(t_addr);
    memcpy(dst, buf + 0x800, t_size);
    for (i = 0; i < nsyms; i++) {
        CHECK(memcmp(syms[i].p, syms[i].bytes, syms[i].len) == 0);
    }
    free(buf);

    if (n_failed != 0) {
        printf("pc-cdcheck: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-cdcheck: PASS (%d checks; %s at LBA %d, %u bytes, SHA-1 matches; text segment %u bytes loaded at ps1ram+0x%X; %d "
           "symbols read through syms.ld)\n",
           n_checks, name, (int)file.lba, (unsigned)file.size, (unsigned)t_size, (unsigned)(t_addr & PS1_RAM_MASK), nsyms);
    return 0;
}
