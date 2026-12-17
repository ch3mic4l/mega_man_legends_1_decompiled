#ifndef PC_GTE_STATE_H
#define PC_GTE_STATE_H

#include <stdint.h>

/* The GTE (COP2) of the PC build: one register file and every command psx-spx documents (docs/pc-port.md, "GTE").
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
 * file cannot; docs/pc-port.md, "GTE", "Measured against PCSX-Redux"). */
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

/* ---- R2 precise vertex table (docs/design-2.0/renderer-macos.md, P4/R2) --------------------------------------
 * The PC hook in this GTE records each projected vertex's sub-pixel x/y and per-vertex depth keyed by the game
 * screen-word address an SWC2 (or a PC manual copy hook) stores the screen word to. The table lives outside
 * ps1ram, never changes a GTE register/flag, the SWC2 bytes or game memory, and the renderer falls back to the
 * integer screen words on any miss. Lookups are for the renderer only. */

typedef struct {
    int valid;              /* 1 on a hit; 0 on a miss (also cleared on output before lookup) */
    double x, y;            /* projected PS1 screen pixels, sub-pixel (raw projection before 11-bit clamping);
                             * pc_gte_vertex_lookup adds the configured jitter, pc_gte_vertex_lookup_raw does not */
    double depth;           /* per-vertex depth normalized to [0,1]: SZ3 / 65535 (0 near, 1 far = Metal NDC z) */
    uint32_t sz;            /* raw per-vertex SZ3 (0..65535) */
    /* F1 clipping support: homogeneous screen coordinates from the projection (absolute, linear in camera space):
     * screen x = hx / hz, y = hy / hz, normalized depth = hz = camera Z / 65535 (can be <= 0 for a vertex behind
     * the camera, where X/Y stay linear instead of the GTE's clamped/saturated SXY). hw_valid = 0 on manual
     * records/copies that have only screen x/y/depth. */
    double hx, hy, hz;
    int hw_valid;
    /* P6 moving-object key attached to the screen-word address (object record + model vertex source); NULL/NULL
     * when the vertex was not tagged by a model draw hook. The renderer uses it for per-vertex motion history. */
    const void *motion_object;
    const void *motion_source;
} PcGteVertexPos;

/* Table capacity (entries; fixed, outside ps1ram). */
uint32_t pc_gte_vertex_capacity(void);

/* Instrumentation: records (GTE/manual inserts), record_skips (SWC2 of SXY with no valid projection), lookups,
 * hits/misses, copies/copy_hits, derives/derive_hits, overwrites, evictions, frames, resets, live entries
 * (current or previous generation) and capacity. */
typedef struct {
    uint64_t records;
    uint64_t record_skips;
    uint64_t lookups;
    uint64_t hits;
    uint64_t misses;
    uint64_t copies;
    uint64_t copy_hits;
    uint64_t derives;
    uint64_t derive_hits;
    uint64_t overwrites;
    uint64_t evictions;
    uint64_t frames;
    uint64_t resets;
    uint32_t live;
    uint32_t capacity;
} PcGteVertexStats;

/* Lifecycle: reset clears all entries, the projection FIFO, jitter and the generation (stats.resets++).
 * begin_frame advances the generation; lookups accept entries from the current or the previous generation
 * (the game projects one pass's ordering table while the previous pass's table is still drawn), older entries
 * are stale and ignored/reusable. The game frame loop calls begin_frame through pc_hook_frame. */
void pc_gte_vertex_reset(void);
void pc_gte_vertex_begin_frame(void);
void pc_gte_vertex_stats(PcGteVertexStats *out);
void pc_gte_vertex_stats_reset(void);

/* Recording on/off (default on: recording is side-effect free; off restores the exact GTE timing path). */
void pc_gte_vertex_set_enabled(int enabled);
int pc_gte_vertex_enabled(void);

/* Sub-pixel jitter applied only in pc_gte_vertex_lookup (renderer path), in PS1 screen pixels; never in the GTE
 * results. Default 0,0. */
void pc_gte_vertex_set_jitter(double jx, double jy);
void pc_gte_vertex_get_jitter(double *jx, double *jy);

/* Look up the precise vertex recorded for a screen-word address (the address SWC2 stored to, or a copy target).
 * Returns 1 and fills *out on a hit, 0 (and *out.valid = 0) on a miss. lookup applies the jitter; lookup_raw
 * returns the stored projection. */
int pc_gte_vertex_lookup(const void *addr, PcGteVertexPos *out);
int pc_gte_vertex_lookup_raw(const void *addr, PcGteVertexPos *out);

/* F1 hook helper: the raw projection currently held in the GTE SXY FIFO slot (0 = SXY0, 1 = SXY1, 2 = SXY2),
 * before the 11-bit screen clamp (x/y in PS1 screen pixels, depth SZ3/65535), with no table lookup or statistics.
 * Returns 1 on a valid projection, 0 on a miss (slot out of range or SXY written by hand). */
int pc_gte_vertex_current(unsigned slot, PcGteVertexPos *out);

/* Pure CPU projection of one object-space vector with the current GTE RT/TR/H/OFX/OFY (same arithmetic as
 * RTPS/RTPT, sf=1, no register, flag, FIFO or table changes); used by the F1 capture hook for primitives the game
 * rejects before projecting their corners (Shadow_draw_queued_quad's near test). */
int pc_gte_vertex_project(int16_t vx, int16_t vy, int16_t vz, PcGteVertexPos *out);

/* Pure CPU projection of camera-space coordinates with the current GTE H/OFX/OFY (identity rotation/translation,
 * matching the game's post-MVMVA sprites/squares); fills the same fields as pc_gte_vertex_project without touching
 * any GTE register or table. */
int pc_gte_vertex_project_camera(int32_t cx, int32_t cy, int32_t cz, PcGteVertexPos *out);

/* Manual hooks for game code that copies a screen word from one address to another (split-quad grids,
 * mesh/model vertex arrays) or derives one from two projected words (billboards): copy propagates the source
 * entry; derive2 computes ca * a + cb * b for x/y and takes depth from depth_src (or a on a miss). Each returns 1
 * when stored, 0 when a source is missing. */
int pc_gte_vertex_copy(void *dst, const void *src);
int pc_gte_vertex_derive2(void *dst, const void *a, double ca, const void *b, double cb, const void *depth_src);
/* Manual insert at a known screen-word address: x/y in PS1 screen pixels, sz per-vertex SZ3 (0..65535). */
int pc_gte_vertex_record(void *addr, double x, double y, uint32_t sz);
/* P6: attach a moving-object key (object record and model vertex source address) to a live screen-word record;
 * copy/derive propagate it. Returns 1 when a live entry was tagged, 0 on a miss or NULL. */
int pc_gte_vertex_set_motion_key(void *addr, const void *object_record, const void *vertex_source);

#endif /* PC_GTE_STATE_H */
