/* Replay of the GTE vector stream of the comparison with PCSX-Redux (`pc_gtetest --replay IN OUT`; docs/pc-port/gte.md, "GTE",
 * "Measured against PCSX-Redux"; tools/pc/redux_gte.py drives it, tools/pc/gte_vectors.py makes the stream).
 *
 * IN is a flat sequence of operations, each two little-endian 32-bit words: an instruction word (MTC2 / CTC2 / MFC2 / CFC2 /
 * LWC2 / SWC2 / a COP2 command, with the register numbers the guest on PCSX-Redux uses) and a value. Every operation is done
 * through the same pc_gte_* access path the game's code takes (MTC2 / CTC2 / LWC2 with their write quirks, not set_regs), and
 * OUT receives one little-endian word per operation, exactly what the guest (tools/pc/redux/gte_player.S) stores:
 * MFC2 / CFC2 the register read, SWC2 the word stored, anything else 0. The state is never reset between operations (the
 * stream's own prelude and load make each vector independent). No game data. Exit 0, 2 for a usage or file error. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "gte_state.h"

static int bad(const char *what, const char *path) {
    fprintf(stderr, "pc-gtetest: --replay: %s %s\n", what, path);
    return 2;
}

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

int gte_replay(const char *in_path, const char *out_path) {
    FILE *f = fopen(in_path, "rb");
    if (!f)
        return bad("cannot open", in_path);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0 || size % 8 != 0) {
        fclose(f);
        return bad("not a whole number of 8-byte operations:", in_path);
    }
    uint8_t *in = malloc((size_t)size + 1);
    if (!in || fread(in, 1, (size_t)size, f) != (size_t)size) {
        fclose(f);
        free(in);
        return bad("cannot read", in_path);
    }
    fclose(f);
    size_t n = (size_t)size / 8;
    uint8_t *out = malloc(n * 4 + 1);
    if (!out) {
        free(in);
        return bad("out of memory for", out_path);
    }
    pc_gte_reset();
    for (size_t k = 0; k < n; k++) {
        uint32_t insn = le32(in + 8 * k), value = le32(in + 8 * k + 4), result = 0, scratch = value;
        unsigned opc = insn >> 26, rd = (insn >> 11) & 31, rt = (insn >> 16) & 31;
        if (opc == 0x12 && (insn & (1u << 25))) {
            pc_gte_cmd(insn & 0x1FFFFFFu);
        } else if (opc == 0x12) {
            switch ((insn >> 21) & 31) {
            case 0: result = pc_gte_mfc2(rd); break;
            case 2: result = pc_gte_cfc2(rd); break;
            case 4: pc_gte_mtc2(rd, value); break;
            case 6: pc_gte_ctc2(rd, value); break;
            default: free(in); free(out); return bad("unknown COP2 move in", in_path);
            }
        } else if (opc == 0x32) {
            pc_gte_lwc2(rt, &scratch);
        } else if (opc == 0x3A) {
            pc_gte_swc2(rt, &scratch);
            result = scratch;
        } else {
            free(in);
            free(out);
            return bad("unknown instruction in", in_path);
        }
        put32(out + 4 * k, result);
    }
    f = fopen(out_path, "wb");
    int ok = f && fwrite(out, 4, n, f) == n;
    if (f && fclose(f) != 0)
        ok = 0;
    free(in);
    free(out);
    return ok ? 0 : bad("cannot write", out_path);
}
