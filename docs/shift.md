# Shifted builds: the census of references that do not follow (stub)

Status: only the census and its tripwire exist (M5 task 3). The mechanism (`tools/shift.py`), the failure-reading guide
and the full census tables are written in the last M5 task (`docs/PLAN.md`, "M5 decisions").

A shifted build links main (and later the overlays) at other addresses. A reference follows the shift when the
object carries a relocation against a symbol the linker places. `tools/absrefs.py` finds the ones that do not,
in the built objects of `build/us/` (main and the 44 overlay payloads; LOGO is its own EXE and is not scanned):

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

`configure.py --build-dir DIR --shift-pads RO,TEXT,DATA,SDATA,BSS` (or `--shift-seed N`; never for `build/us`) links main
shifted in its own tree: `tools/shift.py ld` derives `DIR/main.shift.ld` from splat's `build/us/main.ld` (a pad `. += N;`
before each `main_*_START`, `_gp = main_SDATA_START;`, the bss blob replaced by a copy cut before its zero tail, the tail's
label defined by ld after the real bss and a section-relative `. = <size of .main>;`), writes the cut copy
(`DIR/main/shift/88958.bss.trim.s`, assembled by the normal rule) and a manifest (`DIR/main.shift.json`: seed, pads, the
sections' cumulative moves, tail symbol/address/size). Pads are multiples of 0x10 and their sum is limited to the tail
(0x13178 bytes); the EXE keeps its size, so the disc tooling is untouched (gate D7, option 3). `--shift-pads 0,0,0,0,0`
links main byte-identical to `build/us`. Seeded pads: see the docstring of `tools/shift.py`.

Only main's link is shifted so far: the overlays of that tree still link against its `main.symbols.ld` with the original
`undefined_*` address lists and nothing patches the sites of the census, so with non-zero pads they and the disc of that
tree are not expected to work (`shift.py syms` / `fixup`, later tasks).
