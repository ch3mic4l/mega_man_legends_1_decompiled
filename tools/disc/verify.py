#!/usr/bin/env python3
"""Verify the user's disc image (and optionally the extracted files) against config/disc.<version>.yaml.

Usage:
  verify.py --version us            check the BIN: size, full SHA-1, track-1 SHA-1, zero tail
  verify.py --version us --files    also check files extracted by dumpsxiso
  verify.py --version us --bin build/us/MML.bin --quiet
                                    check a rebuilt image (tools/disc/patch_image.py) against the same
                                    hashes; on a mismatch name the differing sectors and their files.
                                    --quiet prints only the failures and one summary line
"""
import argparse
import hashlib
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
CHUNK_SECTORS = 4096


def check_bin(cfg, path=None):
    results = []
    path = ROOT / (path or cfg["bin"])
    label = path.relative_to(ROOT).as_posix() if path.is_relative_to(ROOT) else str(path)
    sector = cfg["sector_size"]
    if not path.exists():
        return [(False, f"{label} not found (run `make extract`, or `make disc` for the rebuilt image)")]
    size = path.stat().st_size
    expected_size = cfg["bin_sectors"] * sector
    results.append((size == expected_size, f"BIN size {size} bytes (expected {expected_size})"))
    if size != expected_size:
        return results

    # one SHA-1 pass: the digest of track 1 is a snapshot of the running hash at the track boundary
    full, track1_digest = hashlib.sha1(), None
    track1_bytes = cfg["track1_sectors"] * sector
    tail_zero = True
    offset = 0
    with open(path, "rb") as f:
        while chunk := f.read(CHUNK_SECTORS * sector):
            split = max(0, min(len(chunk), track1_bytes - offset))
            full.update(chunk[:split])
            if split < len(chunk) or offset + len(chunk) == track1_bytes:
                if track1_digest is None:
                    track1_digest = full.hexdigest()
                full.update(chunk[split:])
            tail = chunk[split:]
            if tail and tail.count(0) != len(tail):
                tail_zero = False
            offset += len(chunk)

    results.append((full.hexdigest() == cfg["bin_sha1"], f"BIN SHA-1 {full.hexdigest()}"))
    results.append((track1_digest == cfg["track1_sha1"],
                    f"track 1 SHA-1 {track1_digest} (first {cfg['track1_sectors']} sectors)"))
    results.append((tail_zero, "sectors after track 1 are all zero (ZNULL.DAT padding)"))
    return results


def differing_sectors(cfg, path, limit=8):
    """Messages naming the sectors of `path` that differ from the user's image, and the file whose
    extent holds each run (or the disc structure/gap when none does)."""
    sys.path.insert(0, str(ROOT / "tools" / "disc"))
    import patch_image
    sector = cfg["sector_size"]
    base_path = ROOT / cfg["bin"]
    if not base_path.exists() or Path(path).resolve() == base_path.resolve():
        return []
    with open(base_path, "rb") as base:
        extents = sorted((lba, lba + (size + 2047) // 2048, name)
                         for name, (lba, size) in patch_image.iso_files(base, sector).items())

        def owner(lba):
            return next((n for a, b, n in extents if a <= lba < b), "no file (disc structure or gap)")

        runs = []  # [first, end, owner]: consecutive differing sectors of one file
        base.seek(0)
        with open(path, "rb") as new:
            for lba in range(cfg["track1_sectors"]):
                if base.read(sector) == new.read(sector):
                    continue
                who = owner(lba)
                if runs and runs[-1][1] == lba and runs[-1][2] == who:
                    runs[-1][1] = lba + 1
                else:
                    runs.append([lba, lba + 1, who])
                    if len(runs) > limit:  # enough to name the problem; a broken image differs everywhere
                        break
    out = [f"sectors {first}..{end - 1} differ from the original: {who}" for first, end, who in runs[:limit]]
    if len(runs) > limit:
        out.append("... and more differing runs")
    return out


def check_files(cfg):
    results = []
    base = ROOT / cfg["extract_dir"]
    for name, expected in cfg["files"].items():
        path = base / name
        if not path.exists():
            results.append((False, f"{cfg['extract_dir']}/{name} not found"))
            continue
        actual = hashlib.sha1(path.read_bytes()).hexdigest()
        results.append((actual == expected, f"{name} SHA-1 {actual}"))
    return results


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--files", action="store_true", help="also check extracted files")
    ap.add_argument("--bin", help="image to check instead of the user's (e.g. build/us/MML.bin)")
    ap.add_argument("--quiet", action="store_true", help="print only failures and the summary")
    args = ap.parse_args()

    cfg = yaml.safe_load((ROOT / "config" / f"disc.{args.version}.yaml").read_text())
    results = check_bin(cfg, args.bin)
    if args.files:
        results += check_files(cfg)

    for ok, message in results:
        if not (ok and args.quiet):
            print(f"[{'PASS' if ok else 'FAIL'}] {message}")
    what = args.bin or "disc"
    if not all(ok for ok, _ in results):
        if args.bin and len(results) > 1:
            for line in differing_sectors(cfg, args.bin):
                print(f"[FAIL] {line}")
        sys.stdout.flush()
        print(f"verify: {what} does not match the expected {cfg['serial']} image", file=sys.stderr)
        return 1
    print(f"verify: {what} matches {cfg['serial']} (BIN and track 1 SHA-1)" if args.bin else f"verify: disc matches {cfg['serial']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
