/* DATA-OK: synthetic fixtures and hand-derived instruction semantics only. */
/* St1a_actor_init_with_owner.s: jal 17AB4(rec), lbu/addiu/sb +8, jal 18138(rec,owner).
 * The recording callees overwrite +8 to expose early loads; their snapshots
 * expose a moved/missing increment and swapped arguments. All 256 byte values
 * are tested, including wrap, with separate, identical and embedded owners.
 * The two model mutants are synthetic controls. Real-body mutant results are
 * recorded separately; the saved RAM window and generic hook are restored
 * and checked before returning. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st1a__St1a_actor_init_with_owner(void *, void *);
typedef void InitHandler(void *, void *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_actor_init_with_owner), InitHandler), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x1000u
#define MAXCALL 5

typedef struct { int kind; u32 a, b, c; u8 state[SIZE]; } Call;
typedef struct { unsigned n; Call call[MAXCALL]; } Log;
static u8 before[SIZE], expected[SIZE], actual[SIZE];
static u8 *image;
static Log model_log, game_log;
static Log *logp;
static u32 owner_off;
static unsigned overwrite;
static u8 replacement;

static void event(int kind, u32 a, u32 b, u32 c) {
    Call *p = &logp->call[logp->n++];
    p->kind = kind; p->a = a; p->b = b; p->c = c;
    memcpy(p->state, image, SIZE);
    if (overwrite && kind == FTG_ST1A_7AB4)
        image[8] = replacement;
}
static long long hook(int kind, long long a, long long b, long long c) {
    u32 pa = (u32)((u8 *)(intptr_t)a - ps1ram);
    u32 pb = kind == FTG_ST1A_8138 ? (u32)((u8 *)(intptr_t)b - ps1ram) : (u32)b;
    event(kind, pa, pb, (u32)c);
    return 0;
}
static void model(unsigned mutant) {
    u8 early = image[8];
    event(FTG_ST1A_7AB4, REC, 0, 0);
    if (mutant != 2)
        image[8] = (u8)((mutant == 1 ? early : image[8]) + 1u);
    event(FTG_ST1A_8138, REC, owner_off, 0);
}
void functest_st1a_St1a_actor_init_with_owner(void) {
    static const u32 owners[] = {REC + 0x800u, REC, REC + 0x4e0u};
    unsigned i, n, mode, killed[3] = {0};
    u8 saved[SIZE];
    FtGenHook *old_hook = ft_gen_hook;
    memcpy(saved, ps1ram + REC, SIZE);
    for (i = 0; i < SIZE; i++) before[i] = (u8)(i * 37u + 19u);
    for (mode = 0; mode < 6; mode++) {
        owner_off = owners[mode % 3]; overwrite = mode / 3;
        for (n = 0; n < 256; n++) {
            before[8] = (u8)n; replacement = (u8)(n + 37u);
            memset(&model_log, 0, sizeof model_log);
            memcpy(expected, before, SIZE); image = expected; logp = &model_log;
            model(0);
            memset(&game_log, 0, sizeof game_log);
            memcpy(ps1ram + REC, before, SIZE); image = ps1ram + REC; logp = &game_log;
            ft_gen_hook = hook;
            st1a__St1a_actor_init_with_owner(ps1ram + REC, ps1ram + owner_off);
            ft_gen_hook = old_hook;
            FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
            FT_CHECK(memcmp(&model_log, &game_log, sizeof model_log) == 0);
            FT_CHECK(ps1ram[REC + 8] == (u8)((overwrite ? replacement : n) + 1u));
            for (i = 1; i <= 2; i++) {
                memset(&game_log, 0, sizeof game_log);
                memcpy(actual, before, SIZE); image = actual; logp = &game_log;
                model(i);
                if (memcmp(expected, actual, SIZE) || memcmp(&model_log, &game_log, sizeof model_log)) killed[i]++;
            }
        }
    }
    FT_CHECK(killed[1] >= 768); FT_CHECK(killed[2] == 1536);
    memcpy(ps1ram + REC, saved, SIZE);
    ft_gen_hook = old_hook;
    FT_CHECK(memcmp(ps1ram + REC, saved, SIZE) == 0);
    FT_CHECK(ft_gen_hook == old_hook);
}
