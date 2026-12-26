/* Appended to pc_options_live.c. The script stops while the window waits,
 * so drive SDL between redraws and save each completed present there. */
static PcVideo *paused;
static unsigned focus_count, focus_step;
static void window_event(Uint32 type) {
    SDL_Event e = {0};
    e.type = type;
    if (!SDL_PushEvent(&e)) exit(31);
}

static void capture(const char *name) {
    u32 w, h;
    const u8 *rgba = pc_video_shown(paused, &w, &h);
    if (rgba) {
        u8 *rgb = malloc((size_t)w * h * 3);
        if (!rgb) exit(32);
        for (u32 i = 0; i < w*h; i++) memcpy(rgb + 3*i, rgba + 4*i, 3);
        picture(name, rgb, w, h);
        free(rgb);
        shot[0] = 0;
    }
    /* The SDL presenter saved its picture in __wrap_SDL_RenderPresent. */
    if (shot[0] || pc_video_presented(paused) != ++focus_count) exit(33);
    printf("redrawn %s %u\n", name, pc_video_direct(paused));
}

bool __real_SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms);
bool __wrap_SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms) {
    if (!paused) return __real_SDL_WaitEventTimeout(e, ms);
    switch (++focus_step) {
    case 1:
        capture("expose");
        SDL_Window **windows = SDL_GetWindows(NULL);
        if (!windows || !windows[0] || !SDL_SetWindowSize(windows[0], 1520, 1080) || !SDL_SyncWindow(windows[0])) exit(34);
        SDL_free(windows);
        strcpy(shot, "resize");
        window_event(SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED);
        break;
    case 2:
        capture("resize");
        window_event(SDL_EVENT_WINDOW_MINIMIZED);
        window_event(SDL_EVENT_WINDOW_EXPOSED);
        break;
    case 3:
        if (pc_video_presented(paused) != focus_count) exit(35);
        if (getenv("FOCUS_LOSS")) vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST);
        strcpy(shot, "restore");
        window_event(SDL_EVENT_WINDOW_RESTORED);
        break;
    case 4:
        capture("restore");
        window_event(SDL_EVENT_WINDOW_FOCUS_GAINED);
        break;
    default: exit(36);
    }
    return true;
}

int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 deferred;
    int test = !strcmp(shot, "before");
    if (test && getenv("FOCUS_LATE") && !deferred) {
        shot[0] = 0;
        int first = live_present(v, rgb, w, h, err, n);
        deferred = pc_video_presented(v);
        strcpy(shot, "before");
        return first;
    }
    if (test && getenv("FOCUS_HOST")) pc_video_set_area(v, NULL);
    int result = live_present(v, rgb, w, h, err, n);
    if (test) {
        if (result || shot[0]) exit(37);
        printf("redrawn before %u\n", pc_video_direct(v));
        if (getenv("FOCUS_HOST")) return result;
        focus_count = pc_video_presented(v);
        if (getenv("FOCUS_LATE") && (!deferred || focus_count != deferred + 1)) exit(40);
        paused = v;
        window_event(SDL_EVENT_WINDOW_FOCUS_GAINED);
        window_event(SDL_EVENT_WINDOW_FOCUS_LOST);
        window_event(SDL_EVENT_WINDOW_EXPOSED);
        strcpy(shot, "expose");
    }
    return result;
}

/* The real frontend decides whether to wait. Return focus at its next
 * event pump, while both controls are still physically held. */
int __real_pc_video_pump(PcVideo *v);
int __wrap_pc_video_pump(PcVideo *v) {
    static int lost;
    int result = __real_pc_video_pump(v);
    if (getenv("FOCUS_PAD")) {
        if (pc_video_background(v)) {
            if (lost || pc_video_buttons(v)) exit(39);
            lost = 1;
            window_event(SDL_EVENT_WINDOW_FOCUS_GAINED);
        } else if (lost) {
            printf("held pump %04x\n", pc_video_buttons(v));
            lost = 0;
        }
    }
    return result;
}

int __real_pc_video_wait_focus(PcVideo *v, char *err, size_t n);
int __wrap_pc_video_wait_focus(PcVideo *v, char *err, size_t n) {
    int result = __real_pc_video_wait_focus(v, err, n);
    if (paused) {
        if (result || focus_step != 4) exit(38);
        paused = NULL;
    }
    if (getenv("FOCUS_PAD")) printf("held wait %04x\n", pc_video_buttons(v));
    return result;
}
