"""tools/gen_ovl_yaml.py: layout analysis on synthetic payloads, and the committed overlay configs.

The 44 config/splat.us.ovl.<id>.yaml files are committed (they are edited by hand once a unit is
split further, which is done by deleting the GENERATED marker). The tests keep the ones that still
carry the marker equal to the generator's output, and check every file, marked or not, against
config/overlays.us.yaml.
"""
import struct
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_ovl_yaml as gen  # noqa: E402

UNITS = gen.load_units()
JR_RA, NOP = gen.JR_RA, 0
PROLOGUE = 0x27BDFFE8


def payload(words):
    return struct.pack(f"<{len(words)}I", *words)


def unit(kind, size, uid="st01"):
    return {"id": uid, "kind": kind, "vram": "0x80100000", "size": size, "sha1": "0" * 40}


def test_analyze_stage_uses_the_entry_and_ends_after_the_last_return_delay_slot():
    words = [0x13, 0x80100010, 0, 0, PROLOGUE, 0, JR_RA, NOP, 0x11111111, 0x22222222, 0, 0]
    assert gen.analyze(unit("stage", 48), payload(words), entry_offset=0x10) == (0x10, 0x20)


def test_analyze_stage_with_code_before_the_entry_starts_at_the_listed_offset():
    start = gen.CODE_BEFORE_ENTRY["st1b"]
    words = [0x13] + [0] * (start // 4 - 1) + [JR_RA, NOP, PROLOGUE, 0, JR_RA, NOP, 0x11111111, 0]
    p = payload(words)
    # the resident table's entry (the third function) is ignored for this unit; any other id still starts at the entry
    assert gen.analyze(unit("stage", len(p), uid="st1b"), p, entry_offset=start + 8) == (start, start + 24)
    assert gen.analyze(unit("stage", len(p), uid="st01"), p, entry_offset=start + 8) == (start + 8, start + 24)


def test_code_before_entry_lists_st0c_and_st1b():
    assert gen.CODE_BEFORE_ENTRY == {"st1b": 0x21C, "st0c": 0x12C}


def test_analyze_shl_code_starts_after_the_id_word():
    words = [5, PROLOGUE, JR_RA, NOP, 0, 0, 0, 0]
    assert gen.analyze(unit("shl", 32, "shl_02"), payload(words)) == (4, 16)


def test_analyze_support_starts_at_0x130():
    words = [0] * 0x4C + [PROLOGUE, JR_RA, NOP] + [0] * 5
    assert gen.analyze(unit("support", len(words) * 4, "support"), payload(words)) == (0x130, 0x130 + 12)


def test_analyze_rejects_a_prologue_after_the_code_end():
    words = [5, PROLOGUE, JR_RA, NOP, PROLOGUE, 0, 0, 0]
    with pytest.raises(ValueError, match="prologue"):
        gen.analyze(unit("shl", 32, "shl_02"), payload(words))


@pytest.mark.parametrize("words, entry, msg", [
    ([5, PROLOGUE, 0, 0], None, "bad code start"),          # stage without an entry
    ([5, PROLOGUE, 0, 0], 2, "bad code start"),              # unaligned
    ([5, PROLOGUE, 0, 0], 16, "bad code start"),             # past the end
    ([0x13, PROLOGUE, 0, 0], 4, "no `jr"),
    ([0x13, PROLOGUE, 0, JR_RA], 4, "delay slot"),
])
def test_analyze_rejects_doubtful_layouts(words, entry, msg):
    with pytest.raises(ValueError, match=msg):
        gen.analyze(unit("stage", len(words) * 4), payload(words), entry_offset=entry)


def test_analyze_rejects_a_size_that_disagrees_with_the_inventory():
    with pytest.raises(ValueError, match="inventory says"):
        gen.analyze(unit("shl", 64, "shl_02"), payload([5, PROLOGUE, JR_RA, NOP]))


def test_stage_entries_read_the_resident_table():
    exe = bytearray(0x800 + 0x90000)
    slot = gen.STAGE_ENTRY_TABLE - gen.MAIN_LOAD_ADDR + gen.MAIN_HEADER
    struct.pack_into("<I", exe, slot + 4 * 0x18, 0x80100004)
    struct.pack_into("<I", exe, slot + 4 * 0x00, 0x80100324)
    got = gen.stage_entries(bytes(exe), [unit("stage", 16, "st18"), unit("stage", 16, "st00"),
                                         unit("shl", 16, "shl_02")])
    assert got == {"st18": 4, "st00": 0x324}


def test_render_is_valid_splat_yaml_covering_the_whole_payload():
    u = {"id": "st01", "kind": "stage", "vram": "0x80100000", "size": 0x2000, "sha1": "ab" * 20}
    text = gen.render(u, "us", 0x30, 0xB68)
    assert text.startswith(gen.MARKER)
    cfg = yaml.safe_load(text)
    assert cfg["sha1"] == "ab" * 20
    opts = cfg["options"]
    assert opts["target_path"] == "extract/us/ovl/st01.bin" and opts["subalign"] == 4
    assert opts["symbol_addrs_path"][-1] == "config/symbols.us.ovl.st01.txt"
    assert opts["global_vram_start"] == 0x80010000
    segs = [s for s in cfg["segments"] if isinstance(s, dict)]
    assert [s["subsegments"][0][:2] for s in segs] == [[0, "data"], [0x30, "c"], [0xB68, "data"]]
    assert [s["vram"] for s in segs] == [0x80100000, 0x80100030, 0x80100B68]
    assert all(s["align"] == 4 for s in segs)
    assert cfg["segments"][-1] == [0x2000]


def test_committed_configs_agree_with_the_inventory():
    assert len(UNITS) == 44
    for u in UNITS:
        cfg = yaml.safe_load(gen.splat_yaml_path("us", u["id"]).read_text())
        assert cfg["sha1"] == u["sha1"], u["id"]
        assert cfg["options"]["target_path"] == f"extract/us/ovl/{u['id']}.bin"
        assert gen.symbols_path("us", u["id"]).exists(), u["id"]
        segs = [s for s in cfg["segments"] if isinstance(s, dict)]
        assert cfg["segments"][-1] == [u["size"]], u["id"]
        # contiguous: each top-level segment starts where the previous one's data ends
        starts = [s["start"] for s in segs]
        assert starts == sorted(starts) and starts[0] == 0, u["id"]
        assert [s["vram"] - starts[i] for i, s in enumerate(segs)] == [int(u["vram"], 16)] * len(segs), u["id"]
        text, data = segs[-2], segs[-1]
        assert [s["name"] for s in segs[-2:]] == [f"{u['id']}_text", f"{u['id']}_data"], u["id"]
        assert [s["subsegments"][0][1] for s in (data, *segs[:-2])] == ["data"] * (len(segs) - 1), u["id"]
        assert len(segs) == 3 or (len(segs) == 2 and text["start"] == 0), u["id"]       # no head when a table starts the payload
        subs = text["subsegments"]
        if cfg["options"]["migrate_rodata_to_functions"]:
            # one `.rodata` + `c` pair per translation unit: all the rodata first, then all the code, in the same order
            ro, code = [x for x in subs if x[1] == ".rodata"], [x for x in subs if x[1] == "c"]
            assert subs == ro + code and [x[2] for x in ro] == [x[2] for x in code] and len(ro) >= 1, u["id"]
            assert [x[0] for x in ro] == sorted(x[0] for x in ro) and ro[0][0] == text["start"], u["id"]
            assert all(x[0] % 4 == 0 for x in subs), u["id"]
        else:
            assert [x[1] for x in subs] == ["c"] and segs[0]["subsegments"][0][1] == "data", u["id"]
        assert 4 <= subs[-1][0] < data["start"] < u["size"] and subs[0][0] < data["start"], u["id"]


def test_committed_entry_conventions():
    def code_start(uid):
        cfg = yaml.safe_load(gen.splat_yaml_path("us", uid).read_text())
        return min(sub[0] for s in cfg["segments"] if isinstance(s, dict) for sub in s["subsegments"] if sub[1] == "c")
    for u in UNITS:
        if u["kind"] == "shl":
            assert code_start(u["id"]) == 4, u["id"]             # u32 id, then code
    assert code_start("st18") == 4                               # no head table: id word, then code
    assert code_start("support") == 0x130
    assert all(code_start(u["id"]) >= 4 for u in UNITS)


def test_marked_configs_equal_the_generators_output():
    main_exe = ROOT / "extract" / "us" / "disc" / "ROCK_NEO.EXE"
    have = main_exe.exists() and all((ROOT / "extract/us/ovl" / f"{u['id']}.bin").exists() for u in UNITS)
    if not have:
        pytest.skip("needs the extracted disc and payloads (make extract; make)")
    entries = gen.stage_entries(main_exe.read_bytes(), UNITS)
    table = gen.load_segment_names([u["id"] for u in UNITS])       # the descriptive names (config/ovl_segment_names.yaml)
    for u in UNITS:
        path = gen.splat_yaml_path("us", u["id"])
        if not gen.is_generated(path):
            continue
        start, end = gen.analyze(u, (ROOT / "extract/us/ovl" / f"{u['id']}.bin").read_bytes(), entries.get(u["id"]))
        plan = gen.plan_rodata(u, (ROOT / "extract/us/ovl" / f"{u['id']}.bin").read_bytes(), start, end)[0]
        names = gen.segment_names(table, u["id"], gen.generated_names(plan))
        assert path.read_text() == gen.render(u, "us", start, end, plan, names), f"{path.name} is stale: rerun tools/gen_ovl_yaml.py"


def test_a_stale_segment_name_row_makes_the_check_exit_2(tmp_path, monkeypatch, capsys):
    if not (ROOT / "extract" / "us" / "ovl" / "st00.bin").exists():
        pytest.skip("needs the extracted payloads")
    bad = tmp_path / "names.yaml"
    bad.write_text(gen.SEGMENT_NAMES.read_text().replace("text_801010C4:", "text_801010C8:"))
    monkeypatch.setattr(gen, "SEGMENT_NAMES", bad)
    assert gen.main(["--check", "--unit", "st00"]) == 2
    err = capsys.readouterr().err
    assert "stale row(s)" in err and "text_801010C8" in err


def test_generator_check_flag_passes_on_the_committed_files():
    if not (ROOT / "extract" / "us" / "ovl" / "st00.bin").exists():
        pytest.skip("needs the extracted payloads")
    assert gen.main(["--check"]) == 0


# ---- jump tables: a synthetic stage payload (invented words, no game bytes) -----------------------------------------------
VRAM = 0x80100000
ADDU_V0_V0_V1, LW_V0, JR_V0, JALR_V0 = 0x00431021, 0x8C420000, 0x00400008, 0x0040F809
PRO = 0x27BDFFE8


def lui(reg, hi):
    return 0x3C000000 | reg << 16 | hi


def addiu(reg, lo):
    return 0x24000000 | reg << 21 | reg << 16 | (lo & 0xFFFF)


def switch_function(table):
    """A function with a `switch`: its table address is formed with lui + addiu, the index added, then lw and jr (10 words)."""
    return [PRO, lui(2, table >> 16), addiu(2, table), ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]


def test_function_starts_follows_returns_and_branches_beyond_them():
    # f0: a branch past its first `jr $ra` (the block after it is still f0), then f1
    f0 = [PRO, 0x10000003, NOP, JR_RA, NOP, NOP, JR_RA, NOP]
    f1 = [PRO, JR_RA, NOP]
    words = f0 + f1
    assert gen.function_starts(words, VRAM, 0, len(words) * 4) == [0, 8 * 4]


def test_jump_table_refs_need_a_jr_that_is_not_ra_and_an_address_in_the_head():
    table = VRAM + 4
    f = switch_function(table)
    words = [0x13, VRAM + 12 + 32, VRAM + 12 + 32] + f                          # entries: the `jr $ra` of f
    assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {4: [3 + 6]}
    not_a_switch = list(words)
    not_a_switch[3 + 6] = NOP                                    # no `jr v0`: a table of data or function pointers
    assert gen.jump_table_refs(not_a_switch, VRAM, 12, len(words) * 4) == {}
    elsewhere = list(words)
    elsewhere[3 + 2] = addiu(2, VRAM + 0x100)                    # an address past the head
    assert gen.jump_table_refs(elsewhere, VRAM, 12, len(words) * 4) == {}
    no_index = list(words)
    no_index[3 + 3] = NOP                                        # nothing added to the address: a load of one word, not a table
    assert gen.jump_table_refs(no_index, VRAM, 12, len(words) * 4) == {}


def hoisted(table, gap):
    """A function whose table address is formed first and used `gap` instructions later, after a loop (cc1 hoists it)."""
    loop = [0x24630001, 0x1460FFFE, NOP] + [NOP] * gap          # addiu v1,v1,1; bnez v1,-2; nop; padding
    return [PRO, lui(2, table >> 16), addiu(2, table)] + loop + [ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]


def test_jump_table_refs_find_a_table_whose_base_is_hoisted_far_before_its_jr():
    # the old rule looked for the `jr` within 14 words of the base and missed a table dispatched 19 instructions later
    table = VRAM + 4
    for gap in (0, 11, 40):
        f = hoisted(table, gap)
        words = [0x13, VRAM + 12 + 4 * (len(f) - 2), VRAM + 12 + 4 * (len(f) - 2)] + f
        assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {4: [3 + 3 + 3 + gap + 3]}, gap


def test_jump_table_refs_tell_a_function_pointer_table_from_a_switch_table():
    # f0 reads a table of two function starts with `jalr` and also holds a real `switch` (so it has a `jr`); f1, f2 are the callees
    f1, f2 = [PRO, JR_RA, NOP], [PRO, JR_RA, NOP]
    head = 8                                                    # words: id, 2-word switch table, 2-word pointer table, 3 spare
    f0_at = VRAM + head * 4
    sw, fp = VRAM + 4, VRAM + 16
    f0 = [PRO, lui(2, sw >> 16), addiu(2, sw), ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP,
          lui(2, fp >> 16), addiu(2, fp), ADDU_V0_V0_V1, LW_V0, NOP, JALR_V0, NOP, JR_RA, NOP]
    f1_at = f0_at + 4 * len(f0)
    words = [0x13, f0_at + 4 * 15, f0_at + 4 * 15, 0, f1_at, f1_at + 12, 0, 0] + f0 + f1 + f2
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == {4: [head + 6]}


def test_a_callback_table_that_starts_with_its_callers_own_address_is_not_a_switch_table():
    # the review's case: the callback table holds the caller's own address, then another function's; only `jalr` reads it. The
    # real switch next to it (same function) must be the only table, and the unit must still migrate.
    f1 = [PRO, JR_RA, NOP]
    head = 8
    f0_at = VRAM + head * 4
    sw, fp = VRAM + 4, VRAM + 16
    f0 = [PRO, lui(2, sw >> 16), addiu(2, sw), ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP,
          lui(2, fp >> 16), addiu(2, fp), ADDU_V0_V0_V1, LW_V0, NOP, JALR_V0, NOP, JR_RA, NOP]
    f1_at = f0_at + 4 * len(f0)
    words = [0x13, f0_at + 4 * 15, f0_at + 4 * 15, 0, f0_at, f1_at, 0, 0] + f0 + f1
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == {4: [head + 6]}
    p = payload(words)
    plan, why = gen.plan_rodata(unit("stage", len(p)), p, head * 4, len(p))
    assert why == "ok" and plan["rodata"] == 4 and [f[0] for f in plan["files"]] == ["text"]


def test_a_base_formed_before_a_branch_and_clobbered_in_one_arm_still_reaches_the_jr():
    # beq a0,zero over an arm that overwrites v0: the other path keeps the base, so the join dispatches through the table
    table = VRAM + 4
    f = [PRO, lui(2, table >> 16), addiu(2, table), 0x10800002, NOP, addiu(2, 0), ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]
    words = [0x13, VRAM + 12 + 4 * 11, VRAM + 12 + 4 * 11] + f
    assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {4: [3 + 9]}


def test_a_call_clobbers_the_caller_saved_registers_but_not_the_saved_ones():
    table = VRAM + 4
    jal = 0x0C000000 | ((VRAM + 12 + 4 * 14) >> 2 & 0x3FFFFFF)

    def body(reg):
        # the base lives in `reg` across a call, then the switch reads it
        return [PRO, lui(reg, table >> 16), addiu(reg, table), jal, NOP,
                0x00000021 | reg << 21 | 3 << 16 | 2 << 11,      # addu v0,reg,v1
                LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]
    callee = [PRO, JR_RA, NOP]
    for reg, found in ((3, False), (16, True)):
        f = body(reg)
        words = [0x13, VRAM + 12 + 4 * 10, VRAM + 12 + 4 * 10] + f + callee
        got = gen.jump_table_refs(words, VRAM, 12, len(words) * 4)
        assert (got == {4: [3 + 8]}) is found and (got == {}) is not found, reg


def addu_v0(reg):
    """addu v0,reg,v1: the index in v1 added to the table address in reg."""
    return 0x00000021 | reg << 21 | 3 << 16 | 2 << 11


def j(index):
    return 0x08000000 | ((VRAM >> 2) + index) & 0x3FFFFFF


def dispatch(reg):
    return [addu_v0(reg), LW_V0, NOP, JR_V0, NOP]


def test_a_second_switch_whose_base_was_hoisted_before_the_first_is_found_through_the_first_ones_case():
    # review r3: cc1 forms both table bases (s0, s1) before the outer `jr`; the inner switch sits in case 0 of the outer one and is
    # reached only through the outer table's entry, so the facts formed before the outer `jr` must flow into the case targets
    head = 5                                                    # words: id, outer table (2 entries), inner table (2 entries)
    outer, inner = VRAM + 4, VRAM + 12
    code_at = VRAM + head * 4
    case0, ret = code_at + 4 * 10, code_at + 4 * 15
    f = [PRO, lui(16, outer >> 16), addiu(16, outer), lui(17, inner >> 16), addiu(17, inner)] + dispatch(16) + dispatch(17) + [JR_RA, NOP]
    words = [0x13, case0, ret, ret, ret] + f
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == {4: [head + 8], 12: [head + 13]}
    p = payload(words)
    plan, why = gen.plan_rodata(unit("stage", len(p)), p, head * 4, len(p))
    assert why == "ok" and plan["rodata"] == 4


def test_a_dispatch_reached_from_a_case_through_a_j_into_a_shared_tail_is_found():
    # the outer case jumps (`j`) to a tail that also holds the inner dispatch; the base of the inner table is hoisted before the outer `jr`
    head = 5
    outer, inner = VRAM + 4, VRAM + 12
    code_at = VRAM + head * 4
    tail = head + 15
    f = [PRO, lui(16, outer >> 16), addiu(16, outer), lui(17, inner >> 16), addiu(17, inner)] + dispatch(16)
    f += [j(tail), NOP, NOP, NOP, NOP]                          # case 0 (f[10]): to the tail at f[15]; case 1 is the `jr $ra` after it
    f += dispatch(17) + [JR_RA, NOP]
    ret = code_at + 4 * (len(f) - 2)
    words = [0x13, code_at + 4 * 10, ret, ret, ret] + f
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == {4: [head + 8], 12: [head + 8 + 10]}


def test_a_dispatch_that_no_recognised_table_leads_to_adds_no_successors():
    # a `jr` of a register that holds no table entry ends its path: the code after it (reached by nothing else) sees no base
    table = VRAM + 4
    f = [PRO, lui(16, table >> 16), addiu(16, table), JR_V0, NOP] + dispatch(16) + [JR_RA, NOP]
    words = [0x13, VRAM + 12, VRAM + 12] + f
    assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {}


def shared_payload(second_first=False):
    """Two leaf functions, each `lui; addiu; addu; lw; jr`, dispatching through one two-word table at head offset 4, then a third
    `jr $ra` of the second function, which both entries point at."""
    leaf = lambda: [PRO, lui(2, (VRAM + 4) >> 16), addiu(2, VRAM + 4), ADDU_V0_V0_V1, LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]
    f0, f1 = leaf(), leaf()
    base = 12
    f1_at = VRAM + base + 4 * len(f0)
    target_in_f1 = f1_at + 32                                    # f1's own `jr $ra`
    words = [0x13, target_in_f1, target_in_f1] + (f1 + f0 if second_first else f0 + f1)
    return words, base


@pytest.mark.parametrize("second_first", [False, True])
def test_a_table_shared_by_two_dispatchers_is_found_and_the_unit_refuses_it_with_a_reason(second_first):
    words, base = shared_payload(second_first)
    got = gen.jump_table_refs(words, VRAM, base, len(words) * 4)
    assert list(got) == [4] and len(got[4]) == 2                # both `jr`s, whichever function comes first
    p = payload(words)
    plan, why = gen.plan_rodata(unit("stage", len(p)), p, base, len(p))
    assert plan is None and "dispatched from 2 functions" in why


def test_a_table_whose_first_entry_is_outside_its_dispatcher_is_found_and_the_unit_refuses_it_with_a_reason():
    # one dispatcher, a table whose first entry lies in the function before it (the boundaries found are doubtful)
    f0 = [PRO, JR_RA, NOP]
    f1 = switch_function(VRAM + 4)
    base = 12
    words = [0x13, VRAM + base, VRAM + base + 4 * 3 + 32] + f0 + f1
    assert gen.jump_table_refs(words, VRAM, base, len(words) * 4) == {4: [3 + 3 + 6]}
    p = payload(words)
    plan, why = gen.plan_rodata(unit("stage", len(p)), p, base, len(p))
    assert plan is None and "first entry of the table at 0x4 lies outside" in why
    words[1] = VRAM + base + 4 * 3 + 32                          # a local first entry: the same unit migrates
    p = payload(words)
    assert gen.plan_rodata(unit("stage", len(p)), p, base, len(p))[1] == "ok"


def plan_for(tables_at, entry=None):
    """plan_rodata of a payload with one switch function per table address in tables_at (tables of one word, which the next one may follow)."""
    funcs = [switch_function(VRAM + t) for t in tables_at]
    base = (1 + 2 * len(tables_at)) * 4
    words = [0x13] + [0] * (2 * len(tables_at)) + [w for f in funcs for w in f]
    for k, t in enumerate(tables_at):
        words[t // 4] = VRAM + base + 40 * k + 32                # the function's `jr $ra`
    payload_ = payload(words)
    u = unit("stage", len(payload_))
    return gen.plan_rodata(u, payload_, base, len(payload_)), base


def test_plan_rodata_one_object_when_every_table_has_the_parity_of_the_first():
    (plan, why), base = plan_for([4, 12, 20])
    assert why == "ok" and plan["rodata"] == 4 and [f[0] for f in plan["files"]] == ["text"]
    assert plan["files"][0] == ("text", 4, base)


def test_plan_rodata_starts_a_new_object_at_the_owner_of_the_first_table_of_a_new_parity():
    (plan, why), base = plan_for([4, 12, 16, 24])               # 4, 12 at 4 mod 8; 16, 24 at 0 mod 8
    assert why == "ok"
    names = [f[0] for f in plan["files"]]
    func = 10 * 4                                               # a synthetic switch function is 10 words
    assert names == ["text", f"text_{VRAM + base + 2 * func:08X}"]
    assert plan["files"][1][1:] == (16, base + 2 * func)


def test_plan_rodata_gives_up_on_code_in_the_head_and_on_no_tables():
    words = [0x13, JR_RA, NOP, PRO, JR_RA, NOP]
    p = payload(words)
    assert gen.plan_rodata(unit("stage", len(p)), p, 12, len(p)) == (None, "code in the head")
    words = [0x13, 0, PRO, JR_RA, NOP]
    p = payload(words)
    assert gen.plan_rodata(unit("stage", len(p)), p, 8, len(p)) == (None, "no jump table in the head")


def test_render_with_a_plan_pairs_each_rodata_with_its_c_file_and_migrates():
    u = {"id": "st01", "kind": "stage", "vram": "0x80100000", "size": 0x2000, "sha1": "ab" * 20}
    plan = {"rodata": 4, "files": [("text", 4, 0x30), ("text_80100800", 0x20, 0x800)]}
    cfg = yaml.safe_load(gen.render(u, "us", 0x30, 0xB68, plan))
    assert cfg["options"]["migrate_rodata_to_functions"] is True
    segs = [s for s in cfg["segments"] if isinstance(s, dict)]
    assert [s["name"] for s in segs] == ["st01_head", "st01_text", "st01_data"]
    assert segs[1]["start"] == 4 and segs[1]["vram"] == 0x80100004
    assert segs[1]["subsegments"] == [[4, ".rodata", "text"], [0x20, ".rodata", "text_80100800"],
                                      [0x30, "c", "text"], [0x800, "c", "text_80100800"]]
    plan0 = {"rodata": 0, "files": [("text", 0, 0x30)]}
    segs = [s for s in yaml.safe_load(gen.render(u, "us", 0x30, 0xB68, plan0))["segments"] if isinstance(s, dict)]
    assert [s["name"] for s in segs] == ["st01_text", "st01_data"]                  # a table starts the payload: no head


def test_adjacent_even_sized_tables_of_two_functions_do_not_add_successors_in_the_other_function():
    # review r4: the table's end is unknown, so the scan of an even-sized table ran into the next tables, whose cases lie in the other
    # function; the facts of the first function then reached the second one's dispatches and made its tables look shared
    head = 9                                                    # words: id, then four tables of two entries (A outer, A inner, B outer, B inner)
    size = 17

    def function(at, outer, inner):
        f = [PRO, lui(16, outer >> 16), addiu(16, outer), lui(17, inner >> 16), addiu(17, inner)] + dispatch(16) + dispatch(17) + [JR_RA, NOP]
        return f, VRAM + 4 * (at + 10), VRAM + 4 * (at + 15)    # the code, its inner dispatch (case 0 of the outer one), its `jr $ra`
    fa, case_a, ret_a = function(head, VRAM + 4, VRAM + 12)
    fb, case_b, ret_b = function(head + size, VRAM + 20, VRAM + 28)
    words = [0x13, case_a, ret_a, ret_a, ret_a, case_b, ret_b, ret_b, ret_b] + fa + fb
    want = {4: [head + 8], 12: [head + 13], 20: [head + size + 8], 28: [head + size + 13]}
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == want
    p = payload(words)
    plan, why = gen.plan_rodata(unit("stage", len(p)), p, head * 4, len(p))
    assert why == "ok" and plan["rodata"] == 4
