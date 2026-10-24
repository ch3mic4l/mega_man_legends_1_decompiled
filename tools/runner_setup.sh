#!/usr/bin/env bash
# Sets a runner host (config/runners.yaml) up for tools/ci_remote.sh. Idempotent: a second run changes nothing that is already right,
# so a second host is `tools/runner_setup.sh NAME`. Runs here, drives the host over ssh (key login; the account needs passwordless
# sudo for the install steps, nothing else), and changes nothing on this machine.
#
# Usage: tools/runner_setup.sh HOST [--check] [--help]
#   --check   change nothing: print what the host has (versions, the mirror's refs, the disc image's checksum) and exit 1 if a piece is missing
# Exit: 0 set up (or --check: complete), 1 --check found something missing, 2 usage or precondition error, 3 a step on the host failed.
#
# What the host gets (the build's inputs; the same tool versions as the machine the project is developed on, where the host's distro is older):
#   apt        build-essential ninja-build cmake pkg-config mame-tools (chdman) binutils-mipsel-linux-gnu cpp-mipsel-linux-gnu gdb-multiarch
#              libfuse2 (24.04 and newer: libfuse2t64, the 64-bit-time_t rename) rsync git curl texinfo bison flex, the CPython build
#              libraries (pyenv) and the SDL3 build's development packages (X11/Wayland/audio/EGL, `make pc` builds SDL3 from the pinned
#              tarball)
#   cmake      3.28.3 from Kitware's tarball into /opt (sha256 pinned): mkpsxiso needs >= 3.25, Ubuntu 22.04 has 3.22
#   binutils   2.42 built from the GNU tarball (sha256 pinned) for --target=mipsel-linux-gnu into /opt/mml-binutils-2.42, put first on PATH by
#              env.sh: 22.04's 2.38 links the overlays wrongly (R_MIPS_26 "relocation truncated to fit") and the byte-identical rebuild is
#              measured with 2.42
#   gcc 13     only when the distro's gcc is older than 13 (22.04 has 11.4): gcc-13 g++-13 from the ubuntu-toolchain-r/test PPA, first on
#              PATH by env.sh as ~/mml-runner/bin/{gcc,g++,cpp,gcov}. `gcc` there is a one-line wrapper that appends
#              -Wno-error=maybe-uninitialized: the PC build is -Werror and 11.4, 12.3 and 13.4 report false maybe-uninitialized
#              warnings (src/pc/functest/gtefix.h, func_8002CA10.c) that the development machine's 13.3 does not. Every other warning
#              stays an error; the verdict of a host differs from a local one only in that one class. A distro with gcc 13 or newer (24.04's
#              13.3) gets none of this, and a host that carries the PPA or ~/mml-runner/bin files from 22.04 is cleaned of them (--check says
#              what is left)
#   pyenv      ~/.pyenv with CPython 3.14.3 (the project's venv Python; `make setup` builds the venv per worktree)
#   mirror     ~/mml-runner/mirror.git (bare; tools/ci_remote.sh pushes refs/ci/* to it), ~/mml-runner/repo (a clone of it that runs
#              tools/ci_local.sh), ~/mml-runner/ci (worktrees and logs), ~/mml-runner/lock, ~/mml-runner/env.sh
#   disc image ~/mml-runner/data/MEGAMAN_LEGENDS.chd, a read-only copy of this tree's disks/us/ one, copied once and verified by sha256
#              (the host must be `data: full-mirror` in the hosts file). Compilers (bin/), submodules and the extract are NOT mirrored:
#              ci_local.sh builds from a clean checkout and downloads the sha256-pinned tools itself, so a mirror of them would go unused
set -euo pipefail

BINUTILS_VER=2.42
BINUTILS_SHA=f6e4d41fd5fc778b06b7891457b3620da5ecea1006c6a4a41ae998109f85a800
CMAKE_VER=3.28.3
CMAKE_SHA=804d231460ab3c8b556a42d2660af4ac7a0e21c98a7f8ee3318a74b4a9a187a6
PYTHON_VER=3.14.3

usage() { sed -n '2,/^set -euo/p' "$0" | sed '$d' | sed 's/^# \{0,1\}//'; }
die() { echo "runner_setup: $*" >&2; exit 2; }

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$ROOT"
HOST="" CHECK=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --check) CHECK=1; shift ;;
    -h|--help) usage; exit 0 ;;
    -*) usage >&2; die "unknown argument: $1" ;;
    *) [[ -z "$HOST" ]] || die "one host only"; HOST="$1"; shift ;;
  esac
done
[[ -n "$HOST" ]] || { usage >&2; die "a host name is needed"; }

PYTHON="${PYTHON:-$ROOT/.venv/bin/python}"
[[ -x "$PYTHON" ]] || die "no Python at $PYTHON (run make setup, or set PYTHON)"
ROW="$("$PYTHON" tools/runner_hosts.py --host "$HOST")" || exit 2
IFS=$'\t' read -r NAME ADDRESS RUSER JOBS DATA <<<"$ROW"
TARGET="$RUSER@$ADDRESS"
SSH="${CI_REMOTE_SSH:-ssh}"
SSH_OPTS=(-o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=15 -o ServerAliveCountMax=4)
rsh() { $SSH "${SSH_OPTS[@]}" "$TARGET" "$@"; }

CHD="$(realpath -- "$ROOT/disks/us/MEGAMAN_LEGENDS.chd" 2>/dev/null)" || die "no disc image at $ROOT/disks/us/MEGAMAN_LEGENDS.chd"
[[ -f "$CHD" ]] || die "no disc image at $CHD"

rsh true || die "cannot ssh to $TARGET (key login must work)"
echo "runner_setup: $NAME ($TARGET), $(rsh 'lsb_release -ds; nproc' | tr '\n' ' ')threads"
LOCAL_SHA="$(sha256sum -- "$CHD" | cut -d' ' -f1)"

# --- the remote body: one bash script on stdin, args = mode, versions and pins ---------------------------------------
read -r -d '' REMOTE <<'BODY' || true
set -euo pipefail
MODE="$1" BINUTILS_VER="$2" BINUTILS_SHA="$3" CMAKE_VER="$4" CMAKE_SHA="$5" PYTHON_VER="$6" CHD_SHA="$7"
R="$HOME/mml-runner"
PREFIX="/opt/mml-binutils-$BINUTILS_VER"
missing=0
note() { echo "  $*"; }
miss() { echo "  MISSING: $*"; missing=1; }
need_sudo() { sudo -n true 2>/dev/null || { echo "runner_setup: this step needs passwordless sudo on the host: $*" >&2; exit 3; }; }

# 24.04 renamed libfuse2 to libfuse2t64 (the 64-bit time_t transition); arg: the host's VERSION_ID
fuse_pkg() { if [ "$(printf '%s\n24.04\n' "$1" | sort -V | head -1)" = 24.04 ]; then echo libfuse2t64; else echo libfuse2; fi; }
RELEASE="$(. /etc/os-release && echo "$VERSION_ID")"

APT="build-essential ninja-build cmake pkg-config mame-tools binutils-mipsel-linux-gnu cpp-mipsel-linux-gnu gdb-multiarch $(fuse_pkg "$RELEASE") rsync git curl
 ca-certificates xz-utils texinfo bison flex libssl-dev zlib1g-dev libbz2-dev libreadline-dev libsqlite3-dev libffi-dev liblzma-dev libncurses-dev
 tk-dev libgdbm-dev uuid-dev libx11-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libxss-dev libxfixes-dev libxkbcommon-dev
 libwayland-dev wayland-protocols libdrm-dev libgbm-dev libasound2-dev libpulse-dev libudev-dev libdbus-1-dev libegl-dev libgl-dev"

echo "apt packages"
todo=""
for p in $APT; do dpkg -s "$p" >/dev/null 2>&1 || todo="$todo $p"; done
if [ -n "$todo" ]; then
  if [ "$MODE" = check ]; then miss "apt:$todo"; else
    need_sudo "apt-get install$todo"
    sudo apt-get update -qq
    sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq $todo >/dev/null
    note "installed:$todo"
  fi
else note "all $(echo $APT | wc -w) present"; fi

echo "cmake $CMAKE_VER"
if [ "$(/usr/local/bin/cmake --version 2>/dev/null | head -1)" = "cmake version $CMAKE_VER" ]; then note "present (/usr/local/bin/cmake)"
elif [ "$MODE" = check ]; then miss "cmake $CMAKE_VER"
else
  need_sudo "cmake into /opt"
  t="$(mktemp -d)"; f="cmake-$CMAKE_VER-linux-x86_64.tar.gz"
  curl -sSfL -o "$t/$f" "https://github.com/Kitware/CMake/releases/download/v$CMAKE_VER/$f"
  echo "$CMAKE_SHA  $t/$f" | sha256sum -c - >/dev/null
  sudo tar -C /opt -xzf "$t/$f"
  for b in cmake ctest cpack; do sudo ln -sfn "/opt/cmake-$CMAKE_VER-linux-x86_64/bin/$b" "/usr/local/bin/$b"; done
  rm -rf "$t"; note "installed"
fi

echo "binutils $BINUTILS_VER (mipsel-linux-gnu) in $PREFIX"
if "$PREFIX/bin/mipsel-linux-gnu-ld" --version 2>/dev/null | head -1 | grep -q " $BINUTILS_VER\$"; then note "present"
elif [ "$MODE" = check ]; then miss "binutils $BINUTILS_VER"
else
  need_sudo "binutils into /opt"
  t="$(mktemp -d)"; f="binutils-$BINUTILS_VER.tar.xz"
  curl -sSfL -o "$t/$f" "https://ftp.gnu.org/gnu/binutils/$f"
  echo "$BINUTILS_SHA  $t/$f" | sha256sum -c - >/dev/null
  tar -C "$t" -xf "$t/$f"; mkdir "$t/build"
  (cd "$t/build" && "../binutils-$BINUTILS_VER/configure" --target=mipsel-linux-gnu --prefix="$PREFIX" --disable-nls --disable-gdb \
     --disable-gdbserver --disable-sim --disable-werror --disable-gprofng --with-system-zlib >"$t/configure.log" 2>&1 \
   && nice make -j"$(nproc)" >"$t/make.log" 2>&1 && sudo make install >"$t/install.log" 2>&1) || { tail -20 "$t"/*.log >&2; exit 3; }
  rm -rf "$t"; note "installed"
fi

echo "gcc for the PC build"
major="$(gcc -dumpversion | cut -d. -f1)"
# the gcc wrapper's text; written in run mode, compared in check mode
gcc_wrapper() {
  printf '#!/bin/sh\n# written by tools/runner_setup.sh: gcc 13 with the one false-positive class of the older toolchains demoted from -Werror\nexec %s "$@" -Wno-error=maybe-uninitialized\n' "$(command -v gcc-13)"
}
if [ "$major" -ge 13 ]; then
  # the PPA of an older release (22.04 needed it for gcc 13) would offer gcc builds that differ from the distro's
  ppa="$(find "${APT_SOURCES_DIR:-/etc/apt/sources.list.d}" -maxdepth 1 -name '*ubuntu-toolchain-r*' 2>/dev/null | sort)"
  if [ -n "$ppa" ]; then
    if [ "$MODE" = check ]; then miss "the ubuntu-toolchain-r PPA is still set up (gcc $major needs none; setup removes it): $ppa"; else
      need_sudo "removing the ubuntu-toolchain-r PPA"
      sudo rm -f $ppa
      sudo apt-get update -qq
      note "removed the ubuntu-toolchain-r PPA"
    fi
  fi
  if [ "$MODE" = check ]; then
    # shims left from an older gcc would shadow the distro's: only setup removes them
    if [ -d "$R/bin" ] && [ -n "$(find "$R/bin" -mindepth 1 -maxdepth 1 -print -quit)" ]; then miss "stale files in $R/bin (gcc $major needs none; setup removes them)"; fi
  else
    mkdir -p "$R/bin"
    find "$R/bin" -mindepth 1 -maxdepth 1 -delete
  fi
  note "gcc $major, no shim"
else
  if ! command -v gcc-13 >/dev/null || ! command -v g++-13 >/dev/null; then
    if [ "$MODE" = check ]; then miss "gcc-13 g++-13 (the distro's gcc is $major)"; else
      need_sudo "the ubuntu-toolchain-r/test PPA and apt-get install gcc-13 g++-13"
      sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq software-properties-common >/dev/null
      sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test >/dev/null 2>&1
      sudo apt-get update -qq
      sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq gcc-13 g++-13 >/dev/null
    fi
  fi
  if command -v gcc-13 >/dev/null && command -v g++-13 >/dev/null; then
    if [ "$MODE" = check ]; then
      ok=1
      for t in g++ cpp gcov; do [ "$(readlink "$R/bin/$t" 2>/dev/null)" = "$(command -v "$t-13")" ] || ok=0; done
      [ -x "$R/bin/gcc" ] && [ ! -L "$R/bin/gcc" ] && [ "$(cat "$R/bin/gcc")" = "$(gcc_wrapper)" ] || ok=0
      if [ "$ok" = 1 ]; then note "gcc $major is too old: $R/bin/gcc = $(gcc-13 -dumpfullversion) with -Wno-error=maybe-uninitialized"
      else miss "gcc-13 links and the -Wno-error=maybe-uninitialized wrapper in $R/bin"; fi
    else
      mkdir -p "$R/bin"
      for t in g++ cpp gcov; do ln -sfn "$(command -v "$t-13")" "$R/bin/$t"; done
      rm -f "$R/bin/gcc"
      gcc_wrapper >"$R/bin/gcc"
      chmod +x "$R/bin/gcc"
      note "gcc $major is too old: $R/bin/gcc = $(gcc-13 -dumpfullversion) with -Wno-error=maybe-uninitialized"
    fi
  fi
fi

echo "pyenv and CPython $PYTHON_VER"
if [ -x "$HOME/.pyenv/versions/$PYTHON_VER/bin/python3" ]; then note "present"
elif [ "$MODE" = check ]; then miss "CPython $PYTHON_VER"
else
  if [ -d "$HOME/.pyenv/.git" ]; then git -C "$HOME/.pyenv" pull -q --ff-only; else git clone -q https://github.com/pyenv/pyenv.git "$HOME/.pyenv"; fi
  PYENV_ROOT="$HOME/.pyenv" nice "$HOME/.pyenv/bin/pyenv" install -s "$PYTHON_VER" >/dev/null 2>&1 || { echo "pyenv install failed" >&2; exit 3; }
  note "installed (pyenv $(git -C "$HOME/.pyenv" describe --tags))"
fi

echo "mirror, repo, lock, env.sh"
if [ "$MODE" = check ]; then
  [ -d "$R/mirror.git" ] && [ -d "$R/repo/.git" ] || miss "mirror.git / repo"
else
  mkdir -p "$R/ci" "$R/data"
  [ -d "$R/mirror.git" ] || git init -q --bare "$R/mirror.git"
  [ -d "$R/repo/.git" ] || git clone -q "$R/mirror.git" "$R/repo" 2>/dev/null
  git -C "$R/repo" remote get-url origin >/dev/null 2>&1 || git -C "$R/repo" remote add origin "$R/mirror.git"
  touch "$R/lock"
  cat >"$R/env.sh" <<ENV
# written by tools/runner_setup.sh: the pinned tools first on PATH for tools/ci_remote_run.sh (sourced; do not edit)
export PATH="$R/bin:$PREFIX/bin:\$PATH"
ENV
fi
[ -f "$R/env.sh" ] && note "env.sh: $(tail -1 "$R/env.sh")" || true
[ -d "$R/mirror.git" ] && note "mirror refs: $(git -C "$R/mirror.git" for-each-ref | wc -l)" || true

echo "disc image (read-only copy)"
f="$R/data/MEGAMAN_LEGENDS.chd"
if [ -f "$f" ] && [ "$(sha256sum "$f" | cut -d' ' -f1)" = "$CHD_SHA" ]; then
  note "present, sha256 matches"
  if [ "$MODE" != check ]; then chmod a-w "$f"; mkdir -p "$R/repo/disks/us"; ln -sfn "$f" "$R/repo/disks/us/MEGAMAN_LEGENDS.chd"; fi
  [ -L "$R/repo/disks/us/MEGAMAN_LEGENDS.chd" ] || miss "link in the repo"
else miss "disc image with sha256 $CHD_SHA"; fi

echo "versions"
export PATH="$R/bin:$PREFIX/bin:$PATH"
for c in "mipsel-linux-gnu-ld --version" "mipsel-linux-gnu-as --version" "mipsel-linux-gnu-cpp --version" "gcc --version" "cmake --version" "ninja --version" "git --version"; do
  note "$(command -v "${c%% *}"): $($c 2>&1 | head -1)"
done
note "python: $("$HOME/.pyenv/versions/$PYTHON_VER/bin/python3" --version 2>&1)"
note "chdman: $(command -v chdman)"
exit "$missing"
BODY

MODE=run
[[ $CHECK -eq 1 ]] && MODE=check
if [[ "$MODE" == run ]]; then
  [[ "$DATA" == full-mirror ]] || die "$NAME: data is not full-mirror; the disc image may not be copied there"
  # the disc image first (the remote body verifies it): copied once, only when the host's copy differs
  rsh 'mkdir -p ~/mml-runner/data'
  REMOTE_SHA="$(rsh 'f=~/mml-runner/data/MEGAMAN_LEGENDS.chd; [ -f "$f" ] && sha256sum "$f" | cut -d" " -f1 || true')"
  if [[ "$REMOTE_SHA" != "$LOCAL_SHA" ]]; then
    echo "runner_setup: copying the disc image ($(du -m -- "$CHD" | cut -f1) MB)"
    rsh 'f=~/mml-runner/data/MEGAMAN_LEGENDS.chd; [ ! -e "$f" ] || chmod u+w "$f"'
    rsync -t -e "$SSH ${SSH_OPTS[*]}" -- "$CHD" "$TARGET:mml-runner/data/MEGAMAN_LEGENDS.chd" || { echo "runner_setup: rsync failed" >&2; exit 3; }
  fi
fi
set +e
rsh bash -s -- "$MODE" "$BINUTILS_VER" "$BINUTILS_SHA" "$CMAKE_VER" "$CMAKE_SHA" "$PYTHON_VER" "$LOCAL_SHA" <<<"$REMOTE"
rc=$?
set -e
if [[ $rc -eq 0 ]]; then echo "runner_setup: $NAME: ready (tools/ci_remote.sh --host $NAME)"; exit 0; fi
if [[ "$MODE" == check && $rc -eq 1 ]]; then echo "runner_setup: $NAME: incomplete (run tools/runner_setup.sh $NAME)"; exit 1; fi
echo "runner_setup: $NAME: a step failed on the host (exit $rc)" >&2
exit 3
