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
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

void __real_pc_hook_frame(void);
extern MojiSlot Moji_work[];
extern u8 Game_work[], Player_work[], D_800C4C48[];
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
static unsigned began;          /* the vblank the scene began at; 0 before */
static int waits;               /* the skip is to come on with the first walk (1) or with the scene (2) */
static const char *shot;

static const char *text(const char *key, const char *other) {
    const char *v = getenv(key);

    return v != NULL && *v != 0 ? v : other;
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

void __wrap_pc_skip_start(const PcSkipHost *h) {
    host = *h;
    waits = *text("PROMPT_FROM", "") == 'w' ? 1 : *text("PROMPT_FROM", "") == 's' ? 2 : 0;
    if (!waits) __real_pc_skip_start(&host);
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

int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 last;
    static int told;
    static u32 over;                /* the vblank of the first picture after the scene */
    u32 pass = pc_hooks_frames_completed(), t = pc_clock_vblanks() - began;
    PcSkipState state = pc_skip_state();
    int i, status = 0;

    if (trace == NULL) trace = fopen(text("PROMPT_TRACE", "/dev/null"), "w");
    if (trace == NULL) abort();
    if (began == 0 && *text("PROMPT_QUICK", "") != 0) return 0;     /* on to the scene, unshown and unpaced */
    /* t | the scene | the skip | what is drawn: top row, bottom row, left column from the right, ring, texts | the boxes' rows | hashes */
    fprintf(trace, "%u %d %u scene=%d play=%d show=%d progress=%.5f", pass, began != 0, began != 0 ? t : 0, D_800C4C48[0] ? D_800C4C48[1] : -1,
            Game_work[0], (int)state.show, (double)state.progress);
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
    fprintf(trace, " ram=%08x picture=%08x\n", hash(ps1ram, PS1_RAM_SIZE), hash(rgb, (size_t)w * h * 3));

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
        fclose(trace);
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
        (void)pc_pad_set_source(held);
        if (waits == 2) {
            waits = 0;
            __real_pc_skip_start(&host);
        }
    }
    if (waits == 1 && !D_800C4C48[0] && Game_work[0] == 3 && (Player_work[0] & Player_work[6] & 1)) {
        waits = 0;
        __real_pc_skip_start(&host);
    }
    __real_pc_hook_frame();
}
