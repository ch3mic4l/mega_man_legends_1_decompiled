#ifndef PC_GPU_VK_FRAMELIST_H
#define PC_GPU_VK_FRAMELIST_H

#include "common.h"

/* The kept frame lists of the 2.0 renderer (docs/design-2.0/renderer-plan.md, row V10 and item 4 of "What R1 must keep open"): what
 * was drawn in the current game frame and in the one before it, entry by entry in draw order, each with the whole drawing state it
 * was drawn under, so that a frame can be drawn again after its flip (the in-between picture of 60 FPS, the flicker fix). Plain C,
 * no Vulkan type, in every build; nothing here draws. Not game-facing: the game, its ordering tables and ps1ram never see it.
 *
 * WHO FEEDS IT. The sink switch (src/pc/gpu/gpu_select.c), from the one decoder the Vulkan renderer's input passes, and only
 * while the frame-list option is on and the renderer is not the original one. With the option off no function of this file is
 * called (framelist_stats: `calls` stays 0) and its arrays are never written. The pixels a listener writes (gpu_select_write_rect:
 * the button pictures) are kept too, as an upload under no mask bit, at the place where the renderer got them.
 *
 * WHAT A FRAME IS. A frame begins right after a GP1(05h) word (the display start: the game's PutDispEnv, the flip) and ends
 * with the next one. Its list holds everything that changed VRAM in between, so:
 *
 *     replaying list N onto the VRAM as it was when frame N began gives the VRAM as it was when frame N ended.
 *
 * The picture follows from the VRAM (the display rectangle of the flip that ends the frame shows what this list drew). A list
 * that began somewhere else (the option or the renderer was switched on in the middle of a frame) is FRAMELIST_PARTIAL: the same
 * equality holds from the point where it began, but it is not a whole game frame. Nothing but a flip ends a frame: a vblank
 * without a flip leaves the lists alone; two flips with nothing between them make an empty list (replaying it changes nothing,
 * which is what happened); passes the game draws without a flip between them are one frame.
 *
 * THE CEILING. Each list has room for FRAMELIST_MAX_ENTRIES entries and FRAMELIST_MAX_WORDS words (command words and upload
 * data). A frame that needs more is marked not replayable: its entries so far stay readable, `need_entries` and `need_words` go
 * on counting what it asked for, nothing is cut silently and framelist_replay refuses it. Nothing is allocated, ever.
 * Measured (MJS 261222-055225-b2ec91, the three replay groups of tools/pc/vk_shadow.py, 16,961 lists a mode): the largest list asked for
 * 1,649 entries and 977,743 words, 13,794 of them command words: a load's uploads are what fills a list. The ceiling is about
 * ten times those entries and twice those words. */

#define FRAMELIST_MAX_ENTRIES 16384u
#define FRAMELIST_MAX_WORDS (1u << 21)

enum {
    FRAMELIST_DRAW = 1,     /* a polygon, a rectangle, a line or a polyline (GP0 20h..7Fh): its words */
    FRAMELIST_FILL,         /* GP0(02h): its three words */
    FRAMELIST_COPY,         /* GP0(80h..9Fh), VRAM to VRAM: its four words */
    FRAMELIST_UPLOAD,       /* GP0(A0h..BFh) data: `pixels` pixels of the rectangle from pixel `first` on (row order), as data words */
    FRAMELIST_READ          /* GP0(C0h..DFh): its three words; it changes no pixel and is not replayed, but it tells where the
                             * game read between two primitives */
};

typedef struct {
    u8 kind;            /* FRAMELIST_DRAW ... */
    u8 code;            /* the GP0 command byte (an upload's: A0h) */
    u16 vertices;       /* FRAMELIST_DRAW: 3 or 4 (polygon), 1 (rectangle), 2 (line), 0 (polyline: count them from the words) */
    u32 at;             /* its first word in the list's word pool (framelist_words) */
    u32 count;          /* its words */
    u32 env[6];         /* the drawing state it met, as the six GP0(E1h..E6h) words (command byte included): draw mode (page, blend,
                         * depth, dither), texture window, drawing area's two corners, offset, mask settings. A textured polygon
                         * then draws under its own page and blend mode (framelist_state gives the state in force). */
    const u32 *source;  /* where its first word was read from when it came through an ordering table: inside the arena, behind
                         * the packet's tag (a packet may hold several commands). Word i of the entry was read from source + i,
                         * the address R2's vertex records are keyed by. NULL: a libgpu call sent it (PutDrawEnv's clear,
                         * LoadImage...). The words there belong to the game and change with the next frame: the entry's own
                         * copy (framelist_words) is what a list is drawn from. */
    u32 record[4];      /* room for R2's record id per vertex (plan row P2 fills it through framelist_last); 0: none */
    int exact;          /* direct dispatch supplied precise corners */
    int unseen;         /* fast scene skip at dispatch, which can change before the flip */
    u32 x, y, w, h;     /* FRAMELIST_UPLOAD: the rectangle (it wraps at the VRAM edges) */
    u32 first, pixels;  /* FRAMELIST_UPLOAD: the pixels this entry holds; `first` is even */
} FrameListEntry;

enum {
    FRAMELIST_NONE = 0,     /* nothing kept: the option is off, the original renderer draws, or no frame has passed yet */
    FRAMELIST_WHOLE,        /* from a flip (to the next flip, for the previous list) */
    FRAMELIST_PARTIAL       /* began where the keeping began, not at a flip */
};

typedef struct {
    u32 state;              /* FRAMELIST_NONE ... */
    u32 replayable;         /* 0: over the ceiling (or FRAMELIST_NONE) */
    u32 number;             /* counts the lists begun since the program started */
    u32 flip;               /* the GP1(05h) word that began it (FRAMELIST_WHOLE) */
    u32 entries, words;     /* kept */
    u32 need_entries, need_words;   /* what the frame asked for; larger than the two above when it is not replayable */
} FrameListInfo;

/* an entry's drawing state in force, decoded */
typedef struct {
    s32 area_x1, area_y1, area_x2, area_y2;     /* the drawing area, inclusive */
    s32 offset_x, offset_y;
    u32 window;                 /* the texture window's 20 bits (0: none) */
    u32 mask_set, mask_check;
    u32 dither;
    u32 page_x, page_y;         /* the texture page's corner in VRAM */
    u32 depth;                  /* 0: 4 bits, 1: 8 bits, 2 or 3: 15 bits */
    u32 blend;                  /* the semi-transparency mode 0..3 (used when the command's bit 25 is set) */
    u32 flip_x, flip_y;         /* textured rectangles */
} FrameListState;

/* ---- keeping (the sink switch's calls) ------------------------------------------------------------------------------------ */

/* Both lists become FRAMELIST_NONE and nothing is kept until framelist_begin. */
void framelist_drop(void);

/* Keeping begins here, in the middle of whatever the game is doing: the previous list is FRAMELIST_NONE, the current one an
 * empty FRAMELIST_PARTIAL. Also the call for a change the lists cannot hold (another renderer's pixels, a cleared VRAM). */
void framelist_begin(void);

/* A GP1(05h) word: the current list becomes the previous one, the list before it is gone, the current one is an empty
 * FRAMELIST_WHOLE. Nothing happens while nothing is kept. */
void framelist_flip(u32 gp1_word);

/* One whole GP0 command (`n` words) met under the drawing state `env` (six words, gpu_soft_env's). Kept when it is a drawing
 * command, a fill, a copy or a read; anything else (the environment words, no-ops, an upload's command word) is state or
 * nothing and makes no entry. `source` as in FrameListEntry. */
void framelist_command(const u32 *env, const u32 *words, u32 n, const u32 *source);

/* `n` data words of the upload into the w x h rectangle at (x, y), the first of them holding pixel `first` (even) of the
 * rectangle; `env` as above (its mask settings decide what the pixels do). Words that follow the last entry's pixels of the
 * same upload extend that entry; anything else begins a new entry, so an upload cut by a flip, by a cancel or by the start of
 * the keeping is kept as the pixels that arrived. */
void framelist_upload(const u32 *env, u32 x, u32 y, u32 w, u32 h, u32 first, const u32 *words, u32 n);

/* The entry just added to the current list (to fill `record`), or NULL when the last call kept nothing. */
FrameListEntry *framelist_last(void);

/* ---- reading -------------------------------------------------------------------------------------------------------------- */

/* `which`: 0 the current list (still growing), 1 the previous one (complete, unchanged until the next flip). The pointer names
 * the storage, not the role: after a flip, a begin or a drop ask again (the storage that held the current list holds the previous). */
const FrameListInfo *framelist_info(u32 which);

/* entry `i` (< info->entries) and its words; NULL outside */
const FrameListEntry *framelist_entry(u32 which, u32 i);
const u32 *framelist_words(u32 which, const FrameListEntry *e);

/* Zero sent at replay start. Return the words to send before this entry
 * and advance sent to the state after the entry, including polygon tpage. */
u32 framelist_env_delta(u32 sent[6], const FrameListEntry *e, const u32 *words, u32 out[6]);

void framelist_state(const FrameListEntry *e, const u32 *words, FrameListState *out);

/* Draws a list again: every entry but the reads, in order, as GP0 calls that carry their own state. Before an entry the
 * GP0(E1h..E6h) words that differ from what the receiver was last sent (all six before the first); then the command; an upload as
 * its command word and its data (one that is not the whole rectangle as one upload per row piece, which writes the same pixels
 * under the same mask settings). Each call of `gp0` holds whole commands, or the data of the upload whose command the call
 * before held. The receiver must have no transfer pending. `draw` (may be NULL) is asked before each entry: 0 skips it.
 * Returns the entries sent, or -1 when the list is FRAMELIST_NONE or not replayable (nothing is sent then). */
/* entry is NULL for generated environment commands and upload fragments. */
typedef void (*FrameListGp0)(void *user, const u32 *words, u32 count, const FrameListEntry *entry);
typedef int (*FrameListFilter)(void *user, const FrameListEntry *e, const u32 *words);
int framelist_replay(u32 which, FrameListGp0 gp0, FrameListFilter draw, void *user);

typedef struct {
    u32 calls;              /* calls of the keeping functions above since the program started */
    u32 lists;              /* lists begun */
    u32 whole, partial;     /* lists ended by a flip, by kind */
    u32 not_replayable;     /* of those: over the ceiling */
    u32 max_entries;        /* the largest need_entries and need_words of any list (ended or current) */
    u32 max_words;
    u32 max_draw_words;     /* the largest sum of the words that were not upload data */
} FrameListStats;

void framelist_stats(FrameListStats *out);

#endif /* PC_GPU_VK_FRAMELIST_H */
