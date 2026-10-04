/* The display area as RGB (display.h). */
#include "display.h"

#include "gpu_soft.h"

static const u16 widths[4] = {256, 320, 512, 640};

void pc_display_area(PcDisplayArea *out) {
    GpuSoftDisplay d;

    gpu_soft_display(&d);
    out->x = d.start_x;
    out->y = d.start_y;
    out->w = (d.mode & 0x40u) != 0 ? 368 : widths[d.mode & 3u];
    out->h = (d.mode & 0x24u) == 0x24u ? 480 : 240;     /* 480 lines needs the vertical resolution bit (2) and the interlace bit (5) */
    out->depth24 = (d.mode >> 4) & 1u;
    out->blank = d.display_off;
}

static u8 expand5(u32 c) {
    return (u8)((c << 3) | (c >> 2));
}

size_t pc_display_rgb(const u16 *vram, const PcDisplayArea *a, u8 *rgb, size_t size) {
    size_t total = (size_t)a->w * a->h * 3;
    u32 row, col;
    u8 *p = rgb;

    if (size < total) {
        return 0;
    }
    if (a->blank) {
        for (row = 0; row < total; row++) {
            rgb[row] = 0;
        }
        return total;
    }
    for (row = 0; row < a->h; row++) {
        const u16 *line = vram + (size_t)((a->y + row) % GPU_SOFT_VRAM_H) * GPU_SOFT_VRAM_W;

        if (!a->depth24) {
            for (col = 0; col < a->w; col++) {
                u32 px = line[(a->x + col) % GPU_SOFT_VRAM_W];

                *p++ = expand5(px & 31u);
                *p++ = expand5((px >> 5) & 31u);
                *p++ = expand5((px >> 10) & 31u);
            }
        } else {
            /* byte i of the row is the low (even i) or high (odd i) half of halfword x + i / 2 */
            for (col = 0; col < a->w * 3u; col++) {
                u32 hw = line[(a->x + col / 2u) % GPU_SOFT_VRAM_W];

                *p++ = (u8)((col & 1u) != 0 ? hw >> 8 : hw);
            }
        }
    }
    return total;
}
