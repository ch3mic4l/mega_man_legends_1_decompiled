#!/usr/bin/env python3
"""(m7-swpipe: unchanged; it runs the privelf.sh next to it, which now keeps its cache per worker tree.)
jtdiff.py ROOT FUNC UNIT : tools/diff.py at -G 0, with the jump-table label display issue accounted for.

For a function with a switch table, asm-differ shows each branch to the table's shared target (`.L<addr>`, the function's end label) in
the expected object as the symbol `.L<addr>+0x<own offset>` and in ours as the resolved address, and counts every such line as a
difference ("i" marker) although both branch to the same place. Here a differing line is *label-only* when its marker is `i`, the opcode and
registers are identical, the expected side is `.L<ADDR>[+0x..]` and our resolved target equals ADDR - function address + the listing's first
offset. If every differing line is label-only the verdict is `MATCH (N jump-table label lines)`; otherwise diff.py's verdict stands (with the
real differing lines counted). The daemon's `make check` is still the proof of the table itself (`%hi(jtbl_X)` vs `%hi(.rodata)` and the
.rodata bytes are not compared here). Prints diff.py's listing for a non-match, last line the verdict. Exit 0 on MATCH."""
import os, re, subprocess, sys
from pathlib import Path

root, func, unit = sys.argv[1:4]
# The shared worker tree's linked overlay ELF is stale (workers may not run ninja, other workers' files are dirty), and diff.py then compares
# relocations by symbol name (func_X vs D_X, D_A+N vs D_B: false differences on a function that matches). So diff.py is run with a private, current
# link of the unit (privelf.sh: the worker's file, the swarm tip's other files, private objects; nothing in the worker tree is written) as the ELF
# that gives symbols their addresses. Addresses are compared exactly as before, so a wrong symbol is still a difference. If the private link fails
# (it does not compile or link), the old behaviour stands: the shared ELF, or by name if that is stale, and a note says so.
elf, note = None, ""
if not os.environ.get("JTDIFF_NO_PRIVELF"):
    pe = subprocess.run(["bash", str(Path(__file__).with_name("privelf.sh")), unit], capture_output=True, text=True,
                        env={**os.environ, "SWARM_W": str(Path(root).resolve())})
    if pe.returncode == 0 and pe.stdout.strip():
        elf = pe.stdout.strip().splitlines()[-1]
    else:
        note = "diff: note: no private relink (" + " ".join(pe.stderr.split())[:200] + "): the shared ELF is used\n"
WRAP = ("import sys; sys.path.insert(0, 'tools'); import diff; e = sys.argv[1]; "
        "diff.current_linked_elf = lambda root, unit: e; sys.exit(diff.main(sys.argv[2:]))")
py = str(Path(root) / ".venv/bin/python")
cmd = [py, "-c", WRAP, elf, func, "--unit", unit, "-G", "0"] if elf else [py, "tools/diff.py", func, "--unit", unit, "-G", "0"]
# the one job budget (jobpool.py): the diff's compile takes a token (the relink above took its own, and gave it back: never nested)
cmd = [sys.executable, str(Path(__file__).with_name("jobpool.py")), "run", "1", "--"] + cmd
r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
if note:
    r.stderr = note + r.stderr
err = r.stderr.splitlines()   # diff.py's "diff: note:" lines (a stale linked ELF) go first, so the last line stays the verdict (callers tail -1)
out = "\n".join([l for l in err if l.startswith("diff: note:")] + r.stdout.splitlines() + [l for l in err if not l.startswith("diff: note:")]) + "\n"
lines = out.rstrip("\n").split("\n")
verdict = lines[-1]
if r.returncode == 0 or "differing lines" not in verdict:
    print(out.rstrip("\n")); sys.exit(r.returncode)
faddr = int(func.split("_")[1], 16)
first = None
real, label = [], 0
for l in lines[:-1]:
    m = re.match(r"^([0-9a-f]+):", l)
    if first is None and m:
        first = int(m.group(1), 16)
    if l.startswith("function size:"):
        real.append(l)
    elif len(l) > 52 and l[50] in "ir|<>" and l[51] == " ":
        left, right = l[:50].rstrip(), l[52:].rstrip()
        lm = re.match(r"^[0-9a-f]+:\s+(\S+)\s+(.*?)\.L([0-9A-Fa-f]{8})(?:\+0x[0-9a-f]+)?$", left)
        rm = re.match(r"^[0-9a-f]+:\s+(\S+)\s+(.*?)([0-9a-f]+) ~>$", right)
        ok = False
        if l[50] == "i" and lm and rm and lm.group(1) == rm.group(1) and lm.group(2) == rm.group(2):
            ok = first is not None and int(lm.group(3), 16) - faddr + first == int(rm.group(3), 16)
        if ok:
            label += 1
        else:
            real.append(l)
if not real and label:
    print(f"diff: {func} ({unit}) at -G0: MATCH ({label} jump-table label lines, the listing's only differences)")
    sys.exit(0)
print("\n".join(lines[:-1]))
print(f"diff: {func} ({unit}) at -G0: {len(real)} differing lines" + (f" (and {label} jump-table label lines)" if label else ""))
sys.exit(1)
