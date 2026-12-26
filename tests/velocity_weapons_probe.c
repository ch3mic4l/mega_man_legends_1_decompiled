/* Linked into the two games of tools/pc/velocity_play.sh (BASE's and the tip's) for the group `weapons` of
 * tools/pc/velocity_play.py: puts one special weapon after the other into the player's hand at set passes and says what the
 * game then does with it. The way is that of tests/pc_weapon_give.c of the 60 FPS work (m7-pace60x20afix1, branch frame-rate;
 * the orchestrator's ruling there: a weapon given by the smallest write of its inventory bytes, the same at the same pass in
 * every compared run, and the handler proved). P6_WEAPONS is the plan, `PASS WORD` pairs with blanks between them:
 *     weapon:N    slot N as the equip menu leaves it (Start_down_menu_step: +0x172 the slot, +0x170 the slot in use, +0x44F in
 *                 use), its energy full. First every shot and effect of the old one must be over (at most WAIT passes: a
 *                 mine lies for 300), then his hand is empty for 60 passes while the new one's program is read over the old
 *                 one's: a shot still alive would run code that is no longer there (BASE's game stopped so, MJS
 *                 261225-210653-3e09a8: the Shield Arm asked for 88 passes after the Splash Mine's last press).
 *                 weapon:0 is the menu's "nothing equipped"
 *     alive       he keeps his life from here on
 * It writes at the pass boundary, before the capture compares the pass (tests/vk_velocity_capture.h), the same in every run.
 * Printed, one line each:
 *     weapon: pass=P give=N energy=N                        the slot is in his hand from this pass on
 *     weapon: pass=P handler=NAME slot=N phase=N lock=B     the game entered this handler of Weapon_special_handlers for him
 *     weapon: pass=P shot=TYPE                              a shot record came to life; TYPE is 128 + the weapon that fired it */
#include "gamehelpers.h"
#include "memmap.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 Game_work[];
extern s32 Nearobj_target[];
extern u8 Pool_child_effect_records[];
extern u8 Pool_class80_records[];
extern u32 Pool_class80_in_use[];

enum { PLAN = 64, SHOT = 0x10C, SHOTS = 16, EFFECT = 0x48, EFFECTS = 64, WAIT = 340 };
static struct {
    unsigned pass;
    char word[32];
} plan[PLAN];
static unsigned planned, done, now;
static int alive, waiting, loaded;
static int next_slot = -1, over;        /* the weapon that waits for the old one's shots, and for how many passes it has */

static void stop(const char *why, const char *what) {
    fprintf(stderr, "weapon: %s %s\n", why, what);
    exit(9);
}

static void load_plan(void) {
    const char *text = getenv("P6_WEAPONS");
    int used;

    loaded = 1;
    if (text == NULL) return;       /* the probe and the card's own replay: no plan, nothing written */
    while (planned < PLAN && sscanf(text, " %u %31s%n", &plan[planned].pass, plan[planned].word, &used) == 2) {
        if (planned != 0 && plan[planned].pass < plan[planned - 1].pass) stop("passes out of order at", text);
        planned++;
        text += used;
    }
    if (planned == 0 || strspn(text, " \n") != strlen(text)) stop("cannot read the plan at", text);
}

/* What a weapon's program still runs: shots and effects of the kinds 128 and up (as tests/pc_weapon_give.c of the 60 FPS work). */
static int in_the_air(FILE *say) {
    int n = 0;

    for (int i = 0; i < SHOTS + EFFECTS; i++) {
        const u8 *q = i < SHOTS ? Pool_child_effect_records + SHOT * i : Pool_class80_records + EFFECT * (i - SHOTS);
        int used = i < SHOTS ? q[0] & 1 : (Pool_class80_in_use[(i - SHOTS) / 32] << (i - SHOTS) % 32 >> 31) & 1;

        if (!used || q[2] < 128) continue;
        if (say != NULL) fprintf(say, "weapon: %s %d of kind %d lives, state %d\n", i < SHOTS ? "shot" : "effect", i < SHOTS ? i : i - SHOTS, q[2], q[8]);
        n++;
    }
    return n;
}

static void give(int slot) {
    PLW_U8(0x172) = (u8)slot;
    PLW_U8(0x170) = 0;
    PLW_U8(0x44F) = slot != 0;
    waiting = 60;
    if (slot == 0) return;      /* nothing equipped: nothing to read, and the row has the energy the game gave it */
    PLW_U8(0x4FA + slot * 8) = 200;
    PLW_U8(0x4FB + slot * 8) = 0;
    Stage_sync_player_sounds(); /* asks for the program of the slot in +0x172 */
}

static void shots(void) {
    static u8 was[SHOTS];

    for (int i = 0; i < SHOTS; i++) {
        const u8 *q = Pool_child_effect_records + SHOT * i;
        u8 type = (q[0] & 1) && q[2] >= 128 && q[2] <= 141 ? q[2] : 0;

        if (type != 0 && type != was[i]) printf("weapon: pass=%u shot=%d\n", now, type);
        was[i] = type;
    }
}

void __real_capture_pass(u32 pass);
void __wrap_capture_pass(u32 pass);
void __wrap_capture_pass(u32 pass) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!loaded) load_plan();
    now = pass;
    shots();        /* without a plan too: the group `special` only watches what the route itself fires */
    if (planned != 0) {
        if (waiting != 0 && --waiting == 0) {
            PLW_U8(0x170) = PLW_U8(0x172);
            printf("weapon: pass=%u give=%d energy=%d\n", now, PLW_U8(0x170),
                   (s16)(PLW_U8(0x4FA + PLW_U8(0x170) * 8) | PLW_U8(0x4FB + PLW_U8(0x170) * 8) << 8));
        }
        while (done < planned && plan[done].pass <= pass) {
            int slot;

            if (Game_work[0] != 3 || pl->kind != 1) stop("he is not in play at", plan[done].word);
            if (sscanf(plan[done].word, "weapon:%d", &slot) == 1) {
                if (slot < 0 || slot > 13 || slot == 1) stop("no slot of the equip menu:", plan[done].word);
                if (next_slot >= 0 || waiting != 0) stop("the weapon before it is not in his hand yet at", plan[done].word);
                next_slot = slot;
                over = 0;
            }
            else if (strcmp(plan[done].word, "alive") == 0) alive = 1;
            else stop("no word", plan[done].word);
            done++;
        }
        if (next_slot >= 0) {
            if (in_the_air(NULL) == 0) {
                give(next_slot);
                next_slot = -1;
            } else if (++over > WAIT) {
                (void)in_the_air(stderr);
                stop("still in the air:", "a shot or effect of the last weapon");
            }
        }
        if (alive && pl->life > 0 && pl->life < pl->life_max) pl->life = pl->life_max;
    }
    __real_capture_pass(pass);
}

/* The table of native functions (build/pc/closure/r4_main.c) has these in place of the game's, so whoever asks for the PS1
 * address enters here. */
#define HANDLER(name) \
    void __real_##name(u8 *rec); \
    void __wrap_##name(u8 *rec); \
    void __wrap_##name(u8 *rec) { \
        if (rec == Player_work) { \
            printf("weapon: pass=%u handler=%s slot=%d phase=%d lock=%d\n", now, #name, (s8)rec[0x170], (s8)rec[0x178], Nearobj_target[0] != 0); \
        } \
        __real_##name(rec); \
    }
HANDLER(Weapon_step_special_attack)
HANDLER(Weapon_step_special_recoil)
HANDLER(Weapon_step_sustained_special)
HANDLER(Weapon_step_special_lunge)
