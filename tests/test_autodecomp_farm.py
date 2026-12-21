"""tools/autodecomp_farm.py and tools/autodecomp_job.py (no network, no game data, no build): the claims and family exclusions, the splice and the near-miss files
(immutable generations behind one pointer, never replacing a better swarm near-miss), the job's repair pass, and a whole run against the fake `ssh` / `farm` of
test_functest_farm.py (the real generated `adjob.sh` runs at once; a fake cc1 / maspsx / as and a fake diff.py stand in for the toolchain and the scoring): the table,
the near-miss folder, a lost job (one resubmit), the cleanup of the run folder."""
import importlib.util
import json
import os
import shutil
import stat
import sys
import time
from pathlib import Path

import pytest

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
sys.path.insert(0, str(TESTS))
import test_functest_farm as tf  # noqa: E402  (the fake ssh / farm; it also loads functest_farm as `functest_farm`)

sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import autodecomp_farm as ad  # noqa: E402
import autodecomp_job as job  # noqa: E402


# ---- the pure parts ---------------------------------------------------------------------------------------------------------------------
CLAIMS = """# Claims
| lane | scope | state |
|---|---|---|
| 3 | `func_80064060` and `st05:func_80100000` | done 2026-10-07 |
| 3 | `func_80011111` (m7-x) | in progress |
| match | `st05:func_80122222`, `src/ovl/st06/text.c` (the whole file) | in progress (m7-y) |
| 3 | `func_80033333` | not claimed: dead |
| decomp | `func_80044444`, `D_800B51B0`, `PL_WORK` | claimed |
"""


def test_claims_read_the_rows_that_are_not_done():
    names, scoped, paths = ad.parse_claims(CLAIMS)
    assert names == {"func_80011111", "func_80044444"}
    assert scoped == {("st05", "func_80122222")}
    assert paths == {"src/ovl/st06/text.c"}
    c = lambda f, u: {"function": f, "unit": u}  # noqa: E731
    claims = (names, scoped, paths)
    assert ad.is_claimed(c("func_80011111", "main/game"), "src/main/game.c", claims)
    assert ad.is_claimed(c("func_80122222", "st05/text"), "src/ovl/st05/text.c", claims)
    assert not ad.is_claimed(c("func_80122222", "st06/text"), "src/ovl/st06x.c", claims)       # scoped to st05
    assert ad.is_claimed(c("func_80199999", "st06/text"), "src/ovl/st06/text.c", claims)         # a whole claimed file
    assert not ad.is_claimed(c("func_80064060", "main/game"), "src/main/game.c", claims)         # done
    assert ad.is_claimed(c("func_80101111", "st06/text_80100000"), "src/ovl/st06/text_80100000.c", claims)      # a split file of the claimed text.c
    assert not ad.is_claimed(c("func_80101111", "st07/text_80100000"), "src/ovl/st07/text_80100000.c", claims)


def test_family_skips_keep_one_of_an_all_asm_family_and_none_of_an_apply_family():
    cands = [{"unit": "st05/text", "function": f} for f in ("func_a", "func_b", "func_c", "func_d")]
    fams = [{"cls": "match", "targets": [{"unit": "st05", "name": "func_b"}, {"unit": "st05", "name": "func_a"}]},
            {"cls": "apply", "targets": [{"unit": "st05", "name": "func_c"}, {"unit": "st09", "name": "func_c"}]},
            {"cls": "done", "targets": [{"unit": "st05", "name": "func_d"}]}]
    assert ad.family_skips(cands, fams) == {("st05", "func_b"), ("st05", "func_c")}


def test_splice_puts_markers_around_the_draft_and_keeps_the_rest():
    text = "a\nINCLUDE_ASM(\"x\", f);\nb\n"
    assert ad.splice(text, 1, "void f() {\n}\n") == "a\nextern int __ad_begin__;\nvoid f() {\n}\nextern int __ad_end__;\nb\n"


def draft_dict(unit="st05/text", func="func_80100000", patch=None, block="void func_80100000(void) {\n}\n"):
    patch = patch if patch is not None else (f'--- a/src/ovl/{unit}.c\n+++ b/src/ovl/{unit}.c\n@@ -1,3 +1,4 @@\n a\n-INCLUDE_ASM("asm/x", {func});\n+void {func}(void) {{\n+}}\n b\n')
    return {"unit": unit, "func": func, "patch": patch, "block": block}


def current(nm, k):
    """The files of the current generation of near-miss `k`, read the way the feeder must: the pointer once, then the immutable folder."""
    g = ad.nearmiss_generation(nm, k)
    assert g is not None
    return {n: (g / n).read_text() for n in ("patch", "c", "score")}


def test_nearmiss_generation_in_the_published_layout(tmp_path):
    d = draft_dict()
    assert ad.write_nearmiss(tmp_path, d, 7, "abc1234", "2026-10-24T10:00:00") == "written"
    k = "st05-text-func_80100000"
    cur = current(tmp_path, k)
    assert cur["patch"] == d["patch"] and cur["c"] == d["block"]
    assert cur["score"] == "score=7 item=st05/text func=func_80100000 base=abc1234 tree=autodecomp at=2026-10-24T10:00:00\n"
    assert not list(tmp_path.glob("*.tmp")) and not list(tmp_path.glob(f"{k}.patch")) and not list(tmp_path.glob(f"{k}.score"))      # no flat file: a reader does not see half of a candidate
    assert ad.write_nearmiss(tmp_path, d, 7, "abc1234", "x") == "written"        # our own earlier near-miss is replaced (a swarm's is kept: the test below)
    assert ad.write_nearmiss(tmp_path, d, 3, "abc1234", "x") == "written"        # better: replaced
    assert current(tmp_path, k)["score"].startswith("score=3 ")


def test_nearmiss_refuses_what_the_feeder_would_reject(tmp_path):
    assert ad.write_nearmiss(tmp_path, draft_dict(unit="logo/text"), 1, "abc1234", "x").startswith("skipped: unit logo/text")
    assert ad.write_nearmiss(tmp_path, draft_dict(unit="main/game"), 1, "abc1234", "x").startswith("skipped: unit main/game")      # the feeder rejects a main patch
    assert ad.write_nearmiss(tmp_path, draft_dict(patch="+nothing\n"), 1, "abc1234", "x").startswith("skipped: the patch")
    assert ad.write_nearmiss(tmp_path, draft_dict(unit="st0a/text_80108794"), 0, "abc1234", "x") == "written"      # a score 0 draft is a near-miss of 0 lines
    assert not list(tmp_path.glob("logo*"))


@pytest.mark.parametrize("unit", ["shl_02/aimed_shot", "st00/scene_cues", "support/support_screen", "st01/title_screen",
                                  "st05/text", "st0a/text_80108794"])
def test_nearmiss_takes_a_descriptive_or_address_stem(tmp_path, unit):
    """m7-filenames1fix1 (review finding 2): a renamed overlay unit's near-miss is written like an address-named one's."""
    assert ad.write_nearmiss(tmp_path, draft_dict(unit=unit), 1, "abc1234", "x") == "written"


@pytest.mark.parametrize("unit", ["st05/../text", "st05/a/b", "st05/Aimed", "st05/", "st05/text_8010A9c8x", "st05/9x", "st05/a.c",
                                  "st05/aimed shot", "st05/text\n", "main/camera", "st05/aimed-shot"])
def test_nearmiss_refuses_an_unsafe_stem(tmp_path, unit):
    assert ad.write_nearmiss(tmp_path, draft_dict(unit=unit), 1, "abc1234", "x").startswith("skipped: unit")
    assert not [p for p in tmp_path.rglob("*") if p.is_file()]


def test_summary_counts():
    rows = [["f1", "u", 8, "yes", "no", 0, 0, "", "written", ""], ["f2", "u", 8, "yes", "yes", 900, 4, "", "written", ""], ["f3", "u", 8, "yes", "no", 9000, 40, "", "", ""],
            ["f4", "u", 8, "no", "no", "", "", "", "", "err"], ["f5", "u", 8, "yes", "no", 100, 2, "", "kept", ""]]
    s = ad.summarize(rows)
    assert "functions in the table: 5" in s and "drafts that compile: 4 (1 after the repair pass)" in s
    assert "0: 1, 1-300: 1, 301-1500: 1, 1501-5000: 0, >5000: 1" in s and "written for the feeder: 2 (kept the swarm's own: 1)" in s


# ---- the job ----------------------------------------------------------------------------------------------------------------------------
def test_repair_changes_only_what_it_should():
    draft = "? helper(s32 a);\nvoid f(void) {\n    s32 x;\n    x = cond ? a : b;\n    M2C_ERROR(/* bad */);\n    use(foo, bar(1));\n}\n"
    err = "x.c:3: `foo' undeclared (first use this function)\nx.c:4: `bar' undeclared (first use this function)\n"
    new = job.repair(draft, err)
    assert "s32 helper(s32 a);" in new and "cond ? a : b" in new and "M2C_ERROR" not in new
    assert "extern s32 foo;" in new and "s32 bar();" in new and "extern s32 bar;" not in new
    assert job.repair("void f(void) {\n}\n", "") is None                       # nothing to change: no second compile


def test_split_draft_needs_both_markers():
    text = "x;\nextern int __ad_begin__;\nDRAFT\nextern int __ad_end__;\ny;\n"
    b, d, a = job.split_draft(text)
    assert d == "DRAFT\n" and b.endswith("__ad_begin__;\n") and a.startswith("extern int __ad_end__")
    assert job.split_draft("extern int __ad_end__;\nextern int __ad_begin__;\n") is None and job.split_draft("x\n") is None


FAKE_CC1 = '''#!{python}
import sys
import time
t = sys.stdin.read()
if "BROKEN_TYPE" in t:
    sys.stderr.write("x.c:1: parse error before `BROKEN_TYPE'\\n")
    sys.exit(1)
if "foo_undeclared" in t and "extern s32 foo_undeclared;" not in t:
    sys.stderr.write("x.c:2: `foo_undeclared' undeclared (first use this function)\\n")
    sys.exit(1)
sys.stdout.write(t)
'''
FAKE_AS = '''#!{python}
import sys
import time
out = sys.argv[sys.argv.index("-o") + 1]
open(out, "wb").write(sys.stdin.buffer.read())
'''
FAKE_DIFF = '''def function_symbols(path):
    return {"func_ok": 1, "func_far": 1, "func_zero": 1, "func_rep": 1}


def diff_function(root, func, base, target, context=3):
    score = {"func_ok": 300, "func_far": 9000, "func_zero": 0, "func_rep": 40}[func]
    return score, score // 100, "", None
'''


@pytest.fixture
def toolkit(tmp_path):
    """A fake toolchain folder (fake cc1 / maspsx / as, a venv python) and a fake tree root (tools/diff.py, the job, an expected object)."""
    tool = tmp_path / "tool"
    for rel, body in (("bin/fake/cc1", FAKE_CC1), ("bin/fake/as", FAKE_AS)):
        p = tool / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(body.replace("{python}", sys.executable))
        p.chmod(0o755)
    (tool / "tools/maspsx").mkdir(parents=True)
    (tool / "tools/maspsx/maspsx.py").write_text("import sys\nsys.stdout.write(sys.stdin.read())\n")
    (tool / ".venv/bin").mkdir(parents=True)
    (tool / ".venv/bin/python").symlink_to(sys.executable)
    root = tmp_path / "tree"
    (root / "tools").mkdir(parents=True)
    shutil.copy(ROOT / "tools/autodecomp_job.py", root / "tools/autodecomp_job.py")
    (root / "tools/diff.py").write_text(FAKE_DIFF)
    (root / "expected/us").mkdir(parents=True)
    (root / "expected/us/u.o").write_bytes(b"expected object")
    return tool, root


def recipe(tool):
    return {"cc1": [str(tool / "bin/fake/cc1")], "maspsx": [str(tool / ".venv/bin/python"), "tools/maspsx/maspsx.py"], "as": [str(tool / "bin/fake/as")]}


SRC_TEXT = 'a\nINCLUDE_ASM("asm/x", {func});\nb\n'


def fake_preprocess(root, unit, source, text, scratch, key, cpp_root=None):
    """The unit text as the preprocessed text (the fake tree has no cpp): the markers and what is around them stay."""
    return text, {}, 0


def drafts_for(tool, items):
    out = {}
    for i, (func, body) in enumerate(items, 1):
        key = f"f{i:04d}"
        text, block = SRC_TEXT.format(func=func), f"void {func}(void) {{ {body} }}\n"
        out[key] = {"key": key, "func": func, "unit": "st05/text", "source": "src/ovl/st05/text.c", "block": block,
                    "patch": ad.make_patch("src/ovl/st05/text.c", text, ad.draft_text(text, 1, block)), "text": text, "idx": 1, "cpp_root": None, "fields": {},
                    "pre": ad.splice(text, 1, block), "recipe": recipe(tool), "object": "expected/us/u.o", "cand": {"function": func, "unit": "st05/text", "bytes": 16}}
    return out


def test_job_compiles_repairs_and_scores(toolkit, tmp_path, monkeypatch):
    tool, root = toolkit
    run = tmp_path / "run"
    ds = drafts_for(tool, [("func_ok", "int a;"), ("func_rep", "foo_undeclared = 1;"), ("func_far", "int c;"), ("func_zero", "BROKEN_TYPE q;")])
    monkeypatch.setattr(ad, "ROOT", root)
    monkeypatch.setattr(ad, "SCORE_FILES", ("tools/diff.py",))
    r = ad.AdRun.__new__(ad.AdRun)
    r.drafts, r.a, r.job_tool = ds, type("A", (), {"tool_dir": str(tool)})(), str(tool)
    files = r.static_files(sorted(ds))
    files["in/b001.txt"] = ("\n".join(sorted(ds)).encode() + b"\n", 0o644)
    for rel, (data, mode) in files.items():
        p = run / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    assert job.main(["--run", str(run), "--tool", str(tool), "b001"]) == 0
    res = {k: json.loads((run / "res" / f"{k}.out").read_text()) for k in ds}
    assert res["f0001"]["compiled"] and not res["f0001"]["repaired"] and res["f0001"]["score"] == 300 and res["f0001"]["lines"] == 3
    assert res["f0002"]["compiled"] and res["f0002"]["repaired"] and res["f0002"]["score"] == 40          # the one repair pass declared the name
    assert res["f0003"]["score"] == 9000
    assert not res["f0004"]["compiled"] and "BROKEN_TYPE" in res["f0004"]["error"] and res["f0004"]["score"] is None
    assert (run / "res/f0001.meta").read_text().startswith("rc=0 secs=")
    before = (run / "res/f0001.meta").read_text()
    assert job.main(["--run", str(run), "--tool", str(tool), "b001"]) == 0 and (run / "res/f0001.meta").read_text() == before       # a job run again skips what it did


# ---- a whole run against the fake farm --------------------------------------------------------------------------------------------------
@pytest.fixture
def env(tmp_path, monkeypatch, toolkit):
    (tmp_path / "farmenv").mkdir()
    e = tf.Env(tmp_path / "farmenv", monkeypatch)
    tool, root = toolkit
    monkeypatch.setattr(ad, "ROOT", root)
    monkeypatch.setattr(ad, "SCORE_FILES", ("tools/diff.py",))
    monkeypatch.setattr(ad.pf, "toolchain_manifest", lambda r, sh: ["tools/maspsx/maspsx.py"])
    local = tmp_path / "local-tree"                                # the "tree" whose toolchain files are compared with the folder's: the same bytes
    (local / "tools/maspsx").mkdir(parents=True)
    shutil.copy(tool / "tools/maspsx/maspsx.py", local / "tools/maspsx/maspsx.py")
    monkeypatch.setattr(ad.pf, "ROOT", local)
    monkeypatch.setenv("AUTODECOMP_FARM_FAST", "1")
    e.tool, e.root = tool, root
    return e


def run_args(env, *extra):
    return ad.parse(["--remote", "fake@host", "--ssh", str(env.bin / "ssh"), "--runs-dir", str(env.runs), "--data-dir", str(env.data), "--tool-dir", str(env.tool),
                     "--where", "nfs", "--max-jobs", "3", "--deadline", "60"] + list(extra))


def test_a_whole_run_returns_every_result_and_cleans_up(env):
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_rep", "foo_undeclared = 1;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_zero", "BROKEN_TYPE q;")])
    code, results, njobs, wall = ad.run_farm(run_args(env), ds, lambda m: None)
    assert code == 0 and njobs >= 1 and set(results) == set(ds)
    assert [results[k]["score"] for k in sorted(ds)] == [300, 40, 9000, 0, None]
    assert results["f0005"]["compiled"] is False
    assert not (env.runs.exists() and list(env.runs.glob("*")))
    submits = env.calls("map")
    assert submits and all("--where" in s and s[s.index("--where") + 1] == "nfs" for s in submits) and "-c" in submits[0] and submits[0][submits[0].index("-c") + 1] == "1"
    assert "mml-ad-" in " ".join(submits[0])


def node_args(env, *extra):
    """--where local: the run uses the node's own copy of the toolchain (a sibling folder of the container's)."""
    return ["--where", "local", "--node-host", "node@box", "--node-config", str(env.node_cfg), "--node-runs-dir", str(env.node_runs), "--node-data-dir", str(env.node_data),
            "--node-tool-dir", str(env.tool.parent / "node-tool")] + list(extra)


def test_a_run_on_the_node_writes_its_toolchain_references_and_removes_them_with_the_run(env, monkeypatch):
    """Review of farmhits11, P1: AdRun had no `refs`, so a --where local / any run died at its first reference; the references are `ad-*`, and the run removes its own."""
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;")])
    refs = env.tool.parent / f".{env.tool.name}-refs"
    crefs = env.tool.parent / ".node-tool-refs"
    seen = []
    real = ad.AdRun.cleanup

    def spy(self):
        seen.append((sorted(p.name for p in refs.glob("*.ad-*")), sorted(p.name for p in crefs.glob("*.ad-*")), len(self.refs)))
        return real(self)
    monkeypatch.setattr(ad.AdRun, "cleanup", spy)
    code, results, njobs, wall = ad.run_farm(ad.parse(["--remote", "fake@host", "--ssh", str(env.bin / "ssh"), "--runs-dir", str(env.runs), "--data-dir", str(env.data),
                                                     "--tool-dir", str(env.tool), "--max-jobs", "2", "--deadline", "60"] + node_args(env)), ds, lambda m: None)
    assert code == 0 and set(results) == set(ds)
    ((container, node, n),) = seen
    assert len(container) == 1 and len(node) == 1 and n == 2                       # both sides name this run while it ran
    assert not list(refs.glob("*.ad-*")) and not list(crefs.glob("*.ad-*"))        # and none is left after cleanup


def test_the_prune_keeps_a_version_that_an_autodecomp_run_references(tmp_path):
    import subprocess
    d, e = tmp_path / "tc-v0000000000aa", tmp_path / "tc-v0000000000bb"
    for v in (d, e):
        v.mkdir()
        os.utime(v, (1, 1))
    refs = tmp_path / ".tc-refs"
    refs.mkdir()
    (refs / "-v0000000000aa.ad-0123456789abcdef").write_text("")
    (refs / "-v0000000000cc.ad-0123456789abcdee").write_text("")
    os.utime(refs / "-v0000000000cc.ad-0123456789abcdee", (1, 1))
    subprocess.run(["bash", "-c", pf_prune(tmp_path)], check=True)
    assert d.exists() and not e.exists()
    assert [p.name for p in refs.iterdir() if p.name != ".lock"] == ["-v0000000000aa.ad-0123456789abcdef"]      # the week-old one of a version that is gone expired


def pf_prune(parent):
    return ad.pf.prune_cmd(str(parent), "tc", "-vkeep", links=False)


def test_a_lost_job_is_resubmitted_once_and_its_drafts_come_back(env):
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_rep", "int r;")])
    env.cfg(lost=["b001"])
    code, results, njobs, wall = ad.run_farm(run_args(env, "--max-jobs", "2"), ds, lambda m: None)
    assert code == 0 and set(results) == set(ds) and all(r["compiled"] for r in results.values())
    assert len(env.calls("map")) == 2 and not list(env.runs.glob("*"))


def test_a_lost_and_an_oom_job_retry_once_together_within_max_jobs(env):
    """gate130 (review P2): functest_farm's retry_batches plans `again`, `slow` and `lost` under --max-jobs each; autodecomp plans their
    drafts again together, so its one retry map holds at most --max-jobs jobs (here 2 of the 4 single-draft batches they could give)."""
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_rep", "int r;")])
    env.cfg(lost=["b001"], oom=["b002"])
    code, results, njobs, wall = ad.run_farm(run_args(env, "--max-jobs", "2"), ds, lambda m: None)
    assert code == 0 and set(results) == set(ds) and all(r["compiled"] for r in results.values())
    maps = env.calls("map")
    assert len(maps) == 2
    retry = maps[1]
    assert len(retry[retry.index(":::") + 1:]) <= 2 and njobs <= 4


def test_the_resubmit_waits_against_the_one_deadline_of_the_run_not_a_fresh_one(env, monkeypatch):
    """One absolute deadline per run: the first wait and the retry's wait get the same `deadline_at`, so the retry only has what is left."""
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_rep", "int r;")])
    env.cfg(lost=["b001"])
    seen = []
    real = ad.AdRun.wait

    def spy(self, group, jobs, deadline_at):
        seen.append(deadline_at)
        return real(self, group, jobs, deadline_at)

    monkeypatch.setattr(ad.AdRun, "wait", spy)
    code, results, njobs, wall = ad.run_farm(run_args(env, "--max-jobs", "2"), ds, lambda m: None)
    assert code == 0 and len(seen) == 2 and seen[0] == seen[1]


def test_the_servbot_task_ends_every_key_and_a_resubmit_keeps_it(env, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "mml-task.7_x")
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_rep", "int r;")])
    env.cfg(lost=["b001"])
    code, results, njobs, wall = ad.run_farm(run_args(env, "--max-jobs", "2"), ds, lambda m: None)
    assert code == 0 and set(results) == set(ds)
    keys = [m[m.index("--key") + 1] for m in env.calls("map")]
    assert len(keys) == 2 and keys[0].endswith("-a1@mml-task.7_x") and keys[1].endswith("-a2@mml-task.7_x") and all(k.startswith("mml-ad-") and len(k) <= 100 for k in keys)
    assert not list(env.runs.glob("*"))


def test_no_servbot_task_means_no_tag(env):
    ds = drafts_for(env.tool, [("func_ok", "int a;")])
    code, results, njobs, wall = ad.run_farm(run_args(env), ds, lambda m: None)
    assert code == 0 and all("@" not in m[m.index("--key") + 1] for m in env.calls("map"))


def test_a_tag_too_long_for_a_key_is_refused_before_any_submit(env, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "T" * 90)
    ds = drafts_for(env.tool, [("func_ok", "int a;")])
    code, results, njobs, wall = ad.run_farm(run_args(env), ds, lambda m: None)
    assert code == 2 and results is None and not env.calls("map") and not list(env.runs.glob("*"))


def test_a_toolchain_that_differs_is_refused_before_any_submit(env):
    (env.tool / "tools/maspsx/maspsx.py").write_text("changed\n")
    ds = drafts_for(env.tool, [("func_ok", "int a;")])
    code, results, njobs, wall = ad.run_farm(run_args(env), ds, lambda m: None)
    assert code == 2 and results is None and not env.calls("map") and not list(env.runs.glob("*"))


def test_main_writes_the_table_and_the_nearmisses(env, tmp_path, monkeypatch, capsys):
    ds = drafts_for(env.tool, [("func_ok", "int a;"), ("func_far", "int c;"), ("func_zero", "int z;"), ("func_rep", "foo_undeclared = 1;")])
    skipped = [({"function": "func_claimed", "unit": "st05/text", "bytes": 8}, "claimed in docs/claims.md")]
    cands = [d["cand"] for d in ds.values()]
    monkeypatch.setattr(ad, "prepare_all", lambda a, root, say: (cands, ds, skipped))
    monkeypatch.setattr(ad, "preprocess", fake_preprocess)
    real_run = ad.subprocess.run                                                # the stand-in below must not call itself for the other commands (`servbot current`, ...)
    monkeypatch.setattr(ad.subprocess, "run", lambda *a, **k: type("R", (), {"stdout": "cafebabe\n", "returncode": 0})() if a and a[0][:2] == ["git", "rev-parse"] else real_run(*a, **k))
    out, nm = tmp_path / "out", tmp_path / "nm"
    nm.mkdir()
    (nm / "st05-text-func_ok.score").write_text("score=1 item=st05/text func=func_ok base=abc\n")      # the swarm kept a better one
    code = ad.main(["--remote", "fake@host", "--ssh", str(env.bin / "ssh"), "--runs-dir", str(env.runs), "--data-dir", str(env.data), "--tool-dir", str(env.tool),
                    "--where", "nfs", "--max-jobs", "2", "--out", str(out), "--nearmiss-dir", str(nm), "--cutoff", "1500"])
    assert code == 0
    table = next(out.glob("autodecomp-*.tsv")).read_text().splitlines()
    assert table[0].split("\t") == list(ad.COLUMNS)
    rows = {r.split("\t")[0]: r.split("\t") for r in table[1:]}
    assert rows["func_ok"][5] == "300" and rows["func_ok"][8] == "kept"
    assert rows["func_zero"][8] == "written" and rows["func_rep"][4] == "yes" and rows["func_rep"][8] == "written"
    assert rows["func_far"][5] == "9000" and rows["func_far"][8] == ""                       # over the cut-off: in the table only
    assert rows["func_claimed"][9].startswith("left out: claimed")
    assert current(nm, "st05-text-func_zero")["score"].startswith("score=0 item=st05/text func=func_zero base=cafebabe ")
    assert ad.nearmiss_generation(nm, "st05-text-func_far") is None and ad.nearmiss_generation(nm, "st05-text-func_ok") is None
    assert "drafts that compile: 4" in capsys.readouterr().out
    rep = current(nm, "st05-text-func_rep")["c"]                                          # the repaired draft: the one compiled and scored, with its added declaration
    assert rep.startswith("extern s32 foo_undeclared;\n") and "foo_undeclared = 1;" in rep
    assert "extern s32 foo_undeclared;" in current(nm, "st05-text-func_rep")["patch"]


def test_a_farm_error_writes_no_table(env, tmp_path, monkeypatch):
    ds = drafts_for(env.tool, [("func_ok", "int a;")])
    monkeypatch.setattr(ad, "prepare_all", lambda a, root, say: ([d["cand"] for d in ds.values()], ds, []))
    env.cfg(broken=["b001"])
    out, nm = tmp_path / "out", tmp_path / "nm"
    code = ad.main(["--remote", "fake@host", "--ssh", str(env.bin / "ssh"), "--runs-dir", str(env.runs), "--data-dir", str(env.data), "--tool-dir", str(env.tool),
                    "--where", "nfs", "--out", str(out), "--nearmiss-dir", str(nm)])
    assert code == 2 and not list(out.glob("*.tsv")) and not nm.exists() and not list(env.runs.glob("*"))


def test_bad_arguments_are_refused():
    for bad in (["--max-jobs", "0"], ["--max-jobs", "99"], ["--tool-dir", "relative/dir"], ["--remote", "no spaces here"], ["--mem", "lots"]):
        with pytest.raises(SystemExit):
            ad.parse(bad)
    with pytest.raises(SystemExit):
        ad.parse(["--text-source", "/no/such/folder"])


def test_a_run_longer_than_the_reference_lifetime_allows_is_refused(capsys):
    """A run's toolchain references count as dead after 7 days: a deadline and queue wait together beyond 2 days could outlast them."""
    for bad in (["--deadline", str(pf_max() + 1)], ["--deadline", "0"], ["--queue-wait", str(pf_max() + 1)], ["--queue-wait", "-5"],
                ["--deadline", str(pf_max()), "--queue-wait", "1"]):
        with pytest.raises(SystemExit):
            ad.parse(bad)
        assert "at most" in capsys.readouterr().err
    a = ad.parse(["--deadline", str(pf_max() - 60), "--queue-wait", "60"])
    assert a.deadline + a.queue_wait == pf_max() < ad.pf.REF_LIVE_MINS * 60


def pf_max():
    return ad.pf.MAX_WAIT


# ---- the struct repair ------------------------------------------------------------------------------------------------------------------
def test_mem_widths_read_the_asm_loads_and_stores():
    asm = "    lbu $v0, 0x1($a0)\n    lw $v1, 0x10($a0)\n    sh $v0, 8($a1)\n    sw $v0, 0x8($a0)\n    lw $a0, -4($sp)\n    addiu $v0, $a0, 3\n"
    assert ad.mem_widths(asm) == {"1": [1, "u"], "16": [4, "s"], "8": [4, "s"]}          # the widest at 8; the negative offset and the addiu are not fields


def test_void_pointer_reads_become_a_throwaway_struct():
    draft = "void f(void *arg0) {\n    void *temp_v0;\n    g((u32) arg0->unk1);\n    if (arg0->unk10 == 0xA) {\n        h(arg0->unk4);\n    }\n    temp_v0->unk0 = 1;\n}\n"
    fields = {"1": [1, "u"], "16": [4, "s"], "4": [2, "s"]}
    new = job.synth_structs(draft, fields)
    assert new.startswith("struct AdS_arg0 {\n    u8 pad0[1];\n    u8 unk1;\n    u8 pad2[2];\n    s16 unk4;\n    u8 pad6[10];\n    s32 unk10;\n};\n")
    assert "void f(struct AdS_arg0 *arg0)" in new and "struct AdS_temp_v0 *temp_v0;" in new and "s32 unk0;" in new
    assert job.synth_structs("void f(Foo *p) {\n    p->unk4 = 1;\n}\n", {}) == "void f(Foo *p) {\n    p->unk4 = 1;\n}\n"      # a named struct: left alone
    assert "s8 unk3;" in job.synth_structs("void f(void *a) {\n    a->unk3 = 1;\n    a->unk4 = 2;\n}\n", {"3": [4, "s"]})       # a word at 3 is misaligned and too wide: narrowed


def test_scalar_pointer_reads_become_a_struct_too():
    new = job.synth_structs("void f(u8 *arg0, s16 *b) {\n    arg0->unk2 = b->unk0;\n}\n", {"2": [1, "u"], "0": [2, "s"]})
    assert "void f(struct AdS_arg0 *arg0, struct AdS_b *b)" in new and "u8 unk2;" in new and "s16 unk0;" in new


def test_drop_known_decls_keeps_the_units_declarations():
    pre = "extern s16 D_800AD144[];\nvoid func_80101D94(s32 a);\nstatic s32 x;\nextern int __ad_begin__;\n"
    block = "extern s16 D_800AD144;\nvoid func_80101D94();\nextern s32 D_80099999;\nvoid func_8006888C(void *arg0) {\n    func_80101D94();\n}\n"
    assert ad.drop_known_decls(block, pre.split(ad.BEGIN)[0]) == "extern s32 D_80099999;\nvoid func_8006888C(void *arg0) {\n    func_80101D94();\n}\n"


def test_adopt_prototype_takes_the_headers_types_and_keeps_the_drafts_names():
    pre = "typedef struct Rec Rec;\nvoid func_8006888C(Rec *rec, u16 mode, unsigned char flag);\n"
    block = "void func_8006888C(void *arg0, s32 arg1, s32 arg2) {\n    func_80101D94();\n}\n"
    assert ad.adopt_prototype(block, "func_8006888C", pre) == "void func_8006888C(Rec *arg0, u16 arg1, unsigned char arg2) {\n    func_80101D94();\n}\n"
    assert ad.adopt_prototype("s32 func_1(void) {\n    return 1;\n}\n", "func_1", "u16 func_1(void);\n") == "u16 func_1(void) {\n    return 1;\n}\n"
    assert ad.adopt_prototype("void func_1(s32 arg0) {\n}\n", "func_1", "extern void *func_1(u8 *);\n") == "void *func_1(u8 *arg0) {\n}\n"


def test_adopt_prototype_leaves_what_it_cannot_match():
    block = "void func_1(s32 arg0, s32 arg1) {\n}\n"
    assert ad.adopt_prototype(block, "func_1", "void func_1(s32 a);\n") == block         # other parameter count
    assert ad.adopt_prototype(block, "func_1", "void func_1(void (*f)(void), s32 b);\n") == block      # a function-pointer parameter
    assert ad.adopt_prototype(block, "func_1", "void func_1(s32 a, ...);\n") == block
    assert ad.adopt_prototype(block, "func_1", "void func_2(s32 a, s32 b);\n") == block        # no prototype of this function


def test_text_source_gives_the_source_text_of_another_tree(tmp_path):
    (tmp_path / "src").mkdir()
    (tmp_path / "src/a.c").write_text("swarm text\n")
    a = ad.parse(["--text-source", str(tmp_path)])
    assert a.text_source == str(tmp_path)


def test_preprocess_runs_in_the_text_sources_tree_with_its_headers(tmp_path):
    other = tmp_path / "other"
    (other / "include").mkdir(parents=True)
    (other / "src/ovl/st05").mkdir(parents=True)
    (other / "include/probe.h").write_text("int from_the_other_trees_header;\n")
    pre, _recipe, _g = ad.preprocess(Path.cwd(), "st05/text_8011A194", "src/ovl/st05/text_8011A194.c", '#include "probe.h"\nint x;\n', tmp_path, "k", other)
    assert "from_the_other_trees_header" in pre


def test_nearmiss_replaces_its_own_earlier_one_but_keeps_the_swarms(tmp_path):
    d = draft_dict(unit="st0a/text_80108794")
    k = ad.nearmiss_key(d["unit"], d["func"])
    assert ad.write_nearmiss(tmp_path, d, 5, "abc1234", "x") == "written"
    assert ad.write_nearmiss(tmp_path, d, 9, "abc1234", "y") == "written"          # our own: replaced even by a worse (re-measured) one
    assert "score=9 " in current(tmp_path, k)["score"]
    (tmp_path / f"{k}.score").write_text(f"score=3 item={d['unit']} func={d['func']} base=abc1234 tree=swarm at=z\n")
    assert ad.write_nearmiss(tmp_path, d, 9, "abc1234", "w") == "kept"
    assert "score=9 " in current(tmp_path, k)["score"]


def test_a_flat_file_of_this_tools_older_layout_is_replaceable_not_kept(tmp_path):
    d = draft_dict()
    k = ad.nearmiss_key(d["unit"], d["func"])
    (tmp_path / f"{k}.score").write_text(f"score=1 item={d['unit']} func={d['func']} base=abc tree=autodecomp at=z\n")
    assert ad.write_nearmiss(tmp_path, d, 9, "abc1234", "w") == "written"
    assert (tmp_path / f"{k}.score").read_text().startswith("score=1 ")          # the old flat file is left alone; the feeder ignores flat tree=autodecomp files


def test_a_reader_keeps_a_consistent_candidate_while_a_writer_publishes(tmp_path):
    d1, d2 = draft_dict(block="void func_80100000(void) {\n/* one */\n}\n"), draft_dict(block="void func_80100000(void) {\n/* two */\n}\n")
    k = "st05-text-func_80100000"
    assert ad.write_nearmiss(tmp_path, d1, 5, "b1", "x") == "written"
    g1 = ad.nearmiss_generation(tmp_path, k)
    hashed = (g1 / "patch").read_text()                         # what the feeder hashed ...
    assert ad.write_nearmiss(tmp_path, d2, 4, "b2", "y") == "written"       # ... a new run publishes in between ...
    assert (g1 / "patch").read_text() == hashed and (g1 / "c").read_text() == d1["block"] and "base=b1" in (g1 / "score").read_text()      # ... and the folder it holds is unchanged
    g2 = ad.nearmiss_generation(tmp_path, k)
    assert g2 != g1 and (g2 / "c").read_text() == d2["block"] and "base=b2" in (g2 / "score").read_text()      # a reader that starts now sees the new candidate, whole
    assert not [p for p in tmp_path.iterdir() if p.name.endswith(".tmp")]


def test_two_writers_of_one_near_miss_do_not_share_temporary_names(tmp_path):
    import threading
    k = "st05-text-func_80100000"
    ds = [draft_dict(block=f"void func_80100000(void) {{\n/* {i} */\n}}\n") for i in range(8)]
    errs, res = [], []
    def go(i):
        try:
            res.append(ad.write_nearmiss(tmp_path, ds[i], 10 + i, f"b{i}", "x"))
        except BaseException as e:  # noqa: BLE001
            errs.append(e)
    ts = [threading.Thread(target=go, args=(i,)) for i in range(8)]
    [t.start() for t in ts]
    [t.join() for t in ts]
    assert not errs and res == ["written"] * 8
    cur = current(tmp_path, k)
    assert any(cur["c"] == d["block"] for d in ds)                          # the pointer names one whole candidate
    assert len(cur["c"]) and f"base=b{[d['block'] for d in ds].index(cur['c'])} " in cur["score"]      # its three files agree
    assert not [p for p in tmp_path.iterdir() if p.name.endswith(".tmp")]
    assert not [p for p in (tmp_path / ".gen" / k).iterdir() if p.name.startswith(".tmp-")]


def test_old_generations_are_pruned_only_after_the_grace_period(tmp_path, monkeypatch):
    d = draft_dict()
    k = "st05-text-func_80100000"
    gens = tmp_path / ".gen" / k
    for i in range(6):
        assert ad.write_nearmiss(tmp_path, {**d, "block": f"void f{i}(void) {{\n}}\n"}, 10 - i, "b", "x") == "written"
    assert len(list(gens.iterdir())) == 6                       # nothing is retired for GEN_GRACE yet: a reader that took a path a minute ago still finds its files
    names = sorted(p.name for p in gens.iterdir())
    for p in gens.iterdir():
        os.utime(p, (1, 1))                                     # everything old by creation: that does not start the grace
    stale = gens / ".tmp-abandoned"
    stale.mkdir()
    os.utime(stale, (1, 1))
    assert ad.write_nearmiss(tmp_path, {**d, "block": "void g(void) {\n}\n"}, 1, "b", "x") == "written"
    assert len(list(gens.iterdir())) == 7 and not stale.exists()      # the abandoned temporary is gone, the retired ones stay
    for p in names[:-(ad.GEN_KEEP - 1)]:
        os.utime(gens / p / ".retired", (1, 1))                 # the retirement is now long ago
    assert ad.write_nearmiss(tmp_path, {**d, "block": "void h(void) {\n}\n"}, 0, "b", "x") == "written"
    left = sorted(p.name for p in gens.iterdir())
    assert len(left) == ad.GEN_KEEP + 1 and left[0] == names[-(ad.GEN_KEEP - 1)]       # the long-retired ones are deleted; the one retired just now stays
    assert ad.nearmiss_generation(tmp_path, k) is not None and "void h(void)" in current(tmp_path, k)["c"]


def test_the_copies_a_reader_took_stay_readable_after_the_generation_is_deleted(tmp_path):
    """Reader contract: copy `patch`, `c` and `score` out when acquiring, use only the copies; the generation may then be pruned at any time."""
    d = draft_dict()
    k = "st05-text-func_80100000"
    assert ad.write_nearmiss(tmp_path, {**d, "block": "void first(void) {\n}\n"}, 20, "b", "x") == "written"
    first = ad.nearmiss_generation(tmp_path, k)
    copies = ad.acquire_nearmiss(tmp_path, k, tmp_path / "mine")
    assert set(copies) == {"patch", "c", "score"} and all(p.parent == tmp_path / "mine" for p in copies.values())
    assert copies["c"].read_text() == "void first(void) {\n}\n" and copies["patch"].read_text() == d["patch"] and "score=20 " in copies["score"].read_text()
    for i in range(ad.GEN_KEEP):                                # newer generations retire the first one, then it is deleted after the grace
        assert ad.write_nearmiss(tmp_path, {**d, "block": f"void n{i}(void) {{\n}}\n"}, 10 - i, "b", "x") == "written"
    ad.prune_generations(tmp_path / ".gen" / k, now=time.time() + 1)
    ad.prune_generations(tmp_path / ".gen" / k, now=time.time() + ad.GEN_GRACE + 60)
    assert not first.exists()
    assert copies["c"].read_text() == "void first(void) {\n}\n" and copies["patch"].read_text() == d["patch"] and "score=20 " in copies["score"].read_text()
    assert ad.acquire_nearmiss(tmp_path, "st05-text-func_nothere", tmp_path / "x") is None and not (tmp_path / "x").exists()


def test_an_old_current_generation_stays_readable_for_the_grace_after_it_is_retired(tmp_path):
    d = draft_dict()
    k = "st05-text-func_80100000"
    gens = tmp_path / ".gen" / k
    assert ad.write_nearmiss(tmp_path, {**d, "block": "void first(void) {\n}\n"}, 20, "b", "x") == "written"
    first = ad.nearmiss_generation(tmp_path, k)
    os.utime(first, (1, 1))                                     # current for a long time
    for i in range(ad.GEN_KEEP - 1):
        assert ad.write_nearmiss(tmp_path, {**d, "block": f"void n{i}(void) {{\n}}\n"}, 10 - i, "b", "x") == "written"
    assert first.is_dir() and not (first / ".retired").exists()  # still among the newest GEN_KEEP
    assert ad.write_nearmiss(tmp_path, {**d, "block": "void last(void) {\n}\n"}, 1, "b", "x") == "written"
    assert (first / ".retired").exists() and (first / "patch").is_file()      # retired now: the grace starts here, not at its creation
    ad.prune_generations(gens, now=time.time() + ad.GEN_GRACE - 60)
    assert (first / "c").is_file()                              # a reader that took its path just before the retirement still finds the files
    ad.prune_generations(gens, now=time.time() + ad.GEN_GRACE + 60)
    assert not first.exists() and len(list(gens.iterdir())) == ad.GEN_KEEP


# ---- the near-miss is the draft that was scored -----------------------------------------------------------------------------------------
def scored(tool, root, tmp_path, monkeypatch, body="foo_undeclared = 1;", func="func_rep"):
    """(draft, job result) of one draft run through the real job on the fake toolchain."""
    ds = drafts_for(tool, [(func, body)])
    monkeypatch.setattr(ad, "ROOT", root)
    monkeypatch.setattr(ad, "SCORE_FILES", ("tools/diff.py",))
    monkeypatch.setattr(ad, "preprocess", fake_preprocess)
    run = tmp_path / "run"
    r = ad.AdRun.__new__(ad.AdRun)
    r.drafts, r.a, r.job_tool = ds, type("A", (), {"tool_dir": str(tool)})(), str(tool)
    files = r.static_files(sorted(ds))
    files["in/b001.txt"] = ("\n".join(sorted(ds)).encode() + b"\n", 0o644)
    for rel, (data, mode) in files.items():
        p = run / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    assert job.main(["--run", str(run), "--tool", str(tool), "b001"]) == 0
    return ds["f0001"], json.loads((run / "res/f0001.out").read_text())


def test_a_repaired_near_miss_is_the_draft_that_compiled_and_was_scored(toolkit, tmp_path, monkeypatch):
    tool, root = toolkit
    d, res = scored(tool, root, tmp_path, monkeypatch)
    assert res["compiled"] and res["repaired"] and res["score"] == 40 and "extern s32 foo_undeclared;" in res["draft"]
    shown, why = ad.nearmiss_draft(root, d, res, tmp_path)
    assert why is None and shown["block"].startswith("extern s32 foo_undeclared;\n")
    assert shown["block"] != d["block"] and shown["patch"] != d["patch"] and "+extern s32 foo_undeclared;" in shown["patch"]
    assert ad.patch_applies(d["source"], d["text"], shown["patch"], ad.draft_text(d["text"], d["idx"], shown["block"]))
    # the published block compiles by itself, with the job's own stages, and is what the job scored
    spliced = ad.splice(d["text"], d["idx"], shown["block"])
    ok, err = job.compile_text(spliced, {"recipe": d["recipe"]}, tool, tmp_path / "np.o")
    assert ok, err
    assert tmp_path.joinpath("np.o").is_file() and job.split_draft(spliced)[1].split() == res["draft"].split()


def test_a_draft_that_compiled_as_it_was_is_published_as_it_was(toolkit, tmp_path, monkeypatch):
    tool, root = toolkit
    d, res = scored(tool, root, tmp_path, monkeypatch, body="int a;", func="func_ok")
    shown, why = ad.nearmiss_draft(root, d, res, tmp_path)
    assert why is None and shown["block"] == d["block"] and shown["patch"] == d["patch"]


def test_a_repaired_near_miss_that_is_not_the_scored_draft_is_not_published(toolkit, tmp_path, monkeypatch):
    tool, root = toolkit
    d, res = scored(tool, root, tmp_path, monkeypatch)
    assert ad.nearmiss_draft(root, d, {**res, "draft": res["draft"] + "extern s32 other;\n"}, tmp_path)[0] is None       # the job compiled something else
    assert ad.nearmiss_draft(root, d, {k: v for k, v in res.items() if k != "draft"}, tmp_path)[1] == "the job did not return the repaired draft"
    assert ad.nearmiss_draft(root, d, {**res, "repair_error": ""}, tmp_path)[1] == "the repair changes nothing in the draft"
    assert ad.nearmiss_draft(root, {**d, "pre": d["pre"].replace("b\n", "c\n")}, res, tmp_path)[1] == "the repaired draft is not the one the job compiled"      # the unit around it differs
    assert ad.nearmiss_draft(root, {**d, "text": d["text"] + "x\n"}, res, tmp_path)[0] is None            # the unit's text is not the one the job compiled


def test_patch_applies_checks_the_result_exactly():
    text = "a\nINCLUDE_ASM(\"asm/x\", f);\nb\n"
    new = ad.draft_text(text, 1, "int f;\n")
    patch = ad.make_patch("src/x.c", text, new)
    assert ad.patch_applies("src/x.c", text, patch, new)
    assert not ad.patch_applies("src/x.c", text, patch, new + "more\n")
    assert not ad.patch_applies("src/x.c", "other\n", patch, new)
    assert ad.tokens('# 1 "x.c"\nint  a;\n  # 2 "y.h"\nb c\n') == ["int", "a;", "b", "c"]
