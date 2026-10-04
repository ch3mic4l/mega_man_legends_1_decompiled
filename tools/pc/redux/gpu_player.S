# GP0 player for the VRAM comparison with PCSX-Redux (docs/pc-port.md, "Comparing with PCSX-Redux").
# Our own code: no SDK, no game code; the GPU protocol is psx-spx's (GPUSTAT ready bits 26 and 27, the GP0/GP1/GPUREAD ports).
#
# Loaded at 0x80010000 as a PS-X EXE (tools/pc/redux_vram.py wraps the flat image). The first 0x40 bytes are the
# mailbox, then the code. The Lua side (redux/gpu_vram.lua) owns the scene input; this program owns the GPU:
#
#   loop:
#     mailbox.state = 1; sync_point            <- Lua breakpoint: dumps VRAM_BUF and the read log if mailbox.marker is set,
#                                                 copies the next scene into IN_BUF, sets mailbox.count (0 = no more)
#     count == 0 -> finished (spins; the Lua breakpoint there ends the run)
#     play the scene: chunks of {kind << 24 | n} + n words, the protocol below
#     GP1(01h), then read all of VRAM back with GP0(C0h) at (0,0) 1024x512 into VRAM_BUF
#     mailbox.done += 1; mailbox.marker = 0x600DF00D
#
# The port protocol (psx-spx, "GPU Status Register", ready bits): GPUSTAT bit 26 "gets set when the GPU wants to receive a
# command. If the bit is cleared, then the GPU wants to either receive additional parameters/data or it is busy with command
# execution", and bit 27 "gets set after sending GP0(C0h) and its parameters, and stays set until all data words are
# received". So, per chunk kind (the scene's recorder, src/pc/gpusoft/scenes.c, frames the stream this way):
#   kind 0  one GP0 command: wait for bit 26 = 1, write the command word; its parameter words follow at once, with no wait
#           (the GPU is waiting for them, bit 26 reads 0 exactly then)
#   kind 1  GP1 words: written at once (the control port; psx-spx ties it to no ready bit)
#   kind 2  the image words of the GP0(A0h) just sent: written at once (the GPU wants them)
#   kind 3  n GPUREAD words: before each one wait for bit 27 = 1, read GPUREAD, append it to the read log. The chunk's
#           payload (n words, what gpu_soft read) is skipped: it is the reference the comparison uses, not input.
# Every wait is bounded (POLL_LIMIT reads): when the bit never comes the scene is abandoned and mailbox.error (+1Ch, bits
# listed there) says which, so a renderer that disagrees on a transfer's length is a reported observation, never a hang.
# After the last expected word of a read, bit 27 must have dropped; a scene that finds it still set records that too.
#
# The scene itself carries its GPU reset and VRAM clear (the first words of every stream), so nothing here touches the
# GPU's state beyond sending the words, apart from the GP1(01h) before the final readback (psx-spx: reset the command buffer).
# The readback follows the same protocol: its command word is sent only after bit 26 reads 1. If bit 26 never comes (a
# renderer still wanting data or busy), nothing is written, the scene is flagged (error bit 32: command readiness) and the GPU
# reset with GP1(00h) (VRAM stays); then bit 26 is awaited again and the readback sent. If the command was sent but no read
# data followed (bit 27 never set), bit 16 is flagged (distinct from bit 32) and the same recovery runs. When even the second
# attempt gets no bit 26 or no data, the scene has no VRAM image (bits 64 and 8). The player never infers from either symptom
# that a transfer is pending.

        .set    noreorder
        .set    noat

        .equ    GP0_OFF,   0x810
        .equ    GP1_OFF,   0x814        # GPUSTAT reads here, GP1 commands are written here
        .equ    IN_BUF_HI, 0x8002       # IN_BUF  = 0x80020000 (up to 0x800C0000: 640 KiB; with BIG_INPUT up to 0x801C0000: 1.625 MiB)
        .ifdef  BIG_INPUT
        .equ    VRAM_HI,   0x8002       # VRAM_BUF = IN_BUF (as --defsym BIG_INPUT=1, the GPU input capture: a scene that carries a whole VRAM
                                        # does not fit beside the readback; the input is consumed before the readback starts)
        .else
        .equ    VRAM_HI,   0x800C       # VRAM_BUF = 0x800C0000 (1 MiB, up to 0x801C0000)
        .endif
        .equ    LOG_HI,    0x801C       # LOG_BUF = 0x801C0000 (192 KiB, up to 0x801F0000): the GPUREAD words of kind-3 chunks
        .equ    LOG_END_HI, 0x801F
        .equ    POLL_LIMIT_HI, 4        # 4 << 16 = 262144 GPUSTAT reads per wait

        .section .text
        .globl  mailbox
mailbox:
        .word   0x50555047              # +00 "GPUP" (the player is up)
        .word   0                       # +04 state: 1 waiting at sync_point, 2 playing, 3 finished
        .word   0xFFFFFFFF              # +08 index of the last scene whose VRAM is in VRAM_BUF (-1: none)
        .word   0                       # +0C words of the next scene in IN_BUF (set by Lua; 0 = no more)
        .word   0                       # +10 marker: 0x600DF00D when VRAM_BUF holds a completed readback
        .word   0                       # +14 words read back by the last scene's final readback
        .word   0                       # +18 words in the read log (the kind-3 chunks of the scene)
        .word   0                       # +1C error bits of the scene: 1 bit 26 never set, 2 bit 27 never set,
                                        #     4 bit 27 still set after a read's last expected word, 8 the final VRAM readback stalled or
                                        #     is missing (the image is partial or absent), 16 the final readback command was sent but
                                        #     no read data came, 32 bit 26 never set before the final readback command (nothing was
                                        #     written), 64 the same after the recovery GP1(00h) (with 8)
        .space  0x20

        .globl  _start
_start:
        lui     $sp, 0x8020
        ori     $sp, $sp, 0xFF00
        lui     $s0, 0x1F80
        ori     $s0, $s0, 0x1000        # s0 = I/O base
        lui     $s1, 0x8001             # s1 = mailbox

next_scene:
        li      $t0, 1
        sw      $t0, 4($s1)
        .globl  sync_point
sync_point:
        nop                             # Lua: Exec breakpoint on this address
        lw      $s3, 0x0C($s1)          # s3 = words left in the scene
        nop
        beqz    $s3, finished
        nop
        lui     $s2, IN_BUF_HI          # s2 = cursor
        lui     $s6, LOG_HI             # s6 = read log cursor
        move    $s7, $zero              # s7 = error
        sw      $zero, 0x10($s1)        # the marker belongs to the scene now being played
        li      $t0, 2
        sw      $t0, 4($s1)

chunk_header:
        lw      $t0, 0($s2)
        addiu   $s2, $s2, 4
        addiu   $s3, $s3, -1
        srl     $t1, $t0, 24            # kind
        lui     $t2, 0x00FF
        ori     $t2, $t2, 0xFFFF
        and     $t0, $t0, $t2           # t0 = words in the chunk
        beqz    $t0, chunk_done
        addiu   $t3, $s0, GP0_OFF       # (delay slot) t3 = the chunk's port
        beqz    $t1, command            # kind 0
        addiu   $t2, $t1, -1            # (delay slot)
        beqz    $t2, write_words        # kind 1: GP1
        addiu   $t3, $s0, GP1_OFF       # (delay slot)
        addiu   $t2, $t1, -2
        beqz    $t2, write_words        # kind 2: image words, GP0
        addiu   $t3, $s0, GP0_OFF       # (delay slot)
        b       read_words              # kind 3
        nop

        # kind 0: the command word once bit 26 is set, then the parameters
command:
        jal     wait_bit26
        nop
        beqz    $v0, abandon26
        nop
        lw      $t4, 0($s2)
        addiu   $s2, $s2, 4
        addiu   $s3, $s3, -1
        addiu   $t0, $t0, -1
        sw      $t4, GP0_OFF($s0)
        # fall into write_words with the parameters

        # t0 words from the chunk to the port t3, no waiting
write_words:
        beqz    $t0, chunk_done
        nop
        lw      $t4, 0($s2)
        addiu   $s2, $s2, 4
        addiu   $s3, $s3, -1
        addiu   $t0, $t0, -1
        b       write_words
        sw      $t4, 0($t3)             # (delay slot)

        # kind 3: skip the payload, read t0 GPUREAD words into the log
read_words:
        sll     $t1, $t0, 2
        addu    $s2, $s2, $t1           # the payload is not input
        subu    $s3, $s3, $t0
        lui     $t9, LOG_END_HI         # t9 = end of the log
rd_next:
        beqz    $t0, read_end
        nop
        jal     wait_bit27
        nop
        beqz    $v0, abandon27
        nop
        lw      $t4, GP0_OFF($s0)       # GPUREAD
        addiu   $t0, $t0, -1
        sltu    $t5, $s6, $t9
        beqz    $t5, rd_next            # the log is full: the word is read and dropped
        nop
        sw      $t4, 0($s6)
        b       rd_next
        addiu   $s6, $s6, 4             # (delay slot)

read_end:
        lw      $t5, GP1_OFF($s0)       # all expected words are in: psx-spx says bit 27 stays set only until then
        lui     $t6, 0x0800
        and     $t5, $t5, $t6
        beqz    $t5, chunk_done
        nop
        ori     $s7, $s7, 4             # a renderer that offers more data than gpu_soft's length
chunk_done:
        bgtz    $s3, chunk_header
        nop

        # ---- end of the scene (also where an abandoned one lands): cancel any transfer in progress, then read the whole
        # VRAM back: GP0(C0h), xy = 0, wh = 1024 x 512
scene_end:
        lui     $t4, 0x0100
        sw      $t4, GP1_OFF($s0)       # GP1(01h): reset the command buffer
        jal     send_readback           # waits for bit 26 itself and sends nothing when it never comes (v0 = 0)
        nop
        beqz    $v0, not_ready          # the GPU never wanted a command word: nothing was written
        nop
        jal     wait_bit27
        nop
        bnez    $v0, readback_go
        nop
        ori     $s7, $s7, 16            # the command was accepted (bit 26 was set) but no read data came
        b       recover
        nop
not_ready:
        ori     $s7, $s7, 32            # command readiness failed: bit 26 never set, no word of the readback was sent
recover:
        sw      $zero, GP1_OFF($s0)     # GP1(00h): reset the GPU (VRAM stays); then command readiness is awaited again
        jal     send_readback
        nop
        beqz    $v0, readback_dead      # not even after the reset: nothing more is written
        nop
        jal     wait_bit27
        nop
        bnez    $v0, readback_go
        nop
readback_dead:
        b       readback_done           # no VRAM image for this scene (VRAM_BUF is the previous scene's)
        ori     $s7, $s7, 72            # (delay slot) 64 the recovery failed too, 8 the image is missing
readback_go:
        lui     $s4, VRAM_HI            # s4 = destination cursor
        lui     $s5, 0x0004             # s5 = 262144 words
readback:
        jal     wait_bit27
        nop
        beqz    $v0, readback_failed
        nop
        lw      $t4, GP0_OFF($s0)       # GPUREAD
        addiu   $s5, $s5, -1
        sw      $t4, 0($s4)
        bgtz    $s5, readback
        addiu   $s4, $s4, 4             # (delay slot)
        b       readback_done
        nop
readback_failed:
        ori     $s7, $s7, 8             # the VRAM readback itself stalled: the VRAM image is partial
readback_done:
        lw      $t0, 8($s1)
        lui     $t1, 0x0004
        addiu   $t0, $t0, 1
        sw      $t0, 8($s1)             # one more scene in VRAM_BUF
        sw      $t1, 0x14($s1)
        lui     $t2, LOG_HI
        subu    $t2, $s6, $t2
        srl     $t2, $t2, 2
        sw      $t2, 0x18($s1)          # words in the read log
        sw      $s7, 0x1C($s1)          # error
        lui     $t0, 0x600D
        ori     $t0, $t0, 0xF00D
        sw      $t0, 0x10($s1)          # marker last
        b       next_scene
        nop

        # a wait timed out: drop the rest of the scene, remember which bit never came
abandon26:
        b       scene_end
        ori     $s7, $s7, 1             # (delay slot)
abandon27:
        b       scene_end
        ori     $s7, $s7, 2             # (delay slot)

        # GP0(C0h), xy = 0, wh = 1024 x 512: the command word after bit 26, the two parameters straight after. v0 = 1 when
        # sent; v0 = 0 when bit 26 never came (POLL_LIMIT reads), then nothing is written
send_readback:
        move    $fp, $ra
        jal     wait_bit26
        nop
        beqz    $v0, readback_sent      # v0 = 0: not ready, write nothing
        nop
        lui     $t4, 0xC000
        sw      $t4, GP0_OFF($s0)
        sw      $zero, GP0_OFF($s0)
        lui     $t4, 0x0200
        ori     $t4, $t4, 0x0400
        sw      $t4, GP0_OFF($s0)
        li      $v0, 1
readback_sent:
        jr      $fp
        nop

        # v0 = 1 once GPUSTAT bit 26 (ready to receive a command word) reads 1, 0 after POLL_LIMIT reads (clobbers t5-t7)
wait_bit26:
        b       wait_bit
        lui     $t6, 0x0400
        # v0 = 1 once GPUSTAT bit 27 (ready to send VRAM to CPU) reads 1, 0 after POLL_LIMIT reads
wait_bit27:
        lui     $t6, 0x0800
wait_bit:
        lui     $t7, POLL_LIMIT_HI
1:      lw      $t5, GP1_OFF($s0)
        addiu   $t7, $t7, -1
        and     $t5, $t5, $t6
        bnez    $t5, 2f
        li      $v0, 1                  # (delay slot)
        bnez    $t7, 1b
        nop
        move    $v0, $zero
2:      jr      $ra
        nop

finished:
        li      $t0, 3
        sw      $t0, 4($s1)
        .globl  finished_spin
finished_spin:
        b       finished_spin           # Lua: Exec breakpoint on this address
        nop
