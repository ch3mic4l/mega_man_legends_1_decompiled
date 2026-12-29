# Call stub for the libgpu measurement (docs/pc-port/libgpu-hle.md, "libgpu HLE"; tools/pc/redux_libgpu.py). Our own code: no SDK, no
# game code. Redux loads a game EXE (-exe) and redux/libgpu_probe.lua puts this image at STUB_BASE once the EXE's crt0 has
# set gp and sp and reached the EXE's main; the Lua side then points pc at _start. The stub calls one function of the EXE's
# own library per step, with the arguments the Lua side left in the mailbox, and gives the Lua side a breakpoint before
# the call, after it, and when the step is over:
#
#   sync_point   Lua: sets mailbox.fn / args / delay for the next step (fn = 0: no more steps)
#   call_point   Lua: logs the call
#   ret_point    Lua: logs the return value (already stored in mailbox.ret)
#   idle_point   Lua: the step is over (the delay and the DMA wait are done): logs memory the step asked to see, and the
#                DMA channel state the stub saw (below)
#
# After the call the stub spins `delay` loop iterations (so a library that queues work to a later interrupt shows it
# before the next step) and then waits, bounded, for DMA channels 2 and 6 to go idle (CHCR bit 24), unless `nowait` is set.
#
# The real controller state, read by the CPU (so what the library would see): DMA2 and DMA6 CHCR just before the call
# (entry), just after it (ret), and in the wait loop: how many reads it took (polls) and the value of the first one. The
# loop reads CHCR at I/O base 0x1F801000 + 0xA8 / 0xE8, i.e. 0x1F8010A8 / 0x1F8010E8; redux/libgpu_probe.lua counts the
# CPU reads of those two addresses (a Read breakpoint) and checks the count against `polls`.

        .set    noreorder
        .set    noat

        .equ    DMA_BUSY_LIMIT_HI, 0x10     # 0x100000 reads of each CHCR at most

        .section .text
        .globl  mailbox
mailbox:
        .word   0x4C504752              # +00 "RGPL"
        .word   0                       # +04 state: 1 waiting at sync_point, 3 finished
        .word   0                       # +08 fn: address of the function to call (0 = done)
        .word   0                       # +0C a0
        .word   0                       # +10 a1
        .word   0                       # +14 a2
        .word   0                       # +18 a3
        .word   0                       # +1C a4 (the fifth argument, on the stack)
        .word   0                       # +20 ret: v0 after the call
        .word   0                       # +24 delay: loop iterations to spin after the call
        .word   0                       # +28 dma_gave_up: 1 when a DMA channel was still busy at the wait limit
        .word   0                       # +2C a5 (the sixth argument, on the stack)
        .word   0                       # +30 nowait: nonzero = skip the wait for DMA 2/6 (the next step starts at once)
        .word   0                       # +34 entry_chcr2: DMA2 CHCR just before the call
        .word   0                       # +38 entry_chcr6
        .word   0                       # +3C ret_chcr2: DMA2 CHCR just after the call returned
        .word   0                       # +40 ret_chcr6
        .word   0                       # +44 polls: CHCR reads (of each channel) the wait loop made
        .word   0                       # +48 poll1_chcr2: DMA2 CHCR at the first poll
        .space  0x04

        .globl  _start
_start:
        lui     $s1, 0x801E             # s1 = mailbox (STUB_BASE = 0x801E0000)
        addiu   $sp, $sp, -0x40         # a frame of our own: outgoing arguments at 0x10($sp)
        lui     $s0, 0x1F80
        ori     $s0, $s0, 0x1000        # s0 = I/O base 0x1F801000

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
        lw      $a0, 0x0C($s1)
        lw      $a1, 0x10($s1)
        lw      $a2, 0x14($s1)
        lw      $a3, 0x18($s1)
        lw      $t0, 0x1C($s1)
        lw      $t1, 0x2C($s1)
        sw      $t0, 0x10($sp)
        sw      $t1, 0x14($sp)
        lw      $t0, 0xA8($s0)          # DMA2 CHCR
        lw      $t1, 0xE8($s0)          # DMA6 CHCR
        nop
        sw      $t0, 0x34($s1)
        sw      $t1, 0x38($s1)
        .globl  call_point
call_point:
        nop
        jalr    $t9
        nop
        .globl  ret_point
ret_point:
        sw      $v0, 0x20($s1)
        lw      $t0, 0xA8($s0)
        lw      $t1, 0xE8($s0)
        nop
        sw      $t0, 0x3C($s1)
        sw      $t1, 0x40($s1)
        lw      $t0, 0x24($s1)
        nop
spin:
        beqz    $t0, spin_done
        nop
        b       spin
        addiu   $t0, $t0, -1            # (delay slot)
spin_done:
        sw      $zero, 0x28($s1)
        sw      $zero, 0x48($s1)
        move    $t6, $zero              # polls
        li      $t7, 1
        lw      $t0, 0x30($s1)
        nop
        bnez    $t0, dma_idle           # nowait
        nop
        lui     $t2, DMA_BUSY_LIMIT_HI
        lui     $t5, 0x0100             # CHCR bit 24: busy
dma_wait:
        lw      $t3, 0xA8($s0)          # DMA2 CHCR (0x1F8010A8)
        lw      $t4, 0xE8($s0)          # DMA6 CHCR (0x1F8010E8)
        addiu   $t6, $t6, 1
        bne     $t6, $t7, 1f
        nop
        sw      $t3, 0x48($s1)          # the first poll's DMA2 CHCR
1:      or      $t3, $t3, $t4
        and     $t3, $t3, $t5
        beqz    $t3, dma_idle
        nop
        bnez    $t2, dma_wait
        addiu   $t2, $t2, -1            # (delay slot)
        li      $t0, 1
        sw      $t0, 0x28($s1)
dma_idle:
        sw      $t6, 0x44($s1)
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
