/* Linked into the real game by tools/pc/frame_rate_weapons.py: puts one special weapon after the other into the player's hand at set passes and says
 * what the game then does with it. WEAPONS is the plan, `PASS WORD` pairs with blanks between them:
 *     weapon:N    slot N as the equip menu leaves it (Start_down_menu_step: +0x172 the slot, +0x170 the slot in use, +0x44F in use), its energy
 *                 full. First every shot and effect of the old one must be over (at most WAIT passes), then his hand is empty for 60 passes
 *                 while the new one's program is read over the old one's: a shot in the air would run code that is no longer there.
 *                 weapon:0 is the menu's "nothing equipped". He is put into the standing pose first: poses 0x40 to 0x5F come from one table with a
 *                 weapon in the slot and from another without (+0x170, src/main/actor_anim.c), and the Spread Buster can leave him in one
 *     foe:F,R,D   a target F units ahead, R to his right, D below him for the lock-on      foe:none  no target      foe:real  the game's own choice
 *     calm        no enemies from here on, and he keeps his life                           alive     he keeps his life, the enemies stay
 * It writes at the top of the pass, before anything of 60 FPS looks at it, the same in every run. Printed, one line each:
 *     weapon: pass=P give=N energy=N                               the slot is in his hand from this pass on
 *     weapon: pass=P handler=NAME slot=N phase=N lock=B            the game entered this handler of Weapon_special_handlers for him
 *     weapon: pass=P shot=TYPE                                     a shot record came to life; TYPE is 128 + the weapon that fired it
 *     drawn: pass=P live=SHA1 between=SHA1|split|-                 in place of --between-capture's pixels: what the pace log would call them */
#include "../cd/sha1.h"
#include "../gpu/vk/framelist.h"
#include "actoranim.h"
#include "gamehelpers.h"
#include "gpu_select.h"
#include "hooks.h"
#include "memmap.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "../features/interp/frame_rate.h"
#include "../features/interp/between.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 Game_work[];
extern s32 Nearobj_target[];
extern u8 Pool_child_effect_records[], D_8009F108[], Pool_class40_records[];

extern u8 Pool_class80_records[];
extern u32 Pool_class80_in_use[];

enum { PLAN = 512, FOE = 0x3C0, FOES = 16, SHOT = 0x10C, SHOTS = 16, EFFECT = 0x48, EFFECTS = 64, WAIT = 340 };
static struct {
    unsigned pass;
    char word[32];
} plan[PLAN];
static unsigned planned, done, now;
static int next_slot = -1, over;        /* the weapon that waits for the old one's shots, and for how many passes it has */
static int foe_mode, foe_slot = -1, calm, alive, waiting;      /* foe_mode: 0 the game's, 1 staged, 2 none */
static s16 foe_at[3];

static void stop(const char *why, const char *what) {
    fprintf(stderr, "weapon: %s %s\n", why, what);
    exit(9);
}

static void load_plan(void) {
    const char *text = getenv("WEAPONS");
    int used;

    if (text == NULL) stop("no plan:", "WEAPONS");
    while (planned < PLAN && sscanf(text, " %u %31s%n", &plan[planned].pass, plan[planned].word, &used) == 2) {
        if (planned != 0 && plan[planned].pass < plan[planned - 1].pass) stop("passes out of order at", text);
        planned++;
        text += used;
    }
    if (planned == 0 || strspn(text, " \n") != strlen(text)) stop("cannot read the plan at", text);
}

/* What a weapon's program still runs: shots and effects of the kinds 128 and up. */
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

/* The game ends on a bad address: where it was, before the program says so itself. */
static void lost(const char *what) {
    void *at[48];
    int n = backtrace(at, 48);

    ps1_set_fatal_hook(NULL);
    fprintf(stderr, "weapon: pass %u, slot %d in his hand: %s\n", now, PLW_U8(0x170), what);
    fprintf(stderr, "weapon: pose %02X and %02X, attack %02X %02X phase %d, action %d\n", PLW_U8(0xAC), PLW_U8(0x104), PLW_U8(0x174), PLW_U8(0x177),
            PLW_U8(0x178), PLW_U8(9));
    (void)in_the_air(stderr);
    fflush(stderr);
    backtrace_symbols_fd(at, n, 2);
}

/* No attack is under way and both halves of him stand (pose 0). */
static void stand(void) {
    PLW_U8(0x174) = PLW_U8(0x177) = 0;
    Actor_anim_select(Player_work, 0, 0, 0);
    Actor_anim_start(Player_work, 0, 0);
}

static void give(int slot) {
    stand();
    PLW_U8(0x172) = (u8)slot;
    PLW_U8(0x170) = 0;
    PLW_U8(0x44F) = slot != 0;
    waiting = 60;
    if (slot == 0) return;      /* nothing equipped: nothing to read, and the row has the energy the game gave it */
    PLW_U8(0x4FA + slot * 8) = 200;
    PLW_U8(0x4FB + slot * 8) = 0;
    Stage_sync_player_sounds(); /* asks for the program of the slot in +0x172 */
}

static void put_foe(int ahead, int right, int below) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    s32 s = rsin(pl->rot.y), c = rcos(pl->rot.y);      /* ahead is (-sin, -cos) of the heading: Projectile_init_homing */

    foe_slot = -1;
    for (int i = FOES - 1; i >= 0 && foe_slot < 0; i--) {
        if (!(D_8009F108[FOE * i] & 3)) foe_slot = i;
    }
    if (foe_slot < 0) stop("no free record for", "the target");
    foe_at[0] = (s16)(pl->pos.x + (-s * ahead + c * right) / 4096);
    foe_at[1] = (s16)(pl->pos.y + below);
    foe_at[2] = (s16)(pl->pos.z + (-c * ahead - s * right) / 4096);
    foe_mode = 1;
}

/* The place of a staged target goes into a record of the enemies' pool that nothing uses: the aim step reads +0x14 of it and no more. */
u32 __real_Nearobj_pick_nearest(u8 *actor);
u32 __wrap_Nearobj_pick_nearest(u8 *actor) {
    u32 real = __real_Nearobj_pick_nearest(actor);

    if (foe_mode == 0) return real;
    if (foe_mode == 2) return 0;
    if (D_8009F108[FOE * foe_slot] & 3) stop("taken:", "the staged target's record");
    memcpy(D_8009F108 + FOE * foe_slot + 0x14, foe_at, sizeof(foe_at));
    return PS1_A(D_8009F108 + FOE * foe_slot);
}

static void word(const char *w) {
    int a, b, c;

    if (sscanf(w, "weapon:%d", &a) == 1) {
        if (a < 0 || a > 13 || a == 1) stop("no slot of the equip menu:", w);
        next_slot = a;
        over = 0;
    }
    else if (sscanf(w, "foe:%d,%d,%d", &a, &b, &c) == 3) put_foe(a, b, c);
    else if (strcmp(w, "foe:none") == 0) foe_mode = 2;
    else if (strcmp(w, "foe:real") == 0) foe_mode = 0;
    else if (strcmp(w, "calm") == 0) calm = alive = 1;
    else if (strcmp(w, "alive") == 0) alive = 1;
    else stop("no word", w);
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

void __real_pc_frame_rate_pass(unsigned pass, unsigned vblanks);
void __wrap_pc_frame_rate_pass(unsigned pass, unsigned vblanks) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (planned == 0) {
        load_plan();
        ps1_set_fatal_hook(lost);
    }
    now = pass;
    shots();
    if (waiting != 0 && --waiting == 0) {
        if (PLW_U8(0xAC) >= 0x40 || PLW_U8(0x104) >= 0x40) stop("he does not stand when he gets", "the weapon");
        PLW_U8(0x170) = PLW_U8(0x172);
        printf("weapon: pass=%u give=%d energy=%d\n", now, PLW_U8(0x170), (s16)(PLW_U8(0x4FA + PLW_U8(0x170) * 8) | PLW_U8(0x4FB + PLW_U8(0x170) * 8) << 8));
    }
    while (done < planned && plan[done].pass <= pass) {
        if (Game_work[0] != 3 || pl->kind != 1) stop("he is not in play at", plan[done].word);
        word(plan[done++].word);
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
    if (calm) {
        for (int i = 0; i < FOES; i++) D_8009F108[FOE * i] = 0;
        for (int i = 0; i < 4; i++) Pool_class40_records[0x5A4 * i] = 0;
    }
    if (alive && pl->life > 0 && pl->life < pl->life_max) pl->life = pl->life_max;
    __real_pc_frame_rate_pass(pass, vblanks);
}

/* The table of native functions (build/pc/closure/r4_main.c) has these in place of the game's, so whoever asks for the PS1 address enters here. */
#define HANDLER(name) \
    void __real_##name(u8 *rec); \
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

/* A channel is c / 31 in eight bits; the window shows (c << 3) | (c >> 2) (shaders/present_vram.frag) and has no transparency. */
static u32 in_the_window(u32 pixel) {
    u32 out = 0xFF000000u;

    for (int at = 0; at < 24; at += 8) {
        u32 c = ((pixel >> at & 255) * 62 + 255) / 510;

        out |= (c << 3 | c >> 2) << at;
    }
    return out;
}

/* The same pixels as the real one writes (src/pc/features/interp/between_game.c), as hashes: thousands of passes would fill a disk. */
bool __wrap_pc_between_capture(FILE *out, unsigned pass) {
    const FrameListInfo *list = framelist_info(0);
    unsigned scale = gpu_select_scale() * gpu_select_shrink(), x = list->flip & 1023, y = list->flip >> 10 & 511;
    char hash[2][41] = {"-", "-"};

    if (gpu_select_between_split()) snprintf(hash[1], sizeof hash[1], "split");

    (void)out;
    if (gpu_select_mode() != GPU_SELECT_VULKAN || scale == 0 || list->state != FRAMELIST_WHOLE || x + 320 > 1024 || y + 240 > 512) return false;
    u32 *pixels = malloc(sizeof(u32) * 1024 * 512 * scale * scale), *shown = malloc(sizeof(u32) * 320 * 240 * scale * scale);
    bool ok = pixels != NULL && shown != NULL;
    for (int n = 0; ok && n <= (gpu_select_between_ready() != 0); n++) {
        ok = gpu_select_between_pixels(pixels, n == 0);
        for (unsigned row = 0; ok && row < 240 * scale; row++) {
            for (unsigned i = 0; i < 320 * scale; i++) {
                shown[row * 320 * scale + i] = in_the_window(pixels[((y * scale + row) * 1024 + x) * scale + i]);
            }
        }
        if (ok) pc_sha1_hex_of(shown, sizeof(u32) * 320 * 240 * scale * scale, hash[n]);
    }
    free(pixels);
    free(shown);
    printf("drawn: pass=%u live=%s between=%s\n", pass - 2,     /* frame_rate_play.py, captured() */
           hash[0], hash[1]);
    return ok;
}
