# Toolchain gaps (m7-toolgap1): F246 maspsx hi/lo spacing, F107 `li` as `ori`

Study only (Claude Opus 5.5, lane6, 2026-12-03). Nothing in `src/`, `include/`, `tools/` or a submodule changed in the branch.
The experiments edited throwaway MJS clones, the candidate maspsx fix included (script below).

| Row | Cause | Lever | Cost | After it |
|---|---|---|---|---|
| F246 shl_0d `Shl_append_beam_segments` (776 B) | maspsx leaves out the hi/lo `nop` when a one-instruction load stands between `mflo` and `mult` | a local maspsx patch (`tools/maspsx-patches/0002-*.patch`), then upstream; no flag reaches it | about 6 lines and one test; no other function changes | 4 -> 2 lines (one register choice): **not yet a match** |
| F107 main `Model_draw_jointed_pools_unflagged` (144 B) | the counters' small `li` is `ori` in the original, `addiu` at aspsx 2.56; the end addresses are not the gap | aspsx 2.34 for this function | refused twice by the user; also needs a file cut, a new per-file key and an [M27] answer | 0 words off |

## F246: the load case of the hi/lo rule

Target at +0x5B0 and +0x70C: `mflo a0; lw v0,0x1C(s1); nop; mult`. cc1 gives the same order without the `nop`, and maspsx adds none.

- **Rule.** `MaspsxProcessor._handle_mflo_mfhi`, `maspsx/__init__.py:810-813` at the pin `7686f84` (846-849 with our patch 0001). If
  the instruction between is a load it gives up ("allow for $at handling later"). The later load code
  (`_handle_nop_before_next_instruction`) adds a `nop` only if `mult` reads the loaded register, which it does not here.
- **No flag.** The branch tests no option. `--aspsx-version` below 2.30 turns the whole hi/lo rule off; every unit here uses 2.56.
- **Evidence for ASPSX's rule.** In the split asm, `mflo/mfhi; load; nop; mult/div` occurs 48 times: `mult` reads the load in 46, and
  the other 2 are these two sites. Without the `nop` it occurs 0 times. maspsx already spaces a small-offset *store* this way.

Minimal reproducer, as maspsx input (`--aspsx-version=2.56 --expand-div -G0`; the pin prints it unchanged, ASPSX has a `nop` before `mult`):

```
	mflo	$4
	lw	$2,28($17)
	mult	$6,$3
```

In C, `r2` in the script gives `mflo $11; lw $2,0($5); mult $7,$3` from cc1 and the same from maspsx.

**Proposed fix** (`NEW_FIX` in the script): a load that does not expand through `$at` is emitted with a `nop` after it. Measured:

- 4 -> 2 lines for both the committed body and `separate-loop-endpoints`; maspsx's own 151 tests pass.
- `make check` with every C file rebuilt: all 251 files byte-identical.
- All 226 C files of `src/main` and `src/ovl` with `-DNON_MATCHING` (9,998 functions): only `Shl_append_beam_segments` changes. No other
  census row waits for this fix.
- Not covered: a `$gp`-relative load is one instruction too, but `uses_at` counts it as expanding. No such site is known.

**What is left** is +0x5A0: `ori v0,s0,1; andi v1,v0,0xff` in the target, `ori v1,s0,1; andi v1,v1,0xff` in ours. opusform1 tried 10
forms. With the fix a permuter can reach 0 for the first time, but 30 minutes on 8 cores (154,056 iterations, from the committed body) found
nothing better than the start (score 10). The patch alone promotes nothing.

## F107: the addresses are reachable, the counters are not

The older notes ("cc1 folds to `lui/addiu`", promo3) describe the committed body, where cc1 folds `END - 0x560` into one constant. With an end
pointer stepped down before the flag test (mainpromo6) cc1 itself writes `li hi; ori lo`, so the pair matches. What is left is `li s1,4` and
`li s1,16`: **two** words (+0x8, +0x44). `tools/diff.py` shows one, since it prints `ori 0x10` and `addiu 16` alike.

```c
n = 4;                                        /* li: ori in the original, addiu at 2.56 */
rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END);
do { rec -= 0x560; n--; if (rec[0] & 2) Model_draw_jointed_unflagged(rec); } while (n != 0);
```

| Spelling (end-pointer form unless stated) | Addresses | Words off (jal targets masked) | Refused by |
|---|---|---|---|
| committed body, `END - 0x560` | folded, 136 B | 10 lines | nothing: wrong code |
| `MEMMAP_PTR(JOINTREC_*_END)` | `lui/ori` | 2 | [M27] (user 2026-11-04) if the records are a game variable |
| a literal `0x800C4B00` | the same constant to cc1 (not built) | - | C5 |
| `extern u8 D_800C4B00[]` | `la`, so `lui/addiu` | 7 lines | nothing: wrong code (also at 2.34, 6 lines) |
| `MEMMAP_PTR`, counters by an `ori` asm macro | `lui/ori` | 0 | [M29]: inline asm only for two named functions |
| `MEMMAP_PTR` at `--aspsx-version=2.34` | `lui/ori` | 0 | `docs/compiler.md` "No older-aspsx setting" (2026-10-25); mainq1 Q2 (2026-11-27) |

- **The lever** is maspsx's `expand_li` (`maspsx.py:40-41`: on below 2.50). Its `--expand-li` option only prints a notice.
- **Not for the whole file:** at 2.34, 13 of the 62 functions in `game_8002D004.c` change, so the function needs its own file.
- **Would a ruling be honest?** The asm macro would not: it dictates an instruction the C does not mean. An assembler version would: it
  claims only how one object was built, and both functions with this trait are adjacent. It still needs the [M27] answer.
- **New since the 2026-10-25 ruling:** it said a 2.34 cut "would match only `Model_draw_jointed_unflagged`" (F108). F107 is now
  word-identical under it too. F108 also needs a maspsx patch for its negative offset (`hard-m7-lane6.md`, not remeasured here).

**TG1-Q1:** does that new fact reopen the ruling? (a) Keep both FUNCTIONAL. (b) Allow one aspsx 2.34 file for F107 and F108 (1,396 B), with an
[M27] exception for the two end addresses. Recommendation: (a), a new per-file setting and an exception for two functions.

## Other rows whose logs name these gaps

- **hi/lo `nop`:** F246 only. **`li` as `ori`:** F107 and F108 only (lane6big13's count).
- **Numeric `lui/ori` address, another matter:** F043 `Actor_draw_all`, F116 `Nearobj_collide_pairs`, F048 `Model_draw_jointed_pools`,
  F011 `Cd_flush_marked_image_pages`, `Scene_draw_step`. Read in their logs only; cc1 can write the pair, the address spelling is what [M27] refuses
  (F011 is hand-written asm).

## Jobs

| MJS job | Revision | What |
|---|---|---|
| `261203-105211-b87909` | `186d70bdec` | first run; the script stopped at the 2.34 part (its own bug), exit 1 |
| `261203-113922-17d672` | `35b7597e8b` | asm count, reproducers, F246, F107, the fix |
| `261203-125740-a70c42` | `c464032b01` | the same with F107's diff lines, the neighbour count and `make check` with the fix |
| `261203-144445-9ebfcb` | `205aefe125` | F107 word comparison, reach of the fix over all functions |
| `261203-144452-498d69` | `205aefe125` | permuter on F246 with the fix |

## Experiment script

Extract the lines between the two markers and run them from the repo root after `make check` and `make expected`: `TG_PART=1` (default), `2`, or
`fix` (only applies the candidate fix, for a permuter run). **Run it in a throwaway clone only:** it edits sources, `configure.py`,
`config/compilers.yaml` and `tools/maspsx`, and restores files with `git checkout`.

```python
# tg-script-begin
import os, re, shlex, subprocess, sys, pathlib
sys.path.insert(0, os.getcwd())
import configure

TMP = pathlib.Path(os.environ.get("TMPDIR") or ".") / "tg"
TMP.mkdir(parents=True, exist_ok=True)
PY = ".venv/bin/python"
MASPSX_INIT = pathlib.Path("tools/maspsx/maspsx/__init__.py")
F246_SRC = "src/ovl/shl_0d/text.c"
F107_SRC = "src/main/game_8002D004.c"
OP = re.compile(r"^\s*([a-z][a-z0-9.]*)\b")
MULDIV = ("mult", "multu", "div", "divu")
LOADS = ("lb", "lbu", "lh", "lhu", "lw", "lwl", "lwr")


def run(cmd, inp=None):
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], input=inp, capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def say(*a):
    print("TG:", *a, flush=True)


def diffline(func):
    rc, o, e = run(f"{PY} tools/diff.py {func} --nonmatching --by-name")
    lines = [l for l in (o + e).splitlines() if l.startswith(f"diff: {func} ")]
    return lines[-1] if lines else f"diff.py rc={rc}: {(o + e).strip().splitlines()[-3:]}"


def comp_for(src):
    compilers = configure.load_yaml("config/compilers.yaml")
    unit = "main" if src.startswith("src/main/") else "overlays"
    return configure.unit_compiler(compilers, unit, src)


def cc1_and_maspsx(src, extra=(configure.NON_MATCHING_DEFINE,), maspsx_extra=()):
    comp = comp_for(src)
    cpp, cc1, maspsx, _ = configure.cc_stages(comp, comp["g"], extra)
    rc, s1, e1 = run(" | ".join(shlex.join(s) for s in ([*cpp, src], cc1)))
    if rc:
        say("cc1 failed", src, e1.strip()[-400:])
    rc, s2, e2 = run(shlex.join([*maspsx, *maspsx_extra]), inp=s1)
    if rc:
        say("maspsx failed", src, e2.strip()[-400:])
    return s1, s2


def func_lines(text, name):
    out, on = [], False
    for l in text.splitlines():
        if re.match(rf"^\s*\.ent\s+{re.escape(name)}\b", l):
            on = True
        if on:
            out.append(l)
        if on and re.match(rf"^\s*\.end\s+{re.escape(name)}\b", l):
            break
    return out


def insns(lines):
    res = []
    for l in lines:
        s = l.split("#")[0].strip()
        m = OP.match(s)
        if m and not s.startswith(".") and not s.endswith(":"):
            res.append(" ".join(s.split()))
    return res


def hazard_windows(ins):
    """Each mflo/mfhi followed by a mult/div within the next three instructions (nops included)."""
    out = []
    for i, s in enumerate(ins):
        if s.split()[0] in ("mflo", "mfhi"):
            for j in range(i + 1, min(i + 4, len(ins))):
                if ins[j].split()[0] in MULDIV:
                    out.append(" ; ".join(ins[i:j + 1]))
                    break
    return out


def show(tag, text, name):
    w = hazard_windows(insns(func_lines(text, name)))
    say(f"{tag}: {len(w)} mflo..mult windows")
    for x in w:
        say("   ", x)


def sub_body(path, func, body, pre=""):
    t = pathlib.Path(path).read_text()
    pat = re.compile(rf"(void {func}\(void\) \{{\n)(.*?)(\n\}}\n#else\nINCLUDE_ASM\(\"[^\"]+\", {func}\);)", re.S)
    m = pat.search(t)
    assert m, f"{func} body not found"
    t = t[:m.start()] + pre + m.group(1) + body + m.group(3) + t[m.end():]
    pathlib.Path(path).write_text(t)


def restore(*paths):
    run("git checkout -- " + " ".join(paths))


# ---- 0. minimal reproducers --------------------------------------------------------------------
REPRO_S = "\t.set\treorder\n\tmflo\t$4\n\tlw\t$2,28($17)\n\tmult\t$6,$3\n\tmflo\t$5\n\taddu\t$2,$2,$7\n\tmult\t$6,$4\n"
REPRO_C = {
    "r1": "int r1(int *p, int a, int b, int c, int d) { int x = a * b; int y = c * d; return x + y + p[7]; }\n",
    "r2": "typedef struct { int x, y, z; } V;\n"
          "void r2(V *o, V *f, int sx, int sy, int sz, unsigned char k) {\n"
          "    o[0].x = (f->x + sx * k) >> 16; o[0].y = (f->y + sy * k) >> 16; o[0].z = (f->z + sz * k) >> 16;\n"
          "    k |= 1;\n"
          "    o[1].x = (f->x + sx * k) >> 16; o[1].y = (f->y + sy * k) >> 16; o[1].z = (f->z + sz * k) >> 16;\n}\n",
    "r3": "typedef struct { int x, y, z; } V;\n"
          "void r3(V *o, V *f, unsigned sx, unsigned sy, unsigned sz, int s) {\n"
          "    unsigned char e = s | 6, b = s | 1;\n"
          "    o[0].x = (int)((unsigned)f->x + sx * e) >> 16; o[0].y = (int)((unsigned)f->y + sy * e) >> 16;\n"
          "    o[0].z = (int)((unsigned)f->z + sz * e) >> 16;\n"
          "    o[1].x = (int)((unsigned)f->x + sx * b) >> 16; o[1].y = (int)((unsigned)f->y + sy * b) >> 16;\n"
          "    o[1].z = (int)((unsigned)f->z + sz * b) >> 16;\n}\n",
}


def reproducers(tag):
    comp = comp_for(F246_SRC)
    _, _, maspsx, _ = configure.cc_stages(comp, comp["g"])
    rc, o, e = run(shlex.join(maspsx), inp=REPRO_S)
    say(f"[{tag}] maspsx on the 7-line input:", " ; ".join(insns(o.splitlines())) or e.strip()[-300:])
    for name, c in REPRO_C.items():
        p = TMP / f"{name}.c"
        p.write_text(c)
        s1, s2 = cc1_and_maspsx(str(p), extra=())
        show(f"[{tag}] {name} cc1", s1, name)
        show(f"[{tag}] {name} maspsx", s2, name)


# ---- 1. F246 --------------------------------------------------------------------------------------
def f246(tag):
    say(f"[{tag}] F246 committed body:", diffline("Shl_append_beam_segments"))
    doc = pathlib.Path("docs/hard/hard-m7-fnlstage11-variants.md").read_text()
    m = re.search(r"### separate-loop-endpoints\n.*?```diff\n(.*?)```", doc, re.S)
    (TMP / "f246.diff").write_text(m.group(1))
    rc, o, e = run(f"git apply -p0 --recount {TMP}/f246.diff || patch -p0 -F3 < {TMP}/f246.diff")
    say(f"[{tag}] variant applied rc={rc}", (o + e).strip()[-200:])
    say(f"[{tag}] F246 separate-loop-endpoints:", diffline("Shl_append_beam_segments"))
    s1, s2 = cc1_and_maspsx(F246_SRC)
    (TMP / f"f246-{tag}-cc1.s").write_text(s1)
    (TMP / f"f246-{tag}-maspsx.s").write_text(s2)
    show(f"[{tag}] F246 cc1", s1, "Shl_append_beam_segments")
    show(f"[{tag}] F246 maspsx", s2, "Shl_append_beam_segments")
    restore(F246_SRC)


# ---- 2. F107 --------------------------------------------------------------------------------------
LOOP = """    do {{
        rec -= 0x560;
        n--;
        if (rec[0] & 2)
            Model_draw_jointed_unflagged(rec);
    }} while (n != 0);
"""
F107 = {
    "endptr-memmap": ("", "    u8 *rec;\n    s32 n;\n\n    n = 4;\n    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END);\n"
                      + LOOP.format() + "    n = 16;\n    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END);\n" + LOOP.format()),
    "endptr-memmap-recfirst": ("", "    u8 *rec;\n    s32 n;\n\n    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END);\n    n = 4;\n"
                      + LOOP.format() + "    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END);\n    n = 16;\n" + LOOP.format()),
    "endptr-symbol": ("extern u8 D_800C4B00[];\nextern u8 D_800A4708[];\n",
                      "    u8 *rec;\n    s32 n;\n\n    n = 4;\n    rec = D_800C4B00;\n"
                      + LOOP.format() + "    n = 16;\n    rec = D_800A4708;\n" + LOOP.format()),
    "endptr-memmap-ori-asm": ("", "    u8 *rec;\n    s32 n;\n\n    __asm__(\"ori\\t%0,$0,4\" : \"=r\"(n));\n"
                              "    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END);\n" + LOOP.format()
                              + "    __asm__(\"ori\\t%0,$0,16\" : \"=r\"(n));\n    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END);\n"
                              + LOOP.format()),
}
FUNC107 = "Model_draw_jointed_pools_unflagged"


def li_lines(text):
    return [s for s in insns(func_lines(text, FUNC107)) if s.split()[0] in ("li", "la", "lui", "ori", "addiu")][:8]


def f107(tag, maspsx_extra=()):
    say(f"[{tag}] F107 committed body:", diffline(FUNC107))
    for name, (pre, body) in F107.items():
        sub_body(F107_SRC, FUNC107, body, pre)
        say(f"[{tag}] F107 {name}:", diffline(FUNC107))
        if name.startswith("endptr-memmap"):
            rc, o, e = run(f"{PY} tools/diff.py {FUNC107} --nonmatching --by-name --context 0 2>&1 | tail -n 40")
            for l in o.splitlines():
                say("      |", l)
        s1, s2 = cc1_and_maspsx(F107_SRC, maspsx_extra=maspsx_extra)
        say(f"[{tag}]     cc1   :", " ; ".join(li_lines(s1)))
        say(f"[{tag}]     maspsx:", " ; ".join(li_lines(s2)))
        restore(F107_SRC)


def expand_li_on(on):
    configure.FILE_OVERRIDE_KEYS = {"g", "opt", "absolute_externs"} | ({"maspsx"} if on else set())
    if on:
        c = pathlib.Path("configure.py")
        c.write_text(c.read_text().replace('FILE_OVERRIDE_KEYS = {"g", "opt", "absolute_externs"}',
                                           'FILE_OVERRIDE_KEYS = {"g", "opt", "absolute_externs", "maspsx"}'))
        y = pathlib.Path("config/compilers.yaml")
        old = "src/main/game_8002D004.c: {absolute_externs: [D_800988FC]}"
        assert old in y.read_text()
        y.write_text(y.read_text().replace(old, "src/main/game_8002D004.c: {absolute_externs: [D_800988FC], "
                                                "maspsx: {flags: [--expand-div, --aspsx-version=2.34]}}"))
    else:
        restore("configure.py", "config/compilers.yaml")
    rc, o, e = run("make expected 2>&1 | tail -n 2")
    say(f"make expected after the override toggle ({on}): rc={rc}")


def objfuncs(obj):
    rc, o, e = run(f"mipsel-linux-gnu-objdump -d -r --no-show-raw-insn -z {obj}")
    funcs, cur = {}, None
    for l in o.splitlines():
        m = re.match(r"^[0-9a-f]+ <([^>]+)>:$", l)
        if m and not re.match(r"^(LM\d+|\$L\d+|\.L)", m.group(1)):
            cur = m.group(1)
            funcs[cur] = []
        elif m:
            continue
        elif cur and l.strip():
            funcs[cur].append(re.sub(r"^\s*[0-9a-f]+:\s*", "", l))
    return funcs


def expand_li_cost():
    """game_8002D004.c (the matching build, no NON_MATCHING) at aspsx 2.56 and 2.34 (expand_li): which functions change."""
    comp = comp_for(F107_SRC)
    cpp, cc1, maspsx, asm = configure.cc_stages(comp, comp["g"])
    objs = {}
    for tag, extra in (("plain", []), ("aspsx-2.34", ["--aspsx-version=2.34"])):
        obj = TMP / f"d004-{tag}.o"
        rc, o, e = run(" | ".join(shlex.join(s) for s in ([*cpp, F107_SRC], cc1, [*maspsx, *extra], [*asm, "-o", str(obj)])))
        say(f"aspsx-2.34 cost: build {tag} rc={rc}", e.strip()[-200:])
        objs[tag] = objfuncs(obj)
    a, b = objs["plain"], objs["aspsx-2.34"]
    changed = sorted(f for f in a if a[f] != b.get(f))
    say(f"aspsx-2.34 cost: {len(changed)} of {len(a)} functions of game_8002D004.c change:", ", ".join(changed))


# ---- 3. the candidate maspsx fix ------------------------------------------------------------------
OLD_FIX = """                    if op in load_mnemonics:
                        # allow for $at handling later in the script
                        skip = 0
                        break
"""
NEW_FIX = """                    if op in load_mnemonics:
                        if no_reorder or uses_at(inst):
                            # allow for $at handling later in the script
                            skip = 0
                            break
                        # a load with a small numeric offset is one instruction,
                        # like the small-offset store: ASPSX still spaces the
                        # mult/div two instructions after mflo/mfhi
                        res.extend([inst, "nop  # DEBUG: mflo/mfhi with mult/div/rem and 1 load"])
                        continue
"""


def asm_census():
    """The game's split asm: each mflo/mfhi whose mult/div comes within two instructions, by the middle instruction."""
    counts = {}
    for p in pathlib.Path("asm/us").rglob("*.s"):
        ins = []
        for l in p.read_text(errors="replace").splitlines():
            m = re.match(r"^\s*/\*.*?\*/\s+([a-z][a-z0-9.]*)\s*(.*)$", l)
            if m:
                ins.append((m.group(1), m.group(2)))
        for i, (op, args) in enumerate(ins):
            if op in ("mflo", "mfhi") and len(ins) > i + 3 and ins[i + 1][0] in LOADS and ins[i + 2][0] == "nop" \
                    and ins[i + 3][0] in MULDIV:
                dest = ins[i + 1][1].split(",")[0].strip()
                reads = dest in [a.strip() for a in ins[i + 3][1].split(",")]
                key = "mflo; LOAD; nop; mult (mult reads the load)" if reads else "mflo; LOAD; nop; mult (mult does not read it)"
                counts[key] = counts.get(key, 0) + 1
                if not reads:
                    say("   hilo-only nop:", p.as_posix(), " ; ".join(f"{o} {a}" for o, a in ins[i:i + 4]))
        for i, (op, _) in enumerate(ins):
            if op not in ("mflo", "mfhi"):
                continue
            nxt = [o for o, _ in ins[i + 1:i + 4]]
            if len(nxt) >= 2 and nxt[1] in MULDIV:
                k = "mflo; LOAD; mult" if nxt[0] in LOADS else ("mflo; nop; mult" if nxt[0] == "nop" else "mflo; OTHER; mult")
                counts[k] = counts.get(k, 0) + 1
            if len(nxt) >= 3 and nxt[2] in MULDIV and nxt[1] == "nop":
                mid = "LOAD" if nxt[0] in LOADS else ("nop" if nxt[0] == "nop" else "OTHER")
                k = f"mflo; {mid}; nop; mult"
                counts[k] = counts.get(k, 0) + 1
    say("asm census:", counts)


PART = os.environ.get("TG_PART", "1")
if PART == "1":
    asm_census()
    reproducers("pinned")
    f246("pinned")
    f107("pinned")
    expand_li_on(True)
    f107("aspsx-2.34", maspsx_extra=("--aspsx-version=2.34",))
    expand_li_on(False)
    expand_li_cost()
    orig = MASPSX_INIT.read_text()
    assert OLD_FIX in orig, "fix anchor not found"
    MASPSX_INIT.write_text(orig.replace(OLD_FIX, NEW_FIX))
    reproducers("fixed")
    f246("fixed")
    rc, o, e = run(f"cd tools/maspsx && ../../{PY} -m pytest -q tests 2>&1 | tail -n 5")
    say("maspsx tests with the fix:", o.strip().replace("\n", " | "))
    rc, o, e = run("find src -name '*.c' -exec touch {} + && make check 2>&1 | grep -E 'make check:|error|differ' | tail -n 8")
    say(f"make check with the fix: rc={rc}", o.strip().replace("\n", " | "))
    MASPSX_INIT.write_text(orig)
    say("done")


def words(obj, func):
    """The function's instruction words; a jal keeps its opcode only (its target is a relocation)."""
    rc, o, e = run(f"mipsel-linux-gnu-objdump -d -z {obj}")
    out, on = [], False
    for l in o.splitlines():
        m = re.match(r"^[0-9a-f]+ <([^>]+)>:$", l)
        if m and not re.match(r"^(LM\d+|\$L|\.L)", m.group(1)):
            on = m.group(1) == func
        m = re.match(r"^\s*[0-9a-f]+:\s+([0-9a-f]{8})\s", l)
        if on and m:
            w = int(m.group(1), 16)
            out.append(w & 0xFC000000 if w >> 26 == 3 else w)
    while out and out[-1] == 0:
        out.pop()
    return out


def f107_words():
    target = words("expected/us/main/src/main/game_8002D004.c.o", FUNC107)
    for ver in ("2.56", "2.34"):
        for name in ("endptr-memmap", "endptr-memmap-ori-asm"):
            sub_body(F107_SRC, FUNC107, F107[name][1], F107[name][0])
            comp = comp_for(F107_SRC)
            cpp, cc1, maspsx, asm = configure.cc_stages(comp, comp["g"], (configure.NON_MATCHING_DEFINE,))
            obj = TMP / "w.o"
            rc, o, e = run(" | ".join(shlex.join(s) for s in (
                [*cpp, F107_SRC], cc1, [*maspsx, f"--aspsx-version={ver}"], [*asm, "-o", str(obj)])))
            restore(F107_SRC)
            ours = words(obj, FUNC107)
            off = [i * 4 for i, (x, y) in enumerate(zip(target, ours)) if x != y]
            say(f"F107 words {name} aspsx {ver}: rc={rc} {len(ours)}/{len(target)} words, {len(off)} differ at", [hex(x) for x in off])


def fix_impact():
    """Every NON_MATCHING body in the tree through the pinned and the fixed maspsx: the functions whose output differs."""
    from concurrent.futures import ThreadPoolExecutor
    fixed = TMP / "maspsx-fixed"
    run(f"cp -r tools/maspsx {fixed}")
    f = fixed / "maspsx/__init__.py"
    assert OLD_FIX in f.read_text()
    f.write_text(f.read_text().replace(OLD_FIX, NEW_FIX))
    files = [str(x) for d in ("src/main", "src/ovl") for x in sorted(pathlib.Path(d).rglob("*.c"))]

    def one(src):
        comp = comp_for(src)
        comp = {k: v for k, v in comp.items() if k != "absolute_externs"}
        cpp, cc1, maspsx, _ = configure.cc_stages(comp, comp["g"], (configure.NON_MATCHING_DEFINE,))
        rc, s1, e = run(" | ".join(shlex.join(s) for s in ([*cpp, src], cc1)))
        if rc:
            return src, None, e.strip()[-120:]
        alt = [x.replace("tools/maspsx/maspsx.py", str(fixed / "maspsx.py")) for x in maspsx]
        r1, a, e1 = run(shlex.join(maspsx), inp=s1)
        r2, b, e2 = run(shlex.join(alt), inp=s1)
        if r1 or r2:
            return src, None, (e1 + e2).strip()[-120:]
        names = re.findall(r"^\s*\.ent\s+(\w+)", s1, re.M)
        if insns(a.splitlines()) == insns(b.splitlines()):
            return src, [], len(names)
        return src, [n for n in names if insns(func_lines(a, n)) != insns(func_lines(b, n))], len(names)

    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(one, files))
    say(f"fix impact: {len(res)} files, {sum(r[2] for r in res if r[1] is not None)} compiled functions, "
        f"{sum(r[1] is None for r in res)} files failed")
    for src, names, info in res:
        if names is None:
            say("   failed:", src, info)
        elif names:
            say("   changed:", src, names)


if PART == "2":
    f107_words()
    fix_impact()
    orig = MASPSX_INIT.read_text()
    MASPSX_INIT.write_text(orig.replace(OLD_FIX, NEW_FIX))
    rc, o, e = run(f"{PY} tools/diff.py Shl_append_beam_segments --nonmatching --by-name --context 0 2>&1 | tail -n 20")
    for l in o.splitlines():
        say("  F246 fixed |", l)
if PART == "fix":  # leaves the candidate fix in the clone, for a permuter run
    orig = MASPSX_INIT.read_text()
    assert OLD_FIX in orig
    MASPSX_INIT.write_text(orig.replace(OLD_FIX, NEW_FIX))
    say("fix applied")
# tg-script-end
```
