#!/usr/bin/env bash
# Builds PCSX-Redux (with OpenBIOS) and its SDL3 + mipsel-none-elf cross-toolchain dependencies
# from source into bin/, entirely under this repo (never system-wide, never sudo). Pins live in
# tools/redux.lock. See docs/emulator.md for what this produces and how to run it.
#
# Idempotent: every build stage is opaque (see "Stamps, BUILD_ID and clean rebuilds" below) and
# records a stamp (bin/.stamps/<name>.stamp) holding the exact BUILD_ID it was built from, written
# only after its real output validates. A stage is skipped only when its stamp matches the
# current BUILD_ID *and* its real output still validates. Re-running this against an
# already-stamped bin/ is fast. From scratch it takes 30-60 min.
#
# JOBS=N overrides the default build parallelism (6). Every heavy build step runs under a
# transient systemd --user cgroup scope capping memory (MEM_MAX/MEM_HIGH; see run_capped() below)
# -- a -j24 build once OOM-froze the host with no cap in place at all.
#
# Stamps, BUILD_ID and clean rebuilds
# ------------------------------------
# BUILD_ID is a single sha256 covering tools/redux.lock plus a fingerprint of the actual
# configure/cmake/make flags used below (see build_id(), and BUILD_FLAGS_FINGERPRINT next to the
# flags themselves -- keep that fingerptint in sync by hand if you ever change a flag). Every
# build-output stage (SDL3, PCSX-Redux native build, the toolchain, OpenBIOS) is opaque: a built
# artifact carries no proof of which commit/tarball/flags produced it, so "the file exists and
# looks the right version" is never enough on its own. A stage is current only if its stamp holds
# exactly BUILD_ID *and* its installed outputs still validate; if either is off, the stage's stamp
# is cleared and it does a *clean* rebuild (a fresh build dir for SDL3/the toolchain, `make clean`
# for the PCSX-Redux native build, `make deepclean` for OpenBIOS -- deepclean also cleans its
# nested shell/ build, see clean_openbios()) rather than an incremental one, because ordinary
# incremental `make`/`cmake --build` can silently keep old objects around across a pin/flag change
# and call that "rebuilt." Since every stage shares the one BUILD_ID, a pin change anywhere
# invalidates (and clean-rebuilds) everything that depends on it in the same run -- acceptable
# because pins change rarely.
#
# The PCSX-Redux *source checkout* is the one exception, kept self-verifying rather than opaque:
# its own git HEAD (plus a fully-clean recursive submodule status) directly proves which commit is
# checked out, so there's real provenance to check without a stamp.
#
# `--adopt` is the only way to stamp an already-built opaque stage (e.g. a hand-built bin/) with
# the current BUILD_ID without rebuilding: it re-validates each opaque stage's real outputs and,
# if they pass, writes the stamp, logging exactly what it trusted and on what (existence/version
# only) basis. It is never invoked automatically.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/bin"
JOBS="${JOBS:-6}"
NICE_LEVEL=19
MEM_MAX="${MEM_MAX:-16G}"
MEM_HIGH="${MEM_HIGH:-14G}"
REDUX_NO_CGROUP="${REDUX_NO_CGROUP:-0}"

# shellcheck source=tools/redux.lock
source "$ROOT/tools/redux.lock"

log() { echo "[$(date -Iseconds)] $*" >&2; }
die() { log "FAILED: $*"; exit 1; }

# ---------------------------------------------------------------------------
# BUILD_ID: sha256 of the pins plus a fingerprint of the build-relevant flags below. Deliberately
# excludes absolute paths ($ROOT/$BIN) and comments/log text, so moving the checkout or editing
# prose doesn't spuriously invalidate every stamp; deliberately includes every configure/cmake
# flag array actually passed to a build command, so changing one for real always does.
# ---------------------------------------------------------------------------
SDL3_CMAKE_FLAGS=(-DCMAKE_BUILD_TYPE=Release -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_X11_XTEST=OFF)
BINUTILS_CONFIGURE_FLAGS=(--target=mipsel-none-elf --disable-multilib --disable-nls --disable-werror)
GCC_CONFIGURE_FLAGS=(
  --target=mipsel-none-elf --without-isl --disable-nls --disable-threads --disable-shared
  --disable-libssp --disable-libstdcxx-pch --disable-libgomp --disable-werror --without-headers
  --disable-hosted-libstdcxx --enable-languages=c,c++
)
# Keep this in sync by hand with anything above (and with the LDFLAGS/PKG_CONFIG_PATH pattern used
# for the PCSX-Redux build and the PATH used for OpenBIOS) whenever you actually change a flag.
BUILD_FLAGS_FINGERPRINT="sdl3_cmake=${SDL3_CMAKE_FLAGS[*]}
binutils_configure=${BINUTILS_CONFIGURE_FLAGS[*]}
gcc_configure=${GCC_CONFIGURE_FLAGS[*]}
pcsx_redux_ldflags_pattern=-Wl,-rpath,<BIN>/.local/lib
pcsx_redux_pkgconfigpath_pattern=<BIN>/.local/lib/pkgconfig
openbios_path_pattern=<BIN>/mipsel-none-elf/bin:PATH"

BUILD_ID="$( { cat "$ROOT/tools/redux.lock"; printf '%s\n' "$BUILD_FLAGS_FINGERPRINT"; } \
  | sha256sum | awk '{print $1}' )"

# ---------------------------------------------------------------------------
# Stamps: bin/.stamps/<name>.stamp holds "BUILD_ID=<hash>" for the BUILD_ID a stage's output was
# last successfully built (or deliberately --adopt'ed) from.
# ---------------------------------------------------------------------------
stamp_path() { echo "$BIN/.stamps/$1.stamp"; }

stamp_matches_build_id() {
  local f; f="$(stamp_path "$1")"
  [[ -f "$f" ]] && [[ "$(cat "$f")" == "BUILD_ID=$BUILD_ID" ]]
}

write_stamp() {
  mkdir -p "$BIN/.stamps"
  echo "BUILD_ID=$BUILD_ID" > "$(stamp_path "$1")"
}

clear_stamp() { rm -f "$(stamp_path "$1")"; }

# ensure_stage_opaque <name> <clean_fn> <build_fn> <validate_fn>
# Never auto-adopts: a missing/stale stamp, or an output that no longer validates, always means a
# clean rebuild (clean_fn, then build_fn). See `--adopt` for blessing an existing build by hand.
ensure_stage_opaque() {
  local name="$1" clean_fn="$2" build_fn="$3" validate_fn="$4"
  if stamp_matches_build_id "$name" && "$validate_fn"; then
    log "$name current (BUILD_ID $BUILD_ID verified); skipping"
    return
  fi
  clear_stamp "$name"
  log "$name stamp missing/stale or output invalid -- doing a clean rebuild"
  "$clean_fn"
  "$build_fn"
  "$validate_fn" || die "$name build finished but validation still fails"
  write_stamp "$name"
}

adopt_opaque_stage() {
  local name="$1" validate_fn="$2"
  if "$validate_fn"; then
    log "ADOPTING $name (--adopt: validated existence/version only for BUILD_ID $BUILD_ID -- this" \
        "does NOT re-verify it was actually built from these exact sources/flags, only that a" \
        "complete, correctly-versioned artifact is present; run without --adopt to force a real" \
        "clean rebuild instead if you don't trust that)"
    write_stamp "$name"
  else
    die "--adopt: $name failed validation; nothing to adopt (it needs a real build, not --adopt)"
  fi
}

# ---------------------------------------------------------------------------
# Memory safety: a transient systemd --user cgroup scope, not a bash watchdog. The kernel enforces
# MemoryMax directly on the build's whole process tree (systemd-run --scope puts everything it
# launches into one cgroup), so there is no lock/handshake/signal-race machinery to get wrong --
# that approach kept producing new races across two fix rounds (see docs/team.md history / the r1
# and r2 reports if you want the specifics) and was replaced rather than patched again.
#
# cgroup_ok() is only a coarse, fast "can this host create scopes at all" gate (systemd-run
# present, and a tiny MemoryMax scope accepted). It is NOT proof of enforcement: systemd can accept
# resource-control properties on a unit while the memory controller is unavailable/not delegated,
# since controller-write failures aren't necessarily fatal to starting the unit (see systemd's own
# cgroup_context_apply()/memory-controller-mask handling, src/core/cgroup.c). So the real gate is
# inside run_capped(): every capped command first, inside its own scope and before it execs,
# reads that scope's actual /sys/fs/cgroup/.../memory.{max,high,swap.max} via /proc/self/cgroup and
# refuses to run unless they hold exactly the intended values -- catching the case where the scope
# was created but the limits it was asked for were never really applied. REDUX_NO_CGROUP=1 is the
# only way around either gate (loud warning, no protection).
# ---------------------------------------------------------------------------
CGROUP_STATUS=""

cgroup_ok() {
  if [[ -z "$CGROUP_STATUS" ]]; then
    if command -v systemd-run >/dev/null 2>&1 \
       && systemd-run --user --scope --quiet -p MemoryMax=64M -p MemorySwapMax=0 true >/dev/null 2>&1; then
      CGROUP_STATUS=yes
    else
      CGROUP_STATUS=no
    fi
  fi
  [[ "$CGROUP_STATUS" == yes ]]
}

# mem_to_bytes SIZE -> bytes, using systemd's own convention for MemoryMax=/MemoryHigh= suffixes
# (K/M/G/T/P/E, base 1024 -- see systemd.resource-control(5)), so the byte value we compare against
# memory.max/memory.high is computed the same way systemd computed what it wrote there. Confirmed
# byte-exact against a real scope on this host (no page-boundary rounding observed for the 16G/14G
# defaults): `-p MemoryMax=16G` -> memory.max reads exactly 17179869184.
mem_to_bytes() {
  local v="$1" num unit
  if [[ "$v" =~ ^([0-9]+)([KkMmGgTtPpEe]?)$ ]]; then
    num="${BASH_REMATCH[1]}"
    unit="${BASH_REMATCH[2]^^}"
    case "$unit" in
      K) echo $(( num << 10 )) ;;
      M) echo $(( num << 20 )) ;;
      G) echo $(( num << 30 )) ;;
      T) echo $(( num << 40 )) ;;
      P) echo $(( num << 50 )) ;;
      E) echo $(( num << 60 )) ;;
      "") echo "$num" ;;
    esac
  else
    echo "$v" # e.g. "infinity" -- not used for MEM_MAX/MEM_HIGH here, but don't mangle it
  fi
}

run_capped() {
  local ec=0
  if [[ "$REDUX_NO_CGROUP" == "1" ]]; then
    log "WARNING: REDUX_NO_CGROUP=1 -- running '$*' with NO memory cap (cgroup safety disabled by" \
        "env override); a large build can still OOM-freeze this host"
    nice -n "$NICE_LEVEL" "$@" || ec=$?
  elif cgroup_ok; then
    local want_max want_high verify_script
    want_max="$(mem_to_bytes "$MEM_MAX")"
    want_high="$(mem_to_bytes "$MEM_HIGH")"
    # Runs *inside* the scope systemd-run just created, before the real payload execs. Values from
    # the outer script (want_max/want_high/NICE_LEVEL) are interpolated now, at heredoc-expansion
    # time; everything else ($cg_line, $actual_*, $@) is backslash-escaped so it's evaluated by the
    # child bash instead, once it's actually running inside the scope.
    verify_script="$(cat <<EOF
cg_line="\$(cat /proc/self/cgroup 2>/dev/null)"
cg_path="\${cg_line#0::}"
cg_dir="/sys/fs/cgroup\${cg_path}"
actual_max="\$(cat "\$cg_dir/memory.max" 2>/dev/null)"
actual_high="\$(cat "\$cg_dir/memory.high" 2>/dev/null)"
actual_swap="\$(cat "\$cg_dir/memory.swap.max" 2>/dev/null)"
if [[ "\$cg_line" != 0::* || "\$actual_max" != "$want_max" || "\$actual_high" != "$want_high" || "\$actual_swap" != "0" ]]; then
  echo "cgroup memory limits not enforced inside this build scope: expected memory.max=$want_max memory.high=$want_high memory.swap.max=0, got memory.max=\${actual_max:-<unreadable>} memory.high=\${actual_high:-<unreadable>} memory.swap.max=\${actual_swap:-<unreadable>} (cgroup=\${cg_line:-<none>})" >&2
  exit 78
fi
exec nice -n $NICE_LEVEL "\$@"
EOF
)"
    systemd-run --user --scope --quiet \
      -p MemoryHigh="$MEM_HIGH" -p MemoryMax="$MEM_MAX" -p MemorySwapMax=0 \
      bash -c "$verify_script" bash "$@" || ec=$?
  else
    die "systemd-run --user cgroup memory enforcement is unavailable on this host (probed:" \
        "systemd-run --user --scope -p MemoryMax=64M). Refusing to build without a memory cap --" \
        "a -j24 build once OOM-froze this host. Set REDUX_NO_CGROUP=1 to override anyway (no" \
        "protection; a loud warning is logged every time)."
  fi
  if [[ "$ec" != 0 ]]; then
    if [[ "$ec" == 78 ]]; then
      die "cgroup memory limits were NOT actually enforced inside the build scope for '$*' (see the" \
          "message just above) -- systemd accepted the MemoryMax/MemoryHigh/MemorySwapMax" \
          "properties, but the running scope's own memory.max/memory.high/memory.swap.max under" \
          "/sys/fs/cgroup didn't hold them. This can happen even when systemd-run succeeds, if the" \
          "memory controller isn't actually delegated. Refusing to run unprotected. Set" \
          "REDUX_NO_CGROUP=1 to override anyway (no protection; a loud warning is logged every time)."
    elif [[ "$ec" == 137 ]]; then
      die "'$*' exited 137 (SIGKILL) -- most likely killed by the $MEM_MAX memory cap (cgroup" \
          "MemoryMax); see 'journalctl --user -b' for the oom event, or raise MEM_MAX/MEM_HIGH" \
          "and retry"
    else
      die "'$*' failed (exit $ec) -- this ran under a $MEM_MAX memory cap (cgroup MemoryMax)" \
          "unless REDUX_NO_CGROUP=1 was set; rule that out via 'journalctl --user -b' before" \
          "assuming a real build error"
    fi
  fi
}

# ---------------------------------------------------------------------------
# Host package check (never sudo -- print the line and exit instead)
# ---------------------------------------------------------------------------
check_host_packages() {
  local missing=()
  local mod pkg
  # pkg-config modules PCSX-Redux's Makefile requires -> the apt package that provides each .pc
  # file on Ubuntu 24.04 (confirmed via `dpkg -S` against this host's already-built bin/).
  local -A pkgconfig_to_apt=(
    [capstone]=libcapstone-dev
    [libavcodec]=libavcodec-dev
    [libavformat]=libavformat-dev
    [libavutil]=libavutil-dev
    [libswresample]=libswresample-dev
    [libuv]=libuv1-dev
    [zlib]=zlib1g-dev
    [libcurl]=libcurl4-openssl-dev
    [freetype2]=libfreetype-dev
  )
  for mod in "${!pkgconfig_to_apt[@]}"; do
    pkg-config --exists "$mod" || missing+=("${pkgconfig_to_apt[$mod]}")
  done
  command -v bison >/dev/null 2>&1 || missing+=(bison)
  command -v flex >/dev/null 2>&1 || missing+=(flex)
  command -v makeinfo >/dev/null 2>&1 || missing+=(texinfo)
  command -v m4 >/dev/null 2>&1 || missing+=(m4)
  dpkg -s libmpfr-dev >/dev/null 2>&1 || missing+=(libmpfr-dev)
  dpkg -s libmpc-dev >/dev/null 2>&1 || missing+=(libmpc-dev)
  if [[ "${#missing[@]}" -gt 0 ]]; then
    pkg="$(printf '%s\n' "${missing[@]}" | sort -u | tr '\n' ' ')"
    pkg="${pkg% }"
    die "missing host packages; run: sudo apt-get install -y $pkg"
  fi
}

# ---------------------------------------------------------------------------
# GNU tarball fetch: HTTPS download, gpgv against the GNU keyring, sha256 pin (the pin is what
# actually gates the build; gpgv is defense in depth on top of it, so its absence is a warning,
# not a hard failure, but a bad signature or a sha256 mismatch is always fatal).
# ---------------------------------------------------------------------------
fetch_gnu_verified() {
  local url="$1" sha256="$2" dest="$3"
  mkdir -p "$(dirname "$dest")"
  if [[ ! -f "$dest" ]]; then
    log "downloading $(basename "$dest")"
    local tmp="$dest.part"
    curl -4 -fL --connect-timeout 20 --max-time 900 -o "$tmp" "$url"
    mv "$tmp" "$dest"
  fi
  if command -v gpgv >/dev/null 2>&1; then
    local keyring="$BIN/.cache/gnu-keyring.gpg" sig="$dest.sig"
    curl -4 -fL --connect-timeout 20 --max-time 120 -o "$keyring" https://ftp.gnu.org/gnu/gnu-keyring.gpg
    curl -4 -fL --connect-timeout 20 --max-time 120 -o "$sig" "$url.sig"
    gpgv --keyring "$keyring" "$sig" "$dest" || die "gpgv signature check failed for $(basename "$dest")"
  else
    log "gpgv not installed; skipping GNU signature check for $(basename "$dest") (sha256 pin below still applies)"
  fi
  local actual
  actual="$(sha256sum "$dest" | awk '{print $1}')"
  if [[ "$actual" != "$sha256" ]]; then
    rm -f "$dest"
    die "sha256 mismatch for $(basename "$dest"): expected $sha256, got $actual"
  fi
}

# ---------------------------------------------------------------------------
# Stage: SDL3 (needed before building PCSX-Redux, which finds it via PKG_CONFIG_PATH)
# Opaque: installed libraries/headers carry no proof of SDL3_COMMIT (a retag could move the same
# release version to a different commit without pkg-config ever noticing) -- a retained source
# checkout's HEAD is not sufficient provenance either, since checkout can succeed while an
# interrupted install leaves old libraries/headers in place under the new HEAD.
# ---------------------------------------------------------------------------
sdl3_valid() {
  [[ -f "$BIN/.local/lib/pkgconfig/sdl3.pc" ]] || return 1
  [[ -f "$BIN/.local/include/SDL3/SDL.h" ]] || return 1
  compgen -G "$BIN/.local/lib/libSDL3.*" >/dev/null || return 1
  local ver
  ver="$(PKG_CONFIG_PATH="$BIN/.local/lib/pkgconfig" pkg-config --modversion sdl3 2>/dev/null)" || return 1
  [[ "$ver" == "${SDL3_TAG#release-}" ]]
}

clean_sdl3() {
  rm -rf "$BIN/.build/SDL3-build" "$BIN/.local"
}

stage_sdl3() {
  log "building SDL3 $SDL3_TAG ($SDL3_COMMIT)"
  local src="$BIN/.build/SDL3"
  mkdir -p "$BIN/.build"
  if [[ -d "$src/.git" ]]; then
    git -C "$src" fetch origin --tags
  else
    rm -rf "$src"
    git clone https://github.com/libsdl-org/SDL "$src"
  fi
  git -C "$src" checkout --detach "$SDL3_COMMIT"
  [[ "$(git -C "$src" rev-parse HEAD)" == "$SDL3_COMMIT" ]] || die "SDL3 checkout landed on the wrong commit"
  local build="$BIN/.build/SDL3-build"
  cmake -S "$src" -B "$build" -DCMAKE_INSTALL_PREFIX="$BIN/.local" "${SDL3_CMAKE_FLAGS[@]}" >/dev/null
  run_capped cmake --build "$build" -j"$JOBS"
  cmake --install "$build" >/dev/null
}

# ---------------------------------------------------------------------------
# Stage: PCSX-Redux source checkout
# Self-verifying (the one exception): git HEAD + a fully-clean recursive submodule status is the
# pin, directly -- there is real provenance here without needing a stamp.
# ---------------------------------------------------------------------------
submodules_clean() {
  local dir="$1" status
  status="$(git -C "$dir" submodule status --recursive)" || return 1
  # Every line must start with a space: '-' = not initialized, '+' = checked out at a commit other
  # than the one recorded in the index, 'U' = merge conflict. Any of those means an unpinned or
  # broken submodule tree, even though only '-' was rejected before.
  [[ -z "$(printf '%s\n' "$status" | grep -v '^ ')" ]]
}

pcsx_redux_source_valid() {
  local dir="$BIN/pcsx-redux"
  [[ -d "$dir/.git" ]] || return 1
  [[ "$(git -C "$dir" rev-parse HEAD 2>/dev/null)" == "$PCSX_REDUX_COMMIT" ]] || return 1
  submodules_clean "$dir"
}

ensure_pcsx_redux_source() {
  if pcsx_redux_source_valid; then
    log "pcsx-redux-source current (git HEAD + submodules verified); skipping checkout"
    return
  fi
  local dir="$BIN/pcsx-redux"
  log "checking out PCSX-Redux $PCSX_REDUX_COMMIT"
  if [[ -d "$dir/.git" ]]; then
    git -C "$dir" fetch origin
  else
    rm -rf "$dir"
    git clone https://github.com/grumpycoders/pcsx-redux "$dir"
  fi
  git -C "$dir" checkout --detach "$PCSX_REDUX_COMMIT"
  git -C "$dir" submodule update --init --recursive
  pcsx_redux_source_valid || die "PCSX-Redux checkout did not land at the pinned commit/submodules"
}

# ---------------------------------------------------------------------------
# Stage: PCSX-Redux native build
# Opaque: the binary carries no proof of which commit/SDL3/flags it was linked against.
# ---------------------------------------------------------------------------
pcsx_redux_build_valid() {
  [[ -x "$BIN/pcsx-redux/pcsx-redux" ]]
}

clean_pcsx_redux_build() {
  PKG_CONFIG_PATH="$BIN/.local/lib/pkgconfig" make -C "$BIN/pcsx-redux" clean
}

stage_pcsx_redux_build() {
  log "building PCSX-Redux (this can take a while)"
  run_capped env \
    PKG_CONFIG_PATH="$BIN/.local/lib/pkgconfig" \
    LDFLAGS="-Wl,-rpath,$BIN/.local/lib" \
    make -C "$BIN/pcsx-redux" -j"$JOBS"
}

# ---------------------------------------------------------------------------
# Stage: mipsel-none-elf cross toolchain (binutils + GCC), for OpenBIOS
# Opaque: the build tree is deleted after install, so there's nothing left to re-derive the
# tarball pins from; existence + version + target-library completeness is the best available
# check, which is exactly why this stage never auto-adopts (see the module header).
# ---------------------------------------------------------------------------
toolchain_valid() {
  local gcc="$BIN/mipsel-none-elf/bin/mipsel-none-elf-gcc"
  local ld="$BIN/mipsel-none-elf/bin/mipsel-none-elf-ld"
  [[ -x "$gcc" && -x "$ld" ]] || return 1
  [[ "$("$gcc" -dumpversion)" == "$GCC_VERSION" ]] || return 1
  # binutils' --version line can carry a date suffix on a snapshot build (e.g. "2.47.20260726"),
  # so match "2.47" as a substring rather than requiring an exact match.
  [[ "$("$ld" --version | head -1)" == *" $BINUTILS_VERSION"* ]] || return 1
  # Executables alone prove only that `install-strip-gcc` ran; the target libraries prove the
  # later `all-target-libgcc` / `all-target-libstdc++-v3` stages also completed.
  [[ -f "$BIN/mipsel-none-elf/lib/gcc/mipsel-none-elf/$GCC_VERSION/libgcc.a" ]] || return 1
  [[ -f "$BIN/mipsel-none-elf/mipsel-none-elf/lib/libstdc++.a" ]]
}

clean_toolchain() {
  # The whole install prefix, not just the transient build tree: re-installing a *different*
  # binutils/gcc into an already-populated prefix can leave stale old-version files mixed in
  # (e.g. an old lib/gcc/mipsel-none-elf/<OLD_VERSION>/ next to the new one).
  rm -rf "$BIN/.build/toolchain" "$BIN/mipsel-none-elf"
}

stage_toolchain() {
  log "building mipsel-none-elf toolchain (binutils $BINUTILS_VERSION, gcc $GCC_VERSION; this takes a while)"
  local prefix="$BIN/mipsel-none-elf"
  local work="$BIN/.build/toolchain"
  mkdir -p "$work" "$prefix"

  local binutils_tar="$BIN/.cache/binutils-${BINUTILS_VERSION}.tar.gz"
  fetch_gnu_verified "https://ftp.gnu.org/gnu/binutils/binutils-${BINUTILS_VERSION}.tar.gz" \
    "$BINUTILS_SHA256" "$binutils_tar"
  tar -C "$work" -xzf "$binutils_tar"
  local binutils_src="$work/binutils-${BINUTILS_VERSION}"
  ( cd "$binutils_src" && ./configure "${BINUTILS_CONFIGURE_FLAGS[@]}" --prefix="$prefix" )
  run_capped make -C "$binutils_src" -j"$JOBS"
  make -C "$binutils_src" install-strip

  local gcc_tar="$BIN/.cache/gcc-${GCC_VERSION}.tar.gz"
  fetch_gnu_verified "https://ftp.gnu.org/gnu/gcc/gcc-${GCC_VERSION}/gcc-${GCC_VERSION}.tar.gz" \
    "$GCC_SHA256" "$gcc_tar"
  tar -C "$work" -xzf "$gcc_tar"
  local gcc_src="$work/gcc-${GCC_VERSION}"
  ( cd "$gcc_src" && ./contrib/download_prerequisites )
  local gcc_build="$gcc_src/build"
  mkdir -p "$gcc_build"
  ( cd "$gcc_build" && ../configure "${GCC_CONFIGURE_FLAGS[@]}" \
      --with-as="$prefix/bin/mipsel-none-elf-as" --with-ld="$prefix/bin/mipsel-none-elf-ld" \
      --prefix="$prefix" )
  run_capped make -C "$gcc_build" -j"$JOBS" all-gcc
  make -C "$gcc_build" install-strip-gcc
  run_capped make -C "$gcc_build" -j"$JOBS" all-target-libgcc
  make -C "$gcc_build" install-strip-target-libgcc
  run_capped make -C "$gcc_build" -j"$JOBS" all-target-libstdc++-v3
  make -C "$gcc_build" install-strip-target-libstdc++-v3

  rm -rf "$work" # ~5 GB of build tree; only the installed $prefix is kept
}

# ---------------------------------------------------------------------------
# Stage: OpenBIOS
# Opaque, same reasoning as the PCSX-Redux binary; also depends on the toolchain's identity, which
# is why it shares the same global BUILD_ID rather than tracking toolchain hashes separately.
# ---------------------------------------------------------------------------
openbios_valid() {
  [[ -f "$BIN/pcsx-redux/src/mips/openbios/openbios.bin" ]]
}

clean_openbios() {
  local dir="$BIN/pcsx-redux/src/mips/openbios"
  # `deepclean: clean` (openbios/Makefile) also runs `make -C ../shell clean`, which `clean` alone
  # does not: `shell` is a separate nested build (../shell/shell.o etc., plus shell.elf/shell.bin)
  # invoked via `make -C ../shell shell_data.o`, and its own compiled objects can otherwise survive
  # a toolchain pin change and get relinked into the newly stamped BIOS unrebuilt.
  make -C "$dir" deepclean
  # Neither `clean` nor `deepclean` removes the final openbios.bin (see src/mips/common.mk's
  # `clean::` rule) -- a fresh .elf would still make() regenerate it via the timestamp rule, but
  # remove it explicitly too so this doesn't rely on that.
  rm -f "$dir/openbios.bin"
}

stage_openbios() {
  log "building OpenBIOS"
  run_capped env PATH="$BIN/mipsel-none-elf/bin:$PATH" \
    make -C "$BIN/pcsx-redux/src/mips/openbios" -j"$JOBS"
}

main() {
  mkdir -p "$BIN" "$BIN/.cache" "$BIN/.build" "$BIN/.stamps"

  if [[ "${1:-}" == "--adopt" ]]; then
    log "--adopt: blessing existing opaque-stage outputs with BUILD_ID $BUILD_ID, without building anything"
    adopt_opaque_stage sdl3 sdl3_valid
    adopt_opaque_stage pcsx-redux-build pcsx_redux_build_valid
    adopt_opaque_stage toolchain toolchain_valid
    adopt_opaque_stage openbios openbios_valid
    log "adoption complete; re-run without --adopt for the ordinary idempotent build"
    return
  fi

  check_host_packages
  ensure_stage_opaque sdl3 clean_sdl3 stage_sdl3 sdl3_valid
  ensure_pcsx_redux_source
  ensure_stage_opaque pcsx-redux-build clean_pcsx_redux_build stage_pcsx_redux_build pcsx_redux_build_valid
  ensure_stage_opaque toolchain clean_toolchain stage_toolchain toolchain_valid
  ensure_stage_opaque openbios clean_openbios stage_openbios openbios_valid
  log "redux build complete: $BIN/pcsx-redux/pcsx-redux (OpenBIOS: $BIN/pcsx-redux/src/mips/openbios/openbios.bin)"
}

main "$@"
