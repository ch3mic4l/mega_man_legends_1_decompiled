#ifndef PSYQ_LIBGPU_H
#define PSYQ_LIBGPU_H

#include "common.h"
#include "memmap.h"

/* Psy-Q LIBGPU: GPU, display and drawing environments, ordering tables, VRAM transfers.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RECT;

/* The environment and drawing calls. The game's C passes DRAWENV and DISPENV as raw buffers (LOGO: a DISPENV followed by
 * a DRAWENV at +0x14), so these parameters stay untyped; new code passes the typed structs below. */
void ResetGraph(s32 mode);
void SetDispMask(s32 mask);
s32 DrawSync(s32 mode);
void *PutDispEnv(void *env);
void *PutDrawEnv(void *env);
void *SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void *SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h);
u32 *ClearOTag(u32 *ot, s32 n);
u32 *ClearOTagR(u32 *ot, s32 n);
void DrawOTag(u32 *ot);     /* the original returns 0 when idle, 1, 2, ... when queued; no caller reads it, so the HLE is void */
void ClearImage(RECT *rect, u8 r, u8 g, u8 b);
void LoadImage(RECT *rect, u8 *p);
void StoreImage(RECT *rect, u8 *p);
void MoveImage(RECT *rect, s32 x, s32 y);
void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);

/* Ordering tables (docs/PLAN.md 2.7, "Ordering tables"; convention C6: game code builds and walks them only through
 * these macros). A primitive starts with a P_TAG: the low 24 bits link to the next one, the top byte is the number of
 * words that follow the tag. The 24-bit field is where the platforms differ:
 *   PS1: the physical address of the next tag (the KSEG0 address with bit 31 cleared);
 *   PC:  its byte offset into the arena (g_arena: ps1ram at offset 0, then the PRIM_BUF buffers), so a link to a
 *        buffer in ps1ram is that buffer's PS1 physical address on both.
 * PSX_OT_END ends a chain. The tag is 4 bytes everywhere, so no primitive changes size. getaddr/setaddr read and write
 * the raw link value; a link to an object is made with addPrim/addPrims/catPrim, never setaddr(p, pointer). The
 * walker (src/pc/gpu/gpu_classic.c) takes the same three constants. */
#define PSX_TAG_ADDR_MASK 0xFFFFFF
#define PSX_TAG_LEN_SHIFT 24
#define PSX_OT_END 0xFFFFFF

typedef struct {
    u32 addr : 24;
    u32 len : 8;
} P_TAG;

STATIC_ASSERT(sizeof(P_TAG) == 4, p_tag_size);

/* A whole-tag word store on PS1 and the same two fields on PC (R1 wide store).
 * ps1-split macros: PS1_SET_TAG_WORD */
#ifdef VERSION_PC
static inline void ps1_set_tag_word_(P_TAG *tag, u32 word) {
    tag->addr = word & PSX_TAG_ADDR_MASK;
    tag->len = word >> PSX_TAG_LEN_SHIFT;
}
#define PS1_SET_TAG_WORD(tag, word) ps1_set_tag_word_(&(tag), (u32)(word))
#else
#define PS1_SET_TAG_WORD(tag, word) (*(u32 *)&(tag) = (u32)(word))
#endif

#define getaddr(p) ((u32)(((P_TAG *)(p))->addr))
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u32)(_addr))
#define getlen(p) ((u8)(((P_TAG *)(p))->len))
#define setlen(p, _len) (((P_TAG *)(p))->len = (u32)(_len))
/* the GPU command byte: the top byte of the first word after the tag (r0, g0, b0, code) */
#define getcode(p) (((u8 *)(p))[7])
#define setcode(p, _code) (((u8 *)(p))[7] = (u8)(_code))
#define isendprim(p) (getaddr(p) == PSX_OT_END)
#define termPrim(p) setaddr(p, PSX_OT_END)

#ifdef VERSION_PC
#include "ps1ptr.h"

#define nextPrim(p) ((void *)(g_arena + getaddr(p)))
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, PS1_ARENA_OFF(p)))
#define addPrims(ot, p0, p1) (setaddr(p1, getaddr(ot)), setaddr(ot, PS1_ARENA_OFF(p0)))
#define catPrim(p0, p1) setaddr(p0, PS1_ARENA_OFF(p1))
#define PSX_LINK(p) ((u32)PS1_ARENA_OFF(p))
#else
/* the classic Psy-Q expansions (LOGO's three were here first): a link is the pointer itself */
#define nextPrim(p) ((void *)(getaddr(p) | PS1_KSEG0_BASE))
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define addPrims(ot, p0, p1) (setaddr(p1, getaddr(ot)), setaddr(ot, p0))
#define catPrim(p0, p1) setaddr(p0, p1)
#define PSX_LINK(p) ((u32)(p) & PSX_TAG_ADDR_MASK)
#endif

/* The whole-word forms of addPrim/addPrims, as the game's own link code stores them: the new tag word is the length shifted into the top
 * byte OR'ed with the slot's old word (the slot's own top byte stays in it), then the slot word becomes the link alone (its top byte
 * cleared), the tag store first. addPrim keeps the slot's top byte and sets the length exactly, so the two differ only for a slot whose
 * top byte is not zero. */
#define PSX_TAG_WORD(p) (*(u32 *)(p))
#define addPrimLen(ot, p, _len) (PSX_TAG_WORD(p) = ((u32)(_len) << PSX_TAG_LEN_SHIFT) | PSX_TAG_WORD(ot), PSX_TAG_WORD(ot) = PSX_LINK(p))
#define addPrimsLen(ot, p0, p1, _len) \
    (PSX_TAG_WORD(p1) = ((u32)(_len) << PSX_TAG_LEN_SHIFT) | PSX_TAG_WORD(ot), PSX_TAG_WORD(ot) = PSX_LINK(p0))
/* addPrimLen for a FAKEMATCH(ps1-split) body (the "wide-store" form, R1, user 2026-11-19; FP6-Q1 (a), user 2026-12-02): `ot` a `u32 *`
 * slot, `p` a typed packet whose first member is `u32 tag`. PS1: the two word stores of addPrimLen, the casts only here. PC: the same
 * two stores through the slot and the declared tag member.
 * ps1-split macros: PS1_ADD_PRIM_LEN */
#ifdef VERSION_PC
static inline void ps1_add_prim_len_(u32 *ot, u32 *tag, u32 link, u32 len) {
    *tag = (len << PSX_TAG_LEN_SHIFT) | *ot;
    *ot = link;
}
#define PS1_ADD_PRIM_LEN(ot, p, _len) ps1_add_prim_len_((ot), &(p)->tag, PSX_LINK(p), (u32)(_len))
#else
#define PS1_ADD_PRIM_LEN(ot, p, _len) \
    (*(u32 *)(p) = ((u32)(_len) << PSX_TAG_LEN_SHIFT) | *(u32 *)(ot), *(u32 *)(ot) = PSX_LINK(p))
#endif
/* the whole-word form of setlen + catPrim: p0's tag word becomes p1's link with the length in the top byte (one store) */
#define catPrimLen(p0, p1, _len) (PSX_TAG_WORD(p0) = PSX_LINK(p1) | ((u32)(_len) << PSX_TAG_LEN_SHIFT))

/* Initialise both tag fields with a zero link. Pass a stable tag pointer and an unsigned word count (0..255),
 * parenthesised if it is an expression. */
#ifdef VERSION_PC
#define setTagLen(p, _len) (setaddr(p, 0), setlen(p, _len))
#else
#define setTagLen(p, _len) PSX_TAG_WORD(p) = _len << PSX_TAG_LEN_SHIFT
#endif

/* Primitives (convention C6, docs/pc-port.md, "Primitives"). Each is a P_TAG followed by the words the GPU command takes
 * (psx-spx, "GPU Render Polygon / Line / Rectangle Commands"): the colour word (r0 g0 b0, then the command byte `code`:
 * bit 0 raw texture, bit 1 semi-transparent, bit 2 textured, bit 3 quad / polyline / ..., bit 4 Gouraud), then per vertex
 * its colour (a shaded one, from the second vertex on), its position and its U/V word (a textured one; the first carries
 * the CLUT attribute above the UV, the second the texture-page attribute). The sizes are the classic ones (the tag's
 * length is (size - 4) / 4 words), the same on both platforms: the members are 8, 16 and 32 bits wide, no pointers. */

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
} POLY_F3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    s16 x3, y3;
} POLY_F4;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad0;
} POLY_FT3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad0;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad1;
} POLY_FT4;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad0;
    s16 x1, y1;
    u8 r2, g2, b2, pad1;
    s16 x2, y2;
} POLY_G3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad0;
    s16 x1, y1;
    u8 r2, g2, b2, pad1;
    s16 x2, y2;
    u8 r3, g3, b3, pad2;
    s16 x3, y3;
} POLY_G4;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, pad0;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, pad1;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
} POLY_GT3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, pad0;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, pad1;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad4;
} POLY_GT4;

/* lines: a polyline ends at a word that is 0x55555555 here (psx-spx: (word & F000F000h) == 50005000h), which takes the
 * place of the next vertex's first word */
typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    u32 pad;
} LINE_F3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    s16 x3, y3;
    u32 pad;
} LINE_F4;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
} LINE_G2;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u32 pad;
} LINE_G3;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u32 pad;
} LINE_G4;

/* rectangles (sprites and tiles): the size in the name is fixed by the command, SPRT and TILE carry w and h */
typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
} SPRT_8;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
} SPRT_16;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
} TILE_1;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
} TILE_8;

typedef struct {
    P_TAG tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
} TILE_16;

/* packets of raw GPU commands (the environment and transfer commands drawn from an ordering table): a tag and `code`
 * words, each a whole GP0 command or part of one */
typedef struct {
    P_TAG tag;
    u32 code[2];
} DR_MODE;

typedef struct {
    P_TAG tag;
    u32 code[2];
} DR_AREA;

typedef struct {
    P_TAG tag;
    u32 code[2];
} DR_OFFSET;

typedef struct {
    P_TAG tag;
    u32 code[2];
} DR_TWIN;

typedef struct {
    P_TAG tag;
    u32 code[5];
} DR_MOVE;

typedef struct {
    P_TAG tag;
    u32 code[15];
} DR_ENV;

/* The drawing and display environments. PROVENANCE: the layouts are measured (docs/pc-port.md, "Layout facts"): the
 * original library's SetDefDrawEnv, SetDefDispEnv, PutDrawEnv and PutDispEnv were run in PCSX-Redux on environments
 * whose every byte was told apart (tools/pc/redux_libgpu.py), and each field's offset is the one whose change moved the
 * GP0/GP1 words that field feeds. Established before that by the game's own code (src/logo/main.c, `LogoBuf`): a DISPENV
 * at +0x00 of a buffer and a DRAWENV at +0x14 (func_800109F8 passes `buf` to SetDefDispEnv and `buf + 0x14` to
 * SetDefDrawEnv); func_80010AC4 stores a halfword at buf + 0xA (DISPENV + 0xA) and six bytes at buf + 0x2A..0x2F
 * (DRAWENV + 0x16..0x1B). Measured: `clip` 0, `ofs` 8, `tw` 0xC, `tpage` (u16) 0x14, `dtd` 0x16, `dfe` 0x17, `isbg` 0x18,
 * r0, g0, b0 0x19..0x1B, `dr_env` 0x1C (its tag first); `screen` at DISPENV + 8, `isinter` +0x10, `isrgb24` +0x11, two
 * padding bytes. `dr_env` is the packet PutDrawEnv builds: the library writes at most the tag and 9 words (6 without
 * isbg); that DR_ENV holds 15 words is not measurable (it is what makes the DRAWENV 92 bytes, the most the game's buffer
 * allows). `clip` is the drawing area, `ofs` the drawing offset, `tw` the texture window, `tpage` the E1h page bits,
 * `dtd` dither, `dfe` drawing to the display area, `isbg` clears `clip` to (r0, g0, b0) when the environment is put. */
typedef struct {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0, g0, b0;
    DR_ENV dr_env;
} DRAWENV;

/* `disp` is the area of VRAM displayed (x, y, width, height), `screen` its place on the screen (x and y offset, w and h
 * the visible size, 0 meaning 256 and 240; units: PutDispEnv), `isinter` interlace, `isrgb24` 24-bit colour. */
typedef struct {
    RECT disp;
    RECT screen;
    u8 isinter;
    u8 isrgb24;
    u8 pad0, pad1;
} DISPENV;

STATIC_ASSERT(sizeof(POLY_F3) == 20, poly_f3_size);
STATIC_ASSERT(sizeof(POLY_F4) == 24, poly_f4_size);
STATIC_ASSERT(sizeof(POLY_FT3) == 32, poly_ft3_size);
STATIC_ASSERT(sizeof(POLY_FT4) == 40, poly_ft4_size);
STATIC_ASSERT(sizeof(POLY_G3) == 28, poly_g3_size);
STATIC_ASSERT(sizeof(POLY_G4) == 36, poly_g4_size);
STATIC_ASSERT(sizeof(POLY_GT3) == 40, poly_gt3_size);
STATIC_ASSERT(sizeof(POLY_GT4) == 52, poly_gt4_size);
STATIC_ASSERT(sizeof(LINE_F2) == 16, line_f2_size);
STATIC_ASSERT(sizeof(LINE_F3) == 24, line_f3_size);
STATIC_ASSERT(sizeof(LINE_F4) == 28, line_f4_size);
STATIC_ASSERT(sizeof(LINE_G2) == 20, line_g2_size);
STATIC_ASSERT(sizeof(LINE_G3) == 32, line_g3_size);
STATIC_ASSERT(sizeof(LINE_G4) == 40, line_g4_size);
STATIC_ASSERT(sizeof(SPRT) == 20, sprt_size);
STATIC_ASSERT(sizeof(SPRT_8) == 16, sprt_8_size);
STATIC_ASSERT(sizeof(SPRT_16) == 16, sprt_16_size);
STATIC_ASSERT(sizeof(TILE) == 16, tile_size);
STATIC_ASSERT(sizeof(TILE_1) == 12, tile_1_size);
STATIC_ASSERT(sizeof(TILE_8) == 12, tile_8_size);
STATIC_ASSERT(sizeof(TILE_16) == 12, tile_16_size);
STATIC_ASSERT(sizeof(DR_MODE) == 12, dr_mode_size);
STATIC_ASSERT(sizeof(DR_AREA) == 12, dr_area_size);
STATIC_ASSERT(sizeof(DR_OFFSET) == 12, dr_offset_size);
STATIC_ASSERT(sizeof(DR_TWIN) == 12, dr_twin_size);
STATIC_ASSERT(sizeof(DR_MOVE) == 24, dr_move_size);
STATIC_ASSERT(sizeof(DR_ENV) == 64, dr_env_size);
STATIC_ASSERT(sizeof(DRAWENV) == 92, drawenv_size);
STATIC_ASSERT(sizeof(DISPENV) == 20, dispenv_size);

#define PSX_LINE_END 0x55555555

/* Initialisers: the tag's length (words after the tag) and the command byte of each type (psx-spx, the command tables).
 * A line with three or more vertices ends in the polyline terminator word. */
#define setPolyF3(p) (setlen(p, 4), setcode(p, 0x20))
#define setPolyF4(p) (setlen(p, 5), setcode(p, 0x28))
#define setPolyFT3(p) (setlen(p, 7), setcode(p, 0x24))
#define setPolyFT4(p) (setlen(p, 9), setcode(p, 0x2C))
#define setPolyG3(p) (setlen(p, 6), setcode(p, 0x30))
#define setPolyG4(p) (setlen(p, 8), setcode(p, 0x38))
#define setPolyGT3(p) (setlen(p, 9), setcode(p, 0x34))
#define setPolyGT4(p) (setlen(p, 12), setcode(p, 0x3C))
#define setLineF2(p) (setlen(p, 3), setcode(p, 0x40))
#define setLineF3(p) (setlen(p, 5), setcode(p, 0x48), (p)->pad = PSX_LINE_END)
#define setLineF4(p) (setlen(p, 6), setcode(p, 0x4C), (p)->pad = PSX_LINE_END)
#define setLineG2(p) (setlen(p, 4), setcode(p, 0x50))
#define setLineG3(p) (setlen(p, 7), setcode(p, 0x58), (p)->pad = PSX_LINE_END)
#define setLineG4(p) (setlen(p, 9), setcode(p, 0x5C), (p)->pad = PSX_LINE_END)
#define setSprt(p) (setlen(p, 4), setcode(p, 0x64))
#define setSprt8(p) (setlen(p, 3), setcode(p, 0x74))
#define setSprt16(p) (setlen(p, 3), setcode(p, 0x7C))
#define setTile(p) (setlen(p, 3), setcode(p, 0x60))
#define setTile1(p) (setlen(p, 2), setcode(p, 0x68))
#define setTile8(p) (setlen(p, 2), setcode(p, 0x70))
#define setTile16(p) (setlen(p, 2), setcode(p, 0x78))

/* the command byte's flags: ABE (bit 1) and TGE (bit 0, 1 = raw texture) */
#define setSemiTrans(p, abe) ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))
#define setShadeTex(p, tge) ((tge) ? setcode(p, getcode(p) | 0x01) : setcode(p, getcode(p) & ~0x01))

/* colours, positions, texture coordinates and sizes of the members above */
#define setRGB0(p, _r0, _g0, _b0) ((p)->r0 = (_r0), (p)->g0 = (_g0), (p)->b0 = (_b0))
#define setRGB1(p, _r1, _g1, _b1) ((p)->r1 = (_r1), (p)->g1 = (_g1), (p)->b1 = (_b1))
#define setRGB2(p, _r2, _g2, _b2) ((p)->r2 = (_r2), (p)->g2 = (_g2), (p)->b2 = (_b2))
#define setRGB3(p, _r3, _g3, _b3) ((p)->r3 = (_r3), (p)->g3 = (_g3), (p)->b3 = (_b3))
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setXY2(p, _x0, _y0, _x1, _y1) ((p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1))
#define setXY3(p, _x0, _y0, _x1, _y1, _x2, _y2) \
    ((p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), (p)->x2 = (_x2), (p)->y2 = (_y2))
#define setXY4(p, _x0, _y0, _x1, _y1, _x2, _y2, _x3, _y3)                                                          \
    ((p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), (p)->x2 = (_x2), (p)->y2 = (_y2),        \
     (p)->x3 = (_x3), (p)->y3 = (_y3))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))
#define setUV3(p, _u0, _v0, _u1, _v1, _u2, _v2) \
    ((p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), (p)->u2 = (_u2), (p)->v2 = (_v2))
#define setUV4(p, _u0, _v0, _u1, _v1, _u2, _v2, _u3, _v3)                                                          \
    ((p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), (p)->u2 = (_u2), (p)->v2 = (_v2),        \
     (p)->u3 = (_u3), (p)->v3 = (_v3))
/* an axis-aligned quad in vertex order upper left, upper right, lower left, lower right (the order the GPU's two
 * triangles want) */
#define setXYWH(p, _x0, _y0, _w, _h)                                                                               \
    ((p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x0) + (_w), (p)->y1 = (_y0), (p)->x2 = (_x0),                   \
     (p)->y2 = (_y0) + (_h), (p)->x3 = (_x0) + (_w), (p)->y3 = (_y0) + (_h))
#define setUVWH(p, _u0, _v0, _w, _h)                                                                               \
    ((p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u0) + (_w), (p)->v1 = (_v0), (p)->u2 = (_u0),                   \
     (p)->v2 = (_v0) + (_h), (p)->u3 = (_u0) + (_w), (p)->v3 = (_v0) + (_h))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setRECT(r, _x, _y, _w, _h) ((r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h))

/* The texture-page and CLUT attributes (psx-spx, "TPage Attribute", "Clut Attribute", "GP0(E1h)"): tp the colour depth
 * (0 = 4-bit, 1 = 8-bit, 2 = 15-bit), abr the semi-transparency mode, x and y the page's top-left in VRAM (x in steps of
 * 64 halfwords, y of 256 lines; y bit 9 is the 512-line half, E1h bit 11); the CLUT's x is in steps of 16 halfwords. */
#define getTPage(tp, abr, x, y)                                                                                    \
    ((((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3F))
#define setTPage(p, tp, abr, x, y) ((p)->tpage = getTPage(tp, abr, x, y))
#define setClut(p, x, y) ((p)->clut = getClut(x, y))

/* the same, as library calls, and the other calls that fill a primitive */
u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
u16 GetClut(s32 x, s32 y);
void SetSemiTrans(void *p, s32 abe);
void SetTile(TILE *p);
void SetDrawMove(DR_MOVE *p, RECT *rect, s32 x, s32 y);
void SetDrawArea(DR_AREA *p, RECT *r);
void AddPrim(void *ot, void *p);

#endif /* PSYQ_LIBGPU_H */
