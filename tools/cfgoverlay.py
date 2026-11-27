#!/usr/bin/env python3
"""Tracked team configs with a local overlay (m7-cfgsplit1, speedup 2026-11-26 item 4.3).

`config/servbot.yaml` and `config/team-profiles.yaml` hold the schema and the stable values (tracked). Each names, with a top-level
`overlay: FILE` (relative to its own directory), an untracked, gitignored file under `config/local/` that holds the per-day choices the
orchestrator changes (which panes are enabled, a pane's model, the active profile, a profile's per-pane picks). Readers lay the overlay on
the tracked file the way Servbot's `core.load_config` does: a mapping in both merges key by key, recursively; any other value (a scalar, a
list, null) replaces. A missing overlay is no overlay (the tracked defaults, no error); an unreadable one, one that is not a mapping, or one
that names an overlay of its own is an error.

    tools/cfgoverlay.py show FILE [--json] [--no-overlay]    the effective config (tracked + overlay) on stdout, `overlay` key dropped
    tools/cfgoverlay.py diff FILE OTHER                      compare FILE's effective config with OTHER's (a plain file, or another
                                                             tracked file with its overlay): exit 0 the same, 1 different (paths listed)
    tools/cfgoverlay.py set-pane FILE PANE KEY=VALUE ...     write per-day pane choices into FILE's overlay (one flow-mapping line per
                                                             pane under `panes:`; other lines, comments included, stay)

Exit status: 0 done (`diff`: the same), 1 `diff` found a difference, 2 an error (the reason on stderr).
"""

import argparse
import json
import os
import re
import sys
from pathlib import Path

import yaml


class OverlayError(Exception):
    pass


def read_mapping(path, what="config"):
    try:
        data = yaml.safe_load(Path(path).read_text())
    except OSError as e:
        raise OverlayError(f"cannot read {what} {path}: {e.strerror or e}")
    except yaml.YAMLError as e:
        raise OverlayError(f"{what} {path}: not YAML ({e})")
    data = data or {}
    if not isinstance(data, dict):
        raise OverlayError(f"{what} {path} is not a mapping")
    return data


def merge(base, over):
    """`over` laid on `base`: mappings merge key by key (recursively); any other value replaces."""
    out = dict(base)
    for k, v in over.items():
        out[k] = merge(out[k], v) if isinstance(v, dict) and isinstance(out.get(k), dict) else v
    return out


def overlay_path(raw, path):
    ov = raw.get("overlay")
    if ov is None:
        return None
    if not isinstance(ov, str) or not ov:
        raise OverlayError(f"{path}: overlay must be a file name")
    p = Path(os.path.expanduser(ov))
    return p if p.is_absolute() else Path(path).parent / p


def load(path, overlay=True):
    """The effective mapping of `path`: the file, with the overlay it names laid on top when that file exists."""
    raw = read_mapping(path)
    ov = overlay_path(raw, path)
    if overlay and ov is not None and ov.exists():
        over = read_mapping(ov, "overlay")
        if "overlay" in over:
            raise OverlayError(f"overlay {ov} names an overlay of its own (one level only)")
        raw = merge(raw, over)
    return raw


def effective(path, overlay=True):
    """load() without the `overlay` key itself (what a comparison with an un-split file needs)."""
    out = load(path, overlay)
    out.pop("overlay", None)
    return out


def differences(a, b, where=""):
    if isinstance(a, dict) and isinstance(b, dict):
        out = []
        for k in sorted(set(a) | set(b), key=str):
            w = f"{where}.{k}" if where else str(k)
            if k not in a:
                out.append(f"{w}: only in the second")
            elif k not in b:
                out.append(f"{w}: only in the first")
            else:
                out += differences(a[k], b[k], w)
        return out
    return [] if a == b else [f"{where or '(top)'}: {a!r} != {b!r}"]


SCALAR = re.compile(r"^(true|false|null|-?\d+|[A-Za-z0-9_.~/+-]+)$")


def flow_value(v):
    """A value for a one-line flow mapping: true/false/null/numbers/plain words as written, anything else JSON-quoted."""
    if not SCALAR.fullmatch(v):
        return json.dumps(v)
    return v


def set_pane(path, pane, pairs):
    """Write KEY=VALUE choices of `pane` into the overlay `path` names: its `panes:` line `  PANE: {k: v, ...}` is updated (or added)."""
    raw = read_mapping(path)
    ov = overlay_path(raw, path)
    if ov is None:
        raise OverlayError(f"{path} names no overlay")
    if not re.fullmatch(r"[A-Za-z0-9_.-]+", pane):
        raise OverlayError(f"bad pane name {pane!r}")
    kv = []
    for p in pairs:
        k, sep, v = p.partition("=")
        if not sep or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", k) or not v:
            raise OverlayError(f"not KEY=VALUE: {p!r}")
        kv.append((k, flow_value(v)))
    text = ov.read_text() if ov.exists() else ""
    if ov.exists():
        read_mapping(ov, "overlay")  # must parse before it is edited
    lines = text.splitlines()
    try:
        top = next(i for i, ln in enumerate(lines) if re.match(r"^panes:\s*(#.*)?$", ln))
    except StopIteration:
        if lines and lines[-1].strip():
            lines.append("")
        lines.append("panes:")
        top = len(lines) - 1
    end = top + 1
    while end < len(lines) and (not lines[end].strip() or lines[end].startswith((" ", "#"))):
        end += 1
    pat = re.compile(rf"^  {re.escape(pane)}:\s*\{{([^{{}}]*)\}}(\s*#.*)?$")
    for i in range(top + 1, end):
        m = pat.match(lines[i])
        if m:
            cur = [x.strip() for x in m.group(1).split(",") if x.strip()]
            have = [x.split(":", 1)[0].strip() for x in cur]
            for k, v in kv:
                if k in have:
                    cur[have.index(k)] = f"{k}: {v}"
                else:
                    cur.append(f"{k}: {v}")
                    have.append(k)
            lines[i] = f"  {pane}: {{{', '.join(cur)}}}{m.group(2) or ''}"
            break
        if re.match(rf"^  {re.escape(pane)}:", lines[i]):
            raise OverlayError(f"{ov}: pane {pane} is not a one-line flow mapping: edit it by hand")
    else:
        last = top
        for i in range(top + 1, end):
            if lines[i].startswith("  ") and lines[i].strip():
                last = i
        lines.insert(last + 1, f"  {pane}: {{{', '.join(f'{k}: {v}' for k, v in kv)}}}")
    new = "\n".join(lines) + "\n"
    data = yaml.safe_load(new) or {}
    got = (data.get("panes") or {}).get(pane) or {}
    for k, v in kv:
        if str(got.get(k)).lower() != str(yaml.safe_load(v)).lower():
            raise OverlayError(f"{ov}: the edit did not give {pane}.{k} = {v}")
    ov.parent.mkdir(parents=True, exist_ok=True)
    tmp = ov.with_name(ov.name + ".tmp")
    tmp.write_text(new)
    os.replace(tmp, ov)
    return ov


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("show")
    s.add_argument("file")
    s.add_argument("--json", action="store_true")
    s.add_argument("--no-overlay", action="store_true")
    d = sub.add_parser("diff")
    d.add_argument("file")
    d.add_argument("other")
    p = sub.add_parser("set-pane")
    p.add_argument("file")
    p.add_argument("pane")
    p.add_argument("pairs", nargs="+", metavar="KEY=VALUE")
    a = ap.parse_args(argv)
    try:
        if a.cmd == "show":
            cfg = effective(a.file, overlay=not a.no_overlay)
            print(json.dumps(cfg, indent=1, sort_keys=True) if a.json else yaml.safe_dump(cfg, sort_keys=True, allow_unicode=True), end="" if not a.json else "\n")
            return 0
        if a.cmd == "diff":
            diffs = differences(effective(a.file), effective(a.other))
            for x in diffs:
                print(x)
            print(f"cfgoverlay: {a.file} vs {a.other}: " + ("the same effective config" if not diffs else f"{len(diffs)} difference(s)"))
            return 1 if diffs else 0
        ov = set_pane(a.file, a.pane, a.pairs)
        print(f"cfgoverlay: {ov}: {a.pane} " + ", ".join(a.pairs))
        return 0
    except OverlayError as e:
        print(f"cfgoverlay: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
