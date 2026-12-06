#!/usr/bin/env python3
"""A stand-in `mjs` client for tests/test_checksummary.py and tests/test_reportlint.py (m7-checksumjob1 r1): no network, no job.
It answers `status ID --json`, `ls -a --json` and `logs ID` from `$FAKE_MJS_DIR/<ID>.json` and `$FAKE_MJS_DIR/<ID>.log`;
`$FAKE_MJS_NO_STATUS=1` makes `status` fail (the caller falls back to `ls`)."""
import json
import os
import sys
from pathlib import Path

d = Path(os.environ["FAKE_MJS_DIR"])
args = sys.argv[1:]
if args[:1] == ["status"] and len(args) > 1:
    p = d / f"{args[1]}.json"
    if os.environ.get("FAKE_MJS_NO_STATUS") or not p.is_file():
        sys.exit(1)
    print(p.read_text())
elif args[:1] == ["ls"]:
    print(json.dumps([json.loads(p.read_text()) for p in sorted(d.glob("*.json"))]))
elif args[:1] == ["logs"] and len(args) > 1:
    p = d / f"{args[1]}.log"
    if not p.is_file():
        sys.exit(1)
    sys.stdout.write(p.read_text())
else:
    sys.exit(2)
