"""tools/pc/data_check.py (M6 exit test 6) and the C chunk loader and walks against tools/pc/datawalk.py. No game data: the
synthetic archives `pc_datatest DIR` writes (every walk case of src/pc/datatest/datatest.c). The comparison of the C programs
needs the built `build/pc/pc_datatest` and `pc_datacheck` (`make pc`, or ninja on build/pc/build.ninja) and is skipped without them."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import data_check  # noqa: E402

DATATEST = ROOT / "build/pc/pc_datatest"
DATACHECK = ROOT / "build/pc/pc_datacheck"
needs_programs = pytest.mark.skipif(not (DATATEST.is_file() and DATACHECK.is_file()), reason="pc_datatest/pc_datacheck not built")


def test_archive_table_takes_offs_and_the_extracted_size(tmp_path):
    (tmp_path / "A.BIN").write_bytes(b"x" * 0x1800)
    (tmp_path / "B.BIN").write_bytes(b"y" * 0x800)
    xml = ('<file name="A.BIN" source="disc/CDDATA/DAT/A.BIN" type="data" date="1" offs="584"/>\n'
           '<file name="ROCK_NEO.EXE" source="disc/ROCK_NEO.EXE" type="data" offs="172"/>\n'
           '<file name="B.BIN" source="disc/CDDATA/DAT/B.BIN" type="data" offs="590"/>\n')
    assert data_check.archive_table(xml, tmp_path) == {"A.BIN": (584, 0x1800), "B.BIN": (590, 0x800)}
    with pytest.raises(data_check.SetupError):
        data_check.archive_table(xml, tmp_path / "missing")
    with pytest.raises(data_check.SetupError):
        data_check.archive_table("<nothing/>", tmp_path)
    assert data_check.archive_args({"A.BIN": (584, 0x1800)}, ["A.BIN"]) == ["--archive", "A.BIN=584,6144"]


def test_split_output_separates_chunks_walks_findings_and_the_last_line():
    text = ("chunk A.BIN 0 IDX@8015C000 size=24 sha1=" + "a" * 40 + "\n"
            "A.BIN IDX@8015C000 idx-rec=1 nodes=1 fnv1a32=0x57D38CC4\n"
            "finding: A.BIN IDX@8015C000: record 1: pointer 0x80194034 is not on the STG node grid\n"
            "datawalk: 1 archives, 1 walks, 1 nodes, 1 findings, all-fnv1a32=0x57D38CC4\n"
            "pc-datacheck: FAIL (1 findings)\n")
    chunks, walk, summary, verdict = data_check.split_output(text)
    assert len(chunks) == 1 and len(walk) == 2 and walk[1].startswith("finding: ")
    assert summary.startswith("datawalk: 1 archives") and verdict == "pc-datacheck: FAIL (1 findings)"
    assert data_check.line_archive(walk[0]) == "A.BIN" and data_check.line_archive(walk[1]) == "A.BIN"


def test_compare_walks_names_every_difference():
    a = ["A.BIN IDX@8015C000 idx-rec=1 nodes=1 fnv1a32=0x1", "B.BIN EBD@8016C000 ebd-rec=1 nodes=1 fnv1a32=0x2"]
    assert data_check.compare_walks(a, list(a), "s", "s") == []
    diffs = data_check.compare_walks(a, [a[0], "B.BIN EBD@8016C000 ebd-rec=1 nodes=1 fnv1a32=0x3"], "s", "s")
    assert [d[0] for d in diffs] == ["B.BIN", "B.BIN"]
    assert data_check.compare_walks(a, a[::-1], "s", "s") == [("-", "same lines in a different order")]
    assert data_check.compare_walks(a, a, "s", "t")[0][0] == "-"
    assert data_check.compare_walks(a + ["finding: A.BIN IDX@8015C000: x"], a, "s", "s")[0][0] == "A.BIN"


def test_checksum_check_needs_the_python_and_the_recorded_value():
    line = "datawalk: 157 archives, 173 walks, 211371 nodes, 0 findings, all-fnv1a32=0x5F5FB992"
    assert data_check.check_all_checksum(line, line) is None
    assert "!=" in data_check.check_all_checksum(line.replace("5F5FB992", "5F5FB993"), line)
    assert "not the recorded" in data_check.check_all_checksum(line, line, 0x5F5FB993)
    assert data_check.check_all_checksum(None, line) == "no `datawalk:` last line"


def test_check_chunks_compares_kind_address_size_and_hash(tmp_path):
    import datawalk
    # a minimal archive: one IDX chunk of two words, then the sentinel (mmlarc's own layout: 0x800 header, payload sectors)
    import struct
    hdr = bytearray(0x800)
    struct.pack_into("<IIII", hdr, 0, 0, 8, 2, 0x8015C000)
    hdr[0x40:0x40 + 8] = b"X\\A.IDX\0"
    payload = struct.pack("<II", 0, 0).ljust(0x800, b"\0")
    sentinel = bytearray(0x800)
    struct.pack_into("<I", sentinel, 0, 0xFFFFFFFF)
    (tmp_path / "X.BIN").write_bytes(bytes(hdr) + payload + bytes(sentinel))
    want = data_check.expected_chunks(tmp_path / "X.BIN")
    assert len(want) == 1 and want[0].startswith("chunk X.BIN 0 IDX@8015C000 size=8 sha1=")
    assert data_check.check_chunks(want, ["X.BIN"], tmp_path) == []
    assert data_check.check_chunks([want[0].replace("size=8", "size=4")], ["X.BIN"], tmp_path)
    assert data_check.check_chunks([want[0][:-1] + "0"], ["X.BIN"], tmp_path)
    assert data_check.check_chunks([], ["X.BIN"], tmp_path)
    assert data_check.check_chunks(want + ["chunk Y.BIN 0 IDX@8015C000 size=8 sha1=" + "0" * 40], ["X.BIN"], tmp_path)
    assert data_check.check_chunks(["garbage"], ["X.BIN"], tmp_path) == ["malformed chunk line: garbage"]
    assert datawalk.hashlib  # the wrapper reaches hashlib through datawalk's import


@pytest.fixture(scope="module")
def cases(tmp_path_factory):
    d = tmp_path_factory.mktemp("cases")
    r = subprocess.run([str(DATATEST), str(d)], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0 and "pc-datatest: PASS" in r.stdout, r.stdout + r.stderr
    files = sorted(d.glob("case-*.bin"))
    assert len(files) >= 20
    return files


def reference(path):
    r = subprocess.run([sys.executable, str(ROOT / "tools/pc/datawalk.py"), str(path)], capture_output=True, text=True, timeout=120)
    assert r.returncode in (0, 1), r.stderr
    return data_check.split_output(r.stdout)


@needs_programs
def test_c_walks_equal_the_python_on_every_synthetic_archive(cases):
    findings_seen = 0
    for path in cases:
        r = subprocess.run([str(DATACHECK), "--file", f"{path.name}={path}"], capture_output=True, text=True, timeout=120)
        assert r.returncode in (0, 1), (path.name, r.stdout, r.stderr)
        chunks, walk, summary, verdict = data_check.split_output(r.stdout)
        py_chunks, py_walk, py_summary, _ = reference(path)
        assert data_check.compare_walks(walk, py_walk, summary, py_summary) == [], path.name
        assert data_check.check_chunks(chunks, [path.name], path.parent) == [], path.name
        findings_seen += any(ln.startswith("finding: ") for ln in walk)
        assert (r.returncode == 1) == any(ln.startswith("finding: ") for ln in walk), path.name
    assert findings_seen >= 15


@needs_programs
def test_a_planted_bad_pointer_is_not_the_python_walk(cases):
    base = cases[0]       # the archive without findings
    py = reference(base)
    ok = subprocess.run([str(DATACHECK), "--file", f"{base.name}={base}"], capture_output=True, text=True, timeout=120)
    assert ok.returncode == 0
    # IDX record 1's node word (+20 of the chunk: the first record is 12 bytes, the node is its last word) off the grid
    r = subprocess.run([str(DATACHECK), "--file", f"{base.name}={base}", "--poke", f"{base.name}:0x8015C014:0x80194034"],
                       capture_output=True, text=True, timeout=120)
    assert r.returncode == 1
    _, walk, summary, _ = data_check.split_output(r.stdout)
    assert data_check.compare_walks(walk, py[1], summary, py[2])
    assert any("not on the STG node grid" in ln for ln in walk)


@needs_programs
def test_the_program_refuses_a_bad_command_line(tmp_path):
    for argv in ([], ["--file", "nonamefile"], ["--archive", "A=1,2"], ["--file", "A=/nonexistent"], ["--walks", "x", "--file", "A=B"]):
        r = subprocess.run([str(DATACHECK)] + argv, capture_output=True, text=True, timeout=60)
        assert r.returncode == 2 and "pc-datacheck: FAIL" in r.stdout, argv


@needs_programs
def test_a_wrong_reached_node_translation_is_not_the_python_walk(cases):
    base = cases[0]
    py = reference(base)
    ok = subprocess.run([str(DATACHECK), "--file", f"{base.name}={base}", "--skew-reached", "99"], capture_output=True, text=True, timeout=120)
    _, walk, summary, _ = data_check.split_output(ok.stdout)
    assert ok.returncode == 0 and data_check.compare_walks(walk, py[1], summary, py[2]) == []   # no such node: nothing skewed
    differs = 0
    for n in range(2):
        r = subprocess.run([str(DATACHECK), "--file", f"{base.name}={base}", "--skew-reached", str(n)], capture_output=True, text=True,
                           timeout=120)
        # a completed run: allowed exit, a parsed summary and the program's verdict, and then a real difference
        caught, why = data_check.negative_verdict(r.returncode, r.stdout, py, {0, 1})
        assert why != "timed out" and not why.startswith("exit") and "no " not in why, (n, why)
        differs += caught
    assert differs >= 1


GOOD = ["a EBD@80000000 ebd-leaf=1 nodes=1 fnv1a32=0x00000001", "datawalk: 1 archives, 1 walks, 1 nodes, 0 findings, all-fnv1a32=0x00000001",
        "pc-datacheck: PASS (x)"]
REF = ([], ["a EBD@80000000 ebd-leaf=2 nodes=2 fnv1a32=0x00000002"], "datawalk: 1 archives, 1 walks, 2 nodes, 0 findings, all-fnv1a32=0x00000002")


def test_negative_verdict_counts_only_a_completed_differing_run():
    ok = data_check.negative_verdict(0, "\n".join(GOOD), REF, {0, 1})
    assert ok[0] is True
    assert data_check.negative_verdict(None, "\n".join(GOOD), REF, {0, 1}) == (False, "timed out")     # a timeout
    assert not data_check.negative_verdict(-11, "\n".join(GOOD), REF, {0, 1})[0]                        # a signal
    assert not data_check.negative_verdict(139, "\n".join(GOOD), REF, {0, 1})[0]                        # not an allowed code
    assert not data_check.negative_verdict(1, "\n".join(GOOD), REF, {0})[0]
    assert not data_check.negative_verdict(0, "", REF, {0, 1})[0]                                         # no output
    assert not data_check.negative_verdict(0, "\n".join(GOOD[:1] + GOOD[2:]), REF, {0, 1})[0]            # no summary
    assert not data_check.negative_verdict(0, "\n".join(GOOD[:2]), REF, {0, 1})[0]                       # no verdict line
    same = ([], [GOOD[0]], GOOD[1])
    assert data_check.negative_verdict(0, "\n".join(GOOD), same, {0, 1}) == (False, "the walk equals the reference's")


@needs_programs
@pytest.mark.parametrize("arg", ["A=1,4294967296", "A=2147483648,1", "A=-1,5", "A=1,-5", "A=1,99999999999999999999", "A=0x,5", "A=1,5x"])
def test_the_program_range_checks_numbers_before_narrowing(arg):
    r = subprocess.run([str(DATACHECK), "--cue", "none.cue", "--archive", arg], capture_output=True, text=True, timeout=60)
    assert r.returncode == 2 and "usage" in r.stdout, (arg, r.stdout)


CUE = ROOT / "disks/us/MML.cue"


@pytest.mark.skipif(not (DATACHECK.is_file() and CUE.is_file()), reason="needs the program and the image")
@pytest.mark.parametrize("size", ["4294967295", "4294965248", "4294965249", "2147483647"])
def test_an_archive_extent_near_the_u32_wrap_is_refused_not_read(size):
    r = subprocess.run([str(DATACHECK), "--cue", str(CUE), "--archive", f"X.BIN=584,{size}"], capture_output=True, text=True, timeout=120)
    assert r.returncode == 2 and "pc-datacheck: FAIL" in r.stdout, (size, r.returncode, r.stdout, r.stderr)


@needs_programs
@pytest.mark.parametrize("addr", ["0", "0x80000000", "0x8015C002", "0x801FFFFF", "0x801FFFFC", "0x80200000", "0xFFFFFFFC", "0x8015C018"])
def test_a_poke_must_be_a_whole_aligned_word_of_a_loaded_chunk(cases, addr):
    base = cases[0]   # IDX chunk at 0x8015C000, 24 bytes
    r = subprocess.run([str(DATACHECK), "--file", f"{base.name}={base}", "--poke", f"{base.name}:{addr}:0"], capture_output=True, text=True,
                       timeout=60)
    assert r.returncode == 2 and "not a complete aligned word" in r.stdout, (addr, r.returncode, r.stdout, r.stderr)


def test_a_reference_timeout_is_a_fail_line_not_a_traceback(monkeypatch, capsys):
    def boom(*a, **k):
        raise subprocess.TimeoutExpired(cmd="datawalk.py", timeout=1)
    monkeypatch.setattr(data_check.subprocess, "run", boom)
    with pytest.raises(data_check.ReferenceTimeout):
        data_check.run_reference(["--all"])
    monkeypatch.setattr(data_check, "check", lambda args: data_check.run_reference(["--all"]))
    assert data_check.main([]) == 1
    out = capsys.readouterr().out
    assert out.strip().splitlines()[-1].startswith("pc-data: FAIL (the Python reference datawalk.py --all timed out")


def test_a_program_timeout_is_a_failure_verdict(monkeypatch, tmp_path):
    def boom(*a, **k):
        raise subprocess.TimeoutExpired(cmd="p", timeout=1)
    monkeypatch.setattr(data_check.subprocess, "run", boom)
    with open(tmp_path / "log", "w") as log:
        assert data_check.run_capture("p", [], log, "x") == (None, "")
