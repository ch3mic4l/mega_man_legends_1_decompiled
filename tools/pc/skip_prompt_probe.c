/* Linked into a copy of pc_game by tools/pc/skip_prompt_shots.py: a scripted pad in one scene, the game's window without a screen, and one line
 * for each picture: what the Skip prompt drew, and hashes of memory and picture. PROMPT_FAULT breaks the prompt on purpose. */
#include "common.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "ps1ptr.h"
#include "clock.h"
#include "video.h"
#include "frontend.h"
#include "pad_sdl.h"
#include "runtime.h"
#include "features/options/bindings.h"
#include "features/options/option_table.h"
#include "features/overlay/overlay.h"
#include "features/skip/skip.h"
#include "gpu_soft.h"
#include <SDL3/SDL.h>
#include <dirent.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

void __real_pc_hook_frame(void);
extern MojiSlot Moji_work[];
extern u8 Game_work[], Player_work[], D_800C4C48[];
void Sce_flag_set(u32 flag);
PcFrontend *__real_pc_frontend_start(const PcFrontendOptions *, const char *, const PcOutName *, int, char *, size_t);
void __real_pc_video_set_overlay(PcVideo *, const PcOverlay *);
int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
void __real_pc_overlay_layer_set(PcOverlayLayer, PcOverlayLayerFn);
void __real_pc_skip_start(const PcSkipHost *);
PcDevice __real_pc_pad_sdl_device(SDL_GamepadType *);
bool __real_SDL_RenderPresent(SDL_Renderer *);

static const PcOverlay *whole, *prompt;
static PcOverlay kept;
static PcOverlayLayerFn layer;
static PcSkipHost host;
static FILE *trace;
static u32 pictures;                /* the lines handed to the trace */
static unsigned began;          /* the vblank the scene began at; 0 before */
static int waits;               /* the skip is to come on with the first walk (1) or with the scene (2) */
static const char *shot;
static PcVideo *anew;           /* a run's own window, opened at the scene; NULL: the one the game start opened */
static SDL_Window *old_window;

static const char *text(const char *key, const char *other) {
    const char *v = getenv(key);

    return v != NULL && *v != 0 ? v : other;
}

/* The letters as the GPU gets them, whatever drew them: every textured rectangle or polygon from the game's font page (960, 256), clipped, in the
 * video memory's columns and rows. Those of a frame buffer are forgotten when it is no longer on show, for it is drawn anew then. */
static struct { int x0, y0, x1, y1; } letters[4096];
static int letter_count, shown_x, shown_y;

static int coordinate(u32 word, int shift) { return (int)((word >> shift & 0x7FF) ^ 0x400) - 0x400; }

static void watch_gpu(int kind, const u32 *w, u32 count, void *user) {
    u32 op = w != NULL && count != 0 ? w[0] >> 24 : 0, page;
    GpuSoftEnv env;
    int x0 = 4096, y0 = 4096, x1 = -4096, y1 = -4096, i, n;

    (void)user;
    if (kind == GPU_SOFT_TAP_GP1 && op == 5) {
        int x = (int)(w[0] & 1023), y = (int)(w[0] >> 10 & 511);

        if (x == shown_x && y == shown_y) return;
        for (i = n = 0; i < letter_count; i++) {
            if (letters[i].x0 < shown_x || letters[i].x0 >= shown_x + 320 || letters[i].y0 < shown_y || letters[i].y0 >= shown_y + 240) {
                letters[n++] = letters[i];
            }
        }
        letter_count = n;
        shown_x = x;
        shown_y = y;
    }
    if (kind != GPU_SOFT_TAP_GP0_CMD || op < 0x20 || op > 0x7F || (op >= 0x40 && op < 0x60) || !(op & 4)) return;
    gpu_soft_env(&env);
    page = env.e[0];
    if (op >= 0x60) {
        int size = op >> 3 & 3;

        x0 = coordinate(w[1], 0);
        y0 = coordinate(w[1], 16);
        x1 = x0 + (size == 0 ? (int)(w[3] & 1023) : size == 1 ? 1 : 8 << (size - 2));
        y1 = y0 + (size == 0 ? (int)(w[3] >> 16 & 511) : size == 1 ? 1 : 8 << (size - 2));
    } else {
        int step = op & 0x10 ? 3 : 2;

        page = w[2 + step] >> 16;
        for (i = 0; i < (op & 8 ? 4 : 3); i++) {
            x0 = SDL_min(x0, coordinate(w[1 + i * step], 0));
            x1 = SDL_max(x1, coordinate(w[1 + i * step], 0));
            y0 = SDL_min(y0, coordinate(w[1 + i * step], 16));
            y1 = SDL_max(y1, coordinate(w[1 + i * step], 16));
        }
    }
    if ((page & 0x1F) != 0x1F) return;
    n = coordinate(env.e[4] << 5, 16);              /* E5: x in bits 0 to 10, y in 11 to 21 */
    i = coordinate(env.e[4], 0);
    x0 = SDL_max(x0 + i, (int)(env.e[2] & 1023));
    x1 = SDL_min(x1 + i, (int)(env.e[3] & 1023) + 1);
    y0 = SDL_max(y0 + n, (int)(env.e[2] >> 10 & 511));
    y1 = SDL_min(y1 + n, (int)(env.e[3] >> 10 & 511) + 1);
    if (x0 >= x1 || y0 >= y1) return;
    if (letter_count == (int)SDL_arraysize(letters)) abort();
    letters[letter_count].x0 = x0;
    letters[letter_count].y0 = y0;
    letters[letter_count].x1 = x1;
    letters[letter_count++].y1 = y1;
}

/* The rows of the picture on show that letters take, each stretch once */
static void letter_rows(FILE *f) {
    u8 row[241] = {0};
    int i, y;

    for (i = 0; i < letter_count; i++) {
        if (letters[i].x0 < shown_x || letters[i].x0 >= shown_x + 320) continue;
        for (y = SDL_max(letters[i].y0 - shown_y, 0); y < SDL_min(letters[i].y1 - shown_y, 240); y++) row[y] = 1;
    }
    for (y = 0; y < 240; y++) {
        if (!row[y]) continue;
        for (i = y; row[i]; i++) {}
        fprintf(f, " letters=%d,%d", y, i);
        y = i;
    }
}

static u32 hash(const void *data, size_t n) {
    const u8 *p = data;
    unsigned long long h = 14695981039346656037ull, word;

    for (; n >= 8; n -= 8, p += 8) {
        memcpy(&word, p, 8);
        h = (h ^ word) * 1099511628211ull;
        h ^= h >> 29;
    }
    while (n--) h = (h ^ *p++) * 1099511628211ull;
    return (u32)(h ^ h >> 32);
}

/* "30-34:8,60-150:4000": from one vblank of the scene to before another, the buttons held (hexadecimal) */
static u16 held(void) {
    const char *p = text("PROMPT_HOLD", "");
    unsigned t = pc_clock_vblanks() - began, from, to, mask;
    int n;
    u16 out = 0;

    for (; sscanf(p, "%u-%u:%x%n", &from, &to, &mask, &n) == 3; p += n + (p[n] == ',')) {
        if (t >= from && t < to) out |= (u16)mask;
    }
    return out;
}

int __wrap_pc_frontend_wanted(const PcFrontendOptions *o) { (void)o; return 1; }
int __wrap_pc_pad_sdl_init(void) { return 0; }
PcFrontend *__wrap_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *a, int count, char *err, size_t n) {
    static PcUserConfig config;
    PcFrontendOptions copy = *o;

    pc_user_config_init(&config);       /* the scaling mode is the option table's: --option graphics.scaling=... */
    copy.window = 1;
    copy.scale = atoi(text("PROMPT_SCALE", "1"));
    copy.fullscreen = atoi(text("PROMPT_FULL", "0"));
    copy.player_config = &config;
    return __real_pc_frontend_start(&copy, root, a, count, err, n);
}

PcDevice __wrap_pc_pad_sdl_device(SDL_GamepadType *type) {
    PcDevice device = __real_pc_pad_sdl_device(type);
    const char *want = text("PROMPT_DEVICE", "");

    *type = (SDL_GamepadType)atoi(text("PROMPT_PAD", "0"));
    return *want == 'p' ? PC_DEVICE_PAD : *want == 'k' ? PC_DEVICE_KEY : *want == 'm' ? PC_DEVICE_MOUSE : device;
}

static void start_skip(void) {
    printf("PROMPT the option is on\n");      /* skip_prompt_shots.py: a run without this line is no run with the option */
    __real_pc_skip_start(&host);
}

void __wrap_pc_skip_start(const PcSkipHost *h) {
    host = *h;
    waits = *text("PROMPT_FROM", "") == 'w' ? 1 : *text("PROMPT_FROM", "") == 's' ? 2 : 0;
    if (!waits) start_skip();
}

static const PcOverlay *watched(void) {
    static float before;
    const char *fault = text("PROMPT_FAULT", "");
    const PcOverlay *o = layer();

    prompt = o;
    if (strcmp(fault, "left") == 0) {               /* the prompt stays up when the scene is over */
        if (o != NULL) kept = *o;
        else if (kept.count != 0) prompt = &kept;
    } else if (strcmp(fault, "late") == 0) {        /* the ring is a picture behind */
        float now = pc_skip_state().progress;

        if (o != NULL && now > 0.0f) {
            kept = *o;
            kept.item[2].look.sweep = before;
            prompt = &kept;
        }
        before = now;
    } else if (strcmp(fault, "over") == 0 && o != NULL) {       /* it stands on the rows 180 to 200, whatever is there */
        float up = 40.0f / 240.0f - o->item[0].place.y;

        kept = *o;
        for (int i = 0; i < kept.count; i++) kept.item[i].place.y += up;
        prompt = &kept;
    }
    return prompt;
}
void __wrap_pc_overlay_layer_set(PcOverlayLayer slot, PcOverlayLayerFn fn) {
    if (slot == PC_OVERLAY_LAYER_SKIP) {
        layer = fn;
        fn = watched;
    }
    __real_pc_overlay_layer_set(slot, fn);
}

void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    if (anew != NULL) v = anew;
    whole = o;
    __real_pc_video_set_overlay(v, o);
}

bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot != NULL) {
        SDL_RendererLogicalPresentation mode;
        int w, h;
        char path[4096];

        SDL_GetRenderLogicalPresentation(r, &w, &h, &mode);
        SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        SDL_Surface *raw = SDL_RenderReadPixels(r, NULL);
        SDL_SetRenderLogicalPresentation(r, w, h, mode);
        SDL_Surface *rgb = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24) : NULL;
        snprintf(path, sizeof(path), "%s/%u-%s.ppm", text("PROMPT_SHOTS", "."), pc_clock_vblanks() - began, shot);
        FILE *f = rgb != NULL ? fopen(path, "wb") : NULL;
        if (f == NULL) abort();
        fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
        for (int y = 0; y < rgb->h; y++) fwrite((u8 *)rgb->pixels + y * rgb->pitch, 3, (size_t)rgb->w, f);
        fclose(f);
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(raw);
    }
    return __real_SDL_RenderPresent(r);
}

/* "45,100,150": the first picture at or after each of these vblanks of the scene is taken; pictures do not come at every vblank. */
static int due(u32 before, u32 t) {
    const char *p = text("PROMPT_SHOT_AT", "");
    unsigned at;
    int n;

    for (; sscanf(p, "%u%n", &at, &n) == 1; p += n + (p[n] == ',')) {
        if (before < at && t >= at) return 1;
    }
    return 0;
}

/* The widest name an input can have, in the game's pixels. */
static void widest(const PcOverlayFont *font) {
    char name[PC_OVERLAY_MAX_TEXT], most[PC_OVERLAY_MAX_TEXT] = "";
    float w, widest = 0.0f;
    int count = 0;

    for (int c = PC_BIND_KEYBOARD; c <= PC_BIND_MOUSE; c++) {
        for (int i = 1; i < (c == PC_BIND_MOUSE ? 33 : SDL_SCANCODE_COUNT); i++) {
            name[0] = 0;
            pc_bindings_input_text((PcBindColumn)c, i, name, sizeof(name));
            w = pc_overlay_text_width(font, 12.0f, name);
            count += name[0] != 0;
            if (w > widest) {
                widest = w;
                strcpy(most, name);
            }
        }
    }
    printf("WIDEST %d %.1f %s\n", count, (double)widest, most);
}

/* Says how many lines the trace has to have; a trace that could not be written whole (a full disk) ends the run as failed. A run of a shared
 * game start counts the way to the scene too, as its rows do; it has the parent's atexit entry beside its own, so a second call says nothing. */
static void trace_ends(void) {
    static int said;

    if (said++) return;
    if (trace == NULL || fflush(trace) != 0 || ferror(trace)) {
        fprintf(stderr, "PROMPT the trace could not be written\n");
        _Exit(1);
    }
    printf("PROMPT pictures %u\n", pictures);
}

int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 last;
    static int told;
    static u32 over;                /* the vblank of the first picture after the scene */
    u32 pass = pc_hooks_frames_completed(), t = pc_clock_vblanks() - began;
    PcSkipState state = pc_skip_state();
    int i, status = 0;

    if (anew != NULL) v = anew;
    if (trace == NULL) {
        trace = fopen(text("PROMPT_TRACE", "/dev/null"), "w");
        if (trace == NULL || atexit(trace_ends) != 0) abort();
    }
    if (began == 0 && *text("PROMPT_QUICK", "") != 0) return 0;     /* on to the scene, unshown and unpaced */
    /* t | the scene | the skip | what is drawn: top row, bottom row, left column from the right, ring, texts | the rows of the
     * boxes | those of the letters | hashes */
    fprintf(trace, "%u %d %u scene=%d play=%d show=%d unseen=%d asks=%d progress=%.5f", pass, began != 0, began != 0 ? t : 0,
            D_800C4C48[0] ? D_800C4C48[1] : -1, Game_work[0], (int)state.show, state.unseen, pc_skip_asks() || pc_skip_player_plays(),
            (double)state.progress);
    if (prompt != NULL && prompt->count != 0) {
        const PcOverlayItem *item = prompt->item;
        float bottom = 240.0f - item->place.y * 240.0f, ring = 0.0f;

        for (i = 0; i < prompt->count; i++) if (item[i].look.kind == PC_OVERLAY_RING) ring = i == 1 ? 0.0f : item[i].look.sweep;
        fprintf(trace, " drawn=%.1f,%.1f,%.1f ring=%.5f picture_of_button=%d text=", (double)(bottom - item->look.h * 240.0f), (double)bottom,
                (double)(item->place.x + item->look.w) * 240.0, (double)ring, item[prompt->count - 2].look.kind == PC_OVERLAY_PICTURE);
        for (i = 0; i < prompt->count; i++) {
            for (const char *p = item[i].look.text; *p != 0; p++) fputc(*p == ' ' ? '_' : *p, trace);
            if (item[i].look.text[0] != 0) fputc('|', trace);
        }
        if (!told) {
            told = 1;
            widest(prompt->font);
        }
    }
    for (i = 0; i < 5; i++) {
        const MojiSlot *m = &Moji_work[i];

        if (m->flags >> 31) fprintf(trace, " box=%d,%d", (s16)m->y - (s16)m->hB6 - 1, (s16)m->y + m->hcells * 12 + (s16)m->hB6 + 1);
    }
    letter_rows(trace);
    fprintf(trace, " ram=%08x picture=%08x\n", hash(ps1ram, PS1_RAM_SIZE), hash(rgb, (size_t)w * h * 3));
    pictures++;

    if (began != 0 && due(last, t)) {
        int ww, wh, count;
        SDL_Window **windows = SDL_GetWindows(&count);

        if (sscanf(text("PROMPT_SIZE", ""), "%dx%d", &ww, &wh) == 2) {
            SDL_Window *mine = windows[count == 2 && windows[0] == old_window ? 1 : 0];

            if (count != (anew != NULL ? 2 : 1)) abort();
            SDL_SetWindowSize(mine, ww, wh);
            SDL_SyncWindow(mine);
        }
        SDL_free(windows);
        __real_pc_video_set_overlay(v, NULL);
        shot = "plain";
        status = __real_pc_video_present(v, rgb, w, h, err, n);
        __real_pc_video_set_overlay(v, whole);
        shot = "prompt";
        status |= __real_pc_video_present(v, rgb, w, h, err, n);
        shot = NULL;
    }
    last = began != 0 ? t : 0;
    if (began != 0 && over == 0 && !D_800C4C48[0]) over = pc_clock_vblanks();
    if (began != 0 && (t >= strtoul(text("PROMPT_END", "4000000000"), NULL, 10) ||
                       (over != 0 && pc_clock_vblanks() - over >= strtoul(text("PROMPT_AFTER", "4000000000"), NULL, 10)))) {
        trace_ends();               /* _Exit runs no atexit handler */
        fflush(stdout);
        _Exit(0);
    }
    return status;
}

/* --- one game start for many runs of a scene (class Served in skip_prompt_shots.py) --- */

static void stop(const char *why) {
    printf("SERVE %s\n", why);
    fflush(stdout);
    _Exit(4);
}

/* The place of the parent's file `fd`; -1 where it cannot be read. */
static long long parents_place(int fd) {
    char path[64];
    long long at = -1;
    FILE *f;

    snprintf(path, sizeof(path), "/proc/%d/fdinfo/%d", (int)getppid(), fd);
    if ((f = fopen(path, "r")) == NULL) return -1;
    if (fscanf(f, "pos: %lld", &at) != 1) at = -1;
    fclose(f);
    return at;
}

/* A forked process shares the place in each open file with its parent and the other children: open them anew, at the same place. A file open for
 * writing cannot be shared, so there may be none. A shared place would show only where two runs read at the same moment, so each run moves its own
 * once and looks that the parent's, which never reads again, stays. */
static void own_files(void) {
    struct stat st;
    char path[64];

    for (int fd = 3; fd < 1024; fd++) {
        int flags = fcntl(fd, F_GETFL), now;
        off_t at;

        if (flags < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        snprintf(path, sizeof(path), "/proc/self/fd/%d", fd);
        if ((flags & O_ACCMODE) != O_RDONLY) {
            char name[256] = "";

            if (readlink(path, name, sizeof(name) - 1) < 0) name[0] = 0;
            printf("SERVE open for writing: %s\n", name);
            stop("a file is open for writing");
        }
        at = lseek(fd, 0, SEEK_CUR);
        now = open(path, O_RDONLY);
        if (now < 0 || lseek(now, at, SEEK_SET) != at || dup2(now, fd) != fd) stop("a file does not open again");
        close(now);
        if (lseek(fd, at + 1, SEEK_SET) != at + 1 || parents_place(fd) != (long long)at || lseek(fd, at, SEEK_SET) != at) stop("a file's place is shared");
    }
}

static void one_thread(void) {
    int threads = 0;
    DIR *all = opendir("/proc/self/task");

    for (struct dirent *e; all != NULL && (e = readdir(all)) != NULL;) {
        char path[64], name[64] = "?\n";
        FILE *f;

        if (e->d_name[0] == '.') continue;
        threads++;
        snprintf(path, sizeof(path), "/proc/self/task/%.20s/comm", e->d_name);
        f = fopen(path, "r");
        if (f != NULL && fgets(name, sizeof(name), f) == NULL) name[0] = 0;
        if (f != NULL) fclose(f);
        printf("SERVE thread %s", name);
    }
    if (all != NULL) closedir(all);
    if (threads != 1) stop("the game has other threads: a fork would lose them");
}

/* A run that asks for another window than the game start's gets it here, opened and set up as pc_frontend_start does it; the old one is left alone. */
static void own_window(void) {
    static PcUserConfig config;
    const char *option = text("PROMPT_OPTION", "");
    char why[256];
    int count = 0;
    SDL_Window **windows;

    if (*option == 0 && *text("PROMPT_SCALE", "") == 0 && *text("PROMPT_FULL", "") == 0) return;
    if (*option != 0 && pc_option_command(option, why, sizeof(why)) < 0) stop(why);
    windows = SDL_GetWindows(&count);
    if (count != 1) stop("not one window");
    old_window = windows[0];
    SDL_free(windows);
    pc_user_config_init(&config);
    anew = pc_video_open_player(atoi(text("PROMPT_SCALE", "1")), 1, &config, atoi(text("PROMPT_FULL", "0")), why, sizeof(why));
    if (anew == NULL) stop(why);
    pc_video_set_picture(anew, (PcUserFit)pc_option(PC_OPT_SCALING), (PcUserFilter)pc_option(PC_OPT_FILTER));
}

/* The game stands at the first pass of the scene. A line "NUMBER<tab>OUTPUT<tab>NAME=VALUE<tab>..." starts a run from here, with PROMPT_NAME set and its
 * output in OUTPUT; "DONE NUMBER STATUS" says that it ended. The parent never plays on: it ends with its input. */
static void serve(void) {
    static struct { pid_t pid; int number; } child[256];
    static char line[16384];
    size_t used = 0;
    int open_ = 1, running = 0, i, status;
    pid_t pid;

    if (trace != NULL && (ferror(trace) || fclose(trace) != 0)) stop("the trace could not be written");  /* what came before the scene, the same for all */
    trace = NULL;
    one_thread();
    printf("SERVE ready\n");
    while (open_ || running > 0) {
        struct pollfd in = {open_ ? 0 : -1, POLLIN, 0};
        char *end;

        fflush(NULL);
        if (poll(&in, 1, 20) > 0) {
            ssize_t n = read(0, line + used, sizeof(line) - 1 - used);

            if (n <= 0) open_ = 0;
            else used += (size_t)n;
            line[used] = 0;
            if (used == sizeof(line) - 1 && strchr(line, '\n') == NULL) stop("a line is too long");
        }
        while ((end = strchr(line, '\n')) != NULL) {
            char *word[64];
            int words = 0;

            *end = 0;
            for (char *p = strtok(line, "\t"); p != NULL; p = strtok(NULL, "\t")) {
                if (words == 64) stop("too many words");
                word[words++] = p;
            }
            if (words < 2 || running == 256) stop("a line that is no run, or too many runs");
            pid = fork();
            if (pid < 0) stop("no fork");
            if (pid == 0) {
                int fd = open(word[1], O_WRONLY | O_CREAT | O_EXCL, 0666);

                if (fd < 0 || dup2(fd, 1) != 1 || dup2(fd, 2) != 2) _Exit(5);
                close(fd);
                own_files();
                for (i = 2; i < words; i++) {
                    char *value = strchr(word[i], '='), name[64];

                    if (value == NULL) stop("a word without a value");
                    *value = 0;
                    snprintf(name, sizeof(name), "PROMPT_%s", word[i]);
                    if (setenv(name, value + 1, 1) != 0) stop("no environment");
                }
                own_window();
                return;
            }
            child[running].pid = pid;
            child[running++].number = atoi(word[0]);
            used -= (size_t)(end + 1 - line);
            memmove(line, end + 1, used + 1);
        }
        while (running > 0 && (pid = waitpid(-1, &status, WNOHANG)) > 0) {
            for (i = 0; i < running && child[i].pid != pid; i++) {}
            if (i == running) stop("a child nobody knows");
            printf("DONE %d %d\n", child[i].number, WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status));
            child[i] = child[--running];
        }
    }
    fflush(stdout);
    _Exit(0);
}

void __wrap_pc_hook_frame(void) {
    unsigned stage, mode;

    if (began == 0 && sscanf(text("PROMPT_SCENE", ""), "%x/%x", &stage, &mode) == 2 && D_800C4C48[0] && D_800C4C48[1] == mode &&
        Game_work[0x50] == stage && Game_work[0] == 3) {
        if (*text("PROMPT_SERVE", "") != 0) serve();        /* returns in a child only */
        began = pc_clock_vblanks();
        gpu_soft_set_observer(watch_gpu, NULL);
        (void)pc_pad_set_source(held);
        if (*text("PROMPT_SEEN", "") != 0) Sce_flag_set(0x380 + mode);
        if (waits == 2) {
            waits = 0;
            start_skip();
        }
    }
    if (waits == 1 && !D_800C4C48[0] && Game_work[0] == 3 && (Player_work[0] & Player_work[6] & 1)) {
        waits = 0;
        start_skip();
    }
    __real_pc_hook_frame();
}
