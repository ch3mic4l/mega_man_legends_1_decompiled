#!/usr/bin/env bash
# The Windows build from Linux, standalone (m7-wincfg1; docs/pc-windows.md, "Building"): `make win` and `make win-check`.
#
#   tools/pc/win/win_check.sh [--build]
#
# 1. the toolchain: MinGW-w64 at $MML_MINGW (default bin/mingw-w64); missing, it names tools/pc/win/mingw_install.sh (no root) and
#    exits 2. The PS1 build's outputs (`make`: build/us/main.elf, objdiff.json) and the SDL3 source (`make tools`) must be there too;
# 2. tools/pc/win/configure_win.py writes build/win/build.ninja (rewritten only when its text changes; $MML_WIN_REPO_ROOT passes
#    --repo-root, the folder the programs run in on the PC as a drive-less path, default /MML1/mml = C:\MML1\mml; without it,
#    $MML_WIN_DIR (`make win WIN_DIR=C:\MML1\mml-x`, the folder `make win-run` copies to) gives it: C:\MML1\mml-x -> C:/MML1/mml-x);
# 3. ninja -f build/win/build.ninja: the cross-built libchdr and SDL3, the archives, the generators (syms.ld, the closure: no Linux PC
#    build needed) and every Windows program; ninja skips whatever is up to date. Nice 19, at most $PC_JOBS (default 16) jobs.
# Without --build (`make win-check`) it then checks that every program of the build's `all` target is a PE x86-64 image (MinGW's
# objdump), that it imports only DLLs every Windows has (`system_dlls`; vulkan-1.dll is opened at run time, never imported: a PC
# without Vulkan must start the program too, m7-winvk20a) and that no DLL lies beside a program, and prints one line
# `win-check: PASS (N programs: ...)` or `win-check: FAIL (...)`. Nothing runs on Windows: that is
# `make win-run` (tools/pc/win/run_remote.py). Exit 0 pass, 1 a failed step, 2 a missing toolchain or input.
set -uo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd -P)"
cd "$root" || exit 2
build_only=0
case "${1:-}" in
  --build) build_only=1 ;;
  "") ;;
  *) echo "usage: $0 [--build]" >&2; exit 2 ;;
esac
tag=win-check
((build_only)) && tag=win
mingw=${MML_MINGW:-bin/mingw-w64}
py=${PYTHON:-.venv/bin/python}
jobs=${PC_JOBS:-16}
tc="$mingw/usr/bin/x86_64-w64-mingw32-"
if [[ ! -x "${tc}gcc" ]]; then
  echo "$tag: FAIL (no MinGW-w64 at $mingw: run tools/pc/win/mingw_install.sh $mingw once (no root, about 450 MB); MML_MINGW names another prefix)"
  exit 2
fi
for need in build/us/main.elf objdiff.json; do
  [[ -f $need ]] || { echo "$tag: FAIL ($need missing: run \`make\` first)"; exit 2; }
done
[[ -f bin/.sdl3-src.sha256 ]] || { echo "$tag: FAIL (no SDL3 source: run \`make tools\` first)"; exit 2; }
if [[ -z ${MML_WIN_REPO_ROOT:-} && -n ${MML_WIN_DIR:-} ]]; then
  [[ $MML_WIN_DIR =~ ^[A-Za-z]:\\[A-Za-z0-9_\\.-]*$ ]] || { echo "$tag: FAIL (WIN_DIR must be a plain drive path such as C:\\MML1\\mml, got $MML_WIN_DIR)"; exit 2; }
  MML_WIN_REPO_ROOT=${MML_WIN_DIR//\\//}
fi
"$py" tools/pc/win/configure_win.py --mingw "$mingw" ${MML_WIN_REPO_ROOT:+--repo-root "$MML_WIN_REPO_ROOT"} \
  || { echo "$tag: FAIL (configure_win.py)"; exit 1; }
nice -n 19 ninja -f build/win/build.ninja -j"$jobs" || { echo "$tag: FAIL (ninja -f build/win/build.ninja)"; exit 1; }
((build_only)) && exit 0
mapfile -t progs < <(ninja -f build/win/build.ninja -t query all | awk '/^  input:/ {f = 1; next} /^  outputs:/ {f = 0} f {print $1}')
[[ ${#progs[@]} -gt 0 ]] || { echo "win-check: FAIL (the build's all target lists no programs)"; exit 1; }
system_dlls=' advapi32 dbghelp gdi32 imm32 kernel32 msvcrt ole32 oleaut32 setupapi shell32 user32 version winmm '
bad=()
imports=()
for p in "${progs[@]}"; do
  "${tc}objdump" -f "$p" 2>/dev/null | grep -q 'file format pei-x86-64' || { bad+=("$p"); continue; }
  # every program imports at least kernel32: no list at all is an objdump that could not read it, not a clean program
  table=$("${tc}objdump" -p "$p" 2>/dev/null) || table=''
  dlls=$(awk '/^[[:space:]]*DLL Name:/ {sub(/^[^:]*:[[:space:]]*/, ""); sub(/\r$/, ""); print tolower($0)}' <<<"$table")
  [[ -n $dlls ]] || imports+=("${p##*/}: no import table read")
  while IFS= read -r dll; do
    [[ -z $dll || $system_dlls == *" ${dll%.dll} "* ]] || imports+=("${p##*/}: $dll")
  done <<<"$dlls"
done
names=$(printf '%s\n' "${progs[@]##*/}" | paste -sd' ')
if [[ ${#bad[@]} -gt 0 ]]; then
  echo "win-check: FAIL (not a PE x86-64 image: ${bad[*]})"
  exit 1
fi
if [[ ${#imports[@]} -gt 0 ]]; then
  echo "win-check: FAIL (imports outside the DLLs every Windows has: $(printf '%s; ' "${imports[@]}" | sed 's/; $//'))"
  exit 1
fi
beside=$(printf '%s\n' "${progs[@]%/*}" | sort -u | while IFS= read -r dir; do find "$dir" -maxdepth 1 -iname '*.dll'; done | paste -sd' ')
if [[ -n $beside ]]; then
  echo "win-check: FAIL (a DLL beside the programs: $beside)"
  exit 1
fi
echo "win-check: PASS (${#progs[@]} programs: $names)"
