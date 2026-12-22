#include "../src/pc/features/options/option_table.h"
#include "cdring.h"
#include "plwork.h"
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
void Stage_idx_save_choices(void) {}
void Save_encode_title_glyphs(void) {}
void Save_header_build(u8 *p, u8 *title) {}
void Memory_copy_blocks16(void *s, void *d, int n) { memcpy(d, s, 16*n); }
void Memory_copy_blocks32(void *s, void *d, int n) { memcpy(d, s, 32*n); }
int psyq_rand(void) { return 77; }
u32 pc_rand_state(void) { return 0; }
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
        help[29] = 0x8A;
    }
}

static void trace(u32 step) {
    fwrite(&step, sizeof(step), 1, stdout);
    fwrite(Game_work, 0x210, 1, stdout);
    fwrite(Moji_work, sizeof(MojiSlot), 5, stdout);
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
    int extra = count == 6 ? 0 : blocked ? 13 : 9;
    if (extra) {
        assert((u32)s->w44 == PC_START_TEXT && m[16] == 0x61 && m[100] == 0x46);
        assert(m[98+extra+2] == 0x50 && m[109+extra] == 1);
        if (blocked)
            assert(m[102] == 0xB0 && m[103] == 0x40 && m[108] == 0xB0 && m[109] == 0x80);
        assert(m[blocked ? 104 : 102] == 0x27 && m[blocked ? 106 : 104] == 0x46);
        s->draw = s->w48 + 14;
        s->b73 = 0;
        s->pad.w = 0;
        s->pad.h.hBA = 0x10;
        Moji_draw_96_choice_cursor(s);
        assert(s->b71 == 6);
    }
    s->flags = 0x1008000;
    s->b71 = cursor;
    s->b72 = count;
    s->draw = s->w48 + 107 + extra;
    Moji_draw_D6_text_request(s);
    u8 *help = PS1_P(u8, Moji_work[2].w48);
    if (extra && cursor == 5)
        assert(help[17] >= 0x15 && help[17] <= 0x2F);
    else
        assert(help[17] == (cursor == 6 ? 6 : cursor+1));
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
    pc_hook_save_request();
    trace(step);
    return step;
}

static void enter(int stage, int area) {
    Game_work[0x50] = stage;
    Game_work[0x51] = area;
    Stg_req spawn = {.dst = {-99, 25, 456, 0}, .ang = 987};
    pc_hook_save_spawn(&spawn);
}

static void roundtrip(int stage, int area) {
    enter(stage, area);
    Game_zenny[0] = 12123 + stage;
    Sce_flag[33] = 17;
    Player_work[0x4F4] = 9;
    Player_work[0x14] = 18;
    Player_work[0x56] = 37;
    assert(choose(7, 5, 0x4000, 0) == 8 && Game_work[0x81] == 2);
    Game_work[0x81] = 0;
    Save_image_build();
    u8 point[0x1F00], slot[0x1F00];
    u8 *image = Cd_sector_ring.bytes;
    memcpy(point, image, sizeof point);
    pc_hook_save_pack(image);
    assert(!memcmp(point, image, 0x1C0));
    assert(!memcmp(point+0x1CA, image+0x1CA, sizeof point-0x1CA));
    Save_image_seal();
    memcpy(slot, image, sizeof slot);
    pc_hook_save_end();
    memset(image, 0, sizeof slot);
    memset(Game_work, 0, 0x210);
    memcpy(image, slot, sizeof slot);
    assert(!Save_image_check());
    Game_restore_saved_work();
    assert(Game_zenny[0] == 12123+stage && image[0x380+33] == 17 && image[0x22C] == 9);
    assert(Stage_request->b16 == stage && Stage_request->b17 == area);
    assert(Stage_request->dst[0] == -99 && Stage_request->dst[1] == 25 &&
           Stage_request->dst[2] == 456 && Stage_request->ang == 987);
    memcpy(image, point, sizeof point);
    pc_hook_save_pack(image);
    assert(!memcmp(point, image, sizeof point));
    Game_restore_saved_work();
    assert(Stage_request->dst[0] == 18 && Stage_request->ang == 37);
}

int main(int argc, char **argv) {
    synthetic_menu();
    int count = argc == 1 ? 6 : 7;
    if (count == 7)
        pc_option_set(PC_OPT_SAVE_ANYWHERE, 1);
    pc_option_start();
    Player_work[8] = 1;
    enter(4, 0);
    for (int i = 0; i < count; ++i) {
        assert(choose(count, i, 0x4000, 0) == (i < 5 ? i+2 : 8));
        assert(Game_work[0x81] == (count == 7 && i == 5 ? 2 : 0));
        pc_hook_save_end();
        Game_work[0x81] = 0;
    }
    assert(choose(count, 0, 0x1000, 0) == 8);
    assert(choose(count, 0, 8, 0) == 8);
    assert(choose(count, 0, 1, 0) == 7);
    if (count == 7) {
        for (interrupt = 1; interrupt <= 6; ++interrupt) {
            PL_WORK *pl = (PL_WORK *)Player_work;
            assert(choose(7, 5, 0x4000, 0) == 8 && !Game_work[0x81]);
            D_800C4C48 = Fade_timer[0] = D_80098A58 = 0;
            pl->life = pl->fBD = 0;
            pl->kind = 1;
            pc_hook_save_request();
            assert(!Game_work[0x81]);
        }
        interrupt = 0;
        /* A pending Downtown or City Hall setup must not block the market. */
        Game_work[0x64] = Game_work[0x65] = 1;
        roundtrip(4, 0);
        roundtrip(0xE, 1);
        enter(0x1A, 15);
        assert(choose(7, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        assert(choose(7, 5, 0x1000, 1) == 8 && !Game_work[0x81]);
        enter(5, 0);
        Hud_rows_taken = 1;
        assert(choose(7, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        Hud_rows_taken = 0;
        Game_work[0x64] = 1;
        assert(choose(7, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        Game_work[0x64] = 0;
        enter(6, 0);
        Game_work[0x65] = 1;
        assert(choose(7, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
        Game_work[0x65] = 0;
        Stage_request->mode = 1;
        assert(choose(7, 5, 0x4000, 1) == 1 && !Game_work[0x81]);
    }
    return 0;
}
