/* The Vulkan presenter on the SDL window (video_vk.h). SDL gives the surface, src/pc/gpu/vk/present.c does the rest. */
#include "video_vk.h"

#include <SDL3/SDL_vulkan.h>

#include <stdio.h>
#include <stdlib.h>

struct PcVideoVk {
    SDL_Window *window;
    VkPresentConfig config;
    VkPresent *present;
    u32 steady;     /* pictures since the last restart */
    const PcOverlay *overlay;
};

static int preferred;

void pc_video_vk_prefer(int on) {
    preferred = on != 0;
}

#ifdef _WIN32
void pc_win_vk_no_dialogs(void);    /* src/pc/win/vk_loader_win.c */
#endif

int pc_video_vk_wanted(void) {
    const char *v = getenv("MML_VK_PRESENT");
    int wanted = preferred || (v != NULL && *v != '\0' && SDL_strcmp(v, "0") != 0);

#ifdef _WIN32
    if (wanted) {
        pc_win_vk_no_dialogs();     /* here, because SDL opens the loader before us, when it makes the window */
    }
#endif
    return wanted;
}

static int make_surface(void *user, void *instance, uint64_t *surface) {
    VkSurfaceKHR made = 0;

    if (!SDL_Vulkan_CreateSurface(user, (VkInstance)instance, NULL, &made)) {
        return 0;
    }
    *surface = (uint64_t)made;
    return 1;
}

VkPresentFit pc_video_vk_fit(SDL_RendererLogicalPresentation fit) {
    return fit == SDL_LOGICAL_PRESENTATION_INTEGER_SCALE ? VKPRESENT_FIT_INTEGER
           : fit == SDL_LOGICAL_PRESENTATION_STRETCH ? VKPRESENT_FIT_STRETCH : VKPRESENT_FIT_ASPECT;
}

PcVideoVk *pc_video_vk_open(SDL_Window *window, SDL_ScaleMode filter, SDL_RendererLogicalPresentation fit, char *err, size_t err_size) {
    PcVideoVk *vk = calloc(1, sizeof(*vk));
    Uint32 count = 0;

    if (vk == NULL) {
        snprintf(err, err_size, "out of memory");
        return NULL;
    }
    vk->window = window;
    vk->steady = PC_VIDEO_VK_STEADY;
    vk->config.extensions = SDL_Vulkan_GetInstanceExtensions(&count);
    vk->config.extension_count = count;
    vk->config.make_surface = make_surface;
    vk->config.user = window;
    vk->config.fit = pc_video_vk_fit(fit);
    vk->config.smooth = filter == SDL_SCALEMODE_LINEAR;
    if (vk->config.extensions == NULL) {
        snprintf(err, err_size, "%s", SDL_GetError());
        free(vk);
        return NULL;
    }
    vk->present = vkpresent_open(&vk->config, err, err_size);
    if (vk->present == NULL) {
        free(vk);
        return NULL;
    }
    return vk;
}

/* after a loss: 0 with a new presenter on the same window, or -1 */
static int restart(PcVideoVk *vk, char *err, size_t err_size) {
    char why[256];

    snprintf(why, sizeof(why), "%s", vkpresent_error(vk->present));
    vkpresent_close(vk->present);
    vk->present = NULL;
    if (vk->steady < PC_VIDEO_VK_STEADY) {
        snprintf(err, err_size, "%s, again", why);
        return -1;
    }
    vk->present = vkpresent_open(&vk->config, err, err_size);
    if (vk->present == NULL) {
        return -1;
    }
    vk->steady = 0;
    fprintf(stderr, "pc_game: Vulkan: %s; started again on %s\n", why, vkpresent_device_name(vk->present));
    return 0;
}

/* the picture from memory, or (area) the game's own from the Vulkan GPU */
static int take(PcVideoVk *vk, const u8 *rgb, u32 w, u32 h, const PcVideoArea *area, u32 ww, u32 wh) {
    return area != NULL ? vkpresent_draw_vram(vk->present, rgb, area->step, area->x, area->y, w, h, ww, wh)
                        : vkpresent_draw(vk->present, rgb, w, h, ww, wh);
}

int pc_video_vk_draw(PcVideoVk *vk, const u8 *rgb, u32 w, u32 h, const PcVideoArea *area, int redraw, char *err, size_t err_size) {
    int ww = 0, wh = 0;

    if (!SDL_GetWindowSizeInPixels(vk->window, &ww, &wh) || (SDL_GetWindowFlags(vk->window) & SDL_WINDOW_MINIMIZED) != 0) {
        ww = wh = 0;
    }
    /* A new presenter has no direct picture. After a restart take the
     * saved RGB at original size, even if the game has queued another area. */
    if (redraw) area = NULL;
    if ((redraw && vkpresent_direct(vk->present)
             ? vkpresent_redraw(vk->present, (u32)ww, (u32)wh)
             : take(vk, rgb, w, h, area, (u32)ww, (u32)wh)) == 0) {
        return 0;
    }
    if (restart(vk, err, err_size) != 0) {
        return -1;
    }
    if (take(vk, rgb, w, h, area, (u32)ww, (u32)wh) != 0) {
        snprintf(err, err_size, "%s", vkpresent_error(vk->present));
        return -1;
    }
    return 0;
}

void pc_video_vk_overlay(PcVideoVk *vk, const PcOverlay *overlay) {
    vk->overlay = overlay;
}

u32 pc_video_vk_direct(const PcVideoVk *vk) {
    return vkpresent_direct(vk->present);
}

u32 pc_video_vk_between(const PcVideoVk *vk) {
    return vkpresent_between(vk->present);
}

const u8 *pc_video_vk_shown(PcVideoVk *vk, u32 *w, u32 *h) {
    return vkpresent_test_shown(vk->present, w, h);
}

int pc_video_vk_show(PcVideoVk *vk, char *err, size_t err_size) {
    vkpresent_overlay(vk->present, vk->overlay);    /* each time: a restart made a new presenter */
    if (vkpresent_show(vk->present) < 0) {
        return restart(vk, err, err_size) == 0 ? 1 : -1;
    }
    if (vk->steady < PC_VIDEO_VK_STEADY) {
        vk->steady++;
    }
    return 0;
}

const char *pc_video_vk_device(const PcVideoVk *vk) {
    return vkpresent_device_name(vk->present);
}

void pc_video_vk_close(PcVideoVk *vk) {
    if (vk != NULL) {
        vkpresent_close(vk->present);
        free(vk);
    }
}
