/* Exercise the real startup with injected backend failures; SDL dummy needs no display. */
#include "video.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int calls, fail_count;
static pid_t parent;
bool __real_SDL_CreateWindowAndRenderer(const char *, int, int, SDL_WindowFlags, SDL_Window **, SDL_Renderer **);
bool __wrap_SDL_CreateWindowAndRenderer(const char *title, int w, int h, SDL_WindowFlags flags,
                                      SDL_Window **window, SDL_Renderer **renderer) {
    const char *egl = SDL_GetHint(SDL_HINT_VIDEO_FORCE_EGL);
    const char *driver = SDL_GetHint(SDL_HINT_RENDER_DRIVER);
    if (getpid() != parent && fail_count == 4) exit(1); /* Xlib's fatal error */
    if (getpid() == parent && fail_count == 4) assert(egl && !strcmp(egl, "1"));
    assert(calls == 0 || (egl && !strcmp(egl, "1")));
    assert(calls != 2 || (driver && !strcmp(driver, "software")));
    if (calls++ < fail_count && fail_count != 4) {
        SDL_SetError("injected backend failure");
        return false;
    }
    return __real_SDL_CreateWindowAndRenderer(title, w, h, flags, window, renderer);
}
int main(int argc, char **argv) {
    char err[256];
    PcVideo *v;
    assert(argc == 2);
    fail_count = atoi(argv[1]);
    parent = getpid();
    SDL_setenv_unsafe("SDL_VIDEO_DRIVER", "dummy", 1);
    SDL_unsetenv_unsafe("SDL_RENDER_DRIVER");
    SDL_unsetenv_unsafe("SDL_VIDEO_FORCE_EGL");
    fputs("buffered-probe-marker\n", stdout);
    v = pc_video_open(1, 0, err, sizeof(err));
    assert((v != NULL) == (fail_count != 3));
    assert(calls == (fail_count == 4 ? 1 : fail_count < 3 ? fail_count + 1 : 3));
    if (!v) assert(strstr(err, "injected backend failure"));
    pc_video_close(v);
    printf("video-fallback: PASS (%d failures, %d attempts)\n", fail_count, calls);
    return 0;
}
