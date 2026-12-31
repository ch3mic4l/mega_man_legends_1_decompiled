/* Linux test only. Run on gpu_run.hidden_screen without a WM. Link SDL
 * statically with -Wl,--wrap=dlsym -no-pie for an addr2line stack.
 * A second connection plays the WM, replacing the frame just before
 * the coordinate request reaches Xlib. */
#include "../../src/pc/sdl/app_identity.h"
#include <X11/Xlib.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Display *wm;
static Window frame, client;
static int fired;
static int left = 37, top = 55;
static Bool (*translate)(Display *, Window, Window, int, int, int *, int *, Window *);

static Bool race(Display *d, Window src, Window dst, int x, int y, int *rx, int *ry, Window *child) {
    if (frame && (src == frame || src == client) && dst == DefaultRootWindow(d)) {
        void *stack[24];
        int n = backtrace(stack, 24);
        fprintf(stderr, "race source=%s\n", src == frame ? "frame" : "client");
        backtrace_symbols_fd(stack, n, 2);
        XReparentWindow(wm, client, DefaultRootWindow(wm), left, top);
        XDestroyWindow(wm, frame);
        /* A reparent unmaps the focused window. Act like a WM returning
         * focus to the client so pause-in-background can resume. */
        XSetInputFocus(wm, client, RevertToParent, CurrentTime);
        XSync(wm, False);
        frame = None;
        fired++;
    }
    return translate(d, src, dst, x, y, rx, ry, child);
}

extern void *__real_dlsym(void *, const char *);
void *__wrap_dlsym(void *handle, const char *name) {
    void *symbol = __real_dlsym(handle, name);
    if (symbol && !strcmp(name, "XTranslateCoordinates")) {
        translate = symbol;
        return race;
    }
    return symbol;
}

static void replace_frame(Display *display, int width, int height) {
    Window parent = XCreateSimpleWindow(wm, DefaultRootWindow(wm), 30, 40, 600, 400, 0, 0, 0);
    XMapWindow(wm, parent);
    XReparentWindow(wm, client, parent, 7, 15);
    XResizeWindow(wm, client, width, height);
    XSync(wm, False);
    XSync(display, False);
    frame = parent;
}

#ifndef FRAME_GAME
int main(int argc, char **argv) {
    SDL_Window *window;
    SDL_PropertiesID props;
    Display *display;
    int x, y, w, h;
    if (argc != 3 || !SDL_getenv("DISPLAY") || strcmp(argv[1], SDL_getenv("DISPLAY")) ||
        (strcmp(argv[2], "race") && strcmp(argv[2], "error") && strcmp(argv[2], "guard") &&
         strcmp(argv[2], "wrong") && strcmp(argv[2], "missing") && strcmp(argv[2], "twins"))) return 2;
    pc_app_identity_init();
    if (!SDL_Init(SDL_INIT_VIDEO) || strcmp(SDL_GetCurrentVideoDriver(), "x11")) return 3;
    wm = XOpenDisplay(argv[1]);
    if (!wm) return 5;
    if (!strcmp(argv[2], "guard")) {
        SDL_PropertiesID create = SDL_CreateProperties();
        client = XCreateSimpleWindow(wm, DefaultRootWindow(wm), 0, 0, 320, 240, 0, 0, 0);
        XMapWindow(wm, client);
        XSync(wm, False);
        SDL_SetNumberProperty(create, SDL_PROP_WINDOW_CREATE_X11_WINDOW_NUMBER, client);
        window = SDL_CreateWindowWithProperties(create);
        SDL_DestroyProperties(create);
    } else {
        window = SDL_CreateWindow("frame-test", 320, 240, SDL_WINDOW_RESIZABLE);
    }
    if (!window) return 4;
    pc_app_icon_set(window);
    props = SDL_GetWindowProperties(window);
    display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
    client = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (!display || !client) return 5;
    XSync(display, False);
    SDL_PumpEvents();
    if (!strcmp(argv[2], "twins")) {
        unsigned seed = 731;
        for (int pass = 0; pass < 32; pass++) {
            seed = seed * 1664525u + 1013904223u;
            left = (seed >> 8) % 350;
            top = (seed >> 16) % 300;
            int width = 310 + (seed & 63), height = 220 + (seed >> 26);
            for (int twin = 0; twin < 2; twin++) {
                XMoveResizeWindow(wm, client, 4, 5, 290, 200);
                XSync(wm, False);
                XSync(display, False);
                SDL_PumpEvents();
                if (twin) replace_frame(display, width, height);
                else XMoveResizeWindow(wm, client, left, top, width, height);
                XSync(wm, False);
                XSync(display, False);
                SDL_PumpEvents();
                if (!SDL_GetWindowPosition(window, &x, &y) || !SDL_GetWindowSize(window, &w, &h) ||
                    x != left || y != top || w != width || h != height || fired != pass + twin) {
                    fprintf(stderr, "first difference pass=%d twin=%d fired=%d\n", pass, twin, fired);
                    return 10;
                }
            }
        }
        fprintf(stderr, "seed=731 twins=32 fired=%d\n", fired);
        SDL_DestroyWindow(window);
        SDL_Quit();
        XCloseDisplay(wm);
        return 0;
    }
    if (!strcmp(argv[2], "guard")) {
        replace_frame(display, 340, 260);
        if (!SDL_SetWindowPosition(window, 88, 99) || !SDL_SyncWindow(window) || fired != 1) return 9;
        fprintf(stderr, "guard survived; testing restored handler\n");
    }
    if (!strcmp(argv[2], "wrong")) left++;
    if (strcmp(argv[2], "missing") && !fired) replace_frame(display, 340, 260);
    for (int i = 0; i < 8; i++) {
        XSync(display, False);
        SDL_PumpEvents();
    }
    if (!SDL_GetWindowPosition(window, &x, &y) || !SDL_GetWindowSize(window, &w, &h)) return 7;
    fprintf(stderr, "race fired=%d position=%d,%d size=%dx%d\n", fired, x, y, w, h);
    if (!strcmp(argv[2], "guard") || !strcmp(argv[2], "error")) {
        XDestroyWindow(display, None);
        XSync(display, False);
        return 6;
    }
    if (fired != 1 || x != 37 || y != 55 || w != 340 || h != 260) return 8;
    SDL_DestroyWindow(window);
    SDL_Quit();
    XCloseDisplay(wm);
    return 0;
}
#else
#include <X11/Xatom.h>
/* Link into pc_game only for a private gpu_run screen and disposable HOME.
 * Exercise its real event pump after it has shown pictures. */
#include "../../src/pc/sdl/video.h"
#include "../../src/pc/features/options/options_screen.h"
static int (*save_rows)(const unsigned char *);
void __real_pc_options_screen_install(int (*save)(const unsigned char *));
void __wrap_pc_options_screen_install(int (*save)(const unsigned char *)) {
    save_rows = save;
    __real_pc_options_screen_install(save);
}

int __real_pc_video_pump(PcVideo *video);
int __wrap_pc_video_pump(PcVideo *video) {
    static unsigned start;
    static int sent;
    static SDL_Window *window;
    static Display *display;
    unsigned now = pc_video_presented(video);
    if (!window && now >= 1200) {
        const char *screen = getenv("MML_CARD_SCREEN");
        int count;
        SDL_Window **windows = SDL_GetWindows(&count);
        if (!screen || !getenv("DISPLAY") || strcmp(screen, getenv("DISPLAY")) || count != 1) exit(41);
        window = windows[0];
        SDL_free(windows);
        SDL_PropertiesID props = SDL_GetWindowProperties(window);
        display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
        client = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
        wm = XOpenDisplay(screen);
        if (!wm || !display || !client || pc_video_fullscreen(video)) exit(42);
        unsigned char changed[PC_OPT_COUNT] = {0};
        changed[PC_OPT_PAUSE_BACKGROUND] = 1;
        if (!save_rows || pc_option_set(PC_OPT_PAUSE_BACKGROUND, 1) < 0 || save_rows(changed)) exit(43);
        start = now;
        XSelectInput(wm, DefaultRootWindow(wm), SubstructureNotifyMask);
        replace_frame(display, 660, 490);
    }
    /* No other WM runs on this screen. Honour SDL's actual EWMH request
     * before checking the state SDL saw on the following pumps. */
    if (sent) {
        XEvent event;
        XSync(display, False);
        while (XCheckTypedEvent(wm, ClientMessage, &event)) {
            Atom state = XInternAtom(wm, "_NET_WM_STATE", False);
            Atom full = XInternAtom(wm, "_NET_WM_STATE_FULLSCREEN", False);
            XClientMessageEvent *msg = &event.xclient;
            if (msg->window != client || msg->message_type != state || msg->format != 32 ||
                msg->data.l[0] != 1 || (Atom)msg->data.l[1] != full) continue;
            XChangeProperty(wm, client, state, XA_ATOM, 32, PropModeReplace, (unsigned char *)&full, 1);
            XMoveResizeWindow(wm, client, 0, 0, DisplayWidth(wm, DefaultScreen(wm)), DisplayHeight(wm, DefaultScreen(wm)));
            XSync(wm, False);
            fprintf(stderr, "WM accepted fullscreen request\n");
        }
    }
    if (window && !sent && now >= start + 3) {
        sent = 1;
        int x, y, w, h;
        if (!SDL_GetWindowPosition(window, &x, &y) || !SDL_GetWindowSize(window, &w, &h)) exit(44);
        fprintf(stderr, "game fired=%d position=%d,%d size=%dx%d full=%d\n", fired, x, y, w, h, pc_video_fullscreen(video));
        if (fired != 1 || x != 37 || y != 55 || w != 660 || h != 490 || pc_video_fullscreen(video)) exit(45);
        SDL_Event key = {0};
        key.type = SDL_EVENT_KEY_DOWN;
        key.key.scancode = SDL_SCANCODE_F11;
        if (!SDL_PushEvent(&key)) exit(46);
    }
    if (window && now >= start + 16) {
        int w, h;
        if (!SDL_GetWindowSize(window, &w, &h)) exit(47);
        fprintf(stderr, "after F11 full=%d size=%dx%d pictures=%u\n", pc_video_fullscreen(video), w, h, now - start);
        if (!pc_video_fullscreen(video) || w != 1024 || h != 768) exit(48);
        SDL_Event close = {0};
        close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        close.window.windowID = SDL_GetWindowID(window);
        if (!SDL_PushEvent(&close)) exit(49);
    }
    return __real_pc_video_pump(video);
}
#endif
