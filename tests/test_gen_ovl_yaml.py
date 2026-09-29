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
        kinds = [s["subsegments"][0][1] for s in segs]
        assert kinds == ["data", "c", "data"], u["id"]
        assert 4 <= starts[1] < starts[2] < u["size"], u["id"]


def test_committed_entry_conventions():
    def starts(uid):
        cfg = yaml.safe_load(gen.splat_yaml_path("us", uid).read_text())
        return [s["start"] for s in cfg["segments"] if isinstance(s, dict)]
    for u in UNITS:
        if u["kind"] == "shl":
            assert starts(u["id"])[1] == 4, u["id"]              # u32 id, then code
    assert starts("st18")[1] == 4                                # no head table: id word, then code
    assert starts("support")[1] == 0x130
    assert all(starts(u["id"])[1] >= 4 for u in UNITS)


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
        assert path.read_text() == gen.render(u, "us", start, end), f"{path.name} is stale: rerun tools/gen_ovl_yaml.py"


def test_generator_check_flag_passes_on_the_committed_files():
    if not (ROOT / "extract" / "us" / "ovl" / "st00.bin").exists():
        pytest.skip("needs the extracted payloads")
    assert gen.main(["--check"]) == 0
