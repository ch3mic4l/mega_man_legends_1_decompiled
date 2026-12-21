# maspsx patch 0003: the hi/lo hazard `nop` after a one-instruction load (m7-maspsxnop1)

Tool task (Claude Opus 5.5, lane3, 2026-12-08). Closes the toolchain gap of `docs/hard/hard-m7-toolgap1.md` (F246, shl_0d
`Shl_append_beam_segments`): `mflo; lw (not read by the mult); nop; mult` in the original, no `nop` from maspsx.
The rule and the patch: `docs/compiler.md`, "maspsx hi/lo load patch"; `tools/maspsx-patches/0003-hilo-load-nop.patch`;
test `tests/test_maspsx_hilo_load.py`. F246 itself is not promoted here (a separate task).

## Design, and the design note's three points

**First design (the note's sketch, measured and dropped).** `_handle_mflo_mfhi` took the load itself (`load; labels; nop`, then the
`mult`, all skipped by `process_lines`). The whole-tree proof (MJS `261208-092500-3f1a31`, at `6b8cec62a1`) came back `HL: RESULT FAIL`:
`make check` green and every test green, but 27 files (plain and `-DNON_MATCHING` alike) had their `.loc`/`LMnnn:` debug lines (and so
the load and its `nop`) in a different order, because lines `process_lines` skips without counting them as instructions come out after
the handler's block. maspsx already does that for a store in the same place; the code bytes do not change, but the brief allows only the two
F246 `nop`s, so that design was not kept.

**Kept design.** `_handle_mflo_mfhi` keeps its old path for every load (`skip = 0; break`, the load is processed in place by
`process_line`) and only marks a qualifying load (`self.hilo_load`). The load's own nop step, `_handle_nop_before_next_instruction` (which
all four load branches call), adds `nop` after it, after any label, exactly where it already puts the load-delay `nop` when the `mult`
reads the loaded register, and only when that step put no `nop` there itself. So the output differs from the old one only by that `nop`
line. The mark is the load's **line index** in `self.lines` (reset in `process_lines`); only the call made while that very line is
processed consumes it (fix round m7-maspsxnop1fix1, review P2 #1). In r1 the mark was the load's text and every call cleared it, so the
`div`/`divu`/`rem`/`remu` handlers' own call for the division line (made after `_handle_mflo_mfhi` returned nothing) wiped it and an
independent load after an expanded division lost its `nop` (reviewer MJS probe `261208-102250-1943e6`; test case 8). A load that reads
the quotient's register is still never marked (case 6 and case 8's control).

The note's points: (a) with the kept design nothing is consumed in `_handle_mflo_mfhi`; the labels the nop goes after are skipped through
`self.skip_instructions`, as in the existing load-delay branch (test cases 1, 3 and 5); (b) `strip_comments` ends in `.strip()`: no
trailing tab reaches the load regex; (c) `.set noreorder` is tested with `inst.endswith("noreorder")`, so `.set reorder` falls to the generic
arm as before; a load after `.set noreorder` is not marked (test case 4, last row).

The one-instruction test is `is_single_insn_load` (`op $r,N($base)`, -32768 <= N <= 32767, no `;`), not `uses_at` (which counts a bare
`lw $2,sym` as not expanding, so a `$gp`/`lui` load would have qualified: the hole the note found in toolgap1's diff).
The patch touches no context of 0001 or 0002 and applies to the bare pin too, as `tools/maspsx-patch.sh apply` checks every patch first.

## Whole-tree proof (script)

Run from the repo root in an MJS job after `make check` (which splits and builds every unit). For every C file the PS1 build compiles
(`configure.compiler_sources` of every unit's compiler, each with its own `unit_compiler` settings), the cpp | cc1 output, plain and with
`-DNON_MATCHING`, goes through the tree's maspsx (pin + 0001 + 0002 + 0003) and through the same minus 0003 (`git apply -R` in a temp
copy); the two texts are compared with comments stripped. The only allowed difference: two added `nop` lines in the `-DNON_MATCHING`
text of `src/ovl/shl_0d/segmented_beam.c`, inside `Shl_append_beam_segments`. Anything else, or any failed stage, is `HL: RESULT FAIL` (exit 1).
It also counts the sites that took the new branch (`1 load` comments), which include the loads the `mult` reads (comment-only change).

```python
# hl-script-begin
import concurrent.futures, difflib, os, pathlib, re, shutil, subprocess, sys
sys.path.insert(0, os.getcwd())
import configure

TMP = pathlib.Path(os.environ.get("TMPDIR") or ".") / "hl"
shutil.rmtree(TMP, ignore_errors=True)
(TMP / "base" / "maspsx").mkdir(parents=True)
shutil.copy("tools/maspsx/maspsx.py", TMP / "base" / "maspsx.py")
shutil.copy("tools/maspsx/maspsx/__init__.py", TMP / "base" / "maspsx" / "__init__.py")
subprocess.run(["git", "init", "-q", str(TMP / "base")], check=True)
subprocess.run(["git", "-C", str(TMP / "base"), "apply", "-R",
                os.path.abspath("tools/maspsx-patches/0003-hilo-load-nop.patch")], check=True)
BASE = str(TMP / "base" / "maspsx.py")
NEWNOTE = "mflo/mfhi with mult/div/rem and 1 load"


def run(argv, inp):
    r = subprocess.run(argv, input=inp, capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def strip(text):
    out = []
    for l in text.splitlines():
        s = l.strip()
        if not s.startswith(".ascii"):
            s = s.split("#")[0].strip()
        if s:
            out.append(s)
    return out


def owner(lines, i):
    for l in reversed(lines[:i + 1]):
        m = re.match(r"^\.ent\s+(\S+)", l)
        if m:
            return m.group(1)
    return "?"


def one(job):
    comp_name, src, extra = job
    compilers = configure.load_yaml("config/compilers.yaml")
    comp = configure.unit_compiler(compilers, comp_name, src, "us")
    cpp, cc1, mx, _ = configure.cc_stages(comp, comp["g"], extra)
    r1 = subprocess.run(["bash", "-o", "pipefail", "-c",
                         f"{' '.join(map(__import__('shlex').quote, [*cpp, src]))} | "
                         f"{' '.join(map(__import__('shlex').quote, cc1))}"], capture_output=True, text=True)
    if r1.returncode:
        return job, "FAIL cc1: " + r1.stderr.strip()[-300:], None
    rcn, new, en = run(mx, r1.stdout)
    rcb, old, eb = run([BASE if a == configure.MASPSX else a for a in mx], r1.stdout)
    if rcn or rcb:
        return job, f"FAIL maspsx new={rcn} base={rcb}: {(en + eb).strip()[-300:]}", None
    if configure.MASPSX not in mx:
        return job, "FAIL maspsx path not found in the stage", None
    a, b = strip(old), strip(new)
    diffs = []
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        for k in range(i1, i2):
            diffs.append(("-", owner(a, k), a[k]))
        for k in range(j1, j2):
            diffs.append(("+", owner(b, k), b[k]))
    return job, new.count(NEWNOTE), diffs


units = configure.load_units("us")
names = sorted({u["compiler"] for u in units.values()})
jobs = [(c, s, extra) for c in names for s in sorted(configure.compiler_sources(c, "us"))
        for extra in ((), (configure.NON_MATCHING_DEFINE,))]
print(f"HL: {len(jobs) // 2} C files x 2 (plain, -DNON_MATCHING); compilers {names}", flush=True)
fails, found, sites = [], [], {"plain": 0, "nm": 0}
with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
    for job, res, diffs in ex.map(one, jobs):
        side = "nm" if job[2] else "plain"
        if diffs is None:
            fails.append((job, res))
            continue
        sites[side] += res
        for d in diffs:
            found.append((job[1], side, *d))
for job, res in fails:
    print("HL: FAIL", job[1], "nm" if job[2] else "plain", res)
for f in found:
    print("HL: DIFF", *f)
allowed = [("src/ovl/shl_0d/segmented_beam.c", "nm", "+", "Shl_append_beam_segments", "nop")] * 2
print(f"HL: new-branch sites (comment count): plain {sites['plain']}, nm {sites['nm']}")
print(f"HL: files with a difference: plain {len({f[0] for f in found if f[1] == 'plain'})}, "
      f"nm {len({f[0] for f in found if f[1] == 'nm'})}; difference lines {len(found)}; failed stages {len(fails)}")
ok = not fails and sorted(found) == sorted(allowed)
print("HL: RESULT", "PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
# hl-script-end
```

## F246: w6's N1 body (measurement fixture, not promoted)

fableswarm2 w6's best body (2 lines off before this patch: the two hazard `nop`s). The proof job puts it in place of the committed
FUNCTIONAL body in a throwaway clone and runs `tools/diff.py Shl_append_beam_segments --nonmatching`; the committed body is measured too.
The promotion (functest, lints, naming pass: `step_index` replaced `end_step`/`start_step`) is a separate task.

<!-- n1-begin -->
```c
void Shl_append_beam_segments(StgRec *rec) {
    VECTOR step;
    SVECTOR end_pos;
    SVECTOR start_pos;
    Shl0dBeam *beam;
    u8 segment;
    s32 segment_offset;
    u8 step_index;
    s32 tail_steps;

    PS1_RESIDUE(end_pos.pad);
    PS1_RESIDUE(start_pos.pad);
    step.vx = rec->vel_x * 256;
    step.vy = rec->vel_y * 256;
    step.vz = rec->vel_z * 256;
    beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
    for (segment = 0; segment < (beam->count >> 3); segment++) {
        segment_offset = segment * 8;
        step_index = segment_offset | 6;
        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * step_index) >> 16;
        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * step_index) >> 16;
        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * step_index) >> 16;
        step_index = segment_offset | 1;
        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * step_index) >> 16;
        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * step_index) >> 16;
        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * step_index) >> 16;
        Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
    }
    tail_steps = beam->count & 7;
    if (tail_steps != 0 && segment < 8) {
        s32 tail_offset = segment * 8;
        step_index = tail_offset | tail_steps;
        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * step_index) >> 16;
        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * step_index) >> 16;
        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * step_index) >> 16;
        step_index = tail_offset;
        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * step_index) >> 16;
        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * step_index) >> 16;
        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * step_index) >> 16;
        Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
    }
}
```
<!-- n1-end -->

The substitution (python, from the repo root): the text between `void Shl_append_beam_segments(StgRec *rec) {` and the `}` line before the
next `#else` in `src/ovl/shl_0d/segmented_beam.c` is replaced by the fenced block above; the job then runs `nice ninja build/us/ovl/shl_0d.elf` (so `tools/diff.py` uses this tree's addresses) before the diff;
`git checkout src/ovl/shl_0d/segmented_beam.c` restores it.

```python
# n1-script-begin
import re, pathlib
doc = pathlib.Path("docs/hard/hard-m7-maspsxnop1.md").read_text()
body = re.search(r"<!-- n1-begin -->\n```c\n(.*?)```\n<!-- n1-end -->", doc, re.S).group(1)
p = pathlib.Path("src/ovl/shl_0d/segmented_beam.c")
t = p.read_text()
start = t.index("void Shl_append_beam_segments(StgRec *rec) {")
end = t.index("\n}\n\n#else", start) + 3
p.write_text(t[:start] + body + t[end:])
print("N1: substituted", end - start, "->", len(body), "chars")
# n1-script-end
```

## Results

| MJS job | Revision | Result |
|---|---|---|
| `261208-092500-3f1a31` | `6b8cec62a1` (first design) | `make check` green (253 C objects, fresh clone), 324 + 151 tests passed; whole-tree comparison **FAIL**: 27 files with `.loc`/`LM` lines moved (above); the N1 diff did not run (stale ELF: the step had no build) |
| `261208-093126-ca6f9c` | `6b8cec62a1` | `make check` green (the commit hook's record of that commit) |
| `261208-093140-c673ff` | `4e70c7a2b9` (kept design) | `make check` green (253 C objects built in the job's fresh clone); `tools/maspsx-patch.sh status` 0001-0003 applied; `tests/test_maspsx_hilo_load.py` + the four maspsx-related test files: 324 passed; `tools/maspsx/tests`: 151 passed, 12 subtests; whole-tree comparison **PASS** (below); F246 committed body 2 differing lines, **N1 body MATCH** |
| `261208-093547-0252d4` | `9fa02d87dd` (r1 tip) | same proof as above: 324 + 151 tests, whole-tree **PASS** (same figures); the review then found the expanded-div gap (case 8) |
| `261208-114853-bae10a` | `f893dca0b8` (fix: mark by line index) | `make check` green (`all 251 files byte-identical`) |
| `261208-114906-99c1bb` | `f893dca0b8` | `make check` green; before-fix step (r1's 0003 applied, tip's tests): case 8 **8 failed** (the four expanded divisions x `-G0`/`-G32`), its 8 quotient controls + case 6 passed; with the fixed 0003: `maspsx-patch.sh status` 0001-0003 applied, test file + the four maspsx-related files **340 passed**, `-k expanded_div` 17 passed (case 8's 16 + case 6), `tools/maspsx/tests` 151 passed + 12 subtests; whole-tree comparison **PASS** (below, unchanged) |

Whole-tree comparison at `4e70c7a2b9`, `9fa02d87dd` and the fix `f893dca0b8` (identical figures): 231 C files x 2 (plain, `-DNON_MATCHING`), compilers logo, main, overlays; 0 failed stages. Plain: 0
files differ. `-DNON_MATCHING`: 1 file, 2 lines, both `+ nop` in `Shl_append_beam_segments` (`src/ovl/shl_0d/segmented_beam.c`). The patch's `nop`
comment appears exactly at those 2 sites (where the `mult` reads the load, the old load-delay `nop` is already there, so the patch adds
nothing and writes no comment).

F246 (`Shl_append_beam_segments`, `tools/diff.py --nonmatching`): committed FUNCTIONAL body 4 -> **2** differing lines (the +0x5A0 register
choice); fableswarm2 w6's N1 body (above) 2 -> **MATCH** (768 -> 776 B). Its promotion (functest, lints, naming pass) is a separate task.
