/* Standalone SPU probe. Two invented ADPCM blocks, one KON, no KOFF.
 * The RAM mailbox contains little-endian halfwords: timer ticks, ENDX bit 0,
 * ENVX, for each row. 0xffff ticks marks the pre-KON row. Timer 2 is CPU/8
 * (96 timer ticks per SPU sample). The completed table needs no BIOS calls.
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
.equ LATE_TICKS, 512 * TICKS_PER_SAMPLE
.equ ROW_COUNT, 35

.ifdef ENVX_CARD
.set _start, card_boot
.else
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
    li      $a0, 0xffff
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
    sltu    $t1, $a0, $s3
    bnez    $t1, 4b
    nop
    jal     sample
    nop
    beq     $s3, $s5, finished_spin
    nop
    bne     $s3, $s4, 4b
    addiu   $s3, $s3, STEP_TICKS
    b       4b
    move    $s3, $s5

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
    sh      $a0, 0($s2)
    sh      $t0, 2($s2)
    sh      $t1, 4($s2)
    jr      $ra
    addiu   $s2, $s2, 6

.balign 4
stream:
    .byte   0x04, 0x00            /* filter 0, shift 4, normal block */
    .fill   14, 1, 0x71
    .byte   0x04, 0x01            /* end, no repeat and no loop-start */
    .fill   14, 1, 0x71
.balign 4
results:
    .space  ROW_COUNT * 6
results_end:
