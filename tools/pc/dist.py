#!/usr/bin/env python3
"""Build the release archive of the PC port (`make dist-linux`; m7-relpack1; docs/release-audit-1.0.md, "Release procedure").

    .venv/bin/python tools/pc/dist.py [--version V] [--out DIR]     # after `make pc`
    .venv/bin/python tools/pc/dist.py --check ARCHIVE                # only the allow-list check of an archive
    .venv/bin/python tools/pc/dist.py --check-exe EXE                # only the build-path check of one executable (ELF or PE)

Writes `build/dist/mml-pc-<version>-linux-x86_64.tar.gz` (and `<archive>.sha256`) holding one folder
`mml-pc-<version>-linux-x86_64/` with exactly: `pc_game`, `THIRD_PARTY_NOTICES.txt`, `LICENSE` (the project's MIT licence)
and `README-FIRST.txt`. Nothing else: no disc data, no `asm/`, `extract/` or build intermediates.

The shipped `pc_game` is the release program `build/pc/release/pc_game` (tools/pc/configure_pc.py `PCGAME_RELEASE`: compiled
with `-DPC_RELEASE` and no `PC_REPO_ROOT`, linked without debug sections; user ruling RP-Q2 (b), 2026-12-01), not the developer
build `build/pc/pc_game`, which bakes in the checkout path.

Steps: (1) `build/pc/release/pc_game` must be up to date (`ninja -n` has no work for it; `make dist-linux` runs `make pc` first);
(2) the link is replayed with `-Wl,-Map` into `build/dist/work/` and the result must be byte-identical to `build/pc/release/pc_game`,
so the map describes the shipped binary; (3) `tools/pc/notices.py` writes the notice file from that map; (4) the README is
written from the template below, with the version, the source revision and the binary's minimum glibc (its highest
`GLIBC_x.y` symbol version); (5) the archive is written deterministically (sorted, owner 0, the commit's time, gzip time 0);
(6) the archive is checked: every member is on the allow-list, a regular file (the folder a directory), `pc_game` an x86-64
ELF executable, the text files UTF-8 with no PS-X EXE or ISO 9660 header, no member over 64 MiB, every allow-listed file
present, and no member holds a build path (the checkout's root and the builder's home directory, as given and resolved, read at
run time: `build_paths`). The member list (mode, size, sha256) and the archive's sha256 are printed.

Version: `--version`, else the tag `v<version>-linux` on HEAD, else `dev-<12-hex commit>`; `-dirty` is added when the
tracked tree has changes. Warnings (printed, not fatal): an untagged or dirty tree. A build path in any member is a refusal.
Exit 0 written and checked, 1 refused, 2 usage.
"""
import argparse
import gzip
import hashlib
import io
import os
import re
import shlex
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import notices  # noqa: E402

PLATFORM = "linux"
ARCH = "x86_64"
GAME_TARGET = "build/pc/release/pc_game"
GAME = ROOT / GAME_TARGET
NINJA = ROOT / "build/pc/build.ninja"
ALLOWED = ("pc_game", "THIRD_PARTY_NOTICES.txt", "LICENSE", "README-FIRST.txt")
EXECUTABLE = {"pc_game"}
MAX_MEMBER = 64 << 20

README = """Mega Man Legends PC {version} (Linux x86-64)
=================================================

A native PC port of the US PlayStation release of Mega Man Legends (NTSC-U,
SLUS-00603), rebuilt from the project's decompiled C. Source revision:
{revision}.

This download contains no game data. You need your own copy of the game: a
disc image of the US release as a CHD file or a raw BIN/CUE pair. The game
reads the image read-only.

Files
-----
  pc_game                  the game and its launcher
  LICENSE                  the project's own licence (MIT)
  THIRD_PARTY_NOTICES.txt  the licences of the libraries linked into pc_game
  README-FIRST.txt         this file

Needs
-----
  - Linux on x86-64 with glibc {glibc} or newer{glibc_example} (ldd --version
    prints yours)
  - a desktop session (X11 or Wayland), sound through PulseAudio/PipeWire or ALSA
  - your own US disc image (CHD or BIN/CUE)

First run
---------
  1. Unpack the archive anywhere and run ./pc_game (no arguments).
  2. The launcher opens. Under Disc, choose your CHD or CUE file. Start becomes
     available when the image is recognised as the US release.
  3. Set display, audio and controls if you like, then select Start. Your
     settings are saved and the game opens.
  4. At the title press Return (Start); the arrow keys move, Z is Cross.
     Escape or closing the window quits, F11 toggles fullscreen.

Settings are saved in $XDG_CONFIG_HOME/mml-pc/config.ini (else
~/.config/mml-pc/config.ini), memory cards in $XDG_DATA_HOME/mml-pc/
(else ~/.local/share/mml-pc/).

To run one session with a given image:
  ./pc_game --play --chd /path/to/your.chd      (or --cue /path/to/your.cue)

A check without a window (it opens the image and runs two frames, then exits):
  ./pc_game --play --headless --frames 2 --card1-scratch --chd /path/to/your.chd

If a window fails to open on X11 with a GLX error, try:
  SDL_VIDEO_DRIVER=x11 SDL_VIDEO_FORCE_EGL=1 SDL_RENDER_DRIVER=software ./pc_game

The project's player guide (docs/playing.md in the source) has the full
controls, options and troubleshooting.

Mega Man Legends is by Capcom. This is an unofficial fan project, not
affiliated with or endorsed by Capcom.
"""


# the README's example of a system with the binary's minimum glibc (user ruling RP-Q1 (a), 2026-12-01: the 1.0 binary is built on
# Ubuntu 26.04 and needs glibc 2.43); a minimum not listed gets no example
GLIBC_EXAMPLES = {"2.43": "Ubuntu 26.04"}


class Refusal(Exception):
    pass


def glibc_example(glibc):
    distro = GLIBC_EXAMPLES.get(glibc)
    return f", e.g. {distro} or newer" if distro else ""


def build_paths():
    """The build paths no shipped file may hold: this checkout's root and the builder's home directory ($HOME, else ~), each as
    given and resolved, read now (never hard-coded); `/` and empty values are left out."""
    found = []
    for p in (str(ROOT), os.environ.get("HOME", ""), os.path.expanduser("~")):
        for q in (p, os.path.realpath(p) if p else ""):
            q = q.rstrip("/")
            if q and q not in found:
                found.append(q)
    return found


def embedded_paths(data, paths):
    """The entries of `paths` that occur in `data` (bytes)."""
    return [p for p in paths if p.encode() in data]


def exe_kind(data):
    """'ELF' (x86-64), 'PE' (an MZ image whose e_lfanew points at `PE\\0\\0` with machine x86-64) or None."""
    if data[:4] == b"\x7fELF" and len(data) > 19 and data[4] == 2 and data[18:20] == b"\x3e\x00":
        return "ELF"
    if data[:2] == b"MZ" and len(data) >= 0x40:
        pe = int.from_bytes(data[0x3C:0x40], "little")
        if data[pe:pe + 4] == b"PE\0\0" and data[pe + 4:pe + 6] == b"\x64\x86":
            return "PE"
    return None


def check_exe(path, forbidden=None):
    """`--check-exe` (m7-relpath1fix1; RP-Q2 (b) covers both release binaries): a release executable (build/pc/release/pc_game or the
    Windows build/win/release/pc_game.exe that m7-winpack2's zip ships) is an x86-64 ELF or PE image holding none of `forbidden` (default
    `build_paths()`), searched as UTF-8 and as UTF-16LE (Windows wide strings). Returns (kind, the paths searched); raises Refusal."""
    forbidden = build_paths() if forbidden is None else forbidden
    data = Path(path).read_bytes()
    kind = exe_kind(data)
    if kind is None:
        raise Refusal(f"{path}: not an x86-64 ELF or PE executable")
    found = embedded_paths(data, forbidden) + [p for p in forbidden if p.encode("utf-16-le") in data]
    if found:
        raise Refusal(f"{path} holds the build path {found[0]}: a release build bakes in no checkout or home path")
    return kind, forbidden


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, **kw)


def git(*args):
    r = run(["git", *args])
    return r.stdout.strip() if r.returncode == 0 else ""


def version_info(explicit):
    sha = git("rev-parse", "HEAD")
    dirty = bool(git("status", "--porcelain", "--untracked-files=no"))
    tag = git("describe", "--tags", "--exact-match", "--match", f"v*-{PLATFORM}", "HEAD")
    warnings = []
    if explicit:
        version = explicit
    elif tag:
        version = re.sub(rf"^v|-{PLATFORM}$", "", tag)
    else:
        version = f"dev-{sha[:12]}"
        warnings.append(f"HEAD has no v*-{PLATFORM} tag: version {version}")
    if dirty:
        version += "-dirty"
        warnings.append("the tracked tree has uncommitted changes")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]*", version):
        raise Refusal(f"version {version!r}: letters, digits and . _ + - only")
    revision = sha + (" (with uncommitted changes)" if dirty else "")
    return version, revision, warnings


def up_to_date():
    if not GAME.is_file() or not NINJA.is_file():
        raise Refusal(f"{GAME_TARGET} is missing: run `make pc` first (make dist-linux does)")
    r = run(["ninja", "-f", str(NINJA.relative_to(ROOT)), "-n", GAME_TARGET])
    if r.returncode != 0 or "no work to do" not in r.stdout:
        raise Refusal(f"{GAME_TARGET} is not up to date: run `make pc` first (make dist-linux does)")


def relink_with_map(work):
    """Replay the release pc_game's link command with -Map into `work`; the output must equal GAME byte for byte."""
    r = run(["ninja", "-f", str(NINJA.relative_to(ROOT)), "-t", "commands", GAME_TARGET])
    if r.returncode != 0 or not r.stdout.strip():
        raise Refusal("cannot read pc_game's link command from build/pc/build.ninja")
    cmd = r.stdout.strip().splitlines()[-1]
    if f" -o {GAME_TARGET} " not in cmd:
        raise Refusal(f"pc_game's link command has no `-o {GAME_TARGET}`")
    out, mapf = work / "pc_game.relink", work / "pc_game.map"
    cmd = cmd.replace(f" -o {GAME_TARGET} ", f" -o {shlex.quote(str(out))} -Wl,-Map={shlex.quote(str(mapf))} ", 1)
    r = subprocess.run(["sh", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        raise Refusal("the relink with -Map failed:\n" + r.stderr[-2000:])
    if out.read_bytes() != GAME.read_bytes():
        raise Refusal(f"the relink with -Map differs from {GAME_TARGET}: the map would not describe the shipped binary")
    out.unlink()
    return mapf


def min_glibc(path):
    r = run(["objdump", "-T", str(path)])
    vers = {tuple(int(x) for x in v.split(".")) for v in re.findall(r"GLIBC_(\d+(?:\.\d+)+)", r.stdout)}
    if r.returncode != 0 or not vers:
        raise Refusal("cannot read pc_game's glibc symbol versions (objdump -T)")
    return ".".join(map(str, max(vers)))


def build_archive(path, top, files, mtime):
    """A deterministic .tar.gz: one top folder, members sorted, owner 0, mode 0755/0644, the given mtime."""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w", format=tarfile.PAX_FORMAT) as tar:
        d = tarfile.TarInfo(top)
        d.type, d.mode, d.mtime = tarfile.DIRTYPE, 0o755, mtime
        tar.addfile(d)
        for name in sorted(files):
            data = files[name]
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mode, ti.mtime = len(data), 0o755 if name in EXECUTABLE else 0o644, mtime
            tar.addfile(ti, io.BytesIO(data))
    with open(path, "wb") as f, gzip.GzipFile(filename="", fileobj=f, mode="wb", mtime=0, compresslevel=9) as gz:
        gz.write(buf.getvalue())


def check_archive(path, forbidden=None):
    """The allow-list check, and no member holding one of `forbidden` (default `build_paths()`). Returns
    [(mode, size, sha256, name)]; raises Refusal on the first problem."""
    forbidden = build_paths() if forbidden is None else forbidden
    m = re.fullmatch(rf"mml-pc-(.+)-{PLATFORM}-{ARCH}\.tar\.gz", path.name)
    if not m:
        raise Refusal(f"{path.name}: not a mml-pc-<version>-{PLATFORM}-{ARCH}.tar.gz name")
    top = path.name[:-len(".tar.gz")]
    rows, seen = [], set()
    with tarfile.open(path, "r:gz") as tar:
        for ti in tar.getmembers():
            if ti.name == top:
                if not ti.isdir():
                    raise Refusal(f"{ti.name}: the top entry is not a folder")
                continue
            if not ti.name.startswith(top + "/") or ti.name[len(top) + 1:] not in ALLOWED:
                raise Refusal(f"{ti.name}: not on the allow-list ({top}/ + {', '.join(ALLOWED)})")
            name = ti.name[len(top) + 1:]
            if not ti.isreg():
                raise Refusal(f"{ti.name}: not a regular file")
            if name in seen:
                raise Refusal(f"{ti.name}: twice in the archive")
            if ti.size > MAX_MEMBER:
                raise Refusal(f"{ti.name}: {ti.size} bytes, over the {MAX_MEMBER >> 20} MiB member cap")
            seen.add(name)
            data = tar.extractfile(ti).read()
            if name in EXECUTABLE:
                if data[:4] != b"\x7fELF" or data[4] != 2 or data[18:20] != b"\x3e\x00":
                    raise Refusal(f"{ti.name}: not an x86-64 ELF executable")
                if not ti.mode & 0o100:
                    raise Refusal(f"{ti.name}: not executable")
            else:
                try:
                    data.decode("utf-8")
                except UnicodeDecodeError:
                    raise Refusal(f"{ti.name}: not UTF-8 text")
            if data[:8] == b"PS-X EXE" or data[0x8001:0x8006] == b"CD001" or data[0x9311:0x9316] == b"CD001":
                raise Refusal(f"{ti.name}: a PlayStation executable or disc image header")
            found = embedded_paths(data, forbidden)
            if found:
                raise Refusal(f"{ti.name}: holds the build path {found[0]} (the checkout's root or the builder's home directory)")
            rows.append((oct(ti.mode), ti.size, hashlib.sha256(data).hexdigest(), ti.name))
    missing = [n for n in ALLOWED if n not in seen]
    if missing:
        raise Refusal(f"missing from the archive: {', '.join(missing)}")
    return rows


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def print_check(path):
    rows = check_archive(path)
    for mode, size, sha, name in rows:
        print(f"dist: {mode:>6} {size:>10} {sha}  {name}")
    digest = sha256_file(path)
    print(f"dist: OK {path.name} {path.stat().st_size} bytes sha256 {digest} ({len(rows)} files, all on the allow-list)")
    return digest


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", help="the version in the archive name (default: the v*-linux tag on HEAD, else dev-<sha>)")
    ap.add_argument("--out", type=Path, default=ROOT / "build/dist", help="output folder (default build/dist)")
    ap.add_argument("--check", type=Path, metavar="ARCHIVE", help="only check an existing archive")
    ap.add_argument("--check-exe", type=Path, metavar="EXE", help="only the build-path check of one executable (ELF or PE, e.g. "
                    "build/win/release/pc_game.exe)")
    a = ap.parse_args(argv)
    try:
        if a.check_exe:
            kind, paths = check_exe(a.check_exe)
            print(f"dist: path check: {a.check_exe} ({kind}) holds none of {len(paths)} build path(s) (checkout root, home; UTF-8 and UTF-16LE)")
            return 0
        if a.check:
            print_check(a.check)
            return 0
        up_to_date()
        version, revision, warnings = version_info(a.version)
        work = a.out / "work"
        work.mkdir(parents=True, exist_ok=True)
        mapf = relink_with_map(work)
        notice = work / "THIRD_PARTY_NOTICES.txt"
        if notices.main(["--map", str(mapf), "--out", str(notice)]) != 0:
            raise Refusal("tools/pc/notices.py refused (above)")
        glibc = min_glibc(GAME)
        game = GAME.read_bytes()
        found = embedded_paths(game, build_paths())
        if found:
            raise Refusal(f"{GAME_TARGET} holds the build path {found[0]}: a release build bakes in no checkout or home path")
        print(f"dist: path check: {GAME_TARGET} holds none of {len(build_paths())} build path(s) (checkout root, home)")
        files = {
            "pc_game": game,
            "THIRD_PARTY_NOTICES.txt": notice.read_bytes(),
            "LICENSE": (ROOT / "LICENSE").read_bytes(),
            "README-FIRST.txt": README.format(version=version, revision=revision, glibc=glibc, glibc_example=glibc_example(glibc)).encode(),
        }
        top = f"mml-pc-{version}-{PLATFORM}-{ARCH}"
        archive = a.out / f"{top}.tar.gz"
        mtime = int(git("log", "-1", "--format=%ct") or 0)
        build_archive(archive, top, files, mtime)
        print(f"dist: wrote {archive.relative_to(ROOT) if archive.resolve().is_relative_to(ROOT) else archive} "
              f"(version {version}, revision {revision}, needs glibc {glibc}+)")
        digest = print_check(archive)
        Path(f"{archive}.sha256").write_text(f"{digest}  {archive.name}\n")
        for w in warnings:
            print(f"dist: warning: {w}")
        return 0
    except Refusal as e:
        print(f"dist: REFUSED: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
