#include "common.h"
#include "cardwork.h"
#include "ps1ptr.h"
#include "cdring.h"
#include "ps1ops.h"
#include "psyq/libapi.h"
#include "psyq/libcard.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "memmap.h"
#include "scene.h"
#include "mojislot.h"
#include "plwork.h"
#include "gauge.h"
#include "gamehelpers.h"
#include "rec16.h"
#include "stgreq.h"
#include "stage_id.h"

extern u8 Stage_request_stage[], Stage_request_entry[]; /* the request bytes (include/stgreq_ids.h declares them as u8 scalars): unsized here, a scalar goes gp-relative under -G32 and the bytes lie out of the gp window */


extern s32 Frame_skip_scene_draw[]; /* one word; incomplete array keeps absolute addressing */
extern EffectRec Screen_fx_slot[];
extern u32 Screen_fx_handlers[]; /* per kind: PS1 code address of the handler */

/* The main frame loop calls this before DrawSync. While effects are enabled,
 * it visits all four Screen_fx_slot entries. Each active record selects its
 * renderer by kind through Screen_fx_handlers. */
void Screen_fx_step(void) {
    EffectRec *effect;
    s32 slot_index;

    if (Frame_skip_scene_draw[0] == 0) {
        effect = Screen_fx_slot;
        slot_index = 0;
        do {
            if (effect->active != 0) {
                PS1_FN(KindFn, Screen_fx_handlers[effect->kind])(effect);
            }
            slot_index++;
            effect++;
        } while (slot_index < 4);
    }
}

/* The display buffer D_80098934 points at (PS1-layout, partial): the ordering table starts at 0x70. */
typedef struct {
    u8 pad0[0x70];
    P_TAG ot[8];
} FxDB;
PS1_LAYOUT(FxDB, 0x90);
extern u32 D_80098934[];

extern u32 Game_play_frames[]; /* the frame counter (30 per second) */

/* START screen strip effect (kind 0 of Screen_fx_handlers): draws one grey sprite (0x64) per kept 16-byte FxStripEntry behind a draw-mode packet (0xE1000000 | rec->param),
 * built at the scratchpad primitive pointer and linked into ot[rec->mode]. Entry mode 1 is skipped while pad bit 0x10 is set, 2 on odd quarter seconds, 3 shifts the sprite by the
 * gauge value above 0x41 (5 per 16); a skipped sprite is overwritten by the next. The record's slot byte is read twice at the end (addPrims names the slot in both accesses). */
void Fx_strip_draw(EffectRec *rec) {
    u32 *prim;
    u32 *head;
    FxStripEntry *ent;
    u32 disp;
    u32 draw_param;

    ent = PS1_P(FxStripEntry, rec->word);
    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
    draw_param = rec->param;
    catPrimLen(prim, prim + 5, 2);
    prim[1] = 0xE1000000 | draw_param;
    prim[2] = 0;
    head = prim;
    prim += 5;
    do {
        s32 fx_mode;

        catPrimLen(prim, prim + 5, 4);
        prim[1] = 0x64808080;
        prim[2] = ent->pos;
        prim[3] = ent->tex;
        prim[4] = ent->size;
        /* NEEDED: the asm reads the halfword (lh) and shifts; without (s16) 9 lines differ, caching it in a local 32 */
        fx_mode = (s16)ent->modehw >> 8;
        switch (fx_mode) {
        case 1:
            if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x10) goto skip;
            break;
        case 2:
            if (((Game_play_frames[0] / 15) % 60) & 1) goto skip;
            break;
        case 3: {
            /* NEEDED: (s16) is the asm's lh; without it 1 line differs */
            s32 gauge = (s16)Player_life_max[0];

            if (gauge > 0x50) {
                gauge = ((gauge - 0x41) >> 4) * 5;
                *(u8 *)&prim[3] -= gauge;
                *(u16 *)&prim[4] += gauge;
            }
            break;
        }
        }
        prim += 5;
    skip:
        ent++;
    } while ((s16)ent->modehw >= 0);
    disp = D_80098934[0];
    {
        FxDB *db = PS1_P(FxDB, disp);
        u32 *last = prim - 5;

        addPrims(&db->ot[rec->mode], head, last);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    }
}

extern s8 Player_headgear_setting[]; /* mode 9's byte */
extern u8 Player_start_setting_flags[]; /* modes 10 (bit 2) and 11 (bit 1) */
extern s8 D_800B531C[]; /* mode 12's byte */

/* The screen-effect handler for the item grid (kind 1 of Screen_fx_handlers, the sibling of Fx_strip_draw; the record's word is a table of 16-byte FxItemEntry, a negative mode ends the table): draws one
 * sprite packet (code 0x64, grey) per kept entry behind a draw-mode packet 0xE100000C, from the scratchpad's primitive pointer (the packets are 0x28 bytes apart), and links the chain into the ordering
 * table slot (the record's mode byte) of the display buffer. The entry's cell number puts the sprite on a grid of 6 columns (0x2C apart, from x 0x22) and rows (0x28 apart, from y 0x3C) plus the entry's
 * offsets (the position word is not masked, so a negative x fills the high half). The entry's scene flag f and the two after it (Sce_flag_test, three queries per entry) and the entry's mode choose
 * the texture word or drop the sprite (a dropped one is overwritten by the next): 0 and 13 the flag f (0: the fallback word 0x3C484080 without it, 13: dropped); 1 the three flags together (the
 * fallback when none), 2 dropped when none; 3 the entry's word plus 8 per flag set beyond the first (dropped when none); 4 plus 32 per flag set beyond the first (the fallback when none); 5 and 7
 * the tens of the count Game_start_count / Game_start_count_limit (with flag f, from 10 up); 6 and 8 the units of that count (with flag f); 9 to 12 the entry's word when flag f and the byte Player_headgear_setting, bit 2 or bit 1 of
 * Player_start_setting_flags, or D_800B531C is set; any other mode is dropped. The record's slot byte is read twice at the end (as in Fx_strip_draw). The original reads the cell and the mode as one halfword
 * (the mode its signed high byte, so the end test is the halfword's sign) and keeps the count from one entry to the next (a mode 9..12 that sets none would
 * test the one before; none does). */
void Fx_grid_draw(EffectRec *rec) {
    FxItemEntry *ent = PS1_P(FxItemEntry, rec->word);
    u32 *prim;
    /* NEEDED: the per-entry locals stand at function scope, before start. cc1 folds cell_mode's sign extension into mode's shift and
     * keeps the spill slot it gave cell_mode, in declaration order: the original's untouched 8 bytes at 0x18 between rec (0x10) and
     * start (0x20). Declared in the loop, the frame is 0x48 instead of 0x50 (m7-opusswarm2 W7, MJS 261205-171526-bea4b6). */
    s32 cell_mode, cell;
    u32 mode;
    s32 flag, first, sum;
    u32 *start;
    u32 display;
    u32 count = 0; /* the count or byte a mode tests (kept from the entry before for a mode 9..12 that has none) */

    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
    prim[1] = 0xE100000C;
    prim[2] = 0;
    catPrimLen(prim, prim + 10, 2);
    start = prim;
    prim += 10;
    do {
        s32 x, y, x_offset, y_offset;

        /* NEEDED: (s16) is the asm's halfword sign (sll 16 here, sra 24 after the calls); without it 61 lines differ, 1036 B */
        cell_mode = (s16)ent->cellmode;
        /* NEEDED: the asm masks the cell (andi 0xFF); without the mask 31 lines differ */
        cell = cell_mode & 0xFF;
        flag = ent->flag;
        PSX_TAG_WORD(prim) = (4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(prim + 10);
        prim[1] = 0x64808080;
        /* NEEDED: the offsets are added after the products (the original loads dx and dy late); one expression per
         * coordinate re-associates the constant into the product, 26 to 30 lines (MJS 261205-172542-597172) */
        x = cell % 6 * 0x2C;
        x_offset = ent->dx + 0x22;
        x += x_offset;
        y = cell / 6 * 0x28;
        y_offset = ent->dy + 0x3C;
        y += y_offset;
        prim[2] = (u32)x | ((u32)y << 16);
        prim[4] = ent->size;
        first = Sce_flag_test(flag);
        sum = first + Sce_flag_test(flag + 1) + Sce_flag_test(flag + 2);
        mode = cell_mode >> 8;
        switch (mode) {
        case 0:
        case 13:
            if (first != 0) {
                /* NEEDED: the asm loads ent->tex again in each arm that uses it; one cached local: 118 lines, 1016 B */
                prim[3] = ent->tex;
                prim += 10;
            } else if (mode == 0) {
                prim[3] = 0x3C484080;
                prim += 10;
            }
            break;
        case 1:
            if (sum != 0) {
                prim[3] = ent->tex;
            } else {
                prim[3] = 0x3C484080;
            }
            prim += 10;
            break;
        case 2:
            if (sum != 0) {
                prim[3] = ent->tex;
                prim += 10;
            }
            break;
        case 3:
            if (sum != 0) {
                prim[3] = ent->tex + (sum - 1) * 8;
                prim += 10;
            }
            break;
        case 4:
            if (sum != 0) {
                prim[3] = ent->tex + ((sum - 1) << 5);
            } else {
                prim[3] = 0x3C484080;
            }
            prim += 10;
            break;
        case 5:
        case 7:
            if (mode == 5) {
                count = Game_start_count[0];
            } else {
                count = Game_start_count_limit[0];
            }
            if (first != 0 && count >= 10) {
                prim[3] = ent->tex + count / 10 * 8;
                prim += 10;
            }
            break;
        case 6:
        case 8:
            if (mode == 6) {
                count = Game_start_count[0];
            } else {
                count = Game_start_count_limit[0];
            }
            if (first != 0) {
                prim[3] = ent->tex + count % 10 * 8;
                prim += 10;
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            switch (mode) {
            case 9:
                count = Player_headgear_setting[0];
                break;
            case 10:
                count = Player_start_setting_flags[0] & 2;
                break;
            case 11:
                count = Player_start_setting_flags[0] & 1;
                break;
            case 12:
                count = D_800B531C[0];
                break;
            }
            if (first != 0 && count != 0) {
                prim[3] = ent->tex;
                prim += 10;
            }
            break;
        }
        ent++;
    } while ((s16)ent->cellmode >= 0);
    display = D_80098934[0];
    {
        FxDB *db = PS1_P(FxDB, display);
        u32 *last = prim - 10;

        addPrims(&db->ot[rec->mode], start, last);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    }
}

/* Four pointers (PS1 addresses, kept as words) to one of two sets of data tables, chosen by the mode byte. */
/* one word each: $gp-relative here; stage_fx.c declares them unsized (absolute addressing), a compatible type */
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u32 Stage_class_40_kind_table[1];
extern u32 Stage_class_60_kind_table[1];
extern u32 Stage_class_E0_kind_table[1];
extern u8 Stage_class_20_kinds_normal[], Stage_class_40_kinds_normal[], Stage_class_60_kinds_normal[], Stage_class_E0_kinds_normal[], Stage_class_20_kinds_mode2[], Stage_class_40_kinds_mode2[], Stage_class_60_kinds_mode2[], Stage_class_E0_kinds_mode2[];
extern s8 Game_stage_mode[]; /* one byte; incomplete array keeps absolute addressing */

/* Selects the four tables of stage row lists, one per record class.
 * The scene's mode byte selects the alternate tables for mode 2.
 * Stage_pickup_drop_first and Stage_pickup_drop_row use the lists to dispatch row words. */
void Stage_select_kind_tables(void) {
    if (Game_stage_mode[0] == 2) {
        D_80098844 = PS1_A(Stage_class_20_kinds_mode2);
        Stage_class_40_kind_table[0] = PS1_A(Stage_class_40_kinds_mode2);
        Stage_class_60_kind_table[0] = PS1_A(Stage_class_60_kinds_mode2);
        Stage_class_E0_kind_table[0] = PS1_A(Stage_class_E0_kinds_mode2);
    } else {
        D_80098844 = PS1_A(Stage_class_20_kinds_normal);
        Stage_class_40_kind_table[0] = PS1_A(Stage_class_40_kinds_normal);
        Stage_class_60_kind_table[0] = PS1_A(Stage_class_60_kinds_normal);
        Stage_class_E0_kind_table[0] = PS1_A(Stage_class_E0_kinds_normal);
    }
}

/* The eight memory-card event handles (psx-spx, "BIOS Event Functions"): the software (0xF4000001) and hardware (0xF0000011)
 * card event classes, each opened for four specs; the original keeps them in gp-relative words. */
extern s32 Card_sw_event_ioe, Card_sw_event_error, Card_sw_event_timeout, Card_sw_event_new, Card_hw_event_ioe, Card_hw_event_error, Card_hw_event_timeout, Card_hw_event_new;

/* Opens and enables the eight memory-card events (software class 0xF4000001 and hardware class 0xF0000011, four specs each) and starts the card BIOS (InitCARD(1), StartCARD, _bu_init). */
void Card_init(void) {
    EnterCriticalSection();
    Card_sw_event_ioe = OpenEvent(0xF4000001, 0x4, 0x2000, 0);
    Card_sw_event_error = OpenEvent(0xF4000001, 0x8000, 0x2000, 0);
    Card_sw_event_timeout = OpenEvent(0xF4000001, 0x100, 0x2000, 0);
    Card_sw_event_new = OpenEvent(0xF4000001, 0x2000, 0x2000, 0);
    Card_hw_event_ioe = OpenEvent(0xF0000011, 0x4, 0x2000, 0);
    Card_hw_event_error = OpenEvent(0xF0000011, 0x8000, 0x2000, 0);
    Card_hw_event_timeout = OpenEvent(0xF0000011, 0x100, 0x2000, 0);
    Card_hw_event_new = OpenEvent(0xF0000011, 0x2000, 0x2000, 0);
    ExitCriticalSection();
    EnableEvent(Card_sw_event_ioe);
    EnableEvent(Card_sw_event_error);
    EnableEvent(Card_sw_event_timeout);
    EnableEvent(Card_sw_event_new);
    EnableEvent(Card_hw_event_ioe);
    EnableEvent(Card_hw_event_error);
    EnableEvent(Card_hw_event_timeout);
    EnableEvent(Card_hw_event_new);
    InitCARD(1);
    StartCARD();
    _bu_init();
}

/* The memory-card layer (docs/pc-card.md, "T7: card layer in C"). The eight event handles are the ones Card_init opened: the software
 * class Card_sw_event_ioe IOE, Card_sw_event_error ERROR, Card_sw_event_timeout TIMEOUT, Card_sw_event_new NEW, the hardware class Card_hw_event_ioe IOE, Card_hw_event_error ERROR,
 * Card_hw_event_timeout TIMEOUT, Card_hw_event_new NEW. The two waits poll their four events in a fixed order and return on the first hit (a hit consumes it),
 * 0 IOE, 1 TIMEOUT, then NEW and ERROR: the software wait 2 NEW, 3 ERROR; the hardware wait 2 ERROR, 3 NEW. */
s32 Card_wait_sw_event(void) {
    while (1) {
        if (TestEvent(Card_sw_event_ioe) != 0) {
            return 0;
        }
        if (TestEvent(Card_sw_event_timeout) != 0) {
            return 1;
        }
        if (TestEvent(Card_sw_event_new) != 0) {
            return 2;
        }
        if (TestEvent(Card_sw_event_error) != 0) {
            return 3;
        }
    }
}

s32 Card_wait_hw_event(void) {
    while (1) {
        if (TestEvent(Card_hw_event_ioe) != 0) {
            return 0;
        }
        if (TestEvent(Card_hw_event_timeout) != 0) {
            return 1;
        }
        if (TestEvent(Card_hw_event_error) != 0) {
            return 2;
        }
        if (TestEvent(Card_hw_event_new) != 0) {
            return 3;
        }
    }
}

/* The flushes: one TestEvent per event, which takes a ready one (software, then hardware). */
void Card_flush_sw_events(void) {
    TestEvent(Card_sw_event_ioe);
    TestEvent(Card_sw_event_timeout);
    TestEvent(Card_sw_event_error);
    TestEvent(Card_sw_event_new);
}

void Card_flush_hw_events(void) {
    TestEvent(Card_hw_event_ioe);
    TestEvent(Card_hw_event_timeout);
    TestEvent(Card_hw_event_error);
    TestEvent(Card_hw_event_new);
}

/* Checks readiness before card file I/O or formatting. Queries the slot with _card_info,
 * clears a changed card and loads it with _card_load. Returns 0 for ready, 1 for no card,
 * 3 for an error and 4 if the load reports a changed card. */
/* Codegen: the goto lets cc1 recompute slot << 4 at each call (m7-mainsecond3). */
s32 Card_ready_check(s32 slot) {
    s32 card_event;

    VSync(0);
retry:
    Card_flush_sw_events();
    _card_info((u32)slot << 4);
    card_event = Card_wait_sw_event();
    if (card_event == 3) {
        return 3;
    }
    if (card_event == 1) {
        return 1;
    }
    if (card_event == 2) {
        Card_flush_hw_events();
        if (_card_clear((u32)slot << 4) != 1) {
            goto retry;
        }
        if (Card_wait_hw_event() != 0) {
            return 3;
        }
    }
    Card_flush_sw_events();
    _card_load((u32)slot << 4);
    VSync(72);
    card_event = Card_wait_sw_event();
    if (card_event == 2) {
        return 4;
    }
    return -(card_event != 0) & 3;
}

/* "Present?": _card_info and the software wait, no flush before it: TIMEOUT 0, NEW 1, IOE 1, ERROR -1. */
s32 Card_probe(s32 slot) {
    s32 r;

    _card_info((u32)slot << 4);
    r = Card_wait_sw_event();
    if (r == 1) {
        return 0;
    }
    if (r == 2) {
        return 1;
    }
    if (r != 0) {
        return -1;
    }
    return 1;
}

/* Polls the software event after _card_info on channel slot << 4.
 * Maps timeout to 0, I/O completion to 1, a new card to 2 and
 * the remaining event to -1: Card_probe's twin that keeps a new card (2) apart, where Card_probe merges
 * the two success codes. Nothing calls it (no jal and no linked word in main). */
s32 Card_probe_event(s32 slot) {
    s32 event;

    _card_info((u32)slot << 4);
    event = Card_wait_sw_event();
    if (event == 1) {
        return 0;
    }
    if (event == 0) {
        return 1;
    }
    if (event == 2) {
        return 2;
    }
    return -1;
}

/* Free blocks of the card in slot 0/1: 0x1E000 bytes (15 blocks) less the size word (+0x18) of every entry firstfile/nextfile return.
 * codegen (MATCHING since m7-swfix25): the patterns are string literals, which cc1 puts in this file's .sdata at -G32 (the split gives the
 * file the 16 bytes at 0x8009808C, config/splat.us.main.yaml) and copies with a block move, reached $gp-relative. */
s32 Card_free_blocks(s32 slot) {
    DIRENTRY ent;
    char pat[24];
    u32 left;

    left = 0x1E000;
    if (slot == 0) {
        strcpy(pat, "bu00:*");
    } else {
        strcpy(pat, "bu10:*");
    }
    if (firstfile(pat, &ent) == &ent) {
        left -= ent.size;
        while (nextfile(&ent) == &ent) {
            left -= ent.size;
        }
    }
    return left >> 13;
}

/* The file operations below use the readiness check above. */
s32 Card_ready_check(s32 slot);

/* The save header frame: "SC", 0x11, 1, the 64-byte title at +4, 28 zero bytes, the 32-byte palette at +0x60 and the icon frame at +0x80. */
extern u8 Save_header_icon[]; /* 0x80 bytes: the icon */
extern u8 Save_header_palette[]; /* 0x20 bytes: the palette */

void Save_header_build(u8 *buf, u8 *title) {
    u8 *p;
    u8 *q;
    s32 i;

    buf[0] = 0x53;
    buf[1] = 0x43;
    buf[2] = 0x11;
    buf[3] = 1;
    p = buf + 4;
    q = title;
    for (i = 0; i < 0x40; i++) {
        *p++ = *q++;
    }
    p = buf + 0x44;
    for (i = 0x1B; i >= 0; i--) {
        *p++ = 0;
    }
    p = Save_header_icon;
    q = buf + 0x80;
    for (i = 0; i < 0x80; i++) {
        *q++ = *p++;
    }
    p = Save_header_palette;
    q = buf + 0x60;
    for (i = 0; i < 0x20; i++) {
        *q++ = *p++;
    }
}

extern u32 Card_device_prefixes[]; /* per slot: the PS1 address of "bu00:" / "bu10:" */

/* Save `n` bytes from `buf` as file `name` on slot 0/1: ready (nonzero is returned), free blocks, open for write, a missing file is created
 * with (n + 0x1FFF) >> 13 blocks (-1: 2 if fewer blocks are free, else -1), closed and opened again; write (-1 skips the close); 0. */
s32 Card_file_write(s32 slot, const char *name, void *buf, s32 n) {
    char path[32];
    s32 r, fd;
    u32 blocks, left;

    r = Card_ready_check(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = Card_free_blocks(slot);
    strcpy(path, PS1_P(char, Card_device_prefixes[slot]));
    strcat(path, name);
    fd = open(path, 2);
    if (fd == -1) {
        fd = open(path, (blocks << 16) | 0x200);
        if (fd == -1) {
            if (left < blocks) {
                return 2;
            }
            return -1;
        }
        if (close(fd) == -1) {
            return -1;
        }
        fd = open(path, 2);
        if (fd == -1) {
            return -1;
        }
    }
    if (write(fd, buf, n) == -1) {
        return -1;
    }
    close(fd);
    return 0;
}

/* Load `n` bytes of file `name` from slot 0/1 into `buf`: ready (nonzero is returned), free blocks, open for read (missing: 2 if fewer blocks
 * are free than n needs, else -1), read (-1 is 3 and skips the close); 0. */
s32 Card_file_read(s32 slot, const char *name, void *buf, s32 n) {
    char path[32];
    s32 r, fd;
    u32 blocks, left;

    r = Card_ready_check(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = Card_free_blocks(slot);
    strcpy(path, PS1_P(char, Card_device_prefixes[slot]));
    strcat(path, name);
    fd = open(path, 1);
    if (fd == -1) {
        if (left < blocks) {
            return 2;
        }
        return -1;
    }
    if (read(fd, buf, n) == -1) {
        return 3;
    }
    close(fd);
    return 0;
}

/* Format the card in slot 0/1: ready (1 is -1: no card), format("bu0N:") with the return ignored, ready again: -1 if that says no card, else 0. */
s32 Card_format(s32 slot) {
    if (Card_ready_check(slot) == 1) {
        return -1;
    }
    format(PS1_P(char, Card_device_prefixes[slot]));
    return Card_ready_check(slot) == 1 ? -1 : 0;
}

extern u8 Card_sector_buffer[], Card_sector_buffer_byte1[]; /* first two bytes of the sector write buffer */

/* Marks the first two bytes of the buffer as 0xFF and writes sector 0.
 * Slot zero selects channel 0, and a nonzero slot selects 0x10.
 * Returns 1 when the hardware wait reports IOE (event result 0). */
s32 Card_write_sector_zero(s32 slot) {
    Card_sector_buffer_byte1[0] = 0xFF;
    Card_sector_buffer[0] = 0xFF;
    Card_flush_hw_events();
    _new_card();
    /* codegen: one _card_write call per channel; a local channel or slot ? 0x10 : 0 builds it with sll/sltu (4 lines, 108 B) */
    if (slot == 0) {
        _card_write(0, 0, Card_sector_buffer);
    } else {
        _card_write(0x10, 0, Card_sector_buffer);
    }
    return Card_wait_hw_event() == 0;
}

/* The save-data packer: builds the 0x1F00-byte save image in Cd_sector_ring (PS1-layout offsets throughout): the header frame (Save_header_build), the stage
 * and the eight display glyphs, then the fields of Game_work and Player_work and the six blocks. */
extern u8 Save_header_title[];  /* the title of the save */
extern u8 Play_time_glyphs[];  /* the glyphs of the display digits */
extern u8 Game_stage[];
extern u8 Save_image_header_stage[];  /* one byte of the save image's source area */
extern u8 Game_work[]; /* Game_work (Game_reset_start_work views it as a ResetWork) */
extern u8 Sce_flag[], Stage_choice_words[], Map_visit_words[];
typedef struct {
    u8 b[8];
} Raw8;
void Save_encode_title_glyphs(void);
void Stage_idx_save_choices(void);
void Memory_copy_blocks32(void *src, void *dst, s32 blocks); /* copies `blocks` 32-byte blocks */
void Memory_copy_blocks16(void *src, void *dst, s32 count);  /* copies `count` 16-byte blocks */

#define SV(T, o) (*(T *)(image + (o)))
#define GW(T, o) (*(T *)(game + (o)))
#define PW(T, o) (*(T *)(player + (o)))

/* Builds the memory-card save image in Cd_sector_ring. Writes the card header
 * and display glyphs, then packs game and player state and copies the scene
 * flags and other save blocks. The caller seals the image before writing it. */
void Save_image_build(void) {
    u8 *player = Player_work;
    u8 *game = Game_work;
    u8 *image = Cd_sector_ring.bytes;
    s8 glyph; /* sll/sra by 24 at 0x800650E8 sign-extends the increment before the comparison with 8. */

    Save_encode_title_glyphs();
    Save_header_build(image, Save_header_title);
    Save_image_header_stage[0] = Game_stage[0];
    for (glyph = 0; glyph < 8; glyph++) {
        (image + glyph)[0x101] = Play_time_glyphs[glyph];
    }
    Stage_idx_save_choices();
    SV(u32, 0x128) = GW(u32, 0x10);
    SV(u32, 0x12C) = GW(u32, 0x14);
    SV(u16, 0x130) = GW(u16, 0x18);
    SV(u16, 0x132) = GW(u16, 0x1A);
    SV(u32, 0x180) = GW(u32, 0xC);
    SV(u32, 0x184) = GW(u32, 0x1C);
    SV(u32, 0x188) = GW(u32, 0x20);
    SV(u32, 0x18C) = GW(u32, 0x24);
    SV(u32, 0x1D00) = GW(u32, 0x28);
    SV(u32, 0x1D04) = GW(u32, 0x2C);
    SV(u32, 0x1D08) = GW(u32, 0x30);
    SV(u32, 0x1D0C) = GW(u32, 0x34);
    SV(u32, 0x1D10) = GW(u32, 0x38);
    SV(u32, 0x1D14) = GW(u32, 0x3C);
    SV(u16, 0x1D18) = GW(u16, 0x40);
    SV(u16, 0x1D1A) = GW(u16, 0x42);
    SV(u16, 0x1D1C) = GW(u16, 0x44);
    SV(u16, 0x1D1E) = GW(u16, 0x46);
    SV(u16, 0x1D20) = GW(u16, 0x48);
    SV(u16, 0x1D22) = GW(u16, 0x4A);
    SV(u32, 0x190) = GW(u32, 0x4C);
    SV(u8, 0x194) = GW(u8, 0x50);
    SV(u8, 0x195) = GW(u8, 0x51);
    SV(u8, 0x196) = GW(u8, 0x52);
    SV(u8, 0x197) = GW(u8, 0x53);
    SV(u16, 0x1D0) = GW(u16, 0x60);
    SV(u8, 0x204) = GW(u8, 0x78);
    SV(u8, 0x205) = GW(u8, 0x79);
    SV(u8, 0x206) = GW(u8, 0x7A);
    SV(u8, 0x207) = GW(u8, 0x7B);
    SV(u8, 0x200) = GW(u8, 0x7C);
    SV(u8, 0x201) = GW(u8, 0x7D);
    SV(u16, 0x1D2) = GW(u16, 0x62);
    SV(u32, 0x1E0) = GW(u32, 0x64);
    SV(u8, 0x198) = GW(u8, 0x54);
    SV(u8, 0x199) = GW(u8, 0x55);
    SV(u8, 0x19A) = GW(u8, 0x56);
    SV(u8, 0x19C) = GW(u8, 0x58);
    SV(u8, 0x19D) = GW(u8, 0x59);
    SV(u8, 0x19E) = GW(u8, 0x5A);
    SV(u8, 0x19F) = GW(u8, 0x5B);
    SV(Raw8, 0x1C0) = PW(Raw8, 0x14);
    SV(u16, 0x1C8) = PW(u16, 0x56);
    SV(u16, 0x1CC) = PW(u16, 0x6E);
    SV(u16, 0x1CE) = PW(u16, 0xB0);
    SV(u8, 0x1D4) = PW(u8, 0x16A);
    SV(u8, 0x1D5) = PW(u8, 0x16B);
    SV(u8, 0x1D6) = PW(u8, 0x16C);
    SV(u8, 0x1D8) = PW(u8, 0x170);
    SV(u8, 0x1D9) = PW(u8, 0x171);
    SV(u8, 0x1DA) = PW(u8, 0x172);
    SV(u8, 0x1DB) = PW(u8, 0x173);
    SV(u8, 0x1DC) = PW(u8, 0x44C);
    SV(u8, 0x1DE) = PW(u8, 0x44E);
    SV(u8, 0x1DF) = PW(u8, 0x44F);
    SV(u32, 0x208) = PW(u32, 0x450);
    /* PS1-layout: the copy targets are offsets of the save image in the ring (image + 0x20C, 0x1C80, 0x22C, 0x380, 0x480, 0x1280, 0x1D40) */
    Memory_copy_blocks32(((PL_WORK *)player)->buster_part_order, image + 0x20C, 1);
    Memory_copy_blocks32(((PL_WORK *)player)->f474, image + 0x1C80, 4);
    Memory_copy_blocks32(&((PL_WORK *)player)->f4F4, image + 0x22C, 8);
    Memory_copy_blocks32(Sce_flag, image + 0x380, 8);
    Memory_copy_blocks32(Stage_choice_words, image + 0x480, 0x70);
    Memory_copy_blocks32(Map_visit_words, image + 0x1280, 0x50);
    Memory_copy_blocks16(game + 0x84, image + 0x1D40, 0xF);
}

#undef SV
#undef GW
#undef PW

/* Before a card write, seal the image in Cd_sector_ring. Seed each of its six
 * blocks with two rand() calls, store three checksums after each seed, and write
 * four combined words at 0x7BC..0x7BF (PS1-layout word indices). */
void Save_image_seal(void) {
    u32 sum[3];
    u32 *ring = Cd_sector_ring.words;
    u32 index;
    u32 payload;
    u32 seed_hi;
    u32 seed_lo;

#define SAVE_SEED(n)    \
    seed_hi = rand();   \
    seed_lo = rand();   \
    seed_hi <<= 16;     \
    seed_hi |= seed_lo; \
    Cd_sector_ring.words[n] = seed_hi
    SAVE_SEED(0x5C);
    SAVE_SEED(0x6C);
    SAVE_SEED(0x7C);
    SAVE_SEED(0xDC);
    SAVE_SEED(0x74C);
#undef SAVE_SEED
    {
        u32 seed_high = rand();
        u32 seed_low = rand();
        Cd_sector_ring.words[0x7B8] = (seed_high << 16) | seed_low;
    }
#define SAVE_SEAL(first, end, m0, m1, m2)            \
    for (index = 0; index < 3; index++) {            \
        sum[index] = 0;                              \
    }                                                \
    for (index = first; index < end; index++) {      \
        payload = ring[index];                       \
        sum[0] += (payload << 16) | (payload >> 16); \
        if (index & 1) {                             \
            sum[1] += payload ^ (ring[end] + index); \
        } else {                                     \
            sum[2] += payload ^ (ring[end] + index); \
        }                                            \
    }                                                \
    ring[end + 1] = (ring[end] ^ m0) + sum[0];       \
    ring[end + 2] = (ring[end] ^ m1) + sum[1];       \
    ring[end + 3] = (ring[end] ^ m2) + sum[2]
    SAVE_SEAL(0x00, 0x5C, 0x00000000, 0xE1E1E1E1, 0x57575757);
    SAVE_SEAL(0x60, 0x6C, 0xFFFFFFFF, 0x33333333, 0xCCCCCCCC);
    SAVE_SEAL(0x70, 0x7C, 0x69696969, 0x2B2B2B2B, 0xB8B8B8B8);
    SAVE_SEAL(0x80, 0xDC, 0x00000000, 0x1E1E1E1E, 0x75757575);
    SAVE_SEAL(0xE0, 0x74C, 0xFFFFFFFF, 0x33333333, 0xCCCCCCCC);
    SAVE_SEAL(0x750, 0x7B8, 0x96969696, 0xB2B2B2B2, 0x8B8B8B8B);
#undef SAVE_SEAL
    ring[0x7BD] = ((ring[0x5D] + ring[0x6D]) ^ ring[0x5C]) + ((ring[0x7D] + ring[0xDD]) ^ ring[0x7C]) + ((ring[0x74D] + ring[0x7B9]) ^ ring[0x74C]);
    ring[0x7BE] = ((ring[0x5E] + ring[0x6E]) ^ ring[0x6C]) + ((ring[0x7E] + ring[0xDE]) ^ ring[0xDC]) + ((ring[0x74E] + ring[0x7BA]) ^ ring[0x7B8]);
    ring[0x7BF] = ((ring[0x5F] + ring[0x6F]) ^ ring[0x5C]) + ((ring[0x7F] + ring[0xDF]) ^ ring[0x6C]) + ((ring[0x74F] + ring[0x7BB]) ^ ring[0x7C]);
    ring[0x7BC] = ~ring[0x7BD] + (ring[0x7BE] ^ 0xAAAAAAAA) + (ring[0x7BF] ^ 0x55555555);
}

/* The load's unpacker, the inverse of Save_image_build: copies the loaded image's fields (the ring's copy in Player_work's and the save's areas) back into
 * Game_work and the stage and mode bytes, in the order of the original (its loads are grouped by the compiler, not by the source); the request bytes
 * Stage_downtown_setup_request / Stage_city_hall_setup_request are cleared after the word is stored, the two counters at +0x1B76 and +0x1B77 are zeroed when out of range (0x18, 6), the eight bytes at
 * D_800C3560 come from Save_image_player_position_block unaligned, D_800C3570 is set to 2.
 * The word at +0x64 and the two counters are reached as Game_work fields (Game_work + offset), the request bytes through Stage_downtown_setup_request / Stage_city_hall_setup_request: cc1
 * then gives each access its own lui, as the asm has it. With the symbols Stage_downtown_setup_request / Game_downtown_unit_count / Game_city_hall_unit_count throughout cc1 keeps each
 * address in a register (58 differing lines); with the halfword also through Game_work + 0x64, 7. */
extern u32 Game_play_frames[]; /* the frame counter (30 per second) */
extern s32 D_800B5ED8[], Save_image_clear_frames[], Save_image_play_frames[], Save_image_zenny[], Save_image_zenny_spent_0[], Save_image_zenny_spent_1[], Save_image_life_lost_total[], D_800B5F90[], Save_image_project_total_0[];
extern s32 Save_image_project_total_1[], Save_image_project_total_2[], Save_image_project_total_3[], Save_image_project_total_5[], Save_image_project_total_4[], D_800C1B20[], Game_clear_frames[], Game_zenny[];
extern s32 Game_zenny_spent_0[], Game_zenny_spent_1[], Game_project_total_0[], Game_project_total_1[], Game_project_total_2[], Game_project_total_3[], Game_life_lost_total[];
extern u8 Save_image_player_position_block[], D_800C3560[]; /* eight bytes each, copied unaligned */
extern u8 D_800C3570[];
extern u16 Save_image_clear_count[], Save_image_ending_flag[], Save_image_player_yaw[], Save_image_fade_level[], D_800B5F82[], D_800B7AC8[], D_800B7ACA[], D_800B7ACC[], D_800B7ACE[];
extern u16 D_800B7AD0[], D_800B7AD2[], Game_clear_count[], Game_ending_flag[], D_800C1B50[], D_800C1B52[], D_800C1B54[], D_800C1B56[], D_800C1B58[];
extern u16 D_800C1B5A[], Game_fade_level[], D_800C1B72[], D_800C356A[];
extern u8 Save_image_stage[], Save_image_entry[], D_800B5F46[], Save_image_pending_chapter[], Save_image_pad_mask_selection[], Save_image_aim_pitch_button_select[], Save_image_manual_aim_forced[], Save_image_sound_mono[], Save_image_map_marker_hidden[];
extern u8 Save_image_scene_skip_allowed[], Save_image_stage_mode[], Save_image_start_count[], Save_image_start_count_limit[], D_800B5FB4[], D_800B5FB5[], D_800B5FB6[], D_800B5FB7[];
extern u8 D_800C1B62[], Game_pending_chapter[], Game_aim_pitch_button_select[], Game_manual_aim_forced[], Game_sound_mono[], Game_map_marker_hidden[], Game_scene_skip_allowed[];
extern u8 D_800C1B88[];
extern u8 Stage_downtown_setup_request[], Stage_city_hall_setup_request[]; /* Game_work +0x64 / +0x65, the timer set-up request bytes (scene.h): unsized, absolute at -G32 */
extern s8 D_800C356D[];

/* Restores Game_work and related globals from the save buffers when Game_init_state sees mask 0x01
 * at Game_work +0x82. Clears the two timer setup requests and zeroes the restored counters at
 * +0x66/+0x67 when they are out of range. */
void Game_restore_saved_work(void) {
    D_800C1B20[0] = D_800B5ED8[0];
    Game_clear_frames[0] = Save_image_clear_frames[0];
    Game_clear_count[0] = Save_image_clear_count[0];
    Game_ending_flag[0] = Save_image_ending_flag[0];
    Game_play_frames[0] = Save_image_play_frames[0];
    Game_zenny[0] = Save_image_zenny[0];
    Game_zenny_spent_0[0] = Save_image_zenny_spent_0[0];
    Game_zenny_spent_1[0] = Save_image_zenny_spent_1[0];
    Game_project_total_0[0] = Save_image_project_total_0[0];
    Game_project_total_1[0] = Save_image_project_total_1[0];
    Game_project_total_2[0] = Save_image_project_total_2[0];
    Game_project_total_3[0] = Save_image_project_total_3[0];
    Game_project_total_5[0] = Save_image_project_total_5[0];
    Game_project_total_4[0] = Save_image_project_total_4[0];
    D_800C1B50[0] = D_800B7AC8[0];
    D_800C1B52[0] = D_800B7ACA[0];
    D_800C1B54[0] = D_800B7ACC[0];
    D_800C1B56[0] = D_800B7ACE[0];
    D_800C1B58[0] = D_800B7AD0[0];
    D_800C1B5A[0] = D_800B7AD2[0];
    Game_life_lost_total[0] = Save_image_life_lost_total[0];
    Game_stage[0] = Stage_request_stage[0] = Save_image_stage[0];
    D_800C1B61[0] = Stage_request_entry[0] = Save_image_entry[0];
    D_800C1B62[0] = D_800B5F46[0];
    Game_pending_chapter[0] = Save_image_pending_chapter[0];
    Game_fade_level[0] = Save_image_fade_level[0];
    D_800C1B88[0] = D_800B5FB4[0];
    D_800C1B89[0] = D_800B5FB5[0];
    D_800C1B8A[0] = D_800B5FB6[0];
    D_800C1B8B[0] = D_800B5FB7[0];
    Game_start_count[0] = Save_image_start_count[0];
    Game_start_count_limit[0] = Save_image_start_count_limit[0];
    D_800C1B72[0] = D_800B5F82[0];
    *(s32 *)(&PS1_RAM_REF(u8, Game_work[0]) + 0x64) = D_800B5F90[0]; /* PS1-layout: Game_work +0x64 */
    PS1_SET_BYTE_PAIR(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0], 0, 0); /* the two named request bytes (the low halfword just stored through opaque Game_work); the enclosing view is opaque, so these may alias it. One PS1 halfword store. */
    if (PS1_RAM_REF(u8, Game_work[0x66]) >= 0x18) { /* PS1-layout: the counters at +0x66 and +0x67 */
        PS1_RAM_REF(u8, Game_work[0x66]) = 0;
    }
    if (PS1_RAM_REF(u8, Game_work[0x67]) >= 6) {
        PS1_RAM_REF(u8, Game_work[0x67]) = 0;
    }
    *(Raw8 *)D_800C3560 = *(Raw8 *)Save_image_player_position_block;
    D_800C3570[0] = 2;
    D_800C356D[0] = 0;
    Game_pad_mask_selection[0] = Save_image_pad_mask_selection[0];
    Game_aim_pitch_button_select[0] = Save_image_aim_pitch_button_select[0];
    Game_manual_aim_forced[0] = Save_image_manual_aim_forced[0];
    Game_sound_mono[0] = Save_image_sound_mono[0];
    Game_map_marker_hidden[0] = Save_image_map_marker_hidden[0];
    Game_scene_skip_allowed[0] = Save_image_scene_skip_allowed[0];
    Game_stage_mode[0] = Save_image_stage_mode[0];
    D_800C356A[0] = Save_image_player_yaw[0];
}

/* Checks the save image's checksums in Cd_sector_ring (Save_image_seal made them; the layout is described above it): for each of the six blocks the
 * three sums are taken again from its words and seed word and compared with the three result words after the seed, then the four combined words; 3 at the
 * first one that differs, else 0. Called by Card_slot_save_load after a load that read the file. The blocks are written out, one SAVE_CHECK each. */
s32 Save_image_check(void) {
    u32 sum[3];
    u32 *ring = Cd_sector_ring.words;
    u32 i;
    u32 w;

#define SAVE_CHECK(first, end, m0, m1, m2)                     \
    for (i = 0; i < 3; i++) {                                  \
        sum[i] = 0;                                            \
    }                                                          \
    for (i = first; i < end; i++) {                            \
        w = ring[i];                                           \
        sum[0] += (w << 16) | (w >> 16);                       \
        if (i & 1) {                                           \
            sum[1] += w ^ (ring[end] + i);                     \
        } else {                                               \
            sum[2] += w ^ (ring[end] + i);                     \
        }                                                      \
    }                                                          \
    if (ring[end + 1] != (ring[end] ^ m0) + sum[0]) {          \
        return 3;                                              \
    }                                                          \
    if (ring[end + 2] != (ring[end] ^ m1) + sum[1]) {          \
        return 3;                                              \
    }                                                          \
    if (ring[end + 3] != (ring[end] ^ m2) + sum[2]) {          \
        return 3;                                              \
    }
    SAVE_CHECK(0x00, 0x5C, 0x00000000, 0xE1E1E1E1, 0x57575757)
    SAVE_CHECK(0x60, 0x6C, 0xFFFFFFFF, 0x33333333, 0xCCCCCCCC)
    SAVE_CHECK(0x70, 0x7C, 0x69696969, 0x2B2B2B2B, 0xB8B8B8B8)
    SAVE_CHECK(0x80, 0xDC, 0x00000000, 0x1E1E1E1E, 0x75757575)
    SAVE_CHECK(0xE0, 0x74C, 0xFFFFFFFF, 0x33333333, 0xCCCCCCCC)
    SAVE_CHECK(0x750, 0x7B8, 0x96969696, 0xB2B2B2B2, 0x8B8B8B8B)
#undef SAVE_CHECK
    if (ring[0x7BD] != ((ring[0x5D] + ring[0x6D]) ^ ring[0x5C]) + ((ring[0x7D] + ring[0xDD]) ^ ring[0x7C]) + ((ring[0x74D] + ring[0x7B9]) ^ ring[0x74C])) {
        return 3;
    }
    if (ring[0x7BE] != ((ring[0x5E] + ring[0x6E]) ^ ring[0x6C]) + ((ring[0x7E] + ring[0xDE]) ^ ring[0xDC]) + ((ring[0x74E] + ring[0x7BA]) ^ ring[0x7B8])) {
        return 3;
    }
    if (ring[0x7BF] != ((ring[0x5F] + ring[0x6F]) ^ ring[0x5C]) + ((ring[0x7F] + ring[0xDF]) ^ ring[0x6C]) + ((ring[0x74F] + ring[0x7BB]) ^ ring[0x7C])) {
        return 3;
    }
    return ring[0x7BC] != ~ring[0x7BD] + (ring[0x7BE] ^ 0xAAAAAAAA) + (ring[0x7BF] ^ 0x55555555) ? 3 : 0;
}

/* The part of Game_work (PS1-layout, 0x210 bytes) Game_reset_start_work resets;
 * the fields are named by offset, their meaning is not known. */
typedef struct {
    u8 pad00[0xC];
    s32 w0C;
    u8 pad10[0xC];
    s32 w1C[9];  /* 0x1C..0x3F */
    s16 w40[6];  /* 0x40..0x4B */
    s32 w4C;
    u16 stage;   /* 0x50, Game_stage */
    u8 pad52[8];
    s8 b5A;
    u8 pad5B[5];
    s16 w60;
    s16 w62;
    s32 w64;
    u8 pad68[0x10];
    s8 b78;
    s8 b79;
    s8 b7A;
    s8 b7B;
    s8 b7C;
    s8 b7D;
    u8 pad7E[4];
    s8 b82;      /* flags: 0x80 = keep the mode byte at 0xFF */
    u8 pad83[0x210 - 0x83];
} ResetWork;
PS1_LAYOUT(ResetWork, 0x210);

extern u8 D_800C3570[];      /* the byte at 0x18 of Stage_request (Stg_req b18) */

/* Initialize Game_work for the start path in Game_init_state.
 * The stage and flag 0x80 pick the mode byte. Set the related record's
 * +0x15 byte last. The local base address is set once, with no call
 * before its only use (Q2, 2026-11-02). */
void Game_reset_start_work(void) {
    ResetWork *game = (ResetWork *)Game_work;
    Stg_req *rec = Stage_request;

    game->w60 = 0x80;
    game->b79 = -1;
    game->b7A = -1;
    game->b5A = 1;
    game->w0C = 0;
    game->w1C[0] = 0;
    game->w1C[1] = 0;
    game->w1C[2] = 0;
    game->w1C[3] = 0;
    game->w1C[4] = 0;
    game->w1C[5] = 0;
    game->w1C[6] = 0;
    game->w1C[7] = 0;
    game->w1C[8] = 0;
    game->w40[0] = 0;
    game->w40[1] = 0;
    game->w40[2] = 0;
    game->w40[3] = 0;
    game->w40[4] = 0;
    game->w40[5] = 0;
    game->w4C = 0;
    game->b78 = 0;
    game->b7B = 0;
    game->b7C = 0;
    game->b7D = 0;
    game->w62 = 0;
    game->w64 = 0;
    D_800C3570[0] = ((game->b82 & 0x80) || game->stage == STAGE_OPENING_RUIN) ? 0xFF : 2;
    rec->b15 = 1;
}

extern s16 Card_screen_work;
extern s32 Card_screen_state[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Boot and both paths back to the title clear the card screen's
 * active halfword and the word containing its state, substate, step
 * and flag bytes. Card_screen_step uses the state to select a handler. */
void Card_clear_screen_work(void) {
    Card_screen_work = 0;
    Card_screen_state[0] = 0;
}

typedef s32 ScreenFn(ScreenWork *w);

extern u32 Card_screen_state_handlers[]; /* per state: PS1 code address of the handler */
extern u32 Card_screen_substate_handlers[]; /* per sub-state: PS1 code address of the handler */
extern u16 Pad_state_port1_now[], Pad_state_port1_edge[];
extern s16 Card_screen_mode[];
extern u16 Card_screen_pad_state[], Card_screen_pad_edge[];

/* Data the screens read (all PS1-layout; [] keeps absolute addressing). Texts are PS1 addresses of message data, passed on to Moji_start_slot_message. */
extern u32 Card_no_saves_message[], Card_load_no_space_message[], Card_save_heading_message[], Card_save_choose_card_message_1[], Card_save_choose_card_message_2[], Card_port_messages[], Card_reading_slots_message[], Card_unavailable_message[], Card_save_no_space_message[];
extern u32 Card_format_prompt[], Card_format_wait_message[], Card_format_success_message[], Card_format_failure_message[], Card_slot_read_error_message[], Card_load_heading_message[], Card_load_choose_card_message_1[], Card_load_choose_card_message_2[], Card_load_format_message[];
/* The 0x180-byte card slot record: Save_image_build writes the stage index
 * at +0x100 and the eight play-time glyphs at +0x101; the card UI keeps its
 * read-status byte at +0x109. The first 0x100 bytes are the card header. */
typedef struct {
    u8 header[0x100];
    u8 location_label;
    u8 time_glyphs[8];
    u8 read_status;
    u8 tail[0x76];
} SaveSlotRecord;
PS1_LAYOUT(SaveSlotRecord, 0x180);
STATIC_ASSERT((long)&((SaveSlotRecord *)0)->location_label == 0x100, save_slot_location_label);

extern u8 Save_slot_records[];  /* the five save slot records, 0x180 bytes each */
extern u32 Save_slot_label_buffers[]; /* per slot: PS1 address of its 13-byte buffer */
extern u32 Save_slot_time_buffers[]; /* per slot: PS1 address of its 8-byte buffer */
extern u32 Save_file_names[]; /* per slot: PS1 address of the file name */
extern u8 Save_location_labels[][13]; /* 13-byte rows, indexed by the slot's byte at +0x100 */
extern u8 Save_slot_no_space_label[];  /* the 13-byte rows of a card with another game's files, a card to be formatted and a bad one */
extern u8 Save_slot_read_error_label[];
extern u8 Save_slot_blank_time_glyphs[];  /* the 8 default bytes */
extern u8 Moji_slot_and_weapon_glyphs[];  /* per slot: the byte stored just before its 13-byte buffer */

/* One step of the card screens: takes the mode, the pad edge word (Pad_state_port1_edge) and the pad state word (Pad_state_port1_now) into the work block and
 * runs the state's handler (the value it returns, 1 while the screen goes on, is the handler's).
 * PS1_RAM_REF makes the shared block opaque on PC; the separate PS1 names preserve the original address loads. */
s32 Card_screen_step(s32 mode) {
    u32 edge = Pad_state_port1_edge[0];
    u32 pad = Pad_state_port1_now[0];
    s32 state = PS1_RAM_REF(s8, *(s8 *)Card_screen_state);

    PS1_RAM_REF(s16, Card_screen_mode[0]) = mode;
    PS1_RAM_REF(u16, Card_screen_pad_edge[0]) = edge;
    PS1_RAM_REF(u16, Card_screen_pad_state[0]) = pad;
    return PS1_FN(ScreenFn, Card_screen_state_handlers[state])((ScreenWork *)&PS1_RAM_REF(s16, Card_screen_work));
}

void Save_slots_init(void);
s32 Card_step_save_screen(ScreenWork *screen);
s32 Card_step_load_screen(ScreenWork *screen);

/* State 0 activates the card screen. Selects load mode (0) or save mode, resets
 * the sub-state and step, initializes the slot list and returns the first step's result. */
s32 Card_open_screen(ScreenWork *screen) {
    s32 result;

    screen->active = 1;
    if (screen->mode == 0) {
        screen->state = 2;
        screen->sub = 0;
        PS1_SET_BYTE_PAIR(screen->step, screen->flag7, 0, 0);
        Save_slots_init();
        result = Card_step_load_screen(screen);
    } else {
        screen->state = 1;
        screen->sub = 0;
        PS1_SET_BYTE_PAIR(screen->step, screen->flag7, 0, 0);
        Save_slots_init();
        result = Card_step_save_screen(screen);
    }
    return result;
}

/* State 1 advances the save screen by dispatching its current sub-state. Returns 0. */
s32 Card_step_save_screen(ScreenWork *screen) {
    PS1_FN(ScreenFn, Card_screen_substate_handlers[screen->sub])(screen);
    return 0;
}

/* State 2 advances the load screen by dispatching its current sub-state. Returns 0. */
s32 Card_step_load_screen(ScreenWork *screen) {
    PS1_FN(ScreenFn, Card_screen_substate_handlers[screen->sub])(screen);
    return 0;
}

/* State 3 closes the card screen. Clear the active halfword and reset
 * the state bytes for the next open, leaving the selected mode intact. */
s32 Card_close_screen(ScreenWork *screen) {
    screen->active = 0;
    PS1_SET_BYTE_QUAD(screen->state, screen->sub, screen->step, screen->flag7, 0, 0, 0, 0);
    screen->state = 0;
    return 1;
}

extern u8 Card_selected_port;
extern s32 D_80098A58[];

/* Sub-state 0, the card choice: step 0 clears the text slots and starts the three texts of the screen (the load or the save set, by the state
 * 1), step 1 waits for a choice in D_80098A58 (bit 30 with the choice in the low byte): 0 and 1 are the two slots (kept in Card_selected_port, on to
 * sub-state 1), 2 is back (state 3). Returns 1.
 * codegen (MATCHING since m7-swfix25): the choice as a switch on an s16 local gives the asm's bounds test, arm order and the two copies of the
 * byte (the switch's and the store's). */
s32 Card_choose_card(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
            Moji_start_slot_message(1, Card_save_choose_card_message_1[0], -1);
            Moji_start_slot_message(2, Card_save_choose_card_message_2[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
            Moji_start_slot_message(1, Card_load_choose_card_message_1[0], -1);
            Moji_start_slot_message(2, Card_load_choose_card_message_2[0], -1);
        }
        w->step++;
        /* fall through */
    case 1: {
        u32 v = D_80098A58[0];

        if (v & 0x40000000) {
            /* NEEDED: the choice as an s16 of the low byte (as s32: 7 differing lines, 304 B; without the mask: 4): the asm's two copies of the byte. */
            s16 choice = v & 0xFF;

            switch (choice) {
            case 0:
            case 1:
                w->sub = 1;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                Card_selected_port = choice;
                break;
            case 2:
                w->state = 3;
                break;
            }
        }
        break;
    }
    }
    return 1;
}


/* Sub-state 1, loading the five slots: step 0 starts the three texts and the wait (0xF, at +0xC), calls Save_slots_init and goes on; step 1 counts
 * the wait down and, at 0, loads each slot's file (Card_file_read into the 0x180-byte record, its result one of -1 .. 4) and acts on the result:
 * -1 marks the record (+0x109) 1, 0 fills the slot's 13-byte buffer from the row for its +0x100 and its 8 bytes from the record's +0x101 and clears
 * +0x109, 1 leaves for sub-state 2, 2 (counted; the fifth time sub-state 3) resets the record to the defaults (+0x109 = 2, +0x100 = 0), 4 leaves for
 * sub-state 4, anything else (3) sets the defaults of Save_slot_read_error_label with +0x109 = 3 and the flag at +7; after the five slots, state 2 with all five
 * -1 goes to sub-state 6, else on to step 2; step 2 shows Card_slot_read_error_message and goes on when the flag at +7 is set, else to sub-state 5; step 3 goes to
 * sub-state 5 once D_80098A58 holds bit 19. Returns 0 when it leaves for another sub-state from step 1, else 1.
 * MATCHING (m7-lane6big2): the steps end in `break` to one `return 1` (the asm shares the step++ and sub-state 5 tails), case 5 follows the
 * default, the chained stores write the record before the slot's buffer, the flag +7 is an s8 (lb). Equivalence test (kept from the FUNCTIONAL
 * stage): src/pc/functest/Card_load_slots.c. */
s32 Card_load_slots(ScreenWork *w) {
    s16 i;         /* the halfwords are the asm's (sll/sra 16 at each step); as s32: 101 differing lines, 1,164 B */
    s16 res;       /* as s32: 29 lines, 1,212 B */
    s16 n_missing; /* as s32: 16 lines, 1,212 B */
    s16 n_bad;     /* as s32: 37 lines, 1,208 B */
    u8 *rec;
    s16 j;         /* as s32: 129 lines, 1,112 B; asm: `sll a1,s2,16; sra a1,a1,16` narrows the counter (s2/a1) that an addiu steps */

    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
        }
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        Moji_start_slot_message(2, Card_reading_slots_message[0], -1);
        w->timer = 0xF;
        w->step++;
        Save_slots_init();
        break;
    case 1:
        w->timer--;
        if (w->timer != 0) {
            break;
        }
        n_bad = 0;
        n_missing = 0;
        for (i = 0; i < 5; i++) {
            rec = Save_slot_records + i * 0x180;
            PC_HOOK(timer_file, 1);
            res = Card_file_read(Card_selected_port, PS1_P(char, Save_file_names[i]), rec, 0x180) + 1;
            PC_HOOK(timer_file, 0);
            switch (res) {
            case 0:
                rec[0x109] = 1;
                n_missing++;
                break;
            case 1:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, Save_slot_label_buffers[i])[j] = Save_location_labels[((SaveSlotRecord *)rec)->location_label][j];
                }
                PC_HOOK(save_label, 1, rec, PS1_P(u8, Save_slot_label_buffers[i]));
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, Save_slot_time_buffers[i])[j] = (rec + j)[0x101];
                }
                rec[0x109] = 0;
                break;
            case 2:
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            case 3:
                n_bad++;
                if (n_bad == 5) {
                    w->sub = 3;
                    PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                    return 0;
                }
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, Save_slot_label_buffers[i])[j] = Save_slot_no_space_label[j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, Save_slot_time_buffers[i])[j] = (rec + j)[0x101] = Save_slot_blank_time_glyphs[j];
                }
                rec[0x109] = 2;
                rec[0x100] = 0;
                break;
            default:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, Save_slot_label_buffers[i])[j] = Save_slot_read_error_label[j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, Save_slot_time_buffers[i])[j] = (rec + j)[0x101] = Save_slot_blank_time_glyphs[j];
                }
                w->flag7 = 1;
                rec[0x109] = 3;
                break;
            case 5:
                w->sub = 4;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            }
        }
        if (w->state == 2 && n_missing == 5) {
            w->sub = 6;
            PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            return 0;
        }
        w->step++;
        break;
    case 2:
        if (w->flag7 != 0) {
            Moji_start_slot_message(2, Card_slot_read_error_message[0], -1);
            w->step++;
        } else {
            w->sub = 5;
            PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
        }
        break;
    case 3:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 5;
            PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
        }
        break;
    }
    return 1;
}


/* Card screen sub-state 2. Shows the unavailable-card message for the
 * selected slot with the current save or load prompt. After acknowledgment,
 * returns to card selection. */
s32 Card_show_unavailable_step(ScreenWork *screen) {
    switch (screen->step) {
    case 0:
        Moji_work_stop_all();
        if (screen->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
        }
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        Moji_start_slot_message(2, Card_unavailable_message[0], -1);
        screen->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            screen->sub = 0;
            PS1_SET_BYTE_PAIR(screen->step, screen->flag7, 0, 0);
        }
        break;
    }
    return 1;
}


/* Shows the selected card's no-space message in sub-state 3.
 * Entry follows a failed save for lack of blocks or five missing slot
 * files on a full card. The response returns to card selection. */
s32 Card_show_no_space_step(ScreenWork *screen) {
    switch (screen->step) {
    case 0:
        Moji_work_stop_all();
        if (screen->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
            Moji_start_slot_message(2, Card_save_no_space_message[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
            Moji_start_slot_message(2, Card_load_no_space_message[0], -1);
        }
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        screen->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            screen->sub = 0;
            PS1_SET_BYTE_PAIR(screen->step, screen->flag7, 0, 0);
        }
        break;
    }
    return 1;
}

extern s16 Card_format_choice;

/* Card screen sub-state 4. Offer to format the selected card in save mode
 * and poll it while awaiting a reply. On confirmation, wait briefly, format
 * the card, and show the result before returning to the matching screen. */
s32 Card_format_step(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        if (w->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
            Moji_start_slot_message(2, Card_format_prompt[0], -1);
            w->step++;
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
            Moji_start_slot_message(2, Card_load_format_message[0], -1);
            w->step = 5;
        }
        w->wait = 0x1E;
        break;
    case 1:
        if (D_80098A58[0] & 0x40000000) {
            /* `& 0xFF` kept: without it 3 differing lines (formlint) */
            s32 choice = D_80098A58[0] & 0xFF;

            Card_format_choice = choice;
            if (choice == 0) {
                Moji_start_slot_message(2, Card_format_wait_message[0], -1);
                w->timer = 0xF;
                w->step++;
            } else {
                w->sub = 0;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            }
        } else if (w->wait != 0) {
            w->wait--;
        } else {
            w->wait = 0x1E;
            if (Card_probe(Card_selected_port) == 0) {
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            }
        }
        break;
    case 2:
        w->timer--;
        if (w->timer == 0) {
            s32 format_result = Card_format(Card_selected_port);

            w->step += 2 + format_result;
        }
        break;
    case 3:
        Moji_start_slot_message(2, Card_format_failure_message[0], -1);
        w->step += 2;
        break;
    case 4:
        Moji_start_slot_message(2, Card_format_success_message[0], -1);
        w->step++;
        break;
    case 5:
        if (D_80098A58[0] & 0x80000) {
            if (w->state == 1) {
                w->sub = 1;
            } else {
                w->sub = 0;
            }
            PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
        }
        break;
    }
    return 1;
}

extern u32 Card_save_heading_message[], Card_choose_slot_message[], Card_chosen_slot_message[], Card_save_confirm_prompt[], Card_save_wait_message[], Card_save_success_message[], Card_save_failure_message[], Card_load_confirm_prompt[], Card_load_wait_message[], Card_load_success_message[], Card_load_failure_message[];
extern u8 Save_selected_slot;
extern u8 D_800C1B92[]; /* a byte of Game_work */
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
s32 Save_image_check(void);

/* Sub-state 5, the save slots are shown and one is picked (state 1: save, 2: load): step 0 starts the texts (the state's, the slot's, then Card_choose_slot_message's)
 * and the wait (0x1E); step 1 waits for a choice in D_80098A58 (bit 29 or 30 with the choice in the low byte: 5 is back, to sub-state 0 with the sound
 * 0x83): the record of the choice (Save_slot_records + 0x180 * choice) must have +0x109 0 (state 2) or under 3 (state 1), else the sound 0x83; with the
 * choice the record's 13- and 8-byte buffers go to the selected slot's pair, the byte before the 13-byte one comes from Moji_slot_and_weapon_glyphs, the texts follow,
 * step 2, the sound 0x82; without one the wait counts down and at 0 the card is polled (Card_probe, 0 = no card: sub-state 2); step 2 waits for bit 30
 * (a nonzero choice leaves for sub-state 5; 0 shows the next text with the timer 0xF and step 3 (state 1) or step 10), else polls as step 1 does;
 * step 3 counts the timer down, packs and saves (Save_image_build, Save_image_seal, Card_file_write): 0 copies the ring's record buffers, step 4 and its
 * text; 1, 2 and 4 leave for sub-states 2, 3 and 4 (and return 0); -1 and the rest show the failure text, step 4; step 4 leaves for sub-state 0 on
 * bit 19; step 10 counts down and loads (Card_file_read, then on 0 the checksums of Save_image_check): 0 is the text and step 11, 1 and 4 leave for
 * sub-states 2 and 4 (and return 0), -1, 3 (a read error or a bad checksum) and the rest show the failure text, step 4; step 11 sets state 3 and bit 0
 * of D_800C1B92 on bit 31. Returns 1 otherwise. (The load switch lists 3 beside -1: five labels give the jump table the asm has.) */
s32 Card_slot_save_load(ScreenWork *w) {
    u8 *rec;
    s16 j; /* the halfwords are the asm's (sll/sra 16 at each step); as s32: 132 differing lines, 1,512 B against 1,576 */
    s16 result; /* a halfword result: the +1 of the switch before the sll/sra; as s32: 64 differing lines, 1,548 B */
    u32 sel;

    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
        }
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        Moji_start_slot_message(2, Card_choose_slot_message[0], -1);
        w->wait = 0x1E;
        w->step++;
        break;
    case 1:
        sel = D_80098A58[0];
        if (sel & 0x60000000) {
            Save_selected_slot = sel;
            if ((sel & 0xFF) == 5) {
                w->sub = 0;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                Sound_queue_command(0x83, 1, 0);
                break;
            }
            rec = Save_slot_records + (sel & 0xFF) * 0x180;
            if ((w->state == 2 && rec[0x109] == 0) || (w->state == 1 && rec[0x109] < 3)) {
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, Save_slot_label_buffers[5])[j] = Save_location_labels[((SaveSlotRecord *)rec)->location_label][j];
                }
                PC_HOOK(save_label, ((SaveSlotRecord *)rec)->read_status == 0, rec, PS1_P(u8, Save_slot_label_buffers[5]));
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, Save_slot_time_buffers[5])[j] = (rec + j)[0x101];
                }
                PS1_P(u8, Save_slot_label_buffers[5])[-2] = Moji_slot_and_weapon_glyphs[Save_selected_slot];
                Moji_start_slot_message(2, Card_chosen_slot_message[0], -1);
                if (w->state == 1) {
                    Moji_start_slot_message(3, Card_save_confirm_prompt[0], -1);
                } else {
                    Moji_start_slot_message(3, Card_load_confirm_prompt[0], -1);
                }
                w->step++;
                Sound_queue_command(0x82, 1, 0);
            } else {
                Sound_queue_command(0x83, 1, 0);
            }
            break;
        }
        if (w->wait != 0) {
            w->wait--;
        } else {
            w->wait = 0x1E;
            if (Card_probe(Card_selected_port) == 0) {
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            }
        }
        break;
    case 2:
        sel = D_80098A58[0];
        if (sel & 0x40000000) {
            if ((sel & 0xFF) != 0) {
                w->sub = 5;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            } else {
                if (w->state == 1) {
                    Moji_start_slot_message(3, Card_save_wait_message[0], -1);
                    w->step++;
                } else {
                    Moji_start_slot_message(3, Card_load_wait_message[0], -1);
                    w->step = 10;
                }
                w->timer = 0xF;
            }
            break;
        }
        if (w->wait != 0) {
            w->wait--;
        } else {
            w->wait = 0x1E;
            if (Card_probe(Card_selected_port) == 0) {
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
            }
        }
        break;
    case 3:
        w->timer--;
        if (w->timer == 0) {
            Save_image_build();
            PC_HOOK(save_pack, Cd_sector_ring.bytes);
            Save_image_seal();
            rec = Cd_sector_ring.bytes;
            result = Card_file_write(Card_selected_port, PS1_P(char, Save_file_names[Save_selected_slot]), rec, 0x1F00);
            switch (result) {
            case 0:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, Save_slot_label_buffers[5])[j] = Save_location_labels[((SaveSlotRecord *)rec)->location_label][j];
                }
                PC_HOOK(save_label, 1, rec, PS1_P(u8, Save_slot_label_buffers[5]));
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, Save_slot_time_buffers[5])[j] = (rec + j)[0x101];
                }
                w->step++;
                Moji_start_slot_message(3, Card_save_success_message[0], -1);
                break;
            case 1:
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            case 2:
                w->sub = 3;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            case 4:
                w->sub = 4;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            case -1:
            default:
                Moji_start_slot_message(3, Card_save_failure_message[0], -1);
                w->step++;
                break;
            }
        }
        break;
    case 4:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 0;
            PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
        }
        break;
    case 10:
        w->timer--;
        if (w->timer == 0) {
            PC_HOOK(timer_file, 1);
            result = Card_file_read(Card_selected_port, PS1_P(char, Save_file_names[Save_selected_slot]), Cd_sector_ring.bytes, 0x1F00);
            PC_HOOK(timer_file, 0);
            if (result == 0) {
                result = Save_image_check();
            }
            switch (result) {
            case 0:
                w->step++;
                Moji_start_slot_message(3, Card_load_success_message[0], -1);
                break;
            case 1:
                w->sub = 2;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            case -1:
            case 3:
            default:
                Moji_start_slot_message(3, Card_load_failure_message[0], -1);
                w->step = 4;
                break;
            case 4:
                w->sub = 4;
                PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0);
                return 0;
            }
        }
        break;
    case 11:
        if ((s32)D_80098A58[0] < 0) {
            w->state = 3;
            D_800C1B92[0] |= 1;
        }
        break;
    }
    return 1;
}


/* Card screen sub-state 6. Shows the no-saves message for the selected
 * card when all five files are absent. After acknowledgment, returns to
 * card selection. */
s32 Card_show_no_saves_step(ScreenWork *screen) {
    switch (screen->step) {
    case 0:
        Moji_work_stop_all();
        if (screen->state == 1) {
            Moji_start_slot_message(0, Card_save_heading_message[0], -1);
        } else {
            Moji_start_slot_message(0, Card_load_heading_message[0], -1);
        }
        Moji_start_slot_message(1, Card_port_messages[Card_selected_port], -1);
        Moji_start_slot_message(2, Card_no_saves_message[0], -1);
        screen->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            screen->sub = 0;
            PS1_SET_BYTE_PAIR(screen->step, screen->flag7, 0, 0);
        }
        break;
    }
    return 1;
}


/* Initializes the five slot records and their display buffers.
 * Rebuilds the header frames, clears the slot markers and restores the default
 * bytes before the save screen starts or reads card files. */
void Save_slots_init(void) {
    s32 slot;
    s32 byte_index;
    u8 *slot_record;

    for (slot = 0; slot < 5; slot++) {
        slot_record = Save_slot_records + slot * 0x180;
        Save_header_build(slot_record, Save_header_title);
        slot_record[0x109] = 0;
        slot_record[0x100] = 0;
        for (byte_index = 0; byte_index < 13; byte_index++) {
            PS1_P(u8, Save_slot_label_buffers[slot])[byte_index] = Save_location_labels[((SaveSlotRecord *)slot_record)->location_label][byte_index];
        }
        for (byte_index = 0; byte_index < 8; byte_index++) {
            PS1_P(u8, Save_slot_time_buffers[slot])[byte_index] = (slot_record + byte_index)[0x101] = Save_slot_blank_time_glyphs[byte_index];
        }
        PS1_P(u8, Save_slot_label_buffers[slot])[-2] = Moji_slot_and_weapon_glyphs[slot];
    }
}

extern u8 Moji_digit_glyphs[];  /* glyph per digit */

extern u32 Game_play_frames[]; /* the frame counter (30 per second) */
extern u8 Play_time_digit_hours_tens[], Play_time_digit_hours_ones[], Play_time_digit_minutes_tens[], Play_time_digit_minutes_ones[], Play_time_digit_seconds_tens[], Play_time_digit_seconds_ones[]; /* the six digits */
extern u8 Play_time_glyphs[], Play_time_glyph_hours_ones[], Play_time_glyph_minutes_tens[], Play_time_glyph_minutes_ones[], Play_time_glyph_seconds_tens[], Play_time_glyph_seconds_ones[];   /* their glyphs */

/* Format the 30 Hz play-time counter as six digits with hours wrapping at 100.
 * Game_step_frame refreshes the digits and their glyphs each frame. Save_image_build
 * copies the glyphs into the card image, and the separator glyphs stay in place. */
void Game_format_play_time(void) {
    u32 seconds, minutes, hours, digit;
    seconds = Game_play_frames[0] / 30;
    minutes = seconds / 60;
    digit = seconds % 10;
    Play_time_glyph_seconds_ones[0] = Moji_digit_glyphs[digit];
    Play_time_digit_seconds_ones[0] = digit;
    digit = (seconds % 60) / 10;
    Play_time_glyph_seconds_tens[0] = Moji_digit_glyphs[digit];
    Play_time_digit_seconds_tens[0] = digit;
    hours = minutes / 60;
    digit = minutes % 10;
    Play_time_glyph_minutes_ones[0] = Moji_digit_glyphs[digit];
    Play_time_digit_minutes_ones[0] = digit;
    digit = (minutes % 60) / 10;
    Play_time_glyph_minutes_tens[0] = Moji_digit_glyphs[digit];
    Play_time_digit_minutes_tens[0] = digit;
    digit = hours % 10;
    Play_time_glyph_hours_ones[0] = Moji_digit_glyphs[digit];
    Play_time_digit_hours_ones[0] = digit;
    digit = (hours % 100) / 10;
    Play_time_glyphs[0] = Moji_digit_glyphs[digit];
    Play_time_digit_hours_tens[0] = digit;
}

extern u8 Moji_clear_time_hours_tens[], Moji_clear_time_hours_ones[];
extern u8 Moji_clear_time_minutes_tens[], Moji_clear_time_minutes_ones[];
extern u8 Moji_clear_time_seconds_tens[], Moji_clear_time_seconds_ones[];
/* Formats the 30 Hz play-time snapshot taken at the end of st1b as hh:mm:ss.
 * The st15 epilogue prepares these digits before opening a Moji window.
 * Kind 4 of Moji_draw_CD_write_number_glyphs copies the six glyphs and
 * their two existing separators. */
void Moji_format_clear_time(void) {
    u32 seconds, minutes, hours, digit;
    seconds = (u32)Game_clear_frames[0] / 30;
    minutes = seconds / 60;
    digit = seconds % 10;
    Moji_clear_time_seconds_ones[0] = Moji_digit_glyphs[digit];
    digit = (seconds % 60) / 10;
    Moji_clear_time_seconds_tens[0] = Moji_digit_glyphs[digit];
    hours = minutes / 60;
    digit = minutes % 10;
    Moji_clear_time_minutes_ones[0] = Moji_digit_glyphs[digit];
    digit = (minutes % 60) / 10;
    Moji_clear_time_minutes_tens[0] = Moji_digit_glyphs[digit];
    digit = hours % 10;
    Moji_clear_time_hours_ones[0] = Moji_digit_glyphs[digit];
    digit = (hours % 100) / 10;
    Moji_clear_time_hours_tens[0] = Moji_digit_glyphs[digit];
}

extern u8 Play_time_digit_hours_tens[], Play_time_digit_hours_ones[], Play_time_digit_minutes_tens[], Play_time_digit_minutes_ones[], Play_time_digit_seconds_tens[], Play_time_digit_seconds_ones[]; /* the six digits */
extern u16 Save_title_digit_glyphs[], Save_title_slot_glyphs[]; /* two names of one halfword table (the second is its entry 1) */
extern u16 Save_title_slot_glyph[], Save_title_hours_tens_glyph[], Save_title_hours_ones_glyph[], Save_title_minutes_tens_glyph[], Save_title_minutes_ones_glyph[], Save_title_seconds_tens_glyph[], Save_title_seconds_ones_glyph[]; /* seven halfword results; incomplete arrays keep absolute addressing */

/* Encode the save slot and six play-time digits into the save title.
 * The slot uses entry n + 1 of the halfword glyph table. The digits
 * use their indices directly. Save_image_build copies the result
 * into the memory-card header. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 0x30-byte frame, which holds nothing; no same-file sibling (refused 2026-11-01 / 11-07) */
void Save_encode_title_glyphs(void) {
    u8 pad[8]; /* unused: the original's frame is 8 bytes larger */

    Save_title_slot_glyph[0] = Save_title_slot_glyphs[Save_selected_slot];
    Save_title_seconds_ones_glyph[0] = Save_title_digit_glyphs[Play_time_digit_seconds_ones[0]];
    Save_title_seconds_tens_glyph[0] = Save_title_digit_glyphs[Play_time_digit_seconds_tens[0]];
    Save_title_minutes_ones_glyph[0] = Save_title_digit_glyphs[Play_time_digit_minutes_ones[0]];
    Save_title_minutes_tens_glyph[0] = Save_title_digit_glyphs[Play_time_digit_minutes_tens[0]];
    Save_title_hours_ones_glyph[0] = Save_title_digit_glyphs[Play_time_digit_hours_ones[0]];
    Save_title_hours_tens_glyph[0] = Save_title_digit_glyphs[Play_time_digit_hours_tens[0]];
}

/* Sce_flag_init sets these four defaults after clearing the flags on a
 * new game. The individual words' uses are unverified. They lie beyond
 * the gp window, so unsized externs keep the original lui/sw addressing. */
extern s32 D_800BE428[], D_800BE42C[], D_800BE430[], D_800BE434[];

void Sce_flag_init_new_game_work(void) {
    D_800BE428[0] = 0x3F00;
    D_800BE42C[0] = 0x18;
    D_800BE430[0] = 0x80;
    D_800BE434[0] = 0;
}

/* Enable the first entry in the special weapon list for a new game. */
void Sce_flag_enable_initial_weapon(void) {
    Sce_flag_set(0x4C0);
}

/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/Score_records_init.c (pc_functest: the fill of the fifteen records from the tables, every nonzero argument taking the restore path); the boot-rung RAM compare (M7) is pending. */
/* Matching stopped at 22 differing lines (exact size): the original keeps &Score_records[9].b in a register and stores record 12 + i's pair word through it
 * (docs/hard/hard-m7-mainshape1.md). */
extern u32 Score_default_values_0[]; /* nine words */
extern u32 Score_default_names_0[]; /* nine pairs */
extern u32 Score_default_names_9[]; /* six pairs */
extern u32 Score_default_values_9[]; /* three words */
extern u32 Score_default_values_12[]; /* three words */
extern u8 Save_image_score_records[];  /* the saved copy of the fifteen records */
void Memory_copy_blocks16(void *src, void *dst, s32 count); /* copies `count` 16-byte blocks (INCLUDE_ASM, docs/hard.md) */

/* mainshape1: FUNCTIONAL, 22 differing lines, 396 bytes (the exact size; mainretry4 had 75 lines, 372 bytes); see docs/hard/hard-m7-mainshape1.md.
 * With restore 0, fills the fifteen 16-byte records Score_records (word, pair, zero) from the tables above; otherwise copies the fifteen records back
 * from the saved copy Save_image_score_records. Game_init_state calls it with its restore mode, after Sce_flag_init and Map_visit_init. The records are
 * score records: word +0 is the value Moji_draw_CD_write_number_glyphs prints through Timer_write_glyphs, and the halfwords from +4 hold the
 * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
#ifdef NON_MATCHING
void Score_records_init(s32 restore) {
    s32 i;
    u32 *pair, *pc, *tail; /* the pair words of record i (pair, pc) and the second word of record 12 + i (tail) */

    if (restore == 0) {
        for (i = 0; i < 9; i++) {
            pair = &Score_records[i].b;
            pc = &Score_records[i].c;
            Score_records[i].a = Score_default_values_0[i];
            *pair = Score_default_names_0[i * 2];
            *pc = Score_default_names_0[i * 2 + 1];
            Score_records[i].zero = 0;
        }
        for (i = 0; i < 3; i++) {
            Score_records[9 + i].a = Score_default_values_9[i];
            Score_records[12 + i].a = Score_default_values_12[i];
            pair = &Score_records[9 + i].b;
            pc = &Score_records[9 + i].c;
            tail = &Score_records[12 + i].c;
            *pair = Score_default_names_9[i * 2];
            *pc = Score_default_names_9[i * 2 + 1];
            Score_records[12 + i].b = Score_default_names_9[i * 2 + 6];
            *tail = Score_default_names_9[i * 2 + 7];
            Score_records[9 + i].zero = 0;
            Score_records[12 + i].zero = 0;
        }
    } else {
        Memory_copy_blocks16(Save_image_score_records, Score_records, 0xF);
    }
}

#else
/* PS1EXACT(M34): index the name words across record boundaries through a flat word view. */
void Score_records_init(s32 restore) {
    s32 i;

    if (restore == 0) {
        for (i = 0; i < 9; i++) {
            Score_records[i].a = Score_default_values_0[i];
            ((u32 *)Score_records)[i * 4 + 1] = Score_default_names_0[i * 2];
            ((u32 *)Score_records)[i * 4 + 2] = Score_default_names_0[i * 2 + 1];
            Score_records[i].zero = 0;
        }
        for (i = 0; i < 3; i++) {
            Score_records[9 + i].a = Score_default_values_9[i];
            Score_records[12 + i].a = Score_default_values_12[i];
            ((u32 *)Score_records)[(9 + i) * 4 + 1] = Score_default_names_9[i * 2];
            ((u32 *)Score_records)[(9 + i) * 4 + 2] = Score_default_names_9[i * 2 + 1];
            ((u32 *)Score_records)[(12 + i) * 4 + 1] = Score_default_names_9[i * 2 + 6];
            ((u32 *)Score_records)[(12 + i) * 4 + 2] = Score_default_names_9[i * 2 + 7];
            Score_records[9 + i].zero = 0;
            Score_records[12 + i].zero = 0;
        }
    } else {
        Memory_copy_blocks16(Save_image_score_records, Score_records, 0xF);
    }
}
#endif
