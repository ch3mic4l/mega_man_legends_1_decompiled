#ifndef PC_OLD_PATH_H
#define PC_OLD_PATH_H

/* What the bytes of a path in the settings file mean (m7-rel102fix1). 1.0 and 1.0.1 on Windows opened them in the PC's own code page;
 * since 1.0.2 the process code page is UTF-8. The same bytes can be good names in both, so the files on the disk decide. */

#include <stddef.h>

#define PC_PAGE_NONE 0      /* not Windows: a path is its bytes */
#define PC_PAGE_UTF8 65001  /* Windows, and the bytes mean what they meant to 1.0.1: nothing to convert */

typedef enum { PC_PATH_MISSING, PC_PATH_THERE, PC_PATH_UNKNOWN } PcPathThere; /* unknown: no such drive, no access, ... */

typedef enum {
    PC_OLD_PATH_SAME,   /* nothing to decide: the bytes are the path */
    PC_OLD_PATH_OLD,    /* the name in the old code page */
    PC_OLD_PATH_BOTH,   /* the same, and the UTF-8 name exists too */
    PC_OLD_PATH_UTF8,
    PC_OLD_PATH_UNSURE, /* cannot be told now: never make a card for it, never rewrite it */
    PC_OLD_PATH_NEITHER /* good in both and no file of either name (user_config.c): used as UTF-8, never marked as that */
} PcOldPath;

static inline int pc_path_ascii(const char *s) {
    while (*s != 0) if ((unsigned char)*s++ >= 0x80) return 0;
    return 1;
}

static inline int pc_path_utf8(const char *text) {
    const unsigned char *s = (const unsigned char *)text;
    while (*s != 0) {
        unsigned c = *s++, more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3, low = more == 1 ? 0x80 : more == 2 ? 0x800 : 0x10000;
        if (more == 0) continue;
        if (c < 0xC2 || c > 0xF4) return 0;
        c &= 0x3Fu >> more;
        for (unsigned i = 0; i < more; i++) {
            if ((*s & 0xC0) != 0x80) return 0;
            c = c << 6 | (*s++ & 0x3F);
        }
        if (c < low || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return 0;
    }
    return 1;
}

/* decodes: every byte has a meaning in `page`. old, utf8: whether the file of either name is there. */
static inline PcOldPath pc_old_path_pick(const char *bytes, unsigned page, int decodes, PcPathThere old, PcPathThere utf8) {
    if (page == PC_PAGE_NONE || page == PC_PAGE_UTF8 || pc_path_ascii(bytes)) return PC_OLD_PATH_SAME;
    if (old == PC_PATH_THERE) return utf8 == PC_PATH_THERE ? PC_OLD_PATH_BOTH : PC_OLD_PATH_OLD;
    if (pc_path_utf8(bytes)) return old == PC_PATH_MISSING ? PC_OLD_PATH_UTF8 : PC_OLD_PATH_UNSURE;
    return decodes ? PC_OLD_PATH_OLD : PC_OLD_PATH_UNSURE;
}

#if defined(_WIN32) || defined(PC_OLD_PATH_TEST)
/* src/pc/win/paths_win.c. The code page 1.0.1's file calls used, or PC_PAGE_UTF8 when this process still uses the same one. */
unsigned pc_old_page(void);
/* The name `bytes` had in `page`, as UTF-8. 1: exact; 0: some bytes have no meaning there and became what Windows puts for them, as in
 * 1.0.1's file calls; -1: no name. */
int pc_old_name(unsigned page, const char *bytes, char *out, size_t size);
PcPathThere pc_path_there(const char *utf8);
#else
static inline unsigned pc_old_page(void) { return PC_PAGE_NONE; }
static inline int pc_old_name(unsigned page, const char *bytes, char *out, size_t size) {
    (void)page; (void)bytes; (void)out; (void)size;
    return -1;
}
static inline PcPathThere pc_path_there(const char *utf8) { (void)utf8; return PC_PATH_UNKNOWN; }
#endif

#endif
