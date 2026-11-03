#include "common.h"
#include "ps1ptr.h"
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

extern u8 D_800C356E[], D_800C356F[]; /* the request bytes (include/stgreq_ids.h declares them as u8 scalars): unsized here, a scalar goes gp-relative under -G32 and the bytes lie out of the gp window */


extern s32 D_80098824[]; /* one word; incomplete array keeps absolute addressing */
extern EffectRec Screen_fx_slot[];
extern u32 D_8008DD64[]; /* per kind: PS1 code address of the handler */

/* Unless D_80098824 is set, runs the handler D_8008DD64[kind] on each of the four records at Screen_fx_slot whose active byte is nonzero. */
void func_80064060(void) {
    EffectRec *rec;
    s32 i;

    if (D_80098824[0] == 0) {
        rec = Screen_fx_slot;
        i = 0;
        do {
            if (rec->active != 0) {
                PS1_FN(KindFn, D_8008DD64[rec->kind])(rec);
            }
            i++;
            rec++;
        } while (i < 4);
    }
}

/* The display buffer D_80098934 points at (PS1-layout, partial): the ordering table starts at 0x70. */
typedef struct {
    u8 pad0[0x70];
    P_TAG ot[8];
} FxDB;
PS1_LAYOUT(FxDB, 0x90);
extern u32 D_80098934[];

extern u32 D_800C1B1C[]; /* the frame counter (30 per second) */

/* START screen strip effect (kind 0 of D_8008DD64): draws one grey sprite (0x64) per kept 16-byte FxStripEntry behind a draw-mode packet (0xE1000000 | rec->param),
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
            if (((D_800C1B1C[0] / 15) % 60) & 1) goto skip;
            break;
        case 3: {
            /* NEEDED: (s16) is the asm's lh; without it 1 line differs */
            s32 gauge = (s16)D_800B5260[0];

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

#ifdef NON_MATCHING /* FUNCTIONAL (1,040 B asm; m7-lane6big5 structured it, 1,056 B, docs/hard-m7-lane6.md); equiv: src/pc/functest/func_8006430C.c */
extern s8 D_800B531A[]; /* mode 9's byte */
extern u8 D_800B531B[]; /* modes 10 (bit 2) and 11 (bit 1) */
extern s8 D_800B531C[]; /* mode 12's byte */

/* The screen-effect handler for the item grid (kind 1 of D_8008DD64, the sibling of Fx_strip_draw; the record's word is a table of 16-byte FxItemEntry, a negative mode ends the table): draws one
 * sprite packet (code 0x64, grey) per kept entry behind a draw-mode packet 0xE100000C, from the scratchpad's primitive pointer (the packets are 0x28 bytes apart), and links the chain into the ordering
 * table slot (the record's mode byte) of the display buffer. The entry's cell number puts the sprite on a grid of 6 columns (0x2C apart, from x 0x22) and rows (0x28 apart, from y 0x3C) plus the entry's
 * offsets (the position word is not masked, so a negative x fills the high half). The entry's scene flag f and the two after it (Sce_flag_test, three queries per entry) and the entry's mode choose
 * the texture word or drop the sprite (a dropped one is overwritten by the next): 0 and 13 the flag f (0: the fallback word 0x3C484080 without it, 13: dropped); 1 the three flags together (the
 * fallback when none), 2 dropped when none; 3 the entry's word plus 8 per flag set beyond the first (dropped when none); 4 plus 32 per flag set beyond the first (the fallback when none); 5 and 7
 * the tens of the count D_800C1B8C / D_800C1B8D (with flag f, from 10 up); 6 and 8 the units of that count (with flag f); 9 to 12 the entry's word when flag f and the byte D_800B531A, bit 2 or bit 1 of
 * D_800B531B, or D_800B531C is set; any other mode is dropped. The record's slot byte is read twice at the end (as in Fx_strip_draw). The original reads the cell and the mode as one halfword
 * (the mode its signed high byte, so the end test is the halfword's sign) and keeps the count n from one entry to the next (a mode 9..12 that sets none would
 * test the one before; none does).
 * Proposed name: Fx_grid_draw. */
void func_8006430C(EffectRec *rec) {
    FxItemEntry *ent = PS1_P(FxItemEntry, rec->word);
    u32 *prim;
    u32 *start;
    u32 buf;
    u32 n = 0; /* the count or byte a mode tests (kept from the entry before for a mode 9..12 that has none) */

    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    prim[1] = 0xE100000C;
    PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
    prim[2] = 0;
    catPrim(prim, prim + 10);
    start = prim;
    prim += 10;
    do {
        s32 cell = ent->cellmode & 0xFF;
        u32 mode = (s16)ent->cellmode >> 8;
        s32 flag = ent->flag;
        s32 first, sum;

        PSX_TAG_WORD(prim) = (4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(prim + 10);
        prim[1] = 0x64808080;
        prim[2] = (u32)(cell % 6 * 0x2C + (ent->dx + 0x22)) | ((u32)(cell / 6 * 0x28 + (ent->dy + 0x3C)) << 16);
        prim[4] = ent->size;
        first = Sce_flag_test(flag);
        sum = first + Sce_flag_test(flag + 1) + Sce_flag_test(flag + 2);
        switch (mode) {
        case 0:
        case 13:
            if (first != 0) {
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
                n = D_800C1B8C[0];
            } else {
                n = D_800C1B8D[0];
            }
            if (first != 0 && n >= 10) {
                prim[3] = ent->tex + n / 10 * 8;
                prim += 10;
            }
            break;
        case 6:
        case 8:
            if (mode == 6) {
                n = D_800C1B8C[0];
            } else {
                n = D_800C1B8D[0];
            }
            if (first != 0) {
                prim[3] = ent->tex + n % 10 * 8;
                prim += 10;
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            switch (mode) {
            case 9:
                n = D_800B531A[0];
                break;
            case 10:
                n = D_800B531B[0] & 2;
                break;
            case 11:
                n = D_800B531B[0] & 1;
                break;
            case 12:
                n = D_800B531C[0];
                break;
            }
            if (first != 0 && n != 0) {
                prim[3] = ent->tex;
                prim += 10;
            }
            break;
        }
        ent++;
    } while ((s16)ent->cellmode >= 0);
    buf = D_80098934[0];
    {
        FxDB *db = PS1_P(FxDB, buf);
        u32 *last = prim - 10;

        addPrims(&db->ot[rec->mode], start, last);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006430C);
#endif

/* Four pointers (PS1 addresses, kept as words) to one of two sets of data tables, chosen by the mode byte. */
/* one word each: $gp-relative here; game_80043F34.c declares them unsized (absolute addressing), a compatible type */
extern u32 D_80098844[1];
extern u32 D_8009884C[1];
extern u32 D_80098928[1];
extern u32 D_8009892C[1];
extern u8 D_8008EDC4[], D_8008EF64[], D_8008EFC4[], D_8008F048[], D_8008F060[], D_8008F200[], D_8008F260[], D_8008F2E4[];
extern s8 D_800C1B6B[]; /* one byte; incomplete array keeps absolute addressing */

/* Points the four table pointers D_80098844, D_8009884C, D_80098928 and D_8009892C at one of two sets of data tables: the second set when Game_work's mode byte D_800C1B6B is 2, else the first. */
void func_8006471C(void) {
    if (D_800C1B6B[0] == 2) {
        D_80098844[0] = PS1_A(D_8008F060);
        D_8009884C[0] = PS1_A(D_8008F200);
        D_80098928[0] = PS1_A(D_8008F260);
        D_8009892C[0] = PS1_A(D_8008F2E4);
    } else {
        D_80098844[0] = PS1_A(D_8008EDC4);
        D_8009884C[0] = PS1_A(D_8008EF64);
        D_80098928[0] = PS1_A(D_8008EFC4);
        D_8009892C[0] = PS1_A(D_8008F048);
    }
}

/* The eight memory-card event handles (psx-spx, "BIOS Event Functions"): the software (0xF4000001) and hardware (0xF0000011)
 * card event classes, each opened for four specs; the original keeps them in gp-relative words. */
extern s32 D_80098708, D_8009870C, D_80098710, D_80098714, D_80098718, D_8009871C, D_80098720, D_80098724;

/* Opens and enables the eight memory-card events (software class 0xF4000001 and hardware class 0xF0000011, four specs each) and starts the card BIOS (InitCARD(1), StartCARD, _bu_init). */
void Card_init(void) {
    EnterCriticalSection();
    D_80098708 = OpenEvent(0xF4000001, 0x4, 0x2000, 0);
    D_8009870C = OpenEvent(0xF4000001, 0x8000, 0x2000, 0);
    D_80098710 = OpenEvent(0xF4000001, 0x100, 0x2000, 0);
    D_80098714 = OpenEvent(0xF4000001, 0x2000, 0x2000, 0);
    D_80098718 = OpenEvent(0xF0000011, 0x4, 0x2000, 0);
    D_8009871C = OpenEvent(0xF0000011, 0x8000, 0x2000, 0);
    D_80098720 = OpenEvent(0xF0000011, 0x100, 0x2000, 0);
    D_80098724 = OpenEvent(0xF0000011, 0x2000, 0x2000, 0);
    ExitCriticalSection();
    EnableEvent(D_80098708);
    EnableEvent(D_8009870C);
    EnableEvent(D_80098710);
    EnableEvent(D_80098714);
    EnableEvent(D_80098718);
    EnableEvent(D_8009871C);
    EnableEvent(D_80098720);
    EnableEvent(D_80098724);
    InitCARD(1);
    StartCARD();
    _bu_init();
}

/* The memory-card layer (docs/pc-card.md, "T7: card layer in C"). The eight event handles are the ones Card_init opened: the software
 * class D_80098708 IOE, D_8009870C ERROR, D_80098710 TIMEOUT, D_80098714 NEW, the hardware class D_80098718 IOE, D_8009871C ERROR,
 * D_80098720 TIMEOUT, D_80098724 NEW. The two waits poll their four events in a fixed order and return on the first hit (a hit consumes it),
 * 0 IOE, 1 TIMEOUT, then NEW and ERROR: the software wait 2 NEW, 3 ERROR; the hardware wait 2 ERROR, 3 NEW. */
s32 Card_wait_sw_event(void) {
    while (1) {
        if (TestEvent(D_80098708) != 0) {
            return 0;
        }
        if (TestEvent(D_80098710) != 0) {
            return 1;
        }
        if (TestEvent(D_80098714) != 0) {
            return 2;
        }
        if (TestEvent(D_8009870C) != 0) {
            return 3;
        }
    }
}

s32 Card_wait_hw_event(void) {
    while (1) {
        if (TestEvent(D_80098718) != 0) {
            return 0;
        }
        if (TestEvent(D_80098720) != 0) {
            return 1;
        }
        if (TestEvent(D_8009871C) != 0) {
            return 2;
        }
        if (TestEvent(D_80098724) != 0) {
            return 3;
        }
    }
}

/* The flushes: one TestEvent per event, which takes a ready one (software, then hardware). */
void Card_flush_sw_events(void) {
    TestEvent(D_80098708);
    TestEvent(D_80098710);
    TestEvent(D_8009870C);
    TestEvent(D_80098714);
}

void Card_flush_hw_events(void) {
    TestEvent(D_80098718);
    TestEvent(D_80098720);
    TestEvent(D_8009871C);
    TestEvent(D_80098724);
}

/* Card ready check for slot 0/1 (channel slot << 4). Returns 0 ready, 1 no card, 3 error/timeout, 4 new card; waits on the card events
 * and calls _card_info, _card_clear (a NEW card starts over unless it returns 1) and _card_load, then VSync(72). Called by the card file functions below.
 * The retry is a goto, as in the original: the asm recomputes slot << 4 at every call, which no C loop statement gives (m7-mainsecond3). */
s32 func_80064A7C(s32 slot) {
    s32 r;

    VSync(0);
retry:
    Card_flush_sw_events();
    _card_info((u32)slot << 4);
    r = Card_wait_sw_event();
    if (r == 3) {
        return 3;
    }
    if (r == 1) {
        return 1;
    }
    if (r == 2) {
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
    r = Card_wait_sw_event();
    if (r == 2) {
        return 4;
    }
    return -(r != 0) & 3;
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

/* "Present?" for slot 0/1 (channel slot << 4), the twin of Card_probe with other results: _card_info and the software wait: TIMEOUT 0, IOE 1, NEW 2, ERROR -1. */
s32 func_80064BB4(s32 slot) {
    s32 r;

    _card_info((u32)slot << 4);
    r = Card_wait_sw_event();
    if (r == 1) {
        return 0;
    }
    if (r == 0) {
        return 1;
    }
    if (r == 2) {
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

/* Still asm in the PS1 build and called from the C below (the PC build links the stubs). */
s32 func_80064A7C(s32 slot);

/* The save header frame: "SC", 0x11, 1, the 64-byte title at +4, 28 zero bytes, the 32-byte palette at +0x60 and the icon frame at +0x80. */
extern u8 D_8008F9BC[]; /* 0x80 bytes: the icon */
extern u8 D_8008FA3C[]; /* 0x20 bytes: the palette */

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
    p = D_8008F9BC;
    q = buf + 0x80;
    for (i = 0; i < 0x80; i++) {
        *q++ = *p++;
    }
    p = D_8008FA3C;
    q = buf + 0x60;
    for (i = 0; i < 0x20; i++) {
        *q++ = *p++;
    }
}

extern u32 D_8008FA5C[]; /* per slot: the PS1 address of "bu00:" / "bu10:" */

/* Save `n` bytes from `buf` as file `name` on slot 0/1: ready (nonzero is returned), free blocks, open for write, a missing file is created
 * with (n + 0x1FFF) >> 13 blocks (-1: 2 if fewer blocks are free, else -1), closed and opened again; write (-1 skips the close); 0. */
s32 Card_file_write(s32 slot, const char *name, void *buf, s32 n) {
    char path[32];
    s32 r, fd;
    u32 blocks, left;

    r = func_80064A7C(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = Card_free_blocks(slot);
    strcpy(path, PS1_P(char, D_8008FA5C[slot]));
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

    r = func_80064A7C(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = Card_free_blocks(slot);
    strcpy(path, PS1_P(char, D_8008FA5C[slot]));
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
    if (func_80064A7C(slot) == 1) {
        return -1;
    }
    format(PS1_P(char, D_8008FA5C[slot]));
    return func_80064A7C(slot) == 1 ? -1 : 0;
}

extern u8 D_8009AB30[], D_8009AB31[]; /* the two-byte buffer written to the card's first sector */

/* Writes the two bytes 0xFF 0xFF (D_8009AB30) to sector 0 of the card in slot 0/1 (channel slot << 4): flushes the hardware events, _new_card, _card_write, hardware wait. Returns 1 when the wait
 * says IOE (0), else 0. */
s32 func_80064FF0(s32 slot) {
    D_8009AB31[0] = 0xFF;
    D_8009AB30[0] = 0xFF;
    Card_flush_hw_events();
    _new_card();
    /* codegen: one _card_write call per channel; a local channel or slot ? 0x10 : 0 builds it with sll/sltu (4 lines, 108 B) */
    if (slot == 0) {
        _card_write(0, 0, D_8009AB30);
    } else {
        _card_write(0x10, 0, D_8009AB30);
    }
    return Card_wait_hw_event() == 0;
}

/* The save-data packer: builds the 0x1F00-byte save image in Cd_sector_ring (PS1-layout offsets throughout): the header frame (Save_header_build), the stage
 * and the eight display glyphs, then the fields of Game_work and Player_work and the six blocks. */
extern u8 Cd_sector_ring[];
extern u8 D_8008FA64[];  /* the title of the save */
extern u8 D_80097FD4[];  /* the glyphs of the display digits */
extern u8 Game_stage[];
extern u8 D_800B5EB0[];  /* one byte of the save image's source area */
extern u8 D_800C1B10[]; /* Game_work (func_800664BC views it as a ResetWork) */
extern u8 Sce_flag[], D_800BD3B8[], D_800BC9B8[];
typedef struct {
    u8 b[8];
} Raw8;
void func_80067D10(void);
void func_8003B140(void);
void func_800176DC(void *src, void *dst, s32 blocks); /* copies `blocks` 32-byte blocks */
void func_800176A4(void *src, void *dst, s32 count);  /* copies `count` 16-byte blocks */

#define SV(T, o) (*(T *)(sv + (o)))
#define GW(T, o) (*(T *)(gw + (o)))
#define PW(T, o) (*(T *)(pw + (o)))

void Save_image_build(void) {
    u8 *pw = D_800B51B0;
    u8 *gw = D_800C1B10;
    u8 *sv = Cd_sector_ring;
    s8 i; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */

    func_80067D10();
    Save_header_build(sv, D_8008FA64);
    D_800B5EB0[0] = Game_stage[0];
    for (i = 0; i < 8; i++) {
        (sv + i)[0x101] = D_80097FD4[i];
    }
    func_8003B140();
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
    /* PS1-layout: the copy targets are offsets of the save image in the ring (sv + 0x20C, 0x1C80, 0x22C, 0x380, 0x480, 0x1280, 0x1D40) */
    func_800176DC(((PL_WORK *)pw)->f454, sv + 0x20C, 1);
    func_800176DC(((PL_WORK *)pw)->f474, sv + 0x1C80, 4);
    func_800176DC(&((PL_WORK *)pw)->f4F4, sv + 0x22C, 8);
    func_800176DC(Sce_flag, sv + 0x380, 8);
    func_800176DC(D_800BD3B8, sv + 0x480, 0x70);
    func_800176DC(D_800BC9B8, sv + 0x1280, 0x50);
    func_800176A4(gw + 0x84, sv + 0x1D40, 0xF);
}

#undef SV
#undef GW
#undef PW

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80065384.c (pc_functest; the model is in savesum.h, written from the asm).
 * Near-match: 22 differing lines, same size (score 210; it was 447 lines, 408 vs 1828 bytes, score 39856, as one routine over a table of the six
 * blocks). The asm writes the six blocks out, as here; what is left is the last seed's `hi <<= 16; hi |= lo`, which the original schedules later (among
 * the first block's set-up) than this does, and the six jumps that move with it. Hand forms of the seed (the halves combined in one expression, the
 * global or `ring` as the base, the seeds after the first block) do not move it; the farm permuter (20 min, 8 cores, 23202 iterations) only tied. */
/* The checksums of the save image in Cd_sector_ring (PS1-layout, word indices of the image): six blocks of words [first, end) with a seed word at end and
 * three result words after it, the four combined words at 0x7BC..0x7BF. A block's sums: the words rotated by 16 added; by the parity of the word index the
 * word xor (seed + index) added to the odd or the even sum. The result words: (seed ^ m0) + the rotated sum (m0 0 or ~0), (seed ^ m1) + the odd sum,
 * (seed ^ m2) + the even sum. */
/* Seals the save image: a random word (two rand calls, the first the high half) at each seed word, the results of the six blocks after them and the combined
 * words. */
void func_80065384(void) {
    u32 sum[3];
    u32 *ring = (u32 *)Cd_sector_ring;
    u32 i;
    u32 w;
    u32 hi;
    u32 lo;

#define SAVE_SEED(n)  \
    hi = rand();      \
    lo = rand();      \
    hi <<= 16;        \
    hi |= lo;         \
    ((u32 *)Cd_sector_ring)[n] = hi
    SAVE_SEED(0x5C);
    SAVE_SEED(0x6C);
    SAVE_SEED(0x7C);
    SAVE_SEED(0xDC);
    SAVE_SEED(0x74C);
    SAVE_SEED(0x7B8);
#undef SAVE_SEED
#define SAVE_SEAL(first, end, m0, m1, m2)      \
    for (i = 0; i < 3; i++) {                  \
        sum[i] = 0;                            \
    }                                          \
    for (i = first; i < end; i++) {            \
        w = ring[i];                           \
        sum[0] += (w << 16) | (w >> 16);       \
        if (i & 1) {                           \
            sum[1] += w ^ (ring[end] + i);     \
        } else {                               \
            sum[2] += w ^ (ring[end] + i);     \
        }                                      \
    }                                          \
    ring[end + 1] = (ring[end] ^ m0) + sum[0]; \
    ring[end + 2] = (ring[end] ^ m1) + sum[1]; \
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
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80065384);
#endif

/* The load's unpacker, the inverse of Save_image_build: copies the loaded image's fields (the ring's copy in Player_work's and the save's areas) back into
 * Game_work and the stage and mode bytes, in the order of the original (its loads are grouped by the compiler, not by the source); D_800C1B74's low
 * halfword is cleared after the word is stored, the two counters at +0x1B76 and +0x1B77 are zeroed when out of range (0x18, 6), the eight bytes at
 * D_800C3560 come from D_800B5F70 unaligned, D_800C3570 is set to 2.
 * The word at +0x64 and the two counters are reached as Game_work fields (D_800C1B10 + offset), the low halfword through D_800C1B74: cc1
 * then gives each access its own lui, as the asm has it. With the symbols D_800C1B74 / D_800C1B76 / D_800C1B77 throughout cc1 keeps each
 * address in a register (58 differing lines); with the halfword also through D_800C1B10 + 0x64, 7. */
extern u32 D_800C1B1C[]; /* the frame counter (30 per second) */
extern s32 D_800B5ED8[], D_800B5EDC[], D_800B5F30[], D_800B5F34[], D_800B5F38[], D_800B5F3C[], D_800B5F40[], D_800B5F90[], D_800B7AB0[];
extern s32 D_800B7AB4[], D_800B7AB8[], D_800B7ABC[], D_800B7AC0[], D_800B7AC4[], D_800C1B20[], D_800C1B24[], D_800C1B2C[];
extern s32 D_800C1B30[], D_800C1B34[], D_800C1B38[], D_800C1B3C[], D_800C1B40[], D_800C1B44[], D_800C1B5C[];
extern u8 D_800B5F70[], D_800C3560[]; /* eight bytes each, copied unaligned */
extern u8 D_800C3570[];
extern u16 D_800B5EE0[], D_800B5EE2[], D_800B5F78[], D_800B5F80[], D_800B5F82[], D_800B7AC8[], D_800B7ACA[], D_800B7ACC[], D_800B7ACE[];
extern u16 D_800B7AD0[], D_800B7AD2[], D_800C1B28[], D_800C1B2A[], D_800C1B50[], D_800C1B52[], D_800C1B54[], D_800C1B56[], D_800C1B58[];
extern u16 D_800C1B5A[], D_800C1B70[], D_800C1B72[], D_800C356A[];
extern u8 D_800B5F44[], D_800B5F45[], D_800B5F46[], D_800B5F47[], D_800B5F48[], D_800B5F49[], D_800B5F4A[], D_800B5F4C[], D_800B5F4D[];
extern u8 D_800B5F4E[], D_800B5F4F[], D_800B5FB0[], D_800B5FB1[], D_800B5FB4[], D_800B5FB5[], D_800B5FB6[], D_800B5FB7[];
extern u8 D_800C1B62[], D_800C1B63[], D_800C1B65[], D_800C1B66[], D_800C1B68[], D_800C1B69[], D_800C1B6A[];
extern u8 D_800C1B88[];
extern s8 D_800C356D[];

/* Copies the D_800B5ED8..D_800B5FB7 and D_800B7AB0..D_800B7AD2 globals into Game_work +0x0C..+0x7D (the stage byte also into D_800C356E, the next
 * into D_800C356F), stores the word D_800B5F90 at +0x64 and zeroes its low halfword, zeroes the counters +0x66 (>= 0x18) and +0x67 (>= 6), copies the
 * eight bytes D_800B5F70 to D_800C3560, sets D_800C3570 = 2, D_800C356D = 0 and D_800C356A = D_800B5F78. */
void func_80065AA8(void) {
    D_800C1B20[0] = D_800B5ED8[0];
    D_800C1B24[0] = D_800B5EDC[0];
    D_800C1B28[0] = D_800B5EE0[0];
    D_800C1B2A[0] = D_800B5EE2[0];
    D_800C1B1C[0] = D_800B5F30[0];
    D_800C1B2C[0] = D_800B5F34[0];
    D_800C1B30[0] = D_800B5F38[0];
    D_800C1B34[0] = D_800B5F3C[0];
    D_800C1B38[0] = D_800B7AB0[0];
    D_800C1B3C[0] = D_800B7AB4[0];
    D_800C1B40[0] = D_800B7AB8[0];
    D_800C1B44[0] = D_800B7ABC[0];
    D_800C1B48[0] = D_800B7AC0[0];
    D_800C1B4C[0] = D_800B7AC4[0];
    D_800C1B50[0] = D_800B7AC8[0];
    D_800C1B52[0] = D_800B7ACA[0];
    D_800C1B54[0] = D_800B7ACC[0];
    D_800C1B56[0] = D_800B7ACE[0];
    D_800C1B58[0] = D_800B7AD0[0];
    D_800C1B5A[0] = D_800B7AD2[0];
    D_800C1B5C[0] = D_800B5F40[0];
    Game_stage[0] = D_800C356E[0] = D_800B5F44[0];
    D_800C1B61[0] = D_800C356F[0] = D_800B5F45[0];
    D_800C1B62[0] = D_800B5F46[0];
    D_800C1B63[0] = D_800B5F47[0];
    D_800C1B70[0] = D_800B5F80[0];
    D_800C1B88[0] = D_800B5FB4[0];
    D_800C1B89[0] = D_800B5FB5[0];
    D_800C1B8A[0] = D_800B5FB6[0];
    D_800C1B8B[0] = D_800B5FB7[0];
    D_800C1B8C[0] = D_800B5FB0[0];
    D_800C1B8D[0] = D_800B5FB1[0];
    D_800C1B72[0] = D_800B5F82[0];
    *(s32 *)(D_800C1B10 + 0x64) = D_800B5F90[0]; /* PS1-layout: Game_work +0x64 */
    PS1_ORDER(); /* PC only: the host compiler takes D_800C1B74 for an object other than D_800C1B10 and may swap the two stores (nothing on the PS1 build) */
    *(u16 *)D_800C1B74 = 0; /* the low halfword of the word just stored (PS1-layout) */
    if (D_800C1B10[0x66] >= 0x18) { /* PS1-layout: the counters at +0x66 and +0x67 */
        D_800C1B10[0x66] = 0;
    }
    if (D_800C1B10[0x67] >= 6) {
        D_800C1B10[0x67] = 0;
    }
    *(Raw8 *)D_800C3560 = *(Raw8 *)D_800B5F70;
    D_800C3570[0] = 2;
    D_800C356D[0] = 0;
    D_800C1B64[0] = D_800B5F48[0];
    D_800C1B65[0] = D_800B5F49[0];
    D_800C1B66[0] = D_800B5F4A[0];
    D_800C1B68[0] = D_800B5F4C[0];
    D_800C1B69[0] = D_800B5F4D[0];
    D_800C1B6A[0] = D_800B5F4E[0];
    D_800C1B6B[0] = D_800B5F4F[0];
    D_800C356A[0] = D_800B5F78[0];
}

/* Checks the save image's checksums in Cd_sector_ring (func_80065384 made them; the layout is described above it): for each of the six blocks the
 * three sums are taken again from its words and seed word and compared with the three result words after the seed, then the four combined words; 3 at the
 * first one that differs, else 0. Called by Card_slot_save_load after a load that read the file. The blocks are written out, one SAVE_CHECK each. */
s32 Save_image_check(void) {
    u32 sum[3];
    u32 *ring = (u32 *)Cd_sector_ring;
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

/* The part of Game_work (PS1-layout, 0x210 bytes) func_800664BC resets;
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

extern u8 D_800C3558[];      /* a record; byte 0x15 is set (PS1-layout) */
extern u8 D_800C3570[];      /* the byte at 0x18 of that record */

/* Resets Game_work to its start state (func_80015634 calls it when bit 0 of +0x82 is clear, func_80065AA8 otherwise) and sets the mode
 * byte D_800C3570: 0xFF, or 2 outside stage 0 when flag 0x80 is clear; then byte 0x15 of D_800C3558 = 1. `rec` is one local set at the
 * top and used once at the end, with no call between (user 2026-11-02, mainrule1 r1 Q2). */
void func_800664BC(void) {
    ResetWork *game = (ResetWork *)D_800C1B10;
    u8 *rec = D_800C3558;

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
    D_800C3570[0] = ((game->b82 & 0x80) || game->stage == 0) ? 0xFF : 2;
    rec[0x15] = 1; /* PS1-layout */
}

extern s16 D_80098910;
extern s32 D_80098914[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the card screens' work block (the halfword D_80098910 and the word D_80098914). */
void func_800665E8(void) {
    D_80098910 = 0;
    D_80098914[0] = 0;
}

/* The card screens' work block at D_80098910 (PS1-layout, 0x14 bytes): active byte, the mode word (the argument of func_800665FC), the state
 * (index into D_8008FD10) and the sub-state (index into D_8008FD20) and step bytes, copies of the pad edge/state words taken at each call. */
typedef struct {
    u16 active;     /* 0x00 */
    u16 mode;       /* 0x02 */
    s8 state;       /* 0x04 */
    s8 sub;         /* 0x05 */
    s8 step;        /* 0x06 */
    s8 flag7;       /* 0x07 */
    u16 edge;       /* 0x08 */
    u16 pad;        /* 0x0A */
    s32 timer;      /* 0x0C */
    s32 wait;       /* 0x10 */
} ScreenWork;
PS1_LAYOUT(ScreenWork, 0x14);
typedef s32 ScreenFn(ScreenWork *w);

extern u32 D_8008FD10[]; /* per state: PS1 code address of the handler */
extern u32 D_8008FD20[]; /* per sub-state: PS1 code address of the handler */
extern u16 D_800C0C26[], D_800C0C2A[];
extern s16 D_80098912[];
extern u16 D_80098918[], D_8009891A[];

/* Data the screens read (all PS1-layout; [] keeps absolute addressing). Texts are PS1 addresses of message data, passed on to func_8005382C. */
extern u32 D_8008CAD8[], D_8008CADC[], D_8008CAEC[], D_8008CAF0[], D_8008CAF4[], D_8008CAF8[], D_8008CB00[], D_8008CB04[], D_8008CB08[];
extern u32 D_8008CB10[], D_8008CB14[], D_8008CB18[], D_8008CB1C[], D_8008CB38[], D_8008CB40[], D_8008CB44[], D_8008CB48[], D_8008CB5C[];
extern u8 D_800BAF38[];  /* the five save slot records, 0x180 bytes each */
extern u32 D_8008D168[]; /* per slot: PS1 address of its 13-byte buffer */
extern u32 D_8008D184[]; /* per slot: PS1 address of its 8-byte buffer */
extern u32 D_800980AC[]; /* per slot: PS1 address of the file name */
extern u8 D_8008CE94[][13]; /* 13-byte rows, indexed by the slot's byte at +0x100 */
extern u8 D_80097FAC[];  /* the 13-byte rows of a card with another game's files, a card to be formatted and a bad one */
extern u8 D_80097FC0[];
extern u8 D_80097FFC[];  /* the 8 default bytes */
extern u8 D_8008D029[];  /* per slot: the byte stored just before its 13-byte buffer */

/* One step of the card screens: takes the mode, the pad edge word (D_800C0C2A) and the pad state word (D_800C0C26) into the work block and
 * runs the state's handler (the value it returns, 1 while the screen goes on, is the handler's). */
s32 func_800665FC(s32 mode) {
    u16 edge = D_800C0C2A[0];
    u16 pad = D_800C0C26[0];
    s32 state = *(s8 *)D_80098914;

    D_80098912[0] = mode;
    D_8009891A[0] = edge;
    D_80098918[0] = pad;
    return PS1_FN(ScreenFn, D_8008FD10[state])((ScreenWork *)&D_80098910);
}

void func_80067884(void);
s32 func_800666D8(ScreenWork *w);
s32 func_80066714(ScreenWork *w);

/* State 0: the screen opens. Marks the block active and starts at state 2 (the card choice) when the mode is 0 and at state 1 otherwise, with the
 * sub-state and step 0, sets the save slots up (func_80067884) and runs the first step of the state. Returns that step's value (0): the screen is
 * entered through func_800665FC like the other states, and the save screen's caller adds the result to its sub-state. */
s32 func_80066664(ScreenWork *w) {
    s32 r;

    w->active = 1;
    if (w->mode == 0) {
        w->state = 2;
        w->sub = 0;
        *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: the step and the flag byte */
        func_80067884();
        r = func_80066714(w);
    } else {
        w->state = 1;
        w->sub = 0;
        *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout */
        func_80067884();
        r = func_800666D8(w);
    }
    return r;
}

/* State 1: runs the sub-state's handler; 0 whatever it returns. */
s32 func_800666D8(ScreenWork *w) {
    PS1_FN(ScreenFn, D_8008FD20[w->sub])(w);
    return 0;
}

/* State 2: the same for the card choice. */
s32 func_80066714(ScreenWork *w) {
    PS1_FN(ScreenFn, D_8008FD20[w->sub])(w);
    return 0;
}

/* PS1-layout: fields at 0 (s16) and 4 (s32, then its low byte) of an unidentified record */
s32 func_80066750(u8 *rec) {
    *(s16 *)rec = 0;
    *(s32 *)(rec + 4) = 0; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    return 1;
}

extern u8 D_80098A48;
extern s32 D_80098A58[];

/* Sub-state 0, the card choice: step 0 clears the text slots and starts the three texts of the screen (the load or the save set, by the state
 * 1), step 1 waits for a choice in D_80098A58 (bit 30 with the choice in the low byte): 0 and 1 are the two slots (kept in D_80098A48, on to
 * sub-state 1), 2 is back (state 3). Returns 1.
 * codegen (MATCHING since m7-swfix25): the choice as a switch on an s16 local gives the asm's bounds test, arm order and the two copies of the
 * byte (the switch's and the store's). */
s32 Card_choose_card(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            func_8005382C(0, D_8008CAEC[0], -1);
            func_8005382C(1, D_8008CAF0[0], -1);
            func_8005382C(2, D_8008CAF4[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
            func_8005382C(1, D_8008CB44[0], -1);
            func_8005382C(2, D_8008CB48[0], -1);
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
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                D_80098A48 = choice;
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


/* Sub-state 1, loading the five slots: step 0 starts the three texts and the wait (0xF, at +0xC), calls func_80067884 and goes on; step 1 counts
 * the wait down and, at 0, loads each slot's file (Card_file_read into the 0x180-byte record, its result one of -1 .. 4) and acts on the result:
 * -1 marks the record (+0x109) 1, 0 fills the slot's 13-byte buffer from the row for its +0x100 and its 8 bytes from the record's +0x101 and clears
 * +0x109, 1 leaves for sub-state 2, 2 (counted; the fifth time sub-state 3) resets the record to the defaults (+0x109 = 2, +0x100 = 0), 4 leaves for
 * sub-state 4, anything else (3) sets the defaults of D_80097FC0 with +0x109 = 3 and the flag at +7; after the five slots, state 2 with all five
 * -1 goes to sub-state 6, else on to step 2; step 2 shows D_8008CB38 and goes on when the flag at +7 is set, else to sub-state 5; step 3 goes to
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
            func_8005382C(0, D_8008CAEC[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
        }
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        func_8005382C(2, D_8008CB00[0], -1);
        w->timer = 0xF;
        w->step++;
        func_80067884();
        break;
    case 1:
        w->timer--;
        if (w->timer != 0) {
            break;
        }
        n_bad = 0;
        n_missing = 0;
        for (i = 0; i < 5; i++) {
            rec = D_800BAF38 + i * 0x180;
            res = Card_file_read(D_80098A48, PS1_P(char, D_800980AC[i]), rec, 0x180) + 1;
            switch (res) {
            case 0:
                rec[0x109] = 1;
                n_missing++;
                break;
            case 1:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, D_8008D168[i])[j] = D_8008CE94[rec[0x100]][j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, D_8008D184[i])[j] = (rec + j)[0x101];
                }
                rec[0x109] = 0;
                break;
            case 2:
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            case 3:
                n_bad++;
                if (n_bad == 5) {
                    w->sub = 3;
                    *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                    return 0;
                }
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, D_8008D168[i])[j] = D_80097FAC[j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, D_8008D184[i])[j] = (rec + j)[0x101] = D_80097FFC[j];
                }
                rec[0x109] = 2;
                rec[0x100] = 0;
                break;
            default:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, D_8008D168[i])[j] = D_80097FC0[j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, D_8008D184[i])[j] = (rec + j)[0x101] = D_80097FFC[j];
                }
                w->flag7 = 1;
                rec[0x109] = 3;
                break;
            case 5:
                w->sub = 4;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            }
        }
        if (w->state == 2 && n_missing == 5) {
            w->sub = 6;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            return 0;
        }
        w->step++;
        break;
    case 2:
        if (w->flag7 != 0) {
            func_8005382C(2, D_8008CB38[0], -1);
            w->step++;
        } else {
            w->sub = 5;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    case 3:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 5;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    }
    return 1;
}


/* Sub-state 2, the save screen: step 0 starts the three texts of the screen (the first by the state, the second the one of the slot chosen in
 * D_80098A48, the third D_8008CB04), step 1 goes back to the card choice (sub-state 0) once D_80098A58 holds bit 19. Returns 1. */
s32 func_80066D60(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            func_8005382C(0, D_8008CAEC[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
        }
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        func_8005382C(2, D_8008CB04[0], -1);
        w->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 0;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    }
    return 1;
}


/* Sub-state 3: step 0 starts the three texts (the first by the state; the third by the state too, D_8008CB08 or D_8008CADC; then the one of the
 * chosen slot), step 1 goes back to the card choice once D_80098A58 holds bit 19. Returns 1. */
s32 func_80066E48(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            func_8005382C(0, D_8008CAEC[0], -1);
            func_8005382C(2, D_8008CB08[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
            func_8005382C(2, D_8008CADC[0], -1);
        }
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        w->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 0;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    }
    return 1;
}

extern s16 D_80098728;

/* Sub-state 4, the card is looked at: step 0 starts the texts (the slot's, then by the state the third: D_8008CB10 with the next step, or
 * D_8008CB5C with step 5) and the wait counter at +0x10 (0x1E); step 1 waits for a choice in D_80098A58 (bit 30: the low byte goes to
 * D_80098728, 0 goes on with the text D_8008CB14 and the timer at +0xC set to 0xF, anything else back to sub-state 0) or, while there is none,
 * polls the card every 0x1E calls (Card_probe, with 0 meaning there is no card: sub-state 2); step 2 counts the timer down and formats the card
 * (Card_format) when it is 0, the step moving on by 2 plus its result; step 3 shows D_8008CB1C, step 4 D_8008CB18; step 5 leaves for
 * sub-state 1 (state 1) or 0 once D_80098A58 holds bit 19. Returns 1. */
s32 func_80066F40(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        if (w->state == 1) {
            func_8005382C(0, D_8008CAEC[0], -1);
            func_8005382C(2, D_8008CB10[0], -1);
            w->step++;
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
            func_8005382C(2, D_8008CB5C[0], -1);
            w->step = 5;
        }
        w->wait = 0x1E;
        break;
    case 1:
        if (D_80098A58[0] & 0x40000000) {
            /* `& 0xFF` kept: without it 3 differing lines (formlint) */
            s32 choice = D_80098A58[0] & 0xFF;

            D_80098728 = choice;
            if (choice == 0) {
                func_8005382C(2, D_8008CB14[0], -1);
                w->timer = 0xF;
                w->step++;
            } else {
                w->sub = 0;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            }
        } else if (w->wait != 0) {
            w->wait--;
        } else {
            w->wait = 0x1E;
            if (Card_probe(D_80098A48) == 0) {
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            }
        }
        break;
    case 2:
        w->timer--;
        if (w->timer == 0) {
            s32 r = Card_format(D_80098A48);

            w->step += 2 + r;
        }
        break;
    case 3:
        func_8005382C(2, D_8008CB1C[0], -1);
        w->step += 2;
        break;
    case 4:
        func_8005382C(2, D_8008CB18[0], -1);
        w->step++;
        break;
    case 5:
        if (D_80098A58[0] & 0x80000) {
            if (w->state == 1) {
                w->sub = 1;
            } else {
                w->sub = 0;
            }
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    }
    return 1;
}

extern u32 D_8008CAEC[], D_8008CB20[], D_8008CB24[], D_8008CB28[], D_8008CB2C[], D_8008CB30[], D_8008CB34[], D_8008CB4C[], D_8008CB50[], D_8008CB54[], D_8008CB58[];
extern u8 D_80098A04;
extern u8 D_800C1B92[]; /* a byte of Game_work */
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
s32 Save_image_check(void);

/* Sub-state 5, the save slots are shown and one is picked (state 1: save, 2: load): step 0 starts the texts (the state's, the slot's, then D_8008CB20's)
 * and the wait (0x1E); step 1 waits for a choice in D_80098A58 (bit 29 or 30 with the choice in the low byte: 5 is back, to sub-state 0 with the sound
 * 0x83): the record of the choice (D_800BAF38 + 0x180 * choice) must have +0x109 0 (state 2) or under 3 (state 1), else the sound 0x83; with the
 * choice the record's 13- and 8-byte buffers go to the selected slot's pair, the byte before the 13-byte one comes from D_8008D029, the texts follow,
 * step 2, the sound 0x82; without one the wait counts down and at 0 the card is polled (Card_probe, 0 = no card: sub-state 2); step 2 waits for bit 30
 * (a nonzero choice leaves for sub-state 5; 0 shows the next text with the timer 0xF and step 3 (state 1) or step 10), else polls as step 1 does;
 * step 3 counts the timer down, packs and saves (Save_image_build, func_80065384, Card_file_write): 0 copies the ring's record buffers, step 4 and its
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
            func_8005382C(0, D_8008CAEC[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
        }
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        func_8005382C(2, D_8008CB20[0], -1);
        w->wait = 0x1E;
        w->step++;
        break;
    case 1:
        sel = D_80098A58[0];
        if (sel & 0x60000000) {
            D_80098A04 = sel;
            if ((sel & 0xFF) == 5) {
                w->sub = 0;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                func_8001A008(0x83, 1, 0);
                break;
            }
            rec = D_800BAF38 + (sel & 0xFF) * 0x180;
            if ((w->state == 2 && rec[0x109] == 0) || (w->state == 1 && rec[0x109] < 3)) {
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, D_8008D168[5])[j] = D_8008CE94[rec[0x100]][j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, D_8008D184[5])[j] = (rec + j)[0x101];
                }
                PS1_P(u8, D_8008D168[5])[-2] = D_8008D029[D_80098A04];
                func_8005382C(2, D_8008CB24[0], -1);
                if (w->state == 1) {
                    func_8005382C(3, D_8008CB28[0], -1);
                } else {
                    func_8005382C(3, D_8008CB4C[0], -1);
                }
                w->step++;
                func_8001A008(0x82, 1, 0);
            } else {
                func_8001A008(0x83, 1, 0);
            }
            break;
        }
        if (w->wait != 0) {
            w->wait--;
        } else {
            w->wait = 0x1E;
            if (Card_probe(D_80098A48) == 0) {
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            }
        }
        break;
    case 2:
        sel = D_80098A58[0];
        if (sel & 0x40000000) {
            if ((sel & 0xFF) != 0) {
                w->sub = 5;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            } else {
                if (w->state == 1) {
                    func_8005382C(3, D_8008CB2C[0], -1);
                    w->step++;
                } else {
                    func_8005382C(3, D_8008CB50[0], -1);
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
            if (Card_probe(D_80098A48) == 0) {
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
            }
        }
        break;
    case 3:
        w->timer--;
        if (w->timer == 0) {
            Save_image_build();
            func_80065384();
            rec = Cd_sector_ring;
            result = Card_file_write(D_80098A48, PS1_P(char, D_800980AC[D_80098A04]), rec, 0x1F00);
            switch (result) {
            case 0:
                for (j = 0; j < 13; j++) {
                    PS1_P(u8, D_8008D168[5])[j] = D_8008CE94[rec[0x100]][j];
                }
                for (j = 0; j < 8; j++) {
                    PS1_P(u8, D_8008D184[5])[j] = (rec + j)[0x101];
                }
                w->step++;
                func_8005382C(3, D_8008CB30[0], -1);
                break;
            case 1:
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            case 2:
                w->sub = 3;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            case 4:
                w->sub = 4;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            case -1:
            default:
                func_8005382C(3, D_8008CB34[0], -1);
                w->step++;
                break;
            }
        }
        break;
    case 4:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 0;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    case 10:
        w->timer--;
        if (w->timer == 0) {
            result = Card_file_read(D_80098A48, PS1_P(char, D_800980AC[D_80098A04]), Cd_sector_ring, 0x1F00);
            if (result == 0) {
                result = Save_image_check();
            }
            switch (result) {
            case 0:
                w->step++;
                func_8005382C(3, D_8008CB54[0], -1);
                break;
            case 1:
                w->sub = 2;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
                return 0;
            case -1:
            case 3:
            default:
                func_8005382C(3, D_8008CB58[0], -1);
                w->step = 4;
                break;
            case 4:
                w->sub = 4;
                *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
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


/* Sub-state 6: the same as sub-state 2 with the text D_8008CAD8 third. Returns 1. */
s32 func_8006779C(ScreenWork *w) {
    switch (w->step) {
    case 0:
        Moji_work_stop_all();
        if (w->state == 1) {
            func_8005382C(0, D_8008CAEC[0], -1);
        } else {
            func_8005382C(0, D_8008CB40[0], -1);
        }
        func_8005382C(1, D_8008CAF8[D_80098A48], -1);
        func_8005382C(2, D_8008CAD8[0], -1);
        w->step++;
        break;
    case 1:
        if (D_80098A58[0] & 0x80000) {
            w->sub = 0;
            *(s16 *)((u8 *)w + 6) = 0; /* PS1-layout: step and flag7 */
        }
        break;
    }
    return 1;
}


/* Sets the five save slot records up: the header frame (Save_header_build), the two marker bytes (+0x100, +0x109) cleared, the slot's 13-byte
 * buffer filled from the row for +0x100 (0) and its 8 bytes from the defaults, the same 8 bytes also kept in the record at +0x101, and the
 * byte before the 13-byte buffer set from the per-slot table. */
void func_80067884(void) {
    s32 i;
    s32 j;
    u8 *rec;

    for (i = 0; i < 5; i++) {
        rec = D_800BAF38 + i * 0x180;
        Save_header_build(rec, D_8008FA64);
        rec[0x109] = 0;
        rec[0x100] = 0;
        for (j = 0; j < 13; j++) {
            PS1_P(u8, D_8008D168[i])[j] = D_8008CE94[rec[0x100]][j];
        }
        for (j = 0; j < 8; j++) {
            PS1_P(u8, D_8008D184[i])[j] = (rec + j)[0x101] = D_80097FFC[j];
        }
        PS1_P(u8, D_8008D168[i])[-2] = D_8008D029[i];
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_800679B8.c (pc_functest: the digits and glyphs for edge, boundary, every-second and random counters up to 0xFFFFFFFF). */
extern u32 D_800C1B1C[]; /* the frame counter (30 per second) */
extern u8 D_8008D028[];  /* glyph per digit */
extern u8 D_80098800[], D_80098801[], D_80098802[], D_80098803[], D_80098804[], D_80098805[]; /* the six digits */
extern u8 D_80097FD4[], D_80097FD5[], D_80097FD7[], D_80097FD8[], D_80097FDA[], D_80097FDB[];   /* their glyphs */

/* Splits the frame counter into hours, minutes and seconds (30 frames to the second; hours modulo 100) and stores the six digits and
 * their glyphs (the two glyph slots between the pairs are left alone). */
void func_800679B8(void) {
    u32 sec = D_800C1B1C[0] / 30;
    u32 min = sec / 60;
    u32 hr = min / 60;

    D_80098805[0] = sec % 10;
    D_80097FDB[0] = D_8008D028[sec % 10];
    D_80098804[0] = (sec % 60) / 10;
    D_80097FDA[0] = D_8008D028[(sec % 60) / 10];
    D_80098803[0] = min % 10;
    D_80097FD8[0] = D_8008D028[min % 10];
    D_80098802[0] = (min % 60) / 10;
    D_80097FD7[0] = D_8008D028[(min % 60) / 10];
    D_80098801[0] = hr % 10;
    D_80097FD5[0] = D_8008D028[hr % 10];
    D_80098800[0] = (hr % 100) / 10;
    D_80097FD4[0] = D_8008D028[(hr % 100) / 10];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800679B8);
#endif

/* Save_timer_write_clock (proposed). Reads the saved 30 Hz frame counter and digit glyph table.
 * Writes six glyphs for hours, minutes and seconds into the save display. */
#ifdef NON_MATCHING
/* FUNCTIONAL: displays the saved 30 Hz counter as six hour/minute/second glyphs.
 * Equivalence test: src/pc/functest/func_80067B7C.c. */
extern u8 D_80097FF4[], D_80097FF5[], D_80097FF7[], D_80097FF8[], D_80097FFA[], D_80097FFB[];
void func_80067B7C(void) {
    u32 frames = (u32)D_800C1B24[0];
    D_80097FFB[0] = D_8008D028[(frames / 30) % 10];
    D_80097FFA[0] = D_8008D028[((frames / 30) % 60) / 10];
    D_80097FF8[0] = D_8008D028[((frames / 30) / 60) % 10];
    D_80097FF7[0] = D_8008D028[(((frames / 30) / 60) % 60) / 10];
    D_80097FF5[0] = D_8008D028[(((frames / 30) / 60) / 60) % 10];
    D_80097FF4[0] = D_8008D028[((((frames / 30) / 60) / 60) % 100) / 10];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067B7C);
#endif

extern u8 D_80098800[], D_80098801[], D_80098802[], D_80098803[], D_80098804[], D_80098805[]; /* the six digits */
extern u16 D_80098124[], D_80098126[]; /* two names of one halfword table (the second is its entry 1) */
extern u16 D_8008FA84[], D_8008FA88[], D_8008FA8A[], D_8008FA8E[], D_8008FA90[], D_8008FA94[], D_8008FA96[]; /* seven halfword results; incomplete arrays keep absolute addressing */

/* Looks up seven halfword results in the table D_80098124 (and D_80098126) by the index bytes D_80098800..D_80098805 and the byte D_80098A04, and stores them in D_8008FA84, D_8008FA88, D_8008FA8A, D_8008FA8E, D_8008FA90, D_8008FA94 and D_8008FA96. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80067D10(void) {
    u8 pad[8]; /* unused: the original's frame is 8 bytes larger */

    D_8008FA84[0] = D_80098126[D_80098A04];
    D_8008FA96[0] = D_80098124[D_80098805[0]];
    D_8008FA94[0] = D_80098124[D_80098804[0]];
    D_8008FA90[0] = D_80098124[D_80098803[0]];
    D_8008FA8E[0] = D_80098124[D_80098802[0]];
    D_8008FA8A[0] = D_80098124[D_80098801[0]];
    D_8008FA88[0] = D_80098124[D_80098800[0]];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067D10);
#endif

/* Sets the four words at 0x800BE428..0x800BE434 (0x3F00, 0x18, 0x80, 0): scene work, purpose unknown. MATCHING (m7-farmperm3, farm permuter base score 0): the words lie beyond the
 * gp window, so they are unsized `[]` externs, which keep the lui/sw addressing (docs/compiler.md, "Extern redeclaration"). */
extern s32 D_800BE428[], D_800BE42C[], D_800BE430[], D_800BE434[];

void func_80067E18(void) {
    D_800BE428[0] = 0x3F00;
    D_800BE42C[0] = 0x18;
    D_800BE430[0] = 0x80;
    D_800BE434[0] = 0;
}

/* Sets scene flag 0x4C0. */
void func_80067E4C(void) {
    func_8001DA8C(0x4C0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_80067E6C.c (pc_functest: the fill of the fifteen records from the tables, every nonzero argument taking the restore path); the boot-rung RAM compare (M7) is pending. */
/* Matching stopped at 75 differing lines: the original steps pointers through 16-byte strides (docs/hard.md). */
extern u32 D_8008FF64[]; /* nine words */
extern u32 D_8008D034[]; /* nine pairs */
extern u32 D_8008D07C[]; /* six pairs */
extern u32 D_8009813C[]; /* three words */
extern u32 D_80098148[]; /* three words */
extern u8 D_800B7AF0[];  /* the saved copy of the fifteen records */
void func_800176A4(void *src, void *dst, s32 count); /* copies `count` 16-byte blocks (INCLUDE_ASM, docs/hard.md) */

/* mainretry4: FUNCTIONAL, 75 differing lines, 372 bytes; see docs/hard-m7-mainretry4.md.
 * With restore 0, fills the fifteen 16-byte records D_800C1B94 (word, pair, zero) from the tables above; otherwise copies the fifteen records back
 * from the saved copy D_800B7AF0. */
void func_80067E6C(s32 restore) {
    typedef struct {u32 b, c;} Pair;
    PS1_LAYOUT(Pair, 8);
    s32 i;

    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */

    if (restore == 0) {
        for (i = 0; i < 9; i++) {
            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
            D_800C1B94[i].a = D_8008FF64[i];
            pair->b = D_8008D034[i * 2];
            pair->c = D_8008D034[i * 2 + 1];
            D_800C1B94[i].zero = 0;
        }
        for (i = 0; i < 3; i++) {
            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
            D_800C1B94[9 + i].a = D_8009813C[i];
            pair->b = D_8008D07C[i * 2];
            pair->c = D_8008D07C[i * 2 + 1];
            D_800C1B94[9 + i].zero = 0;
            D_800C1B94[12 + i].a = D_80098148[i];
            tail->b = D_8008D07C[i * 2 + 6];
            tail->c = D_8008D07C[i * 2 + 7];
            D_800C1B94[12 + i].zero = 0;
        }
    } else {
        func_800176A4(D_800B7AF0, D_800C1B94, 0xF);
    }
}

#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067E6C);
#endif
