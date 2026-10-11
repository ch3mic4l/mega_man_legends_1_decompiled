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
    for u in UNITS:
        path = gen.splat_yaml_path("us", u["id"])
        if not gen.is_generated(path):
            continue
        start, end = gen.analyze(u, (ROOT / "extract/us/ovl" / f"{u['id']}.bin").read_bytes(), entries.get(u["id"]))
        plan = gen.plan_rodata(u, (ROOT / "extract/us/ovl" / f"{u['id']}.bin").read_bytes(), start, end)[0]
        assert path.read_text() == gen.render(u, "us", start, end, plan), f"{path.name} is stale: rerun tools/gen_ovl_yaml.py"


def test_generator_check_flag_passes_on_the_committed_files():
    if not (ROOT / "extract" / "us" / "ovl" / "st00.bin").exists():
        pytest.skip("needs the extracted payloads")
    assert gen.main(["--check"]) == 0


# ---- jump tables: a synthetic stage payload (invented words, no game bytes) -----------------------------------------------
VRAM = 0x80100000
LUI_V0, ADDIU_V0, LW_V0, JR_V0 = 0x3C020000, 0x24420000, 0x8C420000, 0x00400008
PRO = 0x27BDFFE8


def lui(reg, hi):
    return 0x3C000000 | reg << 16 | hi


def addiu(reg, lo):
    return 0x24000000 | reg << 21 | reg << 16 | (lo & 0xFFFF)


def switch_function(table):
    """A function with a `switch`: its table address is formed with lui + addiu, then lw and jr (9 words)."""
    return [PRO, lui(2, table >> 16), addiu(2, table), LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]


def test_function_starts_follows_returns_and_branches_beyond_them():
    # f0: a branch past its first `jr $ra` (the block after it is still f0), then f1
    f0 = [PRO, 0x10000003, NOP, JR_RA, NOP, NOP, JR_RA, NOP]
    f1 = [PRO, JR_RA, NOP]
    words = f0 + f1
    assert gen.function_starts(words, VRAM, 0, len(words) * 4) == [0, 8 * 4]


def test_jump_table_refs_need_a_jr_that_is_not_ra_and_an_address_in_the_head():
    table = VRAM + 4
    f = [PRO, lui(2, table >> 16), addiu(2, table), LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]
    words = [0x13, VRAM + 7 * 4 + 12, VRAM + 7 * 4 + 12] + f                  # entries: the `jr $ra` of f
    assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {4: 5}
    not_a_switch = list(words)
    not_a_switch[3 + 5] = NOP                                    # no `jr v0`: a table of data or function pointers
    assert gen.jump_table_refs(not_a_switch, VRAM, 12, len(words) * 4) == {}
    elsewhere = list(words)
    elsewhere[3 + 2] = addiu(2, VRAM + 0x100)                    # an address past the head
    assert gen.jump_table_refs(elsewhere, VRAM, 12, len(words) * 4) == {}


def hoisted(table, gap):
    """A function whose table address is formed first and used `gap` instructions later, after a loop (cc1 hoists it)."""
    loop = [0x24630001, 0x1460FFFE, NOP] + [NOP] * gap          # addiu v1,v1,1; bnez v1,-2; nop; padding
    return [PRO, lui(2, table >> 16), addiu(2, table)] + loop + [LW_V0, NOP, JR_V0, NOP, JR_RA, NOP]


def test_jump_table_refs_find_a_table_whose_base_is_hoisted_far_before_its_jr():
    # the old rule looked for the `jr` within 14 words of the base and missed a table dispatched 19 instructions later
    table = VRAM + 4
    for gap in (0, 11, 40):
        f = hoisted(table, gap)
        words = [0x13, VRAM + 12 + 4 * (len(f) - 2), VRAM + 12 + 4 * (len(f) - 2)] + f
        assert gen.jump_table_refs(words, VRAM, 12, len(words) * 4) == {4: 5}, gap


def test_jump_table_refs_tell_a_function_pointer_table_from_a_switch_table():
    # f0 reads a table of two function starts with `jalr` and also holds a real `switch` (so it has a `jr`); f1, f2 are the callees
    jalr = 0x0040F809                                           # jalr v0
    f1, f2 = [PRO, JR_RA, NOP], [PRO, JR_RA, NOP]
    head = 8                                                    # words: id, 2-word switch table, 2-word pointer table, 3 spare
    f0_at = VRAM + head * 4
    sw, fp = VRAM + 4, VRAM + 16
    f0 = [PRO, lui(2, sw >> 16), addiu(2, sw), LW_V0, NOP, JR_V0, NOP,
          lui(2, fp >> 16), addiu(2, fp), LW_V0, NOP, jalr, NOP, JR_RA, NOP]
    f1_at = f0_at + 4 * len(f0)
    words = [0x13, f0_at + 4 * 13, f0_at + 4 * 13, 0, f1_at, f1_at + 12, 0, 0] + f0 + f1 + f2
    assert gen.jump_table_refs(words, VRAM, head * 4, len(words) * 4) == {4: 10}


def plan_for(tables_at, entry=None):
    """plan_rodata of a payload with one switch function per table address in tables_at (tables of one word, which the next one may follow)."""
    funcs = [switch_function(VRAM + t) for t in tables_at]
    base = (1 + 2 * len(tables_at)) * 4
    words = [0x13] + [0] * (2 * len(tables_at)) + [w for f in funcs for w in f]
    for k, t in enumerate(tables_at):
        words[t // 4] = VRAM + base + 36 * k + 28                # the function's `jr $ra`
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
    func = 9 * 4                                                # a synthetic switch function is 9 words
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
