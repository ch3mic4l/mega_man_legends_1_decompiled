#!/usr/bin/env python3
"""Extract the 44 unique overlay code payloads from the extracted DAT archives.

Reads config/overlays.us.yaml (tools/inventory.py's output): each unit names the archive chunk that
holds its payload. The payload is that chunk's bytes after the 0x800-byte header, cut out with
tools/mmlarc.py's own chain walker. Every payload's size and SHA-1 are checked against the yaml
before it is written to extract/<version>/ovl/<id>.bin (gitignored, like all game data), which is the
`target_path` of the unit's splat yaml.

  extract_ovl.py [--version us] [--unit ID ...] [--force]

A cached payload is reused only if it passes every time: its size and SHA-1 are those of the inventory
(so a change to the inventory's size, hash or chunk choice, or to this extractor, is never masked by a
file that merely looks newer than its archive) and it is not older than its archive. Hashing 44 small
files is cheap, so a plain `make` after the first run still does next to no work.
"""
import argparse
import hashlib
import sys
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mmlarc  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


def load_units(version="us"):
    return yaml.safe_load((ROOT / "config" / f"overlays.{version}.yaml").read_text())["units"]


def payload_path(version, uid):
    return ROOT / "extract" / version / "ovl" / f"{uid}.bin"


def archive_path(unit):
    """The archive that holds the unit's payload: the first one listed (all copies are identical)."""
    return mmlarc.ARCHIVE_DIR / unit["archives"][0]["archive"]


def extract_payload(unit):
    """The unit's payload bytes, verified against the inventory (raises ValueError on a mismatch)."""
    ref = unit["archives"][0]
    chunks = mmlarc.walk_archive(archive_path(unit).read_bytes())
    payload = chunks[ref["chunk"]].payload
    if len(payload) != unit["size"]:
        raise ValueError(f"{unit['id']}: payload is {len(payload):#x} bytes, inventory says {unit['size']:#x}")
    sha1 = hashlib.sha1(payload).hexdigest()
    if sha1 != unit["sha1"]:
        raise ValueError(f"{unit['id']}: payload sha1 {sha1} != inventory {unit['sha1']}")
    return payload


def cache_is_current(unit, out, src):
    """True if `out` is a valid payload for `unit` and no older than the archive `src`."""
    if not out.exists() or out.stat().st_mtime < src.stat().st_mtime:
        return False
    data = out.read_bytes()
    return len(data) == unit["size"] and hashlib.sha1(data).hexdigest() == unit["sha1"]


def ensure_payloads(units, version="us", force=False):
    """Write every missing, stale or invalid payload; returns the ids that were (re)written."""
    written = []
    for unit in units:
        out = payload_path(version, unit["id"])
        src = archive_path(unit)
        if not src.exists():
            raise SystemExit(f"{src.relative_to(ROOT)} is missing (run `make extract`)")
        if not force and cache_is_current(unit, out, src):
            continue
        payload = extract_payload(unit)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(payload)
        written.append(unit["id"])
    return written


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--unit", action="append", help="unit id(s) to extract (default: all)")
    ap.add_argument("--force", action="store_true", help="rewrite payloads that look current")
    args = ap.parse_args(argv)
    units = load_units(args.version)
    if args.unit:
        units = [u for u in units if u["id"] in args.unit]
        if len(units) != len(args.unit):
            raise SystemExit(f"unknown unit id in {args.unit}")
    written = ensure_payloads(units, args.version, args.force)
    print(f"extract_ovl: {len(written)} written, {len(units) - len(written)} current")
    return 0


if __name__ == "__main__":
    sys.exit(main())
