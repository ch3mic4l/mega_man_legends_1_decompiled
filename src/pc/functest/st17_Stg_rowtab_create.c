/* DATA-OK: synthetic pool slots, in-use word and owner bytes; no game data.
 * PS1-layout: assembly model of st17 Stg_rowtab_create (FUNCTIONAL, src/ovl/st17/text_80101130.c) and its copies
 * st0a Stg_rowtab_create (src/ovl/st0a/text_801077D4.c), st0b Stg_rowtab_create (src/ovl/st0b/text_80101270.c; wrapped for
 * st0b_func_80111E90.c, so called as __real_) and st0d Stg_rowtab_create (below), each run on every case by its own entry. The slot comes from the real
 * allocator func_80031418 (its own test: func_80031418.c; pool D_8009F108, in-use word D_800987E8), modelled here by its documented
 * effects. Covers the full pool (NULL, no call), the count byte 0 / 7..0xFF (func_80031824 frees the slot, NULL), 1..6 rows, the
 * first-word wrap, and owners inside the slot: the owner byte is read after the +0..+0x10, +0x88, +0x89 and +6 stores and before
 * +0x8B, +0x93, +0x94, +0x98 and the row loop, so an aliased owner shows the asm's store order. The aliased owners sit at 4-aligned
 * offsets (a StgRec needs 4-byte alignment; UBSan), so their byte +1 probes +0xD and +0x89 (stored before) and +0x8D, +0x91, +0x95,
 * +0x99 (stored after). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
u8 *st17__Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);
u8 *st0a__Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);
/* st0b's and st0d's copies are wrapped behind the generic hook in wraps.c: call the real ones. */
u8 *__real_st0b__Stg_rowtab_create(u8 *owner, s8 count, s32 first);
u8 *__real_st0d__Stg_rowtab_create(u8 *owner, s8 count, s32 first);
typedef u8 *RowtabFn(StgRec *owner, s8 count, s32 first);
static u8 *st0b_rowtab(StgRec *owner, s8 count, s32 first) { return __real_st0b__Stg_rowtab_create((u8 *)owner, count, first); }
static u8 *st0d_rowtab(StgRec *owner, s8 count, s32 first) { return __real_st0d__Stg_rowtab_create((u8 *)owner, count, first); }
#define POOL 0x9F108u
#define SLOT 0x3C0u
#define INUSE 0x987E8u
#define OWN 0x1E0000u /* an owner outside the pool */
static u8 expected[16 * SLOT];
static int nfree;
static u8 *freed;
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static void free_hook(u8 *rec) { nfree++; freed = rec; }
static void run_case(RowtabFn *fn) {
    static const unsigned slots[] = {0, 3, 15, 16};
    static const u8 counts[] = {0, 1, 2, 5, 6, 7, 0x80, 0xFF};
    static const u32 firsts[] = {0, 0x12345678u, 0x7FFFFFFCu, 0xFFFFFFF8u};
    /* the owner's offset in the slot (its byte +1 is read); -1: the outside owner */
    static const int owners[] = {-1, 0, 0xC, 0x88, 0x8C, 0x90, 0x94, 0x98, 0x9C};
    FtFree *old_free = ft_hook_func_80031824;
    u8 *pool_saved = malloc(16 * SLOT), own_saved[4];
    u32 inuse_saved = g32(ps1ram, INUSE);
    unsigned s, c, w, o, n, cases = 0;
    FT_CHECK(pool_saved != NULL);
    if (pool_saved == NULL) return;
    memcpy(pool_saved, ps1ram + POOL, 16 * SLOT); memcpy(own_saved, ps1ram + OWN, 4);
    ft_hook_func_80031824 = free_hook;
    for (s = 0; s < 4; s++)
        for (c = 0; c < sizeof counts; c++)
            for (w = 0; w < 4; w++)
                for (o = 0; o < sizeof owners / sizeof owners[0]; o++) {
                    unsigned seed = ((s * 8 + c) * 4 + w) * 9 + o, k = slots[s];
                    u32 inuse = slots[s] ? ~(0xFFFFFFFFu >> slots[s]) : 0, ewant, fw = firsts[w];
                    u8 *rec = ps1ram + POOL + k * SLOT, *e = expected + k * SLOT, *ret, *owner;
                    int want_free = 0;
                    if (k == 16) inuse = 0xFFFFFFFFu;
                    inuse |= (seed * 0x9E37u) & 0xFFFF & (k == 16 ? 0xFFFFFFFFu : (0x7FFFFFFFu >> k)); /* low bits below the free one */
                    if (k < 16) inuse &= ~((1u << 31) >> k);
                    for (n = 0; n < 16 * SLOT; n++) expected[n] = (u8)(n * 37 + seed * 11 + (n >> 5));
                    memcpy(ps1ram + POOL, expected, 16 * SLOT);
                    p32(ps1ram, INUSE, inuse);
                    ps1ram[OWN + 1] = (u8)(seed * 3 + 0x5D);
                    owner = owners[o] < 0 || k == 16 ? ps1ram + OWN : rec + owners[o];
                    nfree = 0; freed = NULL;
                    /* the model */
                    ewant = inuse;
                    if (k < 16) {
                        ewant |= (1u << 31) >> k; /* func_80031418's own stores */
                        p32(e, 0x10, 0); p32(e, 0x78, 0); p32(e, 4, 0); p32(e, 0xC, 0); p32(e, 8, 0); p32(e, 0x74, 0);
                        e[2] = e[3] = 0; e[6] = 3; /* PS1-layout */
                        if (counts[c] == 0 || counts[c] >= 7) want_free = 1;
                        else {
                            u8 ob, *t = e + 0x88; /* PS1-layout */
                            unsigned row, ent;
                            e[0] = 1; e[2] = 0x12; e[3] = 2; e[0x88] = 3; e[4] = 0; /* PS1-layout */
                            p32(e, 0xC, 0); p32(e, 0x10, 0); e[0x89] = 0x3F; e[6] |= 0x20; /* PS1-layout */
                            ob = (owners[o] < 0) ? ps1ram[OWN + 1] : e[owners[o] + 1];
                            e[0x8B] = counts[c]; e[0x93] = 0; p32(e, 0x98, 0x2E808080u); p32(e, 0x94, 0); e[0x8A] = ob; /* PS1-layout */
                            for (row = 0; row < counts[c]; row++, fw += 8) {
                                t[4 + row] = 7;
                                for (ent = 0; ent < 8; ent++) {
                                    u8 *p = t + 0x14 + 0x80 * row + 0x10 * ent; /* PS1-layout */
                                    p32(p, 0, fw); p[4] = p[5] = p[6] = p[7] = 0; /* PS1-layout */
                                }
                            }
                        }
                    }
                    ret = fn((StgRec *)owner, (s8)counts[c], (s32)firsts[w]);
                    FT_CHECK(ret == (k < 16 && !want_free ? rec : NULL));
                    FT_CHECK(nfree == want_free && freed == (want_free ? rec : NULL));
                    FT_CHECK(g32(ps1ram, INUSE) == ewant);
                    FT_CHECK(memcmp(ps1ram + POOL, expected, 16 * SLOT) == 0);
                    cases++;
                }
    FT_CHECK(cases == 4 * 8 * 4 * 9);
    ft_hook_func_80031824 = old_free;
    memcpy(ps1ram + POOL, pool_saved, 16 * SLOT); memcpy(ps1ram + OWN, own_saved, 4);
    p32(ps1ram, INUSE, inuse_saved);
    free(pool_saved);
}
void functest_st17_Stg_rowtab_create(void) { run_case(st17__Stg_rowtab_create); }
void functest_st0a_Stg_rowtab_create(void) { run_case(st0a__Stg_rowtab_create); }
void functest_st0b_Stg_rowtab_create(void) { run_case(st0b_rowtab); }
/* st0d Stg_rowtab_create (text_80104C9C.c): its 81 instructions equal st17's but for the two local `j` targets. */
void functest_st0d_Stg_rowtab_create(void) { run_case(st0d_rowtab); }
