/* Skip cutscene's state machine (src/pc/features/skip/skip.c; tests/test_pc_skip.py) on a made-up game: one call of the hook is one pass of two
 * vertical blanks, and the records are set by hand. Prints one line per case. */
#include "common.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "padstate.h"
#include "plwork.h"
#include "clock.h"

#include <stdio.h>
#include <string.h>

#include "../src/pc/features/skip/skip.h"

u8 D_800C4C48[16], Game_work[64], Player_work[0x600], Pad_state_port1[0x168];
s8 Game_stage, Game_scene_skip_allowed;
MojiSlot Moji_work[5];
const PcSkipScene pc_skip_own_scenes[] = {{0x10, 0x22, 1}, {0x06, 0x13, 0}};
const int pc_skip_own_scene_count = 2;

static u8 script[4];
static u32 vblank;
static u16 mask;
static int seen_flag, ok, prompts, unseen, unseen_calls, earlier;
static PcHookFn hook;
static u16 shown, pressed;      /* what the game reads in the pass */
static int skip_answer;         /* Scene_check_skip_request in the pass */

s32 Sce_flag_test(u32 flag) { return seen_flag != 0 && flag == (u32)seen_flag; }
u32 pc_clock_vblanks(void) { return vblank; }
u16 pc_pad_mask(void) { return mask; }
void *ps1_to_host(u32 a) { return a == 0x80001000u ? script : NULL; }
PcHookFn pc_hooks_set_pads_update(PcHookFn fn);

static void before(void) { earlier++; }
PcHookFn pc_hooks_set_pads_update(PcHookFn fn) {
    hook = fn;
    return before;
}

static int host_ok(void) { return ok; }
static void host_prompt(int up) { prompts = up; }
static void host_unseen(int on) { unseen = on; unseen_calls++; }

static void pass_of(u32 vblanks) {
    PadState *pad = (PadState *)Pad_state_port1;
    u16 prev;

    vblank += vblanks;
    if (vblanks != 0) pad->raw = (u16)~mask;
    hook();
    prev = pad->now;
    pad->now = (u16)~pad->raw;
    pressed = pad->now & ~prev;
    shown = pad->now;
    skip_answer = (Game_scene_skip_allowed != 0 || seen_flag == 0x380 + D_800C4C48[1]) && (pressed & PC_PAD_START);
}

static void passes(int n) {
    while (n-- > 0) pass_of(2);
}

static void start(u8 stage, u8 mode) {
    memset(D_800C4C48, 0, sizeof(D_800C4C48));
    memset(Game_work, 0, sizeof(Game_work));
    memset(Player_work, 0, sizeof(Player_work));
    memset(Pad_state_port1, 0, sizeof(Pad_state_port1));
    memset(Moji_work, 0, sizeof(Moji_work));
    ((PadState *)Pad_state_port1)->raw = 0xFFFF;
    Game_scene_skip_allowed = 0;
    seen_flag = ok = prompts = unseen = unseen_calls = earlier = 0;
    mask = 0;
    Game_stage = (s8)stage;
    D_800C4C48[0] = 1;
    D_800C4C48[1] = mode;
    Game_work[0] = 3;
    pc_skip_start(&(PcSkipHost){host_ok, host_prompt, host_unseen});
    passes(3);
}

static void window(int on, u8 op) {
    Moji_work[1].flags = on ? 1u << 31 : 0;
    Moji_work[1].w6C = (s32)0x80001000u;
    script[0] = op;
}

static void press_start(void) {
    mask = PC_PAD_START;
    pass_of(2);
}

static void hold(void) {
    press_start();
    mask = 0;
    passes(2);
    ok = 1;
    mask = PC_PAD_CROSS;
    passes(91);
}

static const char *state(void) {
    static const char *names[] = {"hidden", "shown", "skipping"};
    static char text[64];
    PcSkipState st = pc_skip_state();

    snprintf(text, sizeof(text), "%s %.2f", names[st.show], (double)st.progress);
    return text;
}

int main(void) {
    int i, answers, leaks;

    start(1, 5);
    press_start();
    printf("prompt: %s start=%d up=%d earlier=%d\n", state(), (shown & PC_PAD_START) != 0, prompts, earlier);
    mask = 0;
    passes(2);
    ok = 1;
    mask = PC_PAD_CROSS;
    passes(46);
    printf("half: %s cross=%d\n", state(), (shown & PC_PAD_CROSS) != 0);
    ok = 0;
    mask = 0;
    passes(1);
    printf("released: %s\n", state());
    passes(151);
    printf("idle: %s up=%d\n", state(), prompts);

    start(1, 5);
    press_start();
    for (i = 0; i < 10; i++) {      /* the player goes on with the text: the prompt must not live on their taps */
        mask = PC_PAD_CROSS;
        ok = 1;
        passes(3);
        mask = 0;
        ok = 0;
        passes(13);
    }
    printf("tapping: %s\n", state());

    start(1, 5);
    ok = 1;
    mask = PC_PAD_CROSS;
    passes(2);
    mask |= PC_PAD_START;
    passes(120);
    printf("held before: %s\n", state());
    ok = 0;
    passes(1);
    ok = 1;
    passes(91);
    printf("held again: %s\n", state());

    start(1, 5);
    mask = PC_PAD_START;
    pass_of(0);         /* the host has it, the game's buffer not yet */
    mask = 0;
    pass_of(0);
    pass_of(2);
    printf("short start: %s start=%d\n", state(), (shown & PC_PAD_START) != 0);

    start(1, 5);
    D_800C4C48[0] = 0;
    press_start();
    printf("no scene: %s start=%d\n", state(), (shown & PC_PAD_START) != 0);
    start(1, 0x47);
    press_start();
    printf("title: %s start=%d\n", state(), (shown & PC_PAD_START) != 0);
    start(7, 0x0A);
    press_start();
    printf("demo: %s start=%d\n", state(), (shown & PC_PAD_START) != 0);
    start(1, 5);
    window(1, 0x97);
    press_start();
    printf("question: %s\n", state());

    /* run fast: held buttons that were never newly pressed, a stop at a question, the end */
    start(1, 5);
    hold();
    leaks = pressed;
    printf("fast: %s unseen=%d buttons=%04X\n", state(), unseen, shown);
    for (i = 0; i < 20; i++) {
        D_800C4C48[4] = (u8)i;
        passes(1);
        leaks |= pressed;
    }
    window(1, 0xCE);
    passes(1);
    leaks |= pressed;
    printf("asked: %s unseen=%d buttons=%04X pressed=%04X\n", state(), unseen, shown, leaks);
    ok = 0;
    mask = 0;
    passes(5);
    mask = PC_PAD_CROSS;
    passes(1);
    printf("answer: pressed=%04X\n", pressed);
    mask = 0;
    window(0, 0);
    passes(2);
    printf("resumed: %s unseen=%d\n", state(), unseen);
    D_800C4C48[0] = 0;
    window(1, 0x9F);
    passes(3);
    printf("last text: %s\n", state());
    Player_work[0] = Player_work[6] = 1;
    passes(2);
    printf("ended: %s unseen=%d buttons=%04X calls=%d\n", state(), unseen, shown, unseen_calls);

    for (i = 4; i <= 9; i++) {
        start(1, 5);
        hold();
        Game_work[0] = (u8)i;
        passes(1);
        if (pc_skip_state().show != PC_SKIP_HIDDEN || unseen || (shown & PC_PAD_TRIANGLE)) printf("screen %d: still skipping\n", i);
    }

    /* a scene that waits for ever */
    start(1, 5);
    hold();
    ok = 0;
    mask = 0;
    passes(PC_SKIP_STALL / 2 - 10);
    printf("stalling: %s\n", state());
    passes(20);
    printf("stalled: %s unseen=%d buttons=%04X\n", state(), unseen, shown);

    /* the scene's own skip: one press every other pass until it is taken; allowed only while we ask */
    start(0x10, 0x22);
    hold();
    for (i = answers = 0; i < 6; i++) {
        passes(1);
        answers += skip_answer;
    }
    printf("own: %s unseen=%d answers=%d\n", state(), unseen, answers);
    while (!skip_answer) passes(1);
    D_800C4C48[5] = 7;
    for (i = answers = 0; i < 6; i++) {
        passes(1);
        answers += skip_answer;
    }
    printf("taken: %s answers=%d allowed=%d\n", state(), answers, Game_scene_skip_allowed);
    D_800C4C48[0] = 0;
    passes(1);
    printf("own ended: %s unseen=%d\n", state(), unseen_calls);
    start(0x10, 0x22);
    hold();
    passes(PC_SKIP_OWN_WAIT / 2 + 2);
    printf("own refused: %s unseen=%d allowed=%d\n", state(), unseen, Game_scene_skip_allowed);
    start(1, 5);
    seen_flag = 0x385;
    hold();
    passes(2);
    printf("seen: unseen=%d allowed=%d\n", unseen, Game_scene_skip_allowed);

    /* in the real game the byte is 1 all the time: it must not choose the own skip, and stays as it was */
    start(1, 5);
    Game_scene_skip_allowed = 1;
    hold();
    passes(2);
    printf("first viewing: unseen=%d allowed=%d\n", unseen, Game_scene_skip_allowed);
    start(0x10, 0x22);
    Game_scene_skip_allowed = 1;
    hold();
    passes(2);
    printf("own, byte set: unseen=%d allowed=%d\n", unseen, Game_scene_skip_allowed);
    start(0x06, 0x13);
    seen_flag = 0x393;
    hold();
    passes(2);
    printf("never own: unseen=%d\n", unseen);
    return 0;
}
