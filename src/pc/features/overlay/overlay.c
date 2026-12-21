/* The overlay layer's list and its drawing (overlay.h). Shapes are drawn from their distance to the pixel's centre, which gives edges
 * smoothed over one pixel at any size. */
#include "overlay.h"

#include <math.h>
#include <string.h>

#define TURN 6.28318530717958647692f
#define STROKE 1.0f      /* half a font stroke's width, in font units; also the margin around a line */
#define LETTER_GAP 4     /* font units from one letter's right edge to the next one's left */
#define SPACE_W 3
#define CURVE_STEPS 6    /* straight pieces per bend of a letter */

void pc_overlay_clear(PcOverlay *o) {
    o->count = 0;
}

/* the size checks are written so that a NaN fails them */
static PcOverlayLook *add(PcOverlay *o, PcOverlayKind kind, PcOverlayPlace place, float w, float h, PcOverlayColor color) {
    PcOverlayItem *item;

    if (o->count >= PC_OVERLAY_MAX_ITEMS || !(w > 0.0f && w <= PC_OVERLAY_MAX_W) || !(h > 0.0f && h <= 1.0f) ||
        !(fabsf(place.x) <= PC_OVERLAY_MAX_W) || !(fabsf(place.y) <= PC_OVERLAY_MAX_W)) {
        return NULL;
    }
    item = &o->item[o->count++];
    memset(item, 0, sizeof(*item));
    item->place = place;
    item->look.kind = kind;
    item->look.color = color;
    item->look.w = w;
    item->look.h = h;
    return &item->look;
}

static int glyph_width(const char *strokes) {
    int w = *strokes == 0 ? SPACE_W : 0;

    while (*strokes != 0) {
        if (*strokes == ' ' || *strokes == '~') {
            strokes++;
            continue;
        }
        if (strokes[0] - 'A' > w) {
            w = strokes[0] - 'A';
        }
        strokes += 2;
    }
    return w;
}

float pc_overlay_text_width(float size, const char *text) {
    int units = 0;

    if (*text == 0) {
        return 0.0f;
    }
    for (; *text != 0; text++) {
        units += glyph_width(pc_overlay_glyph(*text)) + LETTER_GAP;
    }
    return size * ((float)(units - LETTER_GAP) + 2.0f * STROKE) / PC_OVERLAY_FONT_LINE;
}

int pc_overlay_text(PcOverlay *o, PcOverlayPlace place, float size, PcOverlayColor color, const char *text) {
    size_t n = strlen(text);
    PcOverlayLook *look;

    if (n >= PC_OVERLAY_MAX_TEXT || (look = add(o, PC_OVERLAY_TEXT, place, pc_overlay_text_width(size, text), size, color)) == NULL) {
        return -1;
    }
    memcpy(look->text, text, n);
    return 0;
}

int pc_overlay_box(PcOverlay *o, PcOverlayPlace place, float w, float h, float radius, PcOverlayColor color) {
    PcOverlayLook *look;

    if (!(radius >= 0.0f) || (look = add(o, PC_OVERLAY_BOX, place, w, h, color)) == NULL) {
        return -1;
    }
    look->radius = fminf(radius, fminf(w, h) / 2.0f);
    return 0;
}

int pc_overlay_ring(PcOverlay *o, PcOverlayPlace place, float diameter, float thickness, float start, float sweep, PcOverlayColor color) {
    PcOverlayLook *look;

    if (!(thickness > 0.0f) || !(sweep >= 0.0f) || !isfinite(start) ||
        (look = add(o, PC_OVERLAY_RING, place, diameter, diameter, color)) == NULL) {
        return -1;
    }
    look->thickness = fminf(thickness, diameter / 2.0f);
    look->start = start - floorf(start);
    look->sweep = fminf(sweep, 1.0f);
    return 0;
}

int pc_overlay_picture(PcOverlay *o, PcOverlayPlace place, float w, float h, const PcOverlayPicture *picture, PcOverlayColor color) {
    PcOverlayLook *look;

    if (picture->rgba == NULL || picture->w == 0 || picture->h == 0 ||
        (look = add(o, PC_OVERLAY_PICTURE, place, w, h, color)) == NULL) {
        return -1;
    }
    look->picture.rgba = picture->rgba;
    look->picture.w = picture->w;
    look->picture.h = picture->h;
    look->picture.version = picture->version;
    return 0;
}

static int pixels(float length, int shown_h) {
    int n = (int)lroundf(length * (float)shown_h);

    return n < 1 ? 1 : n;
}

void pc_overlay_item_rect(const PcOverlayItem *item, const PcOverlayRect *shown, PcOverlayRect *out) {
    int dx = (int)lroundf(item->place.x * (float)shown->h), dy = (int)lroundf(item->place.y * (float)shown->h);
    PcOverlayAnchor a = item->place.anchor;

    out->w = pixels(item->look.w, shown->h);
    out->h = pixels(item->look.h, shown->h);
    if (a == PC_OVERLAY_CENTRE) {
        out->x = shown->x + (shown->w - out->w) / 2 + dx;
        out->y = shown->y + (shown->h - out->h) / 2 + dy;
        return;
    }
    out->x = a == PC_OVERLAY_TOP_RIGHT || a == PC_OVERLAY_BOTTOM_RIGHT ? shown->x + shown->w - out->w - dx : shown->x + dx;
    out->y = a == PC_OVERLAY_BOTTOM_LEFT || a == PC_OVERLAY_BOTTOM_RIGHT ? shown->y + shown->h - out->h - dy : shown->y + dy;
}

/* the part of a pixel that lies inside an edge `d` pixels away from its centre (inside is negative) */
static float cover(float d) {
    return d <= -0.5f ? 1.0f : d >= 0.5f ? 0.0f : 0.5f - d;
}

static void put(u8 *p, PcOverlayColor c, float coverage) {
    float a = coverage * (float)c.a / 255.0f;

    p[0] = (u8)(a * (float)c.r + 0.5f);
    p[1] = (u8)(a * (float)c.g + 0.5f);
    p[2] = (u8)(a * (float)c.b + 0.5f);
    p[3] = (u8)(a * 255.0f + 0.5f);
}

/* --- text --- */

typedef struct {
    PcOverlayColor color;
    int w, h;
    u8 *rgba;
    float scale; /* pixels per font unit */
    float x;     /* the letter's left edge, font units */
} Pen;

/* one straight piece with round ends. Where strokes meet, the larger coverage wins, so a joint is not drawn twice. */
static void line(const Pen *pen, float ax, float ay, float bx, float by) {
    float r = STROKE * pen->scale, dx, dy, len2;
    int x, y, x0, x1, y0, y1;

    ax = (ax + pen->x + STROKE) * pen->scale;
    bx = (bx + pen->x + STROKE) * pen->scale;
    ay = (ay + STROKE) * pen->scale;
    by = (by + STROKE) * pen->scale;
    dx = bx - ax;
    dy = by - ay;
    len2 = dx * dx + dy * dy;
    x0 = (int)fmaxf(floorf(fminf(ax, bx) - r - 1.0f), 0.0f);
    y0 = (int)fmaxf(floorf(fminf(ay, by) - r - 1.0f), 0.0f);
    x1 = (int)fminf(ceilf(fmaxf(ax, bx) + r + 1.0f), (float)pen->w);
    y1 = (int)fminf(ceilf(fmaxf(ay, by) + r + 1.0f), (float)pen->h);
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float px = (float)x + 0.5f - ax, py = (float)y + 0.5f - ay;
            float t = len2 > 0.0f ? fminf(fmaxf((px * dx + py * dy) / len2, 0.0f), 1.0f) : 0.0f;
            float c = cover(hypotf(px - t * dx, py - t * dy) - r);
            u8 *p = pen->rgba + ((size_t)y * (size_t)pen->w + (size_t)x) * 4;
            u8 q[4];

            put(q, pen->color, c);
            if (q[3] > p[3]) {
                memcpy(p, q, 4);
            }
        }
    }
}

static void curve(const Pen *pen, const float a[2], const float control[2], const float b[2]) {
    float x = a[0], y = a[1];
    int i;

    for (i = 1; i <= CURVE_STEPS; i++) {
        float t = (float)i / CURVE_STEPS, s = 1.0f - t;
        float nx = s * s * a[0] + 2.0f * s * t * control[0] + t * t * b[0], ny = s * s * a[1] + 2.0f * s * t * control[1] + t * t * b[1];

        line(pen, x, y, nx, ny);
        x = nx;
        y = ny;
    }
}

static void point(const char *s, float out[2]) {
    out[0] = (float)(s[0] - 'A');
    out[1] = (float)(s[1] - 'A');
}

static void stroke(const Pen *pen, const char *s, int n, int curved) {
    float from[2], mid[2], to[2];
    int i;

    point(s, from);
    for (i = 1; i < n; i++) {
        point(s + 2 * i, to);
        if (curved && i < n - 1) {
            memcpy(mid, to, sizeof(mid));
            point(s + 2 * (i + 1), to);
            if (i + 1 < n - 1) {
                to[0] = (to[0] + mid[0]) / 2.0f;
                to[1] = (to[1] + mid[1]) / 2.0f;
            }
            curve(pen, from, mid, to);
            if (i + 1 == n - 1) {
                return;
            }
        } else {
            line(pen, from[0], from[1], to[0], to[1]);
        }
        memcpy(from, to, sizeof(from));
    }
}

static void draw_text(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    Pen pen = {look->color, w, h, rgba, look->h * (float)shown_h / PC_OVERLAY_FONT_LINE, 0.0f};
    const char *c;

    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    for (c = look->text; *c != 0; c++) {
        const char *glyph = pc_overlay_glyph(*c), *s = glyph;

        while (*s != 0) {
            int curved = *s == '~', n;

            s += curved;
            n = (int)strcspn(s, " ");
            stroke(&pen, s, n / 2, curved);
            s += n;
            s += *s == ' ';
        }
        pen.x += (float)(glyph_width(glyph) + LETTER_GAP);
    }
}

/* --- the other kinds --- */

static float box_distance(const PcOverlayLook *look, int shown_h, int w, int h, float x, float y) {
    float hw = (float)w / 2.0f, hh = (float)h / 2.0f, r = fminf(look->radius * (float)shown_h, fminf(hw, hh));
    float dx = fabsf(x - hw) - (hw - r), dy = fabsf(y - hh) - (hh - r);

    return hypotf(fmaxf(dx, 0.0f), fmaxf(dy, 0.0f)) + fminf(fmaxf(dx, dy), 0.0f) - r;
}

static float ring_coverage(const PcOverlayLook *look, int shown_h, int w, float x, float y) {
    float r = (float)w / 2.0f, inner = r - look->thickness * (float)shown_h, d, c;
    float a0 = look->start * TURN, a1 = (look->start + look->sweep) * TURN, past_start, before_end;

    x -= r;
    y -= r;
    d = hypotf(x, y);
    c = cover(d - r) * (inner > 0.0f ? cover(inner - d) : 1.0f);
    if (look->sweep >= 1.0f || c == 0.0f) {
        return c;
    }
    if (look->sweep <= 0.0f) {
        return 0.0f;
    }
    /* signed distances to the lines through the centre at both ends, positive on the ring's side */
    past_start = sinf(a0) * y + cosf(a0) * x;
    before_end = -(sinf(a1) * y + cosf(a1) * x);
    return c * cover(-(look->sweep <= 0.5f ? fminf(past_start, before_end) : fmaxf(past_start, before_end)));
}

/* the average of the picture under one output pixel: whole texels when enlarged, no shimmer when reduced */
static void picture_pixel(const PcOverlayLook *look, int w, int h, int x, int y, u8 *out) {
    const PcOverlayPicture *pic = &look->picture;
    float sx = (float)pic->w / (float)w, sy = (float)pic->h / (float)h;
    float x0 = (float)x * sx, x1 = x0 + sx, y0 = (float)y * sy, y1 = y0 + sy, sum[4] = {0}, area = 0.0f;
    const u8 tint[4] = {look->color.r, look->color.g, look->color.b, look->color.a};
    u32 tx, ty;
    int i;

    for (ty = (u32)y0; ty < pic->h && (float)ty < y1; ty++) {
        float part_h = fminf(y1, (float)ty + 1.0f) - fmaxf(y0, (float)ty);

        for (tx = (u32)x0; tx < pic->w && (float)tx < x1; tx++) {
            float part = part_h * (fminf(x1, (float)tx + 1.0f) - fmaxf(x0, (float)tx));
            const u8 *p = pic->rgba + ((size_t)ty * pic->w + tx) * 4;

            area += part;
            for (i = 0; i < 4; i++) {
                sum[i] += part * (i < 3 ? (float)p[i] * (float)p[3] / 255.0f : (float)p[3]);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        float v = area > 0.0f ? sum[i] / area * (float)tint[3] / 255.0f : 0.0f;

        out[i] = (u8)((i < 3 ? v * (float)tint[i] / 255.0f : v) + 0.5f);
    }
}

void pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    int x, y;

    if (look->kind == PC_OVERLAY_TEXT) {
        draw_text(look, shown_h, w, h, rgba);
        return;
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, rgba += 4) {
            float cx = (float)x + 0.5f, cy = (float)y + 0.5f;

            if (look->kind == PC_OVERLAY_PICTURE) {
                picture_pixel(look, w, h, x, y, rgba);
            } else {
                put(rgba, look->color, look->kind == PC_OVERLAY_RING ? ring_coverage(look, shown_h, w, cx, cy)
                                                                     : cover(box_distance(look, shown_h, w, h, cx, cy)));
            }
        }
    }
}
