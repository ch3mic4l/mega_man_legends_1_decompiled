/* DATA-OK: synthetic fixtures and hand-derived instruction semantics.
 * The asm calls 17AB4(rec), 17910(owner,4), 17930(owner,7),
 * 800322A8(rec,0x16,0), then reloads/increments byte +8. Recording doubles
 * implement the owner setters and scripted changes to +8. Snapshots check
 * call order and argument identity, including overlapping records. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ovl/st1a_decls.h"
#include <stdint.h>
#include <string.h>

void st1a__St1a_init_actor_owner_states(void *, void *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_init_actor_owner_states), StgFnSub), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x1000u
typedef struct { int kind; u32 a, b, c; u8 state[SIZE]; } Call;
typedef struct { unsigned n; Call call[4]; } Log;
static u8 initial[SIZE], expected[SIZE], alternative[SIZE];
static Log model_log, actual_log;
static u8 *image;
static Log *logp;
static u32 owner;
static unsigned mode;
static u8 replacement;

/* PS1-layout: the synthetic setter writes word bytes +0 through +3. */
static void word(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static void event(int kind, u32 a, u32 b, u32 c) {
    Call *call = &logp->call[logp->n++];
    u8 *arg = image + (a - REC);
    call->kind = kind; call->a = a; call->b = b; call->c = c;
    memcpy(call->state, image, SIZE);
    if (kind == FTG_ST1A_7AB4 && (mode & 1)) image[8] = replacement;
    if (kind == FTG_ST1A_7910) {
        arg[8] = arg[9] = 0; /* PS1-layout: phase bytes +8/+9 */
        word(arg, 0xa35c0000u + b);
    }
    if (kind == FTG_ST1A_7930) {
        arg[10] = arg[11] = 0; /* PS1-layout: state bytes +10/+11 */
        word(arg + 4, 0xc5190000u + b); /* PS1-layout: owner word +4 */
    }
    if (kind == FTG_22A8 && (mode & 2)) image[8] = (u8)(replacement + 19u);
}
static long long hook(int kind, long long a, long long b, long long c) {
    event(kind, (u32)((u8 *)(intptr_t)a - ps1ram), (u32)b, (u32)c);
    return 0;
}
static void model(unsigned mutant) {
    event(FTG_ST1A_7AB4, REC, 0, 0);
    if (mutant == 1) {
        event(FTG_ST1A_7930, owner, 7, 0);
        event(FTG_ST1A_7910, owner, 4, 0);
    } else {
        event(FTG_ST1A_7910, owner, mutant == 2 ? 5 : 4, 0);
        event(FTG_ST1A_7930, owner, 7, 0);
    }
    if (mutant == 3) image[8]++;
    event(FTG_22A8, REC, 0x16, 0);
    if (mutant != 3) image[8]++;
}
void functest_st1a_St1a_init_actor_owner_states(void) {
    static const u32 owners[] = {REC + 0x800u, REC, REC + 0x4e0u, REC + 4, REC + 8};
    u8 saved[SIZE];
    unsigned a, n, m, i, killed[4] = {0};
    memcpy(saved, ps1ram + REC, SIZE);
    for (i = 0; i < SIZE; ++i) initial[i] = (u8)(i * 53u + 7u);
    for (a = 0; a < 5; ++a) for (mode = 0; mode < 4; ++mode) for (n = 0; n < 256; ++n) {
        owner = owners[a]; initial[8] = (u8)n; replacement = (u8)(n + 31u);
        memset(&model_log, 0, sizeof model_log);
        memcpy(expected, initial, SIZE); image = expected; logp = &model_log; model(0);
        memset(&actual_log, 0, sizeof actual_log);
        memcpy(ps1ram + REC, initial, SIZE); image = ps1ram + REC; logp = &actual_log;
        ft_gen_hook = hook;
        st1a__St1a_init_actor_owner_states(ps1ram + REC, ps1ram + owner);
        ft_gen_hook = NULL;
        FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
        FT_CHECK(memcmp(&model_log, &actual_log, sizeof model_log) == 0);
        for (m = 1; m <= 3; ++m) {
            memset(&actual_log, 0, sizeof actual_log);
            memcpy(alternative, initial, SIZE); image = alternative; logp = &actual_log; model(m);
            if (memcmp(expected, alternative, SIZE) || memcmp(&model_log, &actual_log, sizeof model_log)) ++killed[m];
        }
    }
    for (i = 1; i <= 3; ++i) FT_CHECK(killed[i] == 5120);
    memcpy(ps1ram + REC, saved, SIZE);
}
