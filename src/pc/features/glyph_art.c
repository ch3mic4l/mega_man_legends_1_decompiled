/* The sharp button pictures (glyph_art.h). Everything is measured in the game's pixels, a cell being 12 high, and is asked for at each
 * drawn pixel's centre: how far it lies from an outline says how much of the pixel the shape covers. */
#include "glyph_art.h"
#include "overlay/overlay.h"

#include <math.h>
#include <string.h>

#define CELL 12.0f
#define MARGIN 0.2f     /* clear of the letters beside it */
#define RIM 0.7f        /* the dark edge that parts a picture from any box */
#define CLEAR 1.55f     /* a cap's letters keep this far from the cell's top and bottom: half a pixel of ground inside the rim */
#define SEGMENTS 400    /* the longest key name, its curves in pieces */
#define PIECES 8        /* straight pieces a bend */
#define UNITS 14.0f     /* a capital's height in the strokes' units */

typedef struct {
    float r, g, b;
} Colour;
typedef struct {
    float ax, ay, bx, by;
} Segment;
typedef struct {
    Segment line[SEGMENTS];
    int count;
    float width;        /* of the whole text, in the strokes' units */
    float sx, sy, x, y; /* units to pixels, and the text's top left corner */
} Text;

static const Colour dark = {16, 18, 24}, light = {236, 238, 244}, white = {255, 255, 255};
static const Colour green = {28, 138, 44}, red = {206, 36, 36}, blue = {28, 88, 214}, yellow = {250, 196, 24};
static const Colour pad = {34, 36, 46}, shape_red = {255, 92, 92}, shape_green = {64, 224, 160}, shape_blue = {128, 176, 255},
                    shape_pink = {255, 144, 220};

static float cover(float distance, float scale) {
    return fminf(fmaxf(0.5f - distance * scale, 0.0f), 1.0f);
}

static float rounded(float x, float y, float half_w, float half_h, float corner) {
    float dx = fabsf(x) - half_w + corner, dy = fabsf(y) - half_h + corner;

    return hypotf(fmaxf(dx, 0.0f), fmaxf(dy, 0.0f)) + fminf(fmaxf(dx, dy), 0.0f) - corner;
}

static float to_line(const Segment *s, float x, float y) {
    float dx = s->bx - s->ax, dy = s->by - s->ay, len2 = dx * dx + dy * dy;
    float t = len2 > 0.0f ? fminf(fmaxf(((x - s->ax) * dx + (y - s->ay) * dy) / len2, 0.0f), 1.0f) : 0.0f;

    return hypotf(x - s->ax - t * dx, y - s->ay - t * dy);
}

static void add(Text *t, float ax, float ay, float bx, float by) {
    if (t->count < SEGMENTS) t->line[t->count++] = (Segment){ax, ay, bx, by};
}

/* One stroke of the overlay's letters: straight, or with '~' a curve half-way between its inner points (overlay_font.c). */
static void stroke(Text *t, float pen, const char *s, int n, int curved) {
    float x = pen + (float)(s[0] - 'A'), y = (float)(s[1] - 'A');
    int i, k;

    for (i = 1; i < n; i++) {
        float mx = pen + (float)(s[2 * i] - 'A'), my = (float)(s[2 * i + 1] - 'A'), ex, ey, fx = x, fy = y;

        if (!curved || i == n - 1) {
            add(t, x, y, mx, my);
            x = mx;
            y = my;
            continue;
        }
        ex = pen + (float)(s[2 * i + 2] - 'A');
        ey = (float)(s[2 * i + 3] - 'A');
        if (i + 1 < n - 1) {
            ex = (ex + mx) / 2.0f;
            ey = (ey + my) / 2.0f;
        }
        for (k = 1; k <= PIECES; k++) {
            float p = (float)k / PIECES, q = 1.0f - p;
            float nx = q * q * fx + 2.0f * q * p * mx + p * p * ex, ny = q * q * fy + 2.0f * q * p * my + p * p * ey;

            add(t, x, y, nx, ny);
            x = nx;
            y = ny;
        }
        if (i + 1 == n - 1) return;
    }
}

static void lay(Text *t, const char *text, float gap) {
    float pen = 0.0f;
    int i;

    t->count = 0;
    for (; *text; text++) {
        const char *s = pc_overlay_strokes(*text);
        int first = t->count;
        float left = 1e9f, right = -1e9f;

        if (*s == 0) {
            pen += 4.0f;
            continue;
        }
        while (*s != 0) {
            int curved = *s == '~', n;

            s += curved;
            n = (int)strcspn(s, " ");
            stroke(t, pen, s, n / 2, curved);
            s += n;
            s += *s == ' ';
        }
        for (i = first; i < t->count; i++) {
            left = fminf(left, fminf(t->line[i].ax, t->line[i].bx));
            right = fmaxf(right, fmaxf(t->line[i].ax, t->line[i].bx));
        }
        for (i = first; i < t->count; i++) {
            t->line[i].ax += pen - left;
            t->line[i].bx += pen - left;
        }
        pen += right - left + gap;
    }
    t->width = fmaxf(pen - gap, 0.0f);
}

/* The text centred on `x`, capitals `high` from `top`, at most `wide` across; both measured through the strokes' middles, half a stroke
 * being `bold`. A letter that hangs below its line (p, g) moves the text up and makes it a little lower, clear of the cap's rim. */
static void fit(Text *t, float x, float top, float high, float wide, float bold) {
    float low = 0.0f;
    int i;

    for (i = 0; i < t->count; i++) low = fmaxf(low, fmaxf(t->line[i].ay, t->line[i].by));
    t->sy = low > 0.0f ? fminf(high / UNITS, (CELL - 2.0f * (CLEAR + bold)) / low) : high / UNITS;
    t->sx = t->width > 0.0f ? fminf(t->sy * 1.25f, wide / t->width) : t->sy;
    t->x = x - t->width * t->sx / 2.0f;
    t->y = fminf(top, CELL - CLEAR - bold - low * t->sy);
    for (i = 0; i < t->count; i++) {
        t->line[i].ax = t->x + t->line[i].ax * t->sx;
        t->line[i].bx = t->x + t->line[i].bx * t->sx;
        t->line[i].ay = t->y + t->line[i].ay * t->sy;
        t->line[i].by = t->y + t->line[i].by * t->sy;
    }
}

static float ink(const Text *t, float x, float y) {
    float near = 1e9f;
    int i;

    for (i = 0; i < t->count; i++) near = fminf(near, to_line(&t->line[i], x, y));
    return near;
}

/* an arrow pointing up, turned right `turns` times: a head and a broad stem */
static float arrow(float x, float y, int turns) {
    float head, stem;

    while (turns-- > 0) {
        float old = x;

        x = y;
        y = -old;
    }
    head = fmaxf((fabsf(x) * 0.78f - (y + 3.9f) * 0.625f), y - 0.1f);
    stem = fmaxf(fabsf(x) - 1.05f, fmaxf(-y - 0.5f, y - 3.7f));
    return fminf(head, stem);
}

/* the console's four shapes in their places in the font: Circle, Triangle, Cross, Square */
static float shape(int which, float x, float y) {
    static const Segment cross[2] = {{-2.3f, -2.3f, 2.3f, 2.3f}, {-2.3f, 2.3f, 2.3f, -2.3f}};
    static const Segment triangle[3] = {{0.0f, -3.2f, 2.9f, 1.9f}, {2.9f, 1.9f, -2.9f, 1.9f}, {-2.9f, 1.9f, 0.0f, -3.2f}};
    static const Segment square[4] = {{-2.2f, -2.2f, 2.2f, -2.2f}, {2.2f, -2.2f, 2.2f, 2.2f}, {2.2f, 2.2f, -2.2f, 2.2f}, {-2.2f, 2.2f, -2.2f, -2.2f}};
    const Segment *s = which == 1 ? triangle : which == 2 ? cross : square;
    int i, n = which == 1 ? 3 : which == 2 ? 2 : 4;
    float near = 1e9f;

    if (which == 0) return fabsf(hypotf(x, y) - 2.7f);
    for (i = 0; i < n; i++) near = fminf(near, to_line(&s[i], x, y));
    return near;
}

static void over(Colour *c, Colour top, float a) {
    c->r += (top.r - c->r) * a;
    c->g += (top.g - c->g) * a;
    c->b += (top.b - c->b) * a;
}

static Colour face_colour(char letter) {
    return letter == 'A' ? green : letter == 'B' ? red : letter == 'X' ? blue : yellow;
}

void pc_glyph_sharp(const Glyph *glyph, const char *text, u32 w, u32 scale, u32 *rgba) {
    static const char *const shoulders[] = {"L1", "L2", "R1", "R2"}, directions[] = "^>v<";
    Text t = {0};
    float n = (float)scale, mid = (float)w / 2.0f, bold;
    int console = text == NULL && glyph->style == GLYPH_ORIGINAL && glyph->original < 4;
    int face = text == NULL && (glyph->style == GLYPH_FACE || console);
    char label[3] = {0};
    const char *turned = NULL;
    Colour fill = light, letter = dark;
    u32 px, py;

    if (text == NULL && !console) memcpy(label, glyph->style == GLYPH_ORIGINAL ? shoulders[glyph->original - 4] : glyph->label, 2);
    if (label[0] && !label[1]) turned = strchr(directions, label[0]);
    if (console) fill = pad;
    else if (face) fill = face_colour(label[0]);
    if (face && label[0] != 'Y') letter = white;
    if (console) letter = glyph->original == 0 ? shape_red : glyph->original == 1 ? shape_green : glyph->original == 2 ? shape_blue : shape_pink;
    bold = text != NULL ? 0.52f : face ? 0.8f : label[0] && label[1] ? 0.62f : 0.8f;   /* half a stroke */
    if (!console && !turned) {
        lay(&t, text != NULL ? text : label, text != NULL ? 3.6f : 3.9f);
        if (text != NULL) fit(&t, mid, 2.7f, 6.0f, (float)w - 2.0f * (MARGIN + RIM + 0.5f + bold), bold);
        else fit(&t, mid, 2.5f + bold, 7.0f - 2.0f * bold, face ? 4.6f : (float)w - 2.0f * (MARGIN + RIM + 0.45f + bold), bold);
    }
    for (py = 0; py < 12u * scale; py++) {
        for (px = 0; px < w * scale; px++) {
            float x = ((float)px + 0.5f) / n, y = ((float)py + 0.5f) / n, cx = x - mid, cy = y - CELL / 2.0f;
            float edge = face ? hypotf(cx, cy) - (CELL / 2.0f - MARGIN) : rounded(cx, cy, mid - MARGIN, CELL / 2.0f - 0.35f, 2.2f);
            float mark = console ? shape(glyph->original, cx, cy) - 0.62f
                                 : turned ? arrow(cx, cy, (int)(turned - directions)) : ink(&t, x, y) - bold;
            Colour c = console ? light : dark;

            over(&c, fill, cover(edge + RIM, n));
            over(&c, letter, cover(mark, n));
            *rgba++ = (u32)(c.r + 0.5f) | (u32)(c.g + 0.5f) << 8 | (u32)(c.b + 0.5f) << 16 | (u32)(cover(edge, n) * 255.0f + 0.5f) << 24;
        }
    }
}
