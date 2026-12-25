#include "frame_rate.h"

#include "between.h"
#include "gamedb.h"
#include "gpu_select.h"
#include "keys.h"
#include "runtime.h"
#include "show.h"
#include "../aim/crosshair.h"
#include "../options/option_table.h"
#include "../../cd/sha1.h"
#include "../../gpu/vk/framelist.h"
#include "../../runtime/hooks.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

extern u32 D_80098934[];
extern u8 Frame_skip_put_env;

typedef struct {
    bool visible;
    PcOverlayPlace centre;
} Sight;

static struct {
    PcShow show;
    PcShowPicture picture;
    Sight sight[2];     /* of the pass before the one walked last, and of that one */
    FILE *log;
    unsigned vblank;
    bool playing;       /* between.c records and draws */
    bool refused;       /* it could not start; not tried again before the option was off */
    bool no_window;     /* the window cannot show an in-between picture */
} g;

enum { CHANGES = 64 };
static struct {
    unsigned pass;
    int value;
} change[CHANGES];
static unsigned changes, changed;

static const char *greyed(int value) {
    if (value == 0) return NULL;
    if (g.no_window) return "This window cannot show it";
    return gpu_select_between_room() ? NULL : "Too little graphics memory. Lower the resolution.";
}

bool pc_frame_rate_60(void) {
    return pc_option(PC_OPT_FRAME_RATE) == 1 && gpu_select_mode() == GPU_SELECT_VULKAN;
}

void pc_frame_rate_log(FILE *log) {
    g.log = log;
}

void pc_frame_rate_close(void) {
    FILE *log = g.log;

    if (log == NULL) return;
    g.log = NULL;
    bool bad = fprintf(log, "end\n") < 0 || ferror(log) != 0;
    if (fclose(log) != 0 || bad) {
        fprintf(stderr, "pc_game: --pace-log: the log could not be written whole\n");
        _exit(1);
    }
}

bool pc_frame_rate_add_change(const char *text) {
    char *end;
    unsigned long pass = strtoul(text, &end, 10);

    if (text[0] < '0' || text[0] > '9' || pass > 0x7FFFFFFFul || (strcmp(end, ":30") != 0 && strcmp(end, ":60") != 0) ||
        changes == CHANGES || (changes != 0 && pass <= change[changes - 1].pass)) return false;
    change[changes].pass = (unsigned)pass;
    change[changes++].value = strcmp(end, ":60") == 0;
    return true;
}

bool pc_frame_rate_changes(void) {
    return changes != 0;
}

void pc_frame_rate_window(bool on_vulkan) {
    g.no_window = !on_vulkan;
}

static u32 seeds(void) {
    u32 start = framelist_info(0)->flip;

    return pc_show_flip(&g.show, start & 1023u, start >> 10 & 511u);
}

static bool replay(void *user, double t) {
    (void)user;
    return pc_between_replay(t);
}

static bool ready(void *user, unsigned step) {
    (void)user;
    return g.playing && gpu_select_between_step(step);
}

static const PcShowDraw draw = {replay, ready, NULL};

/* also while the last picture was ahead of the game's own display: switched off, the way back is still this file's */
static bool busy(void) {
    return g.playing || g.log != NULL || g.show.lead;
}

static void walked(int drawn) {
    unsigned interval = (unsigned)g.show.pace.elapsed;
    struct timespec from = {0, 0}, to = {0, 0};

    if (!busy() || !g.show.waiting) return;
    /* without the lists nobody hears the flip */
    if (!g.playing) {
        g.show.flipped = Frame_skip_put_env == 0;
    }
    if (g.log != NULL) clock_gettime(CLOCK_MONOTONIC, &from);
    PcInterpReason reason = pc_show_walk(&g.show, drawn != 0, &draw);
    g.sight[0] = g.sight[1];
    g.sight[1].visible = pc_crosshair_place(g.show.y / 256, &g.sight[1].centre) != 0;
    if (g.log != NULL) {
        clock_gettime(CLOCK_MONOTONIC, &to);
        fprintf(g.log, "walk=%u after=%u flipped=%d interval=%u reason=%s copies=%u on=%d ns=%lld\n", g.show.pass, g.vblank,
                g.show.flipped, interval, pc_interp_reason(reason), reason == PC_INTERP_OK ? g.show.seeds : 0, g.playing,
                (long long)(to.tv_sec - from.tv_sec) * 1000000000 + (to.tv_nsec - from.tv_nsec));
    }
}

void pc_frame_rate_install(void) {
    pc_interp_owners_keep();
    pc_option_set_check(PC_OPT_FRAME_RATE, greyed);
    pc_hooks_set_walked(walked);
}

void pc_frame_rate_pass(unsigned pass, unsigned vblanks) {
    while (changed < changes && change[changed].pass <= pass) pc_option_set(PC_OPT_FRAME_RATE, change[changed++].value);

    bool want = pc_frame_rate_60();

    if (!want) g.refused = false;
    if (want != g.playing && !g.refused) {
        if (want) {
            g.playing = pc_between_play(true);
            g.refused = !g.playing;
            if (g.refused) fprintf(stderr, "pc_game: 60 FPS cannot start; the game goes on at 30\n");
        } else {
            g.playing = false;
            (void)pc_between_play(false);
        }
        gpu_select_between_ahead(g.playing ? seeds : NULL);
        /* the picture shown last is kept in mind: the first ones at the new rate must not go back behind it */
    }
    if (!busy()) {
        memset(&g.show, 0, sizeof(g.show));     /* nothing of this pass will be asked for */
        return;
    }
    if (g.playing) pc_between_pass(vblanks, true);
    const GameDB *db = PS1_P(GameDB, D_80098934[0]);
    PcShowArea place = {(unsigned)db->draw.clip.x, (unsigned)db->draw.clip.y,
                        db->draw.clip.w == 320 && db->draw.clip.h == 240 && !db->disp.isrgb24};
    pc_show_top(&g.show, pass, place, pc_between_verdict(), g.playing);
}

void pc_frame_rate_missed(unsigned vblank) {
    g.vblank = vblank;
    pc_show_missed(&g.show);
    g.picture.frame.picture = PC_PACE_DISPLAY;
    if (g.log != NULL) fprintf(g.log, "clock=%u nothing\n", vblank);
}

/* Where the game's next flip will point the display, from the record it will be given. */
static PcShowArea next_display(void) {
    if (D_80098934[0] == 0 || Frame_skip_put_env != 0) return (PcShowArea){0, 0, false};
    const DISPENV *e = &PS1_P(GameDB, D_80098934[0])->disp;
    return (PcShowArea){(unsigned)e->disp.x, (unsigned)e->disp.y, e->disp.w == 320 && e->disp.h == 240 && !e->isrgb24};
}

unsigned pc_frame_rate_present(unsigned vblank, PcDisplayArea *area, int covered) {
    PcShowArea display = {area->x, area->y, area->w == 320 && area->h == 240 && !area->depth24 && !area->blank && !covered};

    g.vblank = vblank;
    if (!busy()) {
        g.picture.frame.picture = PC_PACE_DISPLAY;
        return 0;
    }
    pc_show_present(&g.show, display, next_display(), &draw, &g.picture);
    area->x = (u16)g.picture.x;
    area->y = (u16)g.picture.y;
    return g.picture.step;
}

void pc_frame_rate_shown(unsigned step, const unsigned char *rgba, unsigned w, unsigned h) {
    char line[160], hash[41] = "-";
    const PcShowPicture *p = &g.picture;

    if (g.log == NULL) return;
    if (rgba != NULL) pc_sha1_hex_of(rgba, (size_t)w * h * 4, hash);
    int n = pc_pace_log(line, sizeof(line), &p->frame);
    if (n > 0 && line[n - 1] == '\n') line[n - 1] = '\0';
    fprintf(g.log, "clock=%u %s on=%d", g.vblank, line, g.playing);
    if (p->known) fprintf(g.log, " from=%u to=%u", p->from, p->to);
    else fputs(" from=- to=-", g.log);
    /* what the window says it took: another step than the one chosen is a fault the reader of the log must see */
    fprintf(g.log, " step=%u took=%u instead=%s window=%s\n", p->step, step, p->instead != NULL ? p->instead : "-", hash);
}

int pc_frame_rate_sight(PcOverlay *out) {
    const PcShowPicture *p = &g.picture;
    const Sight *a = &g.sight[0], *b = &g.sight[1];

    if (p->frame.picture == PC_PACE_DISPLAY || p->to != g.show.pace.pass) return 0;
    pc_overlay_clear(out, NULL);
    if (p->frame.picture != PC_PACE_BLEND) {
        if (b->visible) pc_crosshair_mark(out, b->centre);
    } else if (a->visible && b->visible) {
        PcOverlayPlace at = b->centre;
        float t = (float)p->frame.step / (float)p->frame.count;

        at.x = a->centre.x + (b->centre.x - a->centre.x) * t;
        at.y = a->centre.y + (b->centre.y - a->centre.y) * t;
        pc_crosshair_mark(out, at);
    }
    return 1;
}
