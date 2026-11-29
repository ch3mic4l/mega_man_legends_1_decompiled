/* Appended to r4_envx_end.S by r4_envx_card.py with ENVX_CARD defined.
 * The BIOS call ABI and card directory are documented in psx-spx.
 */
.equ CARD_BLOCK, 8192
.equ CARD_SECTOR, 128
.equ CREATE_ONE_BLOCK, 0x10202  /* one block, create-only, write */
.equ BLUE,    0x02ff0000       /* GP0(02h): BGR */
.equ GREEN,   0x0200ff00
.equ RED,     0x020000ff
.equ PINK,    0x028000ff
.equ MAGENTA, 0x02ff00ff
.equ PURPLE,  0x02ff0080

.macro bios table, function
    li      $t2, \table
    jalr    $t2
    li      $t1, \function
.endm

.balign 4
card_boot:
    mfc0    $t0, $12
    li      $t1, -2
    and     $t0, $t0, $t1
    mtc0    $t0, $12             /* mask the CPU IRQ before the shared probe */
    nop
    li      $sp, 0x801ffef0      /* stack with a BIOS argument save area */
    lui     $t0, 0x1f80
    li      $t2, 0x08000001      /* NTSC, 320 x 240, noninterlaced, 15 bit */
    sw      $zero, 0x1814($t0)   /* GP1 reset */
    sw      $t2, 0x1814($t0)
    li      $t2, 0x06c60260      /* horizontal display range */
    sw      $t2, 0x1814($t0)
    li      $t2, 0x07042018      /* vertical display range: 24..264 */
    sw      $t2, 0x1814($t0)
    li      $t2, 0x05000000      /* display the VRAM region filled below */
    sw      $t2, 0x1814($t0)
    li      $a0, BLUE
    jal     paint_screen
    nop
    li      $t2, 0x03000000      /* enable display after clearing VRAM */
    sw      $t2, 0x1814($t0)
    b       measure_start
    nop

card_save:
    li      $sp, 0x801ffef0
    bios    0xb0, 0x18          /* ResetEntryInt: use the default IRQ return */
    nop
    li      $a0, 3
    move    $a1, $zero
    bios    0xc0, 0x0a          /* let VBlank reach the Pad/Card IRQ handler */
    nop
    li      $a0, 2              /* ExitCriticalSection: restore CPU IRQs */
    syscall
    nop
    bios    0xb0, 0x4c          /* StopCARD2, clear state left by the shell */
    nop
    bios    0xb0, 0x14          /* StopPAD2, dequeue the shared IRQ handler */
    nop
    la      $a0, pad1
    li      $a1, 0x22
    la      $a2, pad2
    li      $a3, 0x22
    bios    0xb0, 0x12          /* InitPAD2 */
    nop
    bios    0xb0, 0x13          /* StartPAD2 */
    nop
    move    $a0, $zero
    bios    0xb0, 0x4a          /* InitCARD2, card transfers only */
    nop
    bios    0xb0, 0x4b          /* StartCARD2 */
    nop
    li      $a0, 1
    bios    0xb0, 0x5b          /* let the Pad/Card handler acknowledge VBlank */
    nop

    /* Read-only preflight before _bu_init and file open, which can write
     * a reserved card-change test frame.
     * The card-change flag can remain set until a write. Permit it per read.
     */
    move    $s0, $zero           /* sector (header, then 15 directory entries) */
    la      $s1, readback
    move    $s2, $zero           /* bitmap of free blocks */
    move    $s3, $zero           /* bitmap of blocks linked by allocated entries */
read_directory:
    bios    0xb0, 0x50          /* _new_card */
    nop
    move    $a0, $zero          /* physical slot 1 */
    move    $a1, $s0
    move    $a2, $s1
    bios    0xb0, 0x4f          /* _card_read */
    li      $t0, 1
    bne     $v0, $t0, card_error
    nop
    move    $a0, $zero
    bios    0xb0, 0x5d          /* _card_wait */
    li      $t0, 1
    bne     $v0, $t0, card_error
    move    $t0, $s1
    addiu   $t1, $s1, CARD_SECTOR
    move    $t2, $zero
1:
    lbu     $t3, 0($t0)
    addiu   $t0, $t0, 1
    bne     $t0, $t1, 1b
    xor     $t2, $t2, $t3
    bnez    $t2, card_error
    sltiu   $t1, $s0, 16
    beqz    $t1, check_remap
    nop
    bnez    $s0, check_entry
    lhu     $t0, 0($s1)
    li      $t1, 0x434d         /* MC */
    bne     $t0, $t1, card_error
    nop
    b       next_entry
    nop

check_entry:
    lw      $t0, 0($s1)
    nop
    addiu   $t1, $t0, -0xa0     /* A0..A3 are free (including deleted) */
    sltiu   $t1, $t1, 4
    bnez    $t1, free_entry
    addiu   $t1, $t0, -0x51     /* 51..53 are allocated */
    sltiu   $t1, $t1, 3
    beqz    $t1, card_error
    lhu     $t2, 8($s1)
    li      $t1, 0xffff
    beq     $t2, $t1, check_name
    sltiu   $t1, $t2, 15
    beqz    $t1, card_error
    addiu   $t2, $t2, 1         /* links store block number minus one */
    li      $t1, 1
    sllv    $t1, $t1, $t2
    or      $s3, $s3, $t1
check_name:
    li      $t1, 0x51
    bne     $t0, $t1, next_entry
    addiu   $t0, $s1, 10
    la      $t1, save_name
2:
    lbu     $t2, 0($t0)
    lbu     $t3, 0($t1)
    addiu   $t0, $t0, 1
    bne     $t2, $t3, next_entry
    addiu   $t1, $t1, 1
    bnez    $t3, 2b
    nop
    b       exists_error
    nop

free_entry:
    li      $t0, 1
    sllv    $t0, $t0, $s0
    b       next_entry
    or      $s2, $s2, $t0

check_remap:
    /* Raw sector reads do not apply the BIOS's broken-sector remapping. */
    lw      $t0, 0($s1)
    li      $t1, -1
    bne     $t0, $t1, card_error
    nop
next_entry:
    addiu   $s0, $s0, 1
    li      $t0, 16
    bne     $s0, $t0, more_entries
    and     $t1, $s2, $s3
    bnez    $t1, card_error
    nop
    beqz    $s2, full_error
    nop
more_entries:
    sltiu   $t0, $s0, 36        /* header, directory and broken-sector map */
    bnez    $t0, read_directory
    nop

    bios    0xa0, 0x70          /* _bu_init, automatic formatting off */
    nop
    /* Assemble the payload in the icon-bearing block, with a uint32 byte sum. */
    la      $t0, results
    la      $t1, results_end
    la      $t2, save_table
    move    $t3, $zero
3:
    lbu     $t4, 0($t0)
    addiu   $t0, $t0, 1
    sb      $t4, 0($t2)
    addu    $t3, $t3, $t4
    bne     $t0, $t1, 3b
    addiu   $t2, $t2, 1
    la      $t0, save_checksum
    sw      $t3, 0($t0)

    la      $a0, save_path
    li      $a1, CREATE_ONE_BLOCK
    bios    0xa0, 0x00          /* open, create only */
    nop
    bltz    $v0, card_error
    move    $s0, $v0
    move    $a0, $s0
    la      $a1, save_block
    li      $a2, CARD_BLOCK
    bios    0xa0, 0x03          /* write */
    move    $s1, $v0
    move    $a0, $s0
    bios    0xa0, 0x04          /* close even after partial/failed write */
    bne     $v0, $s0, transfer_error
    li      $t0, CARD_BLOCK
    bne     $s1, $t0, transfer_error
    nop

    la      $a0, save_path
    li      $a1, 1
    bios    0xa0, 0x00          /* reopen read-only */
    bltz    $v0, transfer_error
    move    $s0, $v0
    move    $a0, $s0
    la      $a1, readback
    li      $a2, CARD_BLOCK
    bios    0xa0, 0x02          /* read */
    move    $s1, $v0
    move    $a0, $s0
    bios    0xa0, 0x04          /* close */
    bne     $v0, $s0, transfer_error
    li      $t0, CARD_BLOCK
    bne     $s1, $t0, transfer_error
    nop

    la      $t0, save_block
    la      $t1, readback
    addiu   $t2, $t1, CARD_BLOCK
4:
    lw      $t3, 0($t0)
    lw      $t4, 0($t1)
    addiu   $t0, $t0, 4
    bne     $t3, $t4, transfer_error
    addiu   $t1, $t1, 4
    bne     $t1, $t2, 4b
    nop
    li      $a0, GREEN
    b       show_result
    nop

exists_error:
    li      $a0, PINK
    b       show_result
    nop
full_error:
    li      $a0, RED
    b       show_result
    nop
card_error:
    li      $a0, MAGENTA
    b       show_result
    nop
transfer_error:
    li      $a0, PURPLE
show_result:
    jal     paint_screen
    nop
card_idle:
    b       card_idle
    nop

paint_screen:
    lui     $t0, 0x1f80
    sw      $a0, 0x1810($t0)
    sw      $zero, 0x1810($t0)   /* x = y = 0 */
    li      $t2, 0x00f00140      /* 320 x 240 */
    jr      $ra
    sw      $t2, 0x1810($t0)

save_path:
    .ascii  "bu00:"
save_name:
    .asciz  "MMLR4ENVX"
.balign 4
pad1:
    .space  0x24
pad2:
    .space  0x24
save_block:
    .byte   'S', 'C', 0x11, 1  /* one icon frame, one card block */
    /* MML R4 ENVX TEST in full-width Shift-JIS for the card manager. */
    .byte   0x82, 0x6c, 0x82, 0x6c, 0x82, 0x6b, 0x81, 0x40
    .byte   0x82, 0x71, 0x82, 0x53, 0x81, 0x40, 0x82, 0x64
    .byte   0x82, 0x6d, 0x82, 0x75, 0x82, 0x77, 0x81, 0x40
    .byte   0x82, 0x73, 0x82, 0x64, 0x82, 0x72, 0x82, 0x73
    .space  0x60 - (. - save_block)
    .half   0x0000, 0x000c, 0x03ff, 0x7fff  /* transparent, dark red, yellow, white */
    .space  24
    /* A downward staircase (16 x 16, low nibble first). */
    .8byte  0x0000000000000000
    .8byte  0x1111111111111110
    .8byte  0x1111111111111110
    .8byte  0x1111111111122220
    .8byte  0x1111111111121110
    .8byte  0x1111111111121110
    .8byte  0x1111111122221110
    .8byte  0x1111111121111110
    .8byte  0x1111111121111110
    .8byte  0x1111122221111110
    .8byte  0x1111121111111110
    .8byte  0x1111121111111110
    .8byte  0x1122221111111110
    .8byte  0x1111111111111110
    .8byte  0x1111111111111110
    .8byte  0x0000000000000000
    .ascii  "RENV"
    .half   1, ROW_COUNT
save_checksum:
    .word   0
save_table:
    .space  ROW_COUNT * 6
    .space  CARD_BLOCK - (. - save_block)
readback:
    .space  CARD_BLOCK
