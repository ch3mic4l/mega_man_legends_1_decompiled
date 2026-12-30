/* picture.h: the pictures begun, by display page, and what the window said about them. */
#include "picture.h"

#include <stdio.h>
#include <string.h>

static struct {
    PcUpscalePicture next, now;
    u32 clears;             /* the page's count when `next` was begun */
} page[2] = {{{.version = -1}, {.version = -1}, 0}, {{.version = -1}, {.version = -1}, 0}};

static int wanted = -1;
static int through;
static const char *failure;
static u32 seen_w, seen_h, out_w, out_h, limit;
static int steady;

void pc_upscale_want(int version) {
    wanted = version;
}

int pc_upscale_wanted(void) {
    return wanted;
}

static void settle(int i, u32 clears) {
    if (page[i].clears == clears) return;
    page[i].now = page[i].next;
    page[i].clears = clears;
    page[i].next.version = -1;      /* cleared once more without a new one begun: that picture is nobody's */
}

void pc_upscale_begun(int i, const PcUpscalePicture *picture, u32 clears) {
    settle(i, clears);
    page[i].clears = clears;
    if (picture != NULL) page[i].next = *picture;
    else page[i].next.version = -1;
}

const PcUpscalePicture *pc_upscale_shown(int i, u32 clears) {
    settle(i, clears);
    return page[i].now.version >= 0 ? &page[i].now : NULL;
}

void pc_upscale_forget(void) {
    page[0].next.version = page[0].now.version = page[1].next.version = page[1].now.version = -1;
    through = 0;
}

void pc_upscale_window(u32 w, u32 h, u32 largest) {
    limit = largest;
    if (w == 0 || h == 0) return;       /* minimised: it comes back as it was */
    if (w != seen_w || h != seen_h) {
        seen_w = w;
        seen_h = h;
        steady = 0;
    } else if (steady < PC_UPSCALE_STEADY) {
        steady++;
    }
    if (steady >= PC_UPSCALE_STEADY || out_w == 0) {
        out_w = w;
        out_h = h;
    }
}

/* never smaller than what is drawn, never more than 8 times larger (the library's limit) nor beyond the card's */
static u32 between(u32 v, u32 drawn) {
    const u32 most = 8 * drawn < limit ? 8 * drawn : limit;

    return v > most ? most : v < drawn ? drawn : v;
}

int pc_upscale_output(u32 drawn_w, u32 drawn_h, UpscaleSize *out) {
    if (out_w == 0 || drawn_w == 0 || drawn_h == 0 || drawn_w > limit || drawn_h > limit) return 0;
    *out = (UpscaleSize){drawn_w, drawn_h, between(out_w, drawn_w), between(out_h, drawn_h)};
    return 1;
}

void pc_upscale_went(int yes) {
    through = yes;
}

int pc_upscale_through(void) {
    return through;
}

void pc_upscale_fail(const char *why) {
    if (failure != NULL) return;
    failure = why;
    fprintf(stderr, "pc_game: FSR %s stopped: %s; the picture goes on without it\n", wanted == UPSCALE_23 ? "2.3" : "3.1", why);
}

const char *pc_upscale_failure(void) {
    return failure;
}

void pc_upscale_retry(void) {
    failure = NULL;
}
