/* DATA-OK: test scaffolding only, no game data. */
/* A recording double for the generic hook (wraps.h, `ft_gen_hook`), shared by the m7-ftcov1b tests: every call is logged (kind and
 * three arguments) and a copy of the record region is taken at call time; the test's `ftc_effect` (may be NULL) gives the return
 * value and may store into RAM ("the callee changed this"). Each test file includes this once (static state per test). */
#ifndef FTCOV_H
#define FTCOV_H
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

#define FTC_MAX 16
#define FTC_SNAP 0x400u
typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[FTC_SNAP];
} FtcCall;
static FtcCall ftc_log[FTC_MAX];
static unsigned ftc_n;
static u32 ftc_rec;                        /* ps1ram offset of the record snapped at each call */
static long long (*ftc_effect)(unsigned n, int kind, long long a, long long b, long long c);

static inline long long ftc_hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(ftc_n < FTC_MAX);
    if (ftc_n < FTC_MAX) {
        FtcCall *e = &ftc_log[ftc_n];
        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        memcpy(e->snap, ps1ram + ftc_rec, FTC_SNAP);
    }
    ftc_n++;
    return ftc_effect != NULL ? ftc_effect(ftc_n - 1, kind, a, b, c) : 0;
}
static FtGenHook *ftc_saved;
static inline void ftc_begin(u32 rec) {
    ftc_saved = ft_gen_hook;
    ft_gen_hook = ftc_hook;
    ftc_rec = rec;
    ftc_n = 0;
    ftc_effect = NULL;
}
static inline void ftc_end(void) { ft_gen_hook = ftc_saved; }
static inline long long ftc_p(u32 off) { return (long long)(intptr_t)(ps1ram + off); }
/* call n has this kind and arguments */
static inline int ftc_is(unsigned n, int kind, long long a, long long b, long long c) {
    return n < ftc_n && ftc_log[n].kind == kind && ftc_log[n].a == a && ftc_log[n].b == b && ftc_log[n].c == c;
}
static inline void ftc_put16(u8 *p, unsigned off, u32 v) { u16 h = (u16)v; memcpy(p + off, &h, 2); }
static inline void ftc_put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static inline u32 ftc_get16(const u8 *p, unsigned off) { u16 h; memcpy(&h, p + off, 2); return h; }
static inline u32 ftc_get32(const u8 *p, unsigned off) { u32 w; memcpy(&w, p + off, 4); return w; }
static inline s32 ftc_s16(u32 v) { return (s32)(s16)(u16)v; }
static inline void ftc_fill(u8 *p, unsigned n, unsigned seed) {
    unsigned i;
    for (i = 0; i < n; i++) p[i] = (u8)(i * 37u + seed * 11u + 0x5a);
}
#endif
