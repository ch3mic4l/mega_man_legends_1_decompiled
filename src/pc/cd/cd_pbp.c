/* Single-disc, single data track PBP. Field sources and supported layout in docs/pbp.md. */
#define _FILE_OFFSET_BITS 64
#include "cd_pbp.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../../../tools/libchdr/deps/miniz-3.1.1/miniz.h"

enum {
    BLOCK_SECTORS = 16,
    PREGAP_SECTORS = 150,
    BLOCK_BYTES = BLOCK_SECTORS * PC_CD_SECTOR_SIZE,
    INDEX_START = 0x4000,
    DATA_START = 0x100000,
    ENTRY_BYTES = 32,
    MAX_BLOCKS = (DATA_START - INDEX_START) / ENTRY_BYTES
};

struct PcPbp {
    FILE *file;
    uint64_t data;
    struct {
        u32 offset;
        u32 length;
    } index[MAX_BLOCKS];
    u32 cached;
    u8 block[BLOCK_BYTES];
    u8 input[BLOCK_BYTES];
};

static u32 le32(const u8 *p) {
    /* byte buffer p: four consecutive bytes of a little-endian file field */
    return p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static int problem(char *err, size_t size, const char *message) {
    if (err && size) {
        snprintf(err, size, "PBP: %s", message);
    }
    return -1;
}

void pc_pbp_close(PcPbp *pbp) {
    if (pbp) {
        if (pbp->file) {
            fclose(pbp->file);
        }
        free(pbp);
    }
}

static int read_at(FILE *file, uint64_t offset, u8 *dest, size_t n) {
    return fseeko(file, (off_t)offset, SEEK_SET) == 0 && fread(dest, 1, n, file) == n;
}

static const char *read_index(PcPbp *pbp, u32 *sectors) {
    static const char encrypted[] = "This game cannot read encrypted PBP files. Use a CHD or CUE instead.";
    u8 header[40], magic[12], toc[40], row[ENTRY_BYTES];
    FILE *file = pbp->file;
    if (fseeko(file, 0, SEEK_END) != 0) {
        return "cannot seek to the end of the file";
    }
    off_t end = ftello(file);
    if (end < 40 || !read_at(file, 0, header, sizeof(header)) || memcmp(header, "\0PBP", 4)) {
        return "missing or incomplete header";
    }
    uint64_t length = (uint64_t)end, psar = sizeof(header);
    for (int i = 8; i < 40; i += 4) {
        uint64_t next = le32(header + i);
        if (next < psar || next > length) {
            return "invalid section offsets";
        }
        psar = next;
    }
    if (psar + sizeof(magic) > length || !read_at(file, psar, magic, sizeof(magic))) {
        return "missing disc section";
    }
    if (!memcmp(magic, "PSTITLEIMG", 10)) {
        /* pop-fe also uses the five-slot title table for just one disc. */
        u8 slots[5 * 4];
        if (psar + 0x200 + sizeof(slots) > length ||
            !read_at(file, psar + 0x200, slots, sizeof(slots))) {
            return "incomplete disc list";
        }
        if (!memcmp(slots, "\0PGD", 4)) {
            return encrypted;
        }
        for (int i = 4; i < 20; i += 4) {
            if (le32(slots + i)) {
                return "multiple discs are unsupported. Use a single-disc image.";
            }
        }
        uint64_t relative = le32(slots);
        if (relative < 0x200 + sizeof(slots) || psar + relative + sizeof(magic) > length ||
            !read_at(file, psar + relative, magic, sizeof(magic))) {
            return "invalid disc offset";
        }
        psar += relative;
    }
    if (!memcmp(magic, "\0PGD", 4)) {
        return encrypted;
    }
    if (memcmp(magic, "PSISOIMG0000", 12)) {
        return "unrecognized disc section";
    }
    pbp->data = psar + DATA_START;
    if (pbp->data > length || !read_at(file, psar + 0x400, magic, 4) ||
        !read_at(file, psar + 0x800, toc, sizeof(toc))) {
        return "incomplete disc header or index";
    }
    if (!memcmp(magic, "\0PGD", 4) || !memcmp(toc, "\0PGD", 4)) {
        return encrypted;
    }
    if (toc[2] != 0xa0 || toc[7] != 1 || toc[12] != 0xa1 || toc[17] != 1 ||
        toc[22] != 0xa2 || toc[30] != 0x41 || toc[32] != 1 ||
        toc[37] != 0 || toc[38] != 2 || toc[39] != 0) {
        return "expected one data track starting at 00:02:00";
    }
    if (!pc_cd_bcd_valid(toc[27]) || !pc_cd_bcd_valid(toc[28]) || !pc_cd_bcd_valid(toc[29]) ||
        toc[28] >= 0x60 || toc[29] >= 0x75) {
        return "invalid lead-out time";
    }
    uint64_t count = (pc_cd_from_bcd(toc[27]) * 60 + pc_cd_from_bcd(toc[28])) * 75 + pc_cd_from_bcd(toc[29]);
    if (fseeko(file, (off_t)(psar + INDEX_START), SEEK_SET)) {
        return "cannot seek to the block index";
    }
    u32 blocks = 0;
    uint64_t expected = 0;
    for (u32 i = 0; i < MAX_BLOCKS; i++) {
        if (fread(row, 1, sizeof(row), file) != sizeof(row)) {
            return "incomplete block index";
        }
        uint64_t offset = le32(row), bytes = row[4] | ((u32)row[5] << 8);
        if (!offset && !bytes) {
            continue;
        }
        if (i != blocks || offset != expected || !bytes || bytes > BLOCK_BYTES ||
            pbp->data + offset + bytes > length) {
            return "invalid block offset or size";
        }
        pbp->index[i].offset = (u32)offset;
        pbp->index[i].length = (u32)bytes;
        expected += bytes;
        blocks++;
    }
    if (!blocks) {
        return "empty block index";
    }
    /* Some converters supply a fixed A2. Only trust it within the final block. */
    u32 capacity = blocks * BLOCK_SECTORS;
    if (count > capacity) {
        /* An absolute lead-out includes the two seconds before track one. */
        if (count <= capacity - BLOCK_SECTORS + PREGAP_SECTORS || count > capacity + PREGAP_SECTORS) {
            return "The lead-out extends beyond the indexed disc data.";
        }
        count -= PREGAP_SECTORS;
    }
    *sectors = count > capacity - BLOCK_SECTORS ? (u32)count : capacity;
    return NULL;
}

/* Fills pbp->block with one decoded index block. A failed load leaves nothing cached. */
static int load_block(PcPbp *pbp, u32 block, char *err, size_t size) {
    size_t bytes = pbp->index[block].length;
    uint64_t pos = pbp->data + pbp->index[block].offset;
    int stored = bytes == BLOCK_BYTES;
    pbp->cached = MAX_BLOCKS;
    if (!read_at(pbp->file, pos, stored ? pbp->block : pbp->input, bytes)) {
        return problem(err, size, "short block read");
    }
    if (!stored) {
        tinfl_decompressor decoder;
        size_t used = bytes, produced = BLOCK_BYTES;
        tinfl_init(&decoder);
        if (tinfl_decompress(&decoder, pbp->input, &used, pbp->block, pbp->block, &produced,
                             TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF) != TINFL_STATUS_DONE ||
            used != bytes || produced != BLOCK_BYTES) {
            return problem(err, size, "This PBP uses compression the game cannot read or has a damaged compressed block. Use a CHD or CUE instead.");
        }
    }
    pbp->cached = block;
    return 0;
}

PcPbp *pc_pbp_open(const char *path, u32 *sectors, char *err, size_t size) {
    PcPbp *pbp = calloc(1, sizeof(*pbp));
    if (!pbp) {
        problem(err, size, "out of memory");
        return NULL;
    }
    pbp->file = fopen(path, "rb");
    pbp->cached = MAX_BLOCKS;
    const char *error = pbp->file ? read_index(pbp, sectors) : "cannot open file";
    if (error) {
        problem(err, size, error);
        pc_pbp_close(pbp);
        return NULL;
    }
    /* Unsupported compression shows only in a block: refuse it here, like an encrypted file, and not at the first read. */
    if (load_block(pbp, 0, err, size) != 0) {
        pc_pbp_close(pbp);
        return NULL;
    }
    return pbp;
}

/* cd_image has already checked the LBA against the validated sector count. */
int pc_pbp_read(PcPbp *pbp, u32 lba, u8 *out, char *err, size_t size) {
    u32 block = lba / BLOCK_SECTORS;
    if (pbp->cached != block && load_block(pbp, block, err, size) != 0) {
        return -1;
    }
    memcpy(out, pbp->block + (lba % BLOCK_SECTORS) * PC_CD_SECTOR_SIZE, PC_CD_SECTOR_SIZE);
    return 0;
}
