#include "../src/pc/features/options/option_table.h"
#include "cdring.h"
#include "plwork.h"
#include "stagedata.h"
#include "memmap.h"
#include "mojislot.h"
#include "startscr.h"
#include "stgreq.h"
#include "../src/pc/features/start_menu_save.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

extern u32 Start_menu_text[], Moji_script_table[];
extern MojiSlot Moji_work[];
extern u8 Player_work[], Sce_flag[];
extern s32 Hud_rows_taken;
extern u8 D_800C4C48;
extern s16 Fade_timer[];
static int interrupt;
static int visits, packing;
static u8 point[0x1F00], slot[0x1F00];
s32 Start_open_menu_screen(u32 *);
s32 Start_select_main_step(u32 *);
void Moji_draw_96_choice_cursor(MojiSlot *);
void Save_image_build(void);
void Save_image_seal(void);
s32 Save_image_check(void);
void Game_restore_saved_work(void);

void pc_runtime_signal_finalize(void) {}
void Cd_enqueue_2(int a, int b, int c) { assert(0); }
void Sound_queue_command(u16 id, int a, int b) {}
void Screen_fx_start(int a, int b) {}
void Start_status_strip_draw(void) {}
void Buster_sort_parts_by_stat1(u8 *p) { assert(0); }
void Buster_sort_parts_by_stat2(u8 *p) { assert(0); }
void Buster_sort_parts_by_stat3(u8 *p) { assert(0); }
void Buster_sort_parts_by_stat4(u8 *p) { assert(0); }
void Save_encode_title_glyphs(void) {}
void Save_header_build(u8 *p, u8 *title) {}
void Memory_copy_blocks16(void *s, void *d, int n) { memcpy(d, s, 16*n); }
void Memory_copy_blocks32(void *s, void *d, int n) { memcpy(d, s, 32*n); }
int psyq_rand(void) { return 77; }
u32 pc_rand_state(void) { return 0; }
void Sce_flag_clear(u32 n) { assert(0); } /* only pc_save_rescue, only on Continue */
void Sce_flag_set(u32 n) { assert(0); } /* the same */
int Sce_flag_test(u32 n) { return Sce_flag[n/8] & (1 << (n%8)); }

static void synthetic_menu(void) {
    Start_menu_text[0] = 0x80011000;
    u8 *m = PS1_P(u8, Start_menu_text[0]);
    m[10] = 6;
    m[14] = m[98] = 0x96;
    m[99] = 0x55;
    m[107] = 0xD6;
    m[108] = 2;
    m[109] = 0xDD;
    m[110] = 0x97;
    m[111] = 0x80;
    memset(m + 112, 255, 6);
    for (int i = 0; i <= 6; i++) {
        u32 addr = Moji_script_table[0xDD+i] = 0x80012000 + 36*i;
        u8 *help = PS1_P(u8, addr);
        help[17] = 1+i;
        help[14] = 0x31, help[15] = 0x32, help[16] = 0x33; /* the indent's three bytes, here three other glyphs */
        help[29] = 0x8A;
    }
}

static void trace(u32 step) {
    fwrite(&step, sizeof(step), 1, stdout);
    fwrite(Game_work, 0x210, 1, stdout);
    /* The scripts, cursor indices and help slots intentionally differ. */
    fwrite(&D_80098A58, sizeof(int), 1, stdout);
}

static int choose(int count, int cursor, int pad, int blocked) {
    u32 step = 0;
    Game_work[0] = 4;
    Start_open_menu_screen(&step);
    assert(step == 1);
    MojiSlot *s = Moji_work;
    u8 *m = PS1_P(u8, s->w48);
    assert(m[10] == count);
    if (blocked) assert(m[102] == 0xB0);
    int extra = count == 6 ? 0 : count == 7 ? 14 : blocked ? 27 : 23;
    if (extra) {
        assert((u32)s->w44 == PC_START_TEXT && m[16] == (count == 7 ? 0x61 : 0x71) && m[100] == 0x46);
        assert(m[98+extra+2] == (count == 7 ? 0x50 : 0x60) && m[109+extra] == 1);
        if (blocked)
            assert(m[102] == 0xB0 && m[103] == 0x40 && m[108] == 0xB0 && m[109] == 0x80);
        if (count == 8) assert(m[blocked ? 104 : 102] == 0x27 && m[blocked ? 106 : 104] == 0x46);
        s->draw = s->w48 + 14;
        s->b73 = 0;
        s->pad.w = 0;
        s->pad.h.hBA = 0x10;
        Moji_draw_96_choice_cursor(s);
        assert(s->b71 == count - 1);
    }
    s->flags = 0x1008000;
    s->cnt = 0;
    s->b71 = cursor;
    s->b72 = count;
    s->draw = s->w48 + 107 + extra;
    Moji_draw_D6_text_request(s);
    u8 *help = PS1_P(u8, Moji_work[2].w48);
    if (extra && cursor >= 5 && cursor < count - 1) {
        assert(help[17] >= 0x15 && help[17] <= 0x2F);
        /* "Saves the game." and the second line's indent and "at", with the game's codes; then what closes the stock line */
        static const u8 saves[] = {0x27, 0x30, 0x46, 0x34, 0x43, 0x4F, 0x44, 0x37, 0x34, 0x4F, 0x36, 0x30, 0x3C, 0x34, 0x5E, 0x4F}, at[] = {0x86, 0x31, 0x32, 0x33, 0x30, 0x44, 0x4F};
        if (!blocked && count == 8 && cursor == 5) /* Save's row; Quit game's help is one line */
            assert(!memcmp(help + 17, saves, sizeof saves) && !memcmp(help + 17 + 31, at, sizeof at) && help[17 + 64] == 0x8A);
    }
    else
        assert(help[17] == (cursor == count - 1 ? 6 : cursor+1));
    s->w6C = s->draw;
    s->w74 = s->w48 + 17;
    s->pad.w = 0;
    Pad_state_port1_edge[0] = s->pad.h.hBA = pad;
    pc_hook_save_pad(s);
    trace(step);
    Moji_cmd_97_choice_select(s);
    Start_select_main_step(&step);
    Game_work[0] = 3;
    D_80098A58 = 0;
    PL_WORK *pl = (PL_WORK *)Player_work;
    switch (interrupt) {
    case 1: D_800C4C48 = 1; break;
    case 2: Fade_timer[0] = 1; break;
    case 3: D_80098A58 = 0x02000000; break;
    case 4: pl->life = -1; break;
    case 5: pl->fBD = 0x40; break;
    case 6: pl->kind = 0; break;
    }
    Game_work[1] = 1;
    pc_hook_save_modal();
    trace(step);
    return step;
}

static void enter_at(int stage, int area, int x, int y, int z, int ang) {
    Game_work[0x50] = stage;
    Game_work[0x51] = area;
    Stg_req spawn = {.dst = {x, y, z, 0}, .ang = ang};
    pc_hook_save_spawn(&spawn);
}

static void enter(int stage, int area) {
    enter_at(stage, area, -99, 25, 456, 987);
}

/* The test names the place it is in, so a planted fault shows where it is caught. */
static void place(const char *name) {
    fprintf(stderr, "%s\n", name);
}

static void flag(int n, int on) {
    Sce_flag[n/8] = (Sce_flag[n/8] & ~(1 << n%8)) | on << n%8;
}

static void roundtrip(int stage, int area, int x, int y, int z, int ang) {
    enter_at(stage, area, x, y, z, ang);
    Game_zenny[0] = 12123 + stage;
    Sce_flag[33] = 17;
    Player_work[0x4F4] = 9;
    Player_work[0x14] = 18;
    Player_work[0x56] = 37;
    int prior = visits;
    packing = 1;
    assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 1);
    packing = 0;
    u8 *image = Cd_sector_ring.bytes;
    memset(image, 0, sizeof slot);
    memset(Game_work, 0, 0x210);
    memcpy(image, slot, sizeof slot);
    assert(!Save_image_check());
    Game_restore_saved_work();
    assert(Game_zenny[0] == 12123+stage && image[0x380+33] == 17 && image[0x22C] == 9);
    assert(Stage_request->b16 == stage && Stage_request->b17 == area);
    assert(Stage_request->dst[0] == x && Stage_request->dst[1] == y &&
           Stage_request->dst[2] == z && Stage_request->ang == ang);
    memcpy(image, point, sizeof point);
    pc_hook_save_pack(image);
    assert(!memcmp(point, image, sizeof point));
    Game_restore_saved_work();
    assert(Stage_request->dst[0] == 18 && Stage_request->ang == 37);
}

extern s8 Stage_choice_group_by_stage[];
extern u32 Stage_choice_words[], Stage_downtown_reset_tag[], Stage_downtown_count_tag[];

void psyq_srand(u32 seed) {}
void Screen_fx_stop(s32 index) { assert(index == -1); }
void Thread_yield_with_value(s16 value) { assert(value == 1); }
void Sound_key_off_voice(s16 voice) {}
s32 Sound_queue_command_at(s32 id, StgPos *pos) { return 0; }

/* Substitute just the card interaction. Pack and seal inside the modal,
 * before its cleanup, and prove the four stores have work to undo. */
s32 Card_screen_step(s32 mode) {
    assert(mode == 1 && Game_work[0] == 6 && !Game_work[0x81]);
    ++visits;
    if (packing) {
        u8 *image = Cd_sector_ring.bytes;
        Save_image_build();
        if (Game_work[0x50] == 5) {
            assert(((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node == 1);
            assert(Stage_choice_words[0] == 0xFFFFFFFCu);
            assert(!Game_work[0x34] && Game_work[0x66] == 15);
        }
        memcpy(point, image, sizeof point);
        pc_hook_save_pack(image);
        assert(!memcmp(point, image, 0x1C0));
        assert(!memcmp(point+0x1CA, image+0x1CA, sizeof point-0x1CA));
        Save_image_seal();
        memcpy(slot, image, sizeof slot);
    }
    return 1;
}

static void downtown(void) {
    IdxRecord *idx = MEMMAP_PTR(STAGE_IDX);
    StgNode *node = MEMMAP_PTR(STAGE_STG);
    node->key = Stage_downtown_reset_tag[0] = Stage_downtown_count_tag[0] = 0x12340000;
    node->sub[0] = PS1_A(&node->d0);
    node->d0 = 0;
    memset(idx, 0, 17 * sizeof *idx);
    for (int i = 1; i <= 15; i++)
        idx[i].node = PS1_A(node);
    Stage_choice_group_by_stage[5] = 0;
    Stage_choice_words[0] = 4;
    memset(Game_work + 0x28, 27, 16);
    Game_work[0x66] = 9;
    Game_work[0x67] = 11;
    u8 choices[0xE00], totals[16], counts[2];
    memcpy(choices, Stage_choice_words, sizeof choices);
    memcpy(totals, Game_work + 0x28, sizeof totals);
    memcpy(counts, Game_work + 0x66, sizeof counts);
    int prior = visits;
    packing = 1;
    assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 1);
    packing = 0;
    assert(idx[0].node == 0);
    assert(!memcmp(choices, Stage_choice_words, sizeof choices));
    assert(!memcmp(totals, Game_work + 0x28, sizeof totals));
    assert(!memcmp(counts, Game_work + 0x66, sizeof counts));
}

int main(int argc, char **argv) {
    synthetic_menu();
    int count = argc == 1 ? 6 : !strcmp(argv[1], "off") ? 7 : 8;
    if (count == 8)
        pc_option_set(PC_OPT_SAVE_ANYWHERE, 1);
    pc_option_start();
    Player_work[8] = 1;
    enter(4, 0);
    for (int i = 0; i < count; ++i) {
        /* Compare the original commands in order. Exercise the inserted
         * command separately so it cannot change the starting state. */
        if (count == 7 && i == 5) continue;
        assert(choose(count, i, 0x4000, 0) == (i < 5 ? i+2 : count > 6 && i == count-2 ? 1 : 8));
        assert(pc_quit_requested() == (count > 6 && i == count-2));
        assert(visits == (count == 8 && i >= 5));
        assert(!Game_work[0x81]);
    }
    assert(choose(count, 0, 0x1000, 0) == 8);
    assert(choose(count, 0, 8, 0) == 8);
    assert(choose(count, 0, 1, 0) == 7);
    if (count == 7) {
        assert(choose(7, 5, 0x4000, 0) == 1 && pc_quit_requested());
        assert(!pc_quit_requested());
    }
    if (count == 8) {
        int prior = visits;
        for (interrupt = 1; interrupt <= 6; ++interrupt) {
            PL_WORK *pl = (PL_WORK *)Player_work;
            assert(choose(8, 5, 0x4000, 0) == 8 && !Game_work[0x81]);
            D_800C4C48 = Fade_timer[0] = D_80098A58 = 0;
            pl->life = pl->fBD = 0;
            pl->kind = 1;
            pc_hook_save_modal();
            assert(!Game_work[0x81] && visits == prior);
        }
        interrupt = 0;
        /* A pending Downtown or City Hall setup must not block the market. */
        Game_work[0x64] = Game_work[0x65] = 1;
        roundtrip(4, 0, -3584, -1, 3072, 2048);
        roundtrip(0xE, 0, -3179, -385, 2816, 0);
        /* Stage zero is a real entrance in the opening ruin. */
        roundtrip(0, 1, -99, 25, 456, 987);
        /* Woods before the trigger, at boss death and after the exit cue. */
        enter(0xA, 0);
        prior = visits;
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 1);
        Sce_flag[0x26 / 8] |= 1 << (0x26 % 8);
        Sce_flag[0x604 / 8] |= 1 << (0x604 % 8);
        assert(choose(8, 5, 0x4000, 1) == 1 && visits == prior + 1);
        Sce_flag[0x10 / 8] |= 1 << (0x10 % 8);
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 2);
        Sce_flag[0x26 / 8] &= ~(1 << (0x26 % 8));
        Sce_flag[0x604 / 8] &= ~(1 << (0x604 % 8));
        Sce_flag[0x10 / 8] &= ~(1 << (0x10 % 8));
        /* Uptown before scene 0x41, during the lock and after victory. */
        enter(0x19, 0);
        prior = visits;
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 1);
        Sce_flag[0x34 / 8] |= 1 << (0x34 % 8);
        assert(choose(8, 5, 0x4000, 1) == 1 && visits == prior + 1);
        enter(0x19, 3);
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 2);
        enter(0x19, 0);
        Sce_flag[0x52 / 8] |= 1 << (0x52 % 8);
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 3);
        Sce_flag[0x34 / 8] &= ~(1 << (0x34 % 8));
        Sce_flag[0x52 / 8] &= ~(1 << (0x52 % 8));
        /* The City Hall raid, stage 6 area 2: flag 626 when its last phase
         * starts, flag 640 when the last machine is down. */
        enter(6, 2);
        prior = visits;
        flag(0x622, 1);
        flag(0x625, 1);
        place("last phase not begun");
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 1);
        flag(0x626, 1);
        place("last machine falling");
        assert(choose(8, 5, 0x4000, 1) == 1 && visits == prior + 1);
        enter(6, 4);
        place("another City Hall area");
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 2);
        enter(0xE, 2);
        place("area 2 of another stage");
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 3);
        enter(6, 2);
        flag(0x640, 1);
        place("raid won");
        assert(choose(8, 5, 0x4000, 0) == 8 && visits == prior + 4);
        flag(0x622, 0);
        flag(0x625, 0);
        flag(0x626, 0);
        flag(0x640, 0);
        /* Every stage, in an area no fight closes: the flights, the epilogue, the takeoff's forest and the ending have no Save. So of the stages
         * whose name in the lists is a stand-in, only 0 can be saved in; 1 and 7, where START never opens, are not in the rule. */
        for (int stage = 0; stage < 31; stage++) {
            int none = stage == 2 || (stage >= 0x15 && stage <= 0x18) || stage == 0x1B || stage == 0x1E;
            char name[40];
            sprintf(name, "stage %02X %s Save", stage, none ? "without" : "with");
            enter(stage, 3);
            place(name);
            assert(choose(8, 0, 0x1000, none) == 8 && !Game_work[0x81]);
        }
        enter(0x1A, 15);
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        assert(choose(8, 5, 0x1000, 1) == 8 && !Game_work[0x81]);
        enter(5, 0);
        Hud_rows_taken = 1;
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        Hud_rows_taken = 0;
        Game_work[0x64] = 1;
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        assert(choose(8, 6, 0x4000, 1) == 1 && pc_quit_requested());
        Game_work[0x64] = 0;
        downtown();
        /* The Downtown attack, stage 5 area 1: flag 9 when its opening scene
         * is over, flag 59 when it is won. */
        enter(5, 1);
        place("attack not begun");
        assert(choose(8, 0, 0x1000, 0) == 8);
        flag(9, 1);
        place("attack under way");
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        flag(0x59, 1);
        place("attack won");
        roundtrip(5, 1, 1024, -1, 7136, 2048);
        flag(9, 0);
        flag(0x59, 0);
        enter(6, 0);
        Game_work[0x65] = 1;
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        Game_work[0x65] = 0;
        Stage_request->mode = 1;
        assert(choose(8, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
    }
    return 0;
}
