#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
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
#include "islandmap.h"
#include "cdqueue.h"
#include "dbgmenu.h"
#include "cornerrec.h"

extern IslandMap D_800987F0;
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */

/* Resets the island map screen (main state 8, step 1; proposed name Island_map_reset): clears the two words of its state D_800987F0 (the step, the page cursor, the spare bytes) and sets the mode to 0 when the game byte
 * b52 (D_800C1B62, signed) is below 9, else 1 (the mode with three pages instead of two). The two words are cleared one by one (cc1 addresses the struct's first word gp-relative and
 * the word at +4 by an absolute lui, as the asm has it; one struct assignment shares an address register: 56 B against 64 B) and the mode is stored in each arm of the test (one store
 * of a conditional value: 13 differing lines, 48 B; the stage byte in a local: 10 lines, 72 B). Tested with src/pc/functest/Island_map_step.c. */
void Island_map_reset(void) {
    *(s32 *)&D_800987F0.step = 0; /* PS1-layout: the step and its three spare bytes as one word */
    *(s32 *)&D_800987F0.mode = 0; /* PS1-layout: the mode, the cursor and the spare bytes as one word */
    if (D_800C1B62[0] < 9) {
        D_800987F0.mode = 0;
    } else {
        D_800987F0.mode = 1;
    }
}

extern s16 D_8008DB28[]; /* the CD file of each page of the two-page mode */
extern s16 D_8008DB2C[]; /* the same for the three-page mode */

/* The island map screen's step machine (main state 8, step 2; proposed name Island_map_step): returns 1 when the screen is left, else 0. The screen shows a picture of the island (one of its pages: the town
 * with its districts, the gates and portals; seen on the PC build, 2026-10-18) with a blinking marker. Step 0 draws the picture and the marker (Island_map_draw, func_80062880) and reads the pad word once
 * (D_800C0C2A, before the calls): TRIANGLE, START or SELECT (0x1009) plays sound 0x83 and leaves (the step stays 0); CROSS, R1 or RIGHT (0x4828, START aside, and none of 0x480) turn to the next page,
 * wrapping to page 0 after the last (3 pages when the mode is above 0, else 2), L1 or LEFT (0x480, none of 0x4828) to the previous one, wrapping to the last when it goes below 0, both with sound 0x82 and on to
 * step 1; both groups together or neither do nothing. Step 1 queues the CD file of the new page (D_8008DB28 for mode 0, D_8008DB2C otherwise) and goes to step 2, which waits for the CD to be idle and clears the
 * step (the page picture is redrawn by step 0). Any other step returns 0 and does nothing.
 * Through a pointer to the state, as the asm keeps &D_800987F0 in s1 (cc1 still reaches the step at +0 gp-relative and the mode and cursor by an absolute lui, see Island_map_reset;
 * the global named at every access: 47 differing lines, 500 against 508 B). One Cd_enqueue_6 call per mode (cc1 cross-jumps the `jal`), the wrap of the turned-back page as one
 * store of a conditional value, and the turned-forward page in an s32 (the asm sign-extends it once, before the mode test). Tested with src/pc/functest/Island_map_step.c. */
s32 Island_map_step(void) {
    IslandMap *map = &D_800987F0;
    s32 pad = D_800C0C2A[0];

    switch (map->step) {
    case 0:
        func_80062880();
        Island_map_draw();
        if (pad & 0x1009) {
            func_8001A008(0x83, 1, 0);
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
            func_8001A008(0x82, 1, 0);
            map->step++;
        }
        break;
    case 1:
        if (map->mode == 0) {
            Cd_enqueue_6(D_8008DB28[map->cursor]);
        } else {
            Cd_enqueue_6(D_8008DB2C[map->cursor]);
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
    s8 b50; /* the area index (Game_stage) */
    s8 b51; /* the entry point index */
} MapGameWork;
PS1_LAYOUT(MapGameWork, 0x52);

/* Draws the island map's picture: one flat-grey textured quad over x 0x20..0x11F, y 0..0xF0 (texture page word 0x8C, clut word 0x3E80, texture rows 0..0xF0), linked into the third
 * entry of the current display buffer's ordering table; with it made a no-op on the PC build the picture is gone and only the marker (func_80062880) is left (2026-10-18). Takes the next 0x28 bytes of the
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

#ifdef NON_MATCHING
extern MapMark D_8008DB34[]; /* per index: the corner (x, y) of the 16 x 16 marker drawn for it */

/* Draws the island map's blinking marker (proposed name Island_map_marker_draw): a 16 x 16 quad (texture page word 0x8C, clut word 0x3E80, flat grey, texture rows 0xF0..0xFF, the column
 * from the scratchpad halfword at +2: (value & 7) << 4, so eight frames of animation) around the point (x + 0x18 .. x + 0x27, y - 8 .. y + 7) that D_8008DB34 (a pair of halfwords per index) gives for the index the game
 * stage selects: stages 3 and 27 use the entry point index (b51) capped at 3, stage 15 uses 6, stage 19 uses 10, stage 28 uses 8, stages 23 and 29 draw nothing, any other stage uses the area index (b50, the
 * stage byte itself). With this function made a no-op on the PC build the blue blinking marker is gone from the map and nothing else changes (2026-10-18). Called by Island_map_step's step 0, every frame.
 * FUNCTIONAL: the match attempt stopped at 50 differing lines (tools/diff.py score 310, after 45 minutes by hand and two permuter runs of 25 and 15 minutes): cc1 allocates other registers for the
 * vertex sums (t1/a3/v1 where the original has v1/a3/t0), hoists the load of the cursor above the load of y, and stores the pairs y3/y2 and the last texture halfword in other places; equiv:
 * src/pc/functest/func_80062880.c. */
void func_80062880(void) {
    MapGameWork *work = (MapGameWork *)D_800C1B10;
    u32 *prim_ptr;
    MapQuad *quad;
    DispBuf *disp_buf;
    s32 idx;
    s32 x;
    s32 y;
    s32 frame;

    switch ((s8)((u8)work->b50 - 3)) {
    case 0:
    case 24:
        idx = work->b51 < 3 ? work->b51 : 3;
        break;
    case 12:
        idx = 6;
        break;
    case 16:
        idx = 10;
        break;
    case 25:
        idx = 8;
        break;
    case 20:
    case 26:
        return;
    default:
        idx = work->b50;
        break;
    }
    x = D_8008DB34[idx].x;
    y = D_8008DB34[idx].y;
    prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    quad = PS1_P(MapQuad, *prim_ptr);
    *prim_ptr = PS1_A((u8 *)quad + 0x28);  /* PS1-layout: the next primitive follows the 0x28-byte quad */
    frame = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 7) << 4;
    quad->tag = 0x09000000;
    quad->tpage = 0x8C;
    quad->rgbc = 0x2C808080;
    quad->x0 = x + 0x18;
    quad->x1 = x + 0x27;
    quad->x2 = x + 0x18;
    quad->x3 = x + 0x27;
    quad->y0 = y - 8;
    quad->y1 = y - 8;
    quad->y2 = y + 7;
    quad->y3 = y + 7;
    quad->uv0 = frame | 0xF000;
    quad->uv1 = (frame + 0xF) | 0xF000;
    quad->uv2 = frame | 0xFF00;
    quad->uv3 = (frame + 0xF) | 0xFF00;
    disp_buf = PS1_P(DispBuf, D_80098934[0]);
    quad->clut = 0x3E80;
    AddPrim(&disp_buf->ot, quad);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062880);
#endif

extern s32 D_800C4C10[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the word D_800C4C10. */
void func_800629E0(void) {
    D_800C4C10[0] = 0;
}

/* The block func_80062A50 and func_80062C6C reset (PS1-layout, 0x38 bytes seen): three words at +0, +8 (a byte too) and +0xC, then five 8-byte channels from +0x10 whose first word is a mode
 * (3 when set up by func_80062C6C, 0 when cleared by func_80062A50). What the channels are for is not known. */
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

extern u16 D_800C0C26[]; /* PadState `now` (+0x26) of the first pad record (D_800C0C2A, the edge word at +0x2A, is declared in startscr.h); [] keeps lui addressing */
extern u16 D_800C4C14[], D_800C4C16[]; /* [] keeps lui addressing (outside the gp window) */
extern s8 D_800C4C18[];
extern u32 D_8008DBD4[]; /* code addresses of the handlers picked by the mode byte D_800C4C18 (PS1_FN) */
typedef s32 BlockFn(ChannelBlock *);

/* Copies the pad edge word and the pad state word of the first pad record to D_800C4C14 and D_800C4C16, then calls the handler D_8008DBD4[D_800C4C18] on the block D_800C4C10. */
void func_800629F0(void) {
    D_800C4C14[0] = D_800C0C2A[0];
    D_800C4C16[0] = D_800C0C26[0];
    PS1_FN(BlockFn, D_8008DBD4[D_800C4C18[0]])((ChannelBlock *)D_800C4C10);
}

extern u32 D_8008DBE0[5]; /* code addresses of the five init handlers, run in order (PS1_FN) */
typedef s32 InitFn(ChannelBlock *);

extern s32 D_8008CACC[], D_8008CAD0[]; /* stage text addresses; [] keeps lui addressing */

/* Same record as func_80062C6C, cleared instead: the words at +0, +8, +0xC and the five channel words (+0x10, ... +0x30) to 0, the five handlers of D_8008DBE0 run, the byte at +8 set to 1, and the stage texts D_8008CACC and
 * D_8008CAD0 started in message slots 0 and 1 (func_8005382C). Returns 0. */
s32 func_80062A50(ChannelBlock *rec) {
    s32 i;

    rec->w0 = 0;
    rec->w8.word = 0;
    rec->wC = 0;
    rec->ch[0].v.word = 0;
    rec->ch[1].v.word = 0;
    rec->ch[2].v.word = 0;
    rec->ch[3].v.word = 0;
    rec->ch[4].v.word = 0;
    for (i = 0; i < 5; i++) {
        PS1_FN(InitFn, D_8008DBE0[i])(rec);
    }
    rec->w8.byte = 1;
    func_8005382C(0, D_8008CACC[0], -1);
    func_8005382C(1, D_8008CAD0[0], -1);
    return 0;
}

/* The same block seen as func_80062B04 uses it (PS1-layout): the pad buttons at +4, the state byte +8, the selected channel +9 (copied to +0xC) and the mode bytes of the five channels. */
typedef struct {
    s32 w0;
    u16 buttons;
    u16 pad6;
    u8 state;
    s8 sel;
    u8 padA[2];
    u8 selC;
    u8 padD[3];
    struct {
        u8 mode;
        u8 pad[7];
    } ch[5];
} MenuBlock;
PS1_LAYOUT(MenuBlock, 0x38);

/* The step of a five-entry choice: the buttons 0x08 and 0x4000 set the state byte (+8) to 2 and clear the buttons; 0x20 moves the selection (+9) on and 0x80 back, wrapping over 5, and for the
 * selections 0..3 sets the mode of channel 1, 0, 2 or 3 to 2. Copies the selection to +0xC, runs the five handlers of D_8008DBE0 on the block and returns 0. */
s32 func_80062B04(MenuBlock *rec) {
    s32 i;

    switch (rec->buttons) {
    case 8:
    case 0x4000:
        rec->state = 2;
        rec->buttons = 0;
        break;
    case 0x20:
    case 0x80:
        if (rec->buttons == 0x20) {
            rec->sel++;
            if (rec->sel >= 5) {
                rec->sel = 0;
            }
        } else {
            rec->sel--;
            if (rec->sel < 0) {
                rec->sel = 4;
            }
        }
        switch (rec->sel) {
        case 1:
            rec->ch[0].mode = 2;
            break;
        case 0:
            rec->ch[1].mode = 2;
            break;
        case 2:
            rec->ch[2].mode = 2;
            break;
        case 3:
            rec->ch[3].mode = 2;
            break;
        }
        break;
    }
    rec->selC = rec->sel;
    for (i = 0; i < 5; i++) {
        PS1_FN(InitFn, D_8008DBE0[i])((ChannelBlock *)rec);
    }
    return 0;
}

/* Clears the words at +0, +8 and +0xC of the record, sets the mode byte of its five 8-byte channels (+0x10, +0x18, ... +0x30) to 3, runs the five handlers of D_8008DBE0 on it and returns 1. */
s32 func_80062C6C(ChannelBlock *rec) {
    s32 i;

    rec->w0 = 0;
    rec->w8.word = 0;
    rec->wC = 0;
    rec->ch[0].v.mode = 3;
    rec->ch[1].v.mode = 3;
    rec->ch[2].v.mode = 3;
    rec->ch[3].v.mode = 3;
    rec->ch[4].v.mode = 3;
    for (i = 0; i < 5; i++) {
        PS1_FN(InitFn, D_8008DBE0[i])(rec);
    }
    return 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80062CF0);

#ifdef NON_MATCHING
/* FUNCTIONAL (the original was built with -G0: its scalar externs are $gp-relative at the main unit's -G32): the four cursor-menu steps of the debug menu,
 * equiv: src/pc/functest/Dbg_menu_step.c */
extern u32 D_8008DCD4[][4]; /* extent: two rows; flags of row i at [i][0] (bit 0x40000: selected); [] keeps lui addressing */
extern u8 D_8008DCD8[][16]; /* extent: two rows; format string of row i; [i][0] is the cursor mark */
extern s8 D_800987D4[];
extern s8 D_800B5321[];
extern s8 D_800B5323;

s32 func_80063058(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[0];

    switch (rec->sub[0].state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DCD4[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = pl->f171;
        D_8008DCD4[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DCD8[i][0] = 0x20;
        }
        if (rec->hold == 0) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DCD4[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DCD4[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DCD8[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DCD4[i][0], D_8008DCD8[i]);
        }
        return 0;
    case 3:
        if (rec->sub[0].prev != D_800B5321[0]) {
            D_800B5321[0] = D_800B5323 = rec->sub[0].prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
extern u32 D_8008DCF4[][4]; /* extent: two rows, as D_8008DCD4 */
extern u8 D_8008DCF8[][16]; /* extent: two rows, as D_8008DCD8 */
extern s8 D_800B531A[];

s32 func_80063334(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[1];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DCF4[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)pl->f16A;
        D_8008DCF4[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DCF8[i][0] = 0x20;
        }
        if (rec->hold == 2) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DCF4[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DCF4[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DCF8[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DCF4[i][0], D_8008DCF8[i]);
        }
        return 0;
    case 3:
        if (sub->prev != D_800B531A[0]) {
            D_800B531A[0] = sub->prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 D_8008DD14[][4]; /* extent: two rows, as D_8008DCD4 */
extern u8 D_8008DD18[][16]; /* extent: two rows, as D_8008DCD8 */
extern u8 D_800C1B64[]; /* inside Game_work: one byte, read signed (lb) */

s32 func_80063604(DbgMenuRec *rec) {
    s32 i;
    DbgMenuSub *sub = &rec->sub[2];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD14[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)D_800C1B64[0];
        D_8008DD14[(u16)sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DD18[i][0] = 0x20;
        }
        if (rec->hold == 3) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DD14[(u16)sub->prev][0] &= 0xFFFBFFFF;
                D_8008DD14[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DD18[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DD14[i][0], D_8008DD18[i]);
        }
        return 0;
    case 3:
        if ((u16)sub->prev != (s8)D_800C1B64[0]) {
            func_800425FC((CornerRec *)D_800B51B0, (u16)sub->prev);
            D_800C1B64[0] = (u16)sub->prev;
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 D_8008DD34[][4];
extern u8 D_8008DD38[][16];
extern u8 D_800B531B[]; /* read signed (lb) */

s32 func_800638D8(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[3];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD34[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)pl->f16B;
        D_8008DD34[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DD38[i][0] = 0x20;
        }
        if (rec->hold == 4) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DD34[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DD34[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DD38[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DD34[i][0], D_8008DD38[i]);
        }
        return 0;
    case 3:
        if (sub->prev != (s8)D_800B531B[0]) {
            D_800B531B[0] = sub->prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063058);
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063334);
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063604);
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_800638D8);
#endif


extern s32 D_800987B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800987B4[];
extern s32 D_800987B8[];

/* Clears the three words of the 12-byte request record at D_800987B0. */
void func_80063BA8(void) {
    D_800987B0[0] = 0;
    D_800987B4[0] = 0;
    D_800987B8[0] = 0;
}

extern s8 D_800C1B10[]; /* Game_work: the state byte */
extern u8 D_800987B1[];
extern s16 D_800987B2[];

/* Posts a request into the 12-byte record at D_800987B0 while the state byte of Game_work is 3: the flag byte at +1 is flags, bit 1 of it sets the
 * halfword at +2 to 2 (else 0), arg_a and arg_b go to the bytes at +4 and +5, value to the word at +8 (PS1-layout). */
void func_80063BC8(s32 value, s32 flags, s32 arg_a, s32 arg_b) {
    u8 *rec = (u8 *)D_800987B0;

    if (D_800C1B10[0] == 3) {
        /* the byte at D_800987B0, written absolute as the original does: written as D_800987B0[0] cc1 reuses the register rec holds (a different object
         * code); the object's relocation names D_800987B1-1 for it (tools/diff.py: 2 lines, relocation names only), the linked bytes are the original's */
        D_800987B1[-1] = 1;
        D_800987B1[0] = flags;
        if (flags & 2) {
            D_800987B2[0] = 2;
        } else {
            D_800987B2[0] = 0;
        }
        rec[4] = arg_a;
        rec[5] = arg_b;
        *(s16 *)(rec + 6) = 0;
        *(s32 *)(rec + 8) = value;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_8008DD54[]; /* per request: the D_80098A58 bits that hold it off */

/* Steps the two-phase request in the block D_800987B0 (PS1-layout bytes: +0 active, +1 flags, +2 phase 0..3, +4 and +5 the arguments for
 * func_80053A08), applied to the first player's record. Phases 0 and 2 start the request: phase 0 also sets the record's state bytes (+9 = 0x10,
 * +0xA = 0, +0x449 = 1 when flag 0x10), both clear the words +0x184 and +0x44D, call func_80053A08 and move on to phase 1 / 3. Phases 1 and 3 set
 * or clear bit 1 of the record's flag byte by flag 1 (calling Moji_work_stop_all when the record's +9 is 0xB or 0xC) and, unless D_80098A58
 * holds the request off, finish: phase 1 also sets bit 1 again unless flag 4, bumps +0xA when +9 is 0x10 unless flag 8 and clears +0x449 on
 * flag 0x10; phase 3 sets bit 1; both clear the active byte. */
void func_80063C30(void) {
    u8 *st = (u8 *)D_800987B0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if ((s8)st[0] == 0) {
        return;
    }
    switch ((s8)st[2]) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        pl->f184 = 0;
        pl->f44D = 0;
        st[2] = 1;
        func_80053A08(st[4], st[5]);
        if ((st[1] & 0x10) != 0) {
            pl->f449 = 1;
        }
        break;
    case 1:
        if ((st[1] & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58 & D_8008DD54[st[4]]) != 0) {
            break;
        }
        if ((st[1] & 4) == 0) {
            pl->f00 |= 2;
        }
        if ((st[1] & 8) == 0 && pl->f09 == 0x10) {
            pl->f0A++;
        }
        if ((st[1] & 0x10) != 0) {
            pl->f449 = 0;
        }
        st[0] = 0;
        break;
    case 2:
        pl->f184 = 0;
        pl->f44D = 0;
        st[2] = 3;
        func_80053A08(st[4], st[5]);
        break;
    case 3:
        if ((st[1] & 1) != 0) {
            pl->f00 &= 0xFD;
        } else {
            pl->f00 |= 2;
        }
        if ((u8)(pl->f09 - 0xB) < 2) {
            Moji_work_stop_all();
        }
        if ((D_80098A58 & D_8008DD54[st[4]]) != 0) {
            break;
        }
        pl->f00 |= 2;
        st[0] = 0;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8006259C", func_80063C30);
#endif

extern s32 Screen_fx_slot[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the four 12-byte records at Screen_fx_slot. */
void func_80063EF0(void) {
    s32 *rec = Screen_fx_slot;
    s32 i = 0; /* the loop counts up before the stores */

    do {
        i++;
        rec[0] = 0;
        rec[1] = 0;
        rec[2] = 0;
        rec += 3;
    } while (i < 4);
}

/* The 12-byte records at Screen_fx_slot: with a negative index, ORs every record's byte at +1 into a counter until it reaches 4 (a negative byte restarts it),
 * calls func_8002EE90 and func_80063EF0; with an index, clears that record's byte at +0 and calls func_8002EE90 if its byte at +1 is set. */
void func_80063F28(s32 idx) {
    s8 *rec;
    s32 i;

    if (idx < 0) {
        rec = (s8 *)Screen_fx_slot;
        i = 0;
        do {
            i |= rec[1];
            i++;
            rec += 12;
        } while (i < 4);
        if (i != 0) {
            func_8002EE90(0x3FF, 2);
        }
        func_80063EF0();
        return;
    }
    rec = (s8 *)Screen_fx_slot + idx * 12;
    rec[0] = 0;
    if (rec[1] != 0) {
        func_8002EE90(0x3FF, 2);
    }
}

/* The table of effect presets, 8 bytes a row: the handler kind and a parameter as halfwords, then a word (three symbols, one per field: the code adds the row offset to each) */
extern u8 D_8008ECDC[], D_8008ECDE[], D_8008ECE0[];

/* Starts the screen effect `slot` (0..3) from the preset `preset_mode & 0xFF` of the table D_8008ECDC: marks the slot active and fills its kind, parameter and word from the row and its mode byte from `preset_mode >> 16`.
 * With a non-negative `preset_mode` it also marks the slot started and calls func_8002EE90(0x3FF, 1); a negative `preset_mode` leaves it unstarted. The START screen's first step calls it with (0, 0x20006). */
/* PS1-layout: the preset row is addressed by its byte offset */
void Screen_fx_start(s32 slot, s32 preset_mode) {
    EffectRec *rec = (EffectRec *)Screen_fx_slot + slot;
    u32 off = (preset_mode & 0xFF) * 8;

    rec->active = 1;
    rec->mode = preset_mode >> 16;
    rec->param = *(u16 *)(D_8008ECDE + off);
    rec->kind = *(u16 *)(D_8008ECDC + off);
    rec->word = *(s32 *)(D_8008ECE0 + off);
    if (preset_mode >= 0) {
        rec->started = 1;
        func_8002EE90(0x3FF, 1);
    } else {
        rec->started = 0;
    }
}
