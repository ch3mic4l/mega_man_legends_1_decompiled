#include "start_menu_save.h"
#include "memmap.h"
#include "mojislot.h"
#include "scene.h"
#include "startscr.h"
#include "stgreq.h"
#include <stdio.h>
#include <string.h>

/* Enemy gauges (rows 2..4) and the boat or flight encounter (row 5). */
extern s32 Hud_rows_taken, Hud_row5_mode[];

static int option;
static int trace;
static Stg_req entrance;
static int placed, extended, refused;
enum SaveOrigin { POINT, MENU_PENDING, MENU_SCREEN };
static enum SaveOrigin origin;

void pc_save_anywhere_trace(int enabled) {
    trace = enabled;
}

void pc_save_anywhere_set(int enabled) {
    option = enabled;
    extended = 0;
    origin = POINT;
}

static int enabled(void) {
    return option;
}

/* Remember the spawn even if the option is switched on later in this room.
 * Same-stage requests may only update the entry, so take the live stage. */
void pc_hook_save_spawn(const void *request) {
    /* PS1-layout: current stage and entry in Game_work. */
    entrance = *(const Stg_req *)request;
    entrance.b16 = Game_work[0x50];
    entrance.b17 = Game_work[0x51];
    placed = 1;
    origin = POINT;
}

static const char *reason(void) {
    /* PS1-layout: stage, entry, stage timer requests and support/save request. */
    unsigned stage = (u8)Game_work[0x50], area = (u8)Game_work[0x51];
    if (!placed || entrance.b16 != stage || entrance.b17 != area)
        return "No safe entrance";
    if (Stage_request->mode || Game_work[0x81])
        return "Moving between areas";
    /* Stage_choice_setup consumes each request only in its own stage.
     * Requests for another stage can persist during ordinary play. */
    if ((stage == 5 && Game_work[0x64]) || (stage == 6 && Game_work[0x65]))
        return "Timed event in progress";
    if (Hud_rows_taken || (u8)Hud_row5_mode[0])
        return "Battle in progress";
    switch (stage) {
    case 2: case 0x15: case 0x16: case 0x17: case 0x18: case 0x1B: case 0x1E:
        return "Cannot save here";
    }
    /* docs/playthrough/1-forest-cardon through 4-maingate-ending.
     * The Main Gate arena is reused for phase two after flag 58. */
    if ((stage == 0xA && Sce_flag_test(0x26) && !Sce_flag_test(0x604)) ||
        (stage == 0x14 && area == 4 && Sce_flag_test(0x41) && !Sce_flag_test(0x50)) ||
        (stage == 0x13 && area == 7 && !Sce_flag_test(0x53)) ||
        (stage == 0x1A && area == 15 && !Sce_flag_test(0x6C)))
        return "Boss battle in progress";
    return NULL;
}

/* Only the letters and spaces used by our two new strings. */
static u8 *letters(u8 *out, const char *text) {
    for (; *text; ++text)
        *out++ = *text == ' ' ? 0x4F : *text >= 'a' ? *text - 'a' + 0x30 + (*text >= 'o') : *text - 'A' + 0x15;
    return out;
}

/* NTSC-U top level. Keep the game's command streams and all six help
 * messages in a writable table. The seven relative offsets follow entry 0.
 * Fail closed if a different menu layout is supplied. */
static int build(u16 *table, const u8 *menu, const u32 *help, const char *why) {
    enum { HEIGHT = 10, FIRST = 14, CLOSE = 98, HELP = 107, SELECT = 110, END = 122 };
    u8 *base = (u8 *)table, *p = base + 16;
    if (menu[HEIGHT] != 6 || menu[FIRST] != 0x96 || menu[CLOSE] != 0x96 ||
        menu[HELP] != 0xD6 || menu[SELECT] != 0x97)
        return 0;
    table[0] = 16;
    memcpy(p, menu, CLOSE);
    p[HEIGHT] = 7;
    p[FIRST + 2] = 0x61;
    p += CLOSE;
    memcpy(p, menu + CLOSE, 4);
    p[2] = 0x46;
    p += 4;
    if (why) {
        *p++ = 0xB0;
        *p++ = 0x40;
    }
    p = letters(p, "Save");
    if (why) {
        *p++ = 0xB0;
        *p++ = 0x80;
    }
    *p++ = 0x86;
    memcpy(p, menu + CLOSE, SELECT + 2 - CLOSE);
    p[1] = 0x66;
    p[2] = 0x50;
    p[HELP + 2 - CLOSE] = 1;
    p += SELECT + 2 - CLOSE;
    *p++ = 0xFF;
    memcpy(p, menu + SELECT + 2, END - SELECT - 2);
    p += END - SELECT - 2;

    for (int i = 0; i < 6; ++i) {
        unsigned size = help[i+1] - help[i];
        if (size < 22 || size > 128)
            return 0;
        table[i == 5 ? 7 : i+1] = p - base;
        memcpy(p, PS1_P(u8, help[i]), size);
        p += size;
    }
    /* Reuse Close's window and alignment commands, and its closing
     * sequence after the twelve glyphs of the stock line. */
    const u8 *close = base + table[7];
    if (p - close < 33 || close[29] != 0x8A)
        return 0;
    table[6] = p - base;
    memcpy(p, close, 17);
    p = letters(p + 17, why ? why : "Load at entrance");
    memcpy(p, close + 29, 4);
    return 1;
}

void pc_hook_save_menu(unsigned text, const unsigned *scripts) {
    extended = 0;
    if (!enabled())
        return;
    const char *why = reason();
    if (trace)
        fprintf(stderr, "pc_game: START save stage=%u area=%u %s\n",
                (u8)Game_work[0x50], (u8)Game_work[0x51], why ? why : "available");
    refused = why != NULL;
    if (build(PS1_P(u16, PC_START_TEXT), PS1_P(u8, text), scripts + 0xDD, why)) {
        extended = Moji_start_slot_message(0, PC_START_TEXT, 0);
    }
}

void pc_hook_save_pad(void *record) {
    MojiSlot *slot = record;
    if (trace && extended && !slot->idx && slot->pad.h.hBA)
        fprintf(stderr, "pc_game: START cursor=%d choices=%d edge=%04x\n",
                slot->b71, slot->b72, (u16)slot->pad.h.hBA);
    if (extended && refused && (u32)slot->w44 == PC_START_TEXT && !slot->idx && slot->b71 == 5)
        slot->pad.h.hBA &= ~0x4000;
}

void pc_hook_save_choice(int *flags) {
    if (!extended || !(*flags & 0x40000000))
        return;
    if (trace)
        fprintf(stderr, "pc_game: START choice=%d\n", (u8)*flags);
    extended = 0;
    if ((u8)*flags == 6)
        *flags = (*flags & ~255) | 5;
    else if ((u8)*flags == 5 && !refused)
        origin = MENU_PENDING;
}

/* Only consume our pending choice at the play state's request dispatch.
 * A request made by the world during that pass takes precedence. */
void pc_hook_save_request(void) {
    if (origin == MENU_PENDING) {
        origin = POINT;
        if (enabled() && !reason()) {
            Game_work[0x81] = 2; /* PS1-layout: save request */
            origin = MENU_SCREEN;
        }
    }
}

void pc_hook_save_pack(unsigned char *image) {
    if (origin == MENU_SCREEN) {
        if (trace)
            fprintf(stderr, "pc_game: START packing entrance for stage=%u area=%u\n",
                    entrance.b16, entrance.b17);
        /* PS1-layout: the position vector and yaw before Save_image_seal. */
        memcpy(image + 0x1C0, entrance.dst, sizeof(entrance.dst));
        memcpy(image + 0x1C8, &entrance.ang, sizeof(entrance.ang));
    }
}

void pc_hook_save_end(void) {
    origin = POINT;
}
