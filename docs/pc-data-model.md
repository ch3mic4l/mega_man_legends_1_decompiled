# PC port: data model (M6 task 6)

Moved out of `docs/pc-port.md` (size cap, m7-pcsplit); the text below is unchanged.

## Data model

Task pcdata (M6 task 6, r1 and the r2 fix round). Replaces the upper bounds of the r3 study (308,722 address-like words, "82%
intra-chunk") with a classification that says **what was measured and at what evidence level**, and says what the D10 model
(data in `ps1ram` with PS1 layout, `PS1_P` at access, overlays linked natively) has to do for each kind. Everything here is
measured with `tools/pc/datawalk.py` over `extract/us/disc/CDDATA/DAT/` unless marked *inferred*; the per-format layouts are in
`docs/formats/` (`idx.md`, `hed.md` for HED and HD2, `stg.md`, `mdt.md`, `ebd.md`, `pbd.md`; MSG is text and has no file).

### Evidence levels

Reachability from a root is a fact; pointer status is not. A walk that follows every in-range aligned value from a root reaches
any planted value (a control: a valid EBD header over a zero body accepted 100 of 100 random in-chunk values), so reaching a
word proves nothing about it. The survey uses three levels, and the tool prints them:

| level | meaning | census classes |
|---|---|---|
| **confirmed pointer** | a field at a fixed position of a decoded record (the position itself validated, e.g. the sublists tile exactly) whose target passes structural tests that can reject it (grid, region, phase, exact value, key equality); a failed test is a finding, and the chunk's fields are demoted to candidates | `conf-intra`, `conf-inter` |
| **candidate (inferred)** | an in-range value the walk reaches, or a typed position with only a range test: no independent test validates it; counted, never asserted | `cand-typed`, `cand-closure-table`, `cand-closure-mixed`, `cand-record` |
| **not a pointer** | only where a decoded field says so: a key field whose value a HED/HD2 record carries for the same node | `np-key` |
| **unresolved** | an address-like word no decoder claims; where its value lands is all that is known | `unres-intra/chunk/main/low/ovl` |

The tests per class, and how weak or strong they are, are in "How each class is known". No consumer code was read for any class
(access addresses are noted where r1 measured them); a consumer that reads a field as an address would raise a candidate to
confirmed, a trace in PCSX-Redux of which loaded chunk words are used as addresses would do it for a whole kind.

### What an "address-like word" is

An aligned u32 of a type-0 chunk's payload in 0x80000000-0x801FFFFF. 568 chunks of the 205 archives (412 distinct payloads,
by SHA-1 and load address) hold **308,722** of them (255,528 in the distinct payloads). The 568 chunks are the 51 code
overlay instances (44 distinct, kind BIN) and 517 data chunks. STG's packed pointers (an 8-bit tag, not 0x80, over a 24-bit
address) are not address-like by value: they are counted apart (`packed-confirmed`).

### Classification

Per instance (every chunk of every archive; compare r3's 308,722). Columns are the chunk kinds.

| class | IDX | HED | HD2 | STG | MDT | EBD | PBD | MSG | total |
|---|---|---|---|---|---|---|---|---|---|
| chunks (instances / distinct) | 37 / 31 | 37 / 30 | 8 / 6 | 39 / 32 | 37 / 31 | 136 / 111 | 94 / 72 | 129 / 55 | 517 / 368 |
| confirmed, into its own chunk (typed field) | | | | 29,181 | 37 | 136 | | | 29,354 |
| confirmed, into the archive's STG chunk | 23,081 | 3,891 | 82 | | | | | | 27,054 |
| **confirmed pointers** | 23,081 | 3,891 | 82 | 29,181 | 37 | 136 | 0 | 0 | **56,408** |
| candidate: typed position without an independent target test (EBD header slots not at the end of the header) | | | | | 166 | 6,421 | 509 | | 7,096 |
| candidate: reached by the walk, in a pointer-table node | | | | | | 100,047 | 3,311 | | 103,358 |
| candidate: reached by the walk, in a mixed node | | | | | | 82,701 | | | 82,701 |
| candidate: record-array word that passes the stride test | | | | 10,540 | | | | | 10,540 |
| **candidates** | 0 | 0 | 0 | 10,540 | 166 | 189,169 | 3,820 | 0 | **203,695** |
| not a pointer: key field equal to its node's key | | 30 | | 30 | | | | | **60** |
| unresolved: lands in the resident image (0x80010000-0x800D9000) | | | | 369 | 6,992 | 776 | 18 | 14 | 8,169 |
| unresolved: lands below 0x80010000 | | | | 1,113 | 9,362 | 4,863 | 86 | 12 | 15,436 |
| unresolved: lands in an overlay window outside every chunk | | | | 240 | 181 | 1,034 | 39 | | 1,494 |
| unresolved: lands in another chunk of the archive | | | | 16 | 3,852 | 15 | 1 | | 3,884 |
| unresolved: lands in its own chunk, unaligned | | | | | | 21 | | | 21 |
| **unresolved** | 0 | 0 | 0 | 1,738 | 20,387 | 6,709 | 144 | 26 | **29,004** |
| all | 23,081 | 3,921 | 82 | 41,489 | 20,590 | 196,014 | 3,964 | 26 | 289,167 |
| STG packed pointer words, confirmed (not address-like by value) | | | | 43,230 | | | | | 43,230 |

Per distinct payload (non-BIN total **238,733**): **46,191 confirmed** (IDX 18,366, HED 3,229, HD2 67, STG 24,387, MDT 31, EBD
111), **170,034 candidates** (STG 8,496, MDT 142, EBD 158,043 = 152,694 closure + 5,349 header slots, PBD 3,353), **60 not-pointer keys**, **22,448 unresolved**
(3,791 in another chunk, 5,233 in the resident image, 12,167 below 0x80010000, 1,239 in overlay windows, 18 unaligned in
their own chunk), plus 35,836 confirmed packed pointers. Per kind: IDX 18,366, HED 3,259 (3,229 + 30 keys), HD2 67, STG 34,360
(24,387 + 8,496 + 30 + 1,447), MDT 15,558 (31 + 142 + 15,385), EBD 163,638 (111 + 158,043 + 5,484), PBD 3,473 (3,353 +
120), MSG 12. BIN (code overlays, not a data kind, linked natively): 18,650 (16,063 distinct) in their own payload, 788 (619) in
the resident image, 84 (81) below 0x80010000, 33 (32) in the overlay windows: 19,555 (16,795), not classified.

### How each class is known

Chance is the probability that a random 4-aligned value inside the chunk passes the test alone.

| class | position (decoded) | tests that can reject | chance per field | passes |
|---|---|---|---|---|
| IDX record `node` | 12-byte records | target in an STG chunk of the archive, on the 0x30 node grid, below the decoded node count; sublists the node names are sublists the STG decoder tiled | 0.1%-1.1% per STG chunk | 18,366 of 18,366 |
| HED/HD2 record `node` | 8-byte records to a `{0,0}` terminator | the same grid test, node 0 excluded, plus **key equality** (a 32-bit value) | 0.1%-1.1% and 2^-32 | 3,296 of 3,296 (3,973 per instance; HED and HD2) |
| STG `sub[]` | 0x30-byte nodes (N found exactly) | targets are the sublists, which **tile the span exactly**, none past the chunk | tiling: all-or-nothing per chunk | 32 of 32 chunks |
| STG `pA`/`pB` | same | 4-aligned, at or after the end of the sublists, **one 16-byte phase per chunk** | 1/4 per extra distinct target | 32 of 32 chunks (1,906 targets) |
| STG packed pair words | pairs of the tiled sublists | target in the chunk, at or after the end of the sublists, before the first `pA`/`pB` target, on an 8-byte step from the end of the sublists | 0.27-0.48 | 35,836 of 35,836 |
| MDT first `run` | count-prefixed 8-byte entries | exactly the end of the header | one in the chunk's word count | 31 of 31 chunks |
| EBD header slot **equal to the end of the header** | count-prefixed 16-byte records | head top byte 0, `p0` non-null, `p1`/`p2` null for kinds 16/96/128/224, 4-aligned in the body (the shape rules), and the slot's value is **exactly the end of the header** (the lowest slot of the chunk must be, 111 of 111 chunks) | the exact test: one in the chunk's word count | 111 slots of 111 chunks (136 per instance) |
| EBD header slots **not** equal to the end of the header | the same records | the shape rules only: they reject an out-of-range, unaligned or wrong-slot value, not a planted in-body address (a control plants 100 of 100 random aligned values in `p1`/`p2`: none confirmed) | none independent | not confirmed: `cand-typed`, 5,349 slots in the unique payloads (6,421 per instance) |

What the confirmed tests do **not** do: parse the target. IDX, HED, HD2 and STG sublist targets are parsed nodes; the STG
`pA`/`pB`, packed, MDT and EBD targets are not parsed (their regions are undecoded), so those are "field at a decoded position
with a structural test that can reject it". A field is published as confirmed only after the checks it rests on succeeded, and a
failed check demotes what depends on it (STG: a sublist that does not parse or tile, or a non-null `pA`/`pB` that is unaligned or
leaves the chunk, leaves the `pA`/`pB` words (the failed one stays at its typed position) and every region-dependent class `cand-typed` / `packed-candidate`, with no `stg-recarr` node and no record-array
candidates; the walks follow only tiled sublists; an IDX pointer to a node that names an untiled sublist is a finding and a
candidate). Today every test passes, so nothing is demoted.

**Candidates:**

- `cand-closure-*` (EBD, PBD interior): words in nodes the walk reaches from the header slots, whose value is a 4-aligned
  in-body target (`docs/formats/ebd.md`). Reachability, not validation (planted values are reached too). The walk reaches every
  in-body aligned word of 111 EBD and 72 PBD payloads (0 left over), the extra tests (alignment, at or after the header's end,
  inside a reached node) reject 0 words, and 83,481 + 2,921 of the words (unique) sit in pointer-table nodes: nodes made only
  of in-body words and zeros, a shape random data rarely has but a table of 16-bit ids with small values can also have. Not
  confirmed.
- `cand-record` (STG record arrays): 8,496 unique words (10,540 per instance) pass the stride test (offset 8 of a 16-byte
  record counted from the first `pA`/`pB` target, target aligned at or after that target; chance 1/4 for the offset; 4,559 land
  on a record start). The stride is inferred and the records are not decoded.
- `cand-typed`: EBD header slots not exactly at the end of the header (5,349 unique, 6,421 per instance: the shape rules do not
  validate their targets and the interior is not parsed; a target-layout or consumer test would promote them), MDT runs after
  the first (142 unique), PBD header words (432). The PBD header is defined as the words before the first target, so it cannot
  reject anything. `packed-candidate` (STG packed words the tiling or region tests did not confirm) is 0 today.

**Not a pointer** (`np-key`, 60): HED/HD2 key fields and the STG node keys they equal; the key meaning is an id by the equality.

**Unresolved:** everything else. Appearance (colour pairs 0x800C800C/0x80008000 in MDT runs, repeated constants in EBD leaves,
STG ids) suggests constants, and the neighbours of 14,653 of MDT's 15,385 words are similar, but no decoded field or consumer says
so, so none of it is called "not a pointer". A load-time relocation that treats those words as addresses would change them; the
D10 model leaves them as they are because it translates at access.

### Targets, by where they land

| target | confirmed | candidates | unresolved | treatment |
|---|---|---|---|---|
| its own chunk | 29,354 per instance | 203,695 (in-chunk by construction) | 21 unaligned (EBD) | `PS1_P` at access |
| the archive's STG chunk (IDX/HED/HD2) | 27,054 | | 3,884 land in a chunk of the archive (the stage code overlay shares the 0x80100000 window with MDT cell data by value) | `PS1_P` at access |
| **the resident image (main EXE, 0x80010000-0x800D9000)** | **0** | **0** (candidates are in-chunk by construction) | **8,169** (5,233 distinct payloads); by main section, the 5,277 distinct-payload words that land there (those 5,233 plus 44 `np-key` key words): .text 1,195, .data 2,059, .sdata 1,214, .bss 292, .rodata 44, tail 473 | open: see "Main-EXE objects" |
| overlay windows outside every chunk | 0 | 0 | 1,494 (1,239) | open: function entries are scanned below |
| below 0x80010000 | 0 | 0 | 15,436 (12,167) | small values and colour words by appearance |

The resident-image row split by main section for the distinct payloads (from `datawalk --callbacks`): HED .bss 8, .text 14
(the key words, counted `np-key`); STG .bss 31, .data 15, .rodata 26, .text 241, tail 5; MDT .bss 114, .data 1,974, .rodata 5,
.sdata 1,214, .text 517, tail 446; EBD .bss 136, .data 69, .rodata 12, .text 405, tail 22; PBD .bss 3, .data 1, .text 13; MSG
.rodata 1, .text 5. The split is by value; no symbol is named unless a word equals one exactly (below).

### Callbacks and resident targets (risk R4, open)

`datawalk --callbacks` takes the symbol tables of the built `main.elf` and the 44 overlay ELF files (a default run requires
exactly that inventory; an explicit `--elf` list is a partial run and says so; a missing file or an ELF without a usable
symbol table is exit 2): 9,177 function entry addresses (1,744 in the resident image) and 2,683 main data symbols (`D_*`,
`jtbl_*` in the resident image). For every distinct non-BIN payload it counts words equal to a target in **these
representations only**: aligned u32; top byte 0x00/0xA0 with the same low 24 bits (KUSEG/KSEG1 alias); any other top byte
with the same low 24 bits (the STG tag form); a u32 at an offset of 2 mod 4; two halfwords of one aligned 16-byte window read
as high and low halves. Each count comes with a decoy (the same scan with bit 18 of every target flipped: the count
expected by chance), and a target inside a data chunk of the archive is not counted (the chunk is loaded there). **Not
covered:** byte offsets 1 and 3, a split across windows, any address computed by code, tables of indices; and no consumer was read.

| form | result |
|---|---|
| aligned, function entries | IDX, HED, HD2, STG, PBD, MSG 0 words. MDT 13 words (5 values: 0x80108008 x6, 0x8012800C x3, 0x8010010C x2, 0x8010025C x1; decoy 51 words, 9 values); EBD 15 (4 values: 0x80111170 x7, 0x8012800C x4, 0x80080000 `ChangeClearPAD` x3, 0x80116F08 x1; decoy 9, 8 values). All in cell data runs or `leaf` nodes, repeated; at decoy level |
| aligned, main data symbols | IDX, HED, HD2, STG, PBD 0; MDT 4 words (Hud_slide_scene_byte, Hud_slide_step x2, D_80098020), EBD 8 (D_800813F0 x8), MSG 1 (Debug_exception_name_table); decoy 0, 3, 0 words |
| the other forms | not interpretable: e.g. function entries tagged form STG 7,621 words (414 values) against a decoy of 1,464 (201), EBD 3,176 (260) against 2,589 (203), kuseg STG 1,929 (114) against 323 (38); split MDT 370 (54) against 1,347 (42); unaligned at or below decoy except STG (2 words, 1 value, against 0); the data-symbol counts show the same pattern (MDT split 386 words, 8 values, against 41, 2). Byte-pattern constants repeat (the most frequent STG tagged hits are repeated values such as 0x1010xxxx words), the function set is dense in the overlay window, and the decoy has another density: the counts neither show nor exclude a reference |

So: **no typed field and no 4-aligned 0x80xxxxxx word names a function entry in a pointer field; the data scans do not
establish that no callback or resident reference is stored in other representations**. What was found elsewhere (code overlays,
natively linked): the 31 stage overlays' `.data` holds 7,648 words equal to the overlay's own function entries (callback and
dispatch tables; 37 more in the SHL overlays, 13 in SUPPORT), 390 equal to main function entries, and the heads of the stage
overlays (and SUPPORT) hold 4,504 (73) pointers into their own chunk; they become C initialisers once the overlay is C (M7).
**R4 stays open** for disc data in the unscanned representations and for callbacks that runtime code stores into main
objects. A function address read from data is called through `PS1_FN` (`docs/pc-port/address-translation.md`, "Address translation"), which looks the address up in the R4 table (`docs/pc-port/closure.md`, "R4 table") and aborts, naming the nearest functions, when it is no entry. What would close it: the consumer code of each kind (EBD loader at 0x8002FA38, the MDT consumer, STG and IDX consumers
at 0x8003777C, 0x800219C4, 0x80022278, 0x8003A67C, 0x8003AC28) read for what is done with each field, or a PCSX-Redux trace
of the loaded words that are used as a jump or memory base.

### Treatment per target kind under D10

The D10 treatment is the same for every tier (`u32` fields typed per consumer, `PS1_P` at access); the tier says how much
the field roles are known and so how much risk a consumer's typing carries.

| kind | words (per instance) | treatment | cost | risk |
|---|---|---|---|---|
| IDX records, HED/HD2 records (confirmed inter-chunk) | 27,054 | the record is a `PS1_LAYOUT` struct (IDX 12, HED/HD2 8 bytes) with `u32 node`; the consumer follows it with `PS1_P(StgNode, v)` (C1); the chunks stay in `ps1ram` at their load addresses | one accessor per consumer: main functions at 0x8003777C (IDX family), 0x800219C4, 0x80022278 (STG node base and HD2), 0x8003A67C, 0x8003AC28 (HED) | low: confirmed, grid- and key-checked |
| STG nodes and sublists (confirmed intra) | 29,181 | same: `u32` fields, `PS1_P(StgNode/StgSub, v)`; node 0x30 bytes, sublist header and pairs `PS1_LAYOUT` | one struct each, same consumers | low |
| STG packed pairs (confirmed) | 35,836 unique (43,230) | a helper `PS1_PACKED_P(T, v)` = `PS1_P(T, PS1_KSEG0_BASE \| ((v) & ((1u << 24) - 1)))` and the tag `v >> 24`; the mask is spelled `(1u << 24) - 1` because the `otmask` lint forbids the literal 0xFFFFFF outside `libgpu.h` (and `addr` the literal 0x80000000: use `PS1_KSEG0_BASE`) | one macro | low-medium: weak per-field tests, tag meaning undecoded |
| STG record arrays (candidates) | 10,540 | `u32` fields in typed records once a consumer is decompiled; undecoded today | proportional to the consumers | medium: the stride is inferred |
| EBD header slots (136 confirmed at the end of the header, 6,421 `cand-typed`) | 6,557 | `u32` slots in the 16-byte record, `PS1_P` per consumer | one struct | medium: the targets are not parsed and only the slot exactly at the end of the header has an independent test |
| EBD and PBD interior (candidates) | 186,059 (EBD 182,748 + PBD 3,311; plus 509 PBD header words as `cand-typed`) | the same, per consumer, once the node formats are decoded from the consumer. **The walker's reached set is not an oracle for which words are pointers**: each consumer's decode decides; a `datawalk` census run after a consumer is decompiled says whether it translates exactly those fields | the bulk of the work, spread over the consumers (enemy/event loader 0x8002FA38 first) | medium-high: no format decode, no confirmation |
| MDT header `run` | 37 confirmed + 166 candidates | typed `u32` + `PS1_P` (2-byte alignment: `u8 *`/`u16 *`) | one accessor | low |
| unresolved (29,004 words) | | **never translated by a load-time scan**: a typed struct with a `u32` field keeps them as integers; whether any is a pointer is open until the consumer evidence above | none | a consumer decompiled with a pointer type for a constant; `PS1_P` of 0x800C800C is not an error, it is a wrong read (KSEG0 range accepted) |
| code overlays (BIN) | 18,650 own, 788 main | none: native objects; head tables and `.data` pointer tables are C initialisers, references to main are link symbols (`syms.ld` for data, C for functions) | M7 | callbacks in `.data` need the function to be C before the overlay links |

The unresolved words are the measured argument against load-time relocation only so far as their appearance goes: value
alone cannot tell them from pointers, and 29,004 words would be rewritten if they were constants; translate-at-access (D10)
never needs to decide.

### Main-EXE objects that must stay ps1ram-backed

By rule B.1 stage 3 (the target of an address stored in disc data stays ps1ram-backed): **no confirmed pointer targets the
resident image** (0 of 56,408), and candidates are in-chunk by construction. **8,169 unresolved words (5,233 in distinct
payloads) land in the resident image by value**, so the list is *not established empty*: it is "none confirmed, unresolved by
representation". Conservative until the consumer evidence settles it: the words that equal a main object **exactly** are
MDT Hud_slide_scene_byte, Hud_slide_step, D_80098020, EBD D_800813F0 (8 words) and MSG Debug_exception_name_table (five data symbols); all sit in runs of
constants by appearance, none in a decoded pointer field. Keep those five objects ps1ram-backed (they are not candidates for a
native C definition under B.1 stage 3) until a consumer or trace shows they are constants. What would settle the whole row: the
consumer decode of MDT cell data and EBD leaves, or the Redux trace above.

`ChangeClearPAD` (0x80080000, 3 words in EBD leaves) is not on this list: it is a function (`include/psyq/libapi.h`), so the data
placement rule does not apply to it, and keeping PS1 code bytes in the arena would not make a stored function address callable
by the native build. The three words belong to the open R4 callback discussion above. If consumer evidence ever shows that one
is a callback, it has to resolve to the native/HLE function (`ChangeClearPAD`'s HLE implementation) through the eventual
callback mechanism, not through ps1ram placement; until then they are unresolved words in leaf nodes, repeated constants by
appearance.

What stays in `ps1ram` regardless is the memory the disc data lives in, which has no main symbol: the chunk windows. Main code
addresses them by literal (C5: `memmap.h` constants):

| window | content | load addresses |
|---|---|---|
| HD2 / HED | script header tables | 0x80139F00 / 0x8013A000 |
| MSG | message text | 0x80153000 (53 distinct payloads), 0x801E4000, 0x801F2000 |
| IDX | map index | 0x8015C000 |
| MDT | tile map | 0x80164000 |
| EBD | enemy/event data | 0x8016C000, 0x80190000, 0x801F2000 |
| STG | script graph | 0x80194000, 0x801F6000 (SUPPORT) |
| PBD | player body parts | 19 addresses 0x800D9D00-0x800FF400 |
| BIN | overlay code and data | 0x800D8800 (SHL), 0x80100000 (stage), 0x801D8000 (SUPPORT) |

These are ranges of the arena, not objects: the PC runtime owns them (the chunk loader writes them; consumer code reaches
them through `PS1_P`). Main objects that hold a pointer *to* a chunk (a work block with a `u32` field naming a node) are C1/C2
fields and can be natively defined; objects that are DMA or CD-read targets or raw-copied from disc (the file table at
0x80082CD0, sound and VAB buffers) stay ps1ram-backed for those reasons (task 7), not because of the data model.

### The walk tool and the checksum

`tools/pc/datawalk.py` (`docs/commands.md` row; `tests/test_datawalk.py` on synthetic chunks, including planted-value controls) loads an
archive's type-0 chunks into a 2 MiB image and walks each format from its root, printing per chunk

    <archive> <KIND>@<load address> <node type>=<count> ... nodes=<distinct addresses> fnv1a32=0x........

`fnv1a32` is defined as: the distinct node addresses of all node types, each reduced to its RAM-image offset (`address &
0x1FFFFF`), sorted ascending, written as little-endian u32 and hashed with 32-bit FNV-1a (basis 0x811C9DC5, prime 0x01000193,
one xor-then-multiply per byte). Node types per walk: IDX `idx-rec`, `stg-node`, `stg-sublist`; HED/HD2 `hed-rec`/`hd2-rec`,
`stg-node`; STG `stg-node`, `stg-sublist`, `stg-recarr`; MDT `mdt-hdr`, `mdt-run`; EBD `ebd-rec` and the reached nodes
`ebd-leaf`/`ebd-ptrtab`/`ebd-mixed`; PBD `pbd-hdr` and `pbd-leaf`/`pbd-ptrtab`/`pbd-mixed`; the definitions of the roots, the
reachability walk (T, intervals, shapes) and each rule are in the tool's docstrings and `docs/formats/`.

**What the checksum certifies, and what it does not.** It is a *reproduction contract* for task 11: a C walk over a chunk in
`ps1ram` that visits the same node set through `PS1_P` and prints the same line has read the same structure as the Python
walk. It does **not** certify that every visited word is a pointer: the EBD and PBD nodes are intervals of a reachability
walk, so the set is a deterministic traversal, not a decode, and it changes (once, in the commit that decodes the format)
when a format's node classes become typed ones. The evidence level of a word is the census class, not membership in the walk.

`--all` runs the IDX and EBD walks over every archive that has one (157 archives): last line
`datawalk: 157 archives, 173 walks, 211371 nodes, 0 findings, all-fnv1a32=0x5F5FB992`, exit 0. With all seven walks
(`--walks idx,ebd,hed,hd2,stg,mdt,pbd`; 179 archives): `datawalk: 179 archives, 388 walks, 240097 nodes, 0 findings,
all-fnv1a32=0xB83E8393`. `all-fnv1a32` is the FNV-1a of the per-walk checksums as little-endian u32 in output order. The
IDX and HED/HD2 walks also report the findings of the STG chunk they follow into, so an invalid STG pointer makes the default
run exit 1. `--census` prints the table above (per instance and per distinct payload, with the totals per evidence level);
`--callbacks` the survey of the previous section (it needs `make`'s ELF files).

### The C walk and the chunk-load test (M6 task 11, exit test 6)

**Sources in the tree.** `src/pc/data/chunk.{c,h}` (the loader, in `libpcrt.a`), `src/pc/data/datawalk.{c,h}` (the seven walks), the
record types in `include/stagedata.h` (`IdxRecord` 12 bytes, `HedRecord` 8, `StgNode` 0x30, `StgSubHead` 4, `MdtEntry` 8, `EbdRecord`
16; each with `PS1_LAYOUT`, a static size assert added to `include/ps1ptr.h`: it moves no PS1 byte, `make check` is the proof),
`src/pc/datatest/` (`make pc-test`) and `src/pc/datacheck/` with `tools/pc/data_check.py` (`make pc-data`).

**The loader.** `pc_data_load_disc(name, lba, size, ...)` reads the archive from the disc image through the CD HLE (`pc_cd_hle_read`: the libcd
calls over the drive model, as `pc_cdcheck` does; the LBA and size come from the caller, the wrapper takes them from `extract/us/disc.xml`
and the extracted files; the game's own file table in `ps1ram` is not used), `pc_data_load_bytes` the same from memory. It steps the 0x800-byte
headers with `mmlarc.py`'s stride rule (types 4, 9, 10 one sector; type 1 one fewer than declared unless the param is 0xFFFFFFFF; else the declared
count), stops at the 0xFFFFFFFF sentinel, and copies each type-0 chunk's `size` bytes (not the sector-rounded payload) verbatim to its load address
in `ps1ram`. It fails loudly (message, non-zero return, nothing left to free) on: a truncated header, a path without NUL, a stride of 0 or less, a
chunk that overruns the archive, bytes after the sentinel, a `size` above the payload, a load address outside KSEG0 or a chunk that does not fit the
2 MiB image. Overlapping type-0 chunks are recorded (not fatal) and reported as `datawalk.py`'s finding `<archive>: type-0 chunks A and B overlap in
RAM`. Each type-0 chunk carries the SHA-1 of the bytes read. Chunks of the other types are stepped over by the stride rule only: they are not
copied into `ps1ram`, hashed or checked, so how the game loads or dispatches them (for instance as GPU or SPU transfers) is outside this test's evidence.

**Differences from `datawalk.py`, all stricter.** A load address that is not 4-aligned is refused (the Python tolerates it; the C accesses
typed words), a `size` above the payload is refused (the Python would shrink its array), and an EBD chunk shorter than its count word is a
finding (the Python raises). None occurs in the 205 archives. Where chunks overlap the C walks read the image (the later chunk's bytes), the
Python reads each chunk's own data: only a finding-bearing archive can differ, and none does.

**The walks.** All seven (IDX, EBD, HED, HD2, STG, MDT, PBD), each rule for rule as the Python, with the same finding texts and in the
same order (overlaps first, then the walks', repeats dropped), the same node-type names (sorted), the same line format and last line.
Every pointer is a `u32` field of a typed record followed with `PS1_P(T, v)` (C1); the EBD and PBD interval closures read words through
`PS1_P(const u32, ...)`. `ps1_to_host` aborts on an address outside RAM, so a pointer the walk follows without its range check is loud.

**The test (`pc_datatest`, `make pc-test`).** No game data. Archives built from a formula in the shape of `tests/test_datawalk.py`'s: header
stepping and the stride rule, every loader failure above, a small chunk below another (the rounded payload must not overwrite its neighbour), an
overlap, the base archive's six walk lines and checksums, and one case per finding of the decoders (off-grid, not in an STG chunk, a sublist
past the chunk, a key mismatch, a missing terminator, a count past the chunk, a null p0, a cycle in EBD...). The expected values were derived from the
formats and checked against `datawalk.py` on the same bytes: `pc_datatest DIR` writes every archive the walk cases build and
`tests/test_data_check.py` runs `pc_datacheck` and `datawalk.py` on each and compares line for line. One line `pc-datatest: PASS (143 checks)`.

**Exit test 6, `make pc-data`** (`tools/pc/data_check.py`, `build/pc/pc_datacheck`; needs `make extract` and `make` (`configure_pc.py` reads `build/us/main.elf` and the unit settings); never part of `make`, `make check`,
`make pc-test` or `tools/ci_local.sh`). For `disks/us/MML.cue` and `build/us/MML.cue` (when present) the program reads archives from the image and the
wrapper compares with `datawalk.py` on the extracted files, three runs per image: the stage archive **ST02.BIN** (IDX, EBD, HED, STG and MDT chunks;
5 walk lines), all 205 archives with `--all` (IDX and EBD: 157 archives, 173 walks, `all-fnv1a32=0x5F5FB992`, also the recorded value) and all 205
with all seven walks (179 archives with a walked chunk, 388 walks, `0xB83E8393`, HD2 and PBD included); per archive `MATCH`, or `DIFF <archive>: only in C:
.../only in Python: ...`. Each type-0 chunk the C loaded (568 across the 205 archives) is also checked against the extracted archive (kind, load address, size, SHA-1 of the bytes), and the
program checks that `ps1ram` holds those bytes, so "verbatim" is the image's bytes and not only the program's say-so. Negative runs, each of which must
be caught: a bad pointer planted after the load (`--poke`) into IDX record 0 (off every grid) and into EBD record 0's p0 (null), a reached EBD node read through a wrong translation (`--skew-reached 0`: the closure reads every reached node's words 4 bytes off
its `PS1_P` address; the walk must differ) and a wrong expected checksum. The archive extent is computed without wrapping (a size above 0xFFFFF800 is
refused, not rounded to zero sectors), numeric command-line values are range-checked before narrowing, and a `--poke` must be an aligned whole word of a
loaded chunk (null and end-of-image are setup errors, exit 2); a timed-out Python reference is a `FAIL` line. Output under `build/pc/data/` only (the same rules as `make pc-cd`: an outside or symlinked `--out`/`--program` is exit 2, the log opened
no-follow with a single link); last line `pc-data: PASS (...)`/`FAIL (...)`; exit 0 / 1 / 2. About 6 s; the program takes under 1 s per run
(sanitizer build, `-fsanitize=address,undefined`: clean, no leaks). The program's own exit is 1 on a finding, so a stage archive with one cannot pass.

**What it certifies.** The reproduction contract of "The walk tool and the checksum": a C walk over chunks loaded verbatim into `ps1ram` visits the same
node sets (counts and checksums) and finds the same things as the Python walk, with every pointer followed through `PS1_P`. It does not certify that a
visited word is a pointer (the census class does), and the EBD/PBD sets are interval closures, not decodes. Consumer code will reuse `include/stagedata.h`'s
types; the walk logic stays in `src/pc/data/`.

### Open (not blocking)

- **Not done:** the STG record arrays (tier 2b) and the pair-target region, the meaning of IDX a-d, the sublist `type`/tag
  fields, the EBD kinds and interior, the PBD node meanings, the BIN section split beyond head/data (stage overlays only), the
  main-function consumers beyond the addresses named above (access patterns were read, not traced), a Redux trace, a MSG walk.
- **Uncertain:** the 83 words of the overlays' `.data` that name the middle of a main function (not an entry) and 17
  unaligned ones may be constants, not references; the unaligned MDT `run` alignment (halfword) is measured, its use is not;
  the 5-bit sublist pair count (`ST05` needs 5 bits; max seen 19); the decoy of the callback scan is a chance proxy, not a
  proof of the chance level (it does not separate the tagged and kuseg forms).
- **Decision needed:** none. (The r1 note about the checksum contract is resolved above: a walk checksum is a reproduction
  contract, not evidence of pointer status.)
