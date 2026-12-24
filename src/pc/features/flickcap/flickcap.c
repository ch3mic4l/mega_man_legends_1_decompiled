/* The flicker capture (flickcap.h). */
#include "flickcap.h"

#include "clock.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "gte_state.h"
#include "hooks.h"
#include "memmap.h"
#include "pc_hooks.h"
#include "ps1ptr.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PIC_W 320
#define PIC_H 240
#define PIC_N (PIC_W * PIC_H)
#define MAX_PRIMS 16384u    /* a picture's primitives; a u16 id, 0 = nothing */
#define MAX_REJECTS 8192u
#define MAX_SOURCES 8192u
#define SLOTS 32768u        /* hash tables: a power of two over twice what they hold */
#define KNOWN 262144u       /* keys ever seen, for the report's names */
#define MAX_EVENTS 4096u
#define COLOUR_STEP 6       /* a sum of 5-bit channel differences under this is not a visible change */

static const char *const cause_name[PC_FLICK_CAUSES] = {
    "none", "order", "cover", "size", "objnear", "facenear", "cull", "list", "screen", "level", "split", "srcgone", "gone", "moved", "shade", "wrap",
};
static const char *const kind_name[] = {"other", "tile", "model", "object", "sprite", "shadow", "player"};

typedef struct {
    u32 key, id;
    u8 kind, cmd, dropped, verdict;     /* verdict: why the key is missing from the next picture, PC_FLICK_NONE until asked */
    u8 u0, v0, u1, v1;                  /* the box of the texture coordinates */
    u8 wrapped;                         /* torn apart by the drawing offset */
} Prim;

typedef struct {
    u32 id, uv01, uv23;
    u8 kind, reason, sat;
} Reject;

typedef struct {
    u32 id;
    u8 kind, level;
} Source;

/* what the game's threads built in one pass, drawn in the next */
typedef struct {
    Source src[MAX_SOURCES];
    struct { u32 addr; u32 src; } mark[MAX_SOURCES];    /* packets from addr on belong to src (index + 1, 0 = none) */
    Reject rej[MAX_REJECTS];
    u32 nsrc, nmark, nrej;
    u32 count[PC_DRAW_REASONS], sat[PC_DRAW_REASONS];
    u16 slot[SLOTS];                    /* source -> index + 1 */
    u32 table, pass;
} Build;

/* one finished picture */
typedef struct {
    Prim prim[MAX_PRIMS];
    u32 nprim;
    u16 slot[SLOTS];                    /* key -> the first primitive's id */
    u16 n_of[MAX_PRIMS];                /* for that first one: how many carry the key */
    uint64_t hist[PIC_N];
    u16 px[PIC_N];
    Build build;
    u32 camera, pass, area_x, area_y;
    int drawn;
} Picture;

typedef struct {
    u32 key;                            /* what was here before the last change */
    u32 pass;
    u16 px;
    u8 cause;
} Pixel;

typedef struct {
    u32 p, q, out, n;
    u16 x0, y0, x1, y1;
    u8 cause_out, cause_back;
} Event;

static struct {
    FILE *f;
    const u32 *table;
    u32 first, last;
    Picture *cur, *prev;
    Build *building;
    u32 source;                         /* the source being drawn, index + 1 */
    uint64_t *history;
    Pixel *change, *shade;
    Prim *known;
    Event *event;
    u32 nevent;
    u32 *before_last;                   /* the levels two pictures ago: slots of (hash check << 2 | level) + 1 */
    /* the pass under way */
    u32 pass, cd, since, top_vblank;
    u32 disp_x, disp_y, disp_vblank, disp_sets, area_tl, area_br;
    u32 walk_table, packets, sat_vertices, sat_prims, wrap_prims, dropped, dropped_seen, over;
    u32 last_area, last_disp;
    int have_area;
    int walked;
    int failed;
} c;

/* ---- small things ---- */

static u32 mix(u32 h, u32 v) {
    h = (h ^ v) * 0x9E3779B1u;
    return h ^ (h >> 15);
}

static u32 colour_step(u32 a, u32 b) {
    u32 s, n = 0;

    for (s = 0; s < 15; s += 5) {
        s32 d = (s32)((a >> s) & 31u) - (s32)((b >> s) & 31u);

        n += (u32)(d < 0 ? -d : d);
    }
    return n;
}

static int at_edge(u32 xy) {        /* a screen position the GTE clamped: -1024 or 1023 */
    u32 x = xy & 0x7FFu, y = (xy >> 16) & 0x7FFu;

    return x == 0x400u || x == 0x3FFu || y == 0x400u || y == 0x3FFu;
}

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

/* a triangle the GPU's size check passes, whose corners it then puts at different ends: a corner plus the drawing offset left the 11 bits and
 * came out 2048 further up or left, another did not (gpu_soft.c, tri_too_big and add_offset). `offset` is the E5h word */
static int torn(const u32 *corner, u32 offset) {
    s32 jump[3][2], at[3][2];
    u32 i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 2; k++) {
            s32 sum = (at[i][k] = sext11(corner[i] >> (k * 16u))) + sext11(offset >> (k * 11u));

            jump[i][k] = sum - sext11((u32)sum);
        }
    }
    for (i = 0; i < 3; i++) {
        const s32 *p = at[i], *q = at[(i + 1u) % 3u];

        if (p[0] - q[0] > 1023 || q[0] - p[0] > 1023 || p[1] - q[1] > 511 || q[1] - p[1] > 511) {
            return 0;       /* refused */
        }
    }
    return memcmp(jump[0], jump[1], sizeof(jump[0])) != 0 || memcmp(jump[0], jump[2], sizeof(jump[0])) != 0;
}

static u32 level_of(int kind, int depth) {
    return depth >= 0x1C21 ? 3u : depth >= 0xAF1 ? 2u : kind == PC_DRAW_TILE && depth < 0x401 ? 0u : 1u;
}

static Source *source_find(Build *b, int kind, u32 id, int make) {
    u32 h = mix(mix(1, (u32)kind), id) & (SLOTS - 1u);

    while (b->slot[h] != 0) {
        Source *s = &b->src[b->slot[h] - 1u];

        if (s->id == id && s->kind == kind) {
            return s;
        }
        h = (h + 1u) & (SLOTS - 1u);
    }
    if (!make || b->nsrc == MAX_SOURCES) {
        c.over += make != 0;
        return NULL;
    }
    b->src[b->nsrc].id = id;
    b->src[b->nsrc].kind = (u8)kind;
    b->slot[h] = (u16)++b->nsrc;
    return &b->src[b->nsrc - 1u];
}

static Prim *prim_find(Picture *p, u32 key) {
    u32 h = key & (SLOTS - 1u);

    while (p->slot[h] != 0) {
        Prim *q = &p->prim[p->slot[h] - 1u];

        if (q->key == key) {
            return q;
        }
        h = (h + 1u) & (SLOTS - 1u);
    }
    return NULL;
}

static Prim *known_find(const Prim *want, u32 key) {
    u32 h = key & (KNOWN - 1u), n;

    for (n = 0; n < 64; n++, h = (h + 1u) & (KNOWN - 1u)) {
        if (c.known[h].key == key) {
            return &c.known[h];
        }
        if (c.known[h].key == 0) {
            if (want != NULL) {
                c.known[h] = *want;
                return &c.known[h];
            }
            return NULL;
        }
    }
    return NULL;
}

/* ---- the game's side: PC_HOOK(draw_*) ---- */

static void mark(u32 src) {
    Build *b = c.building;

    c.source = src;
    if (b->nmark == MAX_SOURCES) {
        c.over++;
        return;
    }
    b->mark[b->nmark].addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) & 0x1FFFFFu;     /* the packet write pointer */
    b->mark[b->nmark++].src = src;
}

static void on_source(int kind, u32 id, int depth) {
    Source *s = source_find(c.building, kind, id, 1);

    if (s != NULL) {
        s->level = (u8)level_of(kind, depth);
        mark((u32)(s - c.building->src) + 1u);
    }
}

static int gte_too_near(void) {
    u32 i;

    for (i = 0; i < 3; i++) {
        if (at_edge(pc_gte.data[12 + i]) || pc_gte.data[17 + i] * 2u <= (pc_gte.ctrl[26] & 0xFFFFu)) {
            return 1;
        }
    }
    return 0;
}

/* the box of the face's four screen corners (scratchpad 0x160, where the three model drawers with this test keep them) meets the screen */
static int face_box_on_screen(void) {
    const s16 *v = MEMMAP_PTR(SCRATCHPAD(0x160));
    s32 x0 = v[0], x1 = v[0], y0 = v[1], y1 = v[1];
    u32 i;

    for (i = 1; i < 4; i++) {
        x0 = v[i * 2] < x0 ? v[i * 2] : x0;
        x1 = v[i * 2] > x1 ? v[i * 2] : x1;
        y0 = v[i * 2 + 1] < y0 ? v[i * 2 + 1] : y0;
        y1 = v[i * 2 + 1] > y1 ? v[i * 2 + 1] : y1;
    }
    return x0 < PIC_W && x1 >= 0 && y0 < PIC_H && y1 >= 0;
}

static void on_reject(int reason, int depth, u32 uv01, u32 uv23) {
    Build *b = c.building;
    int sat = reason == PC_DRAW_FACE_CULL || reason == PC_DRAW_LIST_CULL ? gte_too_near() : 0;
    Reject *r;

    if ((reason == PC_DRAW_OBJECT_NEAR && depth >= 0xC0) || (reason == PC_DRAW_FACE_CULL && !sat) ||
        (reason == PC_DRAW_FACE_SCREEN && !face_box_on_screen())) {
        return;     /* too far, an ordinary back face, a face beside the screen */
    }
    b->count[reason]++;
    b->sat[reason] += (u32)sat;
    if (b->nrej == MAX_REJECTS) {
        c.over++;
        return;
    }
    r = &b->rej[b->nrej++];
    r->id = c.source != 0 ? b->src[c.source - 1u].id : 0;
    r->kind = c.source != 0 ? b->src[c.source - 1u].kind : PC_DRAW_NONE;
    r->reason = (u8)reason;
    r->sat = (u8)sat;
    r->uv01 = uv01;
    r->uv23 = uv23;
}

static void on_built(void) {
    mark(0);        /* what follows (text, screen effects, fades) names no source */
    c.building->table = c.table != NULL ? *c.table : 0;
    c.building->pass = c.pass;
}

/* ---- the GPU's side ---- */

static u32 source_of(const Build *b, u32 addr) {
    u32 lo = 0, hi = b->nmark;

    if (hi == 0 || addr < b->mark[0].addr || addr >= b->mark[hi - 1u].addr) {
        return 0;       /* not in the packet area the threads filled: a record of its own, text, fades */
    }
    while (hi - lo > 1u) {
        u32 mid = (lo + hi) / 2u;

        if (b->mark[mid].addr <= addr) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return b->mark[lo].src;
}

static u32 packet_addr;     /* the packet being delivered (offset in RAM), ~0 outside the walk */

static void add_prim(const u32 *w, u32 count) {
    Picture *p = c.cur;
    u32 cmd = w[0] >> 24, i, idx = 1, nv, src, h, n_sat = 0;
    int tex = (cmd & 4u) != 0, gouraud = (cmd & 0x10u) != 0;
    Prim *q;
    u32 key, tpage = 0, corner[4];
    GpuSoftEnv env;

    gpu_soft_set_history_id(0);
    if (cmd < 0x20u || cmd > 0x7Fu) {
        return;
    }
    if (p->nprim == MAX_PRIMS - 1u) {
        c.over++;
        return;
    }
    q = &p->prim[p->nprim];
    memset(q, 0, sizeof(*q));
    q->cmd = (u8)cmd;
    q->u0 = q->v0 = 255;
    src = packet_addr != ~0u ? source_of(&p->build, packet_addr) : 0;
    if (src != 0) {
        q->kind = p->build.src[src - 1u].kind;
        q->id = p->build.src[src - 1u].id;
    }
    key = mix(mix(mix(7, q->kind), q->id), cmd & 0xFCu);
    if (cmd < 0x40u) {
        nv = (cmd & 8u) != 0 ? 4 : 3;
        for (i = 0; i < nv; i++) {
            idx += (u32)(gouraud && i > 0);
            if (idx + (u32)tex >= count) {
                break;
            }
            corner[i] = w[idx++];
            n_sat += (u32)at_edge(corner[i]);
            if (tex) {
                u32 u = w[idx] & 0xFFu, v = (w[idx] >> 8) & 0xFFu;

                tpage = i == 1 ? w[idx] >> 16 : tpage;
                key = mix(key, w[idx++] & 0xFFFFu);
                q->u0 = u < q->u0 ? (u8)u : q->u0;
                q->u1 = u > q->u1 ? (u8)u : q->u1;
                q->v0 = v < q->v0 ? (u8)v : q->v0;
                q->v1 = v > q->v1 ? (u8)v : q->v1;
            }
        }
        key = mix(key, tpage);
        gpu_soft_env(&env);
        q->wrapped = (u8)(gpu_soft_offset_wrap() && ((i > 2 && torn(corner, env.e[4])) || (i > 3 && torn(corner + 1, env.e[4]))));
    } else if (cmd >= 0x60u && tex && count > 2) {
        key = mix(key, w[2]);
        q->u0 = q->u1 = (u8)w[2];
        q->v0 = q->v1 = (u8)(w[2] >> 8);
    }
    q->key = key != 0 ? key : 1;
    c.sat_vertices += n_sat;
    c.sat_prims += n_sat != 0;
    c.wrap_prims += q->wrapped;
    h = q->key & (SLOTS - 1u);
    while (p->slot[h] != 0 && p->prim[p->slot[h] - 1u].key != q->key) {
        h = (h + 1u) & (SLOTS - 1u);
    }
    if (p->slot[h] == 0) {
        p->slot[h] = (u16)(p->nprim + 1u);
        p->n_of[p->nprim] = 0;
        known_find(q, q->key);
    }
    p->n_of[p->slot[h] - 1u]++;
    p->nprim++;
    gpu_soft_set_history_id((u16)p->nprim);
}

/* the command before this one was refused for its size */
static void note_dropped(void) {
    GpuSoftStats s;

    gpu_soft_stats(&s);
    if (s.dropped_size != c.dropped_seen) {
        c.dropped += s.dropped_size - c.dropped_seen;
        c.dropped_seen = s.dropped_size;
        if (c.cur->nprim != 0) {
            Prim *q = &c.cur->prim[c.cur->nprim - 1u];

            q->dropped = 1;
            prim_find(c.cur, q->key)->dropped = 1;
        }
    }
}

static void on_tap(int kind, const u32 *words, u32 count, void *user) {
    (void)user;
    if (kind == GPU_SOFT_TAP_GP1 && words[0] >> 24 == 0x05u) {
        c.disp_x = words[0] & 0x3FFu;
        c.disp_y = (words[0] >> 10) & 0x1FFu;
        c.disp_vblank = pc_clock_vblanks();
        c.disp_sets++;
    } else if (kind == GPU_SOFT_TAP_GP0_CMD) {
        note_dropped();
        add_prim(words, count);
    }
}

static void begin_walk(void) {
    GpuSoftEnv e;
    u32 y, x0, y0;

    c.walked = 1;
    c.walk_table = c.table != NULL ? *c.table : 0;
    gpu_soft_env(&e);
    c.area_tl = e.e[2] & 0xFFFFFu;
    c.area_br = e.e[3] & 0xFFFFFu;
    x0 = c.area_tl & 0x3FFu;
    y0 = (c.area_tl >> 10) & 0x1FFu;
    c.cur->area_x = x0;
    c.cur->area_y = y0;
    if (x0 + PIC_W <= GPU_SOFT_VRAM_W && y0 + PIC_H <= GPU_SOFT_VRAM_H) {
        for (y = 0; y < PIC_H; y++) {
            memset(&c.history[(y0 + y) * GPU_SOFT_VRAM_W + x0], 0, PIC_W * sizeof(uint64_t));
        }
        c.cur->drawn = 1;
    }
}

/* The two halves of the renderer switch's packet listener (gpu_select.h): the packet itself goes on to whatever renderer the switch
 * has chosen, between the two. */
static void packet_before(const u32 *words, u32 count, void *user) {
    (void)count;
    (void)user;
    if (!c.walked) {
        begin_walk();
    }
    c.packets++;
    packet_addr = (u32)(ps1_from_host(words) - 4u) & 0x1FFFFFu;
}

static void packet_after(const u32 *words, u32 count, void *user) {
    (void)words;
    (void)count;
    (void)user;
    note_dropped();
    packet_addr = ~0u;
}

/* ---- a finished picture ---- */

static int inside(const Prim *a, const Prim *b) {
    return a->u0 >= b->u0 && a->u1 <= b->u1 && a->v0 >= b->v0 && a->v1 <= b->v1;
}

static int reject_fits(const Reject *r, const Prim *p) {
    Prim box = {0, 0, 0, 0, 0, 0, 255, 255, 0, 0, 0};
    u32 i;

    if (r->id != p->id || r->kind != p->kind) {
        return 0;
    }
    if (r->uv01 == 0 && r->uv23 == 0) {
        return 1;       /* the whole object, or a face whose texture words the site does not have */
    }
    for (i = 0; i < 4; i++) {
        u32 w = (i < 2 ? r->uv01 : r->uv23) >> ((i & 1u) * 16u);
        u8 u = (u8)w, v = (u8)(w >> 8);

        box.u0 = u < box.u0 ? u : box.u0;
        box.u1 = u > box.u1 ? u : box.u1;
        box.v0 = v < box.v0 ? v : box.v0;
        box.v1 = v > box.v1 ? v : box.v1;
    }
    return inside(p, &box);
}

/* why `p` of the previous picture is missing (or not where it was) in the current one */
static u8 missing(Prim *p) {
    static const u8 of_reason[PC_DRAW_REASONS] = {0, PC_FLICK_OBJNEAR, PC_FLICK_FACENEAR, PC_FLICK_CULL, PC_FLICK_LIST, PC_FLICK_SCREEN};
    Prim *now;
    Source *s, *was;
    u32 i;

    if (p->verdict != PC_FLICK_NONE) {
        return p->verdict;
    }
    now = prim_find(c.cur, p->key);
    if (now != NULL && now->dropped) {
        return p->verdict = PC_FLICK_SIZE;
    }
    if (now != NULL && c.cur->n_of[now - c.cur->prim] >= c.prev->n_of[prim_find(c.prev, p->key) - c.prev->prim]) {
        return p->verdict = PC_FLICK_MOVED;
    }
    if (p->kind == PC_DRAW_NONE) {
        return p->verdict = PC_FLICK_GONE;
    }
    for (i = 0; i < c.cur->build.nrej; i++) {
        if (reject_fits(&c.cur->build.rej[i], p)) {
            return p->verdict = of_reason[c.cur->build.rej[i].reason];
        }
    }
    s = source_find(&c.cur->build, p->kind, p->id, 0);
    was = source_find(&c.prev->build, p->kind, p->id, 0);
    if (s == NULL) {
        return p->verdict = PC_FLICK_SRCGONE;
    }
    if (was != NULL && was->level != s->level && p->kind <= PC_DRAW_MODEL) {
        return p->verdict = PC_FLICK_LEVEL;
    }
    return p->verdict = PC_FLICK_GONE;
}

static int under(const Picture *p, uint64_t h, u32 key) {
    for (h >>= 16; h != 0; h >>= 16) {
        if ((h & 0xFFFFu) != 0 && p->prim[(h & 0xFFFFu) - 1u].key == key) {
            return 1;
        }
    }
    return 0;
}

static u8 why(Prim *p, const Prim *q, uint64_t was, uint64_t now) {
    if ((p != NULL && p->wrapped) || (q != NULL && q->wrapped)) {
        return PC_FLICK_WRAP;
    }
    if (p == NULL) {
        return PC_FLICK_COVER;      /* nothing was painted here before */
    }
    if (under(c.cur, now, p->key)) {
        return q != NULL && under(c.prev, was, q->key) ? PC_FLICK_ORDER : PC_FLICK_COVER;
    }
    if (q != NULL && p->kind == q->kind && p->id == q->id && p->kind != PC_DRAW_NONE && (p->cmd & 4u) != 0 && (inside(p, q) || inside(q, p)) &&
        prim_find(c.cur, p->key) == NULL) {
        return PC_FLICK_SPLIT;
    }
    return missing(p);
}

static void add_event(const Pixel *o, u8 back, u32 q, u32 x, u32 y) {
    u32 i;
    Event *e;

    for (i = c.nevent; i-- > 0;) {
        e = &c.event[i];
        if (e->p == o->key && e->q == q && e->out == o->pass && e->cause_out == o->cause && e->cause_back == back) {
            e->n++;
            e->x0 = x < e->x0 ? (u16)x : e->x0;
            e->x1 = x > e->x1 ? (u16)x : e->x1;
            e->y1 = (u16)y;
            return;
        }
    }
    if (c.nevent == MAX_EVENTS) {
        c.over++;
        return;
    }
    e = &c.event[c.nevent++];
    e->p = o->key;
    e->q = q;
    e->out = o->pass;
    e->cause_out = o->cause;
    e->cause_back = back;
    e->n = 1;
    e->x0 = e->x1 = (u16)x;
    e->y0 = e->y1 = (u16)y;
}

/* the change that explains a flicker: when P only got covered or moved off, the reason Q left again. P moved off and came back over Q: motion */
static u8 main_cause(u8 out, u8 back) {
    if (out == PC_FLICK_WRAP || back == PC_FLICK_WRAP) {
        return PC_FLICK_WRAP;
    }
    if (out == PC_FLICK_MOVED && back == PC_FLICK_COVER) {
        return PC_FLICK_MOVED;
    }
    return out == PC_FLICK_COVER || out == PC_FLICK_MOVED ? back : out;
}

static void compare(u32 *px_by_cause) {
    Picture *p = c.prev, *n = c.cur;
    int still = p->camera == n->camera;
    u32 i;

    for (i = 0; i < PIC_N; i++) {
        uint64_t was = p->hist[i], now = n->hist[i];
        Prim *a = (was & 0xFFFFu) != 0 ? &p->prim[(was & 0xFFFFu) - 1u] : NULL;
        Prim *b = (now & 0xFFFFu) != 0 ? &n->prim[(now & 0xFFFFu) - 1u] : NULL;
        u32 ka = a != NULL ? a->key : 0, kb = b != NULL ? b->key : 0;
        Pixel *o = &c.change[i];
        u8 back;

        if (ka == kb && (a == NULL || a->wrapped == b->wrapped)) {
            if (!still) {
                c.shade[i].pass = 0;
                continue;
            }
            if (colour_step(p->px[i], n->px[i]) < COLOUR_STEP) {
                continue;
            }
            o = &c.shade[i];
            back = PC_FLICK_SHADE;
        } else {
            back = why(a, b, was, now);
        }
        if (o->pass != 0 && o->key == kb && n->pass - o->pass <= PC_FLICK_BACK && colour_step(o->px, n->px[i]) < COLOUR_STEP &&
            colour_step(p->px[i], n->px[i]) >= COLOUR_STEP) {
            px_by_cause[main_cause(o->cause, back)]++;
            add_event(o, back, ka, i % PIC_W, i / PIC_W);
        }
        o->key = ka;
        o->px = p->px[i];
        o->pass = n->pass;
        o->cause = back;
    }
}

static u32 level_slot(const Source *s) {
    return mix(mix(1, s->kind), s->id);
}

/* detail levels: changed since the last picture, and of those back at the level of the one before */
static void levels(u32 *switches, u32 *bounces) {
    u32 i;
    u32 *t = c.before_last;

    for (i = 0; i < c.cur->build.nsrc; i++) {
        const Source *s = &c.cur->build.src[i];
        const Source *was = source_find(&c.prev->build, s->kind, s->id, 0);

        if (s->kind <= PC_DRAW_MODEL && was != NULL && was->level != s->level) {
            u32 h = level_slot(s);

            ++*switches;
            *bounces += t[h & (SLOTS - 1u)] == (h & ~7u) + s->level + 1u;
        }
    }
    memset(t, 0, SLOTS * sizeof(*t));
    for (i = 0; i < c.prev->build.nsrc; i++) {
        const Source *s = &c.prev->build.src[i];
        u32 h = level_slot(s);

        t[h & (SLOTS - 1u)] = (h & ~7u) + s->level + 1u;
    }
}

/* places in the walk where a primitive found once in both pictures comes before one it followed in the last */
static u32 order_changes(void) {
    u32 i, last = 0, n = 0;

    for (i = 0; i < c.cur->nprim; i++) {
        const Prim *q = &c.cur->prim[i], *was;

        if (c.cur->n_of[prim_find(c.cur, q->key) - c.cur->prim] != 1 || (was = prim_find(c.prev, q->key)) == NULL ||
            c.prev->n_of[was - c.prev->prim] != 1) {
            continue;
        }
        n += (u32)(was - c.prev->prim) + 1u < last;
        last = (u32)(was - c.prev->prim) + 1u;
    }
    return n;
}

static void put_name(u32 key) {
    const Prim *k = key != 0 ? known_find(NULL, key) : NULL;

    if (k == NULL) {
        fprintf(c.f, "\t%s", key == 0 ? "nothing" : "?");
    } else {
        fprintf(c.f, "\t%s:%x:%02x:%u,%u-%u,%u", kind_name[k->kind], (unsigned)k->id, k->cmd, k->u0, k->v0, k->u1, k->v1);
    }
}

static u32 camera_hash(void) {
    const u32 *m = MEMMAP_PTR(SCRATCHPAD(8));
    u32 h = 3, i;

    for (i = 0; i < 13; i++) {      /* the camera matrix and its two translations, 0x08..0x3B */
        h = mix(h, m[i]);
    }
    return h;
}

static void end_pass(void) {
    u32 by_cause[PC_FLICK_CAUSES] = {0};
    u32 i, holes = 0, switches = 0, bounces = 0, swaps = 0, area = (c.cur->area_y << 10) | c.cur->area_x;
    u32 disp = (c.disp_y << 10) | c.disp_x;
    Build *b = &c.cur->build;
    int log = c.pass >= c.first && (c.last == 0 || c.pass <= c.last);
    char timing[8];
    u32 nt = 0;

    note_dropped();
    c.cur->pass = c.pass;
    if (c.cur->drawn) {
        const u16 *vram = gpu_select_vram();

        for (i = 0; i < PIC_H; i++) {
            u32 at = (c.cur->area_y + i) * GPU_SOFT_VRAM_W + c.cur->area_x;

            memcpy(&c.cur->px[i * PIC_W], vram + at, PIC_W * sizeof(u16));
            memcpy(&c.cur->hist[i * PIC_W], c.history + at, PIC_W * sizeof(uint64_t));
        }
        for (i = 0; i < PIC_N; i++) {
            holes += c.cur->hist[i] == 0;
        }
        if (c.prev->drawn) {
            compare(by_cause);
            levels(&switches, &bounces);
            swaps = order_changes();
        }
    }
    /* the timing letters: D the buffer shown is the one drawn into, W it is not the one the last picture went to, S no change of buffer since
     * the last pass, T the table walked is not the one the last pass built */
    if (c.cur->drawn && c.disp_sets != 0) {
        if (disp == area) {
            timing[nt++] = 'D';
        }
        if (c.have_area && disp != c.last_area) {
            timing[nt++] = 'W';
        }
        if (disp == c.last_disp) {
            timing[nt++] = 'S';
        }
    }
    if (c.walked && c.table != NULL && (b->table != c.walk_table || b->pass + 1u != c.pass)) {
        timing[nt++] = 'T';
    }
    timing[nt] = 0;
    if (log) {
        int bad = fprintf(c.f, "P\t%u\t%u+%u\t%u\t%u\t%u,%u\t%u\t%u,%u\t%x\t%u\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d",
                          c.pass, c.cd, c.since, c.top_vblank, c.disp_vblank, c.disp_x, c.disp_y, c.disp_sets, c.cur->area_x, c.cur->area_y,
                          (unsigned)c.walk_table, b->pass, nt != 0 ? timing : "-", c.packets, c.cur->nprim, c.dropped, c.sat_vertices, c.sat_prims,
                          c.wrap_prims,
                          b->count[PC_DRAW_OBJECT_NEAR], b->count[PC_DRAW_FACE_NEAR], b->count[PC_DRAW_FACE_CULL], b->sat[PC_DRAW_LIST_CULL],
                          b->count[PC_DRAW_LIST_CULL], b->count[PC_DRAW_FACE_SCREEN], swaps, switches, bounces, c.prev->camera != c.cur->camera) < 0;

        bad |= fprintf(c.f, "\t%u\t%u", holes, c.over) < 0;
        for (i = 1; i < PC_FLICK_CAUSES; i++) {
            bad |= fprintf(c.f, "%c%u", i == 1 ? '\t' : ',', by_cause[i]) < 0;
        }
        bad |= fputc('\n', c.f) == EOF;
        for (i = 0; i < c.nevent; i++) {
            const Event *e = &c.event[i];

            if (e->n >= PC_FLICK_MIN_PX) {
                fprintf(c.f, "F\t%u\t%u\t%u\t%s\t%s\t%s\t%u,%u-%u,%u", c.pass, e->out, e->n, cause_name[main_cause(e->cause_out, e->cause_back)],
                        cause_name[e->cause_out], cause_name[e->cause_back], e->x0, e->y0, e->x1, e->y1);
                put_name(e->p);
                put_name(e->q);
                bad |= fputc('\n', c.f) == EOF;
            }
        }
        c.failed |= bad;
    }
    c.nevent = 0;
    if (c.disp_sets != 0) {
        c.last_disp = disp;
    }
    if (c.cur->drawn) {
        c.last_area = area;
        c.have_area = 1;
    }
}

static void clear_picture(Picture *p) {
    p->nprim = 0;
    p->drawn = 0;
    memset(p->slot, 0, sizeof(p->slot));
}

static void clear_build(Build *b) {
    b->nsrc = b->nmark = b->nrej = b->table = b->pass = 0;
    memset(b->count, 0, sizeof(b->count));
    memset(b->sat, 0, sizeof(b->sat));
    memset(b->slot, 0, sizeof(b->slot));
}

static void on_top(const PcPassEvent *ev) {
    if (c.pass != 0) {
        end_pass();
        if (c.cur->drawn) {         /* a pass without a picture leaves the last one to compare with */
            Picture *t = c.prev;

            c.prev = c.cur;
            c.cur = t;
        }
    }
    clear_picture(c.cur);
    memcpy(&c.cur->build, c.building, sizeof(Build));       /* the pass that begins draws what the last one built */
    c.cur->camera = camera_hash();
    clear_build(c.building);
    c.source = 0;
    c.pass = ev->pass;
    c.cd = ev->cd;
    c.since = ev->since;
    c.top_vblank = pc_clock_vblanks();
    c.disp_sets = c.packets = c.sat_vertices = c.sat_prims = c.wrap_prims = c.dropped = c.over = c.walk_table = 0;
    c.walked = 0;
}

/* ---- start and stop ---- */

static void release(void) {
    free(c.cur);
    free(c.prev);
    free(c.building);
    free(c.history);
    free(c.change);
    free(c.shade);
    free(c.known);
    free(c.event);
    free(c.before_last);
    memset(&c, 0, sizeof(c));
}

static const PcDrawObserver observer = {on_top, on_built, on_source, on_reject};

int pc_flickcap_start(FILE *f, const u32 *table, u32 first, u32 last, char *err, size_t err_size) {
    GpuSoftStats s;

    if (c.f != NULL) {
        snprintf(err, err_size, "a flicker capture is already live");
        return -1;
    }
    if (gpu_select_hold_soft_pixels(1) != 0) {
        snprintf(err, err_size, "%s", PC_FLICKCAP_NEEDS_ORIGINAL);
        return -1;
    }
    c.cur = calloc(1, sizeof(Picture));
    c.prev = calloc(1, sizeof(Picture));
    c.building = calloc(1, sizeof(Build));
    c.history = calloc(GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H, sizeof(uint64_t));
    c.change = calloc(PIC_N, sizeof(Pixel));
    c.shade = calloc(PIC_N, sizeof(Pixel));
    c.known = calloc(KNOWN, sizeof(Prim));
    c.event = calloc(MAX_EVENTS, sizeof(Event));
    c.before_last = calloc(SLOTS, sizeof(u32));
    if (c.cur == NULL || c.prev == NULL || c.building == NULL || c.history == NULL || c.change == NULL || c.shade == NULL || c.known == NULL ||
        c.event == NULL || c.before_last == NULL) {
        release();
        (void)gpu_select_hold_soft_pixels(0);
        snprintf(err, err_size, "out of memory");
        return -1;
    }
    c.f = f;
    c.table = table;
    c.first = first;
    c.last = last;
    packet_addr = ~0u;
    gpu_soft_stats(&s);
    c.dropped_seen = s.dropped_size;
    fprintf(f, "#P\tpass\tcd+since\tvblank\tdisp_vblank\tdisp\tdisp_sets\tarea\ttable\tbuilt\ttiming\tpackets\tprims\tdropped_size\tsat_vertices\tsat_prims\twrap_prims\t"
               "obj_near\tface_near\tcull_sat\tlist_sat\tlist_cull\tface_screen\torder_changes\tlevel_switches\tlevel_bounces\tcamera_moved\tholes\toverflow\t"
               "flicker_px(");
    for (u32 i = 1; i < PC_FLICK_CAUSES; i++) {
        fprintf(f, "%s%s", i == 1 ? "" : ",", cause_name[i]);
    }
    fprintf(f, ")\n#F\tpass_back\tpass_out\tpixels\tcause\tout\tback\tbox\twas\tinstead\n");
    gpu_soft_set_history(c.history);
    gpu_soft_set_history_id(0);
    gpu_soft_set_tap(on_tap, NULL);
    gpu_select_set_packet_listener(packet_before, packet_after, NULL);
    pc_hooks_set_draw_observer(&observer);
    return 0;
}

int pc_flickcap_stop(void) {
    int bad;

    if (c.f == NULL) {
        return 0;
    }
    pc_hooks_set_draw_observer(NULL);
    gpu_soft_set_tap(NULL, NULL);
    gpu_soft_set_history(NULL);
    gpu_select_set_packet_listener(NULL, NULL, NULL);
    (void)gpu_select_hold_soft_pixels(0);
    if (c.pass != 0) {
        end_pass();
    }
    bad = c.failed | ferror(c.f);
    bad |= fclose(c.f) != 0;
    release();
    return bad ? -1 : 0;
}

int pc_flickcap_parse_passes(const char *text, u32 *first, u32 *last) {
    char left[16];
    const char *colon = strchr(text, ':');

    if (colon == NULL || (size_t)(colon - text) >= sizeof(left)) {
        return -1;
    }
    memcpy(left, text, (size_t)(colon - text));
    left[colon - text] = 0;
    return pc_hooks_parse_frames(left, first) != 0 || pc_hooks_parse_frames(colon + 1, last) != 0 || *first > *last ? -1 : 0;
}
