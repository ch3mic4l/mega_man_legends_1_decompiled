/* DATA-OK: test fixture, not game data (formula bytes, synthetic card images, offsets only). */
/* The fixture of the card-screen tests that run the card layer (Card_load_slots.c, Card_slot_save_load.c; Group C of the card design, docs/pc-card.md "T8"): the
 * screens' work block, the tables the screens read (the five save slot records, the file names, the 13-byte and 8-byte buffers, the rows, the texts) filled
 * by formula in a world of cardfix.h, and the card of the chosen slot in one of five conditions with each of the five save files absent, good, short (a size
 * under 0x180, so a read of 0x180 bytes fails) or holding a valid save image (the checksums of savesum.h's model). Nothing here is game data. */
#ifndef CARDSCREEN_H
#define CARDSCREEN_H

#include "functest.h"
#include "mojislot.h"

#include <stdio.h>
#include <string.h>

#include "cardfix.h"
#include "clock.h"
#include "mcd.h"
#include "pc_card.h"
#include "runtime.h"
#include "savesum.h"

void Moji_work_stop_all(void);
void Save_slots_init(void);

#define WORK 0x00098910u
#define W8(o) (ps1ram[WORK + (o)])
#define W32(o) (*(u32 *)(ps1ram + WORK + (o)))
#define R32(a) (*(u32 *)(ps1ram + (a)))
#define REC(i) (0x000BAF38u + (u32)(i) * 0x180u)
#define A_CHOSEN 0x00098A48u
#define A_SEL 0x00098A04u
#define A_FLAGS 0x00098A58u
#define A_NAMES 0x000980ACu
#define A_B13 0x0008D168u /* six words: the five slots' 13-byte buffers, the sixth the selected one's (D_8008D17C) */
#define A_B8 0x0008D184u  /* the same for the 8-byte buffers (D_8008D198 the sixth) */
#define A_ROWS 0x0008CE94u
#define A_FAC 0x00097FACu
#define A_FC0 0x00097FC0u
#define A_FFC 0x00097FFCu
#define A_029 0x0008D029u
#define A_TITLE 0x0008FA64u
#define A_SNDQ 0x00098938u /* Sound_queue_tail, the sound queue's write pointer */
#define SNDQ_AT 0x001FA000u
#define SNDQ_END 0x000BE6D8u /* Effect_sprite_queue */

#define NAMES_AT 0x001F9000u
#define BUF13_AT 0x001F9100u /* 0x20 bytes a buffer, the pointer word 2 bytes in */
#define BUF8_AT 0x001F9200u  /* 0x10 bytes a buffer */

static u8 *native(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}

typedef struct {
    int slot, kind; /* kind 0 fresh, 1 full, 2 unformatted, 3 no card, 4 fresh swapped after boot */
    int fk[5];      /* the five files: 0 absent, 1 good (a record), 2 short, 3 a valid save image */
    int row[5];     /* the row index byte of a good file */
    s32 state, sub, step, timer, wait, flag7, sel;
    u32 flags;
    int npass;
    u32 seed;
    int fixrec;  /* nonzero: each record's +0x100 byte is row[i] and its +0x109 byte r109[i] (else the formula's) */
    int r109[5];
    int sndq;    /* the sound queue's write pointer: 0 a free slot, 1 the end (the sound call returns at once) */
    const u8 *litimg; /* a file of kind 3 holds these 0x1F00 bytes (a literal image) instead of the packed seeded ring */
} Params;

static u32 rs; /* a local xorshift: the sweeps must not share the global state of the other tests */
static u32 rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u8 file_byte(int i, u32 k) {
    return (u8)(k * 7 + (u32)i * 13 + 1);
}
static u8 rec_pre(int i, u32 k) {
    return (u8)(k * 5 + (u32)i * 11 + 3);
}
static u8 row_byte(u32 k) {
    return (u8)((k * 3 + 7) ^ 0x5A);
}

static void name_of(char *dst, size_t n, int idx) {
    snprintf(dst, n, "BASLUS-00603-DASH%02d", idx);
}

static void put_screen_data(void) {
    u32 i, k;

    for (k = 0x8CAE0u; k < 0x8CB60u; k += 4) {
        R32(k) = 0x8010A000u + k * 2u;
    }
    for (k = 0; k < 31u * 13u; k++) {
        ps1ram[A_ROWS + k] = row_byte(k); /* the rows 0..30 end before Moji_slot_and_weapon_glyphs (0x8D029) */
    }
    for (i = 0; i < 6; i++) {
        R32(A_B13 + 4 * i) = 0x80000000u + BUF13_AT + i * 0x20u + 2u;
        R32(A_B8 + 4 * i) = 0x80000000u + BUF8_AT + i * 0x10u;
        for (k = 0; k < 0x20; k++) {
            ps1ram[BUF13_AT + i * 0x20u + k] = (u8)(0x11 * (i + 1) + k);
        }
        for (k = 0; k < 0x10; k++) {
            ps1ram[BUF8_AT + i * 0x10u + k] = (u8)(0x91 + 3 * i + k);
        }
    }
    for (i = 0; i < 8; i++) {
        char nm[32];

        name_of(nm, sizeof(nm), (int)i);
        memcpy(ps1ram + NAMES_AT + i * 0x20u, nm, strlen(nm) + 1);
        R32(A_NAMES + 4 * i) = 0x80000000u + NAMES_AT + i * 0x20u;
        ps1ram[A_029 + i] = (u8)(0xC0 + i);
    }
    for (i = 0; i < 5; i++) {
        for (k = 0; k < 0x180; k++) {
            ps1ram[REC(i) + k] = rec_pre((int)i, k);
        }
    }
    for (k = 0; k < 13; k++) {
        ps1ram[A_FAC + k] = (u8)(0x30 + k);
        ps1ram[A_FC0 + k] = (u8)(0x50 + k);
    }
    for (k = 0; k < 8; k++) {
        ps1ram[A_FFC + k] = (u8)(0x70 + k);
    }
    for (k = 0; k < 0x40; k++) {
        ps1ram[A_TITLE + k] = (u8)(0x21 + k);
    }
}

static void patch_size(uint8_t *img, uint32_t block, uint32_t size) {
    uint8_t *fr = img + (size_t)block * MCD_FRAME; /* the directory frame of block b is frame b */

    fr[4] = (uint8_t)size;
    fr[5] = (uint8_t)(size >> 8);
    fr[6] = (uint8_t)(size >> 16);
    fr[7] = (uint8_t)(size >> 24);
    fr[127] = mcd_xor(fr, 127);
}

/* the world of `p`: the card, the files, the tables, the work block; the ring (Cd_sector_ring) holds seeded bytes a load or a pack changes */
static void build_world(const Params *p) {
    uint8_t *img = p->slot ? cf_img1 : cf_img0;
    int i, n;
    uint32_t first;
    char nm[32];
    McdEntry e;
    u32 k;

    cf_world(p->slot == 0 ? p->kind != 3 : 1, p->slot == 1 ? p->kind != 3 : 1);
    if (p->kind == 2) {
        memset(img, 0, MCD_SIZE);
    } else if (p->kind != 3) {
        for (i = 0; i < 5; i++) {
            if (p->fk[i] == 0) {
                continue;
            }
            name_of(nm, sizeof(nm), i);
            FT_CHECK(mcd_create(img, nm, 1, &first) == MCD_OK);
            for (k = 0; k < MCD_BLOCK; k++) {
                img[(size_t)first * MCD_BLOCK + k] = file_byte(i, k);
            }
            img[(size_t)first * MCD_BLOCK + 0x100] = (u8)p->row[i];
            if (p->fk[i] == 3) {
                for (k = 0; k < 0x1F00; k++) {
                    ps1ram[SS_RING + k] = (u8)(k * 3 + (u32)i * 17 + p->seed);
                }
                psyq_srand(p->seed * 5u + (u32)i);
                ss_pack();
                memcpy(img + (size_t)first * MCD_BLOCK, p->litimg ? p->litimg : ps1ram + SS_RING, 0x1F00);
            }
            if (p->fk[i] == 2) {
                FT_CHECK(mcd_find(img, nm, &e) == MCD_OK);
                patch_size(img, e.block, 0x100);
            }
        }
        if (p->kind == 1) {
            for (n = 0; n < 15; n++) {
                snprintf(nm, sizeof(nm), "X%d", n);
                if (mcd_create(img, nm, 1, &first) != MCD_OK) {
                    break;
                }
            }
        }
        if (p->kind == 4) {
            cf_drain();
            pc_card_attach((uint32_t)p->slot, img);
        }
    }
    put_screen_data();
    if (p->fixrec) {
        for (i = 0; i < 5; i++) {
            ps1ram[REC(i) + 0x100] = (u8)p->row[i];
            ps1ram[REC(i) + 0x109] = (u8)p->r109[i];
        }
    }
    R32(A_SNDQ) = p->sndq ? 0x80000000u + SNDQ_END : 0x80000000u + SNDQ_AT;
    rs = p->seed * 40503u + 17u;
    for (k = 0; k < 0x1F00; k++) {
        ps1ram[SS_RING + k] = (u8)rnd();
    }
    psyq_srand(p->seed * 11u + 3u);
    ps1ram[A_CHOSEN] = (u8)p->slot;
    ps1ram[A_SEL] = (u8)p->sel;
    R32(A_FLAGS) = p->flags;
    W8(4) = (u8)p->state;
    W8(5) = (u8)p->sub;
    W8(6) = (u8)p->step;
    W8(7) = (u8)p->flag7;
    W32(0xC) = (u32)p->timer;
    W32(0x10) = (u32)p->wait;
}

static Params base(void) {
    Params p;
    int i;

    memset(&p, 0, sizeof(p));
    for (i = 0; i < 5; i++) {
        p.fk[i] = 1;
        p.row[i] = i + 1;
    }
    p.state = 1;
    p.sub = 3;
    p.step = 1;
    p.timer = 1;
    p.npass = 1;
    p.seed = 1;
    return p;
}

#endif
