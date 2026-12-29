"""Tests for tools/docsplit.py, including planted faults and Contract Matrix (a)-(f)."""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import docsplit  # noqa: E402


def _init_repo(tmp_path: Path, files: dict[str, str | bytes]) -> Path:
    """Create a real git repo in tmp_path with FILES committed."""
    tmp_path.mkdir(parents=True, exist_ok=True)
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    subprocess.run(["git", "config", "user.email", "test@example.com"], cwd=tmp_path, check=True)
    subprocess.run(["git", "config", "user.name", "Test"], cwd=tmp_path, check=True)
    for rel, content in files.items():
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            p.write_bytes(content)
        else:
            p.write_text(content, encoding="utf-8")
    subprocess.run(["git", "add", "-A"], cwd=tmp_path, check=True)
    subprocess.run(["git", "commit", "-q", "-m", "init"], cwd=tmp_path, check=True)
    return tmp_path


SAMPLE_DOC = """\
# Sample Guide

Intro paragraph before any chapter. See [Beta](#beta-section) for details.

## Alpha

First plain sentence of Alpha. Second sentence here.

### Sub Alpha

Link to [Beta](#beta-section) and back to [Title](#sample-guide) and [self](#sub-alpha).

```markdown
## Fake Chapter Inside Backtick Fence
[not a link](#broken-inside-fence)
```

~~~text
## Fake Chapter Inside Tilde Fence
~~~

Inline code `[not a link](#broken-inline)` stays untouched.

## Beta Section

Beta body text here.

### Shared Sub

Unique detail in Beta.

## Gamma (`build/pc/` & D9!)

Gamma body text.

### Shared Sub

Ambiguous subheading also in Gamma.
"""


# --- Core rules & planted faults ---------------------------------------------------------------------------------------------

def test_basic_plan_write_and_roundtrip_byte_for_byte(tmp_path):
    repo = _init_repo(tmp_path, {"docs/guide.md": SAMPLE_DOC})
    orig_bytes = (repo / "docs/guide.md").read_bytes()

    # --plan prints targets and sizes without modifying disk.
    rc = docsplit.main(["--plan", "--doc", "docs/guide.md", "--root", str(repo)])
    assert rc == 0
    assert not (repo / "docs/guide").exists()
    assert (repo / "docs/guide.md").read_bytes() == orig_bytes

    # --write splits, writes index and chapters, and passes --check-links.
    rc = docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)])
    assert rc == 0
    assert (repo / "docs/guide/alpha.md").is_file()
    assert (repo / "docs/guide/beta-section.md").is_file()
    assert (repo / "docs/guide/gamma-build-pc-d9.md").is_file()
    # Fenced ## lines were NOT turned into chapters.
    assert sorted(p.name for p in (repo / "docs/guide").iterdir()) == [
        "alpha.md", "beta-section.md", "gamma-build-pc-d9.md",
    ]
    index_txt = (repo / "docs/guide.md").read_text(encoding="utf-8")
    assert docsplit.SPLIT_MARKER_PREFIX in index_txt
    assert "[Alpha](guide/alpha.md) — First plain sentence of Alpha." in index_txt
    assert "[Beta](guide/beta-section.md#beta-section)" in index_txt

    # Internal links inside chapters were rewritten accurately.
    alpha_txt = (repo / "docs/guide/alpha.md").read_text(encoding="utf-8")
    assert "[Beta](beta-section.md#beta-section)" in alpha_txt
    assert "[Title](../guide.md#sample-guide)" in alpha_txt
    assert "[self](#sub-alpha)" in alpha_txt
    assert "[not a link](#broken-inside-fence)" in alpha_txt
    assert "`[not a link](#broken-inline)`" in alpha_txt

    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo)]) == 0


def test_planted_fault_roundtrip_detects_single_byte_corruption(tmp_path):
    repo = _init_repo(tmp_path, {"docs/guide.md": SAMPLE_DOC})
    plan = docsplit.build_plan(repo, "docs/guide.md", "docs/guide")
    orig_bytes = (repo / "docs/guide.md").read_bytes()

    # Clean plan passes round-trip verifier.
    seps = [ch.trailing_sep for ch in plan.chapters]
    docsplit.verify_roundtrip(orig_bytes, plan.preamble_out, plan.chapters_out, plan.internal_rewrites, trailing_seps=seps)

    # Planted fault 1: drop one line/character in chapter 1.
    bad_chapters = list(plan.chapters_out)
    bad_chapters[1] = bad_chapters[1].replace("Beta body text here.", "Beta body text her.")
    with pytest.raises(docsplit.DocSplitVerifyError, match="byte mismatch"):
        docsplit.verify_roundtrip(orig_bytes, plan.preamble_out, bad_chapters, plan.internal_rewrites, trailing_seps=seps)

    # Planted fault 2: tamper with a rewrite span's old_text to a non-link string.
    bad_span = docsplit.RewriteSpan(owner=0, start=0, end=5, old_text="## Al", new_text="## Al")
    with pytest.raises(docsplit.DocSplitVerifyError, match="non-link rewrite"):
        docsplit.verify_roundtrip(orig_bytes, plan.preamble_out, plan.chapters_out, [bad_span], trailing_seps=seps)


def test_relative_links_inside_chapters_rebased_and_roundtripped(tmp_path):
    doc = (
        "# Guide\n\n"
        "Preamble link stays at index depth: [Sibling](sibling.md).\n\n"
        "## Chapter One\n\n"
        "See [Sibling](sibling.md#sec), [Sub](sub/opt.md), and [Web](https://example.com).\n"
    )
    repo = _init_repo(tmp_path, {
        "docs/guide.md": doc,
        "docs/sibling.md": "# Sibling\n\n## Sec\n\nDetails.\n",
        "docs/sub/opt.md": "# Opt\n\nDetails.\n",
    })
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)]) == 0
    index_txt = (repo / "docs/guide.md").read_text(encoding="utf-8")
    assert "[Sibling](sibling.md)" in index_txt
    ch_txt = (repo / "docs/guide/chapter-one.md").read_text(encoding="utf-8")
    assert "[Sibling](../sibling.md#sec)" in ch_txt
    assert "[Sub](../sub/opt.md)" in ch_txt
    assert "[Web](https://example.com)" in ch_txt
    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo)]) == 0


def test_duplicate_headings_and_odd_characters(tmp_path):
    doc = (
        "# Title\n\n"
        "## Setup\n\nFirst setup.\n\n"
        "## Setup\n\nSecond setup.\n\n"
        "## Setup 2\n\nThird heading colliding with suffix.\n\n"
        "## ???\n\nOdd punctuation only.\n\n"
        "## !!!\n\nSecond odd punctuation only.\n"
    )
    repo = _init_repo(tmp_path, {"docs/d.md": doc})
    plan = docsplit.build_plan(repo, "docs/d.md", "docs/d")
    slugs = [ch.slug for ch in plan.chapters]
    assert slugs == ["setup", "setup-2", "setup-2-2", "chapter", "chapter-2"]
    assert len(set(slugs)) == len(slugs)
    for s in slugs:
        assert docsplit.SLUG_RE.fullmatch(s)


def test_oversized_chapter_reported_not_cut_with_boundary_fault(tmp_path):
    # Chapter 1 is exactly at the limit; Chapter 2 is 1 byte over.
    body_small = "## Small\n\n" + "a" * 90 + "\n"  # 101 bytes
    body_big = "## Big\n\n" + "b" * 94 + "\n"      # 103 bytes
    doc = "# T\n\n" + body_small + body_big
    repo = _init_repo(tmp_path, {"docs/d.md": doc})

    limit = len(body_small.encode("utf-8"))
    plan = docsplit.build_plan(repo, "docs/d.md", "docs/d", max_chapter_bytes=limit)
    assert [ch.slug for ch in plan.oversized] == ["big"]
    # Oversized chapter is NOT cut by guess: full bytes preserved.
    assert plan.chapters_out[1] == body_big
    rendered = docsplit.format_plan(plan)
    assert "OVER-200KB: docs/d/big.md" in rendered
    assert "OVER-200KB: docs/d/small.md" not in rendered


def test_external_links_quoted_headings_and_never_rewrite(tmp_path):
    files = {
        "docs/sample-doc.md": SAMPLE_DOC,
        "docs/other.md": (
            "See [Alpha](sample-doc.md#sub-alpha) and [Beta](sample-doc.md#beta-section).\n"
            "Also [sample-doc.md](sample-doc.md), \"Beta Section\".\n"
            "Plain mention: docs/sample-doc.md.\n"
            "Ambiguous subheading: docs/sample-doc.md, \"Shared Sub\".\n"
            "Unmatched quote: docs/sample-doc.md, \"No Such Heading\".\n"
            "Preamble anchor: [Top](sample-doc.md#sample-guide).\n"
        ),
        "docs/sub/nested.md": "Nested [link](../sample-doc.md#beta-section).\n",
        "src/foo.c": '/* docs/sample-doc.md, "Alpha" */\n',
        "Makefile": '@echo "see docs/sample-doc.md, \\"Gamma (`build/pc/` & D9!)\\""\n',
        "config/a.yaml": '# `docs/sample-doc.md`, "Sub Alpha"\n',
        "CLAUDE.md": 'Read `docs/sample-doc.md` ("Beta Section").\n',
        ".claude/note.md": 'See docs/sample-doc.md#alpha.\n',
        # Protected paths (must NEVER be rewritten):
        "docs/claims.md": '| lane | docs/sample-doc.md, "Alpha" and docs/sample-doc.md#beta-section | live |\n',
        "docs/claims-archive.md": '| lane | docs/sample-doc.md, "Alpha" | released |\n',
        "handoffs/HANDOFF-1.md": 'See docs/sample-doc.md#beta-section and docs/sample-doc.md, "Alpha".\n',
        ".team/task-report.md": 'See docs/sample-doc.md#beta-section and docs/sample-doc.md, "Alpha".\n',
    }
    repo = _init_repo(tmp_path, files)
    rc = docsplit.main(["--write", "--doc", "docs/sample-doc.md", "--root", str(repo)])
    assert rc == 0

    other = (repo / "docs/other.md").read_text(encoding="utf-8")
    assert "[Alpha](sample-doc/alpha.md#sub-alpha)" in other
    assert "[Beta](sample-doc/beta-section.md#beta-section)" in other
    assert '[sample-doc.md](sample-doc/beta-section.md), "Beta Section"' in other
    assert "Plain mention: docs/sample-doc.md." in other
    assert 'Ambiguous subheading: docs/sample-doc.md, "Shared Sub".' in other
    assert 'Unmatched quote: docs/sample-doc.md, "No Such Heading".' in other
    assert "[Top](sample-doc.md#sample-guide)" in other

    assert "../sample-doc/beta-section.md#beta-section" in (repo / "docs/sub/nested.md").read_text(encoding="utf-8")
    assert 'docs/sample-doc/alpha.md, "Alpha"' in (repo / "src/foo.c").read_text(encoding="utf-8")
    assert 'docs/sample-doc/gamma-build-pc-d9.md, \\"Gamma' in (repo / "Makefile").read_text(encoding="utf-8")
    assert '`docs/sample-doc/alpha.md`, "Sub Alpha"' in (repo / "config/a.yaml").read_text(encoding="utf-8")
    assert '`docs/sample-doc/beta-section.md` ("Beta Section")' in (repo / "CLAUDE.md").read_text(encoding="utf-8")
    assert "docs/sample-doc/alpha.md#alpha" in (repo / ".claude/note.md").read_text(encoding="utf-8")

    # Protected files are byte-for-byte untouched.
    for protected in ("docs/claims.md", "docs/claims-archive.md", "handoffs/HANDOFF-1.md", ".team/task-report.md"):
        assert (repo / protected).read_text(encoding="utf-8") == files[protected]

    assert docsplit.main(["--check-links", "--doc", "docs/sample-doc.md", "--root", str(repo)]) == 0


def test_planted_fault_unresolved_internal_and_external_anchors_refuse_write(tmp_path):
    # Internal broken anchor
    bad_internal = "# T\n\n## A\n\nSee [broken](#no-such-anchor).\n"
    r1 = _init_repo(tmp_path / "r1", {"docs/d.md": bad_internal})
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(r1)]) == 1
    assert not (r1 / "docs/d").exists()
    assert (r1 / "docs/d.md").read_text(encoding="utf-8") == bad_internal

    # External broken anchor
    r2 = _init_repo(tmp_path / "r2", {
        "docs/d.md": "# T\n\n## A\n\nBody.\n",
        "docs/ref.md": "See [bad](d.md#missing-anchor).\n",
    })
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(r2)]) == 1
    assert not (r2 / "docs/d").exists()


def test_planted_fault_check_links_catches_every_breakage(tmp_path):
    repo = _init_repo(tmp_path, {
        "docs/d.md": SAMPLE_DOC,
        "docs/ref.md": "See [Beta](d.md#beta-section).\n",
    })
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(repo)]) == 0
    assert docsplit.check_links(repo, "docs/d.md", "docs/d") == []

    # Fault 1: broken anchor in external tracked file
    ref_p = repo / "docs/ref.md"
    saved_ref = ref_p.read_text(encoding="utf-8")
    ref_p.write_text("See [Beta](d/beta-section.md#wrong-anchor).\n", encoding="utf-8")
    findings = docsplit.check_links(repo, "docs/d.md", "docs/d")
    assert any("BROKEN_ANCHOR" in f and "docs/ref.md" in f for f in findings)
    ref_p.write_text(saved_ref, encoding="utf-8")

    # Fault 2: stray unindexed chapter file
    stray = repo / "docs/d/stray.md"
    stray.write_text("## Stray\n\nNot indexed.\n", encoding="utf-8")
    findings = docsplit.check_links(repo, "docs/d.md", "docs/d")
    assert any("UNINDEXED" in f and "stray.md" in f for f in findings)
    stray.unlink()

    # Fault 3: missing chapter file
    beta_p = repo / "docs/d/beta-section.md"
    saved_beta = beta_p.read_text(encoding="utf-8")
    beta_p.unlink()
    findings = docsplit.check_links(repo, "docs/d.md", "docs/d")
    assert any("BROKEN_LINK" in f and "beta-section.md" in f for f in findings)
    beta_p.write_text(saved_beta, encoding="utf-8")


# --- Contract Matrix (a)-(f) -------------------------------------------------------------------------------------------------

def test_contract_a_identity(tmp_path):
    """(a) Changing any input (doc path, out_dir, max_chapter_bytes, doc content, tracked ref) changes the plan."""
    repo = _init_repo(tmp_path, {
        "docs/a.md": "# A\n\n## One\n\nBody one.\n",
        "docs/b.md": "# B\n\n## Two\n\nBody two.\n",
        "docs/ref.md": "See [One](a.md#one).\n",
    })
    p0 = docsplit.build_plan(repo, "docs/a.md", "docs/a", max_chapter_bytes=200 * 1024)
    p_doc = docsplit.build_plan(repo, "docs/b.md", "docs/b", max_chapter_bytes=200 * 1024)
    p_out = docsplit.build_plan(repo, "docs/a.md", "docs/a-alt", max_chapter_bytes=200 * 1024)
    p_lim = docsplit.build_plan(repo, "docs/a.md", "docs/a", max_chapter_bytes=5)

    assert p0.doc_sha256 != p_doc.doc_sha256
    assert p0.out_dir != p_out.out_dir and p0.index_text != p_out.index_text
    assert len(p0.oversized) == 0 and len(p_lim.oversized) == 1

    # Changing doc content changes doc_sha256
    (repo / "docs/a.md").write_text("# A\n\n## One\n\nBody one edited.\n", encoding="utf-8")
    p_edit = docsplit.build_plan(repo, "docs/a.md", "docs/a", max_chapter_bytes=200 * 1024)
    assert p_edit.doc_sha256 != p0.doc_sha256

    # Changing tracked file content changes external_rewrites
    (repo / "docs/ref.md").write_text("No link anymore.\n", encoding="utf-8")
    p_ref = docsplit.build_plan(repo, "docs/a.md", "docs/a", max_chapter_bytes=200 * 1024)
    assert "docs/ref.md" in p0.external_rewrites and "docs/ref.md" not in p_ref.external_rewrites


def test_contract_b_fail_closed(tmp_path):
    """(b) Every error, unknown, or partial state fails closed (non-zero, nothing written)."""
    # Missing doc
    r1 = _init_repo(tmp_path / "r1", {"README.md": "hi\n"})
    assert docsplit.main(["--plan", "--doc", "docs/missing.md", "--root", str(r1)]) == 2

    # Symlink doc
    r2 = _init_repo(tmp_path / "r2", {"docs/real.md": "# T\n\n## A\n\nx\n"})
    os.symlink(r2 / "docs/real.md", r2 / "docs/link.md")
    assert docsplit.main(["--plan", "--doc", "docs/link.md", "--root", str(r2)]) == 2

    # Binary NUL bytes
    r3 = _init_repo(tmp_path / "r3", {"docs/bin.md": b"# T\n\n## A\n\n\x00bad\n"})
    assert docsplit.main(["--plan", "--doc", "docs/bin.md", "--root", str(r3)]) == 2

    # Invalid UTF-8
    r4 = _init_repo(tmp_path / "r4", {"docs/utf.md": b"# T\n\n## A\n\n\xff\xfe\n"})
    assert docsplit.main(["--plan", "--doc", "docs/utf.md", "--root", str(r4)]) == 2

    # No ## chapters
    r5 = _init_repo(tmp_path / "r5", {"docs/noch.md": "# Only title\n\nNo chapters.\n"})
    assert docsplit.main(["--plan", "--doc", "docs/noch.md", "--root", str(r5)]) == 2

    # Already split
    r6 = _init_repo(tmp_path / "r6", {"docs/d.md": "# T\n\n## A\n\nBody.\n"})
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(r6)]) == 0
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(r6)]) == 2

    # Non-empty out_dir
    r7 = _init_repo(tmp_path / "r7", {"docs/d.md": "# T\n\n## A\n\nBody.\n", "docs/d/existing.md": "old\n"})
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(r7)]) == 2

    # Path traversal outside repo root
    assert docsplit.main(["--plan", "--doc", "../outside.md", "--root", str(r1)]) == 2


def test_contract_c_exit_status(tmp_path, monkeypatch):
    """(c) Non-zero exit from git child processes fails closed, never treated as empty."""
    # Non-git directory causes `git ls-files` to exit 128 -> DocSplitError / exit 2.
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs/d.md").write_text("# T\n\n## A\n\nBody.\n", encoding="utf-8")
    assert docsplit.main(["--plan", "--doc", "docs/d.md", "--root", str(tmp_path)]) == 2

    # Failing `git rev-parse --show-toplevel` when --root is omitted.
    def fake_run(*args, **kwargs):
        return subprocess.CompletedProcess(args[0], returncode=128, stdout="", stderr="fatal: not a git repo")

    monkeypatch.setattr(subprocess, "run", fake_run)
    with pytest.raises(docsplit.DocSplitError, match="exit 128"):
        docsplit.resolve_root(None)


def test_contract_d_oracle(tmp_path):
    """(d) Verifiers use independent oracles: corrupting checked output is caught."""
    repo = _init_repo(tmp_path, {"docs/d.md": "# T\n\n## A\n\nLine 1.\nLine 2.\n"})
    orig = (repo / "docs/d.md").read_bytes()
    plan = docsplit.build_plan(repo, "docs/d.md", "docs/d")

    # Corrupt chapter output: even though it is valid Markdown, it disagrees with original_bytes oracle.
    seps = [ch.trailing_sep for ch in plan.chapters]
    corrupted = (plan.chapters_out[0].replace("Line 2.\n", ""),)
    with pytest.raises(docsplit.DocSplitVerifyError):
        docsplit.verify_roundtrip(orig, plan.preamble_out, corrupted, plan.internal_rewrites, trailing_seps=seps)


def test_contract_e_foreign_syntax(tmp_path):
    """(e) CommonMark fences, ATX headings, inline links, and quoted refs: accepted and refused forms."""
    # Accepted: 3-space indented fence, trailing ### on ATX heading, backtick-in-info NOT a fence.
    doc = (
        "# Title #\n\n"
        "## Real One ##\n\n"
        "   ```\n"
        "## Not a chapter (3-space fence)\n"
        "   ```\n\n"
        "```info`with`backtick\n"
        "## Real Two\n\n"
        "    ```\n"
        "## Real Three\n"
    )
    repo = _init_repo(tmp_path / "ok", {"docs/d.md": doc})
    plan = docsplit.build_plan(repo, "docs/d.md", "docs/d")
    assert [ch.heading for ch in plan.chapters] == ["Real One", "Real Two", "Real Three"]

    # Refused: unclosed fence (and mismatched closer ~~~ for ``` fence).
    bad_fence = "# T\n\n## A\n\n```\ninside\n~~~\nstill inside\n"
    repo_bad = _init_repo(tmp_path / "bad", {"docs/d.md": bad_fence})
    with pytest.raises(docsplit.DocSplitError, match="unclosed code fence"):
        docsplit.build_plan(repo_bad, "docs/d.md", "docs/d")


def test_contract_f_input_states(tmp_path):
    """(f) Closed list of input states: invalid modes, non-positive limits, out_dir file/symlink, unsplit check-links."""
    repo = _init_repo(tmp_path, {"docs/d.md": "# T\n\n## A\n\nBody.\n"})

    # Mutually exclusive / missing CLI mode -> argparse SystemExit(2)
    with pytest.raises(SystemExit) as exc:
        docsplit.main(["--doc", "docs/d.md", "--root", str(repo)])
    assert exc.value.code == 2

    # Non-positive max-chapter-bytes -> exit 2
    assert docsplit.main(["--plan", "--doc", "docs/d.md", "--root", str(repo), "--max-chapter-bytes", "0"]) == 2

    # --check-links on an unsplit document -> exit 1 (UNSPLIT)
    assert docsplit.main(["--check-links", "--doc", "docs/d.md", "--root", str(repo)]) == 1

    # out_dir is a regular file -> exit 2
    (repo / "docs/d").write_text("not a dir\n", encoding="utf-8")
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(repo)]) == 2
    (repo / "docs/d").unlink()

    # out_dir is an empty directory -> accepted
    (repo / "docs/d").mkdir()
    assert docsplit.main(["--write", "--doc", "docs/d.md", "--root", str(repo)]) == 0

    # Git index mode parser: regular files kept, gitlinks (160000) and symlinks (120000) skipped,
    # unknown modes, unmerged stages, and malformed records fail closed.
    oid = "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391"
    raw_ok = (
        f"100644 {oid} 0\tdocs/d.md\0"
        f"100755 {oid} 0\ttools/run.sh\0"
        f"160000 {oid} 0\ttools/asm-differ\0"
        f"120000 {oid} 0\tdocs/sym.md\0"
    ).encode("utf-8")
    assert docsplit._parse_ls_files_stage(raw_ok) == ["docs/d.md", "tools/run.sh"]

    with pytest.raises(docsplit.DocSplitError, match="unsupported index mode"):
        docsplit._parse_ls_files_stage(f"040000 {oid} 0\tdocs\0".encode("utf-8"))

    with pytest.raises(docsplit.DocSplitError, match="unmerged index entry"):
        docsplit._parse_ls_files_stage(f"100644 {oid} 2\tdocs/d.md\0".encode("utf-8"))

    with pytest.raises(docsplit.DocSplitError, match="git ls-files --stage"):
        docsplit._parse_ls_files_stage(b"100644 no-tab-here\0")

    with pytest.raises(docsplit.DocSplitError, match="output cut off"):
        docsplit._parse_ls_files_stage(f"100644 {oid} 0\tdocs/d.md".encode("utf-8"))


# --- Fix-round tests: duplicate anchor remapping, fail-closed link forms, independent oracle ---------------------------------

def test_duplicate_heading_anchors_remapped_internal_and_external_with_planted_fault(tmp_path):
    """Two `## Setup` chapters and duplicate subheadings: fragments remap to destination-file anchors."""
    doc = (
        "# Guide\n\n"
        "Preamble: [First](#setup), [Second](#setup-1), [SelfFile](guide.md#setup-1).\n\n"
        "## Setup\n\n"
        "First setup body. [Self1](#setup) and [ToSecond](#setup-1).\n\n"
        "### Details\n\n"
        "Details in first setup.\n\n"
        "## Setup\n\n"
        "Second setup body. [ToFirst](#setup), [Self2](#setup-1), [Self2File](guide.md#setup-1).\n"
        "Subheading links: [FirstDet](#details), [OwnDet1](#details-1), [OwnDet2](#details-2).\n\n"
        "### Details\n\n"
        "First details in second setup.\n\n"
        "### Details\n\n"
        "Second details in second setup.\n"
    )
    other = (
        "External: [Ext1](guide.md#setup), [Ext2](guide.md#setup-1), "
        "[ExtDet1](guide.md#details-1), [ExtDet2](guide.md#details-2).\n"
    )
    deep = "Nested: [Deep2](../guide.md#setup-1).\n"
    repo = _init_repo(tmp_path, {
        "docs/guide.md": doc,
        "docs/other.md": other,
        "docs/sub/deep.md": deep,
    })

    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)]) == 0

    index_txt = (repo / "docs/guide.md").read_text(encoding="utf-8")
    assert "[First](guide/setup.md#setup)" in index_txt
    assert "[Second](guide/setup-2.md#setup)" in index_txt
    assert "[SelfFile](guide/setup-2.md#setup)" in index_txt

    setup1_txt = (repo / "docs/guide/setup.md").read_text(encoding="utf-8")
    assert "[Self1](#setup)" in setup1_txt
    assert "[ToSecond](setup-2.md#setup)" in setup1_txt

    setup2_txt = (repo / "docs/guide/setup-2.md").read_text(encoding="utf-8")
    assert "[ToFirst](setup.md#setup)" in setup2_txt
    assert "[Self2](#setup)" in setup2_txt
    assert "[Self2File](#setup)" in setup2_txt
    assert "[FirstDet](setup.md#details)" in setup2_txt
    assert "[OwnDet1](#details)" in setup2_txt
    assert "[OwnDet2](#details-1)" in setup2_txt

    other_txt = (repo / "docs/other.md").read_text(encoding="utf-8")
    assert "[Ext1](guide/setup.md#setup)" in other_txt
    assert "[Ext2](guide/setup-2.md#setup)" in other_txt
    assert "[ExtDet1](guide/setup-2.md#details)" in other_txt
    assert "[ExtDet2](guide/setup-2.md#details-1)" in other_txt

    deep_txt = (repo / "docs/sub/deep.md").read_text(encoding="utf-8")
    assert "[Deep2](../guide/setup-2.md#setup)" in deep_txt

    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo)]) == 0

    # Planted fault 1: keep old fragment `#setup-1` in external file -> check_links fails.
    (repo / "docs/other.md").write_text(
        other_txt.replace("guide/setup-2.md#setup", "guide/setup-2.md#setup-1", 1),
        encoding="utf-8",
    )
    findings = docsplit.check_links(repo, "docs/guide.md", "docs/guide")
    assert any("BROKEN_ANCHOR" in f and "docs/other.md" in f and "#setup-1" in f for f in findings)
    (repo / "docs/other.md").write_text(other_txt, encoding="utf-8")

    # Planted fault 2: keep old fragment `#setup-1` as self-link inside setup-2.md -> check_links fails.
    (repo / "docs/guide/setup-2.md").write_text(
        setup2_txt.replace("[Self2](#setup)", "[Self2](#setup-1)", 1),
        encoding="utf-8",
    )
    findings = docsplit.check_links(repo, "docs/guide.md", "docs/guide")
    assert any("BROKEN_ANCHOR" in f and "docs/guide/setup-2.md" in f and "#setup-1" in f for f in findings)


@pytest.mark.parametrize(
    "case_name,snippet,expected_form",
    [
        ("title", '[next](#beta "Beta title")', "inline_title"),
        ("angle_brackets", "[next](<#beta>)", "inline_angle"),
        ("spaces", "[next](my file.md)", "inline_space"),
        ("parens", "[next](foo(1).md)", "inline_paren"),
        ("ref_and_def", "[next][destination]\n\n[destination]: #beta", "ref_link"),
        ("relative_image", "![diagram](img/arch.png)", "image"),
        ("angle_hash", "See <#beta> directly.", "angle_hash"),
        ("html_href", 'See <a href="#beta">Beta</a>.', "html_attr"),
        ("html_src", 'See <img src="img/arch.png">.', "html_attr"),
    ],
)
def test_refuse_unsupported_link_forms_in_doc_and_check_links(tmp_path, case_name, snippet, expected_form, capsys):
    """Every unsupported link form is refused before any write (no file changed) and caught by --check-links."""
    bad_doc = f"# Guide\n\n## Alpha\n\n{snippet}\n\n## Beta\n\nBeta body.\n"
    repo = _init_repo(tmp_path / f"write_{case_name}", {"docs/guide.md": bad_doc})

    rc = docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)])
    out_err = capsys.readouterr()
    assert rc == 1
    assert not (repo / "docs/guide").exists()
    assert (repo / "docs/guide.md").read_text(encoding="utf-8") == bad_doc
    assert f"UNSUPPORTED_LINK: docs/guide.md:" in out_err.out
    assert f"[{expected_form}]" in out_err.out

    # Direct write_plan() also refuses and writes nothing.
    plan = docsplit.build_plan(repo, "docs/guide.md", "docs/guide")
    assert any(h.form == expected_form for h in plan.unsupported_links)
    with pytest.raises(docsplit.DocSplitVerifyError, match="unsupported link form"):
        docsplit.write_plan(plan)
    assert not (repo / "docs/guide").exists()

    # --check-links uses the same independent scanner and refuses the same form planted after a clean split.
    clean_doc = "# Guide\n\n## Alpha\n\nClean [next](#beta).\n\n## Beta\n\nBeta body.\n"
    repo2 = _init_repo(tmp_path / f"chk_{case_name}", {"docs/guide.md": clean_doc})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo2)]) == 0
    alpha_p = repo2 / "docs/guide/alpha.md"
    alpha_p.write_text(alpha_p.read_text(encoding="utf-8") + f"\n{snippet}\n", encoding="utf-8")
    findings = docsplit.check_links(repo2, "docs/guide.md", "docs/guide")
    assert any("UNSUPPORTED_LINK:" in f and f"[{expected_form}]" in f for f in findings)
    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo2)]) == 1


def test_refuse_unsupported_link_forms_in_external_doc_and_allow_in_code(tmp_path):
    """Unsupported link forms targeting the split doc in external files are refused; forms inside code are allowed."""
    clean_doc = (
        "# Guide\n\n"
        "## Alpha\n\n"
        'Code span: `[next](#beta "title")` and `![img](a.png)` and `<a href="#beta">`.\n\n'
        "```markdown\n"
        '[fenced](#beta "title")\n'
        "[ref][dest]\n"
        "[dest]: #beta\n"
        "![img](a.png)\n"
        "<#beta>\n"
        '<a href="#beta">x</a>\n'
        "```\n\n"
        "## Beta\n\nBeta body.\n"
    )
    # Code spans and fences alone pass cleanly.
    r_ok = _init_repo(tmp_path / "code_ok", {"docs/guide.md": clean_doc})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(r_ok)]) == 0
    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(r_ok)]) == 0

    # External file with reference link + definition targeting guide.md#beta -> refused, nothing written.
    ext_ref = "See [next][destination].\n\n[destination]: guide.md#beta\n"
    r_ext1 = _init_repo(tmp_path / "ext_ref", {"docs/guide.md": clean_doc, "docs/other.md": ext_ref})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(r_ext1)]) == 1
    assert not (r_ext1 / "docs/guide").exists()
    assert (r_ext1 / "docs/other.md").read_text(encoding="utf-8") == ext_ref

    # External file with titled link targeting guide.md#beta -> refused, nothing written.
    ext_title = 'See [next](guide.md#beta "Beta").\n'
    r_ext2 = _init_repo(tmp_path / "ext_title", {"docs/guide.md": clean_doc, "docs/other.md": ext_title})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(r_ext2)]) == 1
    assert not (r_ext2 / "docs/guide").exists()
    assert (r_ext2 / "docs/other.md").read_text(encoding="utf-8") == ext_title


def test_independent_heading_text_oracle_before_and_after_with_planted_fault(tmp_path):
    """Independent parser (sharing no code with docsplit) verifies every heading link resolves to the same heading text."""
    import posixpath
    import re

    def indep_headings(text: str) -> dict[str, str]:
        """Map GitHub anchor -> raw heading text without using docsplit helpers."""
        in_fence = False
        fence_ch = ""
        fence_len = 0
        counts: dict[str, int] = {}
        out: dict[str, str] = {}
        for ln in text.splitlines():
            s = ln.lstrip(" ")
            indent = len(ln) - len(s)
            if in_fence:
                if indent <= 3 and s.startswith(fence_ch * fence_len) and s.strip() == fence_ch * len(s.strip()):
                    in_fence = False
                continue
            if indent <= 3 and (s.startswith("```") or s.startswith("~~~")):
                ch = s[0]
                n = len(s) - len(s.lstrip(ch))
                rest = s[n:]
                if not (ch == "`" and "`" in rest):
                    in_fence, fence_ch, fence_len = True, ch, n
                    continue
            m = re.match(r"^#{1,6} +(.+?)(?:[ \t]+#+)?[ \t]*$", ln)
            if m:
                raw = m.group(1).strip()
                plain = re.sub(r"\[([^\[\]]+)\]\([^)]+\)", r"\1", raw).replace("`", "")
                plain = re.sub(r"\*\*([^*]+)\*\*", r"\1", plain).strip().lower()
                base = "".join(c if (c.isalnum() or c in "-_") else ("-" if c == " " else "") for c in plain)
                c = counts.get(base, 0)
                counts[base] = c + 1
                anchor = base if c == 0 else f"{base}-{c}"
                assert anchor not in out, f"anchor collision in independent oracle: #{anchor}"
                out[anchor] = raw
        return out

    def indep_resolve_links(root: Path, files: list[str]) -> list[tuple[str, str, str]]:
        """Return [(label, target_heading_text, source_file_kind)] for all #anchor links in FILES."""
        h_cache: dict[str, dict[str, str]] = {}
        results: list[tuple[str, str, str]] = []
        for rel in files:
            txt = (root / rel).read_text(encoding="utf-8")
            for ln in txt.splitlines():
                cleaned = re.sub(r"`[^`]+`", "", ln)
                for m in re.finditer(r"\[([^\[\]]+)\]\(([^()\s]*#[^()\s]+)\)", cleaned):
                    label, dest = m.group(1), m.group(2)
                    if dest.startswith(("http://", "https://")):
                        continue
                    p_part, frag = dest.split("#", 1)
                    t_rel = rel if p_part == "" else posixpath.normpath(posixpath.join(posixpath.dirname(rel) or ".", p_part))
                    if t_rel not in h_cache:
                        h_cache[t_rel] = indep_headings((root / t_rel).read_text(encoding="utf-8"))
                    results.append((label, h_cache[t_rel].get(frag, "<MISSING>"), "ext" if rel == "docs/other.md" else "doc"))
        return results

    doc = (
        "# Top\n\n"
        "See [One](#setup) and [Two](#setup-1).\n\n"
        "## Setup\n\n"
        "First [ToTwo](#setup-1).\n\n"
        "## Setup\n\n"
        "Second [SelfTwo](#setup-1) and [ToOne](#setup).\n"
    )
    other = "Ext [E1](guide.md#setup) and [E2](guide.md#setup-1).\n"
    repo = _init_repo(tmp_path, {"docs/guide.md": doc, "docs/other.md": other})

    before = sorted(indep_resolve_links(repo, ["docs/guide.md", "docs/other.md"]))
    assert all(h_text != "<MISSING>" for _, h_text, _ in before)

    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)]) == 0
    after_files = ["docs/guide.md", "docs/guide/setup.md", "docs/guide/setup-2.md", "docs/other.md"]
    after = sorted(indep_resolve_links(repo, after_files))
    assert after == before

    # Planted fault: tamper with a rewritten link in docs/other.md so it keeps old `#setup-1` -> oracle catches <MISSING>.
    other_p = repo / "docs/other.md"
    other_p.write_text(other_p.read_text(encoding="utf-8").replace("guide/setup-2.md#setup", "guide/setup-2.md#setup-1"), encoding="utf-8")
    after_bad = sorted(indep_resolve_links(repo, after_files))
    assert after_bad != before
    assert any(h_text == "<MISSING>" for _, h_text, _ in after_bad)


@pytest.mark.parametrize(
    "case_name,doc_text",
    [
        (
            "literal_after_generated",
            "# Top\n\nSee [Two](#setup-1).\n\n## Setup\n\nFirst.\n\n## Setup\n\nSecond.\n\n## Setup-1\n\nThird.\n",
        ),
        (
            "generated_after_literal",
            "# Top\n\nSee [Lit](#setup-1).\n\n## Setup-1\n\nFirst.\n\n## Setup\n\nSecond.\n\n## Setup\n\nThird.\n",
        ),
        (
            "within_chapter_collision",
            "# Top\n\n## Alpha\n\n### Details\n\nOne.\n\n### Details\n\nTwo.\n\n### Details-1\n\nThree.\n",
        ),
    ],
)
def test_refuse_literal_heading_colliding_with_generated_anchor(tmp_path, case_name, doc_text, capsys):
    """Refuse when a literal heading equals a generated `-N` anchor (before write and in --check-links)."""
    repo = _init_repo(tmp_path / f"coll_{case_name}", {"docs/guide.md": doc_text})
    rc = docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)])
    err = capsys.readouterr().err
    assert rc == 2
    assert "anchor collision" in err
    assert not (repo / "docs/guide").exists()
    assert (repo / "docs/guide.md").read_text(encoding="utf-8") == doc_text

    # Also verify _anchors_in_markdown / --check-links refuses a collision planted in a split chapter.
    clean_doc = "# Top\n\n## Alpha\n\nBody.\n"
    repo2 = _init_repo(tmp_path / f"chk_{case_name}", {"docs/guide.md": clean_doc})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo2)]) == 0
    alpha = repo2 / "docs/guide/alpha.md"
    alpha.write_text("## Alpha\n\n### Details\n\nA.\n\n### Details\n\nB.\n\n### Details-1\n\nC.\n", encoding="utf-8")
    rc2 = docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo2)])
    err2 = capsys.readouterr().err
    assert rc2 == 2
    assert "anchor collision" in err2


@pytest.mark.parametrize(
    "case_name,bad_link",
    [
        ("empty_label", "[](#beta)"),
        ("bracket_in_code_span_label", "[see `[x]`](#beta)"),
    ],
)
def test_refuse_unmatched_inline_link_labels_and_count_mismatch(tmp_path, case_name, bad_link, capsys, monkeypatch):
    """Refuse inline links whose label the rewriter cannot match, and fail closed on scanner/matcher count mismatch."""
    bad_doc = f"# Guide\n\n## Alpha\n\nLink: {bad_link}.\n\n## Beta\n\nBeta body.\n"
    repo = _init_repo(tmp_path / f"doc_{case_name}", {"docs/guide.md": bad_doc})
    rc = docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)])
    out = capsys.readouterr().out
    assert rc == 1
    assert "UNSUPPORTED_LINK:" in out and "[inline_other]" in out
    assert not (repo / "docs/guide").exists()
    assert (repo / "docs/guide.md").read_text(encoding="utf-8") == bad_doc

    # Planted into a clean split chapter -> --check-links refuses it.
    clean_doc = "# Guide\n\n## Alpha\n\nClean [next](#beta).\n\n## Beta\n\nBeta body.\n"
    repo2 = _init_repo(tmp_path / f"chk_{case_name}", {"docs/guide.md": clean_doc})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo2)]) == 0
    alpha = repo2 / "docs/guide/alpha.md"
    alpha.write_text(alpha.read_text(encoding="utf-8") + f"\n{bad_link}\n", encoding="utf-8")
    findings = docsplit.check_links(repo2, "docs/guide.md", "docs/guide")
    assert any("UNSUPPORTED_LINK:" in f and "[inline_other]" in f for f in findings)
    assert docsplit.main(["--check-links", "--doc", "docs/guide.md", "--root", str(repo2)]) == 1

    # External file with the same link targeting guide.md#beta -> refused before write.
    ext_bad = bad_link.replace("#beta", "guide.md#beta")
    repo3 = _init_repo(tmp_path / f"ext_{case_name}", {"docs/guide.md": clean_doc, "docs/other.md": f"See {ext_bad}.\n"})
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo3)]) == 1
    assert not (repo3 / "docs/guide").exists()

    # Planted count-mismatch fault: scanner claims one extra accepted inline_simple link that the rewriter does not match.
    orig_scan = docsplit.scan_link_forms

    def fake_scan(text: str, rel_path: str):
        hits = orig_scan(text, rel_path)
        if rel_path in ("docs/guide.md", "docs/guide/alpha.md"):
            hits = list(hits) + [docsplit.LinkFormHit(rel_path, 1, "inline_simple", "[ghost](#beta)")]
        return hits

    monkeypatch.setattr(docsplit, "scan_link_forms", fake_scan)
    repo4 = _init_repo(tmp_path / f"cnt_{case_name}", {"docs/guide.md": clean_doc})
    with pytest.raises(docsplit.DocSplitVerifyError, match="scanner accepted .* but rewriter matched"):
        docsplit.build_plan(repo4, "docs/guide.md", "docs/guide")
    assert not (repo4 / "docs/guide").exists()

    # Also verify check_links reports LINK_COUNT_MISMATCH on a clean split when scanner and matcher disagree.
    monkeypatch.setattr(docsplit, "scan_link_forms", orig_scan)
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo4)]) == 0
    monkeypatch.setattr(docsplit, "scan_link_forms", fake_scan)
    findings_cnt = docsplit.check_links(repo4, "docs/guide.md", "docs/guide")
    assert any("LINK_COUNT_MISMATCH:" in f for f in findings_cnt)


def test_chapter_eof_has_no_trailing_blank_line_and_roundtrip_verifies_sep(tmp_path):
    """Written chapters end with a single newline (clean for git diff --check) while round-trip preserves separators."""
    doc = "# Top\n\n## One\n\nBody one.\n\n## Two\n\nBody two.\n\n\n## Three\n\nBody three.\n"
    repo = _init_repo(tmp_path, {"docs/guide.md": doc})
    plan = docsplit.build_plan(repo, "docs/guide.md", "docs/guide")
    assert [ch.trailing_sep for ch in plan.chapters] == ["\n", "\n\n", ""]
    assert docsplit.main(["--write", "--doc", "docs/guide.md", "--root", str(repo)]) == 0
    for ch in plan.chapters:
        txt = (repo / "docs/guide" / ch.filename).read_text(encoding="utf-8")
        assert txt.endswith("\n") and not txt.endswith("\n\n")
    # Planted fault: non-blank trailing_sep is refused by verify_roundtrip.
    orig_bytes = doc.encode("utf-8")
    with pytest.raises(docsplit.DocSplitVerifyError, match="non-blank trailing_sep"):
        docsplit.verify_roundtrip(
            orig_bytes,
            plan.preamble_out,
            plan.chapters_out,
            plan.internal_rewrites,
            trailing_seps=["\nx", "\n\n", ""],
        )
    # Planted fault: missing trailing_sep causes byte mismatch.
    with pytest.raises(docsplit.DocSplitVerifyError, match="byte mismatch"):
        docsplit.verify_roundtrip(
            orig_bytes,
            plan.preamble_out,
            plan.chapters_out,
            plan.internal_rewrites,
            trailing_seps=["", "\n\n", ""],
        )
