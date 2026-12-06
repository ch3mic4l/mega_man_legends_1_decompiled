#ifndef STAGEDATA_H
#define STAGEDATA_H

#include "common.h"
#include "ps1ptr.h"

/* The records of a stage archive's data chunks, as the disc stores them (docs/formats/idx.md, hed.md, stg.md, mdt.md,
 * ebd.md). A field that holds an address is a `u32` on both platforms (C1) and is followed with PS1_P(T, v); the
 * structs are the layout contract (C3), their sizes are checked here. Offsets are from the start of the record.
 * PS1 code uses the record types where it reads these chunks at their fixed addresses (include/memmap.h; IdxRecord: main and st1a; HedRecord: main). */

/* IDX (load address 0x8015C000): an array of these; record 0 is null. Chunk size / 12 records. */
typedef struct {
    u16 a;          /* +0x0 not decoded */
    u16 b;          /* +0x2 not decoded */
    u16 c;          /* +0x4 not decoded */
    u16 d;          /* +0x6 read by the consumer */
    u32 node;       /* +0x8 address of an StgNode, or 0 */
} IdxRecord;
PS1_LAYOUT(IdxRecord, 12);

/* HED and HD2 (0x8013A000, 0x80139F00; STAGE_HED and STAGE_HD2 of include/memmap.h): records up to a {0, 0} terminator. Main's
 * Tile_draw_by_depth and Map_draw_queued_tiles read the node of the HD2 record (tile >> 2) & 0x1F. */
typedef struct {
    u32 key;        /* +0x0 equals the key of the node it names */
    u32 node;       /* +0x4 address of an StgNode (never node 0) */
} HedRecord;
PS1_LAYOUT(HedRecord, 8);

/* STG (0x80194000): N nodes from the load address; N = (lowest sub[] of node 0 - load address) / 0x30. */
#define STG_NODE_SIZE 0x30
typedef struct {
    u32 key;        /* +0x00 node 0: 0xFFFFFFFF */
    u32 pA;         /* +0x04 address of a record array in the chunk, or 0 */
    u32 pB;         /* +0x08 the same */
    u32 d0;         /* +0x0C data words, not decoded */
    u32 d1;         /* +0x10 */
    u32 d2;         /* +0x14 */
    u32 sub[6];     /* +0x18 addresses of sublists in the chunk, or 0 */
} StgNode;
PS1_LAYOUT(StgNode, STG_NODE_SIZE);

/* A sublist starts with this word: type = bits 0-7 (the number of header words that follow), n = bits 8-12 (the
 * number of pairs after them); then 8 * n bytes of pairs of packed pointers (tag in the top byte, address in the low
 * 24 bits). Its size is 4 * (1 + type) + 8 * n. */
typedef struct {
    u32 h0;
} StgSubHead;
PS1_LAYOUT(StgSubHead, 4);

/* MDT (0x80164000): a u32 count n, then n entries, then the cell data the runs point into. */
typedef struct {
    u32 info;       /* +0x0 four packed bytes, not an address */
    u32 run;        /* +0x4 address of a run of cell data in the chunk (2-byte alignment) */
} MdtEntry;
PS1_LAYOUT(MdtEntry, 8);

/* EBD (0x8016C000, 0x80190000, 0x801F2000): a u32 count n, then n of these 16-byte records, then the body. */
typedef struct {
    u32 head;       /* +0x0 low byte = kind, the top byte is 0 */
    u32 p[3];       /* +0x4 slots into the body (0 = unused): p0 always set, p1 and p2 by kind */
} EbdRecord;
PS1_LAYOUT(EbdRecord, 16);

#endif /* STAGEDATA_H */
