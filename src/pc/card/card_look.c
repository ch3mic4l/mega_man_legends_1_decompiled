/* card_look.h: the launcher's look at a memory card path. The card host (card_host.c, win/card_host_win.c) stays the judge at the
 * start; this says the same verdict early, in a player's words. */
#include "card_look.h"
#include "card20.h"
#include "card_host.h"
#include "mcd.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#define ROOM (PATH_MAX + 8)

/* literal formats only: the compiler checks every message's arguments */
#define SAY(k, ...) (out->kind = (k), (void)snprintf(out->text, sizeof(out->text), __VA_ARGS__))

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

static int ends_with(const char *path, const char *ext) {
    size_t n = strlen(path), m = strlen(ext);
    if (n < m) return 0;
    for (size_t i = 0; i < m; i++) {
        char c = path[n - m + i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));
        if (c != ext[i]) return 0;
    }
    return 1;
}

/* by name, as the host's foreign_ext */
static const char *foreign_name(const char *path) {
    static const char *const exts[] = {".gme", ".vmp", ".psv"};
    for (size_t i = 0; i < sizeof(exts) / sizeof(exts[0]); i++)
        if (ends_with(path, exts[i])) return exts[i];
    return NULL;
}

/* by the first bytes, as the host's foreign_format */
static const char *foreign_head(const unsigned char *head, size_t n) {
    if (n >= 11 && memcmp(head, "123-456-STD", 11) == 0) return ".gme";
    if (n >= 4 && memcmp(head, "\0PMV", 4) == 0) return ".vmp";
    if (n >= 4 && memcmp(head, "\0VSP", 4) == 0) return ".psv";
    return NULL;
}

/* 0 a regular file, 1 nothing there, 2 something that is no regular file (with `nolink`: a link too), 3 cannot tell, 4 a link that
 * leads nowhere (the host's resolve_name refuses one at the card's name and on the way to it) */
static int what_is(const char *path, long long *size, int nolink) {
    struct stat st;
#ifndef _WIN32
    if (nolink && lstat(path, &st) == 0 && S_ISLNK(st.st_mode)) return 2;
#else
    (void)nolink;
#endif
    if (stat(path, &st) != 0) {
        if (errno != ENOENT && errno != ENOTDIR) return 3;
#ifndef _WIN32
        if (lstat(path, &st) == 0 && S_ISLNK(st.st_mode)) return 4;
#endif
        return 1;
    }
    if (!S_ISREG(st.st_mode)) return 2;
    *size = (long long)st.st_size;
    return 0;
}

static void (*read_hook)(const char *path);

/* card_look.h */
void pc_card_look_set_read_hook(void (*hook)(const char *path)) { read_hook = hook; }

/* The whole image of a file known to be MCD_SIZE bytes; 0, or -1 (no open, a short read, a read error: the file may have changed
 * since its size was looked at). `head` gets the first bytes of a file of any size. */
static int read_card(const char *path, unsigned char *img, unsigned char head[16], size_t *head_n) {
    FILE *f;
    size_t got;
    *head_n = 0;
    if (read_hook != NULL) read_hook(path);
    f = fopen(path, "rb");
    if (f == NULL) return -1;
    got = fread(img, 1, MCD_SIZE, f);
    *head_n = got < 16 ? got : 16;
    memcpy(head, img, *head_n);
    fclose(f);
    return got == MCD_SIZE ? 0 : -1;
}

/* as the host's faccessat(R_OK | W_OK) on a card that is there (Windows: its open for reading and writing meets the read-only mark) */
static int can_write(const char *path) {
#ifdef _WIN32
    return _access(path, 6) == 0;
#else
    return access(path, R_OK | W_OK) == 0;
#endif
}

static int us_saves(const unsigned char *img) {
    McdIter it;
    McdEntry entry;
    int n = 0;
    McdResult rc = mcd_first(img, "BASLUS-00603*", &it, &entry);
    while (rc == MCD_OK) {
        n++;
        rc = mcd_next(img, &it, &entry);
    }
    return n;
}

#define EXPORT "Export it as a raw 128 KB memory card (.mcd, 131,072 bytes) with a memory card manager, then choose that file."
#define COPIES "2.0 copies it to \"%.200s\" beside it at the first start and leaves this file unchanged."

/* A card the files allow (`out` holds the note) is then put to the card host's own opening of its folders and files
 * (pc_cardhost_probe_player: it opens and closes, and makes nothing): what the host cannot open is refused here, in a player's words.
 * `links_only`: `out` already holds a refusal the file's own bytes gave; only the host's answer "it is a link" replaces its words
 * (Windows: the C library reads through a link, or reads nothing from it, and would call it a short or unreadable file). */
static void ask_host(const char *given, PcCardLook *out, int links_only) {
    char where[ROOM], err[512] = "";
    const char *name;
    int nothing, stop;

    nothing = out->kind == PC_CARD_LOOK_NEW;                /* no file was found under the name */
    stop = pc_cardhost_probe_player(given, where, sizeof(where), err, sizeof(err));
    if (stop == PC_CARDHOST_PROBE_OK) return;
    if (links_only && stop != PC_CARDHOST_PROBE_FILE_LINK && stop != PC_CARDHOST_PROBE_20_LINK) return;
    for (char *p = where; *p; p++)
        if (*p == '\\') *p = '/';
    name = base_name(where);
    if (name[0] == 0) name = where;                         /* the top folder */
    memset(out, 0, sizeof(*out));
    switch (stop) {
    case PC_CARDHOST_PROBE_FOLDER:
        SAY(PC_CARD_LOOK_UNREADABLE,
            "The folder \"%.200s\" on the way to this card cannot be opened for reading, so the game cannot use a card there: allow "
            "reading that folder, or choose a card in another folder.", name);
        break;
    case PC_CARDHOST_PROBE_FOLDER_LINK:
        SAY(PC_CARD_LOOK_NOT_FILE,
            "\"%.200s\" on the way to this card is a link, not a real folder, and the game does not go through links to a card (a "
            "link that leads nowhere is one too): choose the card in its real folder.", name);
        break;
    case PC_CARDHOST_PROBE_FILE_LINK:
        if (nothing)
            SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" is a link that leads nowhere, not a memory card file.", name);
        else
            SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" is a link, not a memory card file: choose a real card file, not a link to one.", name);
        break;
    case PC_CARDHOST_PROBE_FILE:
        SAY(PC_CARD_LOOK_UNREADABLE,
            "\"%.200s\" cannot be opened as a plain memory card file now (another program may have it open).", name);
        break;
    case PC_CARDHOST_PROBE_20_LINK:
        SAY(PC_CARD_LOOK_BAD_20,
            "\"%.200s\" beside this card should be 2.0's own card, but it is a link. 2.0 does not touch it: move it away, or choose "
            "another card.", name);
        break;
    case PC_CARDHOST_PROBE_20:
        SAY(PC_CARD_LOOK_BAD_20,
            "2.0's own card \"%.200s\" beside this file cannot be opened as a plain memory card file now (another program may have it "
            "open): close that program, move the file away, or choose another card.", name);
        break;
    default:                                                /* PC_CARDHOST_PROBE_NAME, and any answer this does not know: refused */
#ifdef _WIN32
        if (err[0] != 0 && strpbrk(err, "/\\") == NULL)     /* the Windows host's own sentence about a name, when it holds no path */
            SAY(PC_CARD_LOOK_PATH, "This path cannot be used for a memory card: %.300s.", err);
        else
#endif
            SAY(PC_CARD_LOOK_UNREADABLE, "The game cannot get to this card (no access to it or to a folder on the way).");
        break;
    }
}

/* a refusal for the file's own sake, on Windows: the host says whether the file is a link (ask_host) */
#ifdef _WIN32
#define OR_A_LINK() ask_host(given, out, 1)
#else
#define OR_A_LINK() ((void)0)
#endif

void pc_card_look(const char *given, PcCardLook *out) {
    static unsigned char img[MCD_SIZE];                     /* one caller at a time: the launcher's own thread */
    char path[ROOM], dest[ROOM], up[ROOM];
    unsigned char head[16];
    size_t head_n = 0, n = given != NULL ? strlen(given) : 0;
    long long size = 0, dest_size = 0;
    const char *ext, *name, *dest_name;
    int there, dest_there;

    memset(out, 0, sizeof(*out));
    if (n == 0 || given[n - 1] == '/' || given[n - 1] == '\\') {
        SAY(PC_CARD_LOOK_PATH, "This names a folder. Add the card file's name.");
        return;
    }
    if (n >= PATH_MAX) {
        SAY(PC_CARD_LOOK_PATH, "This path is too long.");
        return;
    }
    memcpy(path, given, n + 1);
#ifdef _WIN32
    for (char *p = path; *p; p++)
        if (*p == '\\') *p = '/';
#else
    {
        /* the host names the 2.0 card beside the file a link leads to */
        char *real = realpath(path, NULL);
        if (real != NULL) {
            if (strlen(real) < PATH_MAX) strcpy(path, real);
            free(real);
        }
    }
#endif
    name = base_name(path);
    /* the name as given too (the host refuses a link whose own name ends in -2.0), then the file it leads to */
    if (card20_path(given, dest, sizeof(dest)) != 0 || card20_path(path, dest, sizeof(dest)) != 0) {
        if (strlen(path) + sizeof("-2.0") > sizeof(dest))
            SAY(PC_CARD_LOOK_PATH, "This path is too long.");
        else
            SAY(PC_CARD_LOOK_OWN,
                "\"%.200s\" is one of 2.0's own card files (its name ends in -2.0). Choose the card without -2.0 in its name: "
                "2.0 finds this file by itself and keeps playing on it.", name);
        return;
    }
    dest_name = base_name(dest);
    ext = foreign_name(path);
    if (ext != NULL) {
        SAY(PC_CARD_LOOK_FOREIGN, "A %s file is not a raw memory card and cannot be used as it is. " EXPORT, ext);
        return;
    }
    /* a file on the way to the card where a folder is needed */
    snprintf(up, sizeof(up), "%s", path);
    for (;;) {
        char *slash = strrchr(up, '/');
        long long ignored;
        int is;
        if (slash == NULL || slash == up) break;
        *slash = 0;
#ifdef _WIN32
        if (slash == up + 2 && up[1] == ':') break;         /* the drive */
#endif
        is = what_is(up, &ignored, 0);
        if (is == 0) {
            SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" on the way to this card is a file, not a folder.", base_name(up));
            return;
        }
        if (is == 4) {
            SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" on the way to this card is a link that leads nowhere.", base_name(up));
            return;
        }
        if (is != 1) break;                                 /* a folder (or what the start will name) */
    }
    there = what_is(path, &size, 0);
    dest_there = what_is(dest, &dest_size, 1);
    if (there == 2) {
        SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" is a folder, not a memory card file. Choose a file in it.", name);
        return;
    }
    if (there == 4) {
        SAY(PC_CARD_LOOK_NOT_FILE, "\"%.200s\" is a link that leads nowhere, not a memory card file.", name);
        return;
    }
    if (there == 3) {
        SAY(PC_CARD_LOOK_UNREADABLE, "\"%.200s\" cannot be looked at (no access to it or to its folder).", name);
        return;
    }
    if (dest_there == 2 || dest_there == 3 || (dest_there == 0 && dest_size != (long long)MCD_SIZE)) {
        SAY(PC_CARD_LOOK_BAD_20,
            "\"%.200s\" beside this card should be 2.0's own card, but it is not a memory card image. 2.0 does not touch it: "
            "move it away, or choose another card.", dest_name);
        OR_A_LINK();
        return;
    }
    if (dest_there == 0) {
        /* today's 2.0 card stays; the start does not read the file again. It reads and writes the 2.0 card: one it cannot read
         * whole or cannot write is refused at the start, so here too (a readable card that is not formatted is fine: the note). */
        if (read_card(dest, img, head, &head_n) != 0) {
            SAY(PC_CARD_LOOK_BAD_20,
                "2.0's own card \"%.200s\" beside this file cannot be read, so the game cannot play on it: allow reading it, move it "
                "away, or choose another card.", dest_name);
            OR_A_LINK();
            return;
        }
        if (!can_write(dest)) {
            SAY(PC_CARD_LOOK_BAD_20,
                "2.0's own card \"%.200s\" beside this file is read-only, so the game cannot save on it: allow writing to it, move it "
                "away, or choose another card.", dest_name);
            return;
        }
        out->saves = mcd_formatted(img) ? us_saves(img) : -1;
        if (there == 0)
            SAY(PC_CARD_LOOK_KEPT,
                "\"%.200s\" is already beside this file: 2.0 keeps playing on that card and does not copy \"%.200s\" again. "
                "Neither file is overwritten.", dest_name, name);
        else
            SAY(PC_CARD_LOOK_KEPT, "2.0 keeps playing on its card \"%.200s\" here. Nothing is overwritten.", dest_name);
        ask_host(given, out, 0);
        return;
    }
    if (there == 1) {
        SAY(PC_CARD_LOOK_NEW, "There is no file \"%.200s\" yet: 2.0 starts a blank card, \"%.200s\".", name, dest_name);
        ask_host(given, out, 0);
        return;
    }
    if (size != (long long)MCD_SIZE) {
        const char *looks;
        (void)read_card(path, img, head, &head_n);
        looks = foreign_head(head, head_n);
        if (looks != NULL)
            SAY(PC_CARD_LOOK_SIZE, "This looks like a %s file, not a raw memory card (it is %lld bytes). " EXPORT, looks, size);
        else
            SAY(PC_CARD_LOOK_SIZE,
                "This file is %lld bytes. A memory card image is exactly 131,072 bytes (128 KB): choose a raw card file (.mcd, .mcr).",
                size);
        OR_A_LINK();
        return;
    }
    if (read_card(path, img, head, &head_n) != 0) {
        SAY(PC_CARD_LOOK_UNREADABLE, "\"%.200s\" cannot be read.", name);
        OR_A_LINK();
        return;
    }
    if (!mcd_formatted(img)) {
        SAY(PC_CARD_LOOK_UNFORMATTED,
            "This file has a memory card's size but is not a formatted card. It can be used: " COPIES
            " The game will offer to format the copy.", dest_name);
        ask_host(given, out, 0);
        return;
    }
    out->saves = us_saves(img);
    if (out->saves == 0)
        SAY(PC_CARD_LOOK_EMPTY,
            "There is no Mega Man Legends save from the US version on this card. It can still be used: " COPIES, dest_name);
    else
        SAY(PC_CARD_LOOK_SAVES, "This card holds %d Mega Man Legends save%s (US version). " COPIES, out->saves,
            out->saves == 1 ? "" : "s", dest_name);
    ask_host(given, out, 0);
}
