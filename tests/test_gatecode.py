"""m7-gatecode1: gate routing onto the code-only route and reusable split snapshots, with invented trees and no MJS job.

Covers the route chosen per check (a disc-reading or unclassified check never leaves home), the split-digest match and the
home fallback when no snapshot matches, the combined verdict (FAIL when either half fails) and the split snapshot's contents,
digest and install checks."""
import json
from pathlib import Path
import struct
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import codesnap as cs  # noqa: E402
import code_entry  # noqa: E402
import gate  # noqa: E402

B, R = "b" * 40, "a" * 40
SNAP = (Path("/mjs/runs/mml-codesnap/split-" + "c" * 64), "d" * 64, "split")
TIPS = [("mml1-1.0", "1" * 40), ("lane6", "6" * 40)]
FARM = {"tests/test_farm_a.py"}
# every check that reads disc data, or that nobody classified: never on the code-only route
HOME_ONLY = {"make check", "make hygiene", "make mergetests-range", "make pc-test", "make pc-san-test", "pytest", "tools/routelint.py"}


def checks(kind, files=("tests/test_farm_a.py", "tests/test_local_b.py", "config/x.yaml"), also=("tools/routelint.py",)):
    return gate.steps(kind, "mml-m7-x-r1", B, R, list(files), TIPS, list(also))


def halves(kind, found=SNAP, route="auto", **kw):
    return gate.plan(kind, checks(kind, **kw), R, route, resolve=lambda _sha: found, farm=FARM)


def test_commit_gate_stays_home_even_with_a_snapshot():
    got, why = halves("commit")
    assert [h for h, _c in got] == [None] and "reads the disc" in why
    assert [n for n, _c in got[0][1]] == ["make check", "tools/routelint.py"]  # the brief's --also stays in the one job


@pytest.mark.parametrize("kind", ["tip", "final"])
def test_tip_and_final_split_by_route(kind):
    got, why = halves(kind)
    assert [h for h, _c in got] == ["home", "code"] and why.startswith("gate: route: split")
    home, code = (dict(c) for _h, c in got)
    assert list(code)[:1] == ["code build"]
    assert set(code) == {"code build", "make pc-check", "git diff --check", "claimslint", "branchclash", "pytest (code)"}
    assert "make check" in home and "make hygiene" in home and "make mergetests-range" in home and "tools/routelint.py" in home
    if kind == "final":
        assert list(home)[-2:] == ["make pc-test", "make pc-san-test"]


@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_a_disc_reading_check_is_never_on_the_code_route(kind):
    got, _why = halves(kind)
    for half, part in got:
        if half == "code":
            assert not {n for n, _c in part} & HOME_ONLY


def test_pytest_files_split_by_their_gate_class():
    got, _why = halves("tip")
    home, code = (dict(c) for _h, c in got)
    assert "tests/test_farm_a.py" in code["pytest (code)"] and "tests/test_local_b.py" not in code["pytest (code)"]
    assert "tests/test_local_b.py" in home["pytest"] and "tests/test_farm_a.py" not in home["pytest"]


def test_every_check_runs_exactly_once_across_the_halves():
    for kind in ("tip", "final"):
        whole = [n for n, _c in checks(kind)]
        got, _why = halves(kind)
        split = [n for _h, part in got for n, _c in part if n not in ("code build", "pytest", "pytest (code)")]
        assert sorted(split) == sorted(n for n in whole if n != "pytest")


@pytest.mark.parametrize("found,reason", [(None, "no code-only snapshot"), (ValueError("bad manifest"), "unusable")])
def test_no_matching_snapshot_falls_back_to_one_home_job(found, reason):
    def resolve(_sha):
        if isinstance(found, Exception):
            raise found
        return found
    got, why = gate.plan("tip", checks("tip"), R, "auto", resolve=resolve, farm=FARM)
    assert [h for h, _c in got] == [None] and reason in why
    assert got[0][1] == checks("tip")


def test_route_home_forces_one_job():
    got, why = halves("tip", route="home")
    assert [h for h, _c in got] == [None] and "--route home" in why


def test_code_half_uses_the_code_only_route_and_priority():
    argv = gate.run_argv("tip", "m7-x-r1", R, "true", "code", 90)
    assert "--code-only" in argv and "--home-only" not in argv
    assert argv[argv.index("--priority") + 1] == "90" and argv[argv.index("-c") + 1] == "4"
    assert argv[argv.index("-n") + 1] == "mml-m7-x-r1-gate-tip-code"
    home = gate.run_argv("tip", "m7-x-r1", R, "true", "home", None)
    assert "--home-only" in home and "--code-only" not in home and "--priority" not in home
    # the single home job keeps today's name and key shape
    one = gate.run_argv("commit", "m7-x-r1", R, "true")
    assert one[one.index("-n") + 1] == "mml-m7-x-r1-gate-commit" and "--home-only" in one


def log(*lines):
    return "\n".join(lines) + "\n"


def test_combined_verdict_passes_only_when_both_halves_pass():
    ok_home = ("J1", "done", 0, log("gate: make check: PASS", "gate: 1/1 passed"))
    ok_code = ("J2", "done", 0, log("gate: code build: PASS", "gate: make pc-check: PASS", "gate: 2/2 passed"))
    rc, lines = gate.combine([ok_home, ok_code])
    assert rc == 0 and lines[-1] == "gate: combined: 3/3 passed: PASS (2 job(s))"
    bad_code = ("J2", "failed", 1, log("gate: code build: PASS", "gate: make pc-check: FAIL (exit 2)", "gate: 1/2 passed"))
    assert gate.combine([ok_home, bad_code])[0] == 1
    bad_home = ("J1", "failed", 1, log("gate: make check: FAIL (exit 1)", "gate: 0/1 passed"))
    assert gate.combine([bad_home, ok_code])[0] == 1


@pytest.mark.parametrize("result", [("J", "running", None, ""), ("J", "done", 0, "gate: make check: PASS\n"),
                                    ("J", "lost", None, log("gate: make check: PASS", "gate: 1/1 passed"))])
def test_a_half_without_a_finished_summary_is_no_pass(result):
    ok = ("J0", "done", 0, log("gate: a: PASS", "gate: 1/1 passed"))
    assert gate.combine([ok, result])[0] == 1


def test_gate_pytest_classes_are_read_from_the_table(tmp_path):
    table = tmp_path / "g.tsv"
    table.write_text("# note\nfile\tclass\treason\tseconds\ntests/test_a.py\tfarm\tx\t1\ntests/test_b.py\tlocal\ty\t2\n")
    assert gate.farm_tests(table) == {"tests/test_a.py"}


# --- split snapshots (codesnap) ---

def elf():
    body = bytearray(52)
    body[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<HH", body, 16, 1, 8)
    return bytes(body)


SPLIT_FILES = {"asm/us/main/code.s": b".text\n.word 0\n", "asm/us/main/.splat-stamp": b"[]\n",
               "expected/split/main/asm/code.s": b".text\n.word 0\n", "expected/split/main/.splat-stamp": b"[]\n",
               "build/us/main.ld": b"SECTIONS {}\n", "build/us/main.undefined_funcs_auto.txt": b"",
               "build/us/ovl/st00.ld": b"SECTIONS {}\n"}
LEFT_OUT = {"expected/us/main/src/code.c.o": elf(), "build/us/main.elf": elf(), "build/us/main/src/a.c.o": elf(),
            "build/us/main.aliases.ld": b"A = 1;\n", "build/us/main.symbols.ld": b"B = 2;\n",
            "build/us/ovl/st00.undefined.ld": b"C = 3;\n", "build/us/ovl/st00.bin": b"raw"}


def repo(tmp_path):
    """A git repository with split inputs and source; returns (root, rev)."""
    root = tmp_path / "repo"
    for name, body in {"config/splat.us.main.yaml": "options: {}\n", "config/symbols.us.main.txt": "a = 0x1;\n",
                       "config/units.us.yaml": "units: {}\n", "tools/split_asm.py": "#\n", "requirements.txt": "x\n",
                       "src/main/a.c": "int a;\n"}.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_text(body)
    for name, body in {**SPLIT_FILES, **LEFT_OUT}.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_bytes(body)
    git = ["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    subprocess.run([*git, "-C", str(root), "add", "config", "tools", "requirements.txt", "src"], check=True)
    subprocess.run([*git, "-C", str(root), "commit", "-q", "-m", "a"], check=True)
    return root, git


def commit(root, git, name, body):
    (root / name).write_text(body)
    subprocess.run([*git, "-C", str(root), "commit", "-q", "-am", name], check=True)
    return subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()


def test_split_digest_follows_split_inputs_not_source(tmp_path):
    root, git = repo(tmp_path)
    first = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    d0 = cs.split_digest(first, root)
    source = commit(root, git, "src/main/a.c", "int a = 1;\n")
    assert cs.split_digest(source, root) == d0
    symbols = commit(root, git, "config/symbols.us.main.txt", "a = 0x2;\n")
    assert cs.split_digest(symbols, root) != d0


def test_split_snapshot_holds_splat_outputs_only_and_resolves_for_a_matching_revision(tmp_path, monkeypatch):
    root, git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    split = cs.split_digest(rev, root)
    folder = cs.publish(root, rev, tmp_path / "snaps", split=split)
    assert folder.name == "split-" + split
    manifest, digest = cs.verify(folder, rev, split=split)
    assert set(manifest["files"]) == set(SPLIT_FILES) and manifest["split"] == split
    # a later revision with the same split inputs reuses it; its own revision snapshot would win
    later = commit(root, git, "src/main/a.c", "int a = 2;\n")
    monkeypatch.setattr(cs, "SNAPSHOTS", tmp_path / "snaps")
    assert cs.resolve(later, root) == (folder, digest, "split")
    # a symbol change is a new digest: no snapshot, the gate falls back home
    moved = commit(root, git, "config/symbols.us.main.txt", "a = 0x3;\n")
    assert cs.resolve(moved, root) is None


def test_split_install_recomputes_the_digest_in_the_checkout(tmp_path):
    root, git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    folder = cs.publish(root, rev, tmp_path / "snaps", split=cs.split_digest(rev, root))
    _, digest = cs.verify(folder, rev, split=cs.split_digest(rev, root))
    checkout = tmp_path / "checkout"
    subprocess.run(["git", "clone", "-q", str(root), str(checkout)], check=True)
    later = commit(root, git, "src/main/a.c", "int a = 3;\n")
    subprocess.run(["git", "-C", str(checkout), "pull", "-q"], check=True)
    cs.install(folder, checkout, later, digest, split=True)
    marker = json.loads((checkout / "build/us/.codesnap.json").read_text())
    assert marker["rev"] == later and marker["split"] == folder.name[6:]
    assert all((checkout / p).read_bytes() == b for p, b in SPLIT_FILES.items())
    moved = commit(root, git, "config/symbols.us.main.txt", "a = 0x4;\n")
    subprocess.run(["git", "-C", str(checkout), "pull", "-q"], check=True)
    with pytest.raises(ValueError, match="does not match the checkout"):
        cs.install(folder, checkout, moved, digest, split=True)


def test_a_split_manifest_is_no_revision_snapshot_and_back(tmp_path):
    root, _git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    split = cs.split_digest(rev, root)
    folder = cs.publish(root, rev, tmp_path / "snaps", split=split)
    with pytest.raises(ValueError):
        cs.verify(folder, rev)  # a split snapshot never passes as REV's full snapshot
    with pytest.raises(ValueError, match="digest mismatch"):
        cs.verify(folder, rev, split="e" * 64)


def test_code_entry_accepts_only_the_two_snapshot_folders(monkeypatch):
    monkeypatch.setattr(code_entry.os, "geteuid", lambda: 1000)
    monkeypatch.setenv("MJS_CPUS", "0")  # stop right after the folder check
    for folder in ("/mjs/runs/mml-codesnap/" + R, "/mjs/runs/mml-codesnap/split-" + "c" * 64):
        with pytest.raises(ValueError, match="MJS_CPUS"):
            code_entry.main([R, folder, "d" * 64, "ninja"])
    for folder in ("/mjs/runs/mml-codesnap/split-xyz", "/mjs/runs/other/split-" + "c" * 64,
                   "/mjs/runs/mml-codesnap/" + B):
        with pytest.raises(ValueError, match="invalid pinned snapshot"):
            code_entry.main([R, folder, "d" * 64, "ninja"])
