#!/usr/bin/env python3
"""Auto-decomp on the compute farm: an m2c draft, a score and a near-miss for every function that is still INCLUDE_ASM (docs/commands.md).

  .venv/bin/python tools/autodecomp_farm.py [--segments main,ovl-stage,ovl-shl,ovl-sup] [--only FUNC[,FUNC...]] [--limit N] [--cutoff 1500]
         [--out DIR] [--nearmiss-dir DIR] [--where nfs|any|local] [--max-jobs 12] [--dry-run] [--no-families] [--no-claims] [--prepare-only]

What it does, with no model in the loop (the first steps of `tools/next.py` -> `tools/decompile.py` -> `ninja && tools/diff.py`, for all of them):
 1. The candidates: `tools/next.py`'s ASM functions of the segments (blocked ones - a rodata layout the C file cannot give - are left out; HARD ones stay in),
    minus the functions that `docs/claims.md` claims (re-read at the start of each run: a function or a C file named in a row that is not `done`), minus family
    members (`tools/families.py`: every family with a MATCHING member is left to `family_apply.py`; of an all-ASM family one member is enough), minus anything
    `tools/decompile.py` refuses (hand-written asm, a function inside a NON_MATCHING group).
 2. Here, in this tree, read-only: `tools/decompile.py FUNC --unit U` (m2c with the unit's context; a few processes at a time, `nice`), the draft spliced into a COPY
    of the unit's text in memory (the tree is never written), preprocessed with the unit's own cpp (`configure.cc_stages`, `-DPERMUTER`: the other functions' INCLUDE_ASM
    expand to nothing). Between two marker declarations the draft is the only part a repair may touch.
 3. On the farm, one-core jobs (`tools/autodecomp_job.py`, built like `functest_farm.py` / `permute_farm.py`: a run folder `ad-<token>` made for this run, results read from the
    side where each job ran, the folder deleted and checked on every exit path, the deadline counted from the job's start): each draft goes through the unit's cc1 | maspsx |
    as (the game-free toolchain folder, hashes compared as `permute_farm.py` does); one automatic repair pass if it does not compile (`?` -> `s32`, `M2C_ERROR` lines out,
    an undeclared name declared); a draft that compiles is scored by `tools/diff.py`'s own `diff_function` against the expected object.
 4. Back here: `DIR/autodecomp-<date>.tsv` (function, unit, bytes, compiles, repaired, score, differing lines, size built/expected, near-miss, error) and, for every
    compiling draft with score <= --cutoff (default 1500), a near-miss (`NEARMISS/.gen/KEY-FUNC/<generation>/{patch,c,score}`, one immutable folder per candidate, `NEARMISS/KEY-FUNC.gen` names the current one; KEY = the unit with `/` as `-`;
    the `.score` line `score=LINES item=UNIT func=FUNC base=REV ...` counts differing lines, as `swarm.sh giveup` writes it; a score 0 draft is a near-miss of 0 lines:
    the feeder's next pass makes it a HIT0 row without a search). A flat `KEY-FUNC.score` the swarm kept with fewer or equal lines is never replaced. A generation is published by one rename of its folder and the pointer by one rename (unique temporary names, a lock per KEY): a reader never sees a mix of two runs. **Reader contract:** when a reader acquires a near-miss it copies `patch`, `c` and `score` out of the generation folder (`acquire_nearmiss` is the reference reader) and uses only the copies: a generation is deleted GEN_GRACE after it is retired, so a path held longer than that (a reader that parks, a long review) would find nothing.
    The feeder (`.team/swarm-next/permfeed.sh`) only takes units of the shape `stNN|shl_NN|support/text...` and `main/NAME`; other units appear in the table, not in NEARMISS.

Where files go: DIR (default `<swarm work dir>/autodecomp`, `$SWARM_WORKDIR` or `~/MML1/.team/swarm/work`) and NEARMISS (default `<work dir>/nearmiss`) are outside the repo, like
`permfarm.sh`'s files; nothing is committed and nothing in any checkout is written (the unit's text is spliced in memory). Only the game-free toolchain folder and the
run folder (the preprocessed drafts, the expected objects: game-derived, on the farm share only, deleted at the end) are on the farm.

The farm's quota is shared (the feeder takes 12 cores): `--max-jobs` (default 12) one-core jobs, no more at once. `--where any` (the node chris-box, outside the quota) also stages the run
folder and the toolchain there. Exit 0 done (the table is written), 2 a setup or farm error (no table), 130 cancelled with the cleanup confirmed.
`--dry-run` prepares the drafts and the run folder's file list but touches neither the farm nor the near-miss folder; `--prepare-only` stops after step 2 (counts of drafts).
"""
import argparse
import concurrent.futures
import datetime
import fcntl
import json
import os
import re
import secrets
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import autodecomp_job as job  # noqa: E402
import functest_farm as ff  # noqa: E402
import permute_farm as pf  # noqa: E402

BEGIN, END = "__ad_begin__", "__ad_end__"
SEGMENTS = ("main", "ovl-stage", "ovl-shl", "ovl-sup")
KEY_PREFIX = "mml-ad-"
RUN_RE = re.compile(r"^ad-[0-9a-f]{16}$")
ITEM_RE = re.compile(r"^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/text(_[0-9A-F]{8})?$")   # the units whose near-miss the feeder accepts: permfarm.sh's valid_item allows main/ units too, but its near-miss check wants a patch of src/ovl/UNIT.c (21:12-21:21 REJECTs)
FUNC_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]{0,63}$")
EST_SECS = 8.0                      # estimated farm seconds per draft (compile, repair, score)
DEFAULT_CUTOFF = 1500
DECOMP_JOBS = 8
SCORE_FILES = ("tools/diff.py", "tools/reloc_resolve.py", "tools/asm-differ/diff.py", "diff_settings.py")
PY_PACKAGES = ("colorama", "watchdog")      # asm-differ's imports that the farm's venv lacks: pure Python, staged from this tree's venv into pylib/ (the job puts it on sys.path)
ADJOB = r'''#!/bin/bash
# generated by tools/autodecomp_farm.py: runs one batch of drafts (no game data in this file)
set -u
batch=${1:-}
case $batch in b[0-9][0-9][0-9]) ;; *) echo "adjob: bad batch '$batch'"; exit 2;; esac
. ./env.sh      # AD_TOOL
[ -x "$AD_TOOL/.venv/bin/python" ] || { echo "adjob: no toolchain $AD_TOOL"; exit 2; }
mkdir -p res
exec "$AD_TOOL/.venv/bin/python" "$(pwd -P)/adjob.py" --run "$(pwd -P)" --tool "$AD_TOOL" "$batch"
'''


class AdError(Exception):
    pass


# ---- the candidates ---------------------------------------------------------------------------------------------------------------------
def parse_claims(text):
    """(names, scoped, paths) from docs/claims.md: the functions (bare, or `unit:func` scoped to the link unit) and C files named in a row whose state does not start with
    `done` / `not claimed`. A whole file in a claim keeps all its functions out."""
    names, scoped, paths = set(), set(), set()
    for line in text.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if not line.lstrip().startswith("|") or len(cells) < 3 or set(cells[0]) <= {"-", " "} or cells[0] == "lane":
            continue
        state = cells[-1].lower()
        if state.startswith(("done", "not claimed", "dropped", "released")):
            continue
        for tok in re.findall(r"`([^`]+)`", " ".join(cells[1:-1])):
            m = re.fullmatch(r"(?:([a-z0-9_]+):)?(func_[0-9A-Fa-f]{8}|[A-Za-z_][A-Za-z0-9_]*)", tok)
            if tok.startswith("src/") and tok.endswith(".c"):
                paths.add(tok)
            elif m and m.group(2).startswith("func_") or (m and m.group(1)):
                (scoped.add((m.group(1), m.group(2))) if m.group(1) else names.add(m.group(2)))
    return names, scoped, paths


def is_claimed(cand, source, claims):
    names, scoped, paths = claims
    link = cand["unit"].split("/")[0]
    # `src/ovl/stNN/text.c` claimed: the overlay's split files `text_XXXXXXXX.c` are the same stage code (st00 was split after the claim was written)
    siblings = any(p.endswith("/text.c") and source.startswith(p[:-len(".c")] + "_") for p in paths)
    return cand["function"] in names or (link, cand["function"]) in scoped or source in paths or siblings


def family_skips(cands, fams):
    """{(link unit, function)} left out because of their family: all targets of an `apply` family (a MATCHING member exists: family_apply.py copies it), all but the first
    candidate of a `match` family (all ASM)."""
    have = {(c["unit"].split("/")[0], c["function"]) for c in cands}
    skip = set()
    for fam in fams:
        if fam.get("cls") not in ("apply", "match"):
            continue
        mine = [(m["unit"], m["name"]) for m in fam["targets"] if (m["unit"], m["name"]) in have]
        for k, item in enumerate(sorted(mine)):
            if fam["cls"] == "apply" or k > 0:
                skip.add(item)
    return skip


def load_candidates(root, segments, only=None):
    import next as nx
    out = []
    for seg in segments:
        ranked, _ = nx.run(root, seg, 10 ** 6, include_blocked=False, use_dupes=False)
        out += [nx.as_dict(c) for c in ranked]
    if only:
        out = [c for c in out if c["function"] in only]
    return out


def load_families():
    import dupes
    import families as fm
    blobs, _ = dupes.gather_blobs("us")
    funcs = dupes.build_functions(blobs)
    return [fm.classify(f) for f in fm.build_families(funcs, fm.scan_sources(ROOT), ROOT, names=fm.unit_names(ROOT))]


# ---- the drafts -------------------------------------------------------------------------------------------------------------------------
def run_decompile(root, func, unit):
    """(block text, None) from tools/decompile.py, or (None, reason). The tool prints m2c's C and writes nothing without --write."""
    py = Path(root) / ".venv/bin/python"
    py = str(py) if py.exists() else sys.executable
    p = subprocess.run(["nice", "-n", "10", py, str(Path(root) / "tools/decompile.py"), func, "--unit", unit], cwd=root, capture_output=True, text=True, timeout=600)
    if p.returncode != 0:
        return None, (p.stderr.strip().splitlines() or ["decompile failed"])[-1][:200]
    return p.stdout, None


def splice(text, idx_line, block, begin=BEGIN, end=END):
    """`text` (the unit's source) with the INCLUDE_ASM line `idx_line` replaced by marker, draft, marker."""
    lines = text.split("\n")
    new = [f"extern int {begin};"] + block.rstrip("\n").split("\n") + [f"extern int {end};"]
    return "\n".join(lines[:idx_line] + new + lines[idx_line + 1:])


def preprocess(root, unit, source, text, scratch, key, cpp_root=None):
    """(preprocessed text, recipe, g) for the spliced unit text: the unit's cpp in `cpp_root` (default `root`: the text's own tree, whose headers go with it), quote includes still
    found in the source's own folder."""
    cpp_root = cpp_root or root
    import configure
    import m2ctx
    comp = m2ctx.unit_compiler(unit, "us", source)
    g = comp["g"]
    cpp, cc1, maspsx, assembler = configure.cc_stages(comp, g, ("-DPERMUTER",))
    path = Path(scratch) / f"{key}.c"
    path.write_text(text)
    p = subprocess.run([*cpp, "-iquote", str(Path(cpp_root) / Path(source).parent), str(path)], cwd=cpp_root, capture_output=True, text=True)
    if p.returncode != 0:
        raise AdError("cpp: " + (p.stderr.strip().splitlines() or ["failed"])[-1][:200])
    return p.stdout, {"cc1": cc1, "maspsx": maspsx, "as": assembler}, g


MEM_RE = re.compile(r"^\s*(lb|lbu|lh|lhu|lw|sb|sh|sw)\s+\$\w+,\s*(-?(?:0x[0-9a-fA-F]+|\d+))\(\$\w+\)", re.M)
MEM_WIDTH = {"lb": (1, "s"), "lbu": (1, "u"), "lh": (2, "s"), "lhu": (2, "u"), "lw": (4, "s"), "sb": (1, "u"), "sh": (2, "u"), "sw": (4, "s")}


def mem_widths(asm_text):
    """{offset (decimal string): [width, 's'|'u']} from the loads and stores of a function's asm, any base register (the repair pass sizes the fields of a throwaway struct with
    it). An offset used with several widths gets the widest, a load's signedness over a store's guess."""
    out = {}
    for op, off in MEM_RE.findall(asm_text):
        w, sg = MEM_WIDTH[op]
        o = int(off, 16) if "x" in off.lower() else int(off)
        if o < 0:
            continue
        old = out.get(str(o))
        if old is None or w > old[0] or (w == old[0] and op.startswith("l")):
            out[str(o)] = [w, sg]
    return out


DECL_RE = re.compile(r"^(?:extern\s+|static\s+)?(?:const\s+)?[A-Za-z_][\w ]*?[\s*]+(\w+)\s*(?:\[[^\]]*\]\s*)*(?:\(.*\)\s*)?;\s*$")      # a column-0 declaration or prototype: the name it declares


def drop_known_decls(block, pre):
    """`block` (an m2c draft) without the declaration and prototype lines for names that the unit already declares before the draft (`pre`: the preprocessed unit up to the
    first marker). The unit's declaration stands (a different one is a `conflicting types` error to the compiler and a CONFLICT to the feeder's splice); m2c's guess is
    no better than what the project knows."""
    known = {m.group(1) for m in (DECL_RE.match(l) for l in pre.split("\n")) if m}
    return "\n".join(l for l in block.split("\n") if not ((m := DECL_RE.match(l)) and m.group(1) in known))


TYPE_WORDS = {"struct", "union", "enum", "unsigned", "signed", "long", "short", "const", "volatile"}


def split_param(text):
    """(type text, name or None) of one parameter of a prototype or definition: the last word is the name unless it is the type's only word, or follows a word that cannot end a type."""
    t = text.strip()
    m = re.match(r"^(.*?)(\w+)$", t)
    if not m or not m.group(1).strip() or m.group(1).split()[-1] in TYPE_WORDS:
        return t, None
    return m.group(1).rstrip(), m.group(2)


def adopt_prototype(block, func, pre):
    """`block` (an m2c draft) with the header of `func`'s definition rewritten to the return and parameter types of the function's own prototype in `pre` (the preprocessed unit up
    to the first marker), the draft's parameter names kept by position. m2c guesses the signature from the asm; a header prototype is what the project already knows, and a
    different one is a `conflicting types` error. Unchanged when there is no prototype, the counts differ, or either is not plain (a function-pointer parameter, `...`, an array)."""
    proto = None
    for l in pre.split("\n"):
        m = re.match(rf"^(?:extern\s+)?(?P<ret>[A-Za-z_][\w ]*?[\s*]+){re.escape(func)}\s*\((?P<params>[^()]*)\)\s*;\s*$", l)
        if m:
            proto = m
            break
    d = re.search(rf"^(?P<ret>[A-Za-z_][\w ]*?[\s*]+){re.escape(func)}\s*\((?P<params>[^()]*)\)\s*\{{", block, re.M)
    if not proto or not d:
        return block
    pp, dp = [x.strip() for x in proto.group("params").split(",")], [x.strip() for x in d.group("params").split(",")]
    pp, dp = [x for x in pp if x and x != "void"], [x for x in dp if x and x != "void"]
    if len(pp) != len(dp) or any(("..." in x or "[" in x) for x in pp + dp):
        return block
    out = []
    for i, (pt, dt) in enumerate(zip(pp, dp)):
        ptype, _pname = split_param(pt)
        _dtype, dname = split_param(dt)
        out.append(f"{ptype}{'' if ptype.endswith('*') else ' '}{dname or f'arg{i}'}")
    ret = proto.group("ret").rstrip()
    head = f"{ret}{'' if ret.endswith('*') else ' '}{func}({', '.join(out) or 'void'}) {{"
    return block[:d.start()] + head + block[d.end():]


def make_patch(source, old, new):
    import difflib
    return "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True), f"a/{source}", f"b/{source}", n=3))


def draft_text(text, idx, block):
    """`text` (the unit's source) with the INCLUDE_ASM line `idx` replaced by `block`: the text the near-miss patch produces."""
    orig = text.split("\n")
    return "\n".join(orig[:idx] + block.rstrip("\n").split("\n") + orig[idx + 1:]) + ("\n" if text.endswith("\n") else "")


def prepare_one(root, cand, scratch, key, text_of, cpp_root=None):
    """Everything one draft needs: dict(key, func, unit, source, block, patch, pre, recipe, object) or a dict with `skip` = the reason."""
    import decompile
    func, unit = cand["function"], cand["unit"]
    try:
        u = decompile.diff.resolve(root, func, unit)
    except decompile.diff.DiffError as e:
        return {"skip": f"no unit: {e}"}
    source = u["source"]
    try:
        text = text_of(source)
    except OSError as e:
        return {"skip": f"no source: {e.filename or source}"[:200]}
    try:
        idx, _folder = decompile.locate(text, func, source)
    except decompile.DecompError as e:
        return {"skip": str(e)[:200]}
    try:
        fields = mem_widths(decompile.asm_inputs(root, _folder, func)[0].read_text())
    except Exception:  # noqa: BLE001  (the widths only size a repair; without them every field is s32)
        fields = {}
    block, why = run_decompile(root, func, unit)
    if block is None:
        return {"skip": why}
    try:
        pre, recipe, g = preprocess(root, unit, source, splice(text, idx, block), scratch, key, cpp_root)
        known = drop_known_decls(block, pre.split(BEGIN)[0])
        known = adopt_prototype(known, func, pre.split(BEGIN)[0])
        if known != block:      # the unit's own declarations and the function's own prototype stand: preprocess again without the draft's
            block = known
            pre, recipe, g = preprocess(root, unit, source, splice(text, idx, block), scratch, key, cpp_root)
    except Exception as e:  # noqa: BLE001  (a unit that does not preprocess is one function's reason)
        return {"skip": f"{type(e).__name__}: {str(e)[:160]}"}
    return {"key": key, "func": func, "unit": unit, "source": source, "block": block, "patch": make_patch(source, text, draft_text(text, idx, block)),
            "pre": pre, "recipe": recipe, "object": Path(u["target"]).as_posix(), "g": g, "fields": fields, "text": text, "idx": idx, "cpp_root": cpp_root}


# ---- near-misses ------------------------------------------------------------------------------------------------------------------------
def nearmiss_key(unit, func):
    return f"{unit.replace('/', '-')}-{func}"


def tokens(text):
    """The words of preprocessed `text` without its linemarkers (`# N "file"`): what two preprocessings of the same code agree on, whatever their line breaks."""
    return [w for l in text.split("\n") if not l.lstrip().startswith("#") for w in l.split()]


def patch_applies(source, text, patch, expected):
    """True when `patch` applied to `text` (as `source`, `patch -p1`) gives exactly `expected`: the near-miss patch is the one the feeder's splice will apply."""
    with tempfile.TemporaryDirectory(prefix="autodecomp-patch-") as t:
        f = Path(t) / source
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_bytes(text.encode("utf-8", "surrogateescape"))
        p = subprocess.run(["patch", "-p1", "-s", "-d", t], input=patch.encode("utf-8", "surrogateescape"), capture_output=True)
        return p.returncode == 0 and f.read_bytes() == expected.encode("utf-8", "surrogateescape")


def nearmiss_draft(root, d, res, scratch):
    """(draft dict for write_nearmiss, None) or (None, why not): the near-miss is the draft that was compiled and scored. A draft that compiled as it was is `d` itself; one the job repaired
    is the repair done again here on the raw block (the job returns its error and its repaired text, the preprocessed one), preprocessed, and published only if its text between the
    markers is the one the job compiled and the unit around it is the one it was given; its patch is built from that block and checked by applying it."""
    block = d["block"]
    if res.get("repaired"):
        if res.get("draft") is None or res.get("repair_error") is None:
            return None, "the job did not return the repaired draft"
        block = job.repair(d["block"], res["repair_error"], d.get("fields"))
        if block is None:
            return None, "the repair changes nothing in the draft"
        try:
            pre = preprocess(root, d["unit"], d["source"], splice(d["text"], d["idx"], block), scratch, d["key"] + "r", d.get("cpp_root"))[0]
        except Exception as e:  # noqa: BLE001
            return None, f"the repaired draft does not preprocess: {type(e).__name__}: {str(e)[:100]}"
        mine, was = job.split_draft(pre), job.split_draft(d["pre"])
        if not mine or not was or tokens(mine[1]) != tokens(res["draft"]) or tokens(mine[0]) != tokens(was[0]) or tokens(mine[2]) != tokens(was[2]):
            return None, "the repaired draft is not the one the job compiled"
    patch = make_patch(d["source"], d["text"], draft_text(d["text"], d["idx"], block))
    if not patch_applies(d["source"], d["text"], patch, draft_text(d["text"], d["idx"], block)):
        return None, "the patch does not apply to the unit"
    return {**d, "block": block, "patch": patch}, None


GEN_KEEP = 3          # generations of one near-miss that are always kept (the newest)
GEN_GRACE = 86400     # s: an older generation is deleted only after this long, so a reader that took its path a while ago still finds the files


def nearmiss_generation(nm_dir, k):
    """The folder of KEY `k`'s current generation (it holds `patch`, `c`, `score`, never changed after publication), or None. Reading it is only the first half of a reader's job: it reads
    `NEARMISS/KEY.gen` (one line, the generation's name), then COPIES `patch`, `c` and `score` out of `NEARMISS/.gen/KEY/<name>/` when it acquires the near-miss and uses only the copies
    (the folder is deleted GEN_GRACE after its retirement, however long the reader keeps working); `acquire_nearmiss` does exactly that."""
    try:
        gid = (Path(nm_dir) / f"{k}.gen").read_text().strip()
    except OSError:
        return None
    g = Path(nm_dir) / ".gen" / k / gid
    return g if re.fullmatch(r"[0-9]{20}-[0-9a-f]{8}", gid) and g.is_dir() else None


def acquire_nearmiss(nm_dir, k, dest):
    """The reference reader: copy KEY `k`'s current `patch`, `c` and `score` into the folder `dest` and return {name: path of the copy}, or None when there is no (complete) near-miss.
    The caller uses only the returned copies, never a path under `NEARMISS/.gen/`. The pointer is read once per try; a try that finds its generation gone or incomplete (a new
    one was published and an older one pruned between the two steps) reads the pointer again, three tries at most."""
    dest = Path(dest)
    for _ in range(3):
        g = nearmiss_generation(nm_dir, k)
        if g is None:
            return None
        dest.mkdir(parents=True, exist_ok=True)
        try:
            copies = {}
            for name in ("patch", "c", "score"):
                shutil.copyfile(g / name, dest / name)
                copies[name] = dest / name
            return copies
        except OSError:
            continue
    return None


def prune_generations(gens, now=None):
    """Retire the generations of one near-miss that left the newest GEN_KEEP (a `.retired` file in the folder records when, the first time it is seen outside them), and delete a retired one
    GEN_GRACE after that, not after its creation: a generation that was current for a long time stays readable for the whole grace once a newer one replaces it. Also deletes abandoned
    `.tmp-*` folders older than GEN_GRACE."""
    now = time.time() if now is None else now
    done = sorted((g for g in gens.iterdir() if g.is_dir() and not g.name.startswith(".")), key=lambda g: g.name)
    for g in done[:-GEN_KEEP]:
        mark = g / ".retired"
        try:
            if not mark.exists():
                mark.touch()
                os.utime(mark, (now, now))
            elif now - mark.stat().st_mtime > GEN_GRACE:
                shutil.rmtree(g, ignore_errors=True)
        except OSError:
            pass
    for g in gens.iterdir():
        try:
            if g.is_dir() and g.name.startswith(".tmp-") and now - g.stat().st_mtime > GEN_GRACE:
                shutil.rmtree(g, ignore_errors=True)
        except OSError:
            pass


def write_nearmiss(nm_dir, d, lines, base, date):
    """Publish the near-miss of one function as a new immutable generation `NEARMISS/.gen/KEY/<name>/{patch,c,score}` (written under a unique temporary folder, renamed once), then
    point `NEARMISS/KEY.gen` at it (a unique temporary file, renamed once): a reader that follows `KEY.gen` sees one candidate's files, never a mix of two, and the files it was given never change.
    Two writers of one KEY take a lock, so the decision below and the publication are one step. Unless the swarm kept a flat `KEY.score` with as few lines or fewer. Returns 'written', 'kept' or 'skipped: why'."""
    if not ITEM_RE.match(d["unit"]):
        return f"skipped: unit {d['unit']} is not one the feeder takes"
    if not FUNC_RE.match(d["func"]) or not re.search(rf'^-INCLUDE_ASM\("[^"]*", {re.escape(d["func"])}\);', d["patch"], re.M):
        return "skipped: the patch is not the conversion of the function"
    k = nearmiss_key(d["unit"], d["func"])
    nm = Path(nm_dir)
    gens = nm / ".gen" / k
    gens.mkdir(parents=True, exist_ok=True)
    with open(nm / ".gen" / f"{k}.lock", "a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        old = None
        try:
            txt = (nm / f"{k}.score").read_text()
            m = re.match(r"score=(\d+) ", txt)
            old = int(m.group(1)) if m and " tree=autodecomp " not in txt else None      # a flat file of this tool's own (an older layout) does not count: the swarm's does
        except OSError:
            pass
        if old is not None and old <= lines:
            return "kept"
        tmp = Path(tempfile.mkdtemp(prefix=".tmp-", dir=gens))
        (tmp / "patch").write_text(d["patch"])
        (tmp / "c").write_text(d["block"])
        (tmp / "score").write_text(f"score={lines} item={d['unit']} func={d['func']} base={base} tree=autodecomp at={date}\n")
        gid = f"{time.time_ns():020d}-{secrets.token_hex(4)}"
        os.rename(tmp, gens / gid)
        fd, mtmp = tempfile.mkstemp(prefix=f".{k}.gen.", suffix=".tmp", dir=nm)
        with os.fdopen(fd, "w") as f:
            f.write(gid + "\n")
        os.replace(mtmp, nm / f"{k}.gen")
        prune_generations(gens)
    return "written"


# ---- the farm run -----------------------------------------------------------------------------------------------------------------------
class AdRun(ff.Run):
    """A run of draft batches. Reuses functest_farm.Run's run folder, submit-by-map, wait, per-side result reading and cleanup, and permute_farm.Run's toolchain checks."""
    check_tools = pf.Run.check_tools
    setup_node = pf.Run.setup_node
    ensure_node_tools = pf.Run.ensure_node_tools
    pin_container = pf.Run.pin_container

    def __init__(self, a, rem, sig, drafts, out=None, tag=""):
        super().__init__(a, rem, sig, sorted(drafts), None, "-", "ad", {}, None, {}, out, tag=tag)
        self.drafts = drafts
        self.name = f"ad-{self.token}"
        self.cwd = f"{a.runs_dir}/{self.name}"
        self.prefix = ff.run_prefix(KEY_PREFIX, self.token, tag)
        self.tmp_tool = None
        self.refs = []                      # (remote, path) of the reference files this run wrote for the toolchain versions it uses (removed in cleanup)
        self.job_tool = a.tool_dir
        cc1s = sorted({d["recipe"]["cc1"][0] for d in drafts.values()})
        self.files = {"compile.sh": "\n".join(cc1s).encode()}      # what permute_farm's toolchain manifest reads: the cc1 binaries the drafts use

    def say(self, msg):
        print(f"autodecomp_farm: {msg}", file=sys.stderr, flush=True)

    def cleanup(self):
        """ff.Run's cleanup, then the toolchain references this run wrote: only when nothing is left running (a job not confirmed cancelled may still use its versions; its references stop counting after REF_LIVE_MINS)."""
        problems = super().cleanup()
        if not problems:
            for rem, path in self.refs:
                rem.text(f"rm -f -- {ff.q(path)}", timeout=60)
            self.refs = []
        return problems

    def static_files(self, keys):
        files = {"adjob.sh": (ADJOB.encode(), 0o755), "adjob.py": ((ROOT / "tools/autodecomp_job.py").read_bytes(), 0o644),
                 "env.sh": (f"AD_TOOL={shlex.quote(self.job_tool)}\n".encode(), 0o644)}
        for rel in SCORE_FILES:
            files[f"tree/{rel}"] = ((ROOT / rel).read_bytes(), 0o644)
        for name in PY_PACKAGES:
            try:
                mod = __import__(name)
            except ImportError as e:
                raise ff.FarmError(f"asm-differ needs the python package {name}, which this venv lacks ({e}): cannot score on the farm") from e
            top = Path(mod.__file__).parent
            for f in sorted(top.rglob("*.py")):
                if "__pycache__" not in f.parts and "tests" not in f.relative_to(top).parts:
                    files[f"pylib/{name}/{f.relative_to(top).as_posix()}"] = (f.read_bytes(), 0o644)
        objs = {}
        for k in keys:
            d = self.drafts[k]
            files[f"in/{k}.i"] = (d["pre"].encode("utf-8", "replace"), 0o644)
            files[f"in/{k}.json"] = (json.dumps({"func": d["func"], "unit": d["unit"], "recipe": d["recipe"], "object": d["object"].replace("/", "__"), "fields": d.get("fields", {})}).encode(), 0o644)
            objs[d["object"]] = (ROOT / d["object"]).read_bytes()
        for rel, data in objs.items():
            files[f"obj/{rel.replace('/', '__')}"] = (data, 0o644)
        return files

    def stage(self, batches, first_index):
        files = {}
        for i, batch in enumerate(batches):
            files[f"in/b{first_index + i:03d}.txt"] = ("\n".join(batch).encode() + b"\n", 0o644)
            for n in batch:
                self.fn_batch[n] = f"b{first_index + i:03d}"
        if first_index == 1:
            files.update(self.static_files([n for b in batches for n in b]))
        else:                                  # a resubmitted batch: the inputs of its keys went up the first time
            pass
        blob = ff.make_tar(files)
        import gzip
        blob = gzip.compress(blob, 3)
        tmp = Path(os.environ.get("TMPDIR", "/tmp")) / f"autodecomp-farm-{self.token}.tar.gz"
        tmp.write_bytes(blob)
        try:
            for side, rem, cwd, flag in (("farm", self.rem, self.cwd, "created"),) + ((("node", self.node.rem, self.node_cwd, "created_node"),) if self.node else ()):
                if not getattr(self, flag):
                    setattr(self, flag, True)             # before the mkdir: a lost reply still gets its removal
                    rc, out, err = rem.text(f"mkdir -p {ff.q(cwd + '/in')} {ff.q(cwd + '/res')} && cd -- {ff.q(cwd)} && pwd -P")
                    if rc != 0 or out.strip() != cwd:
                        raise ff.FarmError(f"cannot make the run folder {cwd} on {side} (exit {rc}, canonical {out.strip()!r}): {err.strip()[:200]}")
                rc, out, err = rem.text(f"cd {ff.q(cwd)} && tar --no-same-owner -xzf -", stdin_path=tmp, timeout=1800)
                if rc != 0:
                    raise ff.FarmError(f"cannot stage the drafts on {side} (exit {rc}): {err.strip()[:200]}")
        finally:
            tmp.unlink(missing_ok=True)

    def submit(self, ids, mem, tsecs, attempt):
        a = self.a
        key = self.job_key(attempt)
        self.submitting = True
        cmd = f"map -d --key {ff.q(key)} -c 1 -m {mem} -t {int(tsecs)}s --where {self.where}{' --avx2' if a.avx2 else ''} -n mml-ad bash adjob.sh ::: " + " ".join(ids)
        return self.submit_map(cmd, key, ids)

    def submit_map(self, cmd, key, ids):
        """The part of functest_farm.Run.submit after the command is built: the identical command again on a doubtful reply, then the records."""
        reply = None
        for k in range(4):
            rc, out, err = self.rem.farm(self.cwd, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise ff.FarmError(f"`farm map` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            lines = out.strip().splitlines()
            jobs = {}
            for line in lines[1:]:
                m = re.match(r"^([0-9a-z]{6,12})\s+(b\d{3})\s*$", line)
                if m:
                    jobs[m.group(2)] = m.group(1)
            if rc == 0 and lines and re.match(r"^[0-9a-z]{6,12}$", lines[0]) and set(jobs) == set(ids):
                reply = (lines[0], jobs)
                break
            self.say(f"doubtful reply to `farm map` (exit {rc}); sending the identical command again (same key {key})")
            time.sleep(min(2 ** k, 5) * (0 if os.environ.get("AUTODECOMP_FARM_FAST") else 1))
        if reply is None:
            recs = self.rem.records(self.cwd, key)
            by = {re.sub(r".*\[(b\d{3})\]$", r"\1", r.get("name", "")): r["id"] for r in recs}
            if set(by) != set(ids):
                raise ff.FarmError(f"submit of {len(ids)} jobs not confirmed (the farm's records show {len(recs)} for key {key})")
            reply = (recs[0].get("group") or "", by)
        self.groups.append((reply[0], key))
        return reply

    def execute(self):
        """({key: result dict}, jobs, wall seconds); raises FarmError / Cancelled."""
        a = self.a
        t0 = time.monotonic()
        deadline_at = t0 + a.deadline
        self.check_tools()
        self.setup_node()
        keys = sorted(self.drafts)
        est = {k: EST_SECS for k in keys}
        self.est = est
        batches = ff.plan(keys, est, max(1.0, EST_SECS * len(keys) / a.max_jobs), a.max_jobs)
        ids = [f"b{i + 1:03d}" for i in range(len(batches))]
        self.stage(batches, 1)
        tsecs = ff.job_seconds(max(batches, key=len), est, 180, 1 if a.avx2 else ff.DL360_SLOWDOWN) * 2
        group, jobs = self.submit(ids, a.mem, tsecs, 1)
        njobs = len(batches)
        self.say(f"{len(batches)} job(s) submitted (group {group}), {a.mem} each, -t {tsecs}s; waiting")
        self.wait(group, jobs.values(), deadline_at)
        results = self.fetch()
        missing = [k for k in keys if "meta" not in results.get(k, {}) or "out" not in results.get(k, {})]
        if missing:
            a.min_job = 1.0
            # functest_farm's retry_batches gives (again, slow, lost) since m7-ftslow1/2: `again` is (batches, memory) or None, `slow` and
            # `lost` are the time-limit and lost jobs' functions as batches, each planned under --max-jobs on its own. autodecomp has no pinned
            # resubmit: their drafts are planned again together, so the one retry stays within --max-jobs, and go out once at `again`'s
            # memory (a.mem when there is none), as one lost job did before (gate130).
            # (again, slow, lost, start_failures) since m7-ftnode1: start_failures maps a node whose container failed to start to the
            # functions it left without a result; they are resubmitted with the rest (gate 140: the old 3-value call broke on it)
            again, slow, lost, start_failures = self.retry_batches(batches, ids, missing)
            rnames = [k for b in (again[0] if again else []) + list(slow) + list(lost) for k in b] + [k for fns in start_failures.values() for k in fns]
            rbatches = ff.plan(rnames, self.est, a.min_job, a.max_jobs) if rnames else []
            if rbatches:
                rmem = again[1] if again else a.mem
                rids = [f"b{len(batches) + i + 1:03d}" for i in range(len(rbatches))]
                self.stage(rbatches, len(batches) + 1)
                group2, jobs2 = self.submit(rids, rmem, tsecs, 2)
                njobs += len(rbatches)
                self.say(f"resubmitted {len(rbatches)} job(s) once (group {group2}, {rmem})")
                self.wait(group2, jobs2.values(), deadline_at)
                results = self.fetch()
                missing = [k for k in keys if "meta" not in results.get(k, {}) or "out" not in results.get(k, {})]
        if missing:
            raise ff.FarmError("no result for: " + ", ".join(missing[:10]) + (f" ... ({len(missing)})" if len(missing) > 10 else ""))
        self.report_nodes(self.rem.records(self.cwd, self.prefix))
        parsed = {}
        for k in keys:
            try:
                parsed[k] = json.loads(results[k]["out"])
            except ValueError:
                parsed[k] = {"func": self.drafts[k]["func"], "compiled": False, "error": "unreadable result"}
        return parsed, njobs, time.monotonic() - t0


# ---- the table --------------------------------------------------------------------------------------------------------------------------
COLUMNS = ("function", "unit", "bytes", "compiles", "repaired", "score", "lines", "size_built_expected", "nearmiss", "note")


def table_row(cand, d, res, nearmiss):
    size = res.get("size")
    return [cand["function"], cand["unit"], cand.get("bytes", ""), "yes" if res.get("compiled") else "no", "yes" if res.get("repaired") else "no",
            "" if res.get("score") is None else res["score"], "" if res.get("lines") is None else res["lines"], f"{size[0]}/{size[1]}" if size else "",
            nearmiss, (res.get("error") or "").replace("\t", " ").replace("\n", " ")[:160]]


def summarize(rows):
    """Text totals of the table: how many compile, the score buckets, how many went to the feeder."""
    total = len(rows)
    comp = [r for r in rows if r[3] == "yes"]
    scores = [int(r[5]) for r in comp if r[5] != ""]
    buckets = [("0", lambda s: s == 0), ("1-300", lambda s: 0 < s <= 300), ("301-1500", lambda s: 300 < s <= 1500), ("1501-5000", lambda s: 1500 < s <= 5000), (">5000", lambda s: s > 5000)]
    lines = [f"functions in the table: {total}", f"drafts that compile: {len(comp)} ({sum(1 for r in comp if r[4] == 'yes')} after the repair pass)",
             "score buckets (compiling drafts): " + ", ".join(f"{name}: {sum(1 for s in scores if f(s))}" for name, f in buckets),
             f"near-misses written for the feeder: {sum(1 for r in rows if r[8] == 'written')} (kept the swarm's own: {sum(1 for r in rows if r[8] == 'kept')})"]
    return "\n".join(lines)


# ---- the main ---------------------------------------------------------------------------------------------------------------------------
def work_dir():
    return Path(os.environ.get("SWARM_WORKDIR") or Path.home() / "MML1/.team/swarm/work")


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--segments", default=",".join(SEGMENTS), help="tools/next.py segments (default %(default)s)")
    ap.add_argument("--only", default=None, help="comma-separated function names: only these")
    ap.add_argument("--limit", type=int, default=0, help="at most this many functions (smallest first); 0 = all")
    ap.add_argument("--cutoff", type=int, default=DEFAULT_CUTOFF, help="a near-miss for every compiling draft with a score up to this (default %(default)s)")
    ap.add_argument("--out", default=None, help="folder for the table (default <swarm work dir>/autodecomp)")
    ap.add_argument("--nearmiss-dir", default=None, help="the feeder's near-miss folder (default <swarm work dir>/nearmiss)")
    ap.add_argument("--text-source", default=None, help="a checkout whose unit sources the drafts are spliced into and the near-miss patches made against (read only; default this tree); "
                    "point it at the swarm tree (~/MML1-swarm) so a function it has already converted is left out and the patches fit what the feeder splices into; the unit is preprocessed there, with that tree's headers")
    ap.add_argument("--no-families", action="store_true", help="keep family members")
    ap.add_argument("--no-claims", action="store_true", help="ignore docs/claims.md")
    ap.add_argument("--claims", default=None, help="the claims file (default docs/claims.md of this tree)")
    ap.add_argument("--dry-run", action="store_true", help="prepare the drafts, touch neither the farm nor the near-miss folder")
    ap.add_argument("--prepare-only", action="store_true", help="stop after the drafts are prepared (counts)")
    ap.add_argument("--decomp-jobs", type=int, default=DECOMP_JOBS, help="m2c processes at once here (default %(default)s)")
    ap.add_argument("--deadline", type=float, default=21600.0, help="seconds from the jobs' start; then they are cancelled, exit 2 (default %(default)s)")
    ap.add_argument("--queue-wait", type=float, default=21600.0, help="unused (kept for permute_farm's command lines)")
    ap.add_argument("--max-jobs", type=int, default=12, help="one-core jobs at most (default %(default)s: the feeder's share of the quota)")
    ap.add_argument("--mem", default="1G", help="memory per job (default %(default)s)")
    ap.add_argument("--remote", default=ff.REMOTE)
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"))
    ap.add_argument("--runs-dir", default=ff.RUNS_DIR)
    ap.add_argument("--data-dir", default=ff.DATA_DIR)
    ap.add_argument("--tool-dir", default=pf.TOOL_DIR, help="the game-free toolchain folder on the container (default %(default)s)")
    ap.add_argument("--avx2", action="store_true")
    ap.add_argument("--where", choices=ff.WHERE, default="nfs", help="nfs = the lab machines (default), any = also the node chris-box, local = the node only")
    ap.add_argument("--node-host", default=ff.NODE_HOST)
    ap.add_argument("--node-name", default=ff.NODE_NAME)
    ap.add_argument("--node-config", default=ff.NODE_CONFIG)
    ap.add_argument("--node-runs-dir", default=None)
    ap.add_argument("--node-data-dir", default=None)
    ap.add_argument("--node-tool-dir", default=None)
    ap.add_argument("--machine", default=None)
    ap.add_argument("--version", default="us")
    a = ap.parse_args(argv)
    a.min_job = 1.0
    a.ssh = shlex.split(a.ssh)
    a.verbose = False
    if not 0 < a.deadline or not 0 < a.queue_wait or a.deadline + a.queue_wait > pf.MAX_WAIT:      # a run must end well before the toolchain references it wrote count as dead
        ap.error(f"--deadline, --queue-wait: each more than 0, together at most {pf.MAX_WAIT} seconds (2 days)")
    if a.max_jobs < 1 or a.max_jobs > 32 or a.decomp_jobs < 1 or a.decomp_jobs > 16 or a.cutoff < 0:
        ap.error("--max-jobs 1..32, --decomp-jobs 1..16, --cutoff not negative")
    for opt in ("remote", "node_host"):
        if not ff.HOST_RE.match(getattr(a, opt)):
            ap.error(f"--{opt.replace('_', '-')}: expected user@host")
    for opt in ("data_dir", "runs_dir", "tool_dir", "node_data_dir", "node_runs_dir", "node_tool_dir"):
        v = getattr(a, opt)
        if v is not None and (not ff.PATH_RE.match(v) or ".." in v or v.endswith("/") or "//" in v):
            ap.error(f"--{opt.replace('_', '-')} {v[:40]!r}: expected an absolute path of plain names")
    if a.text_source and not Path(a.text_source).is_dir():
        ap.error(f"--text-source {a.text_source[:60]!r}: not a folder")
    if not ff.SIZE_RE.match(a.mem):
        ap.error("--mem: expected a size such as 1G")
    return a


def prepare_all(a, root, say):
    """(cands, drafts {key: dict}, skipped [(cand, reason)]): steps 1 and 2."""
    only = set(a.only.split(",")) if a.only else None
    cands = load_candidates(root, [s for s in a.segments.split(",") if s], only)
    skipped = []
    if not a.no_claims:
        path = Path(a.claims) if a.claims else root / "docs/claims.md"
        claims = parse_claims(path.read_text())
        import diff
        src_of = {u["name"]: u["source"] for u in diff.load_units(root)}
        keep = []
        for c in cands:
            if not only and is_claimed(c, src_of.get(c["unit"], ""), claims):
                skipped.append((c, "claimed in docs/claims.md"))
            else:
                keep.append(c)
        cands = keep
    if not a.no_families and not only:
        skip = family_skips(cands, load_families())
        skipped += [(c, "family member") for c in cands if (c["unit"].split("/")[0], c["function"]) in skip]
        cands = [c for c in cands if (c["unit"].split("/")[0], c["function"]) not in skip]
    cands.sort(key=lambda c: (c["bytes"], c["unit"], c["function"]))
    if a.limit:
        cands = cands[:a.limit]
    say(f"{len(cands)} candidate function(s) ({len(skipped)} left out: claims, families)")
    texts = {}
    text_root = Path(a.text_source) if a.text_source else root

    def text_of(source):
        if source not in texts:
            texts[source] = (text_root / source).read_bytes().decode("utf-8", "surrogateescape")
        return texts[source]

    import tempfile
    drafts, results = {}, {}
    with tempfile.TemporaryDirectory(prefix="autodecomp-") as scratch:
        for source in {diff_source(root, c) for c in cands}:
            if source:
                try:
                    text_of(source)
                except OSError:      # prepare_one reports it
                    pass
        def one(i_c):
            i, c = i_c
            return c, prepare_one(root, c, scratch, f"f{i:04d}", text_of, text_root)
        with concurrent.futures.ThreadPoolExecutor(a.decomp_jobs) as ex:
            for c, d in ex.map(one, list(enumerate(cands, 1))):
                if "skip" in d:
                    skipped.append((c, d["skip"]))
                else:
                    drafts[d["key"]] = {**d, "cand": c}
    say(f"{len(drafts)} draft(s) prepared, {len(skipped)} left out")
    return cands, drafts, skipped


def diff_source(root, c):
    import diff
    try:
        return diff.resolve(root, c["function"], c["unit"])["source"]
    except diff.DiffError:
        return None


def run_farm(a, drafts, say):
    sig_ = ff.Signals()
    code, results, njobs, wall, problems = 2, None, 0, 0.0, []
    tag = ff.servbot_tag()
    try:
        ff.check_tag(KEY_PREFIX, tag)
    except ff.FarmError as e:
        print(f"autodecomp_farm: {e}", file=sys.stderr)
        return 2, None, 0, 0.0
    with sig_:
        rem = ff.Remote(a.ssh, a.remote, sig_, None)
        run = AdRun(a, rem, sig_, drafts, tag=tag)
        try:
            results, njobs, wall = run.execute()
            code = 0
        except ff.Cancelled:
            code = 130
        except ff.FarmError as e:
            print(f"autodecomp_farm: {e}", file=sys.stderr)
            code = 2
        finally:
            problems = run.cleanup()
    for p in problems:
        print(f"autodecomp_farm: cleanup: {p}", file=sys.stderr)
    if problems:
        code = 2
        results = None
    return code, results, njobs, wall


def main(argv=None):
    a = parse(argv)
    root = ROOT

    def say(msg):
        print(f"autodecomp_farm: {msg}", file=sys.stderr, flush=True)

    try:
        cands, drafts, skipped = prepare_all(a, root, say)
    except (AdError, ff.FarmError, OSError) as e:
        print(f"autodecomp_farm: {e}", file=sys.stderr)
        return 2
    reasons = {}
    for c, why in skipped:
        reasons[why.split(":")[0][:60]] = reasons.get(why.split(":")[0][:60], 0) + 1
    if a.prepare_only or a.dry_run or not drafts:
        say("skipped, by reason: " + ", ".join(f"{n} x {r}" for r, n in sorted(reasons.items(), key=lambda x: -x[1])))
        say(f"--prepare-only/--dry-run: {len(drafts)} drafts, nothing sent")
        return 0 if (a.prepare_only or a.dry_run) else 2
    code, results, njobs, wall = run_farm(a, drafts, say)
    if code == 130:
        say("cancelled")
        return 130
    if code != 0 or results is None:
        say("no table (a farm or setup error above)")
        return 2
    base = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, capture_output=True, text=True).stdout.strip()
    date = datetime.datetime.now().strftime("%Y-%m-%dT%H:%M:%S")
    out_dir = Path(a.out) if a.out else work_dir() / "autodecomp"
    nm_dir = Path(a.nearmiss_dir) if a.nearmiss_dir else work_dir() / "nearmiss"
    out_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    with tempfile.TemporaryDirectory(prefix="autodecomp-nm-") as scratch:
        for k in sorted(drafts):
            d, res = drafts[k], results[k]
            note = ""
            if res.get("compiled") and res.get("score") is not None and res["score"] <= a.cutoff:
                shown, why = nearmiss_draft(root, d, res, scratch)          # the draft that was compiled and scored
                note = write_nearmiss(nm_dir, shown, res.get("lines") or 0, base, date) if shown else f"skipped: {why}"
            rows.append(table_row(d["cand"], d, res, note))
    for c, why in skipped:
        rows.append([c["function"], c["unit"], c.get("bytes", ""), "no", "no", "", "", "", "", "left out: " + why[:150]])
    table = out_dir / f"autodecomp-{date[:10]}.tsv"
    table.write_text("\t".join(COLUMNS) + "\n" + "\n".join("\t".join(str(x) for x in r) for r in rows) + "\n")
    summary = summarize([r for r in rows if not str(r[9]).startswith("left out")])
    (out_dir / f"autodecomp-{date[:10]}.txt").write_text(summary + f"\nbase {base}, {njobs} job(s), {wall:.0f} s wall\nleft out, by reason: " + ", ".join(f"{n} x {r}" for r, n in sorted(reasons.items(), key=lambda x: -x[1])) + "\n")
    print(summary)
    say(f"table: {table}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
