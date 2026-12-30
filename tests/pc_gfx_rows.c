/* Driver of tests/test_gfx_rows.py: the rows Renderer and Resolution (src/pc/features/renderer_opt.c, render_scale.c) over the real option
 * table, with a made-up graphics device in place of the switch between the renderers. The device is as the environment says: NO_VULKAN (the
 * build has none), DEVICE=none (no driver), DEVICE=crash (the driver ends the program), DEVICE=fatal (the program's own fatal error), ROOM=N
 * (memory for scale N at most). The steps are the arguments, run in order; each prints what the comment beside it says. */
#include "../src/pc/features/renderer_opt.h"
#include "../src/pc/features/fsr1/fsr1.h"
#include "../src/pc/features/fix_flicker/fix_flicker.h"
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/features/steady_models.h"
#include "../src/pc/features/precise/lookup.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/vk/vk_backend.h"
#include "../src/pc/gte/gte_state.h"
#include "runtime.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 ps1ram[PS1_RAM_SIZE];

static GpuSelectMode mode;
static u32 scale = 1, shrink = 1, asks;
static int wrap = 1;
static GpuModeChanged mode_changed;

static int is(const char *name, const char *value) {
    const char *v = getenv(name);

    return v != NULL && strcmp(v, value) == 0;
}

int vkback_built(void) { return getenv("NO_VULKAN") == NULL; }
const char *vkback_device(void) { return "a made-up device"; }
GpuSelectMode gpu_select_mode(void) { return mode; }
u32 gpu_select_scale(void) { return mode == GPU_SELECT_VULKAN ? scale : 1; }
u32 gpu_select_shrink(void) { return mode == GPU_SELECT_VULKAN ? shrink : 1; }
void gpu_soft_set_offset_wrap(int on) { wrap = on; }

const u16 *gpu_select_vram(void) { return NULL; }

static int lookup;

/* the developers' switches --frame-list and --precise (renderer_opt.c); none of these tests gives them */
void gpu_select_framelist(int on, u32 every) { (void)on, (void)every; }
int pc_precise_lookup_enable(int on) { lookup = on; return 0; }
int pc_precise_lookup_use(PcPreciseUser user, int on) { (void)user; lookup = on; return 0; }
int pc_precise_lookup_on(void) { return lookup; }
void pc_precise_trace(u32 every) { (void)every; }
void pc_precise_lookup_report(FILE *out) { (void)out; }

/* what "Steady models" does with polygons: none is drawn here */
int pc_precise_enabled;
void pc_precise_clear(void) {}
const PcVertex *pc_precise_vertex(u32 id) { (void)id; return NULL; }
const PcPreciseStats *pc_precise_lookup_stats(void) { static const PcPreciseStats none; return &none; }
uint32_t pc_gte_divide(uint32_t h, uint32_t sz3, int *overflow) { (void)h, (void)sz3; *overflow = 1; return 0; }
void gpu_select_layers(int enabled) { (void)enabled; }
void gpu_select_draw_exact(GpuSelectExactFn fn, void *user) { (void)fn, (void)user; }
void gpu_select_on_history_reset(GpuHistoryReset forget) { (void)forget; }
void gpu_select_reset_history(void) {}
void gpu_select_restart_lists(void) {}
int gpu_select_inputs_made(void) { return 0; }

/* FSR 2.3 and 3.1 (features/upscale/live.c): the drawn scale by the table's own rule, over a device that runs both */
int pc_upscale_edge(void) { return 0; }
int pc_upscale_scale(int to) {
    return mode == GPU_SELECT_VULKAN && pc_option(PC_OPT_UPSCALER) >= 2 ? pc_option_drawn_scale(pc_option(PC_OPT_UPSCALER_QUALITY), to) : to;
}
void vkback_exact_counts(u32 out[3]) { memset(out, 0, 3 * sizeof(*out)); }

void gpu_select_on_mode(GpuModeChanged changed) {
    mode_changed = changed;
    changed(mode);
}

int gpu_select_set_mode(GpuSelectMode to, u32 every, char *why, size_t size) {
    (void)every;
    printf("driver asked\n");
    fflush(stdout);
    if (is("DEVICE", "crash")) raise(SIGKILL);
    if (is("DEVICE", "fatal")) abort();
    if (is("DEVICE", "none") || !vkback_built()) {
        snprintf(why, size, "no device");
        return -1;
    }
    mode = to;
    if (mode_changed != NULL) mode_changed(mode);
    return 0;
}

/* as gpu_select.h says: without room for the larger picture of "Smooth edges" the scale comes without it */
int gpu_select_set_picture(u32 to, u32 larger, char *why, size_t size) {
    u32 room = getenv("ROOM") != NULL ? (u32)atoi(getenv("ROOM")) : 8;

    (void)why, (void)size;
    asks++;
    scale = to < room ? to : room;
    shrink = to * larger <= room ? larger : 1;
    return 0;
}

static PcOptionId row(const char *key) {
    int id = pc_option_find(key);

    if (id < 0) exit(3);
    return (PcOptionId)id;
}

static u32 vblank, passes;

int main(int argc, char **argv) {
    char text[256];
    int n = 0;
    char *own[40] = {argv[0]};
    int owns = 1;

    while (n + 1 < argc && strcmp(argv[n + 1], "--") != 0) n++;
    for (int i = 1; i <= n && owns < 39; i++) own[owns++] = argv[i];
    pc_renderer_opt_args(&owns, own);
    for (int i = 1; i < owns; i++) printf("left %s\n", own[i]);          /* the arguments the two features did not take */
    for (int i = n + 2; i < argc; i++) {
        const char *step = argv[i];

        if (strcmp(step, "set") == 0) {                                  /* KEY=VALUE stored, as the menu and the settings file do */
            if (pc_option_command(argv[++i], text, sizeof(text)) < 0) return fprintf(stderr, "%s\n", text), 3;
        } else if (strcmp(step, "start") == 0) {                         /* FILE or -: pc_main.c's order */
            const char *file = argv[++i];

            pc_fsr1_install();
            pc_fix_flicker_install();
            pc_steady_models_install();
            pc_renderer_opt_start(strcmp(file, "-") == 0 ? NULL : file);
            pc_option_start();
            pc_render_scale_start();
        } else if (strcmp(step, "pass") == 0) {                          /* N passes, a frame edge each */
            for (int p = atoi(argv[++i]); p > 0; p--) {
                pc_renderer_opt_pass();
                pc_render_scale_frame(++vblank);
                pc_steady_models_pass(++passes, 0);
            }
        } else if (strcmp(step, "window") == 0) {                        /* W H of the picture in the window, then a frame edge */
            u32 w = (u32)atoi(argv[++i]);

            pc_render_scale_window(w, (u32)atoi(argv[++i]));
            pc_render_scale_frame(++vblank);
        } else if (strcmp(step, "shown") == 0) {                         /* 1: from the device, 0: from memory */
            pc_render_scale_shown((u32)atoi(argv[++i]));
        } else if (strcmp(step, "lose") == 0) {                          /* the device fails in play */
            mode = GPU_SELECT_SOFT;
            mode_changed(mode);
        } else if (strcmp(step, "chosen") == 0) {                        /* the pages closed after a change of the row */
            pc_renderer_opt_chosen();
        } else if (strcmp(step, "scale") == 0) {                         /* in force, asked for */
            printf("scale %d %d\n", pc_render_scale_now(), pc_render_scale_option());
        } else if (strcmp(step, "shrink") == 0) {                        /* "Smooth edges" in force: 2, else 1 */
            printf("shrink %u\n", (unsigned)gpu_select_shrink());
        } else if (strcmp(step, "steady") == 0) {                        /* "Steady models" at work in the last pass, its row in force / stored */
            printf("steady %d %d/%d\n", pc_steady_models_active(), pc_option(PC_OPT_STEADY_MODELS), pc_option_stored(PC_OPT_STEADY_MODELS));
        } else if (strcmp(step, "asks") == 0) {                          /* pictures asked of the device so far */
            printf("asks %u\n", (unsigned)asks);
        } else if (strcmp(step, "get") == 0) {                           /* value in force / stored, the row's reason, its help */
            PcOptionId id = row(argv[++i]);

            printf("%s %d/%d %s | %s\n", pc_option_row(id)->key, pc_option(id), pc_option_stored(id),
                   pc_option_reason(id) != NULL ? pc_option_reason(id) : "-", pc_option_help(id));
        } else if (strcmp(step, "wrap") == 0) {
            printf("wrap %d\n", wrap);
        } else if (strcmp(step, "headless") == 0) {
            printf("headless %d\n", pc_render_scale_headless());
        } else if (strcmp(step, "crash") == 0) {
            raise(SIGKILL);
        } else {
            return 3;
        }
        fflush(stdout);
    }
    return 0;
}
