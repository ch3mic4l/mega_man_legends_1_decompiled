#ifdef MML_VK
#include "prim.h"

/* R6: sort the positions, keep colours in command order. Weighted sums stay
 * non-negative, so integer division floors even a falling gradient. */
void vk_line_segment(Vtx a, Vtx b, u32 mode) {
    int reverse = a.x > b.x || (a.x == b.x && a.y > b.y);
    Vtx l = reverse ? b : a, r = reverse ? a : b;
    s32 dx = r.x - l.x, dy = r.y - l.y;
    s32 sign = dy < 0 ? -1 : 1;
    s32 height = dy * sign;
    s32 n = dx >= height ? dx : height;
    s32 i;

    if (!n) {
        vk_line_pixel(a, mode);
        return;
    }
    for (i = 0; i <= n; i++) {
        Vtx p = {0};

        if (dx >= height) {
            p.x = l.x + i;
            p.y = l.y + sign * ((height * (2 * i + 1) + n - 1) / (2 * n));
        } else {
            p.x = l.x + (2 * dx * i + n - 1) / (2 * n);
            p.y = l.y + sign * i;
        }
        p.r = (a.r * (n - i) + b.r * i) / n;
        p.g = (a.g * (n - i) + b.g * i) / n;
        p.b = (a.b * (n - i) + b.b * i) / n;
        vk_line_pixel(p, mode);
    }
}
#else /* !MML_VK */
typedef int gpu_vk_lines_not_built;
#endif
