#ifndef PC_GTE_STATE_H
#define PC_GTE_STATE_H

#include <stdint.h>

/* The GTE (COP2) of the PC build: one register file and every command psx-spx documents (docs/pc-port/gte.md, "GTE").
 * Written from psx-spx only ("Geometry Transformation Engine (GTE)": GTE Overview, GTE Registers, GTE Saturation,
 * GTE Opcode Summary, GTE Coordinate / General Purpose / Color Calculation Commands, GTE Division Inaccuracy); no
 * other implementation was read (docs/legal.md).
 *
 * The register file holds every register as an MFC2 / CFC2 returns it ("canonical form"): a 16-bit signed register
 * is stored sign-extended to 32 bits, an unsigned one zero-extended, a packed pair (VXYn, SXYn, matrix words) as the
 * two halves. Exceptions, all derived on read: data 15 (SXYP, reads SXY2), data 28 and 29 (IRGB / ORGB, computed from
 * IR1..IR3) and data 31 (LZCR, computed from LZCS); their slots in `data` are unused. Control register n is
 * cop2r(32+n) in psx-spx's numbering.
 *
 * No timing model: a command completes instantly, there are no load or store delay slots (a stated non-goal). */

typedef struct PcGte {
    uint32_t data[32];      /* cop2r0..31 */
    uint32_t ctrl[32];      /* cop2r32..63 (control register 0..31) */
} PcGte;

extern PcGte pc_gte;

/* The decoded fields of a COP2 command word (psx-spx, "GTE Command Encoding"). Bits 20-24 (fake command number)
 * and the "always zero" bits are ignored, as on the hardware. */
typedef struct PcGteCmd {
    unsigned op;            /* bits 0-5: the real command number */
    unsigned sf;            /* bit 19 */
    unsigned mx;            /* bits 17-18 */
    unsigned v;             /* bits 15-16 */
    unsigned cv;            /* bits 13-14 */
    unsigned lm;            /* bit 10 */
} PcGteCmd;

PcGteCmd pc_gte_decode(uint32_t word);

/* Zero every register (the power-on state is not specified by psx-spx [A]). */
void pc_gte_reset(void);

/* MFC2 / MTC2 (data register n, 0..31) and CFC2 / CTC2 (control register n, 0..31), quirks included. */
uint32_t pc_gte_mfc2(uint32_t n);
void pc_gte_mtc2(uint32_t n, uint32_t value);
uint32_t pc_gte_cfc2(uint32_t n);
void pc_gte_ctc2(uint32_t n, uint32_t value);

/* LWC2 reads the little-endian value at a host address through MTC2 of data register n (0..31).
 * The 16-bit data registers require only two readable bytes. */
void pc_gte_lwc2(uint32_t n, const void *addr);
/* SWC2 writes the full 32-bit little-endian MFC2 result. */
void pc_gte_swc2(uint32_t n, void *addr);

/* Execute one COP2 command word (bits 0-24 count; the 0100101b prefix in bits 25-31 is not looked at). A command
 * number psx-spx does not name leaves every register unchanged (psx-spx says only "modifies similar registers than
 * RTPS" of 00h; PCSX-Redux changes no register either, but raises a ReservedInstruction exception, which a register
 * file cannot; docs/pc-port/gte.md, "GTE", "Measured against PCSX-Redux"). */
void pc_gte_cmd(uint32_t word);

/* RTPT commands (command 30h, the three-vertex perspective transform) that pc_gte_cmd has run since the program started: a
 * count that wraps at 2^32 and is never reset (pc_gte_reset leaves it), so the difference of two readings is the count between
 * them. `pc_game --cd-timing cpu` charges the game threads' time by it (src/pc/runtime/cpu_time.h, PC_CPU_RTPT_DECICYCLES). */
uint32_t pc_gte_rtpt_count(void);

/* The whole register file as MFC2 (0..31) and CFC2 (32..63) return it, and back. The vector harness replays a
 * vector as set_regs, cmd, get_regs (the Redux comparison replays through mtc2/ctc2/lwc2 instead). set_regs writes each register as MTC2 / CTC2 does, except that it has no side
 * effect on other registers: data 15 (SXYP, no FIFO push), 28 (IRGB, no change of IR1..3), 29 and 31 (read-only,
 * ignored) are skipped, and FLAG's bit 31 is recomputed from the
 * other bits. */
void pc_gte_get_regs(uint32_t out[64]);
void pc_gte_set_regs(const uint32_t in[64]);

/* The reciprocal table of the division (psx-spx, "GTE Division Inaccuracy"): 257 entries generated at first use from
 * the closed formula max(0, (40000h / (i + 100h) + 1) / 2 - 101h). */
const uint8_t *pc_gte_unr_table(void);

/* psx-spx's division of RTPS / RTPT: H, SZ3 -> n (0..1FFFFh); *overflow set to 1 when the "H < SZ3 * 2" check
 * fails (n is then 1FFFFh), else 0. */
uint32_t pc_gte_divide(uint32_t h, uint32_t sz3, int *overflow);

#endif /* PC_GTE_STATE_H */
