/* The CUE/BIN reader (docs/pc-port.md, "CD layer"). Written from psx-spx, "CDROM File Formats" and "CDROM Sector
 * Encoding"; no other implementation was read. */
#define _FILE_OFFSET_BITS 64
#include "cd_image.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

struct PcCdImage {
    FILE *bin;
    u32 sectors;
};

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err == NULL || n == 0) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(err, n, fmt, ap);
    va_end(ap);
}

/* ---- the CUE sheet ---- */

/* the next whitespace-separated token of `*s` (a "..." token keeps its inner spaces, the quotes are removed);
 * 0 when the line has no more, -1 for an unterminated quote */
static int next_token(const char **s, char *tok, size_t size) {
    const char *p = *s;
    size_t n = 0;

    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == 0) {
        return 0;
    }
    if (*p == '"') {
        p++;
        while (*p != '"') {
            if (*p == 0) {
                return -1;
            }
            if (n + 1 >= size) {
                return -2;
            }
            tok[n++] = *p++;
        }
        p++;
    } else {
        while (*p != 0 && *p != ' ' && *p != '\t') {
            if (n + 1 >= size) {
                return -2;
            }
            tok[n++] = *p++;
        }
    }
    tok[n] = 0;
    *s = p;
    return 1;
}

/* mm:ss:ff all-digit, two digits each; 0 if it is, -1 if not; the values in `v` */
static int parse_msf(const char *t, u32 v[3]) {
    int i;

    if (strlen(t) != 8 || t[2] != ':' || t[5] != ':') {
        return -1;
    }
    for (i = 0; i < 3; i++) {
        const char *d = t + 3 * i;

        if (!isdigit((unsigned char)d[0]) || !isdigit((unsigned char)d[1])) {
            return -1;
        }
        v[i] = (u32)((d[0] - '0') * 10 + (d[1] - '0'));
    }
    return 0;
}

int pc_cd_cue_parse(const char *text, PcCdCue *out, char *err, size_t err_size) {
    int have_file = 0, have_track = 0, have_index = 0;
    int line_no = 0;
    const char *p = text;

    memset(out, 0, sizeof(*out));
    while (*p != 0) {
        char line[1024];
        char tok[512], arg[512], arg2[512], extra[512];
        const char *s;
        size_t len = 0;
        int r;

        while (p[len] != 0 && p[len] != '\n') {
            len++;
        }
        line_no++;
        if (len >= sizeof(line)) {
            set_err(err, err_size, "cue line %d: longer than %zu characters", line_no, sizeof(line) - 1);
            return -1;
        }
        memcpy(line, p, len);
        line[len] = 0;
        p += len;
        if (*p == '\n') {
            p++;
        }
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = 0;
        }
        s = line;
        r = next_token(&s, tok, sizeof(tok));
        if (r == 0) {
            continue;    /* a blank line */
        }
        if (r < 0) {
            set_err(err, err_size, "cue line %d: unterminated quote or a token that is too long", line_no);
            return -1;
        }
        if (strcasecmp(tok, "REM") == 0) {
            continue;
        }
        if (strcasecmp(tok, "FILE") == 0) {
            if (have_file) {
                set_err(err, err_size, "cue line %d: a second FILE (only a single-file image is supported)", line_no);
                return -1;
            }
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0) {
                set_err(err, err_size, "cue line %d: expected FILE \"name\" BINARY", line_no);
                return -1;
            }
            if (strcasecmp(arg2, "BINARY") != 0) {
                set_err(err, err_size, "cue line %d: FILE type \"%s\" is not supported (only BINARY)", line_no, arg2);
                return -1;
            }
            if (arg[0] == 0) {
                set_err(err, err_size, "cue line %d: FILE with an empty name", line_no);
                return -1;
            }
            snprintf(out->file, sizeof(out->file), "%s", arg);
            have_file = 1;
        } else if (strcasecmp(tok, "TRACK") == 0) {
            if (!have_file) {
                set_err(err, err_size, "cue line %d: TRACK before FILE", line_no);
                return -1;
            }
            if (have_track) {
                set_err(err, err_size, "cue line %d: a second TRACK (only a single-track image is supported)", line_no);
                return -1;
            }
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0) {
                set_err(err, err_size, "cue line %d: expected TRACK 01 MODE2/2352", line_no);
                return -1;
            }
            if (strcmp(arg, "01") != 0 && strcmp(arg, "1") != 0) {
                set_err(err, err_size, "cue line %d: TRACK number \"%s\" (only track 1 is supported)", line_no, arg);
                return -1;
            }
            if (strcasecmp(arg2, "MODE2/2352") != 0) {
                set_err(err, err_size, "cue line %d: track type \"%s\" is not supported (only MODE2/2352)", line_no,
                        arg2);
                return -1;
            }
            have_track = 1;
        } else if (strcasecmp(tok, "INDEX") == 0) {
            u32 msf[3];

            if (!have_track) {
                set_err(err, err_size, "cue line %d: INDEX before TRACK", line_no);
                return -1;
            }
            if (have_index) {
                set_err(err, err_size, "cue line %d: a second INDEX (only INDEX 01 is supported)", line_no);
                return -1;
            }
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0 || parse_msf(arg2, msf) != 0) {
                set_err(err, err_size, "cue line %d: expected INDEX 01 mm:ss:ff", line_no);
                return -1;
            }
            if (strcmp(arg, "01") != 0 && strcmp(arg, "1") != 0) {
                set_err(err, err_size, "cue line %d: INDEX \"%s\" is not supported (only INDEX 01)", line_no, arg);
                return -1;
            }
            if (msf[0] != 0 || msf[1] != 0 || msf[2] != 0) {
                set_err(err, err_size, "cue line %d: INDEX 01 at %s is not supported (the track starts at the first "
                        "sector of the file: 00:00:00)", line_no, arg2);
                return -1;
            }
            have_index = 1;
        } else {
            set_err(err, err_size, "cue line %d: unsupported command \"%s\"", line_no, tok);
            return -1;
        }
    }
    if (!have_file || !have_track || !have_index) {
        set_err(err, err_size, "cue: missing %s", !have_file ? "FILE" : !have_track ? "TRACK" : "INDEX 01");
        return -1;
    }
    return 0;
}

/* ---- the image ---- */

#define CUE_MAX_SIZE (64 * 1024)

/* the whole cue file as a NUL-terminated string; a cue sheet of this shape is a few lines, so a big file is not one */
static char *read_cue_file(const char *path, char *err, size_t err_size) {
    FILE *f = fopen(path, "rb");
    char *buf;
    size_t n;

    if (f == NULL) {
        set_err(err, err_size, "cannot open cue \"%s\": %s", path, strerror(errno));
        return NULL;
    }
    buf = malloc(CUE_MAX_SIZE + 1);
    if (buf == NULL) {
        fclose(f);
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    n = fread(buf, 1, CUE_MAX_SIZE + 1, f);
    if (ferror(f) || n > CUE_MAX_SIZE) {
        set_err(err, err_size, "cue \"%s\": %s", path, ferror(f) ? "read error" : "larger than 64 KiB, not a cue sheet");
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    buf[n] = 0;
    if (memchr(buf, 0, n) != NULL) {
        set_err(err, err_size, "cue \"%s\": contains a NUL byte, not a text file", path);
        free(buf);
        return NULL;
    }
    return buf;
}

/* `name` relative to the directory of `cue_path`; an absolute name is used as it is */
static int join_path(const char *cue_path, const char *name, char *out, size_t size) {
    const char *slash = strrchr(cue_path, '/');
    int n;

    if (name[0] == '/' || slash == NULL) {
        n = snprintf(out, size, "%s", name);
    } else {
        n = snprintf(out, size, "%.*s/%s", (int)(slash - cue_path), cue_path, name);
    }
    return (n < 0 || (size_t)n >= size) ? -1 : 0;
}

PcCdImage *pc_cd_image_open(const char *cue_path, char *err, size_t err_size) {
    char path[1024];
    PcCdCue cue;
    char *text;
    FILE *bin;
    PcCdImage *image;
    long long size;
    int r;

    text = read_cue_file(cue_path, err, err_size);
    if (text == NULL) {
        return NULL;
    }
    r = pc_cd_cue_parse(text, &cue, err, err_size);
    free(text);
    if (r != 0) {
        return NULL;
    }
    if (join_path(cue_path, cue.file, path, sizeof(path)) != 0) {
        set_err(err, err_size, "the FILE path of \"%s\" is too long", cue_path);
        return NULL;
    }
    bin = fopen(path, "rb");
    if (bin == NULL) {
        set_err(err, err_size, "cannot open the image \"%s\" named by \"%s\": %s", path, cue_path, strerror(errno));
        return NULL;
    }
    if (fseeko(bin, 0, SEEK_END) != 0 || (size = (long long)ftello(bin)) < 0) {
        set_err(err, err_size, "cannot get the size of \"%s\": %s", path, strerror(errno));
        fclose(bin);
        return NULL;
    }
    if (size == 0 || size % PC_CD_SECTOR_SIZE != 0 || size / PC_CD_SECTOR_SIZE > 0x7FFFFFFF - PC_CD_PREGAP) {
        set_err(err, err_size, "\"%s\" is %lld bytes: not a whole number (at least one) of %d-byte sectors", path, size,
                PC_CD_SECTOR_SIZE);
        fclose(bin);
        return NULL;
    }
    image = malloc(sizeof(*image));
    if (image == NULL) {
        set_err(err, err_size, "out of memory");
        fclose(bin);
        return NULL;
    }
    image->bin = bin;
    image->sectors = (u32)(size / PC_CD_SECTOR_SIZE);
    return image;
}

void pc_cd_image_close(PcCdImage *image) {
    if (image != NULL) {
        fclose(image->bin);
        free(image);
    }
}

u32 pc_cd_image_sector_count(const PcCdImage *image) {
    return image->sectors;
}

int pc_cd_image_read(PcCdImage *image, s32 lba, u8 *out, char *err, size_t err_size) {
    if (lba < 0) {
        set_err(err, err_size, "sector %d is in the pregap, which the image does not hold", (int)lba);
        return -1;
    }
    if ((u32)lba >= image->sectors) {
        set_err(err, err_size, "sector %d is past the end of the image (%u sectors)", (int)lba, (unsigned)image->sectors);
        return -1;
    }
    if (fseeko(image->bin, (off_t)lba * PC_CD_SECTOR_SIZE, SEEK_SET) != 0 ||
        fread(out, 1, PC_CD_SECTOR_SIZE, image->bin) != PC_CD_SECTOR_SIZE) {
        set_err(err, err_size, "reading sector %d of the image failed: %s", (int)lba,
                ferror(image->bin) ? strerror(errno) : "short read");
        return -1;
    }
    return 0;
}

/* ---- BCD and MSF ---- */

int pc_cd_bcd_valid(u8 b) {
    return (b & 0x0F) <= 9 && (b >> 4) <= 9;
}

u8 pc_cd_to_bcd(u32 n) {
    return (u8)(((n / 10) << 4) | (n % 10));
}

s32 pc_cd_from_bcd(u8 b) {
    return (s32)((b >> 4) * 10 + (b & 0x0F));
}

s32 pc_cd_msf_to_lba(u8 mm, u8 ss, u8 ff) {
    return ((s32)mm * 60 + (s32)ss) * 75 + (s32)ff - PC_CD_PREGAP;
}

int pc_cd_lba_to_msf(s32 lba, u8 *mm, u8 *ss, u8 *ff) {
    s32 n = lba + PC_CD_PREGAP;

    if (n < 0 || n >= 100 * 60 * 75) {
        return -1;
    }
    *mm = (u8)(n / (60 * 75));
    *ss = (u8)(n / 75 % 60);
    *ff = (u8)(n % 75);
    return 0;
}
