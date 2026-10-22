#ifndef PC_DATA_CHUNK_H
#define PC_DATA_CHUNK_H

#include "common.h"

#include <stddef.h>

/* The chunk loader (docs/pc-data-model.md, "Data model", "The C walk"): an archive of CDDATA/DAT (docs/formats/archive.md) is
 * a chain of sector-aligned chunks, each a 0x800-byte header (+0x0 type, +0x4 size, +0x8 sectors incl. the header,
 * +0xC load address, +0x40 NUL-terminated original path) and a payload. The loader reads an archive from the disc
 * image through the libcd HLE (or takes its bytes), steps the chain by the loader's stride rule (types 4, 9 and 10 one
 * sector, type 1 one sector fewer than declared unless the load address word is 0xFFFFFFFF, the others the declared
 * count; the 0xFFFFFFFF sentinel ends the chain and must be the last 0x800 bytes) and copies every type-0 chunk's `size`
 * bytes verbatim into ps1ram at its load address: not the sector-rounded payload, so a small chunk does not overwrite
 * the next one's first bytes (docs/formats/hed.md). It does not clear ps1ram: it writes exactly the chunks.
 *
 * Loud failures (-1 and a message, nothing is guessed): a header or chain that leaves the archive, a path without a
 * NUL, a non-positive stride, bytes after the sentinel, a chunk whose `size` exceeds its payload, a load address that is
 * not 4-aligned or a chunk that does not fit the 2 MiB RAM image (KSEG0 only, as tools/pc/datawalk.py's image). Two
 * type-0 chunks that overlap in RAM are not an error here: they are recorded (the walker reports them as a finding, as
 * datawalk.py does). The 4-alignment rule has no counterpart in datawalk.py; no chunk of the 205 archives breaks it. */

#define PC_DATA_ERR_SIZE 240
#define PC_DATA_SECTOR 0x800
#define PC_DATA_NAME_SIZE 32

typedef enum {
    PC_KIND_IDX,
    PC_KIND_HED,
    PC_KIND_HD2,
    PC_KIND_STG,
    PC_KIND_MDT,
    PC_KIND_EBD,
    PC_KIND_PBD,
    PC_KIND_MSG,
    PC_KIND_BIN,
    PC_KIND_OTHER
} PcDataKind;

typedef struct {
    u32 index;          /* position in the archive's chain, every chunk counted (datawalk.py's `index`) */
    u32 offset;         /* byte offset of the chunk's header in the archive */
    u32 base;           /* load address, header +0xC */
    u32 size;           /* true byte size, header +4: the bytes copied */
    PcDataKind kind;    /* from the path's extension */
    char kind_name[16]; /* the extension upper-cased ("IDX"), "NONE" for none: the label of a walk line */
    char sha1[41];      /* SHA-1 of the `size` bytes as read from the archive (hex): the "loaded verbatim" evidence */
} PcDataChunk;

typedef struct {
    u32 first;
    u32 second;         /* chain indexes of two type-0 chunks that overlap in RAM, the earlier one first */
} PcDataOverlap;

typedef struct {
    char name[PC_DATA_NAME_SIZE];
    PcDataChunk *chunks;        /* the type-0 chunks, in archive order */
    u32 n_chunks;
    u32 n_chain;                /* every chunk of the chain, the sentinel included */
    PcDataOverlap *overlaps;
    u32 n_overlaps;
} PcDataArchive;

/* The kind of a chunk path (the extension after the last '.' of the file name, backslash or slash separated; compared
 * without case): one of the known kinds, else PC_KIND_OTHER with the extension (or "NONE") in `name`. */
PcDataKind pc_data_kind_of(const char *path, char *name, size_t name_size);

/* Steps the chain of `bytes[0..size)` and copies the type-0 chunks into ps1ram. 0, or -1 with a message in err. On -1
 * `out` holds nothing to free. */
int pc_data_load_bytes(const char *name, const u8 *bytes, u32 size, PcDataArchive *out, char *err, size_t err_size);

/* Reads the archive's `size` bytes from `lba` through the libcd HLE (pc_cd_hle_read: the caller has opened the image and
 * run CdInit) and loads it as above. */
int pc_data_load_disc(const char *name, s32 lba, u32 size, PcDataArchive *out, char *err, size_t err_size);

/* The chunk containing `addr` (load address <= addr < load address + size), the first in archive order; NULL if none. */
const PcDataChunk *pc_data_chunk_at(const PcDataArchive *a, u32 addr);

void pc_data_free(PcDataArchive *a);

#endif /* PC_DATA_CHUNK_H */
