#!/usr/bin/env python3
"""Install (or remove) the PC port's desktop entry and icons in the user's own data directory, so a Linux
desktop (GNOME's dock, the app grid) shows "Mega Man Legends" with its icon for the launcher window.

    tools/pc/install_desktop.py [--uninstall] [--build-dir build/pc]

Copies what the build wrote under `<build-dir>/desktop/` (pc_desktop_entry: `applications/<id>.desktop`, whose
Exec= is the built pc_game's absolute path, and `icons/hicolor/<N>x<N>/apps/<id>.png`) into `$XDG_DATA_HOME`
(default `~/.local/share`): no sudo, no system directory. Idempotent; prints each path written or removed.
Afterwards it runs `update-desktop-database` and `gtk-update-icon-cache` on those directories when they are
installed, and ignores their absence. Exit 0 done, 1 the build's files are missing (run `make pc`), 2 no data
(neither an absolute XDG_DATA_HOME nor HOME) or a non-Linux host (macOS uses no XDG desktop entry; tools/pc/macos_app.py
builds its .app bundle, issue #14).
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP_IDENTITY = ROOT / "src/pc/sdl/app_identity.h"


def app_id():
    """PC_APP_ID from src/pc/sdl/app_identity.h (the one definition)."""
    for line in APP_IDENTITY.read_text().splitlines():
        if line.startswith("#define PC_APP_ID "):
            return line.split('"')[1]
    raise SystemExit(f"install_desktop: no PC_APP_ID in {APP_IDENTITY}")


def data_home(environ):
    """The XDG data directory: XDG_DATA_HOME when absolute (the spec ignores a relative one), else $HOME/.local/share."""
    xdg = environ.get("XDG_DATA_HOME", "")
    if xdg and os.path.isabs(xdg):
        return Path(xdg)
    home = environ.get("HOME", "")
    if home and os.path.isabs(home):
        return Path(home) / ".local/share"
    return None


def files(build, ident):
    """(source, path under the data directory) for each installed file."""
    entry = f"applications/{ident}.desktop"
    icons = sorted(p.relative_to(build).as_posix() for p in (build / "icons/hicolor").glob(f"*/apps/{ident}.png"))
    return [(build / rel, rel) for rel in [entry, *icons]]


def refresh(data):
    """The desktop caches, when their tools are installed (absent ones are skipped silently)."""
    for tool, args in (("update-desktop-database", [str(data / "applications")]),
                       ("gtk-update-icon-cache", ["-f", "-t", "-q", str(data / "icons/hicolor")])):
        if shutil.which(tool) and Path(args[-1]).is_dir():
            subprocess.run([tool, *args], check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main(argv=None, environ=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--uninstall", action="store_true", help="remove the installed files instead")
    parser.add_argument("--build-dir", default="build/pc", help="the PC build directory (default build/pc)")
    args = parser.parse_args(argv)
    environ = os.environ if environ is None else environ
    if sys.platform == "darwin":
        print("install_desktop: Linux-only (macOS has no XDG desktop entry)", file=sys.stderr)
        return 2
    data = data_home(environ)
    if data is None:
        print("install_desktop: neither an absolute XDG_DATA_HOME nor HOME is set", file=sys.stderr)
        return 2
    ident = app_id()
    build = (ROOT / args.build_dir / "desktop").resolve()
    targets = files(build, ident)
    if args.uninstall:
        removed = [data / f"applications/{ident}.desktop",
                   *sorted((data / "icons/hicolor").glob(f"*/apps/{ident}.png"))]
        for path in removed:
            if path.is_file() or path.is_symlink():
                path.unlink()
                print(f"removed {path}")
        refresh(data)
        return 0
    missing = [str(src) for src, _ in targets if not src.is_file()]
    if missing or len(targets) < 2:
        print(f"install_desktop: {', '.join(missing) or build / 'icons'} missing: run `make pc` first", file=sys.stderr)
        return 1
    for src, rel in targets:
        dest = data / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        tmp = dest.with_name(dest.name + ".tmp")
        shutil.copyfile(src, tmp)
        os.chmod(tmp, 0o644)
        os.replace(tmp, dest)
        print(f"wrote {dest}")
    refresh(data)
    return 0


if __name__ == "__main__":
    sys.exit(main())
