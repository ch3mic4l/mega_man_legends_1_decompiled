/* CUE/BIN, PBP and CHD sectors (docs/pc-port/cd-layer.md, "CD layer"). The CUE reader follows psx-spx,
 * "CDROM File Formats" and "CDROM Sector Encoding". The CHD backend uses libchdr; CD track padding,
 * pregaps and audio byte order follow the CHD format in MAME's src/lib/util/cdrom.cpp. */
#define _FILE_OFFSET_BITS 64
#include "cd_image.h"
#include "cd_pbp.h"
#include "../path.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <libchdr/chd.h>

#define CHD_FRAME_SIZE 2448  /* raw sector followed by 96 subcode bytes */


typedef struct {
    u32 start, frames, stored_start, pregap, postgap;
    int audio;
    FILE *bin;
} ChdTrack;

struct PcCdImage {
    PcPbp *pbp;
    FILE *bin[PC_CD_MAX_TRACKS];
    u32 data_frames, cue_tracks;
    char data_name[512];
    u32 sectors;
    chd_file *chd;
    u8 *hunk;
    u32 hunkbytes, cached_hunk, tracks;
    ChdTrack track[PC_CD_MAX_TRACKS];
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
    PcCueTrack *track = NULL;
    int pregap = 0, postgap = 0, index_zero = 0;
    int have_file = 0, have_track = 0, have_index = 0;
    int line_no = 0;
    const char *p = text;

    if (strncmp(p, "\xef\xbb\xbf", 3) == 0) p += 3;
    memset(out, 0, sizeof(*out));
    const char eol = strchr(p, '\n') != NULL ? '\n' : '\r';
    while (*p != 0) {
        char line[1024];
        char tok[512], arg[512], arg2[512], extra[512];
        const char *s;
        size_t len = 0;
        int r;

        while (p[len] != 0 && p[len] != eol) {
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
        if (*p == eol) {
            p++;
        }
        if (eol == '\n' && len > 0 && line[len - 1] == '\r') {
            line[--len] = 0;
        }
        while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t')) {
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
        /* GNU ccd2cue, appendix C: these describe the disc or control flags, never file offsets. */
        if (!strcasecmp(tok, "REM") || !strcasecmp(tok, "CATALOG") || !strcasecmp(tok, "TITLE") ||
            !strcasecmp(tok, "PERFORMER") || !strcasecmp(tok, "SONGWRITER") || !strcasecmp(tok, "ISRC") ||
            !strcasecmp(tok, "CDTEXTFILE") || !strcasecmp(tok, "FLAGS")) {
            continue;
        }
        /* Generated gaps consume no BIN frames. The first lead-in precedes LBA zero. */
        if (!strcasecmp(tok, "PREGAP") || !strcasecmp(tok, "POSTGAP")) {
            int pre = !strcasecmp(tok, "PREGAP");
            u32 time[3];
            if (!have_track || (pre ? pregap || index_zero || have_index : postgap || !have_index) ||
                next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, extra, sizeof(extra)) != 0 ||
                parse_msf(arg, time) || time[1] >= 60 || time[2] >= 75 ||
                (pre && out->tracks == 1 && strcmp(arg, "00:02:00") && strcmp(arg, "00:00:00"))) {
                set_err(err, err_size, "cue line %d: invalid or misplaced gap. Check the original CUE.", line_no);
                return -1;
            }
            u32 frames = (time[0] * 60 + time[1]) * 75 + time[2];
            if (pre) {
                pregap = 1;
                if (out->tracks > 1) track->pregap = frames;
            } else {
                postgap = 1;
                track->postgap = frames;
            }
            continue;
        }
        if (strcasecmp(tok, "FILE") == 0) {
            if (have_file && (!have_track || !have_index)) {
                set_err(err, err_size, "cue line %d: missing %s before FILE", line_no, have_track ? "INDEX 01" : "TRACK");
                return -1;
            }
            if (out->files == PC_CD_MAX_TRACKS) {
                set_err(err, err_size, "cue line %d: more than 99 files", line_no);
                return -1;
            }
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0) {
                set_err(err, err_size, "cue line %d: expected FILE \"name\" BINARY", line_no);
                return -1;
            }
            if (strcasecmp(arg2, "BINARY") != 0) {
                set_err(err, err_size, "cue line %d: FILE type \"%.16s\" is not supported (only BINARY)", line_no, arg2);
                return -1;
            }
            if (arg[0] == 0) {
                set_err(err, err_size, "cue line %d: FILE with an empty name", line_no);
                return -1;
            }
            strcpy(out->file[out->files++], arg);
            have_track = have_index = 0;
            have_file = 1;
        } else if (strcasecmp(tok, "TRACK") == 0) {
            if (!have_file) {
                set_err(err, err_size, "cue line %d: TRACK before FILE", line_no);
                return -1;
            }
            if (have_track && !have_index) {
                set_err(err, err_size, "cue line %d: missing INDEX 01 before TRACK", line_no);
                return -1;
            }
            if (out->tracks == PC_CD_MAX_TRACKS) {
                set_err(err, err_size, "cue line %d: more than 99 tracks", line_no);
                return -1;
            }
            u32 number = out->tracks + 1;
            char expected[12];
            snprintf(expected, sizeof(expected), "%02u", number);
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0 ||
                (strcmp(arg, expected) && (number >= 10 || strcmp(arg, expected + 1)))) {
                set_err(err, err_size, "cue line %d: expected TRACK %s and its type", line_no, expected);
                return -1;
            }
            if (number == 1 && strcasecmp(arg2, "MODE2/2352")) {
                set_err(err, err_size, "cue line %d: use MODE2/2352, not %.16s", line_no, arg2);
                return -1;
            }
            if (number > 1 && strcasecmp(arg2, "AUDIO")) {
                set_err(err, err_size, "cue line %d: only AUDIO tracks may follow track 1, found %.16s", line_no, arg2);
                return -1;
            }
            track = &out->track[out->tracks++];
            track->file = out->files - 1;
            pregap = postgap = index_zero = have_index = 0;
            have_track = 1;
        } else if (strcasecmp(tok, "INDEX") == 0) {
            u32 msf[3];
            if (!have_track) {
                set_err(err, err_size, "cue line %d: INDEX before TRACK", line_no);
                return -1;
            }
            if (have_index) {
                set_err(err, err_size, "cue line %d: second INDEX after INDEX 01", line_no);
                return -1;
            }
            if (next_token(&s, arg, sizeof(arg)) != 1 || next_token(&s, arg2, sizeof(arg2)) != 1 ||
                next_token(&s, extra, sizeof(extra)) != 0 || parse_msf(arg2, msf) || msf[1] >= 60 || msf[2] >= 75) {
                set_err(err, err_size, "cue line %d: expected INDEX 01 mm:ss:ff or INDEX 00 mm:ss:ff", line_no);
                return -1;
            }
            u32 frame = (msf[0] * 60 + msf[1]) * 75 + msf[2];
            if (out->tracks > 1 && track[-1].file == track->file && frame <= track[-1].index_one) {
                set_err(err, err_size, "cue line %d: track times must increase within a BIN", line_no);
                return -1;
            }
            if (!strcmp(arg, "00") || !strcmp(arg, "0")) {
                if (index_zero) {
                    set_err(err, err_size, "cue line %d: duplicate INDEX 00", line_no);
                    return -1;
                }
                track->start = frame;
                index_zero = 1;
            } else if (!strcmp(arg, "01") || !strcmp(arg, "1")) {
                if (frame < track->start) {
                    set_err(err, err_size, "cue line %d: INDEX 01 is earlier than INDEX 00", line_no);
                    return -1;
                }
                /* Track one's lead-in precedes LBA zero. Later stored pauses belong to the audio track. */
                if (!index_zero || out->tracks == 1) track->start = frame;
                track->index_one = frame;
                have_index = 1;
            } else {
                set_err(err, err_size, "cue line %d: only INDEX 00 and INDEX 01 are supported", line_no);
                return -1;
            }
        } else {
            set_err(err, err_size, "cue line %d: unknown command. Check the original CUE.", line_no);
            return -1;
        }
    }
    if (!have_file || !have_track || !have_index) {
        set_err(err, err_size, "CUE missing %s. Choose the original sheet.", !have_file ? "FILE" : !have_track ? "TRACK" : "INDEX 01");
        return -1;
    }
    return 0;
}

/* ---- the image ---- */

#define CUE_MAX_SIZE (64 * 1024)

/* Even the shortest CUE keyword (REM) has three ASCII characters. Look for
 * their alternating zero bytes in either byte order, including leading space. */
static int looks_like_utf16(const char *buf, size_t n) {
    if (n < 6) return 0;
    const int low = buf[0] == 0;
    for (int i = 0; i < 6; i += 2) {
        unsigned char c = buf[i + low];
        if (buf[i + 1 - low] != 0 || (!isprint(c) && !isspace(c))) return 0;
    }
    return 1;
}

/* the whole cue file as a NUL-terminated string; a cue sheet of this shape is a few lines, so a big file is not one */
static char *read_cue_file(const char *path, char *err, size_t err_size) {
    FILE *f = fopen(path, "rb");
    char *buf;
    size_t n;

    if (f == NULL) {
        set_err(err, err_size, "cannot open cue: %.44s. Check read access.", strerror(errno));
        return NULL;
    }
    buf = malloc(CUE_MAX_SIZE + 1);
    if (buf == NULL) {
        fclose(f);
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    n = fread(buf, 1, CUE_MAX_SIZE + 1, f);
    if (ferror(f)) {
        set_err(err, err_size, "CUE read error. Check access.");
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    if (n <= CUE_MAX_SIZE) buf[n] = 0;
    const char *problem = NULL;
    if (!n) problem = "Empty file. Choose the original .cue, .chd or .pbp.";
    else if (!memcmp(buf, "\xff\xfe", 2) || !memcmp(buf, "\xfe\xff", 2))
        problem = "UTF-16 CUE. Save a copy as UTF-8.";
    else if (looks_like_utf16(buf, n))
        problem = "Looks like UTF-16. Save a copy as UTF-8.";
    else if (n >= 2 && !memcmp(buf, "\x1f\x8b", 2))
        problem = "Looks like gzip. Extract it, then choose the .cue, .chd or .pbp.";
    else if ((n >= 4 && !memcmp(buf, "PK\003\004", 4)) || !strncmp(buf, "Rar!", 4) || !strncmp(buf, "7z\xbc\xaf", 4))
        problem = "Archive. Extract it, then choose the .cue, .chd or .pbp.";
    else if (n > CUE_MAX_SIZE) problem = "Over 64 KiB. Choose the small .cue, or a .chd or .pbp.";
    else if (memchr(buf, 0, n)) problem = "Binary file. Choose the original .cue, .chd or .pbp, not a BIN or ISO.";
    if (problem) {
        set_err(err, err_size, "%s", problem);
        free(buf);
        return NULL;
    }
    return buf;
}

/* Bounded decimal metadata fields; unlike scanf integer conversions, overflow is an ordinary error. */
static int chd_uint(const char *text, unsigned *value) {
    char *end;
    unsigned long n;

    errno = 0;
    n = strtoul(text, &end, 10);
    if (errno || *text == 0 || *end != 0 || n > UINT32_MAX) {
        return -1;
    }
    *value = (unsigned)n;
    return 0;
}

/* CHTR/CHT2 formats are declared by libchdr's public chd.h. Each stored track is rounded up to four
 * frames; that padding is not a disc sector. Keep subcode in the hunk, pass only the raw 2352 bytes on.
 * Raw MODE1/MODE2 and AUDIO tracks are accepted; cooked tracks would need sector reconstruction. */
static PcCdImage *open_chd(const char *path, char *err, size_t err_size) {
    PcCdImage *image = calloc(1, sizeof(*image));
    const chd_header *header;
    chd_error result;
    uint64_t stored = 0, sectors = 0;
    u32 i;

    if (image == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    result = chd_open(path, CHD_OPEN_READ, NULL, &image->chd);
    if (result != CHDERR_NONE) {
        set_err(err, err_size, "CHD: %.54s. Check the file and read access.", chd_error_string(result));
        free(image);
        return NULL;
    }
    header = chd_get_header(image->chd);
    if (header->unitbytes != CHD_FRAME_SIZE || header->hunkbytes == 0 ||
        header->hunkbytes % CHD_FRAME_SIZE != 0 || header->hunkbytes > 64 * 1024 * 1024 ||
        header->logicalbytes % CHD_FRAME_SIZE != 0) {
        set_err(err, err_size, "CHD: expected 2448-byte CD frames and whole-frame hunks (at most 64 MiB)");
        goto fail;
    }
    for (i = 0; i <= PC_CD_MAX_TRACKS; i++) {
        char text[256], type[32], subtype[32], pgtype[32], pgsub[32];
        char num[32], count[32], pre[32] = "0", post[32] = "0";
        unsigned number, frames, pregap = 0, postgap = 0;
        uint32_t length;
        int fields, used = 0, modern = 1;
        ChdTrack *track;

        result = chd_get_metadata(image->chd, CDROM_TRACK_METADATA2_TAG, i, text, sizeof(text), &length, NULL, NULL);
        if (result == CHDERR_METADATA_NOT_FOUND) {
            modern = 0;
            result = chd_get_metadata(image->chd, CDROM_TRACK_METADATA_TAG, i, text, sizeof(text), &length, NULL, NULL);
        }
        if (result == CHDERR_METADATA_NOT_FOUND) {
            break;
        }
        if (result != CHDERR_NONE || length == 0 || length >= sizeof(text) || i == PC_CD_MAX_TRACKS) {
            set_err(err, err_size, "CHD: invalid CD track metadata");
            goto fail;
        }
        text[length] = 0;
        if (modern) {
            fields = sscanf(text, "TRACK:%31[0-9] TYPE:%31s SUBTYPE:%31s FRAMES:%31[0-9] PREGAP:%31[0-9] PGTYPE:%31s PGSUB:%31s POSTGAP:%31[0-9]%n",
                            num, type, subtype, count, pre, pgtype, pgsub, post, &used);
        } else {
            fields = sscanf(text, "TRACK:%31[0-9] TYPE:%31s SUBTYPE:%31s FRAMES:%31[0-9]%n", num, type, subtype, count, &used);
        }
        if (fields != (modern ? 8 : 4) || text[used] != 0 || chd_uint(num, &number) || chd_uint(count, &frames) ||
            chd_uint(pre, &pregap) || chd_uint(post, &postgap) || number != i + 1 || frames == 0 ||
            (modern && pgtype[0] == 'V' && pregap > frames) || (strcmp(type, "MODE2_RAW") && strcmp(type, "MODE1_RAW") && strcmp(type, "AUDIO")) ||
            (strcmp(subtype, "NONE") && strcmp(subtype, "RW") && strcmp(subtype, "RW_RAW"))) {
            set_err(err, err_size, "CHD: track %u: expected sequential raw CD tracks", i + 1);
            goto fail;
        }
        /* A V-prefixed PGTYPE means the pregap's frames are stored in the CHD. Otherwise it is a
         * generated gap before the stored frames. POSTGAP is generated after them. */
        track = &image->track[i];
        track->start = (u32)sectors;
        track->stored_start = (u32)stored;
        track->pregap = modern && pgtype[0] != 'V' ? pregap : 0;
        track->postgap = postgap;
        track->audio = strcmp(type, "AUDIO") == 0;
        sectors += (uint64_t)frames + track->pregap + postgap;
        stored += ((uint64_t)frames + 3) & ~(uint64_t)3;
        if (sectors > 0x7FFFFFFF - PC_CD_PREGAP || stored > header->logicalbytes / CHD_FRAME_SIZE) {
            set_err(err, err_size, "CHD: track extents exceed the image or LBA range");
            goto fail;
        }
        track->frames = frames + track->pregap + postgap;
        image->tracks++;
    }
    if (image->tracks == 0 || stored != header->logicalbytes / CHD_FRAME_SIZE) {
        set_err(err, err_size, "CHD: missing CD metadata or inconsistent track storage size");
        goto fail;
    }
    image->sectors = (u32)sectors;
    image->hunkbytes = header->hunkbytes;
    image->cached_hunk = (u32)-1;
    image->hunk = malloc(image->hunkbytes);
    if (image->hunk == NULL) {
        set_err(err, err_size, "CHD: out of memory for hunk");
        goto fail;
    }
    return image;
fail:
    pc_cd_image_close(image);
    return NULL;
}

/* A clipped sheet or filename can look like a different file. Keep the entire name on a separate line. */
static void bin_error(char *err, size_t size, const char *reason, const char *name) {
    if (strlen(reason) + 1 + strlen(name) < size)
        set_err(err, size, "%s\n%s", reason, name);
    else
        set_err(err, size, "%s", reason);
}

static PcCdImage *open_cue(const char *cue_path, char *err, size_t err_size) {
    char path[1024];
    PcCdCue cue;
    char *text;
    PcCdImage *image;
    int r;

    text = read_cue_file(cue_path, err, err_size);
    if (text == NULL) {
        return NULL;
    }
    r = pc_cd_cue_parse(text, &cue, err, err_size);
    free(text);
    if (r != 0) return NULL;
    image = calloc(1, sizeof(*image));
    if (!image) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    image->cue_tracks = cue.tracks;
    u32 next = 0;
    for (u32 f = 0; f < cue.files; ++f) {
        u32 first = next;
        while (next < cue.tracks && cue.track[next].file == f) ++next;
        const char *name = cue.file[f];
        struct stat st;
        char why[PC_CD_ERR_SIZE];
        FILE *bin = NULL;
        long long size = 0;
        r = pc_path_beside(cue_path, name, PC_WINDOWS_PATHS, path, sizeof(path));
        if (r == PC_PATH_DRIVE_RELATIVE) {
            set_err(err, err_size, "drive-relative FILE path: use a full path or a name relative to the CUE");
            goto fail;
        }
        if (r != PC_PATH_OK) {
            set_err(err, err_size, "BIN path too long. Move the files to a shorter path.");
            goto fail;
        }
        if (stat(path, &st) == 0 && !S_ISREG(st.st_mode)) {
            set_err(why, sizeof(why), "BIN is not a regular file. Check the FILE name.");
        } else if (!(bin = fopen(path, "rb"))) {
            set_err(why, sizeof(why), "Cannot open BIN: %.36s.", strerror(errno));
        } else if (fseeko(bin, 0, SEEK_END) || (size = (long long)ftello(bin)) < 0) {
            set_err(why, sizeof(why), "Cannot measure BIN. Check file access.");
        } else if (!size || size % PC_CD_SECTOR_SIZE || size / PC_CD_SECTOR_SIZE > 0x7fffffff - PC_CD_PREGAP) {
            set_err(why, sizeof(why), "BIN size %lld bytes is invalid.", size);
        } else {
            image->bin[f] = bin;
        }
        if (!image->bin[f]) {
            if (bin) fclose(bin);
            if (!f) {
                bin_error(err, err_size, why, name);
                goto fail;
            }
            fprintf(stderr, "CD: skipping audio BIN %s: %s\n", name, why);
            continue;
        }
        u32 sectors = (u32)(size / PC_CD_SECTOR_SIZE);
        for (u32 i = first; i < next; ++i) {
            const PcCueTrack *src = &cue.track[i];
            u32 end = i + 1 < next ? cue.track[i + 1].start : sectors;
            if (end > sectors || src->index_one >= end) {
                if (!i) {
                    bin_error(err, err_size, "Track 1 BIN is too short for the CUE.", name);
                    goto fail;
                }
                fprintf(stderr, "CD: audio BIN %s too short for track %u and following tracks in this file\n", name, i + 1);
                break;
            }
            u32 stored = end - src->start;
            if (!i) {
                image->data_frames = stored;
                strcpy(image->data_name, name);
            }
            /* The last generated postgap did not extend single-track images. */
            u32 post = cue.tracks == 1 ? 0 : src->postgap;
            uint64_t length = (uint64_t)stored + src->pregap + post;
            if (length + image->sectors > 0x7fffffff - PC_CD_PREGAP) {
                set_err(err, err_size, "CUE tracks exceed the sector range");
                goto fail;
            }
            ChdTrack *dst = &image->track[image->tracks++];
            dst->start = image->sectors;
            dst->frames = (u32)length;
            dst->stored_start = src->start;
            dst->pregap = src->pregap;
            dst->postgap = post;
            dst->bin = bin;
            image->sectors += dst->frames;
            if (i == 1 && cue.tracks == 2 && image->data_frames == 207145 && end - src->index_one < 15750)
                fprintf(stderr, "CD: audio track in %s is shorter than the US disc\n", name);
        }
    }
    return image;
fail:
    pc_cd_image_close(image);
    return NULL;
}

PcCdImage *pc_cd_image_open(const char *cue_path, char *err, size_t err_size) {

    /* Detect by magic as well as suffix, so renamed CHDs work and a damaged .chd fails as a CHD. */
    unsigned char magic[8];
    size_t len = strlen(cue_path);
    if (PC_WINDOWS_PATHS && pc_path_drive_relative(cue_path)) {
        set_err(err, err_size, "drive-relative disc path: use a full path including the drive and folder");
        return NULL;
    }
    FILE *probe = fopen(cue_path, "rb");
    int is_chd = len >= 4 && strcasecmp(cue_path + len - 4, ".chd") == 0;
    int is_pbp = len >= 4 && strcasecmp(cue_path + len - 4, ".pbp") == 0;
    if (probe != NULL) {
        size_t got = fread(magic, 1, sizeof(magic), probe);
        fclose(probe);
        if (got >= 4 && memcmp(magic, "\0PBP", 4) == 0) {
            is_pbp = 1;
        } else if (got == sizeof(magic) && memcmp(magic, "MComprHD", 8) == 0) {
            is_chd = 1;
            is_pbp = 0;
        }
    }
    if (is_pbp) {
        PcCdImage *image = calloc(1, sizeof(*image));
        if (image == NULL) {
            set_err(err, err_size, "PBP: out of memory");
            return NULL;
        }
        image->pbp = pc_pbp_open(cue_path, &image->sectors, err, err_size);
        if (image->pbp == NULL) {
            free(image);
            return NULL;
        }
        image->tracks = 1;
        image->track[0].frames = image->sectors;
        return image;
    }
    if (is_chd) {
        return open_chd(cue_path, err, err_size);
    }

    const char *ext = strrchr(cue_path, '.');
    if (ext && (!strcasecmp(ext, ".bin") || !strcasecmp(ext, ".iso"))) {
        set_err(err, err_size, "Choose the .cue, .chd or .pbp, not a BIN or ISO.");
        return NULL;
    }
    return open_cue(cue_path, err, err_size);
}

/* Check the US data extent without gaps or audio. A mixed sheet can be short even before the EXE. */
int pc_cd_image_check_us_data(const PcCdImage *image, int verified, char *err, size_t size) {
    if (image->bin[0] && (verified || image->cue_tracks > 1) && image->data_frames < 207145) {
        /* Without the verified program it may as well be another game's disc, and then the copy is good. */
        bin_error(err, size, verified ? "Track 1 BIN is too short for Mega Man Legends (USA). Check your copy."
                                      : "Track 1 BIN is too short for Mega Man Legends (USA). Choose that game, or check your copy.",
                  image->data_name);
        return -1;
    }
    return 0;
}

void pc_cd_image_close(PcCdImage *image) {
    if (image != NULL) {
        for (u32 i = 0; i < PC_CD_MAX_TRACKS; ++i) {
            if (image->bin[i]) fclose(image->bin[i]);
        }
        if (image->chd != NULL) {
            chd_close(image->chd);
        }
        pc_pbp_close(image->pbp);
        free(image->hunk);
        free(image);
    }
}

u32 pc_cd_image_sector_count(const PcCdImage *image) {
    return image->sectors;
}

u32 pc_cd_image_track_count(const PcCdImage *image) {
    return image->tracks;
}

int pc_cd_image_track(const PcCdImage *image, u32 track, u32 *start, u32 *frames) {
    if (track >= image->tracks) {
        return -1;
    }
    *start = image->track[track].start;
    *frames = image->track[track].frames;
    return 0;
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
    if (image->pbp != NULL) {
        return pc_pbp_read(image->pbp, (u32)lba, out, err, err_size);
    }
    {
        u32 i, relative, hunk;
        uint64_t offset;
        const ChdTrack *track = NULL;
        chd_error result;

        for (i = 0; i < image->tracks; i++) {
            if ((u32)lba - image->track[i].start < image->track[i].frames) {
                track = &image->track[i];
                break;
            }
        }
        if (track == NULL) {
            set_err(err, err_size, "sector %d has no track", (int)lba);
            return -1;
        }
        relative = (u32)lba - track->start;
        if (relative < track->pregap || relative >= track->frames - track->postgap) {
            memset(out, 0, PC_CD_SECTOR_SIZE);
            return 0;
        }
        offset = (uint64_t)track->stored_start + relative - track->pregap;
        if (track->bin) {
            if (fseeko(track->bin, (off_t)(offset * PC_CD_SECTOR_SIZE), SEEK_SET) ||
                fread(out, 1, PC_CD_SECTOR_SIZE, track->bin) != PC_CD_SECTOR_SIZE) {
                set_err(err, err_size, "reading sector %d of the image failed: %s", (int)lba,
                        ferror(track->bin) ? strerror(errno) : "short read");
                return -1;
            }
            return 0;
        }
        offset *= CHD_FRAME_SIZE;
        hunk = (u32)(offset / image->hunkbytes);
        if (hunk != image->cached_hunk) {
            image->cached_hunk = (u32)-1;
            result = chd_read(image->chd, hunk, image->hunk);
            if (result != CHDERR_NONE) {
                set_err(err, err_size, "CHD: reading sector %d: %s", (int)lba, chd_error_string(result));
                return -1;
            }
            image->cached_hunk = hunk;
        }
        memcpy(out, image->hunk + offset % image->hunkbytes, PC_CD_SECTOR_SIZE);
        /* CHD's CD audio samples are big endian; BINARY CUE sectors use little endian samples. */
        if (track->audio) {
            for (i = 0; i < PC_CD_SECTOR_SIZE; i += 2) {
                u8 byte = out[i];
                out[i] = out[i + 1];
                out[i + 1] = byte;
            }
        }
        return 0;
    }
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
