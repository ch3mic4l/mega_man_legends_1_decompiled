#include "common.h"
#include "ps1ops.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "ps1ops.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "stagedata.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "tiledraw.h"
#include "jointdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"
#include "stage_id.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

extern s32 Frame_skip_scene_draw[];

extern u32 D_80098934[];
extern s32 D_80098A58[];
extern s8 Debug_text_page_shown;
extern u32 Debug_text_queue_end;
extern s8 Debug_text_queue[]; /* debug text buffer, outside the gp window */
extern u16 Pad_state_port2_now[], Pad_state_port2_edge[]; /* pad state: the `now` halfword (+0x26) of Pad_state_port2 and the halfword at its +0x2A; outside the gp window */
extern s8 Debug_text_repeat_delay, Debug_text_colour_cycle, Debug_text_glyph_colour_index;
extern u8 Debug_text_palette_ticks, Debug_text_palette_phase;
extern u8 Debug_text_cycle_colours[]; /* colours of the cycling palette (5) */
extern u16 Debug_text_cluts[]; /* clut per colour */
typedef struct {
    u8 pad0[0x70];
    u32 ot0; /* 0x70: the first ordering-table entry of the display buffer */
} TextDB;
PS1_LAYOUT(TextDB, 0x74); /* the view's extent (up to the entry used), not the size of the display buffer */

/* the primitive pointer in scratchpad 0x70 (the asm builds its address at each use) */
#define PRIM_PTR (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))

/* Draw the queued 8x8 debug glyphs and rewind the queue. Held pad directions step the debug cursor with
 * auto-repeat. Text control bytes move the pen or toggle the cycling palette. */
void Debug_draw_text(void) {
    u32 held, press;
    u8 *text;
    s32 x, line_x, y, line_colour, colour;
    SPRT_8 *glyph;
    DR_MODE *draw_mode;
    u32 *order_entry;

    if ((D_80098A58[0] & 0x400000) != 0 || Frame_skip_scene_draw[0] != 0) {
        return;
    }
    held = Pad_state_port2_now[0];
    if (held & 1) {
        press = Pad_state_port2_edge[0];
        if (press & 0x10) {
            Debug_text_repeat_delay = 0;
            Debug_text_page_shown++;
        } else if (held & 0x10) {
            if (Debug_text_repeat_delay >= 0x10) {
                Debug_text_page_shown++;
            } else {
                Debug_text_repeat_delay++;
            }
        } else if (press & 0x40) {
            Debug_text_repeat_delay = 0;
            Debug_text_page_shown--;
        } else if (held & 0x40) {
            if (Debug_text_repeat_delay >= 0x10) {
                Debug_text_page_shown--;
            } else {
                Debug_text_repeat_delay++;
            }
        }
        if (Debug_text_page_shown >= 0x1F) {
            Debug_text_page_shown = 0;
        }
        if (Debug_text_page_shown < 0) {
            Debug_text_page_shown = 0x1E;
        }
    }
    if (Debug_text_queue_end == PS1_A(Debug_text_queue)) {
        return;
    }
    /* Removing either signed counter cast changes 53 linked lines (1,104 -> 1,100 B). */
    Debug_text_palette_ticks++;
    if ((s8)Debug_text_palette_ticks == 10) {
        Debug_text_palette_ticks = 0;
        Debug_text_palette_phase++;
        if ((s8)Debug_text_palette_phase == 5) {
            Debug_text_palette_phase = 0;
        }
    }
    text = (u8 *)Debug_text_queue;
    while (text < PS1_P(u8, Debug_text_queue_end)) {
        u32 x_high = *text++;
        x = *text++ | (x_high << 8);
        line_x = x;
        y = *text++;
        line_colour = *text++;
        for (;;) {
            switch (*text) {
            case 0:
                Debug_text_colour_cycle = 0;
                text++;
                goto next_record;
            case 7:
                Debug_text_colour_cycle ^= 1;
                Debug_text_glyph_colour_index = Debug_text_palette_phase;
                break;
            case 8:
                x -= 8;
                break;
            case 9:
                x += 0x20;
                break;
            case 0xA:
                x = line_x;
                /* fall through */
            case 0xB:
                y += 8;
                break;
            case 0xC:
            case 0xD:
                break;
            case 0x20:
                x += 8;
                break;
            default:
                if (Debug_text_colour_cycle == 0) {
                    colour = line_colour;
                } else {
                    colour = Debug_text_cycle_colours[Debug_text_glyph_colour_index];
                    Debug_text_glyph_colour_index++;
                    if (Debug_text_glyph_colour_index == 5) {
                        Debug_text_glyph_colour_index = 0;
                    }
                }
                if (*text >= 0x5F) {
                    *text -= 0x5F;
                    colour += 8;
                } else {
                    *text -= 0x21;
                }
                glyph = PS1_P(SPRT_8, PRIM_PTR);
                PRIM_PTR = PS1_A(glyph + 1);
                setlen(glyph, 3);
                glyph->code = 0x74;
                glyph->r0 = 0x80;
                glyph->g0 = 0x80;
                glyph->b0 = 0x80;
                glyph->x0 = x;
                glyph->y0 = y;
                glyph->u0 = ((*text & 1) << 3) - 0x10;
                glyph->v0 = (*text & 0xFE) << 2;
                order_entry = &PS1_P(TextDB, D_80098934[0])->ot0;
                /* The palette uses the low byte (without the mask: 15 linked lines differ, 1,104 -> 1,100 B). */
                glyph->clut = Debug_text_cluts[colour & 0xFF];
                addPrim(order_entry, glyph);
                x += 8;
                break;
            }
            text++;
        }
    next_record:;
    }
    draw_mode = PS1_P(DR_MODE, PRIM_PTR);
    PRIM_PTR = PS1_A(draw_mode + 1);
    SetDrawMode(draw_mode, 0, 0, 0x1F, NULL);
    order_entry = &PS1_P(TextDB, D_80098934[0])->ot0;
    addPrim(order_entry, draw_mode);
    Debug_text_queue_end = PS1_A(Debug_text_queue);
}

/* Format a value for the debug text writer. Collect digits and an optional
 * sign or prefix in reverse order, then write them with the requested padding.
 * The encoded base and prefix come from the internal formatter's conversion flags. */
extern u8 Debug_digit_chars[]; /* the digit characters */

s32 Debug_text_format_number(u32 flags, u32 value, u32 destination, s32 width) {
    u8 reverse_digits[32];
    u8 *dst = PS1_P(u8, destination);
    s16 digit_count; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s16 pad;
    s16 remaining; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    u32 base;

    if (flags & 0x8000000) {
        if ((s32)value < 0) {
            value = ~value + 1;
        }
    }
    digit_count = 0;
    base = (flags & 0xF) + 1;
    do {
        reverse_digits[digit_count++] = Debug_digit_chars[value % base];
        value = value / base;
    } while (value != 0);
    if (flags & 0xFF0) {
        reverse_digits[digit_count++] = (flags & 0xFF0) >> 4;
        flags |= 0x4000000;
    }
    if (width - digit_count > 0) {
        if ((s32)flags < 0) {
            remaining = digit_count;
            if (digit_count > 0) {
                do {
                    *dst++ = reverse_digits[--digit_count];
                } while (digit_count > 0);
            }
            while (digit_count++ < width - remaining) {
                *dst++ = ' ';
            }
            return width;
        }
        pad = width - digit_count;
        if (flags & 0x40000000) {
            if (flags & 0x4000000) {
                *dst++ = reverse_digits[--digit_count];
            }
            remaining = pad;
            while (remaining-- > 0) {
                *dst++ = '0';
            }
        } else {
            remaining = pad;
            while (remaining-- > 0) {
                *dst++ = ' ';
            }
        }
        if (digit_count > 0) {
            do {
                *dst++ = reverse_digits[--digit_count];
            } while (digit_count > 0);
        }
        return width;
    }
    width = 0;
    if (digit_count > 0) {
        do {
            *dst++ = reverse_digits[--digit_count];
            width++;
        } while (digit_count > 0);
    }
    return width;
}

extern s32 D_80097C3C;

/* Clears D_80097C3C. */
void func_80020A40(void) {
    D_80097C3C = 0;
}

void Map_cell_cull(s32 x, s32 y, s32 tile, SVECTOR *pos);

extern u32 Map_tile_queue_count; /* the point count Map_draw_queued_tiles drains; a scalar addressed by lui in every function of the unit (absolute_externs) */
void Memory_clear_mask_bits(s32 *src, s32 *dst);
void Map_draw_queued_tiles(void);

#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Draws the nonzero tiles in the scratchpad map window for scene mode 1.
 * Loads its GTE translation, resets the Map_tile_queue_count queue count, and culls each cell.
 * Then clears the overlapping bitmap bits and draws the queued tiles. */
void Map_window_draw(void) {
    s32 col, row, first_col, col_end, first_row, row_end;
    SVECTOR pos;

    Map_tile_queue_count = 0;
    gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
    first_row = SP_U8(0x41);
    row_end = SP_U8(0x43);
    first_col = SP_U8(0x40);
    col_end = SP_U8(0x42);
    pos.pad = 0x320;
    for (row = first_row; row < row_end; row++) {
        pos.vz = (row * 0x200) - 0x7F00;
        for (col = first_col; col < col_end; col++) {
            s32 tile;

            pos.vx = (col * 0x200) - 0x7F00;
            tile = *(PS1_P(s16, SP_U32(0x48)) + (col - SP_U8(0x40)) + (row - SP_U8(0x41)) * SP_U16(0x44));
            if (tile != 0) {
                Map_cell_cull(col, row, tile, &pos);
            }
        }
    }
    Memory_clear_mask_bits(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100));
    Map_draw_queued_tiles();
}

#undef SP_U16
#undef SP_U8
#undef SP_U32

/* Byte-identical since m7-fablepass7 (118 differing lines before, docs/hard/hard-m7-mainbig5.md): the sine and cosine variables reused for
 * the window centre and the skip half-width, the term variable for the tile, a table-word store in each branch, and the second yaw read as
 * Camera_view_angles[1]. That last read is the symbol-view device (one halfword through two extern declarations, chosen for the code it gives),
 * promoted by m7-fp7symview1 on the user's ruling FP7-Q1 (b), docs/hard/hard-m7-fablepass7.md. Functest src/pc/functest/Map_draw_tiles.c.
 * The original leaves the stack vector's vy unset. Map_cell_cull writes it on both tile-sign paths before either lwc2 reads the vector. */
extern u32 Map_tile_queue_count; /* the point count Map_draw_queued_tiles drains; a scalar addressed by lui in every function of the unit (absolute_externs) */
extern s32 Camera_follow_position[], Camera_follow_position_z[];
extern u32 D_80097C78[], D_80097C84[]; /* two views of one word table (the second starts three entries in) */
/* The camera angles: Camera_view_angles is the SVECTOR that camera.c's Camera_build_orbit_matrix and Camera_build_eye_matrix fill (vx, vy,
 * vz) and pass to RotMatrixYXZ, here as its halfwords: [0] the pitch, [1] the yaw, the halfword that has its own symbol Camera_view_yaw. */
extern s16 Camera_view_angles[], Camera_view_yaw[];
void Map_scan_columns(s32 x0, s32 x1, s32 y0, s32 y1);
void Map_scan_rows(s32 x0, s32 x1, s32 y0, s32 y1);

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* The tile map's draw step, the sibling of Map_scan_rows (a handwritten function in the original): clears Map_tile_queue_count, loads the GTE
 * translation from the scratchpad words 0x30..0x38, copies the mode-table word for the scratchpad byte 0x74 (the second table while its flag
 * 0x78 bit 2 is set and the byte is below 3) to the halfword 0x76, and from the camera angles Camera_view_yaw (yaw) and Camera_view_angles (pitch) works
 * out the visible window of the map: the centre from the view (+0x28, +0x2C) shifted by the yaw's sine and cosine scaled by the pitch's cosine,
 * a half-width from the same cosine, both clamped to the map's origin and extent bytes +0x40..+0x43 (scratchpad 0x100..0x106 get the skip window
 * from Camera_follow_position / Camera_follow_position_z and the pitch's sine over 352). The per-row steps (0x108, 0x10A) are the ratios of the yaw -/+ 0x100 sines
 * and cosines, and Map_scan_columns (yaw bit 10 of Camera_view_yaw - 0x200 clear) or Map_scan_rows draws the map with them. Then every nonzero tile of
 * the skip window's rows and columns goes to Map_cell_cull with its screen position, the work area STAGE_CLEAR_LOW_FIRST gets its bits
 * cleared (Memory_clear_mask_bits) and Map_draw_queued_tiles runs. */
/* FAKEMATCH(symbol-view): Camera_view_yaw read as Camera_view_angles[1] beside its own symbol (ruling FP7-Q1 2026-12-02) */
void Map_draw_tiles(void) {
    /* NEEDED (the asm keeps each in one register): col is the yaw's sine, then the window centre's column, then the skip window's half-width;
     * row is the yaw's cosine, then the centre's row; term is the pitch scale, the half-width, a skip window base, then the tile. */
    s32 col, row, term, yaw, x, y;
    s32 x_lo, x_hi, z_lo, z_hi, yaw_minus, yaw_plus;
    SVECTOR pos;

    Map_tile_queue_count = 0;
    gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
    if ((SP_U8(0x78) & 4) && SP_U8(0x74) < 3) {
        SP_S16(0x76) = D_80097C84[SP_U8(0x74)];
    } else {
        SP_S16(0x76) = D_80097C78[SP_U8(0x74)];
    }
    col = rsin(Camera_view_yaw[0]);
    row = rcos(Camera_view_yaw[0]);
    if (col == 0x1000) {
        col = 0xFFF;
    } else if (col == -0x1000) {
        col = -0xFFF;
    }
    if (row == 0x1000) {
        row = 0xFFF;
    } else if (row == -0x1000) {
        row = -0xFFF;
    }
    term = ABS(rcos(Camera_view_angles[0])) * 2;
    col = (SP_S16(0x28) + (col * term) / 4096) / 512 + 0x40;
    row = (SP_S16(0x2C) + (row * term) / 4096) / 512 + 0x40;
    term = ABS(rcos(Camera_view_angles[0])) / 256;
    x_lo = col - term;
    if (x_lo < SP_U8(0x40)) {
        x_lo = SP_U8(0x40);
    }
    x_hi = col + term;
    if (SP_U8(0x42) < x_hi) {
        x_hi = SP_U8(0x42);
    }
    z_lo = row - term;
    if (z_lo < SP_U8(0x41)) {
        z_lo = SP_U8(0x41);
    }
    z_hi = row + term;
    if (SP_U8(0x43) < z_hi) {
        z_hi = SP_U8(0x43);
    }
    col = ABS(rsin(Camera_view_angles[0]) / 352);
    term = (Camera_follow_position[0] + 0x100) / 512;
    SP_S16(0x100) = term - col + 0x3D;
    if (SP_S16(0x100) < SP_U8(0x40)) {
        SP_S16(0x100) = SP_U8(0x40);
    }
    SP_S16(0x104) = term + col + 0x43;
    if (SP_U8(0x42) < SP_S16(0x104)) {
        SP_S16(0x104) = SP_U8(0x42);
    }
    term = (Camera_follow_position_z[0] + 0x100) / 512;
    SP_S16(0x102) = term - col + 0x3D;
    if (SP_S16(0x102) < SP_U8(0x41)) {
        SP_S16(0x102) = SP_U8(0x41);
    }
    SP_S16(0x106) = term + col + 0x43;
    if (SP_U8(0x43) < SP_S16(0x106)) {
        SP_S16(0x106) = SP_U8(0x43);
    }
    yaw = Camera_view_yaw[0];
    yaw_minus = (yaw - 0x100) & 0xFFF;
    yaw_plus = (yaw + 0x100) & 0xFFF;
    {
        s32 sin_minus = rsin(yaw_minus) + 1, sin_plus = rsin(yaw_plus) + 1, cos_minus = rcos(yaw_minus) + 1, cos_plus = rcos(yaw_plus) + 1;

        if (!((Camera_view_angles[1] - 0x200) & 0x400)) { /* the yaw again, as the angle record's second halfword: the asm takes this address apart from the one above */
            SP_S16(0x108) = (cos_minus * 0x1000) / -sin_minus;
            SP_S16(0x10A) = (cos_plus * 0x1000) / -sin_plus;
            Map_scan_columns(x_lo, x_hi, z_lo, z_hi);
        } else {
            SP_S16(0x108) = (sin_minus * 0x1000) / -cos_minus;
            SP_S16(0x10A) = (sin_plus * 0x1000) / -cos_plus;
            Map_scan_rows(x_lo, x_hi, z_lo, z_hi);
        }
    }
    x_lo = SP_S16(0x100);
    x_hi = SP_S16(0x104);
    z_lo = SP_S16(0x102);
    z_hi = SP_S16(0x106);
    pos.pad = 0x258;
    for (y = z_lo; y < z_hi; y++) {
        pos.vz = (y * 0x200) - 0x7F00;
        for (x = x_lo; x < x_hi; x++) {
            pos.vx = (x * 0x200) - 0x7F00;
            term = *(PS1_P(s16, SP_U32(0x48)) + (x - SP_U8(0x40)) + (y - SP_U8(0x41)) * SP_U16(0x44));
            if (term != 0) {
                Map_cell_cull(x, y, term, &pos);
            }
        }
    }
    Memory_clear_mask_bits(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100));
    Map_draw_queued_tiles();
}

#undef SP_S16
#undef SP_U16
#undef SP_U8
#undef SP_U32
#undef ABS

extern s16 Camera_view_yaw[]; /* one halfword (outside the gp window) */

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Map_draw_tiles selects this yaw quadrant and supplies the map bounds. Walks columns,
 * clips each row span using the scratchpad slopes and skips the scratchpad window.
 * Sends nonzero tiles and their world points to Map_cell_cull, which fills in each height.
 * MATCHING (m7-lane6big16): the vy store dropped and the tile indexed column first, then row. */
void Map_scan_columns(s32 x0, s32 x1, s32 y0, s32 y1) {
    s32 step_hi, step_lo, dx, view_row, x, y, acc_lo, acc_hi, lo, hi, column_in_skip_window, cell, row;
    SVECTOR world_pos;

    if ((Camera_view_yaw[0] - 0x200) & 0x800) {
        step_lo = SP_S16(0x108);
        step_hi = SP_S16(0x10A);
        dx = (SP_S16(0x28) + 0x100) / 512 - x0 + 0x41;
    } else {
        step_lo = SP_S16(0x10A);
        step_hi = SP_S16(0x108);
        dx = (SP_S16(0x28) + 0x100) / 512 - x0 + 0x3E;
    }
    view_row = (SP_S16(0x2C) + 0x100) / 512;
    world_pos.pad = 0x190;
    x = x0;
    if (x < x1) {
        acc_hi = dx * step_hi;
        acc_lo = dx * step_lo;
        do {
            lo = view_row + acc_lo / 4096 + 0x3D;
            hi = view_row + acc_hi / 4096 + 0x42;
            if (lo < y0) {
                lo = y0;
            } else if (y1 < lo) {
                lo = y1;
            }
            if (hi < y0) {
                hi = y0;
            } else if (y1 < hi) {
                hi = y1;
            }
            column_in_skip_window = 0;
            if (!(x < SP_S16(0x100))) {
                column_in_skip_window = x < SP_S16(0x104);
            }
            y = lo;
            world_pos.vx = ((u32)x << 9) - 0x7F00;
            cell = x - SP_U8(0x40);
            row = (y - SP_U8(0x41)) * SP_U16(0x44);
            if (y < hi) {
                do {
                    if (column_in_skip_window == 0 || y < SP_S16(0x102) || !(y < SP_S16(0x106))) {
                        s32 tile;

                        world_pos.vz = ((u32)y << 9) - 0x7F00;
                        tile = *(PS1_P(s16, SP_U32(0x48)) + cell + row);
                        if (tile != 0) {
                            Map_cell_cull(x, y, tile, &world_pos);
                        }
                    }
                    y++;
                    cell += SP_U16(0x44);
                } while (y < hi);
            }
            x++;
            acc_hi -= step_hi;
            acc_lo -= step_lo;
        } while (x < x1);
    }
}

#undef SP_S16
#undef SP_U16
#undef SP_U8
#undef SP_U32

extern s16 Camera_view_yaw[]; /* one halfword (outside the gp window) */

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Map_draw_tiles selects this yaw quadrant and supplies the map bounds. Walks rows,
 * clips each column span using the scratchpad slopes and skips the scratchpad window.
 * Sends nonzero tiles and their world points to Map_cell_cull, which fills in each height.
 * MATCHING (m7-farmperm3, a farm permuter hit): the tile's x position is computed from x in each iteration (a running sum stepped by 0x200 left the column loop 5 lines off). */
void Map_scan_rows(s32 x0, s32 x1, s32 y0, s32 y1) {
    s32 y, x, column_offset;
    s32 step_lo, step_hi, acc_lo, acc_hi, view_column, row_distance;
    s32 row_in_skip_window;
    s32 row, tile;
    SVECTOR world_pos;

    if ((((s32)Camera_view_yaw[0] - 0x200) & 0x800) != 0) {
        step_lo = SP_S16(0x108);
        step_hi = SP_S16(0x10A);
        row_distance = (SP_S16(0x2C) + 0x100) / 512 - y0 + 0x3E;
    } else {
        step_lo = SP_S16(0x10A);
        step_hi = SP_S16(0x108);
        row_distance = (SP_S16(0x2C) + 0x100) / 512 - y0 + 0x41;
    }
    view_column = (SP_S16(0x28) + 0x100) / 512;
    world_pos.pad = 0x190;
    y = y0;
    if (y < y1) {
        acc_hi = row_distance * step_hi;
        acc_lo = row_distance * step_lo;
        do {
            s32 lo = view_column + acc_lo / 4096 + 0x3D;
            s32 hi = view_column + acc_hi / 4096 + 0x42;

            if (lo < x0) {
                lo = x0;
            } else if (x1 < lo) {
                lo = x1;
            }
            if (hi < x0) {
                hi = x0;
            } else if (x1 < hi) {
                hi = x1;
            }
            row_in_skip_window = 0;
            if (!(y < SP_S16(0x102))) {
                row_in_skip_window = y < SP_S16(0x106);
            }
            x = lo;
            world_pos.vz = ((u32)y << 9) - 0x7F00;
            column_offset = x - SP_U8(0x40);
            row = (y - SP_U8(0x41)) * SP_U16(0x44);
            if (x < hi) {
                do {
                    if (row_in_skip_window == 0 || x < SP_S16(0x100) || x >= SP_S16(0x104)) {
                        world_pos.vx = ((u32)x << 9) - 0x7F00;
                        tile = *(PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48))) + column_offset + row);
                        if (tile != 0) {
                            Map_cell_cull(x, y, tile, &world_pos);
                        }
                    }
                    x++;
                    column_offset++;
                } while (x < hi);
            }
            y++;
            acc_hi -= step_hi;
            acc_lo -= step_lo;
        } while (y < y1);
    }
}

#undef SP_S16
#undef SP_U16
#undef SP_U8

extern u32 Map_tile_queue_count, Map_tile_queue[]; /* the queue of packed points Map_draw_queued_tiles drains */
extern u8 Fog_depth_factors[];
void Tile_draw_by_depth(s32 x, s32 y, s32 tile);
void Tile_draw(u8 *src, SVECTOR *pos, u32 flags);

/* Marks or draws the grid cell (x, y) of tile `tile` at the world point pos, which has its height written first (a positive tile: the halfword
 * +2 of its 12-byte record at the table whose address is in scratchpad 0x4C; else minus half its bits 8..12). The point is rotated with the GTE;
 * its depth over 4 (clamped at 0), times 106 / 64, plus the halfword pad of pos is the reach: a point whose rotated x is outside +-reach is dropped, as is one
 * deeper than the halfword at scratchpad 0x76. A negative tile goes to Tile_draw_by_depth; a positive one sets its bit (0x80000000 >> (tile & 0x1F)) in the
 * word (tile >> 5) of the bitmap at STAGE_CLEAR_LOW_FIRST, or of the one 0x100 bytes on when the depth is under the halfword at scratchpad 4.
 * Called for every nonzero map tile by the map walk Map_draw_tiles and its two quadrant loops Map_scan_columns / Map_scan_rows; Map_draw_tiles then
 * clears from the first bitmap the bits the second has (Memory_clear_mask_bits). What the two bitmaps select in the drawer is not established. */
void Map_cell_cull(s32 x, s32 y, s32 tile, SVECTOR *pos) {
    s32 mac[3];
    s32 reach; /* the depth over 4 first, then the reach */

    if (tile > 0) {
        pos->vy = *(u16 *)(PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile * 0xC + 2);
    } else {
        pos->vy = -((u32)(tile & 0x1F00) >> 1);
    }
    gte_lwc2(0, pos, 0);
    gte_lwc2(1, pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    reach = mac[2] >> 2;
    if (reach < (s32) * (u16 *)MEMMAP_PTR(SCRATCHPAD(0x76))) {
        if (reach < 0) {
            reach = 0;
        }
        reach = (((reach * 8 - reach) * 15 + reach) >> 6) + pos->pad;
        if (mac[0] >= -reach && reach >= mac[0]) {
            if (tile < 0) {
                Tile_draw_by_depth(x, y, tile & 0xFFFF);
                return;
            }
            if (mac[2] >= (s32) * (u16 *)MEMMAP_PTR(SCRATCHPAD(4))) {
                ((u32 *)MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST))[tile >> 5] |= (1u << 31) >> (tile & 0x1F);
            } else {
                ((u32 *)MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100))[tile >> 5] |= (1u << 31) >> (tile & 0x1F);
            }
        }
    }
}

/* Byte-identical since m7-fp8form1 (docs/hard/hard-m7-fp8form1.md; 14 lines, score 525 before it), promoted in m7-fp8promo1 on the user's answers
 * FP8F-Q1 (a), FP8F-Q2 and FP8F-Q3 of 2026-12-04. The forms it needs: the queue count a scalar addressed absolutely (its load and its store each
 * form their own address; config/compilers.yaml, absolute_externs); the vector's pad left unwritten, as the original leaves it (PS1_RESIDUE; zero on
 * the host); the node table as the HD2 chunk's 8-byte records read at the chunk's fixed address (the assembler step gives the original's
 * `addu $at, index, $at` only for a numeric address); the bit-7 test of the tile's low byte written as the shift the original does on its copy of
 * the tile (`sll v0, t0, 24; bgez`, no `sra`: `(s8)t < 0` tests the parameter's register, a2, and is 1 line off). */
/* A tile at the grid cell (x, y) with height tile bits 8..12 (a negative tile): its point is rotated, and by depth it is queued (under 0x401: the
 * packed word x << 24 | y << 16 | tile into Map_tile_queue, up to 0x80 of them, for Map_draw_queued_tiles), or drawn now with Tile_draw on the
 * record at the pointer +0x18 (0x401..0xAF0, the tile unmasked), +0x1C (0xAF1..0x1C20) or +0x20 (beyond), of the record table (bit 7 of the tile
 * selects the node of the HD2 chunk's record (tile >> 2) & 0x1F, else the STG chunk), with the fog word at scratchpad 0x138 from the byte table Fog_depth_factors
 * and the translation of scratchpad 0x1C set (0x30 put back after). */
/* FAKEMATCH(ps1-split, edited body): the vector's pad halfword is never written, as in the original (PS1_RESIDUE: R2, user 2026-11-19; FP8-Q2 (a), user 2026-12-02); the bit-7 test is the original's shift on its copy of the tile (FP8F-Q2, user 2026-12-04). Functest src/pc/functest/Tile_draw_by_depth.c. */
void Tile_draw_by_depth(s32 x, s32 y, s32 tile) {
    SVECTOR v;
    s32 mac[3];
    StgNode *node;
    u32 p;
    s32 depth;
    u32 *fog;
    u16 t = tile; /* the tile's low halfword */

    v.vx = (x * 0x200) - 0x7F00;
    v.vz = (y * 0x200) - 0x7F00;
    v.vy = -((u32)(tile & 0x1F00) >> 1);
    PS1_RESIDUE(v.pad); /* the original never writes the pad halfword, which the second LWC2 loads with vz (stack residue on the PS1, zero on the host) */
    gte_lwc2(0, &v, 0);
    gte_lwc2(1, &v, 4);
    fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
    gte_mvmva(1, 0, 0, 0, 0);
    if ((s32)((u32)t << 24) < 0) { /* bit 7 of the tile, as the sign of its low byte */
        node = PS1_P(StgNode, ((HedRecord *)MEMMAP_PTR(STAGE_HD2))[(tile >> 2) & 0x1F].node); /* the HD2 chunk at its fixed address, as the STG chunk below */
    } else {
        node = MEMMAP_PTR(STAGE_STG);
    }
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    depth = mac[2];
    PC_HOOK(draw_tile, ((u32)x << 8) | (u32)y, depth);
    if (depth >= 0x1C21) {
        p = node->sub[2];
        t &= 0x7FFF;
    } else if (depth >= 0xAF1) {
        p = node->sub[1];
        t &= 0x7FFF;
    } else {
        if (depth < 0x401) { /* near: queued for Map_draw_queued_tiles */
            u32 n = Map_tile_queue_count;

            if (n < 0x80) {
                Map_tile_queue[n] = ((u32)x << 24) | ((u32)y << 16) | t;
                Map_tile_queue_count = n + 1;
            }
            return;
        }
        p = node->sub[0];
    }
    fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
    gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
    Tile_draw(PS1_P(u8, p) + 8, &v, t);
    gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
}

/* Draws the faces of the tile at src (the layout: include/tiledraw.h) at pos into the write pointer's packets (scratchpad 0x70) and the ordering table
 * (0x3C). flags: bit 0 turns the tile by 90 degrees and bit 1 by 180, bits 2..6 pick the TileCell row, bit 7 takes the tile's own UVs and CLUT, bit 15 the
 * tile's UVs with that row's cells. Culled faces are skipped. */
/* FAKEMATCH(ps1-split, edited body): the tile's words behind the callers' byte pointer (PS1_GET_BYTE_QUAD_WORD), the scratchpad words (PS1_GET_SCRATCH_WORD, PS1_SET_SCRATCH_WORD) and two locals left unset on a path (PS1_RESIDUE): user 2026-11-19 R1/R2, 2026-12-02 FP6-Q1 (a); functest src/pc/functest/Tile_faces.c. */
void Tile_draw(u8 *src, SVECTOR *pos, u32 flags) {
    extern TileCell Tile_cell_table[];
    TileWork *work = (TileWork *)MEMMAP_PTR(SCRATCHPAD(0x130));
    s32 nclip;
    s32 z0, z1, z2, z3; /* a face's corner words, then its depths, then (z2, z3) its UV words */
    u32 word; /* the second corner word, then the cell of the face's UVs */
    u32 tile_cell;
    /* PS1-layout: the tile's words at src +0 (the UV list) and +4 (the face list) */
    u32 len = PS1_GET_BYTE_QUAD_WORD(src[0], src[1], src[2], src[3]);  /* the UV list word, then the packet's length tag */
    u32 mask = PS1_GET_BYTE_QUAD_WORD(src[4], src[5], src[6], src[7]); /* the face list word, then the link address mask */
    u32 n = mask >> 24;
    /* PS1-layout: the face list as words, four a face (TileFace); the cursor stands on a face's corner words, as the original's does */
    u32 *corner = PS1_KUSEG_P(u32, mask & PSX_TAG_ADDR_MASK) + TILE_FACE_CORNER_WORD;
    TileUv *uv = PS1_KUSEG_P(TileUv, len & PSX_TAG_ADDR_MASK);
    s32 shift = (len >> 28) + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
    s32 x, y, z;
    u32 face_flags;
    TilePacket *p;
    u32 head;

    PS1_RESIDUE(head);
    PS1_RESIDUE(tile_cell); /* unset, and not read, when the tile has its own UVs */
    if (flags << 24 > 0x7FFFFFFF) {
        work->attr = PS1_GET_BYTE_QUAD_WORD(src[-4], src[-3], src[-2], src[-1]);
    } else {
        tile_cell = Tile_cell_table[flags >> 2 & 0x1F].attr;
        work->uv[0] = Tile_cell_table[flags >> 2 & 0x1F].cells;
        work->attr = (tile_cell & 0xFFFF0000) | 0x1D;
        tile_cell &= 0xFF;
    }
    mask = PSX_TAG_ADDR_MASK;
    work->clut = work->attr & 0xFFFF0000; /* the asm reads attr again for each half (one local: 1740 -> 1736 B) */
    work->page = work->attr << 16;
    x = PS1_SLLV((u32)pos->vx, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    y = PS1_SLLV((u32)pos->vy, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    z = PS1_SLLV((u32)pos->vz, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    while (n != 0) {
        z1 = corner[0];
        work->corner[0].vy = y;
        word = corner[1];
        z2 = word;
        n--;
        work->corner[1].vy = y;
        work->corner[2].vy = y;
        z3 = corner[2];
        if (flags & 1) {
            work->corner[0].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 0), shift);
            work->corner[0].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 2), shift);
            work->corner[1].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 3), shift);
            work->corner[1].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 1), shift);
            work->corner[2].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(word, 2), shift);
            work->corner[2].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 0), shift);
            work->corner[3].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 1), shift);
            work->corner[3].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 3), shift);
        } else {
            work->corner[0].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 0), shift);
            work->corner[0].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 2), shift);
            work->corner[1].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 3), shift);
            work->corner[1].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 1), shift);
            work->corner[2].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 2), shift);
            work->corner[2].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 0), shift);
            work->corner[3].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 1), shift);
            work->corner[3].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 3), shift);
        }
        if (flags & 2) {
            work->corner[0].vx = x - work->corner[0].vx;
            work->corner[0].vz = z - work->corner[0].vz;
            work->corner[1].vx = x - work->corner[1].vx;
            work->corner[1].vz = z - work->corner[1].vz;
            work->corner[2].vx = x - work->corner[2].vx;
            work->corner[2].vz = z - work->corner[2].vz;
        } else {
            work->corner[0].vx += x;
            work->corner[0].vz += z;
            work->corner[1].vx += x;
            work->corner[1].vz += z;
            work->corner[2].vx += x;
            work->corner[2].vz += z;
        }
        gte_ldv3(work->corner);
        work->corner[3].vy = y;
        gte_ld_wait();
        PC_HOOK(interp_tile, src, corner, pos, flags, shift, 0, __LINE__);
        gte_rtpt();
        if (flags & 2) {
            work->corner[3].vx = x - work->corner[3].vx;
            work->corner[3].vz = z - work->corner[3].vz;
        } else {
            work->corner[3].vx += x;
            work->corner[3].vz += z;
        }
        gte_ld_wait();
        gte_nclip();
        face_flags = corner[TILE_FACE_FLAGS_WORD - TILE_FACE_CORNER_WORD];
        gte_swc2(24, &nclip, 0);
        if (nclip <= 0) {
            if (!TILE_FACE_TWO_SIDED(face_flags)) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (flags & 0x80) ? uv->first : 0, (flags & 0x80) ? uv->last : 0);
                goto culled;
            }
            nclip = -nclip;
        }
        p = PS1_P(TilePacket, PS1_GET_SCRATCH_WORD(0x70));
        gte_swc2_sxy3_at(p, 8, 0x10, 0x18);
        if (TILE_FACE_TRI(face_flags)) {
            work->colour = (face_flags & 0x3FFFFFF) | 0x24000000;
            gte_swc2_sz3(&z0, &z1, &z2);
            z3 = z2;
        } else {
            gte_ldv0(&work->corner[3]);
            gte_ld_wait();
            PC_HOOK(interp_tile, src, corner, pos, flags, shift, 3, __LINE__);
            gte_rtps();
            work->colour = (face_flags & 0x3FFFFFF) | 0x2C000000;
            gte_swc2(14, &p->xy3, 0);
            gte_swc2_sz4(&z0, &z1, &z2, &z3);
        }
        gte_lwc2(6, &work->colour, 0);
        if (TILE_FACE_CHAINED(face_flags)) {
            work->slot = head;
        } else {
            s32 far;

            if (z0 < z1) {
                far = z1;
            } else {
                far = z0;
            }
            if (z2 < z3) {
                z0 = z3;
            } else {
                z0 = z2;
            }
            if (z0 < far) {
                z0 = far;
            }
            if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && y >= 0) {
                work->slot = PS1_GET_SCRATCH_WORD(0x3C) + 0x1F40;
            } else {
                work->slot = PS1_A(PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + (z0 >> 3));
            }
        }
        gte_dpcs();
        if (!(flags << 24 > 0x7FFFFFFF)) {
            if (flags << 16 > 0x7FFFFFFF) {
                /* the asm reads the UV words in each arm (one local: 1740 -> 1736 B) */
                z2 = uv->first;
                z3 = uv->last;
                if (n >= 4) {
                    word = *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x187)) - n);
                    goto have_cell;
                }
            } else {
                z2 = 0x1F0000;
                z3 = 0x1F1F1F00;
            }
            word = tile_cell;
        have_cell: /* the last faces of the tile take their own cells */
            word = ((word & 7) << 5) | ((word >> 3) << 13) | ((word & 7) << 21) | ((word >> 3) << 29);
            z2 += word;
            z3 += word;
        } else {
            z2 = uv->first;
            work->uv[0] = z2;
            z3 = uv->last;
            work->uv[1] = z3;
        }
        p->uv0 = (z2 & 0xFFFF) | work->clut | work->fog;
        p->uv1 = ((u32)z2 >> 16) | work->page;
        p->uv2 = z3 & 0xFFFF; /* the mask is in the asm (without it 1740 -> 1736 B) */
        if (!TILE_FACE_TRI(face_flags)) {
            p->uv3 = (u32)z3 >> 16;
            len = 9u << PSX_TAG_LEN_SHIFT;
        } else {
            len = 7u << PSX_TAG_LEN_SHIFT;
        }
        if (TILE_FACE_CHAINED(face_flags)) {
            p->tag = len | PS1_P_LOW(TilePacket, head)->tag;
            PS1_P_LOW(TilePacket, head)->tag = (PS1_A(p) & mask) | len;
        } else {
            u32 *slot = PS1_P(u32, work->slot);

            p->tag = len | *slot;
            *slot = PS1_A(p) & mask;
        }
        if (!TILE_FACE_CHAINED(face_flags)) {
            head = PS1_A(p);
        }
        gte_swc2(22, &p->rgb0, 0);
        corner += TILE_FACE_WORDS;
        uv++;
        PS1_SET_SCRATCH_WORD(0x70, PS1_GET_SCRATCH_WORD(0x70) + sizeof(TilePacket));
        continue;
    culled:
        if (!TILE_FACE_CHAINED(face_flags)) {
            head = 0;
        }
        corner += TILE_FACE_WORDS;
        uv++;
    }
}

/* Byte-identical since m7-fp8promo1 (FP8F-Q3, user 2026-12-04: the vector's pad left unwritten, as in Tile_draw_by_depth; 9 lines, score 240 with
 * the pad store, of which that store was the one instruction). The other forms are m7-fp8form1's (docs/hard/hard-m7-fp8form1.md): the node table as
 * the HD2 chunk's 8-byte records at the chunk's fixed address, which gives the original's `addu $at, idx, $at`, and the vector loaded by gte_ldv0, one
 * statement (with two gte_lwc2 statements cc1 keeps the vector's address in a saved register across the loop, 388 B). */
extern u32 Map_tile_queue_count, Map_tile_queue[];
extern u8 Fog_depth_factors[];
void Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags);

/* For each of the Map_tile_queue_count packed words w of Map_tile_queue (x = bits 31..24, z = bits 23..16, y = bits 12..8, i.e. a point in the
 * stage's grid): rotates the point with the GTE matrix and its translation, picks a record (the node of the HD2 chunk's record (w >> 2) & 0x1F when bit 7 is set, else the
 * STG chunk), takes the pointer at its +0x18 and calls Tile_draw_subdivided on the record behind it (+8) and the point, with the
 * translation of scratchpad 0x1C set and the depth-scaled word at scratchpad 0x138 stored (the byte table Fog_depth_factors by depth / 0x200). The translation
 * of scratchpad 0x30 is put back after each call. */
/* FAKEMATCH(ps1-split, edited body): the vector's pad halfword is never written, as in the original (PS1_RESIDUE: R2, user 2026-11-19; FP8F-Q3, user 2026-12-04). Functest src/pc/functest/Map_draw_queued_tiles.c. */
void Map_draw_queued_tiles(void) {
    u32 n = Map_tile_queue_count;
    u32 i;
    u32 *fog = MEMMAP_PTR(SCRATCHPAD(0x130));
    u32 *queue = Map_tile_queue;

    for (i = 0; i < n; i++) {
        u32 w = queue[i];
        SVECTOR v;
        s32 out[3];
        StgNode *node;
        u32 p;
        s32 z;
        u32 tile;

        v.vx = ((w >> 24) << 9) - 0x7F00;
        v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
        v.vy = -((u32)(w & 0x1F00) >> 1);
        tile = w & 0xFFFF;
        PS1_RESIDUE(v.pad); /* the original never writes the pad halfword, which the second LWC2 loads with vz (stack residue on the PS1, zero on the host) */
        gte_ldv0(&v);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        if ((s8)tile < 0) {
            node = PS1_P(StgNode, ((HedRecord *)MEMMAP_PTR(STAGE_HD2))[(w >> 2) & 0x1F].node);
        } else {
            node = MEMMAP_PTR(STAGE_STG);
        }
        p = node->sub[0];
        gte_swc2_mac(out);
        z = out[2];
        fog[2] = (u32)Fog_depth_factors[(z / 0x200) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
        gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
        PC_HOOK(draw_tile, w >> 16, z);
        Tile_draw_subdivided(PS1_P(u8, p) + 8, &v, tile);
        gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
    }
}

/* Tile_draw for a tile near the camera: a face of a tile with its own UVs (flags bit 7) goes to Tile_split_quad, which reads it from the scratchpad, links its
 * packets and returns the one that heads the chain. A culled one-sided quad ends the whole list. */
/* FAKEMATCH(ps1-split, edited body): the tile's words behind the callers' byte pointer (PS1_GET_BYTE_QUAD_WORD), the scratchpad words (PS1_GET_SCRATCH_WORD, PS1_SET_SCRATCH_WORD) and two locals left unset on a path (PS1_RESIDUE): user 2026-11-19 R1/R2, 2026-12-02 FP6-Q1 (a); functest src/pc/functest/Tile_faces.c. */
void Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags) {
    extern TileCell Tile_cell_table[];
    TileWork *work = (TileWork *)MEMMAP_PTR(SCRATCHPAD(0x130));
    s32 nclip;
    s32 z0, z1, z2, z3; /* a face's corner words, then its depths, then (z2, z3) its UV words */
    u32 word; /* the second corner word, then the cell of the face's UVs */
    u32 tile_cell;
    /* PS1-layout: the tile's words at src +0 (the UV list) and +4 (the face list) */
    u32 len = PS1_GET_BYTE_QUAD_WORD(src[0], src[1], src[2], src[3]);  /* the UV list word, then the packet's length tag */
    u32 mask = PS1_GET_BYTE_QUAD_WORD(src[4], src[5], src[6], src[7]); /* the face list word, then the link address mask */
    u32 n = mask >> 24;
    /* PS1-layout: the face list as words, four a face (TileFace); the cursor stands on a face's corner words, as the original's does */
    u32 *corner = PS1_KUSEG_P(u32, mask & PSX_TAG_ADDR_MASK) + TILE_FACE_CORNER_WORD;
    TileUv *uv = PS1_KUSEG_P(TileUv, len & PSX_TAG_ADDR_MASK);
    s32 shift = (len >> 28) + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
    s32 x, y, z;
    u32 face_flags;
    TilePacket *p;
    u32 head;

    PS1_RESIDUE(head);
    PS1_RESIDUE(tile_cell); /* unset, and not read, when the tile has its own UVs */
    if (flags << 24 > 0x7FFFFFFF) {
        work->attr = PS1_GET_BYTE_QUAD_WORD(src[-4], src[-3], src[-2], src[-1]);
    } else {
        tile_cell = Tile_cell_table[flags >> 2 & 0x1F].attr;
        work->uv[0] = Tile_cell_table[flags >> 2 & 0x1F].cells;
        work->attr = (tile_cell & 0xFFFF0000) | 0x1D;
        tile_cell &= 0xFF;
    }
    mask = PSX_TAG_ADDR_MASK;
    work->clut = work->attr & 0xFFFF0000; /* the asm reads attr again for each half (one local: 1848 -> 1844 B) */
    work->page = work->attr << 16;
    x = PS1_SLLV((u32)pos->vx, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    y = PS1_SLLV((u32)pos->vy, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    z = PS1_SLLV((u32)pos->vz, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    while (n != 0) {
        z1 = corner[0];
        work->corner[0].vy = y;
        word = corner[1];
        z2 = word;
        n--;
        work->corner[1].vy = y;
        work->corner[2].vy = y;
        z3 = corner[2];
        if (flags & 1) {
            work->corner[0].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 0), shift);
            work->corner[0].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 2), shift);
            work->corner[1].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 3), shift);
            work->corner[1].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 1), shift);
            work->corner[2].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(word, 2), shift);
            work->corner[2].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 0), shift);
            work->corner[3].vz = -PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 1), shift);
            work->corner[3].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 3), shift);
        } else {
            work->corner[0].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 0), shift);
            work->corner[0].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 2), shift);
            work->corner[1].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z1, 3), shift);
            work->corner[1].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 1), shift);
            work->corner[2].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(word, 2), shift);
            work->corner[2].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 0), shift);
            work->corner[3].vx = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 1), shift);
            work->corner[3].vz = PS1_SLLV((u32)TILE_CORNER_BYTE(z3, 3), shift);
        }
        if (flags & 2) {
            work->corner[0].vx = x - work->corner[0].vx;
            work->corner[0].vz = z - work->corner[0].vz;
            work->corner[1].vx = x - work->corner[1].vx;
            work->corner[1].vz = z - work->corner[1].vz;
            work->corner[2].vx = x - work->corner[2].vx;
            work->corner[2].vz = z - work->corner[2].vz;
        } else {
            work->corner[0].vx += x;
            work->corner[0].vz += z;
            work->corner[1].vx += x;
            work->corner[1].vz += z;
            work->corner[2].vx += x;
            work->corner[2].vz += z;
        }
        gte_ldv3(work->corner);
        work->corner[3].vy = y;
        gte_ld_wait();
        PC_HOOK(interp_tile, src, corner, pos, flags, shift, 0, __LINE__);
        gte_rtpt();
        if (flags & 2) {
            work->corner[3].vx = x - work->corner[3].vx;
            work->corner[3].vz = z - work->corner[3].vz;
        } else {
            work->corner[3].vx += x;
            work->corner[3].vz += z;
        }
        gte_ld_wait();
        gte_nclip();
        face_flags = corner[TILE_FACE_FLAGS_WORD - TILE_FACE_CORNER_WORD];
        gte_swc2(24, &nclip, 0);
        if (nclip <= 0) {
            if (!TILE_FACE_TWO_SIDED(face_flags)) {
                if (TILE_FACE_TRI(face_flags)) {
                    PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (flags & 0x80) ? uv->first : 0, (flags & 0x80) ? uv->last : 0);
                    goto culled;
                }
                PC_HOOK(draw_reject, PC_DRAW_LIST_CULL, (s32)n, 0, 0);
                return; /* a culled one-sided quad ends the whole list */
            }
            nclip = -nclip;
        }
        p = PS1_P(TilePacket, PS1_GET_SCRATCH_WORD(0x70));
        gte_swc2_sxy3_at(p, 8, 0x10, 0x18);
        gte_swc2_sxy3_at(work->screen, 0, 4, 8);
        if (TILE_FACE_TRI(face_flags)) {
            work->colour = (face_flags & 0x3FFFFFF) | 0x24000000;
            gte_swc2_sz3(&z0, &z1, &z2);
            z3 = z2;
        } else {
            gte_ldv0(&work->corner[3]);
            gte_ld_wait();
            PC_HOOK(interp_tile, src, corner, pos, flags, shift, 3, __LINE__);
            gte_rtps();
            work->colour = (face_flags & 0x3FFFFFF) | 0x2C000000;
            gte_swc2(14, &p->xy3, 0);
            gte_swc2(14, &work->screen[3], 0);
            gte_swc2_sz4(&z0, &z1, &z2, &z3);
        }
        gte_lwc2(6, &work->colour, 0);
        if (TILE_FACE_CHAINED(face_flags)) {
            work->slot = head;
        } else {
            s32 far;

            if (z0 < z1) {
                far = z1;
            } else {
                far = z0;
            }
            if (z2 < z3) {
                z0 = z3;
            } else {
                z0 = z2;
            }
            if (z0 < far) {
                z0 = far;
            }
            if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && y >= 0) {
                work->slot = PS1_GET_SCRATCH_WORD(0x3C) + 0x1F40;
            } else {
                work->slot = PS1_A(PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + (z0 >> 3));
            }
        }
        gte_dpcs();
        if (!(flags << 24 > 0x7FFFFFFF)) {
            if (flags << 16 > 0x7FFFFFFF) {
                /* the asm reads the UV words in each arm (one local: 1848 -> 1844 B) */
                z2 = uv->first;
                z3 = uv->last;
                if (n >= 4) {
                    word = *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x187)) - n);
                    goto have_cell;
                }
            } else {
                z2 = 0x1F0000;
                z3 = 0x1F1F1F00;
            }
            word = tile_cell;
        have_cell: /* the last faces of the tile take their own cells */
            word = ((word & 7) << 5) | ((word >> 3) << 13) | ((word & 7) << 21) | ((word >> 3) << 29);
            z2 += word;
            z3 += word;
        } else {
            z2 = uv->first;
            work->uv[0] = z2;
            z3 = uv->last;
            work->uv[1] = z3;
            p = PS1_P(TilePacket, Tile_split_quad());
            if (!TILE_FACE_CHAINED(face_flags)) {
                head = PS1_A(p);
            }
            corner += TILE_FACE_WORDS;
            uv++;
            continue;
        }
        p->uv0 = (z2 & 0xFFFF) | work->clut | work->fog;
        p->uv1 = ((u32)z2 >> 16) | work->page;
        p->uv2 = z3 & 0xFFFF; /* the mask is in the asm (without it 1848 -> 1844 B) */
        if (!TILE_FACE_TRI(face_flags)) {
            p->uv3 = (u32)z3 >> 16;
            len = 9u << PSX_TAG_LEN_SHIFT;
        } else {
            len = 7u << PSX_TAG_LEN_SHIFT;
        }
        if (TILE_FACE_CHAINED(face_flags)) {
            p->tag = len | PS1_P_LOW(TilePacket, head)->tag;
            PS1_P_LOW(TilePacket, head)->tag = (PS1_A(p) & mask) | len;
        } else {
            u32 *slot = PS1_P(u32, work->slot);

            p->tag = len | *slot;
            *slot = PS1_A(p) & mask;
        }
        if (!TILE_FACE_CHAINED(face_flags)) {
            head = PS1_A(p);
        }
        gte_swc2(22, &p->rgb0, 0);
        PS1_SET_SCRATCH_WORD(0x70, PS1_GET_SCRATCH_WORD(0x70) + sizeof(TilePacket));
        goto next;
    culled:
        if (!TILE_FACE_CHAINED(face_flags)) {
            head = 0;
        }
    next:
        corner += TILE_FACE_WORDS;
        uv++;
    }
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before, 284 differing lines): the statements of Model_split_quad (this file) at the tile draw's scratchpad offsets,
 * which the two functions' asm shows instruction for instruction. Equivalence test kept: src/pc/functest/Tile_split_quad.c (literal rows, the asm as a
 * model, random scenes, controls). */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* The scratchpad block from 0x130 as Tile_split_quad sees it through one base register (TileWork, include/tiledraw.h, is the same block as the face loops see
 * it): the colour words, the nine screen words and texture halves of the grid (the four corners' first, then the midpoints M01, M02, the centre, M13, M23)
 * and the index lists. The layout is SplitWork's (Model_split_quad, this file) at the tile draw's offsets. */
typedef struct {
    u8 pad0[8];
    u32 fog;       /* 0x138 */
    u32 pad0C;
    u32 code3;     /* 0x140: the colour word with the quad bit cleared (POLY_FT3) */
    u32 code;      /* 0x144: the colour word (POLY_FT4) */
    u8 pad18[8];
    u32 sxy[10];   /* 0x150: the grid's screen words (nine used) */
    u32 slot;      /* 0x178: the address of the word the split links behind (an ordering-table slot, or the chain's head primitive) */
    u32 pad4C;
    u16 uv[9];     /* 0x180: the grid's texture halves */
    u8 pad62[0x2E];
    u32 clut;      /* 0x1C0 */
    u32 tpage;     /* 0x1C4 */
    u8 pad98[8];
    u8 list[0x1C]; /* 0x1D0: the grid's index lists, four quads (4 entries each), then four triangles (3 each) */
} TileSplitWork;
PS1_LAYOUT(TileSplitWork, 0xBC);

/* Tile_split_quad (m7-fnname1; proposed earlier as `Tile_grid_draw`): the tile twin of Model_split_quad.
 * The subdividing tile draw's second half (called by Tile_draw_subdivided's face loop for a face with flags bit 7, after Tile_faces has put the face in scratchpad): splits the
 * quad (corners at 0x1A0, 8 bytes each, uv bytes at 0x180) into a 3 x 3 grid. The five new points are the midpoints M01, M02, M13, M23 and the centre C (halved sums
 * of the corners' halfwords, the uv bytes the same: C.u from M01 and M23 but C.v from M02 and M13, as the original does); two RTPTs project them (the screen words go to
 * 0x160 M01, 0x164 M02, 0x168 C, 0x16C M13, 0x170 M23, next to the corners' at 0x150..0x15C; the uv bytes to 0x188..0x191). Then four POLY_FT4 (0x28 bytes, the quads
 * of the index list at 0x1D0, four indices a quad into the nine points, colour word 0x144) and up to four POLY_FT3 (0x20 bytes, the triangle list at 0x1E0, three indices
 * each, colour word 0x140 = 0x144 without bit 27, drawn only when NCLIP says front) come off the write pointer at 0x70, the clut and tpage words from 0x1C0 / 0x1C4 / 0x138.
 * The primitives are chained one to the next; the chain's last (a triangle, else the fourth quad) takes the old link of the word at the address in 0x178 (a slot or the
 * head primitive Tile_faces chains behind), and that word then links the first quad. Returns the fourth quad's address (which heads a chained face). */
u32 Tile_split_quad(void) {
    TileSplitWork *work = SPAD(0x130);
    /* VZ0..VZ2 take only the low half of each Z word, leaving halfwords 3, 7 and 11 unused. */
    s16 vectors[12];
    s32 clip_area;
    s32 corner_ax, corner_ay, corner_az, corner_bx, corner_by, corner_bz, corner_cx, corner_cy, corner_cz, corner_dx, corner_dy, corner_dz;
    s32 left_x, left_y, left_z, right_x, right_y, right_z;
    u32 clut_fog, prim_address, last_quad, last_prim;
    u8 *indices;
    s32 list_offset;
    u32 corner0, index0, index1, index2;
    u32 *prim;
    u8 *uv;

    *(u32 *)SPAD(0x140) = *(u32 *)SPAD(0x144) & 0xF7FFFFFF;
    corner_ax = *(s16 *)SPAD(0x1A0);
    corner_ay = *(s16 *)SPAD(0x1A2);
    corner_az = *(s16 *)SPAD(0x1A4);
    corner_bx = *(s16 *)SPAD(0x1A8);
    corner_by = *(s16 *)SPAD(0x1AA);
    corner_bz = *(s16 *)SPAD(0x1AC);
    corner_cx = *(s16 *)SPAD(0x1B0);
    corner_cy = *(s16 *)SPAD(0x1B2);
    corner_cz = *(s16 *)SPAD(0x1B4);
    corner_dx = *(s16 *)SPAD(0x1B8);
    corner_dy = *(s16 *)SPAD(0x1BA);
    corner_dz = *(s16 *)SPAD(0x1BC);
    vectors[0] = (corner_ax + corner_bx) >> 1;
    vectors[1] = (corner_ay + corner_by) >> 1;
    vectors[2] = (corner_az + corner_bz) >> 1;
    left_x = (corner_ax + corner_cx) >> 1;
    left_y = (corner_ay + corner_cy) >> 1;
    left_z = (corner_az + corner_cz) >> 1;
    right_x = (corner_dx + corner_bx) >> 1;
    right_y = (corner_dy + corner_by) >> 1;
    right_z = (corner_dz + corner_bz) >> 1;
    vectors[4] = left_x;
    vectors[5] = left_y;
    vectors[6] = left_z;
    vectors[8] = right_x;
    vectors[9] = right_y;
    vectors[10] = right_z;
    PC_HOOK(interp_split);
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    vectors[0] = (left_x + right_x) >> 1;
    vectors[1] = (left_y + right_y) >> 1;
    vectors[2] = (left_z + right_z) >> 1;
    vectors[4] = (corner_dx + corner_cx) >> 1;
    vectors[5] = (corner_dy + corner_cy) >> 1;
    vectors[6] = (corner_dz + corner_cz) >> 1;
    gte_swc2_sxy3(SPAD(0x160), SPAD(0x164), SPAD(0x16C));
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    uv = SPAD(0x180);
    /* PS1-layout: the grid's texture bytes from 0x180, a (u, v) pair each: the corners at 0..7, then M01 8, M02 0xA, the centre 0xC, M13 0xE, M23 0x10. */
    uv[8] = (uv[0] + uv[2]) >> 1;
    uv[9] = (uv[1] + uv[3]) >> 1;
    uv[0xA] = (uv[0] + uv[4]) >> 1;
    uv[0xB] = (uv[1] + uv[5]) >> 1;
    uv[0xE] = (uv[2] + uv[6]) >> 1;
    uv[0xF] = (uv[3] + uv[7]) >> 1;
    uv[0x10] = (uv[4] + uv[6]) >> 1;
    uv[0x11] = (uv[5] + uv[7]) >> 1;
    uv[0xC] = (((uv[0] + uv[2]) >> 1) + ((uv[4] + uv[6]) >> 1)) >> 1;
    uv[0xD] = (((uv[1] + uv[5]) >> 1) + ((uv[3] + uv[7]) >> 1)) >> 1;
    gte_swc2(12, SPAD(0x168), 0);
    gte_swc2(13, SPAD(0x170), 0);
    indices = work->list;
    clut_fog = work->clut | work->fog;
    for (list_offset = 0; list_offset < 16; list_offset += 4) {
        corner0 = indices[list_offset];
        index0 = indices[list_offset + 1];
        index1 = indices[list_offset + 2];
        index2 = indices[list_offset + 3];
        prim_address = *(u32 *)SPAD(0x70);
        *(u32 *)SPAD(0x70) = prim_address + 0x28;
        last_quad = prim_address;
        prim = PS1_P(u32, last_quad);
        catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 9);
        prim[2] = work->sxy[corner0];
        PC_HOOK(precise_copy, &prim[2], &work->sxy[corner0]);
        prim[4] = work->sxy[index0];
        PC_HOOK(precise_copy, &prim[4], &work->sxy[index0]);
        prim[6] = work->sxy[index1];
        PC_HOOK(precise_copy, &prim[6], &work->sxy[index1]);
        prim[8] = work->sxy[index2];
        PC_HOOK(precise_copy, &prim[8], &work->sxy[index2]);
        prim[1] = work->code;
        prim[3] = work->uv[corner0] | clut_fog;
        prim[5] = work->uv[index0] | work->tpage;
        prim[7] = work->uv[index1];
        prim[9] = work->uv[index2];
    }
    last_prim = last_quad;
    list_offset = 16;
    do {
        index0 = indices[list_offset];
        index1 = indices[list_offset + 1];
        index2 = indices[list_offset + 2];
        list_offset += 3;
        gte_mtc2_sxy3(work->sxy[index0], work->sxy[index1], work->sxy[index2]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &clip_area, 0);
        if (clip_area > 0) {
            /* The triangle's address is a local of this block: with the quad loop's address local used again here, 10 lines differ (m7-fableswarm1). */
            u32 tri = *(u32 *)SPAD(0x70);

            *(u32 *)SPAD(0x70) = tri + 0x20;
            last_prim = tri;
            prim = PS1_P(u32, last_prim);
            catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
            prim[2] = work->sxy[index0];
            PC_HOOK(precise_copy, &prim[2], &work->sxy[index0]);
            prim[4] = work->sxy[index1];
            PC_HOOK(precise_copy, &prim[4], &work->sxy[index1]);
            prim[6] = work->sxy[index2];
            PC_HOOK(precise_copy, &prim[6], &work->sxy[index2]);
            prim[1] = work->code3;
            prim[3] = work->uv[index0] | clut_fog;
            prim[5] = work->uv[index1] | work->tpage;
            prim[7] = work->uv[index2];
        }
    } while (list_offset < 28);
    /* PS1-layout: first of the four 0x28-byte quads. */
    addPrims(PS1_P(u32, work->slot), PS1_P(u32, last_quad - 0x78), PS1_P(u32, last_prim));
    return last_quad;
}
#undef SPAD

/* Fills the eleven 0x38-byte records at D_800BBA90 from the halfword tables that `tables` lists (a zero entry skips its
   record); a record whose byte at +1 is set also gets its two copies of the x / y pair. Native test: src/pc/functest/Backdrop_load_layers.c. */
extern s8 D_800C356C[]; /* beyond the gp window: these are incomplete arrays so each is reached through lui, not $gp */
extern u8 D_800C4C48[], D_800BBA90[];
extern s32 Backdrop_frame_count[], Backdrop_parallax_drift[];

/* One of the eleven 0x38-byte records at D_800BBA90 (PS1-layout). */
typedef struct {
    u16 h0; /* the byte at +1 is its high half */
    u16 h2;
    s32 w4, w8, wC, w10, w14;
    u16 h18, h1A, h1C, h1E, h20, h22, h24, h26, h28, h2A, h2C, h2E, h30, h32;
    u32 p34;
} TitleRec;
PS1_LAYOUT(TitleRec, 0x38);

/* two halfwords copied as one 2-byte-aligned block (Backdrop_draw_layers's +0xC to +0x18) */
typedef struct {
    s16 x, y;
} TitleXY;

/* Load up to eleven title-background layer records. Zero table entries
 * leave the corresponding records alone. The stage fields can suppress
 * the load or require the two background state words to be cleared. */
void Backdrop_load_layers(u32 *tables) {
    TitleRec *layer;
    s32 layer_index;

    if (D_800C356C[0] == -1) {
        if (D_800C4C48[0] != 0) {
            return;
        }
    } else {
        Backdrop_frame_count[0] = 0;
        Backdrop_parallax_drift[0] = 0;
    }
    layer = (TitleRec *)D_800BBA90;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x54)) = PS1_A(tables);
    for (layer_index = 0; layer_index < 11; layer_index++, layer++) {
        u16 *layer_data = PS1_P(u16, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x54)))[layer_index]);

        if (layer_data == NULL) {
            continue;
        }
        layer->h0 = *layer_data++;
        layer->h24 = *layer_data++;
        layer->h26 = *layer_data++;
        layer->h2A = *layer_data++;
        layer->h28 = *layer_data++;
        layer->h20 = *layer_data++;
        layer->h22 = 0;
        layer->h1C = *layer_data++;
        layer->h1E = *layer_data++;
        layer->h2C = *layer_data++;
        layer->h2E = *layer_data++;
        layer->h30 = *layer_data;
        layer_data += 6;
        layer->p34 = PS1_A(layer_data);
        if (((u8 *)layer)[1] != 0) { /* PS1-layout: the byte at +1 */
            s32 x, y;

            *(TitleXY *)&layer->h18 = *(TitleXY *)&layer->h1C;
            *(TitleXY *)&layer->wC = *(TitleXY *)&layer->h18;
            /* formlint: caching layer->h1C in a local differs in 10 lines (368 -> 384 B) */
            x = (u32)(s32)(s16)layer->h1C << 16;
            y = (u32)(s32)(s16)layer->h1E << 16;
            layer->w4 = layer->w10 = x;
            layer->w8 = layer->w14 = y;
        }
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Backdrop_draw_layers.c (an asm model over the whole RAM, literal cases; it found the step halfwords
 * +0x20/+0x22 zero-extended, m7-lane6big9: the asm loads them signed). m7-lane6big9 also took it from 282 differing lines, score 20,481,
 * 1,416 B to 180 lines, score 4,715, 1,316 of 1,320 B (tools/diff.py --nonmatching on a built tree): a pointer walk over the records, the camera fields all from
 * Camera_position_block, byte reads of the flags and the slot, the tag set as a word before its link (the mode's command word read in between), w and h
 * as one word, the table pointer read once and the colour word once per tile. m7-retry10d (named const local ruling): the w/h word and the SPRT
 * command word as locals set once per tile row, 173 lines, score 4,300. The rest is register choice and where cc1 puts the loop constants. */
extern s32 Camera_position_block[], Camera_position_snapshot[], Draw_elapsed_backdrop_start[]; /* Camera_position_block/Camera_position_snapshot: two 16-byte blocks (words 0 and 2 used here) */
s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);
void Title_wrap_background_scroll(u8 *bg);

/* The scrolling backdrop layers (Game_step_frame calls it each frame), unless Frame_skip_scene_draw is set: times the frame (Draw_elapsed_backdrop_start = VSync(1)) and moves Backdrop_parallax_drift by the speed
 * between the two position blocks (their x/z difference, its length by the library's square root plus one Newton step, times the sine of the
 * heading difference, over 24). Then, for each of the eleven 0x38-byte records of D_800BBA90: with bit 0 set it advances the scroll words at +4/+8
 * (from the record's own steps at +0x20/+0x22 when the byte at +1 is set, else from Backdrop_parallax_drift, Backdrop_frame_count and the camera halfwords) and wraps them
 * with Title_wrap_background_scroll; with bit 1 set it draws the 32x32 tiles covering the 320x240 screen (a DR_MODE and one SPRT per tile, 0x14 bytes each, the tile
 * index from the table at +0x34, rows of h24 columns, the first column and row from the scroll halfwords at +0xC/+0xE) and links the chain into
 * the display buffer's ordering-table slot given by the byte at +0x2F. */
/* the camera block's fields, all reached from Camera_position_block as the asm does (PS1-layout: +0x22 is Camera_view_yaw, +0x20 the halfword before it,
 * -0x4C the word 0x800A39A4) */
#define CAM_S16(o) (*(s16 *)((u8 *)&PS1_RAM_REF(s32, Camera_position_block[0]) + (o))) /* PS1-layout: a halfword of the camera block, -0x4C .. +0x22 */
#define CAM_S32(o) (*(s32 *)((u8 *)&PS1_RAM_REF(s32, Camera_position_block[0]) + (o))) /* PS1-layout: a word of the camera block */
#define REC_U8(o) (((u8 *)rec)[o])
#define REC_S16(o) (*(s16 *)((u8 *)rec + (o))) /* PS1-layout: a signed halfword of the 0x38-byte record */
#define CURSOR (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))

void Backdrop_draw_layers(void) {
    TitleRec *rec;
    u8 *pp, *chain;
    s32 dx, dz, sq, dist;

    if (Frame_skip_scene_draw[0] != 0) {
        return;
    }
    Draw_elapsed_backdrop_start[0] = VSync(1);
    dx = Camera_position_block[0] - Camera_position_snapshot[0];
    dz = Camera_position_block[2] - Camera_position_snapshot[2];
    sq = dx * dx + dz * dz;
    pp = PS1_P(u8, CURSOR);
    chain = pp;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    Backdrop_frame_count[0]++;
    Backdrop_parallax_drift[0] -= (dist * rsin(CAM_S16(0x22) - ratan2(dx, dz))) / 24;
    for (rec = (TitleRec *)D_800BBA90; rec < (TitleRec *)D_800BBA90 + 11; rec++) {
        if (REC_U8(0) & 1) { /* PS1-layout: the flag byte */
            s32 t;

            rec->w10 = rec->w4;
            rec->w14 = rec->w8;
            *(TitleXY *)&rec->h18 = *(TitleXY *)&rec->wC; /* PS1-layout: the halfwords +0xC/+0xE to +0x18/+0x1A */
            t = REC_S16(0x24);
            if (REC_U8(1) == 0) { /* PS1-layout: the byte at +1 */
                s32 q = Backdrop_parallax_drift[0] / (t * t);
                u32 step_total = REC_S16(0x20) * Backdrop_frame_count[0];
                s32 cam_h20, w;
                u32 h = (u32)REC_S16(0x1E) << 16;

                rec->w4 = ((((CAM_S16(0x22) + REC_S16(0x1C) + q) * 8 + (step_total >> 8)) & 0x7FFF) << 5) * t * 2;
                cam_h20 = CAM_S16(0x20);
                w = (cam_h20 < 0x800 ? cam_h20 : cam_h20 - 0x1000) * 0xF0 / 13 - CAM_S32(-0x4C);
                rec->w8 = h - ((u32)w << 11);
            } else {
                rec->w4 += (u32)REC_S16(0x20) << 8;
                rec->w8 += (u32)REC_S16(0x22) << 8;
            }
            PC_HOOK(backdrop_move, rec - (TitleRec *)D_800BBA90, rec);
            Title_wrap_background_scroll((u8 *)rec);
        }
        if (REC_U8(0) & 2) { /* PS1-layout: the flag byte */
            DR_MODE *mode = (DR_MODE *)pp;
            SPRT *spr;
            u32 *tbl;
            s32 cols, rows, hv7, row, col0, col, x, y;
            u32 clut, code, m0;

            PSX_TAG_WORD(mode) = (u32)2 << PSX_TAG_LEN_SHIFT;
            m0 = rec->h2A | ((u32)REC_U8(0x31) << 5) | 0xE1000000; /* PS1-layout: the byte at +0x31 */
            catPrim(mode, pp + sizeof(SPRT));
            mode->code[1] = 0;
            mode->code[0] = m0;
            pp += sizeof(SPRT);
            cols = REC_S16(0x24);
            hv7 = REC_S16(0xE);
            rows = REC_S16(0x26);
            clut = (u32)rec->h28 << 14;
            code = (u32)REC_U8(0x30) << 25; /* PS1-layout: the byte at +0x30 */
            tbl = PS1_P(u32, rec->p34);
            row = hv7 / 32;
            col0 = REC_S16(0xC) / 32;
            for (y = -(s16)(hv7 - row * 32); y < 0xF0; y += 0x20) {
                u32 cw = 0x64000000 | code; /* the SPRT command word: 0x64, plus the semi-transparency bit from +0x30 */
                u32 wh = 0x00200020;

                col = col0;
                for (x = -(s16)(REC_S16(0xC) % 32); x < 0x140; x += 0x20) {
                    spr = (SPRT *)pp;
                    spr->x0 = x;
                    spr->y0 = y;
                    *(u32 *)&spr->u0 = tbl[row * cols + col] + clut; /* PS1-layout: u0, v0 and clut as one word */
                    col++;
                    if (col >= cols) {
                        col = 0;
                    }
                    PSX_TAG_WORD(spr) = (u32)4 << PSX_TAG_LEN_SHIFT;
                    catPrim(spr, pp + sizeof(SPRT));
                    *(u32 *)&spr->w = wh; /* PS1-layout: w and h (32, 32) as one word */
                    *(u32 *)&spr->r0 = (*(u32 *)&rec->h2C & PSX_TAG_ADDR_MASK) | cw; /* PS1-layout: r0, g0, b0 and code as one word, from +0x2C */
                    pp += sizeof(SPRT);
                }
                row++;
                if (row >= rows) {
                    row = 0;
                }
            }
            PC_HOOK(backdrop_chain, rec - (TitleRec *)D_800BBA90, rec, chain, pp);
            addPrims(&(&PS1_P(TextDB, D_80098934[0])->ot0)[REC_U8(0x2F)], chain, pp - sizeof(SPRT)); /* PS1-layout: the slot byte at +0x2F */
            chain = pp;
        }
    }
    CURSOR = PS1_A(pp);
}
#undef CAM_S16
#undef CAM_S32
#undef REC_U8
#undef REC_S16
#undef CURSOR
#else
INCLUDE_ASM("asm/us/main/nonmatchings/world_draw", Backdrop_draw_layers);
#endif

/* Wrap each scroll word into [0, size << 21), using the width and height
 * halfwords at +0x24 and +0x26. The layer flag gates the horizontal wrap.
 * Copy the upper halfwords to the integer positions used by the draw loops. */
void Title_wrap_background_scroll(u8 *bg) {
    s32 limit;
    s32 scroll_x, scroll_y;

    if (bg[1] != 0) { /* PS1-layout */
        limit = (s32)((u32)*(s16 *)(bg + 0x24) << 21); /* PS1-layout */
        while (((TitleRec *)bg)->w4 >= limit) {
            ((TitleRec *)bg)->w4 -= limit;
        }
        while (((TitleRec *)bg)->w4 < 0) {
            ((TitleRec *)bg)->w4 += limit;
        }
    }
    limit = (s32)((u32)*(s16 *)(bg + 0x26) << 21); /* PS1-layout */
    while (((TitleRec *)bg)->w8 >= limit) {
        ((TitleRec *)bg)->w8 -= limit;
    }
    while (((TitleRec *)bg)->w8 < 0) {
        ((TitleRec *)bg)->w8 += limit;
    }
    scroll_x = *(s16 *)(bg + 6); /* PS1-layout */
    scroll_y = *(s16 *)(bg + 0xA); /* PS1-layout */
    *(s16 *)(bg + 0xC) = scroll_x; /* PS1-layout */
    *(s16 *)(bg + 0xE) = scroll_y; /* PS1-layout */
}

extern u16 D_800C0DE6[];
extern u8 D_80097C90[], Fog_depth_factors[], D_800C4C48[];

#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Draws the scene from a camera focus point, distance, yaw and pitch: aims the camera (Camera_build_orbit_matrix),
 * loads the GTE rotation/translation from scratchpad, copies the view blocks and runs the model block.
 * Does nothing while Frame_skip_scene_draw is set. The SUPPORT screen runs it every frame (func_801D8524). The first
 * part is Scene_draw_step's, without its timing. */
void Scene_view_draw(s32 *focus, s32 dist, s32 yaw, s32 pitch) {
    u32 *block = MEMMAP_PTR(SCRATCHPAD(0x100));
    SVECTOR pos;

    if (Frame_skip_scene_draw[0] != 0) {
        return;
    }
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = D_800C0DE6[0];
    Camera_build_orbit_matrix(focus, dist, yaw, pitch);
    /* the camera's rotation and translation, eight words */
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
    PC_HOOK(interp_camera);
    pos.vx = *(u16 *)Player_work_pos; /* the player's position */
    pos.vy = *(u16 *)D_800B51C6;
    pos.vz = *(u16 *)D_800B51C8;
    gte_lwc2(0, &pos, 0);
    gte_lwc2(1, &pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    gte_swc2(25, MEMMAP_PTR(SCRATCHPAD(0x1B8)), 0);
    gte_swc2(26, MEMMAP_PTR(SCRATCHPAD(0x1B8)), 4);
    gte_swc2(27, MEMMAP_PTR(SCRATCHPAD(0x1B8)), 8);
    if (D_800C4C48[0] != 0) {
        SP_U32(0x7C) = 0;
    } else {
        SP_U32(0x7C) = 0x2000000;
    }
    SP_U32(0x1BC) = SP_U32(0x1C0) + 0x172;
    Memory_copy_blocks32(Fog_depth_factors, MEMMAP_PTR(SCRATCHPAD(0x100)), 1);
    Memory_copy_blocks32(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x120)), 1);
    SP_U16(4) = 0;
    block[0x40 / 4] = 0;
    block[0x44 / 4] = 0;
    Model_draw_block_mode1(MEMMAP_PTR(SCENE_MODEL_BLOCK), 0);
    SP_U16(4) = 1;
}

#undef SP_U16
#undef SP_U32

/* Test: the scene oracle src/pc/functest/Scene_draw_step.c checks calls, RAM, scratchpad, GTE and timer wrap. The third timing reaches the timer word through
 * PS1_DRAW_TIMER_LAST(): the original holds its address in $s0 there as a numeric constant (`lui` / `ori`, split around the block copy), where its first
 * two timings use the symbol (docs/hard/hard-m7-fablepass6.md, row F033; with the extern the third timing is 8 lines off). */
extern s32 D_80098A08, D_800989AC;
extern u16 D_800C0DE6[]; /* halfwords outside the gp window ([] keeps lui addressing) */
extern u8 D_80097C90[], Fog_depth_factors[], Pool_class60_records[]; /* Pool_class60_records: 32 slots of 0x10C bytes (PS1-layout) */
extern s32 Draw_timer_last[], Draw_elapsed_tiles_or_sprites[], Draw_elapsed_models_or_shadows[];
void Map_window_draw(void);
void Map_draw_tiles(void);
void Effect_draw_radial_mesh(s32 x, s32 y, s32 w, s32 h);
void Map_draw_visible_models(void);

/* The frame's scene draw step, unless Frame_skip_scene_draw is set: loads the GTE rotation matrix and translation from the eight scratchpad words at 0x08..0x24
 * (a handwritten function in the original), clears D_80098A08 and D_800989AC, copies the byte D_800C0DE6 to scratchpad 0x75 (the mode), copies one
 * block of D_80097C90 to scratchpad 0x1D0 and runs Map_window_draw (mode 1) or Map_draw_tiles, timing it into Draw_elapsed_tiles_or_sprites. It then reloads the matrix,
 * projects the position at slot +0xAC of every live slot of the 32-slot pool Pool_class60_records (flag bit 0, byte +2 = 0x33, byte +3 = 0xFE) with RTPS and, when
 * its depth is positive, calls Effect_draw_radial_mesh with the screen x, y and the slot's bytes +0xA and +0xB doubled. Then it rotates the vector at
 * Player_work_pos (translation included) into scratchpad 0x1B8..0x1C0, sets 0x1BC to 0x1C0's word + 0x172 and the word at 0x7C (0x02000000, or 0 while
 * the record D_800C4C48 is running), copies a block of Fog_depth_factors to scratchpad 0x100 and of D_80097C90 to 0x120 and runs Map_draw_visible_models, timing it
 * into Draw_elapsed_models_or_shadows. Draw_timer_last holds the last reading. */
/* FAKEMATCH(ps1-split, edited body): scratchpad words and the slot's vector through split macros (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); the pad unset (R2, user 2026-11-19); the third timing's word through PS1_DRAW_TIMER_LAST ([M27] exception FP6S-Q1 (a), user 2026-12-03). Functest Scene_draw_step. */
void Scene_draw_step(void) {
    u8 *mode;
    s32 i;
    u32 off;
    SVECTOR v;
    SVECTOR screen;
    s32 sz;

    if (Frame_skip_scene_draw[0] != 0) {
        return;
    }
    mode = MEMMAP_PTR(SCRATCHPAD(0x75));
    D_80098A08 = 0;
    D_800989AC = 0;
    *mode = D_800C0DE6[0];
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
    PC_HOOK(interp_camera);
    Memory_copy_blocks32(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 1);
    Draw_timer_last[0] = VSync(1);
    if (*mode == 1) {
        Map_window_draw();
    } else {
        Map_draw_tiles();
    }
    /* SUBU elapsed time wraps modulo 2^32 before the low-half mask. */
    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
    for (i = 0, off = 0; i < 0x20; i++, off += 0x10C) {
        if (Pool_class60_records[off + 2] == 0x33 && (Pool_class60_records[off] & 1) != 0 && Pool_class60_records[off + 3] == 0xFE) {
            v = PS1_GET_BYTES_SVECTOR(&Pool_class60_records[off + 0xAC]);
            gte_ldv0(&v);
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, &screen, 0);
            gte_swc2(7, &sz, 0);
            if (sz > 0) {
                Effect_draw_radial_mesh(screen.vx, screen.vy, Pool_class60_records[off + 0xA] << 1, Pool_class60_records[off + 0xB] << 1);
            }
        }
    }
    v.vx = Player_work_pos[0];
    v.vy = D_800B51C6[0];
    v.vz = D_800B51C8[0];
    PS1_RESIDUE(v.pad); /* the PS1 leaves the pad as the loop left it (VZ0 takes only the low halfword); PC supplies zero */
    gte_ldv0(&v);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    gte_swc2_mac(MEMMAP_PTR(SCRATCHPAD(0x1B8)));
    if (Scene_work.active != 0) {
        PS1_SET_SCRATCH_WORD(0x7C, 0);
    } else {
        PS1_SET_SCRATCH_WORD(0x7C, 0x2000000);
    }
    PS1_SET_SCRATCH_WORD(0x1BC, PS1_GET_SCRATCH_WORD(0x1C0) + 0x172);
    Memory_copy_blocks32(Fog_depth_factors, MEMMAP_PTR(SCRATCHPAD(0x100)), 1);
    Memory_copy_blocks32(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x120)), 1);
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Map_draw_visible_models();
    /* the mask is the original's `andi` (formlint: without it 4 differing lines, 852 -> 848 B) */
    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF;
}


void Map_walk_models_mode01(void *block, s32 mode);
void Map_walk_models_mode23(void *block, s32 mode);

/* Draws map models selected by the two visibility bitmaps set by Map_cell_cull.
 * Uses the scratchpad mode at +0x75 to choose the two model walks and sets
 * the near depth threshold at scratchpad +4 for mode 0.
 * Keep case 0 with default (19 lines, 232 to 236 B without it) and the
 * case order (35 lines, 232 to 244 B if sorted). */
void Map_draw_visible_models(void) {
    s32 mode = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75));

    switch (mode) {
    case 0:
    default:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0x400;
        Map_walk_models_mode01(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 0);
        Map_walk_models_mode01(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 1);
        break;
    case 1:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        Map_walk_models_mode01(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 1);
        Map_walk_models_mode01(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 1);
        break;
    case 2:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        Map_walk_models_mode23(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 2);
        Map_walk_models_mode23(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 2);
        break;
    case 3:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        Map_walk_models_mode23(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 3);
        Map_walk_models_mode23(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 3);
        break;
    }
}

void Model_draw_entry_mode0(u8 *pair);

/* Draws selected sections of a mode-0 model block.
 * After loading the header words into scratchpad, chooses two side
 * sections from the first four and always draws the fifth. Draws the
 * sixth when the depth reaches the limit. Model_draw_entry_mode0 draws each section. */
void Model_draw_sections_mode0(u8 *block, s32 depth_limit) {
    u32 entry_offset = block[0] * 4 + 4; /* PS1-layout */

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC); /* PS1-layout */
    block += entry_offset;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x140))) {
        if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
            Model_draw_entry_mode0(block);
            Model_draw_entry_mode0(block + 0x18); /* PS1-layout */
        } else {
            Model_draw_entry_mode0(block + 0x10); /* PS1-layout */
            Model_draw_entry_mode0(block + 0x18); /* PS1-layout */
        }
    } else if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
        Model_draw_entry_mode0(block);
        Model_draw_entry_mode0(block + 8); /* PS1-layout */
    } else {
        Model_draw_entry_mode0(block + 8); /* PS1-layout */
        Model_draw_entry_mode0(block + 0x10); /* PS1-layout */
    }
    Model_draw_entry_mode0(block + 0x20); /* PS1-layout */
    if (*(s32 *)MEMMAP_PTR(SCRATCHPAD(0x1BC)) >= depth_limit) {
        Model_draw_entry_mode0(block + 0x28); /* PS1-layout */
    }
}


/* Load the three words after the header into scratchpad at 0x1C8,
 * then draw the mode-0 pairs at the header's word offset.
 * Draw the first entry before testing the count. */
void Model_draw_block_mode0(u8 *block, s32 depth) {
    u32 header_or_word = *(u32 *)block;
    u32 pair_words = (header_or_word & 0x3F00) >> 7;
    u32 first_offset = (header_or_word & 0xFF) * 4;
    u8 *entry;

    header_or_word = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8); /* PS1-layout */
    entry = block + (first_offset + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC); /* PS1-layout */
    do {
        Model_draw_entry_mode0(entry);
        header_or_word += 2;
        entry += 8; /* PS1-layout: the 8-byte entries of the block's list */
    } while (header_or_word < pair_words);
}

/* The scratchpad block from 0x100 that Model_draw_entry_mode0, Model_draw_entry_mode1 and Model_draw_entry_mode2 reach through one base register (the asm's s0; the other
 * scratchpad words they use are addressed absolutely). */
typedef struct {
    u8 fog_table[0x3C]; /* 0x100: the fog bytes by depth >> (scale + 9), 0x20 of them (read absolutely) */
    u32 split_slot;     /* 0x13C: where Model_split_quad links the split: the head, or the ordering-table slot */
    u8 pad40[8];
    u32 fog;      /* 0x148: the fog byte << 16, or'ed into the first uv word */
    u32 pad4C[2]; /* 0x14C: the face's flags (stored absolutely), 0x150 */
    u32 code;     /* 0x154: the colour word (code 0x2C, POLY_FT4) */
    u32 clut;     /* 0x158: the clut half (top), or'ed into the first uv word */
    u32 tpage;    /* 0x15C: the texture-page half (top), or'ed into the second uv word */
    s16 sxy[4][2]; /* 0x160: the four corners' screen xy */
    u8 pad70[0x18];
    u32 uv[2]; /* 0x188: the face's two uv words, for Model_split_quad */
    u8 pad90[8];
    s16 v[4][4]; /* 0x198: the four corners (x, y, z, pad), RTPT's three and RTPS's fourth */
} QuadWork;
PS1_LAYOUT(QuadWork, 0xB8);

/* The same scratchpad block as Model_split_quad (the 3 x 3 split) sees it, through one base register: its colour words, and the nine screen words and texture halves of
 * the grid (the four corners' first, then the midpoints AB, AC, the centre, DB, DC). The ninth texture half overlaps the low half of QuadWork's first corner. */
typedef struct {
    u8 pad0[0x20];
    u8 list[0x1C]; /* 0x120: the grid's index lists, four quads (4 entries each), then four triangles (3 each) */
    u32 slot;      /* 0x13C: the ordering-table slot the split links into */
    u8 pad40[8];
    u32 fog;      /* 0x148 */
    u32 pad4C;
    u32 code3;    /* 0x150: the colour word with the quad bit cleared (POLY_FT3) */
    u32 code;     /* 0x154: the colour word (POLY_FT4) */
    u32 clut;     /* 0x158 */
    u32 tpage;    /* 0x15C */
    u32 sxy[10];  /* 0x160: the grid's screen words (nine used) */
    u16 uv[9];    /* 0x188: the grid's texture halves */
} SplitWork;
PS1_LAYOUT(SplitWork, 0x9C);

/* m7-fablepass9 (FUNCTIONAL before, 183 differing lines): byte-identical with one marked device, the frame pad. What the form rests on,
 * each read from the asm: the entry's two header words stay in their registers and are reused, the face word for the clut / tpage word and then the
 * link mask, the colour word for the tag (one local each: [M14]); the three-vertex load and the three screen stores are single statements of gte.h
 * (as the original's inline sequences); the early skip of a chained face without a head is a `continue`, which passes the step at the loop's
 * end, so the step is written there too (see docs/hard/hard-m7-fablepass9.md, "A second copy of the loop step"); the PC's test for a chain with no head
 * is PC-only code at a PC_HOOK site. Equivalence test kept: src/pc/functest/Model_draw_entry_mode0.c. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))
#define SHL(v, n) ((s32)PS1_SLLV((u32)(v), n)) /* the asm's sllv: the count comes from data (PS1_SLLV keeps the R3000's low five bits on the PC) */
#define FL_BIT(fl, b) ((s32)((u32)(fl) << (31 - (b))) < 0) /* flag bit b, tested as the asm does: the bit shifted into the sign */

u32 Model_split_quad(void);

/* The sibling of Model_draw_entry_mode2 for one pair of words of a model block (a colour list word and a face list word, laid out as there) that keeps its screen test:
 * the same faces, transform, screen-edge test, depth and drawing step, but with no tint (and none of the back-face darkening), and with a back face handled
 * as Model_draw_entry_mode1 does: a face whose NCLIP is zero or negative is dropped unless bit 30 is set, and then its NCLIP is negated (zero stays zero) and it is
 * drawn like a front face. Per face: RTPT (RTPS for the fourth corner) at scratchpad 0x198, the corners' screen xy at 0x160 (dropped when no corner and neither
 * diagonal's midpoint is on the 320 x 240 screen), the depth that orders it (bit 31: the deepest corner, else the average of the deepest and the mean unless bit 27
 * gives the deepest - 0x10; a face not deeper than 0xC0 is dropped, bit 31 not), the DPCS colour with the fog byte from the table at scratchpad 0x100 (a head face
 * only), and then either one POLY_FT4 of 0x28 bytes, or, for a big or skewed one (bit 29 only near), the 3 x 3 split Model_split_quad, linked into the ordering table
 * at depth / 8 (a chained face, bit 28, right after the previous head primitive). Head 0 skips at 0x80023F98; head 1 (no head face drawn yet)
 * still runs culling. The PS1 code would then link through address 1 (0x80024588) or hand slot 1 to Model_split_quad (scratch 0x13C, 0x800244F8): an address
 * error, which the game's data never causes. The PC build skips those two steps of such a face (PC_HOOK(model_chain_no_head), include/pc_hooks.h). */
/* FAKEMATCH(frame-pad, edited body): pad[0..1] are never used: they give the frame's two empty words at sp+0x10 / sp+0x14, which Model_split_quad (this file) has live at the same offsets in its own frame */
void Model_draw_entry_mode0(u8 *pair) {
    QuadWork *wk = SPAD(0x100); /* the asm's base register s0 */
    s32 pad[2]; /* never used: the frame's two words at sp+0x10 / sp+0x14 (the frame-pad device above) */
    s32 opz, z0, z1, z2, z3; /* NCLIP's result and SZ0..SZ3 (z0 then the depth; z1 first holds each corner word, z2 / z3 last the uv words) */
    u32 w1 = ((u32 *)pair)[1]; /* the face list word; then the clut / tpage word; then, ahead of the loop, the link mask (one register in the asm) */
    u32 w0 = ((u32 *)pair)[0]; /* the colour list word; then, ahead of the loop, the tag's length byte in place (9 << 24) */
    u32 nfaces = w1 >> 24;
    s32 *rec = PS1_KUSEG_P(s32, w1 & PSX_TAG_ADDR_MASK) + 1;
    u32 *col = PS1_KUSEG_P(u32, w0 & PSX_TAG_ADDR_MASK);
    s32 scale, sh, fogsh;
    s32 ox, oy, oz; /* the cell origin (scratchpad 0x140..0x144), scaled */
    u32 head = 1;
    s32 fl, near, far, n2, f2, dx, dy;
    u32 *p;

    w1 = SW(0x1C8 + ((w0 >> 22) & 0x3C));
    scale = *(u8 *)SPAD(0x74);
    sh = (w0 >> 28) + scale;
    fogsh = scale + 9;
    w0 = 9 << PSX_TAG_LEN_SHIFT; /* the tag of a POLY_FT4 */
    SW(0x1FC) = nfaces;
    SW(0x158) = w1 & 0xFFFF0000;
    SW(0x15C) = w1 << 16;
    w1 = PSX_TAG_ADDR_MASK; /* the link mask */
    ox = SHL(*(s16 *)SPAD(0x140), scale);
    oy = SHL(*(s16 *)SPAD(0x142), scale);
    oz = SHL(*(s16 *)SPAD(0x144), scale);
    while (nfaces != 0) {
        fl = rec[-1];
        nfaces--;
        if (FL_BIT(fl, 28) && head == 0) {
            rec += 4; /* `continue` passes the step at the loop's end: it is written here too */
            col += 2;
            continue;
        }
        z1 = rec[0];
        wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
        wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
        wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
        wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
        z1 = rec[1];
        wk->v[1][1] = oy - SHL((u8)z1, sh);
        wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
        wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
        wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
        z1 = rec[2];
        wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
        gte_ldv3(wk->v[0]);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 0, __LINE__);
        gte_rtpt();
        wk->v[3][0] = SHL(SB(z1, 1), sh) + ox;
        wk->v[3][1] = oy - SHL(UB(z1, 2), sh);
        wk->v[3][2] = SHL(SB(z1, 3), sh) + oz;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        gte_swc2(24, &opz, 0);
        if (opz <= 0) {
            if (!FL_BIT(fl, 30)) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            opz = -opz;
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2_sxy3_at(p, 8, 0x10, 0x18);
        gte_swc2_sxy3_at(wk->sxy[0], 0, 4, 8);
        gte_lwc2(0, wk->v[3], 0);
        gte_lwc2(1, wk->v[3], 4);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 3, __LINE__);
        gte_rtps();
        wk->code = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p + 8, 0);
        gte_swc2(14, wk->sxy[3], 0);
        gte_swc2_sz4(&z0, &z1, &z2, &z3);
        if ((*(u16 *)SPAD(0x160) < 0x140 && *(u16 *)SPAD(0x162) < 0xF0) ||
            (*(u16 *)SPAD(0x164) < 0x140 && *(u16 *)SPAD(0x166) < 0xF0) ||
            (*(u16 *)SPAD(0x168) < 0x140 && *(u16 *)SPAD(0x16A) < 0xF0) ||
            (*(u16 *)SPAD(0x16C) < 0x140 && *(u16 *)SPAD(0x16E) < 0xF0)) {
        } else if ((u32)((*(s16 *)SPAD(0x160) + *(s16 *)SPAD(0x16C)) >> 1) < 0x140 &&
                   (u32)((*(s16 *)SPAD(0x162) + *(s16 *)SPAD(0x16E)) >> 1) < 0xF0) {
        } else if ((u32)((*(s16 *)SPAD(0x164) + *(s16 *)SPAD(0x168)) >> 1) >= 0x140 ||
                   (u32)((*(s16 *)SPAD(0x166) + *(s16 *)SPAD(0x16A)) >> 1) >= 0xF0) {
            PC_HOOK(draw_reject, PC_DRAW_FACE_SCREEN, 0, (u32)col[0], (u32)col[1]);
            goto cull;
        }
        if (z0 < z1) {
            n2 = z0;
            f2 = z1;
        } else {
            n2 = z1;
            f2 = z0;
        }
        if (z2 < z3) {
            near = z2;
            far = z3;
        } else {
            near = z3;
            far = z2;
        }
        if (n2 < near) {
            near = n2;
        }
        if (far < f2) {
            far = f2;
        }
        if (fl < 0) {
            if (!FL_BIT(fl, 27)) {
                z0 = far;
            }
        } else {
            if (far < 0xC1) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_NEAR, far, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            if FL_BIT(fl, 27) {
                z0 = far - 0x10;
            } else {
                z0 = (far + ((z0 + z1 + z2 + z3) >> 2)) >> 1;
            }
        }
        if (!FL_BIT(fl, 28)) {
            gte_lwc2(6, &wk->code, 0);
            gte_ld_wait();
            gte_dpcs();
            wk->fog = *((u8 *)SPAD(0x100) + (PS1_SRAV(z0, fogsh) & 0x1F)) << 16;
            gte_swc2(22, &wk->code, 0);
        }
        if (fl < 0 && FL_BIT(fl, 27)) {
            z0 = 0x3E80;
        }
        z2 = col[0];
        z3 = col[1];
        if (FL_BIT(fl, 29) && near >= 0x181) {
            goto draw;
        }
        if (opz < 0x201) {
            goto draw;
        }
        if (opz < 0x801) {
            dx = (wk->sxy[0][0] + wk->sxy[3][0] - wk->sxy[1][0] - wk->sxy[2][0]) >> 1;
            dy = (wk->sxy[0][1] + wk->sxy[3][1] - wk->sxy[1][1] - wk->sxy[2][1]) >> 1;
            if ((u32)(dx + 3) < 7 && (u32)(dy + 3) < 7) {
                goto draw;
            }
        }
        if FL_BIT(fl, 28) {
#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            wk->split_slot = head;
        } else {
            wk->split_slot = SW(0x3C) + ((z0 >> 3) << 2);
        }
        wk->uv[0] = z2;
        wk->uv[1] = z3;
        p = PS1_P(u32, Model_split_quad());
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        goto next;
    draw:
        p[5] = ((u32)z2 >> 16) | wk->tpage;
        p[7] = z3 & 0xFFFF; /* NEEDED: the mask (formlint: without it 7 differing lines, 1988 -> 1984 B) */
        p[9] = (u32)z3 >> 16;
        if FL_BIT(fl, 28) {
            u32 *hp;

#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            hp = PS1_P(u32, head);
            PSX_TAG_WORD(p) = w0 | PSX_TAG_WORD(hp);
            PSX_TAG_WORD(hp) = (PS1_A(p) & w1) | w0;
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (z0 >> 3);

            PSX_TAG_WORD(p) = w0 | PSX_TAG_WORD(slot);
            PSX_TAG_WORD(slot) = PS1_A(p) & w1;
        }
        p[3] = (z2 & 0xFFFF) | wk->clut | wk->fog;
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        p[1] = wk->code;
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!FL_BIT(fl, 28)) {
            head = 0;
        }
    next:
        rec += 4;
        col += 2;
    }
}
#undef FL_BIT
#undef SHL
#undef UB
#undef SB
#undef SW
#undef SPAD

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before, 13 differing lines): the texture midpoints are written in address order with the centre last, each
 * from the bytes it averages, and the triangle's address is a local of its own block. Equivalence test kept: src/pc/functest/Model_split_quad.c. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Splits the textured quad whose four corners (SVECTORs) are at scratchpad 0x198, 0x1A0, 0x1A8 and 0x1B0 (A, B, C, D; their screen positions are the
 * words 0..3 of the table at 0x160, their texture bytes (u, v) the halfwords 0..3 of the table at 0x188) into the 3 x 3 grid: projects the
 * midpoints AB, AC, DB (table entries 4, 5, 7), the centre (6) and DC (8) with RTPT, takes the texture coordinates of the midpoints by the same
 * averaging, and builds from the index lists in the scratchpad (four quads at 0x120, four triangles at 0x130) four POLY_FT4 and, for each triangle
 * that NCLIP finds front-facing, a POLY_FT3, from the write pointer at scratchpad 0x70, the colour words at 0x154 (0x150: the same with the quad
 * bit cleared), the clut word 0x158 | 0x148 and the tpage word 0x15C. The chain is linked in the ordering table slot whose address is at 0x13C. Returns
 * the address of the last quad (the first plus 0x78). The texture bytes of the last midpoint overwrite corner A's x (a shared scratchpad area). */
u32 Model_split_quad(void) {
    SplitWork *work = SPAD(0x100);
    /* VZ0..VZ2 take only the low half of each Z word, leaving halfwords 3, 7 and 11 unused. */
    s16 vectors[12];
    s32 clip_area;
    s32 corner_ax, corner_ay, corner_az, corner_bx, corner_by, corner_bz, corner_cx, corner_cy, corner_cz, corner_dx, corner_dy, corner_dz;
    s32 left_x, left_y, left_z, right_x, right_y, right_z;
    u32 clut_fog, prim_address, last_quad, last_prim;
    u8 *indices;
    s32 list_offset;
    u32 corner0, index0, index1, index2;
    u32 *prim;
    u8 *uv;

    *(u32 *)SPAD(0x150) = *(u32 *)SPAD(0x154) & 0xF7FFFFFF;
    corner_ax = *(s16 *)SPAD(0x198);
    corner_ay = *(s16 *)SPAD(0x19A);
    corner_az = *(s16 *)SPAD(0x19C);
    corner_bx = *(s16 *)SPAD(0x1A0);
    corner_by = *(s16 *)SPAD(0x1A2);
    corner_bz = *(s16 *)SPAD(0x1A4);
    corner_cx = *(s16 *)SPAD(0x1A8);
    corner_cy = *(s16 *)SPAD(0x1AA);
    corner_cz = *(s16 *)SPAD(0x1AC);
    corner_dx = *(s16 *)SPAD(0x1B0);
    corner_dy = *(s16 *)SPAD(0x1B2);
    corner_dz = *(s16 *)SPAD(0x1B4);
    vectors[0] = (corner_ax + corner_bx) >> 1;
    vectors[1] = (corner_ay + corner_by) >> 1;
    vectors[2] = (corner_az + corner_bz) >> 1;
    left_x = (corner_ax + corner_cx) >> 1;
    left_y = (corner_ay + corner_cy) >> 1;
    left_z = (corner_az + corner_cz) >> 1;
    right_x = (corner_dx + corner_bx) >> 1;
    right_y = (corner_dy + corner_by) >> 1;
    right_z = (corner_dz + corner_bz) >> 1;
    vectors[4] = left_x;
    vectors[5] = left_y;
    vectors[6] = left_z;
    vectors[8] = right_x;
    vectors[9] = right_y;
    vectors[10] = right_z;
    PC_HOOK(interp_split);
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    vectors[0] = (left_x + right_x) >> 1;
    vectors[1] = (left_y + right_y) >> 1;
    vectors[2] = (left_z + right_z) >> 1;
    vectors[4] = (corner_dx + corner_cx) >> 1;
    vectors[5] = (corner_dy + corner_cy) >> 1;
    vectors[6] = (corner_dz + corner_cz) >> 1;
    gte_swc2_sxy3(SPAD(0x170), SPAD(0x174), SPAD(0x17C));
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    uv = SPAD(0x188);
    /* PS1-layout: the grid's texture bytes from 0x188, a (u, v) pair each: the corners at 0..7, then AB 8, AC 0xA, the centre 0xC, DB 0xE, DC 0x10. */
    uv[8] = (uv[0] + uv[2]) >> 1;
    uv[9] = (uv[1] + uv[3]) >> 1;
    uv[0xA] = (uv[0] + uv[4]) >> 1;
    uv[0xB] = (uv[1] + uv[5]) >> 1;
    uv[0xE] = (uv[2] + uv[6]) >> 1;
    uv[0xF] = (uv[3] + uv[7]) >> 1;
    uv[0x10] = (uv[4] + uv[6]) >> 1; /* the texture bytes of DC: over the low byte of A.x */
    uv[0x11] = (uv[5] + uv[7]) >> 1;
    uv[0xC] = (((uv[0] + uv[2]) >> 1) + ((uv[4] + uv[6]) >> 1)) >> 1;
    uv[0xD] = (((uv[1] + uv[5]) >> 1) + ((uv[3] + uv[7]) >> 1)) >> 1;
    gte_swc2(12, SPAD(0x178), 0);
    gte_swc2(13, SPAD(0x180), 0);
    indices = work->list;
    clut_fog = work->clut | work->fog;
    for (list_offset = 0; list_offset < 16; list_offset += 4) {
        corner0 = indices[list_offset];
        index0 = indices[list_offset + 1];
        index1 = indices[list_offset + 2];
        index2 = indices[list_offset + 3];
        prim_address = *(u32 *)SPAD(0x70);
        *(u32 *)SPAD(0x70) = prim_address + 0x28;
        last_quad = prim_address;
        prim = PS1_P(u32, last_quad);
        catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 9);
        prim[2] = work->sxy[corner0];
        PC_HOOK(precise_copy, &prim[2], &work->sxy[corner0]);
        prim[4] = work->sxy[index0];
        PC_HOOK(precise_copy, &prim[4], &work->sxy[index0]);
        prim[6] = work->sxy[index1];
        PC_HOOK(precise_copy, &prim[6], &work->sxy[index1]);
        prim[8] = work->sxy[index2];
        PC_HOOK(precise_copy, &prim[8], &work->sxy[index2]);
        prim[1] = work->code;
        prim[3] = work->uv[corner0] | clut_fog;
        prim[5] = work->uv[index0] | work->tpage;
        prim[7] = work->uv[index1];
        prim[9] = work->uv[index2];
    }
    last_prim = last_quad;
    list_offset = 16;
    do {
        index0 = indices[list_offset];
        index1 = indices[list_offset + 1];
        index2 = indices[list_offset + 2];
        list_offset += 3;
        gte_mtc2_sxy3(work->sxy[index0], work->sxy[index1], work->sxy[index2]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &clip_area, 0);
        if (clip_area > 0) {
            /* The triangle's address is a local of this block: with the quad loop's address local used again here, 10 lines differ (m7-fableswarm1). */
            u32 tri = *(u32 *)SPAD(0x70);

            *(u32 *)SPAD(0x70) = tri + 0x20;
            last_prim = tri;
            prim = PS1_P(u32, last_prim);
            catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
            prim[2] = work->sxy[index0];
            PC_HOOK(precise_copy, &prim[2], &work->sxy[index0]);
            prim[4] = work->sxy[index1];
            PC_HOOK(precise_copy, &prim[4], &work->sxy[index1]);
            prim[6] = work->sxy[index2];
            PC_HOOK(precise_copy, &prim[6], &work->sxy[index2]);
            prim[1] = work->code3;
            prim[3] = work->uv[index0] | clut_fog;
            prim[5] = work->uv[index1] | work->tpage;
            prim[7] = work->uv[index2];
        }
    } while (list_offset < 28);
    /* PS1-layout: first of the four 0x28-byte quads. */
    addPrims(PS1_P(u32, work->slot), PS1_P(u32, last_quad - 0x78), PS1_P(u32, last_prim));
    return last_quad;
}
#undef SPAD

/* The model walks' callback table (four code addresses per mode) and its entries' type; at file scope so that either walk builds alone
 * (tools/diff.py --inplace, the permuter's start file). */
extern u32 Model_draw_mode_handlers[];
typedef void ModelFn(u8 *data, s32 depth);

/* The map model walk for the scratchpad modes 0 and 1. The original has two byte-for-byte copies of it, this one and
 * Map_walk_models_mode23 (the same body; what it does is described there). Test: src/pc/functest/Map_walk_models_mode01.c. */
void Map_walk_models_mode01(void *block, s32 mode) {
    typedef struct {u32 v1, model;} Tail;
    typedef struct {u32 v0; Tail tail;} Record;
    PS1_LAYOUT(Tail, 8);
    PS1_LAYOUT(Record, 12);
    u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
    u32 *bits = block;
    /* The 24 address bits of a packed word, in a register for the whole walk as in the original. Not const: a const local is compiled as
     * the literal, and every measured form with the literal is 18 lines off or more ([M20]). Set once, below the first word's clear. */
    u32 address_mask;
    /* The callback table, set once here as the original holds its address in its own register (lui/addiu v0 at 0x80024BD8) ahead of the
     * record pointer, up to the mode's row below (no call between; [M14]). */
    u32 *handlers = Model_draw_mode_handlers;
    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
    u32 *fns;
    Record *end;

    bits[0] &= 0x7FFFFFFF;
    address_mask = PSX_TAG_ADDR_MASK;
    fns = &handlers[mode * 4];
    end = rec + 2048;
    do {
        s32 word = bits[0];

        if (word != 0) {
            Record *group_end;

            bits[0] = 0;
            group_end = rec + 32;
            do {
                if (word < 0) {
                    Tail *tail = &rec->tail;
                    u32 model = tail->model & address_mask;
                    s32 out[3];
                    u32 entry; /* the address of the packed word chosen below, then that word: one variable, as the original has both in v1 */

                    spad[0x10] = rec->v0;
                    spad[0x11] = tail->v1;
                    gte_ldv0(&spad[0x10]);
                    gte_ld_wait();
                    gte_mvmva(1, 0, 0, 0, 0);
                    gte_swc2_mac(out);
                    out[2] >>= PS1_SHIFT_COUNT(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
                    PC_HOOK(draw_source, PC_DRAW_MODEL, rec, out[2]);
                    if (out[2] >= 0x1C21) {
                        entry = model + 0x20; /* PS1-layout */
                    } else if (out[2] >= 0xAF1) {
                        entry = model + 0x1C; /* PS1-layout */
                    } else {
                        entry = model + 0x18; /* PS1-layout */
                    }
                    if (((u16 *)spad)[0x23] == 0) {
                        entry += 0xC; /* PS1-layout: the second bank, three words on */
                    }
                    entry = *PS1_KUSEG_P(u32, entry);
                    PS1_FN(ModelFn, fns[entry >> 31])(PS1_KUSEG_P(u8, entry & address_mask), out[2]);
                }
                word = (u32)word << 1;
                rec++;
            } while (rec < group_end);
        } else {
            rec += 32;
        }
        bits++;
    } while (rec < end);
}

void Model_draw_entry_mode1(u32 *pair);

/* Scratchpad from 0x100 to 0x3FF. Mode 1 copies its header prefix
 * to the words starting at 0x1C8. */
typedef struct {
    u8 pad[0xC8];
    u32 w[(0x400 - 0x1C8) / sizeof(u32)];
} ScratchWords;
PS1_LAYOUT(ScratchWords, 0x300);

/* Draws selected sections of a mode-1 model block.
 * After loading the header words into scratchpad, chooses two side
 * sections from the first four and always draws the fifth. Draws the
 * sixth when the depth reaches the limit. Model_draw_entry_mode1 draws each section. */
void Model_draw_sections_mode1(u8 *entries, s32 depth_limit) {
    u32 *block = (u32 *)entries;
    u16 *scratch = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 word, header_words;

    header_words = *entries;
    for (word = 0; word < header_words; word++) {
        ((ScratchWords *)MEMMAP_PTR(SCRATCHPAD(0x100)))->w[word] = block[1 + word];
    }
    entries += header_words * 4 + 4;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) < (s16)scratch[0x20]) {
        if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < (s16)scratch[0x22]) {
            Model_draw_entry_mode1((u32 *)entries);
            Model_draw_entry_mode1((u32 *)(entries + 0x18)); /* PS1-layout */
        } else {
            Model_draw_entry_mode1((u32 *)(entries + 0x10)); /* PS1-layout */
            Model_draw_entry_mode1((u32 *)(entries + 0x18)); /* PS1-layout */
        }
    } else if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < (s16)scratch[0x22]) {
        Model_draw_entry_mode1((u32 *)entries);
        Model_draw_entry_mode1((u32 *)(entries + 8)); /* PS1-layout */
    } else {
        Model_draw_entry_mode1((u32 *)(entries + 8)); /* PS1-layout */
        Model_draw_entry_mode1((u32 *)(entries + 0x10)); /* PS1-layout */
    }
    Model_draw_entry_mode1((u32 *)(entries + 0x20)); /* PS1-layout */
    if (*(s32 *)MEMMAP_PTR(SCRATCHPAD(0x1BC)) >= depth_limit) {
        Model_draw_entry_mode1((u32 *)(entries + 0x28)); /* PS1-layout */
    }
}


/* Copy the header-sized prefix to scratchpad at 0x1C8, then draw
 * the mode-1 entry pairs after it. The word count is twice the
 * header's six-bit field. Draw the first entry before the count test. */
void Model_draw_block_mode1(u8 *block_bytes, s32 depth) {
    u32 *block = (u32 *)block_bytes;
    u32 header_or_word, prefix_words, pair_words;
    u32 *entry;

    header_or_word = block[0];
    pair_words = (header_or_word & 0x3F00) >> 7;
    prefix_words = header_or_word & 0xFF; /* the count is the header's low byte; the mask is needed (without it the asm differs by a line) */
    for (header_or_word = 0; header_or_word < prefix_words; header_or_word++) {
        ((ScratchWords *)MEMMAP_PTR(SCRATCHPAD(0x100)))->w[header_or_word] = block[1 + header_or_word];
    }
    header_or_word = 0;
    entry = block + 1 + prefix_words;
    do {
        Model_draw_entry_mode1(entry);
        header_or_word += 2;
        entry += 2;
    } while (header_or_word < pair_words);
}

/* m7-fableswarm1 (FUNCTIONAL before, 161 differing lines): byte-identical with one marked device, the frame pad, in Model_draw_entry_mode0's
 * and Model_draw_entry_mode2's form (see there and docs/hard/hard-m7-fablepass9.md): the entry's two header words stay in their registers and
 * are reused (the face word for the clut / tpage word and then the link mask, the colour word for the tag: [M14]), the three-vertex load and
 * the three screen stores are single statements of gte.h, the early skip of a chained face without a head is a `continue` with the loop's
 * step written there too, and the PC's test for a chain with no head is PC-only code at a PC_HOOK site. Equivalence test kept:
 * src/pc/functest/Model_draw_entry_mode1.c. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))
#define SHL(v, n) ((s32)PS1_SLLV((u32)(v), n)) /* the asm's sllv: the count comes from data (PS1_SLLV keeps the R3000's low five bits on the PC) */
#define FL_BIT(fl, b) ((s32)((u32)(fl) << (31 - (b))) < 0) /* flag bit b, tested as the asm does: the bit shifted into the sign */

/* The sibling of Model_draw_entry_mode2 for one pair of words of a model block (a colour list word and a face list word, laid out as there):
 * the same faces, the same transform and depth, but with no screen-edge test, with a back face (negative NCLIP, or zero) kept only
 * when bit 30 is set, and a different tail. A face goes straight to the drawing step only if it has bit 29 and either its nearest
 * depth is at least 0x181 or it also has bit 24 (bit 24 without bit 29 does not take the shortcut). Every other face goes through the
 * tint test and the size test (one POLY_FT4 of 0x28 bytes, or the 3 x 3 split Model_split_quad), as in Model_draw_entry_mode2. The drawing step
 * builds the primitive's tag from the slot it goes into (the slot's length byte or'ed with 9); a chained face (bit 28) is linked right
 * after the previous head primitive with length 9. In the non-chained direct-draw step only, a face with bit 24 draws no primitive: it
 * leaves the slot link and the primitive pointer alone and makes the slot the head. Reached by Model_draw_block_mode1 once per pair.
 * Head 0 skips at 0x80025028; head 1 (no head face drawn yet) still runs culling. The PS1 code would then load through address 1 (0x8002563C,
 * after the tag store) or hand slot 1 to Model_split_quad (scratch 0x13C, 0x80025594): an address error, which the game's data never causes. The PC
 * build skips those two steps of such a face (PC_HOOK(model_chain_no_head), include/pc_hooks.h). */
/* FAKEMATCH(frame-pad, edited body): pad[0..1] are never used: they give the frame's two empty words at sp+0x10 / sp+0x14, which Model_split_quad (this file) has live at the same offsets in its own frame */
void Model_draw_entry_mode1(u32 *pair) {
    QuadWork *wk = SPAD(0x100); /* the asm's base register s0 */
    s32 pad[2]; /* never used: the frame's two words at sp+0x10 / sp+0x14 (the frame-pad device above) */
    s32 opz, z0, z1, z2, z3; /* NCLIP's result and SZ0..SZ3 (z0 then the depth; z1 first holds each corner word, z2 / z3 last the uv words) */
    u32 w1 = pair[1]; /* the face list word; then the clut / tpage word; then, ahead of the loop, the link mask (one register in the asm) */
    u32 w0 = pair[0]; /* the colour list word; then, ahead of the loop, the tag's length byte in place (9 << 24) */
    u32 nfaces = w1 >> 24;
    s32 *rec = PS1_KUSEG_P(s32, w1 & PSX_TAG_ADDR_MASK) + 1;
    u32 *col = PS1_KUSEG_P(u32, w0 & PSX_TAG_ADDR_MASK);
    s32 scale, sh, fogsh;
    s32 ox, oy, oz; /* the cell origin (scratchpad 0x140..0x144), scaled */
    u32 head = 1;
    s32 fl, near, far, n2, f2, dx, dy;
    u32 *p;

    w1 = SW(0x1C8 + ((w0 >> 22) & 0x3C));
    scale = *(u8 *)SPAD(0x74);
    sh = (w0 >> 28) + scale;
    fogsh = scale + 9;
    w0 = 9 << PSX_TAG_LEN_SHIFT; /* the tag of a POLY_FT4 */
    SW(0x1FC) = nfaces;
    SW(0x158) = w1 & 0xFFFF0000;
    SW(0x15C) = w1 << 16;
    w1 = PSX_TAG_ADDR_MASK; /* the link mask */
    ox = SHL(*(s16 *)SPAD(0x140), scale);
    oy = SHL(*(s16 *)SPAD(0x142), scale);
    oz = SHL(*(s16 *)SPAD(0x144), scale);
    while (nfaces != 0) {
        fl = rec[-1];
        nfaces--;
        if (FL_BIT(fl, 28) && head == 0) {
            rec += 4; /* `continue` passes the step at the loop's end: it is written here too */
            col += 2;
            continue;
        }
        z1 = rec[0];
        wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
        wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
        wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
        wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
        z1 = rec[1];
        wk->v[1][1] = oy - SHL((u8)z1, sh);
        wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
        wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
        wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
        z1 = rec[2];
        wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
        gte_ldv3(wk->v[0]);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 0, __LINE__);
        gte_rtpt();
        wk->v[3][0] = SHL(SB(z1, 1), sh) + ox;
        wk->v[3][1] = oy - SHL(UB(z1, 2), sh);
        wk->v[3][2] = SHL(SB(z1, 3), sh) + oz;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        gte_swc2(24, &opz, 0);
        if (opz <= 0) {
            if (!FL_BIT(fl, 30)) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            opz = -opz;
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2_sxy3_at(p, 8, 0x10, 0x18);
        gte_swc2_sxy3_at(wk->sxy[0], 0, 4, 8);
        gte_lwc2(0, wk->v[3], 0);
        gte_lwc2(1, wk->v[3], 4);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 3, __LINE__);
        gte_rtps();
        wk->code = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p + 8, 0);
        gte_swc2(14, wk->sxy[3], 0);
        gte_swc2_sz4(&z0, &z1, &z2, &z3);
        if (z0 < z1) {
            n2 = z0;
            f2 = z1;
        } else {
            n2 = z1;
            f2 = z0;
        }
        if (z2 < z3) {
            near = z2;
            far = z3;
        } else {
            near = z3;
            far = z2;
        }
        if (n2 < near) {
            near = n2;
        }
        if (far < f2) {
            far = f2;
        }
        if (fl < 0) {
            if (!FL_BIT(fl, 27)) {
                z0 = far;
            }
        } else {
            if (far < 0xC1) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_NEAR, far, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            if FL_BIT(fl, 27) {
                z0 = far - 0x10;
            } else {
                z0 = (far + ((z0 + z1 + z2 + z3) >> 2)) >> 1;
            }
        }
        if (!FL_BIT(fl, 28)) {
            gte_lwc2(6, &wk->code, 0);
            gte_ld_wait();
            gte_dpcs();
            wk->fog = *((u8 *)SPAD(0x100) + (PS1_SRAV(z0, fogsh) & 0x1F)) << 16;
            gte_swc2(22, &wk->code, 0);
        }
        if (fl < 0 && FL_BIT(fl, 27)) {
            z0 = 0x3E80;
        }
        z2 = col[0];
        z3 = col[1];
        PC_HOOK(interp_veil, fl > 0 && !(FL_BIT(fl, 29) && FL_BIT(fl, 24)), FL_BIT(fl, 29));
        if (FL_BIT(fl, 29) && (near >= 0x181 || FL_BIT(fl, 24))) {
            goto draw;
        }
        if (fl > 0 && far < (s32)SW(0x1C0)) {
            if (*(s16 *)SPAD(0x160) < *(s16 *)SPAD(0x164)) {
                n2 = *(s16 *)SPAD(0x160);
                f2 = *(s16 *)SPAD(0x164);
            } else {
                n2 = *(s16 *)SPAD(0x164);
                f2 = *(s16 *)SPAD(0x160);
            }
            if (*(s16 *)SPAD(0x168) < *(s16 *)SPAD(0x16C)) {
                near = *(s16 *)SPAD(0x168);
                far = *(s16 *)SPAD(0x16C);
            } else {
                near = *(s16 *)SPAD(0x16C);
                far = *(s16 *)SPAD(0x168);
            }
            if (n2 < near) {
                near = n2;
            }
            if (far < f2) {
                far = f2;
            }
            if (far >= 0x97 && near < 0xAA) {
                if (*(s16 *)SPAD(0x162) < *(s16 *)SPAD(0x166)) {
                    n2 = *(s16 *)SPAD(0x162);
                    f2 = *(s16 *)SPAD(0x166);
                } else {
                    n2 = *(s16 *)SPAD(0x166);
                    f2 = *(s16 *)SPAD(0x162);
                }
                if (*(s16 *)SPAD(0x16A) < *(s16 *)SPAD(0x16E)) {
                    near = *(s16 *)SPAD(0x16A);
                    far = *(s16 *)SPAD(0x16E);
                } else {
                    near = *(s16 *)SPAD(0x16E);
                    far = *(s16 *)SPAD(0x16A);
                }
                if (n2 < near) {
                    near = n2;
                }
                if (far < f2) {
                    far = f2;
                }
                if (far >= 0x79 && near < 0xA0) {
                    wk->code |= SW(0x7C);
                }
            }
        }
        if (opz < 0x201) {
            goto draw;
        }
        if (opz < 0x801) {
            dx = (wk->sxy[0][0] + wk->sxy[3][0] - wk->sxy[1][0] - wk->sxy[2][0]) >> 1;
            dy = (wk->sxy[0][1] + wk->sxy[3][1] - wk->sxy[1][1] - wk->sxy[2][1]) >> 1;
            if ((u32)(dx + 3) < 7 && (u32)(dy + 3) < 7) {
                goto draw;
            }
        }
        if FL_BIT(fl, 28) {
#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            wk->split_slot = head;
        } else {
            wk->split_slot = SW(0x3C) + ((z0 >> 3) << 2);
        }
        wk->uv[0] = z2;
        wk->uv[1] = z3;
        p = PS1_P(u32, Model_split_quad());
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        goto next;
    draw:
        p[5] = ((u32)z2 >> 16) | wk->tpage;
        p[7] = z3 & 0xFFFF; /* NEEDED: the mask (formlint: without it 7 differing lines, 2072 -> 2068 B) */
        p[9] = (u32)z3 >> 16;
        if FL_BIT(fl, 28) {
            u32 *hp;

            PSX_TAG_WORD(p) = w0; /* the tag is stored before the head is read (0x80025638) */
#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            hp = PS1_P(u32, head);
            setaddr(p, getaddr(hp));
            catPrim(hp, p);
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (z0 >> 3);

            PSX_TAG_WORD(p) = w0 | PSX_TAG_WORD(slot);
            if FL_BIT(fl, 24) { /* no primitive: the slot becomes the head */
                head = SW(0x3C) + ((z0 >> 3) << 2);
                goto next;
            }
            PSX_TAG_WORD(slot) = PS1_A(p) & w1;
        }
        p[3] = (z2 & 0xFFFF) | wk->clut | wk->fog;
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        p[1] = wk->code;
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!FL_BIT(fl, 28)) {
            head = 0;
        }
    next:
        rec += 4;
        col += 2;
    }
}
#undef FL_BIT
#undef SHL
#undef UB
#undef SB
#undef SW
#undef SPAD

void Model_draw_entry_mode2(u8 *pair);

/* Draws selected sections of a mode-2 model block.
 * After loading the header words into scratchpad, chooses two side
 * sections from the first four and always draws the fifth. Draws the
 * sixth when the depth reaches the limit. Model_draw_entry_mode2 draws each section. */
void Model_draw_sections_mode2(u8 *block, s32 depth_limit) {
    u32 entry_offset = block[0] * 4 + 4; /* PS1-layout */

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC); /* PS1-layout */
    block += entry_offset;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x140))) {
        if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
            Model_draw_entry_mode2(block);
            Model_draw_entry_mode2(block + 0x18); /* PS1-layout */
        } else {
            Model_draw_entry_mode2(block + 0x10); /* PS1-layout */
            Model_draw_entry_mode2(block + 0x18); /* PS1-layout */
        }
    } else if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
        Model_draw_entry_mode2(block);
        Model_draw_entry_mode2(block + 8); /* PS1-layout */
    } else {
        Model_draw_entry_mode2(block + 8); /* PS1-layout */
        Model_draw_entry_mode2(block + 0x10); /* PS1-layout */
    }
    Model_draw_entry_mode2(block + 0x20); /* PS1-layout */
    if (*(s32 *)MEMMAP_PTR(SCRATCHPAD(0x1BC)) >= depth_limit) {
        Model_draw_entry_mode2(block + 0x28); /* PS1-layout */
    }
}

/* Load the three words after the header into scratchpad at 0x1C8,
 * then draw the mode-2 pairs at the header's word offset.
 * Draw the first entry before testing the count. */
void Model_draw_block_mode2(u8 *block, s32 depth) {
    u8 *entry;
    /* PS1-layout; reuse the header temporary as the entry counter once both fields are read;
     * NEEDED: one variable for both (a separate counter: 12 differing lines, score 215) */
    u32 header_or_word = *(u32 *)block;
    u32 pair_words = (header_or_word & 0x3F00) >> 7;
    u32 first_offset = (header_or_word & 0xFF) * 4 + 4; /* byte offset of the first entry */

    header_or_word = 0;
    /* PS1-layout: the three words after the head word, at offsets 4, 8 and 0xC */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC);
    entry = block + first_offset;
    do {
        Model_draw_entry_mode2(entry);
        header_or_word += 2;
        entry += 8;
    } while (header_or_word < pair_words);
}

/* m7-fablepass9 (FUNCTIONAL before, 170 differing lines): byte-identical with one marked device, the frame pad. What the form rests on,
 * each read from the asm: the entry's two header words stay in their registers and are reused, the face word for the clut / tpage word and then the
 * link mask, the colour word for the tag (one local each: [M14]); the three-vertex load and the three screen stores are single statements of gte.h
 * (as the original's inline sequences); the early skip of a chained face without a head is a `continue`, which passes the step at the loop's
 * end, so the step is written there too (see docs/hard/hard-m7-fablepass9.md, "A second copy of the loop step"); the PC's test for a chain with no head
 * is PC-only code at a PC_HOOK site. Equivalence test kept: src/pc/functest/Model_draw_entry_mode2.c. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))
#define SHL(v, n) ((s32)PS1_SLLV((u32)(v), n)) /* the asm's sllv: the count comes from data (PS1_SLLV keeps the R3000's low five bits on the PC) */
#define FL_BIT(fl, b) ((s32)((u32)(fl) << (31 - (b))) < 0) /* flag bit b, tested as the asm does: the bit shifted into the sign */

/* Draws the quad faces of one 8-byte entry of the tile map (the entry as in Model_draw_block_mode2: a colour list word and a face list word, whose top bits are the
 * shift / the clut word index and the face count; the clut / tpage word comes from the table Model_draw_block_mode2 filled at scratchpad 0x1C8). The cell origin is the three
 * halfwords at scratchpad 0x140; a face is a flag word and 12 bytes of corner offsets (x / y / z bytes, y subtracted, shifted by the entry's shift plus the
 * scale byte of scratchpad 0x74) with two uv words from the colour list. Per face: RTPT (RTPS for the fourth corner) at scratchpad 0x198, NCLIP (zero drops it;
 * a negative one is the back face: kept only when its nearest depth is over the word at scratchpad 0x1C0 and bit 24 is clear, and then as a fixed dark colour; bit 30 makes either
 * facing count), the corners' screen xy at 0x160 (dropped when no corner and neither diagonal's midpoint is on the 320 x 240 screen), the depth that orders it (bit 31:
 * the deepest corner, else the average of the deepest and the mean unless bit 27 gives the deepest - 0x10; a face not deeper than 0xC0 is dropped, bit 31 not),
 * the DPCS colour with the fog byte from the table at scratchpad 0x100 (a head face only), a tint when a face with flags > 0 nearer than the word at 0x1C0 lies over the
 * screen centre, and then either one POLY_FT4 of 0x28 bytes, or, for a big or skewed one (bit 29 only near), the 3 x 3 split Model_split_quad, linked into the
 * ordering table at depth / 8 (a chained face, bit 28, right after the previous head primitive). Head 0 skips at 0x800259F0; head 1 (no head face drawn yet)
 * still runs culling. The PS1 code would then link through address 1 (0x80026184) or hand slot 1 to Model_split_quad (scratch 0x13C, 0x800260F4): an address
 * error, which the game's data never causes. The PC build skips those two steps of such a face (PC_HOOK(model_chain_no_head), include/pc_hooks.h). */
/* FAKEMATCH(frame-pad, edited body): pad[0..1] are never used: they give the frame's two empty words at sp+0x10 / sp+0x14, which Model_split_quad (this file) has live at the same offsets in its own frame */
void Model_draw_entry_mode2(u8 *pair) {
    QuadWork *wk = SPAD(0x100); /* the asm's base register s0 */
    s32 pad[2]; /* never used: the frame's two words at sp+0x10 / sp+0x14 (the frame-pad device above) */
    s32 opz, z0, z1, z2, z3; /* NCLIP's result and SZ0..SZ3 (z0 then the depth; z1 first holds each corner word, z2 / z3 last the uv words) */
    u32 w1 = ((u32 *)pair)[1]; /* the face list word; then the clut / tpage word; then, ahead of the loop, the link mask (one register in the asm) */
    u32 w0 = ((u32 *)pair)[0]; /* the colour list word; then, ahead of the loop, the tag's length byte in place (9 << 24) */
    u32 nfaces = w1 >> 24;
    s32 *rec = PS1_KUSEG_P(s32, w1 & PSX_TAG_ADDR_MASK) + 1;
    u32 *col = PS1_KUSEG_P(u32, w0 & PSX_TAG_ADDR_MASK);
    s32 scale, sh, fogsh;
    u32 ox, oy, oz; /* the cell origin (scratchpad 0x140..0x144), scaled */
    u32 head = 1;
    s32 fl, near, far, n2, f2, dx, dy;
    u32 *p;

    w1 = ((u32 *)SPAD(0x1C8))[(w0 >> 24) & 0xF];
    scale = *(u8 *)SPAD(0x74);
    sh = (w0 >> 28) + scale;
    fogsh = scale + 9;
    w0 = 9 << PSX_TAG_LEN_SHIFT; /* the tag of a POLY_FT4 */
    SW(0x1FC) = nfaces;
    SW(0x158) = w1 & 0xFFFF0000;
    SW(0x15C) = w1 << 16;
    w1 = PSX_TAG_ADDR_MASK; /* the link mask */
    ox = SHL(*(s16 *)SPAD(0x140), scale);
    oy = SHL(*(s16 *)SPAD(0x142), scale);
    oz = SHL(*(s16 *)SPAD(0x144), scale);
    while (nfaces != 0) {
        fl = rec[-1];
        nfaces--;
        if (FL_BIT(fl, 28) && head == 0) {
            rec += 4; /* `continue` passes the step at the loop's end: it is written here too */
            col += 2;
            continue;
        }
        z1 = rec[0];
        wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
        wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
        wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
        wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
        z1 = rec[1];
        wk->v[1][1] = oy - SHL((u8)z1, sh);
        wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
        wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
        wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
        z1 = rec[2];
        wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
        gte_ldv3(&wk->v);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 0, __LINE__);
        gte_rtpt();
        wk->v[3][0] = SHL(SB(z1, 1), sh) + ox;
        wk->v[3][1] = oy - SHL(UB(z1, 2), sh);
        wk->v[3][2] = SHL(SB(z1, 3), sh) + oz;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        gte_swc2(24, &opz, 0);
        if (opz == 0) {
            PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (u32)col[0], (u32)col[1]);
            goto cull;
        }
        if (opz < 0 && FL_BIT(fl, 30)) {
            opz = (s32)(0u - (u32)opz);
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2_sxy3_at(p, 8, 0x10, 0x18);
        gte_swc2_sxy3_at(&wk->sxy, 0, 4, 8);
        gte_lwc2(0, wk->v[3], 0);
        gte_lwc2(1, wk->v[3], 4);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, rec, 0, 0, sh, 3, __LINE__);
        gte_rtps();
        wk->code = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p + 8, 0);
        gte_swc2(14, wk->sxy[3], 0);
        gte_swc2_sz4(&z0, &z1, &z2, &z3);
        if ((*(u16 *)SPAD(0x160) < 0x140 && *(u16 *)SPAD(0x162) < 0xF0) ||
            (*(u16 *)SPAD(0x164) < 0x140 && *(u16 *)SPAD(0x166) < 0xF0) ||
            (*(u16 *)SPAD(0x168) < 0x140 && *(u16 *)SPAD(0x16A) < 0xF0) ||
            (*(u16 *)SPAD(0x16C) < 0x140 && *(u16 *)SPAD(0x16E) < 0xF0)) {
        } else if ((u32)((*(s16 *)SPAD(0x160) + *(s16 *)SPAD(0x16C)) >> 1) < 0x140 &&
                   (u32)((*(s16 *)SPAD(0x162) + *(s16 *)SPAD(0x16E)) >> 1) < 0xF0) {
        } else if ((u32)((*(s16 *)SPAD(0x164) + *(s16 *)SPAD(0x168)) >> 1) >= 0x140 ||
                   (u32)((*(s16 *)SPAD(0x166) + *(s16 *)SPAD(0x16A)) >> 1) >= 0xF0) {
            PC_HOOK(draw_reject, PC_DRAW_FACE_SCREEN, 0, (u32)col[0], (u32)col[1]);
            goto cull;
        }
        if (z0 < z1) {
            n2 = z0;
            f2 = z1;
        } else {
            n2 = z1;
            f2 = z0;
        }
        if (z2 < z3) {
            near = z2;
            far = z3;
        } else {
            near = z3;
            far = z2;
        }
        if (n2 < near) {
            near = n2;
        }
        if (far < f2) {
            far = f2;
        }
        if (fl < 0) {
            if (!FL_BIT(fl, 27)) {
                z0 = far;
            }
        } else {
            if (far < 0xC1) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_NEAR, far, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            if FL_BIT(fl, 27) {
                z0 = far - 0x10;
            } else {
                z0 = (far + ((z0 + z1 + z2 + z3) >> 2)) >> 1;
            }
        }
        if (!FL_BIT(fl, 28)) {
            gte_lwc2(6, &wk->code, 0);
            gte_ld_wait();
            gte_dpcs();
            wk->fog = *((u8 *)SPAD(0x100) + (PS1_SRAV(z0, fogsh) & 0x1F)) << 16;
            gte_swc2(22, &wk->code, 0);
        }
        if (fl < 0 && FL_BIT(fl, 27)) {
            z0 = 0x3E80;
        }
        z2 = col[0];
        z3 = col[1];
        if (opz < 0) {
            if (!((s32)SW(0x1C0) < near) || FL_BIT(fl, 24)) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (u32)col[0], (u32)col[1]);
                goto cull;
            }
            opz = (s32)(0u - (u32)opz);
            if (!FL_BIT(fl, 30)) {
                wk->code = 0x2C010101;
                z0 = far;
                goto draw;
            }
        }
        PC_HOOK(interp_veil, fl > 0, FL_BIT(fl, 29));
        if (FL_BIT(fl, 29) && near >= 0x181) {
            goto draw;
        }
        if (fl > 0 && far < (s32)SW(0x1C0)) {
            if (*(s16 *)SPAD(0x160) < *(s16 *)SPAD(0x164)) {
                n2 = *(s16 *)SPAD(0x160);
                f2 = *(s16 *)SPAD(0x164);
            } else {
                n2 = *(s16 *)SPAD(0x164);
                f2 = *(s16 *)SPAD(0x160);
            }
            if (*(s16 *)SPAD(0x168) < *(s16 *)SPAD(0x16C)) {
                near = *(s16 *)SPAD(0x168);
                far = *(s16 *)SPAD(0x16C);
            } else {
                near = *(s16 *)SPAD(0x16C);
                far = *(s16 *)SPAD(0x168);
            }
            if (n2 < near) {
                near = n2;
            }
            if (far < f2) {
                far = f2;
            }
            if (far >= 0x97 && near < 0xAA) {
                if (*(s16 *)SPAD(0x162) < *(s16 *)SPAD(0x166)) {
                    n2 = *(s16 *)SPAD(0x162);
                    f2 = *(s16 *)SPAD(0x166);
                } else {
                    n2 = *(s16 *)SPAD(0x166);
                    f2 = *(s16 *)SPAD(0x162);
                }
                if (*(s16 *)SPAD(0x16A) < *(s16 *)SPAD(0x16E)) {
                    near = *(s16 *)SPAD(0x16A);
                    far = *(s16 *)SPAD(0x16E);
                } else {
                    near = *(s16 *)SPAD(0x16E);
                    far = *(s16 *)SPAD(0x16A);
                }
                if (n2 < near) {
                    near = n2;
                }
                if (far < f2) {
                    far = f2;
                }
                if (far >= 0x79 && near < 0xA0) {
                    wk->code |= SW(0x7C);
                }
            }
        }
        if (opz < 0x201) {
            goto draw;
        }
        if (opz < 0x801) {
            dx = (wk->sxy[0][0] + wk->sxy[3][0] - wk->sxy[1][0] - wk->sxy[2][0]) >> 1;
            dy = (wk->sxy[0][1] + wk->sxy[3][1] - wk->sxy[1][1] - wk->sxy[2][1]) >> 1;
            if ((u32)(dx + 3) < 7 && (u32)(dy + 3) < 7) {
                goto draw;
            }
        }
        if FL_BIT(fl, 28) {
#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            wk->split_slot = head;
        } else {
            wk->split_slot = SW(0x3C) + ((u32)(z0 >> 3) << 2);
        }
        wk->uv[0] = z2;
        wk->uv[1] = z3;
        p = PS1_P(u32, Model_split_quad());
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        goto next;
    draw:
        p[5] = ((u32)z2 >> 16) | wk->tpage;
        p[7] = z3 & 0xFFFF; /* NEEDED: the mask (formlint: without it 6 differing lines, 2412 -> 2408 B) */
        p[9] = (u32)z3 >> 16;
        if FL_BIT(fl, 28) {
            u32 *hp;

#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            hp = PS1_P(u32, head);
            PSX_TAG_WORD(p) = w0 | PSX_TAG_WORD(hp);
            PSX_TAG_WORD(hp) = (PS1_A(p) & w1) | w0;
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (z0 >> 3);

            PSX_TAG_WORD(p) = w0 | PSX_TAG_WORD(slot);
            PSX_TAG_WORD(slot) = PS1_A(p) & w1;
        }
        p[3] = (z2 & 0xFFFF) | wk->clut | wk->fog;
        if (!FL_BIT(fl, 28)) {
            head = PS1_A(p);
        }
        p[1] = wk->code;
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!FL_BIT(fl, 28)) {
            head = 0;
        }
    next:
        rec += 4;
        col += 2;
    }
}
#undef FL_BIT
#undef SHL
#undef UB
#undef SB
#undef SW
#undef SPAD

/* Emits a textured grid from scratchpad corners/UVs, links its primitive chain
 * into the scratchpad OT slot, and returns the last quad's PS1 address.
 * The same asm as Model_split_quad, but no caller is known (every entry draw calls Model_split_quad), so the name says only that it is the copy. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* MATCHING since m7-fableswarm1 (FUNCTIONAL before, 13 differing lines): asm-identical to Model_split_quad, and the same statements. Equivalence test kept:
 * src/pc/functest/Model_split_quad_copy.c. An unreferenced copy: no jal and no table word in main or an overlay names it, so the name says only that. */
u32 Model_split_quad_copy(void) {
    SplitWork *work = SPAD(0x100);
    /* VZ0..VZ2 take only the low half of each Z word, leaving halfwords 3, 7 and 11 unused. */
    s16 vectors[12];
    s32 clip_area;
    s32 corner_ax, corner_ay, corner_az, corner_bx, corner_by, corner_bz, corner_cx, corner_cy, corner_cz, corner_dx, corner_dy, corner_dz;
    s32 left_x, left_y, left_z, right_x, right_y, right_z;
    u32 clut_fog, prim_address, last_quad, last_prim;
    u8 *indices;
    s32 list_offset;
    u32 corner0, index0, index1, index2;
    u32 *prim;
    u8 *uv;

    *(u32 *)SPAD(0x150) = *(u32 *)SPAD(0x154) & 0xF7FFFFFF;
    corner_ax = *(s16 *)SPAD(0x198);
    corner_ay = *(s16 *)SPAD(0x19A);
    corner_az = *(s16 *)SPAD(0x19C);
    corner_bx = *(s16 *)SPAD(0x1A0);
    corner_by = *(s16 *)SPAD(0x1A2);
    corner_bz = *(s16 *)SPAD(0x1A4);
    corner_cx = *(s16 *)SPAD(0x1A8);
    corner_cy = *(s16 *)SPAD(0x1AA);
    corner_cz = *(s16 *)SPAD(0x1AC);
    corner_dx = *(s16 *)SPAD(0x1B0);
    corner_dy = *(s16 *)SPAD(0x1B2);
    corner_dz = *(s16 *)SPAD(0x1B4);
    vectors[0] = (corner_ax + corner_bx) >> 1;
    vectors[1] = (corner_ay + corner_by) >> 1;
    vectors[2] = (corner_az + corner_bz) >> 1;
    left_x = (corner_ax + corner_cx) >> 1;
    left_y = (corner_ay + corner_cy) >> 1;
    left_z = (corner_az + corner_cz) >> 1;
    right_x = (corner_dx + corner_bx) >> 1;
    right_y = (corner_dy + corner_by) >> 1;
    right_z = (corner_dz + corner_bz) >> 1;
    vectors[4] = left_x;
    vectors[5] = left_y;
    vectors[6] = left_z;
    vectors[8] = right_x;
    vectors[9] = right_y;
    vectors[10] = right_z;
    PC_HOOK(interp_split);
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    vectors[0] = (left_x + right_x) >> 1;
    vectors[1] = (left_y + right_y) >> 1;
    vectors[2] = (left_z + right_z) >> 1;
    vectors[4] = (corner_dx + corner_cx) >> 1;
    vectors[5] = (corner_dy + corner_cy) >> 1;
    vectors[6] = (corner_dz + corner_cz) >> 1;
    gte_swc2_sxy3(SPAD(0x170), SPAD(0x174), SPAD(0x17C));
    gte_lwc2(0, vectors, 0);
    gte_lwc2(1, vectors, 4);
    gte_lwc2(2, vectors, 8);
    gte_lwc2(3, vectors, 12);
    gte_lwc2(4, vectors, 16);
    gte_lwc2(5, vectors, 20);
    gte_ld_wait();
    gte_rtpt();
    uv = SPAD(0x188);
    /* PS1-layout: the grid's texture bytes from 0x188, a (u, v) pair each: the corners at 0..7, then AB 8, AC 0xA, the centre 0xC, DB 0xE, DC 0x10. */
    uv[8] = (uv[0] + uv[2]) >> 1;
    uv[9] = (uv[1] + uv[3]) >> 1;
    uv[0xA] = (uv[0] + uv[4]) >> 1;
    uv[0xB] = (uv[1] + uv[5]) >> 1;
    uv[0xE] = (uv[2] + uv[6]) >> 1;
    uv[0xF] = (uv[3] + uv[7]) >> 1;
    uv[0x10] = (uv[4] + uv[6]) >> 1; /* the texture bytes of DC: over the low byte of A.x */
    uv[0x11] = (uv[5] + uv[7]) >> 1;
    uv[0xC] = (((uv[0] + uv[2]) >> 1) + ((uv[4] + uv[6]) >> 1)) >> 1;
    uv[0xD] = (((uv[1] + uv[5]) >> 1) + ((uv[3] + uv[7]) >> 1)) >> 1;
    gte_swc2(12, SPAD(0x178), 0);
    gte_swc2(13, SPAD(0x180), 0);
    indices = work->list;
    clut_fog = work->clut | work->fog;
    for (list_offset = 0; list_offset < 16; list_offset += 4) {
        corner0 = indices[list_offset];
        index0 = indices[list_offset + 1];
        index1 = indices[list_offset + 2];
        index2 = indices[list_offset + 3];
        prim_address = *(u32 *)SPAD(0x70);
        *(u32 *)SPAD(0x70) = prim_address + 0x28;
        last_quad = prim_address;
        prim = PS1_P(u32, last_quad);
        catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 9);
        prim[2] = work->sxy[corner0];
        PC_HOOK(precise_copy, &prim[2], &work->sxy[corner0]);
        prim[4] = work->sxy[index0];
        PC_HOOK(precise_copy, &prim[4], &work->sxy[index0]);
        prim[6] = work->sxy[index1];
        PC_HOOK(precise_copy, &prim[6], &work->sxy[index1]);
        prim[8] = work->sxy[index2];
        PC_HOOK(precise_copy, &prim[8], &work->sxy[index2]);
        prim[1] = work->code;
        prim[3] = work->uv[corner0] | clut_fog;
        prim[5] = work->uv[index0] | work->tpage;
        prim[7] = work->uv[index1];
        prim[9] = work->uv[index2];
    }
    last_prim = last_quad;
    list_offset = 16;
    do {
        index0 = indices[list_offset];
        index1 = indices[list_offset + 1];
        index2 = indices[list_offset + 2];
        list_offset += 3;
        gte_mtc2_sxy3(work->sxy[index0], work->sxy[index1], work->sxy[index2]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &clip_area, 0);
        if (clip_area > 0) {
            /* The triangle's address is a local of this block: with the quad loop's address local used again here, 10 lines differ (m7-fableswarm1). */
            u32 tri = *(u32 *)SPAD(0x70);

            *(u32 *)SPAD(0x70) = tri + 0x20;
            last_prim = tri;
            prim = PS1_P(u32, last_prim);
            catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
            prim[2] = work->sxy[index0];
            PC_HOOK(precise_copy, &prim[2], &work->sxy[index0]);
            prim[4] = work->sxy[index1];
            PC_HOOK(precise_copy, &prim[4], &work->sxy[index1]);
            prim[6] = work->sxy[index2];
            PC_HOOK(precise_copy, &prim[6], &work->sxy[index2]);
            prim[1] = work->code3;
            prim[3] = work->uv[index0] | clut_fog;
            prim[5] = work->uv[index1] | work->tpage;
            prim[7] = work->uv[index2];
        }
    } while (list_offset < 28);
    /* PS1-layout: first of the four 0x28-byte quads. */
    addPrims(PS1_P(u32, work->slot), PS1_P(u32, last_quad - 0x78), PS1_P(u32, last_prim));
    return last_quad;
}
#undef SPAD

/* Walks the 64 groups of 32 twelve-byte records at the pointer in scratchpad word 0x4C; block is the 64-word occupancy bitmap, one bit per record
 * (bit 31 of the first word is cleared first, each non-empty word is cleared as it is visited). For every set bit the record's two words are
 * copied to scratchpad 0x140, rotated by the GTE (no translation), the z result scaled down by the byte at scratchpad 0x74 and compared with
 * 0x1C21 / 0xAF1 to pick one of three packed words of the record the third word names (+0x20, +0x1C, +0x18; +0xC more while the halfword at
 * scratchpad 0x146 is zero). Its bit 31 selects the callback of the mode (the table has four code addresses per mode; the second pair is
 * not reached from here), which gets the 24-bit data address and the scaled depth. Test: src/pc/functest/Map_walk_models_mode23.c. */
void Map_walk_models_mode23(void *block, s32 mode) {
    typedef struct {u32 v1, model;} Tail;
    typedef struct {u32 v0; Tail tail;} Record;
    PS1_LAYOUT(Tail, 8);
    PS1_LAYOUT(Record, 12);
    u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
    u32 *bits = block;
    /* The 24 address bits of a packed word, in a register for the whole walk as in the original. Not const: a const local is compiled as
     * the literal, and every measured form with the literal is 18 lines off or more ([M20]). Set once, below the first word's clear. */
    u32 address_mask;
    /* The callback table, set once here as the original holds its address in its own register (lui/addiu v0 at 0x800267D8) ahead of the
     * record pointer, up to the mode's row below (no call between; [M14]). */
    u32 *handlers = Model_draw_mode_handlers;
    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
    u32 *fns;
    Record *end;

    bits[0] &= 0x7FFFFFFF;
    address_mask = PSX_TAG_ADDR_MASK;
    fns = &handlers[mode * 4];
    end = rec + 2048;
    do {
        s32 word = bits[0];

        if (word != 0) {
            Record *group_end;

            bits[0] = 0;
            group_end = rec + 32;
            do {
                if (word < 0) {
                    Tail *tail = &rec->tail;
                    u32 model = tail->model & address_mask;
                    s32 out[3];
                    u32 entry; /* the address of the packed word chosen below, then that word: one variable, as the original has both in v1 */

                    spad[0x10] = rec->v0;
                    spad[0x11] = tail->v1;
                    gte_ldv0(&spad[0x10]);
                    gte_ld_wait();
                    gte_mvmva(1, 0, 0, 0, 0);
                    gte_swc2_mac(out);
                    out[2] >>= PS1_SHIFT_COUNT(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
                    PC_HOOK(draw_source, PC_DRAW_MODEL, rec, out[2]);
                    if (out[2] >= 0x1C21) {
                        entry = model + 0x20; /* PS1-layout */
                    } else if (out[2] >= 0xAF1) {
                        entry = model + 0x1C; /* PS1-layout */
                    } else {
                        entry = model + 0x18; /* PS1-layout */
                    }
                    if (((u16 *)spad)[0x23] == 0) {
                        entry += 0xC; /* PS1-layout: the second bank, three words on */
                    }
                    entry = *PS1_KUSEG_P(u32, entry);
                    PS1_FN(ModelFn, fns[entry >> 31])(PS1_KUSEG_P(u8, entry & address_mask), out[2]);
                }
                word = (u32)word << 1;
                rec++;
            } while (rec < group_end);
        } else {
            rec += 32;
        }
        bits++;
    } while (rec < end);
}

void Model_draw_entry_mode3(u8 *pair);

/* Draws selected sections of a mode-3 model block.
 * After loading the header words into scratchpad, chooses two side
 * sections from the first four and always draws the fifth. Draws the
 * sixth when the depth reaches the limit. Model_draw_entry_mode3 draws each section. */
void Model_draw_sections_mode3(u8 *block, s32 depth_limit) {
    u32 entry_offset = block[0] * 4 + 4; /* PS1-layout */

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC); /* PS1-layout */
    block += entry_offset;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x140))) {
        if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
            Model_draw_entry_mode3(block);
            Model_draw_entry_mode3(block + 0x18); /* PS1-layout */
        } else {
            Model_draw_entry_mode3(block + 0x10); /* PS1-layout */
            Model_draw_entry_mode3(block + 0x18); /* PS1-layout */
        }
    } else if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x144))) {
        Model_draw_entry_mode3(block);
        Model_draw_entry_mode3(block + 8); /* PS1-layout */
    } else {
        Model_draw_entry_mode3(block + 8); /* PS1-layout */
        Model_draw_entry_mode3(block + 0x10); /* PS1-layout */
    }
    Model_draw_entry_mode3(block + 0x20); /* PS1-layout */
    if (*(s32 *)MEMMAP_PTR(SCRATCHPAD(0x1BC)) >= depth_limit) {
        Model_draw_entry_mode3(block + 0x28); /* PS1-layout */
    }
}

/* Load the three words after the header into scratchpad at 0x1C8,
 * then draw the mode-3 pairs at the header's word offset.
 * Draw the first entry before testing the count. */
void Model_draw_block_mode3(u8 *block, s32 depth) {
    u32 header_or_word = *(u32 *)block;
    u32 pair_words = (header_or_word & 0x3F00) >> 7;
    u32 first_offset = (header_or_word & 0xFF) * 4;
    u8 *entry;

    header_or_word = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(block + 4); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(block + 8); /* PS1-layout */
    entry = block + (first_offset + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(block + 0xC); /* PS1-layout */
    do {
        Model_draw_entry_mode3(entry);
        header_or_word += 2;
        entry += 8; /* PS1-layout: the 8-byte entries of the block's list */
    } while (header_or_word < pair_words);
}

/* Draws the packed face/UV entry used by Model_draw_sections_mode3 and Model_draw_block_mode3.
 * Reads scratchpad projection/fog state; writes quad primitives and OT links,
 * calling Model_split_quad for subdivision. The face draw of mode 3 (twin of Model_draw_entry_mode0). */
/* m7-fablepass9 (FUNCTIONAL before, 199 differing lines): byte-identical with one marked device, the frame pad. The asm is Model_draw_entry_mode0's and so is the form. What the form rests on,
 * each read from the asm: the entry's two header words stay in their registers and are reused, the face word for the clut / tpage word and then the
 * link mask, the colour word for the tag (one local each: [M14]); the three-vertex load and the three screen stores are single statements of gte.h
 * (as the original's inline sequences); the early skip of a chained face without a head is a `continue`, which passes the step at the loop's
 * end, so the step is written there too (see docs/hard/hard-m7-fablepass9.md, "A second copy of the loop step"); the PC's test for a chain with no head
 * is PC-only code at a PC_HOOK site. Equivalence test kept: src/pc/functest/Model_draw_entry_mode3.c. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))
#define SHL(v, n) PS1_SLLV((u32)(v), n) /* the asm's sllv: the count comes from data (PS1_SLLV keeps the R3000's low five bits on the PC); unsigned, so the corner sums wrap */
#define FL_BIT(fl, b) ((s32)((u32)(fl) << (31 - (b))) < 0) /* flag bit b, tested as the asm does: the bit shifted into the sign */
/* A chained face with no head face drawn yet (head 1) still runs culling; the PS1 code would then link through address 1 or hand slot 1 to
 * Model_split_quad (an address error the game's data never causes), and the PC build skips those two steps (PC_HOOK(model_chain_no_head)). */
/* FAKEMATCH(frame-pad, edited body): pad[0..1] are never used: they give the frame's two empty words at sp+0x10 / sp+0x14, which Model_split_quad (this file) has live at the same offsets in its own frame */
void Model_draw_entry_mode3(u8 *pair) {
    QuadWork *work = SPAD(0x100); /* the asm's base register s0 */
    s32 pad[2]; /* never used: the frame's two words at sp+0x10 / sp+0x14 (the frame-pad device above) */
    s32 clip_area, depth_or_sz0, corner_or_sz1, uv_or_sz2, uv_or_sz3; /* NCLIP's result and SZ0..SZ3 (depth_or_sz0 then the depth; corner_or_sz1 first holds each corner word, uv_or_sz2 / uv_or_sz3 last the uv words) */
    u32 word1 = ((u32 *)pair)[1]; /* the face list word; then the clut / tpage word; then, ahead of the loop, the link mask (one register in the asm) */
    u32 word0 = ((u32 *)pair)[0]; /* the colour list word; then, ahead of the loop, the tag's length byte in place (9 << 24) */
    u32 faces_left = word1 >> 24;
    s32 *face = PS1_KUSEG_P(s32, word1 & PSX_TAG_ADDR_MASK) + 1;
    u32 *uv_words = PS1_KUSEG_P(u32, word0 & PSX_TAG_ADDR_MASK);
    s32 cell_shift, vertex_shift, fog_shift;
    s32 origin_x, origin_y, origin_z; /* the cell origin (scratchpad 0x140..0x144), scaled */
    u32 chain_head = 1;
    s32 flags, near_depth, far_depth, pair_near, pair_far, bend_x, bend_y;
    u32 *prim;

    word1 = SW(0x1C8 + ((word0 >> 22) & 0x3C));
    cell_shift = *(u8 *)SPAD(0x74);
    vertex_shift = (word0 >> 28) + cell_shift;
    fog_shift = cell_shift + 9;
    word0 = 9 << PSX_TAG_LEN_SHIFT; /* the tag of a POLY_FT4 */
    SW(0x1FC) = faces_left;
    SW(0x158) = word1 & 0xFFFF0000;
    SW(0x15C) = word1 << 16;
    word1 = PSX_TAG_ADDR_MASK; /* the link mask */
    origin_x = SHL(*(s16 *)SPAD(0x140), cell_shift);
    origin_y = SHL(*(s16 *)SPAD(0x142), cell_shift);
    origin_z = SHL(*(s16 *)SPAD(0x144), cell_shift);
    while (faces_left != 0) {
        flags = face[-1];
        faces_left--;
        if (FL_BIT(flags, 28) && chain_head == 0) {
            face += 4; /* `continue` passes the step at the loop's end: it is written here too */
            uv_words += 2;
            continue;
        }
        corner_or_sz1 = face[0];
        work->v[0][0] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_x;
        work->v[0][1] = origin_y - SHL(UB(corner_or_sz1, 1), vertex_shift);
        work->v[0][2] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_z;
        work->v[1][0] = SHL(SB(corner_or_sz1, 3), vertex_shift) + origin_x;
        corner_or_sz1 = face[1];
        work->v[1][1] = origin_y - SHL((u8)corner_or_sz1, vertex_shift);
        work->v[1][2] = SHL(SB(corner_or_sz1, 1), vertex_shift) + origin_z;
        work->v[2][0] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_x;
        work->v[2][1] = origin_y - SHL(UB(corner_or_sz1, 3), vertex_shift);
        corner_or_sz1 = face[2];
        work->v[2][2] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_z;
        gte_ldv3(work->v[0]);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, face, 0, 0, vertex_shift, 0, __LINE__);
        gte_rtpt();
        work->v[3][0] = SHL(SB(corner_or_sz1, 1), vertex_shift) + origin_x;
        work->v[3][1] = origin_y - SHL(UB(corner_or_sz1, 2), vertex_shift);
        work->v[3][2] = SHL(SB(corner_or_sz1, 3), vertex_shift) + origin_z;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = flags;
        gte_swc2(24, &clip_area, 0);
        if (clip_area <= 0) {
            if (!FL_BIT(flags, 30)) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_CULL, 0, (u32)uv_words[0], (u32)uv_words[1]);
                goto cull;
            }
            clip_area = -clip_area;
        }
        prim = PS1_P(u32, SW(0x70));
        gte_swc2_sxy3_at(prim, 8, 0x10, 0x18);
        gte_swc2_sxy3_at(work->sxy[0], 0, 4, 8);
        gte_lwc2(0, work->v[3], 0);
        gte_lwc2(1, work->v[3], 4);
        gte_ld_wait();
        PC_HOOK(interp_tile, pair, face, 0, 0, vertex_shift, 3, __LINE__);
        gte_rtps();
        work->code = (flags & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, prim + 8, 0);
        gte_swc2(14, work->sxy[3], 0);
        gte_swc2_sz4(&depth_or_sz0, &corner_or_sz1, &uv_or_sz2, &uv_or_sz3);
        if ((*(u16 *)SPAD(0x160) < 0x140 && *(u16 *)SPAD(0x162) < 0xF0) ||
            (*(u16 *)SPAD(0x164) < 0x140 && *(u16 *)SPAD(0x166) < 0xF0) ||
            (*(u16 *)SPAD(0x168) < 0x140 && *(u16 *)SPAD(0x16A) < 0xF0) ||
            (*(u16 *)SPAD(0x16C) < 0x140 && *(u16 *)SPAD(0x16E) < 0xF0)) {
        } else if ((u32)((*(s16 *)SPAD(0x160) + *(s16 *)SPAD(0x16C)) >> 1) < 0x140 &&
                   (u32)((*(s16 *)SPAD(0x162) + *(s16 *)SPAD(0x16E)) >> 1) < 0xF0) {
        } else if ((u32)((*(s16 *)SPAD(0x164) + *(s16 *)SPAD(0x168)) >> 1) >= 0x140 ||
                   (u32)((*(s16 *)SPAD(0x166) + *(s16 *)SPAD(0x16A)) >> 1) >= 0xF0) {
            PC_HOOK(draw_reject, PC_DRAW_FACE_SCREEN, 0, (u32)uv_words[0], (u32)uv_words[1]);
            goto cull;
        }
        if (depth_or_sz0 < corner_or_sz1) {
            pair_near = depth_or_sz0;
            pair_far = corner_or_sz1;
        } else {
            pair_near = corner_or_sz1;
            pair_far = depth_or_sz0;
        }
        if (uv_or_sz2 < uv_or_sz3) {
            near_depth = uv_or_sz2;
            far_depth = uv_or_sz3;
        } else {
            near_depth = uv_or_sz3;
            far_depth = uv_or_sz2;
        }
        if (pair_near < near_depth) {
            near_depth = pair_near;
        }
        if (far_depth < pair_far) {
            far_depth = pair_far;
        }
        if (flags < 0) {
            if (!FL_BIT(flags, 27)) {
                depth_or_sz0 = far_depth;
            }
        } else {
            if (far_depth < 0xC1) {
                PC_HOOK(draw_reject, PC_DRAW_FACE_NEAR, far_depth, (u32)uv_words[0], (u32)uv_words[1]);
                goto cull;
            }
            if FL_BIT(flags, 27) {
                depth_or_sz0 = far_depth - 0x10;
            } else {
                depth_or_sz0 = (far_depth + ((depth_or_sz0 + corner_or_sz1 + uv_or_sz2 + uv_or_sz3) >> 2)) >> 1;
            }
        }
        if (!FL_BIT(flags, 28)) {
            gte_lwc2(6, &work->code, 0);
            gte_ld_wait();
            gte_dpcs();
            work->fog = *((u8 *)SPAD(0x100) + (PS1_SRAV(depth_or_sz0, fog_shift) & 0x1F)) << 16;
            gte_swc2(22, &work->code, 0);
        }
        if (flags < 0 && FL_BIT(flags, 27)) {
            depth_or_sz0 = 0x3E80;
        }
        uv_or_sz2 = uv_words[0];
        uv_or_sz3 = uv_words[1];
        if (FL_BIT(flags, 29) && near_depth >= 0x181) {
            goto draw;
        }
        if (clip_area < 0x201) {
            goto draw;
        }
        if (clip_area < 0x801) {
            bend_x = (work->sxy[0][0] + work->sxy[3][0] - work->sxy[1][0] - work->sxy[2][0]) >> 1;
            bend_y = (work->sxy[0][1] + work->sxy[3][1] - work->sxy[1][1] - work->sxy[2][1]) >> 1;
            if ((u32)(bend_x + 3) < 7 && (u32)(bend_y + 3) < 7) {
                goto draw;
            }
        }
        if FL_BIT(flags, 28) {
#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, chain_head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            work->split_slot = chain_head;
        } else {
            work->split_slot = SW(0x3C) + ((depth_or_sz0 >> 3) << 2);
        }
        work->uv[0] = uv_or_sz2;
        work->uv[1] = uv_or_sz3;
        prim = PS1_P(u32, Model_split_quad());
        if (!FL_BIT(flags, 28)) {
            chain_head = PS1_A(prim);
        }
        goto next;
    draw:
        prim[5] = ((u32)uv_or_sz2 >> 16) | work->tpage;
        prim[7] = uv_or_sz3 & 0xFFFF; /* NEEDED: the mask (formlint: without it 6 differing lines, 1988 -> 1984 B) */
        prim[9] = (u32)uv_or_sz3 >> 16;
        if FL_BIT(flags, 28) {
            u32 *previous_prim;

#ifdef VERSION_PC
            if (PC_HOOK(model_chain_no_head, chain_head)) { /* the PS1 code has no such test: see the comment above the function */
                goto next;
            }
#endif
            previous_prim = PS1_P(u32, chain_head);
            PSX_TAG_WORD(prim) = word0 | PSX_TAG_WORD(previous_prim);
            PSX_TAG_WORD(previous_prim) = (PS1_A(prim) & word1) | word0;
        } else {
            u32 *ot_slot = PS1_P(u32, SW(0x3C)) + (depth_or_sz0 >> 3);

            PSX_TAG_WORD(prim) = word0 | PSX_TAG_WORD(ot_slot);
            PSX_TAG_WORD(ot_slot) = PS1_A(prim) & word1;
        }
        prim[3] = (uv_or_sz2 & 0xFFFF) | work->clut | work->fog;
        if (!FL_BIT(flags, 28)) {
            chain_head = PS1_A(prim);
        }
        prim[1] = work->code;
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!FL_BIT(flags, 28)) {
            chain_head = 0;
        }
    next:
        face += 4;
        uv_words += 2;
    }
}
#undef FL_BIT
#undef SHL
#undef UB
#undef SB
#undef SW
#undef SPAD

/* Does nothing. */
void func_800272C8(void) {
}

/* Scene_draw_step's radial mesh. Allocates eleven rings of sixteen textured quads from the packet cursor.
 * Projects radial coordinates through the sine/direction tables; only
 * packets with every UV below 256 are linked to the active ordering table. */
extern s16 D_800BAEB8[], D_800BBD00[];
/* FAKEMATCH(ps1-split, parked-const, edited body): two packet header word stores (R1, 2026-11-19) and a UV bound parked in both page arms (D4, 2026-11-04; literal: 24 lines off). */
void Effect_draw_radial_mesh(s32 x, s32 y, s32 w, s32 h) {
    s32 dir_x = 4096, dir_y = 0;
    u32 increment = 0, radius = 0, linear = 0;
    s32 accumulated;
    u32 delta = (u32)h - (u32)w;
    accumulated = 0;
    do {
        u32 previous_radius = radius, previous_linear, j;
        u32 phase = accumulated + increment;
        radius = (u32)((s32)((u32)rsin(phase) * delta) >> 12) + (u32)w;
        previous_linear = linear;
        linear = (u32)((s32)(phase * delta) >> 10) + (u32)w;
        for (j = 0; j < 16; j++) {
            s32 old_x = dir_x, old_y = dir_y;
            u32 *cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
            u32 address = *cursor;
            POLY_FT4 *packet;
            u32 uv, offset, page_width;
            *cursor = address + sizeof(*packet);
            packet = PS1_P(POLY_FT4, address);
            PS1_SET_TAG_WORD(packet->tag, 0x09000000);
            PS1_SET_BYTE_QUAD_WORD(packet->r0, packet->g0, packet->b0, packet->code, 0x2C808080);
            dir_x = D_800BAEB8[j * 4];
            dir_y = D_800BBD00[j * 4];

            packet->x0 = (u32)((s32)((u32)old_x * previous_radius) >> 12) + (u32)x;
            packet->y0 = (u32)((s32)((u32)old_y * previous_radius) >> 12) + (u32)y;
            packet->x1 = (u32)((s32)((u32)dir_x * previous_radius) >> 12) + (u32)x;
            packet->y1 = (u32)((s32)((u32)dir_y * previous_radius) >> 12) + (u32)y;
            packet->x2 = (u32)((s32)((u32)old_x * radius) >> 12) + (u32)x;
            packet->y2 = (u32)((s32)((u32)old_y * radius) >> 12) + (u32)y;
            packet->x3 = (u32)((s32)((u32)dir_x * radius) >> 12) + (u32)x;
            packet->y3 = (u32)((s32)((u32)dir_y * radius) >> 12) + (u32)y;
            if (packet->x0 < 160) {
                offset = 0;
                page_width = 256;
                packet->tpage = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x100;
            } else {
                offset = 64;
                page_width = 256;
                packet->tpage = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x101;
            }
            uv = (u32)((s32)((u32)old_x * previous_linear) >> 12) + (u32)x - offset;
            if (uv >= page_width) continue;
            packet->u0 = uv;
            uv = (u32)((s32)((u32)old_y * previous_linear) >> 12) + (u32)y;
            if (uv >= page_width) continue;
            packet->v0 = uv;
            uv = (u32)((s32)((u32)dir_x * previous_linear) >> 12) + (u32)x - offset;
            if (uv >= page_width) continue;
            packet->u1 = uv;
            uv = (u32)((s32)((u32)dir_y * previous_linear) >> 12) + (u32)y;
            if (uv >= page_width) continue;
            packet->v1 = uv;
            uv = (u32)((s32)((u32)old_x * linear) >> 12) + (u32)x - offset;
            if (uv >= page_width) continue;
            packet->u2 = uv;
            uv = (u32)((s32)((u32)old_y * linear) >> 12) + (u32)y;
            if (uv >= page_width) continue;
            packet->v2 = uv;
            uv = (u32)((s32)((u32)dir_x * linear) >> 12) + (u32)x - offset;
            if (uv >= page_width) continue;
            packet->u3 = uv;
            uv = (u32)((s32)((u32)dir_y * linear) >> 12) + (u32)y;
            if (uv >= page_width) continue;
            packet->v3 = uv;
            {
                u32 *slot = PS1_P(u32, D_80098934[0]) + 30;
                addPrim(slot, packet);
            }
        }
        increment += 16;
        accumulated += increment;
    } while (accumulated < 1024);
}

/* Test: src/pc/functest/Actor_draw_all.c models the assembly calls and RAM. The timer word is reached through PS1_DRAW_TIMER_LAST() throughout: the original
 * holds its address in $s0 as a numeric constant (`lui` / `ori`) for all ten accesses (docs/hard/hard-m7-fablepass3.md, row F043). */
extern u8 D_800B57A4[]; /* Player_work: the two players' records (PS1-layout) */
extern u32 Player0_ordering_tables[], Player1_ordering_tables[]; /* ordering tables, two buffers of 0x800 bytes each */
extern s32 Draw_timer_last[], Draw_elapsed_tiles_or_sprites[], Draw_elapsed_models_or_shadows[], Draw_elapsed_pools_10C[], Draw_elapsed_pool48_or_nearobj_pick[], Draw_elapsed_pool50_or_nearobj_total[];
s32 Player_draw_prepare(void *player, u32 *ot);
void Shadow_draw_queue(void);
void Effect_draw_queued_sprites(void);
void Actor_draw_pools_10C(void);
void Actor_draw_pool_48(void);
void Actor_draw_pool_50(void);

/* Unless Frame_skip_scene_draw is set: for each of the two players' records whose flag byte (+0) and mask byte (+6) both have bit 1 set, calls
 * Player_draw_prepare with the record and the ordering table of the current buffer (scratchpad byte 0 selects the 0x800-byte half of Player0_ordering_tables /
 * Player1_ordering_tables) and, when it returns nonzero, Player_draw_mesh_parts with the record and the freshly selected ordering table. Then runs the five step routines Actor_draw_pools_10C, Actor_draw_pool_48,
 * Actor_draw_pool_50, Shadow_draw_queue and Effect_draw_queued_sprites, storing the frame counts each took (VSync(1) differences, low 16 bits) in Draw_elapsed_pools_10C, BF4,
 * BF8, BEC and BE8; Draw_timer_last holds the last reading. */
/* FAKEMATCH(ps1-split, frame-pad, edited body): the timer word through PS1_DRAW_TIMER_LAST in all ten accesses ([M27] exception FP6S-Q1 (a), user 2026-12-03; refused by hand 2026-11-04); the unused pad[8] gives the original's 40 B frame (sp+16..23 unused; no C function of this file has that slot; refused 2026-11-04, 2026-11-07: same-file sibling only). Functest Actor_draw_all. */
void Actor_draw_all(void) {
    PL_WORK *pl;
    /* unused frame slot shared with the sibling functions Model_draw_block_mode1, func_80015428 and func_80017ED0 (their asm): the same 40 B frame,
     * unused local area sp+16..23 */
    u8 pad[8];

    if (Frame_skip_scene_draw[0] != 0) {
        return;
    }
    pl = PS1_P(PL_WORK, PS1_A(Player_work));
    if (((s8)pl->f00 & pl->f06 & 2) != 0) {
        if (Player_draw_prepare(pl, Player0_ordering_tables + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9)) != 0) {
            Player_draw_mesh_parts((u8 *)pl, Player0_ordering_tables + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9));
        }
    }
    pl = PS1_P(PL_WORK, PS1_A(D_800B57A4));
    if (((s8)pl->f00 & pl->f06 & 2) != 0) {
        if (Player_draw_prepare(pl, Player1_ordering_tables + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9)) != 0) {
            Player_draw_mesh_parts((u8 *)pl, Player1_ordering_tables + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9));
        }
    }
    /* each elapsed count below keeps the original's `andi` mask (formlint: without any one of the five, 9 differing lines, 500 -> 496 B) */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Actor_draw_pools_10C();
    Draw_elapsed_pools_10C[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed: 9 lines, 500 -> 496 B */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Actor_draw_pool_48();
    Draw_elapsed_pool48_or_nearobj_pick[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed: 9 lines, 500 -> 496 B */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Actor_draw_pool_50();
    Draw_elapsed_pool50_or_nearobj_total[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed: 9 lines, 500 -> 496 B */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Shadow_draw_queue();
    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed: 9 lines, 500 -> 496 B */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    Effect_draw_queued_sprites();
    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed: 9 lines, 500 -> 496 B */
}

extern s32 Draw_ot_bias; /* the ordering-table index bias (Player_draw_prepare sets it) */
#ifdef NON_MATCHING
/* Shared by the mesh drawing functions Mesh_draw_gouraud_tris and Mesh_draw_gouraud_quads and their caller Player_draw_mesh_parts (below). */
PS1_LAYOUT(SVECTOR, 8);

#endif

/* Equivalence test: src/pc/functest/Player_draw_mesh_parts.c. The original is C over Psy-Q-style inline sequences (the matrix by gte_ctc2_rt, the product one
 * column at a time by gte_mtc2_ircol / gte_mfc2_ircol, the translation by gte_ctc2_tr). The original's frame is 0x10 bytes larger, with 16 bytes below
 * v that nothing reads or writes: the unused `pad[4]` declared before v gives them (docs/hard/hard-m7-lane6.md, docs/hard/hard-m7-frc4.md). */
extern u32 Player_mesh_row_addresses[][5]; /* three rows of five primitive-buffer addresses */
extern u8 Player_mesh_row_counts[][5]; /* three rows of five counts (then a pad byte) */
extern u8 Player_mesh_part_indices[];    /* the part indices, consumed in order across the rows */
PS1_LAYOUT(MATRIX, 32);

/* Picks a draw row from the player's flags at +0x170 and +0x171. Each of its
 * five groups supplies a mesh count and buffer, while the part index stream
 * runs across all five groups. Composes each part's rotation and translation
 * with the parent transform, then queues its Gouraud triangles and quads. */
#define PAR ((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0x08))) /* the parent's matrix */
#define OUT ((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0))) /* the part's matrix */
#define CUR (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE8)))   /* the primitive-buffer address */
/* FAKEMATCH(frame-pad, edited body): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x10..0x1F; its sibling Contact_carry_position is in another file (refused 2026-11-07) */
void Player_draw_mesh_parts(u8 *pl, u32 *ot) {
    s32 row, k, i, n, j;
    s32 pad[4]; /* never read or written: the frame bytes sp+0x10..0x1F */
    s32 v[3];

    /* PS1-layout: the signed flag bytes at 0x171 and 0x170 */
    if (((s8 *)pl)[0x171] == 0) {
        row = 0;
    } else if (((s8 *)pl)[0x170] == 0) { /* PS1-layout */
        row = 2;
    } else {
        row = 1;
    }
    for (k = 0, j = 0; k < 5; k++) {
        n = Player_mesh_row_counts[row][k];
        CUR = Player_mesh_row_addresses[row][k];
        for (i = 0; i < n; i++) {
            /* the product with the part's matrix, one column (byte offset c) at a time */
            /* PS1-layout: pl + 0x1C8, the parts' matrices; byte offsets 0, 2, 4 of a matrix, its columns */
#define MUL_COLUMN(c) \
    gte_mtc2_ircol((u8 *)((MATRIX *)(pl + 0x1C8) + Player_mesh_part_indices[j]) + (c)); \
    gte_ld_wait(); \
    gte_mvmva(1, 0, 3, 3, 0); \
    gte_mfc2_ircol((u8 *)OUT + (c))
            gte_ctc2_rt(PAR);
            MUL_COLUMN(0);
            MUL_COLUMN(2);
            MUL_COLUMN(4);
#undef MUL_COLUMN
            gte_ctc2_rt(PAR);
            gte_ldv0((SVECTOR *)(pl + 0x3A8) + Player_mesh_part_indices[j]); /* PS1-layout */
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 3, 0);
            gte_swc2_mac(v);
            OUT->t[0] = PAR->t[0] + v[0];
            OUT->t[1] = PAR->t[1] + v[1];
            OUT->t[2] = PAR->t[2] + v[2];
            PC_HOOK(key_draw, 1, pl, j, Player_mesh_part_indices[j], PS1_P(MeshHdr, CUR)->verts, OUT);
            gte_ctc2_rt(OUT);
            gte_ctc2_tr(OUT);
            j++;
            Mesh_draw_gouraud_tris(PS1_P(MeshHdr, CUR), ot, &PS1_P(MeshHdr, CUR)->verts);
            Mesh_draw_gouraud_quads(PS1_P(MeshHdr, CUR), ot, &PS1_P(MeshHdr, CUR)->verts);
            PC_HOOK(key_end);
            CUR += 0x10;
        }
    }
}
#undef PAR
#undef OUT
#undef CUR

/* Projects and queues the mesh's Gouraud triangles for the current buffer: the vertex table is the word at *verts (an address of 0 reads low RAM on the
 * console, as the first record's RTPT does for an empty list: `PS1_KUSEG_P` translates that address on the PC). Every record's three vertices go through
 * RTPT (the first record's before the count is looked at); a triangle whose NCLIP result is positive gets its three screen points stored, its second colour
 * word's bits 16 to 18 replaced by the fog word (scratchpad 0xE0), the average depth (AVSZ3) minus Draw_ot_bias as the index into `ot`, the length 7 and the
 * old entry's word in the tag, becomes the entry, and its first colour word is the colour word at scratchpad 0xE4. */
/* FAKEMATCH(ps1-split, edited body): the scratchpad's colour and fog words through PS1_GET_SCRATCH_WORD (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); the mesh's header and its triangle list are walked as words, the cursor form of Tile_draw (fsw1-W5). Functest src/pc/functest/Mesh_draw_gouraud_tris.c. */
void Mesh_draw_gouraud_tris(void *mesh, u32 *ot, u32 *verts) {
    /* PS1-layout: p is first the mesh header as words (MeshHdr; the caller passes it typed), then the packet being drawn; the triangle list as words,
     * MESH_TRI_REC_WORDS a record (MeshTriRec); corner_word stands on a record's index word and p on its packet of the current buffer, two cursors of
     * one stride, as the original's are (it moves the header's address into the packet cursor's register on entry) */
    u32 *p = mesh;
    u32 *list = PS1_KUSEG_P(u32, p[MESH_HDR_TRIS_WORD]);
    s32 n = p[MESH_HDR_COUNTS_WORD] & 0xFF; /* the triangle count, the word's low byte (one lbu in the asm) */
    SVECTOR *vertex = PS1_KUSEG_P(SVECTOR, *verts);
    u32 *corner_word = list + MESH_TRI_IDX_WORD;
    u32 corners;
    u32 rgb0;
    u32 addr_mask, len; /* not const: the asm holds each in its own register through the loop */
    u32 addr;
    s32 nclip, otz;

    p = list + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * MESH_TRI_PRIM_WORDS;
    corners = *corner_word;
    gte_ldv3p(&vertex[corners & 0xFF], &vertex[(corners & 0xFF00) >> 8], &vertex[(corners & 0xFF0000) >> 16]);
    gte_rtpt_wait();
    addr_mask = PSX_TAG_ADDR_MASK;
    rgb0 = PS1_GET_SCRATCH_WORD(0xE4);
    len = 7u << PSX_TAG_LEN_SHIFT;
    while (n != 0) {
        corners = *corner_word;
        gte_ldv3p(&vertex[corners & 0xFF], &vertex[(corners & 0xFF00) >> 8], &vertex[(corners & 0xFF0000) >> 16]);
        gte_rtpt_wait();
        gte_nclip_wait();
        n--;
        gte_swc2(24, &nclip, 0);
        if (nclip > 0) {
            gte_swc2_sxy3_at(p, MESH_TRI_XY0_WORD * 4, MESH_TRI_XY1_WORD * 4, MESH_TRI_XY2_WORD * 4);
            gte_avsz3_wait();
            p[MESH_TRI_RGB1_WORD] = (p[MESH_TRI_RGB1_WORD] & 0xFFF8FFFF) | PS1_GET_SCRATCH_WORD(0xE0);
            gte_swc2(7, &otz, 0);
            p[MESH_TRI_TAG_WORD] = len | ot[otz - Draw_ot_bias];
            PS1_ORDER(); /* the bias is loaded again: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
            addr = PS1_A(p); /* the packet's address */
            ot[otz - Draw_ot_bias] = addr & addr_mask;
            p[MESH_TRI_RGB0_WORD] = rgb0;
        }
        corner_word += MESH_TRI_REC_WORDS;
        p += MESH_TRI_REC_WORDS;
    }
}

/* As Mesh_draw_gouraud_tris for the mesh's Gouraud quads (the list at +8, the count at +1): the fourth vertex (byte 3 of the index word) goes through RTPS after the
 * first three, its screen point is stored too, the depth is AVSZ4 and the length 9; the first colour word is the colour word at scratchpad 0xE4 with 0x08000000
 * or'ed in (the quad code). */
/* FAKEMATCH(ps1-split, edited body): the scratchpad's colour and fog words through PS1_GET_SCRATCH_WORD (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); the mesh's header and its quad list are walked as words, the cursor form of Mesh_draw_gouraud_tris (GW-Q1 (a), orchestrator 2026-12-06 on that precedent). Functest src/pc/functest/Mesh_draw_gouraud_quads.c. */
void Mesh_draw_gouraud_quads(void *mesh, u32 *ot, u32 *verts) {
    /* PS1-layout: p is first the mesh header as words (MeshHdr; the caller passes it typed), then the packet being drawn; the quad list as words,
     * MESH_QUAD_REC_WORDS a record (MeshQuadRec); corner_word stands on a record's index word and p on its packet of the current buffer, two cursors of
     * one stride, as the original's are (it moves the header's address into the packet cursor's register on entry) */
    u32 *p = mesh;
    u32 *list = PS1_KUSEG_P(u32, p[MESH_HDR_QUADS_WORD]);
    s32 n = (p[MESH_HDR_COUNTS_WORD] >> 8) & 0xFF; /* the quad count, the word's second byte (one lbu at +1 in the asm). NEEDED: the mask (formlint: without it 3 differing lines, 484 -> 488 B) */
    SVECTOR *vertex = PS1_KUSEG_P(SVECTOR, *verts);
    u32 *corner_word = list + MESH_QUAD_IDX_WORD;
    u32 corners;
    u32 rgb0;
    u32 addr_mask, len; /* not const: the asm holds each in its own register through the loop */
    u32 addr;
    s32 nclip, otz;

    p = list + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * MESH_QUAD_PRIM_WORDS;
    corners = *corner_word;
    /* NEEDED: the third corner's mask (formlint: without it 4 differing lines, 484 -> 480 B) */
    gte_ldv3p(&vertex[corners & 0xFF], &vertex[(corners & 0xFF00) >> 8], &vertex[(corners >> 16) & 0xFF]);
    gte_rtpt_wait();
    addr_mask = PSX_TAG_ADDR_MASK;
    rgb0 = PS1_GET_SCRATCH_WORD(0xE4) | 0x08000000u;
    len = 9u << PSX_TAG_LEN_SHIFT;
    while (n != 0) {
        corners = *corner_word;
        /* the third corner is `(corners >> 16) & 0xFF` here (the original's srl 13; andi 0x7F8), where the triangles have `(corners & 0xFF0000) >> 16`.
         * NEEDED: its mask (formlint: without it 14 differing lines, 484 -> 480 B) */
        gte_ldv3p(&vertex[corners & 0xFF], &vertex[(corners & 0xFF00) >> 8], &vertex[(corners >> 16) & 0xFF]);
        gte_rtpt_wait();
        gte_nclip_wait();
        n--;
        gte_swc2(24, &nclip, 0);
        if (nclip > 0) {
            /* the three screen points as three statements (not gte_swc2_sxy3_at): with fewer statements in the loop cc1 moves the fog mask 0xFFF8FFFF
             * out of it, which the original keeps inside (docs/hard/hard-m7-gtewait1.md) */
            gte_swc2(12, p, MESH_QUAD_XY0_WORD * 4);
            gte_swc2(13, p, MESH_QUAD_XY1_WORD * 4);
            gte_swc2(14, p, MESH_QUAD_XY2_WORD * 4);
            {
                SVECTOR *fourth = &vertex[corners >> 24]; /* the fourth vertex: its two words by hand, then RTPS */
                gte_lwc2(0, fourth, 0);
                gte_lwc2(1, fourth, 4);
            }
            gte_rtps_wait();
            gte_swc2(14, &p[MESH_QUAD_XY3_WORD], 0);
            gte_avsz4_wait();
            p[MESH_QUAD_RGB1_WORD] = (p[MESH_QUAD_RGB1_WORD] & 0xFFF8FFFF) | PS1_GET_SCRATCH_WORD(0xE0);
            gte_swc2(7, &otz, 0);
            p[MESH_QUAD_TAG_WORD] = len | ot[otz - Draw_ot_bias];
            PS1_ORDER(); /* the bias is loaded again: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
            addr = PS1_A(p); /* the packet's address */
            ot[otz - Draw_ot_bias] = addr & addr_mask;
            p[MESH_QUAD_RGB0_WORD] = rgb0;
        }
        corner_word += MESH_QUAD_REC_WORDS;
        p += MESH_QUAD_REC_WORDS;
    }
}

extern s32 Draw_ot_bias, D_80098554;
extern s16 D_800BBCF8[]; /* the 64-entry sine table (game.c) */
extern u32 Main_ordering_tables[][0x1000]; /* the big ordering tables, 0x1000 words each (two buffers) */
s32 Player_get_invulnerability_timer(void);

/* Projects the record's vertex (halfwords +0x3A8, +0x3AA, +0x3AC) with the rotation and translation words at scratchpad 0x08..0x24 (RTPS), takes z =
 * SZ3 / 4, sets the colour word at scratchpad 0xE4 (0x24808080; unless the byte D_800C4C48 is set, the two getters Player_get_invulnerability_timer / Player_get_camouflage_timer may
 * replace it: not when both are below 0x5A and the scratchpad halfword +2 is odd, else a grey from the sine table by the halfword +2 & 0x1F when the
 * first is nonzero, the 0x02000000 bit when the second is) and runs it through DPCS; the fog word at 0xE0 is Fog_depth_factors[(z / 128) & 0x1F] << 16.
 * When the scratchpad halfword +6 is below z the result is 0. Else hooks the small ordering table `ot` (0x200 words, linked ot[i] -> ot[i - 1]) into
 * the current buffer of the big table (scratchpad byte 0): for every second big slot from t1 = ((z - 0x100) & ~1) + 2 up to t2 = ((z + 0xFF) & ~1)
 * and one past it, ot[j - t0] takes the slot's link and the slot links to ot[j - t0 + 1] (the first slot to ot[t1 - t0 - 1], the last to the end of
 * `ot`), t0 = z - 0x100 stored in Draw_ot_bias; D_80098554 is cleared; the result is 1. */
/* FAKEMATCH(ps1-split, edited body): scratchpad accesses through split macros (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); the vertex's pad unset (R2, user 2026-11-19). Functest Player_draw_prepare. */
s32 Player_draw_prepare(void *player, u32 *ot) {
    PL_WORK *pl = player;
    SVECTOR vertex;
    s32 depth; /* SZ3 / 4, then the index bias depth - 0x100: the slot the GTE macro stores into is read again after the table stores */
    s32 first, last, end, slot, hit_timer, camo_timer, grey;
    u32 colour;

    PS1_RESIDUE(vertex.pad);
    vertex.vx = pl->f3A8;
    vertex.vy = pl->f3AA;
    vertex.vz = pl->f3AC;
    D_80098554 = 0;
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(0x08)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(0x08)));
    gte_ldv0(&vertex);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    PC_HOOK(draw_source, PC_DRAW_PLAYER, pl, depth);
    PS1_SET_SCRATCH_WORD(0xE4, 0x24808080);
    if (Scene_work.active == 0) {
        hit_timer = Player_get_invulnerability_timer();
        camo_timer = Player_get_camouflage_timer();
        if (!(hit_timer < 0x5A && camo_timer < 0x5A && (PS1_GET_SCRATCH_HALF(2) & 1))) {
            if (hit_timer != 0) {
                grey = (D_800BBCF8[(PS1_GET_SCRATCH_HALF(2) & 0x1F) * 2] >> 6) + 0xBF;
                colour = ((u32)grey << 8) | 0x24000000;
                PS1_SET_SCRATCH_WORD(0xE4, grey | colour | ((u32)grey << 16));
            }
            if (camo_timer != 0) {
                PS1_SET_SCRATCH_WORD(0xE4, PS1_GET_SCRATCH_WORD(0xE4) | 0x02000000);
            }
        }
    }
    gte_lwc2(6, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0);
    gte_ld_wait();
    gte_dpcs();
    gte_swc2(22, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0);
    PS1_SET_SCRATCH_WORD(0xE0, (u32)Fog_depth_factors[(depth / 128) & 0x1F] << 16);
    if (PS1_GET_SCRATCH_HALF(6) < depth) {
        return 0;
    }
    first = (((depth - 0x100) >> 1) * 2) + 2;
    last = ((depth + 0xFF) >> 1) * 2;
    end = last + 2;
    depth -= 0x100;
    Draw_ot_bias = depth;
    if (first >= 0) {
        setaddr(ot, getaddr(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][first >> 1]));
        catPrim(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][first >> 1], ot + first - depth - 1);
    }
    for (slot = first; slot < last; slot += 2) {
        if (slot >= 0) {
            setaddr(&ot[slot - depth], getaddr(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][slot >> 1]));
            catPrim(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][slot >> 1], &ot[slot - depth + 1]);
        }
    }
    if (end >= 0) {
        setaddr(ot + last - depth, getaddr(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][end >> 1]));
        catPrim(&Main_ordering_tables[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][end >> 1], &ot[0x1FF]);
    }
    return 1;
}

extern u8 Fog_depth_factors[]; /* a 32-entry byte table (outside the gp window) */
void Model_draw_block_bounded(ModelHead *head);
void Model_draw_jointed_block(ModelHead *head);

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* The joint offsets of a jointed model record (PS1-layout; the view's extent up to the first joint matrix): one SVECTOR per joint, its pad halfword
 * the joint's colour. */
typedef struct {
    u8 head[0x180];
    SVECTOR ofs[13];
} JointOfs;
PS1_LAYOUT(JointOfs, 0x1E8);

/* The stage-0x17 twin of Model_draw_jointed (Model_draw_jointed_pools picks it there; the record layout is the same, see the comment at Model_draw_jointed): the
 * same projection, depth and window tests, block pick and joint turns, but each block goes to Model_draw_block_bounded instead of Model_draw_jointed_block, and a
 * joint's own colour is mixed with IR0 set to the scratchpad address 0x1F8000EC itself (its low half, 0xEC), not to the word stored there (the
 * position's IR0 from RTPS): most likely a value-taking IR0 load handed the address. */
void Model_draw_jointed_st17(u8 *obj) {
    s32 tv[6];   /* the joint offset turned by the world rotation (MAC1..3); tv[3..5] are never used, as in Model_draw_jointed */
    u16 sxy[2];  /* the screen xy of the position */
    s32 z;       /* its depth, then the joint count */
    s32 i;
    s32 col;       /* the base colour (0: each joint has its own) */
    s32 joint_col;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tv(SPAD(0x30));
    gte_lwc2(0, obj + 0x14, 0); /* PS1-layout */
    gte_lwc2(1, obj + 0x14, 4); /* PS1-layout */
    gte_ld_wait();
    gte_rtps();
    gte_swc2(8, SPAD(0xEC), 0);
    gte_swc2(14, sxy, 0);
    gte_mfc2_sz3q(&z);
    ((ObjHdr *)obj)->mask &= 0x7F;
    PC_HOOK(draw_source, PC_DRAW_OBJECT, obj, z);
    if (!((obj[0] & 0x40) && z < *(u16 *)SPAD(6))) { /* PS1-layout */
        if (*(u16 *)SPAD(6) < z) {
            return;
        }
        if (z < (0x30 >> *(u8 *)SPAD(0x74))) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, z, 0, 0);
            return;
        }
        if ((u16)(sxy[0] + 0x160) > 0x400) {
            return;
        }
        if ((u16)(sxy[1] + 0x88) > 0x400) {
            return;
        }
    }
    ((ObjHdr *)obj)->mask |= 0x80;
    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 128) & 0x1F] << 16;
    /* PS1-layout: obj + 0x88 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
    if (z >= 0x709) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14; /* PS1-layout */
    } else if (z >= 0x2BD) {
        if (*(u8 *)SPAD(0x78) & 8) {
            *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14; /* PS1-layout */
        } else {
            *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x74) + 0x14; /* PS1-layout */
        }
    } else {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x70) + 0x14; /* PS1-layout */
    }
    col = *(s16 *)(obj + 0x15E); /* PS1-layout */
    z = *(s8 *)(obj + 0xF9); /* PS1-layout: the joint count */
    JOINT_COLOR_WORD(col);
    JOINT_COLOR_DPCS();
    for (i = 0; i < z; i++) {
        if (*(s8 *)(obj + 0xFB + i * 4) >= 0) { /* PS1-layout */
            if ((((ObjHdr *)obj)->pool_id & 0xE0) == 0x40) {
                JOINT_TURN(obj + 0x240 + i * 0x20); /* PS1-layout: the joint matrices, 0x20 bytes apart */
            } else {
                JOINT_TURN(obj + 0x1E8 + i * 0x20); /* PS1-layout */
            }
            gte_ctc2_rt(SPAD(0x08));
            gte_lwc2(0, obj + 0x180 + i * 8, 0); /* PS1-layout */
            gte_lwc2(1, obj + 0x180 + i * 8, 4); /* PS1-layout */
            gte_ld_wait();
            gte_rtv0();
            gte_swc2(25, tv, 0);
            gte_swc2(26, tv, 4);
            gte_swc2(27, tv, 8);
            *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + tv[0];
            *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + tv[1];
            *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + tv[2];
            PC_HOOK(key_draw, 2, obj, i, obj[0xF8 + i * 4], 0, SPAD(0xC0));
            gte_ctc2_rt(SPAD(0xC0));
            gte_ctc2_tr(SPAD(0xC0));
            if (col == 0) {
                joint_col = ((JointOfs *)obj)->ofs[i].pad;
                JOINT_COLOR_WORD(joint_col);
                gte_mtc2(8, SCRATCHPAD(0xEC)); /* IR0 = the scratchpad ADDRESS (low half 0xEC), not the word stored there */
                JOINT_COLOR_DPCS();
            }
            Model_draw_block_bounded(PS1_P(ModelHead, *(u32 *)SPAD(0xE8)) + obj[0xF8 + i * 4]);
            PC_HOOK(key_end);
        }
    }
}



/* Draws a ModelHead block for Model_draw_jointed_st17 using scratchpad colour,
 * fog and OT state. Writes projected vertices and textured triangles/quads;
 * depth-rejected faces still consume primitive space. */
/* FAKEMATCH(ps1-split, frame-pad, edited body): the body of Model_draw_jointed_block (this file) with the depth bound: the record's four vertex numbers read as one word and each primitive's colour / code word, texture words and fourth screen word stored whole, through PS1_GET_BYTE_QUAD_WORD, PS1_SET_BYTE_QUAD_WORD, PS1_SET_BYTE_BYTE_HALF_WORD, PS1_SET_HALF_PAIR_WORD, PS1_SET_TAG_WORD, and the scratchpad words through PS1_GET_SCRATCH_WORD / PS1_SET_SCRATCH_WORD (the access-width rulings of 2026-11-08 and 2026-11-19, R1); the unused s32 pad[4] of the quad loop gives the original 0x48 frame's 16 bytes at sp+0x18..0x27, which nothing touches and no C function of this file has as a slot (refused 2026-11-07: same-file sibling only). GW-Q2 (a), orchestrator 2026-12-06 on precedent. Functest src/pc/functest/Model_draw_block_bounded.c. */
void Model_draw_block_bounded(ModelHead *head) {
    u32 addr_mask = PSX_TAG_ADDR_MASK; /* the link mask, in a register of its own ahead of the loops in the asm (not `const`: cc1 folds it back into each use) */
    u32 *sxy = MEMMAP_PTR(SCRATCHPAD(0x100));
    u16 *sz = MEMMAP_PTR(SCRATCHPAD(0x300));
    u32 nvert = head->nvert;
    u32 w = head->w;
    SVECTOR *vtx = PS1_P(SVECTOR, head->vtx);
    u32 i, n;
    u32 *slot;
    u32 depth; /* the entry number in the ordering table: half the average z */
    u32 idx, va, vb, vc, vd; /* a record's index word and its vertex numbers */
    u32 rgbc;                /* the colour word with the primitive code */
    u32 len;                 /* the tag's length byte in place: 7 for the triangles, then 9 for the quads (one register in the asm) */
    MeshFace *rec; /* a triangle or quad record: the texture halfwords, then the vertex numbers */
    s32 z[3];
    s32 mac0, otz;

    for (i = 0; i < nvert; i += 3) {
        gte_ldv3(&vtx[i]);
        gte_rtpt_wait();
        gte_swc2_sxy3_at(&sxy[i], 0, 4, 8);
        gte_swc2(17, z, 0);
        gte_swc2(18, z, 4);
        gte_swc2(19, z, 8);
        sz[i] = z[0];
        sz[i + 1] = z[1];
        sz[i + 2] = z[2];
    }
    len = 7u << PSX_TAG_LEN_SHIFT;
    n = head->ntri;
    rgbc = PS1_GET_SCRATCH_WORD(0xE4) | 0x24000000; /* the colour word and the POLY_FT3 code */
    rec = PS1_P(MeshFace, head->tri);
    while (n != 0) {
        POLY_FT3 *tri;

        idx = PS1_GET_BYTE_QUAD_WORD(rec->vert[0], rec->vert[1], rec->vert[2], rec->vert[3]); /* the four vertex numbers in one load */
        va = idx & 0xFF;         /* NEEDED: the mask (formlint: without it 37 differing lines, 1088 -> 1072 B) */
        vb = (idx >> 8) & 0xFF;  /* NEEDED: the mask (formlint: without it 19 differing lines, 1088 -> 1084 B) */
        vc = (idx >> 16) & 0xFF; /* NEEDED: the mask (formlint: without it 19 differing lines, 1088 -> 1084 B) */
        gte_mtc2_sxy3(sxy[va], sxy[vb], sxy[vc]);
        gte_nclip_wait();
        n--;
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            tri = PS1_P(POLY_FT3, PS1_GET_SCRATCH_WORD(0x70));
            PS1_SET_SCRATCH_WORD(0x70, PS1_A(tri + 1));
            gte_swc2_sxy3_at(tri, 8, 0x10, 0x18);
            PC_HOOK(precise_copy, &tri->x0, &sxy[va]);
            PC_HOOK(precise_copy, &tri->x1, &sxy[vb]);
            PC_HOOK(precise_copy, &tri->x2, &sxy[vc]);
            gte_mtc2_sz3(sz[va], sz[vb], sz[vc]);
            gte_avsz3_wait();
            gte_swc2(7, &otz, 0);
            depth = (u32)otz >> 1;
            slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + depth;
            if (depth * 4 < 0x2000) { /* the bound: only entries below 0x800 are linked (the asm tests the byte offset, sltiu 0x2000) */
                PS1_SET_TAG_WORD(tri->tag, len | *slot);
                *slot = PS1_A(tri) & addr_mask;
                PS1_SET_BYTE_QUAD_WORD(tri->r0, tri->g0, tri->b0, tri->code, rgbc);
                PS1_SET_BYTE_BYTE_HALF_WORD(tri->u0, tri->v0, tri->clut, (w & 0xFFFF0000) | rec->uv[0] | PS1_GET_SCRATCH_WORD(0xE0));
                PS1_SET_BYTE_BYTE_HALF_WORD(tri->u1, tri->v1, tri->tpage, (w << 16) | rec->uv[1] | 0x200000);
                PS1_SET_BYTE_BYTE_HALF_WORD(tri->u2, tri->v2, tri->pad0, rec->uv[2]);
            }
        }
        rec++;
    }
    len = 9u << PSX_TAG_LEN_SHIFT;
    n = head->nquad;
    rgbc = PS1_GET_SCRATCH_WORD(0xE4) | 0x2C000000; /* the POLY_FT4 code */
    rec = PS1_P(MeshFace, head->quad);
    while (n != 0) {
        POLY_FT4 *quad;
        s32 pad[4]; /* never used: the frame's 16 untouched bytes at sp+0x18..0x27 (the marker above) */

        idx = PS1_GET_BYTE_QUAD_WORD(rec->vert[0], rec->vert[1], rec->vert[2], rec->vert[3]); /* the four vertex numbers in one load */
        va = idx & 0xFF;         /* NEEDED: the mask (formlint: without it 39 differing lines, 1088 -> 1072 B) */
        vb = (idx >> 8) & 0xFF;  /* NEEDED: the mask (formlint: without it 19 differing lines, 1088 -> 1084 B) */
        vc = (idx >> 16) & 0xFF; /* NEEDED: the mask (formlint: without it 19 differing lines, 1088 -> 1084 B) */
        vd = idx >> 24;
        gte_mtc2_sxy3(sxy[va], sxy[vb], sxy[vc]);
        gte_ld_wait(); /* NCLIP and AVSZ4 as two statements each in this loop: the statement count decides the head / record register pair (docs/hard/hard-m7-gtewait1.md) */
        gte_nclip();
        n--;
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            quad = PS1_P(POLY_FT4, PS1_GET_SCRATCH_WORD(0x70));
            PS1_SET_SCRATCH_WORD(0x70, PS1_A(quad + 1));
            gte_swc2_sxy3_at(quad, 8, 0x10, 0x18);
            PS1_SET_HALF_PAIR_WORD(quad->x3, quad->y3, sxy[vd]);
            PC_HOOK(precise_copy, &quad->x0, &sxy[va]);
            PC_HOOK(precise_copy, &quad->x1, &sxy[vb]);
            PC_HOOK(precise_copy, &quad->x2, &sxy[vc]);
            PC_HOOK(precise_copy, &quad->x3, &sxy[vd]);
            gte_mtc2_sz4(sz[va], sz[vb], sz[vc], sz[vd]);
            gte_ld_wait();
            gte_avsz4();
            gte_swc2(7, &otz, 0);
            depth = (u32)otz >> 1;
            slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + depth;
            if (depth * 4 < 0x2000) {
                PS1_SET_TAG_WORD(quad->tag, len | *slot);
                *slot = PS1_A(quad) & addr_mask;
                PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, rgbc);
                PS1_SET_BYTE_BYTE_HALF_WORD(quad->u0, quad->v0, quad->clut, (w & 0xFFFF0000) | rec->uv[0] | PS1_GET_SCRATCH_WORD(0xE0));
                PS1_SET_BYTE_BYTE_HALF_WORD(quad->u1, quad->v1, quad->tpage, (w << 16) | rec->uv[1] | 0x200000);
                PS1_SET_BYTE_BYTE_HALF_WORD(quad->u2, quad->v2, quad->pad0, rec->uv[2]);
                PS1_SET_BYTE_BYTE_HALF_WORD(quad->u3, quad->v3, quad->pad1, rec->uv[3]);
            }
        }
        rec++;
    }
}

/* Test: src/pc/functest/Model_draw_jointed_pools.c. The first timing's read and the second store reach the timer word through PS1_DRAW_TIMER_LAST(): the original
 * holds its address in $s0 there as a numeric constant (`lui` / `ori`), where the first store and the last read use the symbol. The loops are the
 * original's: a count and a byte offset both stepped down, the flag byte +0 read signed (`lb`) in each stage arm (docs/hard/hard-m7-astrapass9.md, F048). */
extern s8 Game_stage[];
extern u8 Pool_class40_records[], D_8009F108[]; /* pools of 4 records of 0x5A4 bytes and of 16 of 0x3C0 (PS1-layout) */
extern s32 Draw_timer_last[], Draw_elapsed_jointed_5A4[], Draw_elapsed_jointed_3C0[];
void Model_draw_jointed_st17(u8 *obj);

/* Steps the two record pools (the 4 of Pool_class40_records from the last down, then the 16 of D_8009F108) unless Frame_skip_scene_draw is set: each record whose
 * byte +0 and +6 share bit 1 gets Model_draw_jointed_st17 (stage 0x17) or Model_draw_jointed; the frame counts the two passes took (VSync(1) differences,
 * low 16 bits) go to Draw_elapsed_jointed_5A4 and Draw_elapsed_jointed_3C0, Draw_timer_last holds the last reading. */
/* FAKEMATCH(ps1-split, edited body): the timer word through PS1_DRAW_TIMER_LAST for the first timing's read and the second store ([M27] exception FP6S-Q1 (a), user 2026-12-03). Functest Model_draw_jointed_pools. */
void Model_draw_jointed_pools(void) {
    s32 count;
    s32 first_offset;
    s32 second_offset;
    u8 *obj;

    if (Frame_skip_scene_draw[0] != 0) {
        return;
    }
    Draw_timer_last[0] = VSync(1);
    count = 4;
    first_offset = 4 * 0x5A4;
    do {
        first_offset -= 0x5A4;
        obj = Pool_class40_records + first_offset;
        count--;
        if (Game_stage[0] == STAGE_AIR_BATTLE) {
            if (((s8)obj[0] & obj[6] & 2) != 0) {
                Model_draw_jointed_st17(obj);
            }
        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
            Model_draw_jointed(obj);
        }
    } while (count != 0);
    Draw_elapsed_jointed_5A4[0] = (VSync(1) - PS1_DRAW_TIMER_LAST()) & 0xFFFF; /* mask needed (the original's `andi`): 8 lines, 432 -> 428 B */
    PS1_DRAW_TIMER_LAST() = VSync(1);
    count = 16;
    second_offset = 16 * 0x3C0;
    do {
        second_offset -= 0x3C0;
        obj = D_8009F108 + second_offset;
        count--;
        if (Game_stage[0] == STAGE_AIR_BATTLE) {
            if (((s8)obj[0] & obj[6] & 2) != 0) {
                Model_draw_jointed_st17(obj);
            }
        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
            Model_draw_jointed(obj);
        }
    } while (count != 0);
    Draw_elapsed_jointed_3C0[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF; /* mask needed: 4 lines, 432 -> 428 B */
}

/* Draws one jointed model record (PS1-layout, 0x5A4 or 0x3C0 bytes; byte +0 bit 6 = always draw, +1 = kind, +6 bit 7 = on screen, +0x14 the
 * position vector, +0x88 the address of a table of model block addresses (words +0x70 near, +0x74 mid, +0x78 far), +0x15E the base colour,
 * +0xF9 the joint count, +0xF8 / +0xFB the model block index and the skip flag of each joint (4 bytes apart), +0x180 each joint's offset vector
 * (8 bytes apart), +0x186 each joint's colour, +0x1E8 / +0x240 the joint matrices (0x20 apart, the kind-0x40 records use +0x240)): projects the
 * position (RTPS), sets bit 7 of byte +6 if its depth (SZ3 / 4) is inside the scratchpad's limit (halfword +6, 0x30 >> byte +0x74 near) and its
 * screen xy inside the window, picks the model block by depth (0x2BD, 0x709; the scratchpad flag +0x78 bit 3 lifts the middle one to far),
 * and for each joint turns its matrix and offset through the scratchpad matrix (+0x08) into the scratchpad matrix at 0xC0 (the translation words
 * 0xD4..0xDC) and hands the block to Model_draw_jointed_block. The depth-fade word 0xE0 comes from Fog_depth_factors. */
void Model_draw_jointed(u8 *obj) {
    s32 tv[6];   /* the joint offset turned by the world rotation (MAC1..3); tv[3..5] are never used: the frame's empty slot between tv and sxy,
                  * which the sibling drawers Model_draw_jointed_st17 and Model_draw_jointed_unflagged have too (a dead local of the original source, docs/compiler.md
                  * section 7) */
    u16 sxy[2];  /* the screen xy of the position */
    s32 z;       /* its depth, then the joint count */
    s32 i;
    s32 col;       /* the base colour (0: each joint has its own) */
    s32 joint_col;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tv(SPAD(0x30));
    gte_lwc2(0, obj + 0x14, 0);
    gte_lwc2(1, obj + 0x14, 4);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(8, SPAD(0xEC), 0);
    gte_swc2(14, sxy, 0);
    gte_mfc2_sz3q(&z);
    ((ObjHdr *)obj)->mask &= 0x7F;
    PC_HOOK(draw_source, PC_DRAW_OBJECT, obj, z);
    if (!((obj[0] & 0x40) && z < *(u16 *)SPAD(6))) {
        if (*(u16 *)SPAD(6) < z) {
            return;
        }
        if (z < (0x30 >> *(u8 *)SPAD(0x74))) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, z, 0, 0);
            return;
        }
        if ((u16)(sxy[0] + 0x160) > 0x400) {
            return;
        }
        if ((u16)(sxy[1] + 0x88) > 0x400) {
            return;
        }
    }
    ((ObjHdr *)obj)->mask |= 0x80;
    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 128) & 0x1F] << 16;
    /* PS1-layout: obj + 0x88 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
    if (z >= 0x709) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14; /* PS1-layout */
    } else if (z >= 0x2BD) {
        if (*(u8 *)SPAD(0x78) & 8) {
            *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14; /* PS1-layout */
        } else {
            *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x74) + 0x14; /* PS1-layout */
        }
    } else {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x70) + 0x14; /* PS1-layout */
    }
    col = *(s16 *)(obj + 0x15E); /* PS1-layout */
    z = *(s8 *)(obj + 0xF9); /* PS1-layout: the joint count */
    JOINT_COLOR_WORD(col);
    JOINT_COLOR_DPCS();
    for (i = 0; i < z; i++) {
        if (*(s8 *)(obj + 0xFB + i * 4) >= 0) {
            if ((((ObjHdr *)obj)->pool_id & 0xE0) == 0x40) {
                JOINT_TURN(obj + 0x240 + i * 0x20); /* PS1-layout: the joint matrices, 0x20 bytes apart */
            } else {
                JOINT_TURN(obj + 0x1E8 + i * 0x20); /* PS1-layout */
            }
            gte_ctc2_rt(SPAD(0x08));
            gte_lwc2(0, obj + 0x180 + i * 8, 0);
            gte_lwc2(1, obj + 0x180 + i * 8, 4);
            gte_ld_wait();
            gte_rtv0();
            gte_swc2(25, tv, 0);
            gte_swc2(26, tv, 4);
            gte_swc2(27, tv, 8);
            *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + tv[0];
            *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + tv[1];
            *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + tv[2];
            PC_HOOK(key_draw, 3, obj, i, obj[0xF8 + i * 4], 0, SPAD(0xC0));
            gte_ctc2_rt(SPAD(0xC0));
            gte_ctc2_tr(SPAD(0xC0));
            if (col == 0) {
                joint_col = ((JointOfs *)obj)->ofs[i].pad;
                JOINT_COLOR_WORD(joint_col);
                JOINT_COLOR_DPCS();
            }
            Model_draw_jointed_block(PS1_P(ModelHead, *(u32 *)SPAD(0xE8)) + obj[0xF8 + i * 4]);
            PC_HOOK(key_end);
        }
    }
}

#undef SPAD

/* Draws a model block: projects its vertices three at a time with the GTE (screen xy to scratchpad 0x100, z to the halfwords at 0x300), then
 * builds one textured triangle (POLY_FT3, code 0x24) per triangle record and one textured quad (POLY_FT4, code 0x2C) per quad record that
 * faces the camera (NCLIP > 0) in the primitive buffer at the pointer in scratchpad 0x70, and links it into the ordering table at the pointer in
 * scratchpad 0x3C at the slot of its average z (AVSZ3 / AVSZ4, halved). A record is three (four) halfword texture words, then the vertex
 * indices as four bytes; the colour word is scratchpad 0xE4, the scratchpad word 0xE0 is or-ed into the first texture word. */
/* m7-fablepass9 (FUNCTIONAL before): each GTE sequence is one statement of gte.h (the three-vertex load, the commands with their load
 * delay, the three screen stores), as the original's inline sequences. Equivalence test kept: src/pc/functest/Model_draw_jointed_block.c. */
/* FAKEMATCH(ps1-split, edited body): the record's four vertex numbers are read as one word and each primitive's colour / code word, texture words and fourth screen word are stored whole (one lw, one sw each), through PS1_GET_BYTE_QUAD_WORD, PS1_SET_BYTE_QUAD_WORD, PS1_SET_BYTE_BYTE_HALF_WORD, PS1_SET_HALF_PAIR_WORD, PS1_SET_TAG_WORD and the scratchpad words through PS1_GET_SCRATCH_WORD / PS1_SET_SCRATCH_WORD (the access-width rulings of 2026-11-08 and 2026-11-19, R1) */
void Model_draw_jointed_block(ModelHead *head) {
    u32 addr_mask = PSX_TAG_ADDR_MASK; /* the link mask, in a register of its own ahead of the loops in the asm (not `const`: cc1 folds it back into each use) */
    u32 *sxy = MEMMAP_PTR(SCRATCHPAD(0x100));
    u16 *sz = MEMMAP_PTR(SCRATCHPAD(0x300));
    u32 nvert = head->nvert;
    u32 w = head->w;
    SVECTOR *vtx = PS1_P(SVECTOR, head->vtx);
    u32 i, n;
    u32 *slot;
    u32 idx, va, vb, vc, vd; /* a record's index word and its vertex numbers */
    u32 rgbc;                /* the colour word with the primitive code */
    u32 len;                 /* the tag's length byte in place: 7 for the triangles, then 9 for the quads (one register in the asm) */
    MeshFace *rec; /* a triangle or quad record: the texture halfwords, then the vertex numbers */
    s32 z[3];
    s32 mac0, otz;

    for (i = 0; i < nvert; i += 3) {
        gte_ldv3(&vtx[i]);
        gte_rtpt_wait();
        gte_swc2_sxy3_at(&sxy[i], 0, 4, 8);
        gte_swc2(17, z, 0);
        gte_swc2(18, z, 4);
        gte_swc2(19, z, 8);
        sz[i] = z[0];
        sz[i + 1] = z[1];
        sz[i + 2] = z[2];
    }
    len = 7u << PSX_TAG_LEN_SHIFT;
    n = head->ntri;
    rgbc = PS1_GET_SCRATCH_WORD(0xE4) | 0x24000000; /* the colour word and the POLY_FT3 code */
    rec = PS1_P(MeshFace, head->tri);
    while (n != 0) {
        POLY_FT3 *tri;

        idx = PS1_GET_BYTE_QUAD_WORD(rec->vert[0], rec->vert[1], rec->vert[2], rec->vert[3]); /* the four vertex numbers in one load */
        va = idx & 0xFF;
        vb = (idx >> 8) & 0xFF;
        vc = (idx >> 16) & 0xFF; /* NEEDED: the mask (formlint: without it 2 differing lines, 1072 -> 1068 B) */
        gte_mtc2_sxy3(sxy[va], sxy[vb], sxy[vc]);
        gte_nclip_wait();
        n--;
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            tri = PS1_P(POLY_FT3, PS1_GET_SCRATCH_WORD(0x70));
            PS1_SET_SCRATCH_WORD(0x70, PS1_A(tri + 1));
            gte_swc2_sxy3_at(tri, 8, 0x10, 0x18);
            PC_HOOK(precise_copy, &tri->x0, &sxy[va]);
            PC_HOOK(precise_copy, &tri->x1, &sxy[vb]);
            PC_HOOK(precise_copy, &tri->x2, &sxy[vc]);
            gte_mtc2_sz3(sz[va], sz[vb], sz[vc]);
            gte_avsz3_wait();
            gte_swc2(7, &otz, 0);
            slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + ((u32)otz >> 1);
            PS1_SET_TAG_WORD(tri->tag, len | *slot);
            *slot = PS1_A(tri) & addr_mask;
            PS1_SET_BYTE_QUAD_WORD(tri->r0, tri->g0, tri->b0, tri->code, rgbc);
            PS1_SET_BYTE_BYTE_HALF_WORD(tri->u0, tri->v0, tri->clut, (w & 0xFFFF0000) | rec->uv[0] | PS1_GET_SCRATCH_WORD(0xE0));
            PS1_SET_BYTE_BYTE_HALF_WORD(tri->u1, tri->v1, tri->tpage, (w << 16) | rec->uv[1] | 0x200000);
            PS1_SET_BYTE_BYTE_HALF_WORD(tri->u2, tri->v2, tri->pad0, rec->uv[2]);
        }
        rec++;
    }
    len = 9u << PSX_TAG_LEN_SHIFT;
    n = head->nquad;
    rgbc = PS1_GET_SCRATCH_WORD(0xE4) | 0x2C000000; /* the POLY_FT4 code */
    rec = PS1_P(MeshFace, head->quad);
    while (n != 0) {
        POLY_FT4 *quad;

        idx = PS1_GET_BYTE_QUAD_WORD(rec->vert[0], rec->vert[1], rec->vert[2], rec->vert[3]); /* the four vertex numbers in one load */
        va = idx & 0xFF;
        vb = (idx >> 8) & 0xFF;
        vc = (idx >> 16) & 0xFF; /* NEEDED: the mask (formlint: without it 2 differing lines, 1072 -> 1068 B) */
        vd = idx >> 24;
        gte_mtc2_sxy3(sxy[va], sxy[vb], sxy[vc]);
        gte_nclip_wait();
        n--;
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            quad = PS1_P(POLY_FT4, PS1_GET_SCRATCH_WORD(0x70));
            PS1_SET_SCRATCH_WORD(0x70, PS1_A(quad + 1));
            gte_swc2_sxy3_at(quad, 8, 0x10, 0x18);
            PS1_SET_HALF_PAIR_WORD(quad->x3, quad->y3, sxy[vd]);
            PC_HOOK(precise_copy, &quad->x0, &sxy[va]);
            PC_HOOK(precise_copy, &quad->x1, &sxy[vb]);
            PC_HOOK(precise_copy, &quad->x2, &sxy[vc]);
            PC_HOOK(precise_copy, &quad->x3, &sxy[vd]);
            gte_mtc2_sz4(sz[va], sz[vb], sz[vc], sz[vd]);
            gte_ld_wait();
            gte_avsz4();
            gte_swc2(7, &otz, 0);
            slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + ((u32)otz >> 1);
            PS1_SET_TAG_WORD(quad->tag, len | *slot);
            *slot = PS1_A(quad) & addr_mask;
            PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, rgbc);
            PS1_SET_BYTE_BYTE_HALF_WORD(quad->u0, quad->v0, quad->clut, (w & 0xFFFF0000) | rec->uv[0] | PS1_GET_SCRATCH_WORD(0xE0));
            PS1_SET_BYTE_BYTE_HALF_WORD(quad->u1, quad->v1, quad->tpage, (w << 16) | rec->uv[1] | 0x200000);
            PS1_SET_BYTE_BYTE_HALF_WORD(quad->u2, quad->v2, quad->pad0, rec->uv[2]);
            PS1_SET_BYTE_BYTE_HALF_WORD(quad->u3, quad->v3, quad->pad1, rec->uv[3]);
        }
        rec++;
    }
}

typedef void SlotFn(u8 *pos, s32 flags);
extern u32 Model_slot_draw_handlers[];      /* handler addresses, selected by bits 2..4 of the slot's flag byte */
extern u8 Pool_child_effect_records[], Pool_class60_records[]; /* two pools of 0x10C-byte slots (16 and 32), as bytes */

/* MATCHING (m7-swfix20; was FUNCTIONAL, 37 differing lines): the slot address computed from the index at each pass, as Actor_draw_pool_48 has
 * it (cc1 makes it its own induction variable); a walked slot pointer made cc1 strength-reduce the position block (slot + 0x88) into a
 * register of its own. */
/* Draws visible slots from the two 0x10C-byte actor pools. The render
 * handler comes from bits 2 through 4 of the slot's flag byte, and receives
 * the position block at +0x88 and the original flag byte. */
void Actor_draw_pools_10C(void) {
    u32 slot_index;

    for (slot_index = 0; slot_index < 0x10; slot_index++) {
        u8 *slot = Pool_child_effect_records + slot_index * 0x10C; /* PS1-layout */
        s32 flag = (s8)slot[0]; /* codegen: the flag byte read signed (lb), as the original; unsigned: 1 differing line */

        if (flag & slot[6] & 2) {
            PS1_FN(SlotFn, Model_slot_draw_handlers[(flag & 0x1C) >> 2])(slot + 0x88, flag);
        }
    }
    for (slot_index = 0; slot_index < 0x20; slot_index++) {
        u8 *slot = Pool_class60_records + slot_index * 0x10C; /* PS1-layout */
        s32 flag = (s8)slot[0]; /* codegen: read signed (lb), as above */

        if (flag & slot[6] & 2) {
            PS1_FN(SlotFn, Model_slot_draw_handlers[(flag & 0x1C) >> 2])(slot + 0x88, flag);
        }
    }
}

/* The head of a pool slot (PS1-layout, 0x48 bytes per slot in the pool at Pool_class80_records). */
typedef struct {
    s8 flag;       /* 0x00 */
    u8 pad1[5];
    u8 mask;       /* 0x06 */
    u8 pad7[0xD];
    u8 pos[1];     /* 0x14: the position block */
} PoolSlot;
extern u8 Pool_class80_records[];       /* the pool, as bytes */

/* Draws visible slots from the 64-slot actor pool using Model_slot_draw_handlers.
 * MATCHING: walking a slot pointer instead of keeping the index gave
 * 23 differing lines. The index form keeps the original induction variable. */
void Actor_draw_pool_48(void) {
    u32 slot_index;

    for (slot_index = 0; slot_index < 0x40; slot_index++) { /* PS1-layout: 0x48 bytes per slot */
        PoolSlot *slot = (PoolSlot *)(Pool_class80_records + slot_index * 0x48);
        s32 flags = slot->flag;

        if (flags & slot->mask & 2) {
            PS1_FN(SlotFn, Model_slot_draw_handlers[(flags & 0x1C) >> 2])(slot->pos, flags);
        }
    }
}

extern u8 Pool_classE0_records[]; /* 32 slots of 0x50 bytes, declared above as bytes */

/* Draws visible slots from the 32-slot actor pool using Model_slot_draw_handlers.
 * Uses the same position and flag fields as Actor_draw_pool_48. */
void Actor_draw_pool_50(void) {
    u32 slot_index;

    for (slot_index = 0; slot_index < 0x20; slot_index++) { /* PS1-layout: 0x50 bytes per slot */
        PoolSlot *slot = (PoolSlot *)(Pool_classE0_records + slot_index * 0x50);
        s32 flags = slot->flag;

        if (flags & slot->mask & 2) {
            PS1_FN(SlotFn, Model_slot_draw_handlers[(flags & 0x1C) >> 2])(slot->pos, flags);
        }
    }
}

extern s16 Math_cos_table[], D_800BBCF8[]; /* the 64-entry cosine and sine tables (game.c) */
extern u8 Fog_depth_factors[];                /* a 32-entry byte table (outside the gp window) */

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws a camera-facing billboard (a POLY_FT4 of 0x28 bytes taken from the scratchpad primitive pointer at 0x70) for the record rec: the vector
 * at +8 is rotated and translated with the camera matrix (scratchpad 0x08..0x1C) and translation (0x30), dropped when its depth is beyond the limit
 * (halfword at scratchpad 6, times 4) or under 0xC0. When the scale byte at scratchpad 0x74 is not 0 the vector is taken in units of 1 << that
 * scale (the translation then comes from 0x1C), the depth limit becomes 0xC0 >> scale and a negative scaled depth drops it too; the size at +0x10
 * is scaled likewise. The corners are the rotated point -+ the size (the second and third rotated by the angle index at +0x12 & 0x3F when flags
 * has bit 5), projected with an identity matrix. flags bit 3 links the primitive with the colour word at +4, else the colour is depth-cued through
 * DPCS and the byte table Fog_depth_factors gives the fog word at scratchpad 0xE0 (stored, not put in the primitive). Linked at depth / 8; the fourth
 * and third corners come from the first three by 2C - B and 2C - A. The word at +0 holds the texture page (low half) and the CLUT (high half),
 * the halfword at +0xE (the local clut) the UV origin of the 32 x 32 texel square; view is the rotated point, corner the three corners,
 * screen their screen positions. Handler of Model_slot_draw_handlers (two of its entries). */
/* FAKEMATCH(ps1-split, edited body): the record's words and halfwords behind the table's byte pointer (PS1_GET_BYTE_QUAD_WORD, PS1_GET_BYTES_HALF, PS1_GET_BYTES_S16), the scratchpad words and halfword (PS1_GET_SCRATCH_WORD, PS1_SET_SCRATCH_WORD, PS1_GET_SCRATCH_HALF), the primitive's colour / code word, texture words and last two screen words stored whole (PS1_SET_BYTE_QUAD_WORD, PS1_SET_BYTE_BYTE_HALF_WORD, PS1_SET_HALF_PAIR_WORD) (R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02); the three vertex pads unset (PS1_RESIDUE: R2, user 2026-11-19). Functest src/pc/functest/Model_draw_billboard.c kept. */
void Model_draw_billboard(u8 *rec, s32 flags) {
    u32 identity[8];
    s32 view[3];
    SVECTOR corner[3];
    struct { s16 x, y; } screen[3]; /* NEEDED: the halfwords SXY0..SXY2 are stored as (formlint: x as s32 12 differing lines, y as s32 11) */
    POLY_FT4 *prim;
    u32 prim_addr;
    u32 *slot;
    u32 size;
    s32 scale, depth;
    u16 clut; /* NEEDED: the record's halfword (formlint: u32 or s32 9 differing lines, 1344 -> 1340 B) */

    if (*(u8 *)SPAD(0x74) == 0) {
        gte_ctc2_rt(SPAD(8));
        gte_ctc2_tv(SPAD(0x30));
        gte_ldv0(rec + 8); /* PS1-layout */
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2_mac(view);
        PC_HOOK(draw_source, PC_DRAW_SPRITE, rec, view[2]);
        if ((s32)(PS1_GET_SCRATCH_HALF(6) << 2) < view[2] || view[2] < 0xC0) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, view[2], 0, 0);
            return;
        }
        size = PS1_GET_BYTES_HALF(rec + 0x10); /* PS1-layout */
    } else {
        gte_ctc2_rt(SPAD(8));
        gte_ctc2_tv(SPAD(0x30));
        gte_ldv0(rec + 8); /* PS1-layout */
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2_mac(view);
        if ((s32)(PS1_GET_SCRATCH_HALF(6) << 2) < view[2]) {
            return;
        }
        scale = *(u8 *)SPAD(0x74);
        PC_HOOK(draw_source, PC_DRAW_SPRITE, rec, view[2]);
        if (view[2] < PS1_SRAV(0xC0, scale)) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, view[2], 0, 0);
            return;
        }
        gte_ctc2_tr(SPAD(8));
        /* PS1-layout: record XYZ at +0x08, +0x0A and +0x0C. */
        corner[0].vx = PS1_SLLV((u32)PS1_GET_BYTES_S16(rec + 8), scale);
        corner[0].vy = PS1_SLLV((u32)PS1_GET_BYTES_S16(rec + 0xA), scale);
        corner[0].vz = PS1_SLLV((u32)PS1_GET_BYTES_S16(rec + 0xC), scale);
        PS1_RESIDUE(corner[0].pad); /* the original never writes the pad halfword, which the second LWC2 loads with vz (stack residue on the PS1, zero on the host) */
        gte_ldv0(corner);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2_mac(view);
        if (view[2] < 0) {
            return;
        }
        size = PS1_SLLV((u32)PS1_GET_BYTES_HALF(rec + 0x10), *(u8 *)SPAD(0x74)); /* PS1-layout */
    }
    PC_HOOK(key_model, 6, rec, 0, 0, PS1_GET_BYTE_QUAD_WORD(rec[0] /* PS1-layout */, rec[1] /* PS1-layout */, rec[2] /* PS1-layout */, rec[3] /* PS1-layout */), view, rec + 8); /* PS1-layout */
    identity[0] = 0x1000;
    identity[1] = 0;
    identity[2] = 0x1000;
    identity[3] = 0;
    identity[4] = 0x1000;
    identity[5] = 0;
    identity[6] = 0;
    identity[7] = 0;
    gte_ctc2_rt(identity);
    gte_ctc2_tr(identity);
    prim_addr = PS1_GET_SCRATCH_WORD(0x70);
    PS1_SET_SCRATCH_WORD(0x70, prim_addr + sizeof(*prim));
    prim = PS1_P(POLY_FT4, prim_addr);
    if (flags & 0x20) {
        s32 angle = PS1_GET_BYTES_HALF(rec + 0x12) & 0x3F; /* PS1-layout */
        u32 sin_size = (D_800BBCF8[angle] * size) >> 12;
        u32 cos_size = (Math_cos_table[angle] * size) >> 12;

        corner[0].vx = view[0] - cos_size + sin_size;
        corner[0].vy = view[1] - cos_size - sin_size;
        corner[1].vx = view[0] + cos_size + sin_size;
        corner[1].vy = view[1] - cos_size + sin_size;
    } else {
        corner[0].vx = view[0] - size;
        corner[0].vy = view[1] - size;
        corner[1].vx = view[0] + size;
        corner[1].vy = view[1] - size;
    }
    corner[2].vx = view[0];
    corner[2].vy = view[1];
    depth = view[2];
    corner[0].vz = corner[1].vz = corner[2].vz = depth;
    PS1_RESIDUE(corner[0].pad); /* the three pads are never written (as above): the VZ loads take them as their upper halves */
    PS1_RESIDUE(corner[1].pad);
    PS1_RESIDUE(corner[2].pad);
    gte_ldv3(corner);
    gte_ld_wait();
    gte_rtpt();
    slot = PS1_P(u32, PS1_GET_SCRATCH_WORD(0x3C)) + (depth >> 3);
    clut = PS1_GET_BYTES_HALF(rec + 0xE); /* PS1-layout */
    if (flags & 8) {
        /* PS1-layout: the record's colour word at +4 and its texture word at +0. */
        PS1_SET_TAG_WORD(prim->tag, (9u << PSX_TAG_LEN_SHIFT) | *slot);
        *slot = PSX_LINK(prim);
        PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, PS1_GET_BYTE_QUAD_WORD(rec[4], rec[5], rec[6], rec[7]) | 0x2C000000);
        PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, clut | (PS1_GET_BYTE_QUAD_WORD(rec[0], rec[1], rec[2], rec[3]) & 0xFFFF0000U));
    } else {
        u32 cued;

        /* PS1-layout: the record's colour word at +4 and its texture word at +0. */
        PS1_SET_SCRATCH_WORD(0xE0, (u32)Fog_depth_factors[(depth / 0x200) & 0x1F] << 16);
        gte_lwc2(6, rec + 4, 0);
        gte_ld_wait();
        gte_dpcs();
        PS1_SET_TAG_WORD(prim->tag, (9u << PSX_TAG_LEN_SHIFT) | *slot);
        *slot = PSX_LINK(prim);
        gte_swc2(22, &cued, 0);
        PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, cued);
        PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, (clut | (PS1_GET_BYTE_QUAD_WORD(rec[0], rec[1], rec[2], rec[3]) & 0xFFFF0000U)) | PS1_GET_SCRATCH_WORD(0xE0));
    }
    /* PS1-layout: the record's texture word at +0. The original stores the first texture word a second time, without the fog word. */
    PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, (PS1_GET_BYTE_QUAD_WORD(rec[0], rec[1], rec[2], rec[3]) & 0xFFFF0000U) | clut);
    PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, (PS1_GET_BYTE_QUAD_WORD(rec[0], rec[1], rec[2], rec[3]) << 16) | (clut + 0x1FU));
    PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, clut + 0x1F00U);
    PS1_SET_BYTE_BYTE_HALF_WORD(prim->u3, prim->v3, prim->pad1, clut + 0x1F1FU);
    gte_swc2_sxy3_at(screen, 0, 4, 8);
    gte_swc2(12, &prim->x0, 0);
    gte_swc2(13, &prim->x1, 0);
    PS1_SET_HALF_PAIR_WORD(prim->x2, prim->y2, ((u32)(screen[2].y * 2 - screen[1].y) << 16) | (u16)(screen[2].x * 2 - screen[1].x));
    PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, ((u32)(screen[2].y * 2 - screen[0].y) << 16) | (u16)(screen[2].x * 2 - screen[0].x));
    PC_HOOK(precise_reflect, prim, &screen[2]);
    PC_HOOK(key_end);
}
#undef SPAD

/* Does nothing. */
void func_8002A158(void) {
}

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))

void Mesh_draw_textured(MeshList *mesh, s32 colour, s32 flags);

/* Draws one placed model rec (+0 the address of its head, +4 a 3 x 3 halfword matrix, +0x24 its position, +0x2A a mesh index, +0x2C a colour) with
 * Mesh_draw_textured. The position is rotated into view (RTPS; its depth / 4 and screen xy decide): it is dropped when deeper than the halfword at scratchpad 6 or
 * nearer than 0x30 >> (the scale byte at 0x74), or when its screen x / y is more than 0x400 outside the -0x160 / -0x88 origin; flags bit 6 draws it
 * unchecked while it is nearer than the limit. The matrix and position are shifted up by the scale byte, the mesh chosen by depth (the head's words +0x70 /
 * +0x74 / +0x78 under 0x2BD / under 0x709 / beyond, plus 0x14, in scratchpad 0xE8), the fog word of scratchpad 0xE0 made from the table at Fog_depth_factors (none with
 * flags bit 3; bit 7 moves the table value's bits 2.. up four places), the camera matrix multiplied by the model's into scratchpad 0xC0 and the camera's
 * translation moved by the position into 0xD4, and these loaded as the GTE rotation and translation for the draw. flags bit 5 steps the mesh on by 20 bytes
 * per the index. */
void Model_draw_placed(u8 *rec, s32 flags) {
    extern u8 Fog_depth_factors[];
    s32 turned[3];
    SVECTOR pos;
    MATRIX mat;
    u16 sxy[2];
    s32 depth;
    s32 scale;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tv(SPAD(0x30));
    gte_lwc2(0, rec + 0x24, 0); /* PS1-layout: the position */
    gte_lwc2(1, rec + 0x24, 4); /* PS1-layout: the position */
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, sxy, 0);
    gte_mfc2_sz3q(&depth);
    PC_HOOK(draw_source, PC_DRAW_OBJECT, rec, depth);
    if (!((flags & 0x40) && depth < *(u16 *)SPAD(6))) {
        if (*(u16 *)SPAD(6) < depth) {
            return;
        }
        if (depth < (0x30 >> *(u8 *)SPAD(0x74))) {
            PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, depth, 0, 0);
            return;
        }
        if ((u16)(sxy[0] + 0x160) > 0x400) { /* (u16) kept: the unsigned 16-bit window test; without it the compare is a signed int one (12 differing lines, 1416 -> 1412 B) */
            return;
        }
        if ((u16)(sxy[1] + 0x88) > 0x400) { /* (u16) kept, as above (12 differing lines, 1416 -> 1412 B) */
            return;
        }
    }
    pos = *(SVECTOR *)(rec + 0x24);
    mat = *(MATRIX *)(rec + 4); /* PS1-layout */
    scale = *(u8 *)SPAD(0x74);
    if (scale != 0) {
        pos.vx = (u32)pos.vx << scale;
        pos.vy = (u32)pos.vy << scale;
        pos.vz = (u32)pos.vz << scale;
        mat.m[0][0] = (u32)mat.m[0][0] << scale;
        mat.m[0][1] = (u32)mat.m[0][1] << scale;
        mat.m[0][2] = (u32)mat.m[0][2] << scale;
        mat.m[1][0] = (u32)mat.m[1][0] << scale;
        mat.m[1][1] = (u32)mat.m[1][1] << scale;
        mat.m[1][2] = (u32)mat.m[1][2] << scale;
        mat.m[2][0] = (u32)mat.m[2][0] << scale;
        mat.m[2][1] = (u32)mat.m[2][1] << scale;
        mat.m[2][2] = (u32)mat.m[2][2] << scale;
    }
    if (depth >= 0x709) {
        SW(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)rec) + 0x78) + 0x14;
    } else if (depth >= 0x2BD) {
        SW(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)rec) + 0x74) + 0x14;
    } else {
        SW(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)rec) + 0x70) + 0x14;
    }
    if (flags & 8) {
        SW(0xE0) = 0;
    } else if (flags & 0x80) {
        SW(0xE0) = (((Fog_depth_factors[(depth / 128) & 0x1F] >> 2) << 6) + (Fog_depth_factors[(depth / 128) & 0x1F] & 3)) << 16;
    } else {
        SW(0xE0) = (u32)Fog_depth_factors[(depth / 128) & 0x1F] << 16;
    }
    gte_ctc2_rt(SPAD(0x08));
    gte_mtc2_ircol(&mat.m[0][0]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC0));
    gte_mtc2_ircol(&mat.m[0][1]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC2));
    gte_mtc2_ircol(&mat.m[0][2]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC4));
    gte_ctc2_rt(SPAD(0x08));
    gte_lwc2(0, &pos, 0);
    gte_lwc2(1, &pos, 4);
    gte_ld_wait();
    gte_rtv0();
    gte_swc2(25, turned, 0);
    gte_swc2(26, turned, 4);
    gte_swc2(27, turned, 8);
    SW(0xD4) = SW(0x1C) + turned[0];
    SW(0xD8) = SW(0x20) + turned[1];
    SW(0xDC) = SW(0x24) + turned[2];
    PC_HOOK(key_draw, 4, rec, 0, (flags & 0x20) ? *(u16 *)(rec + 0x2A) : 0, 0, SPAD(0xC0)); /* PS1-layout */
    gte_ctc2_rt(SPAD(0xC0));
    gte_ctc2_tr(SPAD(0xC0));
    if (flags & 0x20) {
        /* PS1-layout: the placed record's mesh index +0x2A and colour word +0x2C */
        Mesh_draw_textured(PS1_P(MeshList, SW(0xE8) + *(s16 *)(rec + 0x2A) * 20), *(u32 *)(rec + 0x2C) & 0x2FFFFFF, flags);
    } else {
        /* PS1-layout: the placed record's colour word +0x2C */
        Mesh_draw_textured(PS1_P(MeshList, SW(0xE8)), *(u32 *)(rec + 0x2C) & 0x2FFFFFF, flags);
    }
    PC_HOOK(key_end);
}
#undef SW
#undef SPAD

/* Draws a small mesh: mesh is its head (byte +0 the triangle count, +1 the quad count, words +4 / +8 the triangle / quad arrays of 12-byte records, +0xC the
 * clut / tpage word, +0x10 the vertex table of 8-byte vertices). A record holds up to four uv halfwords (+0..+6) and the vertex indices after them (+8..). Each
 * face's vertices are copied to scratchpad 0x100, rotated (RTPT, the fourth of a quad by RTPS) and the face is dropped when it faces away (NCLIP, MAC0 <= 0)
 * unless flags mask 0x40 is set; a kept one is coloured by DPCS from colour (RGBC code 0x24 / 0x2C) and becomes a POLY_FT3 (0x20 bytes) or POLY_FT4 (0x28), linked
 * at its average depth / 2. flags mask 0x08 keeps the plain colour; without it each face's colour is the one DPCS made (RGB2), which the next face then also
 * stores. The fog word at scratchpad 0xE0 is or-ed into the first uv word. */
/* MATCHING (m7-fableswarm1; FUNCTIONAL before, 137 differing lines): Mesh_draw_colour_attributes' form (this file). The tag's length byte in
 * place, the link mask and the scratchpad vertex buffer are locals (the asm holds each in a register of its own ahead of the loops), the
 * face is one MeshFace pointer, the three-vertex and the one-vertex load are each one statement of gte.h, and a culled face leaves by
 * `continue`. Equivalence test kept: src/pc/functest/Mesh_draw_textured.c. */
void Mesh_draw_textured(MeshList *mesh, s32 colour, s32 flags) {
    u32 len = 7u << PSX_TAG_LEN_SHIFT;
    u32 addr_mask = PSX_TAG_ADDR_MASK;
    SVECTOR *corners = (SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 code; /* the colour word with the primitive's code (GTE register 6), replaced by DPCS's colour unless flags mask 0x08 */
    s32 nclip;
    s32 otz;
    u32 count;
    MeshFace *face;
    SVECTOR *verts;
    u32 attr;

    count = mesh->ntri;
    face = PS1_P(MeshFace, mesh->tris);
    code = colour | 0x24000000;
    verts = PS1_P(SVECTOR, mesh->verts);
    attr = mesh->attr;
    gte_lwc2(6, &code, 0);
    for (; count != 0; face++) {
        u32 *packet, *slot;

        corners[0] = verts[face->vert[0]];
        corners[1] = verts[face->vert[1]];
        corners[2] = verts[face->vert[2]];
        gte_ldv3(corners);
        gte_ld_wait();
        gte_rtpt();
        count--;
        if (!(flags & 0x40)) {
            gte_ld_wait();
            gte_nclip();
            gte_swc2(24, &nclip, 0);
            if (nclip <= 0) {
                continue;
            }
        }
        gte_ld_wait();
        gte_dpcs();
        packet = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x20;
        gte_swc2(12, packet, 0x08);
        gte_swc2(13, packet, 0x10);
        gte_swc2(14, packet, 0x18);
        gte_ld_wait();
        gte_avsz3();
        gte_swc2(7, &otz, 0);
        slot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((u32)otz >> 1);
        PSX_TAG_WORD(packet) = len | PSX_TAG_WORD(slot);
        PSX_TAG_WORD(slot) = PS1_A(packet) & addr_mask;
        if (!(flags & 8)) {
            gte_swc2(22, &code, 0);
        }
        packet[1] = code;
        packet[3] = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        packet[5] = (attr << 16) | face->uv[1];
        packet[7] = face->uv[2];
    }
    len = 9u << PSX_TAG_LEN_SHIFT;
    count = mesh->nquad;
    face = PS1_P(MeshFace, mesh->quads);
    code = colour | 0x2C000000;
    gte_lwc2(6, &code, 0);
    for (; count != 0; face++) {
        u32 *packet, *slot;

        corners[0] = verts[face->vert[0]];
        corners[1] = verts[face->vert[1]];
        corners[2] = verts[face->vert[2]];
        corners[3] = verts[face->vert[3]];
        gte_ldv3(corners);
        gte_ld_wait();
        gte_rtpt();
        count--;
        if (!(flags & 0x40)) {
            gte_ld_wait();
            gte_nclip();
            gte_swc2(24, &nclip, 0);
            if (nclip <= 0) {
                continue;
            }
        }
        gte_ld_wait();
        gte_dpcs();
        packet = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
        gte_swc2(12, packet, 0x08);
        gte_swc2(13, packet, 0x10);
        gte_swc2(14, packet, 0x18);
        gte_ldv0(&corners[3]);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, packet + 8, 0);
        gte_ld_wait();
        gte_avsz4();
        gte_swc2(7, &otz, 0);
        slot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((u32)otz >> 1);
        PSX_TAG_WORD(packet) = len | PSX_TAG_WORD(slot);
        PSX_TAG_WORD(slot) = PS1_A(packet) & addr_mask;
        if (!(flags & 8)) {
            gte_swc2(22, &code, 0);
        }
        packet[1] = code;
        packet[3] = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        packet[5] = (attr << 16) | face->uv[1];
        packet[7] = face->uv[2];
        packet[9] = face->uv[3];
    }
}

/* Does nothing. */
void func_8002AB68(void) {
}

/* The list drawer of Stg_model_draw_colour_attributes (asm): the list and the colour table only. */
void Mesh_draw_colour_attributes(u32 list, s32 attr_table);

/* Model draw table slot 4. Select a mesh by depth and load the camera-relative model matrix.
 * Mesh_draw_colour_attributes draws the resulting mesh with its supplied colour attributes. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
void Stg_model_draw_colour_attributes(StgModelRec *rec, s32 flags) {
    s32 rotated_position[3];
    s32 depth;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tr(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    PC_HOOK(draw_source, PC_DRAW_OBJECT, rec, depth);
    if (*(u16 *)SPAD(6) < depth) {
        return;
    }
    if (depth < 0x30) {
        PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, depth, 0, 0);
        return;
    }
    if (depth >= 0x709) { /* rec->lists read again in each branch: the asm loads it in all three (a local is 20 B shorter) */
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x78 / 4] + 0x14;
    } else if (depth >= 0x2BD) {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x74 / 4] + 0x14;
    } else {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x70 / 4] + 0x14;
    }
    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(depth / 128) & 0x1F] << 16;
    gte_ctc2_rt(SPAD(0x08));
    gte_mtc2_ircol(&rec->rot.m[0][0]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC0));
    gte_mtc2_ircol(&rec->rot.m[0][1]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC2));
    gte_mtc2_ircol(&rec->rot.m[0][2]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC4));
    gte_ctc2_rt(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtv0();
    gte_swc2(25, rotated_position, 0);
    gte_swc2(26, rotated_position, 4);
    gte_swc2(27, rotated_position, 8);
    *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + rotated_position[0];
    *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + rotated_position[1];
    *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + rotated_position[2];
    PC_HOOK(key_model, 7, rec, 4, (flags & 0x20) ? (u16)rec->pos.pad : 0, rec->lists, SPAD(0xC0), &rec->pos);
    gte_ctc2_rt(SPAD(0xC0));
    gte_ctc2_tr(SPAD(0xC0));
    if (flags & 0x20) {
        Mesh_draw_colour_attributes(*(u32 *)SPAD(0xE8) + rec->pos.pad * 0x14, rec->w30);
    } else {
        Mesh_draw_colour_attributes(*(u32 *)SPAD(0xE8), rec->w30);
    }
    PC_HOOK(key_end);
}
#undef SPAD

/* The mesh draw of Stg_model_draw_colour_attributes. Projects indexed triangles and quads with their supplied color attributes.
 * Culls nonpositive winding, allocates visible Gouraud packets and links
 * them by GTE depth through the scratchpad ordering table. */
#include "psyq/libc.h"
/* MATCHING (m7-fablepass9; FUNCTIONAL before): the three-vertex and the one-vertex load are each one statement of gte.h, as the
 * original's inline sequences; the tag word and the link are built from the length and mask locals, the header is read through the
 * parameter. Equivalence test kept:
 * src/pc/functest/Mesh_draw_colour_attributes.c. */
void Mesh_draw_colour_attributes(u32 list, s32 attr_table) {
    u32 *attr = PS1_P(u32, (u32)attr_table);
    /* the tag's length byte in place (6 for the triangles, then 8 for the quads), the link mask and the scratchpad vertex buffer are
     * locals, not constants in place (cc1 folds a const local back into its use): the asm holds each in a register of its own ahead of
     * the loops */
    u32 len = 6u << PSX_TAG_LEN_SHIFT;
    u32 addr_mask = PSX_TAG_ADDR_MASK;
    u8 *vtx = MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 colour; /* the code word of the list (GTE register 6): the asm keeps it at sp+0, below the two GTE results */
    s32 nclip, otz;
    s32 n;
    u8 *rec, *table;

    n = PS1_P(MeshList, list)->ntri;
    rec = PS1_P(u8, PS1_P(MeshList, list)->tris);
    colour = 0x30000000;
    table = PS1_P(u8, PS1_P(MeshList, list)->verts);
    gte_lwc2(6, &colour, 0);
    while (n != 0) {
        u32 *packet, *slot;

        /* PS1-layout: the scratchpad vertex buffer holds 8-byte SVECTORs at +0x00..+0x18, the face record its vertex indices at +8..+11 */
        memcpy(vtx + 0x00, table + rec[8] * 8, 8);
        memcpy(vtx + 0x08, table + rec[9] * 8, 8);
        memcpy(vtx + 0x10, table + rec[10] * 8, 8);
        gte_ldv3(vtx);
        gte_ld_wait();
        gte_rtpt();
        gte_ld_wait();
        gte_nclip();
        n--;
        gte_swc2(24, &nclip, 0);
        if (nclip > 0) {
            packet = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x1C;
            gte_swc2(12, packet, 0x08); /* xy0 */
            gte_swc2(13, packet, 0x10); /* xy1 */
            gte_swc2(14, packet, 0x18); /* xy2 */
            gte_ld_wait();
            gte_avsz3();
            gte_swc2(7, &otz, 0);
            slot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((u32)otz >> 1);
            PSX_TAG_WORD(packet) = len | PSX_TAG_WORD(slot);
            PSX_TAG_WORD(slot) = PS1_A(packet) & addr_mask;
            packet[1] = colour | attr[0];
            packet[3] = attr[1];
            packet[5] = attr[2];
        }
        attr += 3;
        rec += 12;
    }
    len = 8u << PSX_TAG_LEN_SHIFT;
    n = PS1_P(MeshList, list)->nquad;
    rec = PS1_P(u8, PS1_P(MeshList, list)->quads);
    colour = 0x38000000;
    gte_lwc2(6, &colour, 0);
    while (n != 0) {
        u32 *packet, *slot;

        /* PS1-layout: the scratchpad vertex buffer holds 8-byte SVECTORs at +0x00..+0x18, the face record its vertex indices at +8..+11 */
        memcpy(vtx + 0x00, table + rec[8] * 8, 8);
        memcpy(vtx + 0x08, table + rec[9] * 8, 8);
        memcpy(vtx + 0x10, table + rec[10] * 8, 8);
        memcpy(vtx + 0x18, table + rec[11] * 8, 8);
        gte_ldv3(vtx);
        gte_ld_wait();
        gte_rtpt();
        gte_ld_wait();
        gte_nclip();
        n--;
        gte_swc2(24, &nclip, 0);
        if (nclip > 0) {
            packet = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x24;
            gte_swc2(12, packet, 0x08); /* xy0 */
            gte_swc2(13, packet, 0x10); /* xy1 */
            gte_swc2(14, packet, 0x18); /* xy2 */
            gte_ldv0(vtx + 0x18); /* PS1-layout: the fourth vertex slot */
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, packet + 8, 0); /* xy3: the asm takes the address first */
            gte_ld_wait();
            gte_avsz4();
            gte_swc2(7, &otz, 0);
            slot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((u32)otz >> 1);
            PSX_TAG_WORD(packet) = len | PSX_TAG_WORD(slot);
            PSX_TAG_WORD(slot) = PS1_A(packet) & addr_mask;
            packet[1] = colour | attr[0];
            packet[3] = attr[1];
            packet[5] = attr[2];
            packet[7] = attr[3];
        }
        attr += 4;
        rec += 12;
    }
}

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* Model draw table slot 5. Project the model position with the scene camera and select a mesh list by depth.
 * Load the camera-relative model matrix and pass the mesh, vertex colours and shade scales to Mesh_draw_indexed_colours. */
void Stg_model_draw_indexed_colours(StgModelRec *rec, s32 flags) {
    s32 rotated_position[3];
    s32 depth;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tr(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    PC_HOOK(draw_source, PC_DRAW_OBJECT, rec, depth);
    if (*(u16 *)SPAD(6) < depth) {
        return;
    }
    if (depth < 0x30) {
        PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, depth, 0, 0);
        return;
    }
    if (depth >= 0x709) { /* rec->lists read again in each branch: the asm loads it in all three (a local is 20 B shorter) */
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x78 / 4] + 0x14;
    } else if (depth >= 0x2BD) {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x74 / 4] + 0x14;
    } else {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x70 / 4] + 0x14;
    }
    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(depth / 128) & 0x1F] << 16;
    gte_ctc2_rt(SPAD(0x08));
    gte_mtc2_ircol(&rec->rot.m[0][0]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC0));
    gte_mtc2_ircol(&rec->rot.m[0][1]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC2));
    gte_mtc2_ircol(&rec->rot.m[0][2]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC4));
    gte_ctc2_rt(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtv0();
    gte_swc2(25, rotated_position, 0);
    gte_swc2(26, rotated_position, 4);
    gte_swc2(27, rotated_position, 8);
    *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + rotated_position[0];
    *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + rotated_position[1];
    *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + rotated_position[2];
    PC_HOOK(key_model, 7, rec, 5, (flags & 0x20) ? (u16)rec->pos.pad : 0, rec->lists, SPAD(0xC0), &rec->pos);
    gte_ctc2_rt(SPAD(0xC0));
    gte_ctc2_tr(SPAD(0xC0));
    if (flags & 0x20) {
        Mesh_draw_indexed_colours(*(u32 *)SPAD(0xE8) + rec->pos.pad * 0x14, rec->w30, rec->w2C, flags);
    } else {
        Mesh_draw_indexed_colours(*(u32 *)SPAD(0xE8), rec->w30, rec->w2C, flags);
    }
    PC_HOOK(key_end);
}
#undef SPAD

#define stg_shade(c, rs, gs, bs) \
    (((((c) & 0xFF) * (rs) >> 7) & 0xFF) | (((((c) & 0xFF00) * (gs)) >> 7) & 0xFF00) | (((((c) & 0xFF0000) * (bs)) >> 7) & 0xFF0000))

/* The Gouraud-shaded sibling of Mesh_draw_textured: draws a mesh into the ordering table at scratchpad 0x3C from the write pointer at scratchpad 0x70, one POLY_GT3 (0x28 bytes, tag length 9, code 0x34) per triangle
 * record and one POLY_GT4 (0x34 bytes, length 12, code 0x3C) per quad record; no face is culled (NCLIP runs, its result is not read). Each vertex's colour is the word colour_table[vertex index], each channel scaled
 * by a byte of shade (bits 0..7, 8..15, 16..23) and shifted right by 7; the code byte of the first colour word is the top byte of shade | 0x34, and of the quads the top byte of the last triangle's third
 * colour (0 when a triangle was drawn, as the colour has no top byte) or else of shade, | 0x3C. The halfwords of the record go to +0xC (with the high half of the head's +0xC word, bits 5 and 6 cleared,
 * and the fog word at scratchpad 0xE0), +0x18 (with that word's low half in the top), +0x24 and, for a quad, +0x30. */
void Mesh_draw_indexed_colours(u32 list, s32 colour_table, s32 shade, s32 flags) {
    u32 code;
    s32 nclip;
    u32 otz;
    u32 len = 9u << PSX_TAG_LEN_SHIFT;
    u32 addr_mask = PSX_TAG_ADDR_MASK;
    SVECTOR *v = (SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 n = PS1_P(MeshList, list)->ntri;
    MeshFace *face = PS1_P(MeshFace, PS1_P(MeshList, list)->tris);
    SVECTOR *verts = PS1_P(SVECTOR, PS1_P(MeshList, list)->verts);
    u32 attr = PS1_P(MeshList, list)->attr & ~0x60;
    u32 r, g, b;
    u32 i0, i1, i2, i3;
    u32 *ot;

    code = (shade & (0xFFu << 24)) | 0x34000000;
    r = shade & 0xFF; /* the mask is in the asm (without it 1 line differs) */
    g = ((u32)shade & 0xFF00) >> 8;
    b = (u32)shade >> 16 & 0xFF; /* the same (3 lines, 1796 -> 1792 B) */
    gte_lwc2(6, &code, 0);
    while (n != 0) {
        MeshPacket *p;

        i0 = face->vert[0];
        i1 = face->vert[1];
        i2 = face->vert[2];
        v[0] = verts[i0];
        v[1] = verts[i1];
        v[2] = verts[i2];
        gte_ldv3(v);
        gte_ld_wait();
        gte_rtpt();
        gte_ld_wait();
        gte_nclip();
        n--;
        gte_swc2(24, &nclip, 0);
        p = PS1_P(MeshPacket, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
        gte_swc2_sxy3_at(p, 8, 0x14, 0x20);
        gte_ld_wait();
        gte_avsz3();
        gte_swc2(7, &otz, 0);
        ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + (otz >> 1);
        p->tag = len | *ot;
        *ot = PS1_A(p) & addr_mask;
        shade = PS1_P(u32, colour_table)[i0];
        shade = stg_shade(shade, r, g, b);
        p->rgb0 = code | shade;
        shade = PS1_P(u32, colour_table)[i1];
        shade = stg_shade(shade, r, g, b);
        p->rgb1 = shade;
        shade = PS1_P(u32, colour_table)[i2];
        shade = stg_shade(shade, r, g, b);
        p->rgb2 = shade;
        p->uv0 = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        p->uv1 = (attr << 16) | face->uv[1];
        p->uv2 = face->uv[2];
        face++;
    }
    len = 12u << PSX_TAG_LEN_SHIFT;
    n = PS1_P(MeshList, list)->nquad;
    face = PS1_P(MeshFace, PS1_P(MeshList, list)->quads);
    code = (shade & (0xFFu << 24)) | 0x3C000000;
    gte_lwc2(6, &code, 0);
    while (n != 0) {
        MeshPacket *p;

        i0 = face->vert[0];
        i1 = face->vert[1];
        i2 = face->vert[2];
        i3 = face->vert[3];
        v[0] = verts[i0];
        v[1] = verts[i1];
        v[2] = verts[i2];
        v[3] = verts[i3];
        gte_ldv3(v);
        gte_ld_wait();
        gte_rtpt();
        gte_ld_wait();
        gte_nclip();
        n--;
        gte_swc2(24, &nclip, 0);
        p = PS1_P(MeshPacket, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x34;
        gte_swc2_sxy3_at(p, 8, 0x14, 0x20);
        gte_ldv0(&v[3]);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &p->xy3, 0);
        gte_ld_wait();
        gte_avsz4();
        gte_swc2(7, &otz, 0);
        ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + (otz >> 1);
        p->tag = len | *ot;
        *ot = PS1_A(p) & addr_mask;
        shade = PS1_P(u32, colour_table)[i0];
        shade = stg_shade(shade, r, g, b);
        p->rgb0 = code | shade;
        shade = PS1_P(u32, colour_table)[i1];
        shade = stg_shade(shade, r, g, b);
        p->rgb1 = shade;
        shade = PS1_P(u32, colour_table)[i2];
        shade = stg_shade(shade, r, g, b);
        p->rgb2 = shade;
        shade = PS1_P(u32, colour_table)[i3];
        shade = stg_shade(shade, r, g, b);
        p->rgb3 = shade;
        p->uv0 = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        p->uv1 = (attr << 16) | face->uv[1];
        p->uv2 = face->uv[2];
        p->uv3 = face->uv[3];
        face++;
    }
}

/* Model draw table slot 6. Select a mesh by depth and load the camera-relative model matrix.
 * Mesh_draw_sequential_colours draws the mesh with shade scales and a colour sequence in primitive order. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
void Stg_model_draw_sequential_colours(StgModelRec *rec, s32 flags) {
    s32 rotated_position[3];
    s32 depth;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tr(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    PC_HOOK(draw_source, PC_DRAW_OBJECT, rec, depth);
    if (*(u16 *)SPAD(6) < depth) {
        return;
    }
    if (depth < 0x30) {
        PC_HOOK(draw_reject, PC_DRAW_OBJECT_NEAR, depth, 0, 0);
        return;
    }
    if (depth >= 0x709) { /* rec->lists read again in each branch: the asm loads it in all three (a local is 20 B shorter) */
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x78 / 4] + 0x14;
    } else if (depth >= 0x2BD) {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x74 / 4] + 0x14;
    } else {
        *(u32 *)SPAD(0xE8) = PS1_P(u32, rec->lists)[0x70 / 4] + 0x14;
    }
    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(depth / 128) & 0x1F] << 16;
    gte_ctc2_rt(SPAD(0x08));
    gte_mtc2_ircol(&rec->rot.m[0][0]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC0));
    gte_mtc2_ircol(&rec->rot.m[0][1]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC2));
    gte_mtc2_ircol(&rec->rot.m[0][2]);
    gte_ld_wait();
    gte_rtir12();
    gte_mfc2_ircol(SPAD(0xC4));
    gte_ctc2_rt(SPAD(0x08));
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtv0();
    gte_swc2(25, rotated_position, 0);
    gte_swc2(26, rotated_position, 4);
    gte_swc2(27, rotated_position, 8);
    *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + rotated_position[0];
    *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + rotated_position[1];
    *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + rotated_position[2];
    PC_HOOK(key_model, 7, rec, 6, (flags & 0x20) ? (u16)rec->pos.pad : 0, rec->lists, SPAD(0xC0), &rec->pos);
    gte_ctc2_rt(SPAD(0xC0));
    gte_ctc2_tr(SPAD(0xC0));
    if (flags & 0x20) {
        Mesh_draw_sequential_colours(*(u32 *)SPAD(0xE8) + rec->pos.pad * 0x14, rec->w30, rec->w2C, flags);
    } else {
        Mesh_draw_sequential_colours(*(u32 *)SPAD(0xE8), rec->w30, rec->w2C, flags);
    }
    PC_HOOK(key_end);
}
#undef SPAD

/* The sibling of Mesh_draw_indexed_colours for Stg_model_draw_sequential_colours: the same head, vertex copies, GTE sequence
 * and packets (code 0x36 per triangle, 0x3E per quad, both constant), but the colour table is read in order, three words per
 * triangle record and four per quad record, each shaded by the three scale bytes of shade. The head's attribute word is not
 * masked and the second texture word carries 0x200000. flags is never read. Functest: src/pc/functest/Mesh_draw_sequential_colours.c. */
void Mesh_draw_sequential_colours(u32 list, s32 colour_table, s32 shade, s32 flags) {
    u32 code;
    s32 nclip;
    u32 otz;
    u32 len = 9u << PSX_TAG_LEN_SHIFT;
    u32 addr_mask = PSX_TAG_ADDR_MASK;
    SVECTOR *v = (SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 n = PS1_P(MeshList, list)->ntri;
    MeshFace *face = PS1_P(MeshFace, PS1_P(MeshList, list)->tris);
    SVECTOR *verts = PS1_P(SVECTOR, PS1_P(MeshList, list)->verts);
    u32 attr = PS1_P(MeshList, list)->attr;
    u32 r, g, b;
    u32 i0, i1, i2, i3;
    u32 *ot;

    /* NEEDED: each GTE command is one statement with its two nops (gte_*_wait), in both loops. With gte_ld_wait() and the
     * command as two statements the quad loop has four more insns, and cc1 then gives the 0xFF0000 mask the register before
     * the colour cursor's second address ($t4 and $t5 trade places: 14 lines; fableswarm1 W6, MJS 261205-212814-aa268d). */
    code = 0x36000000;
    r = shade & 0xFF; /* the mask is in the asm, as in Mesh_draw_indexed_colours */
    g = ((u32)shade & 0xFF00) >> 8;
    b = (u32)shade >> 16 & 0xFF; /* the same */
    gte_lwc2(6, &code, 0);
    while (n != 0) {
        MeshPacket *p;

        i0 = face->vert[0];
        i1 = face->vert[1];
        i2 = face->vert[2];
        v[0] = verts[i0];
        v[1] = verts[i1];
        v[2] = verts[i2];
        gte_ldv3(v);
        gte_rtpt_wait();
        gte_nclip_wait();
        n--;
        gte_swc2(24, &nclip, 0);
        p = PS1_P(MeshPacket, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
        gte_swc2_sxy3_at(p, 8, 0x14, 0x20);
        gte_avsz3_wait();
        gte_swc2(7, &otz, 0);
        ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + (otz >> 1);
        p->tag = len | *ot;
        *ot = PS1_A(p) & addr_mask;
        shade = PS1_P(u32, colour_table)[0];
        shade = stg_shade(shade, r, g, b);
        p->rgb0 = code | shade;
        shade = PS1_P(u32, colour_table)[1];
        shade = stg_shade(shade, r, g, b);
        p->rgb1 = shade;
        shade = PS1_P(u32, colour_table)[2];
        shade = stg_shade(shade, r, g, b);
        p->rgb2 = shade;
        p->uv0 = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        p->uv1 = (attr << 16) | face->uv[1] | 0x200000;
        p->uv2 = face->uv[2];
        colour_table += 12;
        face++;
    }
    len = 12u << PSX_TAG_LEN_SHIFT;
    n = PS1_P(MeshList, list)->nquad;
    face = PS1_P(MeshFace, PS1_P(MeshList, list)->quads);
    code = 0x3E000000;
    gte_lwc2(6, &code, 0);
    while (n != 0) {
        MeshPacket *p;

        i0 = face->vert[0];
        i1 = face->vert[1];
        i2 = face->vert[2];
        i3 = face->vert[3];
        v[0] = verts[i0];
        v[1] = verts[i1];
        v[2] = verts[i2];
        v[3] = verts[i3];
        gte_ldv3(v);
        gte_rtpt_wait();
        gte_nclip_wait();
        n--;
        gte_swc2(24, &nclip, 0);
        p = PS1_P(MeshPacket, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x34;
        gte_swc2_sxy3_at(p, 8, 0x14, 0x20);
        gte_ldv0(&v[3]);
        gte_rtps_wait();
        gte_swc2(14, &p->xy3, 0);
        gte_avsz4_wait();
        gte_swc2(7, &otz, 0);
        ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + (otz >> 1);
        p->tag = len | *ot;
        *ot = PS1_A(p) & addr_mask;
        shade = PS1_P(u32, colour_table)[0];
        shade = stg_shade(shade, r, g, b);
        p->rgb0 = code | shade;
        shade = PS1_P(u32, colour_table)[1];
        shade = stg_shade(shade, r, g, b);
        p->rgb1 = shade;
        shade = PS1_P(u32, colour_table)[2];
        shade = stg_shade(shade, r, g, b);
        p->rgb2 = shade;
        shade = PS1_P(u32, colour_table)[3];
        shade = stg_shade(shade, r, g, b);
        p->rgb3 = shade;
        p->uv0 = (attr & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
        p->uv1 = (attr << 16) | face->uv[1] | 0x200000;
        p->uv2 = face->uv[2];
        p->uv3 = face->uv[3];
        colour_table += 16;
        face++;
    }
}
