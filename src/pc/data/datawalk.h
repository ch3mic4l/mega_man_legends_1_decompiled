#ifndef PC_DATA_DATAWALK_H
#define PC_DATA_DATAWALK_H

#include "chunk.h"

#include <stddef.h>

/* The C walks over an archive's chunks in ps1ram (docs/pc-data-model.md, "Data model", "The C walk"): the reproduction of
 * tools/pc/datawalk.py for the IDX, EBD, HED, HD2, STG, MDT and PBD walks. A walk follows every typed pointer with
 * PS1_P over the records of include/stagedata.h (C1), collects nodes, and reports what datawalk.py reports: node counts
 * per type, the number of distinct node addresses, the checksum (FNV-1a 32 over the sorted distinct RAM offsets as
 * little-endian u32), and the findings, as the same text. It certifies the reproduction contract (the same structure was
 * read), not pointer status. The chunks must have been loaded by pc_data_load_* into ps1ram. */

typedef enum {              /* in the order of the node names' sort: the walk line lists them like this */
    PC_NODE_EBD_LEAF,
    PC_NODE_EBD_MIXED,
    PC_NODE_EBD_PTRTAB,
    PC_NODE_EBD_REC,
    PC_NODE_HD2_REC,
    PC_NODE_HED_REC,
    PC_NODE_IDX_REC,
    PC_NODE_MDT_HDR,
    PC_NODE_MDT_RUN,
    PC_NODE_PBD_HDR,
    PC_NODE_PBD_LEAF,
    PC_NODE_PBD_MIXED,
    PC_NODE_PBD_PTRTAB,
    PC_NODE_STG_NODE,
    PC_NODE_STG_RECARR,
    PC_NODE_STG_SUBLIST,
    PC_NODE_TYPES
} PcNodeType;

const char *pc_node_type_name(PcNodeType t);       /* "ebd-leaf", ... */

/* The walks, in the order of datawalk.py's WALKS. */
typedef enum {
    PC_WALK_IDX,
    PC_WALK_EBD,
    PC_WALK_HED,
    PC_WALK_HD2,
    PC_WALK_STG,
    PC_WALK_MDT,
    PC_WALK_PBD,
    PC_WALKS
} PcWalkKind;

const char *pc_walk_name(PcWalkKind w);            /* "idx", ... */
int pc_walk_parse(const char *name, PcWalkKind *out);   /* 0, or -1 for an unknown name */
PcDataKind pc_walk_data_kind(PcWalkKind w);        /* the chunk kind the walk runs over */

/* Findings, as ordered distinct strings (datawalk.py's `dict.fromkeys(findings)`). */
typedef struct {
    char **text;
    size_t n;
    size_t cap;
} PcFindings;

/* Appends `text` unless an equal one is there. 1 if it was new. */
int pc_findings_add(PcFindings *f, const char *text);
void pc_findings_free(PcFindings *f);

typedef struct {
    u32 counts[PC_NODE_TYPES];      /* distinct node addresses per type */
    u32 nodes;                      /* distinct addresses over all types */
    u32 checksum;                   /* fnv1a32 of the sorted distinct RAM offsets, as little-endian u32 */
} PcWalkResult;

typedef struct PcWalker PcWalker;

/* A walker for one loaded archive (it caches the STG decode, which the IDX and HED walks ask for per record). */
void pc_walk_test_skew_reached(s32 n);   /* test hook: every reached EBD/PBD node from the Nth on is read 4 bytes off (-1: off) */
PcWalker *pc_walker_new(const PcDataArchive *archive);
void pc_walker_free(PcWalker *w);

/* Walks one chunk (its kind is the walk) and appends the walk's findings to `findings` (in datawalk.py's order, the
 * STG chunk's own findings included for the IDX and HED/HD2 walks). 0, or -1 if the chunk's kind has no walk. */
int pc_walk_chunk(PcWalker *w, const PcDataChunk *chunk, PcFindings *findings, PcWalkResult *result);

/* `<archive> <KIND>@<load address> <type>=<n> ... nodes=N fnv1a32=0x........` (datawalk.py's walk line). */
void pc_walk_format(const PcDataArchive *archive, const PcDataChunk *chunk, const PcWalkResult *r, char *buf, size_t size);

/* The totals of a run (datawalk.py's last line): walks, nodes over all walks, and the FNV-1a of the per-walk checksums as
 * little-endian u32 in output order (`all-fnv1a32`). */
typedef struct {
    unsigned long walks;
    unsigned long nodes;
    u32 all_fnv1a32;
} PcWalkTotals;

void pc_walk_totals_init(PcWalkTotals *t);
void pc_walk_totals_add(PcWalkTotals *t, const PcWalkResult *r);

/* 32-bit FNV-1a (basis 0x811C9DC5, prime 0x01000193): `h` is the running value, PC_FNV_BASIS to start. */
#define PC_FNV_BASIS 0x811C9DC5u
u32 pc_fnv1a32(const void *data, size_t len, u32 h);

/* The checksum of a set of node addresses (duplicates welcome): sorted distinct (address & RAM mask), as LE u32. */
u32 pc_walk_checksum(const u32 *addresses, size_t n);

#endif /* PC_DATA_DATAWALK_H */
