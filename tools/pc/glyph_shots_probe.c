/* Linked into a copy of pc_game by tools/pc/glyph_shots.py: the device a player would hold, so that a run without hardware shows the button
 * pictures of a gamepad or the names of a keyboard and mouse. GLYPH_DEVICE is a list PASS:DEVICE,... (pad, key or mouse), in rising order of
 * the passes: from each pass on that one is the device used last. The log names each list of pictures the renderer is given. Any other text ends the run. */
#include "common.h"
#include "pad_sdl.h"
#include "features/glyphs.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void __real_pc_glyph_refresh(void);
void __wrap_pc_glyph_refresh(void);
PcDevice __wrap_pc_pad_sdl_device(SDL_GamepadType *type);

/* Which pictures the renderer is told of, for the log: a run without them prints none. */
void __real_vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint);
void __wrap_vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint);
void __wrap_vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint) {
    if (count != 0) printf("GLYPH_PICTURES %u layout %d\n", count, (int)pc_glyph_layout());
    __real_vkback_pictures(list, count, paint);
}

static PcDevice now = PC_DEVICE_NONE;
static const char *rest;
static unsigned long passes;

/* The game calls it once a pass (on_feature_pass). */
void __wrap_pc_glyph_refresh(void) {
    static const struct { const char *name; PcDevice device; } devices[] = {
        {"pad", PC_DEVICE_PAD}, {"key", PC_DEVICE_KEY}, {"mouse", PC_DEVICE_MOUSE}};

    if (!passes++) rest = getenv("GLYPH_DEVICE");
    while (rest && *rest) {
        char *end;
        unsigned long at = strtoul(rest, &end, 10);
        size_t i, n;

        if (end == rest || *end != ':') goto wrong;
        if (at > passes) break;
        n = strcspn(++end, ",");
        for (i = 0; i < SDL_arraysize(devices); i++)
            if (strlen(devices[i].name) == n && !memcmp(devices[i].name, end, n)) break;
        if (i == SDL_arraysize(devices)) goto wrong;
        now = devices[i].device;
        printf("GLYPH_DEVICE %s from pass %lu\n", devices[i].name, passes);
        rest = end + n + (end[n] == ',');
    }
    __real_pc_glyph_refresh();
    return;
wrong:
    fprintf(stderr, "GLYPH_DEVICE: not PASS:pad|key|mouse,...: %s\n", rest);
    exit(2);
}

PcDevice __wrap_pc_pad_sdl_device(SDL_GamepadType *type) {
    *type = SDL_GAMEPAD_TYPE_XBOX360;
    return now;
}
