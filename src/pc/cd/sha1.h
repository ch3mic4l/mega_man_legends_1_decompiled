#ifndef PC_CD_SHA1_H
#define PC_CD_SHA1_H

#include <stddef.h>
#include <stdint.h>

/* SHA-1 as FIPS 180-4 defines it: for the CD layer's checks of what it read (the standard test vectors are in
 * pc_cdtest). Not for security. */

typedef struct {
    uint32_t h[5];
    uint64_t length;      /* bytes so far */
    uint8_t block[64];
    size_t used;          /* bytes in block */
} PcSha1;

void pc_sha1_init(PcSha1 *s);
void pc_sha1_update(PcSha1 *s, const void *data, size_t len);
void pc_sha1_final(PcSha1 *s, uint8_t digest[20]);
/* the 40 lowercase hex digits and a NUL */
void pc_sha1_hex(const uint8_t digest[20], char out[41]);
/* the whole of `data` at once: init, update, final, hex */
void pc_sha1_hex_of(const void *data, size_t len, char out[41]);

#endif /* PC_CD_SHA1_H */
