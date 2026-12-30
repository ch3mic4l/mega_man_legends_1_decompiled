#include "start_menu_save.h"
#include "save_rescue.h"
#include "options/option_table.h"
#include "../runtime/kernel.h"
#include "taskrec.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "stagedata.h"
#include "memmap.h"
#include "mojislot.h"
#include "scene.h"
#include "startscr.h"
#include "stage_id.h"
#include "stgreq.h"
#include <stdio.h>
#include <string.h>

/* Enemy gauges (rows 2..4) and the boat or flight encounter (row 5). */
extern s32 Hud_rows_taken, Hud_row5_mode[];

static int trace;
static int quit_row, ask_quit;
static Stg_req entrance;
static int placed, extended, refused;
enum SaveOrigin { POINT, MENU_PENDING, MENU_SCREEN };
static enum SaveOrigin origin;
extern u32 Game_play_frames[];
static u32 choice_time, choice_rng;

extern u8 Sce_flag[], Stage_choice_words[], D_8009F108[], Pool_class40_records[];
extern u8 Pool_class60_records[], Pool_class80_records[], Pool_classC0_records[];
extern u8 Pool_classE0_records[], Pool_child_effect_records[];
extern u32 Pool_class20_in_use;
extern s16 Fade_timer[], Sound_sequence_level[], Sound_sequence_fade[], Sound_master_fade[];
extern MojiSlot Moji_work[];

static u32 digest(const void *data, size_t length) {
    const u8 *bytes = data;
    u32 hash = 2166136261u;
    while (length--)
        hash = (hash ^ *bytes++) * 16777619u;
    return hash;
}

/* Only emit summaries under --trace-state. Compare the whole actor pools
 * so an idle player cannot hide an advancing projectile or script. */
static void trace_world(const char *event) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 windows = D_80098A58 & 0x0F000000;
    for (int i = 0; i < 5; ++i)
        windows |= Moji_work[i].flags;
    fprintf(stderr, "pc_game: START world %s state=%d/%d windows=%x entry=%u,%u,%d,%d,%d,%u "
            "pose=%d,%d,%d,%d life=%d zenny=%d flags=%x items=%x players=%x "
            "active=%x actors=%x,%x,%x,%x,%x,%x,%x time=%u work=%x choices=%x sentinel=%x "
            "rng=%x fade=%d sound=%d,%d,%d\n",
            event, Game_work[0], Game_work[1], windows, entrance.b16, entrance.b17,
            entrance.dst[0], entrance.dst[1], entrance.dst[2], entrance.ang,
            pl->pos.x, pl->pos.y, pl->pos.z, pl->rot.y, pl->life, Game_zenny[0],
            digest(Sce_flag, 256), digest(&pl->f4F4, 256), digest(Player_work, 2 * sizeof *pl),
            Pool_class20_in_use, digest(D_8009F108, 16 * 0x3C0), digest(Pool_class40_records, 4 * 0x5A4),
            digest(Pool_class60_records, 32 * 0x10C), digest(Pool_child_effect_records, 16 * 0x10C),
            digest(Pool_class80_records, 64 * 0x48), digest(Pool_classC0_records, 16 * 0x24),
            digest(Pool_classE0_records, 32 * 0x50), Game_play_frames[0],
            digest(Game_work + 0xC, 0x74), digest(Stage_choice_words, 0xE00),
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node,
            pc_rand_state(), Fade_timer[0], Sound_sequence_level[0], Sound_sequence_fade[0], Sound_master_fade[0]);
}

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
    if (trace && enabled())
        trace_world("spawn");
    /* Whether Save anywhere is on now or not: the save is lost without it. */
    int again = pc_save_rescue();
    if (trace && again)
        fprintf(stderr, "pc_game: save rescue: stage=%u area=%u flag %x %s\n", entrance.b16, entrance.b17, again, Sce_flag_test(again) ? "set" : "cleared");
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
     * The Main Gate arena is reused for phase two after flag 58.
     * Downtown attack: flag 9 ends its opening scene, 59 is the win. The
     * robots and boss are not in a save, and with 9 set no scene makes
     * them again (Stg_step_uptown_attack). All seven doors are locked. */
    if ((stage == 5 && area == 1 && Sce_flag_test(9) && !Sce_flag_test(0x59)) ||
        (stage == 0xA && Sce_flag_test(0x26) && !Sce_flag_test(0x604)) ||
        (stage == 0x14 && area == 4 && Sce_flag_test(0x41) && !Sce_flag_test(0x50)) ||
        (stage == 0x13 && area == 7 && !Sce_flag_test(0x53)) ||
        (stage == 0x1A && area == 15 && !Sce_flag_test(0x6C)))
        return "Boss battle in progress";
    /* Woods boss death (0x604) precedes the exit cue. With 0x26 set,
     * re-entry skips the cue that supplies story flag 0x10. */
    if (stage == 0xA && area == 0 && Sce_flag_test(0x26) && !Sce_flag_test(0x10))
        return "Boss battle in progress";
    /* Uptown scene 0x41 creates the boss. Continue restores the lock
     * but cannot replay the scene that supplies the writer of 0x52. */
    if (stage == 0x19 && area == 0 && Sce_flag_test(0x34) && !Sce_flag_test(0x52))
        return "Boss battle in progress";
    /* City Hall raid: 626 starts the last machine's phase, 640 follows its
     * fall. The battle display is gone before that, and with 622, 625 and
     * 626 set nothing starts the phase again (Stg_step_raid_progress_cues). */
    if (stage == 6 && area == 2 && Sce_flag_test(0x626) && !Sce_flag_test(0x640))
        return "Boss battle in progress";
    return NULL;
}

/* Only what our own strings use: letters but U to Z, the space, the full stop and the line's end. */
static u8 *letters(u8 *out, const char *text) {
    for (; *text; ++text)
        *out++ = *text == ' ' ? 0x4F : *text == '.' ? 0x5E : *text == '\n' ? 0x86 : *text >= 'a' ? *text - 'a' + 0x30 + (*text >= 'o') : *text - 'A' + 0x15;
    return out;
}

static int names_places;
void pc_save_label_install(void) {
    names_places = 1;
}

/* The original has no save point in the opening ruin: that stage's own label is the text of an empty slot. Name the place in what is
 * drawn, never in the file. No other stage with a stand-in label ("STAGE1", ...) can be saved in: reason() refuses 2, 0x15 to 0x18 and
 * 0x1E, and START never opens in 1 and 7, the title and the attract demo. */
void pc_hook_save_label(int used, const unsigned char *record, unsigned char *label) {
    /* A file that was made but never written has no header: it stays an empty slot, as in the original. */
    if (names_places && used && record[0] == 'S' && record[1] == 'C' &&
        record[0x100] == STAGE_OPENING_RUIN) /* PS1-layout: SaveSlotRecord.location_label */
        letters(label, "Ocean Tower"); /* the rest of the row is blank already */
}

extern u8 Save_selected_slot;
void pc_hook_save_pack(unsigned char *image) {
    if (origin == MENU_SCREEN) {
        if (trace)
            fprintf(stderr, "pc_game: START packing entrance for stage=%u area=%u slot=%u\n",
                    entrance.b16, entrance.b17, Save_selected_slot);
        /* PS1-layout: the position vector and yaw before Save_image_seal. */
        memcpy(image + 0x1C0, entrance.dst, sizeof(entrance.dst));
        memcpy(image + 0x1C8, &entrance.ang, sizeof(entrance.ang));
    }
}

extern u8 D_800C4C48;
extern s32 Card_screen_state[];
void Moji_work_stop_all(void);
void Screen_fx_stop(s32 slot);
s32 Card_screen_step(s32 mode);
void Thread_yield_with_value(s16 value);

/* START has released the player and stopped its own windows. Recheck
 * Game_play_state's gate before the first frame back, including any
 * request another task made while the menu was closing. */
static void begin_save(void) {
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

    if (trace && Game_work[0] == 3 && !Game_work[1] && enabled())
        trace_world("placed");
    if (origin != MENU_PENDING || Game_work[0] == 4)
        return;
    if (Game_work[0] != 3 || Game_work[1] != 1) {
        origin = POINT;
        return;
    }
    begin_save();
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
    if (trace)
        trace_world("ready");
    Game_work[0] = 6;
    Game_work[1] = 0;
    pl->fBD |= 0x40;
    /* START resumed these on the previous pass. Hold them as Map_view_state does. */
    Sound_key_off_voice(0x10);
    Sound_key_off_voice(0x16);
    Sound_key_off_voice(0x17);
    while (!Card_screen_step(1)) {
        if (trace && last != (u32)Card_screen_state[0]) {
            last = Card_screen_state[0];
            fprintf(stderr, "pc_game: START card %u/%u/%u\n", last & 255, last >> 8 & 255, last >> 16 & 255);
        }
        Thread_yield_with_value(1);
    }
    Player_resume_sounds((u8 *)pl);
    Moji_work_stop_all();
    Screen_fx_stop(-1);
    pl->fBD &= ~0x40;
    /* PS1-layout: restore the live stage bookkeeping after the last write. */
    idx[0].node = node;
    memcpy(Stage_choice_words, choices, sizeof choices);
    memcpy(Game_work + 0x28, totals, sizeof totals);
    memcpy(Game_work + 0x66, counts, sizeof counts);
    /* Save_image_seal draws twelve values for the card checksums. */
    psyq_srand(choice_rng);
    Game_work[0] = 3;
    Game_work[1] = 1;
    origin = POINT;
    if (trace)
        trace_world("exit");
    Thread_yield_with_value(1);
}

/* The first five rows stay put. The last row must always be Close because
 * the answer command routes both Triangle and Start to the last row. */
static int build(u16 *table, const u8 *menu, const u32 *help, const char *why) {
    enum { HEIGHT = 10, FIRST = 14, CLOSE = 98, HELP = 107, SELECT = 110, END = 122 };
    int last = quit_row + 1;
    /* PS1-layout: one 16-bit offset per script, then the menu. */
    u8 *base = (u8 *)table, *p = base + 2 * (last + 2);
    /* PS1-layout: command offsets in the NTSC-U top-level menu. */
    if (menu[HEIGHT] != 6 || menu[FIRST] != 0x96 || menu[CLOSE] != 0x96 ||
        menu[HELP] != 0xD6 || menu[SELECT] != 0x97)
        return 0;
    table[0] = p - base;
    memcpy(p, menu, CLOSE);
    p[HEIGHT] = last + 1;
    p[FIRST + 2] = last * 16 + 1;
    p += CLOSE;
    for (int row = 5; row < last; row++) {
        int dim = row != quit_row && why;
        memcpy(p, menu + CLOSE, 4);
        /* PS1-layout: left/right at +1, up/down at +2. */
        p[1] = row * 17;
        p[2] = (row - 1) * 16 + row + 1;
        p += 4;
        if (dim) {
            *p++ = 0xB0;
            *p++ = 0x40;
        }
        p = letters(p, row == quit_row ? "Quit game" : "Save");
        if (dim) {
            *p++ = 0xB0;
            *p++ = 0x80;
        }
        *p++ = 0x86;
    }
    memcpy(p, menu + CLOSE, SELECT + 2 - CLOSE);
    /* PS1-layout: Close directions at +1 and +2. */
    p[1] = last * 17;
    p[2] = (last - 1) * 16;
    p[HELP + 2 - CLOSE] = 1;
    p += SELECT + 2 - CLOSE;
    for (int row = 5; row < last; row++) *p++ = 0xFF;
    memcpy(p, menu + SELECT + 2, END - SELECT - 2);
    p += END - SELECT - 2;

    for (int i = 0; i < 6; ++i) {
        unsigned size = help[i+1] - help[i];
        if (size < 22 || size > 128)
            return 0;
        table[i == 5 ? last+1 : i+1] = p - base;
        memcpy(p, PS1_P(u8, help[i]), size);
        p += size;
    }
    /* PS1-layout: reuse Close's help window around the new lines. */
    const u8 *close = base + table[last+1];
    if (p - close < 33 || close[29] != 0x8A)
        return 0;
    for (int row = 5; row < last; row++) {
        const char *text = row == quit_row ? "Quit the game" : why ? why : "Saves the game. Continue starts\n";
        const char *more = row != quit_row && !why ? "at the entrance of this area." : NULL;
        /* PS1-layout: copy 17 header bytes and four bytes at +29. */
        if (p - base + 21 + strlen(text) + (more ? 3 + strlen(more) : 0) > PC_START_TEXT_SIZE) return 0;
        table[row+1] = p - base;
        memcpy(p, close, 17);
        p = letters(p + 17, text);
        if (more) {
            /* PS1-layout: the stock line's indent (opcode 0xA0, three bytes before its glyphs), which a new line does not keep. */
            memcpy(p, close + 14, 3);
            p = letters(p + 3, more);
        }
        memcpy(p, close + 29, 4); /* PS1-layout */
        p += 4;
    }
    return 1;
}

void pc_hook_save_menu(unsigned text, const unsigned *scripts) {
    const char *why = enabled() ? reason() : NULL;
    quit_row = enabled() ? 6 : 5;
    extended = 0;
    if (trace && enabled()) {
        trace_world("open");
        fprintf(stderr, "pc_game: START save stage=%u area=%u %s\n",
                (u8)Game_work[0x50], (u8)Game_work[0x51], why ? why : "available");
    }
    refused = why != NULL;
    if (build(PS1_P(u16, PC_START_TEXT), PS1_P(u8, text), scripts + 0xDD, why))
        extended = Moji_start_slot_message(0, PC_START_TEXT, 0);
}

int pc_quit_requested(void) {
    int pending = ask_quit;
    ask_quit = 0;
    return pending;
}

void pc_hook_save_pad(void *record) {
    MojiSlot *slot = record;
    if (!extended || (u32)slot->w44 != PC_START_TEXT || slot->idx) return;
    if (trace && slot->pad.h.hBA)
        fprintf(stderr, "pc_game: START cursor=%d choices=%d edge=%04x\n",
                slot->b71, slot->b72, (u16)slot->pad.h.hBA);
    if (refused && slot->b71 == 5) slot->pad.h.hBA &= ~0x4000;
    /* Leave the menu intact under the question. No resumes this cursor. */
    if (slot->b71 == quit_row && (slot->pad.h.hBA & 0x5009) == 0x4000 &&
        (slot->flags & 0x1000000) && slot->cnt <= 0) {
        slot->pad.h.hBA = 0;
        ask_quit = 1;
        Sound_queue_command(0x82, 1, 0);
    }
}

void pc_hook_save_choice(int *flags) {
    if (!extended || !(*flags & 0x40000000))
        return;
    if (trace)
        fprintf(stderr, "pc_game: START choice=%d\n", (u8)*flags);
    extended = 0;
    if ((u8)*flags == quit_row + 1)
        *flags = (*flags & ~255) | 5;
    else if ((u8)*flags == 5 && quit_row == 6 && !refused) {
        choice_time = Game_play_frames[0];
        choice_rng = pc_rand_state();
        if (trace)
            trace_world("choice");
        origin = MENU_PENDING;
    }
}

void Title_run_task(void);

/* The stage and game record survive a return to the title. The scheduler
 * closes the old task before opening its replacement, even on soft reset. */
int pc_menu_title_quit(void) {
    return pc_kernel_has_entry(Title_run_task) && Title_task_rec.b.sub == 3 &&
           (Title_task_rec.b.state == 2 || Title_task_rec.b.state == 4);
}

/* In play Triangle leaves a cancellable choice, scrolling list or amount entry.
 * In a high-score name it backs up one letter. Leave compulsory questions unanswered. */
static int menu_goes_back(void) {
    enum { CHOICE = 0x97, NAME_ENTRY = 0xCE, CHOICE_ITEM = 0xE8, CHOICE_SORT = 0xEA, SUM = 0xE9 };
    enum { CANCEL = 0x8000, SCROLLS = 0x2000 };    /* the window's flags: set by the choice itself; by its rows, Moji_cmd_B7_read_scroll_choice */

    for (int i = 0; i < 5; ++i) {
        const MojiSlot *slot = &Moji_work[i];
        int op = slot->flags >> 31 && slot->w6C ? MOJI_SCRIPT_CMD(slot)->op : 0;

        if (op == NAME_ENTRY || op == SUM || ((op == CHOICE || op == CHOICE_ITEM || op == CHOICE_SORT) && slot->flags & (CANCEL | SCROLLS))) return 1;
    }
    return 0;
}

/* The button Escape is now, 0: none. In play it is Start where Game_play_state, case 2, takes it, never in a movie, a scene or a question. On the
 * screens it is Triangle, which leaves each of them or goes back one step: START, SUPPORT, the card screens, the local map, the island map. */
int pc_menu_escape_button(void) {
    enum { PLAY = 3, START_MENU = 4, ISLAND_MAP = 8 };
    PL_WORK *pl = (PL_WORK *)Player_work;
    if (pc_kernel_has_entry(Title_run_task)) {
        /* Continue and Options use the game's normal Triangle handling. */
        return Title_task_rec.b.state == 5 || Title_task_rec.b.state == 6 ? 0x1000 : 0;
    }
    if (Game_work[0] >= START_MENU && Game_work[0] <= ISLAND_MAP) return 0x1000;
    if (Game_work[0] != PLAY) return 0;
    if (menu_goes_back()) return 0x1000;
    if (Game_work[1] == 2 && !Stage_request->mode &&
        !D_800C4C48 && !Fade_timer[0] && !(D_80098A58 & 0x0F000000) &&
        pl->life >= 0 && !pl->fBD && pl->kind == 1)
        return 8;
    return 0;
}
