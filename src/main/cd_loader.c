#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ps1ops.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "cdring.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/Stack_switch_high.c. The original saves the
 * stack pointer in Stack_high_saved_sp and moves the stack to 0x80280800, copying the live stack around it there with Memory_copy_blocks32 (the whole
 * scratchpad when the stack is on it, else 0x1000 bytes around the old $sp); its partner Stack_restore_high reloads $sp. C cannot move $sp, so the
 * native build stays on its own stack: both are empty here (no other code reads Stack_high_saved_sp, and neither has a caller). */
void Stack_switch_high(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Stack_switch_high);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by hand and by src/pc/functest/Stack_switch_high.c. The original reloads $sp from Stack_high_saved_sp (no copy back);
 * see Stack_switch_high: the stack switch is not done natively. */
void Stack_restore_high(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Stack_restore_high);
#endif

/* Copies `count` words from `src` to `dst` (a do-while: at least one). */
void Memory_copy_words(s32 *src, s32 *dst, s32 count) {
    do {
        *dst++ = *src++;
    } while (--count != 0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Memory_copy_blocks16.c
 * (pc_functest: block counts and overlaps against the asm's loads and stores). Copies
 * `count` blocks of 16 bytes (a do-while: at least one block); no match found, docs/hard.md. */
void Memory_copy_blocks16(void *src, void *dst, s32 count) {
    u32 *s = src;
    u32 *d = dst;
    u32 w0, w1, w2, w3;

    do {
        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
        w0 = s[0];
        w1 = s[1];
        w2 = s[2];
        w3 = s[3];
        d[0] = w0;
        d[1] = w1;
        d[2] = w2;
        d[3] = w3;
        s += 4;
        d += 4;
    } while (--count != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_copy_blocks16);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Memory_copy_blocks32.c
 * (pc_functest: block counts and overlaps against the asm's loads and stores). Copies
 * `blocks` blocks of 32 bytes (a do-while: at least one block); no match found, docs/hard.md. */
void Memory_copy_blocks32(void *src, void *dst, s32 blocks) {
    u32 *s = src;
    u32 *d = dst;
    u32 w0, w1, w2, w3, w4, w5, w6, w7;

    do {
        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
        w0 = s[0];
        w1 = s[1];
        w2 = s[2];
        w3 = s[3];
        w4 = s[4];
        w5 = s[5];
        w6 = s[6];
        w7 = s[7];
        d[0] = w0;
        d[1] = w1;
        d[2] = w2;
        d[3] = w3;
        d[4] = w4;
        d[5] = w5;
        d[6] = w6;
        d[7] = w7;
        s += 8;
        d += 8;
    } while (--blocks != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_copy_blocks32);
#endif

extern u32 Cd_image_marked_pages;
extern u8 D_800AD168[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Cd_flush_marked_image_pages.c
 * (pc_functest: every page set, the inner loop's 16 blocks, the set cleared). Not
 * attempted for a match. Copies the image pages the loader marked in the bit set Cd_image_marked_pages (bit n: page n of 0x200 bytes at D_800AD168)
 * 0x4000 bytes on, then clears the set. */
void Cd_flush_marked_image_pages(void) {
    u32 mask = Cd_image_marked_pages;
    u8 *page = D_800AD168;
    s32 i;

    for (i = 0; i < 32; i++) {
        if (mask & 1) {
            Memory_copy_blocks32(page, page + 0x4000, 0x10);
        }
        page += 0x200;
        mask >>= 1;
    }
    Cd_image_marked_pages = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Cd_flush_marked_image_pages);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Memory_range_zero.c
 * (pc_functest: one word to 0x400 words, the region's ends, random ranges). Zeroes
 * the words from `first` up to and including `last`; 2 lines / 24 vs 20 B, docs/hard/hard-m7-mainretry3.md. */
void Memory_range_zero(void *first, void *last) {
    u32 *p = first;
    u32 *end = last;

    do {
        *p = 0;
        PC_HOOK(cpu_clear_word);
    } while (end != p++);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_zero);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/Memory_range_clear.c
 * (pc_functest). Fills the words from `first` up to and including `last` with -1 (the twin of Memory_range_zero); 4 lines / 28 vs 24 B, docs/hard/hard-m7-mainretry3.md. */
void Memory_range_clear(void *first, void *last) {
    s32 *p = first;
    s32 *end = last;

    do {
        *p = -1;
    } while (end != p++);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_clear);
#endif

/* Memory_range_is_clear: checks an inclusive word range for the cleared value -1.
 * Returns zero when every word is clear, otherwise -1; writes no memory. */
#ifdef NON_MATCHING
/* FUNCTIONAL: inclusive scan of the word range, returning -1 on the first
 * value other than -1, or zero when the entire range is clear.
 * Equivalence test: src/pc/functest/Memory_range_is_clear.c; 3 lines, 40 / 40 B (docs/hard/hard-m7-mainretry3.md).
 * The m7-hasm1 MATCH (a -1 local read twice) was refused by devicelint D4; back here under TAIL-Q2b (docs/hard/hard-m7-hasm1.md). */
s32 Memory_range_is_clear(s32 *first, s32 *last) {
    for (;;) {
        if (*first != -1) {
            return -1;
        }
        if (last == first) {
            return 0;
        }
        first++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_is_clear);
#endif

/* Test whether the PS1 stack address is below the unsigned limit.
 * The native macro returns zero because the host stack has no PS1 address. */
u32 Stack_test_below_limit(u32 limit) {
    return PS1_SP_BELOW(limit);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Memory_clear_mask_bits.c
 * (pc_functest: edge-value pairs, src == dst, every overlap).
 * Register allocation only (7 differing lines, 52 / 52 B; docs/hard/hard-m7-mainretry3.md). */
/* Clears in dst (64 words) every bit set in src. */
void Memory_clear_mask_bits(s32 *src, s32 *dst) {
    s32 *end = src + 0x40;
    s32 ones = -1;
    s32 a, b;

    do {
        a = *src;
        b = *dst;
        a = a & b;
        *dst = b & (a ^ ones);
        src++;
        dst++;
    } while (end != src);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_clear_mask_bits);
#endif

/* Raise the PS1 break exception with code parts 1 and 6.
 * The native macro sends those parts to the break_trap hook. */
void Cpu_break_1_6(void) {
    PS1_BREAK(1, 6);
}

void Memory_copy_blocks16(void *src, void *dst, s32 count);

/* Copies each marked 0x200-byte image page to its corresponding
 * page 0x4000 bytes farther into the buffer. Consumes the 32-bit
 * page mask from low to high. */
void Cd_copy_marked_image_pages(void) {
    s32 page;

    for (page = 0; page < 0x20; page++) {
        if (Cd_image_marked_pages & 1) {
            Memory_copy_blocks16(&D_800AD168[page * 0x200], &D_800AD168[0x4000 + page * 0x200], 0x20);
        }
        Cd_image_marked_pages >>= 1;
    }
}

extern RECT Stage_image_rect_0, Stage_image_rect_1; /* the two destination rectangles */
extern u8 Stage_image_buffer[]; /* the image data; the second rectangle's is 0x2000 bytes on */

/* Upload the stage image buffer to two VRAM rectangles at the end of the frame.
 * The second image begins 0x2000 bytes into the buffer. */
void Stage_image_upload(void) {
    LoadImage(&Stage_image_rect_0, Stage_image_buffer);
    LoadImage(&Stage_image_rect_1, Stage_image_buffer + 0x2000);
}

/* Stage_main_step prepares the 0x4000-byte image at Stage_image_buffer for upload.
 * Pixels 0 and 0x8000 end up zero. All other pixels get bit 15 set.
 * The upload reads two 0x2000-byte blocks from the same buffer. */
void Stage_image_set_stp_bits(void) {
    s32 pixel_index = 0x2000;
    s32 mask_bit = 0x8000;
    u16 *pixels = (u16 *)Stage_image_buffer;
    u16 pixel; /* NEEDED: u32 14 differing lines, 76 against 80 B; s32 14 lines (formlint) */

    do {
        pixel = *pixels;
        PC_HOOK(cpu_mask_halfword, pixel != 0);
        if (pixel != 0) {
            if (pixel == mask_bit) {
                *pixels = 0;
            } else {
                *pixels = pixel | 0x8000;
            }
        }
        pixel_index++;
        pixels++;
    } while (pixel_index < 0x4000);
}

extern u8 D_800AD168[], D_80098B70[]; /* extents unknown; incomplete arrays preserve absolute addressing */

/* The title task copies three 0x100-byte image blocks before entering
 * its state loop. The blocks at offsets 0, 0x100 and 0x1300 in the image
 * buffer occupy successive slots in D_80098B70. The copy count is in
 * units of 32 bytes. */
void Title_copy_image_blocks(void) {
    Memory_copy_blocks32(D_800AD168, D_80098B70, 8);
    Memory_copy_blocks32(D_800AD168 + 0x100, D_80098B70 + 0x100, 8);
    Memory_copy_blocks32(D_800AD168 + 0x1300, D_80098B70 + 0x200, 8);
}

extern u16 Game_fade_level[];     /* the fade level, a signed halfword (read as s16); extent unknown, an incomplete array keeps absolute addressing */
extern u16 Fade_palette_image[];     /* 16-bit (5-5-5, bit 15 the mask) colours, 256 per row; the darkened copy is 0x2000 colours further */
typedef struct {
    u16 x; /* of a 128-colour run in Fade_palette_image */
    u16 y;
} PalRun;
PS1_LAYOUT(PalRun, 4);
extern PalRun Fade_palette_runs[]; /* two runs */

/* MATCHING (m7-swfix23; was FUNCTIONAL). The run table read per field (as bytes at Fade_palette_runs / D_80097A3A cc1 kept both addresses in
 * registers: 53 differing lines) and the destination pointer declared inside the inner loop (a farm permuter find): declared with `palette`,
 * cc1 computes the `fade_level < 0x41` test once before the loops, the original on every colour (14 lines). Native test src/pc/functest/Fade_build_darkened_palettes.c (kept). */
/* Writes the darkened copy of two 128-colour runs of the palette image Fade_palette_image (at 0x2000 colours further): at fade levels 0x21..0x40
 * every 5-bit channel loses 8, and at 0..0x20 it loses 0x12 (never below 0). Other levels copy the colours unchanged.
 * Bit 15 is preserved. */
void Fade_build_darkened_palettes(void) {
    s32 fade_level = (s16)Game_fade_level[0];
    u32 run_index;
    u32 colour_index;
    u16 *palette = Fade_palette_image;

    for (run_index = 0; run_index < 2; run_index++) {
        for (colour_index = 0; colour_index < 0x80; colour_index++) {
            u32 colour = palette[(Fade_palette_runs[run_index].y << 8) + (colour_index + Fade_palette_runs[run_index].x)];
            s32 red = colour & 0x1F;
            s32 green = (colour >> 5) & 0x1F;
            s32 blue = (colour >> 10) & 0x1F;
            s32 high_bit = colour & 0x8000;
            u16 *darkened = palette + 0x2000;

            if ((u32)fade_level < 0x41) {
                if ((u32)fade_level >= 0x21) {
                    red -= 8;
                    green -= 8;
                    blue -= 8;
                } else {
                    red -= 0x12;
                    green -= 0x12;
                    blue -= 0x12;
                }
                if (red < 0) {
                    red = 0;
                }
                if (green < 0) {
                    green = 0;
                }
                if (blue < 0) {
                    blue = 0;
                }
                colour = high_bit | ((u32)blue << 10) | ((u32)green << 5) | red;
            }
            darkened[(Fade_palette_runs[run_index].y << 8) + (colour_index + Fade_palette_runs[run_index].x)] = colour;
        }
    }
}

extern s16 Fade_overlay_enable[]; /* nonzero: the fade overlay is drawn */
extern u16 Fade_overlay_colour; /* its colour (one value for r, g and b) */
extern u32 D_80098934[]; /* the address of the buffer being filled */

extern TILE Fade_overlay_tiles[]; /* the two full-screen TILEs, one per display buffer */
extern DR_MODE Fade_overlay_draw_modes[]; /* the two draw-mode packets before them */

typedef struct {
    u8 pad0[0x74];
    u32 ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} FadeDB;
PS1_LAYOUT(FadeDB, 0x78); /* the view's extent (up to the entry used), not the size of the display buffer */

/* When the fade is enabled, draw a full-screen tile in the current display buffer (D_80098934).
 * setRGB0 reads the scratchpad buffer index for each channel and writes the low byte of the fade colour.
 * The two links use one fresh index. In the second ordering-table entry the draw mode comes first,
 * followed by the tile and the previous contents of the entry. */
void Fade_draw_overlay(void) {
    if (Fade_overlay_enable[0] != 0) {
        FadeDB *displayBuffer;
        s32 bufferIndex;

        setRGB0(&Fade_overlay_tiles[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))], Fade_overlay_colour, Fade_overlay_colour, Fade_overlay_colour);
        bufferIndex = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        displayBuffer = PS1_P(FadeDB, D_80098934[0]);
        addPrim(&displayBuffer->ot1, &Fade_overlay_tiles[bufferIndex]);
        addPrim(&displayBuffer->ot1, &Fade_overlay_draw_modes[bufferIndex]);
    }
}

/* The head of the block at Fade_ctl (PS1-layout): the fade task's control record. The mode and the other fields are also reached by the
 * single-symbol names Fade_ctl_phase .. Fade_overlay_colour below; the record is the declared object so that an access through it has its extent. */
typedef struct {
    s8 kind; /* +0, the routine the task runs (Fade_task_handlers) / the request's mode */
    s8 mode; /* +1, the phase */
    u8 pad2[2];
    u8 b4;   /* +4, the stage-load steps' counter (Fade_ctl_counter); Fade_start_task clears it with the three bytes after it as one word */
    u8 b5;   /* +5..+7 are cleared with the counter */
    u8 b6;
    u8 b7;
    s16 h8;
    s16 hA;
    u16 hC;
    u16 hE;
} FadeCtl;
PS1_LAYOUT(FadeCtl, 0x10);
extern FadeCtl Fade_ctl;

extern s8 Fade_ctl_step, Fade_ctl_substep;
extern s8 Fade_ctl_counter; /* the stage-load steps' counter: FadeCtl.b4, the low byte of the word Fade_start_task clears whole */
extern s16 Fade_timer[];

extern u8 Fade_ctl_phase;
extern u16 Fade_rate;
extern s16 Fade_request_times[]; /* the fade time for each group of eight requests */
extern u16 Fade_request_rates[]; /* the rate for each of the four requests of a group */
extern TILE Fade_overlay_tiles[];
extern DR_MODE Fade_overlay_draw_modes[];
void Thread_open_slot(s32 idx, void (*fn)(void));
void Fade_dispatch_task(void);

/* Start task 2 when the fade timer is zero. Requests 0..3 and 8..11 use
 * fade kind 0; 5..7 and 13..15 use kind 1 (game-over entry uses 0xB and 0xF).
 * The other requests select load-screen phases and leave the timer at -1.
 * Prepare the full-screen tile and draw mode for both display buffers. */
void Fade_start_task(u32 request) {
    u32 buffer_index;
    TILE *tile;

    if (Fade_timer[0] != 0) {
        return;
    }
    switch (request) {
    case 0: case 1: case 2: case 3: case 8: case 9: case 10: case 11:
        Fade_ctl.kind = 0;
        Fade_timer[0] = Fade_request_times[(s32)request >> 3];
        Fade_rate = Fade_request_rates[request & 3];
        break;
    case 5: case 6: case 7: case 13: case 14: case 15:
        Fade_ctl.kind = 1;
        Fade_timer[0] = Fade_request_times[(s32)request >> 3];
        Fade_rate = Fade_request_rates[request & 3];
        break;
    case 16: case 17: case 18:
        Fade_ctl.kind = 2;
        Fade_ctl_substep = request - 0x10;
        Fade_ctl_phase = 0;
        Fade_ctl_step = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    case 19:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 1;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    case 20:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 2;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    case 21:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 3;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    case 22:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 4;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    case 23:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 5;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    default:
        Fade_ctl.kind = 2;
        Fade_ctl_phase = 0;
        Fade_ctl_step = 0;
        Fade_ctl_substep = 0;
        PS1_SET_BYTE_QUAD(Fade_ctl.b4, Fade_ctl.b5, Fade_ctl.b6, Fade_ctl.b7, 0, 0, 0, 0);
        Fade_timer[0] = -1;
        break;
    }
    for (buffer_index = 0; buffer_index < 2; buffer_index++) {
        setlen(&Fade_overlay_tiles[buffer_index], 3);
        tile = &Fade_overlay_tiles[buffer_index];
        setcode(tile, 0x62);
        tile->w = 0x140;
        tile->x0 = 0;
        tile->y0 = 0;
        tile->h = 0xF0;
        SetDrawMode(&Fade_overlay_draw_modes[buffer_index], 0, 0, GetTPage(2, 2 - (Fade_ctl.kind & 1), 0, 0), NULL);
    }
    Thread_open_slot(2, Fade_dispatch_task);
}

extern u32 Fade_task_handlers[]; /* code addresses of the routines the mode Fade_ctl selects */

/* Dispatch task 2 by fade kind. Kinds 0 and 1 step a fade. Kind 2
 * runs the load-screen task. */
void Fade_dispatch_task(void) {
    PS1_FN(ModeFn, Fade_task_handlers[Fade_ctl.kind])();
}

extern u8 Fade_ctl_phase;
void Thread_yield_with_value(s16 value);

/* MATCHING (m7-swfix19; was FUNCTIONAL): the C was already byte for byte the asm (`tools/diff.py Fade_task` with the #ifdef dropped:
 * MATCH). */

/* The fade task (never returns): sets the fade colour Fade_overlay_colour from the sign of the fade-in count, then yields every frame while it steps
 * the level hE by the rate hC: mode 0 down to 0, mode 1 up to 0xFF (each then loads the next rate from the scratchpad byte 1 and goes to mode 2),
 * mode 2 counts the rate down and, at 0, clears the busy flag h8 if hA is 1, clears hA and calls Thread_exit.
 * Name source: behaviour (the task that steps the fade level of its control record FadeCtl Fade_ctl; m7-swfix19). */
void Fade_task(void) {
    FadeCtl *fade = &Fade_ctl;

    if (fade->hA > 0) { /* codegen: fade->hA is read again for the mode-2 test; one local for both reads: 29 differing lines, 384 -> 396 B */
        fade->mode = 0;
        fade->hE = 0xFF;
    } else {
        fade->mode = 1;
        fade->hE = 0;
    }
    fade->b4 = 0;
    fade->h8 = 1;
    for (;;) {
        switch (fade->mode) {
        case 0:
            fade->hE -= fade->hC;
            if ((s16)fade->hE <= 0) {
                fade->hE = 0;
                fade->mode = 2;
                fade->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 1:
            fade->hE += fade->hC;
            if ((s16)fade->hE >= 0x100) {
                fade->hE = 0xFF;
                fade->mode = 2;
                fade->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 2:
            if ((s16)fade->hC == 0) {
                if (fade->hA == 1) {
                    fade->h8 = 0;
                }
                fade->hA = 0;
                Thread_exit();
            } else {
                fade->hC = fade->hC - 1;
            }
            break;
        }
        Thread_yield_with_value(1);
    }
}

extern u32 Load_screen_step_handlers[]; /* code addresses of the stage-load steps */
extern u8 Load_screen_phase_steps[];  /* step numbers, four per phase Fade_ctl_phase, indexed by Fade_ctl_step */

/* MATCHING (m7-swfix19; was FUNCTIONAL, 2 lines off): the step table is held in a local and its phase row formed first, (steps + phase * 4)[step];
 * indexing Load_screen_phase_steps[phase * 4 + step] directly adds the step to the row offset before the table (the two addu swapped). Never returns (a task
 * entry). */

/* The stage-load task (never returns): runs the step routine the tables name for the phase (Fade_ctl_phase) and step (Fade_ctl_step), then yields a frame.
 * Name source: behaviour (the loading task that runs the Load_screen_* steps of Load_screen_step_handlers; m7-swfix19). */
void Load_screen_task(void) {
    u8 *steps = Load_screen_phase_steps;

    for (;;) {
        PS1_FN(ModeFn, Load_screen_step_handlers[(steps + (s8)Fade_ctl_phase * 4)[Fade_ctl_step]])();
        Thread_yield_with_value(1);
    }
}

/* the stage-load steps Load_screen_begin_step0 and Load_screen_begin_step (declared outside the NON_MATCHING block: Load_screen_begin_step is plain C) */
extern s32 Frame_skip_draw_otag, Frame_skip_scene_draw, Frame_prim_bank; /* Frame_skip_scene_draw a scalar here, [] elsewhere in main: the [] form builds its address once (lui/addiu, then lw/sw) where this file reloads it per access */
extern s16 D_800C0C4A, D_800C0C5E, D_800C0C66, D_800C0CDA, D_800C0CEE, D_800C0CF6;
extern s8 D_800C0C72, D_800C0C73, D_800C0C74, D_800C0D02, D_800C0D03, D_800C0D04;
void Load_screen_quads_init(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm (`tools/diff.py Load_screen_begin_step0` with the #ifdef dropped: MATCH)
 * and its jump table now sits in the file's .rodata where the original has it (`make check` byte-identical), so the recorded blocker
 * (docs/rodata.md) no longer holds. */

/* Entry 0 of the loading task's step table Load_screen_step_handlers, the same code as entry 7, Load_screen_begin_step (hence the name).
 * Stage-load step 0 of the phase: once the frame's buffer byte (scratchpad 0) is nonzero it zeroes the two display buffers' drawing offsets
 * and flags, calls Moji_work_stop_all, sets the three flags Frame_skip_draw_otag / Frame_skip_scene_draw / Frame_prim_bank, builds the loading-screen primitives with
 * Load_screen_quads_init and goes to sub-step 1; sub-step 1 returns to 0 and advances the step Fade_ctl_step. */
void Load_screen_begin_step0(void) {
    switch (Fade_ctl_substep) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0;
            D_800C0C74 = 0;
            D_800C0C73 = 0;
            D_800C0CF6 = 0;
            D_800C0CEE = 0;
            D_800C0CDA = 0;
            D_800C0D04 = 0;
            D_800C0D03 = 0;
            Moji_work_stop_all();
            Frame_skip_draw_otag = 1;
            Frame_skip_scene_draw = 1;
            Frame_prim_bank = 1;
            Fade_ctl_substep = Fade_ctl_substep + 1;
            Load_screen_quads_init();
        }
        break;
    case 1:
        Fade_ctl_substep = 0;
        Fade_ctl_step += 1;
        break;
    }
}

/* Loading-screen step (entry 7 of the step table Load_screen_step_handlers, which the loading task Load_screen_task runs once per frame): waits until the frame's buffer byte (scratchpad 0) is
 * non-zero, then clears the drawing offsets and clip flags of the two display records, calls Moji_work_stop_all (closes the message windows), sets the three busy flags Frame_skip_draw_otag,
 * Frame_skip_scene_draw and Frame_prim_bank, builds the loading screen's primitives (Load_screen_quads_init) and goes to sub-state 1; sub-state 1 returns to 0 and advances the step byte Fade_ctl_step.
 * No arguments, no result. The same code as entry 0, Load_screen_begin_step0 (named for it when it matched, m7-swfix18; the compiler makes a jump table for that copy only). The names of the
 * step, sub-step and phase bytes (Fade_ctl_step, Fade_ctl_substep, Fade_ctl_phase) are not given: the same bytes are the state of the fade effect (Fade_start_task) and the writers of Fade_ctl
 * are not all traced.
 * Name source: behaviour (it starts a loading screen: the busy flags, the cleared display records and the screen's primitives). */
void Load_screen_begin_step(void) {
    switch (Fade_ctl_substep) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0;
            D_800C0C74 = 0;
            D_800C0C73 = 0;
            D_800C0CF6 = 0;
            D_800C0CEE = 0;
            D_800C0CDA = 0;
            D_800C0D04 = 0;
            D_800C0D03 = 0;
            Moji_work_stop_all();
            Frame_skip_draw_otag = 1;
            Frame_skip_scene_draw = 1;
            Frame_prim_bank = 1;
            Fade_ctl_substep = Fade_ctl_substep + 1;
            Load_screen_quads_init();
        }
        break;
    case 1:
        Fade_ctl_substep = 0;
        Fade_ctl_step += 1;
        break;
    }
}

/* MATCHING (m7-swfix19; was FUNCTIONAL): the sub-step advance written `Fade_ctl_substep++` (found by a 15-min farm permuter run, reduced by hand);
 * the switch compiles to branches, so the recorded jump-table blocker (docs/rodata.md) never applied (`make check` byte-identical). */
/* Stage-load step: waits for the buffer byte (scratchpad 0) to be 0 and the flags Frame_skip_scene_draw / Frame_prim_bank to clear, then, with the byte
 * nonzero and Frame_skip_scene_draw clear, sets the two display buffers' drawing offsets (0x100) and flags, clears Frame_skip_draw_otag and goes to sub-step 1;
 * sub-step 1 clears Frame_skip_draw_otag and Fade_timer and calls Thread_exit (ends the fade task).
 * Name source: behaviour, and its slot: entry 1 of the step table Load_screen_step_handlers, a near twin of entry 8 (Load_screen_end_step, proposed
 * Load_screen_end_step) that also clears Frame_prim_bank (m7-swfix19; the suffix as Load_screen_begin_step0's). */
void Load_screen_end_step1(void) {
    switch (Fade_ctl_substep) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == 0) {
            if (Frame_skip_scene_draw != 0) {
                Frame_skip_scene_draw = 0;
                Frame_prim_bank = 0;
            }
        } else if (Frame_skip_scene_draw == 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0x100;
            D_800C0C74 = 1;
            D_800C0C72 = 0;
            D_800C0C73 = 1;
            D_800C0CF6 = 0x100;
            D_800C0CEE = 0x100;
            D_800C0CDA = 0;
            D_800C0D04 = 1;
            D_800C0D02 = 0;
            D_800C0D03 = 1;
            Frame_skip_draw_otag = 0;
            Frame_skip_scene_draw = 0;
            Frame_prim_bank = 0;
            Fade_ctl_substep++; /* codegen: with `+= 1` the add is scheduled after the 0x100 stores, which then come first: 22 differing lines, score 820 */
        }
        break;
    case 1:
        Frame_skip_draw_otag = 0;
        Fade_timer[0] = 0;
        Thread_exit();
        break;
    }
}

/* Loading-screen step (entry 8 of the step table Load_screen_step_handlers), the last one: it waits until the frame's buffer byte (scratchpad 0) is non-zero, resets the drawing offsets and
 * clip flags of the two display records (D_800C0C4A... and D_800C0CDA..., 0x100 wide, flags 1) and the busy flags, then (sub-state 1) clears the busy flag Frame_skip_draw_otag and the
 * fade's busy flag Fade_timer and ends the loading task through Thread_exit (the thread's end; it does not return to this step). No arguments, no result. Runs once per
 * frame while the loading task is in this step. The meaning of the flag Frame_skip_scene_draw is not traced (a flag the earlier steps set and this one waits to see clear).
 * Named `Load_screen_end_step` in m7-swfix21 (behaviour: resets the display records and ends the loading task). */
/* Sub-state 0 waits for the frame's buffer byte (scratchpad 0) to turn nonzero, with Frame_skip_scene_draw cleared on the way (a
 * flag the earlier steps set), then resets the two display buffers' drawing offsets and clip rectangles (0x100 wide, flags 1), clears Frame_skip_draw_otag and Frame_skip_scene_draw and goes on;
 * sub-state 1 clears Frame_skip_draw_otag and the fade busy flag Fade_timer and ends the task (Thread_exit). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 16 differing lines): the sub-state step is the block's last statement and written `++` (cc1 still adds early, from the
 * switch's load, and stores last; `+= 1` there is 22 lines). Native test src/pc/functest/Load_screen_end_step.c (kept). */
void Load_screen_end_step(void) {
    switch (Fade_ctl_substep) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == 0) {
            if (Frame_skip_scene_draw != 0) {
                Frame_skip_scene_draw = 0;
            }
            break;
        }
        if (Frame_skip_scene_draw == 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0x100;
            D_800C0C74 = 1;
            D_800C0C72 = 0;
            D_800C0C73 = 1;
            D_800C0CF6 = 0x100;
            D_800C0CEE = 0x100;
            D_800C0CDA = 0;
            D_800C0D04 = 1;
            D_800C0D02 = 0;
            D_800C0D03 = 1;
            Frame_skip_draw_otag = 0;
            Frame_skip_scene_draw = 0;
            Fade_ctl_substep++;
        }
        break;
    case 1:
        Frame_skip_draw_otag = 0;
        Fade_timer[0] = 0;
        Thread_exit();
        break;
    }
}

typedef struct {
    u8 pad0[0x78];
    u32 ot2; /* 0x78: the third ordering-table entry of the buffer's eight-entry table */
} ShadeDB;
PS1_LAYOUT(ShadeDB, 0x7C); /* the view's extent (up to the entry used) */

typedef struct {
    s16 x, y;
} Pt16;
#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Load_screen_spin_step.c. Matching stopped at 8 differing lines (docs/hard/hard-m7-lane4h.md: the masks
 * 0xFFFFFF / 0xFF000000 are hoisted before the four index pointers); this C is the honest form of docs/hard/hard-m7-maineleventh1.md's defined
 * candidate and docs/hard/hard-m7-solsw55.md's record reading: the points through their real base, the quads as [set][i]; the corner table has no symbol of its own (the asm addresses it as
 * D_80082197 - 3), so it is read as the bytes after Load_screen_source_points's 18 points. */
extern Pt16 Load_screen_points[]; /* the 18 points Load_screen_transform_points rotates and scales */
extern POLY_FT4 Load_screen_quads[][10]; /* two sets of ten textured quads, one per display buffer */
extern u32 Load_screen_picture_colours[][2]; /* per picture, two colour words (r, g, b, code): the first every fourth step, the second otherwise */
extern u32 Load_screen_picture_pages[];    /* per picture, the texture-page bits */
extern Pt16 Load_screen_source_points[];  /* the 18 source points; the ten quads' corner indices (4 bytes each, into Load_screen_points) follow them */
void Load_screen_transform_points(s16 cx, s16 cy, s16 angle, s16 scale);

/* One step of the spinning picture: rotates and scales the 18 points about (0xA0, 0x78) by the step counter (no turn for picture 1),
 * fills the buffer's ten quads with the picture's colour, page and the points' corners and links them into the buffer's table; after
 * 0x40 steps turns the fade overlay on at 0xFF and goes to the next stage-load step. */
void Load_screen_spin_step(void) {
    POLY_FT4 *quad;
    s32 step;
    s32 pic;
    u32 col;
    u32 page;
    s32 i;
    u8 (*corner)[4];

    corner = (u8 (*)[4])&Load_screen_source_points[18]; /* PS1-layout: the corner table right after the 18 points */
    step = Fade_ctl_counter;
    Frame_skip_draw_otag = 0;
    quad = Load_screen_quads[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
    pic = Fade_ctl_substep;
    if ((step & 3) == 0) {
        col = Load_screen_picture_colours[pic][0];
    } else {
        col = Load_screen_picture_colours[pic][1];
    }
    page = Load_screen_picture_pages[pic];
    if (pic == 1) {
        Load_screen_transform_points(0xA0, 0x78, 0, step * 200 + 0x100);
    } else {
        Load_screen_transform_points(0xA0, 0x78, step * 32, step * 200 + 0x100);
    }
    for (i = 0; i < 10; i++, quad++) {
        setlen(quad, 9);
        quad->r0 = col;
        quad->g0 = col >> 8;
        quad->b0 = col >> 16;
        quad->code = col >> 24;
        quad->tpage = (quad->tpage & 0x7F) | page;
        quad->clut = GetClut(0, 0x1F0);
        quad->x0 = Load_screen_points[corner[i][0]].x;
        quad->y0 = Load_screen_points[corner[i][0]].y;
        quad->x1 = Load_screen_points[corner[i][1]].x;
        quad->y1 = Load_screen_points[corner[i][1]].y;
        quad->x2 = Load_screen_points[corner[i][2]].x;
        quad->y2 = Load_screen_points[corner[i][2]].y;
        quad->x3 = Load_screen_points[corner[i][3]].x;
        quad->y3 = Load_screen_points[corner[i][3]].y;
        addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, quad);
    }
    Fade_ctl_counter++;
    if (Fade_ctl_counter >= 0x40) {
        Fade_overlay_enable[0] = 1;
        Fade_ctl.kind = 0;
        Fade_ctl_substep = 0;
        Fade_overlay_colour = 0xFF;
        Fade_ctl_step++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Load_screen_spin_step);
#endif

extern POLY_G4 Load_screen_ring_quads[][32]; /* per display buffer, the 32 quads of the ring */
extern DR_MODE Load_screen_draw_modes[];     /* the two buffers' draw-mode packets, then the two TILEs (full-screen, grey 8) */

typedef struct {
    s16 cos, sin;
} SinCos; /* the table Load_screen_ring_sincos: 32 entries, angle k * 0x80 (a full turn is 0x1000), 4.12 fixed point */
PS1_LAYOUT(SinCos, 4); /* cos at +0, sin at +2 (the asm's `sh` pairs with a 4-byte stride) */
extern SinCos Load_screen_ring_sincos[]; /* cos at +0 */

#define RING_WHITE (0xFFu * 0x010101u) /* the colour word of a white corner: r = g = b = 0xFF, the code byte 0 */
/* Loading-screen step 3. Set up 32 quads per buffer and draw the ring around the screen centre.
 * Expand the outer radius four pixels per frame, then enable the fade overlay and advance at frame 0x40. */
void Load_screen_expand_ring(void) {
    s32 i;
    s32 next_vertex;
    s32 buf_idx;
    s32 scale;
    POLY_G4 *quad;
    POLY_G4 *init_quad;
    ShadeDB *ot_head;
    ShadeDB *ot_end;

    switch (Fade_ctl_substep) {
    case 0:
        for (i = 0; i < 32; i++) {
            Load_screen_ring_sincos[i].cos = rcos((u32)i << 7);
            Load_screen_ring_sincos[i].sin = rsin((u32)i << 7);
        }
        for (scale = 0; scale < 2; scale++) {
            for (i = 0; i < 32; i++) {
                init_quad = &Load_screen_ring_quads[scale][i];
                ((u32 *)init_quad)[0] = 0x08000000;
                ((u32 *)init_quad)[1] = 0x3AFFFFFF;
                ((u32 *)init_quad)[3] = RING_WHITE;
                ((u32 *)init_quad)[5] = 0;
                ((u32 *)init_quad)[7] = 0;
            }
            SetDrawMode(&Load_screen_draw_modes[scale], 1, 1, 0x140, NULL);
        }
        Fade_ctl_substep = Fade_ctl_substep + 1;
        break;
    case 1:
        ot_head = PS1_P(ShadeDB, D_80098934[0]);
        scale = PS1_RAM_REF(s8, Fade_ctl_counter) * 4;
        Frame_skip_draw_otag = 0;
        for (i = 0; i < 32; i++) {
            next_vertex = i + 1;
            buf_idx = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            quad = &Load_screen_ring_quads[buf_idx][i];
            quad->x0 = 0xA0;
            quad->y0 = 0x78;
            quad->x1 = 0xA0;
            quad->y1 = 0x78;
            quad->x2 = ((Load_screen_ring_sincos[i].cos * scale) >> 12) + 0xA0;
            quad->y2 = ((Load_screen_ring_sincos[i].sin * scale) >> 12) + 0x78;
            quad->x3 = ((Load_screen_ring_sincos[next_vertex & 0x1F].cos * scale) >> 12) + 0xA0;
            quad->y3 = ((Load_screen_ring_sincos[next_vertex & 0x1F].sin * scale) >> 12) + 0x78;
            addPrim(&ot_head->ot2, quad);
        }
        ot_end = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&ot_end->ot2, &Load_screen_draw_modes[buf_idx]);
        PS1_RAM_REF(s8, Fade_ctl_counter) = PS1_RAM_REF(FadeCtl, Fade_ctl).b4 + 1;
        if (PS1_RAM_REF(s8, Fade_ctl_counter) >= 0x40) {
            Fade_overlay_enable[0] = 1;
            PS1_RAM_REF(FadeCtl, Fade_ctl).kind = 0;
            Fade_ctl_substep = 0;
            Fade_overlay_colour = 0xFF;
            Fade_ctl_step = Fade_ctl_step + 1;
        }
        break;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/Load_screen_close_ring.c (pc_functest). Not matched: 34
 * differing lines (score 990) with the db, buffer and counter locals split per sub-state (docs/hard/hard-m7-ringlife1.md); left: in sub-state
 * 1 the counter's address, which cc1 keeps in a register for its load and store (the asm loads it twice), and the sub-state 2 counter's
 * sign extension and loop counter set-up scheduled earlier (docs/hard/hard-m7-clsring1.md). */

/* Stage-load step (a ModeFn; entry 4 of Load_screen_step_handlers, step 1 of phase 2 in Load_screen_phase_steps): a ring of 32 quads around the screen centre (0xA0,
 * 0x78), black at the inner edge and white at the outer, linked into the third ordering-table entry of the current buffer. Sub-state 0
 * (Fade_ctl_substep) fills the cos/sin table, sets up both buffers' quads (POLY_G4, semi-transparent code 0x3A, inner colours 0, outer 0xFFFFFF)
 * and draw-mode packets, sets the counter (a byte of Fade_ctl_counter) to 0x3C and goes on. Sub-state 1 puts the inner edge at four times the
 * counter pixels and the outer at 210, links the quads and counts the counter down; at 0 it sets it to 5 and advances the sub-state.
 * Sub-state 2 counts it down again, inner radius four times the counter, outer sixteen times it plus 16; at 0 it also sets the fade overlay
 * (Fade_overlay_enable = 1, Fade_overlay_colour = 0xFF), clears the mode Fade_ctl and the sub-state and advances the step Fade_ctl_step. */
void Load_screen_close_ring(void) {
    s32 i;
    s32 buf; /* sub-state 2: the buffer byte */
    s32 k; /* the buffer counter of sub-state 0, then the inner radius */
    s32 outer;
    s32 left;
    POLY_G4 *q;
    ShadeDB *db;
    s32 cnt, buf1; /* sub-state 2: the counter; sub-state 1: the buffer byte */
    ShadeDB *db2, *last_db1, *last_db2; /* sub-state 2 loop db; each sub-state's reload for the draw-mode packet */

    switch (Fade_ctl_substep) {
    case 0:
        for (i = 0; i < 32; i++) {
            Load_screen_ring_sincos[i].cos = rcos((u32)i << 7);
            Load_screen_ring_sincos[i].sin = rsin((u32)i << 7);
        }
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 32; i++) {
                u32 *w = (u32 *)&Load_screen_ring_quads[k][i];

                /* no link, 8 words; command 0x3A, inner colours 0, outer white */
                w[0] = 0x08000000;
                w[1] = 0x3A000000;
                w[3] = 0;
                w[5] = RING_WHITE;
                w[7] = RING_WHITE;
            }
            SetDrawMode(&Load_screen_draw_modes[k], 1, 1, 0x140, NULL);
        }
        Fade_ctl_counter = 0x3C;
        Fade_ctl_substep++;
        break;
    case 1:
        db = PS1_P(ShadeDB, D_80098934[0]);
        k = *(s8 *)&Fade_ctl_counter * 4;
        Frame_skip_draw_otag = 0;
        for (i = 0; i < 32; i++) {
            buf1 = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            q = &Load_screen_ring_quads[buf1][i];
            q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
            q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
            q->x1 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].cos * k) >> 12) + 0xA0;
            q->y1 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].sin * k) >> 12) + 0x78;
            q->x2 = ((Load_screen_ring_sincos[i].cos * 105) >> 11) + 0xA0;
            q->y2 = ((Load_screen_ring_sincos[i].sin * 105) >> 11) + 0x78;
            q->x3 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].cos * 105) >> 11) + 0xA0;
            q->y3 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].sin * 105) >> 11) + 0x78;
            addPrim(&db->ot2, q);
        }
        last_db1 = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&last_db1->ot2, &Load_screen_draw_modes[buf1]);
        if (--*(s8 *)&PS1_RAM_REF(FadeCtl, Fade_ctl).b4 == 0) {
            Fade_ctl_counter = 5;
            Fade_ctl_substep++;
        }
        break;
    case 2:
        left = (u8)Fade_ctl_counter - 1;
        *(u8 *)&Fade_ctl_counter = left;
        left = (s8)left;
        cnt = left;
        k = cnt * 4;
        if (cnt == 0) {
            Fade_overlay_enable[0] = 1;
            Fade_ctl.kind = 0;
            Fade_ctl_substep = 0;
            Fade_overlay_colour = 0xFF;
            Fade_ctl_step = (u8)Fade_ctl_step + 1;
        }
        outer = cnt * 16 + 0x10;
        db2 = PS1_P(ShadeDB, D_80098934[0]);
        for (i = 0; i < 32; i++) {
            buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            q = &Load_screen_ring_quads[buf][i];
            q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
            q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
            q->x1 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].cos * k) >> 12) + 0xA0;
            q->y1 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].sin * k) >> 12) + 0x78;
            q->x2 = ((Load_screen_ring_sincos[i].cos * outer) >> 12) + 0xA0;
            q->y2 = ((Load_screen_ring_sincos[i].sin * outer) >> 12) + 0x78;
            q->x3 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].cos * outer) >> 12) + 0xA0;
            q->y3 = ((Load_screen_ring_sincos[(i + 1) & 0x1F].sin * outer) >> 12) + 0x78;
            addPrim(&db2->ot2, q);
        }
        last_db2 = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&last_db2->ot2, &Load_screen_draw_modes[buf]);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Load_screen_close_ring);
#endif

/* Loading task step 5 (Load_screen_step_handlers). Sets up two Gouraud bands and a draw mode per display buffer,
 * then moves the bands inward three rows per frame and links the active packets to the draw buffer.
 * When the 60-frame counter expires, enables the fade overlay and advances the loading task.
 * Name source: the step table and the two bands' screen coordinates. */
/* FAKEMATCH(D7, edited body): the one-use display_address puts the display-buffer load and ring offset in the original registers (refused 2026-11-02). */
void Load_screen_bands_close(void) {
    s32 buf_or_edge;
    s32 band_no;
    POLY_G4 *active_band;
    s32 disp_buf;
    POLY_G4 *band;
    ShadeDB *shade_db;
    u32 *display_address;

    switch (Fade_ctl_substep) {
    case 0:
        for (buf_or_edge = 0; buf_or_edge < 2; buf_or_edge++) {
            for (band_no = 0; band_no < 2; band_no++) {
                band = &Load_screen_ring_quads[buf_or_edge][band_no];
                setTagLen(&band->tag, 8u);
                PS1_SET_BYTE_QUAD(band->r0, band->g0, band->b0, band->code, 0, 0, 0, 0x3A);
                PS1_SET_BYTE_QUAD(band->r1, band->g1, band->b1, band->pad0, 0, 0, 0, 0);
                PS1_SET_BYTE_QUAD(band->r2, band->g2, band->b2, band->pad1, 0x30, 0x30, 0x30, 0);
                PS1_SET_BYTE_QUAD(band->r3, band->g3, band->b3, band->pad2, 0x30, 0x30, 0x30, 0);
            }
            SetDrawMode(&Load_screen_draw_modes[buf_or_edge], 1, 1, 0x140, NULL);
        }
        Fade_ctl_counter = 0x3C;
        Fade_ctl_substep = (u8)Fade_ctl_substep + 1;
        break;
    case 1:
        disp_buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        buf_or_edge = (0x3C - Fade_ctl_counter) * 3;
        display_address = D_80098934;
        shade_db = PS1_P(ShadeDB, *display_address);
        Frame_skip_draw_otag = 0;
        active_band = &Load_screen_ring_quads[disp_buf][0];
        active_band->x0 = 0;
        active_band->y0 = buf_or_edge;
        active_band->x1 = 0x140;
        active_band->y1 = buf_or_edge;
        active_band->x2 = 0;
        active_band->y2 = 0;
        active_band->x3 = 0x140;
        active_band->y3 = 0;
        addPrim(&shade_db->ot2, active_band);
        active_band = &Load_screen_ring_quads[disp_buf][1];
        active_band->y1 = active_band->y0 = 0xF0 - buf_or_edge;
        active_band->x0 = 0;
        active_band->x1 = 0x140;
        active_band->x2 = 0;
        active_band->y2 = 0xF0;
        active_band->x3 = 0x140;
        active_band->y3 = 0xF0;
        addPrim(&shade_db->ot2, active_band);
        addPrim(&shade_db->ot2, &Load_screen_draw_modes[disp_buf]);
        Fade_ctl_counter = *(u8 *)&Fade_ctl_counter - 1;
        if (Fade_ctl_counter == 0) {
            Fade_overlay_enable[0] = 1;
            Fade_ctl.kind = 0;
            Fade_ctl_substep = 0;
            Fade_overlay_colour = 0xFF;
            Fade_ctl_step = (u8)Fade_ctl_step + 1;
        }
        break;
    }
}

extern TILE Load_screen_grey_tiles[];

/* Loading-screen step 6. Initialize each display buffer's full-screen grey tile and draw mode.
 * Add the current buffer's pair to ordering layer 2, then advance once the effect timer expires. */
void Load_screen_step_grey_overlay(void) {
    s32 buffer_index;

    switch (Fade_ctl_substep) {
    case 0:
        for (buffer_index = 0; buffer_index < 2; buffer_index++) {
            u32 *words = (u32 *)&Load_screen_grey_tiles[buffer_index]; /* PS1-layout: the TILE's tag, rgb+code, xy and wh words, written as the asm does */
            words[0] = 0x03000000;
            words[1] = 0x62080808;
            words[2] = 0;
            words[3] = 0x00F00140;
            SetDrawMode(&Load_screen_draw_modes[buffer_index], 1, 1, 0x140, NULL);
        }
        PS1_RAM_REF(s8, Fade_ctl_counter) = 0x3F;
        Fade_ctl_substep = Fade_ctl_substep + 1;
        break;
    case 1: {
        u32 buffer = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        ShadeDB *db = PS1_P(ShadeDB, D_80098934[0]);

        addPrim(&db->ot2, &Load_screen_grey_tiles[buffer]);
        addPrim(&db->ot2, &Load_screen_draw_modes[buffer]);
        Frame_skip_draw_otag = 0;
        PS1_RAM_REF(s8, Fade_ctl_counter) = PS1_RAM_REF(FadeCtl, Fade_ctl).b4 - 1;
        if (PS1_RAM_REF(s8, Fade_ctl_counter) == 0) {
            Fade_overlay_enable[0] = 1;
            PS1_RAM_REF(FadeCtl, Fade_ctl).kind = 0;
            Fade_ctl_substep = 0;
            Fade_overlay_colour = 0xFF;
            Fade_ctl_step += 1;
        }
        break;
    }
    }
}

extern POLY_FT4 Load_screen_quads[][10]; /* two sets of ten textured quads, their texture pages 0..4 twice */

/* Fills in the texture coordinates and pages of the two sets of ten quads at Load_screen_quads: quad i of a set shows the 0x40 x 0x78 strip i % 5
 * of a 5-strip picture (the last strip is 0x3F wide), the second five at v 0x77 down; the rest of each packet is left alone. codegen: the
 * quads are indexed as [set][i]; the asm's address steps of 0x190 and 0x28 are cc1's strength reduction of that index. */
void Load_screen_quads_init(void) {
    s32 set;
    s32 i;
    s32 strip;
    s32 v;
    s32 w;
    POLY_FT4 *p;

    for (set = 0; set < 2; set++) {
        for (i = 0; i < 10; i++) {
            p = &Load_screen_quads[set][i];
            v = 0;
            if (i < 5) {
                strip = i;
            } else {
                v = 0x77;
                strip = i - 5;
            }
            p->tpage = strip;
            if (strip == 4) {
                w = v + 0x78;
                p->u0 = 0;
                p->v0 = v;
                p->u1 = 0x3F;
                p->v1 = v;
                p->u2 = 0;
                p->v2 = w;
                p->u3 = 0x3F;
            } else {
                w = v + 0x78;
                p->u0 = 0;
                p->v0 = v;
                p->u1 = 0x40;
                p->v1 = v;
                p->u2 = 0;
                p->v2 = w;
                p->u3 = 0x40;
            }
            p->v3 = w;
        }
    }
}

extern Pt16 Load_screen_source_points[], Load_screen_points[]; /* the 18 source points and the rotated copies */

/* Rotates and scales the loading picture's 18 points about (cx, cy).
 * The spin step reads the transformed points to fill ten quads. */
void Load_screen_transform_points(s16 cx, s16 cy, s16 angle, s16 scale) {
    s32 point_index;
    s32 relative_x;
    s32 relative_y;
    s32 cosine;
    s32 sine;

    for (point_index = 0; point_index < 18; point_index++) {
        relative_x = Load_screen_source_points[point_index].x - cx;
        relative_y = Load_screen_source_points[point_index].y - cy;
        cosine = rcos(angle);
        Load_screen_points[point_index].x = cx + ((scale * ((relative_x * cosine - relative_y * rsin(angle)) >> 8)) >> 16);
        sine = rsin(angle);
        Load_screen_points[point_index].y = cy + ((scale * ((relative_x * sine + relative_y * rcos(angle)) >> 8)) >> 16);
    }
}

extern s16 Music_stage04_last_sequence[]; /* the halfwords Music_stage04_last_sequence[0] down to [-5]: not $gp in the asm: [] */

/* Music hook for stage 0x04. Selects sequence 2 while scene flag 6 is set and flag 0x2C is clear. Otherwise fills the six
 * entries with sequence 7.
 * PS1-layout: the address cursor walks the entry array backwards. */
void Music_set_stage04_sequences(s32 unused_request) {
    s32 sequence_id;
    u32 cursor;
    s32 entry;

    if (Sce_flag_test(6) != 0 && Sce_flag_test(0x2C) == 0) {
        sequence_id = 2;
    } else {
        sequence_id = 7;
    }
    entry = 5;
    cursor = PS1_A(Music_stage04_last_sequence);
    do {
        *PS1_P(s16, cursor) = sequence_id;
        entry--;
        cursor -= 2;
    } while (entry >= 0);
}

extern s16 Music_stage05_sequence;

/* The stage 0x05 music hook selects sequence 0x39 while either story
 * interval is active (flags 0x204 through 0x206 or 0x212 through 0x213).
 * Otherwise the stage entry uses sequence 7. */
void Music_set_stage05_sequence(s32 unused_request) {
    s32 sequence_id;

    if (Sce_flag_test(0x204) != 0 && Sce_flag_test(0x206) == 0) {
        sequence_id = 0x39;
    } else {
        if (Sce_flag_test(0x212) == 0 || Sce_flag_test(0x213) != 0) {
            sequence_id = 7;
        } else {
            sequence_id = 0x39;
        }
    }
    Music_stage05_sequence = sequence_id;
}

extern u8 Game_pending_chapter[];
extern s16 Music_stage0A_sequence[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Music hook for stage 0x0A. Selects sequence 0x29 when the pending chapter is 1 and sequence 0x108 otherwise.
 * Keeping the assignment through mode preserves the result register. */
void Music_set_stage0A_sequence(s32 unused_request) {
    s32 mode = (s8)Game_pending_chapter[0];
    s32 sequence_id;

    if (mode == 1) {
        mode = 0x29; /* same register trick as Music_set_stage0C_sequence: the constant goes through mode to sequence_id */
        sequence_id = mode;
    } else {
        sequence_id = 0x108;
    }
    Music_stage0A_sequence[0] = sequence_id;
}

extern s16 Music_stage0C_sequence[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Music hook for stage 0x0C. Selects sequence 0x16 for pending chapters 1 through 3 while scene flag 0x30 is clear.
 * Otherwise selects sequence 0x108.
 * Keeping the assignment through mode preserves the result register. */
void Music_set_stage0C_sequence(s32 unused_request) {
    s32 mode = (s8)Game_pending_chapter[0];
    s32 sequence_id;

    if (mode < 4) {
        if (mode > 0) {
            if (Sce_flag_test(0x30) == 0) {
                sequence_id = 0x16;
            } else {
                mode = 0x108; /* permuter: the constant goes through mode to sequence_id (the register of the result) */
                sequence_id = mode;
            }
        } else {
            sequence_id = 0x108;
        }
    } else {
        sequence_id = 0x108;
    }
    Music_stage0C_sequence[0] = sequence_id;
}

extern s16 Music_stage10_last_sequence[]; /* the halfwords Music_stage10_last_sequence[0] down to [-5]: not $gp in the asm: [] */

/* The stage 0x10 music hook sets all six entries to sequence 0x108,
 * or to 0x17 when the pending chapter is 1.
 * PS1-layout: the cursor starts at the final entry and walks backward through the six halfwords. */
void Music_set_stage10_sequences(s32 unused_request) {
    s32 sequence_id = 0x108;
    u32 cursor;
    s32 entry;

    if ((s8)Game_pending_chapter[0] == 1) {
        sequence_id = 0x17;
    }
    entry = 5;
    cursor = PS1_A(Music_stage10_last_sequence);
    do {
        *PS1_P(s16, cursor) = sequence_id;
        entry--;
        cursor -= 2;
    } while (entry >= 0);
}

extern s16 Music_stage11_last_sequence[]; /* the halfwords Music_stage11_last_sequence[0] down to [-4]: not $gp in the asm: [] */

/* The stage 0x11 music hook sets five entries using the same sequences
 * and pending chapter test as the stage 0x10 hook.
 * PS1-layout: the cursor starts at entry 4 and walks backward through the halfwords. */
void Music_set_stage11_sequences(s32 unused_request) {
    s32 sequence_id = 0x108;
    u32 cursor;
    s32 entry;

    if ((s8)Game_pending_chapter[0] == 1) {
        sequence_id = 0x17;
    }
    entry = 4;
    cursor = PS1_A(Music_stage11_last_sequence);
    do {
        *PS1_P(s16, cursor) = sequence_id;
        entry--;
        cursor -= 2;
    } while (entry >= 0);
}

extern s16 Music_stage13_sequence[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Music hook for stage 0x13. Scene flag 0x1E1 changes the entry's
 * sequence from 0x30 to 0x25. The entry is fixed in the stage table. */
void Music_set_stage13_sequence(s32 unused_request) {
    s32 sequence_id = Sce_flag_test(0x1E1) == 0;

    if (sequence_id) {
        sequence_id = 0x30;
    } else {
        sequence_id = 0x25;
    }
    Music_stage13_sequence[0] = sequence_id;
}

extern s16 Music_stage1A_entry1_sequence[], Music_stage1A_entry2_sequence[]; /* extent unknown; incomplete arrays preserve absolute addressing */

/* The stage 0x1A music hook sets the sequences for entries 1 and 2.
 * Scene flag 0x35 selects sequence 0x2D. With the flag clear, both entries
 * get 0xFFFF, which tells the stage entry there is no sequence to start.
 * Reusing the flag result for the sequence ID keeps the original register. */
void Music_set_stage1A_sequences(s32 unused_request) {
    s32 sequence_id = Sce_flag_test(0x35) == 0;

    if (sequence_id) {
        sequence_id = 0xFFFF;
    } else {
        sequence_id = 0x2D;
    }
    Music_stage1A_entry1_sequence[0] = sequence_id;
    Music_stage1A_entry2_sequence[0] = sequence_id;
}

extern s16 Music_stage1B_sequence[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Music hook for stage 0x1B. Scene flag 0x1E1 changes this table
 * entry from sequence 0x30 to 0x25, as in the hook for stage 0x13. */
void Music_set_stage1B_sequence(s32 unused_request) {
    s32 sequence_id = Sce_flag_test(0x1E1) == 0;

    if (sequence_id) {
        sequence_id = 0x30;
    } else {
        sequence_id = 0x25;
    }
    Music_stage1B_sequence[0] = sequence_id;
}

extern u16 Music_stage1D_sequences[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Music hook for stage 0x1D. Selects the requested or current entry.
 * The entry modulo three picks a sequence and a scene flag. A set flag
 * suppresses the sequence for that entry by storing 0xFFFF. */
void Music_set_stage1D_sequence(s32 use_request) {
    s32 entry_byte;
    s32 entry;
    s32 entry_group;

    if (use_request == 0) {
        entry_byte = ((u8 *)D_800C1B61)[0]; /* PS1-layout: unsigned view (lbu) of the signed byte */
    } else {
        entry_byte = Stage_request_entry; /* PS1-layout: unsigned view (lbu) */
    }
    entry = (s8)entry_byte; /* the sign extension (sll/sra 24) of the byte is kept: without it the index and the remainder change (17 lines differ) */
    entry_group = (s8)(entry % 3); /* the same: without the cast the remainder is not narrowed again (25 lines differ, 260 B against 268) */
    switch (entry_group) {
    case 0:
        Music_stage1D_sequences[entry] = Sce_flag_test(0x616) != 0 ? 0xFFFF : 0x3A;
        break;
    case 1:
        Music_stage1D_sequences[entry] = Sce_flag_test(0x617) != 0 ? 0xFFFF : 0x3B;
        break;
    case 2:
        Music_stage1D_sequences[entry] = Sce_flag_test(0x68) != 0 ? 0xFFFF : 0x3C;
        break;
    }
}

typedef void StageHook(s32);
extern s8 Game_stage;
extern u32 Stage_music_hooks[]; /* per stage: PS1 code address of a hook, 0 = none */
extern u32 D_80098958;
extern u32 Music_area_sequence_tables[]; /* per stage: PS1 address of a u16 table indexed by the entry point (0xFFFF = none), 0 = no table */

/* Runs the requested area's music hook with 1 and compares its entry sequence
 * with the current stage's entry sequence. A missing or different sequence
 * requests a music change. PS1_P_LOW preserves the original low-RAM read
 * when the current stage has no sequence table. */
void Music_request_area_sequence_change(void) {
    u32 stage_hook = Stage_music_hooks[Stage_request_stage];
    u32 sequence_table;
    s32 change_needed;
    u32 requested_sequence;

    if (stage_hook != 0) {
        PS1_FN(StageHook, stage_hook)(1);
    }
    sequence_table = Music_area_sequence_tables[Stage_request_stage];
    change_needed = 0;
    if (sequence_table == 0 || (requested_sequence = PS1_P(u16, sequence_table)[Stage_request_entry]) == 0xFFFF) {
        change_needed = 1;
    } else {
        /* Reuse the lookup pointer for the current stage, as in the original. */
        sequence_table = Music_area_sequence_tables[Game_stage];
        if (PS1_P_LOW(u16, sequence_table)[D_800C1B61[0]] != requested_sequence) {
            change_needed = 1;
        }
    }
    if (change_needed) {
        Sound_request_mix_fade(0x10);
        D_80098958 |= 0x800;
    }
}


/* At stage entry or on return from START, runs the current stage's music
 * hook with 0. Starts the entry point's sequence if the stage table supplies
 * one, otherwise steps the existing sequences. Clears the change request. */
void Music_start_area_sequence(void) {
    u32 stage_hook = Stage_music_hooks[Game_stage];
    u32 sequence_table;
    s32 sequence_id;
    s32 has_sequence;

    if (stage_hook != 0) {
        PS1_FN(StageHook, stage_hook)(0);
    }
    sequence_id = 0;
    sequence_table = Music_area_sequence_tables[Game_stage];
    has_sequence = sequence_table != 0 && (sequence_id = PS1_P(u16, sequence_table)[D_800C1B61[0]]) != 0xFFFF;
    if (has_sequence) {
        Sound_queue_command(sequence_id, 0, 0);
    } else {
        Sound_stop_used_slots();
    }
    D_80098958 &= ~0x800;
}

extern s32 Sound_reverb_presets[]; /* 2 four-byte presets before D_80082200; [] keeps absolute addressing */
extern u32 Sound_reverb_preset_address[]; /* extent unknown; incomplete array preserves absolute addressing; aliases SndCtl.reverb, a PS1 address */
extern u32 D_80098958;
extern u32 Sound_queue_tail; /* the address of the write end: a u32 (a PS1 address), not a `u8 *`, so it keeps its 4 bytes on the PC */
extern u8 Sound_command_queue[]; /* the 0x14-byte command records Sound_queue_command/Sound_queue_command_at append; Sound_queue_tail is the write end */

/* One 8-byte sound-channel slot at Sound_bank_slots: a halfword (-1 = free) and a byte (0xFF = none). */
typedef struct {
    s16 v;
    u8 id;
    u8 pad3;
    u32 w4; /* the chunk loader stores a word here (record type 5) */
} SndSlot;
PS1_LAYOUT(SndSlot, 8);
extern SndSlot Sound_bank_slots[5];
extern u8 D_80098788; /* gp-relative */
extern s16 Sound_serial_fade[]; /* CD volume */

/* Five resource slots, with the ID at +0 and the loaded data address at +4. */
typedef struct {
    u8 id, b1;
    u8 pad2[2];
    u32 addr;
} SeqSlot;
PS1_LAYOUT(SeqSlot, 8);

/* One 8-byte slot of the sequence players at Sound_player_slots (four): the access number (-1 = free), the mode byte (-1 = none, 0 = a sequence,
 * else a sequence of a SEP), the priority it was started with, the sequence number, a played flag and the command id that started it. */
typedef struct {
    s16 acc;
    s8 mode;
    s8 prio;
    u8 seq;
    u8 played;
    s16 cmd;
} SepSlot;
PS1_LAYOUT(SepSlot, 8);
extern SeqSlot Sound_sequence_slots[5];
extern SepSlot Sound_player_slots[4];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * 25 differing lines, sizes equal (m7-swfix23; 39 with the slot loop counting slots, `[i * 8]`: cc1 then keeps a pointer per array, the
 * original one byte offset): left is the order of the 0x7F volume stores against the D_80098788 / D_80098958 clears and the 0xF load (the
 * original loads 0x7F early into v1); chained or reordered stores do not change it. */
/* m7-mainfix1: 39 differing lines, 436/436 B; independent assembly model
 * and mutant checks in src/pc/functest/Sound_init.c. */
extern u8 Sound_seq_table_buffer[]; /* the sequence-player table buffer */
extern u16 D_800AD146; /* as declared below */
extern s16 D_800AD144[], Sound_source_level[], Sound_sequence_level[], Sound_master_fade[], Sound_sequence_fade[];
extern s16 Sound_source_fade;
extern u8 Sound_reserved_voices[], Sound_previous_reserved_voices[], Sound_reverb_step[];
extern u32 Sound_current_reverb[];
extern u8 Sound_fade_step; /* gp-relative */
extern u32 Sound_listener_actor;            /* the address of the player's actor record */
extern s8 Sound_player_slot_mode[]; /* as declared below */

/* The two-word record SpuSetEnv gets. */
typedef struct {
    u32 mask;
    u32 value;
} SpuEnvRec;
PS1_LAYOUT(SpuEnvRec, 8);

/* Sound start-up: initialises the libsnd/SPU system (SsInit, table size, tick mode, serial input,
 * SpuSetEnv, SsStart), then resets its runtime state: default volumes and settings, its slot tables
 * marked empty, its two work pointers set, and its flag word cleared before mask 0x01 is set. */
void Sound_init(void) {
    SpuEnvRec env;
    s32 i;

    SsInit();
    SsSetTableSize(Sound_seq_table_buffer, 4, 4);
    SsSetTickMode(1);
    Sound_queue_tail = PS1_A(Sound_command_queue);
    Sound_source_level[0] = 0x40;
    Sound_sequence_level[0] = 0x64;
    Sound_fade_step = 4;
    D_80098788 = 0;
    D_80098958 = 0;
    D_800AD144[0] = 0x7F;
    D_800AD146 = 0x7F;
    Sound_sequence_fade[0] = 0x7F;
    Sound_source_fade = 0x7F;
    Sound_serial_fade[0] = 0x7F;
    Sound_master_fade[0] = 0x7F;
    Sound_reserved_voices[0] = 0xF;
    Sound_previous_reserved_voices[0] = 0;
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    Sound_reverb_step[0] = 0;
    Sound_current_reverb[0] = 0;
    Sound_reverb_preset_address[0] = PS1_A(Sound_reverb_presets);
    for (i = 0; i < 5; i++) {
        Sound_bank_slots[i].v = -1;
        Sound_bank_slots[i].id = 0xFF;
    }
    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
        Sound_player_slot_mode[i] = -1;
        ((u8 *)&Sound_sequence_slots)[i] = 0xFF; /* PS1-layout */
    }
    Sound_listener_actor = PS1_A(Player_work);
    env.mask = 1;
    env.value = 0;
    SpuSetEnv(&env);
    SsStart();
    D_80098958 |= 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Sound_init);
#endif


/* Stage_main_step supplies the current stage's reverb preset index.
 * Store that record's PS1 address in the sound control's reverb field.
 * The mixer reads the four-byte record from this address. */
void Sound_select_reverb_preset(s32 preset_index) {
    Sound_reverb_preset_address[0] = PS1_A(&Sound_reverb_presets[preset_index]);
}

/* Request playback for the current stage. Set the bit consumed by the
 * music update, then let the stage's optional hook prepare its list
 * with mode 0. The title and main game tasks both use this path. */
void Music_request_area_sequence(void) {
    u32 hook = Stage_music_hooks[Game_stage];

    D_80098958 |= 0x800;
    if (hook != 0) {
        PS1_FN(StageHook, hook)(0);
    }
}

extern u8 Effect_sprite_queue[];

/* Appends a kind-0 command to the sound command queue (0x14-byte records from Sound_command_queue, tail Sound_queue_tail): command number `id` (+2) and the two words `word_a` (+4) and `word_b` (+8); dropped when the queue is full. Sound_frame_step runs the queue. */
void Sound_queue_command(u16 id, s32 word_a, s32 word_b) {
    u8 *queue_tail = PS1_P(u8, Sound_queue_tail);
    u8 *rec;

    if (queue_tail == Effect_sprite_queue) {
        return;
    }
    queue_tail[0] = 0;
    rec = PS1_P(u8, Sound_queue_tail);
    *(s16 *)(rec + 2) = id;
    *(s32 *)(rec + 4) = word_a;
    *(s32 *)(rec + 8) = word_b;
    rec += 0x14;
    Sound_queue_tail = PS1_A(rec);
}

/* Appends a kind-1 command to the sound command queue: command number `id` (+2, stored as a halfword by `sh`: the function never extends it, and callers hand it over as a full word, e.g. st19's St19_step_sound_script passes an `lhu` result unextended, hence `s32` and not `s16`) and the position `at` (two words, +4 and +8); dropped when the queue is full.
 * Declared s32 because the stage overlays hand its v0 on (st14's St14_spawn_crossing_fx returns the call's result). The original leaves v0 as it happens to be (1 when
 * the queue was full, the address after the new record otherwise) and nothing is known to read it, so no value is returned on purpose: the function ends without a
 * `return`, the same code as a void function (a bare `return;` is an error on the host compiler, `make pc-check`). */
s32 Sound_queue_command_at(s32 id, StgPos *at) {
    u8 *queue_tail = PS1_P(u8, Sound_queue_tail);
    u8 *rec;
    s32 *pos = (s32 *)at;

    if (queue_tail != Effect_sprite_queue) {
        queue_tail[0] = 1;
        rec = PS1_P(u8, Sound_queue_tail);
        *(s16 *)(rec + 2) = id;
        *(s32 *)(rec + 4) = pos[0];
        *(s32 *)(rec + 8) = pos[1];
        rec += 0x14;
        Sound_queue_tail = PS1_A(rec);
    }
}

/* Separate linker labels for the player slot mode and sequence bytes. */
extern s8 Sound_player_slot_mode[];
extern u8 Sound_player_slot_sequence[];

/* Return the sequence slot's playback flag from SsIsEos.
 * The flag is nonzero during normal playback. Return zero if either the
 * slot's signed state byte or its access number is -1. */
s32 Sound_seq_slot_is_playing(s32 slot_index) {
    s32 playing = 0;

    if (Sound_player_slot_mode[slot_index * 8] != -1) {
        if (Sound_player_slots[slot_index].acc != -1) {
            playing = SsIsEos(Sound_player_slots[slot_index].acc, Sound_player_slot_sequence[slot_index * 8]);
        }
    }
    return playing;
}

extern u8 Sound_player_slot_playing[]; /* the sequence-state byte of each 8-byte slot: reached through its own symbol */
extern u8 Sound_command_records[]; /* per command: 4-byte record, the kind in the top two bits of the first byte */
extern u32 Sound_command_handlers[]; /* per kind: PS1 code address of its handler */
typedef void CmdFn(u8 *rec);
void Sound_mixer_step(void);

/* When audio is enabled, step the mixer and refresh the four sequence
 * status bytes. The command table's top two bits select the SEQ, SEP or
 * voice handler. Reset the queue tail after dispatching all records. */
void Sound_frame_step(void) {
    s32 slot;
    s32 slot_offset;
    u8 *command;

    if (D_80098958 != 0) {
        Sound_mixer_step();
        for (slot = 0, slot_offset = 0; slot < 4; slot++, slot_offset += 8) {
            Sound_player_slot_playing[slot_offset] = Sound_seq_slot_is_playing(slot);
        }
        command = Sound_command_queue;
        if (PS1_P(u8, Sound_queue_tail) != Sound_command_queue) {
            do {
                PS1_FN(CmdFn, Sound_command_handlers[Sound_command_records[*(s16 *)(command + 2) * 4] >> 6])(command);
                command += 0x14;
            } while (command != PS1_P(u8, Sound_queue_tail));
        }
        Sound_queue_tail = PS1_A(Sound_command_queue);
    }
}

extern u8 Sound_bank_slot_id[]; /* PS1-layout: 5 records of 8 bytes, id byte first */

/* Find the loaded VAB slot for a command's bank ID. Return its index
 * (0..4), or -1 if no slot matches. Key-on handlers use the slot to fetch
 * its VAB handle. */
s32 Sound_find_bank_slot(s32 bank_id) {
    s32 slot;
    s32 slot_offset;

    for (slot = 0, slot_offset = 0; slot < 5; slot++, slot_offset += 8) {
        if (Sound_bank_slot_id[slot_offset] == bank_id) {
            return slot;
        }
    }
    return -1;
}

/* Find the loaded sequence resource for this command's sequence ID.
 * The open handlers use its slot to fetch the SEQ or SEP data address.
 * Returns -1 if the resource is absent. */
s32 Sound_find_sequence_slot(s32 sequence_id) {
    s32 slot;

    for (slot = 0; slot < 5; slot++) {
        if (Sound_sequence_slots[slot].id == sequence_id) {
            return slot;
        }
    }
    return -1;
}

extern s8 Game_sound_mono[];
s32 Math_heading_xz(s32 x0, s32 z0, s32 x1, s32 z1);

extern s16 Sound_source_level[], Sound_source_fade;
extern u32 Sound_listener_actor;

/* Works out a sound source's left and right volumes from its level `vol` (the 7-bit level, scaled by 129 into 0x7F81..): `src` the 12-byte
 * source record (byte 0: kind; words +4 and +8: the pan and the attenuation for kind 0, the position (halfwords +4, +8) for kind 1). Kind 0 pans by
 * the word at +4 (positive: left reduced, else right reduced) and attenuates both by the word at +8; kind 1 (only when `dist` is nonzero) pans by
 * the cosine of the source's bearing from the player (Sound_listener_actor's actor) and attenuates both by (5000 - dist) / 5000; kind 1 with `dist` 0
 * leaves both at the full level and stops. In mono (Game_sound_mono) both take the larger. Every other path ends by scaling both by the two master levels
 * Sound_source_level and Sound_source_fade (7-bit, / 127). */
void Sound_calc_volume(u8 *src, u16 vol, s16 *left, s16 *right, s16 dist) {
    s16 level = vol * 129;
    s32 ang, c, k;
    u32 l, r;
    PL_WORK *act;

    /* PS1-layout: src +0 the kind; +4 and +8 the pan and attenuation words (kind 0) or the x and z halfwords (kind 1) */
    switch (src[0]) {
    case 0:
        if (*(s32 *)(src + 4) > 0) { /* PS1-layout */
            *left = (u16)level * (0x80 - (u16)*(s32 *)(src + 4)) / 128; /* PS1-layout */
            *right = level;
        } else {
            *left = level;
            *right = (u16)level * (u16)(*(s32 *)(src + 4) + 0x80) / 128; /* PS1-layout */
        }
        if (Game_sound_mono[0] != 0) {
            /* NEEDED: the (u16) reads (without either cast: 1 differing line) */
            l = (u16)*left;
            r = (u16)*right;
            if (r < l) {
                *right = l;
            } else {
                *left = r;
            }
        }
        /* PS1-layout: kind 0 uses the whole word at +8 for attenuation. */
        *left = (u16)*left * (0x80 - *(s32 *)(src + 8)) / 128;
        *right = (u16)*right * (0x80 - *(s32 *)(src + 8)) / 128;
        break;
    case 1:
        if (dist == 0) {
            *right = level;
            *left = level;
            return;
        }
        act = PS1_P(PL_WORK, Sound_listener_actor);
        ang = Math_heading_xz(act->pos.x, act->pos.z,
                              *(s16 *)(src + 4) /* PS1-layout */, *(s16 *)(src + 8) /* PS1-layout */);
        /* NEEDED: the mask as its own statement (one expression: 48 differing lines, score 299) */
        k = *(s16 *)(PS1_P(u8, Sound_listener_actor) + 0x56) - ang;
        k &= 0xFFF;
        c = (ccos(k) << 7) >> 12;
        if (c < 0) {
            c = -c;
        }
        if (k < 0x800) {
            *left = level;
            *right = (u16)level * c / 128;
        } else {
            *left = (u16)level * c / 128;
            *right = level;
        }
        if (Game_sound_mono[0] != 0) {
            /* NEEDED: the (u16) reads (without either cast: 1 differing line) */
            l = (u16)*left;
            r = (u16)*right;
            if (r < l) {
                *right = l;
            } else {
                *left = r;
            }
        }
        *left = (u16)*left * (0x1388 - dist) / 5000;
        *right = (u16)*right * (0x1388 - dist) / 5000;
        break;
    }
    *left = (u16)*left * Sound_source_level[0] / 127;
    *right = (u16)*right * Sound_source_level[0] / 127;
    *left = (u16)*left * Sound_source_fade / 127;
    *right = (u16)*right * Sound_source_fade / 127;
}

extern s32 Sound_pitch_up_ratios[], Sound_pitch_down_ratios[]; /* twelve scale factors each (16.16): up and down */

/* Evaluates the integer pitch step used by Sound_interpolate_pitch_ratio. Starts at
 * 0x1000 (unity at 12 fractional bits), shifts for the octave, then
 * applies the 16.16 table factor for the remaining semitones. */
/* PS1_SLLV and PS1_SRAV mask the octave shift count. */
s32 Sound_pitch_step_ratio(s32 steps) {
    s32 ratio = 0x1000;
    s32 factor;

    if (steps >= 0) {
        factor = Sound_pitch_up_ratios[steps % 12];
        ratio = PS1_SLLV((u32)ratio, steps / 12);
    } else {
        steps = -steps;
        factor = Sound_pitch_down_ratios[steps % 12];
        ratio = PS1_SRAV(ratio, steps / 12);
    }
    ratio *= factor;
    return ratio >> 16;
}

/* Interpolate the integral semitone ratio and the ratio one semitone above.
 * The fraction is in units of 1/128, and division rounds toward zero.
 * Functest: src/pc/functest/Sound_interpolate_pitch_ratio.c. Without
 * the block below, it is 9 differing lines, 96 vs 104 B. */
/* FAKEMATCH(reload-block, edited body): the second lookup and the difference sit in a `do { } while (0)` block, the m7-farmperm3 permuter hit (refused 2026-10-23 / 11-03) */
s32 Sound_interpolate_pitch_ratio(s32 semitones, s32 fraction) {
    s32 base_ratio, next_ratio, difference;

    base_ratio = Sound_pitch_step_ratio(semitones);
    do {
        next_ratio = Sound_pitch_step_ratio(semitones + 1);
        difference = next_ratio - base_ratio;
    } while (0);
    difference *= fraction;
    return base_ratio + difference / 128;
}

/* The libspu voice attribute block (SpuVoiceAttr's public layout, 0x40 bytes), only the fields this file sets. */
typedef struct {
    u32 voice;       /* 0x00 bit mask of the voice */
    u32 mask;        /* 0x04 which fields are valid */
    s16 left;        /* 0x08 volume */
    s16 right;       /* 0x0A */
    u8 pad0C[0x8];
    u16 pitch;       /* 0x14 */
    u8 pad16[0x6];
    u32 addr;        /* 0x1C */
    u8 pad20[0x1A];
    u16 adsr1;       /* 0x3A */
    u16 adsr2;       /* 0x3C */
    u8 pad3E[2];
} VoiceAttr;
void SpuSetKeyOnWithAttr(VoiceAttr *attr);
s32 SsUtGetVagAddr(s16 vab, s16 tone);
void Sound_calc_volume(u8 *src, u16 vol, s16 *left, s16 *right, s16 dist);
extern s16 Sound_voice_distance[];
extern u8 Sound_voice_priority[];

/* Keys on the voice selected by the command. Sets volume, pitch, sample
 * address and envelope from the source and tone, then stores the voice's priority. */
void Sound_voice_start(u16 vab, u8 *cmd, u8 *tone, u8 *request) {
    VoiceAttr attributes;
    s32 voice = cmd[3] & 0x1F; /* PS1-layout */

    Sound_calc_volume(request, tone[2], &attributes.left, &attributes.right, Sound_voice_distance[voice]); /* PS1-layout */
    attributes.voice = 1 << voice;
    attributes.mask = 0x60093;
    attributes.addr = SsUtGetVagAddr((s16)vab, *(s16 *)(tone + 0x16)); /* PS1-layout */
    /* PS1-layout */
    attributes.pitch = Sound_interpolate_pitch_ratio(tone[6] - tone[4], tone[5]);
    attributes.adsr1 = *(u16 *)(tone + 0x10); /* PS1-layout */
    attributes.adsr2 = *(u16 *)(tone + 0x12); /* PS1-layout */
    Sound_voice_priority[voice] = cmd[2] & 0xF; /* PS1-layout */
    SpuSetKeyOnWithAttr(&attributes);
}

s32 SpuGetKeyStatus(s32 voice_bit);
s32 SquareRoot0(s32 x);
extern u32 Sound_listener_actor; /* the address of Player_work */

/* Decides whether the voice of command record `cmd` (byte 3 low 5 bits) may start for the sound source sreq: a voice that is already keyed on
 * is only taken over by a command of at least its priority (low nibble of byte 2 against Sound_voice_priority). A positional source
 * (sreq[0] == 1) is heard only within 5000 units of the player (positions: halfwords at +4 and +8 against the player's +0x14 and
 * +0x18); the distance is kept in Sound_voice_distance[voice] and a keyed-on voice of equal or higher priority needs it under 3001. */
s32 Sound_voice_can_start(u8 *cmd, u8 *sreq) {
    s32 voice = cmd[3] & 0x1F; /* PS1-layout: voice index in the four-byte command record */
    s32 st = SpuGetKeyStatus((u32)1 << voice);
    s32 d;

    /* PS1-layout: command byte 2 carries priority in its low nibble. */
    if (st == 1 && (cmd[2] & 0xF) < Sound_voice_priority[voice]) {
        return 0;
    }
    if (sreq[0] != 1) { /* PS1-layout */
        return 1;
    }
    {
        /* PS1-layout: Sound_queue_command_at copies a StgPos into the kind-1 request at +4. */
        StgPos *pos = (StgPos *)((u8 *)sreq + 4);
        PL_WORK *pl = PS1_P(PL_WORK, Sound_listener_actor);
        u32 dx, dz;
        s32 ax, az;

        ax = pos->x;
        dx = pl->pos.x;
        dx = dx - ax;
        dx = dx * dx;
        az = pos->z;
        dz = pl->pos.z - az;
        dz = dz * dz;
        /* The two squared deltas and their sum wrap to one PS1 word. */
        d = SquareRoot0((s32)(dx + dz));
    }
    /* PS1-layout: compare the command priority again for a keyed-on voice. */
    if (d >= 0x1388 || (st == 1 && !(Sound_voice_priority[voice] < (cmd[2] & 0xF)) && !(d < 0xBB9))) {
        return 0;
    }
    Sound_voice_distance[voice] = d;
    return 1;
}

s32 Sound_voice_can_start(u8 *cmd, u8 *sreq);

/* Sound_command_start_voices: the handler of queued sound commands of kind 2 (entry 2 of Sound_command_handlers, run by the per-frame sound step).
 * Reads the command's table record (Sound_command_records[halfword at +2]): bank slot (Sound_find_bank_slot of byte 0, mask 0x3F), tone block (bytes 1..2),
 * first voice (byte 3, mask 0x1F) and further voices (mask 0x60). Each voice below 24 that Sound_voice_can_start accepts is started by
 * Sound_voice_start on the next 0x20-byte tone record of the bank. */
void Sound_command_start_voices(u8 *sreq) {
    u8 *cmd = Sound_command_records + *(s16 *)(sreq + 2) * 4; /* PS1-layout */
    s32 slot = Sound_find_bank_slot(cmd[0] & 0x3F); /* PS1-layout: command bank bits in byte 0. */
    u8 *tone;
    u16 voice; /* a halfword counter: the asm masks it with andi 0xffff at the 0x18 test */
    s32 extra;
    u16 vab; /* Sound_voice_start takes the bank id as u16 (s32/u32 here: 1 differing line, formlint) */

    if (slot == -1) {
        return;
    }
    voice = cmd[3] & 0x1F;
    tone = (u8 *)MEMMAP_PTR(VAB_AREA + 0x820) + slot * 0x1820 + ((((cmd[2] >> 4) + (cmd[1] & 0x7F) * 0x10) << 5));
    extra = (cmd[3] & 0x60) >> 5;
    vab = Sound_bank_slots[slot].v;
    for (; extra >= 0; tone += 0x20, extra--, voice++) {
        if (voice >= 0x18) {
            break;
        }
        if (Sound_voice_can_start(cmd, sreq) != 0) {
            Sound_voice_start(vab, cmd, tone, sreq);
        }
    }
}

void func_80070114(s32 voice);
void _SsSndPlay_8007013c(s32 voice, s32 seq);
void SsSeqClose(s16 access_num);
void SsSepClose(s16 access_num);
extern u8 Sound_sequence_slot_data[]; /* sequence table addresses at stride eight */
extern u8 Sound_control[];
extern s16 Sound_sequence_fade[];
s16 SsSeqOpen(u32 address, s16 bank);
void SsSeqPlay(s16 access, s8 mode, s16 repeats);

/* FAKEMATCH(ps1-split, D7, edited body): split packed request reads and store to the fade halfword at +0x12 (R1, 2026-11-19). The base is formed before SsSeqPlay and used once afterward (D7, refused 2026-11-02). PC stores to Sound_sequence_fade[0]. Functest Sound_command_start_sequence. */
void Sound_command_start_sequence(u8 *request) {
    /* PS1-layout: 8-byte request with signed ID at +2 and force word at +4.
     * The 4-byte command has bank at +0, sequence at +1 and slot/priority at +2. */
    u8 *command = Sound_command_records + (s16)PS1_GET_BYTES_HALF(request + 2) * 4;
    s32 bank = Sound_find_bank_slot(command[0] & 0x3F);
    s32 sequence;
    SepSlot *slot;
    if (bank == -1) return;
    sequence = Sound_find_sequence_slot(command[1] & 0x7F);
    if (sequence == -1) return;
    slot = &Sound_player_slots[command[2] >> 4];
    if (PS1_GET_BYTE_QUAD_WORD(request[4], request[5], request[6], request[7]) == 0 &&
        slot->played && slot->cmd == (s16)PS1_GET_BYTES_HALF(request + 2)) return;
    if ((command[2] & 15) < slot->prio) return;
    /* Keep both mode reads. Caching them shrinks the PS1 command by one word. */
    if (slot->acc != -1 && slot->mode != -1) {
        if (slot->mode == 0) {
            func_80070114(slot->acc);
            SsSeqClose(slot->acc);
        } else {
            _SsSndPlay_8007013c(slot->acc, slot->seq);
            SsSepClose(slot->acc);
        }
    }
    /* PS1-layout: command priority is the low nibble at +2. */
    slot->acc = SsSeqOpen(Sound_sequence_slots[sequence].addr, Sound_bank_slots[bank].v);
    slot->prio = command[2] & 15;
    slot->mode = 0;
    if (slot->acc != -1) {
        u8 *control = Sound_control;
        if (command[1]) {
            SsSeqPlay(slot->acc, 1, 0);
        } else {
            SsSeqPlay(slot->acc, 1, 1);
        }
        PS1_SET_HALF_VIA(control, 0x12, Sound_sequence_fade[0], 0x7F);
        /* PS1-layout: command ID comes from request +2. */
        slot->cmd = PS1_GET_BYTES_HALF(request + 2);
    }
}

extern u8 Sound_sequence_slot_counts[]; /* the SeqSlot table's b1 byte at its own linker label */
s16 SsSepOpen(u32 addr, s16 vab_id, s16 seq_num);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);

/* Queued sound command kind 1. Look up the bank and SEP, respect the
 * player's priority, then replace its sequence using SsSepOpen and SsSepPlay.
 * If the same command is already playing and carries no argument, reset its fade. */
void Sound_command_start_sep(u8 *request) {
    u8 *cmd = Sound_command_records + *(s16 *)(request + 2) * 4; /* PS1-layout */
    s32 bank_index;
    s32 sep_index;
    SepSlot *slot;
    s32 sep_offset;
    u8 *sound_work;

    sound_work = PS1_P(u8, PS1_A(Sound_control));
    bank_index = Sound_find_bank_slot(cmd[0] & 0x3F); /* PS1-layout: command bank bits in byte 0. */
    if (bank_index == -1) {
        return;
    }
    sep_index = Sound_find_sequence_slot(cmd[1] & 0x7F); /* PS1-layout: command sequence bits in byte 1. */
    if (sep_index == -1) {
        return;
    }
    slot = Sound_player_slots + (cmd[2] >> 4); /* PS1-layout: player slot from the high nibble at +2. */
    if (*(s32 *)(request + 4) == 0 && slot->played != 0 && slot->cmd == *(s16 *)(request + 2)) { /* PS1-layout */
        PS1_RAM_REF(s16, Sound_sequence_fade[0]) = 0x7F;
        return;
    }
    if ((cmd[2] & 0xF) < slot->prio) {
        return;
    }
    if (slot->acc != -1 && slot->mode != -1) { /* slot->mode is read twice: a cached local is 10 differing lines (formlint) */
        if (slot->mode == 0) {
            func_80070114(slot->acc);
            SsSeqClose(slot->acc);
        } else {
            _SsSndPlay_8007013c(slot->acc, slot->seq);
            SsSepClose(slot->acc);
        }
    }
    sep_offset = sep_index * 8;
    slot->acc = SsSepOpen(*(u32 *)(Sound_sequence_slot_data + sep_offset), Sound_bank_slots[bank_index].v, Sound_sequence_slot_counts[sep_offset]);
    slot->prio = cmd[2] & 0xF;
    slot->mode = 1;
    if (slot->acc != -1) {
        slot->seq = cmd[3] & 0x1F;
        if (cmd[1] & 0x80) {
            SsSepPlay(slot->acc, slot->seq, 1, 0);
        } else {
            SsSepPlay(slot->acc, slot->seq, 1, 1);
        }
        *(s16 *)(sound_work + 0x12) = 0x7F;
        slot->cmd = *(u16 *)(request + 2); /* PS1-layout */
    }
}

extern u8 Sound_fade_step;

/* Applies one mix fade step, down with bit 0 or up with bit 1.
 * Clamps the level at 0 or 0x7F respectively. Returns 1 while
 * the fade is in progress and 0 at an endpoint or with no direction. */
s32 Sound_step_mix_fade(s32 direction, u16 *level) {
    s32 moving = 0;

    if (direction & 3) {
        moving = 1;
        if (direction & 1) {
            *level -= Sound_fade_step;
            if ((s16)*level <= 0) {
                *level = 0;
                moving = 0;
            }
        } else {
            *level += Sound_fade_step;
            if ((s16)*level >= 0x7F) {
                *level = 0x7F;
                moving = 0;
            }
        }
    }
    return moving;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence test src/pc/functest/Sound_mixer_step.c (the asm modelled, the library calls logged in order). Not
 * matched (docs/hard/hard-m7-lane6.md): 26 differing lines, 1,028 vs 1,024 bytes, score 270 (m7-lane6big2; 101, 1,036 B, 4,250 before): the
 * voice loop (the asm walks one pointer at +4 of each slot, mode at -2 and sequence at 0, where the C indexes the mode) and the reverb's last
 * store (the asm stores the pointer it read through; storing it back from `rev` is 23 lines but needs PS1_A's round trip). The sound mixer, once a frame while D_80098958 is nonzero: step the four fades the bit pairs
 * of D_80098788 ask for, set the master, serial-input and CD volumes from the products of the levels and fades (each scaled by 127), the
 * mono/stereo mode, the volume of each active voice, the reserved voice count, and walk the reverb change (type first, depth 30 frames
 * later). */
typedef struct {
    u8 pad0[2];
    u16 flags;                          /* 0x02 */
    s16 level4, level6, level8, levelA; /* 0x04..0x0A */
    u16 fadeC, fadeE, fade10, fade12;   /* 0x0C..0x12 */
    CdlATV atv;                         /* 0x14 */
    s8 reserved, reservedPrev;          /* 0x18, 0x19 */
    u8 reverbStep, reverbWait;          /* 0x1A, 0x1B */
    u32 reverb;    /* 0x1C: address of the wanted reverb record: type, left, right depth (C1) */
    u32 reverbCur; /* 0x20: the one in effect */
} SndCtl;
PS1_LAYOUT(SndCtl, 0x24); /* the view's extent (the fields the mixer uses from Sound_control), not the size of the whole object */
extern s8 Sound_player_slot_mode[];
extern u8 Sound_player_slot_sequence[];
void func_80070974(s32);
void Cd_enqueue_2(s32 file, s32 routine, s32 extra);

void Sound_mixer_step(void) {
    SndCtl *s = (SndCtl *)Sound_control; /* PS1-layout */
    s32 v;
    s32 i;
    u8 *rev;
    SepSlot *sl;
    u8 bits;
    s32 mvol;
    s32 svol;

    if (Sound_step_mix_fade(D_80098788 & 3, &s->fadeC) == 0) {
        D_80098788 &= 0xFC;
    }
    if (Sound_step_mix_fade((D_80098788 & 0xC) >> 2, &s->fade10) == 0) {
        D_80098788 &= 0xF3;
    }
    if (Sound_step_mix_fade((D_80098788 & 0x30) >> 4, &s->fade12) == 0) {
        D_80098788 &= 0xCF;
    }
    bits = D_80098788;
    D_80098958 |= 0x400;
    if (Sound_step_mix_fade(bits >> 6, &s->fadeE) == 0) {
        if (D_80098788 & 0x40) {
            Cd_enqueue_2(0, 1, 0);
        }
        D_80098788 &= 0x3F;
    }
    mvol = (s16)s->level4 * (s16)s->fadeC / 127;
    SsSetMVol(mvol, mvol);
    if (!(s->flags & 0x8000)) {
        svol = (s16)s->level6 * (s16)s->fadeE / 127;
        SsSetSerialVol(0, svol, svol);
        if (Game_sound_mono[0] != 0) {
            s->atv.val0 = 0x7F;
            s->atv.val1 = 0x7F;
            s->atv.val2 = 0x7F;
            s->atv.val3 = 0x7F;
        } else {
            s->atv.val0 = 0x7F;
            s->atv.val1 = 0;
            s->atv.val2 = 0x7F;
            s->atv.val3 = 0;
        }
        CdMix(&s->atv);
    }
    if (Game_sound_mono[0] != 0) {
        SsSetMono();
    } else {
        SsSetStereo();
    }
    sl = Sound_player_slots;
    for (i = 0; i < 4; i++, sl++) {
        if (sl->acc != -1 && Sound_player_slot_mode[i * 8] != -1) {
            v = (s16)s->levelA * (s16)s->fade12 / 127;
            if (Sound_player_slot_mode[i * 8] == 0) {
                func_80070634(sl->acc, v, v);
            } else {
                func_80070694(sl->acc, sl->seq, v, v);
            }
        }
    }
    D_80098958 &= ~0x400;
    if (s->reserved != s->reservedPrev) {
        func_80070974(0);
        SsSetReservedVoice(s->reserved);
    }
    s->reservedPrev = s->reserved;
    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
    switch (s->reverbStep) {
    case 0:
        if (s->reverb != s->reverbCur) {
            SsUtSetReverbType(rev[0]);
            SsUtReverbOn();
            s->reverbWait = 0x1E;
            s->reverbStep++;
        }
        break;
    case 1:
        s->reverbWait--;
        if (s->reverbWait == 0) {
            if (rev[0] != 0) {
                SsUtSetReverbDepth(rev[2], rev[2]);
                SsSetRVol(rev[1], rev[1]);
            }
            s->reverbStep = 0;
            s->reverbCur = s->reverb;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Sound_mixer_step);
#endif

/* Keys off the SPU voice `voice` (SsUtKeyOffV). */
void Sound_key_off_voice(s16 voice) {
    SsUtKeyOffV(voice);
}

void SpuSetKey(s32 on_off, u32 voice_bit); /* psyq/libspu.h */

/* Keys off the voices of the mask 0xFF8000 (voices 15 to 23). */
void Sound_key_off_voices_15_to_23(void) {
    SpuSetKey(0, 0xFF8000);
}


#ifdef NON_MATCHING
/* FUNCTIONAL (m7-names16-r1fix2): the matching form walks one sequence pointer 8 bytes a slot from +4 to +0x24 (0x80098B1C), past the
 * 32-byte slot table that ends at the flag word Hud_drawn_gauges, and no honest C object covers that; the slot-record forms miss (this one
 * 20 lines, 152 of 168 B; the +4 field form 13 lines, 164 B). Checked by its functest. Stops the sequence player of each of the four
 * 8-byte slots at Sound_player_slots that is in use: func_80070114 by access number when the mode byte (+2) is 0 (a SEQ), else
 * _SsSndPlay_8007013c with its sequence number (+4) (a SEP): the stop calls Sound_command_start_sequence makes before SsSeqClose / SsSepClose. */
void Sound_stop_used_slots(void) {
    SepSlot *slots = (SepSlot *)Sound_player_slots; /* PS1-layout */
    s32 i;

    for (i = 0; i < 4; i++) {
        if (slots[i].acc != -1 && slots[i].mode != -1) {
            if (slots[i].mode == 0) {
                func_80070114(slots[i].acc);
            } else {
                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
            }
        }
    }
}
#else
/* PS1EXACT(P5 bound-overrun/M1 D1): walks the sequence pointer past the 32-byte slot table to +0x24 and reads it at -2; the empty do-while */
void Sound_stop_used_slots(void) {
    s32 i;
    s32 mode;
    s16 *voice = &Sound_player_slots[0].acc;
    u8 *seq = Sound_player_slot_sequence;

    for (i = 0; i < 4; seq += 8, i++, voice += 4) { /* PS1-layout: 8 bytes per slot */
        u8 *cur = seq;

        if (*voice != -1 && (mode = (s8)cur[-2]) != -1) {
            if (mode == 0) {
                func_80070114(*voice);
            } else {
                do { } while (0);
                _SsSndPlay_8007013c(*voice, *cur);
            }
        }
    }
}
#endif

/* One 16-byte record of the CD request queue; a zero kind ends the list. */
typedef struct CdRequest {
    s32 kind; /* +0: index into the state-handler table Cd_request_state_handlers */
    s32 file; /* +4: file table index (kinds 1, 4, 6) */
    s32 arg8; /* +8: kind 1 destination buffer, 2 index into Cd_dispatch_routines, 4 start offset (low 24 bits) and 5-bit filter (top byte, +0xB), 7 sector number */
    s32 argC; /* +C: kind 4 end offset (low 24 bits; bit 30, 0x40 in byte +0xF, is the flag Cd_enqueue_4_id ORs in), 2 extra word */
} CdRequest;

/* One entry of the file table (248 entries at Cd_file_table). */
typedef struct CdFileEntry {
    s32 lba;
    s32 size;
    s32 first4; /* first word of the file's data, checked against the first sector read */
} CdFileEntry;

extern u16 Sound_mixer_flags[];
extern u8 Cd_audio_level_saved;
extern s32 Cd_ring_write_idx;
extern volatile u8 Cd_callback_status;
extern u8 D_80098B42;
extern u8 Cd_mode;
extern u8 D_80098AA0;
extern u8 Cd_drive_paused;
extern CdRequest Cd_request_queue[];
extern u32 Cd_cur_request; /* the PS1 addresses of two records of Cd_request_queue: u32, not `CdRequest *`, so they keep their 4 bytes on the PC */
extern u32 Cd_request_tail;
#define CD_CUR() PS1_P(CdRequest, Cd_cur_request)
#define CD_TAIL() PS1_P(CdRequest, Cd_request_tail)
extern s32 Cd_state_ticks;
extern u32 Cd_read_end_sector; /* the sector the current ranged read ends at */
extern s32 D_80098968;
extern s32 Cd_chunk_substate;
extern s32 Cd_state;
extern u8 D_800988D0;
extern u8 Cd_error_flags;
extern u8 Cd_result[8]; /* the 8-byte result buffer every CdControl / CdSync of the loader fills; byte 0 is the status */
extern u8 Cd_last_status[];
extern CdFileEntry Cd_file_table[];
extern u8 Cd_ring_flags[10]; /* 1 = slot filled, indexed like Cd_sector_ring */

void Cd_request_finish(void);
void Cd_pause_drive(void);
void Cd_sync_cb(u8 intr, u8 *result);
void Cd_read_buffer_start(s32 file, u8 *dest);
void Cd_control_retry(u8 cmd, u8 *param, u8 *result);
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result);
void Cd_set_mode(u8 mode);
void Cd_set_mix_volume(u8 vol);

/* Starts the CD-ROM: CdInit until it succeeds, clears the ring write index and the callback and status flags, sets mode 0 (Setmode), empties the 16-record request queue and points the current and tail pointers at its start. */
void Cd_loader_init(void) {
    s32 i;

    while (CdInit() == 0) {
    }
    Cd_audio_level_saved = 0;
    Cd_ring_write_idx = 0;
    Cd_callback_status = 0;
    D_80098B42 = 7;
    Cd_mode = 0;
    D_80098AA0 = 0;
    Cd_audio_level_saved = 0;
    Cd_control_b_retry(0xE, &Cd_mode, Cd_result);
    Cd_drive_paused = 1;
    for (i = 0xF; i >= 0; i--) {
        Cd_request_queue[i].kind = 0;
    }
    Cd_cur_request = PS1_A(Cd_request_queue);
    Cd_request_tail = PS1_A(Cd_request_queue);
    PC_HOOK(timer_loading, 0);
    Cd_state_ticks = 0;
    D_80098968 = 0;
    Cd_chunk_substate = 0;
    Cd_state = 0;
    D_800988D0 = 0;
}

/* The empty state handler of Cd_request_state_handlers, the slot of request kinds 0, 3 and 5 (Cd_supervise runs it): does nothing. */
void Cd_state_nop(void) {
}



/* State handler of a read-into-buffer request (kind 1: file `file` to the buffer `arg8`): 0 pauses the drive unless it is idle, 1 sets mode 0xA0, 2 waits out Cd_state_ticks ticks, then starts the read (Cd_read_buffer_start), 3 counts polls and ends the request once the ready callback has finished (0x96 polls raise error flag 2). The states fall through into the next one. */
void Cd_state_read_buffer(void) {
    s32 state = Cd_state;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (Cd_drive_paused == 0) {
        Cd_pause_drive();
    }
    Cd_state += 1;
c1:
    if (Cd_drive_paused == 0) {
        return;
    }
    Cd_set_mode(0xA0);
    Cd_state += 1;
c2:
    if (Cd_state_ticks != 0) {
        Cd_state_ticks -= 1;
        return;
    }
    Cd_read_buffer_start(CD_CUR()->file, PS1_P(u8, CD_CUR()->arg8));
    D_800988D0 = 0;
    Cd_state_ticks = 0;
    Cd_state += 1;
c3:
    Cd_state_ticks += 1;
    if (Cd_state_ticks == 0x96) {
        Cd_error_flags |= 2;
    } else if (Cd_callback_status == 0) {
        Cd_request_finish();
    }
}

/* Routine 0 of Cd_dispatch_routines, which Cd_state_dispatch runs for a kind-2 request with argument 0: does nothing. */
void Cd_dispatch_nop(void) {
}

/* CD dispatch routine 1 fades the mix and pauses the drive. When the
 * pause completes, records status 1. The next ranged read then sets its
 * filter and position and issues ReadS. */
void Cd_fade_pause_for_reseek(void) {
    s32 volume;

    switch (Cd_state) {
    case 0:
        volume = 0x7F;
        do {
            Cd_set_mix_volume(volume);
            volume--;
        } while (volume > 0);
        Sound_mixer_flags[0] |= 0x8000;
        Cd_pause_drive();
        D_800988D0 = 1;
        Cd_state += 1;
    case 1:
        if (Cd_drive_paused != 0) {
            D_80098B42 = 1;
            Cd_request_finish();
        }
    }
}

/* Fades the mix and pauses the drive. Once paused, records status 2, which
 * tells the ranged-read handler to skip setting a new filter and position
 * and issuing ReadS. */
void Cd_fade_pause_without_reseek(void) {
    s32 volume;

    switch (Cd_state) {
    case 0:
        volume = 0x7F;
        do {
            Cd_set_mix_volume(volume);
            volume--;
        } while (volume > 0);
        Sound_mixer_flags[0] |= 0x8000;
        Cd_pause_drive();
        D_800988D0 = 1;
        Cd_state += 1;
    case 1:
        if (Cd_drive_paused != 0) {
            D_80098B42 = 2;
            Cd_request_finish();
        }
    }
}

extern u16 D_800AD146;
extern u16 Cd_saved_audio_level;

/* Request handler 3 fades the CD mix and marks the audio flags. It either
 * saves the live level and clears it, or restores the previously saved level,
 * then completes the CD request. */
void Cd_toggle_saved_audio_level(void) {
    s32 mix_volume = 0x7F;

    do {
        Cd_set_mix_volume(mix_volume);
        mix_volume--;
    } while (mix_volume > 0);
    Sound_mixer_flags[0] |= 0x8000;
    if (Cd_audio_level_saved != 0) {
        Cd_audio_level_saved = 0;
        D_800AD146 = Cd_saved_audio_level;
    } else {
        u32 saved_level = D_800AD146;

        D_800AD146 = 0;
        Cd_audio_level_saved = 1;
        Cd_saved_audio_level = saved_level;
    }
    Cd_request_finish();
}

typedef void CdStateFn(void);
extern u32 Cd_dispatch_routines[]; /* code addresses (C1) */

/* State handler of a kind-2 request: runs the routine Cd_dispatch_routines[arg8] its argument selects. */
void Cd_state_dispatch(void) {
    PS1_FN(CdStateFn, Cd_dispatch_routines[CD_CUR()->arg8])();
}


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * Matching attempts: docs/hard.md. The state handler of a kind-4 request (a ranged read of a file by sector offset): 0 pauses the drive
 * unless it is idle, 1 sets the mode, 2 waits out Cd_state_ticks ticks, then issues Setfilter (file 1, channel from the top byte of +8),
 * Setloc and ReadS, 3 waits for the drive's "reading" status bit and then ends the request; the states fall through into the next one. A
 * drive that does not report reading within 0x96 polls sets error flag 0x10. Cd_callback_status is the flag the CD callbacks set (volatile). */
void Cd_state_read_range(void) {
    u8 pos[8];
    u8 filter[2];
    s16 i;
    s32 state = Cd_state;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (Cd_drive_paused == 0) {
        Cd_pause_drive();
    }
    D_800988D0 = 2;
    Cd_state += 1;
c1:
    if (Cd_drive_paused == 0) {
        return;
    }
    Sound_serial_fade[0] = 0x7F;
    Cd_set_mode(0xC8);
    Cd_state += 1;
c2:
    if (Cd_state_ticks != 0) {
        Cd_state_ticks -= 1;
        return;
    }
    Cd_callback_status = 0;
    Cd_drive_paused = Cd_callback_status;
    Cd_error_flags = 0;
    if (D_80098B42 != 2) {
        CdRequest *req = CD_CUR();

        filter[0] = 1;
        filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
        /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
        Cd_read_end_sector = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
        Cd_control_b_retry(0xD, filter, Cd_result);
        Cd_control_b_retry(2, pos, Cd_result);
        Cd_control_b_retry(0x1B, NULL, Cd_result);
        Cd_state_ticks = 0;
        Cd_last_status[0] = Cd_result[0];
    }
    Cd_state += 1;
c3:
    if (!(Cd_last_status[0] & 0x20)) {
        Cd_state_ticks += 1;
        if ((u32)Cd_state_ticks >= 0x96) {
            Cd_error_flags |= 0x10;
        }
        return;
    }
    for (i = 0; i < 0x7F; i++) {
        Cd_set_mix_volume(i);
    }
    D_80098B42 = 0;
    Sound_mixer_flags[0] &= 0x7FFF;
    Cd_request_finish();
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Cd_state_read_range);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/Cd_state_read_chunks.c: an asm model, literal rows, random scenes from every state).
 * Matching attempts: docs/hard.md (88 differing lines at best, in a byte-offset form kept outside the repository). m7-lane6big14 put that form's
 * order on the typed names: 470 differing lines, score 21,803, 2,840 B to 252 lines, 3,640, 3,232 B against 3,236 (tools/diff.py --nonmatching):
 * the work block through pointers made at the top of the loop body (w, its parameters q = w + 2, the bank words r = w + 7) and, where the asm uses
 * the absolute address, through Cd_chunk_work itself; the sector address as `(Cd_ring_read_slot << 11) + ring`; the texture-page row written out twice; the
 * sequence table through its own symbols (Sound_sequence_slot_data, Sound_sequence_slot_counts). m7-bigcodegen3b: the scoped sequence offsets take the linked comparison
 * from 237 to 228 differing lines (score 3890 to 2480), at 3232 B against 3236 B. Left: the record pointer and x in each other's registers, the shared 0x20
 * of type 1 and the sequence table's index reloads. The loader's chunk dispatcher: Cd_state 0..2 start the read (as
 * Cd_state_read_buffer does), state 3 consumes the sectors the ring holds, one by one: sub-state Cd_chunk_substate 0 reads a record header (type,
 * size, count and up to eight parameters, as words) into the work block Cd_chunk_work and acts on the type; sub-states 1..9 (type + 1) then
 * take the data sectors: copies to RAM, image uploads in chunks through LoadImage, sound-bank (VAB) and sequence data. State 4 ends the
 * request. Work block words: [0] bytes left, [1] sectors left, [2..9] the record's parameters, [12] and [13] chunk counters. */
extern RECT Cd_image_rect; /* the rectangle LoadImage is given */
extern s32 Cd_chunk_work[];
extern s32 Cd_ring_read_slot; /* the ring slot being consumed */
extern u32 Cd_chunk_type; /* the current record's type */
void Cd_ring_read_start(s32 file);

void Cd_state_read_chunks(void) {
    RECT *rect;
    s32 *cnt;
    s32 *w;
    s32 *q; /* the record's parameters, w[2..] */
    s32 *r; /* the sound bank's words around its flag byte, w[7] */
    u8 *data;
    u32 *rec;
    u8 *src;
    u32 type;
    u32 x;
    u32 y;
    u32 k;
    s32 v;

    switch (Cd_state) {
    case 0:
        if (Cd_drive_paused == 0) {
            Cd_pause_drive();
        }
        Cd_state += 1;
    case 1:
        if (Cd_drive_paused == 0) {
            return;
        }
        Cd_set_mode(0xA0);
        Cd_state += 1;
    case 2:
        if (Cd_state_ticks != 0) {
            Cd_state_ticks -= 1;
            return;
        }
        Cd_ring_read_start(CD_CUR()->file);
        D_800988D0 = 0;
        Cd_ring_read_slot = 0;
        Cd_state_ticks = 0;
        Cd_state += 1;
    case 3:
        Cd_state_ticks += 1;
        if (Cd_state_ticks == 0x96) {
            Cd_error_flags |= 2;
            return;
        }
        while (Cd_ring_flags[Cd_ring_read_slot] == 1) {
            w = Cd_chunk_work;
            q = w + 2;
            r = w + 7;
            switch (Cd_chunk_substate) {
            case 0:
                data = Cd_sector_ring.sectors[Cd_ring_read_slot].data;
                type = *(u32 *)data;
                Cd_chunk_type = type;
                if (type == (u32)-1) {
                    Cd_state = 4;
                    return;
                }
                w[0] = ((u32 *)data)[1];
                w[1] = ((u32 *)data)[2];
                rec = (u32 *)data;
                switch (type) {
                case 0:
                    q[0] = rec[3];
                    q[-1] -= 1;
                    break;
                case 1:
                    v = rec[3];
                    q[0] = v;
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[4] = rec[7];
                    q[5] = rec[8];
                    q[6] = rec[9];
                    q[7] = rec[10];
                    q[11] = 0;
                    q[10] = 0;
                    rect = &Cd_image_rect;
                    if (v != -1) {
                        x = rec[3];
                        if (x < 0x140) {
                            y = rec[4];
                            k = y + ((y & 0x100) >> 4);
                            k -= 0xF0;
                            k -= y & 0x100;
                            Memory_copy_blocks16(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2); /* PS1-layout */
                            y = rec[4];
                            k = y + ((y & 0x100) >> 4);
                            k -= 0xF0;
                            k -= y & 0x100;
                            Cd_image_marked_pages |= 1 << k;
                        } else {
                            rect->x = x;
                            Cd_image_rect.y = rec[4];
                            Cd_image_rect.w = rec[5];
                            Cd_image_rect.h = rec[6];
                            LoadImage(rect, data + 0x100); /* PS1-layout: the image after the 0x100-byte header */
                        }
                    }
                    rect->w = 0x20;
                    rect->h = 0x20;
                    cnt = &Cd_chunk_work[1];
                    *cnt -= 1;
                    break;
                case 3:
                    q[0] = rec[3];
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[11] = 0;
                    q[10] = 0;
                    Cd_image_rect.w = 0x20;
                    Cd_image_rect.h = 0x20;
                    break;
                case 4:
                case 9:
                case 10:
                    x = rec[3];
                    if (x < 0x100) {
                        y = rec[4];
                        k = y + ((y & 0x100) >> 4);
                        k -= 0xF0;
                        k -= y & 0x100;
                        Memory_copy_blocks16(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2); /* PS1-layout */
                        y = rec[4];
                        k = y + ((y & 0x100) >> 4);
                        k -= 0xF0;
                        k -= y & 0x100;
                        Cd_image_marked_pages |= 1 << k;
                    } else {
                        rect = &Cd_image_rect;
                        rect->x = x;
                        Cd_image_rect.y = rec[4];
                        if (Cd_chunk_type != 10) {
                            Cd_image_rect.w = rec[5];
                            v = rec[6];
                        } else {
                            v = (rec[5] * rec[6]) >> 6;
                            Cd_image_rect.w = 0x40;
                        }
                        Cd_image_rect.h = v;
                        LoadImage(rect, data + 0x100); /* PS1-layout: the image after the 0x100-byte header */
                    }
                    Cd_chunk_substate = 0;
                    goto next;
                case 5:
                    q[0] = rec[3];
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[4] = rec[3] * 0x1820 + VAB_AREA;
                    *(u8 *)&q[5] = 1;
                    if (rec[3] == 4) {
                        if (Sound_bank_slots[4].id == rec[4]) {
                            *(u8 *)&q[5] = 0;
                        }
                        if (D_80098958 & 0x800) {
                            Sound_stop_used_slots();
                            *(u8 *)&q[5] = 1;
                        }
                    }
                    if (*(u8 *)&Cd_chunk_work[7] == 1) {
                        Sound_bank_slots[rec[3]].id = rec[4];
                        Sound_bank_slots[rec[3]].w4 = rec[5];
                        if (Sound_bank_slots[rec[3]].v != -1) {
                            SsVabClose(Sound_bank_slots[rec[3]].v);
                        }
                    }
                    cnt = &Cd_chunk_work[1];
                    *cnt -= 1;
                    break;
                case 7: {
                    Cd_chunk_work[4] = *(u32 *)(Sound_sequence_slot_data + rec[3] * 8) = rec[5] + SEQ_AREA;
                    *(u8 *)&Cd_chunk_work[5] = 0;
                    if (Sound_sequence_slots[rec[3]].id != rec[4]) {
                        Sound_sequence_slots[rec[3]].id = rec[4];
                        *(u8 *)&Cd_chunk_work[5] = 1;
                    }
                    break;
                }
                case 8: {
                    u32 offset;

                    Cd_chunk_work[5] = *(u32 *)(Sound_sequence_slot_data + rec[3] * 8) = rec[6] + SEQ_AREA;
                    *(u8 *)&Cd_chunk_work[6] = 0;
                    offset = rec[3] * 8;
                    if (((u8 *)&Sound_sequence_slots)[offset] != rec[4]) { /* PS1-layout */
                        ((u8 *)&Sound_sequence_slots)[offset] = rec[4]; /* PS1-layout */
                        Sound_sequence_slot_counts[offset] = rec[5];
                        *(u8 *)&Cd_chunk_work[6] = 1;
                    }
                    break;
                }
                }
                Cd_chunk_substate = Cd_chunk_type + 1;
                break;
            case 1: /* plain data: w[0] bytes to the address in w[2] */
                if ((u32)w[0] >= 0x800) {
                    Memory_copy_blocks32(Cd_sector_ring.sectors[Cd_ring_read_slot].data, PS1_P(u8, w[2]), 0x40);
                    PC_HOOK(cpu_sector_copy);
                    w[0] -= 0x800;
                    w[2] += 0x800;
                } else {
                    data = PS1_P(u8, w[2]);
                    src = Cd_sector_ring.sectors[Cd_ring_read_slot].data;
                    if (w[0] != 0) {
                        do {
                            *data++ = *src++;
                            w[0] -= 1;
                            PC_HOOK(cpu_copy_byte);
                        } while (w[0] != 0);
                    }
                }
                cnt = &Cd_chunk_work[1];
                *cnt -= 1;
                if (*cnt == 0) {
                    Cd_chunk_substate = 0;
                }
                break;
            case 2: /* an image of 32x32 blocks, one block per sector: origin w[6], w[7], w[8] x w[9] pixels */
                rect = &Cd_image_rect;
                rect->x = Cd_chunk_work[6] + ((u32)Cd_chunk_work[12] << 5);
                Cd_image_rect.y = Cd_chunk_work[7] + ((u32)Cd_chunk_work[13] << 5);
                LoadImage(rect, Cd_sector_ring.sectors[Cd_ring_read_slot].data);
                Cd_chunk_work[12] += 1;
                if (Cd_chunk_work[12] == (s32)((u32)Cd_chunk_work[8] >> 5)) {
                    Cd_chunk_work[12] = 0;
                    Cd_chunk_work[13] += 1;
                    if (Cd_chunk_work[13] == (s32)((u32)Cd_chunk_work[9] >> 5)) {
                        Cd_chunk_substate = 0;
                    }
                }
                break;
            case 4: /* the same for a record of type 3: origin w[2], w[3], w[4] x w[5] blocks */
                rect = &Cd_image_rect;
                rect->x = q[0] + ((u32)q[10] << 5);
                Cd_image_rect.y = q[1] + ((u32)q[11] << 5);
                LoadImage(rect, Cd_sector_ring.sectors[Cd_ring_read_slot].data);
                q[10] += 1;
                if (q[10] == q[2]) {
                    q[10] = 0;
                    q[11] += 1;
                    if (q[11] == q[3]) {
                        Cd_chunk_substate = 0;
                    }
                }
                break;
            case 6: /* a sound bank: header copy, then the body through the SPU */
                if (*(u8 *)r == 0) {
                    r[-6] -= 1;
                    if (r[-6] == 0) {
                        Cd_chunk_substate = 0;
                    }
                } else if (r[-2] >= 0x800) {
                    Memory_copy_blocks32(Cd_sector_ring.sectors[Cd_ring_read_slot].data, PS1_P(u8, r[-1]), 0x40);
                    PC_HOOK(cpu_sector_copy);
                    r[-1] += 0x800;
                    r[-2] -= 0x800;
                } else if (r[-2] != 0) {
                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[Cd_ring_read_slot].data), PS1_P(s32, r[-1]), r[-2] / 4);
                    r[-2] = 0;
                    Sound_bank_slots[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
                } else {
                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[Cd_ring_read_slot].data, 0x800, Sound_bank_slots[r[-5]].v) == Sound_bank_slots[r[-5]].v) {
                        Cd_chunk_substate = 0;
                    }
                    SsVabTransCompleted(1);
                    PC_HOOK(cpu_vab_body);
                }
                break;
            case 8: /* sequence data (type 7): w[0] bytes to the address in w[4], when w[5] says so */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[5] != 0) {
                        Memory_copy_blocks32(Cd_sector_ring.sectors[Cd_ring_read_slot].data, PS1_P(u8, w[4]), 0x40);
                        PC_HOOK(cpu_sector_copy);
                    }
                    w[0] -= 0x800;
                    w[4] += 0x800;
                } else {
                    if (*(u8 *)&w[5] != 0) {
                        data = PS1_P(u8, w[4]);
                        src = Cd_sector_ring.sectors[Cd_ring_read_slot].data;
                        if (w[0] != 0) {
                            do {
                                *data++ = *src++;
                                w[0] -= 1;
                                PC_HOOK(cpu_copy_byte);
                            } while (w[0] != 0);
                        }
                    }
                    Cd_chunk_substate = 0;
                }
                break;
            case 9: /* the same for type 8: address w[5], flag w[6] */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[6] != 0) {
                        Memory_copy_blocks32(Cd_sector_ring.sectors[Cd_ring_read_slot].data, PS1_P(u8, w[5]), 0x40);
                        PC_HOOK(cpu_sector_copy);
                    }
                    w[0] -= 0x800;
                    w[5] += 0x800;
                } else {
                    if (*(u8 *)&w[6] != 0) {
                        data = PS1_P(u8, w[5]);
                        src = Cd_sector_ring.sectors[Cd_ring_read_slot].data;
                        if (w[0] != 0) {
                            do {
                                *data++ = *src++;
                                w[0] -= 1;
                                PC_HOOK(cpu_copy_byte);
                            } while (w[0] != 0);
                        }
                    }
                    Cd_chunk_substate = 0;
                }
                break;
            default:
                break;
            }
        next:
            Cd_ring_flags[Cd_ring_read_slot] = 0;
            Cd_ring_read_slot += 1;
            if (Cd_ring_read_slot == 10) {
                Cd_ring_read_slot = 0;
            }
        }
        break;
    case 4:
        Cd_request_finish();
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Cd_state_read_chunks);
#endif


/* CdSync callback: moves Cd_state on by one and removes the callback. */
void Cd_sync_cb_advance(void) {
    Cd_state += 1;
    CdSyncCallback(NULL);
}


/* State handler of a seek request (sector arg8): 0 pauses the drive unless it is idle, 1 starts the seek (command 0x16 at the position CdIntToPos(arg8)) with Cd_sync_cb_advance as the sync callback, 2 waits (error flag 2 after 0x96 polls), 3 ends the request. */
void Cd_state_seek(void) {
    u8 pos[8];
    s32 state = Cd_state;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (Cd_drive_paused == 0) {
        Cd_pause_drive();
    }
    Cd_state += 1;
c1:
    if (Cd_drive_paused == 0) {
        return;
    }
    D_800988D0 = 0;
    CdSyncCallback((CdlCB)Cd_sync_cb_advance);
    CdIntToPos(CD_CUR()->arg8, pos);
    Cd_control_retry(0x16, pos, Cd_result);
    Cd_state_ticks = 0;
    Cd_state += 1;
c2:
    Cd_state_ticks += 1;
    if (Cd_state_ticks == 0x96) {
        Cd_error_flags |= 2;
    }
    return;
c3:
    Cd_request_finish();
}



/* The chunk being streamed: the id Cd_enqueue_4_id queued last and the range (arg8/argC) of the request that was current then.
 * Written only together, by Cd_enqueue_4_id; Cd_supervise reads id and end (bit 30, the re-queue flag); start is
 * never read back. 12 bytes from 0x800989B8, between Cd_read_end_sector's two words and Cd_chunk_substate. */
typedef struct CdChunkRange {
    u32 id;
    u32 start;
    u32 end;
} CdChunkRange;
extern CdChunkRange Cd_current_chunk_range;

/* While reading, poll the drive and either queue the next chunk or pause at the end of the range.
 * Reset on an error and dispatch the current request's state handler after servicing the drive. */
extern u8 D_80098A9D[]; /* the position bytes of the last result */
extern u32 Cd_request_state_handlers[]; /* per request kind: code address of its state handler */
extern u32 Cd_play_sector;
void Cd_enqueue_4_id(u32 id);

#ifdef NON_MATCHING
void Cd_supervise(void) {
    if (Cd_error_flags != 0) {
        Cd_drive_paused = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        Cd_chunk_substate = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, Cd_result);
        Cd_last_status[0] = Cd_result[0];
        if (Cd_result[0] & 0x20) {
            Cd_control_b_retry(0x11, NULL, Cd_result);
            Cd_play_sector = CdPosToInt(D_80098A9D);
            if (Cd_play_sector >= Cd_read_end_sector) {
                if (Cd_current_chunk_range.end & 0x40000000) {
                    Cd_enqueue_4_id(Cd_current_chunk_range.id);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    PS1_FN(CdStateFn, Cd_request_state_handlers[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
}
#else
extern u8 Cd_result_status[] __asm__("Cd_result");
extern u8 Cd_result_position[] __asm__("Cd_result");
/* PS1EXACT(FM8-R R1 / M6): separate result-buffer names for the status and position calls force fresh addresses. */
void Cd_supervise(void) {
    if (Cd_error_flags != 0) {
        Cd_drive_paused = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        Cd_chunk_substate = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, Cd_result_status);
        Cd_last_status[0] = Cd_result[0];
        if (Cd_result[0] & 0x20) {
            Cd_control_b_retry(0x11, NULL, Cd_result_position);
            Cd_play_sector = CdPosToInt(D_80098A9D);
            if (Cd_play_sector >= Cd_read_end_sector) {
                if (Cd_current_chunk_range.end & 0x40000000) {
                    Cd_enqueue_4_id(Cd_current_chunk_range.id);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    PS1_FN(CdStateFn, Cd_request_state_handlers[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
}
#endif


/* Ends the request at the head of the queue: every later record moves down one, the state is reset and the tail pointer goes back one record. */
void Cd_request_finish(void) {
    CdRequest *rec = Cd_request_queue;
    CdRequest *tail;

    PC_HOOK(checkpoint);
    while (rec->kind != 0) {
        rec->kind = rec[1].kind;
        rec->file = rec[1].file;
        rec->arg8 = rec[1].arg8;
        rec->argC = rec[1].argC;
        rec += 1;
    }
    tail = CD_TAIL();
    rec->kind = 0;
    Cd_chunk_substate = 0;
    Cd_state = 0;
    Cd_request_tail = PS1_A(tail - 1);
    PC_HOOK(timer_loading, Cd_request_queue[0].kind != 0);
}




/* Pauses the drive (command 9) with Cd_sync_cb as the sync callback; clears the error flags and the ready callback. */
void Cd_pause_plain(void) {
    Cd_error_flags = 0;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, Cd_result);
}


/* Like Cd_pause_plain, but first fades the CD audio out (mix volume 0x7F down to 1) and sets bit 15 of Sound_mixer_flags[0]; also clears D_800988D0 and the status byte Cd_last_status[0]. */
void Cd_pause_drive(void) {
    s32 volume = 0x7F;

    do {
        Cd_set_mix_volume(volume);
        volume--;
    } while (volume > 0);
    Cd_error_flags = 0;
    Sound_mixer_flags[0] |= 0x8000;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, Cd_result);
    D_800988D0 = 0;
    Cd_last_status[0] = 0;
}


/* CdSync callback of a pause: removes itself; on result 2 (complete) sets Cd_drive_paused to 1 and clears Cd_callback_status, otherwise sets Cd_callback_status to 0x80 and error flag 8. */
void Cd_sync_cb(u8 intr, u8 *result) {
    CdSyncCallback(NULL);
    if (intr == 2) {
        Cd_drive_paused = 1;
        Cd_callback_status = 0;
    } else {
        Cd_callback_status = 0x80;
        Cd_error_flags |= 8;
    }
}

extern s32 Cd_read_next_lba;
extern s32 Cd_read_bytes_left;
extern u32 Cd_read_dest; /* the PS1 address the sector data goes to (u32: it keeps its 4 bytes on the PC) */
extern u8 Cd_read_loc[]; /* the read position (CdlLOC) */
#ifdef NON_MATCHING
/* Starts the sector-by-sector read of file `file` into `dest`: resets the state bytes, sets the read position from the file's LBA, the destination
 * and the remaining size, installs Cd_ready_cb_buffer and issues the seek (2) and read (6) commands.
 * FUNCTIONAL; equivalence test: src/pc/functest/Cd_read_buffer_start.c. The original rebuilds the addresses of Cd_read_loc and Cd_result before each call
 * where cc1 keeps them in saved registers (docs/hard.md, "Cd_read_buffer_start"), the only difference. */
void Cd_ready_cb_buffer(u8 intr, u8 *result);

void Cd_read_buffer_start(s32 file, u8 *dest) {
    s32 lba;

    lba = Cd_file_table[file].lba;
    Cd_callback_status = 1;
    D_80098B42 = 7;
    Cd_error_flags = 0;
    Cd_state_ticks = 0;
    Cd_drive_paused = 0;
    Cd_read_next_lba = lba;
    CdIntToPos(lba, Cd_read_loc);
    Cd_read_dest = PS1_A(dest);
    Cd_read_bytes_left = Cd_file_table[file].size;
    CdReadyCallback(Cd_ready_cb_buffer);
    Cd_control_b_retry(2, Cd_read_loc, Cd_result);
    Cd_control_b_retry(6, NULL, Cd_result);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Cd_read_buffer_start);
#endif


/* CdReady callback of the read into a buffer: each data-ready sector (interrupt 1) is checked against the expected position (error 0x40); whole 0x800-byte sectors go to the destination Cd_read_dest (the first word of the first one is checked against the file table's first4, error 0x20), the last partial sector is copied byte by byte, and the drive is paused when the file is done. Any other interrupt is error 4; an error sets Cd_callback_status to 0x80 and removes the callback. */
void Cd_ready_cb_buffer(u8 intr, u8 *result) {
    s32 pos;
    s32 bytes_left;
    u8 *src;
    u32 flags;

    Cd_state_ticks = 0;
    if (intr == 1) {
        CdGetSector(Cd_sector_ring.sectors[0].data, 3);
        pos = CdPosToInt(Cd_sector_ring.sectors[0].data);
        if (pos != Cd_read_next_lba) {
            flags = Cd_error_flags | 0x40;
            goto fail;
        }
        Cd_read_next_lba = pos + 1;
        if (Cd_read_bytes_left >= 0x800) {
            CdGetSector(PS1_P(u8, Cd_read_dest), 0x200);
            if (Cd_chunk_substate == 0) {
                if (Cd_file_table[CD_CUR()->file].first4 != *PS1_P(s32, Cd_read_dest)) {
                    flags = Cd_error_flags | 0x20;
                    goto fail;
                }
                Cd_chunk_substate = intr;
            }
            Cd_read_bytes_left -= 0x800;
            if (Cd_read_bytes_left == 0) {
                CdReadyCallback(NULL);
                CdSyncCallback(Cd_sync_cb);
                Cd_control_retry(9, NULL, Cd_result);
            } else {
                Cd_read_dest += 0x800;
            }
        } else {
            CdGetSector(Cd_sector_ring.sectors[0].data, 0x200);
            src = Cd_sector_ring.sectors[0].data;
            for (bytes_left = Cd_read_bytes_left; bytes_left != 0; bytes_left--) {
                *PS1_P(u8, Cd_read_dest) = *src++;
                Cd_read_dest += 1;
            }
            CdSyncCallback(Cd_sync_cb);
            Cd_control_retry(9, NULL, Cd_result);
            goto ready;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        Cd_callback_status = 0x80;
    ready:
        CdReadyCallback(NULL);
    }
}



void Cd_ready_cb_ring(u8 intr, u8 *result);

/* Starts a ReadN for the ring loader's file. Resets the ring and transfer
 * state, sets the starting sector and byte count, and installs Cd_ready_cb_ring.
 * MATCHING (m7-farmperm3, farm best score 10): the local read position
 * pointer holds the value loaded before the flag-clearing loop. */
void Cd_ring_read_start(s32 file_index) {
    u8 *read_position;
    s32 slot_index;
    s32 lba;

    read_position = Cd_read_loc;
    for (slot_index = 0; slot_index < 10; slot_index++) {
        Cd_ring_flags[slot_index] = 0;
    }
    lba = Cd_file_table[file_index].lba;
    Cd_callback_status = 1;
    D_80098B42 = 7;
    Cd_error_flags = 0;
    Cd_state_ticks = 0;
    Cd_drive_paused = 0;
    Cd_ring_write_idx = 0;
    Cd_read_next_lba = lba;
    CdIntToPos(lba, read_position);
    Cd_read_bytes_left = Cd_file_table[file_index].size;
    CdReadyCallback(Cd_ready_cb_ring);
    Cd_control_b_retry(6, Cd_read_loc, Cd_result);
}

/* CdReady callback of the ring reader: stores each data-ready sector (checked against the expected position, error 0x40) in the next slot of Cd_sector_ring and marks it in Cd_ring_flags (a slot still full is error 1, another interrupt error 4); when the remaining size Cd_read_bytes_left is used up, or on an error, it removes the callbacks and pauses the drive. */
void Cd_ready_cb_ring(u8 intr, u8 *result) {
    s32 pos;
    u32 flags;

    Cd_state_ticks = 0;
    if (intr == 1) {
        if (Cd_ring_flags[Cd_ring_write_idx] == 0) {
            CdGetSector(Cd_sector_ring.sectors[Cd_ring_write_idx].data, 3);
            pos = CdPosToInt(Cd_sector_ring.sectors[Cd_ring_write_idx].data);
            if (pos != Cd_read_next_lba) {
                flags = Cd_error_flags | 0x40;
                goto fail;
            }
            Cd_read_next_lba = pos + 1;
            CdGetSector(Cd_sector_ring.sectors[Cd_ring_write_idx].data, 0x200);
            Cd_ring_flags[Cd_ring_write_idx] = 1;
            Cd_ring_write_idx += 1;
            if (Cd_ring_write_idx == 10) {
                Cd_ring_write_idx = 0;
            }
            Cd_read_bytes_left -= 0x800;
            if (Cd_read_bytes_left <= 0) {
                CdReadyCallback(NULL);
                Cd_control_retry(9, NULL, Cd_result);
                CdSyncCallback(Cd_sync_cb);
            }
        } else {
            Cd_callback_status = 0x80;
            Cd_error_flags |= 1;
            goto done;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        Cd_callback_status = 0x80;
    done:
        CdReadyCallback(NULL);
        CdSyncCallback(Cd_sync_cb);
        Cd_control_retry(9, NULL, Cd_result);
    }
}

/* CdControl(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

/* CdControlB(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

/* Sends Setmode (command 0xE) with `mode` when it differs from Cd_mode; Cd_state_ticks becomes 2 (a 2-tick wait) when the double-speed bit 0x80 changes, else 0. */
void Cd_set_mode(u8 mode) {
    Cd_state_ticks = 0;
    if (Cd_mode != mode) {
        if ((Cd_mode & 0x80) != (mode & 0x80)) {
            Cd_state_ticks = 2;
        }
        Cd_mode = mode;
        Cd_control_b_retry(0xE, &Cd_mode, Cd_result);
    }
}

extern u8 Sound_cd_mix_left_to_left;
extern u8 Sound_cd_mix_left_to_right;
extern u8 Sound_cd_mix_right_to_right;
extern u8 Sound_cd_mix_right_to_left;

/* Sets the CD audio mix to level `vol` (CdMix): all four volumes when bit 0 of Sound_mixer_flags[0] is set (mono), else left to left and right to right only (stereo). */
void Cd_set_mix_volume(u8 vol) {
    u8 *base = Sound_control;

    if (Sound_mixer_flags[0] & 1) {
        PS1_RAM_REF(u8, Sound_cd_mix_left_to_left) = vol;
        PS1_RAM_REF(u8, Sound_cd_mix_left_to_right) = vol;
        PS1_RAM_REF(u8, Sound_cd_mix_right_to_right) = vol;
        PS1_RAM_REF(u8, Sound_cd_mix_right_to_left) = vol;
    } else {
        PS1_RAM_REF(u8, Sound_cd_mix_left_to_left) = vol;
        PS1_RAM_REF(u8, Sound_cd_mix_left_to_right) = 0;
        PS1_RAM_REF(u8, Sound_cd_mix_right_to_right) = vol;
        PS1_RAM_REF(u8, Sound_cd_mix_right_to_left) = 0;
    }
    CdMix((CdlATV *)(base + 0x14));
}

/* Appends a kind-4 request: a ranged read of file `file` starting at sector offset `offset` (arg8). */
void Cd_enqueue_4(s32 file, s32 offset) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 4;
    rec->file = file;
    rec->arg8 = offset;
    Cd_request_tail = PS1_A(rec + 1);
    PC_HOOK(timer_loading, 1);
}

/* Appends a kind-6 request for file `file`. */
void Cd_enqueue_6(s32 file) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 6;
    rec->file = file;
    Cd_request_tail = PS1_A(rec + 1);
    PC_HOOK(timer_loading, 1);
}

/* Appends a kind-1 request: read file `file` into the buffer at PS1 address `dest` (arg8). */
void Cd_enqueue_1(s32 file, s32 dest) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 1;
    rec->file = file;
    rec->arg8 = dest;
    Cd_request_tail = PS1_A(rec + 1);
    PC_HOOK(timer_loading, 1);
}

/* Appends a kind-2 request (file `file`, state routine index `routine` in arg8, extra word `extra`); when `routine` is 1 the kind-2 requests with routine 1 queued behind the head are removed first, each by shifting the later records down; the scan then steps on without testing the record that moved into the slot, so a match directly after another match stays queued. */
void Cd_enqueue_2(s32 file, s32 routine, s32 extra) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *end;
    CdRequest *tail;

    if (routine == 1) {
        for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
            if (rec->kind == 2 && rec->arg8 == 1) {
                end = CD_TAIL();
                for (dst = rec; dst + 1 < end; dst += 1) {
                    dst->kind = dst[1].kind;
                    dst->file = dst[1].file;
                    dst->arg8 = dst[1].arg8;
                    dst->argC = dst[1].argC;
                }
                Cd_request_tail = PS1_A(CD_TAIL() - 1);
            }
        }
    }
    tail = CD_TAIL();
    tail->kind = 2;
    tail->file = file;
    tail->arg8 = routine;
    tail->argC = extra;
    Cd_request_tail = PS1_A(tail + 1);
    PC_HOOK(timer_loading, 1);
}

/* Two tables in the EXE's data, indexed by the top bits of a chunk id (extent unknown). Their entries are addresses
 * read verbatim (C1: u32, followed with PS1_P): Cd_chunk_file_tables[sel] is the address of an array of file table indices,
 * Cd_chunk_record_tables[sel] the address of an array of addresses of record arrays (two words per record); both arrays are
 * indexed by bits 16..27 of the id. */
extern u32 Cd_chunk_file_tables[];
extern u32 Cd_chunk_record_tables[];

/* Appends a kind-4 request for chunk id `id` (bits 28..29 pick the tables Cd_chunk_file_tables / Cd_chunk_record_tables, bits 16..27 the entry, the low 16 bits the record; bit 30 is kept as a flag in the end offset), and remembers the id and the range of the current request in Cd_current_chunk_range. */
void Cd_enqueue_4_id(u32 id) {
    CdRequest *node = CD_TAIL();
    u32 sel = (id >> 28) & 3;
    u32 idx = (id << 4) >> 20;
    u32 flag = id & 0x40000000;
    u32 *words;

    Cd_current_chunk_range.id = id;
    node->kind = 4;
    id &= 0xFFFF;
    words = PS1_P(u32, Cd_chunk_file_tables[sel]);
    node->file = words[idx];
    words = PS1_P(u32, PS1_P(u32, Cd_chunk_record_tables[sel])[idx]);
    node->arg8 = words[id * 2];
    node->argC = words[id * 2 + 1] | flag;
    Cd_current_chunk_range.start = CD_CUR()->arg8;
    Cd_request_tail = PS1_A(node + 1);
    PC_HOOK(timer_loading, 1);
    Cd_current_chunk_range.end = CD_CUR()->argC;
}


void Cd_enqueue_7(s32 sector);

/* Looks chunk `id` up as Cd_enqueue_4_id does and appends a kind-7 request for its start sector (the file's first sector plus the low 24 bits of the record's first word). */
void Cd_enqueue_7_id(u32 id) {
    u32 sel = id >> 28;
    u32 *words = PS1_P(u32, Cd_chunk_file_tables[sel]);
    u32 *recs = PS1_P(u32, Cd_chunk_record_tables[sel]);
    u32 idx = (id << 4) >> 20;
    u32 file;

    id &= 0xFFFF;
    file = words[idx];
    words = PS1_P(u32, recs[idx]);
    Cd_enqueue_7(Cd_file_table[file].lba + (words[id * 2] & 0xFFFFFF));
}

/* Queues a kind-7 CD request for `sector` at Cd_request_tail. First drops the kind-7 requests behind the head, each by shifting
 * the later records down 0x10; the scan steps on without testing the record that moved into the slot, so two adjacent kind-7
 * requests leave one queued. Called by Cd_enqueue_7_file and the file loaders. */
void Cd_enqueue_7(s32 sector) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *tail;

    for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
        if (rec->kind == 7) {
            for (dst = rec; dst + 1 < CD_TAIL(); dst += 1) {
                dst->kind = dst[1].kind;
                dst->file = dst[1].file;
                dst->arg8 = dst[1].arg8;
                dst->argC = dst[1].argC;
            }
            Cd_request_tail = PS1_A(CD_TAIL() - 1);
        }
    }
    tail = CD_TAIL();
    tail->kind = 7;
    tail->arg8 = sector;
    Cd_request_tail = PS1_A(tail + 1);
    PC_HOOK(timer_loading, 1);
}

/* Appends a kind-7 request for the first sector of file `file`. */
void Cd_enqueue_7_file(s32 file) {
    Cd_enqueue_7(Cd_file_table[file].lba);
}

/* Waits, handing control to the main thread each frame, until the request queue is empty. */
void Cd_wait_idle(void) {
    while (CD_TAIL() != Cd_request_queue) {
        Thread_yield_with_value(1);
    }
}

/* Nonzero while the request queue is not empty. */
s32 Cd_is_busy(void) {
    return CD_TAIL() != Cd_request_queue;
}

/* Queue four two-bit fade directions for Sound_mixer_step when no fade is
 * pending. 0x10 lowers sequence volume; 0x40 lowers serial/CD volume and
 * queues command 2 when the fade reaches zero. */
void Sound_request_mix_fade(u8 directions) {
    if (D_80098788 == 0) {
        D_80098788 = directions;
    }
}

/* Return the drive's reading bit (0x20) from the cached CD status.
 * The message parser uses it to resume once the queued read starts. */
s32 Cd_is_reading(void) {
    return Cd_last_status[0] & 0x20;
}

/* Title and stage loading hand control back to the main thread while
 * CD requests remain queued. The caller-supplied mode is unused; both
 * 0 and 1 take the same path. */
void Cd_yield_until_idle(s32 unused_mode) {
    while (Cd_is_busy() != 0) {
        Thread_yield_with_value(1);
    }
}

extern u8 Sce_flag[]; /* the scenario flag bits, 0x100 bytes */
extern u8 Save_image_scene_flags[]; /* 0x100 bytes at Cd_sector_ring + 0x380 */
void Sce_flag_init_new_game_work(void);
void Sce_flag_enable_initial_weapon(void);

/* Initializes the scene flags for Game_init_state. A fresh game clears
 * the bitmap, resets the adjacent scene-work words and sets flag 0x4C0.
 * A load instead copies the 0x100-byte bitmap from the save image. */
void Sce_flag_init(s32 restore) {
    if (restore == 0) {
        s32 *flag_word = (s32 *)Sce_flag; /* PS1-layout: the 64 words of the flag area */
        s32 words_left = 0x3F;

        do {
            *flag_word++ = 0;
        } while (--words_left >= 0);
        Sce_flag_init_new_game_work();
        Sce_flag_enable_initial_weapon();
    } else {
        Memory_copy_blocks32(Save_image_scene_flags, Sce_flag, 8);
    }
}

extern s32 D_800BE438[16];
extern s32 D_800989F8, D_800989FC, D_80098A00;
extern u8 D_800C4C48[]; /* the record Scene_start_transition sets up, 0x60+ bytes (PS1-layout); its first word is cleared here */

/* After stage initialization, clear the scene transition's first word
 * and three companion words. A mode-0 install also clears the 16-word
 * work area at D_800BE438. */
void Scene_transition_reset(s32 mode) {
    s32 words_left;
    s32 *word;

    if (mode == 0) {
        word = D_800BE438;
        words_left = 15;
        do {
            *word = 0;
            words_left--;
            word++;
        } while (words_left >= 0);
    }
    *(s32 *)D_800C4C48 = 0;
    D_800989F8 = 0;
    D_800989FC = 0;
    D_80098A00 = 0;
}

extern u8 Game_pending_chapter[]; /* Game_work +0x53, one byte; unsized to preserve absolute addressing */

/* Advances the pending story chapter at the end of a scene.
 * The stage install path copies this byte into the current chapter at
 * Game_work +0x52. The stage music hooks also read the pending value. */
void Game_advance_pending_chapter(void) {
    Game_pending_chapter[0] += 1;
}

typedef void RecFn(u8 *rec);
extern s8 D_800C356C[];   /* nonzero: skip the stage hook below */
extern u32 Scene_idle_stage_hooks[]; /* per stage: PS1 code address of a routine run while the record D_800C4C48 is idle */
extern u32 Scene_mode_handlers[]; /* per record mode (byte +1 of D_800C4C48): PS1 code address of its handler */

/* Game_play_state calls this before advancing play. An idle scene may
 * start a transition through its stage hook. Active scenes dispatch by
 * mode; a completed scene updates the flag at 0x380 plus its mode. */
void Scene_step_transition(void) {
    u8 *scene = D_800C4C48;

    if (scene[0] == 0) {
        if (D_800C356C[0] == 0) {
            PS1_FN(ModeFn, Scene_idle_stage_hooks[Game_stage])();
        }
        if (scene[0] == 0) {
            return;
        }
    }
    if (scene[1] != 0xFF) {
        PS1_FN(RecFn, Scene_mode_handlers[scene[1]])(scene);
    }
    if (scene[0] == 0) {
        Sce_flag_set(scene[1] + 0x380);
    }
}

/* Whether scene flag `flag` is set (bit flag & 7 from the top of byte flag >> 3 of Sce_flag). */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 8 B leaf frame; its frame siblings are in other files (refused 2026-11-04, 2026-11-07: same-file sibling only) */
s32 Sce_flag_test(u32 flag) {
    /* Unused 8 B frame slot also present in Actor_anim_step_secondary (actor_anim.c),
     * Debug_move_memory_cursor (game.c), and Stage_copy_halfwords (stage_sounds.c).
     * These siblings are in other files; they do not satisfy the same-file D5 rule. */
    u8 pad[8]; /* unused: only reproduces the original's 8-byte stack frame */
    s32 bit = flag & 7;
    s32 idx = flag >> 3;
    s32 mask = 0x80 >> bit;

    return (Sce_flag[idx] & mask) != 0;
}

extern u8 Moji_scenario_list[]; /* 32 slots: flag ID minus 0x4FF, or zero for free */
extern s8 D_800B531C[]; /* mode 12's byte */

/* Set scene flag n and apply its dependent flags. IDs 0x500..0x51F
 * append their encoded byte to the first free slot in Moji_scenario_list,
 * which the message parser uses to pick a text entry. IDs 0x53A..0x53C
 * also recompute the mode 12 byte. */
/* Native fixture: src/pc/functest/Sce_flag_set.c. */
/* FAKEMATCH(parked-const, edited body): 0x80 held in a local before the shift (ruling 2026-11-01). */
void Sce_flag_set(u32 n) {
    s32 i;
    u32 v;
    s8 *sum;
    u8 *flag;
    s32 mask;

    flag = Sce_flag;
    flag += n >> 3;
    mask = 0x80;
    v = mask >> (n & 7);
    *flag |= v;
    if ((n - 0x500) < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (Moji_scenario_list[i] == 0) {
                Moji_scenario_list[i] = n + 1;
                break;
            }
        }
    }
    sum = D_800B531C;
    if (*sum != 0) {
        if ((n - 0x53A) < 3) {
            *sum = Sce_flag_test(0x53A) + Sce_flag_test(0x53B) + Sce_flag_test(0x53C);
        }
    }
    if ((n - 0x500) < 0x80) {
        if ((n - 0x500) < 0x20) {
            Sce_flag_set(n + 0x80);
        } else if ((n - 0x520) < 0x20) {
            if (n == 0x528) {
                Sce_flag_set(0x582);
                Sce_flag_set(0x583);
                Sce_flag_set(0x584);
                Sce_flag_set(0x585);
                Sce_flag_set(0x586);
                Sce_flag_set(0x587);
                Sce_flag_set(0x5C1);
                Sce_flag_set(0x5C2);
            }
            if (n == 0x53A) {
                Sce_flag_clear(0x5BA);
                Sce_flag_set(0x5BB);
            }
            if (n == 0x53B) {
                Sce_flag_clear(0x5BB);
                Sce_flag_set(0x5BC);
            }
            if (n == 0x53C) {
                Sce_flag_clear(0x5BC);
            }
            return;
        } else if ((n - 0x540) < 4) {
            Sce_flag_set(n + 0x80);
        } else if ((n - 0x544) < 0x14) {
            return;
        } else if ((n - 0x558) < 0x28) {
            Sce_flag_set(n + 0x80);
        }
    }
    if (n == 0x2A) {
        Sce_flag_set(0x580);
        Sce_flag_set(0x581);
        Sce_flag_set(0x5C3);
    }
    if (n == 0x51) {
        Sce_flag_set(0x5BA);
        Sce_flag_set(0x588);
        Sce_flag_set(0x589);
    }
}

extern u8 Moji_scenario_short_list[]; /* a 3-byte list of the scenario flags (minus 0x4FF) set at the moment */
extern u8 Moji_scenario_list[]; /* a 0x20-byte list of the same */

/* Clears scenario flag id; for the flags 0x500..0x51F it also removes its entry (id - 0x4FF) from the two lists at Moji_scenario_list
 * (0x20 bytes) and Moji_scenario_short_list (3 bytes). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 7 differing lines): the flag byte's address formed as the base first, then the byte index added (`flag += id >> 3`;
 * `&Sce_flag[id >> 3]` adds them the other way round), and the mask 0x80 in `i` (m7-farmperm4). Native test src/pc/functest/Sce_flag_clear.c (kept). */
void Sce_flag_clear(u32 id) {
    u8 *flag = Sce_flag;
    s32 i = 0x80;

    flag += id >> 3;
    *flag &= ~(i >> (id & 7));
    if (id - 0x500 < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (Moji_scenario_list[i] == id - 0x4FF) {
                Moji_scenario_list[i] = 0;
                break;
            }
        }
        for (i = 0; i < 3; i++) {
            if (Moji_scenario_short_list[i] == id - 0x4FF) {
                Moji_scenario_short_list[i] = 0;
                break;
            }
        }
    }
}
