"""The PS1 metadata layer: pure-Python synthetic ELF/archive fixtures (no game data, no host assembler required on
macOS): extractor/validator determinism and refusal checks, loader accessors, and gen_syms/closure --metadata paths."""
import copy
import json
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import closure  # noqa: E402
import gen_syms  # noqa: E402
import pc_metadata  # noqa: E402
import ps1_metadata  # noqa: E402

STB_LOCAL, STB_GLOBAL, STB_WEAK = 0, 1, 2
STT_NOTYPE, STT_OBJECT, STT_FUNC = 0, 1, 2
NOP, FILL, JR = 0, 0x24420001, 0x03E00008


def make_elf32(symbols, text=None):
    """A minimal little-endian ELF32 with .symtab/.strtab/.shstrtab and optional .text.

    symbols: [(name, value, size, bind, type, shndx)] where shndx is 'ABS', 'UNDEF', 'text', or an index.
    text: (address, [word, ...]) or None.
    """
    secs = [{"name": "", "type": 0, "flags": 0, "addr": 0, "data": b"", "link": 0, "info": 0, "align": 0, "entsize": 0}]
    text_idx = None
    if text is not None:
        addr, words = text
        data = struct.pack(f"<{len(words)}I", *words) if words else b""
        secs.append({"name": ".text", "type": 1, "flags": 6, "addr": addr, "data": data, "link": 0, "info": 0,
                     "align": 16, "entsize": 0})
        text_idx = len(secs) - 1
    strtab = bytearray(b"\0")
    entries = [b"\0" * 16]
    for name, value, size, bind, typ, shndx in symbols:
        if shndx == "text":
            if text_idx is None:
                raise ValueError("text symbol without a .text section")
            sh = text_idx
        elif shndx == "ABS":
            sh = 0xFFF1
        elif shndx == "UNDEF":
            sh = 0
        else:
            sh = int(shndx)
        off = len(strtab)
        strtab.extend(name.encode() + b"\0")
        entries.append(struct.pack("<IIIBBH", off, value, size, (bind << 4) | typ, 0, sh))
    sym_idx = len(secs)
    secs.append({"name": ".symtab", "type": 2, "flags": 0, "addr": 0, "data": b"".join(entries), "link": 0, "info": 1,
                 "align": 4, "entsize": 16})
    str_idx = len(secs)
    secs.append({"name": ".strtab", "type": 3, "flags": 0, "addr": 0, "data": bytes(strtab), "link": 0, "info": 0,
                 "align": 1, "entsize": 0})
    secs[sym_idx]["link"] = str_idx
    shstr_idx = len(secs)
    secs.append({"name": ".shstrtab", "type": 3, "flags": 0, "addr": 0, "data": b"", "link": 0, "info": 0,
                 "align": 1, "entsize": 0})
    shstr = bytearray(b"\0")
    name_offsets = {}
    for i, sec in enumerate(secs):
        if i == 0:
            name_offsets[i] = 0
        else:
            name_offsets[i] = len(shstr)
            shstr.extend(sec["name"].encode() + b"\0")
    secs[shstr_idx]["data"] = bytes(shstr)

    buf = bytearray(52)
    offsets = [0] * len(secs)
    for i, sec in enumerate(secs[1:], 1):
        while len(buf) % 4:
            buf.append(0)
        offsets[i] = len(buf)
        buf.extend(sec["data"])
    while len(buf) % 4:
        buf.append(0)
    shoff = len(buf)
    for i, sec in enumerate(secs):
        buf.extend(struct.pack("<10I", name_offsets[i], sec["type"], sec["flags"], sec["addr"], offsets[i],
                               len(sec["data"]), sec["link"], sec["info"], sec["align"], sec["entsize"]))
    ident = b"\x7fELF\x01\x01\x01\x00" + b"\0" * 8
    buf[:52] = struct.pack("<16sHHIIIIIHHHHHH", ident, 1, 8, 1, 0, 0, shoff, 0, 52, 0, 0, 40, len(secs), shstr_idx)
    return bytes(buf)


def ar_archive(members):
    """A GNU ar archive of [(name, bytes)]."""
    out = bytearray(b"!<arch>\n")
    for name, data in members:
        hdr = f"{name:<16}{'0':<12}{'0':<6}{'0':<6}{'100644':<8}{len(data):<10}`\n".encode()
        assert len(hdr) == 60
        out.extend(hdr)
        out.extend(data)
        if len(data) & 1:
            out.append(ord("\n"))
    return bytes(out)


MAIN_SYMBOLS = [
    ("D_800C3560", 0x800C3560, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("Game_stage", 0x800C1B60, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("D_8015D556", 0x8015D556, 0, STB_GLOBAL, STT_NOTYPE, "ABS"),
    ("D_80098158", 0x80098158, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("D_800C5688", 0x800C5688, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("D_800C4C48", 0x800C4C48, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("D_1F800048", 0x1F800048, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("D_80200000", 0x80200000, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("jtbl_80011C90", 0x80011C90, 16, STB_GLOBAL, STT_OBJECT, "ABS"),
    ("func_80013418", 0x80013418, 0x40, STB_GLOBAL, STT_FUNC, "ABS"),
    ("main_TEXT_START", 0x80013418, 0, STB_GLOBAL, STT_NOTYPE, "ABS"),
]

ST01_WORDS = [FILL] * 20
ST01_WORDS[8] = NOP          # 0x80100030: leading nop of a pending FORWARD dual entry -> 0x80100034
ST01_WORDS[11] = JR
ST01_WORDS[12] = NOP

ST01_SYMBOLS = [
    ("func_80100010", 0x80100010, 16, STB_GLOBAL, STT_FUNC, "text"),
    ("func_80100020", 0x80100020, 8, STB_GLOBAL, STT_FUNC, "text"),
    ("func_80100030", 0x80100030, 20, STB_GLOBAL, STT_FUNC, "text"),
    ("D_80100800", 0x80100800, 4, STB_GLOBAL, STT_OBJECT, "ABS"),
]

TIERS = {
    "main": {"func_80013418": "matching"},
    "st01": {"func_80100010": "matching", "func_80100020": "asm", "func_80100030": "functional"},
}


def fake_source_tiers(prefix, project=None):
    return dict(TIERS[prefix])


def make_fixture(root):
    (root / "config").mkdir(parents=True)
    (root / "src/main").mkdir(parents=True)
    (root / "src/ovl/st01").mkdir(parents=True)
    (root / "build/us/ovl").mkdir(parents=True)
    (root / "src/main/game.c").write_text("int game;\n")
    (root / "src/ovl/st01/text.c").write_text("int st01;\n")
    (root / "config/overlays.us.yaml").write_text(
        "units:\n"
        "- id: st01\n  vram: '0x80100000'\n  size: 256\n")
    (root / "config/link_aliases.us.txt").write_text("# second links\nScene_work = D_800C4C48;\n")
    (root / "config/dualentry.us.yaml").write_text(
        "sites:\n"
        "- id: S1\n  unit: st01\n  file: src/ovl/st01/text.c\n  entry: func_80100030\n  owner: func_80100020\n"
        "  offset: 16\n  size: 20\n  pc: FORWARD\n  target: func_80100030\n")
    (root / "build/us/main.elf").write_bytes(make_elf32(MAIN_SYMBOLS))
    (root / "build/us/ovl/st01.elf").write_bytes(make_elf32(ST01_SYMBOLS, text=(0x80100010, ST01_WORDS)))
    (root / "build/us/ovl/st01.bin").write_bytes((0x14).to_bytes(4, "little") + b"SECRETBYTES-not-in-snapshot")
    (root / "objdiff.json").write_text(json.dumps({"units": [
        {"name": "main/game", "metadata": {"progress_categories": ["main"], "source_path": "src/main/game.c"},
         "target_path": "expected/us/main/game.o"},
        {"name": "st01/text", "metadata": {"progress_categories": ["ovl-stage"], "source_path": "src/ovl/st01/text.c"},
         "target_path": "expected/us/st01/text.o"},
    ]}))
    return root


@pytest.fixture
def fixture(tmp_path, monkeypatch):
    root = make_fixture(tmp_path)
    monkeypatch.setattr(ps1_metadata.redux_fncov, "source_tiers", fake_source_tiers)
    return root


def extract_doc(root):
    return ps1_metadata.extract(root, "us", "build/us")


# --- extractor and loader -----------------------------------------------------------------------------------------------------

def test_extract_has_the_metadata_and_no_game_bytes(fixture, tmp_path, capsys):
    out = tmp_path / "meta.json"
    assert ps1_metadata.main(["--root", str(fixture), "--out", str(out)]) == 0
    text = out.read_text()
    assert "SECRETBYTES" not in text and "SECRET" not in text        # only the 4-byte tag word was read
    doc = json.loads(text)
    pc_metadata.validate(doc)
    assert doc["schema"] == pc_metadata.SCHEMA and doc["schema_version"] == 1
    assert doc["main"]["bss"] == {"start": 0x80098158, "end": 0x800C5688}
    assert doc["main"]["data_symbols"]["D_800C3560"] == 0x800C3560
    assert doc["main"]["data_symbols"]["D_1F800048"] == 0x1F800048
    assert "D_80200000" not in doc["main"]["data_symbols"]
    assert doc["main"]["data_skipped"]["jump table"] == 1 and doc["main"]["data_skipped"]["function"] == 1
    assert doc["main"]["functions"] == [["func_80013418", 0x80013418, 0x40]]
    st01 = doc["overlays"]["st01"]
    assert (st01["window"], st01["size"], st01["tag"]) == (0x80100000, 256, 0x14)
    assert st01["functions"] == [["func_80100010", 0x80100010, 16], ["func_80100020", 0x80100020, 8],
                                 ["func_80100030", 0x80100030, 20]]
    assert st01["data_symbols"]["D_80100800"] == 0x80100800
    assert st01["r4_entries"] == [[0x80100034, "func_80100030"]]     # pending FORWARD dual entry, address only
    assert doc["aliases"] == [["Scene_work", "D_800C4C48"]]
    assert [u["name"] for u in doc["units"]] == ["main/game", "st01/text"]
    assert doc["tiers"] == {"main": TIERS["main"], "st01": TIERS["st01"]}
    assert "no game bytes" in capsys.readouterr().err


def test_extract_is_deterministic(fixture):
    a, b = ps1_metadata.render(extract_doc(fixture)), ps1_metadata.render(extract_doc(fixture))
    assert a == b


def test_loader_accessors(fixture):
    meta = pc_metadata.load(_write_meta(fixture))
    assert meta.version == "us" and meta.links() == ["main", "st01"] and meta.overlays() == ["st01"]
    assert meta.functions("main") == {"func_80013418": (0x80013418, 0x40)}
    assert meta.addrs("main")["main_TEXT_START"] == 0x80013418
    assert meta.data_symbols("main")["D_800C3560"] == 0x800C3560
    assert meta.data_slots("main")["D_1F800048"] == (0x1F800048, "g_scratch + 0x48")
    assert meta.bss() == (0x80098158, 0x800C5688)
    assert meta.aliases() == [("Scene_work", "D_800C4C48")]
    assert (meta.window("st01"), meta.tag("st01")) == (0x80100000, 0x14)
    assert meta.r4_entries("st01") == {0x80100034: "func_80100030"}
    assert meta.tiers("st01") == TIERS["st01"]
    assert meta.units()[0] == {"name": "main/game", "category": "main", "source": "src/main/game.c"}
    assert meta.unit_sources("st01") == ["src/ovl/st01/text.c"]
    assert meta.global_addresses()["D_800C3560"] == 0x800C3560


def _write_meta(root, name="meta.json"):
    path = root / name
    path.write_text(ps1_metadata.render(extract_doc(root)))
    return path


def test_loader_rejects_unknown_keys_and_invalid_ranges(fixture, tmp_path):
    doc = extract_doc(fixture)
    pc_metadata.validate(doc)

    def bad(mutate, match):
        d = copy.deepcopy(doc)
        mutate(d)
        with pytest.raises(pc_metadata.MetadataError, match=match):
            pc_metadata.validate(d)

    bad(lambda d: d.update(raw_bytes=[1, 2, 3]), "unknown raw_bytes")
    bad(lambda d: d["main"].update(extra="x"), "unknown extra")
    bad(lambda d: d["main"]["data_symbols"].update(D_00000004=0x1000), "outside PS1 RAM")
    bad(lambda d: d["main"].update(bss={"start": 0x800C5688, "end": 0x80098158}), "not a range inside RAM")
    bad(lambda d: d["main"]["functions"].append(["bad", 0x80200000, 4]), "outside PS1 RAM")
    bad(lambda d: d["overlays"]["st01"].update(tag=0), "non-zero")
    bad(lambda d: d["overlays"]["st01"].update(window=0x80000000), "outside its overlay window")
    bad(lambda d: d["overlays"]["st01"]["r4_entries"].__setitem__(0, [0x80100030, "func_80100030"]), "not a word inside")
    bad(lambda d: d["aliases"].append(["Scene_work", "D_800C3560"]), "listed twice")
    bad(lambda d: d["aliases"].__setitem__(0, ["Alias_missing", "No_such_target"]), "not a data symbol")
    bad(lambda d: d["tiers"]["st01"].update(func_80100020="bogus"), "bad tier entry")

    bad(lambda d: d.update(schema="other"), "schema")
    bad(lambda d: d.update(schema_version=2), "unsupported schema_version")
    # overlay data collisions across ELFs are refused by validate, as gen_syms refuses them across ELFs
    d = copy.deepcopy(doc)
    d["overlays"]["st01"]["data_symbols"]["D_800C3560"] = 0x80100900
    with pytest.raises(pc_metadata.MetadataError, match="elsewhere at"):
        pc_metadata.validate(d)
    # an alias defined by an ELF at another address than its target is refused
    d = copy.deepcopy(doc)
    d["main"]["data_symbols"]["Scene_work"] = 0x800C0000
    with pytest.raises(pc_metadata.MetadataError, match="its target"):
        pc_metadata.validate(d)


def test_load_errors(tmp_path):
    with pytest.raises(pc_metadata.MetadataError, match="No such file"):
        pc_metadata.load(tmp_path / "missing.json")
    bad = tmp_path / "bad.json"
    bad.write_text("{not json")
    with pytest.raises(pc_metadata.MetadataError, match="malformed JSON"):
        pc_metadata.load(bad)
    bad.write_text("{}")
    with pytest.raises(pc_metadata.MetadataError, match="missing"):
        pc_metadata.load(bad)


def test_extract_refuses_bad_ranges_collisions_and_missing_inputs(fixture, tmp_path, capsys):
    # bad bss range
    bad_main = [row if row[0] not in ("D_80098158", "D_800C5688") else
                (row[0], 0x800C5688 if row[0] == "D_80098158" else 0x80098158, *row[2:]) for row in MAIN_SYMBOLS]
    elf = fixture / "build/us/main.elf"
    elf.write_bytes(make_elf32(bad_main))
    with pytest.raises(ps1_metadata.ExtractError, match="not a range inside RAM"):
        extract_doc(fixture)
    # empty payload / zero tag
    elf.write_bytes(make_elf32(MAIN_SYMBOLS))
    st01_bin = fixture / "build/us/ovl/st01.bin"
    st01_bin.write_bytes(b"\x14\x00")
    with pytest.raises(ps1_metadata.ExtractError, match="shorter than 4 bytes"):
        extract_doc(fixture)
    st01_bin.write_bytes(b"\x00\x00\x00\x00" + b"extra")
    with pytest.raises(ps1_metadata.ExtractError, match="tag word is 0"):
        extract_doc(fixture)
    st01_bin.write_bytes((0x14).to_bytes(4, "little") + b"extra")
    # overlay data name at a second address
    colliding = [*ST01_SYMBOLS, ("D_800C3560", 0x80100900, 4, STB_GLOBAL, STT_OBJECT, "ABS")]
    st01_elf = fixture / "build/us/ovl/st01.elf"
    st01_elf.write_bytes(make_elf32(colliding, text=(0x80100010, ST01_WORDS)))
    with pytest.raises(ps1_metadata.ExtractError, match="elsewhere at"):
        extract_doc(fixture)
    # unknown alias target
    st01_elf.write_bytes(make_elf32(ST01_SYMBOLS, text=(0x80100010, ST01_WORDS)))
    (fixture / "config/link_aliases.us.txt").write_text("Scene_work = Nope_missing;\n")
    with pytest.raises(ps1_metadata.ExtractError, match="not a data symbol"):
        extract_doc(fixture)
    (fixture / "config/link_aliases.us.txt").write_text("Scene_work = D_800C4C48;\n")
    # missing main elf -> exit 2 through the CLI
    (fixture / "build/us/main.elf").unlink()
    assert ps1_metadata.main(["--root", str(fixture), "--out", str(tmp_path / "x.json")]) == 2
    assert "not found" in capsys.readouterr().err


# --- gen_syms and closure --metadata support ----------------------------------------------------------------------------------

def test_gen_syms_metadata_matches_the_elf_path(fixture, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(gen_syms, "named_data", lambda root=gen_syms.ROOT: set())   # synthetic fixture has no symbols files
    meta_path = _write_meta(fixture)
    meta_ld, elf_ld = tmp_path / "meta.ld", tmp_path / "elf.ld"
    assert gen_syms.main(["--metadata", str(meta_path), "--out", str(meta_ld)]) == 0
    assert "PS1 metadata schema 1" in meta_ld.read_text().splitlines()[0]
    assert gen_syms.main(["--elf", str(fixture / "build/us/main.elf"),
                          "--overlay-elf", str(fixture / "build/us/ovl/st01.elf"),
                          "--aliases", str(fixture / "config/link_aliases.us.txt"), "--out", str(elf_ld)]) == 0
    provides = lambda p: [ln for ln in p.read_text().splitlines() if ln.startswith("PROVIDE(")]
    lines = provides(meta_ld)
    assert provides(elf_ld) == lines
    assert "PROVIDE(Scene_work = ps1ram + 0xC4C48);" in lines
    assert "PROVIDE(pc_main_bss_start = ps1ram + 0x98158);" in lines and "PROVIDE(pc_main_bss_end = ps1ram + 0xC5688);" in lines
    assert "PROVIDE(D_80100800 = ps1ram + 0x100800);" in lines
    assert "PROVIDE(D_1F800048 = g_scratch + 0x48);" in lines
    # the same snapshot through the Mach-O assembly output: the same symbols, weak definitions and the arena provider
    meta_s, elf_s = tmp_path / "meta.s", tmp_path / "elf.s"
    assert gen_syms.main(["--metadata", str(meta_path), "--format", "macho", "--out", str(meta_s)]) == 0
    assert gen_syms.main(["--elf", str(fixture / "build/us/main.elf"),
                          "--overlay-elf", str(fixture / "build/us/ovl/st01.elf"),
                          "--aliases", str(fixture / "config/link_aliases.us.txt"), "--format", "macho",
                          "--out", str(elf_s)]) == 0
    assigns = lambda p: [ln for ln in p.read_text().splitlines() if ln.startswith("_") and " = " in ln]
    assert assigns(meta_s) == assigns(elf_s)
    ms = meta_s.read_text()
    for want in (".weak_definition _Scene_work", "_Scene_work = _ps1ram + 0xC4C48",
                 "_pc_main_bss_start = _ps1ram + 0x98158", "_pc_main_bss_end = _ps1ram + 0xC5688",
                 "_D_80100800 = _ps1ram + 0x100800", "_g_arena = _ps1ram",
                 "_g_arena_end = section$end$__ARENA$__psxprim"):
        assert want in ms.splitlines(), want
    capsys.readouterr()


def test_gen_syms_metadata_refuses_overlay_elf_and_bad_snapshot(fixture, tmp_path):
    meta_path = _write_meta(fixture)
    out = tmp_path / "o.ld"
    assert gen_syms.main(["--metadata", str(meta_path), "--overlay-elf", "x.elf", "--out", str(out)]) == 1
    assert not out.exists()
    assert gen_syms.main(["--metadata", str(tmp_path / "missing.json"), "--out", str(out)]) == 2
    bad = tmp_path / "bad.json"
    bad.write_text("{}")
    assert gen_syms.main(["--metadata", str(bad), "--out", str(out)]) == 1
    assert not out.exists()


def test_closure_metadata_mode_needs_no_elf_or_objdiff(fixture, tmp_path, monkeypatch, capsys):
    doc = extract_doc(fixture)
    root = tmp_path / "pcroot"
    (root / "config").mkdir(parents=True)
    (root / "config/ps1_metadata.us.json").write_text(ps1_metadata.render(doc))
    (root / "src/main").mkdir(parents=True)
    (root / "src/ovl/st01").mkdir(parents=True)
    (root / "src/main/game.c").write_text("int game;\n")
    (root / "src/ovl/st01/text.c").write_text("int st01;\n")
    (root / "build/pc/ovl").mkdir(parents=True)
    main_obj = make_elf32([("func_80013418", 0x80013418, 0x40, STB_GLOBAL, STT_FUNC, "text")], text=(0x80013418, [0] * 16))
    (root / "build/pc/libgame.a").write_bytes(ar_archive([("game.o", main_obj)]))
    (root / "build/pc/libpcrt.a").write_bytes(ar_archive([]))
    ovl_obj = make_elf32([
        ("st01__func_80100010", 0x80100010, 16, STB_GLOBAL, STT_FUNC, "text"),
        ("st01__func_80100030", 0x80100030, 20, STB_GLOBAL, STT_FUNC, "text"),
    ], text=(0x80100010, [0] * 16))
    (root / "build/pc/ovl/st01.o").write_bytes(ovl_obj)
    assert not (root / "build/us").exists() and not (root / "objdiff.json").exists()
    monkeypatch.setattr(closure, "ROOT", root)
    monkeypatch.setattr(closure, "host_libc_names", lambda: set())
    monkeypatch.setattr(closure.redux_fncov, "hle_names", lambda *a: set())
    assert closure.main(["--metadata", "config/ps1_metadata.us.json", "--entry", "main_TEXT_START"]) == 0
    out = capsys.readouterr().out
    assert "1 game functions (1 C, 0 stubs)" in out and "1 overlays: 3 functions (2 C, 1 stubs)" in out
    cdir = root / "build/pc/closure"
    docj = json.loads((cdir / "closure.json").read_text())
    assert docj["functions"]["func_80013418"] == [0x80013418, 0x40, "matching", "c"]
    st01 = docj["overlays"]["st01"]
    assert (st01["window"], st01["tag"], st01["functions"]) == (0x80100000, 0x14, 3)
    assert docj["r4"]["overlay_entries"] == 4
    assert "st01__func_80100020" in (cdir / "stubs.c").read_text()
    assert "0x80100034u, st01__func_80100030" in (cdir / "r4_ovl.c").read_text()
    # metadata missing an overlay used by the PC sources is a setup error
    doc2 = copy.deepcopy(doc)
    del doc2["overlays"]["st01"]
    doc2["tiers"].pop("st01")
    doc2["units"] = [u for u in doc2["units"] if u["name"].startswith("main/")]
    (root / "config/ps1_metadata.us.json").write_text(ps1_metadata.render(doc2))
    assert closure.main(["--metadata", "config/ps1_metadata.us.json", "--entry", "main_TEXT_START"]) == 2
    assert "has no overlay st01" in capsys.readouterr().err
