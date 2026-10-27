#!/usr/bin/env python3
"""The farm side of tools/autodecomp_farm.py: compile and score the m2c drafts of one batch (docs/commands.md).

    adjob.py --run RUNDIR --tool TOOLDIR bNNN

Shipped into the run folder as `adjob.py` (no game code in this file) and started by `adjob.sh bNNN` with the farm's `.venv` python. RUNDIR holds, staged
by autodecomp_farm.py: `in/bNNN.txt` (one draft key per line), per key `in/KEY.i` (the unit's preprocessed C with the draft spliced in, between the two
marker declarations `__ad_begin__` / `__ad_end__`) and `in/KEY.json` (function, unit, the unit's compile stages, the expected object's name), `obj/*.o` (the
expected objects) and `tree/` (the files of tools/diff.py's scoring: diff.py, reloc_resolve.py, asm-differ, diff_settings.py) and `pylib/` (colorama, watchdog: asm-differ's imports). TOOLDIR is the game-free
toolchain folder (`bin/gcc-*/cc1`, `tools/maspsx`, `.venv`).

Per key: compile the draft with the unit's own stages (cpp ran before the upload); if that fails, ONE repair pass over the draft only (between the markers):
m2c's `?` types become `s32`, a `void *X` (or scalar pointer) read as `X->unkOFF` becomes a pointer to a throwaway struct (widths from the asm), `M2C_ERROR` lines go, an undeclared name gets a declaration (`s32 NAME();` when the draft calls it, else `extern s32 NAME;`);
then compile again. A draft that compiles is scored by `diff.diff_function` (the same score and differing lines as `tools/diff.py`, symbols compared by
name). The result is `res/KEY.out` (one JSON object; for a draft that compiled only after the repair it also carries `draft`, the repaired text that was compiled and scored, and `repair_error`, the `undeclared` lines the repair read: the farm re-derives the repair from the raw block and publishes a near-miss only if it agrees), `res/KEY.meta` (`rc=0 secs=MS node=NODE`). A key that has its `.meta` is skipped (a job run again).
"""
import argparse
import contextlib
import io
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

BEGIN, END = "__ad_begin__", "__ad_end__"
COMPILE_TIMEOUT = 180
KEY_RE = re.compile(r"^[A-Za-z0-9_]{1,80}$")
SCALAR_PTR = r"\b(?:void|[su](?:8|16|32))"          # the pointee types m2c gives a pointer whose struct it does not know (`X->unkOFF` on them is an error)
UNDECLARED_RE = re.compile(r"[`'‘]?([A-Za-z_][A-Za-z0-9_]*)['’]? undeclared")
REPAIR_ERROR_CAP = 20000      # the part of the first compile error that a repair reads (its `undeclared` lines), returned with a repaired draft
DRAFT_CAP = 400000            # the repaired draft is returned with the result; a larger one is not (the farm then publishes no near-miss for it)


def split_draft(text):
    """(before, draft, after) around the marker declarations (the markers stay in `before` / `after`), or None if either is missing."""
    b = re.search(rf"^[^\n]*\b{BEGIN}\b[^\n]*\n", text, re.M)
    e = re.search(rf"^[^\n]*\b{END}\b[^\n]*\n", text, re.M)
    if not b or not e or e.start() < b.end():
        return None
    return text[:b.end()], text[b.end():e.start()], text[e.start():]


def synth_structs(draft, fields):
    """`draft` with a throwaway struct for every `void *X` (or `u8 *`, `s16 *`, ... scalar pointer) that the draft reads as `X->unkOFF` (m2c's form for a pointer of unknown type): the struct has a field per
    offset used, `unkOFF` as m2c spelled it, the width and signedness the function's own loads and stores show (`fields`: {offset: [width, 's'|'u']}, from the asm; s32 where
    the asm shows none; narrowed where the offset is misaligned or the next field is too near), padding between. A pointer-typed use (`X->unkA->unkB`) stays an error."""
    uses = {}
    for m in re.finditer(r"\b([A-Za-z_]\w*)->unk([0-9A-Fa-f]+)\b(?!\s*->)", draft):
        uses.setdefault(m.group(1), {})[int(m.group(2), 16)] = "unk" + m.group(2)
    out = []
    for name, offs in sorted(uses.items()):
        if not re.search(rf"{SCALAR_PTR}\s*\*\s*{re.escape(name)}\b", draft):
            continue
        body, pos = [], 0
        order = sorted(offs)
        for i, off in enumerate(order):
            w, sg = fields.get(str(off), [4, "s"])
            room = (order[i + 1] - off) if i + 1 < len(order) else 4
            while w > 1 and (off % w or w > room):
                w //= 2
            if off > pos:
                body.append(f"    u8 pad{pos:X}[{off - pos}];")
            body.append(f"    {sg if w < 4 else 's'}{w * 8} {offs[off]};")
            pos = off + w
        out.append((name, f"struct AdS_{name} {{\n" + "\n".join(body) + "\n};\n"))
        draft = re.sub(rf"{SCALAR_PTR}\s*\*\s*{re.escape(name)}\b", f"struct AdS_{name} *{name}", draft)
    return "".join(t for _, t in out) + draft


def repair(draft, error, fields=None):
    """The draft after the one automatic repair pass, or None when the pass changes nothing."""
    new = synth_structs(draft, fields or {})
    new = re.sub(r"(^|[(,;{]\s*|\b(?:extern|static)\s+)\?(?=[\s*])", r"\1s32", new, flags=re.M)
    new = "\n".join(l for l in new.split("\n") if "M2C_ERROR" not in l)
    names = []
    for n in UNDECLARED_RE.findall(error):
        if n not in names and f"{BEGIN}" != n:
            names.append(n)
    decls = []
    for n in names:
        decls.append(f"s32 {n}();" if re.search(rf"\b{re.escape(n)}\s*\(", new) else f"extern s32 {n};")
    if decls:
        new = "\n".join(decls) + "\n" + new
    return None if new == draft else new


def compile_text(text, spec, tool, out):
    """(ok, stderr) of the unit's stages (cc1 | maspsx | as) on the preprocessed `text`, run in the toolchain folder."""
    import shlex
    r = spec["recipe"]
    pipeline = " | ".join(shlex.join(r[k]) for k in ("cc1", "maspsx", "as")) + " -o " + shlex.quote(str(out))
    try:
        p = subprocess.run(["bash", "-o", "pipefail", "-c", pipeline], cwd=tool, input=text.encode("utf-8", "replace"), capture_output=True, timeout=COMPILE_TIMEOUT)
    except subprocess.TimeoutExpired:
        return False, f"timeout after {COMPILE_TIMEOUT} s"
    return p.returncode == 0 and Path(out).is_file(), (p.stderr or p.stdout).decode("utf-8", "replace")


def score_object(run, spec, built):
    """(score, differing lines, size) of the function in `built` against the expected object, by tools/diff.py's own scoring; raises on anything unexpected."""
    tree = Path(run) / "tree"
    sys.path.insert(0, str(Path(run) / "pylib"))          # colorama, watchdog (the farm's venv has neither)
    sys.path.insert(0, str(tree / "tools"))
    sys.path.insert(0, str(tree))
    import importlib.util  # noqa: PLC0415
    mspec = importlib.util.spec_from_file_location("autodecomp_staged_diff", tree / "tools" / "diff.py")      # the staged copy of tools/diff.py, whatever else is called `diff`
    diff = importlib.util.module_from_spec(mspec)
    mspec.loader.exec_module(diff)
    expected = Path(run) / "obj" / spec["object"]
    if spec["func"] not in diff.function_symbols(built):
        return None
    score, n, _, size = diff.diff_function(tree, spec["func"], built, expected, context=0)
    return score, n, size


def process(run, tool, key, work):
    spec = json.loads((Path(run) / "in" / f"{key}.json").read_text())
    text = (Path(run) / "in" / f"{key}.i").read_text(errors="replace")
    res = {"func": spec["func"], "unit": spec["unit"], "compiled": False, "repaired": False, "score": None, "lines": None, "size": None, "error": ""}
    out = Path(work) / f"{key}.o"
    ok, err = compile_text(text, spec, tool, out)
    if not ok:
        parts = split_draft(text)
        fixed = repair(parts[1], err, spec.get("fields")) if parts else None
        if fixed is not None:
            first = err
            ok, err2 = compile_text(parts[0] + fixed + parts[2], spec, tool, out)
            res["repaired"] = True
            if ok:
                err = ""
                if len(fixed) <= DRAFT_CAP:          # the draft that was compiled and is scored: the farm re-derives it from the raw block, with this error, and publishes only if the two agree
                    res["draft"] = fixed
                    res["repair_error"] = "\n".join(l for l in first.splitlines() if UNDECLARED_RE.search(l))[:REPAIR_ERROR_CAP]
            else:
                err = err2
    if not ok:
        res["error"] = err.strip()[-600:]
        return res
    res["compiled"] = True
    said = io.StringIO()
    try:
        with contextlib.redirect_stdout(said), contextlib.redirect_stderr(said):         # asm-differ says why before it exits
            scored = score_object(run, spec, out)
    except BaseException as e:  # noqa: BLE001  (asm-differ ends with SystemExit: this is one function's failure, not the batch's)
        res["error"] = f"score: {type(e).__name__}: {str(e)[:300]} {said.getvalue().strip()[-300:]}"
        return res
    if scored is None:
        res["error"] = "the object has no function of that name"
        return res
    res["score"], res["lines"], size = scored
    res["size"] = list(size) if size else None          # [built, expected] bytes when they differ
    return res


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--run", required=True)
    ap.add_argument("--tool", required=True)
    ap.add_argument("batch")
    a = ap.parse_args(argv)
    if not re.fullmatch(r"b\d{3}", a.batch):
        print(f"adjob: bad batch {a.batch!r}")
        return 2
    run = Path(a.run)
    (run / "res").mkdir(exist_ok=True)
    work = run / "work"
    work.mkdir(exist_ok=True)
    node = os.environ.get("FARM_NODE", "?")
    n = failed = 0
    for key in (run / "in" / f"{a.batch}.txt").read_text().split():
        if not KEY_RE.match(key):
            print("adjob: bad key")
            return 2
        if (run / "res" / f"{key}.meta").exists():
            continue
        t0 = time.monotonic()
        try:
            res = process(run, a.tool, key, work)
        except Exception as e:  # noqa: BLE001
            res = {"func": key, "compiled": False, "error": f"job: {type(e).__name__}: {str(e)[:300]}"}
        ms = int((time.monotonic() - t0) * 1000)
        (run / "res" / f"{key}.out.tmp").write_text(json.dumps(res))
        os.replace(run / "res" / f"{key}.out.tmp", run / "res" / f"{key}.out")
        (run / "res" / f"{key}.meta.tmp").write_text(f"rc=0 secs={ms} node={node}\n")
        os.replace(run / "res" / f"{key}.meta.tmp", run / "res" / f"{key}.meta")
        n += 1
        failed += 0 if res.get("compiled") else 1
        for f in work.glob(f"{key}.*"):
            f.unlink()
    print(f"adjob {a.batch} drafts={n} not_compiled={failed} node={node}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
