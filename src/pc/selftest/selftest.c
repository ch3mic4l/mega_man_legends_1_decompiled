/* Self-test of the PC build skeleton (`make pc-test`): the address translation, the arena, the generated data
 * symbols and SDL3. No game function runs. Prints one summary line; exit 0 if every check passed, 1 otherwise. */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "selftest_cases.h"

#include <SDL3/SDL.h>

#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/resource.h>
#include <sys/wait.h>
#endif
#include <unistd.h>
#include "stage_id.h"

/* two data symbols from tools/pc/gen_syms.py (names and addresses of the matching build's main.elf; none is defined
 * by C yet): the names are real, the offsets are their PS1 RAM addresses minus PS1_KSEG0_BASE */
extern u8 Game_stage;
#define GAME_STAGE_OFF 0xC1B60
extern u8 D_800C3560[];
#define D_800C3560_OFF 0xC3560

/* a buffer natively defined for the GPU: must land in the arena after ps1ram */
PRIM_BUF(selftest_prim, 256);

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "selftest.c:%d: FAILED: %s\n", line, what);
    }
}

/* the same, for a case file (selftest_cases.h) */
static void check_in(int ok, const char *what, const char *file, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "%s:%d: FAILED: %s\n", file, line, what);
    }
}

/* a call of f(arg) that must hit ps1_fatal: the hook longjmps back, the message is left in `last_message` */
static jmp_buf fatal_jmp;
static char last_message[320];

static void on_fatal(const char *message) {
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

/* p + d bytes, computed on the integer so that a pointer just outside an object is not undefined behaviour here */
static const void *moved(const void *p, long d) {
    return (const void *)((uintptr_t)p + (uintptr_t)d);
}

static int to_host_is_fatal(u32 addr) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        volatile void *p = ps1_to_host(addr);
        (void)p;
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

static int from_host_is_fatal(const void *p) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        volatile u32 a = ps1_from_host(p);
        (void)a;
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

static int arena_off_is_fatal(const void *p) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        volatile u32 a = ps1_arena_off(p);
        (void)a;
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

typedef void SelfFn(void);

/* a PS1 function address has no native function yet (R4): PS1_FN aborts with the address, wherever it points */
static int fn_is_fatal(u32 addr) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        void (*volatile f)(void) = PS1_FN(SelfFn, addr);
        (void)f;
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

static void test_translation(void) {
    u32 offs[] = {0, 1, 0x1234, 0xC1B60, PS1_RAM_SIZE - 1};
    unsigned i;

    CHECK(ps1_to_host(0) == NULL);
    CHECK(ps1_to_host_low(0) == (void *)ps1ram);                       /* the low-RAM accessor: 0 is the start of the image */
    CHECK(ps1_to_host_low(PS1_KSEG0_BASE + 0x40) == ps1_to_host(PS1_KSEG0_BASE + 0x40)); /* and any other address translates as PS1_P does */
    CHECK(ps1_to_host_low(4) == (void *)(ps1ram + 4));                 /* the rest of the KUSEG mirror too: 0 stepped by an entry */
    CHECK(ps1_to_host_low(PS1_RAM_SIZE - 1) == (void *)(ps1ram + PS1_RAM_SIZE - 1));
    CHECK(ps1_from_host_low(ps1ram) == 0);                             /* and its way back: the image start is 0, not PS1_KSEG0_BASE */
    CHECK(ps1_from_host_low(ps1ram + 0x40) == ps1_from_host(ps1ram + 0x40));
    CHECK(ps1_from_host(NULL) == 0);
    for (i = 0; i < sizeof(offs) / sizeof(offs[0]); i++) {
        u32 kseg0 = PS1_KSEG0_BASE + offs[i];

        if (offs[i] == 0) {
            CHECK(ps1_to_host(kseg0) == (void *)ps1ram);   /* KSEG0 base itself is a valid address (only 0 is NULL) */
        }
        CHECK(ps1_to_host(kseg0) == (void *)(ps1ram + offs[i]));
        CHECK(ps1_from_host(ps1ram + offs[i]) == kseg0);
        CHECK(ps1_from_host(ps1_to_host(kseg0)) == kseg0);
        /* KSEG1 is the same RAM; the way back is always KSEG0 */
        CHECK(ps1_to_host(PS1_KSEG1_BASE + offs[i]) == (void *)(ps1ram + offs[i]));
        CHECK(ps1_from_host(ps1_to_host(PS1_KSEG1_BASE + offs[i])) == kseg0);
    }
    for (i = 0; i < 3; i++) {
        u32 off = i == 0 ? 0 : i == 1 ? 0x48 : PS1_SCRATCH_SIZE - 1;

        CHECK(ps1_to_host(SCRATCHPAD(off)) == (void *)(g_scratch + off));
        CHECK(ps1_from_host(g_scratch + off) == SCRATCHPAD(off));
    }
    CHECK((void *)MEMMAP_PTR(SCRATCHPAD(0x10)) == (void *)(g_scratch + 0x10));
    CHECK(PS1_P(u8, PS1_KSEG0_BASE + 0x100) == ps1ram + 0x100);
    CHECK(PS1_A(ps1ram + 0x100) == PS1_KSEG0_BASE + 0x100);
    /* a 32-bit address stored in data is followed to the same byte on every path */
    ps1ram[0x2000] = 0x5A;
    CHECK(*(u8 *)MEMMAP_PTR(PS1_KSEG0_BASE + 0x2000) == 0x5A);
    CHECK(*(u8 *)MEMMAP_PTR(PS1_KSEG1_BASE + 0x2000) == 0x5A);
    ps1ram[0x2000] = 0;
    /* the RAM mirrors through the first 8 MB (psx-spx): each copy is the same byte, and the way back is the first KSEG0 copy */
    for (i = 1; i < PS1_RAM_MIRROR_SIZE / PS1_RAM_SIZE; i++) {
        u32 copy = i * PS1_RAM_SIZE;

        CHECK(ps1_to_host(PS1_KSEG0_BASE + copy) == (void *)ps1ram);
        CHECK(ps1_to_host(PS1_KSEG0_BASE + copy + 0x1234) == (void *)(ps1ram + 0x1234));
        CHECK(ps1_to_host(PS1_KSEG1_BASE + copy + PS1_RAM_SIZE - 1) == (void *)(ps1ram + PS1_RAM_SIZE - 1));
        CHECK(ps1_from_host(ps1_to_host(PS1_KSEG0_BASE + copy + 0x40)) == PS1_KSEG0_BASE + 0x40);
    }
    /* Moji_draw_89_color's R14 read (m7-sanplay1): the byte after 0x801FFFFF is RAM 0 */
    CHECK(PS1_P(u8, PS1_KSEG0_BASE + PS1_RAM_SIZE - 1 + 1) == ps1ram);
}

static void test_errors(void) {
    u32 bad[] = {
        PS1_KSEG0_BASE + PS1_RAM_MIRROR_SIZE,  /* one past the last mirror of KSEG0 RAM (8 MB) */
        PS1_KSEG1_BASE + PS1_RAM_MIRROR_SIZE,
        PS1_KSEG0_BASE + PS1_RAM_MIRROR_SIZE + PS1_RAM_SIZE - 1,
        PS1_KUSEG_BASE + 0x1000,               /* KUSEG: not accepted (docs/pc-port.md) */
        PS1_KUSEG_BASE + PS1_RAM_SIZE - 1,
        PS1_SCRATCH_BASE - 1,
        PS1_SCRATCH_BASE + PS1_SCRATCH_SIZE,   /* one past the scratchpad */
        0xFFFFFFFF,
        0x12345678,
        PS1_KSEG0_BASE - 1,
        PS1_KSEG1_BASE - 1,
    };
    unsigned i;
    u8 local;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        char want[16];

        CHECK(to_host_is_fatal(bad[i]));
        snprintf(want, sizeof(want), "0x%08x", bad[i]);
        CHECK(strstr(last_message, want) != NULL);   /* the message names the value */
    }
    {
        u32 code[] = {PS1_KSEG0_BASE + 0x17618, PS1_KSEG0_BASE + 0x100000, PS1_KSEG1_BASE + 0x10000, 0, 0xDEADBEEF};

        for (i = 0; i < sizeof(code) / sizeof(code[0]); i++) {
            char want[80];

            CHECK(fn_is_fatal(code[i]));
            snprintf(want, sizeof(want), "R4: no native function registered for PS1 address 0x%08X", code[i]);
            CHECK(strstr(last_message, want) != NULL);
        }
    }
    CHECK(from_host_is_fatal(&local));
    CHECK(from_host_is_fatal(ps1ram + PS1_RAM_SIZE));          /* one past: the next object, not RAM */
    CHECK(from_host_is_fatal(moved(ps1ram, -1)));
    CHECK(from_host_is_fatal(g_scratch + PS1_SCRATCH_SIZE));
    CHECK(from_host_is_fatal((void *)1));
    CHECK(strstr(last_message, "0x1") != NULL);                /* %p of the pointer */
}

/* the default path (no hook) must abort, with the message on stderr: run it in a child (WHICH 0: ps1_to_host of a bad
 * address, 1: a call through PS1_FN) */
#ifndef _WIN32   /* the abort cases fork a child: Windows has no fork (docs/pc-windows.md, M11: a child process) */
static void abort_case(int which, const char *needle) {
    int fds[2];
    pid_t pid;
    char buf[256] = "";
    int status = 0;
    ssize_t n = 0;

    if (pipe(fds) != 0) {
        CHECK(!"pipe");
        return;
    }
    pid = fork();
    if (pid == 0) {
        struct rlimit no_core = {0, 0};

        setrlimit(RLIMIT_CORE, &no_core);   /* the abort is expected: no core dump */
        close(fds[0]);
        dup2(fds[1], 2);
        if (which == 0) {
            ps1_to_host(0xDEADBEEF);
        } else {
            PS1_FN(SelfFn, PS1_KSEG0_BASE + 0x17618)();
        }
        _exit(0);   /* not reached */
    }
    close(fds[1]);
    if (pid > 0) {
        n = read(fds[0], buf, sizeof(buf) - 1);
        waitpid(pid, &status, 0);
    }
    close(fds[0]);
    CHECK(pid > 0);
    CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT);
    CHECK(n > 0 && strstr(buf, needle) != NULL);
}

static void test_abort(void) {
    abort_case(0, "0xdeadbeef");
    abort_case(1, "R4: no native function registered for PS1 address 0x80017618");
}
#else
static void test_abort(void) {
    const char *needles[] = {"0xdeadbeef", "R4: no native function registered for PS1 address 0x80017618"};
    int i;
    for (i = 0; i < 2; i++) {
        uint32_t code;
        int timed_out;
        char args[64], output[2048];
        snprintf(args, sizeof(args), "--test-child abort-%d", i);
        CHECK(pc_test_child_run(args, 20000, &code, output, sizeof(output), &timed_out));
        CHECK(!timed_out && code == PC_TEST_ABORT);
        CHECK(strstr(output, needles[i]) != NULL);
    }
}
#endif

static void test_symbols(void) {
    /* the gen_syms symbols are the same bytes the translation reaches */
    CHECK((u8 *)&Game_stage == ps1_to_host(PS1_KSEG0_BASE + GAME_STAGE_OFF));
    CHECK((u8 *)&Game_stage == ps1ram + GAME_STAGE_OFF);
    CHECK(ps1_from_host(&Game_stage) == PS1_KSEG0_BASE + GAME_STAGE_OFF);
    CHECK((u8 *)D_800C3560 == ps1_to_host(PS1_KSEG0_BASE + D_800C3560_OFF));
    Game_stage = STAGE_ATTRACT_DEMO;
    CHECK(*(u8 *)MEMMAP_PTR(PS1_KSEG0_BASE + GAME_STAGE_OFF) == 7);
    Game_stage = STAGE_OPENING_RUIN;
}

static void test_arena(void) {
    CHECK((u8 *)g_arena == ps1ram);
    CHECK(g_arena_end - g_arena >= PS1_RAM_SIZE + (long)sizeof(selftest_prim));
    CHECK(g_arena_end - g_arena <= PS1_ARENA_LIMIT);
    /* the buffer is in the arena behind ps1ram */
    CHECK(PS1_ARENA_OFF(selftest_prim) >= PS1_RAM_SIZE);
    CHECK(PS1_ARENA_OFF(selftest_prim + sizeof(selftest_prim) - 1) < (u32)(g_arena_end - g_arena));
    CHECK(PS1_ARENA_OFF(selftest_prim) % 4 == 0);
    CHECK(g_arena + PS1_ARENA_OFF(selftest_prim) == selftest_prim);
    CHECK(PS1_ARENA_OFF(ps1ram) == 0);
    CHECK(PS1_ARENA_OFF(ps1ram + PS1_RAM_SIZE - 1) == PS1_RAM_SIZE - 1);
    /* the buffer is not PS1 RAM: translating it back is an error, and so is a pointer off the arena */
    CHECK(from_host_is_fatal(selftest_prim));
    CHECK(arena_off_is_fatal(g_arena_end));
    CHECK(arena_off_is_fatal(moved(g_arena, -1)));
    CHECK(arena_off_is_fatal(g_scratch));
    memset(selftest_prim, 0xA5, sizeof(selftest_prim));
    CHECK(selftest_prim[255] == 0xA5);
}

static void test_sdl(void) {
    const char *video;
    const char *audio;

    /* headless: the dummy drivers, no window */
    CHECK(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy"));
    CHECK(SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"));
    CHECK(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO));
    video = SDL_GetCurrentVideoDriver();
    audio = SDL_GetCurrentAudioDriver();
    CHECK(video != NULL && strcmp(video, "dummy") == 0);
    CHECK(audio != NULL && strcmp(audio, "dummy") == 0);
    CHECK(SDL_GetVersion() >= SDL_VERSIONNUM(3, 4, 0));
    SDL_Quit();
}

/* The overlay tables (docs/pc-port/closure.md, "Overlays"): a synthetic main table and two windows. The stage window holds two overlays whose
 * functions share an address, as the real ones do; which one answers is the id word in ps1ram at the window's first address. */
static void main_fn(void) {}
static void stage_a_fn0(void) {}
static void stage_a_fn1(void) {}
static void stage_b_fn0(void) {}
static void support_fn0(void) {}

#define OVL_STAGE PS1_STAGE_WINDOW
#define OVL_SUPPORT (PS1_KSEG0_BASE + 0x1D8000u)
#define OVL_RAM_END (PS1_KSEG0_BASE + PS1_RAM_SIZE)
#define MAIN_FN_ADDR (PS1_KSEG0_BASE + 0x17618u)
#define TAG_A 0x14u
#define TAG_B 0x15u

static void test_overlays(void) {
    static const Ps1FnEntry main_e[] = {{MAIN_FN_ADDR, main_fn}};
    static const char *const main_n[] = {"main_fn"};
    static const Ps1FnTable main_t = {main_e, main_n, 1, NULL, 0};
    static const Ps1FnEntry a_e[] = {{OVL_STAGE, stage_a_fn0}, {OVL_STAGE + 0x100, stage_a_fn1}};
    static const char *const a_n[] = {"st01:func_80100000", "st01:func_80100100"};
    static const Ps1FnTable a_t = {a_e, a_n, 2, NULL, 0};
    static const Ps1FnEntry b_e[] = {{OVL_STAGE, stage_b_fn0}};
    static const char *const b_n[] = {"st02:func_80100000"};
    static const Ps1FnTable b_t = {b_e, b_n, 1, NULL, 0};
    static const Ps1FnEntry s_e[] = {{OVL_SUPPORT + 0x58, support_fn0}};
    static const char *const s_n[] = {"support:func_801D8058"};
    static const Ps1FnTable s_t = {s_e, s_n, 1, NULL, 0};
    static const Ps1OvlTable stage_o[] = {{"st01", TAG_A, &a_t}, {"st02", TAG_B, &b_t}};
    static const Ps1OvlTable support_o[] = {{"support", OVL_SUPPORT + 0x58, &s_t}};
    static const Ps1OvlWindow wins[] = {{OVL_STAGE, OVL_SUPPORT, stage_o, 2}, {OVL_SUPPORT, OVL_RAM_END, support_o, 1}};
    static const Ps1OvlSet set = {wins, 2};
    u32 *stage_word = PS1_P(u32, OVL_STAGE), *support_word = PS1_P(u32, OVL_SUPPORT);
    u32 saved_stage = *stage_word, saved_support = *support_word;

    pc_r4_install(&main_t);
    /* a main table without overlay tables: an address in a window says so */
    CHECK(fn_is_fatal(OVL_STAGE) && strstr(last_message, "no overlay tables are installed") != NULL);
    pc_r4_install_overlays(&set);

    /* the main table still answers, and an address in no table is a miss that names the address */
    CHECK(!fn_is_fatal(MAIN_FN_ADDR) && PS1_FN(SelfFn, MAIN_FN_ADDR) == main_fn);
    CHECK(fn_is_fatal(MAIN_FN_ADDR + 1) && strstr(last_message, "0x80017619") != NULL);

    /* nothing loaded: the window's first word is 0 */
    *stage_word = 0;
    CHECK(fn_is_fatal(OVL_STAGE) && strstr(last_message, "nothing loaded") != NULL && strstr(last_message, "0x80100000") != NULL);
    CHECK(pc_r4_name(OVL_STAGE) == NULL);
    /* an id no overlay has */
    *stage_word = 0x99;
    CHECK(fn_is_fatal(OVL_STAGE) && strstr(last_message, "0x00000099") != NULL && strstr(last_message, "no overlay table has that id") != NULL);
    /* the same address, the loaded one answers */
    *stage_word = TAG_A;
    CHECK(PS1_FN(SelfFn, OVL_STAGE) == stage_a_fn0 && PS1_FN(SelfFn, OVL_STAGE + 0x100) == stage_a_fn1);
    CHECK(strcmp(pc_r4_name(OVL_STAGE), "st01:func_80100000") == 0);
    *stage_word = TAG_B;
    CHECK(PS1_FN(SelfFn, OVL_STAGE) == stage_b_fn0);
    CHECK(strcmp(pc_r4_name(OVL_STAGE), "st02:func_80100000") == 0);
    /* an address the loaded overlay has no function at: names the overlay and the id; st01's second function is not st02's */
    CHECK(fn_is_fatal(OVL_STAGE + 0x100) && strstr(last_message, "overlay st02") != NULL && strstr(last_message, "0x00000015") != NULL &&
          strstr(last_message, "st02:func_80100000 below") != NULL);
    *stage_word = TAG_A;
    CHECK(fn_is_fatal(OVL_STAGE + 4) && strstr(last_message, "st01:func_80100000 below") != NULL &&
          strstr(last_message, "st01:func_80100100 above") != NULL);
    /* the reverse lookup does not need the window loaded: the prefixed definition is the overlay's own */
    *stage_word = 0;
    CHECK(pc_ps1_fn_addr(stage_a_fn1) == OVL_STAGE + 0x100 && pc_ps1_fn_addr(stage_b_fn0) == OVL_STAGE);
    CHECK(pc_ps1_fn_addr(main_fn) == MAIN_FN_ADDR);
    /* SUPPORT: its id is an address inside its own window */
    *support_word = OVL_SUPPORT + 0x58;
    CHECK(PS1_FN(SelfFn, OVL_SUPPORT + 0x58) == support_fn0 && pc_ps1_fn_addr(support_fn0) == OVL_SUPPORT + 0x58);
    /* an address from the first window up that lies in none of the installed ones */
    CHECK(fn_is_fatal(PS1_OVL_WINDOW_FIRST) && strstr(last_message, "in none of the 2 windows") != NULL);

    *stage_word = saved_stage;
    *support_word = saved_support;
    pc_r4_install_overlays(NULL);
    pc_r4_install(NULL);
    CHECK(fn_is_fatal(OVL_STAGE) && strstr(last_message, "no native function registered") != NULL);
}

#ifdef _WIN32
int selftest_audio_child(const char *name);
int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--test-child") == 0) {
        pc_test_child_init();
        if (strcmp(argv[2], "abort-0") == 0) {
            ps1_to_host(0xDEADBEEF);
            return 10;
        }
        if (strcmp(argv[2], "abort-1") == 0) {
            PS1_FN(SelfFn, PS1_KSEG0_BASE + 0x17618)();
            return 10;
        }
        return selftest_audio_child(argv[2]);
    }
#else
int main(void) {
#endif
    test_translation();
    test_errors();
    test_abort();
    test_symbols();
    test_arena();
    test_overlays();
    test_sdl();
    selftest_sound_clock(check_in);
    selftest_xa_resample(check_in);
    selftest_audio_out(check_in);
    selftest_audio_sink(check_in);
    selftest_jev_foe(check_in);
    selftest_jev_wrec(check_in);
    if (n_failed != 0) {
        printf("pc-selftest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-selftest: PASS (%d checks; SDL %d.%d.%d, arena %ld bytes)\n", n_checks, SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
           SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()), (long)(g_arena_end - g_arena));
    return 0;
}
