/* Linked into the real game by tests/test_options_screen.py, which wraps the frame and pads_update hooks. It plays with random buttons (TWIN_SEED) and
 * writes one line for every pass of the frame loop to TWIN_ROWS:
 *
 *     PASS RAM PADS CALLS PICTURE | MASK MAIN TITLE AT_TITLE STEP SCENE STAGE OPEN
 *
 * RAM is a sum of the whole arena (ps1ram first) and the scratchpad at the top of the pass, PADS one of the same memory just after each run of the
 * pads_update handlers since the last top (CALLS of them), PICTURE one of the display area and of what the Options pages lay over it. The rest says where the game is.
 * The buttons never open the Options screen (allowed()). With TWIN_OPEN=1 they do, from the title. TWIN_POKE=ram|pads|picture:PASS changes one
 * byte or pixel for that one sum and puts it back. */
#include "display.h"
#include "gpu_soft.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "runtime.h"
#include "taskrec.h"
#include "../src/pc/features/options/options_screen.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define START_STATE 4                       /* Game_work[0] in the START menu */
#define SETTLE 8                            /* passes without a direction before a menu's answer is safe: the cursor has stopped */
#define GAME_STARTS 1                       /* Game_work[0] once the title's menu has started a game */
enum { TITLE_MENU = 4, TITLE_OPTIONS = 6 }; /* the title task's states */
enum { PAGE_TOP = 1, PAGE_FIRST = 2, PAGE_BEFORE_OPTIONS = 5 }; /* Start_menu_step's first byte; Options is 6, and L1 on the first page wraps to it */
enum { TOP_OPTIONS = 4, TITLE_CURSOR_OPTIONS = 2 };
enum { ARROWS = PC_PAD_UP | PC_PAD_DOWN | PC_PAD_LEFT | PC_PAD_RIGHT };

typedef uint64_t u64;

extern u8 Game_work[], D_800C4C48[];
extern s8 Game_stage;
extern MojiSlot Moji_work[];
extern u32 Start_menu_step[], Pad_layout_message[];
extern s32 D_80098AB4[]; /* the title task's record at +0xC: the menu's cursor */

static FILE *rows;
static u32 rng, pads_calls, top;
static u64 pads_sum;
static const char *poke_kind = "";
static u32 poke_pass;
static int at_title = 1; /* the title is running: its task's state byte alone does not tell, it stays at TITLE_MENU while the game is played */
static int opening; /* TWIN_OPEN: 1 until the screen has been opened */

/* Each step is a bijection of its lane, so one changed word always changes the sum. */
static u64 sum(u64 seed, const void *data, size_t n) {
    u64 h[4] = {seed ^ 1, seed ^ 2, seed ^ 3, seed ^ 4}, w[4];
    const u8 *p = data;

    if (n % sizeof(w) != 0) abort();
    for (; n != 0; n -= sizeof(w), p += sizeof(w)) {
        memcpy(w, p, sizeof(w));
        for (int i = 0; i < 4; i++) {
            h[i] = (h[i] ^ w[i]) * 0x9E3779B97F4A7C15ull;
            h[i] ^= h[i] >> 29;
        }
    }
    for (int i = 1; i < 4; i++) h[0] = (h[0] ^ h[i]) * 0x9E3779B97F4A7C15ull, h[0] ^= h[0] >> 29;
    return h[0];
}

static int poked(const char *kind, u32 pass) {
    return pass == poke_pass && strcmp(kind, poke_kind) == 0;
}

static u64 memory(u64 seed, int poke) {
    u64 h;

    ps1ram[PS1_RAM_SIZE - 1] ^= (u8)poke;
    h = sum(sum(seed, ps1ram, (size_t)(g_arena_end - ps1ram)), g_scratch, PS1_SCRATCH_SIZE);
    ps1ram[PS1_RAM_SIZE - 1] ^= (u8)poke;
    return h;
}

static u64 picture(int poke) {
    static u8 rgb[PC_DISPLAY_RGB_MAX + 32];
    const PcOverlay *o = pc_options_screen_overlay();
    PcDisplayArea a;
    size_t n;

    pc_display_area(&a);
    n = pc_display_rgb(gpu_soft_vram(), &a, rgb, PC_DISPLAY_RGB_MAX);
    if (n == 0) abort();
    memset(rgb + n, 0, 32);
    rgb[n / 2] ^= (u8)poke;
    return sum((u64)a.w << 32 | a.h << 8 | (o != NULL ? (u64)o->count : 0), rgb, (n + 31) / 32 * 32);
}

static u32 draw(u32 n) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng % n;
}

static int on_screen(void) {
    return (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0] &&
           (Game_work[0] == START_STATE || Title_task_rec.b.state == TITLE_OPTIONS);
}

/* The mask without the presses that open the Options screen: the answer on its line in the title's and the START menu, and L1 and R1 on the START
 * pages beside it. While a menu's cursor may still be moving, no answer at all. */
static u16 allowed(u16 mask) {
    static int still;
    int page = (s8)Start_menu_step[0];

    still = mask & ARROWS ? 0 : still + 1;
    if (at_title && Title_task_rec.b.state == TITLE_MENU && (still < SETTLE || (s8)D_80098AB4[0] == TITLE_CURSOR_OPTIONS)) mask &= (u16)~(PC_PAD_START | PC_PAD_CROSS);
    if (Game_work[0] == START_STATE) {
        if (page <= PAGE_TOP && (still < SETTLE || (s8)Moji_work[0].b71 == TOP_OPTIONS)) mask &= (u16)~PC_PAD_CROSS;
        if (page == PAGE_FIRST) mask &= (u16)~PC_PAD_L1;
        if (page == PAGE_BEFORE_OPTIONS) mask &= (u16)~PC_PAD_R1;
    }
    return mask;
}

/* One button, or an arrow with a button, for a few passes, then a few without any. In play the arrows come more often and last longer. */
static u16 random_mask(void) {
    static const u16 arrow[4] = {PC_PAD_UP, PC_PAD_RIGHT, PC_PAD_DOWN, PC_PAD_LEFT};
    static const u16 button[12] = {PC_PAD_CROSS, PC_PAD_CROSS, PC_PAD_CROSS, PC_PAD_CIRCLE, PC_PAD_SQUARE, PC_PAD_TRIANGLE, PC_PAD_START,
                                   PC_PAD_SELECT, PC_PAD_L1, PC_PAD_L2, PC_PAD_R1, PC_PAD_R2};
    static u16 mask;
    static u32 hold, gap;

    if (hold == 0 && gap == 0) {
        int play = Game_work[0] == 3 && !at_title;
        u32 kind = draw(10);

        mask = 0;
        if (kind < (play ? 7u : 3u)) mask |= arrow[draw(4)];
        if (kind >= (play ? 5u : 2u)) mask |= button[draw(12)];
        hold = 1 + draw(play ? 30 : 6);
        gap = draw(12);
    }
    if (hold != 0) {
        hold--;
        return mask;
    }
    gap--;
    return 0;
}

/* TWIN_OPEN: down to the title menu's third line, then the answer. */
static u16 opening_mask(u32 pass) {
    if (pass % 16 >= 4) return 0;
    return (s8)D_80098AB4[0] == TITLE_CURSOR_OPTIONS ? PC_PAD_CROSS : PC_PAD_DOWN;
}

static void start(void) {
    const char *poke = getenv("TWIN_POKE"), *open = getenv("TWIN_OPEN");
    static char kind[16];

    rows = fopen(getenv("TWIN_ROWS"), "w");
    rng = (u32)strtoul(getenv("TWIN_SEED"), NULL, 10) * 2654435761u;
    if (rows == NULL || rng == 0) abort();
    if (poke != NULL) {
        if (sscanf(poke, "%15[a-z]:%u", kind, &poke_pass) != 2) abort();
        poke_kind = kind;
    }
    opening = open != NULL;
    gpu_soft_install(); /* a run without a window draws nothing by itself */
}

void __real_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void) {
    __real_pc_hook_pads_update();
    pads_calls++;
    pads_sum = memory(pads_sum, poked("pads", top + 1));
}

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void) {
    u16 mask;
    int open;

    if (rows == NULL) start();
    __real_pc_hook_frame(); /* does not come back at the last top */
    top++;
    if (Title_task_rec.b.state != TITLE_MENU) at_title = 1;
    else if (Game_work[0] == GAME_STARTS) at_title = 0;
    open = on_screen();
    if (open) opening = 0;
    mask = random_mask();
    if (opening && Title_task_rec.b.state == TITLE_MENU) mask = opening_mask(top);
    else if (getenv("TWIN_OPEN") == NULL || opening) mask = allowed(mask);
    fprintf(rows, "%u %016llx %016llx %u %016llx | %04x %d %d %d %d %d %d %d\n", top, (unsigned long long)memory(0, poked("ram", top)),
            (unsigned long long)pads_sum, pads_calls, (unsigned long long)picture(poked("picture", top)), mask, Game_work[0], Title_task_rec.b.state,
            at_title, (s8)Start_menu_step[0], D_800C4C48[0], Game_stage, open);
    if (ferror(rows)) abort();
    pads_calls = 0;
    pads_sum = 0;
    pc_pad_set_mask(mask);
}
