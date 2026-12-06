# Shifted builds: how they work, the census of references that do not follow, how to read a failure

All of M5's tooling exists: the census and its tripwire (`tools/absrefs.py`, in `make check`), `tools/shift.py` (`ld`, `syms`, `fixup`,
`place`, `boundaries`, `check`), `make shift` / `make shift-check` (section and per-object pads) and `make nonmatching` /
`make nonmatching-check`, and the boot smoke (`tools/smoke.py`). This page is the reference; start with the overview, go to
"Reading a failure" (end of the page) when something is red.

## How it works

**Why references must follow.** A shifted build links main (`ROCK_NEO.EXE`) with its sections or objects at other addresses
(`make shift`: pads put there on purpose; `make nonmatching`: C code that changed size moves what follows it). A reference that goes
through a relocation follows the linker for free. A reference that holds a *number* does not: a `.word 0x800B51B0` in data, a `lui`/`addiu`
pair with literal halves, a `jal` written as a literal, a relocation against a symbol whose address is fixed in a list. The overlays
(loaded in fixed windows, calling into main by address) have the same problem. So a shifted tree needs a census of every such
reference, a rebased address for every fixed-address symbol, and a patch for every number; whatever the tools cannot repair they
refuse, never guess (a refusal names the site, see "Reading a failure"). The census is also a tripwire on the normal build: `make check` fails
when new C or asm introduces a fixed address, so main stays shiftable while functions become C.

**The pipeline**, in the order ninja runs it. `DIR` is the tree (`SHIFT_DIR`, default `build/us-shift`; `NONMATCHING_DIR`, default
`build/us-nonmatching`). A tree compiles and links everything itself; from the normal build it takes only splat's outputs
(`build/us/main.ld`, the `*.undefined_*` lists, the split `.s` files), never an object or an ELF.

| # | step | tool | reads | writes (in `DIR`) | detail |
|---|---|---|---|---|---|
| 0 | census of the normal build (tripwire) | `absrefs.py --check` (in `make check`) | `build/us` objects, maps, ELFs, splat's lists | a table / `--json`; fails against `config/shift_acknowledged.us.yaml` | "The list and the tripwire" |
| 1 | objects | the normal compile rules (`make nonmatching`: main's C files twice) | sources | `*.o`; `orig/…` is main's matching objects, nonmatching only | "Non-matching build" |
| 2 | layout | `shift.py ld` | `build/us/main.ld` (splat's script), splat's yaml, the bss blob source, `--pads` or `--seed` (nonmatching: both sets of objects) | `main.shift.ld`, the manifest `main.shift.json`, `main/shift/88958.bss.trim.s` (assembled to `.o`) | "The shifted link of main", "Per-object mode" |
| 3 | symbol lists | `shift.py syms` | manifest, splat's yaml, main's `*.undefined_*_auto.txt`, each overlay's filtered `<id>.undefined.ld` | `main.undefined_{syms,funcs}_auto.txt`, `ovl/<id>.undefined.shift.ld` | "The absolute-symbol lists" |
| 4 | link | `ld` (via `main.ld`, the rebased copy of `main.shift.ld`) | objects, rebased lists; overlays link against the shifted main (`main.symbols.ld`) | `main.elf`, `main.map`, `main.unfixed.bin`, `ovl/<id>.elf`, `ovl/<id>.unfixed.bin` | |
| 5 | placement check | `shift.py place` | manifest, yaml, `main.map`, `main.elf` | stamp `main.placed` (the census waits for it) | "The placement check" |
| 6 | census of the tree | `absrefs.py --build-dir DIR --shift-manifest` | the tree's objects and maps, the original lists, manifest | `absrefs.json` | "The census of a shifted tree" |
| 7 | fixup, once per payload (main + 44 overlays = 45) | `shift.py fixup` | `absrefs.json`, manifest, yaml, `<payload>.unfixed.bin` | `main.bin`, `ovl/<id>.bin`, `<payload>.fixup.json` | "The fixup" |
| 8 | pack | `psxexe`, `arc_pack` (as in the normal build) | the patched payloads | `ROCK_NEO.EXE`, `disc/CDDATA/DAT/*` | |
| 9 | count assertion | `shift.py check` | every `*.fixup.json`, `absrefs.json`, manifest, the acknowledged list (nonmatching: also the sizes of the payloads and the EXE) | one line | "Running a shifted build" |
| 10 | disc | `ninja -f DIR/build.ninja disc` | the EXEs and archives | `DIR/MML.{bin,cue}` | |
| 11 | smoke | `smoke.py --cue DIR/MML.cue --elf DIR/main.elf` | the image | one line | `docs/emulator.md`, "Boot smoke" |

`make shift` / `make nonmatching` run steps 1 to 8; `make shift-check` / `make nonmatching-check` add 9 to 11 and stop at the first
failure. The three checks agree on one invariant: **what the fixups patched = what the tree's census holds = the acknowledged list**
(the list of the normal build; a non-matching tree may hold fewer sites, never more).

**`make shift` against `make nonmatching`:**

| | `make shift` | `make nonmatching` |
|---|---|---|
| layout | **chosen**: pads from `SEED` (default 1) or `PADS`, before each section (`MODE=section`) or each input statement of main's link script (`MODE=object`, the default for a seed) | **caused**: main's C is compiled with `-DNON_MATCHING`, every FUNCTIONAL function becomes C, and the size changes move what follows; per-object pads (`SEED`/`PADS`) may be added on top (`MODE=section` is refused) |
| main's objects | compiled once | twice: with the define into `DIR`, without it into `DIR/orig` (the matching build's objects, so the tree needs no output of `build/us`) |
| `shift.py ld` | `--pads` / `--seed`, `--per-object` for object mode | `--nonmatching --per-object`: measures the objects *before* the link (`read_object_info`), replays ld's placement, writes it into the manifest; `place` then checks the real link against it |
| one delta per | section, or input | input, and inside a changed input one per symbol-delimited interval |
| extra refusals | an address across two inputs that move differently | an address strictly inside a changed function, or one that needs a symbol the new build lacks |
| size | EXE keeps 825,344 bytes; pads are paid from the zero fill after bss (0x13178 bytes) | the same, pads plus growth; shrinkage lengthens the fill; each overlay payload also keeps its size |
| today | shifted bytes | no FUNCTIONAL function yet, so the matching build's bytes (the machinery was exercised on a probe, below) |

LOGO and the overlays are never shifted: overlays are relinked against the shifted main and patched; LOGO is a separate EXE and is not scanned.

## The census (`tools/absrefs.py`)

A reference follows a shift when the object carries a relocation against a symbol the linker places. `tools/absrefs.py`
finds the ones that do not, in the built objects of `build/us/` (main and the 44 overlay payloads; LOGO is its own EXE and is not scanned):

| kind | what it is | how a shift handles it |
|---|---|---|
| `abs-sym` | relocation against a symbol with a fixed address (`D_8007C190 = 0x8007C190;` in splat's `*.undefined_*_auto.txt`, an overlay's `<id>.undefined.ld`) | rebase the symbol list (`shift.py syms`) |
| `abs-sym-cross` | an `abs-sym` relocation whose **effective target** (symbol + implicit addend) is in another class or main section than the symbol itself, or whose addend cannot be determined | none: the symbol list cannot repair it; classified by the effective target (`main` when either end is main); a tripwire failure until acknowledged |
| `word` | address-valued word in a data section with no relocation | patch the site (`shift.py fixup`) |
| `lui`, `lui-only`, `lui-mixed` | unrelocated `lui` + `addiu`/`ori`/load/store partners (every partner classified on its own), a `lui` alone (page only), a group with a relocated partner (read from the link) | patch the `lui` and its partners |
| `lui-conflict` | an unrelocated `lui` shared by partners in **different classes** (main bss and a window, or two main sections) | none: one `lui` patch cannot repair it; always a tripwire failure until acknowledged, then by hand |
| `lo-literal` | a **relocated** `lui` (hi16) with an unrelocated low half (a literal offset): the high half moves with the symbol, the literal never does | patch the literal partner |
| `jump` | unrelocated `j`/`jal` (the one in `psyq_crt0`) | patch the site |
| `gp-literal` | `$gp` load/store with a number instead of `%gp_rel` | patch the site |

**Grouping rule.** A `lui` and its partners form one group, one site in `--json` at the `lui`; the group's `refs`
is the number of partner references that need repair, and the list counts `refs` (a `lui` shared by three loads
into main bss is 3, patched together with its one `lui`). Each partner carries its own `target`, `class` and `main`
(a relocated partner's from the link; `null`, class `unresolved` and `main` when the link does not say), so a fixup never has to guess from the first one. A `lui` whose unrelocated partners
fall in different classes is a `lui-conflict` instead (`main` when any partner targets main, `refs` = its main-targeting
partners, class = the classes joined with `+`); partners all in the same class are a plain group even when their
carries differ, which the fixup must check when it recomputes one shared high half. A group whose formed values all
lie outside main, the windows and hardware is not a site.

**Relocated high half (`lo-literal`).** A `lui` with a hi16 relocation moves with its symbol; a partner with a literal
low half does not. The target of such a partner is **taken from the link, never rebuilt from the symbol**: the census
reads the high half the `lui` has in the unit's linked image (`build/us/main.elf`, `build/us/ovl/<id>.elf`, at the
site's linked address from the unit's map: the same one `vaddr` uses) and combines it with the partner's literal low
half under its real semantics (sign-extended for `addiu`, loads and stores, zero-extended for `ori`). That covers every
kind of symbol (absolute, object-local, defined elsewhere, placed by the link) and every implicit addend, carry
included, with one rule, and the result is classified like any address (main section, window, hardware): a literal
low half that lands in main is a main site whichever unit it comes from, and one that lands elsewhere is reported but
not counted. **Unresolved:** when the linked image or the map is unavailable for a site (no ELF, the object is not in
the map, the word at that address is not a `lui`; always for `--extra-object`), nothing is asserted: the site is counted
as main with class `unresolved` and no target (category `lo-literal.unresolved`), so the tripwire sees it. Fully
relocated pairs are not sites. This is the only place the census resolves a **high** half against a symbol.

**Relocated low half under a literal `lui` (`lui-mixed`).** The mirror case gets the same rule. A literal `lui` (page
`imm`) whose partner carries a lo16 relocation forms `imm` plus the low half that partner has **in the link**: the
census reads the linked instruction at the partner's linked address (same map, same ELF), takes its 16-bit immediate
and combines it with `imm` under the partner's own semantics (sign-extended for `addiu`/loads/stores, zero-extended for
`ori`). That low half can carry the formed address across a boundary the page alone does not show (`lui 0x8004` with a
linked low half of -0x200 forms 0x8003FE00, main bss, not the shl window). Each partner then has its own `target`,
`class` and `main` like an unrelocated one, and the grouping and `lui-conflict` rules apply to the resulting classes
(a relocated partner in bss and a literal one in sdata is a conflict). **Unresolved** (no ELF, object or section not in
the map, a different instruction there): the partner has no `target`, class `unresolved`, `main` set, so the group is
counted (`lui-mixed.unresolved`, or a `lui-conflict` with `unresolved` among the classes when its other partners
are in another class). A `not_address` entry can never name such a group (below).

**How far a partner is looked for.** A `lui`'s partners (`addiu`, `ori`, loads, stores using its register as base; both for
a literal `lui` and for the literal low halves under a relocated one) are followed through the register's whole
straight-line lifetime, at **any distance**: until the register is overwritten, or a branch/jump's delay slot has been
examined (the partner may sit in it), or the section ends. There is no cutoff. A section that ends with the register
still live and no control transfer (a partner could be out of sight) is counted, strictly and never silently: a lone
`lui` becomes `lui-only.unresolved`, a literal group gets one more `unresolved` partner (op `end`, so a `lui` group
becomes a `lui-conflict` with `unresolved` among its classes), and a relocated `lui` gets a `lo-literal.unresolved` at
the `lui` (op `end`). Compiled code always ends a function with `jr` and its delay slot, so the real build has none.

**What is still classified without reading a linked value.** A `lui-only` (an unrelocated `lui` with no partner found)
is classified by its page alone: there is no other half to read, and a fixup can only patch the page. The `lui` page
filter skips pages no 16-bit low half can lift into main. An `abs-sym` site is classified by the symbol's own address
(the fixup rebases the symbol list, so the symbol is what moves), but only when the effective target (below) is in the
same class. A `word`, `jump` and `gp-literal` carry their literal
value. Nothing else resolves a high or low half from the page or the symbol.

**Absolute symbols with an addend (`abs-sym-cross`).** Rebasing a symbol list moves `symbol + addend` along with the
symbol only while both fall in the same region. The census therefore also computes each relocation's effective target
from the implicit REL addend: word32 the stored word; `j`/`jal` the target field; gprel16 the sign-extended
immediate; hi16 its own immediate `<< 16` plus the immediate of the next lo16 against the same symbol; lo16 its
sign-extended immediate plus the high half of the nearest preceding hi16 against the same symbol. When that target's
class (or main/non-main flag) differs from the symbol's, the site is `abs-sym-cross` (`class` = the effective
target's, `main` when either end is main, `target` the effective address, `symbol_target` the symbol's, `addend` in
`--json`). An addend that cannot be determined (an unpaired hi16 or lo16, a relocation type not known here) counts as
crossing: class `unresolved`, `main`, no target. In the real build: no crossing and no undeterminable addend (one
nonzero addend: a word32 against `D_800C1B72`, +1, same class).

A target in main is classified `rodata`, `text`, `data`, `sdata` or `bss` by main.elf's own `main_*_START/END` symbols
(`bss` runs to `main_BSS_END`, the padded end of the image). Targets in an overlay window, hardware or elsewhere in RAM
are reported but are not part of a main shift (`tools/absrefs.py`, "references NOT into main"; they are the input of a
later overlay shift).

Not covered: a pointer stored unaligned or split across fields, one inside a `.byte`/`.short`-typed blob, an address
built by arithmetic, a partner reached past a branch target, and an integer that merely looks like an address (listed
under `not_address` in the list so the fixup leaves it alone).

### The census in numbers

Measured on 2026-10-01 at commit `a73cde5` (`tools/absrefs.py`, the default tree). **`make check`'s summary line is the live number**
(`make check: shift census: N main-range reference site(s) in M object(s) all acknowledged (...)`, from
`absrefs.py --check --summary`): this table goes stale as functions become C, the tripwire does not. A *site* is one reference to repair
(a `lui` group counts its partners; `--json` has one entry per `lui`, with `refs`); "main-range" means the target is in main's image,
0x80010000 to 0x800D8800. 5,829 sites in 90 objects, plus 1 more that is listed under `not_address` and excluded.

Main-range sites by kind and the main section they point at (`abs-sym` split by class from `--json`; the kinds not shown,
`abs-sym-cross`, `lui-only`, `lui-mixed`, `lui-conflict`, `lo-literal` and `gp-literal`, are 0):

| kind | rodata | text | data | sdata | bss | total |
|---|---:|---:|---:|---:|---:|---:|
| `abs-sym` | 0 | 6 | 414 | 84 | 4,505 | 5,009 |
| `word` | 85 | 503 | 159 | 0 | 63 | 810 |
| `lui` | 0 | 0 | 0 | 0 | 9 | 9 |
| `jump` | 0 | 1 | 0 | 0 | 0 | 1 |
| **total** | 85 | 510 | 573 | 84 | 4,577 | 5,829 |

The same sites by segment (the segment is where the *reference* lives):

| kind | main | stage (31 overlays) | shl (12) | support (1) | total |
|---|---:|---:|---:|---:|---:|
| `abs-sym` | 2,535 | 2,354 | 82 | 38 | 5,009 |
| `word` | 191 | 619 | 0 | 0 | 810 |
| `lui` | 9 | 0 | 0 | 0 | 9 |
| `jump` | 1 | 0 | 0 | 0 | 1 |
| **total** | 2,736 | 2,973 | 82 | 38 | 5,829 |

`abs-sym` is 86 % of the sites and is repaired by rebasing the lists (`syms`): 421 main-range symbols are defined in main's lists (415
referenced) and 462 (unit, symbol) pairs in the overlays'. The 810 `word`, 9 `lui` and 1 `jump` sites are what `fixup` patches (810 numeric words, 9 `lui` groups, the `jump` of `psyq_crt0`). `abs-sym` by relocation: `R_MIPS_HI16` and `R_MIPS_LO16` 1,241 each in
main, 8 `R_MIPS_32`, 45 `R_MIPS_GPREL16` (`absrefs.py` prints the whole table).

References **not** into main (reported, never repaired by a main shift; the input of a later overlay shift):

| target | main | stage | shl | support |
|---|---:|---:|---:|---:|
| hardware | 1,932 | 752 | 3 | 10 |
| own overlay window | 0 | 7,713 | 6 | 509 |
| shl window | 111 | 0 | 0 | 0 |
| stage window | 337 | 0 | 0 | 0 |
| support window | 108 | 0 | 0 | 0 |

A column is the segment holding the reference: main's 111 + 337 + 108 references into the three overlay windows point at overlay-resident addresses, which do not move with main.

## The list and the tripwire

`config/shift_acknowledged.us.yaml` holds the count of main-targeting sites per unit, object and category
(`<kind>.<class>`, the class being the main section; `unresolved` for a `lo-literal` or a relocated `lui` partner the link could not place). Counts only: the values at the sites are game data (`docs/legal.md`). `make check` runs
`tools/absrefs.py --check --summary`: it fails when a count is higher than listed or an unlisted object or category
appears, and notes a count that fell so the list can only ratchet down.

When it fires, a fixed address entered the code (typically m2c's `*(int *)0x800B51B0`, or a `.word 0x80...`):

1. **Symbolize it** (preferred): name the target in `config/symbols.us.*.txt` / declare it in C and use the label,
   so the reference becomes a relocation and follows the shift;
2. or, when it is real and settled, acknowledge it: `.venv/bin/python tools/absrefs.py --update` and review the diff of
   the list like any other change.

### `not_address`: an entry is bound to what was reviewed

An entry names a number that merely looks like an address: `unit`, `object`, `section`, `offset` (the coordinate), plus
`kind`, `insns` (the instruction names: the `lui` and each partner, or the one instruction; empty for a word),
`partner_offsets` and `targets`: **every partner's formed value, in partner order** (one value for a site without
partners; a number is no more than decompiled C would hold) and a `note`. **Only a site whose partners are all literal
numbers can be listed**: a relocated partner (its low half is the link's and moves with the symbol) or one the link
could not resolve is never excluded, whatever the entry says, and a `reloc` or `unresolved` word in `targets` is a
load error (exit 2). Such a site is counted and `--check` reports the entry as no longer matching. No digest of the bytes is stored (a hash
of a few bytes is brute-forceable, so it would be the bytes). The entry excludes a site (`excluded` in `--json`, not
counted) only while **all** of it matches the site found at the coordinate, so changing any one partner's value breaks
it. A different site there (code moved, the constant replaced by a real pointer) is **not** excluded: it counts
normally and `--check` prints `not_address ...: the site there (...) no longer matches the reviewed entry` (exit 1).
Review it again, then edit the entry to the new site or delete it. A site that disappeared is only a note. `--update`
keeps the entries that still match, drops one whose site is gone, and leaves a mismatched one exactly as it is (still
failing; `--update` then exits 1).

### The list is validated

`config/shift_acknowledged.us.yaml` is checked whole before use: a top-level mapping with `units` (mapping of unit to
object to `<kind>.<class>` to a count: an `int` that is not a `bool`, at least 0) and an optional `not_address` (a list
of mappings with exactly the fields above and their types, no duplicate coordinate). Any violation, or invalid YAML, is
`absrefs: error: ...` on one line and exit 2, never a traceback.

### The linked image is validated

`main.elf` / `<id>.elf` are read for the links' words (`lo-literal`, `lui-mixed`): they must be an ELF32 little-endian
MIPS executable (`EM_MIPS`, `ET_EXEC`). A missing image resolves nothing silently; one that is of another format or
malformed resolves nothing too, with one stderr warning naming the file, and every site that needs it is `unresolved`
(counted). `main.elf` is also what the layout comes from, so a corrupt one is an exit 2 with a one-line error.

Other options: `tools/absrefs.py` (table), `--json [-o FILE]` (every site, with the object, section, offset, linked
address, kind, relocation or instruction pair, target and class: the input of `shift.py fixup`),
`--extra-object FILE` (scan a scratch object as unit `extra`). In `--json` each site also has `refs` and, for a
`lui` group, `partners` (offset, instruction, whether relocated, target, class, main); a `lo-literal` has `hi_offset`,
`symbol` and `op`.

## The shifted link of main (`shift.py ld`)

`configure.py --build-dir DIR --shift-pads RO,TEXT,DATA,SDATA,BSS` (or `--shift-seed N`, with `--shift-mode section|object`; never for `build/us`) links main
shifted in its own tree: `tools/shift.py ld` derives `DIR/main.shift.ld` from splat's `build/us/main.ld` (a pad `. += N;`
before each `main_*_START`, `_gp = main_SDATA_START;`, the bss blob replaced by a copy cut before its zero tail, the tail's
label defined by ld after the real bss and a section-relative `. = <size of .main>;`), writes the cut copy
(`DIR/main/shift/88958.bss.trim.s`, assembled by the normal rule) and a manifest (`DIR/main.shift.json`: seed, pads, the
sections' cumulative moves, tail symbol/address/size, input statements per section). Pads are multiples of 0x10 and their sum is limited to the tail
(0x13178 bytes); the EXE keeps its size, so the disc tooling is untouched (gate D7, option 3). `--shift-pads 0,0,0,0,0`
links main byte-identical to `build/us`. Seeded pads: see the docstring of `tools/shift.py`.

## Per-object mode (`--per-object`, `make shift MODE=object`)

The per-section shift moves every object of a section by the same amount, so it cannot find code that assumes one object
follows another (an array split over two `.s` files, an end pointer, a table indexed past its object). Per-object mode puts a
pad before **every input statement** of `.main` (70 in the US build: rodata 17, text 16, data 18, sdata 1, bss 18; only 34 hold
bytes, the rest are empty inputs splat adds for every text file, so the pad before an empty input just moves what follows it).
`configure.py --shift-mode object` (the default of `make shift SEED=N`; `MODE=section` is the old form, and the default of
`PADS=`) passes `--per-object --splat config/splat.us.main.yaml` to `shift.py ld`. Section mode is unchanged: the same seed or
`--pads` gives the same pads and the same tree bytes as before (the manifest is version 4, the script is the same).

**Where the pads go.** A pad goes immediately before its input statement (`. += N;`), with two exceptions so that no marker
points at padding. The pads of a section's *leading* inputs (the empty inputs up to and including the first one with bytes)
are summed into one `. += N;` before `main_<SEC>_START`: the marker, and `_gp = main_SDATA_START`, are the first byte of the
section's first object. The pads of its *trailing* empty inputs (after the last one with bytes) are merged into the next
section's pad before its marker, so `main_<SEC>_END` is one past the last byte of the last object. `--per-object --pads P`
puts the five section pads on each section's first input: the script of section mode.

**Seeds.** `--seed N` derives one pad per input from the seed and the input's identity (`SECTION`, the object path in splat's
script, and an index counting the earlier inputs of the same object in the same section; 0 for every input of the real script),
with its own tag so the section seeds keep their values:

    k   = int.from_bytes(sha256(f"mml-shift-obj-v1:{N}:{SECTION}:{object}:{index}".encode()).digest()[:4], "big") % 48
    pad = 0 if k < 16 else 0x10 * (k - 15)

A third of the pads are zero (those boundaries do not move apart) and the rest are 0x10..0x200 in steps of 0x10: at most 0x8C00
for the 70 inputs, below the 0x13178 bytes of fill, and `shift.py ld` refuses a total over the fill before writing anything.
Stable across machines and independent of the position of an input in the list.

**The original per-input layout** comes from the splat yaml and splat's script, never from a build output (`original_inputs`):
a subsegment *holds* the input whose object is named after it (the file name up to the first dot: `game.c.o`,
`psyq_rodata.rodata.s.o`, `88958.bss.s.o`) in its section, from its vram to the next subsegment of that section (the last: to
the section's end); every other input of the script is one splat added itself and is empty, at the end of the input before it.
The shapes that do not fit (a subsegment that no input holds, inputs out of the yaml's order, an input section that is not its
section's own, a dot in a subsegment name) are an error naming the input. The manifest (version 4) records `mode`, `input_pads`
(script order) and `inputs` (one record per input statement: section, object, input section, index, pad, cumulative delta); `syms`,
`fixup`, `check` and `absrefs.py --shift-manifest` read it, and an old manifest is refused.

**Which input holds an address.** One rule for `syms`, `fixup` and the census (`find_container`, `input_at`, `container_delta`):

* strictly inside a non-empty input: that input's delta;
* the first byte of an input B that another input A ends at (empty inputs may lie between), where A and B move differently:
  **B, the input that starts there** (a pointer to an object's first byte; a jump target already read this way). Every
  such address that a list symbol or a site of the census holds is counted: `shift.py syms` prints `N on an object boundary`
  in its count line, `fixup` and `check` say `N targets on an object boundary` (one figure for every census site on a boundary,
  patched or not: a `word`, a `jump`, each `lui` partner, and an `abs-sym` whose symbol + addend, the addend 0 included, is
  the first byte of an input; in a per-section shift there is no input boundary and the figure is absent), and `shift.py boundaries --manifest M --splat Y
  [--census absrefs.json] [--any] LISTS...` lists them (unit, object of the site, address, A and B; `--any` lists every
  boundary whatever the seed, so a seed-independent list). They are the first suspects of a boot failure: the reading is wrong
  for an *end* pointer ("one past the end of A", a loop bound right after a table). In the US build the census holds two such
  sites, both words of `data.data.s.o` (a function table) pointing at the first function of `game_80043F34.c.o` and of
  `game_80047318.c.o`, so starts, not ends; no list symbol lies on an input boundary;
* the first byte of a section that is also the end of the one before, where the last input of the one and the first of the
  other move differently: an error, as before;
* the zero tail moves with the last bss input (the blob), as before.

**Interior addresses across objects fail.** A reference whose symbol and target are in different inputs would be rebased by one
of the two deltas, so it is refused, never guessed. An `abs-sym` site with an addend that takes `symbol + addend` into another
input is an error in `fixup` under `--shift-mode object` (the census records the addend for it): the check needs the input
ranges, which the census (a class-level census, the same for every seed and mode) does not have, so it is a refusal where the
ranges are known, not a census kind that would need the manifest to count. A `lui` group whose partners land in different
inputs is fine: each partner is rebased by its own target and the group still has to need one shared high half. In the US build
neither occurs: 8,562 census `abs-sym` sites (overlay units included), 1 with an addend, and that one stays inside its input; the
10 main `lui` groups each stay in one input.

**The placement check** (`shift.py place`, an edge of the shifted tree: its stamp `DIR/main.placed` is an input of the census edge,
so a failure stops everything downstream) compares the shifted tree's own `main.map` and `main.elf` with the prediction
(original range + the input's delta): every non-empty input at its address with its size (the bss blob: the trimmed copy, cut
before the zero tail; an input may be up to 3 bytes shorter than a span that ends on a multiple of 4, the rest of the span being
the pad ld puts before the next input: `fills_span`, first needed for `game_80064060.c`'s `.sdata`, whose last string literal is
7 bytes, m7-swfix25; `ld --nonmatching` takes the matching object's size for such an input), every empty one empty, the ten
markers, `_gp` and the tail symbol. A mismatch is a line naming the input,
for example `input text #6 game_80037534.c.o(.text) was linked at 0x80038534, predicted 0x80038544 (original 0x80037534 + delta
0x1010)`: ld added alignment before it, or an input the yaml calls empty is not, or the manifest is not the one the tree was
linked with. Section mode gets the same check.

A `place`, `fixup` or smoke failure under a per-object shift: see "Reading a failure" (end of the page).

## The absolute-symbol lists (`shift.py syms`)

The `abs-sym` census kind is the `name = 0xADDR;` lines of splat's `*.undefined_syms_auto.txt` / `*.undefined_funcs_auto.txt`
(main) and of each overlay's filtered `<id>.undefined.ld`. In a shifted tree `configure.py` rebases each one with
`tools/shift.py syms --manifest DIR/main.shift.json --splat config/splat.us.main.yaml` into `DIR/main.undefined_*_auto.txt` and
`DIR/ovl/<id>.undefined.shift.ld`, and main's and the overlays' links use those (the overlay's list is rebased after
`filter_undefined`, so the names main defines are still dropped from it).

* **Which section holds an address** is decided on the ORIGINAL layout, which `syms` derives from the splat yaml that
  links main (`config/splat.us.main.yaml`; the same file `configure.py` hands splat), never from a build output: no ELF is
  read, and a shifted tree needs no default build. Each section starts where its first subsegment does (a list entry at
  the segment's vram + (its start - the segment's start), a dict entry at its own `vram`: rodata 0x80010000, text
  0x80011c90, data 0x800806c8, sdata 0x80097864, bss 0x80098158) and ends where the next starts; bss ends where `.main` does
  (`main_RODATA_START` + the manifest's `main_size`, from splat's link script, and it must be where the segment after main
  starts). The type of each subsegment is mapped explicitly: `c`/`asm`/`hasm` to text, `.rodata`/`rodata` to rodata,
  `data`/`.data` to data, `sdata`/`.sdata` to sdata, `bss`/`.bss` to bss; any other type (an `sbss`/`.sbss` subsegment too: it would need its own pad), a section missing
  or split in two runs, sections out of order, and a manifest whose tail is outside bss are errors. So is a link order
  other than rodata, text, data, sdata, then bss (a `.sbss` name in the order is fine while nothing is linked into it):
  splat links by `section_order` (the main segment's own, else
  `options.section_order`, filtered by the global list; `ld_legacy_generation` ignores it), not by the subsegment order,
  and the cumulative deltas assume the supported one. `shift.py ld` likewise refuses a `main.ld` whose five
  `main_*_START` markers are not in that order. The derived ten
  markers equal the `main_*_START/_END` symbols of `build/us/main.elf` (checked by a test when `make` has run): the yaml was
  used instead of the ELF because the link is contiguous in the yaml's order, so nothing is lost, and a stale or
  mismatched ELF can no longer pick a wrong delta. An address in `[START, END)` of a section moves by that section's
  cumulative delta (the manifest); one outside `[main_RODATA_START, main_BSS_END)` (overlay windows, the SHL slot,
  hardware, scratchpad, KSEG1) stays.
* **What decides the section of an input** (audited in splat 0.50.0, `tests/test_shift.py` drives splat's own `LinkerWriter`
  over the real yaml and variants of it): both tools are closed over the class, not over the instances found one by one.
  `shift.py ld` checks the *structure* of splat's `.main`: every statement is a marker, `FILL(...)`, an assignment (never to
  `.`) or an input statement (`file(...)` / `*(...)`, whatever sections it lists); the markers form pairs, one at a time, and
  every input lies between a supported pair (an input between `main_SBSS_START`/`_END` or any other pair, outside every
  pair, is refused naming the line and the pair; empty extra pairs are fine). `syms` (`read_main`) refuses each yaml option
  that moves an input: a subsegment's `linker_section_order` (segment.py:244/363/679, picks the marker pair) or
  `linker_section` (segment.py:250/364/689, the input section named in the `file(...)` line) other than its type's own
  (`.rdata` too: splat's `_insert_all_auto_sections` compares the raw value and adds an input), `linker_entry: false`
  (segment.py:474/736), `auto_link_sections` entries other than the five (code.py:90-131), `ld_bss_is_noload` (a second
  output section) and the main segment's `section_order`. `ld_legacy_generation` interleaves the pairs, which `ld`'s
  structure check refuses. The backstop: `ld` writes into the manifest the number of input statements per supported
  section (`input_counts`; a `c` subsegment is not 1:1, splat adds the `.data`/`.rodata`/`.bss` inputs of every text file
  unless a subsegment of the same name holds that section) and `syms` predicts the same numbers from the yaml
  (`yaml_input_counts`, splat's sibling rule); a mismatch is refused naming the section and both numbers.
* **The one accepted override: `linker_section: .sbss` on a `bss`/`.bss` subsegment** (m7-sbsstool1, for the F056 cut,
  `docs/hard/hard-m7-sbss857c.md`). splat 0.50.0 takes the marker pair from `linker_section_order` (still the type's
  `.bss`) and only the input section from `linker_section`, so it writes `file.o(.sbss);` between `main_BSS_START` and
  `main_BSS_END`: the input is bss in `ld`'s structure check, in `input_counts` and in `yaml_input_counts`, and the yaml's
  bss ranges and markers are unchanged. It lets a C file own its `.sbss` statics at their place in main's bss. Everything
  else stays refused: the `sbss`/`.sbss` types (splat's own `main_SBSS_START` pair, which the shift has no pad for),
  `linker_section_order: .sbss` (the same pair), `linker_section: .sbss` on any other type, and any other override. The
  override must not be on the last bss row: `ld` trims the last `(.bss)` input before `main_BSS_END` (the asm blob with the
  zero tail) and refuses a script whose last bss statement is anything else. Per-object mode (`original_inputs`, `make
  nonmatching`) and the counts (`yaml_input_counts`) match by input section, as splat keys a file's siblings: a bss row
  named like a text file (`actor_anim`) holds that file's `.sbss` input, and splat still adds the file's own empty `.bss`
  input, which is counted and left unheld (first seen in the F056 probe: `make check` passed, `make nonmatching` refused
  it; MJS 261206-105718-485b0f). `configure.py` takes the blob (`bss_source`)
  from splat's script (`shift.last_bss_object`), so a split bss needs no change there (`tests/test_configure.py`).
* **The zero tail** (the manifest's tail symbol to the end of `.main`) moves with bss, and an address in it that would move
  past the end of `.main` is an error naming the symbol. No symbol of the real lists is there.
* **Ambiguous is an error, never a guess:** an address in a gap between sections, or the first byte of a section that is
  also the end of the one before when the two move by different amounts, is refused with the symbol, the address and both
  candidates. All problems of a list are reported at once. None of the 883 main-range symbols of the real lists (421 main,
  462 overlay) sits on a boundary.
* **Line grammar (strict):** a line is `name = 0xADDR;`, blank, or only comments (`/* ... */`, also over several lines and
  with no leading `*`; `//` or `#` to the end of the line). After the `;` only whitespace and a comment may follow: a second
  assignment on the line, a decimal or non-number value, a missing `;` or any other statement is an error naming the line
  (so a symbol can't be left unrebased unnoticed). An assignment-looking line inside a block comment is a comment (never
  rewritten, never an error); a comment that is never closed is an error naming the line it opened on.
* **Bytes are bytes:** lists are read and written without newline translation (`\r\n`, `\r`, `\n`, mixed, none at the end
  all stay as they are; only those three end a line); only the number of a moved symbol changes (`0x` prefix and case
  kept). Zero deltas write the same bytes, whatever they are.
* The function that finds a section's delta (`container_delta`) is separate from the one that finds the section
  (`find_container`): the seam per-object mode and the non-matching build use (below).

`abs-sym-cross` sites are **not** repaired by this (the effective target is in another section than the symbol): they are
refused by `shift.py fixup` (below) until they are acknowledged or symbolized.

## The census of a shifted tree (`absrefs.py --build-dir DIR --shift-manifest M`)

`absrefs.py` reads `build/us` unless given `--build-dir DIR` (repo-relative; the default tree given by name is the default).
With `--shift-manifest M` (a `main.shift.json`; `--splat` names the yaml, default main's from `config/units.<v>.yaml`),
the tree is a shifted one: its objects and maps are scanned and each site's `vaddr` is its address in `DIR`'s link, but
**targets are classified on the original layout** (splat yaml + manifest, as `syms` derives it), because a literal is an
original address. Consequences: main's absolute symbols come from splat's `build/<v>/main.undefined_*` and an overlay's from
`DIR/ovl/<id>.undefined.ld` (the filtered list before its rebase), both original-valued; **no ELF is read**, so a relocated
`lui` partner or a `lo-literal` target (which the default tree takes from the link) is `unresolved`, and refused by the
fixup. `--unit` (repeatable) scans only those units. `--update` and `--check` are for the whole default tree only.

## The fixup (`shift.py fixup`)

`shift.py fixup --census DIR/absrefs.json --manifest M --splat Y --unit U [--load-address A] --in RAW --out OUT` patches one
payload (`main.bin`, `ovl/<id>.bin`) into a new file. `configure.py` (shifted trees only) adds one `shift_census` edge and one
`shift_fixup` edge per payload between objcopy (`<payload>.unfixed.bin`) and `psxexe` / `arc_pack`; the census reads objects,
maps and lists, the fixup only the census, so there is no cycle.

* **Patched:** `word` (new = `rebase_address(old)`), `lui` groups (each partner's target is rebased; the one shared high
  half is recomputed with the carry the partner's op needs, sign-extended low half for `addiu` and loads and stores,
  zero-extended for `ori`; every partner must need the same high half, else an error names the site), `jump` (same 256 MB
  region, word-aligned; the 26-bit index).
* **Left alone and counted:** `abs-sym` (the rebased lists own them), `not_address` sites, sites outside main's image.
* **Refused (error naming unit/object/section/offset/kind):** `abs-sym-cross`, `lui-conflict`, `lui-only`, `lui-mixed`,
  `lo-literal`, `gp-literal`, any unresolved target or partner, any unknown kind, a gap/boundary/past-the-tail address
  (the rule of `syms`, `rebase_address`: no escape hatch; a `jump` uses the `.text`-only rule below).
* **Locator check, every site, also at zero delta:** the payload word at `vaddr - load address` must be the object's word at
  that section offset (unrelocated sites are untouched by the link) and must form the census target. All errors are
  collected; nothing is written when there is one. Zero deltas give a byte-identical file.
* One summary line: sites patched per kind, `lui` partner references, sites located, what was left alone, bytes changed.

* **The `jump` rule (`rebase_code_address`, next to `find_container`/`container_delta`):** a `j`/`jal` target is fetched as an
  instruction, so it is code and is classified on `.text` only: it must lie in `[main_TEXT_START, main_TEXT_END)` of the
  original layout and moves by text's delta. `main_TEXT_START` is text even when it is also one past the end of `.rodata`
  (the one `jump` of `psyq_crt0` goes to `Game_run_frame_loop` there, so the boundary refusal would fire whenever the rodata and
  text deltas differ). A jump target in any other section, in the gap, in the bss tail or at `main_TEXT_END` stays an error
  naming the site. `word` and `lui` sites keep the strict boundary/gap refusal of `find_container`. In per-object mode a jump at
  the boundary between two text inputs goes with the input that starts there, never the one that ends there (`input_at`).

Only main's link is shifted; the overlays are relinked against the shifted main and patched, not shifted themselves.

## Running a shifted build (`make shift`, `make shift-check`)

| target | what it does |
|---|---|
| `make shift` | `configure.py --version $(VERSION) --build-dir $(SHIFT_DIR) --shift-seed N` (or `--shift-pads LIST`) `--shift-mode object|section`, then `ninja -f $(SHIFT_DIR)/build.ninja -j$(JOBS)`: main linked shifted, the lists rebased, the census taken, every payload patched, the 205 archives and the two EXEs built, all inside `SHIFT_DIR`. The default tree, `build.ninja`, `make` and `make check` are not touched. |
| `make shift-check` | `make shift`, then, in order and stopping at the first failure (GNU make exits 2 on any failed recipe, so the caller can't tell the steps apart by status; the last line is `make shift-check: <seed or pads>: FAIL (<step>, exit N)` naming the step and its status, the smoke's setup error as `FAIL (smoke setup error, exit 2)`): the count assertion, the tree's disc, the smoke. On a pass the last line is `make shift-check: <seed or pads>: PASS (count assertion, disc, smoke)`. |

Variables: `MODE=object|section` (default `object` for a seed, `section` for `PADS`; `MODE=object PADS=...` pads each section's first input;
the last line of `shift-check` says `(object mode)` or `(section mode)`); `SEED=N` (default 1) or `PADS=RO,TEXT,DATA,SDATA,BSS` (hex or decimal, multiples of 0x10; `0,0,0,0,0` is the normal link), never both
(a `make` error, nothing is run); `SHIFT_DIR` (default `build/$(VERSION)-shift`, repo-relative, not the default tree); `JOBS` as for `make`; `SHIFT_CHECK_ARGS` (empty) is passed to `shift.py check`, for tests only; so are `SHIFT_CHECK_CMD`, `SHIFT_DISC_CMD` and `SHIFT_SMOKE_CMD`, the commands of the three steps (the tests replace them with stubs that exit 1 or 2; each step's status is captured first, named in the FAIL line and used as the recipe's exit status, which `make` itself then reports as 2).
**One directory serves every seed**: running `make shift SEED=2` in the directory of seed 1 reruns the `shift_ld` edge (its command
holds the pads), and with it everything that depends on the manifest or the link (lists, links, census, fixups, payloads, archives, EXEs);
the compiled objects are kept (the pads are not an input of any compile). Nothing needs `rm -rf`. A tree and its disc are about 0.5 GB.

What `make shift-check` checks, in order:

0. **The placement check** runs inside the build (`shift.py place`, see "Per-object mode"): a link that did not put every input where the manifest says stops the build before anything is patched.
1. **The count assertion** (`tools/shift.py check --build-dir DIR`), over what the build left in the tree:
   * every `shift_fixup` edge wrote `<payload>.fixup.json` next to its payload (`shift.py fixup --stats`: counts only, an implicit
     output of the edge; a failed fixup removes the old file). The sidecar holds the unit, the manifest's pads (so a stale one from
     another seed is caught), the sites patched per kind (`word`, `lui`, `jump`), the `lui` partner references, the sites located, what was
     left alone and the bytes changed;
   * per unit and kind, **what the fixup patched equals what the tree's census (`DIR/absrefs.json`) holds**: `word` and `jump` sites,
     `lui` groups and their partner references. A unit of the census without a sidecar, a sidecar of another unit, two of one unit, or of
     other pads than the manifest's is a difference too, and so is a census site of a kind the fixup does not repair (it would have
     refused it);
   * the census's main-range sites per unit, object and category (`<kind>.<class>`, `abs-sym` included: it is no fixup kind, its census
     count is only compared with the list) **equal the acknowledged list** (`config/shift_acknowledged.us.yaml`), higher **or** lower: a
     shifted tree must see exactly the sites of the default tree, since its objects are the same. (`absrefs.py --check` on the default
     tree only fails when higher.)
   One summary line on a pass (seed and pads, sites patched per kind, payloads, the census size); on a failure one line per difference and
   the exit code 1. `--ack FILE` replaces the committed list, for tests (the negative run in a test needs a list that disagrees).
2. **The tree's disc** (`ninja -f DIR/build.ninja disc`: `patch_image.py --build-dir`, `DIR/MML.{bin,cue}`).
3. **The smoke** (`tools/smoke.py --cue DIR/MML.cue --elf DIR/main.elf`, needs `make redux`): title, New Game menu, first stage, 450 live frames,
   no CPU exception. Exit 2 is `smoke.py`'s setup error (no Redux, no image) and is named as such in the last line (`FAIL (smoke setup error, exit 2)`); any other nonzero status is `FAIL (smoke, exit N)`. `make` itself exits 2 either way.

`tools/disc/verify.py` and `config/check.us.sha1` are for the default tree only: a shifted image is meant to differ (with
`PADS=0,0,0,0,0` it does not, and the tree's files can be checked against `config/check.us.sha1` with their paths mapped).

## Non-matching build (`make nonmatching`)

A function is FUNCTIONAL while it has C under `#ifdef NON_MATCHING` and its `INCLUDE_ASM` in the `#else` (`docs/PLAN.md`, REQ-5; `tools/progress.py`
reads the tier with the real cpp). The PC build will compile that C; `make nonmatching` is the early test of what that costs the layout: a tree
whose main is compiled with `-DNON_MATCHING`, so every FUNCTIONAL function is C, and whose code sizes (not chosen pads) move everything after them.
It reuses the whole shift pipeline: the rebased lists, the census and fixups, the placement check, the size-preserving tail, the disc and the smoke.
There are no FUNCTIONAL functions today, so the tree it builds today is the matching build's bytes (all 251 entries of `config/check.us.sha1`, paths
mapped; fixups change 0 bytes); the machinery is exercised by a throwaway probe (below).

**What it builds.** `configure.py --build-dir DIR --nonmatching` (only with a non-default `--build-dir`, like `--shift-*`; `make nonmatching`,
`NONMATCHING_DIR`, default `build/$(VERSION)-nonmatching`):

* every C file of **main** is compiled twice: into the tree with `-DNON_MATCHING` (the rules of main's compiler get the define; the pipeline and
  every other flag are the matching build's), and without it into `DIR/orig/...` (the **original side**: the matching build's objects, built from
  the same sources, so the tree needs no output of the default tree);
* **LOGO and the overlays are built as in the matching build** (their INCLUDE_ASM stays). `configure.py` reads their C sources with the same cpp
  as `make progress` and prints one line naming any FUNCTIONAL function in them (not built as C here; never a failure). Every overlay payload
  must keep its original size: `shift.py check` asserts it per payload (`overlay payload st01 is 0x41 bytes, the original 0x40`), and the EXE too;
* the **layout** edge (`shift.py ld --nonmatching`) waits for every object of both sets;
* **pads** compose with it: `make nonmatching SEED=N` or `PADS=...` (per-object pads, `--shift-mode object`; `MODE=section` is refused with a
  message: a section shift moves every input of a section alike, a non-matching build does not). A pad goes before its input as always, a size
  change moves the inputs after it: `delta(i) = delta(i-1) + growth(i-1) + pad(i) (+ the alignment gap)`, one delta model for both. Without
  either, the pads are zero.

**Layout from the build, not predicted: objects before the link.** The deltas come from the objects, before ld runs: `ld --nonmatching` reads the
section sizes and the symbols (`read_object_info`: the ELF section and symbol tables, by hand like `absrefs.read_object`) of main's objects built
with the define and of `DIR/orig`, against the **original layout** (the splat yaml's input ranges, as always; the `orig` object of each input must
have exactly the size the yaml gives it, or the tree is not the matching build's and `ld` says so). It then places the inputs as ld does (`place_inputs`:
script order, each input with bytes at the next multiple of 4, `SUBALIGN(4)`) and writes the result into the manifest. Why not a first link: the
rebased lists are inputs of the link, they need the deltas, and the deltas would come from a link that needs the lists; a first link would be a throwaway
one (and would read the tree's own output for the original side). The cost of the replay is the model: that ld places inputs as the model says. It is
checked, not assumed: **`shift.py place`** compares the real map and ELF with the manifest (every input's address and size, the markers, `_gp`, the
tail, and now **every point's symbol** of a changed input) and fails loudly, naming the input or the symbol. (`place` skips symbols whose name two
symbols of the image share: it cannot say which one it means.) Things the replay refuses before the link, each naming the input: an assembled input
that changed size; a section of a C object that splat's script does not place (`/DISCARD/` would drop it) or a new COMMON symbol; an input that is
empty in the original layout and has bytes now (there is no original address to follow); a section that would end off a multiple of 4; two symbols
that changed places.

**Inside a changed input.** An input whose size and symbol offsets are unchanged moves as one (its delta, as in per-object mode). A **changed** input
(its size changed, a symbol it defines moved, or an old symbol has no counterpart: see below) is split at its symbols: every old offset at which all
the symbols the new object also defines moved to one new offset is a **point** (old offset, new offset) in the manifest's record of the input
(`points`; a symbol only the new object has is ignored), the anchors being its start and its end. Whether the input changed is decided from every
symbol both objects define *before* aliases at one offset are grouped, so two names that shared an offset and parted (one moved, the other did not)
make it a changed input even when its size is the same. An old offset that no point or anchor covers is **lost** (`lost` in the record: name and
offset): every name at it is missing from the new object, or the surviving names disagree about where they went (the offset is ambiguous). A missing
alias at an offset a surviving symbol covers is not lost: the survivor says where the address went. An interval from a point to the next either **kept its length** (one delta holds all through it) or
did not (its start moves by one amount and its end by another). `container_delta` (shared by `syms`, `fixup`, `boundaries` and `check`; `Piece`/`Input`
in `shift.py`):

* strictly inside an interval that kept its length: that interval's delta;
* at a point (a symbol's start): that point's delta. When the previous interval's delta differs, the address is a **boundary site** (listed by
  `shift.py boundaries --any`, counted by `fixup`/`check` as `N fixup targets on a boundary`; for an input boundary the previous interval is the
  last one of the input before: a pointer one past a grown function's end is the suspect, though both readings give the same result here, since the
  end of an interval moves by the next point's delta);
* strictly inside an interval whose length changed (inside a FUNCTIONAL function, or data whose layout changed): **refused**, naming the site and the
  interval:
  `shift fixup: st00 asm/us/ovl/st00/data/data.data.s.o .data +0x32b8 (word): 0x80041120: strictly inside the interval text #7 game_8003BE40.c.o(.text) func_800410d4..func_80041158 (0x800410d4 to 0x80041158, 0x84 bytes in the original layout) whose length changed (its end moves by -0x7c, its start by 0x0): no one delta holds inside it`;
* **a lost offset is refused first, whatever the interval does**: an address from a lost symbol's offset to the end of its interval (the next point or
  anchor: the body of the symbol the new build lacks) is refused with the names and addresses in the message, even when that interval kept its length
  (so the delta would be "valid") and even at an input's start (`<start>..first point`); so is the first byte of the input after one whose *end* symbol
  is lost (an end pointer's suspect). Without this a reference to a deleted or ambiguous symbol would silently follow the code that took its place.
  `shift fixup: ...: it is in the interval text #1 a.c.o(.text) f1..f3 (0x80010018 to 0x80010028) at or after f2 at 0x80010020, which the new build has no counterpart for (no such symbol, or its aliases do not agree where they went): the address needs a symbol that is not there`;
* an `abs-sym` (a relocation against a fixed-address symbol) whose symbol + addend leaves the symbol's input, or lands in another interval of it
  that moves differently, is refused (the rebased list moves the symbol by its own delta only). Both the symbol and symbol + addend go through
  the same rule as any other address, in an unchanged input too: an addend that reaches a refused address (the first byte past a predecessor
  whose end symbol is lost) from inside the unchanged successor is refused like the direct word or list entry.

**The tail.** The EXE stays 825,344 bytes (gate D7): the zero fill after the real bss pays for growth exactly as for pads, and shrinkage grows it. `ld`
refuses before the link, as the first thing it does with the sizes (so before any disc step):
`the pads (0x13170 bytes) and the size change of the code (+0xc) move D_800C5688 by 0x1317c bytes, more than the 0x13178 bytes of zero fill (D_800C5688 to 0x800d8800) they are taken from`.

**`shift.py check` for this tree.** Fixups = the tree's census, as always. The census may be **lower** than `config/shift_acknowledged.us.yaml` (C where
there was assembly has fewer unrelocated references): per category that is a `shift check: note: ...` line and the summary says `(N categories lower)`.
Higher fails, and so does a category the list does not have. `make check` and the default tree's tripwire are untouched.

**The manifest** (version 4): the shift modes' fields, plus, per input record, `size` (when it differs from the original), `points` and `lost` (for a
changed input) and a `nonmatching` record: `functional` (the names of the FUNCTIONAL functions compiled as C: those the matching object has a
`<name>.NON_MATCHING` marker for and this tree's object has not), `growth` (the code's size change in bytes) and `tail_left` (fill left). The mode is
`object` (`input_pads` are the pads, all zero without `SEED`/`PADS`); `nonmatching` is what marks the tree. A section or object shift's manifest only
differs in the version number.

**Running it.** `make nonmatching` builds; `make nonmatching-check` is `make shift-check`'s three steps on this tree, with its exit conventions and
one summary line: the count assertion (`shift.py check`, with the size assertion), `ninja -f DIR/build.ninja disc`, the smoke. `NONMATCHING_CHECK_CMD`,
`NONMATCHING_DISC_CMD` and `NONMATCHING_SMOKE_CMD` replace the steps in tests. The tree is about 0.5 GB with its disc.

**Verified on a probe** (never committed, in the working tree and reverted with `git checkout`): a MATCHING function in `game_800426F8.c`
(`func_8004324C`, not last in its file; two census `word` sites, function-table entries, point at functions after it) turned FUNCTIONAL with extra
`volatile` reads: +4 bytes (one instruction) moved everything after it by 4 (the rest of the file, the next inputs, data, bss, the tail symbol),
`place` checked 22 symbols of the changed input, fixups patched the 810 words / 9 lui / 1 jump of the plain tree, the census equalled the list, the EXE
stayed 825,344 bytes and the smoke passed; a rewritten body 0x18 bytes smaller moved it back by 0x18 and passed too; with `SEED=1` pads on top, the same.
An address inside a changed function (a jump-table word into `func_800410D4`, with a throwaway body) is the refusal shown above.

## Reading a failure

Every tool prints one line per problem (at most 25, then `... and N more`) and exits 1; exit 2 is a setup problem (`absrefs: error: ...`:
no build, a missing or malformed list; `smoke.py`: no Redux, no image). Placeholders below are in `<angle brackets>`.

| you ran | the red line | go to |
|---|---|---|
| `make check` | `absrefs: <unit> <object>: <category> has N site(s), ...`, then `absrefs: N difference(s) from config/shift_acknowledged.us.yaml: ...` | 1 |
| `make shift`, `make nonmatching` (ninja prints `FAILED: <output>`, the command, then its message) | `shift ld: ...`, `shift syms: ...`, `shift place: ...`, `shift fixup: ...` on stderr; `absrefs: error: ...` for the census edge | 2 |
| `make shift-check`, `make nonmatching-check` | `shift check: ...`, or the last line `make shift-check: <seed N or pads ...> (<object\|section> mode): FAIL (<step>, exit N)` (`nonmatching-check`: `non-matching [+ seed N]`) | 3, 4 |

### 1. `absrefs.py --check` (in `make check`): a fixed address entered the code

```
absrefs: <unit> <object>: <kind>.<class> has N site(s), acknowledged M (+K)       # or: not listed (+K)
absrefs: <unit> <object>: lui-conflict.<c1>+<c2> has ... (+K) (a lui shared by partners that need different repairs)
absrefs: not_address <unit> <object> <section> +0x<off>: the site there (<kinds>) no longer matches the reviewed entry ...
absrefs: N difference(s) from config/shift_acknowledged.us.yaml: a fixed address entered the code, or a reviewed not_address entry changed. ...
```

`<category>` is `<kind>.<class>`, the class being the main section the target is in (`bss`, `data`, ...; `unresolved` when the link could not place it).
A *higher* count or an unlisted object/category fails; a lower count is only `absrefs: note: ... lower the list (tools/absrefs.py --update)`.
Find the new site: `tools/absrefs.py --json -o FILE` and look for the object and category (kind, offset, target); in C the usual cause is m2c's
`*(int *)0x800B51B0` or a literal address, in asm a `.word 0x80...`. Then, in this order of preference:

1. **Symbolize it.** (An `abs-sym.*` increase is the mildest case: `syms` rebases it, no patch is needed.) Name the target (`config/symbols.us.*.txt`) and declare it in C or reference the label, so the reference becomes a
   relocation and follows the shift. This is the answer for `word`, `lui`, `lo-literal`, `jump` and `gp-literal` sites, and for the
   two kinds that no tool can repair:
   * `abs-sym-cross`: a relocation against a fixed-address symbol whose addend takes it into another section or class
     (`<symbol>+0x40` landing in rodata, say): the rebased list moves the symbol, not the sum. Reference the real target instead.
   * `lui-conflict`: one unrelocated `lui` shared by partners that need different repairs (two sections, or main bss and a window). Split the
     uses so each pair has its own `lui`, or symbolize them.
2. **Acknowledge it** only when it is real and settled: `.venv/bin/python tools/absrefs.py --update`, then review the diff of
   `config/shift_acknowledged.us.yaml` like any change (`--update` prints a note for every `lui-conflict` it acknowledges: `fixup` will still
   refuse it, so a shifted tree fails until it is symbolized).
3. **`not_address`** for a number that only looks like an address (a size, a mask, a hash): add an entry bound to its kind, instructions,
   partner offsets and every partner's literal target ("`not_address`: an entry is bound to what was reviewed"). The
   `... no longer matches the reviewed entry` line means the code at that coordinate changed (moved, or the constant became a real pointer):
   review the site again, then edit the entry or delete it; `--update` leaves a mismatched entry untouched and exits 1. A site with a
   relocated or unresolved partner can never be listed.

`unresolved` in a category (`lo-literal.unresolved`, `lui-mixed.unresolved`, `lui-only.unresolved`) means the census could not read the link's
word (no `build/us/main.elf`, an overlay ELF missing, or a `lui` whose register is still live at a section's end): run `make` first. If it persists,
`absrefs: warning: <file>: unusable linked image (...)` names the file.

### 2. The shifted build refuses (`make shift`, `make nonmatching`)

All are `shift <cmd>: <message>` on stderr, exit 1, nothing written for that step.

| line | meaning | what to do |
|---|---|---|
| `shift ld: the pads add up to 0x<n> bytes, more than the 0x13178 bytes of zero fill (D_800C5688 to 0x800d8800) they are taken from` | pads over the tail budget | smaller `PADS` / another `SEED` |
| `shift ld: the pads (0x<p> bytes) and the size change of the code (+0x<c>) move D_800C5688 by 0x<n> bytes, more than the 0x13178 ...` (nonmatching) | pads plus code growth over the same budget | shrink the new C, or drop `SEED`/`PADS` |
| `shift ld: <input>: <obj> has N bytes, the original layout M: an assembled input does not change in a non-matching build`, or `... the matching build's object <obj> has N bytes ... it is not the matching build's` | an assembled input changed size, or `DIR/orig` is stale | rebuild (`ninja`, then the tree) |
| `shift ld: <input>: <sym> is at offset 0x<o> of 0x<n> bytes in the matching build and at 0x<t> of 0x<m> now: a symbol at an end of an input must stay there` | the changed C moved a symbol that must stay at an end | keep that symbol at the end |
| `shift ld: <obj>: section <s> (...) is not placed by splat's link script ...`; `COMMON symbol <sym> ... is not placed ...`; `empty in the original layout but 0x<n> bytes in <obj>`; `<a> and <b> changed places ...` | the replay refuses what it cannot map (new variable in an unplaced section, a new COMMON, an input that was empty and is not, reordered symbols) | define the variable in a section the script places; keep order |
| `shift ld: ... expected exactly one ... in the link script` / `unrecognized statement in .main` / `the tail ... must be all zero` | the link script or bss source is not the shape the tool knows (splat or yaml changed) | read the message; the tool never guesses |
| `shift syms: <list>:<line>: <name> = 0x<addr>: in the gap between ...` / `on the boundary between <A> (ends here, moves by 0x<x>) and <B> ...` | a list symbol in a gap, or on a section boundary the two sides move differently across | fix the list (the symbol belongs to one side) |
| `shift syms: <list>:<line>: <name> = 0x<addr>: it is the end of <input>, where the matching build has <names> and the new build has no counterpart: ...`, `... strictly inside the interval ... whose length changed ...` | a list symbol points into or just past a function or data the non-matching build changed | symbolize the reference, or keep that function's size |
| `shift fixup: <unit> <object> <section> +0x<off> (<kind>): <addr>: <reason>` | one site cannot be patched; the same boundary / gap / interval / lost-symbol reasons as `syms`, or the kind is refused (`abs-sym-cross`, `lui-conflict`, `lui-only`, `lui-mixed`, `lo-literal`, `gp-literal`, an `unresolved` target) | as in 1: symbolize. `fixup` refuses all of these kinds, so acknowledging one in the list only silences `make check`; a shifted tree stays red until it is symbolized |
| `... <symbol> = 0x<s> + 0x<a> = 0x<e>: the symbol is in <A> and the target in <B>: an interior address across two inputs ...` (object mode, nonmatching) | an `abs-sym` addend takes `symbol + addend` into another input | symbolize the target |
| `... the partners share one lui but need different high halves after the shift (...)` | a `lui` group whose partners' targets move by different amounts, so no single high half serves them | symbolize one of them |
| `... is not the object's word at <section> +0x<o>: the site was located wrong`, `... forms 0x<x> with its lui but the census says ...` | the census and the payload disagree: stale census or objects | `ninja` again (the census edge reruns); if it persists, a tool bug: report it |
| `shift place: input <text #6 game_X.c.o(.text)> was linked at 0x<got>, predicted 0x<want> (original 0x<o> + delta 0x<d>)`; `... has 0x<n> bytes in the link, predicted 0x<m>`; `... is not in the link map`; `... is empty in the original layout, but the link placed ...`; `main_<SEC>_START is 0x<x>, predicted ...`; `symbol <f> of input <i> is 0x<x> in the linked image, predicted ...`; then `shift place: N input(s) not where the manifest says in <DIR>/main.map` | the real link is not what the manifest says. Read the *first* line, the rest follow from it | ld added alignment before it, an input the yaml calls empty is not, or the manifest is not the one the tree was linked with; rerun the tree's `shift_ld` (`make shift` does) |

Rules of thumb: a refusal at an address *inside* a function means something points into the middle of code or data whose size changed;
make that a symbol, or keep the function's size. `shift.py boundaries --manifest DIR/main.shift.json --splat config/splat.us.main.yaml
[--census DIR/absrefs.json] [--any] <list files>` lists every list symbol and census site sitting on an object boundary (`list <file>:<line>:
<name> = 0x<addr>: one past the end of <A>, the start of <B>` and `site <unit object section +off (kind)>: target 0x<addr>: ...`); in a
non-matching tree it also shows boundaries of the changed inputs' intervals.

### 3. `shift.py check` (the count assertion)

```
shift check: unit <u>: the census has N <word|jump|lui> <sites|partner references>, the fixup patched M
shift check: unit <u>: the census has N <kind> site(s), a kind the fixup does not repair
shift check: unit <u>: no fixup sidecar (the fixup did not run for it, or its sidecar was deleted)
shift check: unit <u>: <path> was written for other pads than the manifest's: stale sidecar
shift check: census <unit> <object>: <kind>.<class> has N site(s), acknowledged M (higher|lower: a shifted tree must see exactly the default tree's sites)
shift check: overlay payload <id> is 0x<n> bytes, the original 0x<m> (<path>)          # nonmatching only; also the EXE
shift check: N difference(s) in <DIR>
```

* *census versus fixup* (the first lines): the census and the patched payloads disagree. Almost always a stale tree (a payload not
  rebuilt after a census change): `ninja -f DIR/build.ninja` and rerun. Persisting: a fixup bug.
* *census versus the acknowledged list*, higher, in an ordinary shifted tree: it is built from the same sources as `build/us`, so it sees the same sites as the list. Run
  1 first: `make check` should already be red; or `build/us` is stale (`make`). In a **non-matching** tree that does not hold: FUNCTIONAL C
  under `#ifdef NON_MATCHING` is compiled only there, so `build/us` can be green and current while this tree has a new reference. Read
  `DIR/absrefs.json` (or rerun `.venv/bin/python tools/absrefs.py --build-dir DIR --shift-manifest DIR/main.shift.json --json -o FILE`), find the
  site of the named object and category, and symbolize or fix it in the FUNCTIONAL implementation (the `#ifdef NON_MATCHING` body), not in the
  acknowledged list: the list is the matching build's. *Lower* in a normal shifted tree: the list is higher than reality (a reference was symbolized and the list not lowered; `make check`
  printed a note): `tools/absrefs.py --update` and review. In a non-matching tree lower is only a `shift check: note: ...` line and `(N categories lower)`
  in the summary (assembly became C); higher fails.
* *sizes* (nonmatching): a payload or the EXE is not the size the disc needs (gate D7: every file keeps its size). Overlays are built
  as in the matching build, so compare `DIR/ovl/<id>.bin` with `config/overlays.us.yaml` and rebuild; `configure.py` prints one line naming any
  FUNCTIONAL function in LOGO or an overlay (not built as C here).

### 4. The smoke: `smoke: FAIL <cue>: <state> pc=<sym+off> ra=<sym+off> frame=N (<reason>)`

`make shift-check` ends `FAIL (smoke, exit 1)`, or `FAIL (smoke setup error, exit 2)` for a missing Redux (`make redux`), image or ELF
symbol. The `<state>` is the step the game never finished (`redux/boot_smoke.lua`, deadlines in vsyncs spent in the state):

| state | waiting for | typical reasons |
|---|---|---|
| `LOGO` | the title overlay loaded: window word `0x80100000` = `0x14` (deadline 4000) | `LOGO.EXE` or `ROCK_NEO.EXE` does not start, or the first overlay fails to load |
| `TITLE` | `Game_stage` = 1 with the same overlay (2000) | the opening dies or loops |
| `MENU` | START taps until `Game_stage` = 0 and window word `0x14` (1500) | the title never answers input |
| `STAGE` | CROSS taps until the window word is `0x13`, the first stage overlay (1500) | New Game never loads the stage |
| `LIVE` | 450 more frames with the window word unchanged, a main-loop frame end in every 60 vsyncs, one non-uniform frame | `window word changed to 0x...`, `main loop stopped: no frame ended for N vsyncs`, `screenshot is uniform (...)` |

The `<reason>`: `deadline of N frames missed`; `emulator paused (CPU exception?)` / `CPU exception: <Redux line>` (`First chance exception`, a
read or write to an unknown address, a reserved opcode: the CPU went somewhere wrong); `lua error: ...` (the script, not the game);
`wall-clock timeout of N s` / `Redux exited (status N) without a result` (no result line: Redux itself); `PASS was written but Redux did not
exit ...`. The interpreter is always used (the dynarec has a known hang, `docs/emulator.md`), so a hang is the game's.

**Symbolize `pc` and `ra`.** `smoke.py` resolves them against `--elf` (`DIR/main.elf`): a name plus offset is inside a sized function or object of that ELF;
a bare `0x........` only means the address is **not inside a sized symbol of that ELF** (`resolve` does not test ranges): it may be in main
(data or code with no sized symbol), the BIOS, or an overlay. First check that `--elf` belongs to the tested image (a tree's own
`DIR/main.elf`, not `build/us`'s), then compare the address with main's range: `main_*_START` / `main_*_END` (`nm DIR/main.elf | grep main_`)
or `DIR/main.map`. Only when it lies in an overlay window (`0x80100000` stage, `0x800D8800` SHL, `0x801D8000` support) use the overlay's ELF
and map:

```
mipsel-linux-gnu-nm -n DIR/main.elf                                            # symbols by address: the last one at or below pc
mipsel-linux-gnu-objdump -d --start-address=0x<pc-0x20> --stop-address=0x<pc+0x20> DIR/main.elf    # code around pc
mipsel-linux-gnu-objdump -d --start-address=... DIR/ovl/<id>.elf               # an address in the window
```

(`--screenshots build/<dir>` keeps the two frames taken in LIVE as PNG, under `build/` only, so a run that dies earlier leaves none; they show a
black or garbled frame when the game is alive but drawing wrongly, which no RAM predicate sees.) `pc` at an address inside a data object, or at a nonsense address, means a jump through a
bad pointer: look at `ra` for who called.

**The usual suspects**, in this order (a smoke failure in a shifted or non-matching tree is a *finding*; the baseline `make smoke` on
`build/us` passes, as does a zero-pad tree):

1. **A reference the census cannot see**: someone formed a bad address. Find who: the instruction at `pc` or `ra` loaded or jumped to an
   address that moved or did not. The census misses what is not an address literal: an index computed from two symbols, a size, an end
   pointer written as a number, a pointer stored unaligned or inside a `.byte`/`.short` blob, an address built by arithmetic
   ("Not covered", above). Fix: symbolize it (so it is a relocation), or add it to the census.
2. **A boundary site**: `shift.py boundaries --any` (above): a pointer one past the end of an object (a loop bound right after a table), read
   as the start of the next one. The two census boundary sites of the US build are starts, not ends; check the objects next to `pc`.
3. **An `INCLUDE_ASM` function's literal** not caught by the census (a `lui`/`addiu` pair reaching a partner past a branch target, or built from
   data): read the function in `asm/us/main/nonmatchings/`.
4. In a non-matching tree: the changed function's neighbours (`shift.py boundaries --any`, the manifest's `points` and `lost`); a pointer
   into the middle of a function whose size changed is refused by `fixup` before the smoke, so a smoke failure there is a reference of kind 1 or 3.

To bisect: `make shift-check PADS=0,0,0,0,0` (the normal link, must pass), then the failing `SEED` with `MODE=section` and with `MODE=object`:
the mode that fails says whether a section-relative or an object-relative assumption broke.

### 5. Others

* `make shift`: `SEED and PADS are mutually exclusive`, `MODE must be object or section`; `make nonmatching MODE=section` is refused: a
  non-matching build is laid out per input.
* `configure.py`: `--shift-*` and `--nonmatching` need a `--build-dir` other than the default (the normal tree is never shifted).
* A tree is about 0.5 GB with its disc; one directory serves every seed, and stale outputs of another seed are rebuilt, never reused.
* A shifted or non-matching tree's `MML.bin` is expected to differ from `check.us.sha1` (`PADS=0,0,0,0,0` and today's non-matching tree
  do not; their files can be checked with the paths mapped).
