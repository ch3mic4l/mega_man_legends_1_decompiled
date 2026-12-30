#!/usr/bin/env python3
"""Check relative Markdown links in tracked .md files of a git revision or working tree.

Checks that every relative link target exists as a tracked file or directory, and that every
fragment (#anchor) into a Markdown file matches a GitHub-style heading slug or explicit HTML
anchor (<a id>, <a name>, or id="..."). Fenced code blocks, indented code blocks and inline code
spans are ignored. A link may run over line ends inside one paragraph (CommonMark).

Where a target is looked for: with REV, in that revision's Git tree; without REV (the working
tree), on disk: a tracked file must be there as a file (a submodule as a directory), and a
directory counts only while it holds at least one tracked file that is there on disk.

Usage:
  .venv/bin/python tools/linkcheck.py [REV] [--root DIR] [--file PATH]... [--exclude PATH]...

Exit codes:
  0  no dead links
  1  one or more dead links (one line per dead link: NOFILE or NOANCHOR)
  2  input, git, or parse error (fail closed, never clean)
"""
from __future__ import annotations

import argparse
import bisect
import html
import os
import posixpath
import re
import stat
import subprocess
import sys
import unicodedata
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import unquote

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import gitrec  # noqa: E402
import lint_accepted  # noqa: E402

SHA_RE = re.compile(r"[0-9a-f]{40}")
SCHEME_RE = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.-]*:")
FENCE_OPEN_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})(.*)$")
ATX_HEADING_RE = re.compile(r"^ {0,3}(#{1,6})(?:[ \t]+(.*?))?[ \t]*(?:[ \t]+#+[ \t]*)?$")
SETEXT_UNDERLINE_RE = re.compile(r"^ {0,3}(=+|-+)[ \t]*$")
HTML_ANCHOR_RE = re.compile(
    r"""<[a-zA-Z][^>]*?\b(?:id|name)\s*=\s*(?:"([^"]+)"|'([^']+)')""",
    re.IGNORECASE,
)
HTML_TAG_RE = re.compile(r"</?[a-zA-Z][^>]*>")
REF_DEF_RE = re.compile(r"^ {0,3}\[([^\]]+)\]:[ \t]*(.*?)[ \t]*$")
LIST_MARKER_RE = re.compile(r"^( *)([-*+]|[0-9]{1,9}[.)])( +|$)")
# A line that starts a block of its own (list item, ATX heading, table row, block quote): a link never runs into it.
BLOCK_START_RE = re.compile(r"^[ \t]*(?:[-*+](?:[ \t]|$)|[0-9]{1,9}[.)](?:[ \t]|$)|#{1,6}(?:[ \t]|$)|\||>)")
LS_FILES_RE = re.compile(r"([0-7]{6}) ([0-9a-f]{40,64}) ([0-3])\t(.+)", re.DOTALL)
# The closed list of index entry modes: regular file, executable file, symbolic link, submodule (gitlink).
FILE_MODES = ("100644", "100755", "120000")
GITLINK_MODE = "160000"
BATCH_HEADER_RE = re.compile(rb"^([0-9a-f]{40}) (blob|tree|commit|tag) ([0-9]+)$")
LINE_ANCHOR_RE = re.compile(r"^L[0-9]+(?:-L[0-9]+)?$")
ESCAPABLE_PUNCT = set(r"""!"#$%&'()*+,-./:;<=>?@[\]^_`{|}~""")


class LinkCheckError(Exception):
    """Fail-closed error on bad input, unreadable file, or failed git child."""


@dataclass(frozen=True)
class Finding:
    kind: str  # "NOFILE" or "NOANCHOR"
    file: str
    line: int
    target: str

    def format(self) -> str:
        return f"{self.kind} {self.file}:{self.line}: {self.target}"


def _run_git(root: Path, args: list[str], *, input_bytes: bytes | None = None) -> bytes:
    try:
        proc = subprocess.run(
            ["git", *args],
            cwd=str(root),
            input=input_bytes,
            capture_output=True,
            check=False,
        )
    except OSError as exc:
        raise LinkCheckError(f"git {args[0]}: failed to start ({exc})") from None
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", "replace").strip()
        raise LinkCheckError(f"git {' '.join(args[:2])} exited {proc.returncode}: {err or 'no stderr'}")
    return proc.stdout


def _resolve_root(root_arg: str) -> Path:
    root = Path(root_arg)
    if not root.is_dir():
        raise LinkCheckError(f"root is not a directory: {root_arg}")
    out = _run_git(root, ["rev-parse", "--show-toplevel"])
    top = out.decode("utf-8", "strict").strip()
    if not top:
        raise LinkCheckError(f"git rev-parse --show-toplevel returned empty output for {root_arg}")
    return Path(os.path.realpath(root))


def _resolve_rev(root: Path, rev: str) -> str:
    try:
        lint_accepted.revision_syntax(rev)
    except lint_accepted.LoadError as exc:
        raise LinkCheckError(f"invalid revision {rev!r}: {exc}") from None
    out = _run_git(root, ["rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}"])
    sha = out.decode("utf-8", "strict").strip()
    if not SHA_RE.fullmatch(sha):
        raise LinkCheckError(f"revision {rev!r} did not resolve to a 40-hex commit sha: {sha!r}")
    return sha


def _normalize_rel_path(raw: str, flag: str) -> str:
    if not raw or not raw.strip():
        raise LinkCheckError(f"{flag}: empty path")
    norm = posixpath.normpath(raw.replace("\\", "/"))
    if norm.startswith("/") or norm == ".." or norm.startswith("../"):
        raise LinkCheckError(f"{flag}: path escapes repository root: {raw!r}")
    return norm


def _list_tree_files(root: Path) -> tuple[set[str], dict[str, str]]:
    """Return (tracked_files, mode of each) from the index (`git ls-files -s -z`)."""
    out = _run_git(root, ["ls-files", "-s", "-z"])
    if not out:
        return set(), {}
    if not out.endswith(b"\x00"):
        raise LinkCheckError("git ls-files -s -z: output cut off (missing NUL terminator)")
    text = out[:-1].decode("utf-8", "surrogateescape")
    modes: dict[str, str] = {}
    for record in text.split("\x00"):
        m = LS_FILES_RE.fullmatch(record)
        if not m:
            raise LinkCheckError(f"git ls-files -s -z: record not understood: {record!r}")
        mode, path = m.group(1), m.group(4)
        if mode not in FILE_MODES and mode != GITLINK_MODE:
            raise LinkCheckError(f"git ls-files -s -z: unexpected mode {mode} for {path!r}")
        if modes.setdefault(path, mode) != mode:
            # An unmerged path whose stages disagree on the kind: no single answer what must be on disk.
            raise LinkCheckError(f"git ls-files -s -z: {path!r} has two modes ({modes[path]}, {mode})")
    return set(modes), modes


def _present_on_disk(root: Path, modes: dict[str, str]) -> tuple[set[str], set[str]]:
    """Return (files, dirs) of the tracked paths that are really there in the working tree.

    A tracked file counts when it is a regular file or a symbolic link on disk, a submodule when it
    is a directory; a directory counts when at least one such path lies in it. Anything the disk
    cannot be asked about (other than "not there") fails closed.
    """
    present: set[str] = set()
    for path, mode in modes.items():
        try:
            st = os.lstat(os.path.join(str(root), path))
        except (FileNotFoundError, NotADirectoryError):
            continue
        except OSError as exc:
            raise LinkCheckError(f"{path}: cannot be looked at on disk ({exc})") from None
        if mode == GITLINK_MODE:
            ok = stat.S_ISDIR(st.st_mode)
        else:
            ok = stat.S_ISREG(st.st_mode) or stat.S_ISLNK(st.st_mode)
        if ok:
            present.add(path)
    return present, _parent_dirs(present)


def _list_rev_files(root: Path, sha: str) -> tuple[set[str], set[str], dict[str, str]]:
    """Return (tracked_files, tracked_dirs, blob_oids) from `git ls-tree -r -z SHA`."""
    out = _run_git(root, ["ls-tree", "-r", "-z", sha])
    try:
        entries = gitrec.tree_entries(out, z=True)
    except gitrec.GitRecordError as exc:
        raise LinkCheckError(f"git ls-tree: {exc}") from None
    files: set[str] = set()
    blob_oids: dict[str, str] = {}
    for entry in entries:
        if entry.kind == "blob":
            files.add(entry.path)
            blob_oids[entry.path] = entry.oid
        elif entry.kind == "commit":
            # Submodule gitlink: valid path/directory target, not a readable markdown blob.
            files.add(entry.path)
        else:
            raise LinkCheckError(f"git ls-tree: unexpected entry kind {entry.kind!r} for {entry.path!r}")
    return files, _parent_dirs(files), blob_oids


def _parent_dirs(files: set[str]) -> set[str]:
    dirs: set[str] = set()
    for path in files:
        parent = posixpath.dirname(path)
        while parent:
            if parent in dirs:
                break
            dirs.add(parent)
            parent = posixpath.dirname(parent)
    return dirs


def _read_rev_blobs(root: Path, path_to_oid: dict[str, str], paths: list[str]) -> dict[str, str]:
    """Read UTF-8 blobs via `git cat-file --batch`, failing closed on any missing/bad object."""
    if not paths:
        return {}
    specs = [path_to_oid[p] for p in paths]
    req = ("\n".join(specs) + "\n").encode("ascii")
    raw = _run_git(root, ["cat-file", "--batch"], input_bytes=req)
    pos = 0
    total = len(raw)
    result: dict[str, str] = {}
    for path, oid in zip(paths, specs):
        nl = raw.find(b"\n", pos)
        if nl == -1:
            raise LinkCheckError(f"git cat-file --batch: truncated header for {path} ({oid})")
        header = raw[pos:nl]
        pos = nl + 1
        m = BATCH_HEADER_RE.fullmatch(header)
        if not m:
            raise LinkCheckError(f"git cat-file --batch: unexpected header for {path}: {header!r}")
        got_oid = m.group(1).decode("ascii")
        kind = m.group(2).decode("ascii")
        size = int(m.group(3))
        if got_oid != oid or kind != "blob":
            raise LinkCheckError(f"git cat-file --batch: expected blob {oid} for {path}, got {kind} {got_oid}")
        if pos + size + 1 > total:
            raise LinkCheckError(f"git cat-file --batch: truncated body for {path} (need {size} bytes)")
        body = raw[pos:pos + size]
        if raw[pos + size:pos + size + 1] != b"\n":
            raise LinkCheckError(f"git cat-file --batch: missing trailing newline for {path}")
        pos += size + 1
        try:
            result[path] = body.decode("utf-8", "strict")
        except UnicodeDecodeError as exc:
            raise LinkCheckError(f"{path}: invalid UTF-8 in revision blob ({exc})") from None
    if pos != total:
        raise LinkCheckError(f"git cat-file --batch: {total - pos} trailing unread byte(s)")
    return result


def _read_tree_file(root: Path, rel_path: str) -> str:
    full = root / rel_path
    if not full.is_file():
        raise LinkCheckError(f"{rel_path}: tracked file missing or not a regular file on disk")
    try:
        raw = full.read_bytes()
    except OSError as exc:
        raise LinkCheckError(f"{rel_path}: unreadable ({exc})") from None
    try:
        return raw.decode("utf-8", "strict")
    except UnicodeDecodeError as exc:
        raise LinkCheckError(f"{rel_path}: invalid UTF-8 ({exc})") from None


def _split_code_spans(text: str) -> list[tuple[bool, str]]:
    """Split a line into (is_code, segment) tuples following CommonMark inline code span rules."""
    parts: list[tuple[bool, str]] = []
    buf: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        if text[i] == "\\" and i + 1 < n and text[i + 1] in ESCAPABLE_PUNCT:
            buf.append(text[i:i + 2])
            i += 2
            continue
        if text[i] == "`":
            j = i
            while j < n and text[j] == "`":
                j += 1
            ticks = j - i
            # Search for a closing run of exact length `ticks`
            k = j
            found = -1
            while k < n:
                if text[k] == "`":
                    m = k
                    while m < n and text[m] == "`":
                        m += 1
                    if m - k == ticks:
                        found = k
                        break
                    k = m
                else:
                    k += 1
            if found != -1:
                if buf:
                    parts.append((False, "".join(buf)))
                    buf.clear()
                inner = text[j:found]
                if len(inner) >= 2 and inner[0] == " " and inner[-1] == " " and inner.strip(" "):
                    inner = inner[1:-1]
                parts.append((True, inner))
                i = found + ticks
                continue
            buf.append(text[i:j])
            i = j
            continue
        buf.append(text[i])
        i += 1
    if buf:
        parts.append((False, "".join(buf)))
    return parts


def _unescape_md(text: str) -> str:
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        if text[i] == "\\" and i + 1 < n and text[i + 1] in ESCAPABLE_PUNCT:
            out.append(text[i + 1])
            i += 2
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def _strip_inline_links(text: str) -> str:
    """Replace [label](url) and ![alt](url) with label/alt (supports balanced parens in url)."""
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        if text[i] == "\\" and i + 1 < n and text[i + 1] in ESCAPABLE_PUNCT:
            out.append(text[i:i + 2])
            i += 2
            continue
        start = i
        if text[i] == "!" and i + 1 < n and text[i + 1] == "[":
            i += 1
        if text[i] == "[":
            # Find matching ]
            depth = 1
            j = i + 1
            while j < n and depth > 0:
                if text[j] == "\\" and j + 1 < n:
                    j += 2
                    continue
                if text[j] == "[":
                    depth += 1
                elif text[j] == "]":
                    depth -= 1
                j += 1
            if depth == 0 and j < n and text[j] == "(":
                label = text[i + 1:j - 1]
                # Find matching )
                pdepth = 1
                k = j + 1
                while k < n and pdepth > 0:
                    if text[k] == "\\" and k + 1 < n:
                        k += 2
                        continue
                    if text[k] == "(":
                        pdepth += 1
                    elif text[k] == ")":
                        pdepth -= 1
                    k += 1
                if pdepth == 0:
                    out.append(_strip_inline_links(label))
                    i = k
                    continue
            elif depth == 0 and j < n and text[j] == "[":
                # Reference link [label][ref]
                k = text.find("]", j + 1)
                if k != -1:
                    out.append(_strip_inline_links(text[i + 1:j - 1]))
                    i = k + 1
                    continue
        out.append(text[start])
        i = start + 1
    return "".join(out)


def _strip_emphasis(text: str) -> str:
    """Remove Markdown emphasis/strikethrough delimiters while preserving intra-word underscores."""
    text = re.sub(r"~~(.+?)~~", r"\1", text)
    text = re.sub(r"\*\*(.+?)\*\*", r"\1", text)
    text = re.sub(r"\*(.+?)\*", r"\1", text)
    text = re.sub(r"(?<!\w)__(.+?)__(?!\w)", r"\1", text)
    text = re.sub(r"(?<!\w)_(.+?)_(?!\w)", r"\1", text)
    return text


def github_slug(heading: str) -> str:
    """Compute the GitHub GFM heading anchor slug (github-slugger rules)."""
    rendered_parts: list[str] = []
    for is_code, seg in _split_code_spans(heading):
        if is_code:
            rendered_parts.append(seg)
        else:
            s = _strip_inline_links(seg)
            s = HTML_TAG_RE.sub("", s)
            s = _strip_emphasis(s)
            s = _unescape_md(s)
            s = html.unescape(s)
            rendered_parts.append(s)
    plain = "".join(rendered_parts).strip().lower()
    out: list[str] = []
    for ch in plain:
        if ch == " ":
            out.append("-")
        elif ch in ("-", "_"):
            out.append(ch)
        else:
            cat = unicodedata.category(ch)
            if cat[0] in ("L", "M", "N"):
                out.append(ch)
    return "".join(out)


def _iter_non_fenced_lines(text: str):
    """Yield (line_no, line) for lines outside fenced code blocks."""
    fence_char: str | None = None
    fence_len = 0
    for line_no, raw_line in enumerate(text.splitlines(), 1):
        if fence_char is None:
            m = FENCE_OPEN_RE.match(raw_line)
            if m:
                marker, info = m.group(1), m.group(2)
                if marker[0] == "~" or "`" not in info:
                    fence_char = marker[0]
                    fence_len = len(marker)
                    continue
            yield line_no, raw_line
        else:
            stripped = raw_line.lstrip(" ")
            if len(raw_line) - len(stripped) <= 3 and stripped.startswith(fence_char * fence_len):
                rest = stripped.lstrip(fence_char)
                if not rest.strip(" \t"):
                    fence_char = None
                    fence_len = 0


def _indent(line: str) -> int:
    expanded = line.expandtabs(4)
    return len(expanded) - len(expanded.lstrip(" "))


def _iter_live_lines(text: str):
    """Yield (line_no, line) for the lines outside fenced and indented code blocks.

    An indented code block (CommonMark): a line indented four columns or more that does not continue
    a paragraph (the line before it is blank, a heading, left out, or the start of the text) and that is not
    inside a list. Inside a list such a line is taken as the item's own text and stays checked, also
    where a renderer would show code: this function leaves out less than a renderer, never more.
    A list runs from an item marker indented at most three columns until the first line after a
    blank line that is indented less than the item's text and is no item itself.
    """
    list_offset: int | None = None  # the text column of the outermost open list item
    prev_no = 0
    prev_text = False  # the line before is a kept line with text (a paragraph this line may continue)
    after_blank = False
    for line_no, line in _iter_non_fenced_lines(text):
        if line_no != prev_no + 1:
            prev_text = False  # a fenced block lies between
        prev_no = line_no
        if not line.strip():
            prev_text = False
            after_blank = True
            yield line_no, line
            continue
        expanded = line.expandtabs(4)
        indent = _indent(line)
        marker = LIST_MARKER_RE.match(expanded)
        if marker:
            gap = len(marker.group(3))
            offset = indent + len(marker.group(2)) + (gap if 1 <= gap <= 4 else 1)
        if list_offset is None:
            if marker and indent <= 3:
                list_offset = offset
        elif marker and indent < list_offset:
            list_offset = offset
        elif after_blank and indent < list_offset:
            list_offset = None
        after_blank = False
        if list_offset is None and indent >= 4 and not prev_text:
            continue  # indented code; prev_text stays False, so the block's next lines are left out too
        # A heading is no paragraph: an indented line right under it is code, not its continuation.
        prev_text = not (ATX_HEADING_RE.match(line) or (prev_text and SETEXT_UNDERLINE_RE.match(line)))
        yield line_no, line


def extract_anchors(text: str) -> set[str]:
    """Return every GitHub heading slug and explicit HTML anchor in Markdown text."""
    anchors: set[str] = set()
    counts: dict[str, int] = {}
    prev_line_no = -1
    prev_line = ""

    def _add_heading(raw_heading: str) -> None:
        base = github_slug(raw_heading)
        if base in anchors:
            idx = counts.get(base, 1)
            while f"{base}-{idx}" in anchors:
                idx += 1
            slug = f"{base}-{idx}"
            counts[base] = idx + 1
        else:
            slug = base
            counts.setdefault(base, 1)
        anchors.add(slug)

    for line_no, line in _iter_live_lines(text):
        # Explicit HTML anchors (<a id="...">, <a name="...">, <h2 id="...">) outside inline code
        non_code = "".join(seg for is_code, seg in _split_code_spans(line) if not is_code)
        for m in HTML_ANCHOR_RE.finditer(non_code):
            val = m.group(1) if m.group(1) is not None else m.group(2)
            anchors.add(val)
            anchors.add(val.lower())

        m = ATX_HEADING_RE.match(line)
        if m:
            _add_heading(m.group(2) or "")
            prev_line_no = -1
            prev_line = ""
            continue

        if (
            prev_line_no == line_no - 1
            and prev_line.strip()
            and not prev_line.lstrip().startswith((">", "|", "-", "*", "+"))
            and SETEXT_UNDERLINE_RE.match(line)
        ):
            _add_heading(prev_line.strip())
            prev_line_no = -1
            prev_line = ""
            continue

        prev_line_no = line_no
        prev_line = line

    return anchors


def _valid_title(title: str) -> bool:
    """Return True if title matches CommonMark link title syntax ("...", '...', or (...))."""
    if len(title) < 2:
        return False
    if title[0] == '"' and title[-1] == '"':
        return True
    if title[0] == "'" and title[-1] == "'":
        return True
    if title[0] == "(" and title[-1] == ")":
        return True
    return False


def _parse_destination(raw: str) -> str | None:
    """Parse a CommonMark link destination (angle-bracketed or bare, with optional quoted title)."""
    s = raw.strip()
    if not s:
        return None
    if s.startswith("<"):
        end = s.find(">")
        if end == -1:
            return None
        dest = s[1:end].strip()
        rest = s[end + 1:].strip()
        if rest and not _valid_title(rest):
            return None
        return dest or None
    # Bare destination: non-whitespace, optionally followed by whitespace + valid CommonMark title.
    parts = s.split(None, 1)
    if not parts:
        return None
    if len(parts) == 2 and not _valid_title(parts[1].strip()):
        return None
    return parts[0]


def _scan_inline_links(segment: list[tuple[int, str]], links: list[tuple[int, str]]) -> None:
    """Find the inline links and images of one run of paragraph lines; a link may cross its line ends."""
    # Replace inline code spans with spaces of same length so brackets inside code are ignored
    masked_lines = [
        "".join(" " * len(seg) if is_code else seg for is_code, seg in _split_code_spans(line))
        for _, line in segment
    ]
    starts: list[int] = []
    pos = 0
    for text_line in masked_lines:
        starts.append(pos)
        pos += len(text_line) + 1
    masked = "\n".join(masked_lines)

    def _line_of(offset: int) -> int:
        return segment[bisect.bisect_right(starts, offset) - 1][0]

    i = 0
    n = len(masked)
    while i < n:
        if masked[i] == "\\" and i + 1 < n and masked[i + 1] in ESCAPABLE_PUNCT:
            i += 2
            continue
        if masked[i] == "[":
            # Find matching ]
            depth = 1
            j = i + 1
            while j < n and depth > 0:
                if masked[j] == "\\" and j + 1 < n:
                    j += 2
                    continue
                if masked[j] == "[":
                    depth += 1
                elif masked[j] == "]":
                    depth -= 1
                j += 1
            if depth == 0 and j < n and masked[j] == "(":
                # Find matching ) allowing balanced parentheses
                pdepth = 1
                k = j + 1
                while k < n and pdepth > 0:
                    if masked[k] == "\\" and k + 1 < n:
                        k += 2
                        continue
                    if masked[k] == "(":
                        pdepth += 1
                    elif masked[k] == ")":
                        pdepth -= 1
                    k += 1
                if pdepth == 0:
                    dest = _parse_destination(masked[j + 1:k - 1])
                    if dest is not None:
                        links.append((_line_of(i), dest))
                    # Go on right behind this "[": an image or link inside the link text is read too.
        i += 1


def extract_links(text: str) -> list[tuple[int, str]]:
    """Return [(line_no, destination)] for inline links/images and reference definitions outside code.

    line_no is the line the link starts on (its "["). A destination may stand on the line after its
    "(" or after its "[label]:" (CommonMark allows one line end there).
    """
    links: list[tuple[int, str]] = []
    lines = list(_iter_live_lines(text))
    segment: list[tuple[int, str]] = []

    def _flush() -> None:
        if segment:
            _scan_inline_links(segment, links)
            segment.clear()

    idx = 0
    while idx < len(lines):
        line_no, line = lines[idx]
        if not line.strip():
            _flush()
            idx += 1
            continue
        # Reference link definition: [label]: dest "title", the destination on this line or the next
        rm = REF_DEF_RE.match(line)
        if rm:
            rest = rm.group(2)
            consumed = 1
            if not rest and idx + 1 < len(lines) and lines[idx + 1][0] == line_no + 1:
                rest = lines[idx + 1][1]
                consumed = 2
            dest = _parse_destination(rest)
            if dest is not None:
                _flush()
                links.append((line_no, dest))
                idx += consumed
                continue
            # Not a definition after all (no destination, or words where a title must be): plain text below.
        if segment and (segment[-1][0] != line_no - 1 or BLOCK_START_RE.match(line)):
            _flush()
        segment.append((line_no, line))
        idx += 1
    _flush()
    links.sort(key=lambda item: item[0])
    return links


def is_external(dest: str) -> bool:
    return bool(SCHEME_RE.match(dest)) or dest.startswith("//")


def check_links(
    *,
    root: str | Path = ".",
    rev: str | None = None,
    files: list[str] | None = None,
    excludes: list[str] | None = None,
) -> tuple[list[Finding], int, str]:
    """Check relative links in tracked .md files.

    Returns (findings, checked_file_count, source_identity).
    Raises LinkCheckError on any invalid input, unreadable file, or failed git child.
    """
    resolved_root = _resolve_root(str(root))
    exclude_set = {_normalize_rel_path(p, "--exclude") for p in (excludes or [])}
    only_files = [_normalize_rel_path(p, "--file") for p in (files or [])]

    blob_oids: dict[str, str] = {}
    if rev is not None:
        sha = _resolve_rev(resolved_root, rev)
        tracked_files, tracked_dirs, blob_oids = _list_rev_files(resolved_root, sha)
        source_id = f"rev:{sha}"
    else:
        sha = None
        tracked_files, modes = _list_tree_files(resolved_root)
        tracked_dirs = set()
        source_id = f"tree:{resolved_root}"

    if not tracked_files:
        raise LinkCheckError(f"no tracked files found in {source_id}")

    all_md = sorted(f for f in tracked_files if f.lower().endswith(".md"))
    if not all_md:
        raise LinkCheckError(f"no tracked .md files found in {source_id}")

    if only_files:
        for p in only_files:
            if p not in tracked_files:
                raise LinkCheckError(f"--file {p!r}: not a tracked file in {source_id}")
            if not p.lower().endswith(".md"):
                raise LinkCheckError(f"--file {p!r}: not a .md file")
        check_md = [p for p in only_files if p not in exclude_set]
    else:
        check_md = [p for p in all_md if p not in exclude_set]

    if not check_md:
        raise LinkCheckError("no .md files left to check after exclusions")

    # Where a link target is looked for: the revision's own tree, or (working tree) the disk.
    if sha is not None:
        target_files, target_dirs = tracked_files, tracked_dirs
    else:
        target_files, target_dirs = _present_on_disk(resolved_root, modes)

    # Preload contents in rev mode in one git cat-file --batch call (for all .md files we may read)
    contents: dict[str, str] = {}
    if sha is not None:
        md_blobs = [p for p in all_md if p in blob_oids]
        contents = _read_rev_blobs(resolved_root, blob_oids, md_blobs)

    anchor_cache: dict[tuple[str, str], set[str]] = {}

    def _get_text(path: str) -> str:
        if path not in contents:
            if sha is not None:
                raise LinkCheckError(f"{path}: markdown target is not a blob in {source_id}")
            contents[path] = _read_tree_file(resolved_root, path)
        return contents[path]

    def _get_anchors(path: str) -> set[str]:
        key = (source_id, path)
        if key not in anchor_cache:
            anchor_cache[key] = extract_anchors(_get_text(path))
        return anchor_cache[key]

    findings: list[Finding] = []
    for md_file in check_md:
        text = _get_text(md_file)
        for line_no, dest in extract_links(text):
            if is_external(dest):
                continue
            path_part, has_hash, anchor_raw = dest.partition("#")
            path_part = unquote(path_part.split("?", 1)[0])
            anchor = unquote(anchor_raw) if has_hash else ""

            if path_part:
                if path_part.startswith("/"):
                    findings.append(Finding("NOFILE", md_file, line_no, dest))
                    continue
                joined = posixpath.join(posixpath.dirname(md_file), path_part)
                target = posixpath.normpath(joined)
            else:
                target = md_file

            if target == ".." or target.startswith("../"):
                findings.append(Finding("NOFILE", md_file, line_no, dest))
                continue

            is_file = target in target_files
            is_dir = target == "." or target.rstrip("/") in target_dirs
            if not is_file and not is_dir:
                findings.append(Finding("NOFILE", md_file, line_no, dest))
                continue

            if has_hash and anchor:
                if is_file and target.lower().endswith(".md"):
                    anchors = _get_anchors(target)
                    if anchor not in anchors and anchor.lower() not in anchors:
                        findings.append(Finding("NOANCHOR", md_file, line_no, dest))
                elif is_file:
                    if not LINE_ANCHOR_RE.fullmatch(anchor):
                        findings.append(Finding("NOANCHOR", md_file, line_no, dest))
                else:
                    findings.append(Finding("NOANCHOR", md_file, line_no, dest))

    return findings, len(check_md), source_id


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description="Check relative links in tracked .md files of a git revision or working tree.",
    )
    ap.add_argument("rev", nargs="?", default=None, help="Git revision to check (default: working tree).")
    ap.add_argument("--root", default=".", help="Repository root directory (default: .).")
    ap.add_argument("--file", dest="files", action="append", default=[], help="Check only these tracked .md files.")
    ap.add_argument("--exclude", dest="excludes", action="append", default=[], help="Skip checking links in these files.")
    args = ap.parse_args(argv)

    try:
        findings, checked, source_id = check_links(
            root=args.root,
            rev=args.rev,
            files=args.files,
            excludes=args.excludes,
        )
    except LinkCheckError as exc:
        print(f"linkcheck: ERROR: {exc}", file=sys.stderr)
        return 2

    for finding in findings:
        print(finding.format())
    print(f"linkcheck: {len(findings)} dead link(s) in {checked} file(s) ({source_id})")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
