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
# without Vulkan must start the program too, m7-winvk20a), that no DLL lies beside a program, that the release program is in the
# target and that no program is cut short (dist.py --check-whole). A listing, a table or a folder that cannot be read is a FAIL
# that names it, never an empty answer (m7-winvk20afix1). It prints one line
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
  [[ -s $need ]] || { echo "$tag: FAIL ($need missing or empty: run \`make\` first)"; exit 2; }
done
[[ -s bin/.sdl3-src.sha256 ]] || { echo "$tag: FAIL (no SDL3 source: run \`make tools\` first)"; exit 2; }
if [[ -z ${MML_WIN_REPO_ROOT:-} && -n ${MML_WIN_DIR:-} ]]; then
  [[ $MML_WIN_DIR =~ ^[A-Za-z]:\\[A-Za-z0-9_\\.-]*$ ]] || { echo "$tag: FAIL (WIN_DIR must be a plain drive path such as C:\\MML1\\mml, got $MML_WIN_DIR)"; exit 2; }
  MML_WIN_REPO_ROOT=${MML_WIN_DIR//\\//}
fi
"$py" tools/pc/win/configure_win.py --mingw "$mingw" ${MML_WIN_REPO_ROOT:+--repo-root "$MML_WIN_REPO_ROOT"} \
  || { echo "$tag: FAIL (configure_win.py)"; exit 1; }
nice -n 19 ninja -f build/win/build.ninja -j"$jobs" || { echo "$tag: FAIL (ninja -f build/win/build.ninja)"; exit 1; }
((build_only)) && exit 0
# No `<<<` and no `< <(...)` below: a here-string that cannot be written (a full /tmp) skips its loop, and a process substitution
# loses the exit status. Each answer goes into a variable, its status is looked at, and the loops split it at the newlines.
set -f
IFS=$'\n'
query=$(ninja -f build/win/build.ninja -t query all) || { echo "win-check: FAIL (ninja cannot list the build's all target)"; exit 1; }
# ninja ends a target's inputs with an `outputs:` line: without it the list is cut short
list=$(printf '%s\n' "$query" | awk '/^  input:/ {f = 1; next} /^  outputs:/ {f = 0; whole = 1} f {print $1} END {exit !whole}') \
  || { echo "win-check: FAIL (the list of the build's all target is not whole)"; exit 1; }
progs=($list)
[[ ${#progs[@]} -gt 0 ]] || { echo "win-check: FAIL (the build's all target lists no programs)"; exit 1; }
system_dlls=' advapi32 dbghelp gdi32 imm32 kernel32 msvcrt ole32 oleaut32 setupapi shell32 user32 version winmm '
bad=()
imports=()
beside=()
for p in "${progs[@]}"; do
  format=$("${tc}objdump" -f "$p" 2>/dev/null) && [[ $format == *'file format pei-x86-64'* ]] || { bad+=("$p"); continue; }
  # every program imports at least kernel32: a list without it is one that objdump could not read, not a clean program
  # (and a warning of objdump's is a list that may have stopped early)
  warned=$("${tc}objdump" -p "$p" 2>&1 >/dev/null) && [[ -z $warned ]] || { imports+=("${p##*/}: no import table read"); continue; }
  dlls=$("${tc}objdump" -p "$p" 2>/dev/null | awk '/^[[:space:]]*DLL Name:/ {sub(/^[^:]*:[[:space:]]*/, ""); sub(/\r$/, ""); print tolower($0)}') \
    && [[ $'\n'$dlls$'\n' == *$'\nkernel32.dll\n'* ]] || { imports+=("${p##*/}: no import table read"); continue; }
  for dll in $dlls; do
    [[ $system_dlls == *" ${dll%.dll} "* ]] || imports+=("${p##*/}: $dll")
  done
  # the whole folder is listed, and the program must be in the list: no DLL in a list that is empty or cut short says nothing
  [[ $p == */* ]] && dir=${p%/*} || dir=.
  files=$(find "$dir/" -mindepth 1 -maxdepth 1 -printf '%f\n' 2>/dev/null) && [[ $'\n'$files$'\n' == *$'\n'"${p##*/}"$'\n'* ]] \
    || { echo "win-check: FAIL (cannot list the folder $dir)"; exit 1; }
  for file in $files; do
    [[ ${file,,} != *.dll || " ${beside[*]} " == *"$dir/$file"* ]] || beside+=("$dir/$file")
  done
done
IFS=' '
if [[ ${#bad[@]} -gt 0 ]]; then
  echo "win-check: FAIL (not a PE x86-64 image: ${bad[*]})"
  exit 1
fi
if [[ ${#imports[@]} -gt 0 ]]; then
  list=$(printf '%s; ' "${imports[@]}")
  echo "win-check: FAIL (imports outside the DLLs every Windows has: ${list%; })"
  exit 1
fi
if [[ ${#beside[@]} -gt 0 ]]; then
  echo "win-check: FAIL (a DLL beside the programs: ${beside[*]})"
  exit 1
fi
# the release program must be among them, and no program may be cut short (objdump reads only the headers)
[[ " ${progs[*]} " == *' build/win/release/pc_game.exe '* ]] || { echo "win-check: FAIL (build/win/release/pc_game.exe is not in the build's all target)"; exit 1; }
whole=$("$py" tools/pc/dist.py --check-whole "${progs[@]}" 2>&1) || { echo "win-check: FAIL (a program is not whole: ${whole##*$'\n'})"; exit 1; }
names=("${progs[@]##*/}")
echo "win-check: PASS (${#progs[@]} programs: ${names[*]})"
