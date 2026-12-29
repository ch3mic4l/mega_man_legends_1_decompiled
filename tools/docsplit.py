#!/usr/bin/env python3
"""Split a long Markdown document (default: docs/pc-port.md) into one file per `## ` chapter.

    .venv/bin/python tools/docsplit.py --plan  [--doc PATH] [--out-dir DIR] [--root DIR] [--max-chapter-bytes N]
    .venv/bin/python tools/docsplit.py --write [--doc PATH] [--out-dir DIR] [--root DIR] [--max-chapter-bytes N]
    .venv/bin/python tools/docsplit.py --check-links [--doc PATH] [--out-dir DIR] [--root DIR]
    .venv/bin/python tools/docsplit.py --scan-links  [--doc PATH] [--out-dir DIR] [--root DIR]

Design:
- Splits on CommonMark ATX `## ` headings outside fenced code blocks (` ``` ` or ` ~~~ `, 0-3 leading spaces; unclosed
  fences fail closed).
- One file per chapter under `out-dir` (default: `docs/pc-port/`), named by a plain ASCII slug of its heading. Duplicate
  headings (or headings that normalize to the same slug) receive `-2`, `-3`, ... suffixes.
- The original file stays as the index: exact preamble before the first `## ` chapter, a split marker comment, and one
  line per chapter with a link and one plain sentence.
- Chapters exceeding `--max-chapter-bytes` (default: 204800 = 200 KiB) are reported (`OVER-200KB:`), never cut by guess.
- Byte-for-byte round-trip check: before writing anything, an independent verifier restores every recorded internal link
  rewrite in the preamble and chapters and asserts the concatenation equals the original file bytes verbatim.
- Link rewriting: rewrites internal `#anchor` links and tracked-file references (`pc-port.md#anchor` and `pc-port.md`
  with a quoted chapter/subheading name) to the target chapter file; lists plain or unmatched references as staying on
  the index; fails closed on unresolved `#anchor` links. Never rewrites `docs/claims.md`, `docs/claims-archive.md`,
  `handoffs/`, `.team/`, or `HANDOFF.md`.

Exit codes:
- 0: success (plan printed, split written, or link check green)
- 1: verification or link finding (unresolved anchor, round-trip mismatch, broken link)
- 2: usage, invalid input state, I/O error, or child-process (git) failure
"""
from __future__ import annotations

import argparse
import dataclasses
import hashlib
import os
import posixpath
import re
import subprocess
import sys
from pathlib import Path

_TOOLS_DIR = str(Path(__file__).resolve().parent)
if _TOOLS_DIR not in sys.path:
    sys.path.insert(0, _TOOLS_DIR)

import gitrec  # noqa: E402

DEFAULT_DOC = "docs/pc-port.md"
DEFAULT_MAX_CHAPTER_BYTES = 200 * 1024  # 200 KiB
SPLIT_MARKER_PREFIX = "<!-- docsplit: chapters live in "
SLUG_RE = re.compile(r"^[a-z0-9][a-z0-9-]*$")
MAX_SLUG_LEN = 96

# Paths that must NEVER be rewritten (brief requirement 4 + append-only claims archive).
NEVER_REWRITE_EXACT = frozenset({"docs/claims.md", "docs/claims-archive.md", "HANDOFF.md"})
NEVER_REWRITE_PREFIXES = ("handoffs/", ".team/")

# Binary extensions skipped during tracked-file text scanning.
BINARY_EXTS = frozenset({
    ".png", ".jpg", ".jpeg", ".gif", ".webp", ".ico", ".bmp", ".pdf",
    ".bin", ".chd", ".iso", ".img", ".exe", ".elf", ".o", ".a", ".so",
    ".wav", ".mp3", ".ogg", ".flac", ".xa", ".str", ".tim", ".vab",
    ".zip", ".tar", ".gz", ".xz", ".bz2", ".zst", ".7z",
})

# CommonMark fenced code block delimiters (0-3 leading spaces, 3+ backticks or tildes).
FENCE_OPEN_RE = re.compile(r"^( {0,3})(`{3,}|~{3,})(.*)$")
FENCE_CLOSE_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})[ \t]*\r?\n?$")
ATX_HEADING_RE = re.compile(r"^(#{1,6}) +(.+?)(?:[ \t]+#+)?[ \t]*\r?\n?$")
INLINE_LINK_RE = re.compile(r"(?<!!)\[([^\[\]]+)\]\(([^()\s<>]+)\)")
LINK_SPAN_RE = re.compile(r"^\([^()\s<>]+\)$")
CODE_SPAN_RE = re.compile(r"(`+)(.+?)\1")

# Independent link-form scanner patterns (separate from INLINE_LINK_RE).
SCAN_REF_DEF_RE = re.compile(r"^ {0,3}\[([^\]\r\n]+)\]:")
SCAN_ANGLE_HASH_RE = re.compile(r"<[^<>\r\n]*#[^<>\r\n]*>")
SCAN_HTML_ATTR_RE = re.compile(r"(?i)\b(?:href|src)\s*=")

SUPPORTED_LINK_FORMS = frozenset({"inline_simple"})
ALL_LINK_FORMS = (
    "inline_simple",
    "inline_title",
    "inline_angle",
    "inline_paren",
    "inline_space",
    "inline_other",
    "ref_link",
    "ref_def",
    "image",
    "angle_hash",
    "html_attr",
)


class DocSplitError(Exception):
    """Handled operational or input-state error (exit 2)."""


class DocSplitVerifyError(Exception):
    """Verification or link-check finding (exit 1)."""


@dataclasses.dataclass(frozen=True)
class Heading:
    level: int
    raw_text: str
    anchor: str       # GitHub anchor in the original unsplit document
    dest_anchor: str  # GitHub anchor in the destination file (index or chapter)
    owner: int        # -1 for preamble, 0..N-1 for chapter index
    line_no: int


@dataclasses.dataclass(frozen=True)
class LinkFormHit:
    file_path: str
    line_no: int
    form: str         # one of ALL_LINK_FORMS
    snippet: str
    ref_label: str | None = None

    @property
    def supported(self) -> bool:
        return self.form in SUPPORTED_LINK_FORMS


@dataclasses.dataclass(frozen=True)
class Chapter:
    index: int
    heading: str
    slug: str
    filename: str
    raw: str
    start_line: int
    end_line: int
    summary: str
    trailing_sep: str = ""

    @property
    def byte_size(self) -> int:
        return len(self.raw.encode("utf-8"))


@dataclasses.dataclass(frozen=True)
class RewriteSpan:
    owner: int  # -1 for preamble, 0..N-1 for chapter index
    start: int  # offset in rewritten text
    end: int    # end offset in rewritten text
    old_text: str
    new_text: str


@dataclasses.dataclass(frozen=True)
class RefAction:
    file_path: str
    line_no: int
    status: str  # rewritten | stays-on-index-plain | stays-on-index-preamble | stays-on-index-ambiguous | stays-on-index-unmatched-quote | unresolved-anchor
    detail: str
    target: str | None = None


@dataclasses.dataclass(frozen=True)
class SplitPlan:
    root: str
    doc: str
    out_dir: str
    doc_sha256: str
    max_chapter_bytes: int
    preamble_raw: str
    preamble_out: str
    index_text: str
    chapters: tuple[Chapter, ...]
    chapters_out: tuple[str, ...]
    internal_rewrites: tuple[RewriteSpan, ...]
    oversized: tuple[Chapter, ...]
    external_rewrites: dict[str, str]
    ref_actions: tuple[RefAction, ...]
    unresolved_anchors: tuple[str, ...]
    unsupported_links: tuple[LinkFormHit, ...]
    skipped_never_rewrite: tuple[str, ...]


# --- Markdown helpers --------------------------------------------------------------------------------------------------------

def strip_inline_md(text: str) -> str:
    """Strip common inline Markdown syntax (links, backticks, emphasis) for slugs, anchors, and summaries."""
    s = re.sub(r"\[([^\[\]]+)\]\([^)]+\)", r"\1", text)
    s = s.replace("`", "")
    s = re.sub(r"\*\*([^*]+)\*\*", r"\1", s)
    s = re.sub(r"__([^_]+)__", r"\1", s)
    s = re.sub(r"(?<!\w)\*([^*]+)\*(?!\w)", r"\1", s)
    s = re.sub(r"(?<!\w)_([^_]+)_(?!\w)", r"\1", s)
    return s.strip()


def make_slug(heading: str, used: set[str]) -> str:
    """Plain ASCII filename stem from HEADING, deduplicated against USED."""
    plain = strip_inline_md(heading).lower()
    slug = re.sub(r"[^a-z0-9]+", "-", plain).strip("-")
    if not slug:
        slug = "chapter"
    if len(slug) > MAX_SLUG_LEN:
        cut = slug[:MAX_SLUG_LEN].rstrip("-")
        slug = cut or "chapter"
    if not SLUG_RE.fullmatch(slug):
        raise DocSplitError(f"internal error: invalid slug {slug!r} for heading {heading!r}")
    candidate = slug
    n = 2
    while candidate in used:
        suffix = f"-{n}"
        base = slug[: MAX_SLUG_LEN - len(suffix)].rstrip("-") or "chapter"
        candidate = f"{base}{suffix}"
        n += 1
    used.add(candidate)
    return candidate


def github_anchor_base(heading: str) -> str:
    """GitHub-compatible Markdown heading anchor (without duplicate suffix)."""
    plain = strip_inline_md(heading).lower()
    out = []
    for ch in plain:
        if ch.isalnum() or ch in ("-", "_"):
            out.append(ch)
        elif ch == " ":
            out.append("-")
    return "".join(out)


def _match_fence_open(line: str) -> tuple[str, int] | None:
    """Return (fence_char, fence_len) if LINE opens a CommonMark fenced code block, else None."""
    m = FENCE_OPEN_RE.match(line.rstrip("\r\n"))
    if not m:
        return None
    fence, info = m.group(2), m.group(3)
    if fence[0] == "`" and "`" in info:
        # CommonMark §4.5: backtick fence info strings cannot contain backticks.
        return None
    return fence[0], len(fence)


def _match_fence_close(line: str, fence_char: str, fence_len: int) -> bool:
    """Return True if LINE closes a CommonMark fenced code block opened with (fence_char, fence_len)."""
    m = FENCE_CLOSE_RE.match(line)
    if not m:
        return False
    closing = m.group(1)
    return closing[0] == fence_char and len(closing) >= fence_len


def _extract_summary(chapter_raw: str, heading: str) -> str:
    """Extract one plain prose sentence from a chapter body for the index line."""
    lines = chapter_raw.splitlines()
    # Skip the opening `## ` heading line.
    body_lines = lines[1:]
    fence: tuple[str, int] | None = None
    para: list[str] = []
    first_sub: str | None = None
    for ln in body_lines:
        if fence is not None:
            if _match_fence_close(ln, fence[0], fence[1]):
                fence = None
            continue
        opened = _match_fence_open(ln)
        if opened is not None:
            if para:
                break
            fence = opened
            continue
        stripped = ln.strip()
        if not stripped:
            if para:
                break
            continue
        if stripped.startswith("<!--"):
            continue
        if stripped.startswith("#"):
            if para:
                break
            if first_sub is None:
                m = ATX_HEADING_RE.match(ln)
                if m:
                    first_sub = strip_inline_md(m.group(2))
            continue
        if stripped.startswith("|") or stripped.startswith("---"):
            if para:
                break
            continue
        if stripped.startswith(("- ", "* ")) and not para:
            # Use first bullet if the chapter opens with a bullet list.
            para.append(stripped[2:].strip())
            break
        para.append(stripped)

    if para:
        # Keep inline code spans intact so code examples don't turn into live links/HTML in the index.
        raw_para = " ".join(para)
        code_spans: list[str] = []
        def _stash_code(m: re.Match[str]) -> str:
            code_spans.append(m.group(0))
            return f"\x00CODE{len(code_spans) - 1}\x00"
        stashed = CODE_SPAN_RE.sub(_stash_code, raw_para)
        text = strip_inline_md(stashed)
        text = re.sub(r"\s+", " ", text).strip()
        for i, cs in enumerate(code_spans):
            text = text.replace(f"\x00CODE{i}\x00", cs)
        # Take the first sentence (period/question/exclamation followed by space or EOL, avoiding common abbreviations like e.g.).
        m = re.search(r"(?<![A-Z])(?<!e\.g)(?<!i\.e)(?<!vs)[.!?](?:\s|$)", text)
        sent = text[: m.start() + 1] if m else text
        if len(sent) > 160:
            sent = sent[:157].rsplit(" ", 1)[0].rstrip(".,;:")
            if sent.count("`") % 2 == 1:
                sent = sent[: sent.rfind("`")].rstrip(" .,;:")
            sent = sent + "..."
        return sent
    if first_sub:
        return f"Covers {first_sub}."
    return f"Chapter: {strip_inline_md(heading)}."


def _code_span_ranges(line: str) -> list[tuple[int, int]]:
    """Return [(start, end)] character ranges of inline code spans in LINE."""
    return [(m.start(), m.end()) for m in CODE_SPAN_RE.finditer(line)]


def _in_ranges(pos: int, ranges: list[tuple[int, int]]) -> bool:
    return any(a <= pos < b for a, b in ranges)


def _overlaps_ranges(start: int, end: int, ranges: list[tuple[int, int]]) -> bool:
    return any(start < b and end > a for a, b in ranges)


def _mask_code_spans(line: str) -> str:
    """Replace inline code spans in LINE with spaces of the same length."""
    ranges = _code_span_ranges(line)
    if not ranges:
        return line
    chars = list(line)
    for a, b in ranges:
        for i in range(a, b):
            if chars[i] not in ("\r", "\n"):
                chars[i] = " "
    return "".join(chars)


def _find_matching_paren(text: str, open_idx: int) -> int:
    """Return index of the matching ')' for '(' at OPEN_IDX, tracking nested parens, or -1."""
    depth = 0
    for i in range(open_idx, len(text)):
        ch = text[i]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return i
    return -1


def _find_link_open_bracket(masked: str, close_idx: int) -> int:
    """Walk backwards from ']' at CLOSE_IDX to find its opening '[', or -1 if missing/nested."""
    for i in range(close_idx - 1, -1, -1):
        ch = masked[i]
        if ch == "[":
            return i
        if ch == "]":
            return -1
    return -1


def _classify_inline_dest(dest_raw: str) -> str:
    """Classify the raw text inside `(...)` of an inline Markdown link."""
    if not dest_raw:
        return "inline_other"
    if "<" in dest_raw or ">" in dest_raw:
        return "inline_angle"
    if "(" in dest_raw or ")" in dest_raw:
        return "inline_paren"
    if any(ch.isspace() for ch in dest_raw):
        stripped = dest_raw.strip()
        m = re.search(r"\s+", stripped)
        if m:
            rest = stripped[m.end():]
            if rest.startswith(('"', "'", "(")):
                return "inline_title"
        return "inline_space"
    if '"' in dest_raw or "'" in dest_raw:
        return "inline_other"
    return "inline_simple"


def scan_link_forms(text: str, rel_path: str) -> list[LinkFormHit]:
    """Independent link-form scanner (does NOT use INLINE_LINK_RE).

    Finds every link-like construct outside CommonMark code fences and inline code spans:
    `[name]:` definitions, `![` images, `](` inline links, `][` reference links,
    `<...#...>` angle-hash links, and HTML `href=` / `src=` attributes.
    Fails closed on unclosed code fences.
    """
    hits: list[LinkFormHit] = []
    fence: tuple[str, int, int] | None = None
    for line_no, raw_ln in enumerate(text.splitlines(keepends=True), 1):
        if fence is not None:
            if _match_fence_close(raw_ln, fence[0], fence[1]):
                fence = None
            continue
        opened = _match_fence_open(raw_ln)
        if opened is not None:
            fence = (opened[0], opened[1], line_no)
            continue

        line_body = raw_ln.rstrip("\r\n")
        masked = _mask_code_spans(line_body)
        claimed: list[tuple[int, int]] = []

        # 1. Link reference definition: `^ {0,3}[name]:`
        m_def = SCAN_REF_DEF_RE.match(masked)
        if m_def:
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form="ref_def",
                snippet=line_body.strip(),
                ref_label=m_def.group(1).strip().lower(),
            ))
            continue

        # 2. Images: `![`
        pos = 0
        while True:
            idx = masked.find("![", pos)
            if idx < 0:
                break
            close_b = masked.find("]", idx + 2)
            end = idx + 2
            if close_b >= 0:
                end = close_b + 1
                if close_b + 1 < len(masked) and masked[close_b + 1] == "(":
                    close_p = _find_matching_paren(masked, close_b + 1)
                    end = (close_p + 1) if close_p >= 0 else len(line_body)
                elif close_b + 1 < len(masked) and masked[close_b + 1] == "[":
                    close_r = masked.find("]", close_b + 2)
                    end = (close_r + 1) if close_r >= 0 else len(line_body)
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form="image",
                snippet=line_body[idx:end].strip(),
            ))
            claimed.append((idx, end))
            pos = max(idx + 2, end)

        # 3. Inline links: `](`
        pos = 0
        while True:
            idx = masked.find("](", pos)
            if idx < 0:
                break
            if _overlaps_ranges(idx, idx + 2, claimed):
                pos = idx + 2
                continue
            open_b = _find_link_open_bracket(masked, idx)
            close_p = _find_matching_paren(masked, idx + 1)
            if open_b < 0 or close_p < 0:
                start = max(0, idx - 20)
                end = min(len(line_body), idx + 40)
                hits.append(LinkFormHit(
                    file_path=rel_path,
                    line_no=line_no,
                    form="inline_other",
                    snippet=line_body[start:end].strip(),
                ))
                claimed.append((idx, idx + 2))
                pos = idx + 2
                continue
            label_raw = line_body[open_b + 1:idx]
            dest_raw = line_body[idx + 2:close_p]
            form = _classify_inline_dest(dest_raw)
            if form == "inline_simple":
                if (
                    not label_raw
                    or "[" in label_raw
                    or "]" in label_raw
                    or (open_b > 0 and line_body[open_b - 1] == "!")
                    or not INLINE_LINK_RE.fullmatch(line_body[open_b:close_p + 1])
                ):
                    form = "inline_other"
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form=form,
                snippet=line_body[open_b:close_p + 1].strip(),
            ))
            claimed.append((open_b, close_p + 1))
            pos = close_p + 1

        # 4. Reference links: `][`
        pos = 0
        while True:
            idx = masked.find("][", pos)
            if idx < 0:
                break
            if _overlaps_ranges(idx, idx + 2, claimed):
                pos = idx + 2
                continue
            open_b = _find_link_open_bracket(masked, idx)
            close_r = masked.find("]", idx + 2)
            start = open_b if open_b >= 0 else idx
            end = (close_r + 1) if close_r >= 0 else min(len(line_body), idx + 2)
            ref_label: str | None = None
            if close_r >= 0:
                ref_label = line_body[idx + 2:close_r].strip().lower()
                if not ref_label and open_b >= 0:
                    ref_label = line_body[open_b + 1:idx].strip().lower()
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form="ref_link",
                snippet=line_body[start:end].strip(),
                ref_label=ref_label or None,
            ))
            claimed.append((start, end))
            pos = max(idx + 2, end)

        # 5. HTML `href=` / `src=` (checked before `<...#...>` so `<a href="#x">` classifies as html_attr)
        for m in SCAN_HTML_ATTR_RE.finditer(masked):
            if _overlaps_ranges(m.start(), m.end(), claimed):
                continue
            lt = line_body.rfind("<", 0, m.start())
            gt = line_body.find(">", m.end())
            start = lt if lt >= 0 else m.start()
            end = (gt + 1) if gt >= 0 else min(len(line_body), m.end() + 40)
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form="html_attr",
                snippet=line_body[start:end].strip(),
            ))
            claimed.append((start, end))

        # 6. Angle-bracketed links with `#`: `<...#...>`
        for m in SCAN_ANGLE_HASH_RE.finditer(masked):
            if _overlaps_ranges(m.start(), m.end(), claimed):
                continue
            hits.append(LinkFormHit(
                file_path=rel_path,
                line_no=line_no,
                form="angle_hash",
                snippet=line_body[m.start():m.end()].strip(),
            ))
            claimed.append((m.start(), m.end()))

    if fence is not None:
        raise DocSplitError(f"{rel_path}: unclosed code fence opened at line {fence[2]}")
    return hits


def _filter_external_unsupported(
    hits: list[LinkFormHit],
    text: str,
    needles: tuple[str, ...],
) -> list[LinkFormHit]:
    """Keep unsupported link-form hits in an external file that can target NEEDLES."""
    lines = text.splitlines()
    target_ref_labels = {
        h.ref_label for h in hits
        if h.form == "ref_def" and h.ref_label and any(n in h.snippet for n in needles)
    }
    out: list[LinkFormHit] = []
    for h in hits:
        if h.supported:
            continue
        ln = lines[h.line_no - 1] if 1 <= h.line_no <= len(lines) else ""
        if any(n in h.snippet for n in needles) or any(n in ln for n in needles):
            out.append(h)
        elif h.form == "ref_link" and h.ref_label in target_ref_labels:
            out.append(h)
    return out


# --- Parsing and splitting ---------------------------------------------------------------------------------------------------

def split_marker(out_dir_rel: str) -> str:
    norm = out_dir_rel.rstrip("/") + "/"
    return f"{SPLIT_MARKER_PREFIX}{norm} (tools/docsplit.py) -->"


def parse_document(doc_bytes: bytes, doc_rel: str) -> tuple[str, list[Chapter], list[Heading]]:
    """Parse DOC_BYTES into (preamble_raw, chapters, all_headings). Fails closed on invalid input."""
    if b"\x00" in doc_bytes:
        raise DocSplitError(f"{doc_rel}: binary content (NUL byte) refused")
    try:
        text = doc_bytes.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise DocSplitError(f"{doc_rel}: invalid UTF-8: {exc}") from exc
    if SPLIT_MARKER_PREFIX in text:
        raise DocSplitError(f"{doc_rel}: document is already split (found docsplit marker)")

    lines = text.splitlines(keepends=True)
    fence: tuple[str, int, int] | None = None  # (char, len, open_line_no)
    chapter_starts: list[tuple[int, str]] = []  # (0-based line index, heading text)
    raw_headings: list[tuple[int, int, str]] = []  # (0-based line index, level, text)

    for idx, ln in enumerate(lines):
        line_no = idx + 1
        if fence is not None:
            if _match_fence_close(ln, fence[0], fence[1]):
                fence = None
            continue
        opened = _match_fence_open(ln)
        if opened is not None:
            fence = (opened[0], opened[1], line_no)
            continue
        m = ATX_HEADING_RE.match(ln)
        if m:
            level = len(m.group(1))
            h_text = m.group(2).strip()
            raw_headings.append((idx, level, h_text))
            if level == 2:
                chapter_starts.append((idx, h_text))

    if fence is not None:
        raise DocSplitError(f"{doc_rel}: unclosed code fence opened at line {fence[2]}")
    if not chapter_starts:
        raise DocSplitError(f"{doc_rel}: no `## ` chapters found")

    first_idx = chapter_starts[0][0]
    preamble_raw = "".join(lines[:first_idx])

    used_slugs: set[str] = set()
    chapters: list[Chapter] = []
    for ch_i, (start_idx, h_text) in enumerate(chapter_starts):
        end_idx = chapter_starts[ch_i + 1][0] if ch_i + 1 < len(chapter_starts) else len(lines)
        body_end = end_idx
        while body_end > start_idx + 1 and lines[body_end - 1] in ("\n", "\r\n"):
            body_end -= 1
        raw = "".join(lines[start_idx:body_end])
        trailing_sep = "".join(lines[body_end:end_idx])
        slug = make_slug(h_text, used_slugs)
        summary = _extract_summary(raw, h_text)
        chapters.append(
            Chapter(
                index=ch_i,
                heading=h_text,
                slug=slug,
                filename=f"{slug}.md",
                raw=raw,
                start_line=start_idx + 1,
                end_line=end_idx,
                summary=summary,
                trailing_sep=trailing_sep,
            )
        )

    # Map every heading (preamble and chapters) to its owner, original-document anchor,
    # and destination-file anchor (each destination file counts duplicates independently).
    # Refuse any collision where a literal heading equals a generated anchor (e.g. Setup, Setup, Setup-1).
    orig_counts: dict[str, int] = {}
    orig_used: set[str] = set()
    dest_counts: dict[int, dict[str, int]] = {}
    dest_used: dict[int, set[str]] = {}
    headings: list[Heading] = []
    for idx, level, h_text in raw_headings:
        if idx < first_idx:
            owner = -1
        else:
            # Find which chapter owns idx.
            owner = 0
            for ch in chapters:
                if ch.start_line - 1 <= idx < ch.end_line:
                    owner = ch.index
                    break
        base = github_anchor_base(h_text)
        oc = orig_counts.get(base, 0)
        orig_counts[base] = oc + 1
        anchor = base if oc == 0 else f"{base}-{oc}"
        if anchor in orig_used:
            raise DocSplitError(
                f"{doc_rel}:{idx + 1}: anchor collision: heading {h_text!r} produces #{anchor}, "
                f"which equals an earlier anchor in {doc_rel}"
            )
        orig_used.add(anchor)

        dmap = dest_counts.setdefault(owner, {})
        dused = dest_used.setdefault(owner, set())
        dc = dmap.get(base, 0)
        dmap[base] = dc + 1
        dest_anchor = base if dc == 0 else f"{base}-{dc}"
        if dest_anchor in dused:
            dest_name = doc_rel if owner == -1 else chapters[owner].filename
            raise DocSplitError(
                f"{doc_rel}:{idx + 1}: destination anchor collision in {dest_name}: heading {h_text!r} "
                f"produces #{dest_anchor}, which equals an earlier anchor"
            )
        dused.add(dest_anchor)

        headings.append(
            Heading(
                level=level,
                raw_text=h_text,
                anchor=anchor,
                dest_anchor=dest_anchor,
                owner=owner,
                line_no=idx + 1,
            )
        )

    return preamble_raw, chapters, headings


def _rel_posix(from_file: str, to_file: str) -> str:
    """POSIX relative path from FROM_FILE's directory to TO_FILE."""
    from_dir = posixpath.dirname(from_file) or "."
    return posixpath.relpath(to_file, start=from_dir)


def rewrite_internal_links(
    preamble_raw: str,
    chapters: list[Chapter],
    headings: list[Heading],
    doc_rel: str,
    out_dir_rel: str,
    expected_inline_count: int | None = None,
) -> tuple[str, list[str], list[RewriteSpan], list[str]]:
    """Rewrite internal `[text](#anchor)` links across preamble and chapters.

    Returns (preamble_out, chapters_out, rewrite_spans, unresolved_anchors).
    If EXPECTED_INLINE_COUNT is given, refuses when the rewriter's matched link count differs.
    """
    anchor_to_target = {h.anchor: (h.owner, h.dest_anchor) for h in headings}
    rewrites: list[RewriteSpan] = []
    unresolved: list[str] = []
    matched_links = 0

    def process_chunk(owner: int, raw: str, base_line: int) -> str:
        nonlocal matched_links
        out_parts: list[str] = []
        out_pos = 0
        fence: tuple[str, int] | None = None
        for offset, ln in enumerate(raw.splitlines(keepends=True)):
            line_no = base_line + offset
            if fence is not None:
                if _match_fence_close(ln, fence[0], fence[1]):
                    fence = None
                out_parts.append(ln)
                out_pos += len(ln)
                continue
            opened = _match_fence_open(ln)
            if opened is not None:
                fence = opened
                out_parts.append(ln)
                out_pos += len(ln)
                continue

            code_spans = _code_span_ranges(ln)
            cursor = 0
            rebuilt: list[str] = []
            for m in INLINE_LINK_RE.finditer(ln):
                if _in_ranges(m.start(), code_spans) or _in_ranges(m.start(2) - 2, code_spans):
                    continue
                matched_links += 1
                target = m.group(2)
                if target.startswith(("http://", "https://", "mailto:", "/")):
                    continue

                new_target: str | None = None
                src_path = doc_rel if owner == -1 else f"{out_dir_rel}/{chapters[owner].filename}"
                if target.startswith("#"):
                    anchor = target[1:]
                    if anchor not in anchor_to_target:
                        unresolved.append(f"{doc_rel}:{line_no}: unresolved internal anchor #{anchor}")
                        continue
                    target_owner, dest_anchor = anchor_to_target[anchor]
                    if target_owner == owner:
                        new_target = f"#{dest_anchor}"
                    elif target_owner == -1:
                        new_target = f"{_rel_posix(src_path, doc_rel)}#{dest_anchor}"
                    else:
                        target_path = f"{out_dir_rel}/{chapters[target_owner].filename}"
                        new_target = f"{_rel_posix(src_path, target_path)}#{dest_anchor}"
                else:
                    # Relative file link (self-link to doc_rel, or sibling link inside a chapter moving to out_dir_rel/).
                    if "#" in target:
                        path_part, anchor_part = target.split("#", 1)
                    else:
                        path_part, anchor_part = target, None
                    doc_dir = posixpath.dirname(doc_rel) or "."
                    resolved_rel = posixpath.normpath(posixpath.join(doc_dir, path_part))
                    if resolved_rel == doc_rel and anchor_part is not None:
                        if anchor_part not in anchor_to_target:
                            unresolved.append(f"{doc_rel}:{line_no}: unresolved internal anchor {target}")
                            continue
                        target_owner, dest_anchor = anchor_to_target[anchor_part]
                        if target_owner == owner:
                            new_target = f"#{dest_anchor}"
                        elif target_owner == -1:
                            new_target = f"{_rel_posix(src_path, doc_rel)}#{dest_anchor}"
                        else:
                            target_path = f"{out_dir_rel}/{chapters[target_owner].filename}"
                            new_target = f"{_rel_posix(src_path, target_path)}#{dest_anchor}"
                    elif owner >= 0:
                        rebased = _rel_posix(src_path, resolved_rel)
                        candidate = f"{rebased}#{anchor_part}" if anchor_part is not None else rebased
                        if candidate != target:
                            new_target = candidate

                if new_target is None or new_target == target:
                    continue

                # Replace only the `(target)` slice so the rewrite span is minimal and exact.
                paren_start = m.start(2) - 1
                paren_end = m.end(2) + 1
                old_slice = ln[paren_start:paren_end]
                new_slice = f"({new_target})"
                rebuilt.append(ln[cursor:paren_start])
                span_start = out_pos + sum(len(p) for p in rebuilt)
                rebuilt.append(new_slice)
                span_end = span_start + len(new_slice)
                rewrites.append(RewriteSpan(owner=owner, start=span_start, end=span_end,
                                            old_text=old_slice, new_text=new_slice))
                cursor = paren_end

            rebuilt.append(ln[cursor:])
            new_ln = "".join(rebuilt)
            out_parts.append(new_ln)
            out_pos += len(new_ln)
        return "".join(out_parts)

    preamble_out = process_chunk(-1, preamble_raw, 1)
    chapters_out = [process_chunk(ch.index, ch.raw, ch.start_line) for ch in chapters]
    if expected_inline_count is not None and matched_links != expected_inline_count:
        raise DocSplitVerifyError(
            f"{doc_rel}: scanner accepted {expected_inline_count} inline link(s) "
            f"but rewriter matched {matched_links}"
        )
    return preamble_out, chapters_out, rewrites, unresolved


def verify_roundtrip(
    original_bytes: bytes,
    preamble_out: str,
    chapters_out: list[str] | tuple[str, ...],
    rewrites: list[RewriteSpan] | tuple[RewriteSpan, ...],
    trailing_seps: list[str] | tuple[str, ...] | None = None,
) -> None:
    """Independent round-trip verifier: invert ONLY recorded link rewrites and compare byte-for-byte against ORIGINAL_BYTES.

    Raises DocSplitVerifyError on any discrepancy.
    """
    by_owner: dict[int, list[RewriteSpan]] = {}
    for sp in rewrites:
        by_owner.setdefault(sp.owner, []).append(sp)

    def restore(owner: int, text: str) -> str:
        spans = sorted(by_owner.get(owner, ()), key=lambda s: s.start)
        parts: list[str] = []
        cursor = 0
        for sp in spans:
            if sp.start < cursor or sp.end > len(text) or sp.start > sp.end:
                raise DocSplitVerifyError(f"round-trip failed: invalid rewrite span {sp} for owner {owner}")
            if not (LINK_SPAN_RE.fullmatch(sp.old_text) and LINK_SPAN_RE.fullmatch(sp.new_text) and sp.old_text != sp.new_text):
                raise DocSplitVerifyError(f"round-trip failed: non-link rewrite span {sp.old_text!r} -> {sp.new_text!r}")
            actual = text[sp.start:sp.end]
            if actual != sp.new_text:
                raise DocSplitVerifyError(
                    f"round-trip failed: span mismatch in owner {owner} at {sp.start}:{sp.end}: "
                    f"expected {sp.new_text!r}, found {actual!r}"
                )
            parts.append(text[cursor:sp.start])
            parts.append(sp.old_text)
            cursor = sp.end
        parts.append(text[cursor:])
        return "".join(parts)

    valid_owners = set(range(-1, len(chapters_out)))
    extra_owners = set(by_owner) - valid_owners
    if extra_owners:
        raise DocSplitVerifyError(f"round-trip failed: rewrite spans for unknown owners {sorted(extra_owners)}")

    restored_preamble = restore(-1, preamble_out)
    if trailing_seps is not None:
        if len(trailing_seps) != len(chapters_out):
            raise DocSplitVerifyError(
                f"round-trip failed: trailing_seps count {len(trailing_seps)} != chapters {len(chapters_out)}"
            )
        for idx, sep in enumerate(trailing_seps):
            if sep.replace("\r\n", "").replace("\n", "") != "":
                raise DocSplitVerifyError(
                    f"round-trip failed: non-blank trailing_sep {sep!r} for chapter {idx}"
                )
        restored_chapters = [
            restore(i, txt) + sep for i, (txt, sep) in enumerate(zip(chapters_out, trailing_seps))
        ]
    else:
        restored_chapters = [restore(i, txt) for i, txt in enumerate(chapters_out)]
    reconstructed = (restored_preamble + "".join(restored_chapters)).encode("utf-8")

    if reconstructed != original_bytes:
        # Locate the first differing byte for a clear diagnostic.
        limit = min(len(reconstructed), len(original_bytes))
        diff_at = next((i for i in range(limit) if reconstructed[i] != original_bytes[i]), limit)
        raise DocSplitVerifyError(
            f"round-trip byte mismatch at byte {diff_at}: "
            f"original {len(original_bytes)} B vs reconstructed {len(reconstructed)} B"
        )


def build_index(preamble_out: str, chapters: list[Chapter], doc_rel: str, out_dir_rel: str) -> str:
    """Build the split index file (preamble + marker + one line per chapter)."""
    body = preamble_out.rstrip("\n")
    marker = split_marker(out_dir_rel)
    lines = [body, "", marker, "", "## Chapters", ""]
    for ch in chapters:
        rel = _rel_posix(doc_rel, f"{out_dir_rel}/{ch.filename}")
        lines.append(f"- [{ch.heading}]({rel}) — {ch.summary}")
    return "\n".join(lines) + "\n"


# --- External tracked-file link & quote rewriting ----------------------------------------------------------------------------

def is_never_rewrite(rel_path: str) -> bool:
    norm = posixpath.normpath(rel_path)
    if norm in NEVER_REWRITE_EXACT:
        return True
    return any(norm.startswith(p) for p in NEVER_REWRITE_PREFIXES)


GIT_REGULAR_MODES = frozenset({"100644", "100755"})
GIT_SKIP_MODES = frozenset({"120000", "160000"})  # symlinks and submodule gitlinks


def _parse_ls_files_stage(raw: bytes) -> list[str]:
    """Parse `git ls-files -s -z` output via tools/gitrec.py, keeping regular files and failing closed on unknown modes/stages."""
    try:
        entries = gitrec.stage_entries(raw)
    except gitrec.GitRecordError as exc:
        raise DocSplitError(str(exc)) from exc
    paths: list[str] = []
    for entry in entries:
        if entry.stage != 0:
            raise DocSplitError(f"git ls-files -s: unmerged index entry (stage {entry.stage}) for {entry.path}")
        if entry.mode in GIT_REGULAR_MODES:
            paths.append(entry.path)
        elif entry.mode in GIT_SKIP_MODES:
            continue
        else:
            raise DocSplitError(f"git ls-files -s: unsupported index mode {entry.mode!r} for {entry.path}")
    return sorted(paths)


def git_tracked_files(root: Path) -> list[str]:
    """Return sorted repo-relative POSIX paths of tracked regular files via `git ls-files -s -z`. Fails closed on git error."""
    try:
        out = gitrec.git(root, "ls-files", "-s", "-z")
    except gitrec.GitRecordError as exc:
        raise DocSplitError(str(exc)) from exc
    return _parse_ls_files_stage(out)


def _normalize_heading_key(text: str) -> str:
    return re.sub(r"\s+", " ", strip_inline_md(text)).strip().lower()


def _build_heading_lookup(
    chapters: list[Chapter],
    headings: list[Heading],
) -> tuple[dict[str, tuple[int, str]], dict[str, set[int]], dict[str, set[int]]]:
    """Build lookup tables for external references:
    - anchor_to_target: original github anchor -> (owner, dest_anchor)
    - h2_to_owners: normalized `## ` heading -> set of chapter indices
    - any_to_owners: normalized heading (any level) -> set of owners (-1 or chapter idx)
    """
    anchor_to_target = {h.anchor: (h.owner, h.dest_anchor) for h in headings}
    h2_to_owners: dict[str, set[int]] = {}
    any_to_owners: dict[str, set[int]] = {}
    for ch in chapters:
        k = _normalize_heading_key(ch.heading)
        h2_to_owners.setdefault(k, set()).add(ch.index)
    for h in headings:
        k = _normalize_heading_key(h.raw_text)
        any_to_owners.setdefault(k, set()).add(h.owner)
    return anchor_to_target, h2_to_owners, any_to_owners


def _resolve_quoted_heading(
    quote: str,
    h2_to_owners: dict[str, set[int]],
    any_to_owners: dict[str, set[int]],
) -> tuple[str, int | None]:
    """Resolve a quoted heading name to (status, owner_or_None)."""
    key = _normalize_heading_key(quote)
    if not key:
        return "stays-on-index-unmatched-quote", None
    # Prefer exact `## ` chapter headings when unambiguous.
    if key in h2_to_owners:
        owners = h2_to_owners[key]
        if len(owners) == 1:
            return "rewritten", next(iter(owners))
        return "stays-on-index-ambiguous", None
    if key in any_to_owners:
        owners = any_to_owners[key]
        if len(owners) == 1:
            owner = next(iter(owners))
            if owner == -1:
                return "stays-on-index-preamble", None
            return "rewritten", owner
        return "stays-on-index-ambiguous", None
    return "stays-on-index-unmatched-quote", None


def _path_matches_doc(file_rel: str, ref_path: str, doc_rel: str) -> bool:
    """Return True if REF_PATH written in FILE_REL refers to DOC_REL."""
    if ref_path == doc_rel:
        return True
    base = posixpath.dirname(file_rel) or "."
    resolved = posixpath.normpath(posixpath.join(base, ref_path))
    return resolved == doc_rel


def _replacement_path(file_rel: str, ref_path: str, doc_rel: str, target_rel: str) -> str:
    """Compute the replacement path preserving whether REF_PATH was repo-root-relative or file-relative."""
    if ref_path == doc_rel:
        return target_rel
    return _rel_posix(file_rel, target_rel)


def scan_and_rewrite_external(
    root: Path,
    tracked_files: list[str],
    doc_rel: str,
    out_dir_rel: str,
    chapters: list[Chapter],
    headings: list[Heading],
) -> tuple[dict[str, str], list[RefAction], list[str], list[LinkFormHit], list[str]]:
    """Scan all tracked files for references to DOC_REL.

    Returns (rewritten_files, actions, unresolved_anchors, unsupported_links, skipped_never_rewrite).
    """
    anchor_to_target, h2_to_owners, any_to_owners = _build_heading_lookup(chapters, headings)
    doc_basename = posixpath.basename(doc_rel)
    # Match a path token ending in the document's basename (e.g. docs/pc-port.md, ../pc-port.md, pc-port.md),
    # optionally followed by `#anchor`, or followed shortly by a quoted heading (`"..."` or `\"...\"`).
    path_pat = re.compile(
        r"(?P<path>(?:[A-Za-z0-9_.-]+/)*" + re.escape(doc_basename) + r")"
        r"(?:#(?P<anchor>[A-Za-z0-9_-]+))?"
    )
    # Quoted heading immediately following the path token (allowing closing backtick, markdown link `](...)`, comma, paren, space).
    quote_after_pat = re.compile(
        r"""^(?:`|\)\s*)?(?:,\s*|\s*\(\s*|\s+)(?P<q>\\"|")(?P<title>[^"\r\n]+?)(?P=q)"""
    )

    rewritten_files: dict[str, str] = {}
    actions: list[RefAction] = []
    unresolved: list[str] = []
    unsupported: list[LinkFormHit] = []
    skipped_never: list[str] = []
    out_prefix = out_dir_rel.rstrip("/") + "/"

    for rel in tracked_files:
        if rel == doc_rel or rel.startswith(out_prefix):
            continue
        if is_never_rewrite(rel):
            skipped_never.append(rel)
            continue
        if posixpath.splitext(rel)[1].lower() in BINARY_EXTS:
            continue

        full = root / rel
        if not full.exists():
            raise DocSplitError(f"tracked file missing on disk: {rel}")
        try:
            raw_bytes = full.read_bytes()
        except OSError as exc:
            raise DocSplitError(f"cannot read tracked file {rel}: {exc}") from exc
        if b"\x00" in raw_bytes:
            continue
        try:
            text = raw_bytes.decode("utf-8")
        except UnicodeDecodeError as exc:
            raise DocSplitError(f"tracked file {rel}: invalid UTF-8: {exc}") from exc
        if doc_basename not in text:
            continue

        if posixpath.splitext(rel)[1].lower() == ".md":
            ext_hits = scan_link_forms(text, rel)
            unsupported.extend(_filter_external_unsupported(ext_hits, text, (doc_basename,)))

        new_lines: list[str] = []
        changed = False
        for line_no, ln in enumerate(text.splitlines(keepends=True), 1):
            if doc_basename not in ln:
                new_lines.append(ln)
                continue

            parts: list[str] = []
            cursor = 0
            for m in path_pat.finditer(ln):
                if m.start() < cursor:
                    continue
                ref_path = m.group("path")
                if not _path_matches_doc(rel, ref_path, doc_rel):
                    continue
                anchor = m.group("anchor")
                if anchor is not None:
                    if anchor not in anchor_to_target:
                        msg = f"{rel}:{line_no}: unresolved anchor {ref_path}#{anchor}"
                        unresolved.append(msg)
                        actions.append(RefAction(rel, line_no, "unresolved-anchor", f"{ref_path}#{anchor}"))
                        continue
                    owner, dest_anchor = anchor_to_target[anchor]
                    if owner == -1:
                        if dest_anchor != anchor:
                            repl = f"{ref_path}#{dest_anchor}"
                            parts.append(ln[cursor:m.start()])
                            parts.append(repl)
                            cursor = m.end()
                            changed = True
                            actions.append(RefAction(rel, line_no, "rewritten", f"{ref_path}#{anchor} -> {repl}", doc_rel))
                        else:
                            actions.append(RefAction(rel, line_no, "stays-on-index-preamble", f"{ref_path}#{anchor}"))
                        continue
                    target_rel = f"{out_dir_rel}/{chapters[owner].filename}"
                    repl = f"{_replacement_path(rel, ref_path, doc_rel, target_rel)}#{dest_anchor}"
                    parts.append(ln[cursor:m.start()])
                    parts.append(repl)
                    cursor = m.end()
                    changed = True
                    actions.append(RefAction(rel, line_no, "rewritten", f"{ref_path}#{anchor} -> {repl}", target_rel))
                    continue

                # Check for a quoted heading right after the path (also handle `[pc-port.md](pc-port.md), "Title"`).
                tail = ln[m.end():]
                qm = quote_after_pat.match(tail)
                if qm:
                    title = qm.group("title")
                    status, owner = _resolve_quoted_heading(title, h2_to_owners, any_to_owners)
                    if status == "rewritten" and owner is not None:
                        target_rel = f"{out_dir_rel}/{chapters[owner].filename}"
                        repl = _replacement_path(rel, ref_path, doc_rel, target_rel)
                        parts.append(ln[cursor:m.start()])
                        parts.append(repl)
                        cursor = m.end()
                        changed = True
                        actions.append(RefAction(rel, line_no, "rewritten", f'{ref_path} "{title}" -> {repl}', target_rel))
                    else:
                        actions.append(RefAction(rel, line_no, status, f'{ref_path} "{title}"'))
                else:
                    # Also handle `[pc-port.md](pc-port.md), "Title"` where m matched the label `[pc-port.md]`:
                    # skip rewriting the label text so only the `(pc-port.md)` target is evaluated.
                    if m.end() < len(ln) and ln[m.end():].startswith("]("):
                        continue
                    actions.append(RefAction(rel, line_no, "stays-on-index-plain", ref_path))

            parts.append(ln[cursor:])
            new_lines.append("".join(parts))

        if changed:
            rewritten_files[rel] = "".join(new_lines)

    return rewritten_files, actions, unresolved, unsupported, skipped_never


# --- Planning, writing, and link checking ------------------------------------------------------------------------------------

def resolve_root(root_arg: str | None) -> Path:
    if root_arg is not None:
        p = Path(root_arg).resolve()
        if not p.is_dir():
            raise DocSplitError(f"--root is not a directory: {root_arg}")
        return p
    res = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, check=False)
    if res.returncode != 0:
        raise DocSplitError(f"git rev-parse --show-toplevel failed (exit {res.returncode}): {res.stderr.strip()}")
    return Path(res.stdout.strip()).resolve()


def _normalize_rel(path_str: str) -> str:
    norm = posixpath.normpath(path_str.replace("\\", "/"))
    if norm.startswith("/") or norm == ".." or norm.startswith("../"):
        raise DocSplitError(f"path must stay inside repository root: {path_str}")
    return norm


def build_plan(
    root: Path,
    doc_rel: str,
    out_dir_rel: str,
    max_chapter_bytes: int = DEFAULT_MAX_CHAPTER_BYTES,
    tracked_files: list[str] | None = None,
) -> SplitPlan:
    if max_chapter_bytes <= 0:
        raise DocSplitError(f"--max-chapter-bytes must be positive, got {max_chapter_bytes}")

    doc_rel = _normalize_rel(doc_rel)
    out_dir_rel = _normalize_rel(out_dir_rel)
    doc_path = root / doc_rel
    if doc_path.is_symlink():
        raise DocSplitError(f"{doc_rel}: symlink refused")
    if not doc_path.is_file():
        raise DocSplitError(f"{doc_rel}: file not found")
    try:
        doc_bytes = doc_path.read_bytes()
    except OSError as exc:
        raise DocSplitError(f"{doc_rel}: cannot read: {exc}") from exc

    doc_sha256 = hashlib.sha256(doc_bytes).hexdigest()
    preamble_raw, chapters, headings = parse_document(doc_bytes, doc_rel)
    doc_text = doc_bytes.decode("utf-8")
    doc_hits = scan_link_forms(doc_text, doc_rel)
    doc_unsupported = [h for h in doc_hits if not h.supported]
    doc_accepted_inline = sum(1 for h in doc_hits if h.form == "inline_simple")

    preamble_out, chapters_out, internal_rewrites, internal_unresolved = rewrite_internal_links(
        preamble_raw,
        chapters,
        headings,
        doc_rel,
        out_dir_rel,
        expected_inline_count=doc_accepted_inline,
    )

    # Independent byte-for-byte round-trip check before anything is accepted.
    verify_roundtrip(
        doc_bytes,
        preamble_out,
        chapters_out,
        internal_rewrites,
        trailing_seps=[ch.trailing_sep for ch in chapters],
    )

    index_text = build_index(preamble_out, chapters, doc_rel, out_dir_rel)
    oversized = tuple(ch for ch in chapters if len(chapters_out[ch.index].encode("utf-8")) > max_chapter_bytes)

    files = tracked_files if tracked_files is not None else git_tracked_files(root)
    ext_rewrites, ref_actions, ext_unresolved, ext_unsupported, skipped_never = scan_and_rewrite_external(
        root, files, doc_rel, out_dir_rel, chapters, headings
    )

    return SplitPlan(
        root=str(root),
        doc=doc_rel,
        out_dir=out_dir_rel,
        doc_sha256=doc_sha256,
        max_chapter_bytes=max_chapter_bytes,
        preamble_raw=preamble_raw,
        preamble_out=preamble_out,
        index_text=index_text,
        chapters=tuple(chapters),
        chapters_out=tuple(chapters_out),
        internal_rewrites=tuple(internal_rewrites),
        oversized=oversized,
        external_rewrites=ext_rewrites,
        ref_actions=tuple(ref_actions),
        unresolved_anchors=tuple(internal_unresolved + ext_unresolved),
        unsupported_links=tuple(doc_unsupported + ext_unsupported),
        skipped_never_rewrite=tuple(skipped_never),
    )


def write_plan(plan: SplitPlan) -> None:
    """Write the split chapters, index, and external link rewrites after verifying all preconditions."""
    if plan.unsupported_links:
        raise DocSplitVerifyError(
            f"refusing to write: {len(plan.unsupported_links)} unsupported link form(s):\n"
            + "\n".join(f"  {h.file_path}:{h.line_no}: [{h.form}] {h.snippet}" for h in plan.unsupported_links)
        )
    if plan.unresolved_anchors:
        raise DocSplitVerifyError(
            f"refusing to write: {len(plan.unresolved_anchors)} unresolved anchor(s):\n"
            + "\n".join(f"  {u}" for u in plan.unresolved_anchors)
        )

    root = Path(plan.root)
    doc_path = root / plan.doc
    out_dir = root / plan.out_dir

    # Re-read source bytes and re-verify round-trip right before writing (independent oracle).
    original_bytes = doc_path.read_bytes()
    if hashlib.sha256(original_bytes).hexdigest() != plan.doc_sha256:
        raise DocSplitError(f"{plan.doc}: file changed on disk during split")
    verify_roundtrip(
        original_bytes,
        plan.preamble_out,
        plan.chapters_out,
        plan.internal_rewrites,
        trailing_seps=[ch.trailing_sep for ch in plan.chapters],
    )

    # Fail closed on non-empty or invalid out_dir state.
    if out_dir.is_symlink():
        raise DocSplitError(f"{plan.out_dir}: symlink refused")
    if out_dir.exists():
        if not out_dir.is_dir():
            raise DocSplitError(f"{plan.out_dir}: exists and is not a directory")
        existing = list(out_dir.iterdir())
        if existing:
            raise DocSplitError(f"{plan.out_dir}: directory is not empty ({len(existing)} item(s)); refusing to overwrite")

    out_dir.mkdir(parents=True, exist_ok=True)
    for ch, body in zip(plan.chapters, plan.chapters_out):
        (out_dir / ch.filename).write_text(body, encoding="utf-8")
    doc_path.write_text(plan.index_text, encoding="utf-8")
    for rel, content in sorted(plan.external_rewrites.items()):
        if is_never_rewrite(rel):
            raise DocSplitError(f"internal guard: refused to write protected file {rel}")
        (root / rel).write_text(content, encoding="utf-8")


def _anchors_in_markdown(text: str, rel_path: str) -> set[str]:
    """Parse all GitHub anchors in a Markdown file outside code fences. Fails closed on unclosed fence."""
    anchors: set[str] = set()
    counts: dict[str, int] = {}
    fence: tuple[str, int, int] | None = None
    for line_no, ln in enumerate(text.splitlines(keepends=True), 1):
        if fence is not None:
            if _match_fence_close(ln, fence[0], fence[1]):
                fence = None
            continue
        opened = _match_fence_open(ln)
        if opened is not None:
            fence = (opened[0], opened[1], line_no)
            continue
        m = ATX_HEADING_RE.match(ln)
        if m:
            h_text = m.group(2).strip()
            base = github_anchor_base(h_text)
            c = counts.get(base, 0)
            counts[base] = c + 1
            anchor = base if c == 0 else f"{base}-{c}"
            if anchor in anchors:
                raise DocSplitError(
                    f"{rel_path}:{line_no}: anchor collision: heading {h_text!r} produces #{anchor}, "
                    f"which equals an earlier anchor"
                )
            anchors.add(anchor)
    if fence is not None:
        raise DocSplitError(f"{rel_path}: unclosed code fence opened at line {fence[2]}")
    return anchors


def check_links(root: Path, doc_rel: str, out_dir_rel: str, tracked_files: list[str] | None = None) -> list[str]:
    """Verify markdown links in the split index, all chapter files, and tracked files pointing to DOC_REL or OUT_DIR_REL.

    Independent oracle: reads the actual files and headings from disk. Returns list of finding strings (empty = PASS).
    """
    doc_rel = _normalize_rel(doc_rel)
    out_dir_rel = _normalize_rel(out_dir_rel)
    doc_path = root / doc_rel
    out_dir = root / out_dir_rel
    findings: list[str] = []

    if not doc_path.is_file():
        return [f"MISSING: index file {doc_rel} does not exist"]
    if not out_dir.is_dir():
        return [f"MISSING: chapter directory {out_dir_rel} does not exist"]

    index_text = doc_path.read_text(encoding="utf-8")
    if SPLIT_MARKER_PREFIX not in index_text:
        return [f"UNSPLIT: {doc_rel} does not carry the docsplit marker"]

    chapter_files = sorted(f"{out_dir_rel}/{p.name}" for p in out_dir.iterdir() if p.is_file() and p.suffix == ".md")
    if not chapter_files:
        return [f"MISSING: no chapter .md files in {out_dir_rel}"]

    anchor_cache: dict[str, set[str]] = {}

    def get_anchors(rel: str) -> set[str] | None:
        if rel in anchor_cache:
            return anchor_cache[rel]
        p = root / rel
        if not p.is_file():
            return None
        try:
            txt = p.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            return None
        anchor_cache[rel] = _anchors_in_markdown(txt, rel)
        return anchor_cache[rel]

    def check_file_links(src_rel: str, only_doc_scope: bool) -> set[str]:
        """Check markdown inline links and unsupported link forms in SRC_REL; returns set of linked chapter rel paths."""
        linked: set[str] = set()
        txt = (root / src_rel).read_text(encoding="utf-8")
        # Independent link-form scan (same scanner as pre-write refusal).
        accepted_inline: int | None = None
        if posixpath.splitext(src_rel)[1].lower() == ".md":
            file_hits = scan_link_forms(txt, src_rel)
            accepted_inline = sum(1 for h in file_hits if h.form == "inline_simple")
            if only_doc_scope:
                needles = (posixpath.basename(doc_rel), posixpath.basename(out_dir_rel.rstrip("/")))
                bad_hits = _filter_external_unsupported(file_hits, txt, needles)
            else:
                bad_hits = [h for h in file_hits if not h.supported]
            for h in bad_hits:
                findings.append(f"UNSUPPORTED_LINK: {h.file_path}:{h.line_no}: [{h.form}] {h.snippet}")
        fence: tuple[str, int] | None = None
        out_prefix = out_dir_rel.rstrip("/") + "/"
        matched_inline = 0
        for line_no, ln in enumerate(txt.splitlines(keepends=True), 1):
            if fence is not None:
                if _match_fence_close(ln, fence[0], fence[1]):
                    fence = None
                continue
            opened = _match_fence_open(ln)
            if opened is not None:
                fence = opened
                continue
            code_spans = _code_span_ranges(ln)
            for m in INLINE_LINK_RE.finditer(ln):
                if _in_ranges(m.start(), code_spans) or _in_ranges(m.start(2) - 2, code_spans):
                    continue
                matched_inline += 1
                raw_target = m.group(2)
                if raw_target.startswith(("http://", "https://", "mailto:")):
                    continue
                if "#" in raw_target:
                    path_part, anchor = raw_target.split("#", 1)
                else:
                    path_part, anchor = raw_target, None
                if path_part == "":
                    target_rel = src_rel
                else:
                    base = posixpath.dirname(src_rel) or "."
                    target_rel = posixpath.normpath(posixpath.join(base, path_part))
                in_scope = (target_rel == doc_rel or target_rel.startswith(out_prefix))
                if only_doc_scope and not in_scope:
                    continue
                if target_rel.startswith(out_prefix):
                    linked.add(target_rel)
                target_path = root / target_rel
                if not target_path.is_file():
                    findings.append(f"BROKEN_LINK: {src_rel}:{line_no}: target {raw_target} ({target_rel}) does not exist")
                    continue
                if anchor is not None:
                    anchors = get_anchors(target_rel)
                    if anchors is None or anchor not in anchors:
                        findings.append(f"BROKEN_ANCHOR: {src_rel}:{line_no}: anchor #{anchor} not found in {target_rel}")
        if accepted_inline is not None and accepted_inline != matched_inline:
            findings.append(
                f"LINK_COUNT_MISMATCH: {src_rel}: scanner accepted {accepted_inline} inline link(s) "
                f"but matcher found {matched_inline}"
            )
        return linked

    # Check index links and ensure every chapter file is linked from the index.
    # Also validate headings/anchors in the index and every chapter file even when no `#anchor` link targets them.
    get_anchors(doc_rel)
    indexed = check_file_links(doc_rel, only_doc_scope=False)
    for ch_rel in chapter_files:
        if ch_rel not in indexed:
            findings.append(f"UNINDEXED: {ch_rel} is not linked from {doc_rel}")
        get_anchors(ch_rel)
        check_file_links(ch_rel, only_doc_scope=False)

    # Check all tracked files' links that point at doc_rel or out_dir_rel.
    files = tracked_files if tracked_files is not None else git_tracked_files(root)
    doc_basename = posixpath.basename(doc_rel)
    out_basename = posixpath.basename(out_dir_rel.rstrip("/"))
    for rel in files:
        if rel == doc_rel or rel.startswith(out_dir_rel.rstrip("/") + "/") or is_never_rewrite(rel):
            continue
        if posixpath.splitext(rel)[1].lower() in BINARY_EXTS:
            continue
        p = root / rel
        if not p.is_file():
            findings.append(f"MISSING_TRACKED: {rel}")
            continue
        raw = p.read_bytes()
        if b"\x00" in raw:
            continue
        txt = raw.decode("utf-8")
        if doc_basename not in txt and out_basename not in txt:
            continue
        check_file_links(rel, only_doc_scope=True)

    return findings


# --- Reporting & CLI ---------------------------------------------------------------------------------------------------------

def format_plan(plan: SplitPlan) -> str:
    lines = [
        f"docsplit plan: {plan.doc} -> {plan.out_dir}/ ({len(plan.chapters)} chapters, source sha256={plan.doc_sha256[:12]})",
        f"  index: {plan.doc} ({len(plan.index_text.encode('utf-8'))} B)",
    ]
    for ch, body in zip(plan.chapters, plan.chapters_out):
        sz = len(body.encode("utf-8"))
        tag = f" [OVER-200KB > {plan.max_chapter_bytes} B]" if sz > plan.max_chapter_bytes else ""
        lines.append(f"  {plan.out_dir}/{ch.filename}: {sz} B  (## {ch.heading}){tag}")
    for ch in plan.oversized:
        sz = len(plan.chapters_out[ch.index].encode("utf-8"))
        lines.append(f"OVER-200KB: {plan.out_dir}/{ch.filename} ({sz} B > {plan.max_chapter_bytes} B): {ch.heading}")
    lines.append(f"round-trip: PASS (byte-for-byte verified, {len(plan.internal_rewrites)} internal link rewrite(s))")
    by_status: dict[str, int] = {}
    for act in plan.ref_actions:
        by_status[act.status] = by_status.get(act.status, 0) + 1
    lines.append(
        f"external refs: {len(plan.ref_actions)} scanned across tracked files; "
        f"{len(plan.external_rewrites)} file(s) to rewrite; "
        f"counts: " + (", ".join(f"{k}={v}" for k, v in sorted(by_status.items())) or "none")
    )
    for act in plan.ref_actions:
        if act.status != "rewritten":
            lines.append(f"  {act.status}: {act.file_path}:{act.line_no}: {act.detail}")
    if plan.unresolved_anchors:
        for u in plan.unresolved_anchors:
            lines.append(f"UNRESOLVED_ANCHOR: {u}")
    if plan.unsupported_links:
        for h in plan.unsupported_links:
            lines.append(f"UNSUPPORTED_LINK: {h.file_path}:{h.line_no}: [{h.form}] {h.snippet}")
    return "\n".join(lines)


def scan_repo_links(
    root: Path,
    doc_rel: str,
    out_dir_rel: str,
    tracked_files: list[str] | None = None,
) -> tuple[list[LinkFormHit], list[str], list[LinkFormHit], list[LinkFormHit]]:
    """Read-only scan of DOC_REL and every tracked Markdown document that links to DOC_REL.

    Returns (doc_hits, linking_files, external_in_scope_hits, external_all_hits).
    """
    doc_rel = _normalize_rel(doc_rel)
    out_dir_rel = _normalize_rel(out_dir_rel)
    doc_path = root / doc_rel
    if doc_path.is_symlink():
        raise DocSplitError(f"{doc_rel}: symlink refused")
    if not doc_path.is_file():
        raise DocSplitError(f"{doc_rel}: file not found")
    doc_bytes = doc_path.read_bytes()
    if b"\x00" in doc_bytes:
        raise DocSplitError(f"{doc_rel}: binary content (NUL byte) refused")
    doc_text = doc_bytes.decode("utf-8")
    doc_hits = scan_link_forms(doc_text, doc_rel)

    files = tracked_files if tracked_files is not None else git_tracked_files(root)
    doc_basename = posixpath.basename(doc_rel)
    out_prefix = out_dir_rel.rstrip("/") + "/"
    linking_files: list[str] = []
    ext_in_scope: list[LinkFormHit] = []
    ext_all: list[LinkFormHit] = []

    for rel in files:
        if rel == doc_rel or rel.startswith(out_prefix) or is_never_rewrite(rel):
            continue
        if posixpath.splitext(rel)[1].lower() != ".md":
            continue
        p = root / rel
        if not p.is_file():
            raise DocSplitError(f"tracked file missing on disk: {rel}")
        raw = p.read_bytes()
        if b"\x00" in raw:
            continue
        txt = raw.decode("utf-8")
        if doc_basename not in txt:
            continue
        linking_files.append(rel)
        hits = scan_link_forms(txt, rel)
        ext_all.extend(hits)
        lines = txt.splitlines()
        target_ref_labels = {
            h.ref_label for h in hits
            if h.form == "ref_def" and h.ref_label and doc_basename in h.snippet
        }
        for h in hits:
            ln = lines[h.line_no - 1] if 1 <= h.line_no <= len(lines) else ""
            if doc_basename in h.snippet or doc_basename in ln or (h.form == "ref_link" and h.ref_label in target_ref_labels):
                ext_in_scope.append(h)

    return doc_hits, linking_files, ext_in_scope, ext_all


def format_scan_report(
    doc_rel: str,
    doc_hits: list[LinkFormHit],
    linking_files: list[str],
    ext_in_scope: list[LinkFormHit],
    ext_all: list[LinkFormHit],
) -> str:
    def _counts(hits: list[LinkFormHit]) -> str:
        c = {f: 0 for f in ALL_LINK_FORMS}
        for h in hits:
            c[h.form] = c.get(h.form, 0) + 1
        return ", ".join(f"{f}={c[f]}" for f in ALL_LINK_FORMS)

    doc_unsup = [h for h in doc_hits if not h.supported]
    ext_unsup = [h for h in ext_in_scope if not h.supported]
    lines = [
        f"docsplit scan-links: {doc_rel} ({len(doc_hits)} hit(s), {len(doc_unsup)} unsupported)",
        f"  doc counts: {_counts(doc_hits)}",
        f"  linking md files: {len(linking_files)}",
        f"  external in-scope ({len(ext_in_scope)} hit(s), {len(ext_unsup)} unsupported): {_counts(ext_in_scope)}",
        f"  external all-in-file ({len(ext_all)} hit(s)): {_counts(ext_all)}",
    ]
    for h in doc_unsup + ext_unsup:
        lines.append(f"  UNSUPPORTED_LINK: {h.file_path}:{h.line_no}: [{h.form}] {h.snippet}")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Split a long Markdown document into one file per ## chapter.")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--plan", action="store_true", help="Print the split plan and link-rewrite summary; change nothing.")
    mode.add_argument("--write", action="store_true", help="Split the document, write chapter files and index, and rewrite links.")
    mode.add_argument("--check-links", action="store_true", help="Verify links and anchors of an already-split document.")
    mode.add_argument("--scan-links", action="store_true", help="Read-only scan of all link forms in DOC and linking Markdown docs.")
    parser.add_argument("--doc", default=DEFAULT_DOC, help=f"Repo-relative Markdown file to split (default: {DEFAULT_DOC}).")
    parser.add_argument("--out-dir", default=None, help="Repo-relative directory for chapter files (default: <doc stem>).")
    parser.add_argument("--root", default=None, help="Repository root directory (default: git rev-parse --show-toplevel).")
    parser.add_argument("--max-chapter-bytes", type=int, default=DEFAULT_MAX_CHAPTER_BYTES,
                        help=f"Threshold in bytes above which a chapter is reported as oversized (default: {DEFAULT_MAX_CHAPTER_BYTES}).")
    args = parser.parse_args(argv)

    try:
        root = resolve_root(args.root)
        doc_rel = _normalize_rel(args.doc)
        out_dir_rel = _normalize_rel(args.out_dir) if args.out_dir is not None else posixpath.splitext(doc_rel)[0]

        if args.scan_links:
            doc_hits, linking_files, ext_in_scope, ext_all = scan_repo_links(root, doc_rel, out_dir_rel)
            print(format_scan_report(doc_rel, doc_hits, linking_files, ext_in_scope, ext_all))
            unsup = [h for h in doc_hits if not h.supported] + [h for h in ext_in_scope if not h.supported]
            return 1 if unsup else 0

        if args.check_links:
            findings = check_links(root, doc_rel, out_dir_rel)
            if findings:
                for f in findings:
                    print(f, file=sys.stderr)
                print(f"docsplit check-links: FAIL ({len(findings)} finding(s))")
                return 1
            print(f"docsplit check-links: PASS ({doc_rel}, {out_dir_rel}/)")
            return 0

        plan = build_plan(root, doc_rel, out_dir_rel, max_chapter_bytes=args.max_chapter_bytes)
        print(format_plan(plan))
        if plan.unsupported_links:
            print(f"docsplit: FAIL ({len(plan.unsupported_links)} unsupported link form(s))", file=sys.stderr)
            return 1
        if plan.unresolved_anchors:
            print(f"docsplit: FAIL ({len(plan.unresolved_anchors)} unresolved anchor(s))", file=sys.stderr)
            return 1
        if args.write:
            write_plan(plan)
            print(
                f"docsplit write: PASS ({len(plan.chapters)} chapters written to {plan.out_dir}/, "
                f"{len(plan.external_rewrites)} tracked file(s) updated)"
            )
        return 0
    except DocSplitVerifyError as exc:
        print(f"docsplit: VERIFY FAILED: {exc}", file=sys.stderr)
        return 1
    except DocSplitError as exc:
        print(f"docsplit: ERROR: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
