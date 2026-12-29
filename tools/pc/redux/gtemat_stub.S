# Call stub for the libgte matrix and light measurement (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys"; tools/pc/redux_gtemat.py).
# Our own code: no SDK, no game code. Redux loads a game EXE (-exe) and redux/gtemat_probe.lua puts this image at STUB_BASE once
# the EXE's crt0 has set gp and sp and reached the EXE's main; the Lua side then points pc at _start. The stub calls one function
# of the EXE's own library per step, with the arguments and the GTE register values the Lua side left in the mailbox:
#
#   sync_point   Lua: writes the step's mailbox (fn, a0..a3, pre[64]; fn = 0: no more steps) and its memory
#   call_point   (the GTE is loaded from pre[64] and read back into rb[64]; interrupts off, COP2 on)
#   ret_point    after the call: v0, v1 and all 64 GTE registers are stored (ret / post[64])
#   idle_point   Lua: logs the step
#
# A register index is 0..31 for data register cop2r0..31 (MTC2 / MFC2) and 32..63 for control register 0..31 (CTC2 / CFC2).
# Loading skips the four data registers whose write is not a plain store (15 SXYP pushes the FIFO, 28 IRGB writes IR1..IR3, 29
# ORGB and 31 LZCR are read-only); every other register is written in the order 0..14, 16..27, 30, then control 0..31.

        .set    noreorder
        .set    noat

        .equ    PRE,  0x40
        .equ    RB,   0x140
        .equ    POST, 0x240

        .macro  LDD n
        lw      $t0, (PRE + 4 * \n)($s1)
        nop
        mtc2    $t0, $\n
        .endm

        .macro  LDC n
        lw      $t0, (PRE + 4 * (32 + \n))($s1)
        nop
        ctc2    $t0, $\n
        .endm

        .macro  RDD n, base
        mfc2    $t0, $\n
        nop
        sw      $t0, (\base + 4 * \n)($s1)
        .endm

        .macro  RDC n, base
        cfc2    $t0, $\n
        nop
        sw      $t0, (\base + 4 * (32 + \n))($s1)
        .endm

        .section .text
        .globl  mailbox
mailbox:
        .word   0x544D5447              # +00 "GTMT"
        .word   0                       # +04 state: 1 waiting at sync_point, 3 finished
        .word   0                       # +08 fn: address of the function to call (0 = done)
        .word   0                       # +0C a0
        .word   0                       # +10 a1
        .word   0                       # +14 a2
        .word   0                       # +18 a3
        .word   0                       # +1C v0 after the call
        .word   0                       # +20 v1 after the call
        .space  0x1C
        .space  4 * 64                  # +40 pre: the register values to load
        .space  4 * 64                  # +140 rb: the registers read back after the load
        .space  4 * 64                  # +240 post: the registers read after the call

        .globl  _start
_start:
        lui     $s1, 0x801E             # s1 = mailbox (STUB_BASE = 0x801E0000)
        addiu   $sp, $sp, -0x40
        mfc0    $t0, $12                # Status: CU2 on, IEc off (nothing else may touch the GTE)
        lui     $t1, 0x4000
        or      $t0, $t0, $t1
        addiu   $t1, $zero, -2
        and     $t0, $t0, $t1
        mtc0    $t0, $12
        nop
        nop

next_step:
        li      $t0, 1
        sw      $t0, 4($s1)
        .globl  sync_point
sync_point:
        nop
        lw      $t9, 8($s1)
        nop
        beqz    $t9, finished
        nop
        .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,27,30
        LDD     \n
        .endr
        .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
        LDC     \n
        .endr
        nop
        nop
        .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
        RDD     \n, RB
        RDC     \n, RB
        .endr
        lw      $a0, 0x0C($s1)
        lw      $a1, 0x10($s1)
        lw      $a2, 0x14($s1)
        lw      $a3, 0x18($s1)
        .globl  call_point
call_point:
        nop
        jalr    $t9
        nop
        .globl  ret_point
ret_point:
        sw      $v0, 0x1C($s1)
        sw      $v1, 0x20($s1)
        .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
        RDD     \n, POST
        RDC     \n, POST
        .endr
        .globl  idle_point
idle_point:
        nop
        b       next_step
        nop

finished:
        li      $t0, 3
        sw      $t0, 4($s1)
        .globl  finished_spin
finished_spin:
        b       finished_spin
        nop
