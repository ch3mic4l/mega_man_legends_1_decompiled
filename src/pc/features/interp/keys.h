#ifndef PC_INTERP_KEYS_H
#define PC_INTERP_KEYS_H

#include "resolve.h"

typedef enum {
    PC_KEY_PLAYER = 1, PC_KEY_AIR, PC_KEY_JOINT, PC_KEY_PLACED, PC_KEY_UNFLAGGED,
    /* N9: one key per drawn element. */
    PC_KEY_BILLBOARD, PC_KEY_STAGE, PC_KEY_SPRITE, PC_KEY_LINE, PC_KEY_SQUARE, PC_KEY_SHADOW,
    PC_KEY_SITES
} PcInterpSite;

typedef struct {
    const void *object;
    uint64_t generation;
    unsigned site, kind, part, model, mesh, draw;
    /* N9 queue elements with a declared part: the place in the game's code
     * that queued it (the number keys.c gave its PC_HOOK(key_part) line, from
     * 1). 0 for every other key. */
    unsigned where;
} PcInterpKey;

typedef struct {
    uint64_t draws, keyed, unknown_owner, unsupported, full, no_previous;
} PcInterpKeyCounts;

/* N9 elements are counted apart from the N8 parts above. An element without
 * a sure owner gets no key and one of these reasons, never a stranger's key:
 * NO_STEP_OWNER  queued while no pool walk was stepping an actor;
 * NO_RECORD      no allocation record of this pass fits the queue entry (an
 *                entry left from an earlier pass or a rewritten shadow);
 * UNKNOWN_OWNER  the owner has no allocation generation;
 * FULL           the pass store is full;
 * NO_IDENTITY    the place that queued it does not say which of its owner's
 *                elements it is (no PC_HOOK(key_part) line before the call);
 * AMBIGUOUS      another element of the pass has the same identity, or its
 *                place (its record, for a record's shadow) has queued one
 *                identity twice in a pass before;
 * KIND_WITHHELD  the kind's switch in the table of keys.c is off.
 * A wrong pair is worse than no pair: an element is never told from its
 * neighbour by how many came before it. */
typedef enum {
    PC_ELEMENT_KEYED, PC_ELEMENT_NO_STEP_OWNER, PC_ELEMENT_NO_RECORD,
    PC_ELEMENT_UNKNOWN_OWNER, PC_ELEMENT_FULL, PC_ELEMENT_NO_IDENTITY,
    PC_ELEMENT_AMBIGUOUS, PC_ELEMENT_KIND_WITHHELD, PC_ELEMENT_REASONS
} PcInterpElementReason;

typedef struct {
    uint64_t drawn, joined, fresh, without[PC_ELEMENT_REASONS];
} PcInterpElementCounts;

/* Counts of one N9 site: drawn = handed to the drawer (before its own culls),
 * joined = its key was in the pass before, fresh = keyed and new. */
PcInterpElementCounts pc_interp_element_counts(unsigned site);
const char *pc_interp_element_reason(unsigned reason);
/* The kind's switch: may elements of this N9 site carry keys, and why not. */
bool pc_interp_element_kind(unsigned site, const char **why);
/* How many places of the game are remembered as queuing one identity twice. */
unsigned pc_interp_element_many(void);
/* The file name and line of a key's place (key.where); NULL for 0 or an unknown number. */
const char *pc_interp_element_place(unsigned where, unsigned *line);

/* What a hit returns for an N9 site (world units, as the game stored them):
 *   site       origin                transform.tr          transform.r
 *   BILLBOARD  the record's centre   the view centre       zero
 *   STAGE      the record's point    as PLACED             as PLACED
 *   SPRITE     the centre            radius, 0, 0          zero
 *   SQUARE     the centre            radius, 0, 0          zero
 *   LINE       the first end         the second end        zero
 *   SHADOW     x, ground height, z   radius bits, packed angle and spread, drop height
 * What tells an element from its owner's other elements (never its count):
 *   SPRITE, LINE, SQUARE, a shadow at a position: key.where, the place of
 *       the game's code that queued it, and key.part, the part number that
 *       place gave (PC_HOOK(key_part, n)); no key without that line;
 *   a shadow of a record (Shadow_queue_actor): key.object is that record;
 *   STAGE: key.part is the handler's number; BILLBOARD: key.model, its picture.
 * Two elements of one pass with the same identity both go without a key. */

/* What draws now, told to one listener (steps.c) with the reason it has no key: `why` is a PcInterpElementReason, or PC_ELEMENT_REASONS
 * for the mesh parts nobody identifies. `rec` is the drawer's own record; for a queue element `index` is its entry, and `queued`
 * was called when the game wrote that entry. NULL: nobody. */
typedef struct {
    void (*step)(const void *actor, uint64_t generation);
    void (*queued)(bool shadow, unsigned index, const void *owner, uint64_t generation);
    void (*draw)(unsigned site, unsigned index, const void *owner, uint64_t generation, unsigned why, const void *rec);
    void (*end)(void);
} PcInterpKeyListener;
void pc_interp_key_listen(const PcInterpKeyListener *listener);

/* Enable before boot. Late installation deliberately misses unknown owners
 * until their next allocation. Call cut for a discontinuity detected by N1. */
void pc_interp_keys_enable(bool enable);
/* Call before boot: from here on the owners of the records are followed also while the keys are
 * off, and pc_interp_keys_enable at any later pass knows them all. */
void pc_interp_owners_keep(void);
void pc_keys_cut(void);
PcInterpKeyCounts pc_interp_key_counts(void);
/* Copy the key at transform load. NULL outside the mesh or on a miss.
 * Previous values live until the next frame boundary or cut. */
const PcInterpKey *pc_interp_key_current(void);
/* At pass end an earlier key may have been invalidated by a second draw. */
bool pc_interp_key_kept(const PcInterpKey *key);
const PcInterpTransform *pc_interp_key_previous(const PcInterpKey *key, PcInterpPoint *origin);
const PcInterpPoint *pc_interp_key_origin(void);

#endif
