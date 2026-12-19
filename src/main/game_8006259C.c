#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ops.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "mojislot.h"
#include "debugtext.h"
#include "playerpos.h"
#include "scene.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhit.h"
#include "stgmove.h"
#include "startscr.h"
extern u32 D_80098934[]; /* address of the display buffer; extent unknown, incomplete array preserves absolute addressing */
#include "islandmap.h"
#include "cdqueue.h"
#include "dbgmenu.h"
#include "cornerrec.h"

extern IslandMap Island_map_work;
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */

/* Resets the island map screen (main state 8, step 1; proposed name Island_map_reset): clears the two words of its state Island_map_work (the step, the page cursor, the spare bytes) and sets the mode to 0 when the game byte
 * b52 (D_800C1B62, signed) is below 9, else 1 (the mode with three pages instead of two). The two words are cleared one by one, the first through PS1_SET_BYTE_QUAD (one word store on the PS1, four byte stores on the PC; cc1 addresses the struct's first word gp-relative and
 * the word at +4 by an absolute lui, as the asm has it; one struct assignment shares an address register: 56 B against 64 B) and the mode is stored in each arm of the test (one store
 * of a conditional value: 13 differing lines, 48 B; the stage byte in a local: 10 lines, 72 B). Tested with src/pc/functest/Island_map_step.c. */
void Island_map_reset(void) {
    PS1_SET_BYTE_QUAD(Island_map_work.step, Island_map_work.spare1, Island_map_work.spare2, Island_map_work.spare3, 0, 0, 0, 0); /* the step and its three spare bytes: one word store */
    PS1_SET_BYTE_QUAD(Island_map_work.mode, Island_map_work.cursor, Island_map_work.spare6, Island_map_work.spare7, 0, 0, 0, 0); /* mode, cursor and both spare bytes: one word store */
    if (D_800C1B62[0] < 9) {
        Island_map_work.mode = 0;
    } else {
        Island_map_work.mode = 1;
    }
}

extern s16 Island_map_page_files_mode0[]; /* the CD file of each page of the two-page mode */
extern s16 Island_map_page_files[]; /* the same for the three-page mode */

/* The island map screen's step machine (main state 8, step 2; proposed name Island_map_step): returns 1 when the screen is left, else 0. The screen shows a picture of the island (one of its pages: the town
 * with its districts, the gates and portals; seen on the PC build, 2026-10-18) with a blinking marker. Step 0 draws the picture and the marker (Island_map_draw, Island_map_marker_draw) and reads the pad word once
 * (Pad_state_port1_edge, before the calls): TRIANGLE, START or SELECT (0x1009) plays sound 0x83 and leaves (the step stays 0); CROSS, R1 or RIGHT (0x4828, START aside, and none of 0x480) turn to the next page,
 * wrapping to page 0 after the last (3 pages when the mode is above 0, else 2), L1 or LEFT (0x480, none of 0x4828) to the previous one, wrapping to the last when it goes below 0, both with sound 0x82 and on to
 * step 1; both groups together or neither do nothing. Step 1 queues the CD file of the new page (Island_map_page_files_mode0 for mode 0, Island_map_page_files otherwise) and goes to step 2, which waits for the CD to be idle and clears the
 * step (the page picture is redrawn by step 0). Any other step returns 0 and does nothing.
 * Through a pointer to the state, as the asm keeps &Island_map_work in s1 (cc1 still reaches the step at +0 gp-relative and the mode and cursor by an absolute lui, see Island_map_reset;
 * the global named at every access: 47 differing lines, 500 against 508 B). One Cd_enqueue_6 call per mode (cc1 cross-jumps the `jal`), the wrap of the turned-back page as one
 * store of a conditional value, and the turned-forward page in an s32 (the asm sign-extends it once, before the mode test). Tested with src/pc/functest/Island_map_step.c. */
s32 Island_map_step(void) {
    IslandMap *map = &Island_map_work;
    s32 pad = Pad_state_port1_edge[0];

    switch (map->step) {
    case 0:
        Island_map_marker_draw();
        Island_map_draw();
        if (pad & 0x1009) {
            Sound_queue_command(0x83, 1, 0);
            return 1;
        }
        if (((pad & 0x4828) == 0) != ((pad & 0x480) == 0)) {
            if (pad & 0x480) {
                map->cursor--;
                if (map->cursor < 0) {
                    map->cursor = (map->mode > 0) ? 2 : 1;
                }
            } else {
                s32 cur = ++map->cursor;

                if (map->mode > 0 ? cur >= 3 : cur >= 2) {
                    map->cursor = 0;
                }
            }
            Sound_queue_command(0x82, 1, 0);
            map->step++;
        }
        break;
    case 1:
        if (map->mode == 0) {
            Cd_enqueue_6(Island_map_page_files_mode0[map->cursor]);
        } else {
            Cd_enqueue_6(Island_map_page_files[map->cursor]);
        }
        map->step++;
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            map->step = 0;
        }
        break;
    }
    return 0;
}


typedef struct {
    s16 x;
    s16 y;
} MapMark;
PS1_LAYOUT(MapMark, 4);

/* A textured quad (POLY_FT4) with its texture-coordinate pairs as halfwords (v << 8 | u), the way the two island map draws write them. */
typedef struct {
    u32 tag;
    u32 rgbc;
    s16 x0, y0;
    u16 uv0, clut;
    s16 x1, y1;
    u16 uv1, tpage;
    s16 x2, y2;
    u16 uv2, pad0;
    s16 x3, y3;
    u16 uv3, pad1;
} MapQuad;
PS1_LAYOUT(MapQuad, 0x28);

typedef struct {
    u8 pad0[0x50];
    s8 stage; /* Game_stage */
    s8 entry_point;
} MapGameWork;
PS1_LAYOUT(MapGameWork, 0x52);

/* Draws the island map's picture: one flat-grey textured quad over x 0x20..0x11F, y 0..0xF0 (texture page word 0x8C, clut word 0x3E80, texture rows 0..0xF0), linked into the third
 * entry of the current display buffer's ordering table; with it made a no-op on the PC build the picture is gone and only the marker (Island_map_marker_draw) is left (2026-10-18). Takes the next 0x28 bytes of the
 * primitive buffer through the scratchpad cursor (+0x70). Called by Island_map_step's step 0, every frame the screen shows. */
void Island_map_draw(void) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    MapQuad *quad = PS1_P(MapQuad, *prim_ptr);
    DispBuf *disp_buf;

    *prim_ptr = PS1_A((u8 *)quad + 0x28);  /* PS1-layout: the next primitive follows the 0x28-byte quad */
    quad->tag = 0x09000000;
    quad->x2 = 0x20;
    quad->x0 = 0x20;
    quad->x3 = 0x11F;
    quad->x1 = 0x11F;
    quad->y3 = 0xF0;
    quad->y2 = 0xF0;
    quad->tpage = 0x8C;
    quad->uv1 = 0xFF;
    quad->uv2 = 0xF000;
    quad->rgbc = 0x2C808080;
    quad->uv0 = 0;
    quad->uv3 = 0xF0FF;
    disp_buf = PS1_P(DispBuf, D_80098934[0]);
    quad->y1 = 0;
    quad->y0 = 0;
    quad->clut = 0x3E80;
    AddPrim(&disp_buf->ot, quad);
}

extern MapMark Island_map_marker_points[]; /* per index: the corner (x, y) of the 16 x 16 marker drawn for it */

/* Queues the island map's animated marker for the current stage and entry point.
 * Reads Island_map_marker_points and the animation phase in scratchpad, advances the packet
 * cursor, and links the textured quad into the current display buffer.
 * Called every frame by Island_map_step's drawing phase. */
void Island_map_marker_draw(void) {
    MapGameWork *work = (MapGameWork *)D_800C1B10;
    u32 *primitive_slot;
    MapQuad *quad;
    DispBuf *disp_buf;
    s32 index;
    s32 x;
    s32 y;
    s32 frame;
    s32 entry_point;

    /* NEEDED: caching stage gives 19 differing lines / 356 B, against 352 B;
     * dropping the signed-byte selector cast gives 39 lines / 344 B. */
    switch ((s8)(work->stage - 3)) {
    case 0:
    case 24:
        entry_point = work->entry_point;
        if (entry_point < 3) {
            index = entry_point;
        } else {
            index = 3;
        }
        break;
    case 12:
        index = 6;
        break;
    case 16:
        index = 10;
        break;
    case 25:
        index = 8;
        break;
    case 20:
    case 26:
        return;
    default:
        index = work->stage;
        break;
    }
    x = Island_map_marker_points[index].x;
    y = Island_map_marker_points[index].y;
    primitive_slot = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    quad = PS1_P(MapQuad, *primitive_slot);
    *primitive_slot = PS1_A((u8 *)quad + 0x28);  /* PS1-layout: the next primitive follows the 0x28-byte quad */
    frame = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 7) << 4;
    quad->tag = 0x09000000;
    quad->tpage = 0x8C;
    quad->rgbc = 0x2C808080;
    quad->x0 = quad->x2 = x + 0x18;
    quad->x1 = quad->x3 = x + 0x27;
    quad->y0 = quad->y1 = y - 8;
    quad->y2 = quad->y3 = y + 7;
    quad->uv0 = frame | 0xF000;
    quad->uv1 = (frame + 0xF) | 0xF000;
    quad->uv2 = frame | 0xFF00;
    quad->uv3 = (frame + 0xF) | 0xFF00;
    disp_buf = PS1_P(DispBuf, D_80098934[0]);
    quad->clut = 0x3E80;
    AddPrim(&disp_buf->ot, quad);
}

extern s32 Debug_menu_work[]; /* unsized to preserve absolute addressing */

/* Stage_enter_selected_area clears the first word of the debug menu
 * block after resetting the hit and nearby-object queues. */
void Debug_menu_clear_root_word(void) {
    Debug_menu_work[0] = 0;
}

/* The block Debug_menu_open and Debug_menu_close reset (PS1-layout, 0x38 bytes seen): three words at +0, +8 (a byte too) and +0xC, then five 8-byte channels from +0x10 whose first word is a mode
 * (3 when set up by Debug_menu_close, 0 when cleared by Debug_menu_open). What the channels are for is not known. */
typedef struct {
    s32 w0;
    s32 w4;
    union {
        s32 word;
        u8 byte;
    } w8;
    s32 wC;
    struct {
        union {
            s32 word;
            u8 mode;
        } v;
        s32 pad;
    } ch[5]; /* +0x10, stride 8 */
} ChannelBlock;
PS1_LAYOUT(ChannelBlock, 0x38);

extern u16 Pad_state_port1_now[]; /* PadState `now` (+0x26) of the first pad record (Pad_state_port1_edge, the edge word at +0x2A, is declared in startscr.h); [] keeps lui addressing */
extern u16 Debug_menu_pad_edges[], Debug_menu_pad_held[]; /* [] keeps lui addressing (outside the gp window) */
extern s8 Debug_menu_phase[];
extern u32 Debug_menu_phase_handlers[]; /* code addresses of the handlers picked by the mode byte Debug_menu_phase (PS1_FN) */
typedef s32 BlockFn(ChannelBlock *);

/* Copies pad 1 edge and held input into the menu block at +4 and +6.
 * Dispatches on the mode byte at +8 and passes the whole block to
 * the selected open, select or close handler. */
void Debug_menu_step(void) {
    PS1_RAM_REF(u16, Debug_menu_pad_edges[0]) = Pad_state_port1_edge[0];
    PS1_RAM_REF(u16, Debug_menu_pad_held[0]) = Pad_state_port1_now[0];
    PS1_FN(BlockFn, Debug_menu_phase_handlers[PS1_RAM_REF(s8, Debug_menu_phase[0])])((ChannelBlock *)Debug_menu_work);
}

extern u32 Debug_menu_panel_handlers[5]; /* code addresses of the five panel handlers (Dbg_menu_step_*), run in order at open (PS1_FN) */
typedef s32 InitFn(ChannelBlock *);

extern s32 Moji_script_table[], D_8008CAD0[]; /* stage text addresses; [] keeps lui addressing */

/* Opens the debug menu at dispatch step 0. Resets the five panels
 * and runs their handlers, then starts the two menu text slots. */
s32 Debug_menu_open(ChannelBlock *rec) {
    s32 panel;

    rec->w0 = 0;
    rec->w8.word = 0;
    rec->wC = 0;
    rec->ch[0].v.word = 0;
    rec->ch[1].v.word = 0;
    rec->ch[2].v.word = 0;
    rec->ch[3].v.word = 0;
    rec->ch[4].v.word = 0;
    for (panel = 0; panel < 5; panel++) {
        PS1_FN(InitFn, Debug_menu_panel_handlers[panel])(rec);
    }
    rec->w8.byte = 1;
    Moji_start_slot_message(0, Moji_script_table[0], -1);
    Moji_start_slot_message(1, D_8008CAD0[0], -1);
    return 0;
}

/* MenuBlock is the selection handler's view of the PS1 work block.
 * The pad edges are at +4, phase at +8, and cursor selection at +9.
 * The handler publishes the selection at +0xC before calling the panels. */
typedef struct {
    s32 w0;
    u16 pad_edges;
    u16 pad6;
    u8 phase;
    s8 selection;
    u8 padA[2];
    u8 panel_selection;
    u8 padD[3];
    struct {
        u8 mode;
        u8 pad[7];
    } panels[5];
} MenuBlock;
PS1_LAYOUT(MenuBlock, 0x38);

/* Step debug menu phase 1. Pad edges 0x20 and 0x80 wrap the selection
 * through five panels and set the newly selected panel's mode to 2 for
 * selections 0 through 3. Confirm or Start schedules phase 2 (close).
 * Copy the selection to the panel input and step all five panels. */
s32 Debug_menu_select(MenuBlock *menu) {
    s32 panel_index;

    switch (menu->pad_edges) {
    case 8:
    case 0x4000:
        menu->phase = 2;
        menu->pad_edges = 0;
        break;
    case 0x20:
    case 0x80:
        if (menu->pad_edges == 0x20) {
            menu->selection++;
            if (menu->selection >= 5) {
                menu->selection = 0;
            }
        } else {
            menu->selection--;
            if (menu->selection < 0) {
                menu->selection = 4;
            }
        }
        switch (menu->selection) {
        case 1:
            menu->panels[0].mode = 2;
            break;
        case 0:
            menu->panels[1].mode = 2;
            break;
        case 2:
            menu->panels[2].mode = 2;
            break;
        case 3:
            menu->panels[3].mode = 2;
            break;
        }
        break;
    }
    menu->panel_selection = menu->selection;
    for (panel_index = 0; panel_index < 5; panel_index++) {
        PS1_FN(InitFn, Debug_menu_panel_handlers[panel_index])((ChannelBlock *)menu);
    }
    return 0;
}

/* Closes the debug menu at dispatch step 2. Sets the five panels
 * to mode 3 and runs them, then returns 1 to signal the exit. */
s32 Debug_menu_close(ChannelBlock *rec) {
    s32 panel;

    rec->w0 = 0;
    rec->w8.word = 0;
    rec->wC = 0;
    rec->ch[0].v.mode = 3;
    rec->ch[1].v.mode = 3;
    rec->ch[2].v.mode = 3;
    rec->ch[3].v.mode = 3;
    rec->ch[4].v.mode = 3;
    for (panel = 0; panel < 5; panel++) {
        PS1_FN(InitFn, Debug_menu_panel_handlers[panel])(rec);
    }
    return 1;
}

extern u32 Debug_menu_special_row_flags[][4]; /* extent: 14 rows; flags of row i at [i][0] (mask 0x40000: confirmed) */
extern u8 Debug_menu_special_row_text[][16];   /* extent: 14 rows; format string of row i; [i][0] is the cursor mark */
extern u32 Debug_menu_special_repeat_count;
extern s8 Debug_text_page[];

/* Panel 1 of the debug menu displays 14 special-weapon rows. It
 * highlights the cursor and tracks the confirmed row, then writes that
 * choice to both player halfwords at +0x170 and +0x172 on close.
 * Weapon_dispatch_special uses +0x170. */
/* FAKEMATCH(carry-temp, edited body): each row's flag word is read into `flags` before the unrelated Debug_text_page store and passed after it; the two are distinct objects, so carry Q2 does not apply (refused 2026-11-02) */
s32 Dbg_menu_step_special_weapon(ModeMenuRec *rec) {
    s32 i;
    s8 sel; /* the field's type; s32 gives 35 differing lines, 872 -> 868 B */
    PL_WORK *pl = (PL_WORK *)Player_work;
    ModeMenuSub *sub = &rec->sub;

    switch (rec->sub.step) {
    case 0:
        for (i = 0; i < 14; i++) {
            Debug_menu_special_row_flags[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = pl->f170;
        Debug_menu_special_row_flags[sub->prev][0] |= 0x40000; /* sub->prev is reread, not cached; caching gives 34 differing lines, 872 -> 876 B */
    case 2:
        sel = rec->sel;
        if (sel >= 14) {
            sub->sel = 13;
        } else {
            sub->sel = sel;
        }
        sub->step = 1;
    case 1:
        for (i = 13; i >= 0; i--) {
            Debug_menu_special_row_text[i][0] = 0x20;
        }
        if (rec->active == 1) {
            u32 buttons = rec->pad.buttons;

            if (buttons & 0x2000) {
                Debug_menu_special_row_flags[sub->prev][0] &= 0xFFFBFFFF;
                Debug_menu_special_row_flags[(s8)sub->sel][0] |= 0x40000;
                sub->prev = (s8)sub->sel; /* the (s8) narrowing; without it 18 differing lines, 872 -> 864 B */
                Debug_menu_special_repeat_count = 0;
            } else if (buttons & 0x10) {
                sub->sel--;
                Debug_menu_special_repeat_count = 0;
            } else if ((rec->pad.word & 0x100010) == 0x100000) {
                if (Debug_menu_special_repeat_count >= 0x10) {
                    sub->sel--;
                } else {
                    Debug_menu_special_repeat_count++;
                }
            } else if (buttons & 0x40) {
                sub->sel++;
                Debug_menu_special_repeat_count = 0;
            } else if ((rec->pad.word & 0x400040) == 0x400000) {
                if (Debug_menu_special_repeat_count >= 0x10) {
                    sub->sel++;
                } else {
                    Debug_menu_special_repeat_count++;
                }
            }
            if ((s8)sub->sel < 0) {
                sub->sel = 13;
            }
            if ((s8)sub->sel >= 14) {
                sub->sel = 0;
            }
            rec->sel = sub->sel;
            Debug_menu_special_row_text[(s8)sub->sel][0] = 0x3E;
        }
        for (i = 0; i < 14; i++) {
            u32 flags = Debug_menu_special_row_flags[i][0];

            Debug_text_page[0] = 0;
            Debug_text_append(flags, Debug_menu_special_row_text[i]);
        }
        return 0;
    case 3: {
        /* through Player_work, not D_800B5320; the scalar mode byte gives 8 differing lines (its address is not shared) */
        s16 prev = rec->sub.prev; /* the field's type; s32 gives 17 differing lines, 872 -> 868 B */

        if (prev != ((PL_WORK *)Player_work)->f170) {
            ((PL_WORK *)Player_work)->f170 = ((PL_WORK *)Player_work)->f172 = prev;
            if (((PL_WORK *)Player_work)->f170 != 0) {
                ((PL_WORK *)Player_work)->f44F = 1;
            }
            Stage_sync_player_sounds();
            Cd_wait_idle();
        }
        return 0;
    }
    default:
        return 0;
    }
}
