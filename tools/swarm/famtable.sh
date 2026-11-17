#!/bin/bash
# famtable.sh DONE   tablecheck on a WHOLE family patch: every converted function of an overlay is selected at once, in ONE snapshot of the overlay
# that holds every edited file (a dispatcher converted in one file and a handler converted in another see each other; a per-file check sees the
# other one still as asm and reports nothing). DONE: lines "ITEM FUNC" (ITEM = UNIT/FILE, as work/fam-FID.done and ID.fam-FID.funcs).
#   env: W      tree holding the edited files (and tools/, include/, src/main, build/us/ovl/*.elf); default ~/MML1-swarmw. The daemon runs this on the
#               integration tree after the patch is applied, with REF unset: then every file comes from W.
#        REF, REFREV   optional: git dir and revision that hold the files of the overlay that are NOT in DONE (the worker's check: other workers
#               edit W's other files, so they are read from the swarm branch). Unset: all files from W.
#        TMPD   scratch dir (default $S/work/famtable.$$);  PY  python (default W/.venv/bin/python);  TC  tablecheck.py (default W/tools/tablecheck.py)
#        ELF    the ELF of a SINGLE-unit DONE (tests); default: the tree's build/us/ovl/UNIT.elf
# Prints the findings (`file:line: FUNC ... is called through ...`) and `famtable: ...`; exit 0 clean, 1 findings, 2 setup error (a missing file, ELF,
# cpp or parse failure: the caller must treat it as a failure too).
set -u
S=${S:-$HOME/MML1/.team/swarm}; W=${W:-$HOME/MML1-swarmw}; PY=${PY:-$W/.venv/bin/python}; TC=${TC:-$W/tools/tablecheck.py}
REF=${REF:-}; REFREV=${REFREV:-swarm}; T=${TMPD:-$S/work/famtable.$$}
done_f=${1:?DONE file}
[ -s "$done_f" ] || { echo "famtable: error: no converted functions listed in $done_f"; exit 2; }
[ -f "$TC" ] || { echo "famtable: error: no $TC"; exit 2; }
rm -rf "$T"; mkdir -p "$T"; rc=0
for unit in $(awk '{print $1}' "$done_f" | cut -d/ -f1 | sort -u); do
  fns=$(awk -v u="$unit" '{split($1, a, "/"); if (a[1] == u) print $2}' "$done_f" | sort -u | tr '\n' ' ')
  tr=$T/$unit; mkdir -p "$tr/src/ovl/$unit"; ln -s "$W/include" "$tr/include"; ln -s "$W/src/main" "$tr/src/main"
  edited=$(awk -v u="$unit" '{split($1, a, "/"); if (a[1] == u) print a[2] ".c"}' "$done_f" | sort -u)
  if [ -n "$REF" ]; then
    # the reference paths come from their own checked command: a bad REF/REFREV must not turn into an empty list (an incomplete overlay checked as clean)
    lst=$(git -C "$REF" ls-tree --name-only "$REFREV" "src/ovl/$unit/") || { echo "famtable: error: cannot list src/ovl/$unit/ at $REFREV in $REF"; exit 2; }
    refs=$(grep '\.c$' <<< "$lst")
    [ -n "$refs" ] || { echo "famtable: error: no C files of $unit at $REFREV in $REF (no overlay snapshot)"; exit 2; }
    for o in $refs; do b=$(basename "$o")
      grep -qx "$b" <<< "$edited" || git -C "$REF" show "$REFREV:$o" > "$tr/src/ovl/$unit/$b" || { echo "famtable: error: cannot read $o from $REFREV"; exit 2; }; done
    for b in $edited; do cp "$W/src/ovl/$unit/$b" "$tr/src/ovl/$unit/$b" || { echo "famtable: error: no $W/src/ovl/$unit/$b"; exit 2; }; done
  else
    cp "$W/src/ovl/$unit/"*.c "$tr/src/ovl/$unit/" || { echo "famtable: error: no files of $unit in $W"; exit 2; }
  fi
  ls "$tr/src/ovl/$unit/"*.c > /dev/null 2>&1 || { echo "famtable: error: empty snapshot of $unit"; exit 2; }
  elf=(); [ -n "${ELF:-}" ] && elf=(--elf "$ELF")
  ( cd "$W" && $PY "$TC" --root "$tr" --unit "$unit" --funcs $fns "${elf[@]}" ) > "$T/$unit.out" 2>&1; r=$?
  if [ $r = 1 ]; then grep ' is called through ' "$T/$unit.out"; rc=1
  elif [ $r != 0 ]; then tail -3 "$T/$unit.out"; echo "famtable: error: tablecheck setup error on $unit"; exit 2; fi
done
[ $rc = 0 ] && echo "famtable: $(awk '{print $1}' "$done_f" | cut -d/ -f1 | sort -u | wc -l) overlay(s) clean, $(wc -l < "$done_f") functions"
[ $rc = 0 ] || echo "famtable: a converted function is called through a table (or record handler word) with another function type, or a converted dispatcher calls a handler of another type"
exit $rc
