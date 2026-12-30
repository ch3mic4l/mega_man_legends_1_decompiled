# GTE vector player for the comparison with PCSX-Redux (docs/pc-port/gte.md, "GTE", "Measured against PCSX-Redux").
# Our own code: no SDK, no game code. It executes a stream of COP2-side instructions chosen by tools/pc/gte_vectors.py and
# stores what each one returned. It knows nothing about vectors, registers or commands: every operation is one MIPS
# instruction word of the kinds MTC2 / CTC2 / MFC2 / CFC2 / LWC2 / SWC2 / COP2 command, plus one value.
#
# Loaded at 0x80010000 as a PS-X EXE (tools/pc/redux_gte.py wraps the flat image). The first 0x40 bytes are the mailbox, then
# the code. The Lua side (redux/gte_vectors.lua) owns the input; this program owns the GTE:
#
#   loop:
#     mailbox.state = 1; sync_point            <- Lua breakpoint: dumps OUT_BUF (the words of the batch just done), copies the
#                                                 next batch into IN_BUF and sets mailbox.count (0 = no more)
#     count == 0 -> finished (spins; the Lua breakpoint there ends the run)
#     for each op {insn, value} of the batch (8 bytes: two words):
#         scratch = value; $t0 = value; $t1 = 0
#         slot = insn; run the slot (insn; jr; nop) through KSEG1; the instruction sees $t0 (the source of MTC2 / CTC2),
#         writes $t1 (MFC2 / CFC2) or the scratch word at 0($a1) (LWC2 reads it, SWC2 writes it)
#         result = $t1, or the scratch word after an SWC2, or (a COP2 command) the number of exceptions it raised (0 or 1)
#         OUT_BUF[i] = result
#     mailbox.done += 1; mailbox.marker = 0x600DF00D
#
# A command number PCSX-Redux does not implement fires a ReservedInstruction exception (measured, docs/pc-port/gte.md, "GTE"). The
# guest installs its own handler at the general exception vector (0x80000080): count it, step over the faulting instruction
# (EPC + 4, the `jr` of the slot) and return. An exception in any other kind of operation is an error (mailbox +38h).
#
# The slot is written and executed through its KSEG1 (uncached) alias, so no instruction-cache state is involved, and the
# interrupts are off (Status.IEc clear) so nothing else touches the GTE. The load delay slot after MFC2 / CFC2 is respected:
# the slot's next two instructions (jr, nop) do not read $t1. COP2 is enabled in Status (CU2).

        .set    noreorder
        .set    noat

        .equ    IN_BUF_HI,  0x8002      # IN_BUF  = 0x80020000 (up to 0x80120000: 1 MiB = 131072 ops)
        .equ    OUT_BUF_HI, 0x8012      # OUT_BUF = 0x80120000 (up to 0x80160000: 131072 words)

        .section .text
        .globl  mailbox
mailbox:
        .word   0x50455447              # +00 "GTEP" (the player is up)
        .word   0                       # +04 state: 1 waiting at sync_point, 2 running, 3 finished
        .word   0xFFFFFFFF              # +08 index of the last batch whose results are in OUT_BUF (-1: none)
        .word   0                       # +0C ops of the next batch in IN_BUF (set by Lua; 0 = no more)
        .word   0                       # +10 marker: 0x600DF00D when OUT_BUF holds a completed batch
        .word   0                       # +14 ops executed in the last batch
        .space  0x18
        .word   0                       # +30 the scratch word (LWC2 loads it, SWC2 stores to it)
        .word   0                       # +34 exceptions taken so far (the handler counts)
        .word   0                       # +38 error: an exception in an operation that is not a COP2 command
        .space  4

        .globl  _start
_start:
        lui     $sp, 0x8020
        ori     $sp, $sp, 0xFF00
        lui     $s1, 0x8001             # s1 = mailbox
        addiu   $a1, $s1, 0x30          # a1 = the scratch word
        la      $s5, slot
        lui     $t0, 0xA000
        or      $s5, $s5, $t0           # s5 = the slot through KSEG1
        la      $t0, handler            # the exception handler, copied to the general exception vector
        lui     $t1, 0x8000
        ori     $t1, $t1, 0x80
        li      $t2, 10
1:      lw      $t3, 0($t0)
        addiu   $t0, $t0, 4
        sw      $t3, 0($t1)
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        addiu   $t1, $t1, 4
        mfc0    $t0, $12
        nop
        lui     $t1, 0x4000             # CU2
        or      $t0, $t0, $t1
        li      $t1, -2                 # ~1: IEc off
        and     $t0, $t0, $t1
        mtc0    $t0, $12
        nop
        nop

next_batch:
        li      $t0, 1
        sw      $t0, 4($s1)
        .globl  sync_point
sync_point:
        nop                             # Lua: Exec breakpoint on this address
        lw      $s3, 0x0C($s1)          # s3 = ops left in the batch
        nop
        beqz    $s3, finished
        nop
        lui     $s2, IN_BUF_HI          # s2 = input cursor
        lui     $s4, OUT_BUF_HI         # s4 = output cursor
        sw      $zero, 0x10($s1)        # the marker belongs to the batch now being run
        sw      $s3, 0x14($s1)
        li      $t0, 2
        sw      $t0, 4($s1)

op_loop:
        lw      $t2, 0($s2)             # the instruction word
        lw      $t0, 4($s2)             # its value
        addiu   $s2, $s2, 8
        lw      $s7, 0x34($s1)          # exceptions before the operation
        sw      $t0, 0($a1)             # scratch = value (LWC2's source; SWC2 overwrites it)
        sw      $t2, 0($s5)             # slot = the instruction (KSEG1: uncached)
        move    $t1, $zero
        jalr    $s6, $s5
        nop
        lw      $t3, 0x34($s1)
        nop
        subu    $t3, $t3, $s7           # exceptions the operation raised
        srl     $t4, $t2, 25            # a COP2 command (0100101b in bits 31..25): its result is that count
        addiu   $t4, $t4, -0x25
        bnez    $t4, not_command
        nop
        b       store_result
        move    $t1, $t3                # (delay slot)
not_command:
        beqz    $t3, no_exception
        nop
        li      $t4, 1
        sw      $t4, 0x38($s1)          # an exception outside a command: the run is not valid
no_exception:
        srl     $t3, $t2, 26            # an SWC2 (opcode 3Ah) returns the word it stored
        addiu   $t3, $t3, -0x3A
        bnez    $t3, store_result
        nop
        lw      $t1, 0($a1)
        nop
store_result:
        sw      $t1, 0($s4)
        addiu   $s4, $s4, 4
        addiu   $s3, $s3, -1
        bnez    $s3, op_loop
        nop

        lw      $t0, 8($s1)
        nop
        addiu   $t0, $t0, 1
        sw      $t0, 8($s1)
        li      $t0, 0x600DF00D
        sw      $t0, 0x10($s1)
        b       next_batch
        nop

finished:
        li      $t0, 3
        sw      $t0, 4($s1)
        .globl  finished_spin
finished_spin:
        b       finished_spin           # Lua: Exec breakpoint on this address
        nop

        .balign 16
        .globl  slot
slot:
        .word   0                       # the instruction under test (written through KSEG1)
        jr      $s6
        nop
        nop

        # the exception handler (copied to 0x80000080 by _start: ten words, so keep it at or under that)
        .balign 4
handler:
        lui     $k1, 0x8001
        lw      $k0, 0x34($k1)
        nop
        addiu   $k0, $k0, 1
        sw      $k0, 0x34($k1)
        mfc0    $k0, $14                # EPC: the instruction that raised it (never in a delay slot here)
        nop
        addiu   $k0, $k0, 4
        jr      $k0
        rfe
