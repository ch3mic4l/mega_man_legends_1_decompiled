#!/bin/bash
# swarm.sh finish guard (a): link the unit's payload from private objects and compare its SHA-1 with config/check.us.sha1.
# Usage: payloadcheck.sh ITEM [NEWFILE]   ITEM = st08/text_8010B248 etc.; NEWFILE = the worker's version of the file (default: the worker tree's)
#   env OTHERS_REV: the git revision of ~/MML1-swarm to take the unit's other C files from (default: branch swarm; the tests use the revision a rejected patch was made on)
# m7-swpipe: the scratch directory is per worker tree (<unit>-<file>.<tree>.gd), so two workers of one file do not share it.
# Exit 0 = the payload hashes as the original, 1 = it does not (or does not link / compile), 2 = setup error.
# It builds nothing in the worker tree $W (other workers build there at the same time, and ninja has no lock): it takes the compile and link commands
# that `ninja -t commands` prints for build/us/ovl/<unit>.bin (read-only), points the input .c files to a private copy of the unit's sources (the
# swarm-tip versions of the other files, the worker's file) and every output to a private directory, and runs them from $W. Only reads of $W:
# include/, asm/ (INCLUDE_ASM), the asm data objects and the .ld files under build/us/ovl/ (never written by a worker), build/us/main.symbols.ld.
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
S=$HOME/MML1/.team/swarm; W=${SWARM_W:-$HOME/MML1-swarmw}; SW=${SWARM_SW:-$HOME/MML1-swarm}; WD=${SWARM_WORKDIR:-$S/work}
item=${1:?ITEM}; new=${2:-}
[[ "$item" =~ ^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text_[0-9A-F]{8}|[a-z][a-z0-9_]{0,63})$ ]] || { echo "payloadcheck: bad item $item"; exit 2; }
unit=${BASH_REMATCH[1]}; file=${BASH_REMATCH[2]}; f=src/ovl/$unit/$file.c
[ -n "$new" ] || new=$W/$f
rev=$(git -C "$SW" rev-parse --verify --quiet "${OTHERS_REV:-${SWARM_BRANCH:-swarm}}^{commit}") || { echo "payloadcheck: cannot resolve OTHERS_REV ${OTHERS_REV:-${SWARM_BRANCH:-swarm}} in $SW"; exit 2; }   # one commit hash for every file below: the swarm branch may advance while the files are copied
gd=$WD/$unit-$file.$(basename "$W").gd; rm -rf "$gd"; mkdir -p "$gd/src" "$gd/obj" || exit 2
want=$(grep " build/us/ovl/$unit.bin\$" "$W/config/check.us.sha1" | cut -d' ' -f1)
[ -n "$want" ] || { echo "payloadcheck: no line for build/us/ovl/$unit.bin in config/check.us.sha1"; exit 2; }
for o in $(git -C "$SW" ls-tree --name-only "$rev" "src/ovl/$unit/" | grep '\.c$'); do git -C "$SW" show "$rev:$o" > "$gd/src/$(basename "$o")"; done
cp "$new" "$gd/src/$file.c"
cd "$W" || exit 2
cmds=$(ninja -t commands "build/us/ovl/$unit.bin" 2>/dev/null) || { echo "payloadcheck: ninja -t commands failed"; exit 2; }
O="build/us/ovl/$unit/src/ovl/$unit/"
# the unit's own compile lines, every output private; the unit's linker script with the C objects pointed to the private ones
sed "s#$O#$gd/obj/#g" "$W/build/us/ovl/$unit.ld" > "$gd/$unit.ld"
grep -F "src/ovl/$unit/" <<<"$cmds" | sed "s#$O#$gd/obj/#g; s# src/ovl/$unit/# $gd/src/#g" > "$gd/compile.cmds"
n=$(wc -l < "$gd/compile.cmds"); [ "$n" -ge 1 ] || { echo "payloadcheck: no compile command for $unit"; exit 2; }
if ! python3 "$HERE/jobpool.py" run 4 -- nice -n 10 xargs -P 4 -d '\n' -I{} bash -c '{}' < "$gd/compile.cmds" > "$gd/compile.log" 2>&1; then
  echo "payloadcheck: the unit does not compile:"; grep -vE '^$' "$gd/compile.log" | head -5; exit 1; fi
ld=$(grep -F "mipsel-linux-gnu-ld" <<<"$cmds" | grep -F "ovl/$unit.ld" | head -1)
[ -n "$ld" ] || { echo "payloadcheck: no link command for $unit"; exit 2; }
ld=$(sed "s#config/../build/us/ovl/$unit.ld#$gd/$unit.ld#; s#-Map build/us/ovl/$unit.map#-Map $gd/$unit.map#; s#-o build/us/ovl/$unit.elf#-o $gd/$unit.elf#" <<<"$ld")
python3 "$HERE/jobpool.py" run 1 -- nice -n 10 bash -c "$ld" > "$gd/link.log" 2>&1 || { echo "payloadcheck: the unit does not link:"; grep -v '^$' "$gd/link.log" | head -4; exit 1; }
mipsel-linux-gnu-objcopy -O binary "$gd/$unit.elf" "$gd/$unit.bin" || exit 2
got=$(sha1sum "$gd/$unit.bin" | cut -d' ' -f1)
if [ "$got" != "$want" ]; then echo "payloadcheck: the payload of $unit hashes $got, expected $want (rodata drift or a changed byte: a function with a jump table, string or constant turned into C must keep its INCLUDE_RODATA lines / data order; compare the objects with tools/diff.py --unit)"; exit 1; fi
echo "payloadcheck: $unit payload byte-identical ($n C file(s) built)"; rm -rf "$gd"
