# DAT archive chunk format (US)

Generated from exploration and cross-checked by `tools/mmlarc.py verify --all` (205/205 archives
round-trip byte-identically). Per `docs/legal.md`, this file holds only addresses, sizes, counts
and prose -- no asm listings, hex dumps or game bytes.

## Overview

Each of the 205 archives under `extract/us/disc/CDDATA/DAT/*.BIN` is a chain of sector-aligned
chunks. Every chunk starts with a 0x800-byte header and is optionally followed by a payload; the
chain always ends at a sentinel chunk whose type word is `0xFFFFFFFF`, which is itself the last
0x800 bytes of the file (there is no trailing padding after it in any of the 205 archives).

The stepping rule for how many sectors each chunk occupies is **not** simply "step by the declared
`sectors` field" for every chunk type, contrary to the first-pass reading of the format. The real
rule comes from the archive-chunk loader's own type dispatch in `ROCK_NEO.EXE`, described below.

## Header layout (0x800 bytes)

| Offset | Field | Notes |
|---|---|---|
| 0x0 | `type` | selects the handler below; `0xFFFFFFFF` is the end-of-chain sentinel |
| 0x4 | `size` | a declared byte size; its meaning is type-dependent (see the per-type table) |
| 0x8 | `sectors` | a declared sector count; **the real on-disk stride depends on `type`**, not always equal to this field (see below) |
| 0xC | `param` | load address for code/data chunks (type 0); reused for other purposes (an index/coordinate-like value) by the texture-related types |
| 0x10..0x3C | 12 unnamed `u32` fields | not decoded, preserved verbatim, named individually in `tools/mmlarc.py`'s manifest so nothing is hidden as an opaque blob -- **except** for type 1, where offset 0x14 and 0x18 are understood (CLUT colors-per-palette and palette count, see "Type-1 CLUT" below) |
| 0x40.. | `path` | the chunk's original path, NUL-terminated ASCII/Windows-style, e.g. `..\BG\CHAR\GAUGE01u.TIM` |
| after the NUL | tail | the rest of the 0x800-byte sector; split into trailing zero padding and non-zero content -- see "Type-1 CLUT" and "Residue and inline data" below |

## Chunk stride: how many sectors a chunk really occupies

Derived from the archive-chunk state machine in `ROCK_NEO.EXE`: a type-dispatch jump table at
vaddr `0x80010284` (11 entries, one per type 0-10) selects a handler for the chunk just read. Each
handler either (a) enters the payload-copy state directly with the declared sector count as the
number of sectors still to read, (b) does that after one extra sector-counter decrement, or (c)
returns straight to reading the *next* sector as another header without entering the payload-copy
state at all. Concretely, from data observed across all 205 archives:

| Type(s) | Real on-disk stride | Path extension(s) seen | Non-zero header tail |
|---|---|---|---|
| 0 | declared `sectors`, as-is | `PBD`, `BIN`, `EBD`, `IDX`, `MDT`, `STG`, `HED`, `MSG`, `HD2` | never (tail always all-zero) |
| 1 | declared `sectors` minus 1, **unless** `param == 0xFFFFFFFF` (then declared `sectors` as-is; not observed in the 205 archives, but a real branch in the loader) | `TIM` (and one `TIM_C`) | in every chunk observed -- fully explained as a **CLUT** (color palette), not residue; see "Type-1 CLUT" below |
| 3 | declared `sectors`, as-is | `DAT` | never |
| 4 | always exactly 1 sector; `size`/`sectors` are not on-disk-stride metadata for this type | `CLT` | in some chunks -- the header sector IS the whole chunk, so this is the chunk's own **inline data**, not residue |
| 5 | declared `sectors`, as-is | `VAB` | never |
| 8 | declared `sectors`, as-is | `SEP` | never |
| 9 | always exactly 1 sector | `TIM` | in most chunks -- **inline data** (see type 4) |
| 10 | always exactly 1 sector | `TIM` | in some chunks -- **inline data** (see type 4) |
| `0xFFFFFFFF` | sentinel; ends the chain at exactly 1 sector | (empty path) | never |

Types 2, 6 and 7 also have handlers in the jump table (all three use the declared-`sectors`
stepping rule, like type 0) but were not observed in any of the 205 archives' chunk chains.

The types that always consume exactly one sector (4, 9, 10) are index/descriptor-style chunks: a
type-1 chunk carrying a real texture's pixel payload is typically followed by one or more type-9/10
chunks that each occupy only their own header sector, describing further textures without an
on-disk payload of their own (their declared `size`/`sectors` describe something else -- a logical
or VRAM-resident size -- not bytes present in this archive). This was confirmed directly: in
`GAUGE.BIN`, a type-10 chunk declares `sectors = 2`, but the real next chunk (verified against its
own valid header, distinct path, and the archive's exact end offset) is only one sector later, not
two.

## Sentinel

A chunk with `type == 0xFFFFFFFF` ends the archive. Its own header occupies the final 0x800 bytes
of the file; there is no payload and no further data after it, confirmed across all 205 archives
(`tools/mmlarc.py` treats any bytes found after a sentinel as an error, and none were found).

## Type-1 CLUT

Every type-1 chunk's non-zero header tail is a CLUT (color palette) for the payload's pixel data,
not unexplained residue. Confirmed against the type-1 handler in `ROCK_NEO.EXE` (vaddr
`0x8001bd98`): it reads a colors-per-palette count from header offset `0x14` and a palette count
from header offset `0x18` (vaddr `0x8001bebc`/`0x8001becc`) into a small struct, computes a source
pointer as the chunk header's base address plus `0x100` (vaddr `0x8001bedc`), and passes the struct
(carrying colors and palettes) and that source pointer to a call at vaddr `0x8001bed8`. That gives a
precise, derivable model:

- The CLUT starts at a **fixed header offset, 0x100**, regardless of the chunk's path length.
- Its byte length is `colors * palettes * 2` (colors and palettes are read straight from the header,
  not guessed) -- 2 bytes per entry, since PS1 CLUT entries are always 16-bit.
- Everything between the path's NUL and offset `0x100`, and everything after the CLUT to the end of
  the header sector, is zero padding.

This model was checked byte-exact against all 1851 type-1 chunks in the 205 archives: for every one
of them, the bytes strictly outside `[0x100, 0x100 + colors*palettes*2)` are all zero, with nothing
left over. `colors` is 16 or 256 (4bpp/8bpp CLUT entry counts) and `palettes` ranges 1-9 across the
205 archives, giving CLUT sizes from 32 to 512 bytes. A spot check of a `KAGE.TIM` CLUT (colors=16,
palettes=8) shows a repeating 16-entry, mostly-grayscale palette with a transparent (`0x0000`) first
entry -- consistent with a real in-game palette, not noise.

Eight chunks (three in `DEMO_DAT.BIN`, one each in `MAP_A1.BIN`/`MAP_A2.BIN`/`MAP_B1.BIN`/
`MAP_B2.BIN`/`MAP_B3.BIN`) have CLUT data extending past header offset `0x200`, which first looked
like an anomaly worth a closer look. They are not: each is just a bigger CLUT under the exact same
formula -- either `colors=256, palettes=1` (512 bytes, the `DEMO_DAT.BIN`/`MAP_*` `NTITLE`/`MAP_*E`
textures) or `colors=16, palettes=9` (288 bytes, one `NTITLE5U.TIM` entry) -- with no separate
structure or exception needed.

`tools/mmlarc.py` stores each type-1 chunk's CLUT as a named `clut_file`/`clut_size` (falling back
to the old generic, named `residue_b64`/`residue_size` field only if a chunk's tail somehow doesn't
fit this fixed-offset model -- not observed in the real archives, but kept as an honest fallback
rather than an assumption).

## Residue and inline data

Per chunk, everything after the NUL-terminated `path` string up to the end of the 0x800-byte header
is split, never copied as an opaque raw blob and never silently dropped:

1. **Trailing zero padding** -- counted (`tail_padding` in the manifest) and regenerated on pack,
   never stored. For type 1 this is the padding after the CLUT; the zero padding *before* the CLUT
   (between the path and offset `0x100`) is likewise never stored, and is implied by the path length
   and the fixed `0x100` offset rather than counted separately.
2. **Non-zero content**, classified by chunk type:
   - Type 1: the CLUT described above (`clut_file`/`clut_size`).
   - Types 4, 9 and 10 (the "always exactly 1 sector" types, where the header sector IS the whole
     chunk): the chunk's own data, written out as its `inline_data_file`.
   - Any other non-zero tail (not observed in the 205 archives): named, counted **residue**
     (`residue_b64`/`residue_size`), kept separate from the payload, undecoded but never hidden.

The 12 unnamed `u32` fields at offset 0x10-0x3C are handled the same way as the rest of the header:
preserved and individually named (`unknown_fields`), not interpreted -- except, for type 1, the two
CLUT-dimension fields described above.

### Real byte counts (all 205 archives, 3942 chunks)

Measured directly from `tools/mmlarc.py`'s manifest output, not estimated:

| Category | Bytes | Chunks | Notes |
|---|---|---|---|
| Zero padding (all types) | 6,910,268 | 3942 (every chunk) | never stored; regenerated on pack |
| Type-1 CLUT | 428,352 | 1,851 (every type-1 chunk) | the payload's color palette, at the fixed offset `0x100` |
| Inline data (types 4, 9, 10) | 387,803 | 1,059 (4: 9, 9: 1036, 10: 14) | the chunk's own data; header sector is the whole chunk |
| True residue | 0 | 0 | nothing left over, in any of the 3942 chunks |

No chunk type ever has unexplained non-zero tail content in the 205 archives: every non-zero byte
after the path is either a type-1 CLUT or type-4/9/10 inline data.

## Relevance to the code-overlay inventory (M1 item 4)

Type-0 chunks are the code/data overlays. Across the 205 archives, 568 type-0 chunks were found,
using 33 distinct `param` (load address) values. Bucketing those against the load-address ranges
already in `CLAUDE.md`: 13 fall in the stage range (`0x80100000`-`0x801FFFFF`), 8 fall in the
arm-weapon "SHL" range (`0x800D8000`-`0x800DFFFF`), and 12 fall outside both of those ranges --
worth a closer look when building the overlay-payload inventory, since `CLAUDE.md` currently
accounts for only stage, SHL and one SUPPORT address.

## Aggregate stats

- 205 archives, 3942 total chunks including one sentinel chunk per archive (3737 non-sentinel
  chunks).
- Chunk type counts across all archives: type 0: 568, type 1: 1851, type 3: 2, type 4: 9, type 5:
  182, type 8: 75, type 9: 1036, type 10: 14.
- Round-trip result: 205/205 archives unpack -> pack -> byte-identical (`tools/mmlarc.py verify
  --all`).
