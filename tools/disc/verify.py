#!/usr/bin/env python3
"""Verify the user's disc image (and optionally the extracted files) against config/disc.<version>.yaml.

Usage:
  verify.py --version us            check the BIN: size, full SHA-1, track-1 SHA-1, zero tail
  verify.py --version us --files    also check files extracted by dumpsxiso
"""
import argparse
import hashlib
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
CHUNK_SECTORS = 4096


def check_bin(cfg):
    results = []
    path = ROOT / cfg["bin"]
    sector = cfg["sector_size"]
    if not path.exists():
        return [(False, f"{cfg['bin']} not found (run `make extract`)")]
    size = path.stat().st_size
    expected_size = cfg["bin_sectors"] * sector
    results.append((size == expected_size, f"BIN size {size} bytes (expected {expected_size})"))
    if size != expected_size:
        return results

    full, track1 = hashlib.sha1(), hashlib.sha1()
    track1_bytes = cfg["track1_sectors"] * sector
    tail_zero = True
    offset = 0
    with open(path, "rb") as f:
        while chunk := f.read(CHUNK_SECTORS * sector):
            full.update(chunk)
            split = max(0, min(len(chunk), track1_bytes - offset))
            track1.update(chunk[:split])
            tail = chunk[split:]
            if tail and tail.count(0) != len(tail):
                tail_zero = False
            offset += len(chunk)

    results.append((full.hexdigest() == cfg["bin_sha1"], f"BIN SHA-1 {full.hexdigest()}"))
    results.append((track1.hexdigest() == cfg["track1_sha1"],
                    f"track 1 SHA-1 {track1.hexdigest()} (first {cfg['track1_sectors']} sectors)"))
    results.append((tail_zero, "sectors after track 1 are all zero (ZNULL.DAT padding)"))
    return results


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
    args = ap.parse_args()

    cfg = yaml.safe_load((ROOT / "config" / f"disc.{args.version}.yaml").read_text())
    results = check_bin(cfg)
    if args.files:
        results += check_files(cfg)

    for ok, message in results:
        print(f"[{'PASS' if ok else 'FAIL'}] {message}")
    if not all(ok for ok, _ in results):
        print(f"verify: disc does not match the expected {cfg['serial']} image", file=sys.stderr)
        return 1
    print(f"verify: disc matches {cfg['serial']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
