/* Sample the OT at frame top, before the bank change and key rotation. */
#include "between.h"
#include "runtime.h"
#include "gamedb.h"
#include "gpu_select.h"
#include "../../gpu/vk/framelist.h"
#include "../../cd/sha1.h"
#include <stdlib.h>

extern GameDB Display_buffers[];
extern u8 Game_work[], Frame_skip_put_env;
extern s32 Frame_prim_bank[], Frame_skip_scene_draw[], Frame_skip_draw_otag[], Camera_position_block[];
extern s16 Camera_view_angles[];

void pc_between_pass(unsigned ticks, bool measured_later) {
    static unsigned last;
    GameDB *db = &Display_buffers[g_scratch[0] & 1];
    PcInterpPass pass = {
        .stage = Game_work[0x50], .area = Game_work[0x51],
        .skip_scene_draw = *Frame_skip_scene_draw, .skip_draw_otag = *Frame_skip_draw_otag,
        .skip_put_env = Frame_skip_put_env, .prim_bank = *Frame_prim_bank, .menu = Game_work[0] != 3,
        .display_24bit = db->disp.isrgb24, .full_clear = db->draw.isbg &&
            db->draw.clip.w == 320 && db->draw.clip.h == 240,
        .eye = {Camera_position_block[0], Camera_position_block[1], Camera_position_block[2]},
        .yaw = Camera_view_angles[1], .pitch = Camera_view_angles[0], .vblanks = measured_later ? 2 : ticks - last
    };
    last = ticks;
    pc_between_frame(pass);
}

/* Test twins compare even the parts of the live colour image outside
 * the display rectangle. No private target is read on this path. */
bool pc_between_trace(unsigned pass) {
    unsigned scale = gpu_select_scale() * gpu_select_shrink();
    size_t bytes = sizeof(u32) * 1024 * 512 * scale * scale;
    char image[41], scratch[41];
    u32 *pixels = malloc(bytes);
    if (!pixels || !gpu_select_between_pixels(pixels, 1)) {
        free(pixels);
        return false;
    }
    pc_sha1_hex_of(pixels, bytes, image);
    pc_sha1_hex_of(g_scratch, sizeof g_scratch, scratch);
    free(pixels);
    return printf("between: pass %u image=%s scratch=%s\n", pass, image, scratch) > 0 && !fflush(stdout);
}

/* Explicit test readback only. Take the rectangle selected by the flip
 * which ended the replay, before the next frame top disarms it. */
bool pc_between_capture(FILE *out, unsigned pass) {
    const FrameListInfo *list = framelist_info(0);
    unsigned scale = gpu_select_scale() * gpu_select_shrink(), x = list->flip & 1023, y = (list->flip >> 10) & 511;
    if (gpu_select_mode() != GPU_SELECT_VULKAN || !scale || list->state != FRAMELIST_WHOLE ||
        x + 320 > 1024 || y + 240 > 512) return false;
    u32 header[] = {pass, list->number, scale, list->flip, gpu_select_between_ready() ? 1 : gpu_select_between_split() ? 2 : 0};
    if (fwrite(header, sizeof header, 1, out) != 1) return false;
    u32 *pixels = malloc(sizeof(u32) * 1024 * 512 * scale * scale);
    if (!pixels) return false;
    bool ok = true;
    for (unsigned n = 0; ok && n <= (header[4] == 1); ++n) {
        ok = gpu_select_between_pixels(pixels, !n);
        for (unsigned row = 0; ok && row < 240 * scale; ++row) {
            const u32 *line = pixels + ((y * scale + row) * 1024 + x) * scale;
            ok = fwrite(line, sizeof(u32), 320 * scale, out) == 320 * scale;
        }
    }
    free(pixels);
    return ok;
}
