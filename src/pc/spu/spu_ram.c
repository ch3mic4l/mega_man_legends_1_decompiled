/* The SPU's 512 KiB sound RAM (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"), from psx-spx "SPU Overview" / "SPU Memory layout"
 * (512 KiB, addressed in bytes from 0). Every access is bounds-checked: a span that leaves the RAM is refused whole, nothing
 * copied. The DMA rounding (PC_SPU_DMA_BLOCK_BYTES) is the one figure not from psx-spx: observed in PCSX-Redux (a run, not its
 * source; docs/sound-d9-study.md) and listed as an acknowledged deviation. No other implementation was read. */
#include "spu.h"

#include <string.h>

static u8 spu_ram[PC_SPU_RAM_SIZE];

/* 1 when [addr, addr + n) lies inside sound RAM (written so that no sum can overflow) */
static int span_ok(u32 addr, u32 n) {
    return addr < PC_SPU_RAM_SIZE && n <= PC_SPU_RAM_SIZE - addr;
}

void pc_spu_ram_clear(void) {
    memset(spu_ram, 0, sizeof(spu_ram));
}

int pc_spu_write(u32 addr, const void *src, u32 n) {
    if (!span_ok(addr, n) || (n != 0 && src == NULL)) {
        return -1;
    }
    if (n != 0) {
        memcpy(spu_ram + addr, src, n);
    }
    return 0;
}

int pc_spu_read(u32 addr, void *dst, u32 n) {
    if (!span_ok(addr, n) || (n != 0 && dst == NULL)) {
        return -1;
    }
    if (n != 0) {
        memcpy(dst, spu_ram + addr, n);
    }
    return 0;
}

u32 pc_spu_dma_span(u32 n) {
    u32 blocks = n / PC_SPU_DMA_BLOCK_BYTES + (n % PC_SPU_DMA_BLOCK_BYTES != 0);

    if (blocks > PC_SPU_RAM_SIZE / PC_SPU_DMA_BLOCK_BYTES) {
        return PC_SPU_RAM_SIZE + PC_SPU_DMA_BLOCK_BYTES;    /* larger than the RAM: every caller refuses it */
    }
    return blocks * PC_SPU_DMA_BLOCK_BYTES;
}

int pc_spu_dma_write(u32 addr, const void *src, u32 src_len, u32 n) {
    u32 span = pc_spu_dma_span(n);

    if (span > src_len || pc_spu_write(addr, src, span) != 0) {
        return -1;
    }
    return (int)span;
}

/* The voice's read of one block: an address is taken modulo the RAM size, so a block that starts in the last 15 bytes reads on
 * from address 0. [A] psx-spx does not say what the hardware does past the end; the libraries never place a sample there. */
void pc_spu_ram_block(u32 addr, u8 *dst) {
    u32 k;

    for (k = 0; k < PC_SPU_BLOCK_BYTES; k++) {
        dst[k] = spu_ram[(addr + k) & (PC_SPU_RAM_SIZE - 1)];
    }
}

s32 pc_spu_ram_get16(u32 addr) {
    addr &= PC_SPU_RAM_SIZE - 2;
    return (s32)(int16_t)(u16)(spu_ram[addr] | (u16)(spu_ram[addr + 1] << 8));
}

void pc_spu_ram_set16(u32 addr, int16_t value) {
    addr &= PC_SPU_RAM_SIZE - 2;
    spu_ram[addr] = (u8)((u16)value & 0xFF);
    spu_ram[addr + 1] = (u8)((u16)value >> 8);
}
