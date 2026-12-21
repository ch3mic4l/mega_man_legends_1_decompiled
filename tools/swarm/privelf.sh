#!/bin/bash
# privelf.sh ITEM [NEWFILE]: link ITEM's overlay ELF privately and print its path. Used by jtdiff.py so that tools/diff.py resolves relocations to
# addresses against a CURRENT link even though the shared worker tree's build/us/ovl/<unit>.elf is stale (workers may not run ninja there, and
# other workers' files are dirty), instead of comparing symbols by name (func_X vs D_X, D_A+N vs D_B: false differences on a matching function).
# Same mechanism as payloadcheck.sh (the compile and link lines come from `ninja -t commands`, read-only; every input .c is a private copy: the
# swarm-tip versions of the unit's other files and the worker's file; every output is private), plus a per-file object cache so that a check only
# recompiles the file that changed: <workdir>/<unit>-<file>.priv/{src,obj,stamp}. `swarm.sh start` clears it (headers cannot change under a worker).
# Nothing in $W is written. Safe with parallel workers: one directory per ITEM, flock'd.
# m7-swpipe: the cache directory is per worker tree (<unit>-<file>.<tree>.priv): several workers may work on one file at the same time.
# env (tests): SWARM_S (the swarm dir), SWARM_W (the worker tree), SWARM_SW (the tree with branch `swarm`), SWARM_WORKDIR (state dir), OTHERS_REV.
# Exit 0 and the ELF path on stdout; 1 = does not compile or link (message on stderr); 2 = setup error.
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
S=${SWARM_S:-$HOME/MML1/.team/swarm}; W=${SWARM_W:-$HOME/MML1-swarmw}; SW=${SWARM_SW:-$HOME/MML1-swarm}; WD=${SWARM_WORKDIR:-$S/work}
item=${1:?ITEM}; new=${2:-}
[[ "$item" =~ ^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text_[0-9A-F]{8}|[a-z][a-z0-9_]{0,63})$ ]] || { echo "privelf: bad item $item" >&2; exit 2; }
unit=${BASH_REMATCH[1]}; file=${BASH_REMATCH[2]}; f=src/ovl/$unit/$file.c
[ -n "$new" ] || new=$W/$f
rev=$(git -C "$SW" rev-parse --verify --quiet "${OTHERS_REV:-${SWARM_BRANCH:-swarm}}^{commit}") || { echo "privelf: cannot resolve ${OTHERS_REV:-${SWARM_BRANCH:-swarm}} in $SW" >&2; exit 2; }
pd=$WD/$unit-$file.$(basename "$W").priv; mkdir -p "$pd/src" "$pd/obj" "$pd/stamp" || exit 2
exec 9>"$pd/lock"; flock 9
rm -f "$pd/src/"*.c
for o in $(git -C "$SW" ls-tree --name-only "$rev" "src/ovl/$unit/" | grep '\.c$'); do git -C "$SW" show "$rev:$o" > "$pd/src/$(basename "$o")"; done
cp "$new" "$pd/src/$file.c"
cd "$W" || exit 2
cmds=$(ninja -t commands "build/us/ovl/$unit.bin" 2>/dev/null) || { echo "privelf: ninja -t commands failed" >&2; exit 2; }
O="build/us/ovl/$unit/src/ovl/$unit/"
sed "s#$O#$pd/obj/#g" "$W/build/us/ovl/$unit.ld" > "$pd/$unit.ld"
grep -F "src/ovl/$unit/" <<<"$cmds" | sed "s#$O#$pd/obj/#g; s# src/ovl/$unit/# $pd/src/#g" > "$pd/compile.all"
: > "$pd/compile.todo"; : > "$pd/stamp.todo"
while IFS= read -r line; do
  src=$(grep -o "$pd/src/[A-Za-z0-9_.]*\.c" <<<"$line" | head -1); [ -n "$src" ] || continue
  b=$(basename "$src"); h=$(printf '%s\n' "$line" | cat - "$src" | sha1sum | cut -d' ' -f1)   # the command line and the source decide the object
  if [ "$(cat "$pd/stamp/$b" 2>/dev/null)" != "$h" ] || [ ! -f "$pd/obj/$b.o" ]; then printf '%s\n' "$line" >> "$pd/compile.todo"; echo "$b $h" >> "$pd/stamp.todo"; fi
done < "$pd/compile.all"
if [ -s "$pd/compile.todo" ]; then
  if ! python3 "$HERE/jobpool.py" run 4 -- nice -n 10 xargs -P 4 -d '\n' -I{} bash -c '{}' < "$pd/compile.todo" > "$pd/compile.log" 2>&1; then
    echo "privelf: the unit does not compile:" >&2; grep -vE '^$' "$pd/compile.log" | head -5 >&2; exit 1; fi
  while read -r b h; do echo "$h" > "$pd/stamp/$b"; done < "$pd/stamp.todo"
fi
ld=$(grep -F "mipsel-linux-gnu-ld" <<<"$cmds" | grep -F "ovl/$unit.ld" | head -1)
[ -n "$ld" ] || { echo "privelf: no link command for $unit" >&2; exit 2; }
ld=$(sed "s#config/../build/us/ovl/$unit.ld#$pd/$unit.ld#; s#-Map build/us/ovl/$unit.map#-Map $pd/$unit.map#; s#-o build/us/ovl/$unit.elf#-o $pd/$unit.elf#" <<<"$ld")
rm -f "$pd/$unit.elf"
python3 "$HERE/jobpool.py" run 1 -- nice -n 10 bash -c "$ld" > "$pd/link.log" 2>&1 || { echo "privelf: the unit does not link:" >&2; grep -v '^$' "$pd/link.log" | head -4 >&2; exit 1; }
echo "$pd/$unit.elf"
