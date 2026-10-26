"""Tests for tools/dupes.py, built entirely on synthetic fixtures -- no game bytes, no real EXE or
overlay data (docs/legal.md). MIPS words are hand-encoded, not extracted from any game file (see
tests/test_psyq.py/test_inventory.py for the same convention)."""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import dupes  # noqa: E402
import inventory  # noqa: E402

# --- synthetic MIPS encoding (not extracted from any game file) --------------------------------

J_OP, JAL_OP, ADDIU_OP, ORI_OP, LUI_OP, LW_OP, SW_OP, BEQ_OP = 0x02, 0x03, 0x09, 0x0D, 0x0F, 0x23, 0x2B, 0x04
# The 6 memory ops psyq_detect.MEMORY_OPS (8 ops) omits (dupes-r1-review.md finding 3) -- opcode
# numbers match psyq_detect.MEMORY_OPCODES.
LWL_OP, LWR_OP, SWL_OP, SWR_OP, LWC2_OP, SWC2_OP = 0x22, 0x26, 0x2A, 0x2E, 0x32, 0x3A
ZERO, T0, T1, T2, A0, SP, GP, RA, AT = 0, 8, 9, 10, 4, 29, 28, 31, 1


def encode_j(opcode: int, target: int) -> int:
    return (opcode << 26) | ((target >> 2) & 0x03FFFFFF)


def encode_i(opcode: int, rs: int, rt: int, imm: int) -> int:
    return (opcode << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def encode_jr(rs: int) -> int:
    return (rs << 21) | 0x08  # SPECIAL, funct=jr


def encode_jalr(rs: int, rd: int = RA) -> int:
    return (rs << 21) | (rd << 11) | 0x09  # SPECIAL, funct=jalr


def encode_r(rs: int, rt: int, rd: int, funct: int, sa: int = 0) -> int:
    return (rs << 21) | (rt << 16) | (rd << 11) | (sa << 6) | funct


ADD_FUNCT = 0x20  # add $rd, $rs, $rt -- rd is the only destination; rs/rt are both sources


def encode_mtc2(rt_gpr: int, cop2_reg: int = 0) -> int:
    """`mtc2 $rt_gpr, $cop2_reg` -- reads a GPR to fill a COP2 register; COP2 opcode 0x12, rs=4
    (the MTC2 sub-op)."""
    return (0x12 << 26) | (4 << 21) | (rt_gpr << 16) | (cop2_reg << 11)


def encode_mfc2(rt_gpr: int, cop2_reg: int = 0) -> int:
    """`mfc2 $rt_gpr, $cop2_reg` -- writes a GPR from a COP2 register; COP2 opcode 0x12, rs=0 (the
    MFC2 sub-op)."""
    return (0x12 << 26) | (0 << 21) | (rt_gpr << 16) | (cop2_reg << 11)


def code_of(words: list) -> bytes:
    return struct.pack(f"<{len(words)}I", *words)


NOP = 0x00000000
BASE = 0x80100000  # arbitrary vaddr for these fixtures; not a real game address


def masked_of(words: list, base: int = BASE) -> list:
    entries = dupes.decode_function(code_of(words), base)
    return dupes.mask_function(entries)


# --- mask_function: unconditional masks --------------------------------------------------------


def test_jal_target_is_masked():
    word = encode_j(JAL_OP, 0x80101234)
    (masked,) = masked_of([word])
    assert masked == word & 0xFC000000
    assert masked != word  # sanity: the fixture actually carries a nonzero target


def test_j_target_is_masked():
    word = encode_j(J_OP, 0x80104444)
    (masked,) = masked_of([word])
    assert masked == word & 0xFC000000


def test_lui_immediate_without_a_lo_use_is_kept():
    """A lone `lui` is a plain numeric immediate until a lo access proves it a relocated hi half."""
    word = encode_i(LUI_OP, ZERO, T0, 0x8010)
    (masked,) = masked_of([word])
    assert masked == word


def test_lui_paired_with_a_load_is_masked():
    """`lui; lw` is a hi/lo address pair: the lui's immediate is relocated, so two copies at other addresses hash alike."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    lw = encode_i(LW_OP, AT, T0, 0x1234)
    masked = masked_of([lui, lw])
    assert masked[0] == lui & 0xFFFF0000
    assert masked_of([encode_i(LUI_OP, ZERO, AT, 0x8011), lw]) == masked


def test_lui_paired_with_an_addiu_is_masked():
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    addiu = encode_i(ADDIU_OP, T0, T0, 0x1234)
    assert masked_of([lui, addiu])[0] == lui & 0xFFFF0000


def test_lui_feeding_an_ori_keeps_its_immediate():
    """`lui; ori` builds a plain 32-bit constant (`li $t0,0x12345678`): two constants differing in the hi half must not hash alike."""
    ori = encode_i(ORI_OP, T0, T0, 0x5678)
    one = masked_of([encode_i(LUI_OP, ZERO, T0, 0x1234), ori])
    other = masked_of([encode_i(LUI_OP, ZERO, T0, 0x4321), ori])
    assert one[0] == encode_i(LUI_OP, ZERO, T0, 0x1234)
    assert one != other


def test_ori_low_half_of_a_lui_ori_pair_is_kept():
    """`lui; ori` constants with equal hi halves and different lo halves are different numbers: the `ori` immediate is not masked."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x1234)
    one = masked_of([lui, encode_i(ORI_OP, T0, T0, 0x5678)])
    other = masked_of([lui, encode_i(ORI_OP, T0, T0, 0x9ABC)])
    assert one[1] == encode_i(ORI_OP, T0, T0, 0x5678)
    assert one != other


def test_lui_with_a_different_numeric_value_does_not_hash_alike():
    """Two functions differing only in a lone `lui` constant (a bit mask, say) are not duplicates."""
    assert masked_of([encode_i(LUI_OP, ZERO, T0, 0x0001)]) != masked_of([encode_i(LUI_OP, ZERO, T0, 0x0002)])


# --- mask_function: hi/lo pairing ---------------------------------------------------------------


def test_addiu_paired_with_preceding_lui_is_masked():
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    addiu = encode_i(ADDIU_OP, T0, T0, 0x1234)  # %lo consumer of the lui above
    masked = masked_of([lui, addiu])
    assert masked[1] == addiu & 0xFFFF0000


def test_load_paired_with_preceding_lui_is_masked():
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    lw = encode_i(LW_OP, AT, T0, 0x1234)  # lw $t0, %lo(x)($at)
    masked = masked_of([lui, lw])
    assert masked[1] == lw & 0xFFFF0000


def test_second_load_off_same_hi_register_is_also_masked():
    """A single lui feeding two later loads (same page, two fields) -- both are %lo consumers."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    lw1 = encode_i(LW_OP, AT, T0, 0x1234)
    lw2 = encode_i(LW_OP, AT, T1, 0x1238)
    masked = masked_of([lui, lw1, lw2])
    assert masked[1] == lw1 & 0xFFFF0000
    assert masked[2] == lw2 & 0xFFFF0000


def test_unpaired_addiu_is_kept_as_ordinary_immediate():
    """A stack-frame adjustment: rs=rt=$sp, never preceded by a lui into $sp -- must not be masked."""
    word = encode_i(ADDIU_OP, SP, SP, -0x20)
    (masked,) = masked_of([word])
    assert masked == word


def test_addiu_after_unrelated_register_write_is_not_treated_as_paired():
    """$t0 is redefined by an ordinary op between the lui and a later addiu on $t0 -- the lui's
    pending state must not leak across that redefinition."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    clobber = encode_i(ORI_OP, ZERO, T0, 0x1)  # redefines $t0 from $zero, not from the lui
    addiu = encode_i(ADDIU_OP, T0, T0, 0x40)   # ordinary offset off the clobbered value
    masked = masked_of([lui, clobber, addiu])
    assert masked[2] == addiu  # unmasked: $t0 no longer holds the lui's pending value


ADDU_FUNCT = 0x21  # addu $rd, $rs, $rt


def test_index_addu_onto_the_hi_register_keeps_the_lo_access_masked():
    """The compiler's table access `lui $at,%hi(T); addu $at,$at,$i; lbu $v,%lo(T)($at)` (m7-families15): the addu leaves the hi half in $at,
    so the lbu's immediate is a relocation and two copies at different link addresses must hash equal."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    addu = encode_r(AT, T1, AT, ADDU_FUNCT)  # addu $at, $at, $t1
    lbu = encode_i(0x24, AT, T0, 0x1234)     # lbu $t0, %lo(T)($at)
    other = [encode_i(LUI_OP, ZERO, AT, 0x8011), addu, encode_i(0x24, AT, T0, 0x4321)]
    masked = masked_of([lui, addu, lbu])
    assert masked[2] == lbu & 0xFFFF0000
    assert masked == masked_of(other)
    swapped = encode_r(T1, AT, AT, ADDU_FUNCT)  # addu $at, $t1, $at: the same, operands swapped
    assert masked_of([lui, swapped, lbu])[2] == lbu & 0xFFFF0000


def test_addu_that_does_not_extend_the_hi_register_still_clears_it():
    """`addu $at, $t0, $t1` redefines $at from two other registers: the lbu below is an ordinary offset, kept."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    addu = encode_r(T0, T1, AT, ADDU_FUNCT)
    lbu = encode_i(0x24, AT, T0, 0x1234)
    assert masked_of([lui, addu, lbu])[2] == lbu
    both = encode_r(AT, AT, AT, ADDU_FUNCT)  # addu $at, $at, $at: doubles the hi half, no longer an address
    assert masked_of([lui, both, lbu])[2] == lbu


def test_addiu_consuming_its_own_hi_is_not_itself_pending():
    """lui/addiu resolves $at to a final address; a further load off $at with a plain field offset
    is an ordinary access, not a second %lo use."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    addiu = encode_i(ADDIU_OP, AT, AT, 0x20)
    lw = encode_i(LW_OP, AT, T0, 4)  # struct-field offset off the now-resolved pointer
    masked = masked_of([lui, addiu, lw])
    assert masked[1] == addiu & 0xFFFF0000  # the pairing itself is still masked
    assert masked[2] == lw                  # but this one is an ordinary offset, kept


# --- mask_function: gp-relative ------------------------------------------------------------------


def test_gp_relative_load_is_masked_without_any_lui():
    word = encode_i(LW_OP, GP, T0, 0x20)
    (masked,) = masked_of([word])
    assert masked == word & 0xFFFF0000


def test_gp_relative_addiu_is_masked():
    word = encode_i(ADDIU_OP, GP, T0, 0x20)
    (masked,) = masked_of([word])
    assert masked == word & 0xFFFF0000


# --- mask_function: kept as-is -------------------------------------------------------------------


def test_branch_offset_is_kept():
    word = encode_i(BEQ_OP, ZERO, ZERO, 4)
    (masked,) = masked_of([word])
    assert masked == word


def test_ordinary_store_offset_is_kept():
    word = encode_i(SW_OP, SP, T0, 0x10)  # sw $t0, 0x10($sp) -- an ordinary stack slot, no lui
    (masked,) = masked_of([word])
    assert masked == word


# --- mask_function: join- and delay-slot-clearing soundness (mirrors psyq_detect.find_calls) ----


def test_pending_hi_is_cleared_at_a_join():
    """lui $t0,hi; beq zero,zero,Y (Y = the word right after the delay slot); nop; addiu $t0,$t0,lo
    at Y. Y is a branch target -- a join -- so pending_hi must be cleared there even though, in this
    particular byte stream, the addiu is also reachable by straight-line fallthrough. Conservative
    (may miss a real pairing), never unsound (never masks something that might not be paired on
    some path) -- see the module docstring and psyq_detect.find_calls's own join-clearing rule."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    beq = encode_i(BEQ_OP, ZERO, ZERO, 1)  # target = (addr_of_beq + 4) + 4*1 = addr_of_beq + 8
    delay_nop = NOP
    addiu = encode_i(ADDIU_OP, T0, T0, 0x1234)
    masked = masked_of([lui, beq, delay_nop, addiu])
    assert masked[3] == addiu  # NOT masked: cleared at the join before this instruction is read


def test_store_of_the_hi_register_does_not_clear_its_pending_state():
    """Reviewer's exact repro (dupes-r1-review.md finding 2): lui $t0,hi; sw $t0,N($sp) -- the store
    READS $t0 (the value being stored), it never writes it, so a later %lo consumer of $t0 must
    still be recognized as paired."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    sw = encode_i(SW_OP, SP, T0, 0x10)          # sw $t0, 0x10($sp) -- ordinary stack store of $t0
    addiu = encode_i(ADDIU_OP, T0, T1, 0x1234)  # addiu $t1, $t0, lo -- still a %lo consumer of $t0
    masked = masked_of([lui, sw, addiu])
    assert masked[1] == sw  # the store's own offset is ordinary (base=$sp, not paired/gp) -- kept
    assert masked[2] == addiu & 0xFFFF0000  # NOT lost: $t0's pending hi survived the store


def test_lwc2_does_not_clobber_a_pending_hi_sharing_its_rt_number():
    """`lwc2`'s `rt` field names a COP2 register, not a GPR -- it must not be treated as writing
    (and thus invalidating) a GPR's pending-hi state that happens to share the same register
    *number* (dupes-r1-review.md findings 2 and 3 interacting)."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)          # $t0 (GPR 8) becomes pending
    lwc2 = encode_i(LWC2_OP, SP, T0, 0x10)            # rt field = 8, but names a COP2 register here
    addiu = encode_i(ADDIU_OP, T0, T1, 0x1234)        # still consumes $t0's pending hi
    masked = masked_of([lui, lwc2, addiu])
    assert masked[2] == addiu & 0xFFFF0000


def test_arithmetic_source_operand_does_not_clear_its_pending_state():
    """dupes-r2-review.md finding 2: an R-type arithmetic op's `rt` is a *second source operand*,
    not a destination (`add $rd, $rs, $rt` writes only $rd) -- the reviewer's exact repro: lui
    defines $t0's high half; `add $t1, $a0, $t0` reads $a0 and $t0 into $t1, writing only $t1;
    completing $t0's address afterwards must still see $t0 as pending."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)              # $t0 becomes pending
    add = encode_r(A0, T0, T1, ADD_FUNCT)                  # add $t1, $a0, $t0 -- writes only $t1
    addiu = encode_i(ADDIU_OP, T0, T2, 0x1234)             # still a %lo consumer of $t0
    masked = masked_of([lui, add, addiu])
    assert masked[2] == addiu & 0xFFFF0000


def test_mtc2_transfer_from_gpr_does_not_clear_its_pending_state():
    """dupes-r2-review.md finding 2: `mtc2 $t0, $0` *reads* $t0 (a GPR) to fill a COP2 register --
    it does not write $t0, so a later %lo consumer of $t0's pending hi must still see it."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    mtc2 = encode_mtc2(T0, cop2_reg=0)
    addiu = encode_i(ADDIU_OP, T0, T1, 0x1234)
    masked = masked_of([lui, mtc2, addiu])
    assert masked[2] == addiu & 0xFFFF0000


def test_mfc2_transfer_to_gpr_does_clear_its_pending_state():
    """The reverse transfer, `mfc2 $t0, $0`, *writes* $t0 from a COP2 register -- it must clear any
    pending hi tracked on $t0, the same as any other ordinary redefinition."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    mfc2 = encode_mfc2(T0, cop2_reg=0)
    addiu = encode_i(ADDIU_OP, T0, T1, 0x1234)  # $t0 was redefined by mfc2 -- no longer pending
    masked = masked_of([lui, mfc2, addiu])
    assert masked[2] == addiu  # unmasked: an ordinary offset off the mfc2 result, not a %lo pairing


@pytest.mark.parametrize("name,opcode", sorted(
    {"lwl": LWL_OP, "lwr": LWR_OP, "swl": SWL_OP, "swr": SWR_OP, "lwc2": LWC2_OP, "swc2": SWC2_OP}.items()))
def test_previously_missing_memory_op_paired_with_lui_is_masked(name, opcode):
    """dupes-r1-review.md finding 3: psyq_detect.MEMORY_OPS (8 ops) omitted these 6 -- their %lo
    field must still be masked when it completes a still-pending lui in the base register ($rs)."""
    lui = encode_i(LUI_OP, ZERO, AT, 0x8010)
    op = encode_i(opcode, AT, T0, 0x1234)  # rs=$at (the pending-hi reg); rt is irrelevant to masking
    masked = masked_of([lui, op])
    assert masked[1] == op & 0xFFFF0000


@pytest.mark.parametrize("name,opcode", sorted(
    {"lwl": LWL_OP, "lwr": LWR_OP, "swl": SWL_OP, "swr": SWR_OP, "lwc2": LWC2_OP, "swc2": SWC2_OP}.items()))
def test_previously_missing_memory_op_gp_relative_is_masked(name, opcode):
    """Same 6 ops, gp-relative case (base=$gp, no lui at all)."""
    word = encode_i(opcode, GP, T0, 0x20)
    (masked,) = masked_of([word])
    assert masked == word & 0xFFFF0000


def test_pending_hi_set_in_a_delay_slot_does_not_survive_past_it():
    """jalr $t1 (delay slot below); lui $t0,hi (the delay slot itself -- processed normally, then
    wiped); addiu $t0,$t0,lo. Mirrors psyq_detect.find_calls's finding-3 delay-slot rule: a transfer's
    delay slot is real and processed, but nothing may survive past it into the next instruction."""
    jalr = encode_jalr(T1)
    lui_in_delay_slot = encode_i(LUI_OP, ZERO, T0, 0x8010)
    addiu = encode_i(ADDIU_OP, T0, T0, 0x1234)
    masked = masked_of([jalr, lui_in_delay_slot, addiu])
    assert masked[2] == addiu  # NOT masked: the delay slot's lui was cleared right after it ran


# --- function boundaries: entry-point selection (dupes-r1-review.md finding 1) ------------------


def _blob(words: list, base: int = BASE) -> "dupes.Blob":
    data = code_of(words)
    return dupes.Blob("T", "test", base, data, [(base, base + len(data))])


def test_j_to_a_loop_top_inside_the_same_function_is_not_promoted():
    """An internal backward `j` (a loop back-edge) targets a point inside the *same* pass-1 piece
    as the jump itself -- not provably outside the jumping function's own extent, so it must stay an
    ordinary internal jump, never a new entry point (dupes-r1-review.md finding 1)."""
    def jr(rs):
        return (rs << 21) | 0x08

    words = [
        encode_j(JAL_OP, BASE + 4 * 3),           # 0: jal FUNC_B (proves FUNC_B @ word 3)
        NOP,                                      # 1: delay slot
        jr(RA),                                   # 2: return, ends the stub above
        NOP,                                      # 3: delay slot -- FUNC_B starts here (proven)
        encode_i(ADDIU_OP, ZERO, T0, 10),          # 4: LOOP_TOP: loop init
        encode_i(ADDIU_OP, T0, T0, -1),            # 5: loop body
        encode_j(J_OP, BASE + 4 * 4),              # 6: j LOOP_TOP -- internal, backward
        NOP,                                       # 7: delay slot
        jr(RA),                                    # 8: eventual return
    ]
    blob = _blob(words)
    proven, calls = dupes.blob_entry_points(blob)
    refined, _pieces = dupes.refine_entry_points_for_tail_calls(blob, proven, calls)
    assert refined == proven  # LOOP_TOP's address must not have been added
    assert (BASE + 4 * 4) not in refined


def test_j_to_a_target_outside_the_callers_extent_is_promoted_as_a_tail_call():
    """A plain `j` whose target lies outside the pass-1 piece containing the jump is a *proven*
    tail call (some other proven entry point already separates the two) -- it must be promoted to
    an entry point, and `build_functions` must then split the tail-call target off as its own
    function rather than leaving it merged with the caller (dupes-r1-review.md finding 1)."""
    def jr(rs):
        return (rs << 21) | 0x08

    words = [
        encode_j(JAL_OP, BASE + 4 * 4),            # 0: jal FUNC_C (proves FUNC_C @ word 4)
        NOP,                                       # 1
        jr(RA),                                    # 2: ends the leading stub
        NOP,                                       # 3
        jr(RA),                                    # 4: FUNC_C: a trivial return
        NOP,                                       # 5
        encode_i(ADDIU_OP, T0, T0, 1),              # 6: FUNC_B body (proven via a later jal)
        encode_j(J_OP, BASE + 4 * 11),              # 7: tail j -> TAILTARGET (word 11)
        NOP,                                        # 8
        encode_i(ADDIU_OP, T1, T1, 2),               # 9: FUNC_D body (proven via a later jal),
        encode_i(ADDIU_OP, T1, T1, 3),               # 10: no return -- falls through to TAILTARGET
        encode_i(ADDIU_OP, ZERO, 2, 0),              # 11: TAILTARGET body -- reached only via the
                                                      #     plain j above, never itself a jal target
        jr(RA),                                      # 12
        NOP,                                          # 13
        encode_j(JAL_OP, BASE + 4 * 6),               # 14: jal FUNC_B
        NOP,                                          # 15
        encode_j(JAL_OP, BASE + 4 * 9),               # 16: jal FUNC_D
        NOP,                                          # 17
        jr(RA),                                       # 18
        NOP,                                          # 19
    ]
    blob = _blob(words)
    proven, calls = dupes.blob_entry_points(blob)
    tailtarget = BASE + 4 * 11
    assert tailtarget not in proven  # never itself a jal/computed-call target
    refined, _pieces = dupes.refine_entry_points_for_tail_calls(blob, proven, calls)
    assert tailtarget in refined

    funcs = dupes.build_functions([blob])
    starts = {f.start for f in funcs}
    assert tailtarget in starts  # split off as its own function, not merged into FUNC_D's piece
    tail_func = next(f for f in funcs if f.start == tailtarget)
    assert tail_func.end == BASE + 4 * 14  # ends where FUNC_B's proving jal begins


def test_shared_epilogue_reached_by_two_tail_calls_is_promoted_once():
    """Two different (proven) functions tail-jump to the same shared epilogue -- both, in
    isolation, prove it's outside their own extent; the resulting entry-point set must contain that
    one address once (a set, not a multiset), and the epilogue must come out as one physical piece,
    not duplicated per caller (dupes-r1-review.md finding 1, "jumps to common epilogues"). But that
    piece is a shared *tail*, not an independently reusable whole function -- its start was only ever
    added by pass 2's heuristic promotion, never proven, so it must be reported `uncertain`
    (`promoted_only`), not silently counted in the whole-function tables (dupes-r2-review.md
    finding 1: "the new shared-epilogue fixture currently asserts that such a suffix becomes a
    function")."""
    def jr(rs):
        return (rs << 21) | 0x08

    words = [
        encode_j(JAL_OP, BASE + 4 * 4),             # 0: jal FUNC_C
        NOP, jr(RA), NOP,                            # 1-3
        jr(RA), NOP,                                 # 4-5: FUNC_C
        encode_i(ADDIU_OP, T0, T0, 1),                # 6: FUNC_B body
        encode_j(J_OP, BASE + 4 * 11),                # 7: tail j -> shared EPILOGUE (word 11)
        NOP,                                          # 8
        encode_i(ADDIU_OP, T1, T1, 2),                # 9: FUNC_D body (no return)
        encode_i(ADDIU_OP, T1, T1, 3),                # 10
        encode_i(ADDIU_OP, ZERO, 2, 0),                # 11: EPILOGUE body
        jr(RA), NOP,                                   # 12-13
        encode_i(ADDIU_OP, T0, T0, 9),                  # 14: FUNC_E body
        encode_j(J_OP, BASE + 4 * 11),                  # 15: tail j -> same EPILOGUE (backward)
        NOP,                                            # 16
        encode_j(JAL_OP, BASE + 4 * 6),                 # 17: jal FUNC_B
        NOP,                                            # 18
        encode_j(JAL_OP, BASE + 4 * 9),                 # 19: jal FUNC_D
        NOP,                                            # 20
        encode_j(JAL_OP, BASE + 4 * 14),                # 21: jal FUNC_E
        NOP,                                            # 22
        jr(RA), NOP,                                    # 23-24
    ]
    blob = _blob(words)
    proven, calls = dupes.blob_entry_points(blob)
    epilogue = BASE + 4 * 11
    refined, _pieces = dupes.refine_entry_points_for_tail_calls(blob, proven, calls)
    assert epilogue in refined

    funcs = dupes.build_functions([blob])
    epilogue_funcs = [f for f in funcs if f.start == epilogue]
    assert len(epilogue_funcs) == 1  # one physical piece, not one per caller
    assert not epilogue_funcs[0].certain  # a promoted tail, not a proven whole function
    assert "promoted_only" in epilogue_funcs[0].uncertain_reasons


def test_indirect_dispatch_with_early_return_defeats_pass_1_and_is_flagged_uncertain():
    """The reviewer's exact fixture (dupes-r2-review.md finding 1): *one* real function that
    allocates a stack frame, dispatches indirectly (register target, never resolved to a constant)
    to either of two blocks, returns early from one of them, and reaches its own shared
    stack-restoring epilogue from the other. `split_functions` only tracks *direct* branch/`j`
    reach, so it cannot see that the indirect dispatch can reach the epilogue from below (the
    second block) as well as from above (falling straight through from the first) -- it wrongly
    cuts this single function into pass-1 pieces at relative byte ranges [0,28) and [28,40), then
    pass 2 promotes the internal epilogue at relative offset 16 as if it were a separate function's
    start, exactly as the review describes. This module no longer claims that promotion is sound:
    the promoted epilogue piece must come out `uncertain`, carrying all three evidence-class
    reasons -- `promoted_only` (its start was never proven), `tail_only` (it only restores the
    stack), and `indirect_dispatch` (it sits in a pass-1 region containing the unresolved `jr`)."""
    words = [
        encode_i(ADDIU_OP, SP, SP, -8),        # 0 (offset  0): prologue -- allocate the frame
        encode_jr(T0),                          # 1 (offset  4): indirect dispatch, target unresolved
        NOP,                                    # 2 (offset  8): delay slot
        encode_i(ADDIU_OP, T1, T1, 1),           # 3 (offset 12): block A -- falls into the epilogue
        encode_i(ADDIU_OP, SP, SP, 8),           # 4 (offset 16): EPILOGUE -- restore the stack
        encode_jr(RA),                           # 5 (offset 20): EPILOGUE -- return
        NOP,                                     # 6 (offset 24): delay slot
        encode_i(ADDIU_OP, T2, T2, 2),            # 7 (offset 28): block B -- does extra work first
        encode_j(J_OP, BASE + 4 * 4),              # 8 (offset 32): j EPILOGUE -- backward, shared tail
        NOP,                                        # 9 (offset 36): delay slot
    ]
    blob = _blob(words)
    epilogue = BASE + 4 * 4

    proven, calls = dupes.blob_entry_points(blob)
    assert epilogue not in proven  # never a jal/computed-call target -- only reachable via the j

    refined, pass1_pieces = dupes.refine_entry_points_for_tail_calls(blob, proven, calls)
    assert sorted(pass1_pieces) == [(BASE, BASE + 28), (BASE + 28, BASE + 40)]  # the review's exact
                                                                                 # false pass-1 cut
    assert epilogue in refined  # pass 2 still promotes it -- that heuristic step is unchanged

    funcs = dupes.build_functions([blob])
    epilogue_funcs = [f for f in funcs if f.start == epilogue]
    assert len(epilogue_funcs) == 1
    ep = epilogue_funcs[0]
    assert not ep.certain
    assert ep.uncertain_reasons == {"promoted_only", "tail_only", "indirect_dispatch"}


# --- hashing/grouping -----------------------------------------------------------------------------


def _func(unit, kind, start, size, exact_hash, loose_hash="l"):
    return dupes.Func(unit=unit, kind=kind, start=start, end=start + size,
                       exact_hash=exact_hash, loose_hash=loose_hash)


def test_hash_words_is_length_sensitive():
    assert dupes.hash_words([1, 2]) != dupes.hash_words([1, 2, 0])


def test_hash_words_is_deterministic_and_order_sensitive():
    assert dupes.hash_words([1, 2, 3]) == dupes.hash_words([1, 2, 3])
    assert dupes.hash_words([1, 2, 3]) != dupes.hash_words([3, 2, 1])


def test_analyze_splits_cross_unit_from_within_unit_groups():
    funcs = [
        _func("main", "main", 0x1000, 20, "H1"),
        _func("st05", "stage", 0x2000, 20, "H1"),   # cross-unit with the one above
        _func("st06", "stage", 0x3000, 24, "H2"),
        _func("st06", "stage", 0x3100, 24, "H2"),   # within-unit repeat (same unit, twice)
    ]
    an = dupes.analyze(funcs)
    assert set(an.exact_groups.keys()) == {"H1"}
    within = {(g.exact_hash, g.unit): g for g in an.within_unit_groups}
    assert set(within.keys()) == {("H2", "st06")}
    assert within[("H2", "st06")].overlaps_cross_unit is False
    assert len(an.exact_groups["H1"]) == 2
    assert dupes.bytes_saved(an.exact_groups) == 20  # one extra 20-byte copy saved


def test_analyze_within_unit_group_also_reports_when_it_overlaps_a_cross_unit_group():
    """dupes-r1-review.md finding 4: 2 copies in unit A + 1 in unit B must report BOTH a cross-unit
    group (3 members total) AND a within-unit repeat for A's own 2 copies -- the old mutually
    exclusive partition put the whole hash into the cross-unit group and reported zero within-unit
    repeats for A."""
    funcs = [
        _func("main", "main", 0x1000, 20, "H"),
        _func("main", "main", 0x1100, 20, "H"),   # 2nd copy in the same unit (A = main)
        _func("st05", "stage", 0x2000, 20, "H"),  # 1 copy in a different unit (B = st05)
    ]
    an = dupes.analyze(funcs)
    assert set(an.exact_groups.keys()) == {"H"}
    assert len(an.exact_groups["H"]) == 3
    within = {(g.exact_hash, g.unit): g for g in an.within_unit_groups}
    assert ("H", "main") in within
    assert len(within[("H", "main")].members) == 2
    assert within[("H", "main")].overlaps_cross_unit is True
    assert ("H", "st05") not in within  # st05 has only 1 copy -- no local repeat there
    assert dupes.within_unit_bytes_saved(an.within_unit_groups) == 0  # already counted in exact_groups


def test_analyze_ignores_trivial_functions():
    trivial = [_func(f"st{i:02d}", "stage", 0x1000, 8, "TRIV") for i in range(3)]  # 8 bytes = 2 words
    an = dupes.analyze(trivial)
    assert an.exact_groups == {}
    assert an.within_unit_groups == []


def test_analyze_reports_loose_only_near_duplicates():
    """Same loose_hash (module docstring: masks every addiu/ori/mem immediate unconditionally), but
    a different exact_hash (a real, unmasked difference) -- e.g. two copies of a function differing
    only in an ordinary stack-frame-size immediate."""
    funcs = [
        _func("main", "main", 0x1000, 20, "EXACT_A", loose_hash="SAME_SHAPE"),
        _func("st07", "stage", 0x2000, 20, "EXACT_B", loose_hash="SAME_SHAPE"),
    ]
    an = dupes.analyze(funcs)
    assert an.exact_groups == {}  # different exact hashes: not a strict match
    assert len(an.near_dup_groups) == 1
    _h, members, by_exact = an.near_dup_groups[0]
    assert len(members) == 2
    assert set(by_exact.keys()) == {"EXACT_A", "EXACT_B"}


def test_pair_counts_tally_shared_cross_unit_groups():
    funcs = [
        _func("main", "main", 0x1000, 20, "H1"),
        _func("st01", "stage", 0x2000, 20, "H1"),
        _func("main", "main", 0x1100, 20, "H2"),
        _func("st01", "stage", 0x2100, 20, "H2"),
    ]
    an = dupes.analyze(funcs)
    assert an.pair_counts[("main", "st01")] == 2


# --- pointer_table_span (mirrors tools/inventory.py's own classification primitives) -------------


def test_pointer_table_span_finds_the_leading_run_and_where_it_ends():
    vram, size = 0x80100000, 0x40
    count_header = 0  # a non-pointer header word (e.g. a count) before the run starts
    table = [vram + 0x20, vram + 0x24, vram + 0x28, vram + 0x2C]  # 4 in-range pointers
    payload = code_of([count_header] + table + [NOP] * 4)
    span = dupes.pointer_table_span(payload, vram, size)
    assert span is not None
    start_word, pointers = span
    assert start_word == 1
    assert pointers == table


def test_pointer_table_span_none_when_run_too_short():
    vram, size = 0x80100000, 0x40
    short_table = [vram + 0x20, vram + 0x24]  # below inventory.MIN_POINTER_TABLE_RUN (4)
    payload = code_of([0] + short_table + [NOP] * 4)
    assert dupes.pointer_table_span(payload, vram, size) is None


def test_pointer_table_span_uses_inventorys_own_threshold():
    """Not a second, drifting copy of the rule -- exercised via inventory's own constant."""
    assert inventory.MIN_POINTER_TABLE_RUN == 4
