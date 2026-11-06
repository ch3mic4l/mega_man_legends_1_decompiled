/* DATA-OK: synthetic PS1-layout records, guards and call-boundary snapshots.
 * All offsets below are PS1-layout byte offsets, independent of host structs. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define KBASE 0x160000u
#define KSIZE 0x1000u
#define KAUX 0x700u
#define KOTHER 0x800u
#define KEFF 0xA00u
static u8 ke[KSIZE], *ksaved;
static unsigned kn, ki;
static u8 *kglobal;
static u8 kg[20];
typedef struct {
    int id;
    long long a, b, c, result;
    u8 bytes[KSIZE], global[20];
    unsigned writes, off[8];
    u8 value[8];
} KEvent;
static KEvent kev[16];
static FtGenHook *kold;
static int koldwrap;
static long long kp(unsigned off) { return (intptr_t)(ps1ram + KBASE + off); }
static inline void kb(unsigned off, u8 v) { ke[off] = v; }
static inline void kh(unsigned off, u16 v) { memcpy(ke + off, &v, 2); }
static inline void kw(unsigned off, u32 v) { memcpy(ke + off, &v, 4); }
static inline u16 krh(unsigned off) { u16 v; memcpy(&v, ke + off, 2); return v; }
static inline void kgw(unsigned off, s32 v) { memcpy(kg + off, &v, 4); }
static inline void kevent(int id, long long a, long long b, long long c) {
    KEvent *v;
    FT_CHECK(kn < 16);
    v = &kev[kn++]; memset(v, 0, sizeof *v);
    v->id = id; v->a = a; v->b = b; v->c = c;
    memcpy(v->bytes, ke, KSIZE); memcpy(v->global, kg, 20);
}
/* A scripted opaque callee writes these bytes; the model then continues from
 * those values, checking that the caller reloads them at the asm's boundaries. */
static inline void kpoke(unsigned off, u8 value) {
    KEvent *v = &kev[kn - 1]; unsigned n = v->writes++;
    FT_CHECK(n < 8); v->off[n] = off; v->value[n] = value; kb(off, value);
}
static long long khook(int id, long long a, long long b, long long c) {
    KEvent *v; unsigned j;
    FT_CHECK(ki < kn); if (ki >= kn) return 0;
    v = &kev[ki++];
    FT_CHECK(id == v->id && a == v->a && b == v->b && c == v->c);
    FT_CHECK(memcmp(ps1ram + KBASE, v->bytes, KSIZE) == 0);
    if (kglobal) FT_CHECK(memcmp(kglobal, v->global, 20) == 0);
    for (j = 0; j < v->writes; j++) ps1ram[KBASE + v->off[j]] = v->value[j];
    return v->result;
}
static int kbegin(void) {
    ksaved = malloc(PS1_RAM_SIZE); FT_CHECK(ksaved != NULL);
    if (!ksaved) return 0;
    memcpy(ksaved, ps1ram, PS1_RAM_SIZE); kold = ft_gen_hook; ft_gen_hook = khook;
    koldwrap = ft_st1a_ftcov1k_wrap; ft_st1a_ftcov1k_wrap = 1;
    kglobal = NULL; return 1;
}
static inline void kseed(unsigned seed) {
    unsigned j;
    for (j = 0; j < KSIZE; j++) ke[j] = (u8)(seed * 71 + j * 37 + (j >> 3));
    kn = ki = 0;
}
static inline void kinput(void) { memcpy(ps1ram + KBASE, ke, KSIZE); }
static inline void kfinish(void) {
    FT_CHECK(ki == kn); FT_CHECK(memcmp(ps1ram + KBASE, ke, KSIZE) == 0);
    if (kglobal) FT_CHECK(memcmp(kglobal, kg, 20) == 0);
}
static inline void kend(void) {
    ft_gen_hook = kold; ft_st1a_ftcov1k_wrap = koldwrap;
    memcpy(ps1ram, ksaved, PS1_RAM_SIZE); free(ksaved);
}
