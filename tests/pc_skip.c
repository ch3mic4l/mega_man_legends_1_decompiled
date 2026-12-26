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
#include <stdlib.h>
#include <string.h>

#include "../src/pc/features/skip/skip.h"

u8 D_800C4C48[16], Game_work[64], Player_work[0x600], Pad_state_port1[0x168];
s8 Game_stage, Game_scene_skip_allowed;
MojiSlot Moji_work[5];
#ifndef REAL_SCENES             /* else skip_scenes.c is linked */
const PcSkipScene pc_skip_own_scenes[] = {{0x10, 0x22, 0}, {0x07, 0x24, 1}};
const int pc_skip_own_scene_count = 2;
const PcSkipShop pc_skip_shops[] = {{0x02, 0x33}};
const int pc_skip_shop_count = 1;
#endif

static u8 script[4];
static u32 vblank;
static u16 mask;
static u16 ok_bits;             /* what the input bound to OK presses of the pad: Cross while OK follows it */
static int ok_down = -1;        /* that input is down, also without the focus; -1: as `ok` */
static u16 lagged;
static int seen_flag, ok, prompts, unseen, unseen_calls, earlier;
static PcHookFn hook;
static u16 shown, pressed;      /* what the game reads in the pass */
static int skip_answer;         /* Scene_check_skip_request in the pass */

s32 Sce_flag_test(u32 flag) { return seen_flag != 0 && flag == (u32)seen_flag; }
u32 pc_clock_vblanks(void) { return vblank; }
u16 pc_pad_mask(void) { return mask; }
void *ps1_to_host(u32 a) { return a == 0x80001000u ? script : NULL; }
PcHookFn pc_hooks_set_pads_update(PcHookFn fn);

static int option = 1, switch_to = -1;  /* the option; what the earlier handler, the Options pages', switches it to in the next pass */
static void before(void) {
    earlier++;
    if (switch_to >= 0) pc_skip_set(option = switch_to);
    switch_to = -1;
}
PcHookFn pc_hooks_set_pads_update(PcHookFn fn) {
    hook = fn;
    return before;
}

static int host_ok(void) { return ok; }
static u16 host_ok_bits(void) { return (ok_down < 0 ? ok : ok_down) ? ok_bits : 0; }
static void host_prompt(int up) { prompts = up; }
static void host_unseen(int on) { unseen = on; unseen_calls++; }

static void pass_of(u32 vblanks) {
    PadState *pad = (PadState *)Pad_state_port1;
    u16 prev;

    vblank += vblanks;
    if (vblanks != 0) pad->raw = (u16)~(ok_down < 0 ? mask : lagged);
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
    ok_bits = PC_PAD_CROSS;
    Game_stage = (s8)stage;
    D_800C4C48[0] = 1;
    D_800C4C48[1] = mode;
    Game_work[0] = 3;
    option = 1;
    switch_to = -1;
    pc_skip_start(&(PcSkipHost){host_ok, host_ok_bits, host_prompt, host_unseen});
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

    snprintf(text, sizeof(text), "%s %.2f%s", names[st.show], (double)st.progress, st.unseen == unseen ? "" : " (says otherwise)");
    return text;
}

/* the pad moves the player: the flags Actor_work_clear leaves */
static void hand_over(int on) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    Player_work[0] = Player_work[6] = 3;
    pl->kind = 1;
    pl->fBD = on ? 0x08 : 0x40;
}

/* The definition: until a skip is confirmed the game sees what it would see without the option, less Start and less the buttons of the input bound to
 * OK, both from the pass the prompt opens until that input is let go. */
static uint32_t rng;
static unsigned rnd(unsigned n) {
    rng = rng * 1103515245u + 12345u;
    return (rng >> 16) % n;
}

typedef struct {
    int down[2];                /* OK's input, Start */
    int hide[2];                /* this press of it is kept from the game */
    u16 other;                  /* what all the other inputs press, Start apart */
} Inputs;

static u16 seen_of(const Inputs *in, u16 bits, int hiding) {
    u16 all = (u16)(in->other | (in->down[0] ? bits : 0) | (in->down[1] ? PC_PAD_START : 0));

    if (hiding && in->hide[0]) all &= (u16)~bits;
    if (hiding && in->hide[1]) all &= (u16)~PC_PAD_START;
    return all;
}

/* Random presses and releases of OK's input, which holds `bits` of the pad (none: a mouse button or a key that is OK alone), of Start and of every
 * other button, OK's too, by another input. The scene, the player's control, texts, questions and the focus come and go. Compared in every pass.
 * The option is switched off and on in the middle of everything: off, no prompt comes up and nothing new is kept from the game.
 * lag: headless, where the game reads a scripted button one pass after the host has it, and one input alone has OK's button. */
static int twin(uint32_t seed, u16 bits, int lag, int count) {
    static const u16 single[] = {PC_PAD_UP, PC_PAD_DOWN, PC_PAD_LEFT, PC_PAD_RIGHT, PC_PAD_CROSS, PC_PAD_CIRCLE, PC_PAD_SQUARE, PC_PAD_TRIANGLE,
                                 PC_PAD_L1, PC_PAD_R1, PC_PAD_L2, PC_PAD_R2, PC_PAD_SELECT};
    static int up_passes, hides, opens, held_across, not_ok, cut, off_starts;
    Inputs now = {{0, 0}, {0, 0}, 0}, before = now;
    int pass, k, focus = 1, up = 0;
    u32 up_since = 0;
    u16 last = 0;

    rng = seed;
    start(1, 5);
    ok_bits = bits;
    for (pass = 0; pass < count; pass++) {
        int blanks = rnd(15) == 0 ? 0 : rnd(10) == 0 ? 4 : 2, was_up = up;
        const Inputs *view;
        u16 want;

        if (blanks != 0) {
            before = now;
            if (rnd(8) == 0) now.other ^= single[rnd(13)];
            if (rnd(60) == 0) now.other = 0;
            if (rnd(20) == 0) now.down[0] = !now.down[0];
            if (rnd(was_up || !now.down[1] ? 25 : 5) == 0) now.down[1] = !now.down[1];
            if (!lag && rnd(100) == 0) focus = !focus;
            if (!focus && rnd(3) == 0) {        /* keys are let go with the focus, a gamepad's buttons stay */
                now.other = 0;
                now.down[0] = now.down[1] = 0;
            }
            if (!now.down[0] || !focus) up_since = vblank + (u32)blanks;
            if (vblank + (u32)blanks - up_since > PC_SKIP_HOLD - 10) now.down[0] = 0;       /* never long enough to skip */
            if (lag) now.other &= (u16)~bits;
            for (k = 0; k < 2; k++) {
                if (!now.down[k] || !before.down[k]) now.hide[k] = 0;
            }
        }
        if (rnd(100) == 0) window(1, rnd(3) == 0 ? 0x97 : 0x9F);
        if (rnd(30) == 0) window(0, 0);
        if (rnd(D_800C4C48[0] ? 300 : 20) == 0) D_800C4C48[0] ^= 1;
        if (rnd(100) == 0) hand_over(rnd(4) == 0);
        if (rnd(option ? 150 : 40) == 0) switch_to = !option;
        ok = now.down[0] && focus;
        ok_down = now.down[0];
        mask = seen_of(&now, bits, 0);
        lagged = lag ? seen_of(&before, bits, 0) : mask;
        pass_of((u32)blanks);
        up = pc_skip_state().show == PC_SKIP_SHOWN;
        if (up && !option) {
            printf("twin %u: a prompt with the option off in pass %d\n", seed, pass);
            return 1;
        }
        cut += was_up && !option;
        if (pc_skip_state().show == PC_SKIP_SKIPPING) {
            printf("twin %u: skipped in pass %d\n", seed, pass);
            return 1;
        }
        for (k = 0; k < 2; k++) {
            if (up && now.down[k]) now.hide[k] = 1;
            if (up && before.down[k]) before.hide[k] = 1;
        }
        view = lag ? &before : &now;
        want = seen_of(view, bits, 1);
        if (shown != want || pressed != (u16)(want & ~last)) {
            printf("twin seed %u bits %04X lag %d: pass %d: without the option %04X, the game sees %04X new %04X, wanted %04X new %04X, prompt %d\n",
                   seed, bits, lag, pass, seen_of(view, bits, 0), shown, pressed, want, (u16)(want & ~last), up);
            return 1;
        }
        last = want;
        off_starts += !option && D_800C4C48[0] != 0 && (pressed & PC_PAD_START) != 0;
        up_passes += up;
        opens += up && !was_up;
        hides += want != seen_of(view, bits, 0);
        held_across += up != was_up && view->other != 0;
        not_ok += up && ok && (want & (PC_PAD_CROSS | PC_PAD_CIRCLE | PC_PAD_SQUARE | PC_PAD_TRIANGLE)) != 0;
    }
    ok_down = -1;
    if (up_passes == 0 || opens == 0 || hides == 0 || held_across == 0 || not_ok == 0 ||
        cut == 0 || off_starts == 0) {
        printf("twin seed %u: nothing tested: %d %d %d %d %d %d %d\n", seed, up_passes, opens, hides, held_across, not_ok, cut, off_starts);
        return 1;
    }
    return 0;
}

/* One row of the table: run fast into a window at the command. */
static void stop_at(u8 op) {
    int leaks = 0, i;

    start(1, 5);
    hold();
    window(1, op);
    for (i = 0; i < 40; i++) {      /* OK is still down from the skip: it answers nothing */
        passes(1);
        leaks |= pressed;
    }
    printf("%02X: %s unseen=%d held=%04X pressed=%04X", op, state(), unseen, shown, leaks);
    ok = 0;
    mask = 0;
    passes(3);
    mask = PC_PAD_CROSS;
    passes(1);
    printf(" answer=%04X", pressed);
    mask = 0;
    window(0, 0);
    passes(2);
    printf(" then: %s unseen=%d", state(), unseen);
    D_800C4C48[0] = 0;
    passes(2);
    printf(" end: %s unseen=%d\n", state(), unseen);
}

/* Start, then a tap of OK, over a waiting box in every scene of every stage: prints the scenes that keep their own buttons. */
static int every_scene(void) {
    int stage, mode;

    for (stage = 0; stage < 0x1F; stage++) {
        for (mode = 0; mode < 0x100; mode++) {
            int up, own;

            start((u8)stage, (u8)mode);
            window(1, 0x9F);
            press_start();
            up = prompts;
            own = (pressed & PC_PAD_START) != 0;
            mask = 0;
            passes(3);
            mask = PC_PAD_CROSS;
            ok = 1;
            passes(1);
            own &= (pressed & PC_PAD_CROSS) != 0;
            if (up == own) printf("%02X/%02X neither\n", stage, mode);
            else if (!up) printf("%02X/%02X\n", stage, mode);
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    int i, answers, leaks;

    if (argc == 6 && strcmp(argv[1], "twin") == 0) {        /* twin SEEDS PASSES BITS LAG */
        for (i = 1; i <= atoi(argv[2]); i++) {
            if (twin((uint32_t)i, (u16)strtoul(argv[4], NULL, 16), atoi(argv[5]), atoi(argv[3]))) return 1;
        }
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "policy") == 0) {
        int stage, mode, seen, allowed;

        for (seen = 0; seen <= 1; seen++) for (allowed = 0; allowed <= 1; allowed++) {
            for (stage = 0; stage < 0x1F; stage++) for (mode = 0; mode < 256; mode++) {
                start((u8)stage, (u8)mode);
                seen_flag = seen ? 0x380 + mode : 0;
                Game_scene_skip_allowed = (s8)allowed;
                hold();
                passes(2);
                if (!unseen || shown != (PC_PAD_CROSS | PC_PAD_TRIANGLE))
                    printf("%d%d %02X/%02X %d %04X\n", seen, allowed, stage, mode, unseen, shown);
            }
        }
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "scenes") == 0) return every_scene();
    if (argc == 2 && strcmp(argv[1], "waits") == 0) {
        for (i = 0; i < pc_skip_wait_count; i++) stop_at(pc_skip_waits[i].op);
        return 0;
    }

    start(1, 5);
    press_start();
    printf("prompt: %s start=%d up=%d earlier=%d\n", state(), (shown & PC_PAD_START) != 0, prompts, earlier);
    mask = 0;
    passes(2);
    ok = 1;
    mask = PC_PAD_CROSS;
    passes(46);
    printf("half: %s cross=%d\n", state(), (shown & PC_PAD_CROSS) != 0);
    mask |= PC_PAD_UP | PC_PAD_SQUARE;
    passes(1);
    printf("others: held=%04X new=%04X\n", shown, pressed);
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

    /* a round of a mini-game: the scene still runs, but the pad moves the player */
    start(1, 5);
    hand_over(0);
    hold();
    printf("scene has them: %s unseen=%d\n", state(), unseen);
    hand_over(1);
    passes(1);
    printf("round: %s unseen=%d buttons=%04X\n", state(), unseen, shown);
    ok = 0;
    mask = 0;
    passes(2);
    mask = PC_PAD_SQUARE | PC_PAD_LEFT;
    passes(1);
    printf("played: new=%04X\n", pressed);
    mask = PC_PAD_START;
    passes(1);
    printf("start: %s new=%04X\n", state(), pressed);
    mask = 0;
    hand_over(0);
    passes(1);
    printf("after it: %s unseen=%d\n", state(), unseen);
    hand_over(1);
    passes(1);
    D_800C4C48[0] = 0;
    passes(1);
    printf("at its end: %s unseen=%d\n", state(), unseen);
    for (i = 0; i < 4; i++) {           /* the scene moves them, or holds them still: nobody plays */
        static const u8 held[][2] = {{1, 0x20}, {1, 0x40}, {1, 0x80}, {3, 0x00}};

        start(1, 5);
        hold();
        hand_over(0);
        ((PL_WORK *)Player_work)->kind = held[i][0];
        ((PL_WORK *)Player_work)->fBD = held[i][1];
        passes(2);
        printf("kind %d flags %02X: %s unseen=%d\n", held[i][0], held[i][1], state(), unseen);
    }
    start(1, 5);
    hold();
    hand_over(1);
    passes(1);
    ((PL_WORK *)Player_work)->kind = 2;
    passes(1);
    printf("died: %s unseen=%d", state(), unseen);
    Game_work[0] = 9;
    passes(1);
    printf(" then: %s unseen=%d calls=%d\n", state(), unseen, unseen_calls);
    start(1, 5);
    hand_over(1);
    press_start();
    printf("prompt in a round: %s start=%d\n", state(), (shown & PC_PAD_START) != 0);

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

    /* the option switched off in a prompt, in both ways to skip, and at a question; then on again */
    for (i = 0; i < 4; i++) {
        start(i == 2 ? 0x10 : 1, i == 2 ? 0x22 : 5);
        if (i == 0) press_start();
        else hold();
        if (i == 3) window(1, 0xCE);
        while (i == 2 && !Game_scene_skip_allowed) passes(1);
        switch_to = 0;
        passes(1);
        leaks = pressed;
        printf("off %d: %s up=%d unseen=%d buttons=%04X allowed=%d", i, state(), prompts, unseen, shown, Game_scene_skip_allowed);
        passes(3);
        leaks |= pressed;
        ok = 0;
        mask = 0;
        window(0, 0);
        passes(3);
        printf(" pressed=%04X", leaks | pressed);
        press_start();
        printf(" start: %s %d", state(), (pressed & PC_PAD_START) != 0);
        switch_to = 1;                  /* Start is still down: no new press */
        passes(2);
        printf(" on: %s", state());
        mask = 0;
        passes(2);
        hold();
        printf(" %s\n", state());
    }
    return 0;
}
