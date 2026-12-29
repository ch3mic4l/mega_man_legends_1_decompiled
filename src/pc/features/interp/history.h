#ifndef PC_INTERP_HISTORY_H
#define PC_INTERP_HISTORY_H

#include "resolve.h"
#include "../precise/record.h"

enum { PC_HISTORY_POINTS = 32768, PC_HISTORY_MATRICES = 4096 };

typedef enum {
    PC_UNKNOWN_FORM, PC_SCALED_WORLD, PC_UNSCALED_WORLD, PC_SCREEN_RELATIVE, PC_ROUNDED_WORLD
} PcScaleForm;

/* The five inner points of a face A B C D (Tile_split_quad): the middles of its sides and its centre. */
enum { PC_INNER_AB = 1, PC_INNER_AC, PC_INNER_DB, PC_INNER_CENTRE, PC_INNER_DC, PC_INNER_REPEAT };

typedef struct {
    PcInterpTransform rt;
    PcScaleForm form;
    uint16_t h;
    int32_t offset[2];
    bool normal;
} PcProjection;

/* Where such a face must be: nearer than the player (veil_depth), or besides that nearer than the game's 0x181. */
enum { PC_VEIL_ANY = 1, PC_VEIL_NEAR };

typedef struct {
    PcVertex point;
    uintptr_t model, face;
    int32_t world[3];
    unsigned corner, line;
    unsigned char inner;    /* an inner point of a cut-up face: PC_INNER_AB ... in the order of projection; 0: none */
    bool wrapped, stored;
    unsigned char veil;     /* a corner of a face that is see-through in front of the player: PC_VEIL_ANY or _NEAR; 0: never */
} PcSample;

typedef struct {
    PcInterpPass pass;
    PcInterpCamera camera;
    unsigned views, count, matrices, lost, store_misses;
    bool mixed_lenses;
    int32_t veil_depth;     /* the player's (scratchpad 0x1C0), 0: no face asked */
    PcProjection matrix[PC_HISTORY_MATRICES];
    PcSample sample[PC_HISTORY_POINTS];
} PcHistory;

/* At frame top finish the pass, inspect both, then begin the next one.
 * Old pointers expire on begin. No active history until explicitly enabled. */
bool pc_history_enable(bool on);
/* Observe a new projection while its draw key is still in scope. */
typedef void (*PcProjectionObserver)(size_t index);
void pc_history_observe(PcProjectionObserver observer);
void pc_history_begin(void);
const PcHistory *pc_history_finish(PcInterpPass pass);
const PcHistory *pc_history_old(void);
void pc_history_project(PcVertex *v, const uint32_t ctrl[32], bool normal);
void pc_history_store(const PcVertex *v, bool success);

typedef enum {
    PC_HISTORY_OK, PC_HISTORY_MISSING, PC_HISTORY_VIEWS, PC_HISTORY_FORMAT,
    PC_HISTORY_WRAP, PC_HISTORY_FORM, PC_HISTORY_SCALE, PC_HISTORY_INTRINSICS, PC_HISTORY_LOST
} PcHistoryReason;

typedef struct {
    PcInterpMotion motion;
    PcHistoryReason reason;
} PcHistoryResult;

/* Specify the form from draw provenance if it is known to the caller.
 * old_index == SIZE_MAX uses the prior pass's uniform projection settings. */
PcHistoryResult pc_history_resolve(size_t index, size_t old_index, PcScaleForm form);
/* A world point that went by STEP (world units) with the object it is on: PC_SCALED_WORLD, the prior pass's uniform settings. */
PcHistoryResult pc_history_carried(size_t index, const int step[3]);
/* The other way round: a world point of the prior pass, seen by the newest camera (`from`), and where it was drawn (`to`). */
PcHistoryResult pc_history_ahead(size_t old_index);
uint16_t pc_history_newest_h(void);
#endif
