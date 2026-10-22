/* The chunk loader (docs/pc-data-model.md, "Data model"). The stride rule is tools/mmlarc.py's `stride_sectors`
 * (docs/formats/archive.md), the extent and overlap rules are tools/pc/datawalk.py's `Image.load`. */
#include "chunk.h"

#include "cd_iso.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "sha1.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SENTINEL_TYPE 0xFFFFFFFFu
#define PATH_OFFSET 0x40
#define TYPE1_NO_EXTRA_DECREMENT_PARAM 0xFFFFFFFFu

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n);

    if (q == NULL) {
        ps1_fatal("out of memory (%zu bytes)", n);
    }
    return q;
}

static u32 le32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

PcDataKind pc_data_kind_of(const char *path, char *name, size_t name_size) {
    static const struct {
        const char *ext;
        PcDataKind kind;
    } known[] = {
        {"IDX", PC_KIND_IDX}, {"HED", PC_KIND_HED}, {"HD2", PC_KIND_HD2}, {"STG", PC_KIND_STG}, {"MDT", PC_KIND_MDT},
        {"EBD", PC_KIND_EBD}, {"PBD", PC_KIND_PBD}, {"MSG", PC_KIND_MSG}, {"BIN", PC_KIND_BIN},
    };
    const char *leaf = path, *p, *dot = NULL;
    char ext[16];
    size_t i, n;

    for (p = path; *p != 0; p++) {
        if (*p == '\\' || *p == '/') {
            leaf = p + 1;
        }
    }
    for (p = leaf; *p != 0; p++) {
        if (*p == '.') {
            dot = p;
        }
    }
    /* a suffix needs a stem before the dot and something after it (pathlib: ".x" and "x." have none) */
    if (dot == NULL || dot == leaf || dot[1] == 0) {
        snprintf(name, name_size, "NONE");
        return PC_KIND_OTHER;
    }
    n = strlen(dot + 1);
    if (n >= sizeof(ext)) {
        n = sizeof(ext) - 1;
    }
    for (i = 0; i < n; i++) {
        char c = dot[1 + i];

        ext[i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
    }
    ext[n] = 0;
    snprintf(name, name_size, "%s", ext);
    for (i = 0; i < sizeof(known) / sizeof(known[0]); i++) {
        if (strcmp(ext, known[i].ext) == 0) {
            return known[i].kind;
        }
    }
    return PC_KIND_OTHER;
}

const PcDataChunk *pc_data_chunk_at(const PcDataArchive *a, u32 addr) {
    u32 i;

    for (i = 0; i < a->n_chunks; i++) {
        if (a->chunks[i].base <= addr && addr < a->chunks[i].base + a->chunks[i].size) {
            return &a->chunks[i];
        }
    }
    return NULL;
}

void pc_data_free(PcDataArchive *a) {
    free(a->chunks);
    free(a->overlaps);
    a->chunks = NULL;
    a->overlaps = NULL;
    a->n_chunks = a->n_overlaps = 0;
}

int pc_data_load_bytes(const char *name, const u8 *bytes, u32 size, PcDataArchive *out, char *err, size_t err_size) {
    u32 off = 0, index = 0, i;
    size_t cap = 0;

    memset(out, 0, sizeof(*out));
    snprintf(out->name, sizeof(out->name), "%s", name);
    for (;;) {
        const u8 *h;
        u32 type, csize, sectors, param;
        int64_t stride;
        uint64_t end;

        if ((uint64_t)off + PC_DATA_SECTOR > size) {
            set_err(err, err_size, "%s: truncated chunk header at offset 0x%X (%u bytes left)", name, (unsigned)off,
                    (unsigned)(size - off));
            goto fail;
        }
        h = bytes + off;
        type = le32(h);
        csize = le32(h + 4);
        sectors = le32(h + 8);
        param = le32(h + 12);
        if (memchr(h + PATH_OFFSET, 0, PC_DATA_SECTOR - PATH_OFFSET) == NULL) {
            set_err(err, err_size, "%s: chunk header at offset 0x%X has no NUL-terminated path", name, (unsigned)off);
            goto fail;
        }
        if (type == SENTINEL_TYPE) {
            if ((uint64_t)off + PC_DATA_SECTOR != size) {
                set_err(err, err_size, "%s: %u unexplained bytes after the sentinel chunk at 0x%X", name,
                        (unsigned)(size - (off + PC_DATA_SECTOR)), (unsigned)off);
                goto fail;
            }
            out->n_chain = index + 1;
            return 0;
        }
        if (type == 4 || type == 9 || type == 10) {
            stride = 1;
        } else if (type == 1 && param != TYPE1_NO_EXTRA_DECREMENT_PARAM) {
            stride = (int64_t)sectors - 1;
        } else {
            stride = (int64_t)sectors;
        }
        if (stride <= 0) {
            set_err(err, err_size, "%s: chunk %u at offset 0x%X (type %u) has non-positive stride %lld (declared sectors %u)",
                    name, (unsigned)index, (unsigned)off, (unsigned)type, (long long)stride, (unsigned)sectors);
            goto fail;
        }
        end = (uint64_t)off + (uint64_t)stride * PC_DATA_SECTOR;
        if (end > size) {
            set_err(err, err_size, "%s: chunk %u at offset 0x%X overruns the archive (needs 0x%llX, have 0x%X)", name,
                    (unsigned)index, (unsigned)off, (unsigned long long)end, (unsigned)size);
            goto fail;
        }
        if (type == 0) {
            PcDataChunk *c;
            const u8 *payload = h + PC_DATA_SECTOR;
            uint64_t payload_len = (uint64_t)(stride - 1) * PC_DATA_SECTOR;
            PcSha1 sha;
            u8 digest[20];

            if (csize > payload_len) {
                set_err(err, err_size, "%s: chunk %u (%s): size 0x%X exceeds its payload (0x%llX bytes)", name, (unsigned)index,
                        (const char *)h + PATH_OFFSET, (unsigned)csize, (unsigned long long)payload_len);
                goto fail;
            }
            if (param < PS1_KSEG0_BASE || (uint64_t)(param - PS1_KSEG0_BASE) + csize > PS1_RAM_SIZE) {
                set_err(err, err_size, "%s: chunk %u (%s) does not fit the 2 MiB image (load address 0x%08X, size 0x%X)", name,
                        (unsigned)index, (const char *)h + PATH_OFFSET, (unsigned)param, (unsigned)csize);
                goto fail;
            }
            if (param % 4 != 0) {
                set_err(err, err_size, "%s: chunk %u (%s): load address 0x%08X is not 4-aligned", name, (unsigned)index,
                        (const char *)h + PATH_OFFSET, (unsigned)param);
                goto fail;
            }
            if (out->n_chunks == cap) {
                cap = cap ? cap * 2 : 16;
                out->chunks = xrealloc(out->chunks, cap * sizeof(*out->chunks));
            }
            c = &out->chunks[out->n_chunks];
            memset(c, 0, sizeof(*c));
            c->index = index;
            c->offset = off;
            c->base = param;
            c->size = csize;
            c->kind = pc_data_kind_of((const char *)h + PATH_OFFSET, c->kind_name, sizeof(c->kind_name));
            /* datawalk.py reports an overlap by the loaded extents (base, size) against every type-0 chunk before this one */
            for (i = 0; i < out->n_chunks; i++) {
                const PcDataChunk *o = &out->chunks[i];

                if (c->base < o->base + o->size && o->base < c->base + c->size) {
                    out->overlaps = xrealloc(out->overlaps, (out->n_overlaps + 1) * sizeof(*out->overlaps));
                    out->overlaps[out->n_overlaps].first = o->index;
                    out->overlaps[out->n_overlaps].second = c->index;
                    out->n_overlaps++;
                }
            }
            pc_sha1_init(&sha);
            pc_sha1_update(&sha, payload, csize);
            pc_sha1_final(&sha, digest);
            pc_sha1_hex(digest, c->sha1);
            memcpy(ps1_to_host(param), payload, csize);
            out->n_chunks++;
        }
        index++;
        off = (u32)end;
    }
fail:
    pc_data_free(out);
    return -1;
}

int pc_data_load_disc(const char *name, s32 lba, u32 size, PcDataArchive *out, char *err, size_t err_size) {
    /* divide, then round up by the remainder: size + 2047 would wrap above 0xFFFFF800 */
    u32 sectors = size / PC_CD_ISO_SECTOR + (size % PC_CD_ISO_SECTOR != 0);
    u8 *buf;
    int rc;

    memset(out, 0, sizeof(*out));
    if (size == 0) {
        set_err(err, err_size, "%s: empty archive", name);
        return -1;
    }
    if (sectors > (u32)INT32_MAX || (uint64_t)lba + sectors > (uint64_t)INT32_MAX || lba < 0) {
        set_err(err, err_size, "%s: extent LBA %d + %u sectors out of range", name, (int)lba, (unsigned)sectors);
        return -1;
    }
    buf = malloc((size_t)sectors * PC_CD_ISO_SECTOR);
    if (buf == NULL) {
        set_err(err, err_size, "%s: out of memory (%u sectors)", name, (unsigned)sectors);
        return -1;
    }
    if (pc_cd_hle_read(lba, sectors, buf, err, err_size) != 0) {
        char inner[PC_DATA_ERR_SIZE];

        snprintf(inner, sizeof(inner), "%s", err);
        set_err(err, err_size, "%s: reading %u sectors at LBA %d: %s", name, (unsigned)sectors, (int)lba, inner);
        free(buf);
        return -1;
    }
    rc = pc_data_load_bytes(name, buf, size, out, err, err_size);
    free(buf);
    return rc;
}
