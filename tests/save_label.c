/* The game's own slot screens (Save_slots_init, Card_load_slots, Card_slot_save_load) over made-up save files: tests/test_save_label.py. */
#include "common.h"
#include "cardwork.h"
#include "cdring.h"
#include "ps1ptr.h"
#include "../src/pc/features/start_menu_save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 ps1ram[], Save_location_labels[][13], Save_slot_no_space_label[], Save_slot_read_error_label[], Save_slot_records[], Save_selected_slot;
extern u32 Save_slot_label_buffers[], Save_slot_time_buffers[], Save_file_names[];
extern s32 D_80098A58[];
void Save_header_build(u8 *buf, u8 *title);
void Save_slots_init(void);
s32 Card_load_slots(ScreenWork *w);
s32 Card_slot_save_load(ScreenWork *w);

enum { RUNS = 600, ROWS = 31, RAM = 0x200000 };
enum { MISSING, NO_ROOM, UNREADABLE, HEADERLESS, USED };
/* By hand from the font's order (A at 0x15, a at 0x30, one glyph between n and o, blank 0x4F, exclamation mark 0x0D). */
static const u8 empty[13] = {0x22, 0x3F, 0x4F, 0x33, 0x30, 0x44, 0x30, 0x0D, 0x4F, 0x4F, 0x4F, 0x4F, 0x4F};
static const u8 tower[13] = {0x23, 0x32, 0x34, 0x30, 0x3D, 0x4F, 0x28, 0x3F, 0x47, 0x34, 0x42, 0x4F, 0x4F};
static u8 files[5][0x1F00], before[5][0x1F00], live[0x1F00];
static int kind[5], installed;
static u32 listed[2][USED + 1], asked[2][USED + 1], written[2]; /* how often each was looked at: [0] in the ruin or without a stage, [1] elsewhere */
static u32 rng;

static u32 rnd(u32 n) {
    rng = rng * 1103515245u + 12345u;
    return (rng >> 16) % n;
}

static void need(int ok, const char *what, u32 run) {
    if (ok) return;
    fprintf(stderr, "save label: %s, run %u\n", what, run);
    abort();
}

void Moji_work_stop_all(void) {}
void Moji_start_slot_message(s32 slot, u32 text, s32 mode) {}
void Sound_queue_command(u16 id, int a, int b) {}
void pc_hook_timer_file(int busy) {}
s32 Card_probe(s32 slot) { return 1; }
s32 Save_image_check(void) { return 0; }
void Save_image_seal(void) {}
void Save_image_build(void) { memcpy(Cd_sector_ring.bytes, live, sizeof live); }
s32 Card_file_read(s32 slot, const char *name, void *buf, s32 n) {
    int i = name[0] - '0';
    if (kind[i] == MISSING) return -1;
    if (kind[i] == NO_ROOM) return 2;
    if (kind[i] == UNREADABLE) return 3;
    memcpy(buf, files[i], n);
    return 0;
}
s32 Card_file_write(s32 slot, const char *name, void *buf, s32 n) {
    memcpy(files[name[0] - '0'], buf, n);
    return 0;
}

static void image(u8 *out, int stage) {
    for (int i = 0; i < 0x1F00; i++) out[i] = rnd(256);
    Save_header_build(out, ps1ram + 0x20000);
    out[0x100] = stage;
}

/* What a slot must say, from what was put on the card. */
static const u8 *said(int i, int stage) {
    if (kind[i] == NO_ROOM) return Save_slot_no_space_label;
    if (kind[i] == UNREADABLE) return Save_slot_read_error_label;
    if (kind[i] == MISSING || kind[i] == HEADERLESS) return empty;
    return stage ? Save_location_labels[stage] : installed ? tower : empty;
}

static u8 *label(int i) { return PS1_P(u8, Save_slot_label_buffers[i]); }

/* The whole memory but the label buffers: the hook changes what is drawn and nothing else. */
static u32 rest(void) {
    u32 hash = 2166136261u, from = Save_slot_label_buffers[0] & (RAM - 1);
    for (u32 i = 0; i < RAM; i++)
        if (i - from >= 6 * 0x20 || (i - from) % 0x20 >= 13) hash = (hash ^ ps1ram[i]) * 16777619u;
    return hash;
}

static u32 one(u32 run) {
    ScreenWork w = {0};
    int stages[5], mine;

    rng = run * 7919 + 1;
    memset(ps1ram, 0, RAM);
    for (int r = 0; r < ROWS; r++)
        for (int j = 0; j < 13; j++) Save_location_labels[r][j] = r ? 0x60 + (r * 13 + j) % 150 : empty[j];
    memset(Save_slot_no_space_label, 0x11, 13);
    memset(Save_slot_read_error_label, 0x12, 13);
    for (int i = 0; i < 6; i++) {
        Save_slot_label_buffers[i] = 0x80010008 + 0x20 * i;
        Save_slot_time_buffers[i] = 0x80011000 + 0x20 * i;
        if (i == 5) break;
        Save_file_names[i] = 0x80012000 + 16 * i;
        ps1ram[0x12000 + 16 * i] = '0' + i;
        kind[i] = rnd(3) ? USED : (int)rnd(USED);
        stages[i] = rnd(3) ? (int)rnd(ROWS) : 0;
        image(files[i], stages[i]);
        if (kind[i] == HEADERLESS) memset(files[i], 0, 0x1F00);
    }
    memcpy(before, files, sizeof files);
    w.state = 1 + rnd(2);

    Save_slots_init();
    for (int i = 0; i < 5; i++) need(!memcmp(label(i), empty, 13), "a slot not read yet", run);
    w.step = 1;
    w.timer = 1;
    if (!Card_load_slots(&w) || w.sub) return rest(); /* no slot to show: five without room, or nothing to load */
    for (int i = 0; i < 5; i++) {
        need(!memcmp(label(i), said(i, stages[i]), 13), kind[i] == USED ? "a used slot in the list" : "an empty slot in the list", run);
        listed[kind[i] == USED && stages[i]][kind[i]]++;
        if (kind[i] == USED) need(!memcmp(Save_slot_records + 0x180 * i, files[i], 0x109), "the record of a slot", run);
    }

    /* the question about one of them */
    Save_selected_slot = mine = rnd(5);
    w.step = 1;
    D_80098A58[0] = 0x20000000 | mine;
    Card_slot_save_load(&w);
    if (w.step != 2) return rest(); /* the original's refusals */
    if (kind[mine] != NO_ROOM) /* its record is a blank one of stage 0: the list's "no room" is not repeated */
        need(!memcmp(label(5), said(mine, stages[mine]), 13), kind[mine] == USED ? "a used slot in the question" : "an empty slot in the question", run);
    else
        need(!memcmp(label(5), empty, 13), "a slot without room in the question", run);
    asked[kind[mine] == USED && stages[mine]][kind[mine]]++;
    if (w.state == 1) {
        int stage = rnd(2) ? (int)rnd(ROWS) : 0;
        image(live, stage);
        w.step = 3;
        w.timer = 1;
        Card_slot_save_load(&w);
        need(w.step == 4, "the write", run);
        kind[mine] = USED;
        need(!memcmp(label(5), said(mine, stage), 13), "the slot just written", run);
        need(!memcmp(files[mine], live, 0x1F00), "the file just written", run);
        memcpy(before[mine], live, 0x1F00);
        written[!!stage]++;
    }
    need(!memcmp(before, files, sizeof files), "a file on the card", run);
    return rest();
}

int main(void) {
    static u32 twin[RUNS];
    for (u32 i = 0; i < RUNS; i++) twin[i] = one(i);
    pc_save_label_install();
    installed = 1;
    for (u32 i = 0; i < RUNS; i++) need(one(i) == twin[i], "memory beside the labels", i);
    for (int k = MISSING; k <= USED; k++) need(listed[0][k] && (k == UNREADABLE || asked[0][k]), "a kind of slot never looked at", k);
    need(listed[1][USED] && asked[1][USED] && written[0] && written[1] && !asked[0][UNREADABLE], "a used slot never looked at", 0);
    printf("save label: %d random cards\n", RUNS);
    return 0;
}
