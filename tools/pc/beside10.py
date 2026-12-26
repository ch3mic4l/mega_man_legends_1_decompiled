#!/usr/bin/env python3
"""The real 1.0.1 and 2.0 Linux programs in one home folder: neither changes the other's files (m7-testbuild20a).

  .venv/bin/python tools/pc/beside10.py --old mml-pc-1.0.1-linux-x86_64.tar.gz --new build/dist/mml-pc-<version>-linux-x86_64.tar.gz [--disc CHD]

Unpacks both release archives side by side in a temporary folder with a HOME of its own (the user's settings and saves are never opened) and
starts them headless with the read-only disc: 1.0.1, 2.0, 1.0.1 again, both at once, then the desktop entries of both. After each step the
files the other version owns must be unchanged. One line per check; exit 0 all pass, 1 a failed check. The Windows form is player20.ps1.
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

import version20

ROOT = Path(__file__).resolve().parents[2]
PROGRAM = "Mega Man Legends"
NEW = ("config-2.0.ini", "card1-2.0.mcd", "card1-2.0.mcd.lock", "Mega Man Legends 2.0", "MegaManLegends20")    # what 2.0's own files are called


def matches_version(out, version):
    prefix = re.escape(f"{version20.prefix(version)} {version}")
    return bool(re.fullmatch(prefix + r" \([0-9a-f]{12}(?:\+dirty)?\)\n", out))


def unpack(archive, folder):
    with tarfile.open(archive) as t:
        t.extractall(folder, filter="data")
    found = list(folder.glob(f"*/{PROGRAM}"))
    if len(found) != 1:
        raise SystemExit(f"beside10: {archive}: no program in one folder")
    return found[0]


class Home:
    def __init__(self, root):
        self.root = root
        self.failed = 0
        (root / "home/Desktop").mkdir(parents=True)
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("XDG_")}
        self.env.update(HOME=str(root / "home"), SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")

    def files(self, new):
        """{path: sha256} of 2.0's files (new) or of all the others: 1.0's."""
        out = {}
        for path in sorted((self.root / "home").rglob("*")):
            rel = str(path.relative_to(self.root / "home"))
            if path.is_file() and any(n in rel for n in NEW) == new and not rel.endswith((".cache", "mimeinfo.cache")):
                out[rel] = hashlib.sha256(path.read_bytes()).hexdigest()
        return out

    def start(self, program, *args):
        return subprocess.Popen([str(program), *args], cwd=program.parent, env=self.env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True)

    def run(self, program, *args):
        p = self.start(program, *args)
        out = p.communicate(timeout=300)[0]
        return p.returncode, out

    def check(self, name, ok, out=""):
        print(f"beside10: {name}: {'ok' if ok else 'FAIL'}")
        if not ok:
            self.failed += 1
            print("\n".join("    " + line for line in out.splitlines()[-8:]))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--old", type=Path, required=True)
    ap.add_argument("--new", type=Path, required=True)
    ap.add_argument("--disc", type=Path, default=ROOT / "disks/us/MEGAMAN_LEGENDS.chd")
    a = ap.parse_args(argv)
    disc = a.disc.resolve()
    with tempfile.TemporaryDirectory(prefix="beside10-") as tmp:
        tmp = Path(tmp)
        old, new = unpack(a.old, tmp / "old"), unpack(a.new, tmp / "new")
        h = Home(tmp)
        config = tmp / "home/.config/mml-pc"
        data = tmp / "home/.local/share/mml-pc"
        play = ["--play", "--headless", "--no-audio", "--frames"]
        config.mkdir(parents=True)
        (config / "config.ini").write_text(f"[game]\ndisc={disc}\nscale=3\n[audio]\nvolume=60\n[keyboard]\ncross=K\n")

        rc, out = h.run(new, "--version")
        h.check(f"2.0 says what it is: {out.strip()}", rc == 0 and matches_version(out, version20.load()[0]), out)
        rc, out = h.run(old, *play, "30")
        h.check("1.0.1 starts", rc == 0 and (data / "card1.mcd").is_file(), out)
        mine = h.files(False)
        rc, out = h.run(new, *play, "30")
        h.check("2.0's first start", rc == 0 and "settings copied once from the 1.0 file" in out, out)
        h.check("2.0's settings are a copy of 1.0's", (config / "config-2.0.ini").is_file()
                and (config / "config-2.0.ini").read_bytes() == (config / "config.ini").read_bytes())
        h.check("2.0 has its own memory card", (data / "card1-2.0.mcd").is_file())
        h.check("every 1.0 file is unchanged", h.files(False) == mine, str(h.files(False)))
        with (config / "config-2.0.ini").open("a") as f:
            f.write("[options]\ngame.fast_loading=on\n[mouse]\nsquare=left\n")
        theirs = h.files(True)
        rc, out = h.run(new, *play, "30")
        h.check("2.0's second start copies nothing", rc == 0 and "copied once" not in out and h.files(True) == theirs, out)
        rc, out = h.run(old, *play, "30")
        h.check("1.0.1 starts again without a warning about 2.0's settings", rc == 0 and "invalid section" not in out, out)
        h.check("neither has changed the other's files", h.files(True) == theirs and h.files(False) == mine)
        both = [h.start(p, *play, "600") for p in (old, new)]
        outs = [p.communicate(timeout=600)[0] for p in both]
        h.check("both run at once", all(p.returncode == 0 for p in both), "\n".join(outs))
        h.check("and still change nothing of the other's", h.files(True) == theirs and h.files(False) == mine)

        for program, name in ((old, "1.0.1"), (new, "2.0")):
            before = h.files(program is old)
            rc, out = h.run(program, "--install-desktop")
            h.check(f"{name} adds its desktop entry beside the other's", rc == 0 and h.files(program is old) == before, out)
        entries = sorted(p.name for p in (tmp / "home/Desktop").iterdir())
        h.check(f"two shortcuts: {', '.join(entries)}", entries == ["Mega Man Legends 2.0.desktop", "Mega Man Legends.desktop"])
        before = h.files(False)
        rc, out = h.run(new, "--uninstall-desktop")
        h.check("removing 2.0's entry leaves 1.0's", rc == 0 and h.files(False) == before and not any("Legends20" in f for f in h.files(True)), out)
        # the reverse of the copy: a player gives 1.0.1 a 2.0 file by hand
        (config / "config.ini").write_bytes((config / "config-2.0.ini").read_bytes())
        given = h.files(False)
        rc, out = h.run(old, *play, "30")
        h.check("1.0.1 given a 2.0 settings file: warns, plays, changes nothing", rc == 0 and "invalid section" in out and h.files(False) == given, out)
    print(f"beside10: {'FAIL' if h.failed else 'PASS'} ({h.failed} failed)")
    return int(bool(h.failed))


if __name__ == "__main__":
    sys.exit(main())
