/* Skip cutscene in a shop (tools/pc/skip_shop.py): linked into a private copy of pc_game. SHOP_TRIAL=ARM:STAGE:MODE:SEED:PASSES. At the route's first
 * free pass it asks for the shop's room (area 1 of stage 04, area 5 of stage 10) as the game's own scenes ask for a stage, starts the talk with the keeper as the
 * game does (Stg_watcher_clear_player_selection) each time the player is free, and holds the pad: Start, OK, up, down and Triangle at random from
 * SEED and the vertical blank, mostly Start while "Thanks!" or "You don't have enough money!" waits. ARM=1 turns Skip cutscene on at the first talk; with 0 it never runs. Each visit begins with another sum of money.
 * SHOP_TRACE=FILE gets a line for each pass of the PASSES from the first talk on: pass, scene, money, the hash of the game's memory. The SHOP line at the end counts what was tried. */
#include "clock.h"
#include "common.h"
#include "mojislot.h"
#include "pad.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "scene.h"
#include "stgreq.h"
#include "../../src/pc/features/skip/skip.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;
extern u8 D_800C4C48[], Game_work[], Player_work[], Moji_price_unaffordable;
extern s32 Game_zenny[];
extern MojiSlot Moji_work[];
void Scene_start_transition(s32 mode);
extern void __real_pc_hook_frame(void);
extern void __real_pc_skip_start(const PcSkipHost *);
void __wrap_pc_hook_frame(void);
void __wrap_pc_skip_start(const PcSkipHost *);
int __wrap_pc_input_ok_held(void);
u16 __wrap_pc_input_ok_bits(void);

static PcSkipHost host;
static unsigned arm, stage, mode, seed, wanted, passes, asked, free_for, visits, prompts, bought, dear, starts, after_buy, after_dear;
static int last_money, event, was_dear;     /* event: what the message on screen is about, 1 a purchase, 2 too little money */
static int told;    /* that message waits for a button */
static u16 held, before;
static FILE *trace;

static u64 mix(u64 h, u64 v) {
    h = (h ^ v) * 0x9E3779B97F4A7C15ull;
    return h ^ h >> 29;
}

static u64 hash64(const u8 *b, size_t n) {
    u64 h = n, v;

    for (; n >= 8; n -= 8, b += 8) {
        memcpy(&v, b, 8);
        h = mix(h, v);
    }
    return h;
}

static void count_prompt(int up) {
    prompts += up != 0;
    host.prompt(up);
}

void __wrap_pc_skip_start(const PcSkipHost *h) { host = *h; }
int __wrap_pc_input_ok_held(void) { return (held & PC_PAD_CROSS) != 0; }
u16 __wrap_pc_input_ok_bits(void) { return held & PC_PAD_CROSS; }

static int in_talk(void) { return D_800C4C48[0] != 0 && D_800C4C48[1] == mode && Game_work[0] == 3; }

static u16 source(void) {
    static const u16 some[16] = {PC_PAD_CROSS, PC_PAD_CROSS, PC_PAD_CROSS, PC_PAD_CROSS, PC_PAD_CROSS, 0, 0, PC_PAD_START, PC_PAD_START, PC_PAD_START,
                                 PC_PAD_START | PC_PAD_CROSS, PC_PAD_DOWN, PC_PAD_DOWN, PC_PAD_UP, PC_PAD_TRIANGLE, 0};
    u32 t = pc_clock_vblanks();

    if (told && in_talk() && (mix(mix(seed, t / 10u), 2) >> 32 & 3) != 0) return held = PC_PAD_START;
    return held = in_talk() ? some[mix(mix(seed, t / 10u), 1) >> 32 & 15] : 0;
}

/* 1: a text waits for a button; 2: a question or a list */
static int waiting(void) {
    int i, r = 0;

    for (i = 0; i < 5; i++) {
        if (!(Moji_work[i].flags >> 31)) continue;
        if (pc_skip_asks()) return 2;
        if (MOJI_SCRIPT_CMD(&Moji_work[i])->op == 0x9F) r = 1;
    }
    return r;
}

static void finish(void) {
    printf("\nSHOP visits=%u prompts=%u bought=%u dear=%u starts=%u afterbuy=%u afterdear=%u passes=%u\n", visits, prompts, bought, dear, starts, after_buy,
           after_dear, passes);
    fflush(stdout);
    if (fclose(trace) != 0) _Exit(2);
    exit(0);
}

static u8 area(void) { return stage == 4 ? 1 : 5; }

static void talk(void) {
    static const int money[] = {0, 700, 5000, 60000};

    if (visits == 0 && arm) {
        PcSkipHost counted = host;

        if (host.prompt == NULL) _Exit(3);
        counted.prompt = count_prompt;
        __real_pc_skip_start(&counted);
    }
    last_money = Game_zenny[0] = money[(visits++ + seed) % 4];
    event = was_dear = Moji_price_unaffordable = 0;
    Scene_start_transition((s32)mode);
    SCENE_STATE_BYTE = stage == 4;
}

void __wrap_pc_hook_frame(void) {
    static unsigned pass;
    int free_now = D_800C4C48[0] == 0 && Game_work[0] == 3 && Game_work[1] == 2 && (Player_work[0] & Player_work[6] & 1);

    pass++;
    if (pass == 1) {
        if (sscanf(getenv("SHOP_TRIAL"), "%u:%x:%x:%u:%u", &arm, &stage, &mode, &seed, &wanted) != 5) _Exit(2);
        if ((trace = fopen(getenv("SHOP_TRACE"), "w")) == NULL) _Exit(2);
    }
    free_for = free_now ? free_for + 1 : 0;
    if (!asked && free_for == 60) {
        Stg_req *r = Stage_request;

        asked = pass;
        (void)pc_pad_set_source(source);
        r->dst[0] = stage == 4 ? -0x20 : -0x100;
        r->dst[1] = -1;
        r->dst[2] = stage == 4 ? 0x130 : -0x1E0;
        r->ang = 0x800;
        r->b15 = 0;
        r->b16 = (u8)stage;
        r->b17 = area();
        r->b18 = 2;
        r->b19 = 0xFF;
        r->mode = 2;
        Player_work[0] |= 3;
    } else if (asked && visits == 0 && pass - asked > 4000) {
        printf("\nLOST stage=%02x area=%u state=%d,%d\n", Game_work[0x50], Game_work[0x51], Game_work[0], Game_work[1]);
        fflush(stdout);
        _Exit(5);
    } else if (asked && free_for >= 60 && Game_work[0x50] == stage && Game_work[0x51] == area()) {
        talk();
        free_for = 0;
    }
    if (visits != 0) {
        int wait = waiting();

        if (Game_zenny[0] < last_money) {
            bought++;
            event = 1;
        }
        last_money = Game_zenny[0];
        if (Moji_price_unaffordable && !was_dear) {
            dear++;
            event = 2;
        }
        was_dear = Moji_price_unaffordable;
        if (wait == 2) event = 0;
        told = wait == 1 && event != 0;
        if (in_talk() && wait == 1 && (held & ~before & PC_PAD_START)) {
            starts++;
            after_buy += event == 1;
            after_dear += event == 2;
        }
        before = held;
        fprintf(trace, "%u %d %d %016llx\n", passes, D_800C4C48[0] ? D_800C4C48[1] : -1, (int)Game_zenny[0], hash64(ps1ram, PS1_RAM_SIZE));
        if (++passes == wanted) finish();
    }
    __real_pc_hook_frame();
}
