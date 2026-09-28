"""Tests for tools/compiler_matrix.py's masking, object-file extraction and manifest parsing.

Built entirely on synthetic data (no game bytes, no compiled game code, no disassembly of the
real EXEs -- docs/legal.md). The `extract_function` tests assemble a small hand-written,
made-up-instructions .s file with `mipsel-linux-gnu-as` (skipped if that tool isn't on PATH) to
get a real relocatable ELF object to extract from; nothing in it is game data. The real-extract
end-to-end run (actually compiling a corpus function and comparing it against the live game
binary) is exercised manually -- see the r1 report -- not here.
"""
import dataclasses
import shutil
import struct
import subprocess
import sys
import textwrap
from pathlib import Path

import pytest
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import compiler_matrix as cm  # noqa: E402

HAVE_AS = shutil.which("mipsel-linux-gnu-as") is not None
HAVE_OBJDUMP = shutil.which("mipsel-linux-gnu-objdump") is not None

# --------------------------------------------------------------------------------------------
# Matrix axes -- G_VALUES widened 2026-09-28 (m2-gmatrix r1) from {8, 4, 0} to add headroom for
# larger objects (batch 2's func_80033f04 passes 32/16/8-byte libgte structs to library calls).
# --------------------------------------------------------------------------------------------


def test_g_values_keeps_original_three_as_a_leading_prefix():
    """Existing CSV rows stay comparable: the widened axis must not reorder or drop {8, 4, 0} --
    it only appends new values after them."""
    assert cm.G_VALUES[:3] == [8, 4, 0]


def test_g_values_widened_to_seven():
    assert cm.G_VALUES == [8, 4, 0, 16, 24, 32, 64]


def test_full_config_grid_size():
    """4 cc1 * 4 aspsx * 7 G * 2 char = 224 -- the runtime this widening actually buys."""
    configs = cm.build_config_grid(cm.CC1_VERSIONS, cm.ASPSX_VERSIONS, cm.G_VALUES, cm.UNSIGNED_CHAR_VALUES)
    assert len(configs) == 224
    assert len(set(configs)) == 224  # every combination is distinct, none collapse


def test_config_label_distinguishes_every_new_g_value():
    labels = {cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=g, unsigned_char=True).label() for g in cm.G_VALUES}
    assert len(labels) == len(cm.G_VALUES)


# --------------------------------------------------------------------------------------------
# mask_bytes
# --------------------------------------------------------------------------------------------


def _word(offset, value, buf):
    struct.pack_into("<I", buf, offset, value)


def test_mask_bytes_r_mips_26_masks_low_26_bits():
    buf = bytearray(4)
    _word(0, 0xFC123456, buf)  # top 6 bits (opcode) preserved, low 26 bits are the target field
    masked = cm.mask_bytes(bytes(buf), [cm.Reloc(0, "R_MIPS_26")])
    assert masked == (0xFC123456 & ~0x03FFFFFF).to_bytes(4, "little")


@pytest.mark.parametrize("reloc_type", ["R_MIPS_HI16", "R_MIPS_LO16", "R_MIPS_GPREL16"])
def test_mask_bytes_16bit_relocs_mask_low_16_bits(reloc_type):
    buf = bytearray(4)
    _word(0, 0xDEADBEEF, buf)
    masked = cm.mask_bytes(bytes(buf), [cm.Reloc(0, reloc_type)])
    assert masked == (0xDEADBEEF & ~0xFFFF).to_bytes(4, "little")


def test_mask_bytes_leaves_unrelated_words_untouched():
    buf = bytearray(8)
    _word(0, 0x11111111, buf)
    _word(4, 0x22222222, buf)
    masked = cm.mask_bytes(bytes(buf), [cm.Reloc(4, "R_MIPS_LO16")])
    assert masked[0:4] == b"\x11\x11\x11\x11"
    assert masked[4:8] == (0x22222222 & ~0xFFFF).to_bytes(4, "little")


def test_mask_bytes_multiple_relocs_same_word_type():
    buf = bytearray(8)
    _word(0, 0xAAAAAAAA, buf)
    _word(4, 0xBBBBBBBB, buf)
    masked = cm.mask_bytes(bytes(buf), [cm.Reloc(0, "R_MIPS_HI16"), cm.Reloc(4, "R_MIPS_26")])
    assert masked[0:4] == (0xAAAAAAAA & ~0xFFFF).to_bytes(4, "little")
    assert masked[4:8] == (0xBBBBBBBB & ~0x03FFFFFF).to_bytes(4, "little")


def test_mask_bytes_unknown_reloc_type_raises():
    with pytest.raises(cm.CorpusError, match="R_MIPS_32"):
        cm.mask_bytes(b"\0\0\0\0", [cm.Reloc(0, "R_MIPS_32")])


def test_mask_bytes_misaligned_offset_raises():
    with pytest.raises(cm.CorpusError, match="offset"):
        cm.mask_bytes(b"\0\0\0\0\0\0\0\0", [cm.Reloc(2, "R_MIPS_LO16")])


def test_mask_bytes_out_of_range_offset_raises():
    with pytest.raises(cm.CorpusError, match="offset"):
        cm.mask_bytes(b"\0\0\0\0", [cm.Reloc(4, "R_MIPS_LO16")])


# --------------------------------------------------------------------------------------------
# compare_bytes
# --------------------------------------------------------------------------------------------


def test_compare_bytes_exact_match():
    code = b"\x01\x02\x03\x04" * 3
    status, differing = cm.compare_bytes(code, code, [])
    assert (status, differing) == ("match", 0)


def test_compare_bytes_match_after_masking_a_relocated_word():
    target = bytearray(4)
    compiled = bytearray(4)
    _word(0, 0x3C020123, target)  # lui v0, 0x0123 (as linked into the real game)
    _word(0, 0x3C020000, compiled)  # lui v0, 0x0 (unresolved in the fresh .o)
    status, differing = cm.compare_bytes(bytes(target), bytes(compiled), [cm.Reloc(0, "R_MIPS_HI16")])
    assert (status, differing) == ("match", 0)


def test_compare_bytes_mismatch_outside_masked_field():
    target = bytes.fromhex("00000000")
    compiled = bytes.fromhex("00000001")
    status, differing = cm.compare_bytes(target, compiled, [])
    assert status == "mismatch"
    assert differing == 1


def test_compare_bytes_size_mismatch():
    status, differing = cm.compare_bytes(b"\0\0\0\0", b"\0\0\0\0\0\0\0\0", [])
    assert status == "size_mismatch"
    assert differing is None


def test_compare_bytes_counts_differing_words_not_bytes():
    target = b"\0\0\0\0" + b"\0\0\0\0" + b"\xff\xff\xff\xff"
    compiled = b"\0\0\0\0" + b"\x01\0\0\0" + b"\xff\xff\xff\xff"
    status, differing = cm.compare_bytes(target, compiled, [])
    assert status == "mismatch"
    assert differing == 1


# --------------------------------------------------------------------------------------------
# extract_function (real ELF, synthetic made-up instructions)
# --------------------------------------------------------------------------------------------

SYNTH_ASM = textwrap.dedent(
    """\
    .text
    .set noreorder

    .ent before_func
    before_func:
    nop
    jr $31
    nop
    .end before_func

    .ent test_func
    test_func:
    nop
    j dummy_sym
    nop
    lui $2, %hi(dummy_sym)
    addiu $2, $2, %lo(dummy_sym)
    .reloc ., R_MIPS_GPREL16, dummy_sym
    lw $3, 0($28)
    jr $31
    nop
    .end test_func

    .ent after_func
    after_func:
    nop
    jr $31
    nop
    .end after_func

    .globl dummy_sym
    dummy_sym:
    nop
    """
)


@pytest.fixture(scope="module")
def synthetic_object(tmp_path_factory):
    if not HAVE_AS:
        pytest.skip("mipsel-linux-gnu-as not on PATH")
    d = tmp_path_factory.mktemp("compiler_matrix_synth")
    asm_path = d / "synth.s"
    asm_path.write_text(SYNTH_ASM)
    obj_path = d / "synth.o"
    subprocess.run(
        ["mipsel-linux-gnu-as", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-O1", "-G0",
         str(asm_path), "-o", str(obj_path)],
        check=True, capture_output=True,
    )
    return obj_path


@pytest.mark.skipif(not HAVE_AS, reason="mipsel-linux-gnu-as not on PATH")
def test_extract_function_gets_exact_byte_range(synthetic_object):
    extracted = cm.extract_function(synthetic_object, "test_func")
    assert len(extracted.code) == 8 * 4  # 8 instructions in test_func, see SYNTH_ASM


@pytest.mark.skipif(not HAVE_AS, reason="mipsel-linux-gnu-as not on PATH")
def test_extract_function_finds_all_three_reloc_types(synthetic_object):
    extracted = cm.extract_function(synthetic_object, "test_func")
    types = sorted(r.type for r in extracted.relocs)
    assert types == ["R_MIPS_26", "R_MIPS_GPREL16", "R_MIPS_HI16", "R_MIPS_LO16"]


@pytest.mark.skipif(not HAVE_AS, reason="mipsel-linux-gnu-as not on PATH")
def test_extract_function_reloc_offsets_are_relative_to_the_symbol(synthetic_object):
    extracted = cm.extract_function(synthetic_object, "test_func")
    by_type = {r.type: r.offset for r in extracted.relocs}
    # test_func's own first instruction (nop) is offset 0; `j dummy_sym` is offset 4.
    assert by_type["R_MIPS_26"] == 4


@pytest.mark.skipif(not HAVE_AS, reason="mipsel-linux-gnu-as not on PATH")
def test_extract_function_does_not_leak_neighbor_relocations(synthetic_object):
    # before_func/after_func have no relocations of their own; a bug that scanned the whole
    # section instead of just the symbol's range would still report only test_func's relocs here,
    # but this also guards against an off-by-one that pulls in a neighbor's bytes.
    before = cm.extract_function(synthetic_object, "before_func")
    after = cm.extract_function(synthetic_object, "after_func")
    assert before.relocs == ()
    assert after.relocs == ()
    assert len(before.code) == 3 * 4
    assert len(after.code) == 3 * 4


@pytest.mark.skipif(not HAVE_AS, reason="mipsel-linux-gnu-as not on PATH")
def test_extract_function_unknown_symbol_raises(synthetic_object):
    with pytest.raises(cm.CorpusError, match="not found"):
        cm.extract_function(synthetic_object, "does_not_exist")


# --------------------------------------------------------------------------------------------
# Config.char_flag
# --------------------------------------------------------------------------------------------


def test_config_char_flag_unsigned_passes_funsigned_char():
    config = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True)
    assert config.char_flag() == ["-funsigned-char"]


def test_config_char_flag_signed_passes_explicit_fsigned_char():
    # Regression test: passing no flag at all for "signed" mode made this axis a no-op, since
    # every pinned cc1's default for plain `char` on this target is already unsigned (see the
    # m2-corpus1 batch-1 reports). The "signed" mode must pass an explicit flag to actually test
    # the opposite of the default, not just omit -funsigned-char.
    config = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=False)
    assert config.char_flag() == ["-fsigned-char"]


# --------------------------------------------------------------------------------------------
# load_corpus (manifest parsing)
# --------------------------------------------------------------------------------------------


def _write_manifest(tmp_path, functions):
    (tmp_path / "src").mkdir(exist_ok=True)
    manifest = tmp_path / "corpus.yaml"
    manifest.write_text(yaml.safe_dump({"functions": functions}))
    return manifest


def _touch_source(tmp_path, name="f.c"):
    src = tmp_path / "src" / name
    src.parent.mkdir(parents=True, exist_ok=True)
    src.write_text("void f(void) {}\n")
    return f"src/{name}"


def test_load_corpus_main_function_sweeps_g(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "main", "addr": 0x80010000, "size": 4, "source": src, "tags": ["leaf-arithmetic"]},
    ])
    functions = cm.load_corpus(manifest)
    assert len(functions) == 1
    assert functions[0].unit == "main"
    assert functions[0].fixed_g is None
    assert functions[0].symbol == "f1"  # defaults to name
    assert functions[0].tags == ("leaf-arithmetic",)


def test_load_corpus_main_function_rejects_explicit_g(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "main", "addr": 0x80010000, "size": 4, "source": src, "g": 8},
    ])
    with pytest.raises(cm.CorpusError, match="matrix axis"):
        cm.load_corpus(manifest)


def test_load_corpus_logo_function_defaults_g_to_zero(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "logo", "addr": 0x80012624, "size": 4, "source": src},
    ])
    functions = cm.load_corpus(manifest)
    assert functions[0].fixed_g == 0


def test_load_corpus_logo_function_honors_explicit_g(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "logo", "addr": 0x80012624, "size": 4, "source": src, "g": 8},
    ])
    functions = cm.load_corpus(manifest)
    assert functions[0].fixed_g == 8


def test_load_corpus_overlay_function_is_fixed_g_zero(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "st00", "addr": 0x80100000, "size": 4, "source": src},
    ])
    functions = cm.load_corpus(manifest)
    assert functions[0].fixed_g == 0


def test_load_corpus_overlay_function_rejects_nonzero_g(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "st00", "addr": 0x80100000, "size": 4, "source": src, "g": 8},
    ])
    with pytest.raises(cm.CorpusError, match="always -G0"):
        cm.load_corpus(manifest)


def test_load_corpus_rejects_unknown_unit(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "not_a_real_unit", "addr": 0x80010000, "size": 4, "source": src},
    ])
    with pytest.raises(cm.CorpusError, match="not_a_real_unit"):
        cm.load_corpus(manifest)


def test_load_corpus_rejects_duplicate_name(tmp_path):
    src = _touch_source(tmp_path)
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "main", "addr": 0x80010000, "size": 4, "source": src},
        {"name": "f1", "unit": "main", "addr": 0x80010010, "size": 4, "source": src},
    ])
    with pytest.raises(cm.CorpusError, match="duplicate"):
        cm.load_corpus(manifest)


def test_load_corpus_rejects_missing_source(tmp_path):
    manifest = _write_manifest(tmp_path, [
        {"name": "f1", "unit": "main", "addr": 0x80010000, "size": 4, "source": "src/does_not_exist.c"},
    ])
    with pytest.raises(cm.CorpusError, match="does not exist"):
        cm.load_corpus(manifest)


def test_load_corpus_rejects_empty_manifest(tmp_path):
    manifest = _write_manifest(tmp_path, [])
    with pytest.raises(cm.CorpusError, match="no functions"):
        cm.load_corpus(manifest)


def test_real_seed_corpus_loads():
    """The actual committed corpus.yaml + src/*.c, parsed for real (still no game bytes: this
    only checks the manifest and our own hand-written C parse, not any target extraction)."""
    functions = cm.load_corpus(cm.CORPUS_MANIFEST)
    assert {f.name for f in functions} == {
        "func_80013890",
        "func_80050b68",
        "func_8005ece0",
        "func_800310cc",
        "func_8001ddc0",
        "func_8001fde4",
        "func_80030cf0",
        "func_8001dee4",
        "func_8005d528",
        "func_80037440",
        # batch 3: overlay functions
        "func_80106218",
        "func_801d8e84",
        "func_800d91fc",
        "func_8010a49c",
        "func_8012b440",
        "func_80100778",
        # batch 4: LOGO game functions (unit "logo", fixed g 0)
        "func_80010c18",
        "func_800109f8",
        "func_80010ac4",
        "func_80011680",
        "func_800118cc",
        "func_80012094",
        "func_80010b14",
        "func_80011004",
    }
    for fn in functions:
        if fn.unit == "main":
            assert fn.fixed_g is None
        else:
            assert fn.fixed_g == 0
        assert fn.source.is_file()


# --------------------------------------------------------------------------------------------
# CorpusFunction.configs_for
# --------------------------------------------------------------------------------------------

ALL_CONFIGS = [
    cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True),
    cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=4, unsigned_char=True),
    cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=0, unsigned_char=True),
]


def test_configs_for_main_keeps_every_g():
    fn = cm.CorpusFunction(name="f", unit="main", symbol="f", addr=0, size=4, fixed_g=None,
                            tags=(), source=Path("/dev/null"))
    assert fn.configs_for(ALL_CONFIGS) == ALL_CONFIGS


def test_configs_for_overlay_collapses_to_one_deduped_config():
    fn = cm.CorpusFunction(name="f", unit="st00", symbol="f", addr=0, size=4, fixed_g=0,
                            tags=(), source=Path("/dev/null"))
    result = fn.configs_for(ALL_CONFIGS)
    assert result == [cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=0, unsigned_char=True)]


def test_configs_for_logo_uses_its_own_fixed_g():
    fn = cm.CorpusFunction(name="f", unit="logo", symbol="f", addr=0, size=4, fixed_g=8,
                            tags=(), source=Path("/dev/null"))
    result = fn.configs_for(ALL_CONFIGS)
    assert result == [cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True)]


# --------------------------------------------------------------------------------------------
# rank_configs -- r1 review finding 1: a fixed-G function's one result must count towards every
# requested candidate G, not just the G bucket it happened to run under.
# --------------------------------------------------------------------------------------------


def _cell(function, unit, config, status):
    return cm.CellResult(function=function, unit=unit, config=config, status=status, differing_words=0 if status == "match" else 1)


def test_rank_configs_mixed_unit_main_sweep_plus_logo_nonzero_fixed_g():
    """Regression for review finding 1: a restricted main-G sweep (G8/G4/G0, same cc1/aspsx/char)
    plus one LOGO function fixed at a *nonzero* G (8). The LOGO function only ever produces one
    CellResult (at its own fixed G=8, per configs_for's dedup), but it must be credited to every
    candidate in the sweep -- including G4 and G0, where its own fixed G doesn't match the
    candidate's G at all."""
    main_fn = cm.CorpusFunction(name="main_fn", unit="main", symbol="main_fn", addr=0, size=4,
                                 fixed_g=None, tags=(), source=Path("/dev/null"))
    logo_fn = cm.CorpusFunction(name="logo_fn", unit="logo", symbol="logo_fn", addr=0, size=4,
                                 fixed_g=8, tags=(), source=Path("/dev/null"))
    functions = [main_fn, logo_fn]

    g8 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True)
    g4 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=4, unsigned_char=True)
    g0 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=0, unsigned_char=True)
    requested = [g8, g4, g0]

    # Simulates run_matrix's actual output: main_fn gets one cell per requested G (only matches
    # at G8); logo_fn's fixed-G8 result is deduplicated down to a single cell (see configs_for).
    results = [
        _cell("main_fn", "main", g8, "match"),
        _cell("main_fn", "main", g4, "mismatch"),
        _cell("main_fn", "main", g0, "mismatch"),
        _cell("logo_fn", "logo", g8, "match"),
    ]

    ranked = cm.rank_configs(functions, requested, results)
    by_config = {config: (matches, total) for config, matches, total in ranked}

    # Every candidate sees logo_fn's match (it's fixed at G8 regardless of the candidate's own G),
    # so G4 and G0 should score 1/2, not 0/2 -- the bug this regression test guards against.
    assert by_config[g8] == (2, 2)
    assert by_config[g4] == (1, 2)
    assert by_config[g0] == (1, 2)
    # Ranked most-matches-first.
    assert ranked[0][0] == g8


def test_rank_configs_overlay_fixed_g0_credited_to_every_candidate():
    """The r1 review's own repro shape: one main function matching G8/G4/G0, one overlay function
    (always fixed G0) matching. All three candidates should rank 2/2, not skew towards G0."""
    main_fn = cm.CorpusFunction(name="main_fn", unit="main", symbol="main_fn", addr=0, size=4,
                                 fixed_g=None, tags=(), source=Path("/dev/null"))
    ovl_fn = cm.CorpusFunction(name="ovl_fn", unit="st00", symbol="ovl_fn", addr=0, size=4,
                                fixed_g=0, tags=(), source=Path("/dev/null"))
    functions = [main_fn, ovl_fn]

    g8 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True)
    g4 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=4, unsigned_char=True)
    g0 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=0, unsigned_char=True)
    requested = [g8, g4, g0]

    results = [
        _cell("main_fn", "main", g8, "match"),
        _cell("main_fn", "main", g4, "match"),
        _cell("main_fn", "main", g0, "match"),
        _cell("ovl_fn", "st00", g0, "match"),
    ]

    ranked = cm.rank_configs(functions, requested, results)
    by_config = {config: (matches, total) for config, matches, total in ranked}
    assert by_config[g8] == (2, 2)
    assert by_config[g4] == (2, 2)
    assert by_config[g0] == (2, 2)


def test_rank_configs_over_the_committed_seed_corpus():
    """print_summary/rank_configs against the real, committed corpus.yaml (main entries plus,
    since batch 3, overlay entries and, since batch 4, LOGO entries, which only ever have a cell
    under their own fixed G)."""
    functions = cm.load_corpus(cm.CORPUS_MANIFEST)
    g8 = cm.Config(cc1="2.7.2-psx", aspsx="2.56", g=8, unsigned_char=True)
    results = [
        _cell(f.name, f.unit, g8 if f.fixed_g is None else dataclasses.replace(g8, g=f.fixed_g),
              "match")
        for f in functions
    ]
    ranked = cm.rank_configs(functions, [g8], results)
    assert ranked == [(g8, len(functions), len(functions))]


# --------------------------------------------------------------------------------------------
# build_diff_rows -- r1 review finding 2: alignment must survive zero-word runs, and a
# relocation after such a run must annotate its actual instruction.
# --------------------------------------------------------------------------------------------


def _fake_line(addr, word):
    return f"{addr:8x}:\t{word:08x} \tfake"


def test_build_diff_rows_zero_run_keeps_offsets_aligned():
    # Six words: a real instruction, four interior zero words, then a real instruction -- the
    # exact shape review finding 2's repro used (0x1000 and 0x1014 with 4 zero words between).
    target_lines = [_fake_line(0x1000 + i * 4, w) for i, w in enumerate([0x03e00008, 0, 0, 0, 0, 0x03e00008])]
    compiled_lines = [_fake_line(0x1000 + i * 4, w) for i, w in enumerate([0x03e00008, 0, 0, 0, 0, 0x03e00008])]
    rows = cm.build_diff_rows(target_lines, compiled_lines, masked_by_word={})
    assert len(rows) == 6
    for i, (t, c, marker) in enumerate(rows):
        assert t == target_lines[i]
        assert c == compiled_lines[i]
        assert marker == ""


def test_build_diff_rows_annotates_reloc_after_zero_run_on_its_actual_instruction():
    # A relocation at byte offset 0x14 (word index 5), preceded by four zero words (indices 1-4).
    # Before the -z fix, plain objdump would have collapsed those zero words behind one "..."
    # line, shifting every later index and pointing the annotation at the wrong row.
    lines = [_fake_line(0x1000 + i * 4, w) for i, w in enumerate([0x03e00008, 0, 0, 0, 0, 0x3c020000])]
    masked_by_word = {0x14: ["R_MIPS_HI16"]}
    rows = cm.build_diff_rows(lines, lines, masked_by_word)
    assert len(rows) == 6
    for i, (_t, _c, marker) in enumerate(rows):
        if i == 5:
            assert "R_MIPS_HI16" in marker
        else:
            assert marker == ""


def test_build_diff_rows_handles_different_length_sides():
    target_lines = [_fake_line(0x1000 + i * 4, w) for i, w in enumerate([0x03e00008, 0, 0, 0x3c020000])]
    compiled_lines = [_fake_line(0x1000 + i * 4, w) for i, w in enumerate([0x03e00008, 0x3c020000])]
    masked_by_word = {0xC: ["R_MIPS_HI16"]}  # only present in the (longer) target side
    rows = cm.build_diff_rows(target_lines, compiled_lines, masked_by_word)
    assert len(rows) == 4
    # Shorter (compiled) side pads with "" past its own end, target keeps its real lines.
    assert rows[2] == (target_lines[2], "", "")
    assert rows[3][0] == target_lines[3]
    assert rows[3][1] == ""
    assert "R_MIPS_HI16" in rows[3][2]


def test_build_diff_rows_compiled_longer_than_target():
    target_lines = [_fake_line(0x1000, 0x03e00008)]
    compiled_lines = [_fake_line(0x1000, 0x03e00008), _fake_line(0x1004, 0)]
    rows = cm.build_diff_rows(target_lines, compiled_lines, masked_by_word={})
    assert len(rows) == 2
    assert rows[1][0] == ""
    assert rows[1][1] == compiled_lines[1]


@pytest.mark.skipif(not HAVE_OBJDUMP, reason="mipsel-linux-gnu-objdump not on PATH")
def test_objdump_lines_preserves_zero_word_runs():
    # Same made-up 6-word buffer as the review's repro: a real instruction, four zero words, then
    # a real instruction. Without -z, objdump collapses interior zero words behind "..." (which
    # the ":\t" filter then drops), losing 3-4 of the 6 lines.
    words = [0x03e00008, 0, 0, 0, 0, 0x03e00008]
    raw = b"".join(w.to_bytes(4, "little") for w in words)
    lines = cm._objdump_lines(raw, 0x1000)
    assert len(lines) == len(words)
    for i, line in enumerate(lines):
        assert line.strip().startswith(f"{0x1000 + i * 4:x}:")
