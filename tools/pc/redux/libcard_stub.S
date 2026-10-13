# Call stub for the memory-card measurement (docs/pc-card.md, "Memory card", "Measured record"; tools/pc/redux_libcard.py). Our own code:
# no SDK, no game code. Redux loads ROCK_NEO.EXE (-exe); redux/libcard_probe.lua puts this image at STUB_BASE once the EXE's crt0
# has run and the EXE has reached its main, and points pc at _start. The stub calls one function per step with the arguments the Lua
# side left in the mailbox: a function of the EXE's own library (the card calls, the BIOS file calls, VSync, ...) or one of the
# three routines of ours below, which call the kernel's event functions the way the game's card layer does (the game opens its 8
# card events with mode 0x2000 and polls them with TestEvent; the routines do the same through the game's own wrappers, whose
# addresses the Lua side puts in the mailbox). The Lua side has a breakpoint before the call, after it, and when the step is over:
#
#   sync_point   Lua: sets mailbox.fn / args / delay for the next step (fn = 0: no more steps)
#   call_point   Lua: logs the call
#   ret_point    Lua: logs the return value (already stored in mailbox.ret)
#   idle_point   Lua: the step is over (the delay is done)
#   setup_done   Lua: the 8 events are open (handles in the mailbox), reads the kernel's event control blocks
#   poll_hit     Lua: a TestEvent returned nonzero (s6 = the event's index 0..7)
#
# A step calls its function once, then spins `delay` loop iterations, so a library that finishes work in a later interrupt shows it
# before the next step.
#
# The routines of ours:
#   r_setup_events   EnterCriticalSection, 8 x OpenEvent(class, spec, 0x2000, 0), ExitCriticalSection, 8 x EnableEvent, the way
#                    Card_init does; the handles go to mailbox.handles. Returns the first handle.
#   r_wait_all       a0 = budget (rounds), a1 = quiet (rounds to go on after the first event is seen), a2 = the events to test (bit i =
#                    event i; 0 = all 8, the earlier steps' form): each round calls TestEvent on those handles in index order; a hit
#                    sets the bit in mailbox.mask and is appended to mailbox.seen. Returns the mask. r_wait_all(1, 0) is the flush
#                    (one round); a2 = 0x0F / 0xF0 is the game's software / hardware wait or flush (Card_wait_sw_event / Card_wait_hw_event
#                    and Card_flush_sw_events / Card_flush_hw_events test one class only; they return on the first hit, this one tests the whole
#                    round first).
#   r_spin           a0 = iterations of a counting loop (a pause with no library call).

        .set    noreorder
        .set    noat

        .section .text
        .globl  mailbox
mailbox:
        .word   0x44524143              # +00 "CARD"
        .word   0                       # +04 state: 1 waiting at sync_point, 3 finished
        .word   0                       # +08 fn: address of the function to call (0 = done)
        .word   0                       # +0C a0
        .word   0                       # +10 a1
        .word   0                       # +14 a2
        .word   0                       # +18 a3
        .word   0                       # +1C ret: v0 after the call
        .word   0                       # +20 delay: loop iterations to spin after the call
        .word   0                       # +24 (unused)
        .word   0                       # +28 (unused)
        .word   0                       # +2C (unused)
        .word   0                       # +30 k_open: OpenEvent
        .word   0                       # +34 k_enable: EnableEvent
        .word   0                       # +38 k_test: TestEvent
        .word   0                       # +3C k_enter: EnterCriticalSection
        .word   0                       # +40 k_exit: ExitCriticalSection
        .word   0                       # +44 mask: events seen by the last r_wait_all (bit i = event i)
        .word   0                       # +48 seen_n: how many hits the last r_wait_all made
        .word   0                       # +4C rounds: rounds the last r_wait_all made
        .word   0, 0, 0, 0, 0, 0, 0, 0  # +50 handles[8]
        .space  16                      # +70 seen[16]: the event indices in the order the hits came
        .space  0x20

# the 8 events: the game's Card_init opens class 0xF4000001 and then 0xF0000011, each with specs 4, 0x8000, 0x100, 0x2000
ev_table:
        .word   0xF4000001, 0x0004
        .word   0xF4000001, 0x8000
        .word   0xF4000001, 0x0100
        .word   0xF4000001, 0x2000
        .word   0xF0000011, 0x0004
        .word   0xF0000011, 0x8000
        .word   0xF0000011, 0x0100
        .word   0xF0000011, 0x2000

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

# --- r_setup_events ---------------------------------------------------------------------------------------------------------------
        .globl  r_setup_events
r_setup_events:
        addiu   $sp, $sp, -0x28
        sw      $ra, 0x24($sp)
        sw      $s0, 0x20($sp)
        sw      $s2, 0x1C($sp)
        sw      $s3, 0x18($sp)
        lui     $s0, 0x801E
        lw      $t9, 0x3C($s0)          # EnterCriticalSection
        nop
        jalr    $t9
        nop
        la      $s3, ev_table
        move    $s2, $zero
1:      lw      $a0, 0($s3)
        lw      $a1, 4($s3)
        li      $a2, 0x2000
        move    $a3, $zero
        lw      $t9, 0x30($s0)          # OpenEvent
        nop
        jalr    $t9
        nop
        sll     $t0, $s2, 2
        addu    $t0, $s0, $t0
        sw      $v0, 0x50($t0)
        addiu   $s3, $s3, 8
        addiu   $s2, $s2, 1
        slti    $t0, $s2, 8
        bnez    $t0, 1b
        nop
        lw      $t9, 0x40($s0)          # ExitCriticalSection
        nop
        jalr    $t9
        nop
        move    $s2, $zero
2:      sll     $t0, $s2, 2
        addu    $t0, $s0, $t0
        lw      $a0, 0x50($t0)
        lw      $t9, 0x34($s0)          # EnableEvent
        nop
        jalr    $t9
        nop
        addiu   $s2, $s2, 1
        slti    $t0, $s2, 8
        bnez    $t0, 2b
        nop
        .globl  setup_done
setup_done:
        nop
        lw      $v0, 0x50($s0)
        lw      $s3, 0x18($sp)
        lw      $s2, 0x1C($sp)
        lw      $s0, 0x20($sp)
        lw      $ra, 0x24($sp)
        addiu   $sp, $sp, 0x28
        jr      $ra
        nop

# --- r_wait_all -------------------------------------------------------------------------------------------------------------------
# s0 = mailbox, s1 = rounds left, s2 = quiet rounds left once something was seen, s3 = mask, s4 = seen count, s5 = round count,
# s6 = event index, s7 = 1 once something was seen, fp = the events to test
        .globl  r_wait_all
r_wait_all:
        addiu   $sp, $sp, -0x30
        sw      $fp, 0x08($sp)
        sw      $ra, 0x2C($sp)
        sw      $s0, 0x28($sp)
        sw      $s1, 0x24($sp)
        sw      $s2, 0x20($sp)
        sw      $s3, 0x1C($sp)
        sw      $s4, 0x18($sp)
        sw      $s5, 0x14($sp)
        sw      $s6, 0x10($sp)
        sw      $s7, 0x0C($sp)
        lui     $s0, 0x801E
        move    $s1, $a0
        move    $s2, $a1
        move    $fp, $a2
        bnez    $fp, 8f
        nop
        li      $fp, 0xFF
8:      move    $s3, $zero
        move    $s4, $zero
        move    $s5, $zero
        move    $s7, $zero
round:
        addiu   $s5, $s5, 1
        move    $s6, $zero
3:      srlv    $t0, $fp, $s6
        andi    $t0, $t0, 1
        beqz    $t0, 4f
        nop
        sll     $t0, $s6, 2
        addu    $t0, $s0, $t0
        lw      $a0, 0x50($t0)
        lw      $t9, 0x38($s0)          # TestEvent
        nop
        jalr    $t9
        nop
        beqz    $v0, 4f
        nop
        .globl  poll_hit
poll_hit:
        nop
        li      $t0, 1
        sllv    $t0, $t0, $s6
        or      $s3, $s3, $t0
        slti    $t1, $s4, 16
        beqz    $t1, 5f
        nop
        addu    $t1, $s0, $s4
        sb      $s6, 0x70($t1)
5:      addiu   $s4, $s4, 1
        li      $s7, 1
4:      addiu   $s6, $s6, 1
        slti    $t0, $s6, 8
        bnez    $t0, 3b
        nop
        addiu   $s1, $s1, -1
        blez    $s1, wait_out
        nop
        beqz    $s7, round
        nop
        beqz    $s2, wait_out           # something was seen and no quiet rounds are left
        nop
        addiu   $s2, $s2, -1
        b       round
        nop
wait_out:
        sw      $s3, 0x44($s0)
        sw      $s4, 0x48($s0)
        sw      $s5, 0x4C($s0)
        move    $v0, $s3
        lw      $s7, 0x0C($sp)
        lw      $s6, 0x10($sp)
        lw      $s5, 0x14($sp)
        lw      $s4, 0x18($sp)
        lw      $s3, 0x1C($sp)
        lw      $s2, 0x20($sp)
        lw      $s1, 0x24($sp)
        lw      $s0, 0x28($sp)
        lw      $ra, 0x2C($sp)
        lw      $fp, 0x08($sp)
        addiu   $sp, $sp, 0x30
        jr      $ra
        nop

# --- r_spin -----------------------------------------------------------------------------------------------------------------------
        .globl  r_spin
r_spin:
        move    $t0, $a0
6:      beqz    $t0, 7f
        nop
        b       6b
        addiu   $t0, $t0, -1            # (delay slot)
7:      jr      $ra
        move    $v0, $zero

# --- r_peek -----------------------------------------------------------------------------------------------------------------------
#   r_peek           a0 = budget (rounds), a1 = the events to look at (bit i = event i): reads the status words of those events (the
#                    kernel's table: base in the word at 0x120, entry = base + (handle & 0xFFFF) * 0x1C, status at +4) without
#                    TestEvent, so nothing is taken, and returns i + 1 for the first one found ready (0x4000), 0 when the budget runs out.
#                    The call that follows starts ~34 cycles later: a stale start without the kernel's own reset in between.
        .globl  r_peek
r_peek:
        lui     $t8, 0x801E
        lw      $t7, 0x120($zero)       # the event table's base (a KSEG1 address, as the BIOS wrote it)
        move    $t6, $a0
1:      move    $t5, $zero              # event index
2:      srlv    $t0, $a1, $t5
        andi    $t0, $t0, 1
        beqz    $t0, 3f
        nop
        sll     $t0, $t5, 2
        addu    $t0, $t8, $t0
        lw      $t1, 0x50($t0)          # the handle
        nop
        andi    $t1, $t1, 0xFFFF
        sll     $t2, $t1, 3
        subu    $t2, $t2, $t1
        sll     $t2, $t2, 2             # * 28
        addu    $t2, $t2, $t7
        lw      $t3, 4($t2)             # the status word
        nop
        li      $t4, 0x4000
        beq     $t3, $t4, 9f
        addiu   $v0, $t5, 1             # (delay slot) the answer if it is ready
3:      addiu   $t5, $t5, 1
        slti    $t0, $t5, 8
        bnez    $t0, 2b
        nop
        addiu   $t6, $t6, -1
        bgtz    $t6, 1b
        nop
        move    $v0, $zero
9:      jr      $ra
        nop
