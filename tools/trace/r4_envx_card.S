/* Appended to r4_envx_end.S by r4_envx_card.py with ENVX_CARD defined.
 * The BIOS call ABI and card directory are documented in psx-spx.
 */
.equ CARD_BLOCK, 8192
.equ CARD_SECTOR, 128
.equ CREATE_ONE_BLOCK, 0x10202  /* one block, create-only, write */
.equ NO_EVENT, -1              /* valid event handles start at 0xf1000000 */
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

/* Report the low byte of value with the step in the high byte. */
.macro failure site, step, value, colour
\site:
    move    $a1, \value
    li      $a0, \colour
    b       show_failure
    li      $a2, \step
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

    li      $a0, 1              /* EnterCriticalSection for OpenEvent */
    syscall
    nop
    li      $a0, 0xf0000011     /* low-level hardware card events */
    li      $a1, 0x2000         /* NEW */
    li      $a2, 0x2000         /* polling mode, no callback */
    move    $a3, $zero
    bios    0xb0, 0x08          /* OpenEvent */
    move    $s4, $v0
    li      $t0, NO_EVENT
    beq     $s4, $t0, end_event_setup
    move    $a0, $s4
    bios    0xb0, 0x0c          /* EnableEvent */
    nop

end_event_setup:
    li      $a0, 2              /* ExitCriticalSection */
    syscall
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
    bne     $v0, $t0, fail_read_request
    nop
    move    $a0, $zero
    bios    0xb0, 0x5d          /* _card_wait */
    move    $s5, $v0
    li      $t0, NO_EVENT
    beq     $s4, $t0, check_wait
    move    $a0, $s4
    bios    0xb0, 0x0b          /* TestEvent: NEW is separate from status */
    nop
    bnez    $v0, fail_new_card
    nop
check_wait:
    li      $t0, 1
    bne     $s5, $t0, fail_wait
    move    $t0, $s1
    addiu   $t1, $s1, CARD_SECTOR
    move    $t2, $zero
1:
    lbu     $t3, 0($t0)
    addiu   $t0, $t0, 1
    bne     $t0, $t1, 1b
    xor     $t2, $t2, $t3
    bnez    $t2, fail_sector_xor
    sltiu   $t1, $s0, 16
    beqz    $t1, check_remap
    nop
    bnez    $s0, check_entry
    lhu     $t0, 0($s1)
    li      $t1, 0x434d         /* MC */
    bne     $t0, $t1, fail_header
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
    beqz    $t1, fail_entry_status
    lhu     $t2, 8($s1)
    li      $t1, 0xffff
    beq     $t2, $t1, check_name
    sltiu   $t1, $t2, 15
    beqz    $t1, fail_entry_link
    nop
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
    b       fail_exists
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
    bne     $t0, $t1, fail_remap
    nop
next_entry:
    addiu   $s0, $s0, 1
    li      $t0, 16
    bne     $s0, $t0, more_entries
    and     $t1, $s2, $s3
    bnez    $t1, fail_overlap
    nop
    beqz    $s2, fail_full
    nop
more_entries:
    sltiu   $t0, $s0, 36        /* header, directory and broken-sector map */
    bnez    $t0, read_directory
    nop

    li      $t0, NO_EVENT
    beq     $s4, $t0, init_filesystem
    move    $a0, $s4
    bios    0xb0, 0x09          /* CloseEvent before BIOS filesystem I/O */
    nop
init_filesystem:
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
    bltz    $v0, fail_create
    move    $s0, $v0
    move    $a0, $s0
    la      $a1, save_block
    li      $a2, CARD_BLOCK
    bios    0xa0, 0x03          /* write */
    move    $s1, $v0
    move    $a0, $s0
    bios    0xa0, 0x04          /* close even after partial/failed write */
    bne     $v0, $s0, fail_close_write
    li      $t0, CARD_BLOCK
    bne     $s1, $t0, fail_write
    nop

    la      $a0, save_path
    li      $a1, 1
    bios    0xa0, 0x00          /* reopen read-only */
    bltz    $v0, fail_reopen
    move    $s0, $v0
    move    $a0, $s0
    la      $a1, readback
    li      $a2, CARD_BLOCK
    bios    0xa0, 0x02          /* read */
    move    $s1, $v0
    move    $a0, $s0
    bios    0xa0, 0x04          /* close */
    bne     $v0, $s0, fail_close_read
    li      $t0, CARD_BLOCK
    bne     $s1, $t0, fail_read
    nop

    la      $t0, save_block
    la      $t1, readback
    addiu   $t2, $t1, CARD_BLOCK
4:
    lw      $t3, 0($t0)
    lw      $t4, 0($t1)
    addiu   $t0, $t0, 4
    bne     $t3, $t4, readback_mismatch
    addiu   $t1, $t1, 4
    bne     $t1, $t2, 4b
    nop
    li      $a0, GREEN
    jal     paint_screen
    nop
card_idle:
    b       card_idle
    nop

readback_mismatch:
    la      $t0, readback + 4    /* branch delay slot advanced the pointer */
    subu    $t1, $t1, $t0

    failure fail_compare,     0x12, $t1, PURPLE
    failure fail_read_request,  0x01, $v0, MAGENTA
    failure fail_wait,        0x02, $s5, MAGENTA
    failure fail_new_card,     0x03, $s5, MAGENTA
    failure fail_sector_xor,   0x04, $t2, MAGENTA
    failure fail_header,       0x05, $t0, MAGENTA
    failure fail_entry_status, 0x06, $t0, MAGENTA
    failure fail_entry_link,   0x07, $t2, MAGENTA
    failure fail_exists,       0x08, $s0, PINK
    failure fail_remap,        0x09, $t0, MAGENTA
    failure fail_overlap,      0x0a, $t1, MAGENTA
    failure fail_full,         0x0b, $s2, RED
    failure fail_create,       0x0c, $v0, MAGENTA
    failure fail_close_write,  0x0d, $v0, PURPLE
    failure fail_write,        0x0e, $s1, PURPLE
    failure fail_reopen,       0x0f, $v0, PURPLE
    failure fail_close_read,   0x10, $v0, PURPLE
    failure fail_read,         0x11, $s1, PURPLE

show_failure:
    jal     paint_screen
    nop
    /* GP0 drawing area (0,0)..(319,239), zero offset, draw to display. */
    li      $t1, 0xe3000000
    sw      $t1, 0x1810($t0)
    li      $t1, 0xe403bd3f
    sw      $t1, 0x1810($t0)
    li      $t1, 0xe5000000
    sw      $t1, 0x1810($t0)
    li      $t1, 0xe1000400
    sw      $t1, 0x1810($t0)
    sll     $t6, $a2, 8
    andi    $a1, $a1, 0xff
    or      $t6, $t6, $a1
    li      $t7, (62 << 16) | 20
    jal     paint_bits
    nop
    sltiu   $t1, $a2, 0x0a      /* steps 01..09 refer to one raw sector */
    beqz    $t1, card_idle
    move    $t6, $s0
    li      $t7, (132 << 16) | 20
    jal     paint_bits
    nop
    b       card_idle
    nop

/* t6 = 16-bit value, t7 = packed start (y:x). Each tile is 16 x 46. */
paint_bits:
    li      $t8, 0x8000
paint_bit:
    li      $t3, 0x60808080      /* grey border */
    li      $t4, 0x002e0010
1:
    lw      $t1, 0x1814($t0)
    nop
    sll     $t1, $t1, 5          /* GPUSTAT bit 26: ready for command */
    bgez    $t1, 1b
    nop
    sw      $t3, 0x1810($t0)
    sw      $t7, 0x1810($t0)
    sw      $t4, 0x1810($t0)
    and     $t1, $t6, $t8
    li      $t4, 0x0026000c
    li      $t3, 0x60000000      /* black */
    beqz    $t1, 2f
    nop
    li      $t3, 0x60ffffff      /* white */
2:
    lw      $t1, 0x1814($t0)
    nop
    sll     $t1, $t1, 5
    bgez    $t1, 2b
    nop
    sw      $t3, 0x1810($t0)
    li      $t1, 0x00040002      /* inset 2 px horizontally, 4 px vertically */
    addu    $t1, $t7, $t1
    sw      $t1, 0x1810($t0)
    sw      $t4, 0x1810($t0)
    srl     $t8, $t8, 1
    li      $t1, 0x80
    bne     $t8, $t1, 3f
    addiu   $t7, $t7, 17
    addiu   $t7, $t7, 8         /* wider gap between bytes */
3:
    bnez    $t8, paint_bit
    nop
    jr      $ra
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
