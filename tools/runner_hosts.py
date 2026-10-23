#!/usr/bin/env python3
"""Reads config/runners.yaml for tools/ci_remote.sh and tools/runner_setup.sh.

    runner_hosts.py [--file FILE] [--host NAME]   one line: NAME ADDRESS USER JOBS DATA   (tab separated)
    runner_hosts.py [--file FILE] --list          one such line per host, the default host first

Exit: 0 ok, 2 an unknown host, a malformed file or a host the data rule refuses (messages on stderr).
"""
import argparse
import re
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FILE = ROOT / "config" / "runners.yaml"
NAME_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]*\Z")
ADDRESS_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9.-]*\Z")
USER_RE = re.compile(r"[a-z_][a-z0-9_-]*\Z")
DATA_KINDS = ("full-mirror",)


class HostsError(Exception):
    pass


def load(path):
    """The validated hosts of the file as a list of dicts, the default host first."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise HostsError(f"{path}: {e}")
    hosts = doc.get("hosts") if isinstance(doc, dict) else None
    if not isinstance(hosts, dict) or not hosts:
        raise HostsError(f"{path}: no `hosts:` mapping")
    out = []
    for name, h in hosts.items():
        where = f"{path}: host {name!r}"
        if not isinstance(name, str) or not NAME_RE.match(name):
            raise HostsError(f"{where}: the name must match {NAME_RE.pattern}")
        if not isinstance(h, dict):
            raise HostsError(f"{where}: not a mapping")
        for key, rx in (("address", ADDRESS_RE), ("user", USER_RE)):
            v = h.get(key)
            if not isinstance(v, str) or not rx.match(v):
                raise HostsError(f"{where}: `{key}` must be a string matching {rx.pattern}")
        jobs = h.get("jobs")
        if not isinstance(jobs, int) or isinstance(jobs, bool) or not 1 <= jobs <= 256:
            raise HostsError(f"{where}: `jobs` must be an integer 1..256")
        if h.get("data") not in DATA_KINDS:
            raise HostsError(f"{where}: `data` must be one of {', '.join(DATA_KINDS)} (the checks need the disc image on the host)")
        unknown = set(h) - {"address", "user", "jobs", "data", "default"}
        if unknown:
            raise HostsError(f"{where}: unknown key(s) {', '.join(sorted(unknown))}")
        out.append({"name": name, "address": h["address"], "user": h["user"], "jobs": jobs, "data": h["data"],
                    "default": h.get("default") is True})
    if sum(h["default"] for h in out) != 1:
        raise HostsError(f"{path}: exactly one host must have `default: true`")
    out.sort(key=lambda h: not h["default"])
    return out


def line(h):
    return "\t".join(str(h[k]) for k in ("name", "address", "user", "jobs", "data"))


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--file", default=str(DEFAULT_FILE))
    ap.add_argument("--host")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args(argv)
    try:
        hosts = load(args.file)
        if args.list:
            print("\n".join(line(h) for h in hosts))
            return 0
        if args.host is None:
            print(line(hosts[0]))
            return 0
        for h in hosts:
            if h["name"] == args.host:
                print(line(h))
                return 0
        raise HostsError(f"unknown host {args.host!r} (known: {', '.join(h['name'] for h in hosts)})")
    except HostsError as e:
        print(f"runner_hosts: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
