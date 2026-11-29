/* SPU probe. Two invented ADPCM blocks, one KON, no KOFF.
 * The standalone runner reads halfword ticks, ENDX bit 0 and ENVX per row.
 * The card guest uses 32-bit ticks and appends its upload diagnostics.
 * Timer 2 is CPU/8 (96 ticks per SPU sample).
 */
.set noreorder
.set noat
.text
.globl _start, results, results_end, finished_spin

.equ SPU_BASE, 0x1f801c00
.equ TIMER2_BASE, 0x1f801120
.equ BLOCK_ADDR, 0x0400  /* 0x2000 bytes in SPU RAM */
.equ TICKS_PER_SAMPLE, 96
.equ STEP_TICKS, 4 * TICKS_PER_SAMPLE
.equ LAST_DENSE, 128 * TICKS_PER_SAMPLE
.ifdef ENVX_CARD
.equ LATE_STEP, 256 * TICKS_PER_SAMPLE
.equ LATE_TICKS, 2048 * TICKS_PER_SAMPLE
.equ ROW_COUNT, 42
.equ ROW_SIZE, 8
.equ UPLOAD_DIAGNOSTICS_SIZE, 38
.equ BOOT_TICKS, 0xffffffff
.set _start, card_boot
.else
.equ LATE_TICKS, 512 * TICKS_PER_SAMPLE
.equ ROW_COUNT, 35
.equ ROW_SIZE, 6
.equ BOOT_TICKS, 0xffff
_start:
.endif
measure_start:
    li      $s0, SPU_BASE
    li      $s1, TIMER2_BASE
    sh      $zero, 0x1aa($s0)      /* disable SPU, stop RAM transfer */
    li      $t0, 0x0200
    sh      $t0, 4($s1)           /* timer 2 free running at system clock / 8 */
    li      $t0, 32 * TICKS_PER_SAMPLE
1:
    lhu     $t1, 0($s1)
    nop
    sltu    $t1, $t1, $t0
    bnez    $t1, 1b
    nop

.ifdef ENVX_CARD
    jal     verified_upload
    nop
.else
    li      $t0, 4
    sh      $t0, 0x1ac($s0)      /* standard 512 KiB RAM configuration */
    li      $t0, BLOCK_ADDR
    sh      $t0, 0x1a6($s0)
    la      $t0, stream
    addiu   $t1, $t0, 32
2:
    lhu     $t2, 0($t0)
    addiu   $t0, $t0, 2
    sh      $t2, 0x1a8($s0)
    bne     $t0, $t1, 2b
    nop
    li      $t0, 0xc010
    sh      $t0, 0x1aa($s0)      /* enable, unmute, manual transfer */
3:
    lhu     $t1, 0x1ae($s0)
    nop
    andi    $t1, $t1, 0x0430     /* mode applied and FIFO no longer busy */
    li      $t2, 0x0010
    bne     $t1, $t2, 3b
    nop
    li      $t0, 0xc000
    sh      $t0, 0x1aa($s0)      /* transfer stopped */
.endif
    sh      $zero, 0x190($s0)    /* no FM, noise, or reverb send */
    sh      $zero, 0x194($s0)
    sh      $zero, 0x198($s0)
    li      $t0, 0x2000
    sh      $t0, 0x000($s0)      /* voice 0 left/right gain */
    sh      $t0, 0x002($s0)
    li      $t0, 0x1000
    sh      $t0, 0x004($s0)      /* 1 ADPCM sample per SPU sample */
    li      $t0, BLOCK_ADDR
    sh      $t0, 0x006($s0)      /* sample start */
    sh      $t0, 0x00e($s0)      /* valid repeat address even for code 1 */
    li      $t0, 0x000f
    sh      $t0, 0x008($s0)      /* fast attack, high sustain level */
    li      $t0, 0x1fc0
    sh      $t0, 0x00a($s0)      /* slow positive sustain */

    la      $s2, results
    li      $a0, BOOT_TICKS
    jal     sample
    nop
    li      $t0, 1
    sh      $zero, 0($s1)
    sh      $t0, 0x188($s0)      /* voice 0 KON */
    move    $s3, $zero
    li      $s4, LAST_DENSE
    li      $s5, LATE_TICKS
4:
    lhu     $a0, 0($s1)
    nop
.ifdef ENVX_CARD
    /* Each target is less than half a timer wrap from the previous row.
     * Sign-extend (counter - target) modulo 65536, then recover full ticks.
     */
    subu    $t1, $a0, $s3
    sll     $t1, $t1, 16
    bltz    $t1, 4b
    sra     $t1, $t1, 16
    addu    $a0, $s3, $t1
.else
    sltu    $t1, $a0, $s3
    bnez    $t1, 4b
    nop
.endif
    jal     sample
    nop
    beq     $s3, $s5, finished_spin
    nop
.ifdef ENVX_CARD
    sltu    $t0, $s3, $s4
    beqz    $t0, late_row
    nop
    b       4b
    addiu   $s3, $s3, STEP_TICKS
late_row:
    /* The first late target is +256; subsequent targets are +256 apart. */
    bne     $s3, $s4, 4b
    addiu   $s3, $s3, LATE_STEP
    b       4b
    li      $s3, LATE_STEP
.else
    bne     $s3, $s4, 4b
    addiu   $s3, $s3, STEP_TICKS
    b       4b
    move    $s3, $s5
.endif

finished_spin:
.ifdef ENVX_CARD
    b       card_save
.else
    b       finished_spin
.endif
    nop

sample:
    lhu     $t0, 0x19c($s0)
    lhu     $t1, 0x00c($s0)
    andi    $t0, $t0, 1
.ifdef ENVX_CARD
    sw      $a0, 0($s2)
    sh      $t0, 4($s2)
    sh      $t1, 6($s2)
.else
    sh      $a0, 0($s2)
    sh      $t0, 2($s2)
    sh      $t1, 4($s2)
.endif
    jr      $ra
    addiu   $s2, $s2, ROW_SIZE

.ifdef ENVX_CARD
/* SPUCNT is enabled while stopped. Stage the whole FIFO before requesting
 * Manual Write, then wait for the delayed SPUSTAT mode and busy separately.
 * s6 holds the return address across wait_spu; s7 points into the save payload.
 */
verified_upload:
    move    $s6, $ra
    la      $s7, upload_diagnostics
    li      $t0, 4
    sh      $t0, 0x1ac($s0)      /* one 512 KiB RAM bank */
    li      $t0, 0xc000
    sh      $t0, 0x1aa($s0)
    li      $a0, 0x043f         /* stopped, no transfer busy */
    move    $a1, $zero
    jal     wait_spu
    li      $a2, 1
    li      $t0, BLOCK_ADDR
    sh      $t0, 0x1a6($s0)
    la      $t0, stream
    addiu   $t1, $t0, 32
.ifdef ENVX_BAD_UPLOAD
    /* Deliberately send the wrong first halfword, keeping the end block. */
    li      $t2, 0x0005
    sh      $t2, 0x1a8($s0)
    addiu   $t0, $t0, 2
.endif
fill_fifo:
    lhu     $t2, 0($t0)
    addiu   $t0, $t0, 2
    sh      $t2, 0x1a8($s0)
    bne     $t0, $t1, fill_fifo
    nop
    li      $t0, 0xc010
    sh      $t0, 0x1aa($s0)
    li      $a0, 0x003f
    li      $a1, 0x0010
    jal     wait_spu
    li      $a2, 2
    li      $a0, 0x0400
    move    $a1, $zero
    jal     wait_spu
    li      $a2, 3
    lhu     $t0, 0x1aa($s0)
    lhu     $t1, 0x1ae($s0)
    sh      $t0, 0($s7)
    sh      $t1, 2($s7)

    li      $t0, 0xc000
    sh      $t0, 0x1aa($s0)
    li      $a0, 0x003f
    move    $a1, $zero
    jal     wait_spu
    li      $a2, 4
    li      $t0, BLOCK_ADDR
    sh      $t0, 0x1a6($s0)      /* reload the DMA cursor at the upload start */
    lui     $t0, 0x1f80
    lw      $t3, 0x10f0($t0)    /* DPCR */
    lw      $t4, 0x1014($t0)    /* DEV4_CTRL (SPU bus timing) */
    lui     $t2, 0x0008
    or      $t2, $t2, $t3
    sw      $t2, 0x10f0($t0)    /* enable DMA4, preserve other channels */
    li      $t2, 0x220931e1
    sw      $t2, 0x1014($t0)    /* stable DMA reads require the nonzero field */
    li      $t2, 0xc030
    sh      $t2, 0x1aa($s0)
    li      $a0, 0x003f
    li      $a1, 0x0030
    jal     wait_spu
    li      $a2, 5

    la      $t5, dma_buffer
    sll     $t2, $t5, 8
    srl     $t2, $t2, 8
    sw      $t2, 0x10c0($t0)    /* DMA4 MADR: physical RAM address */
    li      $t2, 0x00010010
    sw      $t2, 0x10c4($t0)    /* one block of 16 words */
    li      $t2, 0x01000200
    sw      $t2, 0x10c8($t0)    /* request mode, SPU to CPU RAM */
    li      $t8, 0x10000
wait_dma:
    lw      $t1, 0x10c8($t0)
    addiu   $t8, $t8, -1
    sll     $t1, $t1, 7
    bgez    $t1, dma_complete
    nop
    bnez    $t8, wait_dma
    nop
    b       fail_spu_transfer
    li      $a2, 6
dma_complete:
    sw      $t3, 0x10f0($t0)
    sw      $t4, 0x1014($t0)
    li      $t0, 0xc000
    sh      $t0, 0x1aa($s0)
    li      $a0, 0x043f
    move    $a1, $zero
    jal     wait_spu
    li      $a2, 7

    lui     $t0, 0xa000
    or      $t5, $t5, $t0       /* read the DMA buffer uncached */
    la      $t0, stream
    addiu   $t1, $t0, 32
    addiu   $t2, $s7, 6
    move    $t6, $zero
copy_spu_readback:
    lhu     $t3, 0($t5)
    lhu     $t4, 0($t0)
    sh      $t3, 0($t2)
    xor     $t4, $t4, $t3
    or      $t6, $t6, $t4
    addiu   $t5, $t5, 2
    addiu   $t2, $t2, 2
    addiu   $t0, $t0, 2
    bne     $t0, $t1, copy_spu_readback
    nop
    sltiu   $t6, $t6, 1
    jr      $s6
    sh      $t6, 4($s7)         /* 1 if all 32 bytes match */

wait_spu:
    li      $t8, 0x10000
wait_status:
    lhu     $t9, 0x1ae($s0)
    addiu   $t8, $t8, -1
    and     $t9, $t9, $a0
    beq     $t9, $a1, status_ready
    nop
    bnez    $t8, wait_status
    nop
    b       fail_spu_transfer
    nop
status_ready:
    jr      $ra
    nop
.endif

.balign 4
stream:
    .byte   0x04, 0x00            /* filter 0, shift 4, normal block */
    .fill   14, 1, 0x71
    .byte   0x04, 0x01            /* end, no repeat and no loop-start */
    .fill   14, 1, 0x71
.balign 4
results:
    .space  ROW_COUNT * ROW_SIZE
.ifdef ENVX_CARD
upload_diagnostics:
    .space  UPLOAD_DIAGNOSTICS_SIZE
.endif
results_end:
.ifdef ENVX_CARD
.balign 4
dma_buffer:
    .space  64
.endif
