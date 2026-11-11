/* SPU reverb (D9 S14; rules and tags in docs/sound-d9-reverb.md), written from psx-spx "SPU Reverb Registers", "SPU Reverb
 * Formula" (with "Reverb Buffer Resampling" and "Reverb Computation Order") and "SPU Reverb Examples" (the presets). No other
 * implementation was read. The work area is sound RAM itself, the same RAM the voices play from. Integer only, deterministic.
 * Not modelled: the vIIR = -8000h quirk (no preset has it), reverb IRQs, the external and CD reverb inputs. */
#include "spu.h"

#include <string.h>

#define S16_MIN (-0x8000)
#define S16_MAX 0x7FFF
#define FIR_TAPS 39
#define ADDR_UNIT 8u                        /* src/dst/disp registers count 8-byte units */

/* The 32 registers 1F801DC0h..1F801DFFh in port order. Left/right pairs: the right register is the next one. */
enum {
    R_DAPF1, R_DAPF2, R_VIIR, R_VCOMB1, R_VCOMB2, R_VCOMB3, R_VCOMB4, R_VWALL,
    R_VAPF1, R_VAPF2, R_MSAME, R_MSAME_R, R_MCOMB1, R_MCOMB1_R, R_MCOMB2, R_MCOMB2_R,
    R_DSAME, R_DSAME_R, R_MDIFF, R_MDIFF_R, R_MCOMB3, R_MCOMB3_R, R_MCOMB4, R_MCOMB4_R,
    R_DDIFF, R_DDIFF_R, R_MAPF1, R_MAPF1_R, R_MAPF2, R_MAPF2_R, R_VIN, R_VIN_R,
    R_COUNT
};

typedef struct ReverbPreset {
    u32 size;                               /* the work area in bytes: mBASE = (80000h - size) / 8 */
    u16 reg[R_COUNT];
} ReverbPreset;
NATIVE_ONLY(ReverbPreset);

/* psx-spx "SPU Reverb Examples", by the reverb type the library is given (docs/sound-d9-reverb.md, the type numbers). */
static const ReverbPreset presets[PC_SPU_REVERB_MODES] = {
    [1] = { 0x26C0, { /* Room */
        0x007D, 0x005B, 0x6D80, 0x54B8, 0xBED0, 0x0000, 0x0000, 0xBA80,
        0x5800, 0x5300, 0x04D6, 0x0333, 0x03F0, 0x0227, 0x0374, 0x01EF,
        0x0334, 0x01B5, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x01B4, 0x0136, 0x00B8, 0x005C, 0x8000, 0x8000 } },
    [2] = { 0x1F40, { /* Studio Small */
        0x0033, 0x0025, 0x70F0, 0x4FA8, 0xBCE0, 0x4410, 0xC0F0, 0x9C00,
        0x5280, 0x4EC0, 0x03E4, 0x031B, 0x03A4, 0x02AF, 0x0372, 0x0266,
        0x031C, 0x025D, 0x025C, 0x018E, 0x022F, 0x0135, 0x01D2, 0x00B7,
        0x018F, 0x00B5, 0x00B4, 0x0080, 0x004C, 0x0026, 0x8000, 0x8000 } },
    [3] = { 0x4840, { /* Studio Medium */
        0x00B1, 0x007F, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xB4C0,
        0x5280, 0x4EC0, 0x0904, 0x076B, 0x0824, 0x065F, 0x07A2, 0x0616,
        0x076C, 0x05ED, 0x05EC, 0x042E, 0x050F, 0x0305, 0x0462, 0x02B7,
        0x042F, 0x0265, 0x0264, 0x01B2, 0x0100, 0x0080, 0x8000, 0x8000 } },
    [4] = { 0x6FE0, { /* Studio Large */
        0x00E3, 0x00A9, 0x6F60, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xA680,
        0x5680, 0x52C0, 0x0DFB, 0x0B58, 0x0D09, 0x0A3C, 0x0BD9, 0x0973,
        0x0B59, 0x08DA, 0x08D9, 0x05E9, 0x07EC, 0x04B0, 0x06EF, 0x03D2,
        0x05EA, 0x031D, 0x031C, 0x0238, 0x0154, 0x00AA, 0x8000, 0x8000 } },
    [5] = { 0xADE0, { /* Hall */
        0x01A5, 0x0139, 0x6000, 0x5000, 0x4C00, 0xB800, 0xBC00, 0xC000,
        0x6000, 0x5C00, 0x15BA, 0x11BB, 0x14C2, 0x10BD, 0x11BC, 0x0DC1,
        0x11C0, 0x0DC3, 0x0DC0, 0x09C1, 0x0BC4, 0x07C1, 0x0A00, 0x06CD,
        0x09C2, 0x05C1, 0x05C0, 0x041A, 0x0274, 0x013A, 0x8000, 0x8000 } },
    [6] = { 0xF6C0, { /* Space Echo */
        0x033D, 0x0231, 0x7E00, 0x5000, 0xB400, 0xB000, 0x4C00, 0xB000,
        0x6000, 0x5400, 0x1ED6, 0x1A31, 0x1D14, 0x183B, 0x1BC2, 0x16B2,
        0x1A32, 0x15EF, 0x15EE, 0x1055, 0x1334, 0x0F2D, 0x11F6, 0x0C5D,
        0x1056, 0x0AE1, 0x0AE0, 0x07A2, 0x0464, 0x0232, 0x8000, 0x8000 } },
    [7] = { 0x18040, { /* Chaos Echo */
        0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x8100,
        0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000,
        0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000 } },
    [8] = { 0x18040, { /* Delay */
        0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000,
        0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000 } },
    [9] = { 0x3C00, { /* Half Echo */
        0x0017, 0x0013, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0x8500,
        0x5F80, 0x54C0, 0x0371, 0x02AF, 0x02E5, 0x01DF, 0x02B0, 0x01D7,
        0x0358, 0x026A, 0x01D6, 0x011E, 0x012D, 0x00B1, 0x011F, 0x0059,
        0x01A0, 0x00E3, 0x0058, 0x0040, 0x0028, 0x0014, 0x8000, 0x8000 } },
};

/* psx-spx "Reverb Buffer Resampling": used for the 44,100 Hz -> 22,050 Hz input and the 22,050 Hz -> 44,100 Hz output. */
static const int16_t fir[FIR_TAPS] = {
    -0x0001, 0, 0x0002, 0, -0x000A, 0, 0x0023, 0, -0x0067, 0, 0x010A, 0, -0x0268, 0, 0x0534, 0,
    -0x0B90, 0, 0x2806, 0x4000, 0x2806, 0, -0x0B90, 0, 0x0534, 0, -0x0268, 0, 0x010A, 0, -0x0067, 0,
    0x0023, 0, -0x000A, 0, 0x0002, 0, -0x0001,
};

typedef struct ReverbState {
    PcSpuReverb cfg;                        /* vol_l/vol_r = vLOUT/vROUT, on_mask = EON, enable = SPUCNT bit 7 */
    int active;                             /* 0: no work area yet (reset), or a type without a preset given to pc_spu_reverb_set */
    u16 reg[R_COUNT];                       /* the 32 registers 1F801DC0h..1F801DFEh as written */
    u16 mbase;                              /* the mBASE register (8-byte units) */
    u16 spucnt;                             /* SPUCNT as last written through pc_spu_reverb_reg_write (only bit 7 is the unit's) */
    u32 base;                               /* mBASE in bytes */
    u32 cur;                                /* BufferAddress in bytes */
    u32 frame;                              /* 44,100 Hz frames since reset: even = left, odd = right */
    u32 pos;                                /* the newest slot of the histories */
    int16_t in[2][FIR_TAPS];
    int16_t out[2][FIR_TAPS];
} ReverbState;
NATIVE_ONLY(ReverbState);

static ReverbState rv;
static PcSpuRegObserver reg_observer;       /* kept across pc_spu_reverb_reset, like the key observer */

static s32 clamp16(int64_t x) {
    return x < S16_MIN ? S16_MIN : x > S16_MAX ? S16_MAX : (s32)x;
}

/* [P] "The multiplication results are divided by +8000h". [A] as an arithmetic shift, like the mixer's volume products. */
static int64_t vmul(int64_t a, s32 b) {
    return (a * b) >> 15;
}

static s32 reg_vol(int r) {
    return (s32)(int16_t)rv.reg[r];
}

/* [P] A byte offset from BufferAddress, wrapped within mBASE..7FFFEh. */
static u32 wrap(int64_t offset) {
    int64_t span = (int64_t)PC_SPU_RAM_SIZE - rv.base;
    int64_t at = ((int64_t)rv.cur - rv.base + offset) % span;

    return rv.base + (u32)(at < 0 ? at + span : at);
}

static s32 rd(int64_t offset) {
    return pc_spu_ram_get16(wrap(offset));
}

/* [P] Written values saturate to 16 bits; with SPUCNT bit 7 clear nothing is written, the reads still happen. */
static void wr(int64_t offset, int64_t value) {
    if (rv.cfg.enable) {
        pc_spu_ram_set16(wrap(offset), (int16_t)clamp16(value));
    }
}

static int64_t reg_off(int r) {
    return (int64_t)rv.reg[r] * ADDR_UNIT;
}

/* The IIR write of SAME and DIFF. [P] the formula (in + [d]*vWALL - [m-2])*vIIR + [m-2]; [R] its rounding (D9 S20, recording R3:
 * psx-spx gives none): the product with vIIR and the one with 8000h - vIIR are floored apart, (in + [d]*vWALL)*vIIR + [m-2]*(8000h
 * - vIIR). Every SAME/DIFF pair of R3's newest steps (324) fits this form; one floor over the difference fits 209
 * (docs/sound-d9-reverb.md, "Work area: native against R3"). */
static int64_t iir(int64_t in, s32 wall_src, s32 prev, s32 viir, s32 vwall) {
    return vmul(in + vmul(wall_src, vwall), viir) + vmul(prev, 0x8000 - viir);
}

/* One channel's 22,050 Hz step, c = 0 left, 1 right: the formula's expressions, the memory accesses in the order of "Reverb
 * Computation Order". input is the resampled mix. Returns the reverb output before the output resampler. */
static s32 step(int c, s32 input) {
    s32 viir = reg_vol(R_VIIR), vwall = reg_vol(R_VWALL), vapf1 = reg_vol(R_VAPF1), vapf2 = reg_vol(R_VAPF2);
    int64_t in = vmul(input, reg_vol(R_VIN + c));
    s32 dsame = rd(reg_off(R_DSAME + c));
    s32 same_prev = rd(reg_off(R_MSAME + c) - 2);
    s32 ddiff = rd(reg_off(R_DDIFF + (c ^ 1)));         /* the other side's */
    s32 diff_prev, comb1, comb2, comb3, comb4, apf1, apf2;
    int64_t lout, stage;

    wr(reg_off(R_MSAME + c), iir(in, dsame, same_prev, viir, vwall));
    diff_prev = rd(reg_off(R_MDIFF + c) - 2);
    comb1 = rd(reg_off(R_MCOMB1 + c));
    wr(reg_off(R_MDIFF + c), iir(in, ddiff, diff_prev, viir, vwall));
    comb2 = rd(reg_off(R_MCOMB2 + c));
    comb3 = rd(reg_off(R_MCOMB3 + c));
    comb4 = rd(reg_off(R_MCOMB4 + c));
    apf1 = rd(reg_off(R_MAPF1 + c) - reg_off(R_DAPF1));
    apf2 = rd(reg_off(R_MAPF2 + c) - reg_off(R_DAPF2));
    lout = vmul(comb1, reg_vol(R_VCOMB1)) + vmul(comb2, reg_vol(R_VCOMB2)) + vmul(comb3, reg_vol(R_VCOMB3)) +
        vmul(comb4, reg_vol(R_VCOMB4));
    stage = lout - vmul(apf1, vapf1);
    wr(reg_off(R_MAPF1 + c), stage);
    lout = vmul(stage, vapf1) + apf1;
    stage = lout - vmul(apf2, vapf2);
    wr(reg_off(R_MAPF2 + c), stage);
    lout = vmul(stage, vapf2) + apf2;
    return clamp16(vmul(lout, c ? rv.cfg.vol_r : rv.cfg.vol_l));
}

static int64_t fir_sum(const int16_t *hist) {
    int64_t acc = 0;
    int k;

    for (k = 0; k < FIR_TAPS; k++) {
        acc += (int64_t)fir[k] * hist[(rv.pos + FIR_TAPS - (u32)k) % FIR_TAPS];
    }
    return acc;
}

void pc_spu_reverb_reset(void) {
    memset(&rv, 0, sizeof(rv));
}

void pc_spu_reverb_set(const PcSpuReverb *p) {
    u32 old_mode = rv.cfg.mode;

    if (p == NULL) {
        return;
    }
    rv.cfg = *p;
    rv.cfg.on_mask &= (1u << PC_SPU_VOICES) - 1;
    if (rv.cfg.mode != old_mode) {
        /* [A] type 0 and an unknown type: no processing (psx-spx's "Reverb off" example is silent in a 16-byte dummy area). */
        const ReverbPreset *preset = rv.cfg.mode < PC_SPU_REVERB_MODES && presets[rv.cfg.mode].size != 0 ? &presets[rv.cfg.mode]
                                                                                                         : NULL;

        rv.active = preset != NULL;
        if (preset != NULL) {
            memcpy(rv.reg, preset->reg, sizeof(rv.reg));
            rv.base = PC_SPU_RAM_SIZE - preset->size;
            rv.mbase = (u16)(rv.base / ADDR_UNIT);
            rv.cur = rv.base;                   /* [P] writing mBASE also sets the buffer address */
        }
    }
}

int pc_spu_reverb_preset(u32 type, u16 *regs, u16 *mbase) {
    if (type >= PC_SPU_REVERB_MODES || presets[type].size == 0) {
        return -1;
    }
    memcpy(regs, presets[type].reg, sizeof(presets[type].reg));
    *mbase = (u16)((PC_SPU_RAM_SIZE - presets[type].size) / ADDR_UNIT);
    return 0;
}

void pc_spu_observe_reverb_regs(PcSpuRegObserver observer) {
    reg_observer = observer;
}

/* D9 S20: the library's stores, as the port sees them. [P] the register map; [P] an mBASE write sets the buffer address too; the
 * unit then runs on the registers as written, whatever they hold (psx-spx: the hardware has no reverb off; a silent setting is
 * zero volumes in a small dummy area, which is what the library's type 0 writes, R1). */
void pc_spu_reverb_reg_write(u32 reg, u16 value) {
    if (reg_observer) {
        reg_observer(reg, value);
    }
    switch (reg) {
    case PC_SPU_REG_VLOUT: rv.cfg.vol_l = (int16_t)value; break;
    case PC_SPU_REG_VROUT: rv.cfg.vol_r = (int16_t)value; break;
    case PC_SPU_REG_EON_LO: rv.cfg.on_mask = (rv.cfg.on_mask & ~0xFFFFu) | value; break;
    case PC_SPU_REG_EON_HI: rv.cfg.on_mask = (rv.cfg.on_mask & 0xFFFFu) | ((u32)value << 16 & ((1u << PC_SPU_VOICES) - 1)); break;
    case PC_SPU_REG_MBASE:
        rv.mbase = value;
        rv.base = (u32)value * ADDR_UNIT;
        rv.cur = rv.base;
        rv.active = 1;
        break;
    case PC_SPU_REG_SPUCNT:
        rv.spucnt = value;
        rv.cfg.enable = value >> 7 & 1u;
        break;
    default:
        if (reg >= PC_SPU_REG_REVERB && reg < PC_SPU_REG_REVERB + 2u * R_COUNT && (reg & 1u) == 0) {
            rv.reg[(reg - PC_SPU_REG_REVERB) / 2u] = value;
        }
        break;
    }
}

u16 pc_spu_reverb_reg_read(u32 reg) {
    switch (reg) {
    case PC_SPU_REG_VLOUT: return (u16)rv.cfg.vol_l;
    case PC_SPU_REG_VROUT: return (u16)rv.cfg.vol_r;
    case PC_SPU_REG_EON_LO: return (u16)rv.cfg.on_mask;
    case PC_SPU_REG_EON_HI: return (u16)(rv.cfg.on_mask >> 16);
    case PC_SPU_REG_MBASE: return rv.mbase;
    case PC_SPU_REG_SPUCNT: return (u16)((rv.spucnt & ~0x80u) | (rv.cfg.enable ? 0x80u : 0u));
    default:
        if (reg >= PC_SPU_REG_REVERB && reg < PC_SPU_REG_REVERB + 2u * R_COUNT && (reg & 1u) == 0) {
            return rv.reg[(reg - PC_SPU_REG_REVERB) / 2u];
        }
        return 0;
    }
}

void pc_spu_reverb_position(u32 *base, u32 *cur, u32 *frame) {
    *base = rv.base;
    *cur = rv.cur;
    *frame = rv.frame;
}

PcSpuReverb pc_spu_reverb_get(void) {
    return rv.cfg;
}

void pc_spu_reverb_voice(int v, int on) {
    if (v < 0 || v >= PC_SPU_VOICES) {
        return;
    }
    if (on) {
        rv.cfg.on_mask |= 1u << v;
    } else {
        rv.cfg.on_mask &= ~(1u << v);
    }
}

int pc_spu_reverb_active(void) {
    return rv.active;
}

/* [P] one 44,100 Hz cycle for the left calculation, the next for the right; the buffer address moves after the pair.
 * [A] the frame pairing starts on left at reset, the input FIR's sum is scaled by 1 and the output's by 2 (the zero-stuffed
 * stream would otherwise lose half its level); psx-spx gives the coefficients only. */
void pc_spu_reverb_frame(s32 in_l, s32 in_r, s32 *wet) {
    int c;
    s32 made;

    wet[0] = wet[1] = 0;
    if (!rv.active) {
        return;
    }
    rv.pos = (rv.pos + 1) % FIR_TAPS;
    rv.in[0][rv.pos] = (int16_t)clamp16(in_l);
    rv.in[1][rv.pos] = (int16_t)clamp16(in_r);
    c = (int)(rv.frame & 1);
    made = step(c, clamp16(fir_sum(rv.in[c]) >> 15));
    rv.out[c][rv.pos] = (int16_t)made;
    rv.out[c ^ 1][rv.pos] = 0;
    wet[0] = clamp16(fir_sum(rv.out[0]) >> 14);
    wet[1] = clamp16(fir_sum(rv.out[1]) >> 14);
    if (c) {
        u32 next = (rv.cur + 2) & (PC_SPU_RAM_SIZE - 2);

        rv.cur = next < rv.base ? rv.base : next;
    }
    rv.frame++;
}
