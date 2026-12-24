/* Synthetic scenes for the flicker capture (src/pc/features/flickcap/; tests/test_pc_flickcap.py): `SCENE LOG` plays 12 passes of a small frame
 * loop, two display buffers and two ordering tables as in the game, whose even and odd pictures differ in one way, and writes the log. A third
 * argument `fixed` turns "Fix flicker" on.
 * The drawing goes through the renderer switch, as the game's does. FLICKCAP_RENDERER in the environment (a build with the Vulkan
 * renderer): `shadow` plays the scene in shadow mode, every frame compared, and prints the switch's report; `shadow-plain` the same
 * without the capture (the comparisons a capture must leave as they are); `vulkan` asks for the capture on the Vulkan renderer,
 * which is refused in one line. */
#include "common.h"
#include "gpu_classic.h"
#include "gpu_select.h"
#include "hooks.h"
#include "memmap.h"
#include "pc_hooks.h"
#include "ps1ptr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/pc/features/flickcap/flickcap.h"

#define PASSES 12u
#define BUFFERS 0x10000u    /* two packet buffers in the RAM image */
#define BUFFER_SIZE 0x4000u

static const PcDrawObserver *seen;
void __wrap_pc_hooks_set_draw_observer(const PcDrawObserver *o);
void __wrap_pc_hooks_set_draw_observer(const PcDrawObserver *o) {
    seen = o;
}

static u32 table;       /* the game's "buffer being filled" word */
static u32 at, last_tag;

static u32 *word(u32 off) {
    return (u32 *)(g_arena + off);
}

static void source(int kind, u32 id, int depth) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_KSEG0_BASE + at;
    seen->source(kind, id, depth);
}

/* one textured quad, corners x0,y0..x1,y1, texture u0..u1 */
static void quad(u32 colour, s32 x0, s32 y0, s32 x1, s32 y1, u32 u0, u32 u1) {
    const s32 x[4] = {x0, x1, x0, x1}, y[4] = {y0, y0, y1, y1};
    const u32 uv[4] = {u0, u1, u0 | 0x3F00u, u1 | 0x3F00u};
    u32 *w = word(at), i;

    *word(last_tag) = (*word(last_tag) & 0xFF000000u) | at;
    w[0] = 9u << 24 | 0xFFFFFFu;
    w[1] = 0x2C000000u | colour;
    for (i = 0; i < 4; i++) {
        w[2 + i * 2] = ((u32)y[i] & 0xFFFFu) << 16 | ((u32)x[i] & 0xFFFFu);
        w[3 + i * 2] = uv[i] | (i == 1 ? 0x01080000u : 0);      /* 15-bit texture page at x 512 */
    }
    last_tag = at;
    at += 40;
}

#define RED 0x0000F0u
#define GREEN 0x00F000u
#define BLUE 0xF00000u

static void back(void) {
    source(PC_DRAW_TILE, 0x101, 0x1000);
    quad(BLUE, 0, 0, 320, 240, 0, 8);
}

static void wall(int kind, u32 id) {
    source(kind, id, 0x1000);
    quad(RED, 100, 100, 150, 140, 0, 63);
}

static int build(const char *scene, u32 pass) {
    int odd = (pass & 1u) != 0;

    if (strcmp(scene, "steady") == 0) {
        back();
        wall(PC_DRAW_TILE, 0x202);
        source(PC_DRAW_OBJECT, 7, 0x400);
        quad(GREEN, (s32)pass * 20, 20, (s32)pass * 20 + 20, 60, 0, 63);     /* walks across: a change, no flicker */
    } else if (strcmp(scene, "order") == 0) {
        back();
        if (odd) wall(PC_DRAW_TILE, 0x202);
        source(PC_DRAW_TILE, 0x303, 0x1000);
        quad(GREEN, 90, 90, 160, 150, 0, 63);
        if (!odd) wall(PC_DRAW_TILE, 0x202);
    } else if (strcmp(scene, "size") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, 0x1000);
        quad(RED, 100, odd ? -500 : -300, 150, 140, 0, 63);
    } else if (strcmp(scene, "wrap") == 0) {     /* the same picture every pass, a wall far below the screen: the offset of the lower buffer tears it */
        back();
        source(PC_DRAW_TILE, 0x202, 0x1000);
        quad(RED, 100, 760, 150, 780, 0, 63);
    } else if (strcmp(scene, "facenear") == 0 || strcmp(scene, "screen") == 0) {
        back();
        source(PC_DRAW_MODEL, 0x5000, 0x400);
        if (!odd) {
            quad(RED, 100, 100, 150, 140, 0, 63);
        } else {
            s16 *v = MEMMAP_PTR(SCRATCHPAD(0x160));

            memset(v, 0, 16);
            v[0] = v[4] = -100, v[2] = v[6] = 400, v[5] = v[7] = 200;       /* a face over the whole screen */
            seen->reject(scene[0] == 'f' ? PC_DRAW_FACE_NEAR : PC_DRAW_FACE_SCREEN, 0xC0, 0x003F0000u, 0x3F3F3F00u);
        }
    } else if (strcmp(scene, "list") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, 0x300);
        if (!odd) quad(RED, 100, 100, 150, 140, 0, 63);
        else seen->reject(PC_DRAW_LIST_CULL, 3, 0, 0);
    } else if (strcmp(scene, "objnear") == 0 || strcmp(scene, "far") == 0) {
        back();
        source(PC_DRAW_SPRITE, 0x6000, 0x30);
        if (!odd) quad(RED, 100, 100, 150, 140, 0, 63);
        else seen->reject(PC_DRAW_OBJECT_NEAR, scene[0] == 'o' ? 0x20 : 0x7000, 0, 0);
    } else if (strcmp(scene, "level") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, odd ? 0x1C20 : 0x1C21);
        quad(odd ? RED : GREEN, 100, 100, 150, 140, odd ? 0 : 64, odd ? 63 : 127);
    } else if (strcmp(scene, "split") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, 0x300);
        if (odd) {
            quad(RED, 100, 100, 150, 140, 0, 63);
        } else {
            quad(GREEN, 100, 100, 125, 140, 0, 31);
            quad(GREEN, 125, 100, 150, 140, 32, 63);
        }
    } else if (strcmp(scene, "srcgone") == 0) {
        back();
        if (odd) wall(PC_DRAW_TILE, 0x202);
    } else if (strcmp(scene, "shade") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, 0x1000);
        quad(odd ? RED : GREEN, 100, 100, 150, 140, 0, 63);
    } else if (strcmp(scene, "saturated") == 0 || strcmp(scene, "timing") == 0) {
        back();
        source(PC_DRAW_TILE, 0x202, 0x100);
        quad(RED, 100, 100, 1023, 140, 0, 63);
    } else {
        return -1;
    }
    return 0;
}

static void no_top(const PcPassEvent *ev) {
    (void)ev;
}

static void no_built(void) {
}

static void no_source(int kind, u32 id, int depth) {
    (void)kind;
    (void)id;
    (void)depth;
}

static void no_reject(int reason, int depth, u32 uv01, u32 uv23) {
    (void)reason;
    (void)depth;
    (void)uv01;
    (void)uv23;
}

static const PcDrawObserver nobody = {no_top, no_built, no_source, no_reject};

int main(int argc, char **argv) {
    const char *renderer = getenv("FLICKCAP_RENDERER");
    int plain = renderer != NULL && strcmp(renderer, "shadow-plain") == 0;
    char err[256];
    u32 pass;
    FILE *f;
    u32 first = 1, last = 0;
    const u32 white[3] = {0x02FFFFFFu, 512, 256u << 16 | 256u};

    if (argc > 3 && strcmp(argv[3], "fixed") == 0) {
        gpu_soft_set_offset_wrap(0);
        argc--;
    }
    if (argc < 3 || (f = fopen(argv[2], "w")) == NULL || (argc > 3 && pc_flickcap_parse_passes(argv[3], &first, &last) != 0)) {
        fprintf(stderr, "bad arguments\n");
        return 2;
    }
    gpu_select_reset();
    gpu_select_install();
    if (renderer != NULL && gpu_select_set_mode(strcmp(renderer, "vulkan") == 0 ? GPU_SELECT_VULKAN : GPU_SELECT_SHADOW, 1, err,
                                                sizeof(err)) != 0) {
        fprintf(stderr, "no renderer %s: %s\n", renderer, err);
        return 2;
    }
    (void)gpu_select_gp0(white, 3);
    if (plain) {
        seen = &nobody;
    } else if (pc_flickcap_start(f, &table, first, last, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    table = PS1_KSEG0_BASE + BUFFERS;
    *word(BUFFERS) = 0xFFFFFFu;
    for (pass = 1; pass <= PASSES; pass++) {
        PcPassEvent ev = {pass, 1, pass};
        u32 y = (pass & 1u) * 256u, base;
        const u32 env[4] = {0xE1000400u, 0xE3000000u | y << 10, 0xE4000000u | (y + 239u) << 10 | 319u, 0xE5000000u | y << 11};
        int late = strcmp(argv[1], "timing") == 0 && pass == 6;

        seen->top(&ev);
        gpu_select_gp1(0x05000000u | (late ? y : 256u - y) << 10);  /* shows the other buffer; the late flip the one drawn into */
        (void)gpu_select_gp0(env, 4);
        gpu_walk_ot(word(table - PS1_KSEG0_BASE));
        base = BUFFERS + (pass & 1u) * BUFFER_SIZE;
        table = PS1_KSEG0_BASE + base;
        *word(base) = 0xFFFFFFu;
        last_tag = base;
        at = base + 4;
        if (build(argv[1], pass) != 0) {
            fprintf(stderr, "no scene %s\n", argv[1]);
            return 2;
        }
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_KSEG0_BASE + at;
        seen->built();
    }
    if (!plain && (pc_flickcap_stop() != 0 || seen != NULL)) {
        return 1;
    }
    printf("vram %08x\n", (unsigned)gpu_select_vram_hash());
    if (renderer != NULL) {
        (void)gpu_select_report(stdout);
    }
    return 0;
}
