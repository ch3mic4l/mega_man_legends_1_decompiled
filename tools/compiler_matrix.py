#!/usr/bin/env python3
"""Compiler-pinning experiment harness (M2, docs/PLAN.md §1.5).

Compiles each function in the corpus manifest (tools/compiler_corpus/corpus.yaml) under every
combination of {cc1 version, --aspsx-version, -G, char signedness}, extracts the compiled
function's bytes and relocations from the resulting .o with pyelftools, and compares them
against the real target bytes -- read live from the gitignored extract, never stored anywhere in
the repo (docs/legal.md) -- with relocated fields masked out on both sides.

Pipeline (mirrors CLAUDE.md's "Compiler (provisional)" block exactly):

    $CPP -undef -nostdinc -Iinclude -DVERSION_US <src.c>   (CPP: configure.CPP)
     | bin/gcc-<cc1>/cc1 -O2 -G<g> {-funsigned-char|-fsigned-char} <base flags>
     | <venv python> tools/maspsx/maspsx.py --aspsx-version=<aspsx> --expand-div -G<g>
     | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -o <out.o> -

Char-signedness axis: CLAUDE.md's provisional pipeline lists `-funsigned-char` as optional (the
"signed" case being no flag at all). This harness instead always passes an explicit flag for both
modes: every pinned cc1's default for plain `char` on this target is already unsigned, so passing
no flag for "signed" mode silently made the two modes identical. `-fsigned-char` makes the
"signed" mode actually test the opposite of the default.

Why every stage is a real OS pipe, never a bare file path handed to maspsx.py: maspsx's own
stdin-vs-file autodetection (`sys.stdin.isatty()` in its main()) misfires when its stdin is a
non-tty pipe that is open but never closed -- e.g. inherited from a harness process's own
stdin, as happens when this script's subprocess calls don't explicitly redirect it. It then
blocks forever in `sys.stdin.readlines()` waiting for an EOF that never comes, instead of
falling back to the file argument. Chaining cc1's stdout directly into maspsx's stdin (via
`bash -c 'a | b | c | d'`, exactly like the shell pipeline above) sidesteps the ambiguity
entirely: maspsx's stdin is then a real pipe with a real EOF. This was hit and confirmed while
building this harness; don't "simplify" the pipeline back to intermediate files.

-G handling: cc1 gets `-G<n>` on its own command line (controls which of *its own* objects it
decides to place in small data). maspsx.py also needs to know `-G<n>`: it scans its own argv for
any `-G<digits>` token to set `sdata_limit` (see its main(), the `arg.startswith("-G")` branch),
which feeds its gp-relative-pseudo-op translation. We pass `-G<n>` as a trailing argument for
exactly this sniffing; maspsx does not otherwise interpret it as a flag with its own semantics.
The final `mipsel-linux-gnu-as` invocation is always `-G0`, exactly as CLAUDE.md's pipeline
specifies: by the assembler stage, every small-data placement decision has already been made by
cc1 and rewritten into concrete gp-relative or absolute forms by maspsx, so GNU as must not
re-decide small-data placement on its own.

Relocation masking: the compiled .o is the only side with a relocation table, so it alone
determines which words need masking; the identical mask is then applied to the corresponding
offset on the target side too (the target has no relocations of its own to consult). This also
covers the case docs/PLAN.md flags: a gp-relative access in the *target* binary against a symbol
this corpus function also references gp-relative still needs its offset masked, because the
compiled side's own R_MIPS_GPREL16 relocation at that same offset says so -- the mask location
comes from the compiled side, not from inspecting the target bytes for "does this look
gp-relative", which would be circular.
"""
from __future__ import annotations

import argparse
import csv
import dataclasses
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import yaml
from elftools.elf.elffile import ELFFile
from elftools.elf.descriptions import describe_reloc_type
from elftools.elf.relocation import RelocationSection

ROOT = Path(__file__).resolve().parents[1]
CORPUS_DIR = ROOT / "tools" / "compiler_corpus"
CORPUS_MANIFEST = CORPUS_DIR / "corpus.yaml"
EXTRACT_DISC = ROOT / "extract" / "us" / "disc"
ARCHIVE_DIR = EXTRACT_DISC / "CDDATA" / "DAT"
OVERLAYS_YAML = ROOT / "config" / "overlays.us.yaml"
MASPSX_PY = ROOT / "tools" / "maspsx" / "maspsx.py"
BUILD_DIR = ROOT / "build" / "compiler_matrix"

MAIN_EXE = "ROCK_NEO.EXE"
LOGO_EXE = "SLUS_006.03"

# Matrix axes, as docs/PLAN.md §1.5 lists them. Index 0 of each is the leading candidate.
CC1_VERSIONS = ["2.7.2-psx", "2.7.2-cdk", "2.6.3-psx", "2.8.1-psx"]
ASPSX_VERSIONS = ["2.56", "2.34", "2.67", "2.77"]
# -G, main only (overlays are always 0, logo is per-entry, default 0). Widened from {8, 4, 0} to
# extend docs/PLAN.md §1.5's axis per the user's approval (2026-09-28): the seed corpus's largest
# object is 4 bytes, so it can't discriminate above G4/G8, but func_80033f04 (found by
# tools/gpscan.py) passes 32/16/8-byte libgte objects to library calls, needing headroom up to G64
# to test whether a full-size declaration actually crosses the -G threshold. The first three
# entries are unchanged and keep their original order (index 0 is still the leading candidate) so
# existing CSV rows stay comparable; the new values are appended, not inserted.
G_VALUES = [8, 4, 0, 16, 24, 32, 64]
UNSIGNED_CHAR_VALUES = [True, False]

BASE_CC1_FLAGS = [
    "-quiet", "-mcpu=3000", "-fpeephole", "-ffunction-cse", "-fpcc-struct-return",
    "-fcommon", "-fverbose-asm", "-fgnu-linker", "-mgas", "-msoft-float", "-gcoff",
]
AS_FLAGS = ["-march=r3000", "-mtune=r3000", "-no-pad-sections", "-O1", "-G0"]

# docs/PLAN.md §1.5 "Compare with relocations masked": which bits of the 32-bit instruction word
# a given relocation type may legitimately differ in between an unlinked recompile and the linked
# target binary. R_MIPS_26 is the low 26 bits of a J-format instruction; HI16/LO16/GPREL16 are all
# a 16-bit immediate field occupying the word's low 16 bits.
RELOC_MASKS = {
    "R_MIPS_26": 0x03FFFFFF,
    "R_MIPS_HI16": 0xFFFF,
    "R_MIPS_LO16": 0xFFFF,
    "R_MIPS_GPREL16": 0xFFFF,
}


class CorpusError(ValueError):
    pass


@dataclasses.dataclass(frozen=True)
class Config:
    cc1: str
    aspsx: str
    g: int
    unsigned_char: bool

    def label(self) -> str:
        char = "uchar" if self.unsigned_char else "schar"
        return f"{self.cc1}_aspsx{self.aspsx}_G{self.g}_{char}"

    def cc1_dir(self) -> Path:
        return ROOT / "bin" / f"gcc-{self.cc1}"

    def char_flag(self) -> list[str]:
        return ["-funsigned-char"] if self.unsigned_char else ["-fsigned-char"]


@dataclasses.dataclass(frozen=True)
class CorpusFunction:
    name: str
    unit: str  # "main", "logo", or an overlay id
    symbol: str
    addr: int
    size: int
    fixed_g: int | None  # None for "main" (G is swept); a fixed value for logo/overlay
    tags: tuple
    source: Path
    notes: str = ""

    def configs_for(self, requested: list[Config]) -> list[Config]:
        """Restrict the requested config grid to what actually applies to this function: for
        "main", -G is a real axis so every requested G is tried; for "logo"/an overlay, -G is
        fixed per docs/PLAN.md §1.5, so every requested config collapses onto that one G value
        (de-duplicated, since several requested G's would otherwise repeat identical work)."""
        if self.unit == "main":
            return requested
        seen = set()
        out = []
        for cfg in requested:
            fixed = dataclasses.replace(cfg, g=self.fixed_g)
            if fixed not in seen:
                seen.add(fixed)
                out.append(fixed)
        return out


def load_overlays() -> dict:
    doc = yaml.safe_load(OVERLAYS_YAML.read_text())
    return {u["id"]: u for u in doc["units"]}


def load_corpus(manifest_path: Path = CORPUS_MANIFEST) -> list[CorpusFunction]:
    doc = yaml.safe_load(manifest_path.read_text())
    overlays = load_overlays()
    base = manifest_path.parent
    out = []
    names = set()
    for entry in doc.get("functions", []):
        name = entry["name"]
        if name in names:
            raise CorpusError(f"duplicate corpus function name {name!r}")
        names.add(name)
        unit = entry["unit"]
        if unit not in ("main", "logo") and unit not in overlays:
            raise CorpusError(f"{name}: unit {unit!r} is neither 'main', 'logo', nor a known "
                               f"overlay id in {OVERLAYS_YAML}")
        has_g = "g" in entry
        if unit == "main":
            if has_g:
                raise CorpusError(f"{name}: unit 'main' sweeps -G as a matrix axis; it may not "
                                   f"set a fixed 'g' in the manifest")
            fixed_g = None
        elif unit == "logo":
            fixed_g = int(entry.get("g", 0))
        else:  # overlay
            if has_g and int(entry["g"]) != 0:
                raise CorpusError(f"{name}: overlay unit {unit!r} is always -G0 per "
                                   f"docs/PLAN.md §1.5, got g={entry['g']!r}")
            fixed_g = 0
        source = (base / entry["source"]).resolve()
        if not source.is_file():
            raise CorpusError(f"{name}: source file {source} does not exist")
        out.append(CorpusFunction(
            name=name, unit=unit, symbol=entry.get("symbol", name),
            addr=int(entry["addr"]), size=int(entry["size"]), fixed_g=fixed_g,
            tags=tuple(entry.get("tags", [])), source=source, notes=entry.get("notes", ""),
        ))
    if not out:
        raise CorpusError(f"{manifest_path} has no functions")
    return out


# --------------------------------------------------------------------------------------------
# Target bytes: read live from the gitignored extract. Never write these bytes into the repo.
# --------------------------------------------------------------------------------------------

def _require_extract():
    if not EXTRACT_DISC.is_dir():
        raise CorpusError(f"{EXTRACT_DISC} not found -- run `make extract` first")


def main_exe_bytes(exe_name: str, addr: int, size: int) -> bytes:
    """Bytes at `addr` in a PS-X EXE (ROCK_NEO.EXE or SLUS_006.03), via tools/exeinfo.py's own
    header parsing and file-offset mapping (never a hand-rolled offset computation here)."""
    sys.path.insert(0, str(ROOT / "tools"))
    import exeinfo  # noqa: E402  (local import: keeps this module importable without exeinfo's own deps at load time)

    _require_extract()
    path = EXTRACT_DISC / exe_name
    if not path.is_file():
        raise CorpusError(f"{path} not found -- run `make extract` first")
    data = path.read_bytes()
    header = exeinfo.parse_header(data)
    off = exeinfo.file_offset(header, addr)
    if off is None:
        raise CorpusError(f"{exe_name}: vaddr {addr:#x} falls outside the loaded .text "
                           f"({header.t_addr:#x}..{header.t_addr + header.t_size:#x})")
    if off + size > len(data):
        raise CorpusError(f"{exe_name}: {addr:#x}+{size} runs past the end of the file")
    return data[off : off + size]


def overlay_bytes(unit_id: str, addr: int, size: int) -> bytes:
    """Bytes at `addr` inside an overlay's payload, via tools/mmlarc.py's own chunk walker
    (never a hand-rolled archive offset)."""
    sys.path.insert(0, str(ROOT / "tools"))
    import mmlarc  # noqa: E402

    _require_extract()
    overlays = load_overlays()
    unit = overlays.get(unit_id)
    if unit is None:
        raise CorpusError(f"unknown overlay unit {unit_id!r}")
    vram = int(unit["vram"], 16)
    archive_entry = unit["archives"][0]
    archive_path = ARCHIVE_DIR / archive_entry["archive"]
    if not archive_path.is_file():
        raise CorpusError(f"{archive_path} not found -- run `make extract` first")
    chunks = mmlarc.walk_archive(archive_path.read_bytes())
    chunk = chunks[archive_entry["chunk"]]
    payload = chunk.payload
    off = addr - vram
    if off < 0 or off + size > len(payload):
        raise CorpusError(f"{unit_id}: vaddr {addr:#x}+{size} falls outside the payload "
                           f"({vram:#x}..{vram + len(payload):#x})")
    return payload[off : off + size]


def target_bytes(fn: CorpusFunction) -> bytes:
    if fn.unit == "main":
        return main_exe_bytes(MAIN_EXE, fn.addr, fn.size)
    if fn.unit == "logo":
        return main_exe_bytes(LOGO_EXE, fn.addr, fn.size)
    return overlay_bytes(fn.unit, fn.addr, fn.size)


# --------------------------------------------------------------------------------------------
# Compile pipeline
# --------------------------------------------------------------------------------------------

@dataclasses.dataclass
class CompileResult:
    obj_path: Path | None
    log: str  # combined stderr from every pipeline stage, for a compile_error report
    ok: bool


def compile_function(fn: CorpusFunction, config: Config, work_dir: Path) -> CompileResult:
    cc1_bin = config.cc1_dir() / "cc1"
    if not cc1_bin.is_file():
        return CompileResult(None, f"cc1 not found: {cc1_bin} (run `make tools`?)", False)

    out_o = work_dir / "out.o"

    sys.path.insert(0, str(ROOT))
    import configure  # noqa: E402  (local import, like exeinfo above: the build's cpp, configure.CPP)
    cpp_cmd = [configure.CPP, "-undef", "-nostdinc", "-Iinclude", "-DVERSION_US", str(fn.source)]
    cc1_cmd = [str(cc1_bin), "-O2", f"-G{config.g}", *config.char_flag(), *BASE_CC1_FLAGS]
    maspsx_cmd = [sys.executable, str(MASPSX_PY), f"--aspsx-version={config.aspsx}", "--expand-div", f"-G{config.g}"]
    as_cmd = ["mipsel-linux-gnu-as", *AS_FLAGS, "-o", str(out_o), "-"]

    # A single `bash -c 'a | b | c | d'` pipeline (with pipefail), not four chained
    # subprocess.Popen()s wired together by hand -- see the module docstring for why maspsx
    # specifically must see a real pipe on its stdin, and this is the simplest way to give every
    # stage one.
    script = "set -o pipefail; " + " | ".join(
        shlex.join(cmd) for cmd in (cpp_cmd, cc1_cmd, maspsx_cmd, as_cmd)
    )
    proc = subprocess.run(["bash", "-c", script], cwd=ROOT, capture_output=True, text=True, timeout=60)
    if proc.returncode != 0 or not out_o.is_file():
        log = proc.stderr or f"pipeline exited {proc.returncode} with no stderr"
        return CompileResult(None, log, False)
    return CompileResult(out_o, proc.stderr, True)


# --------------------------------------------------------------------------------------------
# Object-file extraction (pyelftools) and masking
# --------------------------------------------------------------------------------------------

@dataclasses.dataclass(frozen=True)
class Reloc:
    offset: int  # byte offset from the start of the function's own bytes
    type: str  # e.g. "R_MIPS_HI16"


@dataclasses.dataclass
class ExtractedFunction:
    code: bytes
    relocs: tuple  # of Reloc


def extract_function(obj_path: Path, symbol: str) -> ExtractedFunction:
    """Pull one function's bytes and in-range relocations out of a relocatable .o, by symbol
    name -- never by a hand-guessed offset into the section."""
    with open(obj_path, "rb") as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name(".symtab")
        if symtab is None:
            raise CorpusError(f"{obj_path} has no .symtab")
        sym = None
        available = []
        for candidate in symtab.iter_symbols():
            available.append(candidate.name)
            if candidate.name == symbol:
                sym = candidate
                break
        if sym is None:
            raise CorpusError(f"symbol {symbol!r} not found in {obj_path} "
                               f"(have: {', '.join(n for n in available if n)})")
        size = sym["st_size"]
        if size == 0:
            raise CorpusError(f"symbol {symbol!r} in {obj_path} has size 0 -- cc1 should have "
                               f"emitted .ent/.end around it")
        shndx = sym["st_shndx"]
        section = elf.get_section(shndx)
        value = sym["st_value"]
        data = section.data()
        if value + size > len(data):
            raise CorpusError(f"symbol {symbol!r} in {obj_path}: {value:#x}+{size} runs past "
                               f"the end of section {section.name!r}")
        code = data[value : value + size]

        relocs = []
        for sec in elf.iter_sections():
            if not isinstance(sec, RelocationSection):
                continue
            if sec["sh_info"] != shndx:
                continue
            for entry in sec.iter_relocations():
                off = entry["r_offset"]
                if value <= off < value + size:
                    type_name = describe_reloc_type(entry["r_info_type"], elf)
                    relocs.append(Reloc(offset=off - value, type=type_name))
    return ExtractedFunction(code=code, relocs=tuple(relocs))


def mask_bytes(code: bytes, relocs) -> bytes:
    """Zero the bits `RELOC_MASKS` says a relocation's field may legitimately differ in, at each
    reloc's offset, in a copy of `code`. Relocation types this harness doesn't know how to mask
    are a hard error, not a silently-unmasked pass-through -- an unhandled reloc type would make
    a real difference look like a match, or vice versa."""
    buf = bytearray(code)
    for reloc in relocs:
        mask = RELOC_MASKS.get(reloc.type)
        if mask is None:
            raise CorpusError(f"don't know how to mask relocation type {reloc.type!r}")
        if reloc.offset < 0 or reloc.offset + 4 > len(buf) or reloc.offset % 4 != 0:
            raise CorpusError(f"relocation at offset {reloc.offset} doesn't fit a 4-byte-aligned "
                               f"word inside a {len(buf)}-byte function")
        word = int.from_bytes(buf[reloc.offset : reloc.offset + 4], "little")
        word &= ~mask & 0xFFFFFFFF
        buf[reloc.offset : reloc.offset + 4] = word.to_bytes(4, "little")
    return bytes(buf)


# --------------------------------------------------------------------------------------------
# Comparison
# --------------------------------------------------------------------------------------------

STATUSES = ("match", "mismatch", "compile_error", "size_mismatch")


@dataclasses.dataclass
class CellResult:
    function: str
    unit: str
    config: Config
    status: str
    differing_words: int | None
    log: str = ""


def compare_bytes(target: bytes, compiled: bytes, relocs) -> tuple:
    """Returns (status, differing_words). Masks are derived from the compiled side's own
    relocations (see the module docstring) and applied identically to both sides; a length
    mismatch is always a mismatch, checked before masking (which assumes equal-length buffers)."""
    if len(target) != len(compiled):
        return "size_mismatch", None
    masked_target = mask_bytes(target, relocs)
    masked_compiled = mask_bytes(compiled, relocs)
    if masked_target == masked_compiled:
        return "match", 0
    differing = sum(
        1 for i in range(0, len(masked_target), 4)
        if masked_target[i : i + 4] != masked_compiled[i : i + 4]
    )
    return "mismatch", differing


def run_cell(fn: CorpusFunction, config: Config, target: bytes) -> CellResult:
    work_dir = BUILD_DIR / fn.name / config.label()
    work_dir.mkdir(parents=True, exist_ok=True)
    result = compile_function(fn, config, work_dir)
    if not result.ok:
        return CellResult(fn.name, fn.unit, config, "compile_error", None, log=result.log)
    try:
        extracted = extract_function(result.obj_path, fn.symbol)
    except CorpusError as exc:
        return CellResult(fn.name, fn.unit, config, "compile_error", None, log=str(exc))
    status, differing = compare_bytes(target, extracted.code, extracted.relocs)
    return CellResult(fn.name, fn.unit, config, status, differing)


# --------------------------------------------------------------------------------------------
# Matrix driver
# --------------------------------------------------------------------------------------------

def build_config_grid(cc1s, aspsxs, gs, chars) -> list[Config]:
    return [Config(cc1=c, aspsx=a, g=g, unsigned_char=u)
            for c in cc1s for a in aspsxs for g in gs for u in chars]


def run_matrix(functions: list[CorpusFunction], configs: list[Config], jobs: int) -> list[CellResult]:
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    targets = {fn.name: target_bytes(fn) for fn in functions}
    cells = [(fn, cfg) for fn in functions for cfg in fn.configs_for(configs)]
    results = []
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        futures = [pool.submit(run_cell, fn, cfg, targets[fn.name]) for fn, cfg in cells]
        for future in futures:
            results.append(future.result())
    return results


def write_csv(results: list[CellResult], path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["function", "unit", "cc1", "aspsx", "g", "unsigned_char", "status", "differing_words"])
        for r in results:
            writer.writerow([r.function, r.unit, r.config.cc1, r.config.aspsx, r.config.g,
                              r.config.unsigned_char, r.status, "" if r.differing_words is None else r.differing_words])


def rank_configs(functions: list[CorpusFunction], requested_configs: list[Config],
                  results: list[CellResult]) -> list[tuple]:
    """Rank each *requested* candidate config (the full grid the user asked for, not the
    deduplicated set of configs actually run) over the *whole* corpus.

    A fixed-G function (logo/an overlay) only ever produces one `CellResult`, under its own
    effective config (see `CorpusFunction.configs_for`) -- grouping results by `r.config` directly
    (the earlier, buggy approach) would then credit that one result to only the single G-bucket it
    happened to run under, starving every other candidate G of a function -G doesn't even apply to.
    Each candidate is scored instead by looking up, for every function in the corpus, the cell
    that corresponds to *that function's own effective config* under the candidate (its fixed G if
    it has one, the candidate's G otherwise) -- so a fixed-G function contributes the same verdict
    to every candidate, exactly as docs/PLAN.md §1.5's "matches at least 90% of the corpus" decision
    rule needs.

    Returns `(config, matches, total)` tuples, most matches first."""
    index = {(r.function, r.config): r for r in results}
    total = len(functions)
    scored = []
    for candidate in requested_configs:
        matches = 0
        for fn in functions:
            eff_g = fn.fixed_g if fn.fixed_g is not None else candidate.g
            eff_config = dataclasses.replace(candidate, g=eff_g)
            cell = index[(fn.name, eff_config)]
            if cell.status == "match":
                matches += 1
        scored.append((candidate, matches, total))
    return sorted(scored, key=lambda row: row[1], reverse=True)


def print_summary(functions: list[CorpusFunction], requested_configs: list[Config],
                   results: list[CellResult]) -> None:
    ranked = rank_configs(functions, requested_configs, results)
    print(f"{len(results)} cell(s) run (deduplicated by effective config), {len(functions)} "
          f"function(s), {len(requested_configs)} candidate config(s)\n")
    print(f"{'config':45s} {'matches':>10s}")
    for config, matches, total in ranked:
        print(f"{config.label():45s} {matches:>4d}/{total:<4d}")


# --------------------------------------------------------------------------------------------
# --diff mode
# --------------------------------------------------------------------------------------------

def _objdump_lines(raw: bytes, base_addr: int) -> list[str]:
    """One disassembly line per 4-byte word, in order, starting at `base_addr` -- `diff_function`
    pairs `target_lines[i]` with `compiled_lines[i]` and treats `i * 4` as that pair's byte offset,
    so this must never skip a word. Plain `objdump -D` elides runs of zero words behind a single
    `...` line (which the `":\t" in ln` filter below then drops entirely), desynchronizing that
    index-to-offset mapping for every word after the first omitted run. `-z`
    (`--disassemble-zeroes`) turns that elision off."""
    with tempfile.NamedTemporaryFile(suffix=".bin") as tmp:
        tmp.write(raw)
        tmp.flush()
        proc = subprocess.run(
            ["mipsel-linux-gnu-objdump", "-D", "-b", "binary", "-m", "mips:3000", "-EL", "-z",
             f"--adjust-vma={base_addr:#x}", tmp.name],
            capture_output=True, text=True, check=True,
        )
    lines = [ln for ln in proc.stdout.splitlines() if ln.strip() and ":\t" in ln]
    return lines


def build_diff_rows(target_lines: list[str], compiled_lines: list[str], masked_by_word: dict) -> list[tuple]:
    """Pair up `target_lines[i]`/`compiled_lines[i]` by word index (padding the shorter side with
    "" past its end) and annotate each row whose word offset `i * 4` has a masked relocation.
    Returns `(target_line, compiled_line, marker)` tuples. Pure and side-effect-free so it's
    testable without spawning objdump."""
    rows = []
    n = max(len(target_lines), len(compiled_lines))
    for i in range(n):
        t = target_lines[i] if i < len(target_lines) else ""
        c = compiled_lines[i] if i < len(compiled_lines) else ""
        word_off = i * 4
        marker = ""
        if word_off in masked_by_word:
            marker = f"  <- masked ({', '.join(masked_by_word[word_off])})"
        rows.append((t, c, marker))
    return rows


def diff_function(fn: CorpusFunction, config: Config) -> int:
    target = target_bytes(fn)
    work_dir = BUILD_DIR / fn.name / (config.label() + "-diff")
    work_dir.mkdir(parents=True, exist_ok=True)
    result = compile_function(fn, config, work_dir)
    if not result.ok:
        print(f"compile_error under {config.label()}:\n{result.log}", file=sys.stderr)
        return 1
    extracted = extract_function(result.obj_path, fn.symbol)
    status, differing = compare_bytes(target, extracted.code, extracted.relocs)

    masked_by_word = {}
    for reloc in extracted.relocs:
        masked_by_word.setdefault(reloc.offset, []).append(reloc.type)

    target_lines = _objdump_lines(target, fn.addr)
    compiled_lines = _objdump_lines(extracted.code, fn.addr)

    print(f"{fn.name} ({fn.unit}) under {config.label()}: {status}"
          + (f", {differing} differing word(s)" if differing is not None else ""))
    print(f"{'target':<48s} compiled")
    for t, c, marker in build_diff_rows(target_lines, compiled_lines, masked_by_word):
        print(f"{t:<48s} {c}{marker}")
    return 0 if status == "match" else 1


# --------------------------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------------------------

def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--corpus", type=Path, default=CORPUS_MANIFEST, help="corpus manifest path")
    ap.add_argument("--function", action="append", dest="functions", help="restrict to this corpus function (repeatable)")
    ap.add_argument("--unit", action="append", dest="units", help="restrict to this unit (repeatable)")
    ap.add_argument("--cc1", action="append", dest="cc1s", choices=CC1_VERSIONS, help="restrict to this cc1 version (repeatable)")
    ap.add_argument("--aspsx", action="append", dest="aspsxs", choices=ASPSX_VERSIONS, help="restrict to this --aspsx-version (repeatable)")
    ap.add_argument("--g", action="append", dest="gs", type=int, choices=G_VALUES, help="restrict to this -G value for 'main' functions (repeatable)")
    ap.add_argument("--char", choices=["unsigned", "signed", "both"], default="both", help="char signedness to test")
    ap.add_argument("-j", "--jobs", type=int, default=4, help="parallel compile jobs (default 4)")
    ap.add_argument("--csv", type=Path, default=BUILD_DIR / "results.csv", help="CSV output path")
    ap.add_argument("--diff", metavar="FUNC", help="print a side-by-side disassembly for one function under one config, then exit")
    return ap.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    try:
        functions = load_corpus(args.corpus)
    except CorpusError as exc:
        print(f"compiler_matrix: {exc}", file=sys.stderr)
        return 1

    if args.functions:
        wanted = set(args.functions)
        functions = [f for f in functions if f.name in wanted]
        missing = wanted - {f.name for f in functions}
        if missing:
            print(f"compiler_matrix: unknown function(s): {', '.join(sorted(missing))}", file=sys.stderr)
            return 1
    if args.units:
        functions = [f for f in functions if f.unit in args.units]
    if not functions:
        print("compiler_matrix: no functions selected", file=sys.stderr)
        return 1

    chars = {"unsigned": [True], "signed": [False], "both": UNSIGNED_CHAR_VALUES}[args.char]
    cc1s = args.cc1s or CC1_VERSIONS
    aspsxs = args.aspsxs or ASPSX_VERSIONS
    gs = args.gs or G_VALUES

    if args.diff:
        matches = [f for f in functions if f.name == args.diff]
        if not matches:
            print(f"compiler_matrix: unknown function {args.diff!r}", file=sys.stderr)
            return 1
        fn = matches[0]
        config = Config(cc1=cc1s[0], aspsx=aspsxs[0], g=(fn.fixed_g if fn.fixed_g is not None else gs[0]), unsigned_char=chars[0])
        return diff_function(fn, config)

    configs = build_config_grid(cc1s, aspsxs, gs, chars)
    results = run_matrix(functions, configs, args.jobs)
    write_csv(results, args.csv)
    print(f"wrote {args.csv.relative_to(ROOT) if args.csv.is_relative_to(ROOT) else args.csv}\n")
    print_summary(functions, configs, results)

    errors = [r for r in results if r.status == "compile_error"]
    if errors:
        print(f"\n{len(errors)} cell(s) failed to compile; first: {errors[0].function} "
              f"under {errors[0].config.label()}:\n{errors[0].log}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
