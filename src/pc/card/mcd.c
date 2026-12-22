/* The memory-card image core: docs/pc-card.md, "Memory card", "T2: image core". Written from psx-spx ("Memory Card Data Format", "BIOS File
 * Functions") and the T1 measurements; the independent second reading is tools/pc/mcd_ref.py (nothing is shared with it). */
#include "mcd.h"
#include "card20.h"

#include <string.h>

#define DIR_FRAMES 15u
#define NO_NEXT 0xFFFFu
#define ATTR_NORMAL 0x50u

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static const uint8_t *frame_of(const uint8_t *img, uint32_t n) {
    return img + (size_t)n * MCD_FRAME;
}

static uint8_t *frame_w(uint8_t *img, uint32_t n) {
    return img + (size_t)n * MCD_FRAME;
}

int mcd_size_ok(size_t size) {
    return size == MCD_SIZE;
}

uint8_t mcd_xor(const uint8_t *p, size_t n) {
    uint8_t x = 0;
    size_t i;
    for (i = 0; i < n; i++)
        x ^= p[i];
    return x;
}

int mcd_formatted(const uint8_t *img) {
    return img[0] == 'M' && img[1] == 'C';
}

int mcd_dir_frame_ok(const uint8_t *img, uint32_t k) {
    const uint8_t *f;
    if (k < 1 || k > DIR_FRAMES)
        return 0;
    f = frame_of(img, k);
    return mcd_xor(f, MCD_FRAME - 1) == f[MCD_FRAME - 1];
}

/* ---- format --------------------------------------------------------------------------------------------------------------------- */

static void seal(uint8_t *f) {
    f[MCD_FRAME - 1] = mcd_xor(f, MCD_FRAME - 1);
}

void mcd_format(uint8_t *img) {
    uint32_t k;
    uint8_t *f = frame_w(img, 0);
    memset(f, 0, MCD_FRAME);
    f[0] = 'M';
    f[1] = 'C';
    seal(f);
    for (k = 1; k <= DIR_FRAMES; k++) {
        f = frame_w(img, k);
        memset(f, 0, MCD_FRAME);
        wr32(f, MCD_ST_FREE);
        f[8] = 0xFF;
        f[9] = 0xFF;
        seal(f);
    }
    for (k = 16; k <= 35; k++) {      /* the measured empty broken-sector frame: number 0xFFFFFFFF, +8 0xFFFF */
        f = frame_w(img, k);
        memset(f, 0, MCD_FRAME);
        memset(f, 0xFF, 4);
        f[8] = 0xFF;
        f[9] = 0xFF;
        seal(f);
    }
}

void mcd_make_fresh(uint8_t *img) {
    memset(img, 0, MCD_SIZE);
    mcd_format(img);
    memcpy(frame_w(img, 63), frame_of(img, 0), MCD_FRAME);
}

/* ---- the directory -------------------------------------------------------------------------------------------------------------- */

static uint32_t dir_state(const uint8_t *img, uint32_t k) {
    return rd32(frame_of(img, k));
}

static uint32_t dir_next(const uint8_t *img, uint32_t k) {
    const uint8_t *f = frame_of(img, k);
    return (uint32_t)f[8] | (uint32_t)f[9] << 8;
}

/* free for `create`: state 0xA0..0xA3, or a frame whose sum is wrong (measured: a create reused the block of a frame with a bad sum) */
static int block_free(const uint8_t *img, uint32_t k) {
    uint32_t st = dir_state(img, k);
    if (!mcd_dir_frame_ok(img, k))
        return 1;
    return st >= MCD_ST_FREE && st <= MCD_ST_FREE + 3;
}

static int listed(const uint8_t *img, uint32_t k) {
    return mcd_dir_frame_ok(img, k) && dir_state(img, k) == MCD_ST_FIRST;
}

uint32_t mcd_free_blocks(const uint8_t *img) {
    uint32_t k, n = 0;
    for (k = 1; k <= DIR_FRAMES; k++)
        n += (uint32_t)block_free(img, k);
    return n;
}

static void read_entry(const uint8_t *img, uint32_t k, McdEntry *out) {
    const uint8_t *f = frame_of(img, k);
    uint32_t i;
    for (i = 0; i < MCD_NAME_MAX && f[0x0A + i]; i++)
        out->name[i] = (char)f[0x0A + i];
    out->name[i] = 0;
    out->size = rd32(f + 4);
    out->block = k;
}

McdResult mcd_find(const uint8_t *img, const char *name, McdEntry *out) {
    uint32_t k;
    McdEntry e;
    if (!img || !name || !out)
        return MCD_E_ARG;
    if (!mcd_formatted(img))
        return MCD_E_UNFORMATTED;
    for (k = 1; k <= DIR_FRAMES; k++) {
        if (!listed(img, k))
            continue;
        read_entry(img, k, &e);
        if (strcmp(e.name, name) == 0) {
            *out = e;
            return MCD_OK;
        }
    }
    return MCD_E_NOTFOUND;
}

/* psx-spx, "BIOS File Functions": "'*' means to ignore ALL following characters", "'?' is meant to ignore a single character cell", and the
 * original's bug, kept: "If '?' matches the ending 00h byte of a name, then any further characters in the search expression are ignored
 * (eg. 'FILE?.DAT' would match to 'FILE2.DAT', but accidently also to 'FILE')." So a '?' facing the name's terminator ends the match. */
int mcd_match(const char *pattern, const char *name) {
    for (;; pattern++, name++) {
        if (*pattern == '*')
            return 1;
        if (*pattern == 0)
            return *name == 0;
        if (*name == 0)
            return *pattern == '?';
        if (*pattern != '?' && *pattern != *name)
            return 0;
    }
}

static McdResult scan(const uint8_t *img, McdIter *it, McdEntry *out) {
    McdEntry e;
    if (it->next == 0)       /* an iterator that was not started or has ended has nothing, whatever the card is */
        return MCD_E_NOMORE;
    if (!mcd_formatted(img))
        return MCD_E_UNFORMATTED;
    while (it->next >= 1 && it->next <= DIR_FRAMES) {
        uint32_t k = it->next++;
        if (!listed(img, k))
            continue;
        read_entry(img, k, &e);
        if (mcd_match(it->pattern, e.name)) {
            *out = e;
            return MCD_OK;
        }
    }
    it->next = 0;
    return MCD_E_NOMORE;
}

McdResult mcd_first(const uint8_t *img, const char *pattern, McdIter *it, McdEntry *out) {
    if (!img || !pattern || !it || !out)
        return MCD_E_ARG;
    if (strlen(pattern) > MCD_PAT_MAX)
        return MCD_E_NAME;
    strcpy(it->pattern, pattern);
    it->next = 1;
    return scan(img, it, out);
}

McdResult mcd_next(const uint8_t *img, McdIter *it, McdEntry *out) {
    if (!img || !it || !out)
        return MCD_E_ARG;
    return scan(img, it, out);
}

void mcd_direntry(uint8_t *dst, const McdEntry *e) {
    size_t n = strlen(e->name);
    memset(dst, 0, MCD_NAME_MAX);
    memcpy(dst, e->name, n > MCD_NAME_MAX ? MCD_NAME_MAX : n);
    wr32(dst + 0x14, ATTR_NORMAL);
    wr32(dst + 0x18, e->size);
    wr32(dst + 0x20, 64u * e->block);
}

McdResult mcd_create(uint8_t *img, const char *name, uint32_t blocks, uint32_t *first_block) {
    uint32_t k, n = 0, i;
    uint32_t pick[MCD_DATA_BLOCKS];
    McdEntry e;
    size_t len;
    if (!img || !name || !first_block)
        return MCD_E_ARG;
    if (!mcd_formatted(img))
        return MCD_E_UNFORMATTED;
    if (blocks < 1 || blocks > MCD_DATA_BLOCKS)
        return MCD_E_ARG;
    len = strlen(name);
    if (len < 1 || len > MCD_NAME_MAX)
        return MCD_E_NAME;
    if (mcd_find(img, name, &e) == MCD_OK)
        return MCD_E_EXISTS;
    for (k = 1; k <= DIR_FRAMES && n < blocks; k++)
        if (block_free(img, k))
            pick[n++] = k;
    if (n < blocks)
        return MCD_E_FULL;
    for (i = 0; i < blocks; i++) {
        uint8_t *f = frame_w(img, pick[i]);
        memset(f, 0, MCD_FRAME);
        wr32(f, blocks == 1 ? MCD_ST_FIRST : i == 0 ? MCD_ST_FIRST : i == blocks - 1 ? MCD_ST_LAST : MCD_ST_MIDDLE);
        if (i == 0) {
            wr32(f + 4, blocks * MCD_BLOCK);
            memcpy(f + 0x0A, name, len);
        }
        {
            uint32_t nx = i + 1 < blocks ? pick[i + 1] - 1 : NO_NEXT;
            f[8] = (uint8_t)nx;
            f[9] = (uint8_t)(nx >> 8);
        }
        seal(f);
    }
    *first_block = pick[0];
    return MCD_OK;
}

/* ---- files ---------------------------------------------------------------------------------------------------------------------- */

McdResult mcd_chain(const uint8_t *img, uint32_t first_block, uint8_t blocks[MCD_DATA_BLOCKS], uint32_t *n) {
    uint32_t cur = first_block, count = 0, seen = 0;
    if (!img || !blocks || !n || first_block < 1 || first_block > DIR_FRAMES)
        return MCD_E_ARG;
    for (;;) {
        uint32_t st, nx;
        int term;
        if (!mcd_dir_frame_ok(img, cur) || (seen & (1u << cur)))
            return MCD_E_CHAIN;
        seen |= 1u << cur;
        st = dir_state(img, cur);
        nx = dir_next(img, cur);
        term = nx == NO_NEXT;
        if (count == 0) {
            if (st != MCD_ST_FIRST)
                return MCD_E_CHAIN;
        } else {
            if (st == MCD_ST_LAST ? !term : (st != MCD_ST_MIDDLE || term))
                return MCD_E_CHAIN;
        }
        blocks[count++] = (uint8_t)cur;
        if (term)
            break;
        if (nx > DIR_FRAMES - 1)
            return MCD_E_CHAIN;
        cur = nx + 1;
    }
    *n = count;
    return MCD_OK;
}

/* the common part of read and write: the chain, the end of the file and the range checks */
static McdResult file_range(const uint8_t *img, uint32_t first_block, uint32_t pos, uint32_t len, uint8_t blocks[MCD_DATA_BLOCKS],
                            uint32_t *limit) {
    uint32_t n, size;
    McdResult r;
    if (!img)
        return MCD_E_ARG;
    r = mcd_chain(img, first_block, blocks, &n);
    if (r != MCD_OK)
        return r;
    size = rd32(frame_of(img, first_block) + 4);
    *limit = n * MCD_BLOCK < size ? n * MCD_BLOCK : size;
    if (pos >= *limit)
        return MCD_E_PASTEND;
    if ((uint64_t)pos + len > *limit)
        return MCD_E_OVERRUN;
    return MCD_OK;
}

McdResult mcd_file_read(const uint8_t *img, uint32_t first_block, uint32_t pos, uint8_t *dst, uint32_t len) {
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t limit;
    McdResult r = file_range(img, first_block, pos, len, blocks, &limit);
    if (r != MCD_OK)
        return r;
    if (!dst && len)
        return MCD_E_ARG;
    while (len) {
        uint32_t off = pos % MCD_BLOCK, take = MCD_BLOCK - off;
        if (take > len)
            take = len;
        memcpy(dst, img + (size_t)blocks[pos / MCD_BLOCK] * MCD_BLOCK + off, take);
        dst += take;
        pos += take;
        len -= take;
    }
    return MCD_OK;
}

McdResult mcd_file_write(uint8_t *img, uint32_t first_block, uint32_t pos, const uint8_t *src, uint32_t len) {
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t limit;
    McdResult r = file_range(img, first_block, pos, len, blocks, &limit);
    if (r != MCD_OK)
        return r;
    if (!src && len)
        return MCD_E_ARG;
    while (len) {
        uint32_t off = pos % MCD_BLOCK, take = MCD_BLOCK - off;
        if (take > len)
            take = len;
        memcpy(img + (size_t)blocks[pos / MCD_BLOCK] * MCD_BLOCK + off, src, take);
        src += take;
        pos += take;
        len -= take;
    }
    return MCD_OK;
}

McdResult mcd_sector_read(const uint8_t *img, uint32_t sector, uint8_t dst[MCD_FRAME]) {
    if (!img || !dst || sector >= MCD_FRAMES)
        return MCD_E_ARG;
    memcpy(dst, frame_of(img, sector), MCD_FRAME);
    return MCD_OK;
}

McdResult mcd_sector_write(uint8_t *img, uint32_t sector, const uint8_t src[MCD_FRAME]) {
    if (!img || !src || sector >= MCD_FRAMES)
        return MCD_E_ARG;
    memcpy(frame_w(img, sector), src, MCD_FRAME);
    return MCD_OK;
}

/* 2.0 player cards only. Card_file_write/read in memcard_save.c transfer
 * 0x1F00 bytes in one call. Save_image_seal closes with words 0x7BC..0x7BF.
 * The first 40 spare bytes hold magic, version, flags, milliseconds (LE64),
 * those four words and FNV-1a over the complete image and record prefix.
 * This detects a changed payload even if its game checksums weren't updated. */
static uint32_t record_sum(const uint8_t *block) {
    uint32_t sum = 2166136261u;
    for (size_t i = 0; i < CARD20_IMAGE + 36; i++)
        sum = (sum ^ block[i]) * 16777619u;
    return sum;
}

int card20_read(const uint8_t *block, Card20Extra *out) {
    const uint8_t *p = block + CARD20_IMAGE;
    *out = (Card20Extra){0};
    if (memcmp(p, "MMLX", 4) || rd32(p + 4) != 1 || memcmp(p + 20, p - 16, 16) || rd32(p + 36) != record_sum(block))
        return 0;
    out->flags = rd32(p + 8);
    out->milliseconds = rd32(p + 12) | ((uint64_t)rd32(p + 16) << 32);
    return 1;
}

void card20_seal(uint8_t *block, Card20Extra extra) {
    uint8_t *p = block + CARD20_IMAGE;
    memcpy(p, "MMLX", 4);
    wr32(p + 4, 1);
    wr32(p + 8, extra.flags);
    wr32(p + 12, (uint32_t)extra.milliseconds);
    wr32(p + 16, (uint32_t)(extra.milliseconds >> 32));
    memcpy(p + 20, p - 16, 16);
    wr32(p + 36, record_sum(block));
}

static const char *const slot_names[] = {
    "BASLUS-00603-DASH00", "BASLUS-00603-DASH01", "BASLUS-00603-DASH02",
    "BASLUS-00603-DASH03", "BASLUS-00603-DASH04"
};

static McdResult save_slot(const uint8_t *img, unsigned slot, McdEntry *entry) {
    uint8_t chain[MCD_DATA_BLOCKS];
    uint32_t count;
    McdResult rc = mcd_find(img, slot_names[slot], entry);
    if (rc != MCD_OK) return rc;
    if (entry->size != MCD_BLOCK || mcd_chain(img, entry->block, chain, &count) != MCD_OK || count != 1)
        return MCD_E_CHAIN;
    return MCD_OK;
}

int card20_slot_time(const uint8_t *img, unsigned slot, Card20Extra *out) {
    McdEntry entry;
    if (!img || slot >= 5 || save_slot(img, slot, &entry) != MCD_OK) return 0;
    const uint8_t *block = img + entry.block * MCD_BLOCK;
    if (!card20_read(block, out)) {
        *out = (Card20Extra){CARD20_IMPORTED, (uint64_t)rd32(block + 0x180) * 1000 / 30};
    }
    return 1;
}

int card20_save_block(const uint8_t *img, uint32_t block) {
    McdEntry e;
    for (unsigned i = 0; i < 5; i++)
        if (save_slot(img, i, &e) == MCD_OK && e.block == block) return 1;
    return 0;
}

static void imported(uint8_t *block) {
    /* Saved Game_work play counter, 30 passes per second. */
    card20_seal(block, (Card20Extra){CARD20_IMPORTED, (uint64_t)rd32(block + 0x180) * 1000 / 30});
}

void card20_mark_imports(uint8_t *img) {
    McdEntry e;
    for (unsigned i = 0; i < 5; i++)
        if (save_slot(img, i, &e) == MCD_OK) imported(img + e.block * MCD_BLOCK);
}

McdResult card20_copy(const uint8_t *src, unsigned from, uint8_t *dst, unsigned to, int overwrite) {
    McdEntry a, b;
    if (!src || !dst || src == dst || from >= 5 || to >= 5) return MCD_E_ARG;
    McdResult rc = save_slot(src, from, &a);
    if (rc != MCD_OK) return rc;
    /* The BIOS allocator treats a bad directory checksum as free. An
     * import must never silently reuse such a potentially occupied block. */
    for (unsigned k = 1; k <= MCD_DATA_BLOCKS; k++)
        if (!mcd_dir_frame_ok(dst, k)) return MCD_E_CHAIN;
    rc = save_slot(dst, to, &b);
    if (rc == MCD_OK && !overwrite) return MCD_E_EXISTS;
    if (rc == MCD_E_NOTFOUND) rc = mcd_create(dst, slot_names[to], 1, &b.block);
    if (rc != MCD_OK) return rc;
    uint8_t *block = dst + b.block * MCD_BLOCK;
    memcpy(block, src + a.block * MCD_BLOCK, MCD_BLOCK);
    imported(block);
    return MCD_OK;
}

int card20_path(const char *source, char *dest, size_t size) {
    const char *dot = strrchr(source, '.');
    const char *slash = strrchr(source, '/');
    size_t n = strlen(source);
    if (!n || n + sizeof("-2.0") > size || source[n - 1] == '/') return -1;
    size_t stem = dot && dot > (slash ? slash + 1 : source) ? (size_t)(dot - source) : n;
    if ((stem >= 4 && !memcmp(source + stem - 4, "-2.0", 4)) ||
        (n >= 4 && !memcmp(source + n - 4, "-2.0", 4))) return -1;
    memcpy(dest, source, stem);
    memcpy(dest + stem, "-2.0", 4);
    memcpy(dest + stem + 4, source + stem, n - stem + 1);
    return 0;
}
