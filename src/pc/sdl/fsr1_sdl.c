/* FSR 1 in the window: the threads, the texture and where it goes (fsr1_sdl.h). */
#include "fsr1_sdl.h"

#include <stdio.h>

#define MAX_WORKERS 8 /* the presenting thread is one of them */
#define ROWS 32       /* at a time; each share costs two rows more */

typedef struct {
    struct PcFsr1Sdl *owner;
    SDL_Thread *thread;
    int number;
} Worker;

struct PcFsr1Sdl {
    PcFsr1 *filter;
    SDL_Texture *texture;
    int in_w, in_h, out_w, out_h;
    u8 *shown;          /* the picture in the texture; the game's 30 a second come twice each */
    int refused;        /* no filter for this size */
    Worker worker[MAX_WORKERS];
    int workers;
    SDL_Semaphore *go, *done;
    SDL_AtomicInt row, stop;
    void *pixels;       /* the texture's, while it is being written */
    int pitch;
};

static void filter_rows(PcFsr1Sdl *s, int number) {
    int first;

    while ((first = SDL_AddAtomicInt(&s->row, ROWS)) < s->out_h) {
        pc_fsr1_rows(s->filter, number, first, SDL_min(first + ROWS, s->out_h), s->pixels, (size_t)s->pitch);
    }
}

static int SDLCALL work(void *data) {
    Worker *w = data;

    for (;;) {
        SDL_WaitSemaphore(w->owner->go);
        if (SDL_GetAtomicInt(&w->owner->stop)) return 0;
        filter_rows(w->owner, w->number);
        SDL_SignalSemaphore(w->owner->done);
    }
}

/* With fewer threads than wanted, or none, it is only slower. */
static void start_workers(PcFsr1Sdl *s) {
    int want = SDL_clamp(SDL_GetNumLogicalCPUCores(), 1, MAX_WORKERS);

    s->workers = 1;
    s->go = SDL_CreateSemaphore(0);
    s->done = SDL_CreateSemaphore(0);
    if (s->go == NULL || s->done == NULL) return;
    for (; s->workers < want; s->workers++) {
        Worker *w = &s->worker[s->workers];

        w->owner = s;
        w->number = s->workers;
        w->thread = SDL_CreateThread(work, "fsr1", w);
        if (w->thread == NULL) return;
    }
}

static void drop_filter(PcFsr1Sdl *s) {
    pc_fsr1_free(s->filter);
    SDL_DestroyTexture(s->texture);
    SDL_free(s->shown);
    s->filter = NULL;
    s->texture = NULL;
    s->shown = NULL;
}

void pc_fsr1_sdl_free(PcFsr1Sdl **slot) {
    PcFsr1Sdl *s = *slot;
    int i;

    if (s == NULL) return;
    SDL_SetAtomicInt(&s->stop, 1);
    for (i = 1; i < s->workers; i++) SDL_SignalSemaphore(s->go);
    for (i = 1; i < s->workers; i++) SDL_WaitThread(s->worker[i].thread, NULL);
    SDL_DestroySemaphore(s->go);
    SDL_DestroySemaphore(s->done);
    drop_filter(s);
    if (s->refused) pc_fsr1_refuse(NULL);
    SDL_free(s);
    *slot = NULL;
}

static bool make_filter(PcFsr1Sdl *s, SDL_Renderer *renderer) {
    drop_filter(s);
    s->filter = pc_fsr1_new(s->in_w, s->in_h, s->out_w, s->out_h, s->workers);
    s->texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, s->out_w, s->out_h);
    return s->filter != NULL && s->texture != NULL && SDL_SetTextureBlendMode(s->texture, SDL_BLENDMODE_NONE) &&
           SDL_SetTextureScaleMode(s->texture, SDL_SCALEMODE_NEAREST);
}

static bool filter_picture(PcFsr1Sdl *s, const u8 *rgb) {
    size_t size = (size_t)s->in_w * (size_t)s->in_h * 3;
    int i;

    if (s->shown != NULL && SDL_memcmp(s->shown, rgb, size) == 0) return true;
    if (!SDL_LockTexture(s->texture, NULL, &s->pixels, &s->pitch)) return false;
    pc_fsr1_picture(s->filter, rgb);
    SDL_SetAtomicInt(&s->row, 0);
    for (i = 1; i < s->workers; i++) SDL_SignalSemaphore(s->go);
    filter_rows(s, 0);
    for (i = 1; i < s->workers; i++) SDL_WaitSemaphore(s->done);
    SDL_UnlockTexture(s->texture);
    if (s->shown == NULL) s->shown = SDL_malloc(size);
    if (s->shown != NULL) SDL_memcpy(s->shown, rgb, size);
    return true;
}

/* One texture pixel per window pixel: without the logical presentation, which would scale and place it in fractions. */
static bool draw_texture(PcFsr1Sdl *s, SDL_Renderer *renderer, float x, float y) {
    SDL_RendererLogicalPresentation fit;
    SDL_FRect to = {SDL_ceilf(x - 0.5f), SDL_ceilf(y - 0.5f), (float)s->out_w, (float)s->out_h};
    int w, h;
    bool ok;

    if (!SDL_GetRenderLogicalPresentation(renderer, &w, &h, &fit)) return false;
    ok = SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED) &&
         SDL_RenderTexture(renderer, s->texture, NULL, &to);
    return SDL_SetRenderLogicalPresentation(renderer, w, h, fit) && ok;
}

bool pc_fsr1_sdl_draw(PcFsr1Sdl **slot, SDL_Renderer *renderer, const u8 *rgb, int w, int h) {
    PcFsr1Sdl *s = *slot;
    SDL_FRect area;
    int out_w, out_h;
    bool same;

    if (!pc_fsr1_on() && (s == NULL || !s->refused)) {
        pc_fsr1_sdl_free(slot);
        return false;
    }
    if (!SDL_GetRenderLogicalPresentationRect(renderer, &area)) return false;
    out_w = (int)area.w;
    out_h = (int)area.h;
    if (out_w <= w || out_h <= h) return false; /* also a minimised window */
    same = s != NULL && s->in_w == w && s->in_h == h && s->out_w == out_w && s->out_h == out_h;
    if (s != NULL && s->refused) {
        if (same) return false;
        /* another size: try again, if the option still asks for it */
        s->refused = 0;
        pc_fsr1_refuse(NULL);
        if (!pc_fsr1_on()) {
            pc_fsr1_sdl_free(slot);
            return false;
        }
    }
    if (s == NULL) {
        s = *slot = SDL_calloc(1, sizeof(*s));
        if (s == NULL) return false;
        start_workers(s);
    }
    if (!same) {
        s->in_w = w;
        s->in_h = h;
        s->out_w = out_w;
        s->out_h = out_h;
    }
    if ((!same && !make_filter(s, renderer)) || !filter_picture(s, rgb) || !draw_texture(s, renderer, area.x, area.y)) {
        fprintf(stderr, "pc_game: FSR 1 is off at %dx%d: %s\n", out_w, out_h, SDL_GetError());
        drop_filter(s);
        s->refused = 1;
        pc_fsr1_refuse("Not possible at this window size");
        return false;
    }
    return true;
}
