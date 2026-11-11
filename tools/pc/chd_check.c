/* Sector equality through the production reader. Hashes are computed per track, but printed only with
 * --hashes: copyrighted-content hashes belong in ignored local evidence, never in committed reports. */
#define _FILE_OFFSET_BITS 64
#include "cd_image.h"
#include "sha1.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    PcCdImage *image = NULL, *reference = NULL;
    FILE *raw = NULL;
    char err[PC_CD_ERR_SIZE];
    u8 actual[PC_CD_SECTOR_SIZE], expected[PC_CD_SECTOR_SIZE];
    u32 t, start, frames, lba, total, xa = 0;
    int result = 1, hashes = argc > 1 && strcmp(argv[1], "--hashes") == 0;

    if (hashes) {
        argc--;
        argv++;
    }
    if (argc != 3 && !(argc == 4 && strcmp(argv[2], "--raw") == 0)) {
        fprintf(stderr, "usage: pc_chdcheck [--hashes] IMAGE CUE | IMAGE --raw BIN\n");
        return 2;
    }
    image = pc_cd_image_open(argv[1], err, sizeof(err));
    if (image == NULL) {
        fprintf(stderr, "pc-chdcheck: %s\n", err);
        goto done;
    }
    total = pc_cd_image_sector_count(image);
    if (argc == 4) {
        raw = fopen(argv[3], "rb");
        if (raw == NULL || fseeko(raw, 0, SEEK_END) || ftello(raw) != (off_t)total * PC_CD_SECTOR_SIZE) {
            fprintf(stderr, "pc-chdcheck: raw reference size/open failed\n");
            goto done;
        }
        rewind(raw);
    } else {
        reference = pc_cd_image_open(argv[2], err, sizeof(err));
        if (reference == NULL) {
            fprintf(stderr, "pc-chdcheck: reference: %s\n", err);
            goto done;
        }
        if (pc_cd_image_sector_count(reference) != total) {
            fprintf(stderr, "pc-chdcheck: sector counts differ\n");
            goto done;
        }
    }
    for (t = 0; t < pc_cd_image_track_count(image); t++) {
        PcSha1 a, b;
        u8 da[20], db[20];
        char hex[41];
        pc_cd_image_track(image, t, &start, &frames);
        pc_sha1_init(&a);
        pc_sha1_init(&b);
        for (lba = start; lba < start + frames; lba++) {
            if (pc_cd_image_read(image, (s32)lba, actual, err, sizeof(err)) != 0 ||
                (reference && pc_cd_image_read(reference, (s32)lba, expected, err, sizeof(err)) != 0)) {
                fprintf(stderr, "pc-chdcheck: %s\n", err);
                goto done;
            }
            if (raw && fread(expected, 1, sizeof(expected), raw) != sizeof(expected)) {
                fprintf(stderr, "pc-chdcheck: raw reference short read\n");
                goto done;
            }
            if (memcmp(actual, expected, sizeof(actual)) != 0) {
                fprintf(stderr, "pc-chdcheck: mismatch track %u LBA %u\n", t + 1, lba);
                goto done;
            }
            pc_sha1_update(&a, actual, sizeof(actual));
            pc_sha1_update(&b, expected, sizeof(expected));
            if (actual[PC_CD_OFF_HEADER + 3] == 2 && (actual[PC_CD_OFF_SUBHEADER + 2] & 0x44) == 0x44) {
                xa++;
            }
        }
        pc_sha1_final(&a, da);
        pc_sha1_final(&b, db);
        if (memcmp(da, db, sizeof(da)) != 0) {
            goto done;
        }
        printf("pc-chdcheck: track %u: %u sectors, byte equality and SHA-1 equality", t + 1, frames);
        if (hashes) {
            pc_sha1_hex(da, hex);
            printf(" (%s)", hex);
        }
        putchar('\n');
    }
    /* Bounds and backwards reads also exercise hunk cache invalidation. */
    if (pc_cd_image_read(image, -1, actual, err, sizeof(err)) == 0 ||
        pc_cd_image_read(image, (s32)total, actual, err, sizeof(err)) == 0) {
        fprintf(stderr, "pc-chdcheck: bounds accepted\n");
        goto done;
    }
    for (lba = total; lba > 0; lba = lba > 17 ? lba - 17 : 0) {
        if (pc_cd_image_read(image, (s32)lba - 1, actual, err, sizeof(err)) != 0) {
            fprintf(stderr, "pc-chdcheck: backwards read: %s\n", err);
            goto done;
        }
        if (reference) {
            if (pc_cd_image_read(reference, (s32)lba - 1, expected, err, sizeof(err)) != 0) {
                goto done;
            }
        } else if (fseeko(raw, (off_t)(lba - 1) * PC_CD_SECTOR_SIZE, SEEK_SET) ||
                   fread(expected, 1, sizeof(expected), raw) != sizeof(expected)) {
            goto done;
        }
        if (memcmp(actual, expected, sizeof(actual))) {
            fprintf(stderr, "pc-chdcheck: backwards mismatch at %u\n", lba - 1);
            goto done;
        }
    }
    printf("pc-chdcheck: PASS: %u sectors, %u XA audio sectors, %u tracks\n", total, xa, pc_cd_image_track_count(image));
    result = 0;
done:
    pc_cd_image_close(image);
    pc_cd_image_close(reference);
    if (raw) {
        fclose(raw);
    }
    return result;
}
