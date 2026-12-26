/* Linked into the real game by tools/pc/frame_rate_weapons.py: puts one special weapon after the other into the player's hand at set passes and says
 * what the game then does with it. WEAPONS is the plan, `PASS WORD` pairs with blanks between them:
 *     weapon:N    slot N as the equip menu leaves it (Start_down_menu_step: +0x172 the slot, +0x170 the slot in use, +0x44F in use), its energy
 *                 full; his hand is empty for 60 passes first, while the new one's program is read over the old one's (START does so too).
 *                 weapon:0 is the menu's "nothing equipped"
 *     foe:F,R,D   a target F units ahead, R to his right, D below him for the lock-on      foe:none  no target      foe:real  the game's own choice
 *     calm        no enemies from here on, and he keeps his life                           alive     he keeps his life, the enemies stay
 * It writes at the top of the pass, before anything of 60 FPS looks at it, the same in every run. Printed, one line each:
 *     weapon: pass=P give=N energy=N                               the slot is in his hand from this pass on
 *     weapon: pass=P handler=NAME slot=N phase=N lock=B            the game entered this handler of Weapon_special_handlers for him
 *     weapon: pass=P shot=TYPE                                     a shot record came to life; TYPE is 128 + the weapon that fired it
 *     drawn: pass=P live=SHA1 between=SHA1|-                       in place of --between-capture's pixels: what the pace log would call them */
#include "../../cd/sha1.h"
#include "../../gpu/vk/framelist.h"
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 Game_work[];
extern s32 Nearobj_target[];
extern u8 Pool_child_effect_records[], D_8009F108[], Pool_class40_records[];

enum { PLAN = 512, FOE = 0x3C0, FOES = 16, SHOT = 0x10C, SHOTS = 16 };
static struct {
    unsigned pass;
    char word[32];
} plan[PLAN];
static unsigned planned, done, now;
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

static void give(int slot) {
    if (slot < 0 || slot > 13 || slot == 1) stop("no slot of the equip menu:", "");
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

    if (sscanf(w, "weapon:%d", &a) == 1) give(a);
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

    if (planned == 0) load_plan();
    now = pass;
    shots();
    if (waiting != 0 && --waiting == 0) {
        PLW_U8(0x170) = PLW_U8(0x172);
        printf("weapon: pass=%u give=%d energy=%d\n", now, PLW_U8(0x170), (s16)(PLW_U8(0x4FA + PLW_U8(0x170) * 8) | PLW_U8(0x4FB + PLW_U8(0x170) * 8) << 8));
    }
    while (done < planned && plan[done].pass <= pass) {
        if (Game_work[0] != 3 || pl->kind != 1) stop("he is not in play at", plan[done].word);
        word(plan[done++].word);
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

/* The same pixels as the real one writes (src/pc/features/interp/between_game.c), as hashes: thousands of passes would fill a disk. */
bool __wrap_pc_between_capture(FILE *out, unsigned pass) {
    const FrameListInfo *list = framelist_info(0);
    unsigned scale = gpu_select_scale() * gpu_select_shrink(), x = list->flip & 1023, y = list->flip >> 10 & 511;
    char hash[2][41] = {"-", "-"};

    (void)out;
    if (gpu_select_mode() != GPU_SELECT_VULKAN || scale == 0 || list->state != FRAMELIST_WHOLE || x + 320 > 1024 || y + 240 > 512) return false;
    u32 *pixels = malloc(sizeof(u32) * 1024 * 512 * scale * scale), *shown = malloc(sizeof(u32) * 320 * 240 * scale * scale);
    bool ok = pixels != NULL && shown != NULL;
    for (int n = 0; ok && n <= (gpu_select_between_ready() != 0); n++) {
        ok = gpu_select_between_pixels(pixels, n == 0);
        for (unsigned row = 0; ok && row < 240 * scale; row++) {
            for (unsigned i = 0; i < 320 * scale; i++) {
                shown[row * 320 * scale + i] = pixels[((y * scale + row) * 1024 + x) * scale + i] | 0xFF000000u;
            }
        }
        if (ok) pc_sha1_hex_of(shown, sizeof(u32) * 320 * 240 * scale * scale, hash[n]);
    }
    free(pixels);
    free(shown);
    printf("drawn: pass=%u live=%s between=%s\n", pass - 1, hash[0], hash[1]);
    return ok;
}
