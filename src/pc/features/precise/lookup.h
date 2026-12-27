#ifndef PC_PRECISE_LOOKUP_H
#define PC_PRECISE_LOOKUP_H

#include "common.h"
#include "record.h"

#include <stdint.h>
#include <stdio.h>

/* The lookup of the 2.0 renderer's exact corners (docs/design-2.0/precise-lookup.md; renderer-plan.md, row P2). Not game-facing:
 * nothing here writes the game's RAM, a GP0 word or a pixel.
 *
 * P1 (record.h) keeps the exact place of a projected corner under the address the game stored the rounded one at. The sink switch
 * (src/pc/gpu/gpu_select.h, gpu_select_watch_polygons) hands every polygon that reaches a renderer to this file together with the
 * ORIGINAL host address its first word was read from in the ordering table's packet. Each corner is then asked for with
 * pc_precise_lookup(address of the corner's word, the word). The answer per polygon: which corners have an exact place, the
 * polygon's class, and for each exact corner an id into the side table below. How a polygon with only some exact corners is drawn is
 * the drawing task's choice (plan row P3); nothing is decided here.
 *
 * Off (the default): no function of this file is called by anything, P1's record is off, and the ordering-table walker's sink is the
 * software GPU's own, as before this file existed.
 *
 * THE SIDE TABLE. A copy of every exact corner's record (PcVertex), found by id, never by address: an id names one answer of one
 * lookup, so it cannot give another primitive's corner or a later frame's. Made only while the lookup is on (one allocation at
 * pc_precise_lookup_enable(1), PC_PRECISE_TABLE_VERTICES records; nothing is allocated after that).
 *
 * HOW LONG AN ID ANSWERS: TWO CLOCKS. They are different clocks, and neither is read off the other:
 *   the recorder's  one EPOCH per clear of P1's record (record.h, pc_precise_clears: a new pass of the game's frame loop, a GTE
 *                   reset, pc_precise_clear). Every clear is an epoch, also several with no polygon looked up between them:
 *                   pc_precise_polygon and pc_precise_vertex both bring the count up to date before they answer.
 *   the display's   the kept frame lists (src/pc/gpu/vk/framelist.h): a list is kept from its beginning until the second
 *                   GP1(05h) flip after it (the current list, then the previous one), or until the lists are dropped or begun
 *                   again. The game may run any number of passes, so any number of epochs, between two flips.
 * A record is OWNED by the frame list whose entry holds its id: the list in hand when the polygon came, if that list kept an entry
 * for it (the sink switch puts the ids into FrameListEntry.record). A polygon no list kept an entry for (no list is kept: the
 * original renderer, the frame-list option off; or the list was over its ceiling) has records nobody owns.
 *   An id answers while (a) its record is one of the last PC_PRECISE_EPOCHS epochs' (the epoch in hand and the two before it),
 *   OR (b) the list that owns it is still kept, however many epochs have passed.
 * So every id found in a kept list answers; an id nobody owns ends with its third epoch; an id whose list was flipped out or
 * dropped ends at that moment if its epochs are over, else with them. After that it is refused for good (NULL: draw the
 * whole-pixel corner), and no id ever answers with another record.
 *
 * BOUNDED. The table is a ring: room comes free only from the oldest end, so a record that no longer answers can stay stored (and
 * refused) behind an older one that still does. When the ring is full, or the allocation failed, a corner gets no id, is a
 * whole-pixel corner for every reader, and is counted (PcPreciseStats: overflow, no_table); nothing given before is touched. A
 * display frame of very many passes therefore cannot grow the table: it fills it, and the rest is counted. Ids are never reused
 * while the record they named can still be asked for. */

#define PC_PRECISE_EPOCHS 3u    /* an unowned record answers in the epoch it was copied in and in the two after it */

#define PC_PRECISE_TABLE_VERTICES (1u << 17)

enum {
    PC_PRECISE_ALL = 0,         /* every corner has an exact place */
    PC_PRECISE_SOME,            /* at least one has, at least one has not */
    PC_PRECISE_NONE,            /* the packet's address is known and no corner has one */
    PC_PRECISE_NO_ADDRESS,      /* the command did not come through an ordering table (a GP0 word written straight by a library
                                 * call, a test card): there is no address to ask with, so no corner can have one */
    PC_PRECISE_CLASSES
};

typedef struct {
    u8 corners;         /* 3 or 4 */
    u8 cls;             /* PC_PRECISE_ALL ... */
    u8 exact;           /* bit i: corner i has an exact place (and id[i] is not 0) */
    u32 id[4];          /* the side table's id of corner i's record; 0: a whole-pixel corner */
} PcPrecisePrim;

/* On: P1's record is switched on (pc_precise_enable), the side table is made and the sink switch hands its polygons here. Off:
 * all three undone, the table freed, every id refused from then on. Returns 0, or -1 when the table could not be allocated: the
 * lookup is on all the same and counts, every corner whole-pixel (no_table). The counters are kept across both. */
int pc_precise_lookup_enable(int on);

/* The same for a feature: on while anyone wants it. The first user switches it on and the last one off; between those two a
 * user that comes or goes changes nothing for the others. The game itself calls nothing else: pc_precise_lookup_enable is the
 * tests' switch, its 0 is for everyone. 0, or -1 when this call switched it on without memory for the table. */
typedef enum { PC_PRECISE_DEVELOPER, PC_PRECISE_STEADY, PC_PRECISE_BETWEEN, PC_PRECISE_LAYERS } PcPreciseUser;
int pc_precise_lookup_use(PcPreciseUser user, int on);
int pc_precise_lookup_on(void);

/* One polygon (GP0 20h..3Fh) of `count` words at `words`; `source` is where words[0] was read from in the packet (the corner
 * words are asked for at source + their index), or NULL: no address. Fills `out`, counts. Not on: `out` is the whole-pixel answer
 * and nothing is counted. The ids' owner is the current frame list when its newest entry (framelist_last) is a drawing entry
 * read from this same `source`, which is how the sink switch calls it; otherwise nobody owns them. The lists are asked only
 * while the frame-list option is on (gpu_select_framelist_on): off, no function of framelist.c is called from here either. */
void pc_precise_polygon(const u32 *source, const u32 *words, u32 count, PcPrecisePrim *out);

/* The record behind an id of PcPrecisePrim, a copy made when the corner was looked up: valid until the next call of this file.
 * NULL for 0, for an id that no longer answers (HOW LONG AN ID ANSWERS above; counted: expired), and while the lookup is off. */
const PcVertex *pc_precise_vertex(u32 id);

/* Once at the top of every pass of the game's frame loop (pc_game: before the pass's ordering table is walked): the stage the
 * counts of this pass go to, and the trace's line. Does nothing while the lookup and the trace are both off. */
void pc_precise_pass(int stage);

#define PC_PRECISE_STAGES 64    /* stage numbers 0..63 are counted apart; anything else under PC_PRECISE_STAGES */

typedef struct {
    uint64_t calls;                                              /* calls of pc_precise_polygon while on */
    uint64_t polygons[PC_PRECISE_STAGES + 1][32][PC_PRECISE_CLASSES];    /* per stage, GP0 code - 20h, class */
    uint64_t corners[PC_PRECISE_STAGES + 1];                     /* corners of every polygon counted above */
    uint64_t exact[PC_PRECISE_STAGES + 1];                       /* of those: with an exact place */
    uint64_t whole[PC_PRECISE_STAGES + 1][8];                    /* of those: whole-pixel, by the code's group ((code >> 2) & 7: 20h, 24h, ... 3Ch) */
    uint64_t pattern[32][16];                                    /* class SOME only: per code, by the bit set `exact` */
    uint64_t ids;                    /* records copied into the table */
    uint64_t overflow;               /* corners P1 had a record for that got no id: the table was full */
    uint64_t no_table;               /* the same: the table could not be allocated */
    uint64_t expired;                /* pc_precise_vertex asked for an id that no longer answers */
    u32 frames;                 /* epochs begun: the clears of P1's record seen while the lookup was on */
    u32 largest_frame;          /* the most records copied in one epoch */
    u32 largest_kept;           /* the most records stored at once (answering or not yet released) */
    u32 capacity;               /* records the table has room for (0: none) */
} PcPreciseStats;

const PcPreciseStats *pc_precise_lookup_stats(void);

/* The counts, as text: per stage with polygons one line (polygons by class, corners, the exact share in permille, whole-pixel
 * corners by group), below it one line per GP0 code, then the corner patterns of class SOME per code, the table's line, and the
 * trace's totals when the trace is on. A line begins `precise: `. When no polygon was looked up at all the report says so in a
 * line of its own (`precise: no polygon reached a renderer`): a run of pc_game without a picture (no window, no dump) has no GPU. */
void pc_precise_lookup_report(FILE *out);

/* The trace (developers; the twin test of the lookup, tools/pc/precise_check.py): from here on every word that reaches the
 * software GPU's ports (which get every call in every renderer mode: gpu_select.h) goes into one running hash, through the
 * software GPU's observer slot (gpu_soft_set_observer: the framebuffer census uses the same slot, so not both at once), and
 * pc_precise_pass prints `precise: pass N stage S events E words W hash H` on stderr, every `ram_every`-th pass with ` ram R` (a
 * hash of the whole game RAM and the scratchpad). 0: the trace is off. Independent of the lookup: a run with the lookup off and
 * one with it on print the same lines when the lookup changes nothing. */
void pc_precise_trace(u32 ram_every);

/* Tests only: the next pc_precise_lookup_enable(1) makes a table of `capacity` records (a power of two; 0: the allocation
 * fails). */
void pc_precise_lookup_capacity(u32 capacity);

#endif /* PC_PRECISE_LOOKUP_H */
