"""Tests for tools/gpscan.py, built entirely on synthetic hand-encoded MIPS o32 words (no game
bytes) -- same convention as tests/test_exeinfo.py."""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gpscan  # noqa: E402
import exeinfo  # noqa: E402


def _code(words):
    return b"".join(struct.pack("<I", w) for w in words)


def _words(words, base=0x80010000):
    return list(exeinfo.decode_words(_code(words), base))


# --- encoders (verified once against rabbitizer's disassembly in exploration; no game bytes) ----
def _itype(op, rs, rt, imm):
    return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _lui(rt, imm):
    return _itype(0xF, 0, rt, imm)


def _addiu(rt, rs, imm):
    return _itype(0x9, rs, rt, imm)


def _ori(rt, rs, imm):
    return _itype(0xD, rs, rt, imm)


def _lw(rt, imm, rs):
    return _itype(0x23, rs, rt, imm)


def _lh(rt, imm, rs):
    return _itype(0x21, rs, rt, imm)


def _sw(rt, imm, rs):
    return _itype(0x2B, rs, rt, imm)


def _sb(rt, imm, rs):
    return _itype(0x28, rs, rt, imm)


def _lwl(rt, imm, rs):
    return _itype(0x22, rs, rt, imm)


def _lwr(rt, imm, rs):
    return _itype(0x26, rs, rt, imm)


def _swl(rt, imm, rs):
    return _itype(0x2A, rs, rt, imm)


def _swr(rt, imm, rs):
    return _itype(0x2E, rs, rt, imm)


def _beq(rs, rt, offset_words):
    return _itype(0x4, rs, rt, offset_words)


def _jal(target_vaddr):
    return (0x3 << 26) | ((target_vaddr >> 2) & 0x3FFFFFF)


def _jr(rs):
    return (rs << 21) | 0x08


_NOP = 0
_ZERO, _AT, _V0, _V1, _A0, _A1, _T0, _T1 = 0, 1, 2, 3, 4, 5, 8, 9
_GP = 28


# --- subtract_ranges ------------------------------------------------------------------------


def test_subtract_ranges_carves_out_hole_in_middle():
    assert gpscan.subtract_ranges((0x1000, 0x2000), [(0x1400, 0x1800)]) == [(0x1000, 0x1400), (0x1800, 0x2000)]


def test_subtract_ranges_no_overlap_is_unchanged():
    assert gpscan.subtract_ranges((0x1000, 0x2000), [(0x3000, 0x4000)]) == [(0x1000, 0x2000)]


def test_subtract_ranges_hole_covers_whole_envelope():
    assert gpscan.subtract_ranges((0x1000, 0x2000), [(0x0, 0x3000)]) == []


def test_subtract_ranges_matches_main_exe_layout():
    """The real ranges this tool is built for: docs/psyq.md's confirmed envelope minus the one
    embedded-game-code carve-out, as recorded in CLAUDE.md."""
    result = gpscan.subtract_ranges(gpscan.MAIN_LIBRARY_ENVELOPE, gpscan.MAIN_GAME_RANGES)
    # The first game range ends exactly at 0x80067ff8 (config/symbols.us.main.psyq.txt's `__main`,
    # confirmed library -- docs/psyq.md), which is also the envelope's own start, so that hole no
    # longer overlaps the envelope at all; only the second carve-out (0x800680bc..0x80069038) cuts
    # into it.
    assert result == [(0x80067FF8, 0x800680BC), (0x80069038, 0x800806C8)]


# --- gp accesses -----------------------------------------------------------------------------


def test_gp_access_is_collected_with_target():
    words = _words([_lw(_V0, 0x10, _GP)])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1
    a = gp_accesses[0]
    assert a.opcode == "lw" and a.offset == 0x10 and a.target == 0x80097874
    assert a.width == 4 and not a.is_address_take
    assert abs_accesses == []


def test_gp_addiu_is_an_address_take_not_a_width():
    words = _words([_addiu(_V0, _GP, 0x20)])
    gp_accesses, _ = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1
    assert gp_accesses[0].is_address_take
    assert gp_accesses[0].width is None
    assert gp_accesses[0].target == 0x80097884


def test_gp_address_take_then_offset_access_is_tracked():
    """addiu $v0,$gp,0x20 ; sw $v1,4($v0) -- the offset access must resolve to gp+0x20+4, tagged as
    reached through the address-take (not a second independent gp access)."""
    words = _words([_addiu(_V0, _GP, 0x20), _sw(_V1, 4, _V0)])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1  # only the addiu itself is a gp access
    assert len(abs_accesses) == 1
    a = abs_accesses[0]
    assert a.target == 0x80097864 + 0x20 + 4
    assert a.extra_offset == 4 and a.via == "addr_reg(gp)" and a.width == 4


# --- lwl/lwr/swl/swr (partial-word access) span correction ---------------------------------------
#
# Little-endian `lwl`/`swl rt,off(base)` ("left") touch bytes `(E & ~3)..E` for effective address
# E = base+off (E itself is the *last* byte merged); `lwr`/`swr` ("right") touch `E..(E | 3)` (E is
# the *first* byte). Neither is a fixed 4-byte access: at an aligned E, a left access touches
# exactly 1 byte and a right access touches all 4; away from alignment the split varies. r3's fix
# (subtract 3 from a left access's offset, call it 4 bytes unconditionally) was only correct for the
# aligned matched-pair case; m2-gpscan-r4-review.md finding 1 caught that it fabricates reached bytes
# for a standalone or genuinely unaligned access. gp = 0x80097864 is itself 4-aligned throughout.


def test_gp_lwl_at_each_alignment():
    """lwl at effective address E: width is (E&3)+1, start is E&~3 -- 1 byte when E is aligned,
    growing to a full aligned word as E approaches the next alignment boundary."""
    expect = {4: (0x80097864 + 4, 1), 5: (0x80097864 + 4, 2),
              6: (0x80097864 + 4, 3), 7: (0x80097864 + 4, 4)}
    for off, (target, width) in expect.items():
        words = _words([_lwl(_V0, off, _GP)])
        gp_accesses, _ = gpscan._track(words, gp=0x80097864)
        a = gp_accesses[0]
        assert (a.target, a.width) == (target, width), f"lwl offset {off}"


def test_gp_lwr_at_each_alignment():
    """lwr at effective address E: width is 4-(E&3), start is E itself -- a full aligned word when
    E is aligned, shrinking toward 1 byte as E approaches the next alignment boundary (the review's
    own worked example: offset 5 touches 3 bytes)."""
    expect = {4: (0x80097864 + 4, 4), 5: (0x80097864 + 5, 3),
              6: (0x80097864 + 6, 2), 7: (0x80097864 + 7, 1)}
    for off, (target, width) in expect.items():
        words = _words([_lwr(_V0, off, _GP)])
        gp_accesses, _ = gpscan._track(words, gp=0x80097864)
        a = gp_accesses[0]
        assert (a.target, a.width) == (target, width), f"lwr offset {off}"


def test_gp_swl_at_each_alignment():
    """swl gets the same span derivation as lwl."""
    for off, (target, width) in {4: (0x80097864 + 4, 1), 6: (0x80097864 + 4, 3)}.items():
        words = _words([_swl(_V0, off, _GP)])
        gp_accesses, _ = gpscan._track(words, gp=0x80097864)
        a = gp_accesses[0]
        assert (a.target, a.width) == (target, width), f"swl offset {off}"


def test_gp_swr_at_each_alignment():
    """swr gets the same span derivation as lwr."""
    for off, (target, width) in {4: (0x80097864 + 4, 4), 7: (0x80097864 + 7, 1)}.items():
        words = _words([_swr(_V0, off, _GP)])
        gp_accesses, _ = gpscan._track(words, gp=0x80097864)
        a = gp_accesses[0]
        assert (a.target, a.width) == (target, width), f"swr offset {off}"


def test_gp_lwl_lwr_matched_pair_reports_one_shared_full_word_span():
    """The standard unaligned-load idiom -- lwr at the true start, lwl 3 further -- both land on the
    same aligned word: gp+4's lwr covers all 4 bytes, and gp+7's lwl (E&3==3) also covers all 4, so
    the pair is visible as two same-target, same-width accesses (still not merged into one record)."""
    words = _words([_lwr(_V0, 4, _GP), _lwl(_V0, 7, _GP)])
    gp_accesses, _ = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 2
    assert gp_accesses[0].target == gp_accesses[1].target == 0x80097868
    assert gp_accesses[0].width == gp_accesses[1].width == 4


def test_gp_lwr_lwl_genuinely_unaligned_pair_reports_distinct_spans():
    """lwr at offset 5, lwl at offset 6 is *not* the matched-pair idiom (that would be lwr off,
    lwl off+3) -- it's two genuinely different partial spans (gp+5..7, and gp+4..6), and must be
    reported as such, not silently coalesced."""
    words = _words([_lwr(_V0, 5, _GP), _lwl(_V0, 6, _GP)])
    gp_accesses, _ = gpscan._track(words, gp=0x80097864)
    right, left = gp_accesses
    assert (right.target, right.width) == (0x80097864 + 5, 3)
    assert (left.target, left.width) == (0x80097864 + 4, 3)


def test_gp_lwr_lwl_true_unaligned_pair_crosses_an_aligned_word_boundary():
    """The matched-pair idiom (lwr off, lwl off+3) for an unaligned load whose *own* start isn't
    4-aligned: lwr 2($gp)/lwl 5($gp) load the 4 bytes at gp+2..gp+5, which straddles the aligned-word
    boundary at gp+4 -- unlike the aligned-base case (offset 4/7) where both halves stay inside the
    same conceptual struct field, here the two instructions' spans belong to different aligned words
    on either side of the boundary, and must be reported as such (gp+2..gp+3, then gp+4..gp+5) rather
    than as a single in-one-word access (m2-gpscan-r6-review.md's optional suggestion)."""
    words = _words([_lwr(_V0, 2, _GP), _lwl(_V0, 5, _GP)])
    gp_accesses, _ = gpscan._track(words, gp=0x80097864)
    right, left = gp_accesses
    assert (right.target, right.width) == (0x80097864 + 2, 2)
    assert (left.target, left.width) == (0x80097864 + 4, 2)
    # the two spans are adjacent and together cover exactly the logical 4-byte unaligned load
    assert right.target + right.width == left.target
    assert (right.target, left.target + left.width) == (0x80097864 + 2, 0x80097864 + 6)


def test_absolute_lwl_via_hi_lo_is_corrected():
    """lui $at,hi ; lwl $v0,lo+7($at) -- the 2-insn %hi/%lo form must get the same span derivation
    as the gp form (E&3==3, so the full aligned word)."""
    words = _words([_lui(_AT, 0x8009), _lwl(_V0, 0x786b, _AT)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(abs_accesses) == 1
    assert abs_accesses[0].target == 0x80097868 and abs_accesses[0].width == 4


def test_absolute_swl_via_address_take_offset_is_unaligned_partial_span():
    """An address-take followed by `swl $v0,11($at)`: effective address is gp+11, E&3==3, so this
    *is* a full 4-byte span at the aligned word start (gp+8) -- unlike r3's blanket "subtract 3"
    rule, this must come from the actual alignment, not an assumption that every left access is a
    full word (finding 1's fabricated-bytes concern would show up as a *wrong* width here if the
    alignment weren't actually 3-mod-4)."""
    words = _words([_lui(_AT, 0x8009), _addiu(_AT, _AT, 0x7864), _swl(_V0, 11, _AT)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    field = next(a for a in abs_accesses if not a.is_address_take)
    assert field.extra_offset == 8 and field.target == 0x8009786c and field.width == 4


def test_absolute_swl_via_address_take_offset_at_word_start_is_one_byte():
    """Same address-take, but `swl $v0,8($at)` -- effective address gp+8 is itself aligned (E&3==0),
    so this genuinely touches only 1 byte, not 4. This is exactly finding 1's fabricated-bytes
    concern: r3's tool would have reported gp+8..gp+11 (4 bytes) here."""
    words = _words([_lui(_AT, 0x8009), _addiu(_AT, _AT, 0x7864), _swl(_V0, 8, _AT)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    field = next(a for a in abs_accesses if not a.is_address_take)
    assert field.extra_offset == 8 and field.target == 0x8009786c and field.width == 1


# --- absolute hi/lo constructions --------------------------------------------------------------


def test_two_instruction_hi_lo_access():
    """lui $at,0x8009 ; lw $v0,0x7864($at) -- the classic 2-insn %hi/%lo access, no intermediate
    address register."""
    words = _words([_lui(_AT, 0x8009), _lw(_V0, 0x7864, _AT)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(abs_accesses) == 1
    a = abs_accesses[0]
    assert a.target == 0x80097864 and a.via == "hi_lo" and not a.is_address_take and a.width == 4


def test_three_instruction_address_take_and_struct_offset():
    """lui $at,hi ; addiu $at,$at,lo ; sw $v0,4($at) -- an address-take followed by a field access
    at +4, the kind of evidence the G8 question looks for."""
    words = _words([_lui(_AT, 0x8009), _addiu(_AT, _AT, 0x7864), _sw(_V0, 4, _AT)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    # first record: the addiu itself forms the address (is_address_take)
    take = next(a for a in abs_accesses if a.is_address_take)
    assert take.target == 0x80097864
    field = next(a for a in abs_accesses if not a.is_address_take)
    assert field.target == 0x80097868 and field.extra_offset == 4 and field.via == "addr_reg(abs)"


def test_negative_lo_addiu_sign_extends():
    """A %lo() addend can be negative (e.g. hi rounded up) -- getProcessedImmediate must sign-extend
    it, or the reconstructed address would be off by 0x10000."""
    words = _words([_lui(_AT, 0x8010), _addiu(_AT, _AT, -4)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert abs_accesses[0].target == 0x80100000 - 4


def test_hi_lo_into_distinct_destination_addiu():
    """lui $at,hi ; addiu $v0,$at,lo -- the low half's destination need not equal $at (r4-review
    finding 3: real code can place the hi half in one register and add the lo half into another,
    keeping the hi register live for reuse); the address is still formed, now in $v0."""
    words = _words([_lui(_AT, 0x8009), _addiu(_V0, _AT, 0x7864)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(abs_accesses) == 1
    a = abs_accesses[0]
    assert a.target == 0x80097864 and a.is_address_take and a.via == "hi_lo"


def test_hi_lo_into_distinct_destination_ori():
    """Same, with the unsigned-OR low half (`ori`) instead of `addiu`."""
    words = _words([_lui(_AT, 0x8009), _ori(_V0, _AT, 0x7864)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(abs_accesses) == 1
    a = abs_accesses[0]
    assert a.target == 0x80097864 and a.is_address_take and a.via == "hi_lo"


def test_hi_register_survives_distinct_destination_lo_for_reuse():
    """lui $at,hi ; addiu $v0,$at,lo1 ; ori $v1,$at,lo2 -- $at's hi value must still be live for a
    second, independent construction after the first low-half went to a different register. Under
    the old `rt == rs`-required rule this whole sequence produced zero records."""
    words = _words([_lui(_AT, 0x8009), _addiu(_V0, _AT, 0x7864), _ori(_V1, _AT, 0x7900)])
    _, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(abs_accesses) == 2
    assert abs_accesses[0].target == 0x80097864
    assert abs_accesses[1].target == (0x80090000 | 0x7900)


# --- block-boundary reset ----------------------------------------------------------------------


def test_branch_delay_slot_is_still_tracked_but_state_resets_after():
    """addiu $at,$gp,0x20 (delay slot of a branch) is still tracked; a later access through $at
    *after* the branch target must NOT be attributed to it -- it's a different basic block."""
    words = _words([
        _beq(_ZERO, _ZERO, 1),      # branch (taken or not, we don't model control flow)
        _addiu(_AT, _GP, 0x20),     # delay slot -- still tracked
        _NOP,
        _sw(_V0, 0, _AT),          # new block: $at's value must be considered unknown here
    ])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1  # the delay-slot addiu
    assert abs_accesses == []    # the sw after the reset must not resolve through stale state


def test_jal_clobbers_tracked_state_like_any_other_call():
    words = _words([
        _addiu(_AT, _GP, 0x20),
        _jal(0x80020000),
        _NOP,                       # delay slot
        _sw(_V0, 0, _AT),          # after the call -- must not resolve
    ])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1
    assert abs_accesses == []


def test_unmodeled_write_clobbers_tracked_register():
    """$at is address-taken, then overwritten by an unrelated ori before use -- the later access
    through $at must not resolve to the stale address-take."""
    words = _words([
        _addiu(_AT, _GP, 0x20),
        _ori(_AT, _T0, 0xFF),   # clobber: $at now holds something unrelated to gp
        _sw(_V0, 0, _AT),
    ])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1
    assert abs_accesses == []


def test_forward_branch_join_does_not_inherit_skipped_construction():
    """A forward branch's target is reached by a path that never executes the address-take between
    the branch and its target; a load there must not resolve through that skipped construction --
    this is the incoming-edge half of finding 2 (outgoing/delay-slot resets alone don't catch it,
    since the fall-through path's own delay-slot reset happens one instruction earlier, at the
    addiu, not at the join point four words down)."""
    words = _words([
        _beq(_ZERO, _ZERO, 3),      # targets the lw four words down
        _NOP,                        # delay slot
        _addiu(_AT, _GP, 0x20),     # fall-through only -- a taken branch never reaches this
        _NOP,
        _lw(_V0, 0, _AT),           # join point: $at's value here is unknown on the taken path
    ])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1  # just the addiu's own address-take
    assert abs_accesses == []    # the lw must not resolve through it


def test_range_gap_between_concatenated_ranges_resets_state():
    """`words` may be the concatenation of disjoint address ranges (as scan_main_exe does for
    MAIN_GAME_RANGES's two carve-outs); state must not survive the seam even though the loop walks
    what looks like one continuous (vaddr, instr) sequence."""
    range_a = _words([_addiu(_AT, _GP, 0x20)], base=0x80010000)
    range_b = _words([_lw(_V0, 0, _AT)], base=0x80020000)  # a different, non-adjacent range
    gp_accesses, abs_accesses = gpscan._track(range_a + range_b, gp=0x80097864)
    assert len(gp_accesses) == 1
    assert abs_accesses == []


def test_direct_target_landing_in_a_delay_slot_still_lets_the_slot_reset_fire():
    """A direct target can coincide with *another* branch/call's delay slot (m2-gpscan-r6-review.md
    finding 1): a call's slot forms gp+0x20 in $at, and a later branch's target happens to be that
    same slot instruction. Clearing register state on the incoming edge must not also cancel the
    call's own pending outgoing delay countdown -- otherwise the post-call clobber-everything reset
    never fires, and a store two instructions later wrongly resolves through the slot's stale value."""
    words = _words([
        _jal(0x80099999),           # call, target outside the scanned range
        _addiu(_AT, _GP, 0x20),     # its delay slot -- also a later branch's target
        _sw(_V0, 0, _AT),           # after the call returns: $at must be unknown here
        _beq(_ZERO, _ZERO, -3),     # targets the addiu above (the call's delay slot)
        _NOP,                        # this branch's own delay slot
    ])
    gp_accesses, abs_accesses = gpscan._track(words, gp=0x80097864)
    assert len(gp_accesses) == 1  # just the addiu's own gp address-take
    assert abs_accesses == []    # the sw must not survive past the call's delay slot


def test_track_accepts_a_generator_not_just_a_list():
    """`_track` iterates `words` twice internally (once for `_direct_targets`'s prepass, once for
    its own scan) -- a generator or plain iterator must not be silently exhausted after the first
    pass, leaving the second with nothing (m2-gpscan-r6-review.md finding 2)."""
    words_list = _words([_lw(_V0, 0x10, _GP)])
    gp_accesses, _ = gpscan._track(iter(words_list), gp=0x80097864)
    assert len(gp_accesses) == 1
    assert gp_accesses[0].target == 0x80097874


# --- scan_words / window filtering --------------------------------------------------------------


def test_scan_words_drops_absolute_access_outside_window():
    words = _words([_lui(_AT, 0x8010), _lw(_V0, 0x0, _AT)])  # targets 0x80100000, well outside
    result = gpscan.scan_words(words, gp=0x80097864, window=(0x80097864, 0x80098158))
    assert result.abs_accesses == []


def test_scan_words_keeps_gp_access_regardless_of_window():
    """gp accesses are never filtered by window -- an offset past the estimated window is itself
    evidence the window should be wider (see find_window), so it must not be silently dropped."""
    words = _words([_lw(_V0, 0x2000, _GP)])
    result = gpscan.scan_words(words, gp=0x80097864, window=(0x80097864, 0x80097900))
    assert len(result.gp_accesses) == 1


def test_scan_words_generator_input_matches_list_input():
    """`scan_words` -> `_track` must give the same result whether `words` is a list (what
    scan_main_exe passes today) or a one-shot iterator (m2-gpscan-r6-review.md finding 2 --
    `exeinfo.decode_words(...)` piped straight in, or a plain `iter(words)`, used to silently
    produce zero accesses)."""
    words_list = _words([_lw(_V0, 0x10, _GP)])
    window = (0x80097864, 0x80098000)
    from_list = gpscan.scan_words(words_list, gp=0x80097864, window=window)
    from_gen = gpscan.scan_words(iter(words_list), gp=0x80097864, window=window)
    assert len(from_list.gp_accesses) == len(from_gen.gp_accesses) == 1
    assert from_list.gp_accesses[0].target == from_gen.gp_accesses[0].target == 0x80097874


# --- find_window -----------------------------------------------------------------------------


def test_find_window_extends_to_highest_offset_plus_width():
    gp = 0x80097864
    accesses = [gpscan.GpAccess(0x80011000, "lw", 0x10, gp + 0x10, 4, False),
                gpscan.GpAccess(0x80011004, "lh", 0x100, gp + 0x100, 2, False)]
    lo, hi, capped = gpscan.find_window(gp, accesses)
    assert lo == gp
    assert hi == gp + 0x100 + 2
    assert not capped


def test_find_window_address_take_assumes_at_least_word_width():
    gp = 0x80097864
    accesses = [gpscan.GpAccess(0x80011000, "addiu", 0x50, gp + 0x50, None, True)]
    lo, hi, capped = gpscan.find_window(gp, accesses)
    assert hi == gp + 0x50 + 4


def test_find_window_caps_at_bss_clear_end():
    gp = 0x80097864
    accesses = [gpscan.GpAccess(0x80011000, "lw", 0x10000, gp + 0x10000, 4, False)]
    lo, hi, capped = gpscan.find_window(gp, accesses, bss_clear_end=gp + 0x100)
    assert hi == gp + 0x100
    assert capped


def test_find_window_empty_accesses_is_zero_width():
    lo, hi, capped = gpscan.find_window(0x80097864, [])
    assert lo == hi == 0x80097864
    assert not capped


# --- data pointer scan -------------------------------------------------------------------------


def test_scan_data_pointers_finds_raw_word_in_window():
    target = 0x80097900
    words_with_raw = [(0x80011000, exeinfo.rabbitizer.Instruction(target, vram=0x80011000), target)]
    result = gpscan.scan_data_pointers(words_with_raw, window=(0x80097864, 0x80098158))
    assert len(result) == 1
    assert result[0].target == target


def test_scan_data_pointers_ignores_word_outside_window():
    target = 0x80200000
    words_with_raw = [(0x80011000, exeinfo.rabbitizer.Instruction(target, vram=0x80011000), target)]
    result = gpscan.scan_data_pointers(words_with_raw, window=(0x80097864, 0x80098158))
    assert result == []


# --- approx function starts ---------------------------------------------------------------------


def test_approx_function_starts_splits_after_jr_ra_delay_slot():
    words = _words([_jr(31), _NOP, _addiu(_V0, _ZERO, 1), _NOP])
    starts = gpscan.approx_function_starts(words)
    assert starts[0] == 0x80010000
    assert 0x80010008 in starts  # first instr after jr+delay slot


def test_nearest_function_start_picks_last_start_at_or_before():
    starts = [0x80010000, 0x80010020, 0x80010040]
    assert gpscan.nearest_function_start(0x80010030, starts) == 0x80010020
    assert gpscan.nearest_function_start(0x80010000, starts) == 0x80010000
    assert gpscan.nearest_function_start(0x8000FFFF, starts) is None


# --- per_address_summary aggregation -------------------------------------------------------------


def test_per_address_summary_merges_gp_and_absolute_reach_for_same_target():
    gp = 0x80097864
    game = gpscan.ScanResult(
        gp_accesses=[gpscan.GpAccess(0x80011000, "lw", 0x10, gp + 0x10, 4, False)],
        abs_accesses=[gpscan.AbsAccess(0x80012000, "sw", 0x80012000, 0x80012004, gp + 0x10, 4, False)],
        data_pointers=[],
    )
    library = gpscan.ScanResult([], [], [])
    scan = gpscan.MainExeScan(gp, (gp, gp + 0x20), False, game, library, [], [], [0x80010000])
    summary = gpscan.per_address_summary(scan)
    info = summary[gp + 0x10]
    assert "game:gp" in info["reach"]
    assert "game:absolute" in info["reach"]
    assert info["count"] == 2
