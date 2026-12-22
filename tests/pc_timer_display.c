/* Synthetic card and message windows, real timer, card lookup and overlay. */
#include "features/timer_display.h"
#include "features/play_timer.h"
#include "features/options/option_table.h"
#include "card/pc_card.h"
#include "cardwork.h"
#include "mojislot.h"
#include <assert.h>
#include <string.h>

ScreenWork Card_screen_work;
MojiSlot Moji_work[5];
u8 Card_selected_port, Save_slot_records[5 * 0x180], Game_work[1];

static int enabled;
static CardModel cards;
static uint64_t now;
static uint64_t clock_ms(void) { return now; }
CardModel *pc_card_model(void) { return &cards; }
int pc_option(PcOptionId id) {
    assert(id == PC_OPT_PLAY_TIMER);
    return enabled;
}

static void expect(const char *text) {
    static PcOverlayFont font = {.version = 1};
    PcOverlay layer;
    memset(font.advance, 8, sizeof(font.advance));
    pc_overlay_clear(&layer, &font);
    pc_timer_display(&layer);
    if (!text) {
        assert(!layer.count);
        return;
    }
    assert(layer.count == 2 && layer.item[0].look.kind == PC_OVERLAY_WINDOW);
    assert(layer.item[1].look.kind == PC_OVERLAY_TEXT);
    assert(!strcmp(layer.item[1].look.text, text));
    PcOverlayRect picture = {0, 0, 320, 240}, box, ink;
    pc_overlay_item_rect(layer.item, &picture, &box);
    pc_overlay_item_rect(layer.item + 1, &picture, &ink);
    assert(box.x >= 0 && box.x + box.w <= 320 && box.y + box.h <= 240);
    if (pc_timer_playing() && !pc_timer_finished() && Game_work[0] != 4)
        assert(box.x >= 52 && box.x + box.w <= 268);
    assert(ink.x >= box.x && ink.x + ink.w <= box.x + box.w);
    assert(ink.y >= box.y && ink.y + ink.h <= box.y + box.h);
}

int main(void) {
    static u8 img[MCD_SIZE], before[MCD_SIZE];
    uint32_t first, second;
    pc_timer_init(clock_ms);
    enabled = 1;
    pc_hook_timer_start(0x80);
    expect(NULL);
    pc_hook_timer_start(0);
    enabled = 0;
    now = 1000;
    expect(NULL);
    enabled = 1;
    expect("00:00:01");
    Game_work[0] = 4;
    Moji_work[0].flags = 0x80000000;
    now += 2000;
    pc_hook_timer_loading(1);
    now += 3000;
    expect("00:00:03");
    pc_hook_timer_loading(0);
    now += 1000;
    expect("00:00:04");
    Game_work[0] = 3;
    expect(NULL);
    Moji_work[0].flags = 0;
    pc_hook_timer_quit();

    mcd_format(img);
    assert(mcd_create(img, "BASLUS-00603-DASH03", 1, &first) == MCD_OK);
    assert(mcd_create(img, "BASLUS-00603-DASH00", 1, &second) == MCD_OK);
    u8 *save = img + first * MCD_BLOCK;
    save[0x180] = 90;
    save[0x181] = save[0x182] = save[0x183] = 0;
    card20_seal(save, (Card20Extra){0, 360061000});
    card20_seal(img + second * MCD_BLOCK, (Card20Extra){CARD20_IMPORTED, 61000});
    memcpy(before, img, sizeof(img));
    cards.slot[1].img = img;
    Card_screen_work = (ScreenWork){.active = 1, .state = 2, .sub = 5, .step = 1};
    Moji_work[2].flags = 0x81000800;
    expect(NULL);
    Card_selected_port = 1;
    expect("Play time 00:01:01 (imported)");
    pc_hook_timer_start(0);
    expect("Play time 00:01:01 (imported)");
    pc_hook_timer_quit();
    Card_screen_work.state = 1;
    Moji_work[2].b71 = 3;
    expect("Play time 100:01:01");
    assert(!memcmp(before, img, sizeof(img)));
    save[1] ^= 1;
    expect("Play time 00:00:03 (imported)");
    Save_slot_records[3 * 0x180 + 0x109] = 3;
    expect(NULL);
    Moji_work[2].b71 = 2;
    expect(NULL);
    Moji_work[2].b71 = 5;
    expect(NULL);
    Moji_work[2].b71 = 0;
    Card_screen_work.step = 2;
    expect(NULL);
    Card_screen_work.active = 0;
    pc_timer_stage(save, save);
    pc_hook_timer_start(1);
    now += 2000;
    pc_hook_clear_time_screen();
    now += 5000;
    expect("Real time 00:00:05 (imported)");
    enabled = 0;
    expect(NULL);
    enabled = 1;
    pc_hook_timer_quit();
    expect(NULL);
    return 0;
}
