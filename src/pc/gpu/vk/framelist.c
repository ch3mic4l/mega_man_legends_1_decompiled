/* The kept frame lists (framelist.h; docs/design-2.0/renderer-plan.md, row V10, "The kept frame lists").
 *
 * Two lists of fixed size, the current frame's and the previous one's; a flip swaps which is which and empties the new current
 * one. An entry is a fixed record in the list's entry array and its words in the list's word pool. All of it is static storage:
 * pages nobody writes cost nothing, so a build that never turns the option on pays for none of it. */
#include "framelist.h"

#include <string.h>

#define VW 1024u
#define VH 512u
#define ENV_ARG_MASK ((1u << 24) - 1u)  /* the 24 argument bits of a drawing-state word (GP0 E1h to E6h) */

typedef struct {
    FrameListInfo info;
    u32 draw_words;         /* need_words without upload data */
} Frame;

static Frame frames[2];
static FrameListEntry entries[2][FRAMELIST_MAX_ENTRIES];
static u32 pool[2][FRAMELIST_MAX_WORDS];
static u32 cur;                 /* the current list's slot; the previous list's is the other one */
static FrameListEntry *last;
static FrameListStats stats;

/* the upload whose data the last call took (kept or only counted): where its next pixel is */
static struct {
    u32 open;
    u32 x, y, w, h, next;
} cont;

static u32 slot_of(u32 which) {
    return which == 0 ? cur : cur ^ 1u;
}

static void open_list(u32 state, u32 flip) {
    Frame *f = &frames[cur];

    memset(f, 0, sizeof(*f));
    f->info.state = state;
    f->info.replayable = 1;
    f->info.number = ++stats.lists;
    f->info.flip = flip;
    last = NULL;
    cont.open = 0;
}

void framelist_drop(void) {
    stats.calls++;
    memset(frames, 0, sizeof(frames));
    last = NULL;
    cont.open = 0;
}

void framelist_begin(void) {
    stats.calls++;
    memset(&frames[cur ^ 1u], 0, sizeof(frames[0]));
    open_list(FRAMELIST_PARTIAL, 0);
}

void framelist_flip(u32 gp1_word) {
    const FrameListInfo *done = &frames[cur].info;

    stats.calls++;
    if (done->state == FRAMELIST_NONE) {
        return;
    }
    stats.whole += done->state == FRAMELIST_WHOLE;
    stats.partial += done->state == FRAMELIST_PARTIAL;
    stats.not_replayable += !done->replayable;
    cur ^= 1u;
    open_list(FRAMELIST_WHOLE, gp1_word);
}

/* `n` more words asked of the current list, `fresh` a new entry with them: counted always; room for them or the list is not
 * replayable from here on. Returns the list when the words can be kept. */
static Frame *take(u32 n, u32 fresh, u32 upload) {
    Frame *f = &frames[cur];

    f->info.need_entries += fresh;
    f->info.need_words += n;
    f->draw_words += upload ? 0u : n;
    stats.max_entries = f->info.need_entries > stats.max_entries ? f->info.need_entries : stats.max_entries;
    stats.max_words = f->info.need_words > stats.max_words ? f->info.need_words : stats.max_words;
    stats.max_draw_words = f->draw_words > stats.max_draw_words ? f->draw_words : stats.max_draw_words;
    if (!f->info.replayable) {
        return NULL;
    }
    if (f->info.entries + fresh > FRAMELIST_MAX_ENTRIES || n > FRAMELIST_MAX_WORDS - f->info.words) {
        f->info.replayable = 0;
        return NULL;
    }
    return f;
}

static FrameListEntry *add(u32 kind, u32 code, const u32 *env, const u32 *words, u32 n) {
    Frame *f = take(n, 1, kind == FRAMELIST_UPLOAD);
    FrameListEntry *e;

    if (f == NULL) {
        return NULL;
    }
    e = &entries[cur][f->info.entries++];
    memset(e, 0, sizeof(*e));
    e->kind = (u8)kind;
    e->code = (u8)code;
    e->at = f->info.words;
    e->count = n;
    memcpy(e->env, env, sizeof(e->env));
    memcpy(pool[cur] + e->at, words, n * sizeof(u32));
    f->info.words += n;
    return e;
}

void framelist_command(const u32 *env, const u32 *words, u32 n, const u32 *source) {
    u32 cmd = words[0] >> 24, group = cmd >> 5;
    u32 kind;

    stats.calls++;
    last = NULL;
    cont.open = 0;      /* a command: the upload before it has all its data, or was cancelled */
    if (frames[cur].info.state == FRAMELIST_NONE) {
        return;
    }
    if (cmd == 0x02) {
        kind = FRAMELIST_FILL;
    } else if (group >= 1 && group <= 3) {
        kind = FRAMELIST_DRAW;
    } else if (group == 4) {
        kind = FRAMELIST_COPY;
    } else if (group == 6) {
        kind = FRAMELIST_READ;
    } else {
        return;
    }
    last = add(kind, cmd, env, words, n);
    if (last != NULL) {
        last->source = source;
        last->vertices = (u16)(group == 1 ? ((cmd & 0x08u) ? 4u : 3u) : group == 2 ? ((cmd & 0x08u) ? 0u : 2u) : group == 3 ? 1u : 0u);
    }
}

void framelist_upload(const u32 *env, u32 x, u32 y, u32 w, u32 h, u32 first, const u32 *words, u32 n) {
    u32 px = first < w * h ? w * h - first : 0u;
    int more = cont.open && cont.x == x && cont.y == y && cont.w == w && cont.h == h && cont.next == first;

    stats.calls++;
    px = px > n * 2u ? n * 2u : px;
    if (frames[cur].info.state == FRAMELIST_NONE || px == 0 || (first & 1u) != 0) {
        last = NULL;
        cont.open = 0;
        return;
    }
    n = (px + 1u) / 2u;
    if (more && last != NULL && last->kind == FRAMELIST_UPLOAD) {
        Frame *f = take(n, 0, 1);

        if (f != NULL) {
            memcpy(pool[cur] + f->info.words, words, n * sizeof(u32));
            f->info.words += n;
            last->count += n;
            last->pixels += px;
        } else {
            last = NULL;
        }
    } else if (more) {
        (void)take(n, 0, 1);    /* the list is not replayable: counted only */
    } else {
        last = add(FRAMELIST_UPLOAD, 0xA0, env, words, n);
        if (last != NULL) {
            last->x = x;
            last->y = y;
            last->w = w;
            last->h = h;
            last->first = first;
            last->pixels = px;
        }
    }
    cont.open = 1;
    cont.x = x;
    cont.y = y;
    cont.w = w;
    cont.h = h;
    cont.next = first + px;
}

FrameListEntry *framelist_last(void) {
    return last;
}

/* ---- reading ---------------------------------------------------------------------------------------------------------------- */

const FrameListInfo *framelist_info(u32 which) {
    return &frames[slot_of(which)].info;
}

const FrameListEntry *framelist_entry(u32 which, u32 i) {
    u32 slot = slot_of(which);

    return i < frames[slot].info.entries ? &entries[slot][i] : NULL;
}

const u32 *framelist_words(u32 which, const FrameListEntry *e) {
    return e != NULL ? pool[slot_of(which)] + e->at : NULL;
}

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

/* a textured polygon's own texture-page attribute (the upper half of its second vertex's U/V word) in the draw mode's bits 0-8
 * and 11, as gpu_soft.c's exec_polygon puts it there */
static u32 mode_after(u32 mode, const FrameListEntry *e, const u32 *words) {
    u32 cmd = e->code;

    if (e->kind == FRAMELIST_DRAW && (cmd >> 5) == 1 && (cmd & 0x04u) != 0) {
        u32 tpage = words[4 + ((cmd >> 4) & 1u)] >> 16;

        mode = (mode & ~0x9FFu) | (tpage & 0x9FFu);
    }
    return mode;
}

void framelist_state(const FrameListEntry *e, const u32 *words, FrameListState *out) {
    u32 mode = mode_after(e->env[0], e, words);

    out->area_x1 = (s32)(e->env[2] & 0x3FFu);
    out->area_y1 = (s32)((e->env[2] >> 10) & 0x3FFu);
    out->area_x2 = (s32)(e->env[3] & 0x3FFu);
    out->area_y2 = (s32)((e->env[3] >> 10) & 0x3FFu);
    out->offset_x = sext11(e->env[4]);
    out->offset_y = sext11(e->env[4] >> 11);
    out->window = e->env[1] & 0xFFFFFu;
    out->mask_set = e->env[5] & 1u;
    out->mask_check = (e->env[5] >> 1) & 1u;
    out->dither = (mode >> 9) & 1u;
    out->page_x = (mode & 0xFu) * 64u;
    out->page_y = ((mode >> 4) & 1u) * 256u;
    out->depth = (mode >> 7) & 3u;
    out->blend = (mode >> 5) & 3u;
    out->flip_x = (mode >> 12) & 1u;
    out->flip_y = (mode >> 13) & 1u;
}

/* an upload entry as GP0(A0h) calls */
static void send_upload(const FrameListEntry *e, const u32 *words, FrameListGp0 gp0, void *user) {
    static u32 piece[3 + VW / 2u];
    u32 end = e->first + e->pixels, p, run;

    if (e->first == 0 && e->pixels == e->w * e->h) {
        piece[0] = 0xA0u << 24;
        piece[1] = (e->y << 16) | e->x;
        piece[2] = (e->h << 16) | e->w;
        gp0(user, piece, 3, NULL);
        gp0(user, words, e->count, NULL);
        return;
    }
    for (p = e->first; p < end; p += run) {
        u32 col = p % e->w, row = p / e->w, i;

        run = e->w - col < end - p ? e->w - col : end - p;
        memset(piece, 0, sizeof(piece));
        piece[0] = 0xA0u << 24;
        piece[1] = (((e->y + row) & (VH - 1u)) << 16) | ((e->x + col) & (VW - 1u));
        piece[2] = (1u << 16) | run;
        for (i = 0; i < run; i++) {
            u32 q = p - e->first + i;

            piece[3 + i / 2u] |= ((words[q / 2u] >> (16u * (q & 1u))) & 0xFFFFu) << (16u * (i & 1u));
        }
        gp0(user, piece, 3 + (run + 1u) / 2u, NULL);
    }
}

u32 framelist_env_delta(u32 sent[6], const FrameListEntry *e, const u32 *words, u32 out[6]) {
    u32 k = 0;

    for (u32 j = 0; j < 6; j++) {
        /* A zero slot cannot equal a command, even for a zero argument. */
        u32 want = ((0xE1u + j) << 24) | (e->env[j] & ENV_ARG_MASK);
        if (sent[j] != want) {
            sent[j] = want;
            out[k++] = want;
        }
    }
    sent[0] = mode_after(sent[0], e, words);
    return k;
}

int framelist_replay(u32 which, FrameListGp0 gp0, FrameListFilter draw, void *user) {
    u32 slot = slot_of(which);
    const FrameListInfo *info = &frames[slot].info;
    u32 sent[6] = {0, 0, 0, 0, 0, 0};
    u32 i;
    int n = 0;

    if (info->state == FRAMELIST_NONE || !info->replayable) {
        return -1;
    }
    for (i = 0; i < info->entries; i++) {
        const FrameListEntry *e = &entries[slot][i];
        const u32 *words = pool[slot] + e->at;
        u32 out[6], k;

        if (e->kind == FRAMELIST_READ || (draw != NULL && !draw(user, e, words))) {
            continue;
        }
        k = framelist_env_delta(sent, e, words, out);
        if (k != 0) {
            gp0(user, out, k, NULL);
        }
        if (e->kind == FRAMELIST_UPLOAD) {
            send_upload(e, words, gp0, user);
        } else {
            gp0(user, words, e->count, e);
        }
        n++;
    }
    return n;
}

void framelist_stats(FrameListStats *out) {
    *out = stats;
}
