# BIOS random-generator player (docs/pc-port/bios-random-generator.md, "BIOS random generator"; tools/pc/redux_rand.py). Our own code: no SDK, no game code.
#
# Loaded at 0x80010000 as a PS-X EXE (the runner wraps the flat image). The first 0x40 bytes are the mailbox, then the code. The Lua side
# (redux/rand_probe.lua) writes the plan at the first sync_point and reads the results at finished_spin:
#   PLAN_BUF 0x80020000: `count` pairs of words (op, arg): op 0 = rand() (arg ignored), op 1 = srand(arg), op 2 = a counting loop of
#                        `arg` iterations (no call: time passing before the next step; its result word is 0)
#   RES_BUF  0x80030000: one word per step, v0 as the BIOS call returned it
# The calls are the BIOS table-A entries: A(2Fh) rand and A(30h) srand, entered the way every program of the system enters them
# (li t2,0xA0; jr t2; li t1,N). Nothing else runs between two steps: no interrupt handler of ours, no other BIOS call.

        .set    noreorder
        .set    noat

        .section .text
        .globl  mailbox
mailbox:
        .word   0x444E4152              # +00 "RAND"
        .word   0                       # +04 state: 1 waiting at sync_point, 2 running, 3 finished
        .word   0                       # +08 count: steps in the plan (set by Lua at sync_point)
        .space  0x34

        .globl  _start
_start:
        lui     $sp, 0x801F
        ori     $sp, $sp, 0xFF00
        lui     $s1, 0x8001             # s1 = mailbox
        li      $t0, 1
        sw      $t0, 4($s1)
        .globl  sync_point
sync_point:
        nop                             # Lua: Exec breakpoint on this address
        lw      $s3, 8($s1)
        nop
        beqz    $s3, finished
        nop
        lui     $s2, 0x8002             # s2 = plan cursor
        lui     $s4, 0x8003             # s4 = result cursor
        li      $t0, 2
        sw      $t0, 4($s1)
step:
        lw      $t0, 0($s2)
        lw      $a0, 4($s2)
        addiu   $s2, $s2, 8
        li      $t1, 2
        beq     $t0, $t1, do_spin
        nop
        bnez    $t0, do_srand
        nop
        jal     bios_rand
        nop
        b       stored
        nop
do_srand:
        jal     bios_srand
        nop
        b       stored
        nop
do_spin:
        move    $v0, $zero
1:      bnez    $a0, 1b
        addiu   $a0, $a0, -1
stored:
        sw      $v0, 0($s4)
        addiu   $s4, $s4, 4
        addiu   $s3, $s3, -1
        bnez    $s3, step
        nop
finished:
        li      $t0, 3
        sw      $t0, 4($s1)
        .globl  finished_spin
finished_spin:
        b       finished_spin
        nop

bios_rand:
        li      $t2, 0xA0
        jr      $t2
        li      $t1, 0x2F

bios_srand:
        li      $t2, 0xA0
        jr      $t2
        li      $t1, 0x30
