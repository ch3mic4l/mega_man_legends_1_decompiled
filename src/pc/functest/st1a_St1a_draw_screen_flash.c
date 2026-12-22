/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, packet words and constants read from the asm. */
/* Equivalence test of `St1a_draw_screen_flash(arg0, arg1)` of the st1a overlay (src/ovl/st1a/main_gate_scenes.c; the C symbol of the PC build is st1a__St1a_draw_screen_flash): a screen-wide flash. It
 * reads v = St1a_screen_flash_shade_rows[arg1 * 7 + (rand() & 7)] (rows of seven, a random column 0..7: the asm uses the PC's native rand, run for real; the model draws the same value from a second
 * seeding) and does nothing when v is 0. Otherwise it takes two packets from the scratchpad cursor (0x70): a TILE at the cursor (len 3, code 0x60 | 2, rgb = v & 0x7F, x0 = y0 = 0,
 * w = 0x140, h = 0xF0) and 0x28 bytes on a DR_MODE (SetDrawMode(dm, 0, 0, mode)) with mode = ((v >> 7) + 1) << 5 | 0xF, moves the cursor 0x50 on, and links the tile and then the
 * draw-mode packet into the ordering table at +0x74 of the display buffer D_80098934[0]. The model is the asm written out; the whole of ps1ram and the scratchpad must equal the C's
 * afterwards. Model-only controls (each must differ on at least three cases): row stride 8, column mask 0xF, shift 6, no +1, mode low bits 0xE, the draw-mode packet at +0x20, the
 * cursor only 0x28 on, w 0x13F, h 0xEF, len 4, code without |2, |1 for |2, grey mask 0xFF, only r written, the links in the other order, no link of the draw-mode packet, x0 = 1,
 * the tile drawn for v = 0 as well, the table at +0x70. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "psyq/libgpu.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__St1a_draw_screen_flash(s32 unused, s32 row_index);
void psyq_srand(u32 seed);
int psyq_rand(void);

#define TABLE 0x0012F710u /* St1a_screen_flash_shade_rows */
#define DBPTR 0x00098934u /* D_80098934[0]: the display buffer pointer */
#define DB 0x001F2000u    /* the display buffer fixture */
#define PKOFF 0x001F1000u /* the packet fixture, + 4 * (0..31) */
#define NFLAW 19
#define NCASE 300

static u32 get32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void put32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }
static void put16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}

/* tag at p: link to the ordering table word at ot, which then points at p (the length byte stays) */
static void link(u8 *ram, u32 ot, u32 p) {
    put32(ram, p, (get32(ram, p) & ~0x00FFFFFFu) | (get32(ram, ot) & 0x00FFFFFFu));
    put32(ram, ot, (get32(ram, ot) & ~0x00FFFFFFu) | (p & 0x00FFFFFFu));
}

/* the asm written out; flaw 0 = the asm. rseed is the seed that the C's rand started from. */
static void model(u8 *ram, u8 *scr, s32 arg1, u32 rseed, int flaw) {
    u32 cursor, tile, dm, ot, v, mode, grey;
    u32 col;

    psyq_srand(rseed);
    col = (u32)psyq_rand() & (flaw == 2 ? 0xFu : 7u);
    v = ram[TABLE + (u32)arg1 * (flaw == 1 ? 8u : 7u) + col];
    if (v == 0 && flaw != 18) {
        return;
    }
    cursor = get32(scr, 0x70);
    tile = cursor & 0x1FFFFFu;
    dm = (cursor + (flaw == 6 ? 0x20u : 0x28u)) & 0x1FFFFFu;
    ot = get32(ram, DBPTR) + (flaw == 19 ? 0x70u : 0x74u);
    ot &= 0x1FFFFFu;
    mode = (((v >> (flaw == 3 ? 6 : 7)) + (flaw == 4 ? 0u : 1u)) << 5) | (flaw == 5 ? 0xEu : 0xFu);
    grey = v & (flaw == 13 ? 0xFFu : 0x7Fu);

    ram[tile + 3] = (u8)(flaw == 10 ? 4 : 3);
    ram[tile + 4] = (u8)grey;
    if (flaw != 14) {
        ram[tile + 5] = (u8)grey;
        ram[tile + 6] = (u8)grey;
    }
    ram[tile + 7] = (u8)(flaw == 11 ? 0x60 : flaw == 12 ? 0x61 : 0x62);
    put16(ram, tile + 8, flaw == 17 ? 1u : 0u);
    put16(ram, tile + 0xA, 0);
    put16(ram, tile + 0xC, flaw == 7 ? 0x13Fu : 0x140u);
    put16(ram, tile + 0xE, flaw == 8 ? 0xEFu : 0xF0u);
    ram[dm + 3] = 2;
    put32(ram, dm + 4, 0xE1000000u | (mode & 0x9FFu));
    put32(ram, dm + 8, 0);
    if (flaw == 15) {
        link(ram, ot, dm);
        link(ram, ot, tile);
    } else {
        link(ram, ot, tile);
        if (flaw != 16) {
            link(ram, ot, dm);
        }
    }
    put32(scr, 0x70, cursor + (flaw == 9 ? 0x28u : 0x50u));
}

static void lane_flash_functest_st1a_St1a_draw_screen_flash(void);

void functest_st1a_St1a_draw_screen_flash(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x1022DCu;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        u32 rseed, cursor;
        s32 arg1;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < 0x80; k += 4) { /* noise over the packet fixture */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, PKOFF + (u32)k, s);
        }
        for (k = 0; k < 0x80; k += 4) { /* and the display buffer */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, DB + (u32)k, s);
        }
        for (k = 0; k < 40; k++) { /* the table: a third of the entries 0, the rest with and without bit 7 */
            s = s * 1664525u + 1013904223u;
            ps1ram[TABLE + (u32)k] = (s >> 24) % 3u == 0 ? 0 : (u8)(s >> 8);
        }
        s = s * 1664525u + 1013904223u;
        arg1 = (s32)((s >> 16) % 3u);
        rseed = s * 2654435761u + 12345u;
        cursor = PS1_A(ps1ram + PKOFF + 4 * ((s >> 20) & 7u));
        put32(ps1ram, DBPTR, PS1_A(ps1ram + DB));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = cursor;
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        psyq_srand(rseed);
        st1a__St1a_draw_screen_flash(0x1234, arg1);
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, g_scratch, arg1, rseed, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, g_scratch, arg1, rseed, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    psyq_srand(0x00AFB97Fu);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
    lane_flash_functest_st1a_St1a_draw_screen_flash();
}

/* Additional lane cases: every byte, bank, column, aliased OT and rand-side writes. */
/* DATA-OK: synthetic packets and an instruction-derived lane_flash_model, no game data. */
extern u8 St1a_screen_flash_shade_rows[];
extern u32 D_80098934[];
#define lane_flash_REC 0x1e0000u
#define lane_flash_SIZE 0x800u
#define lane_flash_TILE_OFF 0x180u
static u8 lane_flash_initial[lane_flash_SIZE], lane_flash_expected[lane_flash_SIZE];
static unsigned lane_flash_draws, lane_flash_column, lane_flash_selected, lane_flash_replacement;
static u32 lane_flash_cursor, lane_flash_display;
static u32 lane_flash_get(const u8 *p) { return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout: little-endian synthetic packet/record bytes. */
static void lane_flash_put(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static void lane_flash_half(u8 *p,u16 v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout: little-endian synthetic packet/record bytes. */
/* Link stores are sequenced: the OT can alias either packet or its colour word. */
static void lane_flash_link_packet(u8 *ram,unsigned ot,unsigned packet) {
    lane_flash_put(ram+packet,(lane_flash_get(ram+packet)&~(u32)PSX_TAG_ADDR_MASK)|(lane_flash_get(ram+ot)&PSX_TAG_ADDR_MASK));
    lane_flash_put(ram+ot,(lane_flash_get(ram+ot)&~(u32)PSX_TAG_ADDR_MASK)|(lane_flash_REC+packet));
}
static long long lane_flash_random_hook(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind==FTG_RAND); lane_flash_draws++;
    /* rand precedes the table, lane_flash_cursor and lane_flash_display loads in the instructions. */
    St1a_screen_flash_shade_rows[lane_flash_selected]=(u8)lane_flash_replacement;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))=lane_flash_cursor;
    D_80098934[0]=lane_flash_display;
    return 0x7ffffff8u|lane_flash_column;
}
static void lane_flash_model(unsigned entry,unsigned ot) {
    unsigned tile=lane_flash_TILE_OFF, dm=tile+0x28, shade=entry&127;
    if(!entry) return;
    lane_flash_expected[tile+3]=3; lane_flash_expected[tile+7]=0x60;
    lane_flash_half(lane_flash_expected+tile+12,320); lane_flash_half(lane_flash_expected+tile+10,0);
    lane_flash_half(lane_flash_expected+tile+8,0); lane_flash_half(lane_flash_expected+tile+14,240);
    lane_flash_expected[tile+6]=(u8)shade; lane_flash_expected[tile+5]=(u8)shade;
    lane_flash_expected[tile+4]=(u8)shade; lane_flash_expected[tile+7]|=2;
    lane_flash_expected[dm+3]=2;
    lane_flash_put(lane_flash_expected+dm+4,0xe1000000u|((((entry>>7)+1)<<5)|15));
    lane_flash_put(lane_flash_expected+dm+8,0);
    lane_flash_link_packet(lane_flash_expected,ot,tile); lane_flash_link_packet(lane_flash_expected,ot,dm);
}
static void lane_flash_functest_st1a_St1a_draw_screen_flash(void) {
    static const unsigned ot_offsets[]={0x374,lane_flash_TILE_OFF,lane_flash_TILE_OFF+0x28,lane_flash_TILE_OFF+4};
    u8 saved[lane_flash_SIZE], saved_table[24], table[24];
    u32 *write_pointer=(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 saved_cursor=*write_pointer, saved_display=D_80098934[0];
    FtGenHook *saved_hook=ft_gen_hook;
    unsigned value,bank,alias,i;
    memcpy(saved,ps1ram+lane_flash_REC,lane_flash_SIZE); memcpy(saved_table,St1a_screen_flash_shade_rows,24);
    for(value=0;value<256;value++) for(bank=0;bank<3;bank++)
    for(lane_flash_column=0;lane_flash_column<8;lane_flash_column++) for(alias=0;alias<4;alias++) {
        for(i=0;i<lane_flash_SIZE;i++) lane_flash_initial[i]=(u8)(i*37u+value*71u+lane_flash_column);
        for(i=0;i<24;i++) table[i]=(u8)(i*19u+value+1);
        lane_flash_selected=bank*7+lane_flash_column; lane_flash_replacement=value;
        table[lane_flash_selected]=(u8)(value+1); /* must be loaded after rand's write */
        memcpy(St1a_screen_flash_shade_rows,table,24);
        memcpy(lane_flash_expected,lane_flash_initial,lane_flash_SIZE); lane_flash_model(value,ot_offsets[alias]);
        memcpy(ps1ram+lane_flash_REC,lane_flash_initial,lane_flash_SIZE);
        lane_flash_cursor=PS1_A(ps1ram+lane_flash_REC+lane_flash_TILE_OFF);
        lane_flash_display=PS1_A(ps1ram+lane_flash_REC+ot_offsets[alias]-0x74);
        *write_pointer=PS1_A(ps1ram+lane_flash_REC+0x500); D_80098934[0]=0;
        lane_flash_draws=0; ft_gen_hook=lane_flash_random_hook;
        st1a__St1a_draw_screen_flash((s32)(value*0x10203u),bank);
        ft_gen_hook=saved_hook;
        FT_CHECK(lane_flash_draws==1); FT_CHECK(memcmp(lane_flash_expected,ps1ram+lane_flash_REC,lane_flash_SIZE)==0);
        FT_CHECK(*write_pointer==lane_flash_cursor+(value?0x50:0));
        FT_CHECK(D_80098934[0]==lane_flash_display);
        table[lane_flash_selected]=(u8)value;
        FT_CHECK(memcmp(table,St1a_screen_flash_shade_rows,24)==0);
    }
    memcpy(ps1ram+lane_flash_REC,saved,lane_flash_SIZE); memcpy(St1a_screen_flash_shade_rows,saved_table,24);
    *write_pointer=saved_cursor; D_80098934[0]=saved_display;
}
