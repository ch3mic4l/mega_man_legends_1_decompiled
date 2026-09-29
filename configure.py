#!/usr/bin/env python3
"""Generates build.ninja for the matching build (docs/PLAN.md section 2.2).

One link unit per entry of config/units.us.yaml (LOGO now; main and the overlays are added as
more entries). For each unit this script:

  1. runs splat when `asm/<version>/<unit>` is missing or older than its inputs (the splat yaml,
     the symbol files it names, the extracted EXE);
  2. reads the object list out of the linker script splat wrote, so the build graph follows the
     splat segments and needs no second list;
  3. emits the rules: `.c` -> cpp | cc1 | maspsx | as (flags from config/compilers.yaml), `.s`
     -> as, then ld -> objcopy -> tools/psxexe.py -> build/<version>/<exe>.

Usage: configure.py [--version us] [--unit NAME ...] [--force-splat]
Then run `ninja`, or just `make`.
"""
import argparse
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path

import ninja_syntax
import yaml

ROOT = Path(__file__).resolve().parent
PYTHON = ".venv/bin/python"
SPLAT = [PYTHON, "-m", "splat", "split"]
MASPSX = "tools/maspsx/maspsx.py"
PSXEXE = "tools/psxexe.py"
MERGEDEPS = "tools/mergedeps.py"
TOOLS = "mipsel-linux-gnu-"

# include/macro.inc (splat's label macros) is pulled in by `.include "macro.inc"` from the
# generated .s files and from include/include_asm.h, so the assembler needs -Iinclude. It only
# adds a search path; config/compilers.yaml's `as` flags are the ones the pipeline pins.
AS_EXTRA_FLAGS = ["-Iinclude"]

# With a non-zero -G, cc1 moves functions after the data, which breaks include_asm.h's plain
# `__asm__` INCLUDE_ASM; it switches to maspsx's wrapper-function form when this is defined.
INCLUDE_ASM_HACK_DEFINE = "-DMASPSX_INCLUDE_ASM_HACK"

OBJ_RE = re.compile(r"^\s*(?P<obj>\S+\.o)\((?P<sec>[^)]*)\);\s*$")


def load_yaml(path):
    return yaml.safe_load((ROOT / path).read_text())


def unit_compiler(compilers, name):
    """Effective compiler settings for a unit: the `default` block with the unit's keys on top."""
    if name not in compilers["units"]:
        raise SystemExit(f"config/compilers.yaml has no unit '{name}'")
    return {**compilers["default"], **compilers["units"][name]}


def splat_inputs(splat_yaml):
    """Files whose change invalidates splat's output: its yaml, the symbol files, the EXE."""
    cfg = load_yaml(splat_yaml)
    opts = cfg["options"]
    base = (ROOT / splat_yaml).parent / opts.get("base_path", ".")
    paths = [ROOT / splat_yaml, base / opts["target_path"]]
    syms = opts.get("symbol_addrs_path", [])
    for s in [syms] if isinstance(syms, str) else syms:
        paths.append(base / s)
    return paths, base, opts


def splat_outputs(base, opts):
    """(asm dir, linker script, undefined-symbol scripts) as splat's options name them."""
    asm_dir = base / opts["asm_path"]
    ld = base / opts["ld_script_path"]
    extras = [base / opts[k] for k in ("undefined_syms_auto_path", "undefined_funcs_auto_path") if k in opts]
    return asm_dir, ld, extras


def ensure_splat(splat_yaml, force=False):
    """Run splat unless its output is present and newer than all of its inputs."""
    inputs, base, opts = splat_inputs(splat_yaml)
    asm_dir, ld, extras = splat_outputs(base, opts)
    stamp = asm_dir / ".splat-stamp"
    missing = [p for p in inputs if not p.exists()]
    if missing:
        raise SystemExit(f"{missing[0].relative_to(ROOT)} is missing (run `make extract`)")
    stale = force or not (asm_dir.is_dir() and stamp.exists() and ld.exists() and all(e.exists() for e in extras))
    if not stale:
        stamp_time = stamp.stat().st_mtime
        stale = any(p.stat().st_mtime > stamp_time for p in inputs)
    if stale:
        print(f"configure: running splat for {splat_yaml}", file=sys.stderr)
        subprocess.run([*SPLAT, str(splat_yaml)], cwd=ROOT, check=True)
        stamp.parent.mkdir(parents=True, exist_ok=True)
        stamp.touch()
    return stamp, ld, extras, opts


def parse_ld_objects(ld_text, build_path):
    """Object files a splat linker script links, in first-appearance order, with their sources.

    splat names each object `<build_path>/<source path>.o`, so the source is the path with the
    prefix and the `.o` suffix removed: `src/x/a.c`, or `asm/.../b.s`.
    """
    prefix = build_path.rstrip("/") + "/"
    seen = {}
    for line in ld_text.splitlines():
        m = OBJ_RE.match(line)
        if not m:
            continue
        obj = m["obj"]
        if not obj.startswith(prefix):
            raise ValueError(f"linker script object outside {prefix}: {obj}")
        seen.setdefault(obj, obj[len(prefix):-len(".o")])
    return [(obj, src) for obj, src in seen.items()]


def cc_command(comp, g):
    """The C pipeline of CLAUDE.md "Compiler", as one bash pipeline. `$in`/`$out` are ninja's."""
    cc1 = [comp["cc1"]["path"], comp["opt"], f"-G{g}",
           "-funsigned-char" if comp["char"] == "unsigned" else "-fsigned-char", *comp["cc1_flags"]]
    maspsx = [PYTHON, MASPSX, f"--aspsx-version={comp['aspsx']}", *comp["maspsx"]["flags"], f"-G{g}"]
    stages = [
        [f"{TOOLS}cpp", *comp["cpp"]["flags"], *([INCLUDE_ASM_HACK_DEFINE] if g else []), "-MD", "-MF", "$out.cpp.d", "-MT", "$out", "$in"],
        cc1,
        maspsx,
        [f"{TOOLS}as", *comp["as"]["flags"], *AS_EXTRA_FLAGS, "--MD", "$out.as.d", "-o", "$out"],
    ]
    pipeline = " | ".join(" ".join(shlex.quote(a) if a[0] != "$" else a for a in st) for st in stages)
    # pipefail: a cpp/cc1/maspsx failure must fail the build, not just the last stage's status.
    # cpp sees the headers; only the assembler sees what INCLUDE_ASM/.include pull in (splat's .s
    # files, macro.inc), so its depfile is merged into the one ninja reads.
    merge = f"{PYTHON} {MERGEDEPS} $out.d $out.cpp.d $out.as.d"
    return f"bash -o pipefail -c {shlex.quote(pipeline + ' && ' + merge)}"


def write_shared_rules(n):
    n.rule("ld", command=f"{TOOLS}ld -nostdlib --no-check-sections $ldflags -o $out",
           description="LD $out")
    n.rule("objcopy", command=f"{TOOLS}objcopy -O binary $in $out", description="OBJCOPY $out")
    n.rule("psxexe", command=f"{PYTHON} {PSXEXE} -o $out $in --elf $elf --region $region --sp $sp",
           description="PSXEXE $out")
    n.rule("configure", command=f"{PYTHON} configure.py $args", description="CONFIGURE", generator=True)


def write_unit_rules(n, name, comp):
    """Compile/assemble rules for one unit; they differ between units in -G (and any override)."""
    n.rule(f"cc_{name}", command=cc_command(comp, comp["g"]), description=f"CC[{name}] $in",
           depfile="$out.d", deps="gcc")
    n.rule(f"as_{name}", command=" ".join([f"{TOOLS}as", *comp["as"]["flags"], *AS_EXTRA_FLAGS, "-o", "$out", "$in"]),
           description=f"AS[{name}] $in")


def build_unit(n, name, unit, version, comp, splat_force):
    stamp, ld_path, extras, opts = ensure_splat(unit["splat"], splat_force)
    stamp, ld_path = stamp.relative_to(ROOT), ld_path.relative_to(ROOT)
    extras = [e.relative_to(ROOT) for e in extras]
    objects = parse_ld_objects(ld_path.read_text(), opts["build_path"])
    macros = sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "include").glob("*.inc"))

    write_unit_rules(n, name, comp)
    out_dir = f"build/{version}"
    elf, binf, exe = f"{out_dir}/{name}.elf", f"{out_dir}/{name}.bin", f"{out_dir}/{unit['exe']}"
    obj_paths = []
    for obj, src in objects:
        obj_paths.append(obj)
        if src.endswith(".c"):
            n.build(obj, f"cc_{name}", src, implicit=[stamp.as_posix(), MERGEDEPS])
        elif src.endswith(".s"):
            n.build(obj, f"as_{name}", src, implicit=[stamp.as_posix(), *macros])
        else:
            raise SystemExit(f"{name}: don't know how to build {src}")

    ldflags = " ".join([f"-T {ld_path}", *(f"-T {e}" for e in extras), f"-e {unit['entry']}",
                        f"-Map {out_dir}/{name}.map"])
    n.build(elf, "ld", obj_paths, implicit=[ld_path.as_posix(), *(e.as_posix() for e in extras)],
            variables={"ldflags": ldflags})
    n.build(binf, "objcopy", elf)
    hdr = unit["header"]
    n.build(exe, "psxexe", binf, implicit=[elf, PSXEXE],
            variables={"elf": elf, "region": hdr["region"], "sp": f"0x{hdr['sp']:08x}"})
    return exe


def regeneration_inputs(units, names, version):
    """Everything whose change must re-run configure.py (and so splat), deduplicated, in order."""
    found = ["configure.py", f"config/units.{version}.yaml", "config/compilers.yaml"]
    for name in names:
        found += [os.path.normpath(p.relative_to(ROOT)) for p in splat_inputs(units[name]["splat"])[0]]
    return list(dict.fromkeys(found))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--unit", action="append", help="link unit(s) to configure (default: all)")
    ap.add_argument("--force-splat", action="store_true", help="re-run splat even if its output is current")
    args = ap.parse_args(argv)

    units = load_yaml(f"config/units.{args.version}.yaml")["units"]
    compilers = load_yaml("config/compilers.yaml")
    names = args.unit or list(units)
    unknown = [u for u in names if u not in units]
    if unknown:
        raise SystemExit(f"unknown unit(s): {', '.join(unknown)} (have {', '.join(units)})")

    with open(ROOT / "build.ninja", "w") as f:
        n = ninja_syntax.Writer(f, width=120)
        n.comment("Generated by configure.py -- do not edit.")
        n.variable("ninja_required_version", "1.10")
        write_shared_rules(n)
        outputs = []
        for name in names:
            comp = unit_compiler(compilers, units[name]["compiler"])
            outputs.append(build_unit(n, name, units[name], args.version, comp, args.force_splat))
        n.newline()
        n.build("all", "phony", outputs)
        n.default("all")
        n.newline()
        regen_inputs = regeneration_inputs(units, names, args.version)
        n.build("build.ninja", "configure", implicit=regen_inputs,
                variables={"args": " ".join(sys.argv[1:])})
    return 0


if __name__ == "__main__":
    sys.exit(main())
