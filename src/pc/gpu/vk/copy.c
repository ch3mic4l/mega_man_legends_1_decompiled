#ifdef MML_VK
#include "prim.h"
#include "gpu_vk.h"

static u32 address(u32 x, u32 y) {
    return (y & 511u) * 1024u + (x & 1023u);
}

/* R4: read the live source, including earlier writes of this command. Each
 * destination occurs once, so we can also pack the result for a wrapped upload. */
void vk_copy_words(u16 *pixels, u16 *out, u32 src, u32 dst, u32 w, u32 h, u32 set, u32 check) {
    u32 x, y;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            u32 s = address(src + x, (src >> 16) + y);
            u32 d = address(dst + x, (dst >> 16) + y);

            if (!check || !(pixels[d] & 0x8000u)) {
                pixels[d] = (u16)(pixels[s] | (set << 15));
            }
            out[y * w + x] = pixels[d];
        }
    }
}

/* Any intervening draw invalidates the snapshot. Consecutive port reads
 * otherwise cost one readback for the entire transfer. */
u32 vk_read_word(VkReadPort *port) {
    u32 shift;

    if (!port->remaining) {
        return port->latch;
    }
    if (!port->valid) {
        if (!gpu_vk_read_vram(0, 0, 1024, 512, port->pixels)) {
            return port->latch;
        }
        port->valid = 1;
    }
    port->latch = 0;
    for (shift = 0; shift < 32 && port->remaining; shift += 16) {
        u32 i = port->index++;
        u32 pos = address(port->x + i % port->w, port->y + i / port->w);

        port->latch |= (u32)port->pixels[pos] << shift;
        port->remaining--;
    }
    return port->latch;
}
#else /* !MML_VK */
typedef int gpu_vk_copy_not_built;
#endif
