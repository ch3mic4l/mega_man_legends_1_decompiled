#ifndef PC_VK_DITHER_H
#define PC_VK_DITHER_H

/* Per-vertex mode bit shared by lines and polygons (prim.frag). */
#define MODE_DITHER 64u

static inline int vk_dither_enabled(u32 mode, u32 scale, int scaled_pattern) {
    return (mode & 0x200u) != 0 && (scale == 1 || scaled_pattern);
}

#endif
