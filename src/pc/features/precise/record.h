#ifndef PC_PRECISE_RECORD_H
#define PC_PRECISE_RECORD_H

#include <stdint.h>

/* One projection, before screen rounding. view[2] is signed depth.
 * transform holds the five packed RT words followed by TRX, TRY, TRZ. */
typedef struct {
    double x, y, view[3];
    uint32_t transform[8];
    uint32_t screen;
    int16_t input[3];
    uint16_t h;         /* the projection plane's distance (control register H) the corner was projected with; 0: not known. In
                         * the two bytes that were padding: the size and every other field's place are as before. */
    uint32_t number, projection; /* one-based within one history pass, zero on overflow or without a history sample */
} PcVertex;

void pc_precise_enable(int on);
void pc_precise_clear(void);
void pc_precise_begin_history(void);
/* Optional observer for the two corners constructed by splice or reflection.
 * The parent index supplies the lens. The observer assigns a distinct id. */
extern void (*pc_precise_derived)(PcVertex *v, unsigned parent);
/* Copy out only on a current address AND packed-word match. */
int pc_precise_lookup(const void *address, uint32_t screen, PcVertex *out);

extern int pc_precise_enabled;
/* Counts the clears: every pc_precise_clear, the lazy one of a new pass included. A reader that keeps copies of records
 * (lookup.h's side table) begins a new frame of its own when this has moved. */
extern unsigned pc_precise_clears;
extern int pc_precise_incomplete; /* a projection store ran out of memory in this epoch */
void pc_hook_precise_project(const int64_t view[3], int64_t scale, int32_t ir1, int32_t ir2,
                             const uint32_t ctrl[32], uint32_t screen, const int64_t input[3], int normal);
void pc_hook_precise_write(unsigned reg);
void pc_hook_precise_store(unsigned reg, const void *address, uint32_t word);
#endif
