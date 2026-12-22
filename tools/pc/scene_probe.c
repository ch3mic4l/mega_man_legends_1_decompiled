/* Linux replay instrument, linked only into scene_compare's private executable.
 * No file output, no changes to the release program. See scene_script.c,
 * cd_loader.c, pc_main.c (play predicate) and memcard_save.c (save layout). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
extern byte Stage_request[], D_800C4C48[], Game_work[], Player_work[], Pad_state_port1[], Cd_sector_ring[];
extern void __real_pc_hook_frame(void), __real_pc_hook_pads_update(void);
extern int __real_Scene_check_skip_request(void);
extern void pc_jev_state_text(char *, size_t), pc_ramhash_ram(unsigned *);
extern void Save_image_build(void);

static unsigned pass, target, stage, mode, area, taken, pressed;
static char arm;
static byte *const scene = D_800C4C48;
static int active, loaded, ended;

static unsigned hash(const byte *p, size_t n) {
    unsigned h = 2166136261u;
    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}

static void capture(void) {
    char text[32768];
    unsigned pages[512];
    pc_jev_state_text(text, sizeof text);
    pc_ramhash_ram(pages);
    printf("RESULT %u %u\n", taken, pressed);
    printf("end pass=%u %s playtime=%u zenny_check=%u request=%u", pass, text,
           hash(Game_work + 12, 4), hash(Game_work + 28, 4), hash(Stage_request, 0x1a));
    if (arm == 'p' || arm == 'u') {
        for (int i = 0; i < 512; i++) printf(" page%d=%u", i, pages[i]);
    }
    /* Terminal only. Zero stale ring padding before packing, exclude title,
     * seeds and play time. No execution resumes with a modified ring. */
    memset(Cd_sector_ring, 0, 0x1e00);
    Save_image_build();
    memset(Cd_sector_ring + 0x180, 0, 4);
    printf(" save=%u flags=%u items=%u\n", hash(Cd_sector_ring + 0x128, 0x1e00 - 0x128),
           hash(Cd_sector_ring + 0x380, 256), hash(Cd_sector_ring + 0x200, 0x180));
    fflush(stdout);
    _Exit(0);
}

void __wrap_pc_hook_frame(void) {
    static int prev = -1, last_stage = -1, choice;
    int now = scene[0] ? scene[1] : -1;
    int st = Game_work[0x50];
    if (++pass == 1 && getenv("SCENE_TRIAL")) {
        if (sscanf(getenv("SCENE_TRIAL"), "%c:%u:%u:%u", &arm, &target, &stage, &mode) != 4) _Exit(2);
    }
    if (now != prev || st != last_stage) {
        if (now >= 0) printf("\nVISIT %u %d %d\n", pass, st, now);
        choice = 0;
        prev = now;
        last_stage = st;
    }
    if (now >= 0 && !choice && st < 31) {
        char text[32768];
        pc_jev_state_text(text, sizeof text);
        if (!strstr(text, " ask=0 ")) {
            printf("\nCHOICE %u %d %d\n", pass, st, now);
            choice = 1;
        }
    }
    if (pass == target) {
        if (now != (int)mode || st != (int)stage) _Exit(3);
        active = 1;
        area = Game_work[0x51];
    }
    if (active && choice) {
        puts("CHOICE STOP");
        fflush(stdout);
        _Exit(4);
    }
    if (active && now != (int)mode) {
        active = 0;
        ended = 1;
    }
    if (ended || active) {
        if (st != (int)stage || Game_work[0x51] != area || Game_work[0] != 3) loaded = 1;
        if (ended && now < 0 && Game_work[0] == 3 && Game_work[1] == 2 &&
            (Player_work[0] & Player_work[6] & 1) && st < 31) {
            printf("\nLOAD %d\n", loaded);
            capture();
        }
        if (pass - target > 18000) _Exit(5);
    }
    __real_pc_hook_frame();
}

void __wrap_pc_hook_pads_update(void) {
    __real_pc_hook_pads_update();
    if (active || ended) {
        unsigned buttons = active && arm == 'b' ? 0x5000 : 0;
        if (buttons) pressed++;
        Pad_state_port1[2] = (byte)~buttons;
        Pad_state_port1[3] = (byte)~(buttons >> 8);
    }
}

int __wrap_Scene_check_skip_request(void) {
    if (active && arm == 'a' && !taken && scene[0] && scene[1] == mode) {
        taken = pass;
        return 1;
    }
    return __real_Scene_check_skip_request();
}
