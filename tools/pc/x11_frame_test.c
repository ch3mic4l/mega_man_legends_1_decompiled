/* Linux test only. Run on gpu_run.hidden_screen without a WM. Link SDL
 * statically with -Wl,--wrap=dlsym -no-pie for an addr2line stack.
 * A second connection plays the WM, replacing the frame just before
 * the coordinate request reaches Xlib. */
#include "../../src/pc/sdl/app_identity.h"
#include <X11/Xlib.h>
#include <execinfo.h>
#include <stdio.h>
#include <string.h>

static Display *wm;
static Window frame, client;
static int fired;
static Bool (*translate)(Display *, Window, Window, int, int, int *, int *, Window *);

static Bool race(Display *d, Window src, Window dst, int x, int y, int *rx, int *ry, Window *child) {
    if (frame && (src == frame || src == client) && dst == DefaultRootWindow(d)) {
        void *stack[24];
        int n = backtrace(stack, 24);
        fprintf(stderr, "race source=%s\n", src == frame ? "frame" : "client");
        backtrace_symbols_fd(stack, n, 2);
        XReparentWindow(wm, client, DefaultRootWindow(wm), 37, 55);
        XDestroyWindow(wm, frame);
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

int main(int argc, char **argv) {
    SDL_Window *window;
    SDL_PropertiesID props;
    Display *display;
    int x, y, w, h;
    if (argc != 3 || !SDL_getenv("DISPLAY") || strcmp(argv[1], SDL_getenv("DISPLAY"))) return 2;
    pc_app_identity_init();
    if (!SDL_Init(SDL_INIT_VIDEO) || strcmp(SDL_GetCurrentVideoDriver(), "x11")) return 3;
    window = SDL_CreateWindow("frame-test", 320, 240, SDL_WINDOW_RESIZABLE);
    if (!window) return 4;
    pc_app_icon_set(window);
    props = SDL_GetWindowProperties(window);
    display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
    client = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    wm = XOpenDisplay(argv[1]);
    if (!wm || !display || !client) return 5;
    XSync(display, False);
    SDL_PumpEvents();
    if (!strcmp(argv[2], "error")) {
        XDestroyWindow(display, None);
        XSync(display, False);
        return 6;
    }
    Window parent = XCreateSimpleWindow(wm, DefaultRootWindow(wm), 30, 40, 600, 400, 0, 0, 0);
    XMapWindow(wm, parent);
    XReparentWindow(wm, client, parent, 7, 15);
    XResizeWindow(wm, client, 340, 260);
    XSync(wm, False);
    frame = parent;
    for (int i = 0; i < 8; i++) {
        XSync(display, False);
        SDL_PumpEvents();
    }
    if (!SDL_GetWindowPosition(window, &x, &y) || !SDL_GetWindowSize(window, &w, &h)) return 7;
    fprintf(stderr, "race fired=%d position=%d,%d size=%dx%d\n", fired, x, y, w, h);
    if (fired != 1 || x != 37 || y != 55 || w != 340 || h != 260) return 8;
    SDL_DestroyWindow(window);
    SDL_Quit();
    XCloseDisplay(wm);
    return 0;
}
