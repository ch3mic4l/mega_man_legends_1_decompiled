"""Tests for tools/bootflow.py, built entirely on synthetic fixtures -- no game bytes, no real EXE
or overlay data (docs/legal.md). MIPS words are hand-encoded, not extracted from any game file (see
tests/test_dupes.py/test_psyq.py for the same convention). Covers only bootflow's own new
pattern-finding logic (xref finding through an intervening `addu`, pointer-table reading, the crt0
call chain, and the heap/stack-top resolvers) -- `psyq_detect.find_calls` itself already has
thorough dedicated tests in tests/test_psyq.py and is not re-tested here."""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import bootflow  # noqa: E402
import exeinfo  # noqa: E402

# --- synthetic MIPS encoding (not extracted from any game file, mirrors tests/test_dupes.py) ----

J_OP, JAL_OP, BNE_OP, ADDIU_OP, ORI_OP, LUI_OP, LW_OP, SW_OP = 0x02, 0x03, 0x05, 0x09, 0x0D, 0x0F, 0x23, 0x2B
ZERO, V0, V1, A0, A1, T0, T1, T2, S0, SP, RA, AT = 0, 2, 3, 4, 5, 8, 9, 10, 16, 29, 31, 1
ADDU_FUNCT, OR_FUNCT, JR_FUNCT, JALR_FUNCT, AND_FUNCT = 0x21, 0x25, 0x08, 0x09, 0x24


def encode_i(opcode: int, rs: int, rt: int, imm: int) -> int:
    return (opcode << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def encode_j(opcode: int, target: int) -> int:
    return (opcode << 26) | ((target >> 2) & 0x03FFFFFF)


def encode_r(rs: int, rt: int, rd: int, funct: int, sa: int = 0) -> int:
    return (rs << 21) | (rt << 16) | (rd << 11) | (sa << 6) | funct


NOP = 0x00000000
T_ADDR = 0x80010000
T_SIZE = 0x2000  # generous room for both code and a couple of "data" words


def hi_of(addr: int) -> int:
    """The `lui` immediate `encode_lui_lo` actually encodes for `addr` -- rabbitizer sign-extends a
    load/addiu's 16-bit immediate, so a `lo` half at or above 0x8000 needs its `hi` half bumped by
    one to round-trip back to `addr`; callers that hand `find_absolute_refs` a `hi` to search for
    must use this, not a raw `addr >> 16`, or the two won't agree when `lo` needed the bump."""
    hi = (addr >> 16) & 0xFFFF
    lo = addr & 0xFFFF
    if lo >= 0x8000:
        hi = (hi + 1) & 0xFFFF
    return hi


def encode_lui_lo(reg: int, addr: int, lo_op: int = ADDIU_OP) -> tuple:
    """`lui $reg,hi(addr)` then `addiu|lw $reg,...,lo(addr)` -- returns (lui_word, lo_word)."""
    hi = hi_of(addr)
    lo = addr & 0xFFFF
    if lo_op == LW_OP:
        return encode_i(LUI_OP, ZERO, reg, hi), encode_i(LW_OP, reg, reg, lo)
    return encode_i(LUI_OP, ZERO, reg, hi), encode_i(ADDIU_OP, reg, reg, lo)


def make_header(pc0: int = T_ADDR, t_size: int = T_SIZE) -> exeinfo.PsxExeHeader:
    return exeinfo.PsxExeHeader(
        pc0=pc0, gp0=0, t_addr=T_ADDR, t_size=t_size, d_addr=0, d_size=0, b_addr=0, b_size=0,
        s_addr=0, s_size=0, saved_sp=0, saved_fp=0, saved_gp=0, saved_ra=0, saved_base=0, region="",
    )


def make_image(words: dict, t_size: int = T_SIZE) -> bytes:
    """A full synthetic EXE-image byte blob: `exeinfo.HEADER_SIZE` zero bytes, then `t_size` bytes of
    code/data, with `words` (vaddr -> 32-bit value) poked into it at their offsets from `T_ADDR`."""
    buf = bytearray(exeinfo.HEADER_SIZE + t_size)
    for vaddr, value in words.items():
        off = exeinfo.HEADER_SIZE + (vaddr - T_ADDR)
        struct.pack_into("<I", buf, off, value & 0xFFFFFFFF)
    return bytes(buf)


# --- read_word / read_pointer_table ---------------------------------------------------------------


def test_read_word_reads_a_word_inside_the_loaded_image():
    header = make_header()
    data = make_image({T_ADDR + 8: 0xDEADBEEF})
    assert bootflow.read_word(header, data, T_ADDR + 8) == 0xDEADBEEF


def test_read_word_is_none_outside_the_loaded_image():
    header = make_header()
    data = make_image({})
    assert bootflow.read_word(header, data, T_ADDR - 4) is None
    assert bootflow.read_word(header, data, T_ADDR + T_SIZE + 4) is None


def test_read_pointer_table_reads_n_consecutive_words_in_order():
    header = make_header()
    table_addr = T_ADDR + 0x100
    values = [0x1111, 0x2222, 0x3333]
    data = make_image({table_addr + i * 4: v for i, v in enumerate(values)})
    assert bootflow.read_pointer_table(header, data, table_addr, 3) == values


def test_read_pointer_table_stops_at_the_image_boundary():
    header = make_header()
    data = make_image({})
    # asking for entries past the end of the image must not raise -- just return what's readable
    got = bootflow.read_pointer_table(header, data, T_ADDR + T_SIZE - 4, 3)
    assert len(got) == 1


# --- find_absolute_refs --------------------------------------------------------------------------


def test_find_absolute_refs_matches_the_self_referencing_lui_lw_idiom():
    """`lui $v1,hi(X) / lw $v1,lo(X)($v1)` -- the crt0 heap-reserve idiom: the lui's own destination
    register is reused as the lw's base, and the lw's own immediate completes the address."""
    target = 0x80046B04
    lui, lw = encode_lui_lo(V1, target, lo_op=LW_OP)
    words = list(exeinfo.decode_words(struct.pack("<2I", lui, lw), T_ADDR))
    hits = bootflow.find_absolute_refs(words, hi_of(target), window=1)
    assert len(hits) == 1
    assert hits[0].resolved_addr == target
    assert hits[0].op == "lw"
    assert hits[0].site_vaddr == T_ADDR  # reports the lui's own site, not the completing lw's


def test_find_absolute_refs_follows_through_an_intervening_addu():
    """`lui $at,hi(X) / addu $at,$at,$v0 / lw $v0,lo(X)($at)` -- the file-table access idiom, where a
    runtime index is added in before the final load; `window` must be wide enough to look past the
    addu to reach the lw two instructions later."""
    target = 0x80082CD0
    lui, lw = encode_lui_lo(AT, target, lo_op=LW_OP)
    addu = encode_r(AT, V0, AT, ADDU_FUNCT)  # addu $at, $at, $v0 (rd=rs=$at, self-add)
    words = list(exeinfo.decode_words(struct.pack("<3I", lui, addu, lw), T_ADDR))
    hits = bootflow.find_absolute_refs(words, hi_of(target), window=5)
    assert len(hits) == 1
    assert hits[0].resolved_addr == target
    assert hits[0].site_vaddr == T_ADDR


def test_find_absolute_refs_requires_the_window_to_reach_past_the_addu():
    """Same fixture as above, but `window=1` only looks at the very next instruction (the `addu`
    itself, which is neither a load/store nor addiu/ori) -- no hit."""
    target = 0x80082CD0
    lui, lw = encode_lui_lo(AT, target, lo_op=LW_OP)
    addu = encode_r(AT, V0, AT, ADDU_FUNCT)
    words = list(exeinfo.decode_words(struct.pack("<3I", lui, addu, lw), T_ADDR))
    assert bootflow.find_absolute_refs(words, hi_of(target), window=1) == []


def test_find_absolute_refs_folds_a_plain_addiu_constant():
    """`lui $t0,hi(X) / addiu $t0,$t0,lo(X)` -- a plain constant fold, no load/store involved."""
    target = 0x80059B24
    lui, addiu = encode_lui_lo(T0, target, lo_op=ADDIU_OP)
    words = list(exeinfo.decode_words(struct.pack("<2I", lui, addiu), T_ADDR))
    hits = bootflow.find_absolute_refs(words, hi_of(target), window=1)
    assert len(hits) == 1
    assert hits[0].resolved_addr == target
    assert hits[0].op == "addiu"


def test_find_absolute_refs_ignores_a_lui_with_a_different_hi():
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    lw = encode_i(LW_OP, T0, T0, 0x1234)
    words = list(exeinfo.decode_words(struct.pack("<2I", lui, lw), T_ADDR))
    assert bootflow.find_absolute_refs(words, 0x9999, window=1) == []


def test_find_absolute_refs_ignores_a_load_off_an_unrelated_register():
    """The lui targets $t0, but the following load's base is $t1 -- not a %lo consumer of it."""
    lui = encode_i(LUI_OP, ZERO, T0, 0x8010)
    lw = encode_i(LW_OP, V0, T0, 0x1234)  # base = $v0, not $t0
    words = list(exeinfo.decode_words(struct.pack("<2I", lui, lw), T_ADDR))
    assert bootflow.find_absolute_refs(words, 0x8010, window=1) == []


# --- find_crt0_chain -------------------------------------------------------------------------------


def test_find_crt0_chain_picks_the_first_two_jals_as_init_heap_then_main():
    init_heap_target = 0x8007FE70
    main_target = 0x80011C90
    words = [
        encode_j(JAL_OP, init_heap_target), NOP,
        encode_j(JAL_OP, main_target), NOP,
    ]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{len(words)}I", *words)
    chain = bootflow.find_crt0_chain(header, code)
    assert chain is not None
    assert chain.entry == T_ADDR
    assert chain.init_heap_target == init_heap_target
    assert chain.main_target == main_target


def test_find_crt0_chain_is_none_with_fewer_than_two_calls():
    words = [encode_j(JAL_OP, 0x80011C90), NOP]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{len(words)}I", *words)
    assert bootflow.find_crt0_chain(header, code) is None


# --- find_heap_params -------------------------------------------------------------------------------


def test_find_heap_params_reads_base_from_bss_clear_and_reserve_from_the_lui_lw_idiom():
    reserve_addr = T_ADDR + 0x0800
    reserve_value = 0x8000
    lui, lw = encode_lui_lo(V1, reserve_addr, lo_op=LW_OP)
    words = [lui, lw]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{len(words)}I", *words) + b"\0" * (T_SIZE - 4 * len(words))
    data = bytearray(exeinfo.HEADER_SIZE + T_SIZE)
    data[exeinfo.HEADER_SIZE:] = code
    struct.pack_into("<I", data, exeinfo.HEADER_SIZE + (reserve_addr - T_ADDR), reserve_value)
    bss = exeinfo.BssClear(start=0, end=0x8005DA40, start_vaddr=0, end_vaddr=0, store_vaddr=0)

    hp = bootflow.find_heap_params(header, bytes(data), code, bss)
    assert hp is not None
    assert hp.base == bss.end + 4
    assert hp.reserve_addr == reserve_addr
    assert hp.reserve_value == reserve_value


def test_find_heap_params_rejects_a_resolved_value_too_large_to_be_a_reserve():
    """The val < 0x100000 heuristic (a heap reserve, not another absolute address) must reject a
    lui/lw hit whose loaded word looks like a pointer, not a size."""
    addr = T_ADDR + 0x0800
    lui, lw = encode_lui_lo(V1, addr, lo_op=LW_OP)
    words = [lui, lw]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{len(words)}I", *words) + b"\0" * (T_SIZE - 4 * len(words))
    data = bytearray(exeinfo.HEADER_SIZE + T_SIZE)
    data[exeinfo.HEADER_SIZE:] = code
    struct.pack_into("<I", data, exeinfo.HEADER_SIZE + (addr - T_ADDR), 0x80100000)  # a pointer-sized value
    bss = exeinfo.BssClear(start=0, end=0x8005DA40, start_vaddr=0, end_vaddr=0, store_vaddr=0)

    assert bootflow.find_heap_params(header, bytes(data), code, bss) is None


# --- find_stack_top ---------------------------------------------------------------------------------


def test_find_stack_top_resolves_a_constant_folded_directly_into_the_lw_offset():
    """`lui $a0,hi(TABLE) / addiu $a0,$a0,lo(TABLE) / lw $v0,0($a0) / lui $t0,0x8000 / or $sp,$v0,$t0`
    -- no runtime index; the table's own base word (offset 0) is the stack-top entry."""
    table_addr = T_ADDR + 0x0900
    entry_value = 0x00200000
    lui_tab, addiu_tab = encode_lui_lo(A0, table_addr, lo_op=ADDIU_OP)
    lw = encode_i(LW_OP, A0, V0, 0)
    lui_hi = encode_i(LUI_OP, ZERO, T0, 0x8000)
    or_sp = encode_r(V0, T0, SP, OR_FUNCT)
    words = [lui_tab, addiu_tab, lw, lui_hi, or_sp]
    header = make_header(pc0=T_ADDR)
    code = bytearray(T_SIZE)
    struct.pack_into(f"<{len(words)}I", code, 0, *words)
    data = bytearray(exeinfo.HEADER_SIZE + T_SIZE)
    data[exeinfo.HEADER_SIZE:] = code
    struct.pack_into("<I", data, exeinfo.HEADER_SIZE + (table_addr - T_ADDR), entry_value)

    sp = bootflow.find_stack_top(header, bytes(data), bytes(code))
    assert sp == (entry_value | 0x80000000)


def test_find_stack_top_resolves_a_runtime_index_added_in_via_addu():
    """The real crt0 shape: the index (here 4, i.e. the table's 2nd word) is loaded as a plain
    constant, added onto the table base with `addu`, and *that* register is the `lw`'s base -- the
    `lw`'s own offset is 0."""
    table_addr = T_ADDR + 0x0900
    index = 4
    entry_value = 0x00200000
    lui_tab, addiu_tab = encode_lui_lo(A0, table_addr, lo_op=ADDIU_OP)
    set_index = encode_i(ADDIU_OP, ZERO, V0, index)  # addiu $v0, $zero, 4
    addu_idx = encode_r(A0, V0, A0, ADDU_FUNCT)       # addu $a0, $a0, $v0
    lw = encode_i(LW_OP, A0, V0, 0)                    # lw $v0, 0($a0)  -- overwrites $v0
    lui_hi = encode_i(LUI_OP, ZERO, T0, 0x8000)
    or_sp = encode_r(V0, T0, SP, OR_FUNCT)
    words = [lui_tab, addiu_tab, set_index, addu_idx, lw, lui_hi, or_sp]
    header = make_header(pc0=T_ADDR)
    code = bytearray(T_SIZE)
    struct.pack_into(f"<{len(words)}I", code, 0, *words)
    data = bytearray(exeinfo.HEADER_SIZE + T_SIZE)
    data[exeinfo.HEADER_SIZE:] = code
    struct.pack_into("<I", data, exeinfo.HEADER_SIZE + (table_addr + index - T_ADDR), entry_value)

    sp = bootflow.find_stack_top(header, bytes(data), bytes(code))
    assert sp == (entry_value | 0x80000000)


def test_find_stack_top_is_none_without_an_or_into_sp():
    header = make_header(pc0=T_ADDR)
    code = struct.pack("<2I", NOP, NOP)
    assert bootflow.find_stack_top(header, b"\0" * exeinfo.HEADER_SIZE + code, code) is None


# --- resolve_arg_value (LOGO teardown argument resolution) ---------------------------------------


def test_resolve_arg_value_resolves_a_plain_constant_before_the_call():
    """`addiu $a0,$zero,0x1A` then `jal` -- the plain small-constant idiom."""
    words_list = [encode_i(ADDIU_OP, ZERO, A0, 0x1A), encode_j(JAL_OP, 0x80020000), NOP]
    code = struct.pack("<3I", *words_list)
    header = make_header(pc0=T_ADDR)
    call_addr = T_ADDR + 4
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 12, call_addr, A0) == 0x1A


def test_resolve_arg_value_resolves_the_call_s_own_delay_slot():
    """`jal f` / `addu $a0,$zero,$zero` -- the argument is set in the delay slot, *after* the call
    in address order, not before it; resolve_arg_value must check the call's own delay slot first,
    since it always runs regardless of which path reached the call."""
    words_list = [encode_j(JAL_OP, 0x80020000), encode_r(ZERO, ZERO, A0, ADDU_FUNCT)]
    code = struct.pack("<2I", *words_list)
    header = make_header(pc0=T_ADDR)
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 8, T_ADDR, A0) == 0


def test_resolve_arg_value_resolves_the_lui_addiu_address_fold():
    target = 0x80059B24
    lui, addiu = encode_lui_lo(A0, target, lo_op=ADDIU_OP)
    words_list = [lui, addiu, encode_j(JAL_OP, 0x80020000), NOP]
    code = struct.pack("<4I", *words_list)
    header = make_header(pc0=T_ADDR)
    call_addr = T_ADDR + 8
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 16, call_addr, A0) == target


def test_resolve_arg_value_stops_at_an_unrelated_definition():
    """`lw $a0,0x10($v0)` -- a real definition of $a0, but not one of the recognized constant
    idioms -- must return None rather than guess past it."""
    words_list = [encode_i(LW_OP, V0, A0, 0x10), encode_j(JAL_OP, 0x80020000), NOP]
    code = struct.pack("<3I", *words_list)
    header = make_header(pc0=T_ADDR)
    call_addr = T_ADDR + 4
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 12, call_addr, A0) is None


def test_resolve_arg_value_invalidates_a_across_an_intervening_call():
    """`addiu $a0,$zero,0x1A` then an unrelated `jal helper` *before* the call under test: a callee
    is free to clobber any caller-saved register, so this must resolve to unknown (None) even though
    no local instruction ever re-writes $a0."""
    words_list = [
        encode_i(ADDIU_OP, ZERO, A0, 0x1A),  # a0 = 0x1A
        encode_j(JAL_OP, 0x80030000), NOP,    # unrelated call -- may clobber a0-a3
        encode_j(JAL_OP, 0x80020000), NOP,    # the call under test
    ]
    code = struct.pack("<5I", *words_list)
    header = make_header(pc0=T_ADDR)
    call_addr = T_ADDR + 12
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 20, call_addr, A0) is None


def test_resolve_arg_value_returns_unknown_when_paths_disagree_at_a_join():
    """One predecessor of the call defines $a0 to a constant; a different predecessor reaches the
    same call without ever defining it (skips the definition on its own path) -- the join must not
    guess, since the value doesn't actually hold on every path reaching the call."""
    idx0, idx1, idx2, idx3, idx4, idx5 = (T_ADDR + i * 4 for i in range(6))
    bne_imm = (idx4 - (idx0 + 4)) // 4
    words_list = [
        encode_i(BNE_OP, V0, ZERO, bne_imm),   # bne $v0,$zero,idx4 -- taken path skips the addiu
        NOP,
        encode_i(ADDIU_OP, ZERO, A0, 0x1A),     # only reached on the not-taken path
        encode_j(J_OP, idx4),
        encode_j(JAL_OP, 0x80020000),            # the call under test -- reached both ways
        NOP,
    ]
    code = struct.pack("<6I", *words_list)
    header = make_header(pc0=T_ADDR)
    assert bootflow.resolve_arg_value(header, code, T_ADDR, idx4 + 8, idx4, A0) is None


def test_resolve_arg_value_returns_unknown_for_an_unresolved_delay_slot_write():
    """`addiu $a0,$zero,7` then `jal f` / `lw $a0,0($t0)` in the call's own delay slot: a runtime
    memory load, not a recognized idiom. Counterexample #1: the own-delay-slot handling must return
    unknown here, not fall through to the pre-call value (7) below it."""
    words_list = [
        encode_i(ADDIU_OP, ZERO, A0, 7),   # a0 = 7, before the call
        encode_j(JAL_OP, 0x80020000),       # the call under test
        encode_i(LW_OP, T0, A0, 0),          # delay slot: a0 = *(t0) -- unresolved runtime load
    ]
    code = struct.pack("<3I", *words_list)
    header = make_header(pc0=T_ADDR)
    call_addr = T_ADDR + 4
    assert bootflow.resolve_arg_value(header, code, T_ADDR, T_ADDR + 12, call_addr, A0) is None


def test_fold_absolute_address_requires_the_lui_to_be_a_cfg_predecessor():
    """`addiu $a0,$zero,7`, then a plain `j` skips over a `lui $a0,hi(0x80091234)` that sits
    physically right before an `addiu $a0,$a0,0x1234`. Counterexample #2: folding by mere physical
    adjacency would wrongly report `0x80091234`; the `lui` is dead code here (nothing ever
    branches to it, and the `j` does not fall through to it), so the fold must require it to be a
    genuine CFG predecessor and refuse to fire."""
    idx0, idx1, idx2, idx3, idx4, idx5 = (T_ADDR + i * 4 for i in range(6))
    lui, _addiu = encode_lui_lo(A0, 0x80091234, lo_op=ADDIU_OP)
    words_list = [
        encode_i(ADDIU_OP, ZERO, A0, 7),      # a0 = 7 (idx0)
        encode_j(J_OP, idx3),                  # jump straight to idx3, skipping idx2 (idx1)
        lui,                                    # dead code: no edge ever reaches this (idx2)
        encode_i(ADDIU_OP, A0, A0, 0x1234),    # addiu $a0,$a0,0x1234 -- only reached via idx1 (idx3)
        encode_j(JAL_OP, 0x80020000),           # the call under test (idx4)
        NOP,                                     # delay slot (idx5)
    ]
    code = struct.pack("<6I", *words_list)
    header = make_header(pc0=T_ADDR)
    result = bootflow.resolve_arg_value(header, code, T_ADDR, idx5 + 4, idx4, A0)
    assert result != 0x80091234
    assert result is None


def test_find_reaching_def_invalidates_a_definition_across_an_intervening_call():
    """`addiu $a0,$zero,0x1A`, then an unrelated `jal helper`, then a later read site -- counterexample
    #3: unlike `resolve_arg_value`'s own call-invalidation, `_find_reaching_def` must also treat a
    callee as free to clobber $a0 the instant its own delay slot finishes, so the earlier
    definition must not "reach" the read site past that call."""
    words_list = [
        encode_i(ADDIU_OP, ZERO, A0, 0x1A),  # a0 = 0x1A (idx0)
        encode_j(JAL_OP, 0x80030000), NOP,    # unrelated call -- may clobber a0 (idx1, delay slot idx2)
        NOP,                                    # the read site under test (idx3)
    ]
    code = struct.pack("<4I", *words_list)
    header = make_header(pc0=T_ADDR)
    before_addr = T_ADDR + 12
    assert bootflow._find_reaching_def(header, code, T_ADDR, before_addr, A0) is None


# --- find_table_dispatch_calls (follow resolved table dispatches) --------------------------------


def test_find_table_dispatch_calls_matches_the_base_in_place_idiom():
    """`lui $at,hi(table) / addu $at,$at,$v0 / lw $t1,lo(table)($at) / jalr $t1` -- the completing
    `lw`'s own immediate already encodes the table base, the runtime index having been folded into
    `$at` beforehand without changing its name (matches the real request dispatcher's own shape)."""
    table_addr = T_ADDR + 0x500
    entry0, entry1 = T_ADDR + 0x10, T_ADDR + 0x20  # must "look like code": inside [t_addr, pc0)
    lui = encode_i(LUI_OP, ZERO, AT, hi_of(table_addr))
    addu = encode_r(AT, V0, AT, ADDU_FUNCT)  # addu $at,$at,$v0 -- register name unchanged
    lw_t1 = encode_i(LW_OP, AT, T1, table_addr & 0xFFFF)
    jalr = encode_r(T1, 0, RA, JALR_FUNCT)
    words_list = [lui, addu, lw_t1, jalr, NOP]
    code = bytearray(T_SIZE)
    struct.pack_into(f"<{len(words_list)}I", code, 0, *words_list)
    struct.pack_into("<2I", code, table_addr - T_ADDR, entry0, entry1)
    header = make_header(pc0=T_ADDR + T_SIZE)
    data = b"\0" * exeinfo.HEADER_SIZE + bytes(code)

    results = bootflow.find_table_dispatch_calls(header, data, bytes(code), T_ADDR)
    match = [r for r in results if r.table_addr == table_addr]
    assert len(match) == 1
    assert match[0].entries == [entry0, entry1]


def test_find_table_dispatch_calls_matches_the_base_pre_folded_idiom():
    """`lui $s0,hi(table) / addiu $s0,$s0,lo(table)` (an exact, self-referencing fold, zero runtime
    offset) followed -- separately, later -- by `addu $v1,$v0,$s0 / lw $t1,0($v1) / jalr $t1`, where
    the runtime index and the pre-folded base are summed into a *fresh* register (matches the real
    thread-entry dispatch table's own shape)."""
    table_addr = T_ADDR + 0x600
    entry0 = T_ADDR + 0x30
    lui, addiu = encode_lui_lo(S0, table_addr, lo_op=ADDIU_OP)
    addu_combine = encode_r(V0, S0, V1, ADDU_FUNCT)  # addu $v1,$v0,$s0
    lw_t1 = encode_i(LW_OP, V1, T1, 0)                # lw $t1,0($v1)
    jalr = encode_r(T1, 0, RA, JALR_FUNCT)
    words_list = [lui, addiu, addu_combine, lw_t1, jalr, NOP]
    code = bytearray(T_SIZE)
    struct.pack_into(f"<{len(words_list)}I", code, 0, *words_list)
    struct.pack_into("<I", code, table_addr - T_ADDR, entry0)
    header = make_header(pc0=T_ADDR + T_SIZE)
    data = b"\0" * exeinfo.HEADER_SIZE + bytes(code)

    results = bootflow.find_table_dispatch_calls(header, data, bytes(code), T_ADDR)
    match = [r for r in results if r.table_addr == table_addr]
    assert len(match) == 1
    assert match[0].entries == [entry0]


# --- find_enclosing_function_start -----------------------------------------------------------------


def test_find_enclosing_function_start_finds_the_instruction_after_a_preceding_return():
    words_list = [
        encode_r(RA, 0, 0, JR_FUNCT), NOP,  # a previous function's return
        NOP, NOP, NOP,                       # this function's body
    ]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{len(words_list)}I", *words_list)
    addr = T_ADDR + 4 * 4
    assert bootflow.find_enclosing_function_start(header, code, addr) == T_ADDR + 8


# --- calls_reaching (execution order, not address order) -------------------------------------------


def test_calls_reaching_splits_calls_by_branch_reachability():
    """Mirrors LOGO's real teardown shape: a branch either goes straight to the call that reaches
    `target_addr` (the "on path" case) or falls through to an unrelated call and then jumps *past*
    `target_addr` entirely (the "off path" case, which never reconverges within this function)."""
    n = 7
    addrs = [T_ADDR + i * 4 for i in range(n)]
    idx0, idx1, idx2, idx3, idx4, idx5, idx6 = addrs
    off_path_target = T_ADDR + 0x1000
    on_path_target = T_ADDR + 0x2000
    bne_imm = (idx5 - (idx0 + 4)) // 4
    words_list = [
        encode_i(BNE_OP, V0, ZERO, bne_imm),   # bne $v0,$zero,LABEL_A (branch: on-path)
        NOP,
        encode_j(JAL_OP, off_path_target),     # (fallthrough) jal off_path_target
        NOP,
        encode_j(J_OP, idx6),                  # j END -- skips past target_addr, never reconverges
        encode_j(JAL_OP, on_path_target),      # LABEL_A: jal on_path_target  <- target_addr
        encode_r(RA, 0, 0, JR_FUNCT),           # END: jr $ra
    ]
    header = make_header(pc0=T_ADDR)
    code = struct.pack(f"<{n}I", *words_list)
    on_path, off_path = bootflow.calls_reaching(header, code, func_start=idx0, target_addr=idx5)
    assert [c.caller for c in on_path] == [idx5]
    assert [c.caller for c in off_path] == [idx2]


# --- follow_tail_chain (the type-0 archive handler) -------------------------------------------------


def test_follow_tail_chain_follows_consecutive_plain_j_hops():
    hop1 = T_ADDR + 0x40
    hop2 = T_ADDR + 0x80
    code = bytearray(T_SIZE)
    struct.pack_into("<2I", code, 0, encode_j(J_OP, hop1), NOP)
    struct.pack_into("<2I", code, hop1 - T_ADDR, encode_j(J_OP, hop2), NOP)
    struct.pack_into("<2I", code, hop2 - T_ADDR, encode_r(RA, 0, 0, JR_FUNCT), NOP)
    header = make_header(pc0=T_ADDR)
    chain = bootflow.follow_tail_chain(header, bytes(code), T_ADDR)
    assert chain == [T_ADDR, hop1, hop2]


def test_follow_tail_chain_stops_when_no_further_j_is_found():
    header = make_header(pc0=T_ADDR)
    code = struct.pack("<2I", encode_r(RA, 0, 0, JR_FUNCT), NOP) + b"\0" * (T_SIZE - 8)
    chain = bootflow.follow_tail_chain(header, code, T_ADDR)
    assert chain == [T_ADDR]


# --- read_file_table / join_disc_xml ----------------------------------------------------------------


def test_read_file_table_reads_entries_in_order():
    table_addr = bootflow.FILE_TABLE_ADDR
    header = exeinfo.PsxExeHeader(
        pc0=table_addr, gp0=0, t_addr=table_addr, t_size=64, d_addr=0, d_size=0, b_addr=0, b_size=0,
        s_addr=0, s_size=0, saved_sp=0, saved_fp=0, saved_gp=0, saved_ra=0, saved_base=0, region="",
    )
    entries = [(100, 2048, 0), (200, 4096, 0x41424344)]
    data = bytearray(exeinfo.HEADER_SIZE + 64)
    for i, (lba, size, first4) in enumerate(entries):
        struct.pack_into("<III", data, exeinfo.HEADER_SIZE + i * 12, lba, size, first4)
    got = bootflow.read_file_table(header, bytes(data), count=2)
    assert [(e.lba, e.size, e.first4) for e in got] == entries


def test_join_disc_xml_matches_by_lba_and_reports_unmatched():
    entries = [bootflow.FileTableEntry(0, 100, 10, 0), bootflow.FileTableEntry(1, 200, 20, 0)]
    join = bootflow.join_disc_xml(entries, {100: "FOO.BIN"})
    assert join.total == 2
    assert join.matched == 1
    assert join.unmatched == [(1, 200, 20)]


# --- classify_cd_int_to_pos_calls (classify by dataflow, not mask presence) ------------------------

CD_TARGET = 0x80099990  # a fictional call target -- only used to identify the jal under test
                          # (word-aligned: `j`/`jal`'s 26-bit field only encodes bits [27:2])


def test_classify_cd_int_to_pos_calls_ignores_an_unrelated_earlier_mask():
    """An `and` earlier in the function that has nothing to do with $a0's own reaching definition
    must not make this call look offset-adjusted -- $a0's real definition here is a plain, unrelated
    constant. This is the old heuristic's exact failure mode: "any mask anywhere earlier"."""
    words_list = [
        encode_r(T0, T1, T2, AND_FUNCT),          # and $t2,$t0,$t1 -- unrelated to $a0
        encode_i(ADDIU_OP, ZERO, A0, 0x99),        # a0 = a plain, unrelated constant
        encode_j(JAL_OP, CD_TARGET), NOP,
    ]
    code = struct.pack("<4I", *words_list)
    header = make_header(pc0=T_ADDR)
    calls = bootflow.classify_cd_int_to_pos_calls(header, code, CD_TARGET, [(T_ADDR, T_ADDR + 16)])
    assert len(calls) == 1
    assert calls[0].classification == "unresolved"


def test_classify_cd_int_to_pos_calls_marks_a_request_field_read_as_unresolved():
    """`$a0` loaded from a field of a runtime-loaded request pointer -- neither the table's own lba
    load nor an addu-combined masked offset -- must be `unresolved`, not silently promoted to a known
    shape (mirrors the real, verified 0x8001C8CC call)."""
    req_ptr_addr = T_ADDR + 0x900  # a fictional persistent pointer, not REQUEST_PTR_ADDR
    lui, lw_ptr = encode_lui_lo(V0, req_ptr_addr, lo_op=LW_OP)  # v0 = *req_ptr_addr
    lw_field = encode_i(LW_OP, V0, A0, 8)                        # a0 = request[+8]
    words_list = [lui, lw_ptr, lw_field, encode_j(JAL_OP, CD_TARGET), NOP]
    code = struct.pack("<5I", *words_list)
    header = make_header(pc0=T_ADDR)
    calls = bootflow.classify_cd_int_to_pos_calls(header, code, CD_TARGET, [(T_ADDR, T_ADDR + 20)])
    assert len(calls) == 1
    assert calls[0].classification == "unresolved"


def test_classify_cd_int_to_pos_calls_requires_the_base_s_own_provenance():
    """A load whose own immediate happens to match `FILE_TABLE_ADDR`'s low half, off an unrelated
    base that was never built from `FILE_TABLE_ADDR`'s `hi` half. Counterexample #4: checking the
    completing load's immediate alone (`_resolves_table_lba_load`) is not enough -- the
    base register's own reaching definition must actually trace back to a `lui hi(FILE_TABLE_ADDR)`,
    which this one does not (its base is a plain, unrelated constant)."""
    low = bootflow.FILE_TABLE_ADDR & 0xFFFF
    words_list = [
        encode_i(ADDIU_OP, ZERO, T0, 0x1234),  # t0 = an unrelated constant, not FILE_TABLE_ADDR's hi
        encode_i(LW_OP, T0, A0, low),           # a0 = *(t0 + low) -- same low offset, unrelated base
        encode_j(JAL_OP, CD_TARGET), NOP,
    ]
    code = struct.pack("<4I", *words_list)
    header = make_header(pc0=T_ADDR)
    calls = bootflow.classify_cd_int_to_pos_calls(header, code, CD_TARGET, [(T_ADDR, T_ADDR + 16)])
    assert len(calls) == 1
    assert calls[0].classification == "unresolved"


# --- to_jsonable (drop first4 from the exported facts/JSON) ----------------------------------------


def test_to_jsonable_excludes_first4_from_file_table_entries():
    entry = bootflow.FileTableEntry(0, 100, 10, 0x41424344)
    facts = _empty_facts(file_table_entries=[entry])
    d = bootflow.to_jsonable(facts)
    assert d["file_table_entries"] == [{"index": 0, "lba": 100, "size": 10}]


# --- generated-fact-block mechanism -----------------------------------------------------------------


def test_extract_blocks_finds_named_blocks_and_ignores_prose():
    text = (
        "# Title\nSome prose.\n\n"
        "<!-- bootflow:begin foo -->\nfoo = 1\n<!-- bootflow:end foo -->\n\n"
        "More prose.\n\n"
        "<!-- bootflow:begin bar -->\nbar = 2\nbar2 = 3\n<!-- bootflow:end bar -->\n"
    )
    assert bootflow.extract_blocks(text) == {"foo": "foo = 1", "bar": "bar = 2\nbar2 = 3"}


def test_apply_blocks_replaces_only_named_blocks_leaving_prose_untouched():
    text = ("Prose before.\n"
            "<!-- bootflow:begin foo -->\nfoo = 1\n<!-- bootflow:end foo -->\n"
            "Prose after.\n")
    new_text = bootflow.apply_blocks(text, {"foo": "foo = 2"})
    assert "foo = 2" in new_text and "foo = 1" not in new_text
    assert "Prose before." in new_text and "Prose after." in new_text


def test_apply_blocks_leaves_an_unrendered_block_s_body_untouched():
    text = "<!-- bootflow:begin foo -->\nfoo = 1\n<!-- bootflow:end foo -->\n"
    new_text = bootflow.apply_blocks(text, {"bar": "bar = 9"})  # "foo" not in the rendered dict
    assert "foo = 1" in new_text


def _empty_facts(**overrides) -> "bootflow.Facts":
    """A `Facts` instance with every field fictional/empty -- no real game bytes or addresses --
    exercised only against `FACT_RENDERERS` and `run_doc_check`'s own diff logic."""
    base = dict(
        logo_main=None, logo_init_heap_target=None, logo_heap=None, logo_sp=None,
        logo_load_exec_call=None, logo_load_exec_target=None, rockneo_main=None,
        rockneo_init_heap_target=None, rockneo_heap=None, rockneo_sp=None,
        rockneo_cd_init_helper=None, rockneo_cd_init_target=None, file_table_ref_sites=[],
        archive_dispatch_table=[], flush_cache_in_loader=[], flush_cache_dev_link=[],
        flush_cache_library_internal=[], overlay_entry={}, logo_teardown=None,
        main_reachability=None, cd_int_to_pos_calls=[], type0_handler_chain=[],
        support_table=None, overlay_entry_search=None, chunk_tail_ring=None,
        request_dispatch_trace=None, file_table_entries=[], disc_xml_join=None,
        znull_reconciliation=None,
    )
    base.update(overrides)
    return bootflow.Facts(**base)


def test_run_doc_check_passes_when_every_block_matches():
    facts = _empty_facts()
    rendered = {name: r(facts) for name, r in bootflow.FACT_RENDERERS.items()}
    doc_text = "".join(
        f"<!-- bootflow:begin {name} -->\n{body}\n<!-- bootflow:end {name} -->\n\n"
        for name, body in rendered.items())
    results = bootflow.run_doc_check(facts, doc_text)
    assert results and all(ok for _name, ok, _rendered, _current in results)


def test_run_doc_check_detects_a_drifted_block_and_a_missing_block():
    """The synthetic doc-drift test: a fake doc where one block's committed text disagrees with a
    fresh render, and another block is missing entirely -- both must be reported as failures, and
    every untouched block must still pass."""
    facts = _empty_facts(logo_main=0x12345678)
    rendered = {name: r(facts) for name, r in bootflow.FACT_RENDERERS.items()}
    doc_blocks = dict(rendered)
    doc_blocks["crt0"] = rendered["crt0"].replace(bootflow._h(0x12345678), "0xdeadbeef")
    assert doc_blocks["crt0"] != rendered["crt0"]  # sanity: the replace actually changed something
    del doc_blocks["heap_stack"]
    doc_text = "# Fake doc\n" + "".join(
        f"<!-- bootflow:begin {name} -->\n{body}\n<!-- bootflow:end {name} -->\n\n"
        for name, body in doc_blocks.items())

    results = {name: (ok, current) for name, ok, _rendered, current in bootflow.run_doc_check(facts, doc_text)}
    assert results["crt0"][0] is False
    assert results["heap_stack"] == (False, None)
    for name, (ok, _current) in results.items():
        if name not in ("crt0", "heap_stack"):
            assert ok is True, f"{name} unexpectedly failed"


def _code_buf(words: dict, t_size: int) -> bytes:
    """A raw `.text`-only buffer (no `exeinfo.HEADER_SIZE` prefix) with `words` (vaddr -> 32-bit
    value) poked in at their offset from `T_ADDR` -- the shape `find_openth_registration` and
    `_decode_enqueue_helper`'s own `code` parameter expects (mirrors the third argument in
    `test_find_table_dispatch_calls_*` above, not `make_image`'s full-image-with-header shape)."""
    buf = bytearray(t_size)
    for vaddr, value in words.items():
        struct.pack_into("<I", buf, vaddr - T_ADDR, value & 0xFFFFFFFF)
    return bytes(buf)


# --- find_openth_registration ------------------------------------------------------------------------
#
# The module's own hardcoded sites (OPENTH_ARG_FORMATION_SITE .. OPENTH_CALL_TO_OPENTH) are real
# ROCK_NEO addresses, not synthetic ones -- these fixtures build a large enough fictional image at
# those exact addresses so the anchored decoder has something to read there, including a fictional
# a1-to-a2 redirect as a negative test.

_OPENTH_ENTRY = 0x80011400   # fictional thread-entry constant, unrelated to any real function
_OPENTH_TARGET = 0x80020000  # fictional OpenTh, passed in as this test's own main_syms mapping


def _openth_words(*, redirect_to_a2: bool = False) -> dict:
    lui_w, addiu_w = encode_lui_lo(A1, _OPENTH_ENTRY)
    if redirect_to_a2:
        addiu_w ^= (A1 ^ (A1 + 1)) << 16  # flips just the rt field: a1(5) -> a2(6)
    return {
        bootflow.OPENTH_ARG_FORMATION_SITE: lui_w,
        bootflow.OPENTH_ARG_FORMATION_SITE + 4: addiu_w,
        bootflow.OPENTH_CALL_SITE: encode_j(JAL_OP, bootflow.OPENTH_WRAPPER_ADDR),
        bootflow.OPENTH_PRESERVE_SITE: encode_r(A1, ZERO, bootflow.REG_S2, ADDU_FUNCT),  # addu $s2,$a1,$zero
        bootflow.OPENTH_CALL_TO_OPENTH: encode_j(JAL_OP, _OPENTH_TARGET),
        bootflow.OPENTH_CALL_TO_OPENTH + 4: encode_r(bootflow.REG_S2, ZERO, A0, ADDU_FUNCT),  # addu $a0,$s2,$zero
    }


def _openth_header_and_image(words: dict):
    t_size = bootflow.OPENTH_CALL_TO_OPENTH + 8 - T_ADDR
    header = make_header(t_size=t_size)
    return header, _code_buf(words, t_size)


def test_find_openth_registration_confirms_a_baseline_chain():
    header, data = _openth_header_and_image(_openth_words())
    reg = bootflow.find_openth_registration(header, data, {"OpenTh": _OPENTH_TARGET})
    assert reg.registered_entry == _OPENTH_ENTRY
    assert reg.formation_dest_is_a1 is True
    assert reg.call_target_is_wrapper is True
    assert reg.preserves_across_call is True
    assert reg.forwards_into_a0 is True
    assert reg.matches_openth_symbol is True


def test_find_openth_registration_flags_an_a1_to_a2_redirect():
    """Fictional negative test: redirecting the arg-formation destination from a1 to a2 must be
    caught, since the two instructions agreeing with *each other* is not enough -- the actual
    destination register must be the one the callee preserves. `formation_dest_is_a1` must be
    false."""
    header, data = _openth_header_and_image(_openth_words(redirect_to_a2=True))
    reg = bootflow.find_openth_registration(header, data, {"OpenTh": _OPENTH_TARGET})
    assert reg.formation_dest_is_a1 is False


def test_find_openth_registration_flags_a_call_site_not_reaching_the_wrapper():
    """The graph-edge gate also requires call_site to really reach the validated wrapper, not just
    some other resolved jal."""
    words = _openth_words()
    words[bootflow.OPENTH_CALL_SITE] = encode_j(JAL_OP, bootflow.OPENTH_WRAPPER_ADDR + 0x100)
    header, data = _openth_header_and_image(words)
    reg = bootflow.find_openth_registration(header, data, {"OpenTh": _OPENTH_TARGET})
    assert reg.call_target_is_wrapper is False


# --- _decode_enqueue_helper --------------------------------------------------------------------------


def _enqueue_helper_words(helper_addr: int, *, nop_selector_store: bool = False) -> dict:
    """A fully synthetic enqueue-helper body chaining through every step `_decode_enqueue_helper`
    requires: tail load, selector formed and stored to the node's own +0, one argument store, a
    self-advance, and the tail store-back through the same advanced node register."""
    lui_w, lw_w = encode_lui_lo(T0, bootflow.QUEUE_TAIL_ADDR, lo_op=LW_OP)
    addiu_sel = encode_i(ADDIU_OP, ZERO, T1, 6)
    sw_sel = NOP if nop_selector_store else encode_i(SW_OP, T0, T1, 0)
    sw_arg = encode_i(SW_OP, T0, T2, 4)
    advance = encode_i(ADDIU_OP, T0, T0, 16)
    tail_hi = hi_of(bootflow.QUEUE_TAIL_ADDR)
    lui_tail = encode_i(LUI_OP, ZERO, AT, tail_hi)
    sw_tail = encode_i(SW_OP, AT, T0, bootflow.QUEUE_TAIL_ADDR & 0xFFFF)
    return {
        helper_addr + 0: lui_w,
        helper_addr + 4: lw_w,
        helper_addr + 8: addiu_sel,
        helper_addr + 12: sw_sel,
        helper_addr + 16: sw_arg,
        helper_addr + 20: advance,
        helper_addr + 24: lui_tail,
        helper_addr + 28: sw_tail,
    }


def test_decode_enqueue_helper_confirms_a_baseline_helper():
    header = make_header()
    helper_addr = T_ADDR + 0x100
    data = _code_buf(_enqueue_helper_words(helper_addr), T_SIZE)
    eh = bootflow._decode_enqueue_helper(header, data, helper_addr)
    assert eh.selector == 6
    assert eh.arg_store_count == 1
    assert eh.node_size == 16
    assert eh.tail_store_site == helper_addr + 28


def test_decode_enqueue_helper_selector_store_replaced_by_nop_is_not_confirmed():
    """Fictional negative test: the selector's immediate must not be reported unless that value is
    actually stored to the node -- replacing the store with a no-op must report unresolved (selector
    is None, and downstream fields stay unresolved too)."""
    header = make_header()
    helper_addr = T_ADDR + 0x100
    data = _code_buf(_enqueue_helper_words(helper_addr, nop_selector_store=True), T_SIZE)
    eh = bootflow._decode_enqueue_helper(header, data, helper_addr)
    assert eh.selector is None
    assert eh.arg_store_count == 0
    assert eh.tail_store_site is None
    assert eh.node_size is None


# --- find_nested_enqueue_call ------------------------------------------------------------------------
#
# NESTED_ENQUEUE_CALL_SITE/NESTED_ENQUEUE_HELPER_ADDR/NESTED_ENQUEUE_INNER_CALL_SITE are real
# ROCK_NEO addresses (module constants), so these fixtures build a large enough fictional buffer to
# span both hardcoded sites, exactly like the openth fixtures above.

_NESTED_INNER_TARGET = 0x80080000  # fictional selector-6 enqueue helper, unrelated to any real one
_NESTED_FILE_INDEX = 30


def _nested_enqueue_words(*, delay_dest: int = A0) -> dict:
    return {
        bootflow.NESTED_ENQUEUE_CALL_SITE: encode_j(JAL_OP, bootflow.NESTED_ENQUEUE_HELPER_ADDR),
        bootflow.NESTED_ENQUEUE_INNER_CALL_SITE: encode_j(JAL_OP, _NESTED_INNER_TARGET),
        bootflow.NESTED_ENQUEUE_INNER_CALL_SITE + 4: encode_i(ADDIU_OP, ZERO, delay_dest, _NESTED_FILE_INDEX),
    }


def _nested_enqueue_header_and_image(words: dict):
    t_size = bootflow.NESTED_ENQUEUE_INNER_CALL_SITE + 8 - T_ADDR
    header = make_header(t_size=t_size)
    return header, _code_buf(words, t_size)


def test_find_nested_enqueue_call_confirms_a_baseline_chain():
    header, data = _nested_enqueue_header_and_image(_nested_enqueue_words())
    nested = bootflow.find_nested_enqueue_call(header, data)
    assert nested.call_target == bootflow.NESTED_ENQUEUE_HELPER_ADDR
    assert nested.inner_call_target == _NESTED_INNER_TARGET
    assert nested.file_index == _NESTED_FILE_INDEX


def test_find_nested_enqueue_call_requires_the_delay_slot_destination_to_be_a0():
    """Fictional negative test: an `addiu $reg,$zero,N` in the inner call's delay slot must not be
    reported as `file_index` unless `reg` is actually `$a0` -- the enqueue helper's own file-index
    argument register. Redirecting the destination to some other register must report unresolved."""
    header, data = _nested_enqueue_header_and_image(_nested_enqueue_words(delay_dest=T0))
    nested = bootflow.find_nested_enqueue_call(header, data)
    assert nested.file_index is None
