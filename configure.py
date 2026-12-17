#!/usr/bin/env python3
"""Generates build.ninja for the matching build (docs/PLAN.md section 2.2).

One link unit per entry of config/units.us.yaml (LOGO and main: PS-X EXEs), plus one per unique
overlay code payload in config/overlays.us.yaml (44: stage, SHL, SUPPORT), whose settings come from
the `overlays:` block of units.us.yaml, plus one packing edge per CDDATA/DAT archive (205; tools/build_arc.py).
For each unit this script:

  1. extracts the overlay payloads (tools/extract_ovl.py) and runs splat when `asm/<version>/<unit>`
     is missing or older than its inputs (the splat yaml, the symbol files it names, the extracted
     EXE or payload), or when an INCLUDE_ASM in `src/` names a `.s` the unit's asm tree lacks (a C-only
     demotion changes no input of splat's); stale splat runs go in parallel, at most SPLAT_JOBS at a time.
     Each successful split records its asm outputs and prunes obsolete generated files;
  2. reads the object list out of the linker script splat wrote, so the build graph follows the
     splat segments and needs no second list;
  3. emits the rules: `.c` -> cpp | cc1 | maspsx | as (flags from config/compilers.yaml), `.s`
     -> as, then ld -> objcopy -> tools/psxexe.py -> build/<version>/<exe>. An overlay skips the
     header step: it links against main.elf's symbols (tools/ovl_symbols.py: a linker script
     exported from the ELF, as `--just-symbols` breaks MIPS `jal`; splat's undefined-symbol scripts
     are filtered so main's own symbols win) and its raw payload is build/<version>/ovl/<id>.bin;
  4. unpacks the extracted archives (their non-code chunks; tools/build_arc.py) into extract/<version>/arc
     and emits one `arc_pack` edge per archive, build/<version>/disc/CDDATA/DAT/<NAME>, that takes each
     code chunk's payload from the built overlay;
  5. (full builds only) emits the `disc_image` edge: build/<version>/MML.{bin,cue}, the user's image
     with the 2 EXEs and 205 archives written at their LBAs and their EDC/ECC regenerated
     (tools/disc/patch_image.py). It is the `disc` target, not part of `all`: it copies ~0.5 GB.
  6. emits the `expected` target (not part of `all`): for each unit one full-disassembly splat run
     into `expected/split/<unit>` and one target object `expected/us/...` per C object of the build
     (tools/expected.py), and writes `objdiff.json` (gitignored): one objdiff unit per C object, base
     = the built object, target = the expected one, with the progress category of PLAN section 2.2.

Usage: configure.py [--version us] [--unit NAME ...] [--force-splat] [--build-dir DIR]
                    [--shift-seed N | --shift-pads RO,TEXT,DATA,SDATA,BSS] [--shift-mode section|object] [--nonmatching]
  --unit takes an EXE unit (logo, main) or an overlay id (st00, shl_02, support); an overlay
  pulls in the unit that provides its symbols (main).
  --build-dir DIR (default build/<version>) puts every output of the graph under DIR: a second tree next to the
  normal one, e.g. `configure.py --build-dir build/us-alt` then `ninja -f build/us-alt/build.ninja`. Splat's outputs
  (build/<version>: link scripts, undefined-symbol lists) stay where splat writes them and are the inputs of every
  tree; each link uses a copy of its script with the object paths moved into DIR (tools/ld_rebase.py). Only the
  default tree writes build.ninja, objdiff.json and the `expected` / `gprobe` targets; another tree writes
  DIR/build.ninja, which sets ninja's `builddir` to DIR.
  --shift-seed N / --shift-pads LIST (M5; only with a --build-dir other than the default) links main shifted: pads
  before its five sections, `_gp` at `.sdata`, the EXE keeping its size (tools/shift.py ld), and the absolute-symbol
  lists (main's two `*.undefined_*_auto.txt`, each overlay's filtered `<id>.undefined.ld`) rebased by the section deltas
  (tools/shift.py syms: `DIR/main.undefined_*_auto.txt`, `DIR/ovl/<id>.undefined.shift.ld`). The sections' original
  addresses come from main's splat yaml (`config/splat.us.main.yaml`, an input of those edges), not from a build output, so
  the shifted tree reads no ELF of the default tree. Only main shifts. What keeps the overlays and the disc of that tree
  from working with the lists alone is the rest of the census (numeric words, `lui` pairs, `j`: tools/absrefs.py), which
  the tree patches itself: one census edge (`DIR/absrefs.json`: `absrefs.py --build-dir DIR --shift-manifest ...`, the
  targets classified on the original layout) and, between each payload's objcopy and the step that packs it (psxexe for
  main, arc_pack for an overlay), one `shift_fixup` edge (tools/shift.py fixup; objcopy writes `<payload>.unfixed.bin`).
  The references the fixup refuses (`abs-sym-cross`, `lui-conflict`, ...) fail that edge; each also writes its counts to
  `<payload>.fixup.json` (an implicit output; `tools/shift.py check`, `make shift-check`, compares them with the census). Zero pads
  (`--shift-pads 0,0,0,0,0`) give main and the lists byte-identical to the normal build, and the fixup changes no byte.
  --nonmatching (M5; the same --build-dir condition; `make nonmatching`) builds main with -DNON_MATCHING, so every FUNCTIONAL
  function (`#ifdef NON_MATCHING` C, INCLUDE_ASM in its `#else`) is C, and lays it out by what that makes of the code
  sizes instead of by chosen pads: each C file of main is compiled twice into the tree (with the define, and without it
  into `DIR/orig/...`, the original side's objects) and `tools/shift.py ld --nonmatching` replays the layout from both
  (`DIR/main.shift.json`: per-input sizes, the symbols of every input that changed). Everything after that is the shift's:
  rebased lists, the census and fixups, the placement check (which now also checks the changed inputs' symbols), the size-
  preserving tail (growth is paid out of it, like pads, and checked before the link). Alone it means zero pads; with
  --shift-seed / --shift-pads (and `--shift-mode object`, the only mode it takes) the pads add to the size changes. LOGO and
  the overlays are built as the matching build builds them; one line names any FUNCTIONAL function in their sources. With no
  FUNCTIONAL function the tree's bytes are the matching build's.
Then run `ninja`, or just `make`.
"""
import argparse
import concurrent.futures
import functools
import json
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys
from pathlib import Path

import ninja_syntax
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent / "tools"))
import build_arc  # noqa: E402
import expected  # noqa: E402
import extract_ovl  # noqa: E402
import shift  # noqa: E402

ROOT = Path(__file__).resolve().parent
PYTHON = ".venv/bin/python"
SPLAT = "tools/split_asm.py"
MASPSX = "tools/maspsx/maspsx.py"
PSXEXE = "tools/psxexe.py"
MERGEDEPS = "tools/mergedeps.py"
EXTERN_ABSOLUTE = "tools/extern_absolute.py"  # maspsx wrapper of `absolute_externs:` (D1, per symbol)
OVL_SYMBOLS = "tools/ovl_symbols.py"
BUILD_ARC = "tools/build_arc.py"
LD_REBASE = "tools/ld_rebase.py"
SHIFT = "tools/shift.py"
ABSREFS = "tools/absrefs.py"
SHIFT_UNIT = "main"  # the one unit a shift moves
PATCH_IMAGE = "tools/disc/patch_image.py"
EXPECTED = "tools/expected.py"
CDSECTOR = "tools/disc/cdsector.py"
# Splat processes running at once. The user's machine froze under heavy -j before, so keep it modest.
SPLAT_JOBS = int(os.environ.get("MML_SPLAT_JOBS", "6"))
TOOLS = "mipsel-linux-gnu-"
# The C preprocessor. With `-undef -nostdinc` (the cpp flags in config/compilers.yaml) its output does not depend on
# the target, so the host cpp-12 stands in where the MIPS cross cpp is gone (Ubuntu 26.04 ships no
# cpp-mipsel-linux-gnu; cpp-12 was proven byte-identical with `make check`, 2026-11-01). MML_CPP overrides.
CPP = os.environ.get("MML_CPP") or next(
    (c for c in (f"{TOOLS}cpp", "cpp-12") if shutil.which(c)), f"{TOOLS}cpp")

# objdiff progress categories (docs/PLAN.md section 2.2). The SDK is not one: its code is asm segments,
# which have no C object and so no objdiff unit. Overlays go by their inventory `kind`.
OBJDIFF_CATEGORIES = {
    "logo": "LOGO (SLUS_006.03)",
    "main": "Main (ROCK_NEO.EXE)",
    "ovl-stage": "Stage overlays",
    "ovl-shl": "Arm-weapon (SHL) overlays",
    "ovl-sup": "SUPPORT overlay",
}
OVERLAY_CATEGORY = {"stage": "ovl-stage", "shl": "ovl-shl", "support": "ovl-sup"}

# include/macro.inc (splat's label macros) is pulled in by `.include "macro.inc"` from the
# generated .s files and from include/include_asm.h, so the assembler needs -Iinclude. It only
# adds a search path; config/compilers.yaml's `as` flags are the ones the pipeline pins.
AS_EXTRA_FLAGS = ["-Iinclude"]

# With a non-zero -G, cc1 moves functions after the data, which breaks include_asm.h's plain
# `__asm__` INCLUDE_ASM; it switches to maspsx's wrapper-function form when this is defined.
INCLUDE_ASM_HACK_DEFINE = "-DMASPSX_INCLUDE_ASM_HACK"
# the non-matching tree (`make nonmatching`; docs/shift.md): main's C compiled with this defined, so the FUNCTIONAL functions
# (`#ifdef NON_MATCHING` C, INCLUDE_ASM in its `#else`) are C
NON_MATCHING_DEFINE = "-DNON_MATCHING"
# the -G tripwire (tools/gprobe.py): units marked `g_provisional` in compilers.yaml are compiled a second time at this -G
PROBE_G = 64

OBJ_RE = re.compile(r"^\s*(?P<obj>\S+\.o)\((?P<sec>[^)]*)\);\s*$")


def default_build_dir(version):
    """The build tree of a plain `make`: also where splat writes its outputs (the splat yamls hardcode it)."""
    return f"build/{version}"


# characters a build dir may use: anything else (space, `$`, `:`, quotes, ...) would need escaping in ninja, the shell
# (the regeneration edge's arguments) and the linker scripts, so it is refused instead
BUILD_DIR_RE = re.compile(r"[A-Za-z0-9._/-]+")


def resolve_build_dir(build_dir, version):
    """`--build-dir` as a normalized repo-relative posix path (None: the default). Symlinks are followed before the
    checks: a directory that resolves to, contains or lies inside the default tree is refused (splat's outputs live
    there, and two graphs must not share outputs), as is one that resolves outside the repository."""
    default = default_build_dir(version)
    if build_dir is None:
        return default
    root = ROOT  # resolved
    if not BUILD_DIR_RE.fullmatch(build_dir):  # what was typed, not just what is left of it after `..` is folded
        raise SystemExit(f"--build-dir {build_dir}: only letters, digits and . _ - / are supported in a build directory")
    p = Path(os.path.normpath(build_dir))
    if p.is_absolute():
        try:
            p = p.relative_to(root)  # lexically, so an alias of the default tree is not mistaken for it
        except ValueError:
            try:
                p = p.resolve().relative_to(root)
            except ValueError:
                raise SystemExit(f"--build-dir {build_dir}: outside the repository") from None
    posix = p.as_posix()
    if posix == "." or posix.startswith("../") or posix == "..":
        raise SystemExit(f"--build-dir {build_dir}: must be a directory inside the repository")
    if any(part.startswith("-") for part in posix.split("/")):  # `-alt` would be read as an option by argparse and the tools
        raise SystemExit(f"--build-dir {build_dir}: no path component of a build directory may start with `-`")
    if posix == default:
        return default
    real = (root / p).resolve()
    try:
        real.relative_to(root)
    except ValueError:
        raise SystemExit(f"--build-dir {build_dir}: resolves outside the repository ({real})") from None
    real_default = (root / default).resolve()
    if real == real_default or real_default in real.parents or real in real_default.parents:
        raise SystemExit(f"--build-dir {build_dir}: overlaps {default}, where splat writes its outputs")
    return posix


def tree_path(path, version, build_dir):
    """`path` (under the default tree: an object, a payload, ...) in the build tree `build_dir`."""
    default = default_build_dir(version)
    if build_dir == default:
        return path
    if not path.startswith(default + "/"):
        raise ValueError(f"path outside {default}/: {path}")
    return f"{build_dir}/{path[len(default) + 1:]}"


def load_yaml(path):
    return yaml.safe_load((ROOT / path).read_text())


def overlay_units(units_cfg, version):
    """{id: unit} for the overlay payloads, from config/overlays.<version>.yaml and the `overlays:`
    block of units.<version>.yaml (compiler, splat yaml and output path templates, symbols unit)."""
    tmpl = units_cfg.get("overlays")
    if not tmpl:
        return {}
    out = {}
    # the resident unit's own symbol files: the original layout, for ovl_symbols.py filter's check
    resident = units_cfg["units"][tmpl["symbols_from"]]["splat"]
    baseline = [os.path.normpath(p.relative_to(ROOT)) for p in splat_inputs(resident)[0][2:]]
    for inv in load_yaml(f"config/overlays.{version}.yaml")["units"]:
        fields = {"version": version, "id": inv["id"]}
        out[inv["id"]] = {
            "overlay": True,
            "compiler": tmpl["compiler"],
            "splat": tmpl["splat"].format(**fields),
            "output": tmpl["output"].format(**fields),
            "symbols_from": tmpl["symbols_from"],
            "baseline": baseline,
            "archive": (extract_ovl.archive_path(inv).relative_to(ROOT)).as_posix(),
            "archives": inv["archives"],
            "kind": inv["kind"],
            "vram": int(inv["vram"], 16),
            "size": inv["size"],
        }
    return out


def load_units(version):
    """Every link unit, EXEs first: {name: unit}. Overlay units carry `overlay: True`."""
    cfg = load_yaml(f"config/units.{version}.yaml")
    return {**cfg["units"], **overlay_units(cfg, version)}


FILE_OVERRIDE_KEYS = {"g", "opt", "absolute_externs", "aspsx"}  # what a unit's `files:` entry may set


@functools.cache  # parsing the units' yaml is slow and this runs on every unit_compiler call; splat has run by then
def compiler_sources(compiler, version="us"):
    """The C files (repo-relative) that the link units using `compiler` build: the `.c` objects of their linker
    scripts. Only generated link metadata is needed, including in a verified code-only checkout."""
    out = set()
    for unit in load_units(version).values():
        if unit["compiler"] != compiler:
            continue
        _, base, opts = splat_inputs(unit["splat"])
        _, ld_path, _ = splat_outputs(base, opts)
        if not ld_path.exists():
            raise SystemExit(f"{ld_path.relative_to(ROOT)} is missing (run `make`; splat has not run for this unit)")
        out.update(src for _, src in parse_ld_objects(ld_path.read_text(), opts["build_path"]) if src.endswith(".c"))
    return frozenset(out)


def validate_file_overrides(compilers, name, version="us", sources=None):
    """Check the `files:` overrides of compilers.yaml unit `name` (the one validation of them; `unit_compiler` runs it
    on every load, so no consumer can skip it). Each entry is {repo-relative C file: {g: N, opt: "<cc1 flags>",
    absolute_externs: [SYM, ...], aspsx: "<version>"}} with at least one of them: N a plain integer (not a bool, a string or null) >= 0,
    `opt` a non-empty string of cc1 flags (every word starts with `-`, the `-O` level included), `absolute_externs` a
    non-empty list of distinct C identifiers (symbols whose `.extern` maspsx addresses absolutely, not through $gp:
    `EXTERN_ABSOLUTE`), `aspsx` a string like "2.34" (maspsx's --aspsx-version), and the file must be a C source that a link unit
    of this compiler builds: a typo, a stale path or a file of another unit would otherwise silently fall back to the
    unit's settings. Exits with a diagnostic naming the unit and the file. `sources` (a set of repo-relative C files)
    is the metadata-snapshot source list (the native PC build without splat's link scripts); when omitted it comes from
    `compiler_sources`."""
    files = compilers["units"][name].get("files")
    if files is None:
        return
    where = f"config/compilers.yaml: unit '{name}'"
    if not isinstance(files, dict):
        raise SystemExit(f"{where}: `files` must map a C file to its overrides, got {files!r}")
    for path, over in files.items():
        if not isinstance(over, dict):
            raise SystemExit(f"{where} file '{path}': the override must be a mapping like {{g: 0}}, got {over!r}")
        unknown = set(over) - FILE_OVERRIDE_KEYS
        if unknown:
            raise SystemExit(f"{where} file '{path}': unsupported key(s) {sorted(unknown)} "
                             f"(only {sorted(FILE_OVERRIDE_KEYS)})")
        if not over:
            raise SystemExit(f"{where} file '{path}': the override sets nothing "
                             f"(expected g: N, opt: \"...\", absolute_externs: [SYM] and/or aspsx: \"N.NN\")")
        if "g" in over:
            g = over["g"]
            if type(g) is not int or g < 0:  # bool is an int subclass; a string is truthy; both break the pipeline
                raise SystemExit(f"{where} file '{path}': g must be a non-negative integer, got {g!r}")
        if "opt" in over:
            opt = over["opt"]
            words = shlex.split(opt) if isinstance(opt, str) else []
            if not words or not all(w.startswith("-") for w in words):
                raise SystemExit(f"{where} file '{path}': opt must be a string of cc1 flags like "
                                 f"'-O2 -fno-expensive-optimizations', got {opt!r}")
        if "absolute_externs" in over:
            syms = over["absolute_externs"]
            if (not isinstance(syms, list) or not syms or len(set(map(str, syms))) != len(syms)
                    or not all(isinstance(s, str) and re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", s) for s in syms)):
                raise SystemExit(f"{where} file '{path}': absolute_externs must be a non-empty list of distinct C "
                                 f"symbols like [D_80098B1C], got {syms!r}")
        if "aspsx" in over:
            ver = over["aspsx"]
            if not isinstance(ver, str) or not re.fullmatch(r"[0-9]+\.[0-9]{2}", ver):  # unquoted, yaml reads a float
                raise SystemExit(f"{where} file '{path}': aspsx must be a quoted version like \"2.34\", got {ver!r}")
    from_snapshot = sources is not None
    if sources is None:
        sources = compiler_sources(name, version)
    for path in files:
        if path not in sources:
            if from_snapshot:
                why = "not in the PS1 metadata snapshot"
            else:
                others = [c for c in compilers["units"] if c != name and path in compiler_sources(c, version)]
                why = f"it is a source of unit {others[0]!r}" if others else (
                    stale_split_hint(name, version, path) or "no such C source in its link units")
            raise SystemExit(f"{where} file '{path}': not a C source this unit builds ({why})")


def splat_c_sources(splat_yaml):
    """The C files (repo-relative) that a splat yaml's `c` segments name: `<src_path>/<name>.c`. What the next split will
    link, read from the config itself, so it can be compared with the linker script the last split wrote."""
    cfg = load_yaml(splat_yaml)
    src = cfg["options"].get("src_path", "src")
    out = set()

    def walk(segs):
        for seg in segs or ():
            if isinstance(seg, list) and len(seg) >= 3 and seg[1] == "c":
                out.add(f"{src}/{seg[2]}.c")
            elif isinstance(seg, dict):
                if seg.get("type") == "c" and seg.get("name"):
                    out.add(f"{src}/{seg['name']}.c")
                walk(seg.get("subsegments"))
    walk(cfg.get("segments"))
    return out


def stale_split_hint(compiler, version, path):
    """The cause and the fix when C file `path` is missing from the link units of `compiler` only because the local split
    predates it (a merge brought the C file, its splat segment and its `files:` override, but splat has not run since: the
    linker script under build/ still lists the old objects). None when no splat yaml of the compiler lists the file (a real
    config error). Only reads; it never re-splits: configure.py rewrites asm/ and the linker scripts the byte-identical
    build checks, so the user runs it (m7-pcresplit1)."""
    for unit in load_units(version).values():
        if unit["compiler"] != compiler or path not in splat_c_sources(unit["splat"]):
            continue
        _, base, opts = splat_inputs(unit["splat"])
        ld = Path(os.path.normpath(splat_outputs(base, opts)[1]))  # base is `config/..`: say build/us/main.ld
        try:
            by_time = splat_is_stale(unit["splat"])
        except SystemExit:  # an input is missing (a code-only checkout): the timestamps say nothing
            by_time = False
        # splat re-runs on its own when an input is newer than its stamp; otherwise only --force-splat makes it
        cmd = f".venv/bin/python configure.py --version {version}" + ("" if by_time else " --force-splat")
        ld_rel = ld.relative_to(ROOT) if ld.is_relative_to(ROOT) else ld
        return (f"the local split is stale: {unit['splat']} lists it, but {ld_rel} from the last split does not; "
                f"re-split with `{cmd}`, then run the command again (e.g. `make pc`)")
    return None


def unit_compiler(compilers, name, source=None, version="us", sources=None):
    """Effective compiler settings for a unit: the `default` block with the unit's keys on top. With `source` (a C
    file, repo-relative or absolute) the result is that file's: its `files:` override on top of that, and
    `g_provisional` dropped when it sets `g` (a fixed value is not provisional, so the -G tripwire skips the file).
    Every consumer that needs "the -G of this C file" goes through here; none reads the unit's `g` for a file. The
    unit's `files:` are validated first (`validate_file_overrides`), on every call; `sources` supplies the source list
    for a consumer without splat's link scripts (the PC metadata snapshot)."""
    if name not in compilers["units"]:
        raise SystemExit(f"config/compilers.yaml has no unit '{name}'")
    validate_file_overrides(compilers, name, version, sources)
    comp = {**compilers["default"], **compilers["units"][name]}
    over = (comp.get("files") or {}).get(file_key(source)) if source is not None else None
    if over:
        comp = {**comp, **over}
        if "g" in over:
            comp.pop("g_provisional", None)
    return comp


def file_key(source):
    """A C file as `files:` in compilers.yaml spells it: repo-relative, forward slashes."""
    p = Path(source)
    if p.is_absolute():
        try:
            p = p.resolve().relative_to(ROOT)
        except ValueError:  # a scratch file outside the repo: no override can name it
            pass
    return p.as_posix()


def file_overrides(comp):
    """{source: g} of a unit's per-file `-G` overrides (`files:` in compilers.yaml). Such a file is fixed, not
    provisional: the -G tripwire skips it."""
    return {k: v["g"] for k, v in (comp.get("files") or {}).items() if "g" in v}


def opt_words(opt):
    """A cc1 flag string as its argument tuple: what identifies an `opt` (spacing and quoting do not)."""
    return tuple(shlex.split(opt))


def file_settings(comp, source):
    """(g, opt words) a C file of the unit compiles with: its `files:` override on top of the unit's."""
    over = (comp.get("files") or {}).get(file_key(source), {})
    return over.get("g", comp["g"]), opt_words(over.get("opt", comp["opt"]))


def file_absolute_externs(comp, source):
    """The symbols (a sorted tuple, `()` for none) a C file's maspsx addresses absolutely: its `absolute_externs:`."""
    return tuple(sorted((comp.get("files") or {}).get(file_key(source), {}).get("absolute_externs", ())))


def file_aspsx(comp, source):
    """The aspsx version maspsx models for a C file: its `aspsx:` override, else the unit's."""
    return (comp.get("files") or {}).get(file_key(source), {}).get("aspsx", comp["aspsx"])


def opt_slug(opt):
    """cc1 flags (a word tuple) as a ninja rule name part: `-O2 -fno-expensive-optimizations` ->
    `o2_fno_expensive_optimizations`."""
    return re.sub(r"[^a-z0-9]+", "_", " ".join(opt).lower()).strip("_")


def rule_suffix(comp, g, opt, absx=(), aspsx=None):
    """What a file's settings (`g`, `opt` as a word tuple, `absx` its absolute externs, `aspsx` its aspsx version)
    add to a rule name (`""` when they are the unit's): `_g<N>` for its own -G, then the slug of its own `opt`, then
    `_abs_<symbols>`, then `_aspsx_<version>`. The slug is lossy: `compiler_rules` refuses a collision."""
    return "".join([f"_g{g}" if g != comp["g"] else "", f"_{opt_slug(opt)}" if opt != opt_words(comp["opt"]) else "",
                    f"_abs_{opt_slug(absx)}" if absx else "",
                    f"_aspsx_{opt_slug([aspsx])}" if aspsx not in (None, comp["aspsx"]) else ""])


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


def splat_paths(splat_yaml, code_only=False):
    """(stamp, ld script, undefined-symbol scripts, options) of a splat yaml; checks its inputs exist."""
    inputs, base, opts = splat_inputs(splat_yaml)
    asm_dir, ld, extras = splat_outputs(base, opts)
    required = [asm_dir / ".splat-stamp", ld, *extras] if code_only else inputs
    missing = [p for p in required if not p.exists()]
    if missing:
        action = "verified code snapshot is incomplete" if code_only else "run `make extract`"
        raise SystemExit(f"{missing[0].relative_to(ROOT)} is missing ({action})")
    return asm_dir / ".splat-stamp", ld, extras, opts


def splat_is_stale(splat_yaml, force=False):
    """True unless splat's output is present and newer than all of its inputs."""
    inputs, base, opts = splat_inputs(splat_yaml)
    _, ld, extras = splat_outputs(base, opts)
    stamp, _, _, _ = splat_paths(splat_yaml)
    if force or not (stamp.is_file() and ld.exists() and all(e.exists() for e in extras)):
        return True
    try:
        stamp_info = stamp.stat()
    except FileNotFoundError:  # Another configure may have just invalidated the stamp.
        return True
    return stamp_info.st_size == 0 or any(p.stat().st_mtime > stamp_info.st_mtime for p in inputs)


def run_splat(splat_yaml):
    """One splat run (output captured, so parallel runs do not interleave); returns (yaml, return code, log). A negative code is the
    signal that killed it (subprocess's convention)."""
    asm_dir = splat_paths(splat_yaml)[0].parent
    proc = subprocess.run([PYTHON, SPLAT, str(splat_yaml), str(asm_dir)], cwd=ROOT, capture_output=True, text=True)
    return splat_yaml, proc.returncode, proc.stdout + proc.stderr


def splat_exit_text(rc):
    """How a failed splat ended, for its failure line: `exit 1`, or `killed by signal 9 SIGKILL; out of memory?` (m7-splatrc1)."""
    if rc >= 0:
        return f"exit {rc}"
    try:
        name = signal.Signals(-rc).name
    except ValueError:
        name = "unknown signal"
    return f"killed by signal {-rc} {name}" + ("; out of memory?" if -rc == signal.SIGKILL else "")


_INCLUDE_ASM = re.compile(r'^[ \t]*INCLUDE_ASM\(\s*"([^"]+)"\s*,\s*(\w+)\s*\)', re.M)


def include_asm_targets(src_dir):
    """The set of `.s` paths, as the C spells them (from the repo root), that the INCLUDE_ASM lines of the `.c` files under `src_dir` name."""
    out = set()
    for path in Path(src_dir).rglob("*.c"):
        text = path.read_text(errors="replace")
        if "INCLUDE_ASM" in text:
            out.update(f"{folder}/{name}.s" for folder, name in _INCLUDE_ASM.findall(text))
    return out


def missing_include_asm(asm_dirs, src_dir=ROOT / "src", root=ROOT):
    """{yaml: sorted missing `.s` paths} over `asm_dirs` ({yaml: its asm directory}): the INCLUDE_ASM targets under `src_dir` that have no file
    and lie in one of those directories (a target of a unit not being configured is not this run's business)."""
    owners = {Path(os.path.normpath(d)): y for y, d in asm_dirs.items()}
    out = {}
    for target in include_asm_targets(src_dir):
        path = Path(os.path.normpath(root / target))
        owner = next((owners[p] for p in path.parents if p in owners), None)
        if owner is not None and not path.exists():
            out.setdefault(owner, []).append(target)
    return {y: sorted(v) for y, v in out.items()}


def ensure_splat(splat_yamls, force=False, jobs=SPLAT_JOBS):
    """Run splat for every yaml whose output is stale or lacks a `.s` an INCLUDE_ASM names, at most `jobs` at a time."""
    yamls = list(dict.fromkeys(splat_yamls))
    todo = [y for y in yamls if splat_is_stale(y, force)]
    asm_dirs = {y: splat_outputs(*splat_inputs(y)[1:])[0] for y in yamls}
    missing = {y: v for y, v in missing_include_asm(asm_dirs).items() if y not in todo}
    for y, targets in missing.items():
        print(f"configure: {y}: {len(targets)} INCLUDE_ASM target(s) without a .s (first: {targets[0]}): forcing the split", file=sys.stderr)
    todo += list(missing)
    if not todo:
        return
    print(f"configure: running splat for {len(todo)} config(s), {min(jobs, len(todo))} at a time", file=sys.stderr)
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        results = list(pool.map(run_splat, todo))
    # A split killed by a signal (most likely the out-of-memory killer, with `jobs` splits at once: gate 312, MJS 261208-122850-12b3a7)
    # runs once more, alone, after the pool; a normal nonzero exit is a real error and is not retried (m7-splatrc1).
    for i, (y, rc, log) in enumerate(results):
        if rc < 0:
            print(f"configure: splat for {y} was {splat_exit_text(rc)}: running it once more, alone", file=sys.stderr)
            results[i] = run_splat(y)
    failed = []
    for y, rc, log in results:
        if rc == 0:
            for line in log.splitlines():
                if line.startswith("split_asm: would remove "):
                    print(line, file=sys.stderr)
        else:
            failed.append((y, rc, log))
    for y, rc, log in failed:
        print(f"configure: splat failed for {y} ({splat_exit_text(rc)}):\n{log}", file=sys.stderr)
    if failed:
        raise SystemExit(1)
    for y, targets in missing_include_asm({y: asm_dirs[y] for y in missing}).items():
        print(f"configure: {y}: the split did not write {len(targets)} INCLUDE_ASM target(s) (first: {targets[0]}): check the name and its segment", file=sys.stderr)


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


def cpp_flags(comp, g, extra=()):
    """The preprocessor flags of a unit (before -MD and the input): compilers.yaml's, plus the
    INCLUDE_ASM hack define when -G is non-zero and `extra` (the non-matching tree's `-DNON_MATCHING`).
    tools/progress.py runs cpp with exactly these."""
    return [*comp["cpp"]["flags"], *([INCLUDE_ASM_HACK_DEFINE] if g else []), *extra]


def cc_stages(comp, g, extra=()):
    """The four stages of the C pipeline of CLAUDE.md "Compiler" as argument lists (cpp, cc1, maspsx, as), without
    the input file, the output file or the depfile options: cpp reads its file and `as` writes its object where the
    caller adds them. The build (`cc_command`) and tools/permute.py (its compile.sh) both take the pipeline from
    here, so the permuter compiles exactly what ninja does."""
    cc1 = [comp["cc1"]["path"], *shlex.split(comp["opt"]), f"-G{g}",
           "-funsigned-char" if comp["char"] == "unsigned" else "-fsigned-char", *comp["cc1_flags"]]
    maspsx = [PYTHON, MASPSX, f"--aspsx-version={comp['aspsx']}", *comp["maspsx"]["flags"], f"-G{g}"]
    if comp.get("absolute_externs"):  # a file's per-symbol absolute externs (`files:`): maspsx runs under the wrapper
        maspsx = [PYTHON, EXTERN_ABSOLUTE, *(a for s in sorted(comp["absolute_externs"]) for a in ("--symbol", s)),
                  "--", *maspsx]
    return [
        [CPP, *cpp_flags(comp, g, extra)],
        cc1,
        maspsx,
        [f"{TOOLS}as", *comp["as"]["flags"], *AS_EXTRA_FLAGS],
    ]


def cc_command(comp, g, extra=()):
    """The C pipeline of CLAUDE.md "Compiler", as one bash pipeline. `$in`/`$out` are ninja's. `extra`: more preprocessor
    flags (`cpp_flags`)."""
    cpp, cc1, maspsx, assembler = cc_stages(comp, g, extra)
    stages = [
        [*cpp, "-MD", "-MF", "$out.cpp.d", "-MT", "$out", "$in"],
        cc1,
        maspsx,
        [*assembler, "--MD", "$out.as.d", "-o", "$out"],
    ]
    pipeline = " | ".join(" ".join(shlex.quote(a) if a[0] != "$" else a for a in st) for st in stages)
    # pipefail: a cpp/cc1/maspsx failure must fail the build, not just the last stage's status.
    # cpp sees the headers; only the assembler sees what INCLUDE_ASM/.include pull in (splat's .s
    # files, macro.inc), so its depfile is merged into the one ninja reads.
    merge = f"{PYTHON} {MERGEDEPS} $out.d $out.cpp.d $out.as.d"
    return f"bash -o pipefail -c {shlex.quote(pipeline + ' && ' + merge)}"


def orig_rule(rule):
    """The twin of a compile rule that does not define NON_MATCHING (`write_compiler_rules`, `nonmatching`)."""
    return f"{rule}_orig"


def orig_path(obj, build_dir):
    """Where the non-matching tree's original-side object of `obj` (an object of the tree `build_dir`) goes:
    <build dir>/orig/<the rest of the path>."""
    prefix = f"{build_dir}/"
    if not obj.startswith(prefix):
        raise ValueError(f"object outside {prefix}: {obj}")
    return f"{prefix}orig/{obj[len(prefix):]}"


def probe_path(obj, version, build_dir=None):
    """Where the -G tripwire's second object of `obj` goes: <build dir>/gprobe/<the rest of the path>."""
    prefix = f"{build_dir or default_build_dir(version)}/"
    if not obj.startswith(prefix):
        raise ValueError(f"object outside {prefix}: {obj}")
    return f"{prefix}gprobe/{obj[len(prefix):]}"


def write_shared_rules(n, build_dir=None, shifted=False):
    """The rules every graph needs. A tree other than the default (`build_dir` given) adds the ones that only it
    uses (`shifted`: the shift's); the default's text is what it was before `--build-dir` existed."""
    n.rule("ld", command=f"{TOOLS}ld -nostdlib --no-check-sections $ldflags -o $out",
           description="LD $out")
    n.rule("objcopy", command=f"{TOOLS}objcopy -O binary $in $out", description="OBJCOPY $out")
    n.rule("psxexe", command=f"{PYTHON} {PSXEXE} -o $out $in --elf $elf --region $region --sp $sp",
           description="PSXEXE $out")
    n.rule("export_symbols", command=f"{PYTHON} {OVL_SYMBOLS} export --elf $in $aliases -o $out",
           description="SYMS $out")
    n.rule("alias_script", command=f"{PYTHON} {OVL_SYMBOLS} aliases --aliases $in -o $out", description="ALIASES $out")
    n.rule("filter_undefined", command=f"{PYTHON} {OVL_SYMBOLS} filter --elf $elf --baseline $baseline -o $out $in",
           description="UNDEF $out")
    n.rule("arc_pack", command=f"{PYTHON} {BUILD_ARC} --version $version pack $name -o $out $payloads",
           description="ARC $out")
    n.rule("disc_image", command=f"{PYTHON} {PATCH_IMAGE} --version $version -o $out @$out.rsp",
           description="DISC $out", rspfile="$out.rsp", rspfile_content="$in_newline")
    # one splat process per unit, so cap them like configure-time splat runs
    n.pool("splat_full", SPLAT_JOBS)
    n.rule("splat_full", command=f"{PYTHON} {EXPECTED} split --yaml $yaml --out $out_dir",
           description="SPLAT-FULL $out_dir", pool="splat_full")
    n.rule("configure", command=f"{PYTHON} configure.py $args", description="CONFIGURE", generator=True)
    if build_dir:
        n.rule("rebase_ld", command=f"{PYTHON} {LD_REBASE} --from $from_dir --to $to_dir -o $out $in",
               description="LDREBASE $out")
        n.rule("disc_image_tree",
               command=f"{PYTHON} {PATCH_IMAGE} --version $version --build-dir $build_dir -o $out @$out.rsp",
               description="DISC $out", rspfile="$out.rsp", rspfile_content="$in_newline")
        if shifted:
            n.rule("shift_ld", command=f"{PYTHON} {SHIFT} ld --script $in --bss-source $bss_source --out $out "
                                       f"--trim-source $trim_source --trim-object $trim_object --manifest $manifest "
                                       f"$shift_args",
                   description="SHIFTLD $out")
            n.rule("shift_place", command=f"{PYTHON} {SHIFT} place --manifest $manifest --splat $splat --map $map --elf $elf "
                                          f"--from-dir $from_dir --to-dir $to_dir --out $out",
                   description="SHIFTPLACE $out")
            n.rule("shift_syms", command=f"{PYTHON} {SHIFT} syms --manifest $manifest --splat $splat --out $out $in",
                   description="SHIFTSYMS $out")
            n.rule("shift_census", command=f"{PYTHON} {ABSREFS} --version $version --build-dir $build_dir "
                                           f"--shift-manifest $manifest --splat $splat $units --json -o $out",
                   description="CENSUS $out")
            n.rule("shift_fixup", command=f"{PYTHON} {SHIFT} fixup --census $census --manifest $manifest --splat $splat "
                                          f"--unit $unit $load --stats $stats --in $in --out $out",
                   description="SHIFTFIX $out")


def cc_rule(compiler, comp, source):
    """Name of the ninja compile rule of a C file: the unit's `cc_<compiler>`, or `cc_<compiler>_g<N>` /
    `cc_<compiler>_<opt slug>` / `cc_<compiler>_abs_<symbols>` / `cc_<compiler>_aspsx_<version>` (combined) for a file
    with its own -G, `opt`, `absolute_externs` and/or `aspsx` (`files:` in compilers.yaml)."""
    return (f"cc_{compiler}"
            f"{rule_suffix(comp, *file_settings(comp, source), file_absolute_externs(comp, source), file_aspsx(comp, source))}")


def probe_rule(compiler, comp, source):
    """The -G tripwire's rule for a provisional file: `cc_<compiler>_gprobe`, with the `opt` slug of a file that has
    its own `opt`, `absolute_externs` or `aspsx` (its probe object is compiled with them too)."""
    _, opt = file_settings(comp, source)
    suffix = rule_suffix(comp, comp["g"], opt, file_absolute_externs(comp, source), file_aspsx(comp, source))
    return f"cc_{compiler}_gprobe{suffix}"


def compiler_rules(compiler, comp):
    """{rule name: (g, opt words, absolute externs, aspsx, file)} of the compile rules of a unit beyond its `as_` rule:
    `cc_<compiler>`, one per distinct (-G, `opt`, `absolute_externs`, `aspsx`) of the `files:` overrides, the -G tripwire's
    `cc_<compiler>_gprobe` (a `g_provisional` unit) and one per distinct (`opt`, `absolute_externs`, `aspsx`) of a provisional
    file (compiled at `PROBE_G`). Variants are keyed by their parsed
    settings, so `opt`s that differ only in spacing or quoting share a rule. Names with a lossy slug can collide: two
    different settings under one name are a `SystemExit` naming both files (`file` is `<unit>` for the unit's own)."""
    rules = {}

    def add(name, g, opt, absx, aspsx, file):
        old = rules.setdefault(name, (g, opt, absx, aspsx, file))
        if old[:4] != (g, opt, absx, aspsx):
            raise SystemExit(f"config/compilers.yaml: unit '{compiler}': rule {name} would be shared by {old[4]} "
                             f"(-G{old[0]}, opt {shlex.join(old[1])!r}, absolute {list(old[2])}, aspsx {old[3]}) and "
                             f"{file} (-G{g}, opt {shlex.join(opt)!r}, absolute {list(absx)}, aspsx {aspsx}): "
                             f"their settings differ but their rule names collide; change one `opt`")

    base = (comp["g"], opt_words(comp["opt"]))
    add(f"cc_{compiler}", *base, (), comp["aspsx"], "<unit>")
    if comp.get("g_provisional"):
        add(f"cc_{compiler}_gprobe", PROBE_G, base[1], (), comp["aspsx"], "<unit>")
    for src in sorted(comp.get("files") or {}):
        g, opt = file_settings(comp, src)
        absx, aspsx = file_absolute_externs(comp, src), file_aspsx(comp, src)
        add(f"cc_{compiler}{rule_suffix(comp, g, opt, absx, aspsx)}", g, opt, absx, aspsx, src)
        if comp.get("g_provisional") and "g" not in comp["files"][src]:
            add(f"cc_{compiler}_gprobe{rule_suffix(comp, comp['g'], opt, absx, aspsx)}", PROBE_G, opt, absx, aspsx, src)
    return rules


def write_compiler_rules(n, compiler, comp, nonmatching=False):
    """Compile/assemble rules for one compilers.yaml unit; they differ in -G (and any override). `nonmatching` (the
    non-matching tree's main): every compile rule defines NON_MATCHING, and each has a twin `<name>_orig` without it, for the
    objects of the same sources the original layout is measured on (`orig_rule`)."""
    for name, (g, opt, absx, aspsx, _) in compiler_rules(compiler, comp).items():
        what = " ".join([f"-G{g}" if g != comp["g"] else "", shlex.join(opt) if opt != opt_words(comp["opt"]) else "",
                         f"abs {','.join(absx)}" if absx else "",
                         f"aspsx {aspsx}" if aspsx != comp["aspsx"] else ""]).strip()
        full = {**comp, "opt": shlex.join(opt), "absolute_externs": list(absx), "aspsx": aspsx}
        n.rule(name, command=cc_command(full, g, (NON_MATCHING_DEFINE,) if nonmatching else ()),
               description=f"CC[{compiler}{' ' + what if what else ''}] $in", depfile="$out.d", deps="gcc")
        if nonmatching:
            n.rule(orig_rule(name), command=cc_command(full, g),
                   description=f"CC[{compiler}{' ' + what if what else ''} orig] $in", depfile="$out.d", deps="gcc")
    n.rule(f"as_{compiler}", command=" ".join([f"{TOOLS}as", *comp["as"]["flags"], *AS_EXTRA_FLAGS, "-o", "$out", "$in"]),
           description=f"AS[{compiler}] $in")


def macro_includes():
    """include/*.inc: what every assembled .s depends on (`.include "macro.inc"`)."""
    return sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "include").glob("*.inc"))


def build_objects(n, name, unit, opts, stamp, ld_path, comp, probes=None, version=None, build_dir=None, origs=None):
    """Edges for every object of a unit's linker script (splat's: `ld_path`); returns the object paths in the
    build tree `build_dir`. `comp` is the unit's compiler settings: a C file with its own -G (`files:`) compiles
    under that rule. A `g_provisional` file gets a second edge at -G`PROBE_G` (`probes` collects the normal
    objects' paths); a file with a fixed -G has none. `origs` (a list: the non-matching tree's) gets, for each C file, a
    second object built without NON_MATCHING under `orig_path` (its paths are appended)."""
    macros = macro_includes()
    build_dir = build_dir or (default_build_dir(version) if version else None)
    obj_paths = []
    for splat_obj, src in parse_ld_objects(ld_path.read_text(), opts["build_path"]):
        obj = tree_path(splat_obj, version, build_dir) if version else splat_obj
        obj_paths.append(obj)
        if src.endswith(".c"):
            tools = [MERGEDEPS, *([EXTERN_ABSOLUTE] if file_absolute_externs(comp, src) else [])]
            n.build(obj, cc_rule(unit["compiler"], comp, src), src, implicit=[stamp.as_posix(), *tools])
            if probes is not None and file_key(src) not in file_overrides(comp):
                probes.append(obj)
                n.build(probe_path(obj, version, build_dir), probe_rule(unit["compiler"], comp, src), src,
                        implicit=[stamp.as_posix(), *tools])
            if origs is not None:
                origs.append(orig_path(obj, build_dir))
                n.build(origs[-1], orig_rule(cc_rule(unit["compiler"], comp, src)), src, implicit=[stamp.as_posix(), *tools])
        elif src.endswith(".s"):
            n.build(obj, f"as_{unit['compiler']}", src, implicit=[stamp.as_posix(), *macros])
        else:
            raise SystemExit(f"{name}: don't know how to build {src}")
    return obj_paths


class ShiftLink:
    """What a shifted link of unit `name` needs, derived from splat's script (tools/shift.py ld): the blob (the source of
    the script's last bss object) it cuts, the cut copy it writes into the tree and the object the script names for it
    (in splat's tree: `link_script` rebases the whole script into the build tree afterwards), the manifest, and the
    arguments of the pads (`--pads LIST` or `--seed N`, normalized)."""

    def __init__(self, name, ld_path, opts, build_dir, version, args):
        blob_obj, _ = shift.last_bss_object(ld_path.read_text())
        self.blob_object = blob_obj
        self.bss_source = dict(parse_ld_objects(ld_path.read_text(), opts["build_path"]))[blob_obj]
        stem = Path(self.bss_source).name[:-len(".s")] + ".trim.s"
        self.trim_object = f"{opts['build_path']}/shift/{stem}.o"
        self.trim_source = f"{build_dir}/{name}/shift/{stem}"
        self.trim_tree_object = tree_path(self.trim_object, version, build_dir)
        self.manifest = f"{build_dir}/{name}.shift.json"
        self.per_object = "--per-object" in args.split()
        self.nonmatching = "--nonmatching" in args.split()
        self.splat = load_units(version)[name]["splat"]
        # per-object mode derives each input's original address range from the splat yaml (an input of the edge); a
        # non-matching tree also says which objects to measure: this tree's (built with NON_MATCHING) and the ones built without
        extra = [f"--splat {self.splat}"] if self.per_object else []
        if self.nonmatching:
            extra.append(f"--from-dir {default_build_dir(version)} --to-dir {build_dir} --orig-dir {build_dir}/orig")
        self.args = " ".join([args, *extra])


def shift_cli(seed, pads, default_tree, names, mode=None, nonmatching=False):
    """The validated `--shift-seed` / `--shift-pads` (and `--shift-mode`, default `section`) and `--nonmatching` as (arguments
    for tools/shift.py ld, the same as configure options in their normal spelling), or (None, ()) when none was given.
    `--nonmatching` (the tree's main is built with NON_MATCHING and laid out by what that makes of its objects) is per-input:
    the pads, if any, are per-object ones (`--shift-mode object`, the only one it takes), and none means zero pads.
    SystemExit on an option that cannot apply."""
    if seed is None and pads is None and not nonmatching:
        if mode is not None:
            raise SystemExit("--shift-mode: needs --shift-seed or --shift-pads")
        return None, ()
    flag = "--shift-seed" if seed is not None else "--shift-pads" if pads is not None else "--nonmatching"
    if default_tree:
        raise SystemExit(f"{flag}: only with a --build-dir other than the default tree (the matching build must "
                         f"stay unshifted)")
    if SHIFT_UNIT not in names:
        raise SystemExit(f"{flag}: only {SHIFT_UNIT} shifts, and it is not among the units to build")
    if nonmatching and (mode or "object") != "object":
        raise SystemExit(f"--shift-mode {mode} with --nonmatching: a non-matching build moves the inputs of a section "
                         f"differently (a changed function moves what follows it in its object only), which only the "
                         f"per-input layout (`--shift-mode object`) can say")
    per_object = "--per-object " if nonmatching or (mode or "section") == "object" else ""
    marker = " --nonmatching" if nonmatching else ""
    try:
        if seed is not None:
            shift.seed_pads(seed)
            return f"{per_object}--seed {seed}{marker}", (flag, str(seed))
        if pads is None:
            return f"{per_object}--pads {','.join(['0x0'] * len(shift.SECTIONS))}{marker}", ()
        value = ",".join(f"{v:#x}" for v in shift.parse_pads(pads).values())
    except shift.ShiftError as e:
        raise SystemExit(f"{flag}: {e}") from None
    return f"{per_object}--pads {value}{marker}", (flag, value)


class ShiftSyms:
    """What rebasing the absolute-symbol lists of a shifted tree needs (tools/shift.py syms): the manifest of
    `shift_ld` (written by the shift unit's link script edge, so main's lists depend only on it, not on the shifted
    main.elf) and the ORIGINAL layout, which tools/shift.py derives from the shift unit's splat yaml (a committed file,
    so no build output of the default tree is an input)."""

    def __init__(self, version, build_dir):
        self.manifest = f"{build_dir}/{SHIFT_UNIT}.shift.json"
        self.splat = load_units(version)[SHIFT_UNIT]["splat"]

    def edge(self, n, src, out):
        """One `shift_syms` edge: the list `src` rebased into `out`. Returns `out`."""
        n.build(out, "shift_syms", src, implicit=[SHIFT, self.manifest, self.splat],
                variables={"manifest": self.manifest, "splat": self.splat})
        return out


class ShiftTree:
    """The census and the fixups of a shifted tree (tools/absrefs.py --build-dir, tools/shift.py fixup). The census reads the
    tree's objects and maps (so it comes after every link, and the fixups after it); each payload's objcopy writes
    `<payload>.unfixed.bin` and its `shift_fixup` edge writes the payload itself, which psxexe / arc_pack take. The edges
    that make the census are declared by `census_edge`, once, when every unit has said what it scans (`scan`)."""

    def __init__(self, version, build_dir):
        self.version, self.build_dir = version, build_dir
        self.census = f"{build_dir}/absrefs.json"
        self.manifest = f"{build_dir}/{SHIFT_UNIT}.shift.json"
        self.splat = load_units(version)[SHIFT_UNIT]["splat"]
        self.units, self.inputs = [], []

    def place(self, n, name, map_path, elf_path, from_dir):
        """The placement check of unit `name`'s link (tools/shift.py place): a stamp the census waits for, so a link that
        did not put every input where the manifest predicts fails the build before anything is patched."""
        stamp = f"{self.build_dir}/{name}.placed"
        n.build(stamp, "shift_place", None, implicit=[SHIFT, ABSREFS, self.manifest, self.splat, map_path, elf_path],
                variables={"manifest": self.manifest, "splat": self.splat, "map": map_path, "elf": elf_path,
                           "from_dir": from_dir, "to_dir": self.build_dir})
        self.inputs.append(stamp)

    def scan(self, name, objects, linked, lists):
        """Unit `name` is scanned by the census: its `objects`, the link outputs `linked` (map, ELF) and the unrebased
        absolute-symbol `lists` it reads."""
        self.units.append(name)
        self.inputs += [*objects, *linked, *lists]

    def fixup(self, n, name, raw, out, load_address=None):
        """One `shift_fixup` edge: the payload `raw` (objcopy's) patched into `out`; the counts of what it patched go to
        `<out>.fixup.json`, an implicit output (`shift.py check` reads them)."""
        stats = f"{out}.fixup.json"
        n.build(out, "shift_fixup", raw, implicit=[SHIFT, ABSREFS, self.manifest, self.splat, self.census],
                implicit_outputs=[stats],
                variables={"census": self.census, "manifest": self.manifest, "splat": self.splat, "unit": name,
                           "stats": stats,
                           "load": f"--load-address 0x{load_address:08x}" if load_address is not None else ""})
        return out

    def census_edge(self, n):
        """The one census edge. Inputs: everything it reads (objects, maps, ELFs, the lists, the acknowledged list's
        `not_address` entries, the overlay inventory, the manifest and the splat yaml) and the tools; none is a build output
        of the default tree except splat's own lists."""
        read = [SHIFT, ABSREFS, OVL_SYMBOLS, self.manifest, self.splat, f"config/overlays.{self.version}.yaml",
                f"config/units.{self.version}.yaml", f"config/shift_acknowledged.{self.version}.yaml"]
        n.build(self.census, "shift_census", None, implicit=[*read, *dict.fromkeys(self.inputs)],
                variables={"version": self.version, "build_dir": self.build_dir, "manifest": self.manifest,
                           "splat": self.splat, "units": " ".join(f"--unit {u}" for u in self.units)})
        return self.census


def link_script(n, name, ld_path, version, build_dir, shift_cfg=None, measured=()):
    """The linker script unit `name` links with (`ld_path`: splat's, repo-relative). In the default tree that is
    splat's own; in another tree it is a copy in that tree with the object paths moved there (one `rebase_ld`
    edge). This is the one place that decides which script a unit links with: with `shift_cfg` (a ShiftLink from
    `shift_link`) the copy is made from the shifted script (one `shift_ld` edge, tools/shift.py) instead of splat's;
    `measured` are the objects that edge reads (a non-matching tree's: every object of the unit, built before the layout)."""
    if build_dir == default_build_dir(version):
        return ld_path.as_posix()
    out = tree_path(os.path.normpath(ld_path), version, build_dir)  # splat's path is config/../build/..: unfold it
    src = ld_path.as_posix()
    if shift_cfg:
        src = f"{build_dir}/{name}.shift.ld"
        n.build(src, "shift_ld", ld_path.as_posix(),
                implicit=[SHIFT, shift_cfg.bss_source, *([shift_cfg.splat] if shift_cfg.per_object else []), *measured],
                implicit_outputs=[shift_cfg.trim_source, shift_cfg.manifest],
                variables={"bss_source": shift_cfg.bss_source, "trim_source": shift_cfg.trim_source,
                           "trim_object": shift_cfg.trim_object, "manifest": shift_cfg.manifest,
                           "shift_args": shift_cfg.args})
    n.build(out, "rebase_ld", src, implicit=[LD_REBASE],
            variables={"from_dir": default_build_dir(version), "to_dir": build_dir})
    return out


def build_unit(n, name, unit, version, comp, probes=None, build_dir=None, shift_args=None, tree=None, aliases=(), code_only=False):
    """A PS-X EXE: ld -> objcopy -> psxexe.py. Returns the output path. `shift_args` (a shifted tree: see
    `shift_cli`) links the unit with the shifted script of tools/shift.py ld and its trimmed bss object instead of the
    blob's, with its absolute-symbol lists rebased (tools/shift.py syms) into the tree, and patches its payload between
    objcopy and psxexe (tools/shift.py fixup: one edge, the census of `tree`, a ShiftTree, made here when not given).
    `aliases` (the second-link-name files, for the EXE the overlays link against) become its own `ALIAS = TARGET;` script
    (tools/ovl_symbols.py aliases), so its C may use the alias as well (m7-funcretry1)."""
    build_dir = build_dir or default_build_dir(version)
    stamp, splat_ld, extras, opts = splat_paths(unit["splat"], code_only=code_only)
    stamp, splat_ld = stamp.relative_to(ROOT), splat_ld.relative_to(ROOT)
    extras = [e.relative_to(ROOT) for e in extras]
    cfg = ShiftLink(name, splat_ld, opts, build_dir, version, shift_args) if shift_args else None
    origs = [] if cfg and cfg.nonmatching else None
    obj_paths = build_objects(n, name, unit, opts, stamp, splat_ld, comp, probes, version, build_dir, origs)
    original_lists = [os.path.normpath(e) for e in extras]
    if cfg:
        obj_paths = [o for o in obj_paths if o != tree_path(cfg.blob_object, version, build_dir)] + [cfg.trim_tree_object]
        n.build(cfg.trim_tree_object, f"as_{unit['compiler']}", cfg.trim_source, implicit=macro_includes())
        rebase = ShiftSyms(version, build_dir)
        extras = [Path(rebase.edge(n, os.path.normpath(e), tree_path(os.path.normpath(e), version, build_dir)))
                  for e in extras]
    # the layout of a non-matching tree comes from its objects (this tree's, and the matching ones next to them), so they are
    # built before the shift_ld edge; the trimmed blob's object is the edge's own output
    measured = [o for o in obj_paths if o != cfg.trim_tree_object] + origs if origs is not None else ()
    ld_path = link_script(n, name, splat_ld, version, build_dir, cfg, measured)
    out_dir = build_dir
    elf, binf, exe = f"{out_dir}/{name}.elf", f"{out_dir}/{name}.bin", f"{out_dir}/{unit['exe']}"
    map_path = f"{out_dir}/{name}.map"
    if aliases:
        alias_ld = f"{out_dir}/{name}.aliases.ld"
        n.build(alias_ld, "alias_script", list(aliases), implicit=[OVL_SYMBOLS])
        extras = [*extras, Path(alias_ld)]
    ldflags = " ".join([f"-T {ld_path}", *(f"-T {e}" for e in extras), f"-e {unit['entry']}", f"-Map {map_path}"])
    n.build(elf, "ld", obj_paths, implicit=[ld_path, *(e.as_posix() for e in extras)],
            implicit_outputs=[map_path] if cfg else None, variables={"ldflags": ldflags})
    if cfg:
        tree = tree or ShiftTree(version, build_dir)
        tree.place(n, name, map_path, elf, default_build_dir(version))
        tree.scan(name, obj_paths, [map_path], original_lists)
        raw = f"{out_dir}/{name}.unfixed.bin"
        n.build(raw, "objcopy", elf)
        tree.fixup(n, name, raw, binf)
    else:
        n.build(binf, "objcopy", elf)
    hdr = unit["header"]
    n.build(exe, "psxexe", binf, implicit=[elf, PSXEXE],
            variables={"elf": elf, "region": hdr["region"], "sp": f"0x{hdr['sp']:08x}"})
    return exe


def build_overlay(n, name, unit, version, comp, build_dir=None, shifted=False, tree=None, code_only=False):
    """An overlay payload: ld against main's symbols -> objcopy -> <build dir>/ovl/<id>.bin. `shifted` (the tree shifts
    main: `shift_cli`) links it against its filtered undefined-symbol list rebased (tools/shift.py syms) into
    <build dir>/ovl/<id>.undefined.shift.ld, and patches the payload (objcopy writes <id>.unfixed.bin; tools/shift.py
    fixup writes <id>.bin: the census of `tree`, a ShiftTree, made here when not given).

    `main_symbols_script` is the resident EXE's symbol table as a linker script. splat's own
    undefined-symbol scripts are filtered first (tools/ovl_symbols.py) so that every name main.elf
    defines comes from there, not from an absolute in the overlay's link.
    """
    build_dir = build_dir or default_build_dir(version)
    stamp, splat_ld, extras, opts = splat_paths(unit["splat"], code_only=code_only)
    stamp, splat_ld = stamp.relative_to(ROOT), splat_ld.relative_to(ROOT)
    extras = [e.relative_to(ROOT).as_posix() for e in extras]
    obj_paths = build_objects(n, name, unit, opts, stamp, splat_ld, comp, version=version, build_dir=build_dir)
    ld_path = link_script(n, name, splat_ld, version, build_dir)
    main_elf = f"{build_dir}/{unit['symbols_from']}.elf"
    main_syms = main_symbols_script(version, unit["symbols_from"], build_dir)
    out_dir = f"{build_dir}/ovl"
    undef, elf = f"{out_dir}/{name}.undefined.ld", f"{out_dir}/{name}.elf"
    map_path = f"{out_dir}/{name}.map"
    binf = tree_path(unit["output"], version, build_dir)
    baseline = unit["baseline"]  # the original layout, for filter's consistency check
    n.build(undef, "filter_undefined", extras, implicit=[main_elf, *baseline, OVL_SYMBOLS],
            variables={"elf": main_elf, "baseline": " --baseline ".join(baseline)})
    original = undef
    if shifted:
        undef = ShiftSyms(version, build_dir).edge(n, undef, f"{out_dir}/{name}.undefined.shift.ld")
    ldflags = " ".join([f"-T {ld_path}", f"-T {undef}", f"-T {main_syms}",
                        f"-e 0x{unit['vram']:08x}", f"-Map {map_path}"])
    n.build(elf, "ld", obj_paths, implicit=[ld_path, undef, main_syms],
            implicit_outputs=[map_path] if shifted else None, variables={"ldflags": ldflags})
    if shifted:
        tree = tree or ShiftTree(version, build_dir)
        tree.scan(name, obj_paths, [map_path], [original])
        raw = f"{out_dir}/{name}.unfixed.bin"
        n.build(raw, "objcopy", elf)
        tree.fixup(n, name, raw, binf, unit["vram"])
    else:
        n.build(binf, "objcopy", elf)
    return binf


def archive_names(units, names, version, requested):
    """Archives to build: all 205 for a full build; with --unit, those that hold a code chunk and
    whose code chunks all belong to the selected overlays (archives without code are skipped)."""
    if not requested:
        return build_arc.all_archives(version)
    selected = {u for u in names if units[u].get("overlay")}
    chunks = build_arc.code_chunks(version)
    return sorted(a for a, slots in chunks.items() if all(u["id"] in selected for u in slots.values()))


def build_archive(n, name, unit_by_id, version, build_dir=None):
    """One archive: the unpacked manifest and data files plus the built payload of each code chunk.
    Returns the output path (<build dir>/disc/CDDATA/DAT/<NAME>)."""
    build_dir = build_dir or default_build_dir(version)
    out = tree_path(build_arc.out_path(version, name), version, build_dir)
    slots = build_arc.code_chunks(version).get(name, {})
    payloads = {index: tree_path(unit_by_id[u["id"]]["output"], version, build_dir)
                for index, u in sorted(slots.items())}
    data = build_arc.data_inputs(version, name)
    n.build(out, "arc_pack", data[0], implicit=[*data[1:], *payloads.values(), BUILD_ARC, "tools/mmlarc.py"],
            variables={"version": version, "name": name,
                       "payloads": " ".join(f"--payload {i}={p}" for i, p in payloads.items())})
    return out


def build_disc_image(n, built, version, build_dir=None):
    """The rebuilt disc image: every built file written into a copy of the user's BIN. Returns its path."""
    build_dir = build_dir or default_build_dir(version)
    cfg = load_yaml(f"config/disc.{version}.yaml")
    base, cue = cfg["bin"], cfg["cue"]  # the image and the cue the command reads (patch_image.patch)
    xml = (Path(cfg["extract_dir"]).with_name("disc.xml")).as_posix()
    for needed in (base, cue, xml):
        if not (ROOT / needed).exists():
            raise SystemExit(f"{needed} is missing (run `make extract`)")
    out = f"{build_dir}/MML.bin"
    variables = {"version": version}
    if build_dir != default_build_dir(version):  # patch_image matches the built files by their path under the tree
        variables["build_dir"] = build_dir
    n.build(out, "disc_image" if build_dir == default_build_dir(version) else "disc_image_tree", built,
            implicit=[xml, base, cue, PATCH_IMAGE, CDSECTOR, f"config/disc.{version}.yaml"],
            implicit_outputs=[f"{build_dir}/MML.cue"], variables=variables)
    n.build("disc", "phony", out)
    return out


def unit_category(name, unit):
    """The objdiff progress category of a link unit: logo, main, or the overlay's kind."""
    return OVERLAY_CATEGORY[unit["kind"]] if unit.get("overlay") else name


def build_expected(n, name, unit, code_only=False):
    """The expected (target) objects of one unit, for objdiff (tools/expected.py).

    One full-disassembly splat run writes a `.s` per C segment; each is assembled with the unit's own
    `as` rule into `expected/...` at the path of the build's object. Returns the objdiff units, one per
    C object: {name, source, base, target, category}.
    """
    stamp, ld_path, _, opts = splat_paths(unit["splat"], code_only=code_only)
    c_objs = [(obj, src) for obj, src in parse_ld_objects(ld_path.read_text(), opts["build_path"])
              if src.endswith(".c")]
    out = f"expected/split/{name}"
    inputs = [os.path.normpath(p.relative_to(ROOT)) for p in splat_inputs(unit["splat"])[0]]
    asms = [expected.asm_path(out, opts["src_path"], src).as_posix() for _, src in c_objs]
    split_stamp = f"{out}/{expected.STAMP}"
    if not code_only:
        n.build([split_stamp, *asms], "splat_full", inputs[0], implicit=[*inputs[1:], EXPECTED],
                variables={"yaml": inputs[0], "out_dir": out})
    macros = sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "include").glob("*.inc"))
    units = []
    for (obj, src), asm in zip(c_objs, asms):
        target = expected.target_path(obj)
        n.build(target, f"as_{unit['compiler']}", asm, implicit=[split_stamp, *macros])
        units.append({"name": f"{name}/{Path(src).stem}", "source": src, "base": obj, "target": target,
                      "category": unit_category(name, unit)})
    return units


def objdiff_config(units):
    """objdiff.json: one unit per C object (base = the built object, target = the expected one)."""
    used = dict.fromkeys(u["category"] for u in units)
    cats = [{"id": c, "name": OBJDIFF_CATEGORIES[c]} for c in OBJDIFF_CATEGORIES if c in used]
    return {
        "$schema": "https://raw.githubusercontent.com/encounter/objdiff/main/config.schema.json",
        "custom_make": "ninja",
        "build_target": True,
        "build_base": True,
        "watch_patterns": ["src/**/*.c", "src/**/*.h", "include/**/*.h", "include/**/*.inc"],
        "units": [{"name": u["name"], "target_path": u["target"], "base_path": u["base"],
                   "metadata": {"source_path": u["source"], "progress_categories": [u["category"]]}}
                  for u in units],
        "progress_categories": cats,
    }


def link_aliases(version):
    """[the overlays' second-link-name file] (`config/link_aliases.<version>.txt`, tools/ovl_symbols.py "Second link names"), or []
    for a version without one."""
    path = f"config/link_aliases.{version}.txt"
    return [path] if (ROOT / path).is_file() else []


def is_resident(units, name):
    """True for the EXE the overlays link against (an overlay's `symbols_from`): its link takes the second link names too."""
    return any(u.get("overlay") and u.get("symbols_from") == name for u in units.values())


def main_symbols_script(version, unit, build_dir=None):
    return f"{build_dir or default_build_dir(version)}/{unit}.symbols.ld"


def regeneration_inputs(units, names, version, archives=(), disc_image=False, code_only=False):
    """Everything whose change must re-run configure.py (and so splat), deduplicated, in order."""
    found = ["configure.py", f"config/units.{version}.yaml", "config/compilers.yaml", EXPECTED, SPLAT]
    if disc_image:  # its `bin`, `cue` and `extract_dir` name the paths the image edge depends on
        found.append(f"config/disc.{version}.yaml")
    overlays = [n for n in names if units[n].get("overlay")]
    if overlays and not code_only:
        # what extraction reads: the payloads are cut out of these archives by these scripts
        found += [f"config/overlays.{version}.yaml", "tools/extract_ovl.py", "tools/mmlarc.py"]
        found += [units[n]["archive"] for n in overlays]
        found += link_aliases(version)  # the export edge's --aliases flag is written only when the file exists
    if any(is_resident(units, n) for n in names):
        found += link_aliases(version)  # the resident EXE's alias script edge too (deduplicated below)
    if archives:
        # what unpacking reads: the archives, the inventory naming the code chunks, the unpacker
        found += [f"config/overlays.{version}.yaml", BUILD_ARC, "tools/mmlarc.py"]
        found += [(build_arc.archive_dir(version) / a).relative_to(ROOT).as_posix() for a in archives]
    for name in names:
        inputs = splat_inputs(units[name]["splat"])[0]
        if code_only:
            inputs = [p for i, p in enumerate(inputs) if i != 1]  # raw payload is never an input here
        found += [os.path.normpath(p.relative_to(ROOT)) for p in inputs]
    return list(dict.fromkeys(found))


def write_regeneration_edge(n, inputs, argv, ninja_file="build.ninja"):
    """The ninja file depends on `inputs`, so plain `ninja` re-runs configure.py (extraction, splat) first."""
    n.build(ninja_file, "configure", implicit=inputs, variables={"args": " ".join(argv)})


def regeneration_argv(argv, build_dir, shift_argv=()):
    """`argv` with the `--build-dir` argument (any spelling argparse accepts: `--build-dir D`, `--build-dir=D`, an
    abbreviation) replaced by the validated, normalized `build_dir`, and the shift option, if any, by `shift_argv` (its
    normalized `[flag, value]`), so the regeneration command never carries the raw spelling."""
    replace = {"--build-dir": ["--build-dir", build_dir]}
    if shift_argv:
        replace[shift_argv[0]] = list(shift_argv)
    out, i = [], 0
    while i < len(argv):
        flag, eq, _ = argv[i].partition("=")
        name = next((o for o in replace if len(flag) >= 3 and flag.startswith("--") and o.startswith(flag)), None)
        if name:
            out += replace[name]
            i += 1 if eq else 2
        else:
            out.append(argv[i])
            i += 1
    return out


def functional_elsewhere(units, compilers, names, version):
    """{unit: [FUNCTIONAL function names]} of the C sources of the units a non-matching tree builds as the matching build does
    (every unit but `SHIFT_UNIT`: LOGO and the overlays, whose INCLUDE_ASM stays): what tools/progress.py reads from the real
    preprocessor with and without NON_MATCHING. A source it cannot read is a warning, not a failure."""
    import progress  # imports this module: only when a non-matching tree is configured
    found = {}
    for name in names:
        if name == SHIFT_UNIT:
            continue
        unit = units[name]
        _, ld_path, _, opts = splat_paths(unit["splat"])
        for _, src in parse_ld_objects(ld_path.read_text(), opts["build_path"]):
            if not src.endswith(".c"):
                continue
            comp = unit_compiler(compilers, unit["compiler"], src, version)
            try:
                tiers = progress.classify_source(src, cpp_flags(comp, file_settings(comp, src)[0]), ROOT)
            except progress.ScanError as e:
                print(f"configure: --nonmatching: cannot read {src} for FUNCTIONAL functions: {e}", file=sys.stderr)
                continue
            found.setdefault(name, []).extend(sorted(f for f, t in tiers.items() if t == "functional"))
    return {u: fns for u, fns in found.items() if fns}


def select_units(units, requested):
    """Unit names to build: the request (default: all), plus the unit each overlay takes symbols from."""
    names = list(requested) if requested else list(units)
    unknown = [u for u in names if u not in units]
    if unknown:
        raise SystemExit(f"unknown unit(s): {', '.join(unknown)} (have {', '.join(units)})")
    for name in list(names):
        dep = units[name].get("symbols_from")
        if dep and dep not in names:
            names.insert(0, dep)
    # EXEs first: an overlay's link edge names main.elf, which must already be declared
    return sorted(dict.fromkeys(names), key=lambda u: bool(units[u].get("overlay")))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--unit", action="append", help="link unit(s) to configure (default: all)")
    ap.add_argument("--force-splat", action="store_true", help="re-run splat even if its output is current")
    ap.add_argument("--code-only", action="store_true", default=bool(os.environ.get("MML_CODE_ONLY")),
                    help="use a verified revision snapshot; omit extraction, splat and disc/archive edges")
    ap.add_argument("--build-dir", help="put every output under this directory (default build/<version>); "
                                        "writes <dir>/build.ninja instead of build.ninja")
    shift_group = ap.add_mutually_exclusive_group()
    shift_group.add_argument("--shift-seed", type=shift.number, metavar="N",
                             help=f"link {SHIFT_UNIT} shifted by pads derived from this seed (tools/shift.py); needs a "
                                  "--build-dir other than the default")
    shift_group.add_argument("--shift-pads", metavar="RO,TEXT,DATA,SDATA,BSS",
                             help=f"link {SHIFT_UNIT} shifted by these pads (hex or decimal, multiples of 0x10); "
                                  "needs a --build-dir other than the default; 0,0,0,0,0 is the normal link")
    ap.add_argument("--nonmatching", action="store_true",
                    help=f"build {SHIFT_UNIT} with -DNON_MATCHING (the FUNCTIONAL functions are C) and lay it out by what that makes of "
                         "its objects (tools/shift.py ld --nonmatching), on top of --shift-seed / --shift-pads if given; needs a "
                         "--build-dir other than the default")
    ap.add_argument("--shift-mode", choices=shift.MODES, metavar="{section,object}",
                    help="with --shift-seed / --shift-pads: `section` (default; a pad before each of main's five sections) or "
                         "`object` (a pad before every input statement of main's link script, per object and section; "
                         "--shift-pads then pads each section's first input)")
    args = ap.parse_args(argv)
    build_dir = resolve_build_dir(args.build_dir, args.version)
    default_tree = build_dir == default_build_dir(args.version)
    if args.code_only:
        if args.version != "us" or not default_tree or args.force_splat or args.nonmatching or args.shift_seed is not None or args.shift_pads:
            ap.error("--code-only requires the default matching US tree and forbids --force-splat")
        sys.path.insert(0, str(ROOT / "tools/mjs"))
        import codesnap
        codesnap.require_checkout(ROOT)
    ninja_file = "build.ninja" if default_tree else f"{build_dir}/build.ninja"

    units = load_units(args.version)
    compilers = load_yaml("config/compilers.yaml")
    names = select_units(units, args.unit)
    if args.code_only:
        if 'logo' in (args.unit or ()):  # --unit is repeatable: a list
            ap.error('LOGO contains pictures; use the normal --home-only preparation')
        names = [name for name in names if name != 'logo']
    shift_args, shift_argv = shift_cli(args.shift_seed, args.shift_pads, default_tree, names, args.shift_mode, args.nonmatching)

    overlays = [units[u] | {"id": u} for u in names if units[u].get("overlay")]
    if overlays and not args.code_only:
        inventory = {u["id"]: u for u in extract_ovl.load_units(args.version)}
        written = extract_ovl.ensure_payloads([inventory[o["id"]] for o in overlays], args.version)
        if written:
            print(f"configure: extracted {len(written)} overlay payload(s)", file=sys.stderr)
    if not args.code_only:
        ensure_splat([units[u]["splat"] for u in names], args.force_splat)
    archives = [] if args.code_only else archive_names(units, names, args.version, args.unit)
    unpacked = [] if args.code_only else build_arc.ensure_unpacked(args.version, archives)
    if unpacked:
        print(f"configure: unpacked {len(unpacked)} archive(s) into extract/{args.version}/arc", file=sys.stderr)

    if args.nonmatching:
        elsewhere = functional_elsewhere(units, compilers, names, args.version)
        print("configure: --nonmatching: " + ("FUNCTIONAL functions in other units are not built as C in this tree (their "
              "INCLUDE_ASM stays): " + "; ".join(f"{u}: {', '.join(fns)}" for u, fns in elsewhere.items())
              if elsewhere else "no FUNCTIONAL function in LOGO or an overlay (those stay as in the matching build)"),
              file=sys.stderr)
    (ROOT / ninja_file).parent.mkdir(parents=True, exist_ok=True)
    with open(ROOT / ninja_file, "w") as f:
        n = ninja_syntax.Writer(f, width=120)
        n.comment("Generated by configure.py -- do not edit.")
        n.variable("ninja_required_version", "1.10")
        if not default_tree:  # .ninja_log and .ninja_deps live in the tree, not next to the default graph's
            n.variable("builddir", build_dir)
        write_shared_rules(n, None if default_tree else build_dir, bool(shift_args))
        for compiler in dict.fromkeys(units[u]["compiler"] for u in names):
            write_compiler_rules(n, compiler, unit_compiler(compilers, compiler),
                                 args.nonmatching and compiler == units[SHIFT_UNIT]["compiler"])
        outputs, declared, exes, arcs, diff_units, probes = [], set(), [], [], [], []
        tree = ShiftTree(args.version, build_dir) if shift_args else None
        for name in names:
            unit = units[name]
            if unit.get("overlay"):
                syms = main_symbols_script(args.version, unit["symbols_from"], build_dir)
                if syms not in declared:
                    aliases = link_aliases(args.version)
                    n.build(syms, "export_symbols", f"{build_dir}/{unit['symbols_from']}.elf",
                            implicit=[OVL_SYMBOLS, *aliases],
                            variables={"aliases": " ".join(f"--aliases {a}" for a in aliases)})
                    declared.add(syms)
                outputs.append(build_overlay(n, name, unit, args.version, unit_compiler(compilers, unit["compiler"]),
                                             build_dir, bool(shift_args), tree, code_only=args.code_only))
            else:
                comp = unit_compiler(compilers, unit["compiler"])
                # the -G tripwire probes only the default tree (it checks the sources, which no tree changes)
                # the EXE the overlays link against links their second link names too (main's C may use them)
                resident = is_resident(units, name)
                exes.append(build_unit(n, name, unit, args.version, comp,
                                       probes if comp.get("g_provisional") and default_tree else None, build_dir,
                                       shift_args if name == SHIFT_UNIT else None, tree,
                                       link_aliases(args.version) if resident else (), code_only=args.code_only))
                outputs.append(exes[-1])
        if tree:
            tree.census_edge(n)
        for archive in archives:
            arcs.append(build_archive(n, archive, units, args.version, build_dir))
            outputs.append(arcs[-1])
        if not args.unit and not args.code_only:  # the image needs resources absent from a code-only tree
            build_disc_image(n, [*exes, *arcs], args.version, build_dir)
        if default_tree:  # the expected objects and objdiff.json belong to the one tree objdiff compares
            for name in names:
                diff_units += build_expected(n, name, units[name], code_only=args.code_only)
            n.build("expected", "phony", [u["target"] for u in diff_units])
            # the tripwire compares each of these objects with its -G64 twin (tools/gprobe.py); not part of `all`
            n.build("gprobe", "phony", [*probes, *(probe_path(o, args.version) for o in probes)])
        n.newline()
        n.build("all", "phony", outputs)
        n.default("all")
        n.newline()
        regen_inputs = regeneration_inputs(units, names, args.version, archives,
                                          disc_image=not args.unit and not args.code_only, code_only=args.code_only)
        regen_argv = sys.argv[1:] if argv is None else list(argv)
        if args.code_only and "--code-only" not in regen_argv:
            regen_argv.append("--code-only")
        if not default_tree:
            regen_argv = regeneration_argv(regen_argv, build_dir, shift_argv)
        write_regeneration_edge(n, regen_inputs, regen_argv, ninja_file)
    if default_tree and not args.unit:  # a partial build would leave objdiff.json (and the progress report) with a few units
        (ROOT / "objdiff.json").write_text(json.dumps(objdiff_config(diff_units), indent=2) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
