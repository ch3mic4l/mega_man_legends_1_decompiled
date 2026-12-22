#include "start_menu_save.h"
#include "options/option_table.h"
#include "plwork.h"
#include "stagedata.h"
#include "memmap.h"
#include "mojislot.h"
#include "scene.h"
#include "startscr.h"
#include "stgreq.h"
#include <stdio.h>
#include <string.h>

/* Enemy gauges (rows 2..4) and the boat or flight encounter (row 5). */
extern s32 Hud_rows_taken, Hud_row5_mode[];

static int trace;
static Stg_req entrance;
static int placed, extended, refused;
enum SaveOrigin { POINT, MENU_PENDING, MENU_SCREEN };
static enum SaveOrigin origin;
extern u32 Game_play_frames[];
static u32 choice_time;

void pc_save_anywhere_trace(int enabled) {
    trace = enabled;
}


static int enabled(void) {
    return pc_option(PC_OPT_SAVE_ANYWHERE);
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
    /* PS1-layout: relative offsets in the writable menu script. */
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
    /* PS1-layout: reposition Close and its help command in the byte stream. */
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
    /* PS1-layout: split the help stream around the original glyphs. */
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
    else if ((u8)*flags == 5 && !refused) {
        choice_time = Game_play_frames[0];
        origin = MENU_PENDING;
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

extern u8 D_800C4C48;
extern s16 Fade_timer[];
extern u8 Stage_choice_words[];
extern s32 Card_screen_state[];
void Moji_work_stop_all(void);
void Screen_fx_stop(s32 slot);
s32 Card_screen_step(s32 mode);
void Thread_yield_with_value(s16 value);

/* START has released the player and stopped its own windows. Recheck
 * Game_play_state's gate before the first frame back, including any
 * request another task made while the menu was closing. */
void pc_hook_save_request(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    if (origin != MENU_PENDING)
        return;
    origin = POINT;
    if (enabled() && !reason() && !D_800C4C48 && !Fade_timer[0] &&
        !(D_80098A58 & 0x0F000000) && pl->life >= 0 && !pl->fBD && pl->kind == 1) {
        Game_work[0x81] = 2; /* PS1-layout: save request */
        origin = MENU_SCREEN;
    }
}

/* Like SUPPORT's Data menu, run only the card handler. Yield directly to
 * the frame loop for pad, text, audio and card I/O. The ordinary state 6
 * would advance the world even on its last pass. */
void pc_hook_save_modal(void) {
    static u8 choices[0xE00];
    u8 totals[16], counts[2];
    PL_WORK *pl = (PL_WORK *)Player_work;
    IdxRecord *idx;
    u32 node, last = ~0u;

    if (origin != MENU_PENDING || Game_work[0] == 4)
        return;
    if (Game_work[0] != 3 || Game_work[1] != 1) {
        origin = POINT;
        return;
    }
    pc_hook_save_request();
    if (origin != MENU_SCREEN) {
        if (trace)
            fprintf(stderr, "pc_game: START dropped scene=%u fade=%d windows=%x life=%d flags=%u kind=%u\n",
                    D_800C4C48, Fade_timer[0], (unsigned)D_80098A58, pl->life, pl->fBD, pl->kind);
        return;
    }

    /* PS1-layout: Stage_idx_save_choices writes the choice bitmap, IDX
     * sentinel and Downtown/City Hall counters while building the image. */
    idx = MEMMAP_PTR(STAGE_IDX);
    node = idx[0].node;
    memcpy(choices, Stage_choice_words, sizeof choices);
    memcpy(totals, Game_work + 0x28, sizeof totals);
    memcpy(counts, Game_work + 0x66, sizeof counts);
    Game_work[0x81] = 0;
    Game_play_frames[0] = choice_time;
    Game_work[0] = 6;
    Game_work[1] = 0;
    pl->fBD |= 0x40;
    while (!Card_screen_step(1)) {
        if (trace && last != (u32)Card_screen_state[0]) {
            last = Card_screen_state[0];
            fprintf(stderr, "pc_game: START card %u/%u/%u\n", last & 255, last >> 8 & 255, last >> 16 & 255);
        }
        Thread_yield_with_value(1);
    }
    Moji_work_stop_all();
    Screen_fx_stop(-1);
    pl->fBD &= ~0x40;
    /* PS1-layout: restore the live stage bookkeeping after the last write. */
    idx[0].node = node;
    memcpy(Stage_choice_words, choices, sizeof choices);
    memcpy(Game_work + 0x28, totals, sizeof totals);
    memcpy(Game_work + 0x66, counts, sizeof counts);
    Game_work[0] = 3;
    Game_work[1] = 1;
    pc_hook_save_end();
    Thread_yield_with_value(1);
}
