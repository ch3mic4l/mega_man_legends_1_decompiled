/* Linked into the real game by tests/test_fix_flicker_screen.py, behind tools/pc/wrap_probe.c, which compares each picture with one drawn by a
 * second GPU that never tears. This part adds, to the same report, one line whenever something of it changes:
 *
 *     AT pass=P main=M step=S stage=N area=A title=T free=F options=O page=G row=R option=V wrap=W wall=X
 *
 * free: Mega Man answers the buttons. options, page, row: the Options screen is up, and where in it. option: what the table says of "Fix flicker";
 * wrap: what the game's GPU does. wall, with FLICK_WALL=1: whether a wall below the screen, sent to that GPU in every pass once the options of
 * the pass are read and before the game draws, painted a pixel (-1: it could not be sent, no answer; -: not asked for); it stays in the lower buffer,
 * which the game paints over. And one line for each load, so that a pass has its moment `cd:N+K`: K = 1 at pass P.
 *
 *     LOAD pass=P cd=N
 *
 * With FLICK_SCRATCH=1 one line a pass, the hash of the scratchpad, which the RAM hash of wrap_probe.c does not hold:
 *
 *     SCRATCH pass=P sum=H
 *
 * Planted faults: FLICK_WALL=blind gives no answer while the GPU wraps. FLICK_POKE=P,Q changes the last byte of the RAM for pass P, and one byte of
 * the scratchpad for the hash of pass Q. */
#include "mojislot.h"
#include "plwork.h"
#include "runtime.h"
#include "taskrec.h"
#include "../src/pc/features/options/options_menu.h"

/* wrap_probe.c gives these names to its second GPU; here they are the game's own */
#undef gpu_soft_gp0
#undef gpu_soft_xfer_pending
u32 gpu_soft_gp0(const u32 *words, u32 count);
int gpu_soft_xfer_pending(void);

extern u8 Game_work[], D_800C4C48[];
extern s8 Game_stage, D_800C1B61[];
extern MojiSlot Moji_work[];
extern u32 Start_menu_step[], Pad_layout_message[];

static int wall(void) {
    static const u32 black[] = {0x02000000u, 256u << 16, 240u << 16 | 320u};
    static const u32 lower[] = {0xE3000000u | 256u << 10, 0xE4000000u | 495u << 10 | 319u, 0xE5000000u | 256u << 11, 0xE6000000u};
    static const u32 shape[] = {0x28FFFFFFu, 760u << 16 | 100u, 760u << 16 | 150u, 780u << 16 | 100u, 780u << 16 | 150u};
    GpuSoftEnv env;
    u32 x, y, painted = 0;

    if (strcmp(getenv("FLICK_WALL"), "blind") == 0 && gpu_soft_offset_wrap()) return -1;
    if (gpu_soft_xfer_pending()) return -1;     /* the words would go into the picture that is being sent: no answer, and the test fails */
    gpu_soft_env(&env);
    gpu_soft_gp0(black, 3);
    gpu_soft_gp0(lower, 4);
    gpu_soft_gp0(shape, 5);
    gpu_soft_gp0(env.e, 6);
    for (y = 256; y < 496; y++) {
        for (x = 0; x < 320; x++) painted += gpu_soft_vram()[y * GPU_SOFT_VRAM_W + x] != 0;
    }
    return painted != 0;
}

static void on_top(const PcPassEvent *ev) {
    static u32 cd;

    if (out != NULL && ev->cd != cd) fprintf(out, "LOAD pass=%u cd=%u\n", (unsigned)ev->pass, (unsigned)ev->cd);
    cd = ev->cd;
}

static void no_built(void) {
}

static void no_source(int kind, u32 id, int depth) {
    (void)kind, (void)id, (void)depth;
}

static void no_reject(int reason, int depth, u32 uv01, u32 uv23) {
    (void)reason, (void)depth, (void)uv01, (void)uv23;
}

__attribute__((constructor)) static void watch(void) {
    static const PcDrawObserver observer = {on_top, no_built, no_source, no_reject};

    pc_hooks_set_draw_observer(&observer);
}

/* after the pads are read, once a pass */
static void scratch(void) {
    static u32 done, ram_at, scratch_at;
    static int poked;
    const char *poke = getenv("FLICK_POKE");
    int here;

    if (getenv("FLICK_SCRATCH") == NULL || pass == done) return;
    done = pass;
    if (poke != NULL && ram_at == 0 && sscanf(poke, "%u,%u", &ram_at, &scratch_at) != 2) abort();
    if (poked || (poke != NULL && pass == ram_at)) {    /* changed, and in the next pass put back */
        ps1ram[PS1_RAM_SIZE - 1] ^= 1;
        poked = !poked;
    }
    here = poke != NULL && pass == scratch_at;
    g_scratch[PS1_SCRATCH_SIZE - 1] ^= (u8)here;
    fprintf(out, "SCRATCH pass=%u sum=%016llx\n", (unsigned)pass, (unsigned long long)mix(g_scratch, PS1_SCRATCH_SIZE));
    g_scratch[PS1_SCRATCH_SIZE - 1] ^= (u8)here;
}

void __real_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void) {
    static char before[240];
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    char line[240], painted[12] = "-";
    int up;

    __real_pc_hook_pads_update();
    if (out == NULL) return;
    scratch();
    if (getenv("FLICK_WALL") != NULL) snprintf(painted, sizeof(painted), "%d", wall());
    up = (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
    snprintf(line, sizeof(line), "main=%d step=%08x stage=%d area=%d title=%d free=%d options=%d page=%d row=%d option=%d wrap=%d wall=%s", Game_work[0],
             (unsigned)Start_menu_step[0], Game_stage, D_800C1B61[0], Title_task_rec.b.state, Game_work[0] == 3 && D_800C4C48[0] == 0 && (pl->f00 & pl->f06 & 1) != 0, up,
             pc_options_menu_page(), pc_options_menu_row(), pc_option(PC_OPT_FIX_FLICKER), gpu_soft_offset_wrap(), painted);
    if (strcmp(line, before) == 0) return;
    memcpy(before, line, sizeof(before));
    fprintf(out, "AT pass=%u %s\n", (unsigned)pass, line);
}
