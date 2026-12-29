# Call stub for the libcd measurement (docs/pc-port/cd-layer.md, "CD layer", "Measured record"; tools/pc/redux_libcd.py). Our own code: no SDK,
# no game code. Redux loads a game EXE (-exe) with the disc image in its drive (-iso); redux/libcd_probe.lua puts this image at
# STUB_BASE once the EXE's crt0 has set gp and sp and reached the EXE's main, and points pc at _start. The stub calls one function of
# the EXE's own library per step, with the arguments the Lua side left in the mailbox, and gives the Lua side a breakpoint before the
# call, after it, and when the step is over:
#
#   sync_point   Lua: sets mailbox.fn / args / repeat / gap / delay for the next step (fn = 0: no more steps)
#   call_point   Lua: logs the call
#   ret_point    Lua: logs the return value (already stored in mailbox.ret)
#   idle_point   Lua: the step is over (the repeats and the delay are done)
#   cb_sync_entry, cb_ready_entry   Lua: logs a callback the library made (a0 = interrupt number, a1 = result bytes)
#   take_done    Lua: after the ready callback's CdGetSector: compares what landed at the destination (offsets and lengths only)
#   cb_sync_exit, cb_ready_exit   Lua: the callback is about to return to the library
#   cc_call_point, cc_ret_point   Lua: the library call a callback makes (mailbox.cc_*), before it and after it (v0 in mailbox.cc_ret)
#   cc_sync_point Lua: the CdSync(1) a callback makes before that call (mailbox.cc_presync), the way the game's Cd_control_retry does
#   ctl_ports     a control (a step like a library call): four byte stores to the controller's index register 0x1F801800 (1, 0, 1, 0),
#                 five loads of it, three of 0x1F801801 (the response FIFO at index 1) and four of 0x1F801803, so the Lua side can check that
#                 its port breakpoints see what the CPU does
#
# A step calls the function `repeat` times (at least once), `gap` loop iterations apart, stopping early at the first nonzero
# return when `stop_nonzero` is set (the polling cases: CdSync(1) until it says something), then spins `delay` loop iterations, so a
# library that finishes work in a later interrupt shows it before the next step.
#
# The callbacks are ours: the sync callback only returns; the ready callback returns, or, when mailbox.take is set, first calls
# the function in mailbox.take_fn (CdGetSector) with (take_dst, take_words), then, with take_words2 set, again with the next take_words2
# words (the game takes the 3-word header and then 0x200 words of data), the way the game's own ready callbacks do, and advances
# take_dst by the words taken * 4 when take_advance is set; the destination wraps to take_base when the next take would end past
# take_end, so a long stream reuses one bounded buffer. Then, when mailbox.cc_mask has the callback's bit (1 ready, 2 sync), the callback
# makes one library call of its own, the way the game's callbacks issue Pause: after cc_skip callbacks of that kind it calls
# cc_fn(cc_cmd, cc_param, cc_result) (CdControl or CdControlB), once per step, after a CdSync(1, cc_result) with cc_presync.

        .set    noreorder
        .set    noat

        .section .text
        .globl  mailbox
mailbox:
        .word   0x4C444352              # +00 "RCDL"
        .word   0                       # +04 state: 1 waiting at sync_point, 3 finished
        .word   0                       # +08 fn: address of the function to call (0 = done)
        .word   0                       # +0C a0
        .word   0                       # +10 a1
        .word   0                       # +14 a2
        .word   0                       # +18 a3
        .word   0                       # +1C ret: v0 after the (last) call
        .word   0                       # +20 delay: loop iterations to spin after the last call
        .word   0                       # +24 repeat: how many calls (0 = 1)
        .word   0                       # +28 gap: loop iterations between two calls of a repeat
        .word   0                       # +2C stop_nonzero: stop repeating at the first nonzero return
        .word   0                       # +30 take: the ready callback calls take_fn(take_dst, take_words)
        .word   0                       # +34 take_fn
        .word   0                       # +38 take_dst
        .word   0                       # +3C take_words
        .word   0                       # +40 take_advance
        .word   0                       # +44 cb_sync_count
        .word   0                       # +48 cb_ready_count
        .word   0                       # +4C calls made by the step (the Lua side compares it with its own count)
        .word   0                       # +50 take_words2: a second take_fn(take_dst + take_words * 4, take_words2) in the same callback
        .word   0                       # +54 cc_mask: 1 the ready callback, 2 the sync callback makes the call below (cleared when made)
        .word   0                       # +58 cc_fn: CdControl or CdControlB
        .word   0                       # +5C cc_cmd
        .word   0                       # +60 cc_param
        .word   0                       # +64 cc_result
        .word   0                       # +68 cc_skip: callbacks of that kind to let pass before the call
        .word   0                       # +6C cc_ret: v0 of the call
        .word   0                       # +70 cc_made: calls made by callbacks (the Lua side compares it with its own count)
        .word   0                       # +74 cc_presync: make a CdSync(1, cc_result) first
        .word   0                       # +78 cc_sync_fn: CdSync
        .word   0                       # +7C cc_sync_ret
        .word   0                       # +80 take_base
        .word   0                       # +84 take_end
        .space  0x78

        .globl  _start
_start:
        lui     $s1, 0x801E             # s1 = mailbox (STUB_BASE = 0x801E0000)
        addiu   $sp, $sp, -0x40         # a frame of our own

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
        lw      $s2, 0x24($s1)          # s2 = calls left
        sw      $zero, 0x4C($s1)
        bnez    $s2, call_loop
        nop
        li      $s2, 1
call_loop:
        lw      $t9, 8($s1)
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
        lw      $t0, 0x4C($s1)
        nop
        addiu   $t0, $t0, 1
        sw      $t0, 0x4C($s1)
        addiu   $s2, $s2, -1
        beqz    $s2, calls_done
        nop
        lw      $t0, 0x2C($s1)
        nop
        beqz    $t0, 1f                 # not stopping on a nonzero return
        nop
        bnez    $v0, calls_done
        nop
1:      lw      $t0, 0x28($s1)          # gap
        nop
gap_spin:
        beqz    $t0, call_loop
        nop
        b       gap_spin
        addiu   $t0, $t0, -1            # (delay slot)
calls_done:
        lw      $t0, 0x20($s1)          # delay
        nop
spin:
        beqz    $t0, spin_done
        nop
        b       spin
        addiu   $t0, $t0, -1            # (delay slot)
spin_done:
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

# --- the control: the controller ports, touched by the CPU in a way the Lua side knows -----------------------------------------
        .globl  ctl_ports
ctl_ports:
        lui     $t0, 0x1F80
        li      $t1, 1
        sb      $t1, 0x1800($t0)        # index 1
        sb      $zero, 0x1800($t0)      # index 0
        sb      $t1, 0x1800($t0)        # index 1
        lbu     $t2, 0x1800($t0)
        lbu     $t2, 0x1800($t0)
        lbu     $t2, 0x1800($t0)
        lbu     $t2, 0x1800($t0)
        lbu     $t2, 0x1800($t0)
        lbu     $t2, 0x1801($t0)        # index 1: the response FIFO
        nop
        lbu     $t2, 0x1801($t0)
        nop
        lbu     $t2, 0x1801($t0)
        nop
        sb      $zero, 0x1800($t0)      # index 0: the interrupt enable register is at 1803 now
        lbu     $t2, 0x1803($t0)
        nop
        lbu     $t2, 0x1803($t0)
        nop
        lbu     $t2, 0x1803($t0)
        nop
        lbu     $t2, 0x1803($t0)
        nop
        jr      $ra
        move    $v0, $zero

# --- callbacks: void cb(u8 intr, u8 *result) -------------------------------------------------------------------------------
# The library call a callback makes (cc_run: $s0 = mailbox, $t0 = this callback's bit in cc_mask).
cc_run:
        lw      $t1, 0x54($s0)
        nop
        and     $t1, $t1, $t0
        beqz    $t1, cc_out
        nop
        lw      $t1, 0x68($s0)          # cc_skip
        nop
        beqz    $t1, cc_go
        nop
        addiu   $t1, $t1, -1
        sw      $t1, 0x68($s0)
cc_out:
        jr      $ra
        nop
cc_go:
        sw      $zero, 0x54($s0)        # once
        addiu   $sp, $sp, -0x20
        sw      $ra, 0x1C($sp)
        lw      $t1, 0x74($s0)          # cc_presync
        nop
        beqz    $t1, 1f
        nop
        lw      $t9, 0x78($s0)
        li      $a0, 1
        lw      $a1, 0x64($s0)
        nop
        jalr    $t9
        nop
        .globl  cc_sync_point
cc_sync_point:
        sw      $v0, 0x7C($s0)
1:      lw      $t9, 0x58($s0)
        lw      $a0, 0x5C($s0)
        lw      $a1, 0x60($s0)
        lw      $a2, 0x64($s0)
        nop
        .globl  cc_call_point
cc_call_point:
        nop
        jalr    $t9
        nop
        .globl  cc_ret_point
cc_ret_point:
        sw      $v0, 0x6C($s0)
        lw      $t1, 0x70($s0)
        nop
        addiu   $t1, $t1, 1
        sw      $t1, 0x70($s0)
        lw      $ra, 0x1C($sp)
        nop
        addiu   $sp, $sp, 0x20
        jr      $ra
        nop

        .globl  cb_sync_entry
cb_sync_entry:
        addiu   $sp, $sp, -0x20
        sw      $ra, 0x1C($sp)
        sw      $s0, 0x18($sp)
        lui     $s0, 0x801E
        lw      $t1, 0x44($s0)
        nop
        addiu   $t1, $t1, 1
        sw      $t1, 0x44($s0)
        jal     cc_run
        li      $t0, 2                  # (delay slot)
        .globl  cb_sync_exit
cb_sync_exit:
        lw      $ra, 0x1C($sp)
        lw      $s0, 0x18($sp)
        addiu   $sp, $sp, 0x20
        jr      $ra
        nop

        .globl  cb_ready_entry
cb_ready_entry:
        addiu   $sp, $sp, -0x20
        sw      $ra, 0x1C($sp)
        sw      $s0, 0x18($sp)
        lui     $s0, 0x801E
        lw      $t1, 0x48($s0)
        nop
        addiu   $t1, $t1, 1
        sw      $t1, 0x48($s0)
        lw      $t2, 0x30($s0)          # take
        nop
        beqz    $t2, ready_cc
        nop
        lw      $t9, 0x34($s0)
        lw      $a0, 0x38($s0)
        lw      $a1, 0x3C($s0)
        nop
        jalr    $t9
        nop
        lw      $a1, 0x50($s0)          # take_words2
        nop
        beqz    $a1, take_done
        nop
        lw      $a0, 0x38($s0)
        lw      $t3, 0x3C($s0)
        lw      $t9, 0x34($s0)
        nop
        sll     $t3, $t3, 2
        addu    $a0, $a0, $t3
        jalr    $t9
        nop
        .globl  take_done
take_done:
        nop
        lw      $t1, 0x40($s0)          # take_advance
        nop
        beqz    $t1, ready_cc
        nop
        lw      $t4, 0x50($s0)
        lw      $t3, 0x3C($s0)
        lw      $t2, 0x38($s0)
        nop
        addu    $t3, $t3, $t4           # the stride in words
        sll     $t3, $t3, 2
        addu    $t2, $t2, $t3           # the next destination
        lw      $t4, 0x84($s0)          # take_end
        lw      $t5, 0x80($s0)          # take_base
        nop
        addu    $t6, $t2, $t3           # ... and the one after it must still end inside the buffer
        sltu    $t6, $t4, $t6
        beqz    $t6, 2f
        nop
        move    $t2, $t5                # wrap
2:      sw      $t2, 0x38($s0)
ready_cc:
        jal     cc_run
        li      $t0, 1                  # (delay slot)
        .globl  cb_ready_exit
cb_ready_exit:
        lw      $ra, 0x1C($sp)
        lw      $s0, 0x18($sp)
        addiu   $sp, $sp, 0x20
        jr      $ra
        nop
