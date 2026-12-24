/* Linked into a copy of pc_game by tools/pc/skip_prompt_shots.py: a scripted pad in one scene, the game's window without a screen, and one line
 * for each picture: what the Skip prompt drew, and hashes of memory and picture. PROMPT_FAULT breaks the prompt on purpose. */
#include "common.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "ps1ptr.h"
#include "clock.h"
#include "video.h"
#include "frontend.h"
#include "pad_sdl.h"
#include "runtime.h"
#include "features/options/bindings.h"
#include "features/overlay/overlay.h"
#include "features/skip/skip.h"
#include "gpu_soft.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

void __real_pc_hook_frame(void);
extern MojiSlot Moji_work[];
extern u8 Game_work[], Player_work[], D_800C4C48[];
void Sce_flag_set(u32 flag);
PcFrontend *__real_pc_frontend_start(const PcFrontendOptions *, const char *, const PcOutName *, int, char *, size_t);
void __real_pc_video_set_overlay(PcVideo *, const PcOverlay *);
int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
void __real_pc_overlay_layer_set(PcOverlayLayer, PcOverlayLayerFn);
void __real_pc_skip_start(const PcSkipHost *);
PcDevice __real_pc_pad_sdl_device(SDL_GamepadType *);
bool __real_SDL_RenderPresent(SDL_Renderer *);

static const PcOverlay *whole, *prompt;
static PcOverlay kept;
static PcOverlayLayerFn layer;
static PcSkipHost host;
static FILE *trace;
static u32 pictures;                /* the lines handed to the trace */
static unsigned began;          /* the vblank the scene began at; 0 before */
static int waits;               /* the skip is to come on with the first walk (1) or with the scene (2) */
static const char *shot;

static const char *text(const char *key, const char *other) {
    const char *v = getenv(key);

    return v != NULL && *v != 0 ? v : other;
}

/* The letters as the GPU gets them, whatever drew them: every textured rectangle or polygon from the game's font page (960, 256), clipped, in the
 * video memory's columns and rows. Those of a frame buffer are forgotten when it is no longer on show, for it is drawn anew then. */
static struct { int x0, y0, x1, y1; } letters[4096];
static int letter_count, shown_x, shown_y;

static int coordinate(u32 word, int shift) { return (int)((word >> shift & 0x7FF) ^ 0x400) - 0x400; }

static void watch_gpu(int kind, const u32 *w, u32 count, void *user) {
    u32 op = w != NULL && count != 0 ? w[0] >> 24 : 0, page;
    GpuSoftEnv env;
    int x0 = 4096, y0 = 4096, x1 = -4096, y1 = -4096, i, n;

    (void)user;
    if (kind == GPU_SOFT_TAP_GP1 && op == 5) {
        int x = (int)(w[0] & 1023), y = (int)(w[0] >> 10 & 511);

        if (x == shown_x && y == shown_y) return;
        for (i = n = 0; i < letter_count; i++) {
            if (letters[i].x0 < shown_x || letters[i].x0 >= shown_x + 320 || letters[i].y0 < shown_y || letters[i].y0 >= shown_y + 240) {
                letters[n++] = letters[i];
            }
        }
        letter_count = n;
        shown_x = x;
        shown_y = y;
    }
    if (kind != GPU_SOFT_TAP_GP0_CMD || op < 0x20 || op > 0x7F || (op >= 0x40 && op < 0x60) || !(op & 4)) return;
    gpu_soft_env(&env);
    page = env.e[0];
    if (op >= 0x60) {
        int size = op >> 3 & 3;

        x0 = coordinate(w[1], 0);
        y0 = coordinate(w[1], 16);
        x1 = x0 + (size == 0 ? (int)(w[3] & 1023) : size == 1 ? 1 : 8 << (size - 2));
        y1 = y0 + (size == 0 ? (int)(w[3] >> 16 & 511) : size == 1 ? 1 : 8 << (size - 2));
    } else {
        int step = op & 0x10 ? 3 : 2;

        page = w[2 + step] >> 16;
        for (i = 0; i < (op & 8 ? 4 : 3); i++) {
            x0 = SDL_min(x0, coordinate(w[1 + i * step], 0));
            x1 = SDL_max(x1, coordinate(w[1 + i * step], 0));
            y0 = SDL_min(y0, coordinate(w[1 + i * step], 16));
            y1 = SDL_max(y1, coordinate(w[1 + i * step], 16));
        }
    }
    if ((page & 0x1F) != 0x1F) return;
    n = coordinate(env.e[4] << 5, 16);              /* E5: x in bits 0 to 10, y in 11 to 21 */
    i = coordinate(env.e[4], 0);
    x0 = SDL_max(x0 + i, (int)(env.e[2] & 1023));
    x1 = SDL_min(x1 + i, (int)(env.e[3] & 1023) + 1);
    y0 = SDL_max(y0 + n, (int)(env.e[2] >> 10 & 511));
    y1 = SDL_min(y1 + n, (int)(env.e[3] >> 10 & 511) + 1);
    if (x0 >= x1 || y0 >= y1) return;
    if (letter_count == (int)SDL_arraysize(letters)) abort();
    letters[letter_count].x0 = x0;
    letters[letter_count].y0 = y0;
    letters[letter_count].x1 = x1;
    letters[letter_count++].y1 = y1;
}

/* The rows of the picture on show that letters take, each stretch once */
static void letter_rows(FILE *f) {
    u8 row[241] = {0};
    int i, y;

    for (i = 0; i < letter_count; i++) {
        if (letters[i].x0 < shown_x || letters[i].x0 >= shown_x + 320) continue;
        for (y = SDL_max(letters[i].y0 - shown_y, 0); y < SDL_min(letters[i].y1 - shown_y, 240); y++) row[y] = 1;
    }
    for (y = 0; y < 240; y++) {
        if (!row[y]) continue;
        for (i = y; row[i]; i++) {}
        fprintf(f, " letters=%d,%d", y, i);
        y = i;
    }
}

static u32 hash(const void *data, size_t n) {
    const u8 *p = data;
    unsigned long long h = 14695981039346656037ull, word;

    for (; n >= 8; n -= 8, p += 8) {
        memcpy(&word, p, 8);
        h = (h ^ word) * 1099511628211ull;
        h ^= h >> 29;
    }
    while (n--) h = (h ^ *p++) * 1099511628211ull;
    return (u32)(h ^ h >> 32);
}

/* "30-34:8,60-150:4000": from one vblank of the scene to before another, the buttons held (hexadecimal) */
static u16 held(void) {
    const char *p = text("PROMPT_HOLD", "");
    unsigned t = pc_clock_vblanks() - began, from, to, mask;
    int n;
    u16 out = 0;

    for (; sscanf(p, "%u-%u:%x%n", &from, &to, &mask, &n) == 3; p += n + (p[n] == ',')) {
        if (t >= from && t < to) out |= (u16)mask;
    }
    return out;
}

int __wrap_pc_frontend_wanted(const PcFrontendOptions *o) { (void)o; return 1; }
int __wrap_pc_pad_sdl_init(void) { return 0; }
PcFrontend *__wrap_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *a, int count, char *err, size_t n) {
    static PcUserConfig config;
    PcFrontendOptions copy = *o;

    pc_user_config_init(&config);       /* the scaling mode is the option table's: --option graphics.scaling=... */
    copy.window = 1;
    copy.scale = atoi(text("PROMPT_SCALE", "1"));
    copy.fullscreen = atoi(text("PROMPT_FULL", "0"));
    copy.player_config = &config;
    return __real_pc_frontend_start(&copy, root, a, count, err, n);
}

PcDevice __wrap_pc_pad_sdl_device(SDL_GamepadType *type) {
    PcDevice device = __real_pc_pad_sdl_device(type);
    const char *want = text("PROMPT_DEVICE", "");

    *type = (SDL_GamepadType)atoi(text("PROMPT_PAD", "0"));
    return *want == 'p' ? PC_DEVICE_PAD : *want == 'k' ? PC_DEVICE_KEY : *want == 'm' ? PC_DEVICE_MOUSE : device;
}

static void start_skip(void) {
    printf("PROMPT the option is on\n");      /* skip_prompt_shots.py: a run without this line is no run with the option */
    __real_pc_skip_start(&host);
}

void __wrap_pc_skip_start(const PcSkipHost *h) {
    host = *h;
    waits = *text("PROMPT_FROM", "") == 'w' ? 1 : *text("PROMPT_FROM", "") == 's' ? 2 : 0;
    if (!waits) start_skip();
}

static const PcOverlay *watched(void) {
    static float before;
    const char *fault = text("PROMPT_FAULT", "");
    const PcOverlay *o = layer();

    prompt = o;
    if (strcmp(fault, "left") == 0) {               /* the prompt stays up when the scene is over */
        if (o != NULL) kept = *o;
        else if (kept.count != 0) prompt = &kept;
    } else if (strcmp(fault, "late") == 0) {        /* the ring is a picture behind */
        float now = pc_skip_state().progress;

        if (o != NULL && now > 0.0f) {
            kept = *o;
            kept.item[2].look.sweep = before;
            prompt = &kept;
        }
        before = now;
    } else if (strcmp(fault, "over") == 0 && o != NULL) {       /* it stands on the rows 180 to 200, whatever is there */
        float up = 40.0f / 240.0f - o->item[0].place.y;

        kept = *o;
        for (int i = 0; i < kept.count; i++) kept.item[i].place.y += up;
        prompt = &kept;
    }
    return prompt;
}
void __wrap_pc_overlay_layer_set(PcOverlayLayer slot, PcOverlayLayerFn fn) {
    if (slot == PC_OVERLAY_LAYER_SKIP) {
        layer = fn;
        fn = watched;
    }
    __real_pc_overlay_layer_set(slot, fn);
}

void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    whole = o;
    __real_pc_video_set_overlay(v, o);
}

bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot != NULL) {
        SDL_RendererLogicalPresentation mode;
        int w, h;
        char path[4096];

        SDL_GetRenderLogicalPresentation(r, &w, &h, &mode);
        SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        SDL_Surface *raw = SDL_RenderReadPixels(r, NULL);
        SDL_SetRenderLogicalPresentation(r, w, h, mode);
        SDL_Surface *rgb = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24) : NULL;
        snprintf(path, sizeof(path), "%s/%u-%s.ppm", text("PROMPT_SHOTS", "."), pc_clock_vblanks() - began, shot);
        FILE *f = rgb != NULL ? fopen(path, "wb") : NULL;
        if (f == NULL) abort();
        fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
        for (int y = 0; y < rgb->h; y++) fwrite((u8 *)rgb->pixels + y * rgb->pitch, 3, (size_t)rgb->w, f);
        fclose(f);
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(raw);
    }
    return __real_SDL_RenderPresent(r);
}

/* "45,100,150": the first picture at or after each of these vblanks of the scene is taken; pictures do not come at every vblank. */
static int due(u32 before, u32 t) {
    const char *p = text("PROMPT_SHOT_AT", "");
    unsigned at;
    int n;

    for (; sscanf(p, "%u%n", &at, &n) == 1; p += n + (p[n] == ',')) {
        if (before < at && t >= at) return 1;
    }
    return 0;
}

/* The widest name an input can have, in the game's pixels. */
static void widest(const PcOverlayFont *font) {
    char name[PC_OVERLAY_MAX_TEXT], most[PC_OVERLAY_MAX_TEXT] = "";
    float w, widest = 0.0f;
    int count = 0;

    for (int c = PC_BIND_KEYBOARD; c <= PC_BIND_MOUSE; c++) {
        for (int i = 1; i < (c == PC_BIND_MOUSE ? 33 : SDL_SCANCODE_COUNT); i++) {
            name[0] = 0;
            pc_bindings_input_text((PcBindColumn)c, i, name, sizeof(name));
            w = pc_overlay_text_width(font, 12.0f, name);
            count += name[0] != 0;
            if (w > widest) {
                widest = w;
                strcpy(most, name);
            }
        }
    }
    printf("WIDEST %d %.1f %s\n", count, (double)widest, most);
}

/* Says how many lines the trace has to have; a trace that could not be written whole (a full disk) ends the run as failed. */
static void trace_ends(void) {
    if (fflush(trace) != 0 || ferror(trace)) {
        fprintf(stderr, "PROMPT the trace could not be written\n");
        _Exit(1);
    }
    printf("PROMPT pictures %u\n", pictures);
}

int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 last;
    static int told;
    static u32 over;                /* the vblank of the first picture after the scene */
    u32 pass = pc_hooks_frames_completed(), t = pc_clock_vblanks() - began;
    PcSkipState state = pc_skip_state();
    int i, status = 0;

    if (trace == NULL) {
        trace = fopen(text("PROMPT_TRACE", "/dev/null"), "w");
        if (trace == NULL || atexit(trace_ends) != 0) abort();
    }
    if (began == 0 && *text("PROMPT_QUICK", "") != 0) return 0;     /* on to the scene, unshown and unpaced */
    /* t | the scene | the skip | what is drawn: top row, bottom row, left column from the right, ring, texts | the rows of the
     * boxes | those of the letters | hashes */
    fprintf(trace, "%u %d %u scene=%d play=%d show=%d unseen=%d asks=%d progress=%.5f", pass, began != 0, began != 0 ? t : 0,
            D_800C4C48[0] ? D_800C4C48[1] : -1, Game_work[0], (int)state.show, state.unseen, pc_skip_asks() || pc_skip_player_plays(),
            (double)state.progress);
    if (prompt != NULL && prompt->count != 0) {
        const PcOverlayItem *item = prompt->item;
        float bottom = 240.0f - item->place.y * 240.0f, ring = 0.0f;

        for (i = 0; i < prompt->count; i++) if (item[i].look.kind == PC_OVERLAY_RING) ring = i == 1 ? 0.0f : item[i].look.sweep;
        fprintf(trace, " drawn=%.1f,%.1f,%.1f ring=%.5f picture_of_button=%d text=", (double)(bottom - item->look.h * 240.0f), (double)bottom,
                (double)(item->place.x + item->look.w) * 240.0, (double)ring, item[prompt->count - 2].look.kind == PC_OVERLAY_PICTURE);
        for (i = 0; i < prompt->count; i++) {
            for (const char *p = item[i].look.text; *p != 0; p++) fputc(*p == ' ' ? '_' : *p, trace);
            if (item[i].look.text[0] != 0) fputc('|', trace);
        }
        if (!told) {
            told = 1;
            widest(prompt->font);
        }
    }
    for (i = 0; i < 5; i++) {
        const MojiSlot *m = &Moji_work[i];

        if (m->flags >> 31) fprintf(trace, " box=%d,%d", (s16)m->y - (s16)m->hB6 - 1, (s16)m->y + m->hcells * 12 + (s16)m->hB6 + 1);
    }
    letter_rows(trace);
    fprintf(trace, " ram=%08x picture=%08x\n", hash(ps1ram, PS1_RAM_SIZE), hash(rgb, (size_t)w * h * 3));
    pictures++;

    if (began != 0 && due(last, t)) {
        int ww, wh, count;
        SDL_Window **windows = SDL_GetWindows(&count);

        if (sscanf(text("PROMPT_SIZE", ""), "%dx%d", &ww, &wh) == 2 && count == 1) {
            SDL_SetWindowSize(windows[0], ww, wh);
            SDL_SyncWindow(windows[0]);
        }
        SDL_free(windows);
        __real_pc_video_set_overlay(v, NULL);
        shot = "plain";
        status = __real_pc_video_present(v, rgb, w, h, err, n);
        __real_pc_video_set_overlay(v, whole);
        shot = "prompt";
        status |= __real_pc_video_present(v, rgb, w, h, err, n);
        shot = NULL;
    }
    last = began != 0 ? t : 0;
    if (began != 0 && over == 0 && !D_800C4C48[0]) over = pc_clock_vblanks();
    if (began != 0 && (t >= strtoul(text("PROMPT_END", "4000000000"), NULL, 10) ||
                       (over != 0 && pc_clock_vblanks() - over >= strtoul(text("PROMPT_AFTER", "4000000000"), NULL, 10)))) {
        trace_ends();               /* _Exit runs no atexit handler */
        fflush(stdout);
        _Exit(0);
    }
    return status;
}

void __wrap_pc_hook_frame(void) {
    unsigned stage, mode;

    if (began == 0 && sscanf(text("PROMPT_SCENE", ""), "%x/%x", &stage, &mode) == 2 && D_800C4C48[0] && D_800C4C48[1] == mode &&
        Game_work[0x50] == stage && Game_work[0] == 3) {
        began = pc_clock_vblanks();
        gpu_soft_set_observer(watch_gpu, NULL);
        (void)pc_pad_set_source(held);
        if (*text("PROMPT_SEEN", "") != 0) Sce_flag_set(0x380 + mode);
        if (waits == 2) {
            waits = 0;
            start_skip();
        }
    }
    if (waits == 1 && !D_800C4C48[0] && Game_work[0] == 3 && (Player_work[0] & Player_work[6] & 1)) {
        waits = 0;
        start_skip();
    }
    __real_pc_hook_frame();
}
