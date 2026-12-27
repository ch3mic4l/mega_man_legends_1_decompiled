/* The overlay layer's list and its drawing (overlay.h). Shapes are drawn from their distance to the pixel's centre, which gives edges
 * smoothed over one pixel at any size. */
#include "overlay.h"

#include <math.h>
#include <string.h>

#define TURN 6.28318530717958647692f

void pc_overlay_clear(PcOverlay *o, const PcOverlayFont *font) {
    o->font = font;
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

static int letter(char c) {
    return c >= ' ' && c <= '~' ? c - ' ' : '?' - ' ';
}

/* a line's width in the game's pixels: up to the last letter's ink or its step, whichever is further */
static int line_width(const PcOverlayFont *font, const char *text) {
    int pen = 0, right = 0;

    for (; *text != 0; text++) {
        int c = letter(*text);

        if (pen + font->ink[c] > right) {
            right = pen + font->ink[c];
        }
        pen += font->advance[c];
        if (pen > right) {
            right = pen;
        }
    }
    return right;
}

float pc_overlay_text_width(const PcOverlayFont *font, float size, const char *text) {
    return size * (float)line_width(font, text) / PC_OVERLAY_CELL;
}

/* a text or window item: it is drawn again when the font is read anew */
static PcOverlayLook *add_styled(PcOverlay *o, PcOverlayKind kind, PcOverlayPlace place, float w, float h, PcOverlayColor color) {
    PcOverlayLook *look = add(o, kind, place, w, h, color);

    if (look != NULL) {
        look->font = o->font;
        look->font_version = o->font->version;
    }
    return look;
}

int pc_overlay_text(PcOverlay *o, PcOverlayPlace place, float size, PcOverlayColor color, const char *text) {
    size_t n = strlen(text);
    PcOverlayLook *look;

    if (o->font == NULL || o->font->version == 0 || n >= PC_OVERLAY_MAX_TEXT ||
        (look = add_styled(o, PC_OVERLAY_TEXT, place, pc_overlay_text_width(o->font, size, text), size, color)) == NULL) {
        return -1;
    }
    memcpy(look->text, text, n);
    return 0;
}

int pc_overlay_window(PcOverlay *o, PcOverlayPlace place, float w, float h) {
    const PcOverlayColor none = {255, 255, 255, 255};

    return o->font == NULL || o->font->version == 0 || add_styled(o, PC_OVERLAY_WINDOW, place, w, h, none) == NULL ? -1 : 0;
}

void pc_overlay_cross(PcOverlay *o, PcOverlayPlace place, int size, PcOverlayColor color) {
    float side = (float)(2 * size + 3) * PC_OVERLAY_GAME_PIXEL;

    if (color.a < 255) {
        /* One coverage mask so neither the centre nor the outline blends twice. */
        add(o, PC_OVERLAY_CROSS, place, side, side, color);
        return;
    }
    /* Keep the four opaque boxes in drawing order. Round their placement within the common square. */
    if (o->count > PC_OVERLAY_MAX_ITEMS - 4) return;
    for (int i = 0; i < 2; i++) {
        PcOverlayColor ink = i ? color : (PcOverlayColor){0, 0, 0, 255};
        float length = (float)(2 * size + 3 - 2 * i) * PC_OVERLAY_GAME_PIXEL;
        float width = (i ? 1 : 3) * PC_OVERLAY_GAME_PIXEL;
        if (pc_overlay_box(o, place, length, width, 0, ink) < 0) return;
        o->item[o->count - 1].look.cross_side = side;
        if (pc_overlay_box(o, place, width, length, 0, ink) < 0) return;
        o->item[o->count - 1].look.cross_side = side;
    }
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

static int inset(int side, int span) {
    return (side - span) / 2;
}

void pc_overlay_item_rect(const PcOverlayItem *item, const PcOverlayRect *shown, PcOverlayRect *out) {
    int dx = (int)lroundf(item->place.x * (float)shown->h), dy = (int)lroundf(item->place.y * (float)shown->h);
    PcOverlayAnchor a = item->place.anchor;

    out->w = pixels(item->look.w, shown->h);
    out->h = pixels(item->look.h, shown->h);
    int w = out->w, h = out->h;
    if (item->look.cross_side > 0) {
        w = h = pixels(item->look.cross_side, shown->h);
    }
    if (a == PC_OVERLAY_CENTRE) {
        out->x = shown->x + (shown->w - w) / 2 + dx;
        out->y = shown->y + (shown->h - h) / 2 + dy;
    } else {
        out->x = a == PC_OVERLAY_TOP_RIGHT || a == PC_OVERLAY_BOTTOM_RIGHT ? shown->x + shown->w - w - dx : shown->x + dx;
        out->y = a == PC_OVERLAY_BOTTOM_LEFT || a == PC_OVERLAY_BOTTOM_RIGHT ? shown->y + shown->h - h - dy : shown->y + dy;
    }
    out->x += inset(w, out->w);
    out->y += inset(h, out->h);
}

/* the part of a pixel that lies inside an edge `d` pixels away from its centre (inside is negative) */
static float cover(float d) {
    return d <= -0.5f ? 1.0f : d >= 0.5f ? 0.0f : 0.5f - d;
}

static void put(u8 p[4], PcOverlayColor c, float coverage) {
    float a = coverage * (float)c.a / 255.0f;

    p[0] = (u8)(a * (float)c.r + 0.5f);
    p[1] = (u8)(a * (float)c.g + 0.5f);
    p[2] = (u8)(a * (float)c.b + 0.5f);
    p[3] = (u8)(a * 255.0f + 0.5f);
}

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
static void picture_pixel(const PcOverlayPicture *pic, PcOverlayColor color, int w, int h, int x, int y, u8 *out) {
    float sx = (float)pic->w / (float)w, sy = (float)pic->h / (float)h;
    float x0 = (float)x * sx, x1 = x0 + sx, y0 = (float)y * sy, y1 = y0 + sy, sum[4] = {0}, area = 0.0f;
    const u8 tint[4] = {color.r, color.g, color.b, color.a};
    u32 tx, ty;
    int i;

    for (ty = (u32)y0; ty < pic->h && (float)ty < y1; ty++) {
        float part_h = fminf(y1, (float)ty + 1.0f) - fmaxf(y0, (float)ty);

        for (tx = (u32)x0; tx < pic->w && (float)tx < x1; tx++) {
            float part = part_h * (fminf(x1, (float)tx + 1.0f) - fmaxf(x0, (float)tx));
            const u8 *p = pic->rgba + ((size_t)ty * pic->w + tx) * 4;

            area += part;
            for (i = 0; i < 4; i++) {
                /* PS1-layout: a pixel buffer, R, G, B and A at 0 to 3, not a record */
                sum[i] += part * (i < 3 ? (float)p[i] * (float)p[3] / 255.0f : (float)p[3]);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        float v = area > 0.0f ? sum[i] / area * (float)tint[3] / 255.0f : 0.0f;

        out[i] = (u8)((i < 3 ? v * (float)tint[i] / 255.0f : v) + 0.5f);
    }
}

/* the texel under one output pixel (picture_pixel's own bounds), if all it covers are alike and at most four; else NULL */
static const u8 *one_texel(const PcOverlayPicture *pic, float x0, float x1, float y0, float y1) {
    const u8 *first = NULL;
    int others = 0;
    u32 tx, ty;

    for (ty = (u32)y0; ty < pic->h && (float)ty < y1; ty++) {
        for (tx = (u32)x0; tx < pic->w && (float)tx < x1; tx++) {
            const u8 *p = pic->rgba + ((size_t)ty * pic->w + tx) * 4;

            if (first == NULL) {
                first = p;
            } else if (++others > 3 || memcmp(p, first, 4) != 0) {
                return NULL;
            }
        }
    }
    return first;
}

/* Nearly every pixel of a line of text lies on one clear or one opaque texel, and its average is that texel: a prompt at 3840 x 2160 took
 * 5 to 12 ms of the picture it appears in. An opaque texel times an opaque colour is never nearer than 1/510 to a half, far more than the
 * average of four can be off by, so both ways round alike; anything else is averaged. */
static void draw_picture(const PcOverlayPicture *pic, PcOverlayColor color, int w, int h, u8 *rgba) {
    /* byte buffer p: a texel's R, G, B and A */
    /* byte buffer rgba: the pixels to fill, R, G, B and A */
    const float sx = (float)pic->w / (float)w, sy = (float)pic->h / (float)h;
    int x, y;

    for (y = 0; y < h; y++) {
        const float y0 = (float)y * sy;

        for (x = 0; x < w; x++, rgba += 4) {
            const float x0 = (float)x * sx;
            const u8 *p = one_texel(pic, x0, x0 + sx, y0, y0 + sy);

            if (p != NULL && p[3] == 0) {
                memset(rgba, 0, 4);
            } else if (p != NULL && p[3] == 255 && color.a == 255) {
                rgba[0] = (u8)((2u * p[0] * color.r + 255u) / 510u);
                rgba[1] = (u8)((2u * p[1] * color.g + 255u) / 510u);
                rgba[2] = (u8)((2u * p[2] * color.b + 255u) / 510u);
                rgba[3] = 255;
            } else {
                picture_pixel(pic, color, w, h, x, y, rgba);
            }
        }
    }
}

/* A line of text put together in the game's pixels, one cell after the other as the game does. The pixels last until the next call. */
static PcOverlayPicture line_picture(const PcOverlayFont *font, const char *text) {
    static u8 packed[PC_OVERLAY_CELL * PC_OVERLAY_CELL * PC_OVERLAY_MAX_TEXT * 4];
    int width = line_width(font, text), pen = 0, x, y;

    memset(packed, 0, sizeof(packed));
    for (; *text != 0; text++) {
        int c = letter(*text);

        for (y = 0; y < PC_OVERLAY_CELL; y++) {
            for (x = 0; x < font->ink[c]; x++) {
                if (font->cell[c][y][x] != 0) {
                    memcpy(packed + (y * width + pen + x) * 4, font->palette[font->cell[c][y][x]], 4);
                }
            }
        }
        pen += font->advance[c];
    }
    return (PcOverlayPicture){packed, (u32)width, PC_OVERLAY_CELL, 0};
}

/* one of the game's 5-bit colours as 8 bits, as the picture has them (pc_display_rgb) */
static u8 wide(u32 v) {
    return (u8)(v << 3 | v >> 2);
}

static PcOverlayColor flat_color(const u8 *c) {
    /* PS1-layout: a colour's bytes R, G and B at 0 to 2 (font->window), not a record */
    return (PcOverlayColor){wide(c[0] >> 3), wide(c[1] >> 3), wide(c[2] >> 3), 255};
}

int pc_overlay_item_inside(const PcOverlayLook *look, int shown_h, int w, int h, PcOverlayInside *out) {
    int frame = pixels(PC_OVERLAY_GAME_PIXEL, shown_h);

    if (look->kind != PC_OVERLAY_WINDOW || w <= 2 * frame || h <= 2 * frame) {
        return 0;
    }
    out->area = (PcOverlayRect){frame, frame, w - 2 * frame, h - 2 * frame};
    out->added = flat_color(look->font->window);
    out->taken = flat_color(look->font->window + 3);
    return 1;
}

void pc_overlay_inside_mix(const PcOverlayInside *inside, u8 *rgba, size_t count) {
    const u8 taken[3] = {inside->taken.r >> 3, inside->taken.g >> 3, inside->taken.b >> 3};
    const u8 added[3] = {inside->added.r >> 3, inside->added.g >> 3, inside->added.b >> 3};
    int i;

    for (; count > 0; count--, rgba += 4) {
        for (i = 0; i < 3; i++) {
            u32 v = rgba[i] >> 3;

            rgba[i] = wide(((v > taken[i] ? v - taken[i] : 0u) + added[i]) >> 1);
        }
        /* PS1-layout: a pixel buffer, R, G, B and A at 0 to 3, not a record */
        rgba[3] = 255;
    }
}

/* A window's frame, one of the game's pixels wide, each edge shaded from corner to corner. Its inside stays empty (pc_overlay_item_inside). */
static void draw_window(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    const u8 *edge = look->font->edges;
    int frame = pixels(PC_OVERLAY_GAME_PIXEL, shown_h), x, y;

    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, rgba += 4) {
            /* the edge this pixel belongs to, and the way along it */
            int top = y < frame, bottom = y >= h - frame, left = x < frame, right = x >= w - frame;
            float along = top || bottom ? ((float)x + 0.5f) / (float)w : ((float)y + 0.5f) / (float)h;

            if (top || bottom || left || right) {
                /* PS1-layout: font->edges, 4 edges of 4 corner bytes, not a record */
                const u8 *e = edge + 4 * (top ? 0 : bottom ? 1 : left ? 2 : 3);
                int a = top || bottom ? 1 : 2; /* the corner at the edge's other end: right of the first, or below it */
                /* PS1-layout: one edge's corner bytes, not a record */
                float grey = (float)e[0] + ((float)e[a] - (float)e[0]) * along;

                /* PS1-layout: a pixel buffer, R, G, B and A at 0 to 3, not a record */
                rgba[0] = rgba[1] = rgba[2] = (u8)(grey + 0.5f);
                rgba[3] = 255;
            }
        }
    }
}

static int in_span(int pos, int side, int span) {
    int start = inset(side, span);
    return pos >= start && pos < start + span;
}

void pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    int x, y;

    if (look->kind == PC_OVERLAY_TEXT) {
        const PcOverlayPicture line = line_picture(look->font, look->text);

        draw_picture(&line, look->color, w, h, rgba);
        return;
    }
    if (look->kind == PC_OVERLAY_WINDOW) {
        draw_window(look, shown_h, w, h, rgba);
        return;
    }
    if (look->kind == PC_OVERLAY_CROSS) {
        int edge = pixels(3 * PC_OVERLAY_GAME_PIXEL, shown_h);
        int stroke = pixels(PC_OVERLAY_GAME_PIXEL, shown_h);
        int units = (int)lroundf(look->w * PC_OVERLAY_GAME_LINES);
        int length = pixels((units - 2) * PC_OVERLAY_GAME_PIXEL, shown_h);
        PcOverlayColor black = {0, 0, 0, look->color.a};

        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++, rgba += 4) {
                int ink = (in_span(x, w, stroke) && in_span(y, h, length)) ||
                          (in_span(y, h, stroke) && in_span(x, w, length));
                int near = in_span(x, w, edge) || in_span(y, h, edge);
                put(rgba, ink ? look->color : black, near ? 1.0f : 0.0f);
            }
        }
        return;
    }
    if (look->kind == PC_OVERLAY_PICTURE) {
        draw_picture(&look->picture, look->color, w, h, rgba);
        return;
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, rgba += 4) {
            float cx = (float)x + 0.5f, cy = (float)y + 0.5f;

            put(rgba, look->color, look->kind == PC_OVERLAY_RING ? ring_coverage(look, shown_h, w, cx, cy)
                                                                 : cover(box_distance(look, shown_h, w, h, cx, cy)));
        }
    }
}
