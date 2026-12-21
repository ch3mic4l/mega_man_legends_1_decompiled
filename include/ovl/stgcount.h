#ifndef OVL_STGCOUNT_H
#define OVL_STGCOUNT_H

#include "ps1ptr.h"

/* An 8-byte entry (PS1-layout) of the stages' per-type count tables (st05 St05_route_group_counts, st06 St06_route_group_counts, st08 St08_route_group_counts): the number of
 * live slots of a type as a halfword, then six bytes the users never read. The tables are indexed by the record's byte f03. */
typedef struct {
    s16 count;
    s16 pad[3];
} StgCountEnt;
PS1_LAYOUT(StgCountEnt, 8);

#endif /* OVL_STGCOUNT_H */
