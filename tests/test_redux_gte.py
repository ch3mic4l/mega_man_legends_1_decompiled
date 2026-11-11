"""tools/pc/gte_vectors.py, tools/pc/redux_gte.py and the guest tools/pc/redux/gte_player.S, with no Redux: the vector plan, the
stream, the classes and the acknowledged list, and the guest run on a small R3000 interpreter with a toy COP2 (an oracle written
here, independent of src/pc/gte/). The replay program (`pc_gtetest --replay`) is built straight from the sources, as
tests/test_pc_gpusoft.py builds its exporter."""
import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import gte_vectors as gv  # noqa: E402
import psxexe  # noqa: E402
import jobs  # noqa: E402  (the shared cap, tools/pc/jobs.py)
import redux_gte as rg  # noqa: E402

needs_mips = pytest.mark.skipif(shutil.which("mipsel-linux-gnu-as") is None or shutil.which("mipsel-linux-gnu-ld") is None,
                                reason="needs the MIPS binutils")
needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None or shutil.which("ar") is None, reason="needs the host gcc and ar")


# --- the vectors -----------------------------------------------------------------------------------------------------

def test_instruction_encodings_are_the_mips_ones():
    assert gv.mtc2(9) == 0x48884800                       # mtc2 $t0, $9
    assert gv.ctc2(31) == 0x48C8F800                      # ctc2 $t0, $31
    assert gv.mfc2(12) == 0x48096000                      # mfc2 $t1, $12
    assert gv.cfc2(31) == 0x4849F800                      # cfc2 $t1, $31
    assert gv.lwc2(15) == 0xC8AF0000                      # lwc2 $15, 0($a1)
    assert gv.swc2(15) == 0xE8AF0000                      # swc2 $15, 0($a1)
    assert gv.cop2(gv.command_word(0x01, sf=1)) == 0x4A080001
    assert gv.cop2(gv.command_word(0x12, sf=1, lm=1, mx=2, v=3, cv=1)) == 0x4A000000 | 1 << 19 | 1 << 10 | 2 << 17 | 3 << 15 | 1 << 13 | 0x12


def test_decode_round_trips_every_kind():
    for n in range(32):
        assert gv.decode(gv.mtc2(n)) == ("mtc2", n) and gv.decode(gv.ctc2(n)) == ("ctc2", n)
        assert gv.decode(gv.mfc2(n)) == ("mfc2", n) and gv.decode(gv.cfc2(n)) == ("cfc2", n)
        assert gv.decode(gv.lwc2(n)) == ("lwc2", n) and gv.decode(gv.swc2(n)) == ("swc2", n)
    assert gv.decode(gv.cop2(0x1FFFFFF)) == ("cmd", 63)
    assert [gv.is_read(i) for i in (gv.mfc2(1), gv.cfc2(1), gv.swc2(1), gv.mtc2(1), gv.ctc2(1), gv.lwc2(1), gv.cop2(1))] == \
        [True, True, True, False, False, False, False]
    for bad in (0, 0x8C000000, 0x48200000):               # a nop, an lw, a COP2 move with rs = 1
        with pytest.raises(ValueError):
            gv.decode(bad)


def test_names_cover_all_64_registers():
    assert len(gv.REG_NAMES) == 64 and len(set(gv.REG_NAMES)) == 64
    assert gv.DATA_NAMES[15] == "SXYP" and gv.CTRL_NAMES[31] == "FLAG" and gv.CTRL_NAMES[26] == "H"
    assert gv.reg_name("mfc2", 8) == "IR0" and gv.reg_name("cfc2", 8) == "L11L12" and gv.reg_name("cmd", 1) == "cmd"


def test_the_game_words_decode_as_named_commands_with_their_fields():
    assert len(gv.GAME_WORDS) == len(set(gv.GAME_WORDS)) == 28
    for w in gv.GAME_WORDS:
        assert w >> 25 == 0x25 and (w & 63) in gv.COMMANDS, hex(w)
    mvmva = [w for w in gv.GAME_WORDS if w & 63 == 0x12]
    assert len(mvmva) == 6
    assert gv.cmd_family(gv.GAME_WORDS[0]) == "RTPS"


def test_there_are_42_unnamed_numbers_and_00h_is_one():
    assert len(gv.UNNAMED) == 42 and 0 in gv.UNNAMED and len(gv.COMMANDS) == 22
    assert gv.cmd_family(0) == "UNNAMED" and gv.cmd_family(0x3C) == "UNNAMED"


def test_the_stream_is_deterministic_and_seeded():
    a = gv.vectors(1, 400)
    assert gv.stream_sha1(a) == gv.stream_sha1(gv.vectors(1, 400))
    assert gv.stream_sha1(a) != gv.stream_sha1(gv.vectors(2, 400))
    assert [v.family for v in a] == [v.family for v in gv.vectors(1, 400)]


def test_a_vector_is_independent_of_the_count_it_was_made_for():
    """Vector i of a plan depends on the seed and i only, so a smaller run is a prefix of a larger one's plans."""
    small = {v.desc: pack for v, pack in ((v, gv.pack_ops(v.ops)) for v in gv.vectors(1, 300) if v.family == "RTPS")}
    big = {v.desc: pack for v, pack in ((v, gv.pack_ops(v.ops)) for v in gv.vectors(1, 3000) if v.family == "RTPS")}
    common = [d for d in small if d in big and small[d] == big[d]]
    assert common


def test_every_vector_decodes_and_its_segments_add_up():
    for v in gv.vectors(3, 600):
        assert sum(v.segs) == len(v.ops) and v.family in gv.FAMILIES
        for insn, value in v.ops:
            gv.decode(insn)
            assert 0 <= value <= 0xFFFFFFFF
        a, b, c, d = v.segs
        if v.family != "POWERON":
            assert b == 64 and d == 64 and a == 5 + 28 + 32
            assert [gv.decode(i)[0] for i, _ in v.ops[:5]] == ["mtc2", "mtc2", "mtc2", "ctc2", "cmd"]
            assert [gv.decode(i)[0] for i, _ in v.ops[a:a + 64]] == ["mfc2"] * 32 + ["cfc2"] * 32


def test_the_load_writes_every_writable_register_in_the_documented_order():
    st = gv.State(list(range(100, 132)), list(range(200, 232)))
    ops = gv.load_ops(st)
    kinds = [gv.decode(i) for i, _ in ops]
    assert [n for k, n in kinds if k == "mtc2"] == [n for n in range(32) if n not in (15, 28, 29, 31)]
    assert [n for k, n in kinds if k == "ctc2"] == list(range(32))                   # FLAG last
    assert dict((gv.decode(i)[1], v) for i, v in ops if gv.decode(i)[0] == "mtc2")[8] == 108


def test_the_prelude_puts_otz_in_place_with_avsz3():
    st = gv.State()
    st.data[7] = 0x1234
    ops = gv.prelude_ops(st)
    assert [(gv.decode(i), v) for i, v in ops] == [(("mtc2", 17), 0), (("mtc2", 18), 0), (("mtc2", 19), 0x1234), (("ctc2", 29), 0x1000),
                                                    (("cmd", 0x2D), 0)]


def test_the_plan_covers_every_command_word_every_variant_and_every_unnamed_number():
    vecs = gv.vectors(1, 60000)
    assert len(vecs) >= 50000
    fams = {}
    for v in vecs:
        fams[v.family] = fams.get(v.family, 0) + 1
    for name in gv.COMMANDS.values():
        assert fams[name] >= 1000, name
    assert fams["REGS"] >= 5000 and fams["UNNAMED"] >= 1000 and fams["POWERON"] == 1
    words, grid, unnamed = set(), set(), set()
    for v in vecs:
        a, b, c, d = v.segs
        for insn, _ in v.ops[a + b:a + b + c]:
            kind, n = gv.decode(insn)
            if kind == "cmd":
                w = insn & 0x1FFFFFF
                words.add(insn)
                if n == 0x12 and "ignored" not in v.desc and "game" not in v.desc and v.family == "MVMVA":
                    grid.add((insn >> 19 & 1, insn >> 10 & 1, insn >> 17 & 3, insn >> 15 & 3, insn >> 13 & 3))
                if n in gv.UNNAMED:
                    unnamed.add(n)
                assert w >= 0
    assert set(gv.GAME_WORDS) <= words
    assert len(grid) == 256
    assert unnamed == set(gv.UNNAMED)


def test_plan_counts_add_up_to_the_request():
    for n in (100, 777, 60000):
        assert sum(gv.plan_counts(n).values()) == n


def test_only_filters_by_family():
    vecs = gv.vectors(1, 500, ["RTPS"])
    assert vecs and {v.family for v in vecs} == {"RTPS"}
    assert [v.family for v in gv.vectors(1, 500, ["POWERON"])] == ["POWERON"]


def test_aimed_rtp_vectors_put_the_depth_where_asked():
    """aim_rtp sets TRZ so that (TRZ * 4096 + dot) >> 12 is the chosen depth, whatever the dot product is."""
    import random
    rng = random.Random(5)
    for _ in range(200):
        st = gv.sample_state(rng, "log")
        gv.aim_rtp(rng, st, 0, 0)
        rows = gv.matrix_rows(st, 0)
        vec = gv.vertex(st, 0)
        z = (gv.s32(st.ctrl[gv.C["TRZ"]]) * 4096 + sum(rows[2][c] * vec[c] for c in range(3))) >> 12
        assert z in {0, 1, 2, 3, 0x100, 0x1000, 0x7FFF, 0xFFFF, 0x10000, -1} or 1 <= z < 0x10000


def test_sampled_states_are_canonical_where_the_registers_are():
    import random
    rng = random.Random(9)
    for _ in range(100):
        st = gv.sample_state(rng, "typ")
        for n in gv.LOAD_DATA:
            if gv.DATA_KIND[n] == "u16":
                assert st.data[n] <= 0xFFFF or True                  # a dirty upper half is allowed (3 %), never beyond 32 bits
            assert 0 <= st.data[n] <= 0xFFFFFFFF
        assert st.data[15] == st.data[28] == st.data[29] == st.data[31] == 0               # derived registers are never in a state


def test_ops_pack_and_unpack():
    ops = [(gv.mtc2(3), 0xFFFFFFFF), (gv.cop2(1), 0), (gv.swc2(9), 5)]
    assert gv.unpack_ops(gv.pack_ops(ops)) == ops
    assert len(gv.pack_ops(ops)) == 24


# --- the stream and the batches ----------------------------------------------------------------------------------------

def test_pack_lays_vectors_end_to_end_and_batches_never_split_one():
    vecs = gv.vectors(1, 300)
    pack = rg.Pack(iter(vecs))
    assert pack.total == sum(len(v.ops) for v in vecs) and len(pack.data) == 8 * pack.total
    assert pack.starts[1] == len(vecs[0].ops) and pack.ops(3) == vecs[3].ops
    batches = rg.make_batches(pack, 5000)
    assert sum(n for _, n in batches) == pack.total and all(n <= 5000 for _, n in batches)
    first = 0
    for start, n in batches:
        assert start == first
        assert start in pack.starts and start + n == pack.total or (start + n) in pack.starts
        first = start + n
    with pytest.raises(ValueError):
        rg.make_batches(pack, 100)


def test_plan_and_symbols_lua():
    text = rg.plan_lua("/x/pack.bin", "/x/out", [(0, 10), (10, 7)])
    assert text == 'return { pack="/x/pack.bin", out="/x/out", batches={{off=0, ops=10}, {off=80, ops=7}} }\n'
    assert rg.syms_lua({"b": 2, "a": 0x80010000}) == "-- generated by tools/pc/redux_gte.py\nreturn { a=0x80010000, b=0x00000002 }\n"


# --- classes ---------------------------------------------------------------------------------------------------------------

def test_signatures():
    assert rg.signatures("FLAG", 0x80000000, 0x80002000) == ["bit 13"]
    assert rg.signatures("FLAG", 0x0, 0x81000000) == ["bit 24", "bit 31"]
    assert rg.signatures("IR1", 5, 6) == ["off-by-1"]
    assert rg.signature("IR1", 5, 6) == "off-by-1" and rg.signature("MAC1", 0xFFFFFFFF, 0) == "off-by-1"
    assert rg.signature("IR1", 0x00010005, 0x00020005) == "high16"
    assert rg.signature("IR1", 0x00010005, 0x00010006 + 8) == "low16"
    assert rg.signature("IR1", 1, 0x12345678) == "differs"


def make_pack(vecs):
    return rg.Pack(iter(vecs))


def toy_vectors():
    st = gv.State()
    a = gv.std_vector("RTPS", "toy a", st, [(gv.cop2(1), 0), (gv.mfc2(9), 0)])
    b = gv.std_vector("NCLIP", "toy b", st, [(gv.cop2(6), 0)])
    c = gv.std_vector("NCLIP", "toy c", st, [(gv.cop2(6), 0)])
    return [a, b, c]


def words(pack, fill=0):
    return bytearray(struct.pack("<I", fill) * pack.total)


def at(pack, vec, seg, k):
    """The index (in operations of the stream) of the k-th operation of segment `seg` (load / pre / script / post) of vector `vec`."""
    a, b, c, d = pack.vecs[vec].segs
    return pack.starts[vec] + {"load": 0, "pre": a, "script": a + b, "post": a + b + c}[seg] + k


def put(buf, pack, vec, seg, k, value):
    struct.pack_into("<I", buf, 4 * at(pack, vec, seg, k), value)


def reg(name):
    return gv.REG_NAMES.index(name)


def test_classify_names_vector_segment_register_and_signature():
    pack = make_pack(toy_vectors())
    ours, theirs = words(pack), words(pack)
    put(theirs, pack, 0, "script", 1, 7)                                 # the script's MFC2 IR1: only the low half differs: low16
    put(ours, pack, 1, "post", reg("FLAG"), 0x80000000)                  # post FLAG: bit 12 only
    put(theirs, pack, 1, "post", reg("FLAG"), 0x80001000)
    put(ours, pack, 2, "pre", reg("IR1"), 2)                             # pre IR1: 2 against 3
    put(theirs, pack, 2, "pre", reg("IR1"), 3)
    classes, per_vec = rg.classify(pack, bytes(ours), bytes(theirs))
    assert set(classes) == {"RTPS op:IR1 low16", "NCLIP post:FLAG bit 12", "NCLIP pre:IR1 off-by-1"}
    assert per_vec == {0: ["RTPS op:IR1 low16"], 1: ["NCLIP post:FLAG bit 12"], 2: ["NCLIP pre:IR1 off-by-1"]}
    c = classes["NCLIP post:FLAG bit 12"]
    a, b, n, d = pack.vecs[1].segs
    assert c.count == 1 and c.first == (1, a + b + n + reg("FLAG"), 0x80000000, 0x80001000)
    assert "vector #1" in rg.describe_example(pack, c) and "FLAG ours 0x80000000 Redux 0x80001000" in rg.describe_example(pack, c)


def test_classify_flag_makes_one_class_per_differing_bit_and_a_vector_counts_once_per_class():
    pack = make_pack(toy_vectors()[1:2])
    ours, theirs = words(pack), words(pack)
    put(theirs, pack, 0, "post", reg("FLAG"), 0x81000000 | 1 << 13)     # bits 31, 24 and 13
    for name in ("IR1", "IR2"):
        put(theirs, pack, 0, "post", reg(name), 1)
    classes, per_vec = rg.classify(pack, bytes(ours), bytes(theirs))
    assert sorted(classes) == ["NCLIP post:FLAG bit 13", "NCLIP post:FLAG bit 24", "NCLIP post:FLAG bit 31",
                               "NCLIP post:IR1 off-by-1", "NCLIP post:IR2 off-by-1"]
    assert all(c.count == 1 for c in classes.values()) and len(per_vec[0]) == 5


def test_matching_results_make_no_class():
    pack = make_pack(toy_vectors())
    assert rg.classify(pack, bytes(words(pack, 5)), bytes(words(pack, 5))) == ({}, {})


# --- the acknowledged list -----------------------------------------------------------------------------------------------

GOOD = """classes:
  "RTPS post:FLAG bit 13":
    spec: "psx-spx says so"
    note: "Redux does otherwise"
    count: 3
  "UNNAMED op:cmd off-by-1":
    spec: "psx-spx: N/A"
    note: "Redux fires ReservedInstruction"
    count: 1800
"""


def write(tmp_path, text):
    p = tmp_path / "ack.yaml"
    p.write_text(text)
    return p


def test_the_acknowledged_list_loads(tmp_path):
    acks = rg.load_acknowledged(write(tmp_path, GOOD))
    assert set(acks) == {"RTPS post:FLAG bit 13", "UNNAMED op:cmd off-by-1"} and acks["UNNAMED op:cmd off-by-1"].count == 1800
    assert rg.load_acknowledged(write(tmp_path, "classes: {}\n")) == {}


@pytest.mark.parametrize("text", [
    "classes: []\n", "other: 1\n", "classes:\n  a: 1\n", "classes:\n  \"RTPS post:FLAG bit 13\": 3\n",
    GOOD.replace("count: 3", "count: 0"), GOOD.replace("count: 3", "count: true"), GOOD.replace("count: 3", "count: x"),
    GOOD.replace("spec: \"psx-spx says so\"", "spec: \"\""), GOOD.replace("note: \"Redux does otherwise\"", "extra: 1"),
    GOOD.replace("RTPS post:FLAG bit 13", "NOSUCH post:FLAG bit 13"), GOOD.replace("RTPS post:FLAG bit 13", "RTPS post:NOREG differs"),
    GOOD.replace("RTPS post:FLAG bit 13", "RTPS mid:FLAG bit 13"), GOOD.replace("RTPS post:FLAG bit 13", "RTPS post:FLAG whatever"),
    "classes:\n  \"RTPS post:IR1 differs\": &a\n    spec: x\n    note: y\n    count: 1\n",
    GOOD + GOOD.split("classes:\n")[1].split("  \"UNNAMED")[0],
])
def test_a_malformed_acknowledged_list_is_a_setup_error(tmp_path, text):
    with pytest.raises(rg.SetupError):
        rg.load_acknowledged(write(tmp_path, text))


def test_a_missing_acknowledged_list_is_a_setup_error(tmp_path):
    with pytest.raises(rg.SetupError):
        rg.load_acknowledged(tmp_path / "nope.yaml")


def post(pack, vec, regnum, ours, theirs, o, t):
    put(o, pack, vec, "post", regnum, ours)
    put(t, pack, vec, "post", regnum, theirs)


NCLIP_ACK = """classes:
  "NCLIP post:IR1 off-by-1":
    spec: "s"
    note: "n"
    count: 2
"""


def test_judging_match_ack_diff_and_changed_counts(tmp_path):
    def two(pack, o, t):
        post(pack, 1, 9, 0, 1, o, t)
        post(pack, 2, 9, 0, 1, o, t)
    lines, status = rg.judge(*judged_args(tmp_path, two, NCLIP_ACK))
    assert any(ln.startswith("MATCH  RTPS (1 vectors)") for ln in lines)
    assert any(ln.startswith("ACK    NCLIP post:IR1 off-by-1: 2 vectors") for ln in lines)
    assert status == {1: "ack", 2: "ack"}

    def one(pack, o, t):
        post(pack, 1, 9, 0, 1, o, t)
    lines, status = rg.judge(*judged_args(tmp_path, one, NCLIP_ACK))
    assert any(ln.startswith("DIFF   NCLIP post:IR1 off-by-1: 1 vectors") and "count changed: listed 2, now 1" in ln for ln in lines)
    assert status == {1: "unexpected"}
    lines, status = rg.judge(*judged_args(tmp_path, one, NCLIP_ACK, check_counts=False))
    assert any(ln.startswith("ACK    NCLIP post:IR1") for ln in lines) and status == {1: "ack"}

    def other(pack, o, t):
        post(pack, 1, 10, 0, 5, o, t)
    lines, status = rg.judge(*judged_args(tmp_path, other, NCLIP_ACK))
    assert any(ln.startswith("DIFF   NCLIP post:IR2 low16") for ln in lines)
    assert any(ln.startswith("note:  NCLIP post:IR1 off-by-1 is in the acknowledged list") for ln in lines)
    assert status == {1: "unexpected"}


def judged_args(tmp_path, fn, ack_text, check_counts=True):
    pack = make_pack(toy_vectors())
    ours, theirs = words(pack), words(pack)
    fn(pack, ours, theirs)
    classes, per_vec = rg.classify(pack, bytes(ours), bytes(theirs))
    return pack, classes, per_vec, rg.load_acknowledged(write(tmp_path, ack_text)), check_counts, {v.family for v in pack.vecs}


def test_a_vector_with_an_acknowledged_and_an_unlisted_class_is_unexpected(tmp_path):
    def both(pack, o, t):
        post(pack, 1, 9, 0, 1, o, t)
        post(pack, 1, 10, 0, 5, o, t)
        post(pack, 2, 9, 0, 1, o, t)
    lines, status = rg.judge(*judged_args(tmp_path, both, NCLIP_ACK))
    assert status == {1: "unexpected", 2: "ack"}


def test_the_shipped_acknowledged_list_is_valid():
    acks = rg.load_acknowledged(rg.ACK_FILE)
    for key in acks:
        assert rg.valid_class_key(key)


# --- the output paths --------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("outside", ["/tmp/x", "/", "relative-outside"])
def test_outputs_must_lie_under_build(outside):
    with pytest.raises(rg.SetupError):
        rg.rv.under_build(outside, "--out")


def test_main_rejects_an_output_outside_build_before_anything_runs(capsys):
    assert rg.main(["--out", "/tmp/gte-out"]) == 2
    assert "setup error" in capsys.readouterr().err


def test_main_rejects_a_bad_acknowledged_list_before_redux_starts(tmp_path, capsys):
    bad = tmp_path / "bad.yaml"
    bad.write_text("classes: 3\n")
    assert rg.main(["--acknowledged", str(bad)]) == 2
    assert "setup error" in capsys.readouterr().err


# --- the replay program ------------------------------------------------------------------------------------------------

class BuildFailed(AssertionError):
    pass


def build_stage(cmd, **kw):
    """One stage of the replay build: a nonzero exit is a failure of the test (never a skip), with the command and its output."""
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise BuildFailed("replay build stage failed (exit %d): %s\n%s%s" % (r.returncode, " ".join(cmd), r.stdout[-2000:], r.stderr[-2000:]))
    return r


def build_replay(d, cc="gcc", ar="ar", cflags=(), ldflags=(), lib_args=()):
    """Builds pc_gtetest's replay program from the sources, as the real build does (tools/pc/configure_pc.py): the runtime sources in an
    archive, so only the members the program needs are linked (missing.c, which wants the generated stub table, stays out), compiled with
    PC_FLAGS + OWN_WARN + RUNTIME_INCLUDES and linked with LINK_FLAGS + the arena linker script. The keyword parameters are the seam of the
    failure tests (another compiler, a bad flag, a bad archiver argument)."""
    import configure_pc
    runtime = [ROOT / s for s in configure_pc.pc_sources(ROOT)[1]]
    incs = ["-I" + str(ROOT / i[2:]) for i in configure_pc.RUNTIME_INCLUDES]
    # cd_image.c is a runtime archive member; use its bundled CHD header as the real build does.
    flags = configure_pc.PC_FLAGS + configure_pc.OWN_WARN + incs + ["-I" + str(ROOT / "tools/libchdr/include")] + list(cflags)
    exe = d / "pc_gtetest"
    objs = d / "obj"
    objs.mkdir(exist_ok=True)
    build_stage([cc, "-c"] + flags + [str(s) for s in runtime] + [str(ROOT / "src/pc/gtetest/gtetest.c"), str(ROOT / "src/pc/gtetest/replay.c")], cwd=objs)
    lib = d / "libpcrt.a"
    members = sorted(str(o) for o in objs.glob("*.o") if o.name not in ("gtetest.o", "replay.o"))
    build_stage([ar, "rcs"] + list(lib_args) + [str(lib)] + members)
    build_stage([cc] + configure_pc.LINK_FLAGS + [str(objs / "gtetest.o"), str(objs / "replay.o"), str(lib), "-T", str(ROOT / "src/pc/runtime/arena.ld"), "-lm"]
                + list(ldflags) + ["-o", str(exe)])
    return exe


@pytest.fixture(scope="module")
def replay(tmp_path_factory):
    # only a missing tool skips: any failing stage of the build fails the test, with the command and its output
    missing = [t for t in ("gcc", "ar") if shutil.which(t) is None]
    if missing:
        pytest.skip("needs the host " + " and ".join(missing))
    return build_replay(tmp_path_factory.mktemp("replay"))


@needs_gcc
@pytest.mark.parametrize("stage, kw, what", [
    ("compile", dict(cflags=["-include", "no_such_header.h"]), "no_such_header.h"),
    ("archive", dict(lib_args=["--no-such-ar-option"]), "no-such-ar-option"),
    ("link", dict(ldflags=["-Wl,--require-defined=no_such_runtime_symbol"]), "no_such_runtime_symbol"),
])
def test_a_failing_build_stage_fails_the_build_never_skips(tmp_path, stage, kw, what):
    """The replay fixture skips only for a missing tool: a failed compile, archive or link raises, with the command and its output."""
    with pytest.raises(BuildFailed) as e:
        build_replay(tmp_path, **kw)
    assert what in str(e.value) and "exit" in str(e.value)


def run_replay(exe, tmp_path, ops):
    i, o = tmp_path / "in.bin", tmp_path / "out.bin"
    i.write_bytes(gv.pack_ops(ops))
    r = subprocess.run([str(exe), "--replay", str(i), str(o)], capture_output=True, text=True)
    return r, (list(struct.unpack(f"<{o.stat().st_size // 4}I", o.read_bytes())) if o.exists() else None)


@needs_gcc
def test_the_replay_does_the_register_access_path(replay, tmp_path):
    ops = [(gv.mtc2(9), 0x12348001), (gv.mfc2(9), 0),                       # IR1 is 16 bits, read back sign-extended
           (gv.ctc2(31), 0xFFFFFFFF), (gv.cfc2(31), 0),                      # FLAG: write mask and bit 31
           (gv.mtc2(30), 0x00010000), (gv.mfc2(31), 0),                      # LZCS / LZCR
           (gv.lwc2(12), 0x00020001), (gv.swc2(12), 0), (gv.mfc2(15), 0),
           (gv.cop2(gv.command_word(0x28, sf=1)), 0)]                        # SQR: result 0
    r, out = run_replay(replay, tmp_path, ops)
    assert r.returncode == 0, r.stderr
    assert out == [0, 0xFFFF8001, 0, 0xFFFFF000, 0, 15, 0, 0x00020001, 0, 0]   # LWC2 12 is SXY0: SXYP reads SXY2 = 0


@needs_gcc
def test_the_replay_rejects_a_bad_stream(replay, tmp_path):
    p = tmp_path / "in.bin"
    p.write_bytes(b"\0" * 12)
    r = subprocess.run([str(replay), "--replay", str(p), str(tmp_path / "o")], capture_output=True, text=True)
    assert r.returncode == 2
    p.write_bytes(struct.pack("<II", 0x8C000000, 0))
    r = subprocess.run([str(replay), "--replay", str(p), str(tmp_path / "o")], capture_output=True, text=True)
    assert r.returncode == 2 and "unknown instruction" in r.stderr
    r = subprocess.run([str(replay), "--replay", str(tmp_path / "missing"), str(tmp_path / "o")], capture_output=True, text=True)
    assert r.returncode == 2
    r = subprocess.run([str(replay), "--bogus"], capture_output=True, text=True)
    assert r.returncode == 2


@needs_gcc
def test_the_whole_default_plan_replays_without_error(replay, tmp_path):
    pack = rg.Pack(gv.generate(1, 3000))
    (tmp_path / "v.bin").write_bytes(pack.data)
    r = subprocess.run([str(replay), "--replay", str(tmp_path / "v.bin"), str(tmp_path / "o.bin")], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    assert (tmp_path / "o.bin").stat().st_size == 4 * pack.total


# --- the guest, on a small R3000 with a toy COP2 -------------------------------------------------------------------------------

class ToyGte:
    """A COP2 of the simplest kind, written here as the oracle of the guest's mechanics: 32 data and 32 control registers that
    store what they are given, SWC2 / LWC2 as MFC2 / MTC2, a command adds its low 6 bits to data register 24; command numbers in
    `reserved` raise a ReservedInstruction exception."""
    reserved = {0x00, 0x3C}

    def __init__(self):
        self.d, self.c = [0] * 32, [0] * 32

    def apply(self, insn, value):
        """The oracle: the result word of one operation, as the guest should store it (a command: 0)."""
        kind, n = gv.decode(insn)
        if kind == "mtc2":
            self.d[n] = value
        elif kind == "ctc2":
            self.c[n] = value
        elif kind == "mfc2":
            return self.d[n]
        elif kind == "cfc2":
            return self.c[n]
        elif kind == "lwc2":
            self.d[n] = value
        elif kind == "swc2":
            return self.d[n]
        else:
            if n in self.reserved:
                return 1
            self.d[24] = (self.d[24] + n) & 0xFFFFFFFF
        return 0


class Cpu:
    """The R3000 subset gte_player.S uses (branch delay slots yes, load delay no), RAM, COP0 Status / EPC, the toy COP2, exceptions."""

    def __init__(self):
        self.r, self.pc, self.npc = [0] * 32, 0, 4
        self.ram = bytearray(0x200000)
        self.mv = memoryview(self.ram).cast("I")
        self.cop0 = {12: 0, 14: 0}
        self.gte = ToyGte()
        self.steps = 0
        self.exceptions = 0

    def load(self, addr, data):
        o = addr & 0x1FFFFF
        self.ram[o:o + len(data)] = data

    def word(self, addr):
        return self.mv[(addr & 0x1FFFFF) >> 2]

    def put(self, addr, value):
        self.mv[(addr & 0x1FFFFF) >> 2] = value & 0xFFFFFFFF

    def exception(self, pc):
        self.exceptions += 1
        self.cop0[14] = pc
        return 0x80000080

    def run_to(self, stop, limit=20_000_000):
        r = self.r
        pc, npc = self.pc, self.npc
        for n in range(limit):
            if pc == stop and n:
                self.pc, self.npc = pc, npc
                return
            self.steps += 1
            ins = self.word(pc)
            op, rs, rt = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31
            imm = ins & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            after = npc + 4
            if op == 0:
                fn, rd, sh = ins & 63, (ins >> 11) & 31, (ins >> 6) & 31
                v = None
                if fn == 0:
                    v = (r[rt] << sh) & 0xFFFFFFFF
                elif fn == 2:
                    v = r[rt] >> sh
                elif fn == 8:
                    after = r[rs]
                elif fn == 9:
                    v = pc + 8
                    after = r[rs]
                elif fn == 0x21:
                    v = (r[rs] + r[rt]) & 0xFFFFFFFF
                elif fn == 0x23:
                    v = (r[rs] - r[rt]) & 0xFFFFFFFF
                elif fn == 0x24:
                    v = r[rs] & r[rt]
                elif fn == 0x25:
                    v = r[rs] | r[rt]
                else:
                    raise AssertionError(f"R-type function {fn:#x} at 0x{pc:08x}")
                if v is not None and rd:
                    r[rd] = v
            elif op in (4, 5):
                taken = (r[rs] == r[rt]) == (op == 4)
                if taken:
                    after = pc + 4 + (simm << 2)
            elif op == 9:
                if rt:
                    r[rt] = (r[rs] + simm) & 0xFFFFFFFF
            elif op == 0xC:
                if rt:
                    r[rt] = r[rs] & imm
            elif op == 0xD:
                if rt:
                    r[rt] = r[rs] | imm
            elif op == 0xF:
                if rt:
                    r[rt] = imm << 16
            elif op == 0x23:
                a = (r[rs] + simm) & 0xFFFFFFFF
                assert not a & 3 and (a >> 28) in (8, 0xA), f"lw 0x{a:08x}"
                if rt:
                    r[rt] = self.word(a)
            elif op == 0x2B:
                a = (r[rs] + simm) & 0xFFFFFFFF
                assert not a & 3 and (a >> 28) in (8, 0xA), f"sw 0x{a:08x}"
                self.put(a, r[rt])
            elif op == 0x10:
                if ins & 0x02000000:
                    pass                                                   # rfe
                elif rs == 0:
                    if rt:
                        r[rt] = self.cop0[(ins >> 11) & 31]
                elif rs == 4:
                    self.cop0[(ins >> 11) & 31] = r[rt]
                else:
                    raise AssertionError(f"COP0 rs={rs} at 0x{pc:08x}")
            elif op == 0x12:
                assert self.cop0[12] & (1 << 30), "COP2 with CU2 clear"
                if ins & (1 << 25):
                    if (ins & 63) in self.gte.reserved:
                        pc = self.exception(pc)
                        npc = pc + 4
                        continue
                    self.gte.apply(ins, 0)
                else:
                    v = {0: lambda: self.gte.d[(ins >> 11) & 31], 2: lambda: self.gte.c[(ins >> 11) & 31]}.get(rs)
                    if v is not None:
                        if rt:
                            r[rt] = v()
                    else:
                        self.gte.apply(ins, r[rt])
            elif op in (0x32, 0x3A):
                a = (r[rs] + simm) & 0xFFFFFFFF
                if op == 0x32:
                    self.gte.d[rt] = self.word(a)
                else:
                    self.put(a, self.gte.d[rt])
            else:
                raise AssertionError(f"opcode {op:#x} at 0x{pc:08x}")
            pc, npc = npc, after
        raise AssertionError(f"no stop at 0x{stop:08x} after {limit} steps")


def play(tmp_path, ops, batches=None):
    """Runs the guest on `ops` (split in `batches`, default one) and plays Lua's part; returns (cpu, [result words], mailbox)."""
    exe, syms = rg.build_player(tmp_path)
    cpu = Cpu()
    cpu.load(0x80010000, exe.read_bytes()[psxexe.HEADER_SIZE:])
    cpu.pc, cpu.npc = 0x80010040, 0x80010044
    mb = syms["mailbox"]
    results = []
    cpu.run_to(syms["sync_point"])
    for chunk in (batches or [ops]):
        cpu.load(rg.IN_BUF, gv.pack_ops(chunk))
        cpu.put(mb + 0x0C, len(chunk))
        cpu.run_to(syms["sync_point"])
        assert cpu.word(mb + 0x10) == 0x600DF00D and cpu.word(mb + 0x14) == len(chunk)
        results += [cpu.word(rg.OUT_BUF + 4 * k) for k in range(len(chunk))]
    cpu.put(mb + 0x0C, 0)
    cpu.run_to(syms["finished_spin"])
    return cpu, results, mb


SCRIPT = [(gv.mtc2(9), 0x12345678), (gv.mfc2(9), 0), (gv.ctc2(31), 0xDEADBEEF), (gv.cfc2(31), 0), (gv.lwc2(7), 0xCAFE0001),
          (gv.mfc2(7), 0), (gv.swc2(7), 0), (gv.mtc2(12), 5), (gv.swc2(12), 0), (gv.cop2(gv.command_word(0x28)), 0),
          (gv.cop2(gv.command_word(0x3D, sf=1)), 0), (gv.mfc2(24), 0), (gv.cop2(0), 0), (gv.cop2(gv.command_word(0x3C)), 0),
          (gv.mfc2(24), 0)]


@needs_mips
def test_the_guest_builds_into_an_exe_with_the_symbols_lua_needs(tmp_path):
    exe, syms = rg.build_player(tmp_path)
    data = exe.read_bytes()
    h = psxexe.parse_header(data)
    assert h["t_addr"] == 0x80010000 and h["pc0"] == 0x80010040
    assert syms["mailbox"] == 0x80010000 and syms["in_buf"] == rg.IN_BUF and syms["out_buf"] == rg.OUT_BUF
    assert 0x80010040 < syms["sync_point"] < syms["finished_spin"] < 0x80010400
    payload = data[psxexe.HEADER_SIZE:]
    assert struct.unpack_from("<I", payload, 0)[0] == 0x50455447                      # "GTEP"
    assert rg.IN_BUF + 0x100000 <= rg.OUT_BUF and rg.OUT_BUF + 0x80000 <= 0x80100000 + 0x100000 and rg.OUT_BUF + 0x80000 <= rg.rv.STACK_TOP


@needs_mips
def test_the_guest_runs_each_operation_and_stores_its_result(tmp_path):
    cpu, results, mb = play(tmp_path, SCRIPT)
    oracle = ToyGte()
    want = [oracle.apply(i, v) for i, v in SCRIPT]
    assert results == [w for w in want]
    assert results[1] == 0x12345678 and results[3] == 0xDEADBEEF and results[6] == 0xCAFE0001 and results[8] == 5
    assert cpu.word(mb + 0x38) == 0                                 # no exception outside a command
    assert cpu.exceptions == 2 and cpu.word(mb + 0x34) == 2         # command 00h and 3Ch: the handler counted them, results are 1
    assert results[12] == 1 and results[13] == 1 and results[9] == 0 and results[10] == 0


@needs_mips
def test_the_guest_runs_batches_and_keeps_the_state_between_them(tmp_path):
    cpu, results, mb = play(tmp_path, SCRIPT, batches=[SCRIPT[:4], SCRIPT[4:9], SCRIPT[9:]])
    oracle = ToyGte()
    assert results == [oracle.apply(i, v) for i, v in SCRIPT]
    assert cpu.word(mb + 0x08) == 2                                 # three batches, the last index 2
    assert cpu.gte.d[24] == oracle.d[24]


@needs_mips
def test_the_guest_flags_an_exception_outside_a_command(tmp_path, monkeypatch):
    """A MTC2 that raises (here a toy that makes it do so) is not a valid run: mailbox +38h."""
    orig = Cpu.run_to

    class Raising(ToyGte):
        pass

    exe, syms = rg.build_player(tmp_path)
    cpu = Cpu()
    cpu.load(0x80010000, exe.read_bytes()[psxexe.HEADER_SIZE:])
    cpu.pc, cpu.npc = 0x80010040, 0x80010044
    mb = syms["mailbox"]
    cpu.run_to(syms["sync_point"])
    cpu.load(rg.IN_BUF, gv.pack_ops([(gv.mtc2(1), 7)]))
    cpu.put(mb + 0x0C, 1)
    # make the guest's exception counter move during the MTC2, as an exception inside it would
    real_apply = cpu.gte.apply

    def noisy(insn, value):
        cpu.put(mb + 0x34, cpu.word(mb + 0x34) + 1)
        return real_apply(insn, value)
    cpu.gte.apply = noisy
    cpu.run_to(syms["sync_point"])
    assert cpu.word(mb + 0x38) == 1
    assert orig is Cpu.run_to


# --- the class keys the classifier can emit ----------------------------------------------------------------------------------

@pytest.mark.parametrize("key", ["RTPS op:FLAG bit 31", "RTPS post:FLAG bit 0", "RTPS pre:IR1 high16", "UNNAMED op:cmd off-by-1",
                                 "REGS post:LZCR differs", "CHAIN op:MAC0 low16"])
def test_class_keys_the_classifier_can_emit_are_valid(key):
    assert rg.valid_class_key(key)


@pytest.mark.parametrize("key", [
    "RTPS post:FLAG bit 32",             # FLAG has bits 0..31
    "RTPS post:FLAG bit 99",
    "RTPS post:FLAG bit 07",             # not how the classifier writes a bit
    "RTPS post:FLAG off-by-1",           # FLAG classes are one per bit
    "RTPS op:FLAG differs",
    "RTPS post:IR1 bit 13",              # only FLAG has bit signatures
    "RTPS op:MAC0 bit 0",
    "UNNAMED pre:cmd off-by-1",          # a command's result exists only in a script
    "UNNAMED post:cmd differs",
    "UNNAMED op:cmd bit 3",
    "RTPS load:IR1 differs",             # the load writes: nothing is read there
    "RTPS op:IR1 differs\n",             # `$` of a regex would let a trailing newline through
    "NOPE op:IR1 differs", "RTPS op:XYZ differs", "RTPS op:IR1 sideways", "RTPS IR1 differs", "", None, 3,
])
def test_class_keys_the_classifier_cannot_emit_are_rejected(key):
    assert not rg.valid_class_key(key)


def test_an_impossible_class_key_in_the_list_is_a_setup_error(tmp_path):
    f = tmp_path / "ack.yaml"
    f.write_text('classes:\n  "RTPS post:FLAG bit 32": {spec: "x", note: "y", count: 1}\n')
    with pytest.raises(rg.SetupError):
        rg.load_acknowledged(f)


# --- the replay program is rebuilt before judging -----------------------------------------------------------------------------

def test_build_replay_runs_a_niced_capped_ninja_on_the_pc_build_file(tmp_path, monkeypatch):
    nf = tmp_path / "build.ninja"
    nf.write_text("")
    seen = []

    def fake_run(cmd, **kw):
        seen.append((cmd, kw))
        return subprocess.CompletedProcess(cmd, 0, "", "")
    monkeypatch.setattr(rg.subprocess, "run", fake_run)
    monkeypatch.setattr(rg.shutil, "which", lambda n: "/usr/bin/ninja")
    rg.build_replay(nf)
    cmd, kw = seen[0]
    assert cmd[:3] == ["nice", "-n", "19"] and cmd[3:5] == ["/usr/bin/ninja", "-f"] and cmd[5] == str(nf)
    assert cmd[cmd.index("-j") + 1] == str(jobs.PC_JOBS) and int(cmd[cmd.index("-j") + 1]) <= 16
    assert cmd[-1] == "build/pc/pc_gtetest" and kw["cwd"] == rg.ROOT


def test_build_replay_failure_and_missing_files_are_setup_errors(tmp_path, monkeypatch):
    with pytest.raises(rg.SetupError):
        rg.build_replay(tmp_path / "nope.ninja")
    nf = tmp_path / "build.ninja"
    nf.write_text("")
    monkeypatch.setattr(rg.shutil, "which", lambda n: "/usr/bin/ninja")
    monkeypatch.setattr(rg.subprocess, "run", lambda cmd, **kw: subprocess.CompletedProcess(cmd, 1, "", "FAILED: x"))
    with pytest.raises(rg.SetupError, match="FAILED: x"):
        rg.build_replay(nf)
    monkeypatch.setattr(rg.shutil, "which", lambda n: None)
    with pytest.raises(rg.SetupError):
        rg.build_replay(nf)


# --- main() with the replay and Redux mocked: the reuse cache, the output paths, OSErrors ----------------------------------------

class Sandbox:
    """A build/ of its own under tmp_path, a fake Redux binary and Lua driver, and stand-ins for the replay program, the guest build
    and Redux (all results zero, so every vector matches). `redux_runs` counts the Redux runs."""

    def __init__(self, tmp_path, monkeypatch):
        self.tmp = tmp_path
        self.build = tmp_path / "build"
        self.build.mkdir()
        self.out = self.build / "pc" / "gte"
        self.redux = tmp_path / "redux" / "pcsx-redux"
        self.redux.parent.mkdir()
        self.redux.write_bytes(b"redux binary 1")
        self.lua = tmp_path / "gte_vectors.lua"
        self.lua.write_text("-- driver 1\n")
        self.replay = tmp_path / "fake_replay"
        self.replay.write_text("")
        self.guest = b"guest exe 1"
        self.commit = "aaaaaaa"
        self.redux_runs = 0
        self.replay_runs = 0
        self.bios = "SCPH-7001 (US) (502224b6)"
        self.mp = monkeypatch
        monkeypatch.setattr(rg.rv, "BUILD", self.build)
        monkeypatch.setattr(rg, "BUILD", self.build)
        monkeypatch.setattr(rg, "SCRATCH_PARENT", self.build / "pc" / "gte-work")
        monkeypatch.setattr(rg, "LUA", self.lua)
        monkeypatch.setattr(rg.rv, "redux_version", lambda r: self.commit)
        monkeypatch.setattr(rg, "build_player", self.build_player)
        monkeypatch.setattr(rg, "run_replay", self.run_replay)
        self.real_run_redux = rg.run_redux
        monkeypatch.setattr(rg, "run_redux", self.run_redux)

    def build_player(self, work):
        exe = Path(work) / "gte_player.exe"
        exe.write_bytes(self.guest)
        return exe, {"mailbox": 0x80010000, "in_buf": rg.IN_BUF}

    def run_replay(self, binary, pack_path, out_path):
        self.replay_runs += 1
        Path(out_path).write_bytes(bytes(Path(pack_path).stat().st_size // 2))
        return 0.0

    def run_redux(self, redux, pack, work, timeout, log=None, grace=5.0, player=None):
        self.redux_runs += 1
        return True, "PASS fake", bytes(4 * pack.total), 0.5, self.bios

    def main(self, *extra, reuse=True):
        args = ["--out", str(self.out), "--redux", str(self.redux), "--replay", str(self.replay), "--count", "200", "--only", "NCLIP"]
        return rg.main(args + (["--reuse-redux"] if reuse else []) + list(extra))

    def scratch_dirs(self):
        d = self.build / "pc" / "gte-work"
        return sorted(d.iterdir()) if d.is_dir() else []


@pytest.fixture
def sb(tmp_path, monkeypatch):
    return Sandbox(tmp_path, monkeypatch)


def test_the_default_reuse_flow_runs_redux_once(sb, capsys):
    assert sb.main() == 0
    assert sb.main() == 0
    assert sb.redux_runs == 1 and sb.replay_runs == 2
    out = capsys.readouterr().out
    assert "reused: made " in out and "by Redux aaaaaaa" in out
    assert out.rstrip().splitlines()[-1].endswith("(Redux aaaaaaa -interpreter, BIOS SCPH-7001 (US) (502224b6))")      # kept with the results
    assert not sb.scratch_dirs()


def test_the_bios_is_recorded_with_the_kept_results_and_named_in_the_last_line(sb, capsys):
    assert sb.main() == 0
    assert json.loads((sb.out / "redux.meta.json").read_text())["bios"] == "SCPH-7001 (US) (502224b6)"
    assert capsys.readouterr().out.rstrip().splitlines()[-1].endswith("-interpreter, BIOS SCPH-7001 (US) (502224b6))")


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(sb, capsys):
    sb.bios = "?"
    assert sb.main() == 0
    assert json.loads((sb.out / "redux.meta.json").read_text())["bios"] == "?"
    assert capsys.readouterr().out.rstrip().splitlines()[-1].endswith("BIOS unknown (Redux printed no BIOS start-up line))")


def real_redux_runner(sb, monkeypatch, bios_lines):
    """Sandbox with the real run_redux: only smoke.run_group answers (the results all zero, as the replay's), with Redux's start-up lines."""
    import re
    import smoke
    monkeypatch.setattr(rg, "run_redux", sb.real_run_redux)

    def fake_group(cmd, cwd, env, timeout, **kw):
        plan = Path(env["MML_GTE_PLAN"]).read_text()
        out = Path(re.search(r'out="([^"]*)"', plan).group(1))
        for i, n in enumerate(int(x) for x in re.findall(r"ops=(\d+)", plan)):
            (out / f"{i:04d}.out").write_bytes(bytes(4 * n))
        Path(env["MML_GTE_RESULT"]).write_text("PASS fake\n")
        run = smoke.Run()
        run.returncode = 0
        run.bios_lines.extend(bios_lines)
        return run

    monkeypatch.setattr(smoke, "run_group", fake_group)


def test_the_real_runner_carries_the_bios_from_the_startup_lines_to_the_kept_results(sb, monkeypatch, capsys):
    real_redux_runner(sb, monkeypatch, ("Known BIOS detected: SCPH-7001 (US) (502224b6)",))
    assert sb.main() == 0
    assert json.loads((sb.out / "redux.meta.json").read_text())["bios"] == "SCPH-7001 (US) (502224b6)"
    assert capsys.readouterr().out.rstrip().splitlines()[-1].endswith("-interpreter, BIOS SCPH-7001 (US) (502224b6))")


def test_the_real_runner_records_an_unknown_bios_without_a_startup_line(sb, monkeypatch, capsys):
    real_redux_runner(sb, monkeypatch, ())
    assert sb.main() == 0
    assert json.loads((sb.out / "redux.meta.json").read_text())["bios"] == "?"
    assert capsys.readouterr().out.rstrip().splitlines()[-1].endswith("BIOS unknown (Redux printed no BIOS start-up line))")


def test_kept_results_from_before_the_bios_field_say_so(sb, capsys):
    assert sb.main() == 0
    meta = sb.out / "redux.meta.json"
    rec = json.loads(meta.read_text())
    del rec["bios"]
    meta.write_text(json.dumps(rec))
    capsys.readouterr()
    assert sb.main() == 0 and sb.redux_runs == 1               # still reused
    assert capsys.readouterr().out.rstrip().splitlines()[-1].endswith("BIOS unknown (not recorded in redux.meta.json))")


def test_without_reuse_redux_redux_always_runs(sb):
    assert sb.main(reuse=False) == 0 and sb.main(reuse=False) == 0
    assert sb.redux_runs == 2


def change_redux_bytes(sb):
    sb.redux.write_bytes(b"redux binary 2")


def change_redux_path(sb):                      # the same binary, found at another path
    other = sb.tmp / "redux2" / "pcsx-redux"
    other.parent.mkdir()
    other.write_bytes(sb.redux.read_bytes())
    sb.redux = other


def change_commit(sb):
    sb.commit = "bbbbbbb"


def change_guest(sb):
    sb.guest = b"guest exe 2"


def change_driver(sb):
    sb.lua.write_text("-- driver 2\n")


def change_flags(sb):
    orig = rg.rv.redux_command
    sb.mp.setattr(rg.rv, "redux_command", lambda *a: list(orig(*a)) + ["-newflag"])


def change_batch(sb):
    sb.mp.setattr(rg, "MAX_BATCH_OPS", 50000)


def change_generator(sb):
    gen = sb.tmp / "gen.py"
    gen.write_text("# another generator\n")
    sb.mp.setattr(rg.gv, "__file__", str(gen))


@pytest.mark.parametrize("change,key", [(change_redux_bytes, "redux.sha256"), (change_redux_path, "redux.path"),
                                        (change_commit, "redux.commit"), (change_guest, "guest.exe_sha256"),
                                        (change_driver, "driver.lua_sha256"), (change_flags, "run.command"),
                                        (change_batch, "driver.max_batch_ops"), (change_generator, "stream.generator_sha256")])
def test_a_changed_reference_is_never_reused(sb, capsys, change, key):
    """Same vectors, a different Redux binary / path / commit / guest / driver / flags / batch size / generator: Redux runs again."""
    assert sb.main() == 0
    change(sb)
    capsys.readouterr()
    assert sb.main() == 0
    assert sb.redux_runs == 2
    out = capsys.readouterr().out
    assert f"not reusing the kept Redux results: the kept results come from another reference ({key} differs); running Redux" in out
    assert "reused" not in out
    # and the results kept now belong to the new reference
    assert sb.main() == 0 and sb.redux_runs == 2


@pytest.mark.parametrize("args", [["--seed", "2"], ["--count", "300"]])
def test_other_vectors_are_never_reused(sb, args):
    assert sb.main() == 0
    assert sb.main(*args) == 0
    assert sb.redux_runs == 2


def test_the_recorded_identity_is_in_the_metadata(sb):
    assert sb.main() == 0
    rec = json.loads((sb.out / "redux.meta.json").read_text())
    ident = rec["identity"]
    assert ident["redux"]["commit"] == "aaaaaaa" and len(ident["redux"]["sha256"]) == 64 and ident["redux"]["path"] == str(sb.redux.resolve())
    assert len(ident["guest"]["exe_sha256"]) == 64 and ident["stream"]["seed"] == 1 and len(ident["stream"]["sha1"]) == 40
    assert rec["results_sha256"] and rec["made"].endswith("Z")


@pytest.mark.parametrize("damage", ["meta-not-json", "meta-no-identity", "results-truncated", "results-changed", "results-missing"])
def test_damaged_kept_results_are_not_reused(sb, capsys, damage):
    assert sb.main() == 0
    meta, res = sb.out / "redux.meta.json", sb.out / "redux.out"
    if damage == "meta-not-json":
        meta.write_text("{")
    elif damage == "meta-no-identity":
        meta.write_text("{}")
    elif damage == "results-truncated":
        res.write_bytes(res.read_bytes()[:-4])
    elif damage == "results-changed":
        res.write_bytes(b"\x01" + res.read_bytes()[1:])
    else:
        res.unlink()
    capsys.readouterr()
    assert sb.main() == 0
    assert sb.redux_runs == 2
    assert "not reusing the kept Redux results" in capsys.readouterr().out


def test_an_old_pair_is_removed_before_a_fresh_run_writes_new_results(sb, monkeypatch):
    assert sb.main() == 0
    seen = []
    orig = sb.run_redux

    def spy(*a, **kw):
        seen.append((sb.out / "redux.meta.json").exists())
        return orig(*a, **kw)
    monkeypatch.setattr(rg, "run_redux", spy)
    sb.commit = "ccccccc"
    assert sb.main() == 0
    assert seen == [True]                                   # the fresh run starts with the old pair still there ...
    assert json.loads((sb.out / "redux.meta.json").read_text())["identity"]["redux"]["commit"] == "ccccccc"   # ... and ends with a new one


def test_a_failed_redux_run_keeps_no_new_results(sb, monkeypatch, capsys):
    monkeypatch.setattr(rg, "run_redux", lambda *a, **kw: (False, "boom", b"", 0.1, "?"))
    assert sb.main() == 1
    assert not (sb.out / "redux.out").exists() and not (sb.out / "redux.meta.json").exists()
    assert "pc-gte: FAIL" in capsys.readouterr().out


def test_the_default_replay_is_rebuilt_a_custom_one_is_not(sb, monkeypatch):
    built = []
    monkeypatch.setattr(rg, "build_replay", lambda *a, **kw: built.append(1))
    assert sb.main() == 0
    assert built == []
    monkeypatch.setattr(rg, "REPLAY", sb.replay)
    args = ["--out", str(sb.out), "--redux", str(sb.redux), "--count", "200", "--only", "NCLIP"]
    assert rg.main(args) == 0                               # --replay left at its default: the replay program is brought up to date first
    assert built == [1]


# the output paths

NAMES = ["vectors.bin", "ours.out", "redux.out", "redux.meta.json"]


@pytest.mark.parametrize("name", NAMES)
def test_a_symlinked_output_file_is_refused_before_anything_runs(sb, capsys, name):
    victim = sb.tmp / "victim.txt"
    victim.write_text("precious")
    sb.out.mkdir(parents=True)
    (sb.out / name).symlink_to(victim)
    assert sb.main() == 2
    assert "symbolic link" in capsys.readouterr().err
    assert victim.read_text() == "precious"
    assert sb.replay_runs == 0 and sb.redux_runs == 0 and not sb.scratch_dirs()
    assert not (sb.out / "vectors.bin").exists() or (sb.out / "vectors.bin").is_symlink()


@pytest.mark.parametrize("name", NAMES)
def test_a_symlink_to_another_place_in_build_is_refused_too(sb, capsys, name):
    inside = sb.build / "elsewhere.bin"
    inside.write_text("x")
    sb.out.mkdir(parents=True)
    (sb.out / name).symlink_to(inside)
    assert sb.main() == 2
    assert "symbolic link" in capsys.readouterr().err
    assert inside.read_text() == "x" and sb.replay_runs == 0


def test_a_symlinked_log_is_refused(sb, capsys):
    victim = sb.tmp / "victim.log"
    victim.write_text("precious")
    (sb.build / "x.log").symlink_to(victim)
    assert sb.main("--log", str(sb.build / "x.log")) == 2
    assert "symbolic link" in capsys.readouterr().err
    assert victim.read_text() == "precious" and sb.replay_runs == 0


def test_a_log_outside_build_is_refused(sb, capsys):
    assert sb.main("--log", str(sb.tmp / "x.log")) == 2
    assert "not under" in capsys.readouterr().err and sb.replay_runs == 0


def test_a_symlinked_out_directory_or_scratch_directory_is_refused(sb, capsys):
    real = sb.tmp / "real-out"
    real.mkdir()
    (sb.build / "pc").mkdir()
    sb.out.symlink_to(real)
    assert sb.main() == 2
    assert "symbolic link" in capsys.readouterr().err
    assert list(real.iterdir()) == [] and sb.replay_runs == 0
    sb.out.unlink()
    scratch_real = sb.tmp / "real-scratch"
    scratch_real.mkdir()
    (sb.build / "pc" / "gte-work").symlink_to(scratch_real)
    assert sb.main() == 2
    assert "symbolic link" in capsys.readouterr().err
    assert list(scratch_real.iterdir()) == [] and sb.replay_runs == 0 and not (sb.out / "vectors.bin").exists()


def test_an_output_with_two_hard_links_is_refused(sb, capsys):
    sb.out.mkdir(parents=True)
    victim = sb.tmp / "victim2.txt"
    victim.write_text("precious")
    os.link(victim, sb.out / "redux.out")
    assert sb.main() == 2
    assert "hard links" in capsys.readouterr().err and victim.read_text() == "precious"


def test_write_output_does_not_follow_a_symlink_that_appears_after_the_check(tmp_path):
    victim = tmp_path / "victim"
    victim.write_text("precious")
    link = tmp_path / "link"
    link.symlink_to(victim)
    with pytest.raises(OSError):
        rg.write_output(link, b"x")
    assert victim.read_text() == "precious"


# OSErrors become a setup error

def test_an_unusable_output_directory_is_exit_2(sb, capsys):
    (sb.build / "pc").write_text("a file where the directory should be")
    assert sb.main() == 2
    err = capsys.readouterr().err
    assert err.startswith("pc-gte: setup error: ") and err.count("\n") == 1 and "Traceback" not in err
    assert sb.replay_runs == 0


def test_an_unusable_scratch_directory_is_exit_2_and_cleans_up(sb, capsys, monkeypatch):
    sb.out.parent.mkdir(parents=True)
    (sb.build / "pc" / "gte-work").write_text("a file")
    assert sb.main() == 2
    err = capsys.readouterr().err
    assert err.startswith("pc-gte: setup error: ") and err.count("\n") == 1
    assert sb.redux_runs == 0


@pytest.mark.skipif(hasattr(os, "geteuid") and os.geteuid() == 0, reason="root reads any file")
def test_an_unreadable_cache_file_is_exit_2_and_the_scratch_directory_is_removed(sb, capsys):
    assert sb.main() == 0
    res = sb.out / "redux.out"
    res.chmod(0)
    try:
        capsys.readouterr()
        assert sb.main() == 2
        err = capsys.readouterr().err
        assert err.startswith("pc-gte: setup error: ") and err.count("\n") == 1 and "Traceback" not in err
        assert sb.redux_runs == 1 and not sb.scratch_dirs()
    finally:
        res.chmod(0o644)


def test_an_oserror_during_the_redux_run_cleans_up(sb, capsys, monkeypatch):
    def boom(*a, **kw):
        raise OSError(28, "No space left on device")
    monkeypatch.setattr(rg, "run_redux", boom)
    assert sb.main() == 2
    err = capsys.readouterr().err
    assert "No space left on device" in err and err.count("\n") == 1
    assert not sb.scratch_dirs()


def test_an_oserror_writing_the_results_cleans_up(sb, capsys, monkeypatch):
    def boom(*a, **kw):
        raise PermissionError(13, "Permission denied")
    monkeypatch.setattr(rg, "save_cache", boom)
    assert sb.main() == 2
    assert "Permission denied" in capsys.readouterr().err and not sb.scratch_dirs()
