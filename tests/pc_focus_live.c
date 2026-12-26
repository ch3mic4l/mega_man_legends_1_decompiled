/* Appended to pc_options_live.c. The script stops while the window waits,
 * so drive SDL between redraws and save each completed present there. */
static PcVideo *paused;
static unsigned count, step;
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
    if (shot[0] || pc_video_presented(paused) != ++count) exit(33);
    printf("redrawn %s %u\n", name, pc_video_direct(paused));
}

bool __real_SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms);
bool __wrap_SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms) {
    if (!paused) return __real_SDL_WaitEventTimeout(e, ms);
    switch (++step) {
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
        if (pc_video_presented(paused) != count) exit(35);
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
    int test = !strcmp(shot, "before");
    int result = live_present(v, rgb, w, h, err, n);
    if (test) {
        if (result || shot[0]) exit(37);
        printf("redrawn before %u\n", pc_video_direct(v));
        count = pc_video_presented(v);
        paused = v;
        window_event(SDL_EVENT_WINDOW_FOCUS_GAINED);
        window_event(SDL_EVENT_WINDOW_FOCUS_LOST);
        window_event(SDL_EVENT_WINDOW_EXPOSED);
        strcpy(shot, "expose");
        if (pc_video_pump(v) || !pc_video_background(v) || pc_video_wait_focus(v, err, n) || step != 4) exit(38);
        paused = NULL;
    }
    return result;
}
